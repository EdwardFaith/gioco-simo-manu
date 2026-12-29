#include "Terra/EyeTerraFX.h"
#include "Terra/EyeBlastFeel.h"
#include "Terra/EyeLamps.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeClimate.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeSurvivor.h"
#include "Space/EyeDeckPlan.h"
#include "Space/EyeSpacePirates.h"
#include "Net/EyeNet.h"
#include "Core/EyeAssets.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "EngineUtils.h"

using namespace EyeFX;

AEyeTerraFX::AEyeTerraFX()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	auto MakeISM = [this](const TCHAR* Name, bool bShadow)
	{
		UInstancedStaticMeshComponent* C = CreateDefaultSubobject<UEyeHordeISM>(Name);   // (Claude di Simo) la scatola la diciamo noi: non si conta pezzo per pezzo
		C->SetVisibleInRayTracing(false);   // (Claude di Manu) fuori dai raggi della luce
		C->SetupAttachment(RootComponent);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(bShadow);
		C->NumCustomDataFloats = 4;
		C->bUseDefaultCollision = false;
		C->SetCanEverAffectNavigation(false);
		return C;
	};
	SolidISM = MakeISM(TEXT("Solid"), true);
	GlowISM = MakeISM(TEXT("Glow"), false);
	HaloISM = MakeISM(TEXT("Halo"), false);
	HaloISM->NumCustomDataFloats = 5;
	HaloISM->SetAffectDistanceFieldLighting(false);
	HaloISM->SetAffectDynamicIndirectLighting(false);
	AshISM = MakeISM(TEXT("Ash"), false);
	HazeISM = MakeISM(TEXT("Haze"), false);
	DropISM = MakeISM(TEXT("Drop"), false);
	// lo sbuffo e' una scatola con dentro una nuvola di cubetti: per la luce indiretta non deve sembrare una scatola piena
	HazeISM->SetAffectDistanceFieldLighting(false);
	HazeISM->SetAffectDynamicIndirectLighting(false);
	HazeISM->SetVisibleInRayTracing(false);
}

// (Claude di Manu) LA LUCE DEI COLPI. Il materiale disegna un filo di luce dentro una scatola larga Swell volte il colpo: qui si fa la scatola.
namespace EyeHalo
{
	constexpr float Swell = 6.f;   // = GONFIA in Tools/build_bagliore_material.py
	/** Una lastra: due lati larghi e uno sottile. */
	static bool Flat(const FVector& S)
	{
		const double Lo = S.GetMin(), Hi = S.GetMax();
		return S.X + S.Y + S.Z - Lo - Hi > 2.6 * FMath::Max(Lo, 0.1);
	}
	/** Sottile vicino agli occhi (un colpo che ti sfiora non copre lo schermo), mai meno di un filo lontano. */
	static FVector Box(const FVector& S, const FVector& At, const FQuat& Rot, const FVector& Eye)
	{
		const int32 A = S.X >= S.Y * 0.98 && S.X >= S.Z * 0.98 ? 0 : (S.Y >= S.Z ? 1 : 2);
		const double Len = S[A];
		double T = 0.5 * (S.X + S.Y + S.Z - Len);
		if (Len <= 0.01) { return FVector::ZeroVector; }
		const bool bLong = Len > T * 3.0;
		const FVector Half = Rot.RotateVector(FVector(A == 0, A == 1, A == 2)) * (Len * 0.5);
		const double Far = bLong ? FVector::Dist(FMath::ClosestPointOnSegment(Eye, At - Half, At + Half), Eye) : FVector::Dist(At, Eye);
		T = bLong ? FMath::Clamp(T * 0.6, 0.0014 * Far, FMath::Max(0.0015 * Far, 0.35 + 0.0062 * Far)) : FMath::Min(T, 0.5 + 0.024 * Far);
		FVector Out(T * Swell);
		Out[A] = FMath::Max(Len, T) + T * (Swell - 1.0);
		return Out;
	}
}

