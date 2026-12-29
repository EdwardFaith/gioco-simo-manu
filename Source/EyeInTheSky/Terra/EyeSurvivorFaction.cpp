// EYE IN THE SKY - L'ASPETTO DELLA PROPRIA FAZIONE, anche per se stessi (armi in mano, braccia, gambe, corpo).
//
// SEGUACI DELL'OCCHIO: tecnologia. Polimero nero e canna di metallo azzurrato, strisce rosse che brillano, bracciali
//   con l'occhio rosso, ginocchiere corazzate.
// FEDELI: occulto. Avorio e bronzo dorato, fasce d'oro sulle canne, rune che brillano, rosari, tonaca chiara.
// FNORD: bio-insetto. Chitina verde, sacche che brillano di verde, spine e mandibole sulle armi, artigli sulle mani,
//   placche e aculei sulle gambe, antenne.
//
// Ogni pezzo del modello si registra mentre si costruisce (AEyeSurvivor::Box con BuildTag): qui si ricolora secondo la
// fazione, e si aggiungono i pezzi propri della fazione (tolti e rifatti se la fazione cambia nel menu).
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeCockpit.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeTerraBase.h"
#include "Net/EyeNetTypes.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "UnrealClient.h"

namespace
{
	enum EKind : uint8 { KWood, KMetal, KBrass, KPoly, KOther };

	EKind Classify(const FLinearColor& C, float Em, float Metal)
	{
		if (Em > 0.f) { return KOther; }
		if (C.R > 0.4f && C.G > 0.25f && C.B < 0.2f) { return KBrass; }
		if (C.R > 0.08f && C.R > C.G * 1.6f && C.B < C.G) { return KWood; }
		const float Mx = FMath::Max3(C.R, C.G, C.B);
		if (Mx < 0.2f && Metal > 0.5f) { return KMetal; }
		if (Mx < 0.05f) { return KPoly; }
		return KOther;
	}
	float Lum(const FLinearColor& C) { return C.R * 0.3f + C.G * 0.59f + C.B * 0.11f; }
}

void AEyeSurvivor::UpdateFactionLook()
{
	if (bRemote) { return; }
	// (Claude di Simo) -EyeChiCopre: ogni 4 s scrive i miei modelli che stanno proprio davanti agli occhi (e fa una foto)
	static const bool bWho = FParse::Param(FCommandLine::Get(), TEXT("EyeChiCopre"));
	if (bWho && Camera && GetWorld())
	{
		static float Last = 0.f;
		const float Now = GetWorld()->GetTimeSeconds();
		// le palle e i cubi vecchi vicini agli occhi, di chiunque siano, e dove cadono sullo schermo
		static float Ball = 0.f;
		if (Now - Ball > 0.3f)
		{
			Ball = Now;
			const APlayerController* BPC = Cast<APlayerController>(GetController());
			for (TActorIterator<AActor> It(GetWorld()); BPC && It; ++It)
			{
				if (FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) > 1.6e5 && *It != this) { continue; }
				TInlineComponentArray<UStaticMeshComponent*> Bs(*It);
				for (const UStaticMeshComponent* M : Bs)
				{
					FVector2D Sc;
					if (!M->IsVisible() || M->bHiddenInGame || !M->GetStaticMesh() || M->GetStaticMesh()->GetName() != TEXT("Sphere") || !BPC->ProjectWorldLocationToScreen(M->Bounds.Origin, Sc)) { continue; }
					const float Far = FVector::Dist(M->Bounds.Origin, Camera->GetComponentLocation()), Px = M->Bounds.SphereRadius / FMath::Max(1.f, Far) * 640.f;
					if (Px < 15.f || Sc.X < 0 || Sc.Y < 0 || Sc.X > 1280 || Sc.Y > 720) { continue; }
					UE_LOG(LogTemp, Display, TEXT("EyePalla: %.1f %s di %s, schermo %.0f %.0f, raggio %.0f px, lontana %.0f, rel %s, nosee %d"), Now, M->GetAttachParent() ? *M->GetAttachParent()->GetName() : TEXT("-"), *It->GetName(), Sc.X, Sc.Y, Px, Far, *M->GetRelativeLocation().ToCompactString(), M->bOwnerNoSee ? 1 : 0);
				}
			}
		}
		if (Now - Last > 4.f)
		{
			Last = Now;
			const FVector E0 = Camera->GetComponentLocation(), Dir = Camera->GetForwardVector();
			TInlineComponentArray<UStaticMeshComponent*> Ms;
			GetComponents(Ms);
			for (UStaticMeshComponent* M : Ms)
			{
				if (!M->IsVisible() || M->bHiddenInGame || !M->GetStaticMesh() || M->bOwnerNoSee) { continue; }
				const FVector C = M->Bounds.Origin - E0;
				const float Ahead = FVector::DotProduct(C, Dir), Off = float((C - Dir * Ahead).Size());
				UE_LOG(LogTemp, Display, TEXT("EyeChiCopre: %s davanti %.0f, fuori asse %.0f, raggio %.0f, scala %s, padre %s"), *M->GetStaticMesh()->GetName(), Ahead, Off, M->Bounds.SphereRadius, *M->GetComponentScale().ToCompactString(), M->GetAttachParent() ? *M->GetAttachParent()->GetName() : TEXT("-"));
			}
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("ChiCopre%d_%d"), Faction, FMath::FloorToInt(Now / 4.f)), false, false);
		}
	}
	static const bool bHandTest = FParse::Param(FCommandLine::Get(), TEXT("EyeHandTest"));   // la prova sceglie lei la fazione
	if ((Faction != LookFaction || GetKind() != LookKind || (!bRemote && KitKind() != KitSeen)) && !(bHandTest && LookFaction >= 0)) { ApplyFactionLook(Faction); }
}

