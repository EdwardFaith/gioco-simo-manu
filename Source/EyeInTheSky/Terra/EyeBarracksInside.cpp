// EYE IN THE SKY - (Claude di Manu) L'ARREDO DELLE CASERME: brande, armerie, mense, infermerie, troni, lampadari.
//
// I mobili stanno nel progetto (EyeBase::FPlan::Props) e sono modelli a cubetti (Tools/arredi_blender.py, SM_ARR_*). Li disegna
// ogni computer per conto suo, solo vicino a chi gioca: una fila di copie per modello. Sono solidi, fanno da riparo e si rompono
// coi colpi e con le esplosioni; se il pavimento sotto (o il soffitto a cui sono appesi) se ne va, cadono in pezzi. Rasa al suolo
// la caserma non ne resta nessuno; ricostruita, tornano tutti.
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeCubes.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Terra/EyeSfx.h"

using namespace EyeConquest;

namespace
{
	constexpr float InShow = 8000.f, InHide = 10000.f;   // da quanto lontano (dal centro) si arreda e si disfa
	constexpr int32 NumLights = 8;

	/** Quanto regge un mobile (danno) e di che colore sono i pezzi. */
	float Tough(uint8 K)
	{
		switch (K)
		{
		case EyeBase::Banner: case EyeBase::LampPost: return 25.f;
		case EyeBase::Barrel: case EyeBase::Crates: case EyeBase::Sofa: case EyeBase::MedBed: return 60.f;
		case EyeBase::Idol: case EyeBase::MapTable: case EyeBase::Kitchen: return 200.f;
		case EyeBase::Eggs: case EyeBase::Cocoon: case EyeBase::Candles: case EyeBase::Censer: return 45.f;
		case EyeBase::Queen: case EyeBase::Altar: case EyeBase::Cradle: case EyeBase::Welder: case EyeBase::Engine: return 240.f;
		default: return 110.f;
		}
	}
	const FLinearColor Chips[4] = { FLinearColor(0.10f, 0.09f, 0.10f), FLinearColor(0.55f, 0.42f, 0.22f), FLinearColor(0.34f, 0.32f, 0.20f), FLinearColor(0.30f, 0.17f, 0.09f) };
	const FLinearColor Glow[4] = { FLinearColor(1.f, 0.66f, 0.46f), FLinearColor(1.f, 0.91f, 0.78f), FLinearColor(0.93f, 1.f, 0.76f), FLinearColor(1.f, 0.74f, 0.42f) };
	const float Lumen[4] = { 12000.f, 6500.f, 11000.f, 26000.f };   // (costruzioni) il marmo chiaro del tempio abbagliava, e il nido sta in penombra
	bool Hangs(uint8 K) { return K == EyeBase::Banner || K == EyeBase::Chandelier || K == EyeBase::Cocoon || K == EyeBase::Censer || K == EyeBase::Engine; }
	bool Soft(uint8 K) { return K == EyeBase::Banner || K == EyeBase::Chandelier; }   // ci si passa attraverso
	bool Alive(uint8 K) { return K >= EyeBase::Eggs && K <= EyeBase::Nest; }
	constexpr int32 KeyOf = 64;   // le file di copie: stile * 64 + mobile
	uint8 LightTone[NumLights] = {};
	int32 LightsOn = 0;
	const FLinearColor Goo(0.10f, 0.42f, 0.05f);
	/** Com'e' fatto dentro: le uova di bava che brilla, l'oro e il legno pieni, le macchine di ferro con la brace dei cavi. */
	FLinearColor InsideOf(uint8 K, uint8 Style) { return Alive(K) ? Goo : (Style == 0 ? FLinearColor(0.10f, 0.075f, 0.07f) : (Style == 1 ? FLinearColor(0.36f, 0.27f, 0.16f) : (Style == 2 ? FLinearColor(0.22f, 0.17f, 0.10f) : FLinearColor(0.20f, 0.12f, 0.07f)))); }
	float GlowOf(uint8 K) { return Alive(K) ? 1.1f : (K >= EyeBase::Bench && K <= EyeBase::Charger ? 0.35f : 0.f); }
	const EyeCubes::FModel& CubesOf(const UStaticMesh* SM, uint8 K, uint8 Style) { return EyeCubes::Of(SM, InsideOf(K, Style), GlowOf(K), Hangs(K)); }
}

