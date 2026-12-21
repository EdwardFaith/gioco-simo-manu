// EYE IN THE SKY - L'ASPETTO DELLA NAVE COMPATTA (stessa classe di EyeTerraBase.cpp).
//
// (Claude di Manu) La nave-casa e' fatta di cubetti (EyeTerraBase.cpp: scafo, stanze, esterno a cubetti per fazione).
// Qui sopra si attaccano i pezzi grandi e lisci fatti in Blender (Tools/navi_blender.py, /Game/Modelli/SM_NAV_*),
// uno stile per fazione, come nei disegni di Manu:
//  - SEGUACI (rossi): lo squalo col grande occhio rosso a prua, le ali a lama, i motori;
//  - FEDELI (oro):    due anelli d'oro con gli occhi e le rune che girano intorno allo scafo, le ali di piume di luce;
//  - FNORD (verdi):   la mosca corazzata con gli occhi a faccette, le ali trasparenti venate, sei zampe coi pattini.
// Dentro: la NAVETTA nell'hangar (sparisce quando la tua nave personale e' fuori) e le armi appese in ARMERIA.
// I pezzi seguono la nave come i cannoni dell'editor: sono figli di MountRoot (EyeShipVoyage.cpp UpdateMountModels).
// Sono solo da guardare: niente collisione (si cammina e si spara sui cubetti).

#include "Terra/EyeTerraBase.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeTerraItems.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"

namespace
{
	/** Le x "fisiche" (la nave come la vedi, 0 poppa .. 50 prua) -> quelle del progetto (col tratto tolto x 25..34). */
	float ProjX(float X) { return X >= 25.f ? X + 10.f : X; }

	UStaticMesh* NavModel(const FString& N)
	{
		return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_%s.SM_%s"), *N, *N));
	}
}