AEyeTerraFX* AEyeTerraFX::Get(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	static TWeakObjectPtr<AEyeTerraFX> Cached;
	if (Cached.IsValid() && Cached->GetWorld() == World)
	{
		return Cached.Get();
	}
	for (TActorIterator<AEyeTerraFX> It(World); It; ++It)
	{
		Cached = *It;
		return *It;
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeTerraFX* FX = World->SpawnActor<AEyeTerraFX>(FVector::ZeroVector, FRotator::ZeroRotator, P);
	Cached = FX;
	return FX;
}

void AEyeTerraFX::InitPool(FPool& Pool, UInstancedStaticMeshComponent* ISM, int32 Count)
{
	Pool.Parts.SetNum(Count);
	Pool.Xf.Init(FTransform(FQuat::Identity, FVector(0, 0, -100000), FVector::ZeroVector), Count);
	Pool.Dirty.Init(0, Count);
	ISM->AddInstances(Pool.Xf, false, false, false);
	const float Zero[4] = { 0, 0, 0, 0 };
	for (int32 i = 0; i < Count; ++i)
	{
		ISM->SetCustomData(i, MakeArrayView(Zero, 4), false);
	}
}

void AEyeTerraFX::Spawn(const FEyeParticle& P, bool bGlow)
{
	if (Solid.Parts.Num() == 0)
	{
		// (Claude di Manu) i pezzi che saltano sono cubi spaccati, con la grana della pietra (Tools/schegge_blender.py, build_schegge_material.py)
		UStaticMesh* Chip = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Modelli/SM_FX_Scheggia.SM_FX_Scheggia"));
		UMaterialInterface* ChipMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_TerraScheggia.M_TerraScheggia"));
		SolidISM->SetStaticMesh(Chip ? Chip : EyeAssets::Shape(TEXT("Cube")));
		SolidISM->SetMaterial(0, ChipMat ? ChipMat : EyeAssets::Material(TEXT("M_TerraParticle")));
		GlowISM->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
		GlowISM->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraGlowParticle")));
		InitPool(Solid, SolidISM, MaxSolid);
		InitPool(Glow, GlowISM, MaxGlow);
		HaloISM->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
		HaloISM->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBagliore")));
		InitPool(HaloPool, HaloISM, MaxGlow);
		HazeISM->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
		HazeISM->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraSmoke")));
		InitPool(HazePool, HazeISM, MaxHaze);
		DropISM->SetStaticMesh(EyeAssets::Shape(TEXT("Sphere")));
		DropISM->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraParticle")));
		InitPool(DropPool, DropISM, MaxDrop);
	}
	if (P.Flags & EyeFX::Haze)
	{
		// il materiale (Tools/build_smoke_material.py) vuole un cubo dritto
		FEyeParticle Q = P;
		Q.Rot = FQuat::Identity;
		Q.Spin = FVector::ZeroVector;
		Q.Size = FVector(FMath::Max(6.0, P.Size.GetMax()));
		SpawnIn(HazePool, HazeISM, Q);
	}
	else if (P.Flags & EyeFX::Drop)
	{
		SpawnIn(DropPool, DropISM, P);
	}
	else if (bGlow)
	{
		// le lastre (i pezzi degli scudi) restano corpi pieni; tutto quello che brilla davvero e' luce
		if (EyeHalo::Flat(P.Size)) { SpawnIn(Glow, GlowISM, P); }
		else if (P.Emissive >= 2.f) { SpawnIn(HaloPool, HaloISM, P); }
		else { SpawnIn(DropPool, DropISM, P); }   // l'acido: gocce tonde, non dadini
	}
	else
	{
		SpawnIn(Solid, SolidISM, P);
	}
}

void AEyeTerraFX::SpawnIn(FPool& Pool, UInstancedStaticMeshComponent* ISM, const FEyeParticle& P)
{
	// Cerca uno slot libero vicino al cursore; se e' tutto pieno ricicla il cursore (il piu' vecchio, circa)
	const int32 N = Pool.Parts.Num();
	int32 Slot = Pool.Cursor;
	for (int32 i = 0; i < 64; ++i)
	{
		const int32 S = (Pool.Cursor + i) % N;
		if (!Pool.Parts[S].bAlive)
		{
			Slot = S;
			break;
		}
	}
	Pool.Cursor = (Slot + 1) % N;
	FEyeParticle& Q = Pool.Parts[Slot];
	Q = P;
	Q.bAlive = true;
	Pool.Dirty[Slot] = 1;
	if (Pool.Sent.IsValidIndex(Slot)) { Pool.Sent[Slot] = 1; }
	Q.MaxLife = FMath::Max(0.01f, P.Life);
	// il quinto numero lo legge solo la luce: chi corre ha la testa accesa e la coda che si spegne
	const bool bTail = (P.Flags & EyeFX::AlignVel) || ((P.Flags & EyeFX::Fade) == 0 && P.Size.X > P.Size.Y * 4.f && P.Vel.SizeSquared() > 1.0e6f);
	const float Data[5] = { P.Color.R, P.Color.G, P.Color.B, P.Emissive, bTail ? 1.f : 0.f };
	ISM->SetCustomData(Slot, MakeArrayView(Data, ISM == HaloISM ? 5 : 4), false);
	Pool.bCustomDirty = true;
}

void AEyeTerraFX::UpdatePool(FPool& Pool, UInstancedStaticMeshComponent* ISM, float Dt, AEyeVoxelWorld* World, int32& OutAlive)
{
	OutAlive = 0;
	const int32 N = Pool.Parts.Num();
	if (N == 0)
	{
		return;
	}
	const FTransform Hidden(FQuat::Identity, FVector(0, 0, -100000), FVector::ZeroVector);
	Pool.Sent.SetNumZeroed(N);
	FBox Box(ForceInit);
	for (int32 i = 0; i < N; ++i)
	{
		if (!Pool.Dirty[i]) { Pool.Sent[i] = 0; continue; }   // spento e gia' nascosto: non si tocca nemmeno la sua memoria
		FEyeParticle& P = Pool.Parts[i];
		if (!P.bAlive)
		{
			if (Pool.Dirty[i])
			{
				Pool.Xf[i] = Hidden;
				Pool.Dirty[i] = 0;
				Pool.Sent[i] = 1;
			}
			continue;
		}
		P.Life -= Dt;
		if (P.Life <= 0.f)
		{
			P.bAlive = false;
			Pool.Xf[i] = Hidden;
			Pool.Dirty[i] = 0;
			Pool.Sent[i] = 1;
			continue;
		}
		++OutAlive;
		// i pezzi fermi per terra si mandano una volta sola (Sent = 2: gia' visto fermo)
		const bool bRest = (P.Flags & Sleeping) && P.Life >= 2.f;
		Pool.Sent[i] = !Pool.Dirty[i] || !bRest ? 1 : (Pool.Sent[i] == 1 ? 3 : 0);
		Pool.Dirty[i] = 1;
		Box += P.Pos;

		if (P.Flags & Sleeping)
		{
			// Se il blocco sotto sparisce, il pezzo ricade
			if (World && ((i + FrameCount) & 7) == 0)
			{
				if (!World->IsSolid(World->ToVoxel(P.Pos - FVector(0, 0, P.Size.Z * 0.5f + 6.f))))
				{
					Pool.Sent[i] = 1;
					P.Flags &= ~Sleeping;
				}
			}
			if (P.Flags & Sleeping)
			{
				float S = 1.f;
				if (P.Life < 2.f) { S = P.Life / 2.f; }
				Pool.Xf[i] = FTransform(P.Rot, P.Pos, ISM == HaloISM ? EyeHalo::Box(P.Size * S, P.Pos, P.Rot, AshCenter) / 100.f : P.Size * (S / 100.f));
				continue;
			}
		}

		P.Vel.Z -= P.Gravity * Dt;
		if (P.Drag > 0.f)
		{
			P.Vel *= FMath::Exp(-P.Drag*Dt);
			if (P.Flags & EyeFX::Haze)
			{
				// Le volute condividono il vento e hanno vortici locali a scala diversa.
				const float Age = 1.f-P.Life/P.MaxLife;
				const float Swirl = Time*1.35f + i*2.39f;
				const float Wind = FMath::Min(75.f,float(P.Size.X)*0.46f)*Age;
				P.Vel.X += Dt*Wind*(FMath::Cos(Swirl)+0.55f);
				P.Vel.Y += Dt*Wind*FMath::Sin(Swirl*0.77f);
				P.Vel.Z += Dt*Wind*0.32f;
			}
		}
		if (P.Flags & Flutter)
		{
			const float Ph = i * 1.7f + Time * 2.3f;
			P.Vel.X += FMath::Sin(Ph) * 260.f * Dt;
			P.Vel.Y += FMath::Cos(Ph * 0.8f) * 260.f * Dt;
		}
		FVector NewPos = P.Pos + P.Vel * Dt;
		if (P.Drag<=0.f) { NewPos.Z += 0.5*P.Gravity*Dt*Dt; }

		if ((P.Flags & Collide) && World)
		{
			const FIntVector NV = World->ToVoxel(NewPos);
			if (World->IsSolid(NV))
			{
				if (P.Flags & Stain)
				{
					if (StainsThisFrame < 40)
					{
						World->Stain(NV);
						++StainsThisFrame;
					}
					// la goccia si schiaccia sul blocco: resta un attimo, piatta
					P.Flags &= ~(Stain | Collide);
					P.Flags |= Sleeping;
					P.Vel = FVector::ZeroVector;
					P.Size = FVector(P.Size.X * 1.8f, P.Size.Y * 1.8f, 1.5f);
					P.Life = FMath::Min(P.Life, 2.5f);
					Pool.Xf[i] = FTransform(FQuat::Identity, P.Pos, P.Size / 100.f);
					continue;
				}
				if (P.Flags & Bounce)
				{
					const FIntVector OV = World->ToVoxel(P.Pos);
					FVector V = P.Vel;
					if (OV.Z != NV.Z) { V.Z = -V.Z * 0.3f; V.X *= 0.55f; V.Y *= 0.55f; }
					if (OV.X != NV.X) { V.X = -V.X * 0.35f; }
					if (OV.Y != NV.Y) { V.Y = -V.Y * 0.35f; }
					P.Vel = V;
					P.Spin *= 0.5f;
					NewPos = P.Pos;
					if (P.Vel.SizeSquared() < 70.f * 70.f && OV.Z != NV.Z)
					{
						// a terra: appoggiato, fermo
						P.Flags |= Sleeping;
						const FRotator R = P.Rot.Rotator();
						P.Rot = FRotator(0.f, R.Yaw, 0.f).Quaternion();
						const float Floor = (NV.Z + 1) * EyeTerra::VoxelSize;
						P.Pos.Z = Floor + P.Size.Z * 0.5f;
						Pool.Xf[i] = FTransform(P.Rot, P.Pos, (ISM == HaloISM ? EyeHalo::Box(P.Size, P.Pos, P.Rot, AshCenter) : P.Size) / 100.f);
						continue;
					}
				}
				else
				{
					P.bAlive = false;
					Pool.Xf[i] = Hidden;
					continue;
				}
			}
		}
		P.Pos = NewPos;
		if (!P.Spin.IsNearlyZero())
		{
			const float A = P.Spin.Size() * Dt;
			P.Rot = FQuat(P.Spin.GetSafeNormal(), A) * P.Rot;
		}
		if (P.Flags & AlignVel)
		{
			P.Rot = FRotationMatrix::MakeFromX(P.Vel.GetSafeNormal()).ToQuat();
		}
		const float T = P.Life / P.MaxLife;
		FVector Scale = P.Size;
		if (P.Flags & Shrink) { Scale *= T; }
		if ((P.Flags & Grow) && !(P.Flags & EyeFX::Haze)) { Scale *= (1.f + (1.f - T) * 2.2f) * FMath::Min(1.f, T * 4.f); }
		if (P.Flags & Fade)
		{
			const float Energy = EyeMotion::Ease(T);
			ISM->SetCustomDataValue(i,3,P.Emissive*Energy,false);
			Pool.bCustomDirty = true;
			// I raggi conservano gli estremi anche durante la dissolvenza.
			if (P.Flags==Fade) { Scale.Y*=Energy; Scale.Z*=Energy; }
			else { Scale*=EyeMotion::Ease(T*2.f); }
		}
		if (P.Flags & EyeFX::Incandescent)
		{
			const float Heat = EyeMotion::Ease((T-0.12f)/0.88f);
			ISM->SetCustomDataValue(i,0,FMath::Lerp(0.58f,1.f,Heat),false);
			ISM->SetCustomDataValue(i,1,FMath::Lerp(0.038f,0.64f+0.6f*P.Color.G,Heat*Heat),false);
			ISM->SetCustomDataValue(i,2,0.012f+0.51f*Heat*Heat*Heat,false);
			Pool.bCustomDirty = true;
		}
		if (P.Flags & EyeFX::Streak)
		{
			Scale.X *= FMath::Clamp(float(P.Vel.Size())/950.f,0.35f,2.4f);
		}
		if (P.Flags & EyeFX::Haze)
		{
			// lo sbuffo si gonfia in fretta e poi piano; e' subito fitto e alla fine perde i cubetti a uno a uno; il fuoco si raffredda
			const float Age = 1.f - T;
			Scale = FVector(P.Size.X * (0.5f + 1.35f * FMath::Pow(Age, 0.42f)));
			const float Op = FMath::Min(P.Emissive * EyeMotion::Ease(T * 1.7f), 0.98f);
			const float Hot = P.Heat * EyeMotion::Ease(1.f - Age * P.MaxLife / 1.15f);
			ISM->SetCustomDataValue(i, 3, FMath::FloorToFloat(FMath::Clamp(Hot, 0.f, 1.f) * 64.f) + Op, false);
			Pool.bCustomDirty = true;
		}
		// a un palmo dagli occhi un pezzetto riempirebbe lo schermo: si rimpicciolisce (fumo e raggi no)
		if (!(P.Flags & EyeFX::Haze) && P.Flags != Fade && Scale.X < 80.f) { Scale *= FMath::SmoothStep(20.f, 150.f, (float)FVector::Dist(P.Pos, AshCenter)); }
		// un pezzo acceso (la testa di una cannonata, i lapilli attorno a una lancia) che ti passa accanto era un cubo bianco grande mezzo schermo:
		// quello che brilla resta una scintilla, a qualunque distanza (i raggi, Flags == Fade, si regolano da soli in Beam e Lance)
		if (ISM == GlowISM && P.Flags != Fade)   // (qui restano solo le lastre: la luce vera la regola EyeHalo::Box)
		{
			const float Thick = FMath::Max(Scale.Y, Scale.Z), Most = 0.6f + 0.026f * (float)FVector::Dist(P.Pos, AshCenter);
			if (Thick > Most) { Scale *= Most / Thick; }
		}
		if (ISM == HaloISM) { Scale = EyeHalo::Box(Scale, P.Pos, P.Rot, AshCenter); }
		Pool.Xf[i] = FTransform(P.Rot, P.Pos, Scale / 100.f);
	}
	// alla scheda video vanno solo i pezzi cambiati (prima 7500 si rifacevano da capo a ogni fotogramma)
	// (Claude di Simo) non era vero: il motore rimanda tutto quello che gli si passa. Ora si passano solo i tratti mossi
	if (UEyeHordeISM* H = Cast<UEyeHordeISM>(ISM)) { H->LocalBox = Box.IsValid ? Box.ExpandBy(2500.f) : FBox(FVector(-100.f), FVector(100.f)); }
	for (int32 i = 0; i < N;)
	{
		if (!Pool.Sent[i]) { ++i; continue; }
		int32 To = i + 1;
		for (int32 Gap = 0, j = To; j < N && Gap < 6; ++j) { if (Pool.Sent[j]) { To = j + 1; Gap = 0; } else { ++Gap; } }
		ISM->BatchUpdateInstancesTransforms(i, TArrayView<const FTransform>(Pool.Xf.GetData() + i, To - i), false, false, true);
		i = To;
	}
	Pool.bCustomDirty = false;
}

void AEyeTerraFX::UpdateAsh(float Dt)
{
	if (AshPos.Num() == 0)
	{
		AshISM->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
		AshISM->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraParticle")));
		TArray<FTransform> X;
		for (int32 i = 0; i < MaxAsh; ++i)
		{
			AshPos.Add(AshCenter + FVector(FMath::FRandRange(-2000.f, 2000.f), FMath::FRandRange(-2000.f, 2000.f), FMath::FRandRange(-600.f, 1400.f)));
			AshVel.Add(FVector(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(-30.f, 30.f), -FMath::FRandRange(50.f, 110.f)));
			X.Add(FTransform(AshPos.Last()));
		}
		AshISM->AddInstances(X, false, false, false);
		for (int32 i = 0; i < MaxAsh; ++i)
		{
			const bool bEmber = (i % 23) == 0;
			const float Data[4] = { bEmber ? 1.f : AshColor.R, bEmber ? 0.3f : AshColor.G, bEmber ? 0.05f : AshColor.B, bEmber ? 4.f : 0.f };
			AshISM->SetCustomData(i, MakeArrayView(Data, 4), false);
		}
		AshISM->MarkRenderStateDirty();
	}
	// CLIMI: il colore (e la luce) delle particelle cambia col pianeta e col tempo
	if (!AppliedAshColor.Equals(AshColor, 0.03f) || FMath::Abs(AppliedAshGlow - AshGlow) > 0.05f)
	{
		AppliedAshColor = AshColor;
		AppliedAshGlow = AshGlow;
		for (int32 i = 0; i < MaxAsh; ++i)
		{
			const bool bEmber = (i % 23) == 0;
			const float Data[4] = { bEmber ? 1.f : AshColor.R, bEmber ? 0.3f : AshColor.G, bEmber ? 0.05f : AshColor.B, bEmber ? 4.f : AshGlow };
			AshISM->SetCustomData(i, MakeArrayView(Data, 4), false);
		}
		AshISM->MarkRenderStateDirty();
	}
	static TArray<FTransform> X;
	X.SetNum(MaxAsh);
	const int32 Live = FMath::Clamp(FMath::RoundToInt(MaxAsh * FMath::Min(AshDensity, 1.f)), 0, MaxAsh);
	// (Claude di Simo) dove cade poca cenere i posti spenti non si calcolano e non si mandano
	const int32 Todo = FMath::Max(Live, AshShown);
	AshShown = Live;
	if (UEyeHordeISM* H = Cast<UEyeHordeISM>(AshISM)) { H->LocalBox = FBox(AshCenter - FVector(2600.f, 2600.f, 1200.f), AshCenter + FVector(2600.f, 2600.f, 2000.f)); }
	if (Todo == 0) { return; }
	for (int32 i = 0; i < Todo; ++i)
	{
		FVector& P = AshPos[i];
		const float Ph = i * 0.37f + Time * 1.1f;
		P += (AshVel[i] * AshFall + AshWind + FVector(FMath::Sin(Ph) * 40.f, FMath::Cos(Ph * 1.3f) * 40.f, 0.f)) * Dt;
		FVector D = P - AshCenter;
		// si ricicla dentro una scatola attorno alla camera
		if (D.X > 2000.f) { P.X -= 4000.f; } else if (D.X < -2000.f) { P.X += 4000.f; }
		if (D.Y > 2000.f) { P.Y -= 4000.f; } else if (D.Y < -2000.f) { P.Y += 4000.f; }
		if (D.Z < -600.f) { P.Z += 2000.f; } else if (D.Z > 1400.f) { P.Z -= 2000.f; }
		const float S = (i < Live) ? ((i % 23) == 0 ? 0.025f : 0.04f + (i % 5) * 0.008f) * AshSize : 0.f;
		// Wind-swept flakes and elongated embers. Fade out at the camera and volume edges.
        const float NearFade=FMath::SmoothStep(45.f,260.f,float(D.Size()));
        const float EdgeFade=1.f-FMath::SmoothStep(1550.f,2000.f,float(FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))));
        const float Fine=S*NearFade*EdgeFade*(0.39f+0.14f*FMath::Sin(Ph*1.6f));
        const bool Spark=(i%23)==0;
        const FRotator Facing=Spark ? (AshVel[i]*AshFall+AshWind).Rotation() : FRotator(Ph*40.f,Ph*70.f,Ph*33.f);
        X[i]=FTransform(Facing,P,Spark ? FVector(Fine*3.4f,Fine*0.49f,Fine*0.49f) : FVector(Fine,Fine*0.62f,Fine*0.1f));
	}
	AshISM->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(X.GetData(), Todo), false, false, true);
}