void AEyeSurvivor::ApplyFactionLook(int32 F)
{
	LookFaction = F;
	LookKind = GetKind();
	for (const TWeakObjectPtr<USceneComponent>& X : FactionExtras) { if (X.IsValid()) { X->DestroyComponent(); } }
	FactionExtras.Reset();
	FpArms.Reset();
	const bool bTech = F == EyeFaction::Eye, bHoly = F == EyeFaction::Faithful, bBug = F == EyeFaction::Fnord;
	const FLinearColor Glow = EyeFaction::Color(F);

	// --- I colori ---
	auto Set = [](UStaticMeshComponent* M, const FLinearColor& C, float Em, float Rough, float Metal)
	{
		M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Em));
		M->SetCustomPrimitiveDataFloat(4, Rough);
		M->SetCustomPrimitiveDataFloat(5, Metal);
	};
	for (const FEyeSkinRec& R : SkinRecs)
	{
		UStaticMeshComponent* M = R.C.Get();
		if (!M) { continue; }
		if (R.Tag == 1)
		{
			switch (Classify(R.Color, R.Em, R.Metal))
			{
			case KWood:
				if (bTech) { Set(M, FLinearColor(0.02f, 0.022f, 0.027f), 0.f, 0.5f, 0.2f); }
				else if (bHoly) { Set(M, FLinearColor(0.56f, 0.5f, 0.38f), 0.f, 0.55f, 0.f); }   // avorio
				else { Set(M, FLinearColor(0.03f, 0.055f, 0.018f), 0.f, 0.22f, 0.1f); }           // chitina
				break;
			case KMetal:
				if (bTech) { Set(M, FLinearColor(0.085f, 0.095f, 0.115f), 0.f, 0.22f, 1.f); }
				else if (bHoly) { Set(M, FLinearColor(0.3f, 0.2f, 0.06f), 0.f, 0.3f, 1.f); }      // bronzo dorato
				else { Set(M, FLinearColor(0.022f, 0.038f, 0.018f), 0.f, 0.2f, 0.3f); }           // carapace
				break;
			case KBrass:
				if (bTech) { Set(M, FLinearColor(1.f, 0.12f, 0.06f), 3.f, 0.4f, 0.f); }
				else if (bHoly) { Set(M, FLinearColor(1.f, 0.78f, 0.3f), 2.f, 0.3f, 1.f); }
				else { Set(M, FLinearColor(0.3f, 1.f, 0.35f), 3.f, 0.3f, 0.f); }
				break;
			case KPoly:
				if (bTech) { Set(M, FLinearColor(0.015f, 0.015f, 0.02f), 0.f, 0.6f, 0.1f); }
				else if (bHoly) { Set(M, FLinearColor(0.03f, 0.014f, 0.01f), 0.f, 0.7f, 0.f); }   // cuoio nero
				else { Set(M, FLinearColor(0.22f, 0.07f, 0.06f), 0.f, 0.35f, 0.f); }              // carne
				break;
			default:
				Set(M, R.Color, R.Em, R.Rough, R.Metal);
				break;
			}
		}
		else
		{
			// mani e corpo: la tinta della fazione (chiara e calda per i Fedeli, chitina per gli Fnord, nero-acciaio per i Seguaci)
			if (R.Em > 0.f) { Set(M, R.Color, R.Em, R.Rough, R.Metal); continue; }
			const float L = Lum(R.Color);
			const FLinearColor Tint = bHoly ? FLinearColor(1.7f, 1.45f, 1.0f) * 3.2f : (bBug ? FLinearColor(0.75f, 1.2f, 0.45f) * 1.6f : FLinearColor(0.75f, 0.78f, 0.9f) * 1.1f);
			FLinearColor C = FMath::Lerp(R.Color, Tint * L, bTech ? 0.6f : 0.85f);
			C *= FMath::Min(1.f, 0.5f / FMath::Max(0.001f, FMath::Max3(C.R, C.G, C.B)));   // (Claude di Manu) il marmo vero non brilla: all'ombra le mani sembravano accese
			Set(M, C, 0.f, bBug ? 0.25f : R.Rough, bBug ? 0.15f : (bTech ? FMath::Max(R.Metal, 0.3f) : R.Metal));
		}
	}

	// --- I pezzi della fazione ---
	auto Add = [this](USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Rough, float Metal, float Em, const FRotator& Rot, const TCHAR* Shape) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* M = Box(Parent, Loc, Size, C, Rough, Metal, Em, Rot, Shape);
		FactionExtras.Add(M);
		return M;
	};
	const FLinearColor Dark(0.07f, 0.075f, 0.09f), Gold(0.55f, 0.38f, 0.1f), Ivory(0.6f, 0.55f, 0.42f), Chitin(0.06f, 0.1f, 0.03f), BugGlow(0.3f, 1.f, 0.35f), Red(1.f, 0.1f, 0.05f), GoldGlow(1.f, 0.75f, 0.3f);
	// le armi: lungo i fianchi e sotto la canna (mai sopra: la linea di mira resta libera)
	for (int32 i = 0; i < NumGuns; ++i)
	{
		FEyeGun& G = Guns[i];
		if (!G.Model || !G.Muzzle || G.bMelee || !bTech) { continue; }   // (Claude di Simo) niente sacche e fasce sul piccone e sulle falci: volavano da sole
		const FVector Mz = G.Muzzle->GetRelativeLocation();
		const float MX = FMath::Max(Mz.X, 10.f), MZ = Mz.Z;
		if (bTech)
		{
			for (int32 s : { 1 }) { Add(G.Model, FVector(MX * 0.45f, s * 2.7f, MZ - 0.8f), FVector(MX * 0.55f, 0.2f, 0.35f), Red, 0.4f, 0.f, 2.f, FRotator::ZeroRotator, TEXT("Cube")); }
			Add(G.Model, FVector(MX * 0.7f, 0.f, MZ - 3.4f), FVector(4.f, 2.4f, 1.6f), Dark, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cube"));       // l'emettitore
			Add(G.Model, FVector(MX * 0.7f + 2.1f, 0.f, MZ - 3.4f), FVector(0.3f, 1.4f, 1.f), Red, 0.4f, 0.f, 6.f, FRotator::ZeroRotator, TEXT("Cube"));
			Add(G.Model, FVector(-1.f, 2.6f, MZ - 1.5f), FVector(2.2f, 0.6f, 2.2f), Red, 0.3f, 0.f, 5.f, FRotator::ZeroRotator, TEXT("Sphere"));        // l'occhio sul fianco
		}
		else if (bHoly)
		{
			for (float K : { 0.55f, 0.8f }) { Add(G.Model, FVector(MX * K, 0.f, MZ), FVector(3.6f, 3.6f, 0.9f), Gold, 0.25f, 1.f, 0.f, FRotator(90.f, 0.f, 0.f), TEXT("Cylinder")); }   // le fasce d'oro
			for (int32 s : { -1, 1 })
			{
				for (int32 k = 0; k < 3; ++k) { Add(G.Model, FVector(MX * 0.25f + k * 2.2f, s * 2.4f, MZ - 1.2f + (k % 2) * 0.7f), FVector(1.2f, 0.2f, 0.9f), GoldGlow, 0.3f, 0.f, 2.5f, FRotator(0.f, 0.f, k * 25.f), TEXT("Cube")); }   // le rune
			}
			Add(G.Model, FVector(-4.f, 0.f, -9.f), FVector(0.4f, 0.4f, 5.f), Gold, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));          // la catenella
			Add(G.Model, FVector(-4.f, 0.f, -12.f), FVector(2.2f, 2.f, 2.4f), Ivory, 0.5f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));          // il teschietto
			Add(G.Model, FVector(-3.2f, 0.f, -11.8f), FVector(0.6f, 1.4f, 0.5f), GoldGlow, 0.3f, 0.f, 3.f, FRotator::ZeroRotator, TEXT("Cube"));
		}
		else
		{
			for (int32 k = 0; k < 3; ++k) { Add(G.Model, FVector(MX * (0.3f + 0.17f * k), 0.f, MZ - 3.6f), FVector(4.5f, 0.9f, 0.9f), Chitin, 0.2f, 0.2f, 0.f, FRotator(35.f, 0.f, 0.f), TEXT("Cube")); }   // le spine sotto
			for (int32 s : { -1, 1 })
			{
				Add(G.Model, FVector(MX * 0.38f, s * 2.6f, MZ - 1.6f), FVector(4.f, 2.6f, 2.8f), BugGlow, 0.3f, 0.f, 3.f, FRotator::ZeroRotator, TEXT("Sphere"));        // le sacche
				Add(G.Model, FVector(MX + 1.4f, s * 1.5f, MZ), FVector(4.f, 0.8f, 0.9f), Chitin, 0.2f, 0.2f, 0.f, FRotator(0.f, s * 22.f, 0.f), TEXT("Cube"));         // le mandibole
			}
		}
	}
	// le braccia e le mani
	for (const TPair<TWeakObjectPtr<USceneComponent>, uint8>& HB : HandBones)
	{
		USceneComponent* B = HB.Key.Get();
		if (!B) { continue; }
		const bool bForearm = HB.Value == 1 || HB.Value == 3;
		if (bForearm)
		{
			if (bTech)
			{
				Add(B, FVector(-9.f, 0.f, 0.f), FVector(8.4f, 8.6f, 9.f), Dark, 0.3f, 1.f, 0.f, FRotator(90.f, 0.f, 0.f), TEXT("Cylinder"));    // il bracciale
				Add(B, FVector(-9.f, 0.f, 4.3f), FVector(5.f, 0.4f, 0.5f), Red, 0.4f, 0.f, 1.2f, FRotator::ZeroRotator, TEXT("Cube"));
				Add(B, FVector(-12.5f, 0.f, 4.2f), FVector(1.2f, 1.2f, 0.6f), Red, 0.3f, 0.f, 1.5f, FRotator::ZeroRotator, TEXT("Sphere"));
			}
			else if (bHoly)
			{
				for (float X : { -6.f, -12.f }) { Add(B, FVector(X, 0.f, 0.f), FVector(8.6f, 8.6f, 1.2f), Gold, 0.25f, 1.f, 0.f, FRotator(90.f, 0.f, 0.f), TEXT("Cylinder")); }
				Add(B, FVector(-9.f, 0.f, 4.4f), FVector(4.f, 0.3f, 1.4f), GoldGlow, 0.3f, 0.f, 2.5f, FRotator::ZeroRotator, TEXT("Cube"));
				for (int32 k = 0; k < 4; ++k) { Add(B, FVector(-3.5f - k * 1.6f, 0.f, -4.5f - (k % 2) * 0.6f), FVector(1.3f, 1.3f, 1.3f), Ivory, 0.4f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere")); }   // il rosario
			}
			else
			{
				for (int32 k = 0; k < 3; ++k) { Add(B, FVector(-6.f - k * 6.f, 0.f, 3.3f), FVector(5.5f, 7.f, 2.6f), Chitin, 0.2f, 0.2f, 0.f, FRotator(-8.f, 0.f, 0.f), TEXT("Sphere")); }   // le placche
				for (float X : { -10.f, -16.f }) { Add(B, FVector(X, 0.f, 5.f), FVector(5.f, 0.8f, 0.8f), Chitin * 0.6f, 0.2f, 0.2f, 0.f, FRotator(-40.f, 0.f, 0.f), TEXT("Cube")); }   // gli aculei
				Add(B, FVector(-14.f, 0.f, -4.f), FVector(3.f, 3.f, 3.f), BugGlow, 0.3f, 0.f, 3.f, FRotator::ZeroRotator, TEXT("Sphere"));
			}
		}
		else if (bBug)
		{
			// gli artigli sul dorso della mano
			for (int32 k = 0; k < 3; ++k) { Add(B, FVector(3.f, HB.Value == 0 ? 3.2f : 0.f, (HB.Value == 0 ? 1.f : 2.f) - k * 2.f), FVector(4.f, 0.7f, 0.7f), Chitin * 0.5f, 0.2f, 0.2f, 0.f, FRotator(-15.f, 0.f, 0.f), TEXT("Cube")); }
		}
		else if (bTech)
		{
			Add(B, FVector(-0.6f, HB.Value == 0 ? 3.4f : 0.f, 1.5f), FVector(3.f, 0.5f, 2.f), Dark, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cube"));   // la piastra del guanto
		}
	}
	// la MANO DEI POTERI (tasto Q): ogni fazione la sua. Le dita sono in PowerFingers (base, punta) x4 e poi il pollice.
	if (PowerHand)
	{
		const int32 NFirst = PowerExtrasStart = FactionExtras.Num();
		const int32 NF = PowerFingers.Num() - 1;   // l'ultimo e' il pollice
		for (int32 i = 0; i + 1 < NF; i += 2)
		{
			USceneComponent* Fi = PowerFingers[i];
			USceneComponent* Tip = PowerFingers[i + 1];
			if (!Fi || !Tip) { continue; }
			const int32 Fn = i / 2;
			const float L = (Fn == 0 || Fn == 3) ? 0.85f : 1.f;
			if (bBug)
			{
				// FNORD: la chitina sulle falangi e un artiglio ricurvo al posto dell'unghia
				Add(Fi, FVector(2.2f * L, 0.f, 0.95f), FVector(4.2f * L, 2.f, 0.8f), Chitin, 0.2f, 0.2f, 0.f, FRotator(3.f, 0.f, 0.f), TEXT("Sphere"));
				Add(Tip, FVector(1.6f * L, 0.f, 0.85f), FVector(3.2f * L, 1.8f, 0.7f), Chitin, 0.2f, 0.2f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
				Add(Tip, FVector(3.9f * L + 1.f, 0.f, -0.2f), FVector(3.4f, 0.75f, 1.f), Chitin * 0.45f, 0.15f, 0.3f, 0.f, FRotator(22.f, 0.f, 0.f), TEXT("Cube"));
				Add(Tip, FVector(3.9f * L + 2.6f, 0.f, -0.9f), FVector(1.8f, 0.5f, 0.6f), Chitin * 0.35f, 0.15f, 0.3f, 0.f, FRotator(45.f, 0.f, 0.f), TEXT("Cube"));
			}
			else if (bHoly)
			{
				// FEDELI: un anello d'oro per dito; sull'indice e sul mignolo l'anello ha la runa che brilla
				Add(Fi, FVector(1.2f * L, 0.f, 0.f), FVector(2.4f, 2.4f, 0.7f), Gold, 0.2f, 1.f, 0.f, FRotator(90.f, 0.f, 0.f), TEXT("Cylinder"));
				if (Fn == 0 || Fn == 3) { Add(Fi, FVector(1.2f * L, 0.f, 1.15f), FVector(0.8f, 0.8f, 0.3f), GoldGlow, 0.3f, 0.f, 3.f, FRotator::ZeroRotator, TEXT("Cube")); }
				Add(Tip, FVector(3.5f * L, 0.f, 0.f), FVector(1.1f, 1.5f, 1.5f), Ivory, 0.5f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));   // la punta d'avorio
			}
			else
			{
				// SEGUACI: le piastre d'acciaio sulle falangi e un led rosso in punta
				Add(Fi, FVector(2.2f * L, 0.f, 0.95f), FVector(3.9f * L, 1.75f, 0.45f), Dark, 0.25f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cube"));
				Add(Tip, FVector(1.7f * L, 0.f, 0.85f), FVector(3.f * L, 1.55f, 0.4f), Dark, 0.25f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cube"));
				Add(Tip, FVector(3.1f * L, 0.f, 1.1f), FVector(0.55f, 0.55f, 0.25f), Red, 0.3f, 0.f, 4.f, FRotator::ZeroRotator, TEXT("Cube"));
			}
		}
		if (USceneComponent* Th = PowerFingers.Num() > 0 ? PowerFingers.Last() : nullptr)
		{
			if (bBug) { Add(Th, FVector(5.4f, 0.f, -0.2f), FVector(3.f, 0.8f, 1.f), Chitin * 0.45f, 0.15f, 0.3f, 0.f, FRotator(20.f, 0.f, 0.f), TEXT("Cube")); }
			else if (bHoly) { Add(Th, FVector(2.2f, 0.f, 0.f), FVector(2.6f, 2.6f, 0.8f), Gold, 0.2f, 1.f, 0.f, FRotator(90.f, 0.f, 0.f), TEXT("Cylinder")); }
			else { Add(Th, FVector(2.4f, 0.f, 1.f), FVector(4.f, 1.8f, 0.45f), Dark, 0.25f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cube")); }
		}
		// il dorso e l'avambraccio
		if (bBug)
		{
			for (int32 k = 0; k < 2; ++k) { Add(PowerHand, FVector(-6.f - k * 4.f, 0.f, 3.2f), FVector(4.f, 6.f, 2.f), Chitin, 0.2f, 0.2f, 0.f, FRotator(-8.f, 0.f, 0.f), TEXT("Sphere")); }   // le placche
			for (float X : { -6.f, -10.f }) { Add(PowerHand, FVector(X, 0.f, 4.6f), FVector(3.6f, 0.6f, 0.6f), Chitin * 0.5f, 0.2f, 0.2f, 0.f, FRotator(-40.f, 0.f, 0.f), TEXT("Cube")); }   // gli aculei
			for (int32 s : { -1, 1 }) { Add(PowerHand, FVector(-5.5f, s * 3.7f, 0.2f), FVector(1.8f, 1.1f, 1.4f), BugGlow, 0.3f, 0.f, 3.f, FRotator::ZeroRotator, TEXT("Sphere")); }   // le sacche che pulsano
			for (int32 s : { -1, 1 }) { Add(PowerHand, FVector(-3.5f, s * 4.f, 0.5f), FVector(4.f, 0.7f, 0.8f), Chitin * 0.45f, 0.2f, 0.2f, 0.f, FRotator(0.f, s * -25.f, 0.f), TEXT("Cube")); }   // le mandibole del polso
		}
		else if (bHoly)
		{
			for (float X : { -6.5f }) { Add(PowerHand, FVector(X, 0.f, -0.5f), FVector(8.1f, 8.1f, 0.9f), Gold, 0.2f, 1.f, 0.f, FRotator(96.f, 0.f, 0.f), TEXT("Cylinder")); }   // le fasce d'oro
			for (int32 k = 0; k < 3; ++k) { Add(PowerHand, FVector(-7.2f - k * 1.2f, 0.f, 3.7f), FVector(0.9f, 0.25f, 0.6f), GoldGlow, 0.3f, 0.f, 3.f, FRotator(0.f, 0.f, k * 30.f), TEXT("Cube")); }   // le rune
			for (int32 k = 0; k < 4; ++k) { Add(PowerHand, FVector(-3.f - k * 1.1f, 0.f, -4.2f - (k % 2) * 0.5f - k * 0.3f), FVector(0.9f, 0.9f, 0.9f), Ivory, 0.4f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere")); }   // il rosario
			Add(PowerHand, FVector(-7.5f, 0.f, -6.6f), FVector(0.3f, 0.3f, 2.f), Gold, 0.2f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cube"));   // la croce
			Add(PowerHand, FVector(-7.5f, 0.f, -6.2f), FVector(1.2f, 0.3f, 0.3f), Gold, 0.2f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cube"));
		}
		else
		{
			Add(PowerHand, FVector(-8.f, 0.f, -0.7f), FVector(8.3f, 8.3f, 5.f), Dark, 0.25f, 1.f, 0.f, FRotator(96.f, 0.f, 0.f), TEXT("Cylinder"));   // il bracciale
			Add(PowerHand, FVector(-8.f, 0.f, 3.7f), FVector(2.f, 2.f, 0.6f), Dark * 0.6f, 0.2f, 1.f, 0.f, FRotator(6.f, 0.f, 0.f), TEXT("Cylinder"));   // la ghiera dell'occhio
			Add(PowerHand, FVector(-8.f, 0.f, 4.f), FVector(1.2f, 1.2f, 0.5f), Red, 0.2f, 0.f, 3.f, FRotator(6.f, 0.f, 0.f), TEXT("Sphere"));        // l'occhio rosso
			for (int32 s : { -1, 1 }) { Add(PowerHand, FVector(-8.f, s * 4.25f, -0.7f), FVector(4.f, 0.3f, 0.4f), Red, 0.4f, 0.f, 1.5f, FRotator::ZeroRotator, TEXT("Cube")); }   // le linee rosse
			for (int32 s : { -1, 1 }) { Add(PowerHand, FVector(-3.5f, s * 3.6f, 0.2f), FVector(0.5f, 0.5f, 3.f), Dark * 0.5f, 0.4f, 0.5f, 0.f, FRotator(90.f, 0.f, 0.f), TEXT("Cylinder")); }   // i cavi
		}
		// la mano nascosta resta nascosta: i pezzi nuovi seguono la sua visibilita'
		for (int32 k = NFirst; k < FactionExtras.Num(); ++k)
		{
			if (USceneComponent* X = FactionExtras[k].Get()) { X->SetVisibility(PowerHand->IsVisible()); }
		}
	}
	// le gambe (si vedono guardando in basso) e il busto (in terza persona)
	TArray<UStaticMeshComponent*> Upper;
	for (int32 s = 0; s < 2; ++s)
	{
		if (BodyKnee[s])
		{
			if (bTech) { Add(BodyKnee[s], FVector(8.f, 0.f, 0.f), FVector(6.f, 12.f, 12.f), Dark, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere")); Add(BodyKnee[s], FVector(11.f, 0.f, 0.f), FVector(1.f, 4.f, 1.f), Red, 0.3f, 0.f, 4.f, FRotator::ZeroRotator, TEXT("Cube")); }
			else if (bHoly) { Add(BodyKnee[s], FVector(7.f, 0.f, -18.f), FVector(3.f, 13.f, 30.f), Gold, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cube")); }   // gli schinieri d'oro
			else
			{
				Add(BodyKnee[s], FVector(8.f, 0.f, 2.f), FVector(10.f, 3.f, 3.f), Chitin * 0.6f, 0.2f, 0.2f, 0.f, FRotator(-30.f, 0.f, 0.f), TEXT("Cube"));   // lo sperone del ginocchio
				Add(BodyKnee[s], FVector(4.f, 0.f, -16.f), FVector(8.f, 14.f, 26.f), Chitin, 0.2f, 0.2f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			}
		}
		if (BodyHip[s] && bHoly)
		{
			Upper.Add(Add(BodyHip[s], FVector(4.f, 0.f, -26.f), FVector(4.f, 18.f, 44.f), Ivory, 0.8f, 0.f, 0.f, FRotator(-6.f, 0.f, 0.f), TEXT("Cube")));   // la tonaca
		}
	}
	if (BodyTorso)
	{
		if (bBug)
		{
			for (int32 s : { -1, 1 })
			{
				Upper.Add(Add(BodyTorso, FVector(6.f, s * 5.f, 88.f), FVector(1.f, 1.f, 22.f), Chitin, 0.2f, 0.2f, 0.f, FRotator(25.f, 0.f, s * 20.f), TEXT("Cylinder")));   // le antenne
				Upper.Add(Add(BodyTorso, FVector(12.f, s * 4.f, 64.f), FVector(8.f, 2.f, 2.f), Chitin * 0.5f, 0.2f, 0.2f, 0.f, FRotator(-20.f, s * 25.f, 0.f), TEXT("Cube")));   // le mandibole
				Upper.Add(Add(BodyTorso, FVector(-24.f, s * 14.f, 30.f), FVector(4.f, 26.f, 50.f), Chitin, 0.15f, 0.3f, 0.f, FRotator(10.f, 0.f, s * -25.f), TEXT("Sphere")));   // le elitre
				Upper.Add(Add(BodyTorso, FVector(9.f, s * 5.f, 73.f), FVector(4.f, 4.f, 4.f), BugGlow, 0.3f, 0.f, 4.f, FRotator::ZeroRotator, TEXT("Sphere")));   // gli occhi
			}
		}
		else if (bHoly)
		{
			Upper.Add(Add(BodyTorso, FVector(0.f, 0.f, 95.f), FVector(26.f, 26.f, 1.5f), GoldGlow, 0.3f, 0.f, 2.f, FRotator::ZeroRotator, TEXT("Cylinder")));   // l'aureola
			Upper.Add(Add(BodyTorso, FVector(14.f, 0.f, 30.f), FVector(1.f, 4.f, 16.f), Gold, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cube")));    // la croce sul petto
			Upper.Add(Add(BodyTorso, FVector(14.f, 0.f, 34.f), FVector(1.f, 12.f, 3.f), Gold, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cube")));
		}
		else
		{
			Upper.Add(Add(BodyTorso, FVector(10.f, 0.f, 73.f), FVector(6.f, 18.f, 6.f), Dark, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cube")));     // il visore
			Upper.Add(Add(BodyTorso, FVector(13.f, 0.f, 73.f), FVector(1.f, 14.f, 2.f), Red, 0.3f, 0.f, 6.f, FRotator::ZeroRotator, TEXT("Cube")));
			Upper.Add(Add(BodyTorso, FVector(16.f, 0.f, 30.f), FVector(2.f, 6.f, 6.f), Red, 0.3f, 0.f, 5.f, FRotator::ZeroRotator, TEXT("Sphere")));    // l'occhio sul petto
		}
	}
	for (UStaticMeshComponent* M : Upper)
	{
		M->SetOwnerNoSee(true);   // chi lo indossa non vede il proprio busto (solo l'ombra)
		M->bCastHiddenShadow = true;
		M->SetCastShadow(true);
	}
	TakeAttacks(F);   // (Claude di Simo) Terra/EyeFactionShot.cpp
	ApplyFpHands(F);
	ApplyFpLegs(F);
	// (Claude di Simo) col corpo vero quello vecchio a cubi resta spento anche nei pezzi appena aggiunti (si vedevano occhi e antenne volanti)
	if (BodyRoot && !BodyRoot->IsVisible()) { BodyRoot->SetVisibility(false, true); }
	PaintFirstPerson();
	RefreshViewModel();   // i pezzi nuovi sulle armi: disegnati in prima persona come il resto
}

void AEyeSurvivor::PaintFirstPerson()
{
	const FEyeStyle St = FEyeStyle::Unpack(Style);
	for (const TWeakObjectPtr<USceneComponent>& X : FactionExtras) { St.Paint(Cast<UStaticMeshComponent>(X.Get())); }
}

// ----------------------------------------------------------------------
// (Claude di Manu) LE MANI IN PRIMA PERSONA FATTE IN BLENDER (Tools/mani_blender.py): guanto rosso e nero (Seguaci),
// mani di luce con l'oro (Fedeli), chitina e artigli (Fnord). Le scatole di prima restano (nascoste) solo se mancano i modelli.
// ----------------------------------------------------------------------
namespace
{
	int32 GFpKind = 0;   // la classe di chi si sta vestendo adesso (FpHand, ApplyFpHands)
	bool GFpHero = false;   // (Claude di Manu) il protagonista della campagna: sinistra di ferro, destra di ceramica
	UStaticMesh* FpMesh(const TCHAR* S, const TCHAR* Piece, bool bRight = false)
	{
		if (GFpHero && FCString::Strcmp(S, TEXT("N")) == 0)
		{
			const FString K = FString::Printf(TEXT("SM_FP%s_%s"), bRight ? TEXT("KPD") : TEXT("KP"), Piece);
			if (UStaticMesh* KM = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/%s.%s"), *K, *K))) { return KM; }
		}
		if (GFpKind > 0)
		{
			// (Claude di Simo) LE MANI DELLE NOVE CLASSI (Tools/mani_classi_blender.py)
			static const TCHAR* const Cls[3][3] = { { TEXT("KF"), TEXT("KA"), TEXT("KN") }, { TEXT("FG"), TEXT("FA"), TEXT("FC") }, { TEXT("QR"), TEXT("QV"), TEXT("QP") } };
			const int32 Fc = FCString::Strcmp(S, TEXT("N")) == 0 ? 0 : (FCString::Strcmp(S, TEXT("O")) == 0 ? 1 : 2);
			if (Fc == 2 && (FCString::Strcmp(Piece, TEXT("Dito")) == 0 || FCString::Strcmp(Piece, TEXT("Punta")) == 0 || FCString::Strcmp(Piece, TEXT("Pollice")) == 0)) { return nullptr; }   // gli Fnord non hanno dita: la zampa finisce in una lama (Simo)
			const FString K = FString::Printf(TEXT("SM_FP%s_%s"), Cls[Fc][FMath::Clamp(GFpKind, 1, 3) - 1], Piece);
			if (UStaticMesh* KM = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/%s.%s"), *K, *K))) { return KM; }
		}
		// (Claude di Simo) i corpi nuovi (Tools/prima_blender.py): i Seguaci hanno la destra di metallo e la sinistra di carne
		const TCHAR* New = FCString::Strcmp(S, TEXT("N")) == 0 ? (bRight ? TEXT("IM") : TEXT("IC")) : (FCString::Strcmp(S, TEXT("O")) == 0 ? TEXT("S") : TEXT("W"));
		const FString M = FString::Printf(TEXT("SM_FP%s_%s"), New, Piece);
		if (UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/%s.%s"), *M, *M))) { return SM; }
		const FString N = FString::Printf(TEXT("SM_FP%s_%s"), S, Piece);
		return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/%s.%s"), *N, *N));
	}
	void HideBoxes(USceneComponent* Root, const USceneComponent* Keep, const TArray<TObjectPtr<UStaticMeshComponent>>& KeepToo)
	{
		if (!Root) { return; }
		TArray<USceneComponent*> All;
		Root->GetChildrenComponents(true, All);
		for (USceneComponent* C : All)
		{
			UStaticMeshComponent* M = Cast<UStaticMeshComponent>(C);
			if (!M || KeepToo.Contains(M)) { continue; }
			if (Keep && (M == Keep || M->IsAttachedTo(Keep))) { continue; }
			M->SetHiddenInGame(true); M->ComponentTags.AddUnique(TEXT("EyeVecchiaScatola"));   // (Claude di Manu) nascosta per sempre: PutAwayView
		}
	}
}

float AEyeSurvivor::Presa(int32 i)
{
	static float P[16] = { -48.f, -5.f, 2.f, 4.f, -3.5f, 12.f, 1.f, 25.f, 20.f, -75.f, -10.f, 22.f, -70.f, 62.f, 0.72f, 1.2f };
	static bool bRead = false;
	if (!bRead)
	{
		bRead = true;
		FString S; TArray<FString> L;
		if (FParse::Value(FCommandLine::Get(), TEXT("EyePresa="), S, false)) { S.ParseIntoArray(L, TEXT("_")); for (int32 k = 0; k < L.Num() && k < 16; ++k) { if (L[k] != TEXT("x")) { P[k] = FCString::Atof(*L[k]); } } }
	}
	return P[i];
}

USceneComponent* AEyeSurvivor::FpHand(USceneComponent* Parent, const TCHAR* S, const FVector& At, const FQuat& Q, float Scale, bool bMirror, const float Curl[4], float Thumb, float ArmPitch, float ArmYaw, float ArmLen, bool bWrap)
{
	// una mano in posa fissa (per le armi): stesse giunture della mano dei poteri
	GFpKind = GetKind(); GFpHero = GFpKind == 0 && EyeStory::Hero(this);
	auto Mk = [this, bMirror](USceneComponent* P, UStaticMesh* SM, const FVector& L, const FRotator& R, const FVector& Sc) -> USceneComponent*
	{
		USceneComponent* C = nullptr;
		if (SM)
		{
			UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
			M->SetStaticMesh(SM); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false);
			M->ComponentTags.Add(bMirror ? TEXT("EyeFpD") : TEXT("EyeFpS"));   // di quale braccio (ShowFpBare)
			C = M;
		}
		else { C = NewObject<USceneComponent>(this); }
		C->SetupAttachment(P); C->SetRelativeLocationAndRotation(L, R); C->SetRelativeScale3D(Sc);
		C->RegisterComponent();
		C->SetVisibility(P->IsVisible(), false);
		FactionExtras.Add(C);
		return C;
	};
	USceneComponent* H = Mk(Parent, nullptr, At, Q.Rotator(), FVector(Scale, bMirror ? -Scale : Scale, Scale));
	Mk(H, FpMesh(S, TEXT("Palmo"), bMirror), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.f));
	UStaticMesh* Up = ArmLen < 1.f ? FpMesh(S, TEXT("Omero"), bMirror) : nullptr;   // (in cabina no: la' le mani stanno sui comandi)
	// attaccate all'arma e non alla mano: la destra e' specchiata, e girare un pezzo dentro uno specchio lo manda storto
	USceneComponent* Fore = Mk(Up ? Parent : H, FpMesh(S, TEXT("Braccio"), bMirror), FVector::ZeroVector, FRotator(ArmPitch, ArmYaw, 0.f), FVector(ArmLen, 1.f, 1.f));
	if (Up)
	{
		FFpArm& A = FpArms.AddDefaulted_GetRef();
		A.Hand = H; A.Fore = Fore; A.bRight = bMirror;
		A.Upper = Mk(Parent, Up, FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.f));
	}   // (Manu) corto: intero arrivava fino alla faccia
	for (int32 f = 0; f < 4; ++f)
	{
		const float Lf = (f == 0 || f == 3) ? 0.85f : 1.f;
		USceneComponent* Fi = Mk(H, FpMesh(S, TEXT("Dito"), bMirror), FVector(5.2f, -2.85f + f * 1.9f, 0.3f), FRotator(Curl[f], 0.f, 0.f), FVector(Lf));
		Mk(Fi, FpMesh(S, TEXT("Punta"), bMirror), FVector(4.4f, 0.f, 0.f), FRotator(Curl[f] * (bWrap ? 1.1f : 0.95f), 0.f, 0.f), FVector(1.f));
	}
	if (bWrap)
	{
		// il pollice gira attorno al manico dall'altra parte e si chiude sopra le dita
		USceneComponent* Th = Mk(H, FpMesh(S, TEXT("Pollice"), bMirror), FVector(-0.2f, -3.7f, 0.9f), FRotator(76.f, 0.f, 0.f), FVector(0.76f, 0.92f, 0.92f));
		Mk(Th, FpMesh(S, TEXT("Punta"), bMirror), FVector(5.4f, 0.f, 0.f), FRotator(-36.f, 0.f, 0.f), FVector(1.25f, 1.08f, 1.08f));
		return H;
	}
	Mk(H, FpMesh(S, TEXT("Pollice"), bMirror), FVector(1.f, -3.6f, 0.6f), FRotator(10.f + Thumb * 0.35f, -45.f + Thumb * 0.5f, -20.f), FVector(1.f));
	return H;
}

void AEyeSurvivor::UpdateFpArms()
{
	// (Claude di Manu) come nei giochi veri: le braccia vanno dalle mani alle spalle senza tagli. La spalla sta ferma sotto e
	// di lato alla testa, il gomito in basso e in fuori; avambraccio e braccio si allungano un poco se la mano va lontano.
	if (!Camera || FpArms.Num() == 0) { return; }
	// (Claude di Manu) viste da fuori le braccia partono dalle spalle del corpo, non da sotto gli occhi
	const FTransform Cam = bRigOut && ViewRoot ? FTransform(ViewRoot->GetComponentQuat(), ViewRoot->GetComponentLocation()) : Camera->GetComponentTransform();
	const FTransform Body = bRigOut ? Avatar.RigFrame() : FTransform::Identity;
	for (const FFpArm& A : FpArms)
	{
		USceneComponent* H = A.Hand.Get(); USceneComponent* F = A.Fore.Get(); USceneComponent* U = A.Upper.Get();
		if (!H || !F || !U || !H->IsVisible()) { continue; }
		const FTransform HT = H->GetComponentTransform();
		const float Sc = (float)HT.GetScale3D().GetAbsMax(), Side = A.bRight ? 1.f : -1.f;
		if (Sc < 0.02f) { F->SetWorldScale3D(FVector(0.001f)); U->SetWorldScale3D(FVector(0.001f)); continue; }   // l'arma messa via in terza persona
		const FVector Wrist = HT.TransformPosition(FVector(-3.f, 0.f, 0.f));
		const FVector Shoulder = bRigOut ? Body.TransformPosition(Faction == 1 ? FVector(-2.f, Side * 15.f, -16.f) + A.Shift * 0.4f : FVector(-2.2f, Side * 20.3f, -1.9f) + A.Shift) : Cam.TransformPosition(FVector(-9.f, Side * 19.f, -23.f) + A.Shift);
		const float L1 = 28.f, L2 = 24.f * FMath::Clamp(Sc, 0.6f, 1.f);
		const FVector To = Wrist - Shoulder;
		const float D = FMath::Max(1.f, (float)To.Size()), Grow = FMath::Max(1.f, D / ((L1 + L2) * 0.985f));
		const float a = L1 * Grow, b = L2 * Grow;
		const FVector X = To / D;
		const float Along = FMath::Clamp((a * a - b * b + D * D) / (2.f * D), -a, a);
		FVector Pole = Cam.TransformVectorNoScale(FVector(-0.25f, Side * (A.bUp ? 1.2f : 0.55f), A.bUp ? 0.7f : -1.f));
		Pole = (Pole - X * FVector::DotProduct(Pole, X)).GetSafeNormal();
		const FVector Elbow = Shoulder + X * Along + Pole * FMath::Sqrt(FMath::Max(0.f, a * a - Along * Along));
		// l'avambraccio: +X verso il polso, il dorso (-Z) come quello della mano; lungo da -27 a -3 nel modello
		const FVector FX = (Wrist - Elbow).GetSafeNormal(), Back = HT.TransformVector(FVector::UpVector).GetSafeNormal();
		F->SetWorldLocationAndRotation(Elbow + FX * (27.f * b / 24.f), FRotationMatrix::MakeFromXZ(FX, Back).ToQuat());
		const float Thick = FMath::Max(Sc, 0.8f), Flip = A.bRight ? -1.f : 1.f;
		F->SetWorldScale3D(FVector(b / 24.f, Flip * Sc, Sc));
		const FVector UX = (Elbow - Shoulder).GetSafeNormal();
		U->SetWorldLocationAndRotation(Elbow, FRotationMatrix::MakeFromXZ(UX, -Cam.GetRotation().GetAxisZ()).ToQuat());
		U->SetWorldScale3D(FVector(a / 28.f, Flip * Thick, Thick) * FVector(1.f, 0.85f, 0.85f));
	}
}

void AEyeSurvivor::UpdateCabinHands()
{
	// (Claude di Manu) seduto in cabina si vedono le proprie mani: la destra stringe la cloche, la sinistra la manetta, e vanno con loro
	const FEyeCockpit* Ck = nullptr;
	if (bCockpitCam && !bDead && !bPhotoMode)
	{
		if (const AEyeWingShip* WS = AEyeWingShip::PilotedBy(this)) { Ck = &WS->GetCockpit(); }
		else if (const AEyeTerraBase* B = AEyeTerraBase::Get(this); B && B->GetPilot() == this && B->GetShipCam() == 0) { Ck = &B->GetCockpit(); }
	}
	USceneComponent* On[2] = { Ck ? Ck->GetThrottle() : nullptr, Ck ? Ck->GetStick() : nullptr };
	const bool bLegs = Faction == EyeFaction::Fnord;   // niente mani: le due zampe davanti nelle prese
	bool bAny = false;
	for (int32 i = 0; i < 2; ++i)
	{
		// H tiene tutto il braccio (mano, avambraccio, braccio): si accende e si spegne intero
		USceneComponent* H = CabinHand[i].Get();
		if (!On[i] || (LostLimbs & (i ? EyeLimb::ArmR : EyeLimb::ArmL))) { if (H && H->IsVisible()) { H->SetVisibility(false, true); } continue; }
		if (H && H->GetAttachParent() != On[i])
		{
			TArray<USceneComponent*> Old;
			H->GetChildrenComponents(true, Old);
			for (USceneComponent* C : Old) { FactionExtras.Remove(C); C->DestroyComponent(); }
			FactionExtras.Remove(H);
			H->DestroyComponent();
			H = nullptr;
		}
		if (!H)
		{
			H = NewObject<USceneComponent>(this);
			H->SetupAttachment(On[i]);
			H->RegisterComponent();
			FactionExtras.Add(H);
			CabinHand[i] = H;
			if (bLegs)
			{
				for (const TCHAR* N : { TEXT("Femore"), TEXT("Tibia") })
				{
					UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
					M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_W_%s.SM_W_%s"), N, N)));
					M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false);
					M->SetupAttachment(H); M->RegisterComponent();
					FactionExtras.Add(M);
				}
			}
			else
			{
				const TCHAR* S = Faction == EyeFaction::Faithful ? TEXT("O") : TEXT("N");
				static const float Grip[4] = { 62.f, 78.f, 84.f, 88.f }, Lever[4] = { 66.f, 72.f, 76.f, 80.f };
				FpArms.RemoveAll([](const FFpArm& A) { return !A.Hand.IsValid(); });
				// destra: il pugno attorno alla leva, pollice in su. Sinistra: il palmo sopra il pomello, dita in avanti
				if (i) { FpHand(H, S, FVector(-4.f, 3.6f, 20.f), FQuat(FVector::ForwardVector, HALF_PI), 1.f, true, Grip, 55.f, -14.f, 10.f, 0.95f); }
				else { FpHand(H, S, FVector(-3.f, 0.f, 25.f), FRotator(-24.f, 0.f, 0.f).Quaternion() * FQuat(FVector::ForwardVector, PI), 1.f, false, Lever, 40.f, -16.f, -6.f, 0.95f); }
			}
		}
		if (!H->IsVisible()) { H->SetVisibility(true, true); }
		bAny = true;
		if (bLegs && H->GetNumChildrenComponents() >= 2)
		{
			// l'anca sotto e di lato agli occhi, il ginocchio in alto e in fuori, la punta nella presa (che si muove col comando)
			const FTransform Seat(Camera->GetComponentQuat(), Ck->GetEye());
			const float Sd = i ? 1.f : -1.f;
			FTransform Fe, Ti;
			FEyeCockpit::SolveLeg(Seat.TransformPosition(FVector(6.f, Sd * 30.f, -34.f)), On[i]->GetComponentTransform().TransformPosition(FEyeCockpit::SocketTip(i)),
				Seat.TransformVectorNoScale(FVector(-0.1f, Sd * 0.75f, 0.8f)), 0.5f, Fe, Ti);
			H->GetChildComponent(0)->SetWorldTransform(Fe);
			H->GetChildComponent(1)->SetWorldTransform(Ti);
		}
	}
	if (bAny && !bLegs) { UpdateFpArms(); }
}

void AEyeSurvivor::ShowFpBare()
{
	const uint8 Want = BareParts & EyeLimb::Arms;
	if (Want == FpBareShown) { return; }
	FpBareShown = Want;
	for (const TWeakObjectPtr<USceneComponent>& X : FactionExtras)
	{
		UStaticMeshComponent* M = Cast<UStaticMeshComponent>(X.Get());
		if (!M || !M->GetStaticMesh()) { continue; }
		const bool bD = M->ComponentHasTag(TEXT("EyeFpD"));
		if (!bD && !M->ComponentHasTag(TEXT("EyeFpS"))) { continue; }
		FString St, Piece;
		if (!M->GetStaticMesh()->GetName().RightChop(5).Split(TEXT("_"), &St, &Piece)) { continue; }   // SM_FP<stile>_<pezzo>
		if (St != TEXT("QR")) { St.RemoveFromEnd(TEXT("R")); }   // QR e' la Regina, non una mano rovinata
		if (Want & (bD ? EyeLimb::ArmR : EyeLimb::ArmL)) { St += TEXT("R"); }
		const FString N = TEXT("SM_FP") + St + TEXT("_") + Piece;
		if (UStaticMesh* New = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/%s.%s"), *N, *N))) { M->SetStaticMesh(New); }
	}
}

void AEyeSurvivor::ApplyFpHands(int32 F)
{
	const TCHAR* S = F == EyeFaction::Faithful ? TEXT("O") : (F == EyeFaction::Fnord ? TEXT("V") : TEXT("N"));
	GFpKind = GetKind(); GFpHero = GFpKind == 0 && EyeStory::Hero(this);
	if (!FpMesh(S, TEXT("Palmo"))) { return; }   // niente modelli: restano le scatole
	// --- la mano dei poteri: via le scatole (non il globo e le particelle), i pezzi veri sulle stesse giunture
	if (PowerHand)
	{
		HideBoxes(PowerHand, PowerOrb, PowerMotes);
		if (UStaticMeshComponent* PM = Cast<UStaticMeshComponent>(PowerHand.Get())) { PM->SetHiddenInGame(true, false); PM->ComponentTags.AddUnique(TEXT("EyeVecchiaScatola")); }
		auto Put = [this](USceneComponent* P, UStaticMesh* SM, const FVector& Sc)
		{
			if (!P || !SM) { return; }
			UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
			M->SetStaticMesh(SM); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false);
			M->SetupAttachment(P); M->SetRelativeScale3D(Sc); M->RegisterComponent();
			M->ComponentTags.Add(TEXT("EyeFpS"));
			M->SetVisibility(PowerHand->IsVisible(), false);
			FactionExtras.Add(M);
		};
		Put(PowerHand, FpMesh(S, TEXT("Braccio")), FVector(1.f));
		Put(PowerHand, FpMesh(S, TEXT("Palmo")), FVector(1.f));
		const int32 NF = PowerFingers.Num() - 1;
		for (int32 i = 0; i + 1 < NF; i += 2)
		{
			const int32 Fn = i / 2;
			const float Lf = (Fn == 0 || Fn == 3) ? 0.85f : 1.f;
			Put(PowerFingers[i], FpMesh(S, TEXT("Dito")), FVector(Lf));
			Put(PowerFingers[i + 1], FpMesh(S, TEXT("Punta")), FVector(Lf));
		}
		if (NF >= 0 && PowerFingers.IsValidIndex(NF)) { Put(PowerFingers[NF], FpMesh(S, TEXT("Pollice")), FVector(1.f)); }
	}
	// --- le mani sulle armi: la destra stringe l'impugnatura (indice sul grilletto), la sinistra regge la canna da sotto
	for (const TPair<TWeakObjectPtr<USceneComponent>, uint8>& HB : HandBones)
	{
		USceneComponent* B = HB.Key.Get();
		if (!B) { continue; }
		HideBoxes(B, nullptr, PowerMotes);
		if (UStaticMeshComponent* BM = Cast<UStaticMeshComponent>(B)) { BM->SetHiddenInGame(true, false); BM->ComponentTags.AddUnique(TEXT("EyeVecchiaScatola")); }   // l'osso stesso e' una scatola
		if ((HB.Value == 0 || HB.Value == 2) && B->GetAttachParent() == Guns[3].Moving)
		{
			// (Claude di Manu) IL MANICO DEL PICCONE: due pugni chiusi attorno al legno (dritto lungo Z), le dita da una parte
			// e il pollice dall'altra; i polsi arrivano dal basso, uno per lato
			const bool bRight = HB.Value == 0;
			const float C = Presa(13), Sc = Presa(14);
			const float Fist[4] = { C - 2.f, C, C, C + 4.f };
			B->SetRelativeLocationAndRotation(FVector(6.f, 0.f, bRight ? Presa(6) : Presa(5)), FRotator(0.f, bRight ? Presa(10) : Presa(7), 0.f));
			FpHand(B, S, FVector(-3.6f * Sc, (bRight ? 3.9f : -3.9f) * Sc, 0.f), FQuat(FVector::ForwardVector, bRight ? HALF_PI : -HALF_PI), Sc, bRight, Fist, 0.f, bRight ? Presa(11) : Presa(8), bRight ? Presa(12) : Presa(9), FMath::Min(Presa(15), 0.9f), true);   // (braccio intero fino alla spalla: visto da fuori restava staccato)
			continue;
		}
		if (HB.Value == 0)
		{
			static const float Grip[4] = { 28.f, 78.f, 84.f, 88.f };
			// dita in avanti, palmo verso sinistra (verso l'impugnatura), pollice in su: specchiata (la destra)
			const FQuat Q(FVector::ForwardVector, HALF_PI);
			FpHand(B, S, FVector(-2.6f, 2.7f, 0.4f), Q, 0.72f, true, Grip, 55.f, 12.f, 14.f);
		}
		else if (HB.Value == 2)
		{
			static const float Hold[4] = { 62.f, 66.f, 70.f, 74.f };
			// palmo in su sotto la canna, dita verso destra che salgono sul fianco, pollice a sinistra in avanti
			const FQuat Q(FVector::UpVector, FMath::DegreesToRadians(72.f));
			FpHand(B, S, FVector(-1.f, -3.2f, -3.6f), Q, 0.72f, false, Hold, 20.f, 42.f, -25.f);
		}
	}
	FpBareShown = 0;
	BuildMeleeRig(S);   // (Claude di Manu) le mani nude e la gamba per il corpo a corpo
	BuildFpDrum();
}

// ----------------------------------------------------------------------
// (Claude di Manu) LE GAMBE IN PRIMA PERSONA: guardando in basso si vede il corpo della fazione, non le gambe a scatole.
// Rossi: cosce e stinchi del modello sugli stessi snodi (anca e ginocchio); Fnord: il corpo di ragno con sei zampe che
// camminano col passo; Fedeli: niente gambe (si fluttua). Le scatole restano nascoste (le altre fazioni le riaccendono).
// ----------------------------------------------------------------------
void AEyeSurvivor::ApplyFpLegs(int32 F)
{
	for (const TWeakObjectPtr<UStaticMeshComponent>& M : FpLegHidden) { if (M.IsValid()) { M->SetHiddenInGame(false); } }
	FpLegHidden.Reset();
	FpSpiderLegs.Reset();
	if (!BodyPelvis || !BodyHip[0] || !BodyHip[1]) { return; }
	auto Mesh = [](const TCHAR* N) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_%s.SM_%s"), N, N)); };
	const bool bTech = F == EyeFaction::Eye, bHoly = F == EyeFaction::Faithful;
	UStaticMesh* Probe = bTech ? Mesh(TEXT("R_Coscia")) : (bHoly ? Mesh(TEXT("O_Cerchio")) : Mesh(TEXT("V_Corpo")));
	if (!Probe) { return; }   // niente modelli: restano le scatole
	// via le scatole del bacino (solo quelle attaccate al bacino, non il busto) e delle gambe
	auto Hide = [this](USceneComponent* Root, bool bDeep)
	{
		TArray<USceneComponent*> All;
		Root->GetChildrenComponents(bDeep, All);
		for (USceneComponent* C : All)
		{
			UStaticMeshComponent* M = Cast<UStaticMeshComponent>(C);
			if (!M || M->bHiddenInGame) { continue; }
			M->SetHiddenInGame(true);
			FpLegHidden.Add(M);
		}
	};
	Hide(BodyPelvis, false);
	Hide(BodyHip[0], true);
	Hide(BodyHip[1], true);
	auto Put = [this](USceneComponent* P, UStaticMesh* SM, const FVector& At, const FRotator& R = FRotator::ZeroRotator) -> USceneComponent*
	{
		if (!P || !SM) { return nullptr; }
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
		M->SetStaticMesh(SM); M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetupAttachment(P); M->SetRelativeLocationAndRotation(At, R); M->RegisterComponent();
		M->SetCastShadow(true);
		M->SetVisibility(BodyRoot && BodyRoot->IsVisible(), false);   // (Claude di Manu) col corpo unico questo resta spento: prima il ragno ne aveva due
		FactionExtras.Add(M);
		return M;
	};
	if (bTech)
	{
		for (int32 s = 0; s < 2; ++s)
		{
			const float S = s == 0 ? -1.f : 1.f;   // s = 0 e' la sinistra: i modelli "S"
			Put(BodyHip[s], Mesh(s == 0 ? TEXT("IF_CosciaS") : TEXT("IF_Coscia")), FVector(2.7f, S * 1.1f, 5.6f));
			Put(BodyKnee[s], Mesh(s == 0 ? TEXT("IF_StincoS") : TEXT("IF_Stinco")), FVector(2.7f, S * 1.1f, 2.8f));
		}
	}
	else if (!bHoly)
	{
		Put(BodyPelvis, Mesh(TEXT("WF_Corpo")), FVector(0.f, 0.f, -18.f));
		Put(BodyPelvis, Mesh(TEXT("WF_Addome")), FVector(-26.f, 0.f, -16.f));
		// (Manu) le zampe davanti piu' di lato e tutto un po' piu' basso: prima la zampa davanti a destra copriva l'angolo dello schermo
		static const float A[3] = { 78.f, 108.f, 142.f };
		for (int32 i = 0; i < 6; ++i)
		{
			const int32 sd = i < 3 ? -1 : 1, k = i % 3;
			const float Ar = FMath::DegreesToRadians(A[k]);
			USceneComponent* J = NewObject<USceneComponent>(this);
			J->SetupAttachment(BodyPelvis);
			J->SetRelativeLocationAndRotation(FVector(21.f * FMath::Cos(Ar) + 1.f, sd * 17.5f * FMath::Sin(Ar), -38.f), FRotator(0.f, sd * A[k], 0.f));
			J->RegisterComponent();
			FactionExtras.Add(J);
			Put(J, Mesh(TEXT("W_Zampa")), FVector::ZeroVector);
			FpSpiderLegs.Add(J);
		}
	}
}