void AEyeWar::UpdateFurnish(float Dt, AEyeSurvivor* Me)
{
	const FLayout* L = EyeConquest::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !W || !Me) { return; }
	const FVector View = Me->GetActorLocation();
	FurnishT -= Dt;
	if (FurnishT <= 0.f)
	{
		FurnishT = 0.33f;
		const TArray<EyeBase::FSite>& Sites = EyeBase::Sites(W->GetGen());
		// --- quali caserme sono arredate ---
		for (const TPair<int32, FBarracksVis>& It : BarracksVis)
		{
			const int32 p = It.Key;
			if (!Sites.IsValidIndex(p) || !L->Points.IsValidIndex(p)) { continue; }
			const EyeBase::FState St = EyeBase::StateOf(Sites[p], p);
			const int32 Want = St.bRazed ? -1 : St.Style;
			const float D = FVector::Dist2D(L->Points[p].BarracksFeet(), View);
			const int32* Have = FurnishOf.Find(p);
			if (Have && (D > InHide || *Have != Want))
			{
				const bool bFell = D < InHide && Want < 0;
				for (int32 i = Furnish.Num() - 1; i >= 0; --i)
				{
					if (Furnish[i].Point != p) { continue; }
					if (bFell && Furnish[i].bOn && FMath::FRand() < 0.3f) { BreakFurnish(i, false); }
					if (UEyeBlockMesh* B = Furnish[i].Body.Get()) { B->DestroyComponent(); }
					Furnish.RemoveAtSwap(i, EAllowShrinking::No);
				}
				FurnishOf.Remove(p);
				Have = nullptr;
				bFurnishDirty = true;
			}
			if (Have || Want < 0 || D > InShow || !W->IsGeneratedAt(L->Points[p].BarracksFeet())) { continue; }
			FurnishOf.Add(p, Want);
			bFurnishDirty = true;
			const EyeBase::FSite& Si = Sites[p];
			for (const EyeBase::FProp& Pr : EyeBase::Plan(Want, Si.Size).Props)
			{
				FFurnish& F = Furnish.AddDefaulted_GetRef();
				F.Point = p;
				F.Kind = Pr.Kind;
				F.Style = (uint8)Want;
				F.HP = Tough(Pr.Kind);
				const float Yaw = Pr.Yaw + Si.Yaw();
				F.X = FTransform(FRotator(0.f, Yaw, 0.f), Si.ToWorldPos(Pr.At));
				// la scatola (i mobili storti: quella che li contiene)
				const FVector3f S = EyeBase::PropSize(Pr.Kind) * EyeTerra::VoxelSize;
				const float C = FMath::Abs(FMath::Cos(FMath::DegreesToRadians(Yaw))), N = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Yaw)));
				const FVector E((S.X * C + S.Y * N) * 0.92f, (S.X * N + S.Y * C) * 0.92f, 0.f);
				const FVector At = F.X.GetLocation();
				const bool bHang = Hangs(Pr.Kind);
				F.Box = FBox(At - E - FVector(0.f, 0.f, bHang ? S.Z : 0.f), At + E + FVector(0.f, 0.f, bHang ? 0.f : S.Z));
				// a cosa e' attaccato: il pavimento sotto, il muro dietro (stendardi), il soffitto (lampadari)
				const FVector Hold = Pr.Kind == EyeBase::Banner ? At - F.X.GetUnitAxis(EAxis::X) * 32.f - FVector(0.f, 0.f, 20.f) : At + FVector(0.f, 0.f, bHang ? 20.f : -20.f);
				F.Hold = AEyeVoxelWorld::ToVoxel(Hold);
				F.bOn = W->IsSolid(F.Hold);
			}
		}
		// --- quello che ha perso l'appoggio cade; una caserma di nuovo intera riprende i suoi mobili ---
		int32 Falls = 0;
		TMap<int32, bool> Whole;
		for (int32 i = 0; i < Furnish.Num(); ++i)
		{
			FFurnish& F = Furnish[i];
			if (F.bOn)
			{
				if (!W->IsSolid(F.Hold) && Falls < 12) { BreakFurnish(i, Falls < 4); ++Falls; }
				continue;
			}
			bool* Wh = Whole.Find(F.Point);
			if (!Wh)
			{
				const int32 HP = BarracksHP(this, F.Point);
				int32& Was = FurnishHP.FindOrAdd(F.Point, HP);
				Wh = &Whole.Add(F.Point, HP >= 100 && Was < 100);
				Was = HP;
			}
			if (*Wh && W->IsSolid(F.Hold))
			{
				const FVector3f S = EyeBase::PropSize(F.Kind) * EyeTerra::VoxelSize;
				const FVector At = F.X.GetLocation();
				F.Box = F.Box + At; F.Box = F.Box + (At + FVector(0.f, 0.f, Hangs(F.Kind) ? -S.Z : S.Z)); F.bOn = true; F.HP = Tough(F.Kind); bFurnishDirty = true;
			}
		}
		// i cubetti dei modelli arredati si preparano prima dei colpi, uno alla volta
		for (const TPair<int32, UInstancedStaticMeshComponent*>& It : FurnishISM)
		{
			if (!It.Value || EyeCubes::Known(It.Value->GetStaticMesh())) { continue; }
			CubesOf(It.Value->GetStaticMesh(), (uint8)(It.Key % KeyOf), (uint8)(It.Key / KeyOf));
			break;
		}
		// --- le luci: le piu' vicine a chi guarda, solo quando e' dentro o sulla porta ---
		TArray<TPair<float, FVector>, TInlineAllocator<32>> Near;
		TArray<uint8, TInlineAllocator<32>> Tone;
		for (const TPair<int32, int32>& It : FurnishOf)
		{
			const EyeBase::FSite& Si = Sites[It.Key];
			if (FVector::Dist2D(L->Points[It.Key].BarracksFeet(), View) > 4500.f) { continue; }
			for (const FVector3f& P : EyeBase::Plan(It.Value, Si.Size).Lights)
			{
				const FVector At = Si.ToWorldPos(P);
				const float D = FVector::Dist2D(At, View) + FMath::Abs(At.Z - View.Z - 200.f) * 3.f;
				if (D < 4500.f && !W->IsSolid(AEyeVoxelWorld::ToVoxel(At))) { Near.Add({ D, At + FVector(0.f, 0.f, 0.f) }); Tone.Add((uint8)It.Value); }
			}
		}
		TArray<int32, TInlineAllocator<32>> Order;
		for (int32 i = 0; i < Near.Num(); ++i) { Order.Add(i); }
		Order.Sort([&](int32 A, int32 B) { return Near[A].Key < Near[B].Key; });
		while (FurnishLights.Num() < NumLights && Order.Num() > FurnishLights.Num())
		{
			UPointLightComponent* C = NewObject<UPointLightComponent>(this);
			C->SetupAttachment(RootComponent);
			C->SetAbsolute(true, true, true);
			C->SetCastShadows(false);
			C->SetAttenuationRadius(1400.f);
			C->SetSourceRadius(30.f);
			C->SetIntensity(17000.f);
			C->RegisterComponent();
			FurnishLights.Add(C);
		}
		for (int32 i = 0; i < FurnishLights.Num(); ++i)
		{
			UPointLightComponent* C = FurnishLights[i];
			const bool bUse = i < Order.Num();
			C->SetVisibility(bUse);
			if (!bUse) { continue; }
			C->SetWorldLocation(Near[Order[i]].Value);
			LightTone[i] = Tone[Order[i]] & 3;
			C->SetLightColor(Glow[LightTone[i]]);
		}
		LightsOn = FMath::Min(FurnishLights.Num(), Order.Num());
		// l'officina lavora: i bracci saldano, a turno
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			int32 Arcs = 0;
			for (const FFurnish& F : Furnish)
			{
				if (!F.bOn || F.Kind != EyeBase::Welder || Arcs >= 2 || FMath::FRand() > 0.4f || FVector::DistSquared(F.X.GetLocation(), View) > FMath::Square(2600.f)) { continue; }
				const FVector Tip = F.X.TransformPosition(FVector(56.f, 0.f, 102.f));
				FX->Sparks(Tip, FVector(0.f, 0.f, 0.4f), 9, FLinearColor(1.f, 0.72f, 0.36f), 320.f);
				FX->Flash(Tip, FLinearColor(0.55f, 0.78f, 1.f), 9000.f, 420.f, 0.12f);
				++Arcs;
			}
		}
	}
	// le luci respirano: le uova battono piano, le candele tremano, la corrente dell'officina salta
	{
		const float Now = GetWorld()->GetTimeSeconds();
		for (int32 i = 0; i < FMath::Min(LightsOn, FurnishLights.Num()); ++i)
		{
			float K = 1.f;
			switch (LightTone[i])
			{
			case 2: K = 0.72f + 0.34f * FMath::Pow(0.5f + 0.5f * FMath::Sin(Now * 1.7f + i * 0.8f), 2.f); break;
			case 1: K = 0.94f + 0.05f * FMath::Sin(Now * 7.3f + i * 2.1f) + 0.04f * FMath::Sin(Now * 13.7f + i); break;
			case 0: K = FMath::Fmod(Now * 0.37f + i * 0.31f, 1.f) < 0.03f ? 0.55f : 1.f; break;
			default: break;
			}
			FurnishLights[i]->SetIntensity(Lumen[LightTone[i]] * K);
		}
	}
	if (!bFurnishDirty) { return; }
	bFurnishDirty = false;
	TMap<int32, TArray<FTransform>> Xf;
	for (const FFurnish& F : Furnish) { if (F.bOn && !F.Body.IsValid()) { Xf.FindOrAdd(F.Style * KeyOf + F.Kind).Add(F.X); } }
	for (const TPair<int32, TArray<FTransform>>& It : Xf)
	{
		if (FurnishISM.Contains(It.Key)) { continue; }
		static const TCHAR* Letter[4] = { TEXT("R"), TEXT("O"), TEXT("V"), TEXT("P") };
		// (costruzioni) prima i mobili scolpiti della fazione (SM_MOB_*); dove non ci sono, quelli a cubetti
		FString N = FString::Printf(TEXT("SM_MOB_%s_%s"), Letter[It.Key / KeyOf], EyeBase::PropName(It.Key % KeyOf));
		UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/%s.%s"), *N, *N), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!SM) { N = FString::Printf(TEXT("SM_ARR_%s_%s"), Letter[It.Key / KeyOf], EyeBase::PropName(It.Key % KeyOf)); SM = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/%s.%s"), *N, *N)); }
		if (!SM) { UE_LOG(LogTemp, Warning, TEXT("EyeBarracks: manca il mobile %s"), *N); }
		UInstancedStaticMeshComponent* C = nullptr;
		if (SM)
		{
			C = NewObject<UInstancedStaticMeshComponent>(this);
			C->SetupAttachment(RootComponent);
			C->SetAbsolute(true, true, true);
			C->SetStaticMesh(SM);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCullDistances(6000, 7500);
			C->SetCastShadow(!Soft(It.Key % KeyOf));
			C->RegisterComponent();
		}
		FurnishISM.Add(It.Key, C);
	}
	for (const TPair<int32, UInstancedStaticMeshComponent*>& It : FurnishISM)
	{
		if (!It.Value) { continue; }
		const TArray<FTransform>* T = Xf.Find(It.Key);
		if (!T && It.Value->GetInstanceCount() == 0) { continue; }
		It.Value->ClearInstances();
		if (T) { It.Value->AddInstances(*T, false, true); }
	}
}