void AEyeTerraFX::UpdateLights(float Dt)
{
	for (int32 i = 0; i < Lights.Num(); ++i)
	{
		if (LightLife[i] <= 0.f)
		{
			continue;
		}
		LightLife[i] -= Dt;
		const float T = FMath::Max(0.f, LightLife[i] / LightMaxLife[i]);
		Lights[i]->SetIntensity(LightPeak[i] * T * T);
		if (LightLife[i] <= 0.f)
		{
			Lights[i]->SetVisibility(false);
		}
	}
}

// (Claude di Manu) AL CHIUSO: le luci dei lampi non fanno ombra e il fumo passa i muri, quindi una cannonata allo scafo imbiancava le stanze
// di dentro e ci lasciava una nuvola. Con chi gioca al chiuso, quello che scoppia fuori resta fuori.
void AEyeTerraFX::UpdateShelter(float Dt)
{
	ShelterT -= Dt;
	if (ShelterT > 0.f) { return; }
	ShelterT = 0.15f;
	Shelter = nullptr;
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	if (!Me) { return; }
	const FVector Feet = Me->GetActorLocation();
	for (TActorIterator<AEyeSpacePirateShip> It(GetWorld()); It; ++It)
	{
		if (!It->IsCapital() || It->IsSinking() || !It->ContainsFeet(Feet) || It->LevelAt(Feet) >= FEyeDeckPlan::Roof) { continue; }
		const FVector C = It->ToShip(Feet);
		if (C.X > 0.f && C.X < FEyeDeckPlan::Len && C.Y > 0.f && C.Y < FEyeDeckPlan::Wid) { Shelter = *It; }
		return;
	}
}

