// EYE IN THE SKY - (Claude di Manu) LA REGIA DAL VIVO: -EyeVivo. Il gioco resta aperto e legge Saved/vivo.txt: si cambiano luci, nebbia,
// inquadrature e si fanno foto senza riavviare. Una riga, un ordine; quando finisce scrive "EyeVivo: fatto N". Solo per le prove.
//   v nome numero              un numero di EyeDeepAir::Tune          c comando            un comando della console
//   n nome numero              un numero delle scene (EyeStory::Num)
//   b U V da a = i blocchi di una colonna | o cm = elenca cosa c'e' davanti alla camera | x modello 0|1 = lo spegne/accende
//   r passo                    riparte da un passo salvato        t U V H | g yaw pitch   sposta e gira il giocatore | e = tasto F | m = muore
//   p U V H yaw pitch [fov]    la camera (coordinate della citta')    p off                torna al giocatore
//   a U V H  U V H [fov]      la camera che guarda un punto, come nelle riprese (EyeShots)
//   h ora | w secondi | s foto | q                                    f cosa [numeri]      EyeAwakening::Tour (costruisci, luci, ...)
//   l n U V H r g b forza raggio [volume]                             una luce (forza 0: via)
//   k n U V H yaw pitch cono r g b forza raggio [volume]              un faro
#include "CoreMinimal.h"
#include "Terra/EyeDeepAir.h"
#include "Terra/EyeDeepCity.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeStoryKit.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeVoxelWorld.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "UObject/UObjectIterator.h"

namespace EyeStory
{
	static TMap<FString, float> GNums;
	float Num(const TCHAR* Name, float Def)
	{
#if UE_BUILD_SHIPPING
		return Def;
#else
		const float* V = GNums.Num() ? GNums.Find(Name) : nullptr; return V ? *V : Def;
#endif
	}
}

namespace EyeAwakening { void Tour(AEyeSurvivor* P, const FString& What, const TArray<float>& A); }