void AEyeWar::BreakFurnish(int32 I, bool bLoud)
{
	if (!Furnish.IsValidIndex(I) || !Furnish[I].bOn) { return; }
	FFurnish& F = Furnish[I];
	F.bOn = false;
	bFurnishDirty = true;
	const FVector C = F.Box.GetCenter();
	// vola a cubetti, coi colori veri del modello: quelli rimasti
	UEyeBlockMesh* Body = F.Body.Get();
	F.Body = nullptr;
	if (UStaticMesh* SM = FurnishMesh(F))
	{
		const EyeCubes::FModel& M = CubesOf(SM, F.Kind, F.Style);
		const FVector From = F.X.GetLocation() + FVector(0.f, 0.f, Hangs(F.Kind) ? 20.f : -40.f);
		EyeCubes::Crumble(this, Body ? Body->Cells : M.Cells, M.Res, F.X, From, bLoud ? 26 : 12);
	}
	if (Body) { Body->DestroyComponent(); }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		if (Alive(F.Kind))
		{
			// le uova scoppiano: guscio e bava
			FX->Debris(C, Goo, 18, FVector(0.f, 0.f, 120.f), 380.f, 9.f);
			FX->Debris(C, FLinearColor(0.16f, 0.14f, 0.07f), 8, FVector::ZeroVector, 260.f, 12.f);
			FX->Smoke(C, 2, 90.f, FLinearColor(0.12f, 0.22f, 0.07f), 1.4f, 30.f);
			FX->Flash(C, FLinearColor(0.4f, 1.f, 0.25f), 7000.f, 500.f, 0.18f);
		}
		else
		{
			FX->Debris(C, Chips[F.Style & 3], 14, FVector::ZeroVector, 420.f, 12.f);
			FX->Smoke(C, 2, 110.f, FLinearColor(0.25f, 0.23f, 0.2f), 1.6f, 40.f);
		}
		if (F.Kind == EyeBase::Chandelier || F.Kind == EyeBase::Console || F.Kind == EyeBase::LampPost || (F.Kind >= EyeBase::Bench && F.Kind <= EyeBase::Charger)) { FX->Sparks(C, FVector::UpVector, 16, Glow[F.Style & 3], 700.f); }
	}
	if (!bLoud) { return; }
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(Alive(F.Kind) ? TEXT("impact_flesh") : TEXT("metal_break"), C, 0.7f, FMath::FRandRange(0.85f, 1.15f), 4500.f); }
}