float AEyeTerraFX::FromRooms(const FVector& Pos) const
{
	const FVector C = Shelter->ToShip(Pos);
	const double Top = FEyeDeckPlan::Floor(FEyeDeckPlan::Roof) - 1.;
	return 50.f * (float)FVector(FMath::Max3(-C.X, C.X - FEyeDeckPlan::Len, 0.), FMath::Max3(-C.Y, C.Y - FEyeDeckPlan::Wid, 0.), FMath::Max3(-C.Z, C.Z - Top, 0.)).Size();
}

bool AEyeTerraFX::ShutOut(const FVector& Pos, float Reach) const
{
	if (!Shelter.IsValid()) { return false; }
	const float Away = FromRooms(Pos);
	return Away > 0.f && Away < Reach;
}

void AEyeTerraFX::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Time += Dt;
	++FrameCount;
	StainsThisFrame = 0;
	UpdateShelter(Dt);
	EyeBlast::Tick(this, Dt);
	if (Shelter.IsValid()) { for (FEyeParticle& P : HazePool.Parts) { if (P.bAlive && P.Size.X > 700.f && FromRooms(P.Pos) < P.Size.X * 0.5f) { P.Life = 0.f; } } }   // la nuvola di fuori che si allarga
	AEyeVoxelWorld* World = AEyeVoxelWorld::Get(this);
	UpdatePool(Solid, SolidISM, Dt, World, AliveSolid);
	UpdatePool(Glow, GlowISM, Dt, World, AliveGlow);
	int32 AliveHalo = 0;
	UpdatePool(HaloPool, HaloISM, Dt, World, AliveHalo);
	AliveGlow += AliveHalo;
	int32 AliveHaze = 0;
	UpdatePool(HazePool, HazeISM, Dt, World, AliveHaze);
	int32 AliveDrop = 0;
	UpdatePool(DropPool, DropISM, Dt, World, AliveDrop);
	UpdateAsh(Dt);
	UpdateLights(Dt);
	// Tracce locali a costo limitato. La pioggia raffredda le braci e lascia vapore.
	if (!World || EmberBeds.IsEmpty()) { return; }
	for (int32 i=EmberBeds.Num()-1;i>=0;--i)
	{
		FEmberBed& Bed=EmberBeds[i];
		Bed.Remaining-=DeltaSeconds;
		if (Bed.Remaining<=0.f) { EmberBeds.RemoveAtSwap(i); continue; }
		Bed.Delay-=DeltaSeconds;
		if (Bed.Delay>0.f) { continue; }
		Bed.Delay=0.36f+0.12f*(i%4);
		if (FVector::DistSquared(Bed.At,AshCenter)>FMath::Square(16500.f)) { continue; }
		const float Rain=EyeClimate::Rain(this,EyeTerra::PlanetAtWorld(Bed.At.X));
		Bed.Remaining-=Rain*Bed.Delay*1.6f;
		const float Heat=FMath::Clamp(Bed.Remaining/Bed.Duration,0.f,1.f);
		const float Wind=FMath::Sin(Time*0.68f+i);
		const FVector Tip=Bed.At+FVector(Wind*Bed.Size*0.24f,0,20);
		Smoke(Tip,1,Bed.Size*(0.28f+0.34f*Heat),FMath::Lerp(FLinearColor(0.034f,0.026f,0.027f),FLinearColor(0.27f,0.31f,0.35f),Rain),3.6f,55.f+85.f*Heat);
		if (Heat>0.38f && Rain<0.82f)
		{
			Sparks(Tip,FVector::UpVector,3,FLinearColor(1.f,0.19f,0.018f),170.f+Heat*130.f);
			if (FVector::DistSquared(Tip,AshCenter)<FMath::Square(4200.f))
			{
				Flash(Tip+FVector(0,0,35),FLinearColor(1.f,0.18f,0.025f),4200.f*Heat*(1.f-Rain),Bed.Size*3.f,Bed.Delay*1.65f);
			}
		}
	}
}