void EyeVivo(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static FDateTime Seen;
	static TArray<FString> Todo;
	static float Look = 0.f, Wait = 0.f, Fov = 90.f, Hour = -1.f;
	static int32 Done = 0;
	static bool bCam = false, bBusy = false;
	static FVector At = FVector::ZeroVector;
	static FRotator Rot = FRotator::ZeroRotator;
	static TMap<int32, TWeakObjectPtr<UPointLightComponent>> Lights;
	const float Real = Dt / FMath::Max(0.001f, Me->GetWorld()->GetWorldSettings() ? Me->GetWorld()->GetWorldSettings()->GetEffectiveTimeDilation() : 1.f);
	APlayerController* PC = Cast<APlayerController>(Me->GetController());
	if (!Me->IsReady()) { return; }
	if (Hour >= 0.f) { if (AEyeTerraSky* Sky = AEyeTerraSky::Get(Ctx)) { Sky->SetTimeOfDay(Hour); } }
	if (bCam)
	{
		Me->Teleport(At - FVector(0.f, 0.f, 160.f)); Me->SetSeatCam(true, At, true, Rot);
		if (PC && PC->PlayerCameraManager) { PC->PlayerCameraManager->SetFOV(Fov); }
	}
	Look -= Real;
	const FString File = FPaths::ProjectSavedDir() / TEXT("vivo.txt");
	if (Look <= 0.f && !Todo.Num())
	{
		Look = 0.4f;
		const FDateTime T = IFileManager::Get().GetTimeStamp(*File);
		if (T != Seen && T != FDateTime::MinValue()) { Seen = T; FFileHelper::LoadFileToStringArray(Todo, *File); bBusy = Todo.Num() > 0; Wait = 0.f; }
	}
	Wait -= Real;
	EyeDeep::FSite S;
	EyeDeep::Get(S);
	auto Pos = [&](const TArray<FString>& W, int32 i) { return FVector((S.O.X + FCString::Atof(*W[i]) + 0.5) * EyeTerra::VoxelSize, (S.O.Y + FCString::Atof(*W[i + 1]) + 0.5) * EyeTerra::VoxelSize, (EyeDeep::Floor + FCString::Atof(*W[i + 2])) * EyeTerra::VoxelSize); };
	while (Todo.Num() && Wait <= 0.f)
	{
		const FString Ln = Todo[0].TrimStartAndEnd();
		Todo.RemoveAt(0);
		TArray<FString> W;
		Ln.ParseIntoArrayWS(W);
		if (!W.Num() || Ln.StartsWith(TEXT("#"))) { continue; }
		auto N = [&W](int32 i, float Def = 0.f) { return W.IsValidIndex(i) ? FCString::Atof(*W[i]) : Def; };
		const FString& C = W[0];
		if (C == TEXT("v") && W.Num() > 2) { EyeDeepAir::SetTune(W[1], N(2)); }
		else if (C == TEXT("n") && W.Num() > 2) { EyeStory::GNums.Add(W[1], N(2)); }
		else if (C == TEXT("r")) { bCam = false; Me->SetActorHiddenInGame(false); Me->SetSeatCam(false); EyeStory::S.Step = (int32)N(1); EyeStory::S.T = 0.f; EyeAwakening::Resume(Me); }   // riparte da un passo salvato
		else if (C == TEXT("t") && W.Num() > 3) { Me->Teleport(Pos(W, 1)); }
		else if (C == TEXT("g")) { Me->SetView(N(1), N(2)); }
		else if (C == TEXT("e")) { EyeStory::S.bUseTest = true; }
		else if (C == TEXT("o") && PC && PC->PlayerCameraManager)
		{
			// che cosa c'e' davanti alla camera: i pezzi visibili a meno di N cm, dal piu' vicino
			const FVector Eye = PC->PlayerCameraManager->GetCameraLocation(), Fw = PC->PlayerCameraManager->GetCameraRotation().Vector();
			TArray<TPair<float, FString>> L;
			for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
			{
				UPrimitiveComponent* Q = *It;
				if (!IsValid(Q) || Q->GetWorld() != Me->GetWorld() || !Q->IsRegistered() || !Q->IsVisible() || (Q->GetOwner() && Q->GetOwner()->IsHidden())) { continue; }
				const FBox Bx = Q->Bounds.GetBox();
				const float D = FMath::Sqrt((float)Bx.ComputeSquaredDistanceToPoint(Eye));
				if (D > N(1, 120.f) || Bx.GetExtent().GetMax() > 2000.f) { continue; }
				const UStaticMeshComponent* M = Cast<UStaticMeshComponent>(Q);
				L.Add({ D, FString::Printf(TEXT("%.0f cm, angolo %.0f, mezzo lato %s, %s / %s / %s"), D, FMath::RadiansToDegrees(FMath::Acos((float)FVector::DotProduct((Bx.GetCenter() - Eye).GetSafeNormal(), Fw))), *Bx.GetExtent().ToCompactString(), Q->GetOwner() ? *Q->GetOwner()->GetClass()->GetName() : TEXT("-"), *Q->GetName(), M && M->GetStaticMesh() ? *M->GetStaticMesh()->GetName() : TEXT("-")) });
			}
			L.Sort([](const TPair<float, FString>& X, const TPair<float, FString>& Y) { return X.Key < Y.Key; });
			for (int32 i = 0; i < FMath::Min(40, L.Num()); ++i) { UE_LOG(LogTemp, Display, TEXT("EyeVivo: vicino: %s"), *L[i].Value); }
		}
		else if (C == TEXT("b") && W.Num() > 4)
		{
			// b U V da a : i blocchi di una colonna, dal basso
			FString L;
			for (int32 h = (int32)N(3); h <= (int32)N(4); ++h) { L += FString::Printf(TEXT("%d:%d "), h, (int32)EyeStory::Get(AEyeVoxelWorld::Get(Me), (int32)N(1) + EyeDeep::StoryU, (int32)N(2) - EyeDeep::StoryV, h + EyeDeep::Floor - EyeDeep::StoryZ)); }
			UE_LOG(LogTemp, Display, TEXT("EyeVivo: colonna %s %s: %s"), *W[1], *W[2], *L);
		}
		else if (C == TEXT("x") && W.Num() > 2)
		{
			// x nome 0|1 : spegne o accende i pezzi col modello che si chiama cosi'
			for (TObjectIterator<UStaticMeshComponent> It; It; ++It) { if (IsValid(*It) && It->GetWorld() == Me->GetWorld() && It->GetStaticMesh() && It->GetStaticMesh()->GetName().Contains(W[1])) { It->SetVisibility(N(2) > 0.f); } }
		}
		else if (C == TEXT("m")) { Me->bGodMode = false; Me->DebugDie(); }
		else if (C == TEXT("c") && PC) { PC->ConsoleCommand(Ln.Mid(2)); }
		else if (C == TEXT("h")) { Hour = N(1, -1.f); }
		else if (C == TEXT("w")) { Wait = N(1, 1.f); }
		else if (C == TEXT("q")) { FPlatformMisc::RequestExit(false); return; }
		else if (C == TEXT("p") && W.Num() > 5) { bCam = true; At = Pos(W, 1); Rot = FRotator(N(5), N(4), 0.f); Fov = N(6, 90.f); if (PC && PC->MyHUD) { PC->MyHUD->bShowHUD = false; } Me->bGodMode = true; Me->SetActorHiddenInGame(true); Wait = 0.2f; }
		else if (C == TEXT("a") && W.Num() > 6) { bCam = true; At = Pos(W, 1); Rot = (Pos(W, 4) - At).Rotation(); Fov = N(7, 60.f); if (PC && PC->MyHUD) { PC->MyHUD->bShowHUD = false; } Me->bGodMode = true; Me->SetActorHiddenInGame(true); Wait = 0.2f; }
		else if (C == TEXT("p")) { bCam = false; Me->SetActorHiddenInGame(false); Me->SetSeatCam(false); if (PC && PC->PlayerCameraManager) { PC->PlayerCameraManager->UnlockFOV(); } if (PC && PC->MyHUD) { PC->MyHUD->bShowHUD = true; } }
		else if (C == TEXT("s") && W.Num() > 1) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Vivo_%s"), *W[1]), !bCam, false); Wait = 0.35f; }
		else if (C == TEXT("f") && W.Num() > 1) { TArray<float> A; for (int32 i = 2; i < W.Num(); ++i) { A.Add(N(i)); } EyeAwakening::Tour(Me, W[1], A); }
		else if ((C == TEXT("l") && W.Num() > 9) || (C == TEXT("k") && W.Num() > 12))
		{
			const bool bSpot = C == TEXT("k");
			const int32 Id = FCString::Atoi(*W[1]) + (bSpot ? 1000 : 0), o = bSpot ? 8 : 5;
			TWeakObjectPtr<UPointLightComponent>& L = Lights.FindOrAdd(Id);
			if (!L.IsValid())
			{
				UPointLightComponent* Q = bSpot ? NewObject<USpotLightComponent>(Me) : NewObject<UPointLightComponent>(Me);
				Q->SetUsingAbsoluteLocation(true); Q->SetUsingAbsoluteRotation(true);
				Q->SetCastShadows(false);
				Q->RegisterComponent();
				L = Q;
			}
			UPointLightComponent* Q = L.Get();
			Q->SetWorldLocation(Pos(W, 2));
			if (USpotLightComponent* Sp = Cast<USpotLightComponent>(Q)) { Sp->SetWorldRotation(FRotator(N(6), N(5), 0.f)); Sp->SetOuterConeAngle(N(7)); Sp->SetInnerConeAngle(N(7) * 0.5f); }
			Q->SetLightColor(FLinearColor(N(o), N(o + 1), N(o + 2))); Q->SetIntensity(N(o + 3)); Q->SetAttenuationRadius(N(o + 4)); Q->SetVolumetricScatteringIntensity(N(o + 5, 1.f));
			Q->SetVisibility(N(o + 3) > 0.f);
		}
		else { UE_LOG(LogTemp, Warning, TEXT("EyeVivo: non capisco '%s'"), *Ln); }
	}
	if (bBusy && !Todo.Num() && Wait <= 0.f) { bBusy = false; UE_LOG(LogTemp, Display, TEXT("EyeVivo: fatto %d (%.1f ms a fotogramma)"), ++Done, Real * 1000.f); }
}