void AEyeTerraBase::UpdateShipLook(float Dt)
{
	if (!MountRoot) { return; }
	const FQuat YawQ = ShipDirX > 0 ? FQuat::Identity : FQuat(FVector::UpVector, PI);
	// gli anelli d'oro girano piano a terra, svelti in volo
	for (int32 i = 0; i < LookSpin.Num(); ++i)
	{
		if (UStaticMeshComponent* R = LookSpin[i])
		{
			const float A = FMath::DegreesToRadians(Time * (bFlying ? 30.f : 8.f) * (i % 2 ? -1.f : 1.f));
			R->SetRelativeRotation(YawQ * FQuat(FVector::ForwardVector, A));
		}
	}
	LookTimer -= Dt;
	if (LookTimer > 0.f) { return; }
	LookTimer = 0.5f;
	// la navetta c'e' solo se la tua nave personale e' a bordo
	if (LookShuttle)
	{
		bool bOut = false;
		for (TActorIterator<AEyeWingShip> It(GetWorld()); It; ++It) { bOut = true; break; }
		LookShuttle->SetVisibility(!bOut);
	}
	// si rifa' tutto quando cambia la fazione, quando la nave e' finita o si e' posata altrove
	const int32 Fac = ShipStage >= EyeItems::ShipFlyStage ? FMath::Clamp(GetShipFaction(), 0, 2) : -1;
	const uint32 Sig = HashCombine(GetTypeHash(ShipOrigin), (uint32)(Fac + 1) * 31u + (ShipDirX > 0 ? 7u : 3u));
	if (Sig == LookSig) { return; }
	LookSig = Sig;
	LookFac = Fac;
	for (UStaticMeshComponent* C : LookParts) { if (C) { C->DestroyComponent(); } }
	LookParts.Reset();
	LookSpin.Reset();
	LookShuttle = nullptr;
	if (Fac < 0) { return; }

	const TCHAR* L = Fac == 0 ? TEXT("R") : (Fac == 1 ? TEXT("O") : TEXT("V"));
	// un pezzo: nome, punto della nave (x fisica, y, z in voxel; la nave va da y 0 a 20, z 0 il fondo), rotazione nella nave,
	// scala; bMirror = il pezzo del fianco sinistro (i modelli sono fatti per il fianco destro, +Y)
	auto Put = [&](const FString& Name, const FVector& At, const FRotator& R, float S, bool bMirror) -> UStaticMeshComponent*
	{
		UStaticMesh* SM = NavModel(Name);
		if (!SM) { UE_LOG(LogTemp, Warning, TEXT("EyeShipLook: manca il modello %s"), *Name); return nullptr; }
		const FRotator R2 = bMirror ? FRotator(R.Pitch, -R.Yaw, -R.Roll) : R;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetupAttachment(MountRoot);
		C->SetStaticMesh(SM);
		C->SetRelativeLocationAndRotation(ShipLocal(FVector(ProjX(At.X), At.Y, At.Z)), YawQ * R2.Quaternion());
		C->SetRelativeScale3D(FVector(S, bMirror ? -S : S, S));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(true);
		C->SetBoundsScale(1.5f);   // la curva del pianeta (M_Corpo) li sposta un po'
		C->bNeverDistanceCull = true;
		C->RegisterComponent();
		AddInstanceComponent(C);
		LookParts.Add(C);
		return C;
	};
	// una coppia: D = quanto dal centro (y 10) verso il fianco
	auto Pair = [&](const FString& Name, float X, float D, float Z, const FRotator& R, float S)
	{
		Put(Name, FVector(X, 10.f + D, Z), R, S, false);
		Put(Name, FVector(X, 10.f - D, Z), R, S, true);
	};
	const FString P = FString::Printf(TEXT("NAV_%s_"), L);
	if (Fac == 0)
	{
		Put(P + TEXT("Occhio"), FVector(50.6f, 10.f, 3.4f), FRotator::ZeroRotator, 0.8f, false);   // l'occhio sotto il parabrezza
		Pair(P + TEXT("Ala"), 31.f, 10.f, 4.5f, FRotator::ZeroRotator, 0.85f);
		Pair(P + TEXT("Motore"), -1.f, 4.5f, 6.5f, FRotator::ZeroRotator, 1.f);
	}
	else if (Fac == 1)
	{
		for (const float X : { 7.f, 37.f })
		{
			if (UStaticMeshComponent* R = Put(P + TEXT("Anello"), FVector(X, 10.f, 7.5f), FRotator::ZeroRotator, 0.95f, false)) { LookSpin.Add(R); }
		}
		Pair(P + TEXT("AlaLuce"), 29.f, 8.5f, 13.5f, FRotator(0.f, -10.f, -18.f), 0.9f);
		Pair(P + TEXT("Motore"), -1.f, 4.5f, 6.5f, FRotator::ZeroRotator, 1.f);
	}
	else
	{
		Pair(P + TEXT("Occhio"), 46.5f, 6.5f, 9.f, FRotator::ZeroRotator, 0.9f);
		Pair(P + TEXT("Ala"), 27.f, 3.f, 14.5f, FRotator(0.f, -8.f, -14.f), 0.95f);
		for (const float X : { 6.f, 22.f, 38.f }) { Pair(P + TEXT("Zampa"), X, 7.f, 1.f, FRotator(0.f, (X - 22.f) * 1.2f, 0.f), 0.8f); }
		Pair(P + TEXT("Motore"), 6.f, 11.5f, 8.f, FRotator::ZeroRotator, 0.9f);
	}
	// LA NAVETTA nell'hangar, col muso verso il portellone di destra
	// (l'hangar e' largo 6 m in x: la mosca ha le ali larghe, va piu' piccola)
	LookShuttle = Put(P + TEXT("Navetta"), FVector(18.f, 10.f, 2.f), FRotator(0.f, 90.f, 0.f), Fac == 2 ? 0.55f : (Fac == 1 ? 0.75f : 0.8f), false);
	// L'ARMERIA: le armi della fazione appese alla rastrelliera (parete di sinistra, x 36..42 del progetto = 26..32 fisiche)
	const TCHAR* GunL = Fac == 0 ? TEXT("AN_") : (Fac == 1 ? TEXT("AO_") : TEXT("AV_"));
	static const TCHAR* Guns[6] = { TEXT("Fucile"), TEXT("Mitra"), TEXT("Cecchino"), TEXT("Razzo"), TEXT("Pistola"), TEXT("Fucile") };
	for (int32 g = 0; g < 6; ++g)
	{
		const float X = 26.8f + (g % 2) * 3.f;
		const float Z = 3.6f + (g / 2) * 1.1f;
		Put(FString(GunL) + Guns[g], FVector(X, 2.3f, Z), FRotator(0.f, 0.f, 90.f), 1.f, false);
	}
	UE_LOG(LogTemp, Display, TEXT("EyeShipLook: fazione %d, %d pezzi"), Fac, LookParts.Num());
}