// ----------------------------------------------------------------------
// Ricette
// ----------------------------------------------------------------------
static FVector RandCone(const FVector& Dir, float Spread)
{
	return (Dir.GetSafeNormal() + FMath::VRand() * Spread).GetSafeNormal();
}

void AEyeTerraFX::Debris(const FVector& Pos, const FLinearColor& Color, int32 Count, const FVector& BaseVel, float Speed, float Size)
{
	const int32 Extra = FVector::DistSquared(Pos,AshCenter)<FMath::Square(2800.f) ? FMath::Clamp((Count+1)/2,0,12) : 0;
	for (int32 i = 0; i < Count+Extra; ++i)
	{
		FEyeParticle P;
		P.Pos = Pos + FMath::VRand() * Size;
		P.Vel = BaseVel + FMath::VRand() * Speed * FMath::FRandRange(0.3f, 1.f) + FVector(0, 0, Speed * 0.4f);
		const float S = Size * (i<Count ? FMath::FRandRange(0.25f,0.6f) : FMath::FRandRange(0.11f,0.23f));
		P.Size = i < Count ? FVector(S) : FVector(S * FMath::FRandRange(0.8f, 1.7f), S * FMath::FRandRange(0.5f, 1.f), S * FMath::FRandRange(0.25f, 0.7f));   // i pezzi grossi sono i cubi del mondo, le schegge no
		P.Rot = FMath::VRand().ToOrientationQuat();
		P.Spin = FMath::VRand() * FMath::FRandRange(4.f, 14.f);
		P.Life = i<Count ? FMath::FRandRange(4.f,9.f) : FMath::FRandRange(0.8f,1.8f);
		P.Gravity = (float)EyeTerra::GravityAt(P.Pos.X);
		P.Color = Color * FMath::FRandRange(0.7f, 1.1f);
		P.Flags = Collide | Bounce;
		Spawn(P, false);
	}
}

void AEyeTerraFX::Blood(const FVector& Pos, const FVector& Dir, int32 Count, float Speed, float Spread, bool bDark)
{
	for (int32 i = 0; i < Count; ++i)
	{
		FEyeParticle P;
		P.Pos = Pos + FMath::VRand() * 4.f;
		P.Vel = RandCone(Dir, Spread) * Speed * FMath::FRandRange(0.25f, 1.1f);
		const float S = FMath::FRandRange(2.5f, 7.f);
		P.Size = FVector(S);
		P.Rot = FMath::VRand().ToOrientationQuat();
		P.Spin = FMath::VRand() * 8.f;
		P.Life = FMath::FRandRange(2.f, 4.f);
		P.Gravity = (float)EyeTerra::GravityAt(P.Pos.X);
		P.Drag = 0.4f;
		P.Color = bDark ? FLinearColor(0.012f, 0.01f, 0.008f) : FLinearColor(0.18f, 0.0f, 0.005f) * FMath::FRandRange(0.6f, 1.2f);
		P.Size = FVector(S * FMath::FRandRange(1.f, 2.6f), S * 0.8f, S * 0.8f);   // gocce allungate dalla corsa
		P.Flags = Collide | Stain | AlignVel | EyeFX::Drop;
		Spawn(P, false);
	}
}

void AEyeTerraFX::Gib(const FVector& Pos, const FVector& Vel, const FVector& Size, const FLinearColor& Color, const FQuat& Rot, float Life)
{
	FEyeParticle P;
	P.Pos = Pos;
	P.Vel = Vel;
	P.Size = Size;
	P.Rot = Rot;
	P.Spin = FMath::VRand() * FMath::FRandRange(3.f, 10.f);
	P.Life = Life;
	P.Gravity = (float)EyeTerra::GravityAt(P.Pos.X);
	P.Color = Color;
	P.Flags = Collide | Bounce;
	Spawn(P, false);
	// Una scia di sangue dal pezzo
	Blood(Pos, Vel.GetSafeNormal(), 5, Vel.Size() * 0.6f, 0.4f);
}

void AEyeTerraFX::Petals(const FVector& Pos, int32 Count, const FLinearColor& Color)
{
	for (int32 i = 0; i < Count; ++i)
	{
		FEyeParticle P;
		P.Pos = Pos + FMath::VRand() * 12.f;
		P.Vel = FMath::VRand() * FMath::FRandRange(150.f, 600.f) + FVector(0, 0, 250.f);
		P.Size = FVector(FMath::FRandRange(9.f, 16.f), FMath::FRandRange(3.f, 5.f), 0.8f);
		P.Rot = FMath::VRand().ToOrientationQuat();
		P.Spin = FMath::VRand() * FMath::FRandRange(2.f, 6.f);
		P.Life = FMath::FRandRange(5.f, 10.f);
		P.Gravity = 160.f;
		P.Drag = 1.6f;
		P.Color = Color * FMath::FRandRange(0.8f, 1.05f);
		P.Flags = Collide | Bounce | Flutter;
		Spawn(P, false);
	}
}

void AEyeTerraFX::Sparks(const FVector& Pos, const FVector& Dir, int32 Count, const FLinearColor& Color, float Speed)
{
	for (int32 i = 0; i < Count; ++i)
	{
		FEyeParticle P;
		P.Pos = Pos;
		P.Vel = RandCone(Dir, 0.8f) * Speed * FMath::FRandRange(0.3f, 1.2f);
		P.Size = FVector(FMath::FRandRange(6.f, 14.f), 1.2f, 1.2f);
		P.Life = FMath::FRandRange(0.15f, 0.5f);
		P.Gravity = (float)EyeTerra::GravityAt(P.Pos.X);
		P.Color = Color;
		P.Emissive = 30.f;
		P.Flags = AlignVel | Shrink | Collide | Bounce | Fade | EyeFX::Streak;
		Spawn(P, true);
	}
}

void AEyeTerraFX::Smoke(const FVector& Pos, int32 Count, float Size, const FLinearColor& Color, float Life, float Rise)
{
	if (ShutOut(Pos, Size * 2.f + 300.f) || (Size > 450.f && Shelter.IsValid() && FromRooms(Pos) <= 0.f)) { return; }
	// (Claude di Manu) ogni sbuffo e' una nuvola di cubetti pieni (Tools/build_smoke_material.py): ne bastano pochi, ben sparsi
	for (int32 i = 0; i < Count; ++i)
	{
		FEyeParticle P;
		P.Pos = Pos + FMath::VRand() * Size * FMath::FRandRange(0.1f, 0.8f);
		P.Vel = FMath::VRand() * Rise * 0.55f + FVector(0, 0, Rise * FMath::FRandRange(0.7f, 1.3f));
		P.Size = FVector(Size * FMath::FRandRange(0.45f, 0.95f));
		P.Life = Life * FMath::FRandRange(0.7f, 1.2f);
		P.Gravity = 0.f;
		P.Drag = 0.5f;
		P.Color = Color * FMath::FRandRange(0.8f, 1.2f);
		P.Emissive = (Color.R + Color.G + Color.B) < 0.3f ? 0.5f : 0.38f;
		P.Flags = EyeFX::Haze;
		Spawn(P, false);
	}
}