int32 AEyeWar::RayFurnish(const FVector& Start, const FVector& Dir, float& Best) const
{
	int32 Hit = -1;
	for (int32 i = 0; i < Furnish.Num(); ++i)
	{
		const FFurnish& F = Furnish[i];
		if (!F.bOn) { continue; }
		double T0 = 0.0, T1 = Best;
		for (int32 a = 0; a < 3 && T0 <= T1; ++a)
		{
			if (FMath::Abs(Dir[a]) < 1e-6) { if (Start[a] < F.Box.Min[a] || Start[a] > F.Box.Max[a]) { T1 = -1.0; } continue; }
			double A = (F.Box.Min[a] - Start[a]) / Dir[a], B = (F.Box.Max[a] - Start[a]) / Dir[a];
			if (A > B) { Swap(A, B); }
			T0 = FMath::Max(T0, A);
			T1 = FMath::Min(T1, B);
		}
		if (T0 > T1 || T0 <= 0.0 || T0 >= Best) { continue; }
		// dentro la scatola: si colpisce il modello, cubetto per cubetto (fra un'ala dell'altare e l'altra si passa)
		if (UStaticMesh* SM = FurnishMesh(F); SM && EyeCubes::Known(SM))
		{
			const EyeCubes::FModel& M = CubesOf(SM, F.Kind, F.Style);
			const UEyeBlockMesh* Body = F.Body.Get();
			double T = 0.0;
			if (M.bOk && !EyeCubes::Ray(Body ? Body->Cells : M.Cells, M.Res, F.X.InverseTransformPosition(Start), F.X.InverseTransformVector(Dir), FMath::Max(0.0, T0 - 12.0), T1 + 12.0, T)) { continue; }
			if (M.bOk) { T0 = T; }
		}
		if (T0 < Best) { Best = T0; Hit = i; }
	}
	return Hit;
}