void AEyeTerraFX::Tracer(const FVector& From, const FVector& To, const FLinearColor& Color, float Speed, float Width)
{
	const FVector D = To - From;
	const float Len = D.Size();
	if (Len < 1.f)
	{
		return;
	}
	EyeBlast::Whizz(this, From, To, Speed, Width >= 9.f);   // (Claude di Manu) se ti sfiora, fischia
	FEyeParticle P;
	P.Pos = From + D / Len * FMath::Min(150.f, Len * 0.5f);
	P.Vel = D / Len * Speed;
	// (Claude di Manu) era una sbarra sola, larga e bianca: ora una testa corta e rovente e dietro una scia sottile del suo colore
	const float L = FMath::Min(Len, 260.f);
	const FVector Dir = D / Len;
	const float Top = FMath::Max3(Color.R, Color.G, FMath::Max(Color.B, 0.01f));
	const FLinearColor Pure(FMath::Square(Color.R / Top), FMath::Square(Color.G / Top), FMath::Square(Color.B / Top));
	P.Life = FMath::Max(0.02f, (Len - 150.f) / Speed);
	P.Gravity = 0.f;
	P.Flags = AlignVel;
	P.Size = FVector(L * 0.24f, Width * 0.62f, Width * 0.62f);
	P.Color = FMath::Lerp(Pure, FLinearColor::White, 0.35f);
	P.Emissive = 12.f;
	Spawn(P, true);
	if (Len > 200.f)
	{
		P.Pos -= Dir * L * 0.52f;
		P.Size = FVector(L * 0.8f, Width * 0.30f, Width * 0.30f);
		P.Color = Pure;
		P.Emissive = 5.f;
		Spawn(P, true);
	}
}

void AEyeTerraFX::Casing(const FVector& Pos, const FVector& Vel, bool bShell)
{
	FEyeParticle P;
	P.Pos = Pos;
	P.Vel = Vel;
	P.Size = bShell ? FVector(6.f, 2.4f, 2.4f) : FVector(3.f, 1.f, 1.f);
	P.Rot = FMath::VRand().ToOrientationQuat();
	P.Spin = FMath::VRand() * 18.f;
	P.Life = 12.f;
	P.Gravity = (float)EyeTerra::GravityAt(P.Pos.X);
	P.Color = bShell ? FLinearColor(0.45f, 0.02f, 0.01f) : FLinearColor(0.6f, 0.4f, 0.1f);
	P.Flags = Collide | Bounce | EyeFX::Drop;
	Spawn(P, false);
}

void AEyeTerraFX::Fireball(const FVector& Pos, float Radius)
{
	if (ShutOut(Pos, Radius * 2.5f) || (Radius > 450.f && Shelter.IsValid() && FromRooms(Pos) <= 0.f)) { return; }   // (lo scoppio di dentro e' piccolo)
	EyeBlast::Boom(this, Pos, Radius);   // (Claude di Manu) la terra che schizza, le orecchie, la testa
	// (Claude di Manu) LA PALLA DI FUOCO: sbuffi roventi che si gonfiano di scatto, salgono, si raffreddano e diventano fumo nero;
	// attorno, cubetti accesi che schizzano via
	for (int32 i = 0; i < 15; ++i)
	{
		FEyeParticle P;
		const FVector D = (FMath::VRand() + FVector(0, 0, 0.35f)).GetSafeNormal();
		const float K = FMath::FRandRange(0.15f, 1.f);
		P.Pos = Pos + D * Radius * 0.35f * K;
		P.Vel = D * Radius * 2.0f * K + FVector(0, 0, Radius * 0.55f);
		P.Size = FVector(Radius * FMath::Lerp(1.15f, 0.62f, K) * FMath::FRandRange(0.8f, 1.2f));   // grossi al cuore, piccoli fuori: una nuvola sola
		P.Life = FMath::FRandRange(1.4f, 4.f) * (FVector::DistSquared(Pos, AshCenter) < FMath::Square(1600.f) ? 0.62f : 1.f);   // addosso: il fumo se ne va prima, si deve tornare a vedere
		P.Gravity = -Radius * 0.12f;
		P.Drag = 2.3f;
		P.Color = FLinearColor(0.52f, 0.485f, 0.45f) * FMath::FRandRange(0.45f, 1.25f);
		P.Emissive = 0.55f;
		P.Heat = FMath::FRandRange(0.8f, 1.f);
		P.Flags = EyeFX::Haze;
		Spawn(P, false);
	}
	for (int32 i = 0; i < 22; ++i)
	{
		FEyeParticle P;
		const FVector D = (FMath::VRand() + FVector(0, 0, 0.5f)).GetSafeNormal();
		P.Pos = Pos + D * Radius * 0.3f;
		P.Vel = D * Radius * FMath::FRandRange(2.f, 6.f);
		P.Size = FVector(1.f, 0.6f, 0.45f) * FMath::Clamp(Radius * FMath::FRandRange(0.012f, 0.045f), 2.f, 26.f);
		P.Rot = FMath::VRand().ToOrientationQuat();
		P.Spin = FMath::VRand() * 9.f;
		P.Life = FMath::FRandRange(0.5f, 1.4f);
		P.Gravity = 700.f;
		P.Drag = 0.9f;
		P.Color = FLinearColor(1.f, 0.42f, 0.08f);
		P.Emissive = 14.f;
		P.Flags = Fade | EyeFX::Incandescent;
		Spawn(P, true);
	}
	Sparks(Pos, FVector::UpVector, 30, FLinearColor(1.f, 0.6f, 0.2f), 2200.f);
	Flash(Pos+FVector(0,0,100),FLinearColor(1.f,0.42f,0.12f),FMath::Clamp(Radius*1500.f,85000.f,660000.f),Radius*8.f,0.56f);
	if (Radius<145.f || FVector::DistSquared(Pos,AshCenter)>FMath::Square(16500.f)) { return; }
	if (AEyeVoxelWorld* W=AEyeVoxelWorld::Get(this))
	{
		const float Z=W->GroundZ(Pos);
		if (FMath::Abs(Pos.Z-Z)>Radius*1.4f || Z<EyeTerra::WaterLevel*EyeTerra::VoxelSize) { return; }
		const FVector At(Pos.X,Pos.Y,Z+12.f);
		// Onda radiale aderente al terreno, solo vicino all'osservatore.
		for (int32 J=0; J<12; ++J)
		{
			const float Angle = J*2.f*PI/12.f;
			const FVector Axis(FMath::Cos(Angle),FMath::Sin(Angle),0.f);
			FEyeParticle Dust;
			Dust.Pos = At+Axis*Radius*0.38f;
			Dust.Vel = Axis*FMath::Min(1450.f,Radius*3.8f)+FVector(0,0,45);
			Dust.Size = FVector(0.3f+0.05f*(J%4))*FMath::Min(420.f,Radius);
			Dust.Life = 1.5f+0.2f*(J%3);
			Dust.Drag = 2.8f;
			Dust.Gravity = 0.f;
			Dust.Color = FLinearColor(0.62f,0.55f,0.46f);
			Dust.Emissive = 0.34f;
			Dust.Flags = EyeFX::Haze;
			Spawn(Dust,false);
		}
		const float Life=FMath::Clamp(Radius*0.087f,14.f,48.f);
		for (FEmberBed& Bed : EmberBeds)
		{
			if (FVector::DistSquared(At,Bed.At)<FMath::Square(220.f))
			{
				Bed.Remaining=Bed.Duration=FMath::Max(Bed.Duration,Life);
				Bed.At=At;
				return;
			}
		}
		if (EmberBeds.Num()>=12) { EmberBeds.RemoveAt(0); }
		EmberBeds.Add(FEmberBed{At,Life,Life,FMath::Min(Radius,420.f),0.38f});
	}
}

void AEyeTerraFX::Flash(const FVector& Pos, const FLinearColor& Color, float Intensity, float Radius, float Life)
{
	if (ShutOut(Pos, Radius)) { return; }
	if (Lights.Num() == 0)
	{
		for (int32 i = 0; i < 10; ++i)
		{
			UPointLightComponent* L = NewObject<UPointLightComponent>(this);
			L->SetupAttachment(RootComponent);
			L->SetMobility(EComponentMobility::Movable);
			L->SetCastShadows(false);
			L->SetVisibility(false);
			L->bUseInverseSquaredFalloff = true;
			L->RegisterComponent();
			Lights.Add(L);
			LightLife.Add(0.f);
			LightMaxLife.Add(1.f);
			LightPeak.Add(0.f);
		}
	}
	const int32 i = LightCursor;
	LightCursor = (LightCursor + 1) % Lights.Num();
	UPointLightComponent* L = Lights[i];
	L->SetWorldLocation(Pos);
	L->SetLightColor(Color);
	L->SetAttenuationRadius(Radius);
	L->SetSourceRadius(FMath::Clamp(Radius*0.034f,2.f,105.f));
	// (Claude di Manu) le esplosioni vicine buttano ombre vere (le scintille e gli spari piccoli no: sono troppi)
	// coi raggi (MegaLights) costano quasi niente: allora anche gli spari
	const bool bShade = (AEyeLamps::AllShadows() ? Radius >= 350.f : (Radius >= 1500.f && Life >= 0.12f)) && FVector::DistSquared(Pos, AshCenter) < FMath::Square(6500.f);
	if (L->CastShadows != bShade) { L->SetCastShadows(bShade); }
	L->SetVolumetricScatteringIntensity(Intensity>80000.f ? 0.32f : 0.08f);
	// (Claude di Manu) DUE SCALE. Meta' dei lampi del gioco (nucleo, caserme, cannoni, mostri: 4..60) erano scritti nella scala vecchia: con la
	// luce "fisica" valevano zero e non si vedevano. E gli scoppi (85000..660000), a due metri da un muro, lo facevano diventare bianco. Tutti e
	// due adesso hanno una luce larga e uguale (niente punto accecante): tanti lux al centro, che calano fino al bordo. Il sole ne fa 6.5
	const bool bOld = Intensity < 200.f, bBig = Intensity > 60000.f && Radius > 500.f, bWide = (bOld || bBig) && AEyeTerraDirector::Get(this);
	if (L->bUseInverseSquaredFalloff == bWide) { L->SetUseInverseSquaredFalloff(!bWide); }
	if (bWide)
	{
		L->SetLightFalloffExponent(bBig ? 3.2f : 2.4f);
		Intensity = bBig ? 9.f + 15.f * FMath::Min(1.f, Intensity / 660000.f) : FMath::Min(24.f, Intensity * 0.55f);
		if (bBig) { L->SetVolumetricScatteringIntensity(0.6f); }
	}
	L->SetIntensity(Intensity);
	L->SetVisibility(true);
	LightLife[i] = Life;
	LightMaxLife[i] = Life;
	LightPeak[i] = Intensity;
}

void AEyeTerraFX::Beam(const FVector& From, const FVector& To, const FLinearColor& Color, float Width, float Life)
{
	const FVector D = To - From;
	const float Len = D.Size();
	if (Len < 1.f)
	{
		return;
	}
	// (Claude di Manu) un raggio largo che ti arriva addosso era una lama bianca su tutto lo schermo: vicino agli occhi si fa a pezzi e si assottiglia
	const float Close = FVector::Dist(FMath::ClosestPointOnSegment(AshCenter, From, To), AshCenter);
	if (Width > 24.f && Close < Width * 5.f && Len > 200.f)
	{
		const FVector Dir = D / Len;
		for (float A = 0.f; A < Len;)
		{
			const float Far = FVector::Dist(From + Dir * A, AshCenter), Step = FMath::Min(Len - A, FMath::Max(60.f, Far * 0.35f));
			const FVector Mid = From + Dir * (A + Step * 0.5f);
			const float W = FMath::Min(Width, FMath::Max(2.f, (FVector::Dist(Mid, AshCenter) - Step * 0.4f) * 0.11f));
			A += Step;
			if (Far < 70.f) { continue; }
			FEyeParticle P;
			P.Pos = Mid;
			P.Size = FVector(Step, W * 0.55f, W * 0.55f);
			P.Rot = FRotationMatrix::MakeFromX(Dir).ToQuat();
			P.Life = Life;
			P.Gravity = 0.f;
			P.Color = FMath::Lerp(Color, FLinearColor::White, 0.12f);
			P.Emissive = 9.f;
			P.Flags = Fade;
			Spawn(P, true);
		}
		return;
	}
	FEyeParticle P;
	P.Pos = (From + To) * 0.5f;
	P.Vel = FVector::ZeroVector;
	P.Size = FVector(Len, Width * 0.55f, Width * 0.55f);
	P.Rot = FRotationMatrix::MakeFromX(D / Len).ToQuat();
	P.Life = Life;
	P.Gravity = 0.f;
	P.Color = FMath::Lerp(Color, FLinearColor::White, 0.12f);
	P.Emissive = 9.f;   // (Claude di Manu) a 25 diventava una sbarra bianca: cosi' resta del suo colore
	P.Flags = Fade;
	Spawn(P, true);
}

void AEyeTerraFX::WaterJet(const FVector& From, const FVector& To, const FVector& Normal, bool bHit, float Width, float Dt)
{
	const FVector D = To - From;
	const float Len = D.Size();
	if (Len < 50.f) { return; }
	const FVector Dir = D / Len;
	const float Speed = 6200.f;
	auto Some = [Dt](float PerSecond) { const float N = PerSecond * FMath::Min(Dt, 0.05f); return FMath::FloorToInt(N) + (FMath::FRand() < FMath::Frac(N) ? 1 : 0); };
	for (int32 i = Some(95.f); i > 0; --i)   // l'acqua polverizzata: stretta alla gola, larga in fondo
	{
		FEyeParticle P;
		P.Pos = From + Dir * FMath::FRandRange(0.f, Speed * Dt);
		P.Vel = Dir * Speed * FMath::FRandRange(0.85f, 1.1f) + FMath::VRand() * 260.f;
		P.Size = FVector(Width * FMath::FRandRange(0.7f, 1.25f));
		P.Life = FMath::Clamp(Len / Speed, 0.15f, 2.f) * FMath::FRandRange(0.85f, 1.05f);
		P.Gravity = 160.f;
		P.Color = FLinearColor(0.62f, 0.78f, 0.84f) * FMath::FRandRange(0.85f, 1.15f);
		P.Emissive = 0.55f;
		P.Flags = EyeFX::Haze;
		Spawn(P, false);
	}
	for (int32 i = Some(150.f); i > 0; --i)   // le gocce pesanti che si staccano e cadono
	{
		FEyeParticle P;
		P.Pos = From + D * FMath::FRand() * 0.8f + FMath::VRand() * Width * 0.3f;
		P.Vel = Dir * Speed * FMath::FRandRange(0.35f, 0.9f) + FMath::VRand() * 420.f;
		P.Size = FVector(FMath::FRandRange(5.f, 15.f));
		P.Life = FMath::FRandRange(0.5f, 1.3f);
		P.Gravity = 1400.f;
		P.Color = FLinearColor(0.45f, 0.62f, 0.70f);
		P.Flags = Collide | AlignVel | Shrink | EyeFX::Drop;
		Spawn(P, false);
	}
	if (!bHit) { return; }
	const FVector Back = (Dir - Normal * 2.f * FVector::DotProduct(Dir, Normal)).GetSafeNormal();
	for (int32 i = Some(26.f); i > 0; --i)
	{
		FEyeParticle P;
		P.Pos = To + Normal * Width * 0.4f + FMath::VRand() * Width * 0.6f;
		P.Vel = Back * FMath::FRandRange(300.f, 1100.f) + Normal * FMath::FRandRange(200.f, 700.f) + FMath::VRand() * 300.f;
		P.Size = FVector(Width * FMath::FRandRange(1.2f, 2.3f));
		P.Life = FMath::FRandRange(0.5f, 1.1f);
		P.Gravity = 300.f;
		P.Drag = 1.2f;
		P.Color = FLinearColor(0.68f, 0.80f, 0.85f);
		P.Emissive = 0.42f;
		P.Flags = EyeFX::Haze;
		Spawn(P, false);
	}
	for (int32 i = Some(90.f); i > 0; --i)
	{
		FEyeParticle P;
		P.Pos = To + Normal * 20.f;
		P.Vel = (Back * 0.6f + Normal * 0.7f + FMath::VRand() * 0.8f) * FMath::FRandRange(400.f, 1500.f);
		P.Size = FVector(FMath::FRandRange(5.f, 13.f));
		P.Life = FMath::FRandRange(0.6f, 1.4f);
		P.Gravity = 1400.f;
		P.Color = FLinearColor(0.45f, 0.62f, 0.70f);
		P.Flags = Collide | AlignVel | Shrink | EyeFX::Drop;
		Spawn(P, false);
	}
}