void AEyeWar::HitFurnish(int32 I, float Damage, const FVector& At)
{
	if (!Furnish.IsValidIndex(I) || !Furnish[I].bOn) { return; }
	Furnish[I].HP -= Damage;
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Debris(At, Alive(Furnish[I].Kind) ? Goo : Chips[Furnish[I].Style & 3], 5, FVector::ZeroVector, 260.f, 6.f); }
	BiteFurnish(I, FMath::Clamp(5.f + Damage * 0.32f, 7.f, 48.f), At);
}

UStaticMesh* AEyeWar::FurnishMesh(const FFurnish& F) const
{
	UInstancedStaticMeshComponent* const* C = FurnishISM.Find(F.Style * KeyOf + F.Kind);
	return C && *C ? (*C)->GetStaticMesh() : nullptr;
}

/** Un morso: spariscono solo i cubetti presi, quello che non si regge piu' cade, e quando ne resta poco va tutto in pezzi. */
void AEyeWar::BiteFurnish(int32 I, float Radius, const FVector& At)
{
	if (!Furnish.IsValidIndex(I) || !Furnish[I].bOn) { return; }
	FFurnish& F = Furnish[I];
	UStaticMesh* SM = FurnishMesh(F);
	const EyeCubes::FModel* M = SM ? &CubesOf(SM, F.Kind, F.Style) : nullptr;
	if (!M || !M->bOk) { if (F.HP <= 0.f) { BreakFurnish(I, true); } return; }
	if (!F.Body.IsValid())
	{
		int32 Open = 0;
		for (const FFurnish& O : Furnish) { Open += O.Body.IsValid() ? 1 : 0; }
		if (Open >= 48) { BreakFurnish(I, true); return; }   // troppi aperti insieme: questo va giu' intero
		F.Body = EyeCubes::Open(this, SM, *M, F.X, InsideOf(F.Kind, F.Style), GlowOf(F.Kind));
		bFurnishDirty = true;
	}
	UEyeBlockMesh* B = F.Body.Get();
	if (!B || B->Blast(At, FMath::Max(Radius, M->Res * 0.9f)) == 0) { return; }
	EyeCubes::DropLoose(B, *M);
	if (B->Intact() < 0.3f) { BreakFurnish(I, true); return; }
	// l'ingombro e' quello che ne resta
	FBox L(ForceInit);
	for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : B->Cells) { L += FVector(It.Key) * M->Res; L += FVector(It.Key + FIntVector(1)) * M->Res; }
	F.Box = L.TransformBy(F.X);
}