void AEyeTerraFX::Lance(const FVector& From, const FVector& To, const FLinearColor& Color, float Width, float Life)
{
	const FVector D = To - From;
	const float Len = D.Size();
	if (Len < 1.f) { return; }
	const FVector Dir = D / Len;
	const FQuat Q = FRotationMatrix::MakeFromX(Dir).ToQuat();
	// (vicinissimo agli occhi si assottiglia: un raggio che cade a un metro riempiva mezzo schermo di bianco)
	auto WideAt = [&](const FVector& P) { const float Far = FVector::Dist(P, AshCenter); return FMath::Min(Width * FMath::Clamp(Far / 30000.f, 0.08f, 1.f), FMath::Max(3.f, Far * 0.12f)); };
	auto Indoors = [&](const FVector& P, float R) { return Shelter.IsValid() && FromRooms(P) < R; };   // (sparano da fuori: nelle stanze non passano)
	// il filo: a pezzi, ognuno largo quanto basta per la sua distanza
	const int32 Segs = FMath::Clamp(FMath::CeilToInt(Len / 2500.f), 3, 28);
	const float Step = Len / Segs;
	for (int32 i = 0; i < Segs; ++i)
	{
		const FVector A = From + Dir * Step * i, B = A + Dir * Step, Mid = (A + B) * 0.5f;
		const float W = WideAt(FMath::ClosestPointOnSegment(AshCenter, A, B));
		if (Indoors(A, W) || Indoors(Mid, W) || Indoors(B, W)) { continue; }
		FEyeParticle P;
		P.Pos = Mid;
		P.Size = FVector(Step, W * 0.26f, W * 0.26f);
		P.Rot = Q;
		P.Life = Life;
		P.Gravity = 0.f;
		P.Color = FMath::Lerp(Color, FLinearColor::White, 0.3f);
		P.Emissive = 5.f;
		P.Flags = Fade;
		Spawn(P, true);
	}
	// i cubetti in giro attorno al filo, che corrono verso il bersaglio
	const int32 Num = FMath::Clamp(FMath::CeilToInt(Len / 900.f), 16, 72);
	const float Turn = FMath::FRandRange(0.f, 2.f * PI);
	for (int32 i = 0; i < Num; ++i)
	{
		const FVector At = From + D * ((i + FMath::FRand()) / Num);
		const float W = WideAt(At);
		if (Indoors(At, W)) { continue; }
		const float Ang = Turn + i * 0.85f;
		const FVector Out = Q.RotateVector(FVector(0.f, FMath::Cos(Ang), FMath::Sin(Ang)));
		FEyeParticle P;
		P.Pos = At + Out * W * 0.4f;
		P.Vel = Dir * FMath::Min(9000.f, Len * 0.2f) + Out * W * 0.7f;
		P.Size = FVector(W * FMath::FRandRange(0.09f, 0.22f));
		P.Rot = Q;
		P.Spin = FMath::VRand() * 5.f;
		P.Life = Life * FMath::FRandRange(0.8f, 1.9f);
		P.Gravity = 0.f;
		P.Drag = 1.5f;
		P.Color = Color;
		P.Emissive = 3.f;
		P.Flags = Fade | Shrink;
		Spawn(P, true);
	}
}

void AEyeTerraFX::Shell(const FVector& From, const FVector& To, const FLinearColor& Color, float Speed, float Width)
{
	const FVector D = To - From;
	const float Len = D.Size();
	if (Len < 1.f) { return; }
	EyeBlast::Whizz(this, From, To, Speed, true);
	const FVector Dir = D / Len;
	const FQuat Q = FRotationMatrix::MakeFromX(Dir).ToQuat();
	const float Far = FVector::Dist(FMath::ClosestPointOnSegment(AshCenter, From, To), AshCenter);
	const float W = FMath::Min(Width * FMath::Clamp(Far / 30000.f, 0.12f, 1.f), FMath::Max(6.f, Far * 0.2f));
	for (int32 i = 0; i < 9; ++i)
	{
		const float Back = i == 0 ? 0.f : FMath::FRandRange(0.5f, 4.5f) * W;
		FEyeParticle P;
		P.Pos = From - Dir * Back + (i == 0 ? FVector::ZeroVector : Q.RotateVector(FVector(0.f, FMath::FRandRange(-0.4f, 0.4f), FMath::FRandRange(-0.4f, 0.4f)) * W));
		P.Vel = Dir * Speed;
		P.Size = FVector(i == 0 ? W * 0.7f : W * FMath::FRandRange(0.16f, 0.4f));
		P.Rot = Q;
		P.Spin = FMath::VRand() * 6.f;
		P.Life = FMath::Max(0.02f, (Len + Back) / Speed);
		P.Gravity = 0.f;
		P.Color = i == 0 ? FMath::Lerp(Color, FLinearColor(1.f, 0.85f, 0.5f), 0.4f) : Color;
		P.Emissive = i == 0 ? 7.f : 4.f;
		Spawn(P, true);
	}
}

void AEyeTerraFX::LightShards(const FVector& Pos, int32 Count, const FLinearColor& Color, float Speed)
{
	for (int32 i = 0; i < Count; ++i)
	{
		FEyeParticle P;
		P.Pos = Pos + FMath::VRand() * 30.f;
		P.Vel = FMath::VRand() * Speed * FMath::FRandRange(0.3f, 1.f);
		const float S = FMath::FRandRange(6.f, 22.f);
		P.Size = FVector(S, S * 0.3f, S * 0.12f);   // schegge sottili, non dadi
		P.Rot = FMath::VRand().ToOrientationQuat();
		P.Spin = FMath::VRand() * 6.f;
		P.Life = FMath::FRandRange(1.5f, 3.5f);
		P.Gravity = 300.f;
		P.Drag = 0.8f;
		P.Color = Color;
		P.Emissive = 15.f;
		P.Flags = Fade | Shrink | Collide | Bounce;
		Spawn(P, true);
	}
}