void AEyeWar::BlastFurnish(const FVector& Center, float Radius)
{
	int32 Loud = 0;
	for (int32 i = 0; i < Furnish.Num(); ++i)
	{
		if (!Furnish[i].bOn || Furnish[i].Box.ComputeSquaredDistanceToPoint(Center) >= FMath::Square(Radius * 0.9f)) { continue; }
		// chi e' in pieno nell'esplosione va in pezzi, chi e' ai bordi perde i cubetti da quella parte
		if (FVector::Dist(Furnish[i].Box.GetCenter(), Center) < Radius * 0.55f || Loud > 7) { BreakFurnish(i, Loud++ < 2); }
		else { ++Loud; BiteFurnish(i, Radius * 0.85f, Center); }
	}
}

bool AEyeWar::PushFurnish(FVector& Center, float Radius) const
{
	bool bAny = false;
	for (const FFurnish& F : Furnish)
	{
		if (!F.bOn || Soft(F.Kind)) { continue; }
		const FVector Q = F.Box.GetClosestPointTo(Center);
		const FVector D = Center - Q;
		const double S = D.SizeSquared();
		if (S >= Radius * Radius) { continue; }
		if (S > 1.0) { Center = Q + D / FMath::Sqrt(S) * Radius; }
		else
		{
			// dentro la scatola: fuori dal lato piu' vicino, mai verso il basso
			const double X0 = Center.X - F.Box.Min.X, X1 = F.Box.Max.X - Center.X, Y0 = Center.Y - F.Box.Min.Y, Y1 = F.Box.Max.Y - Center.Y;
			const double M = FMath::Min(FMath::Min(X0, X1), FMath::Min(Y0, Y1));
			if (M == X0) { Center.X = F.Box.Min.X - Radius; }
			else if (M == X1) { Center.X = F.Box.Max.X + Radius; }
			else if (M == Y0) { Center.Y = F.Box.Min.Y - Radius; }
			else { Center.Y = F.Box.Max.Y + Radius; }
		}
		bAny = true;
	}
	return bAny;
}
