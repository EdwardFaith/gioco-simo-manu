// EYE IN THE SKY - (Claude di Manu) I BUCHI NEI SOLDATI DELLA FOLLA (quelli lontani, disegnati a istanze).
//
// Ogni soldato ricorda fino a sei ferite nello spazio del suo corpo; UEyeBodies le attacca ai pezzi che toccano e disegna solo
// quei pezzi col materiale coi cubetti (M_CorpoRotto). Le decide chi ospita; agli altri arrivano in fondo al pacchetto della folla.
// Quando il soldato diventa un nemico vero (vicino al giocatore) i buchi passano a lui, e tornano indietro quando si allontana.
#include "Terra/EyeHorde.h"

#include "Core/EyeCarve.h"
#include "Net/EyeNet.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Camera/PlayerCameraManager.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

namespace
{
	constexpr int32 WoundBytes = 7, MaxTail = WoundBytes * 12;   // il pacchetto resta sotto i 1000 byte: chi non ci sta va nel prossimo
	constexpr float SmallHole = 10.f, BigHole = 23.f;
	constexpr float TankNet = 4.f;   // i carri sono grandi: i loro numeri viaggiano divisi per 4
}

void AEyeHorde::AddWound(FUnit& U, const FVector& World, const FVector& Dir, float Radius, float Cap)
{
	const float Most = FMath::Max(Cap, BigHole);
	if (U.Kind == EyeHordeKind::Tank)
	{
		// il carro: buchi larghi nella corazza, dove tocca davvero
		const float R = FMath::Clamp(Radius * 3.2f, 42.f, 90.f);
		const FRotator Turn(0.f, U.ShowHP < 0.f ? U.Yaw : U.ShowYaw, 0.f);
		FVector Q = Turn.UnrotateVector(World - U.Pos);
		// il raggio si ferma a meta' del carro: si torna indietro fino alla corazza (scafo o torretta, la prima che incontra)
		const FVector In = Dir.IsNearlyZero() ? FVector(-1.f, 0.f, 0.f) : Turn.UnrotateVector(Dir.GetSafeNormal());
		const FVector Start = Q - In * 1500.f;
		static const FBox Plate[2] = { FBox(FVector(-350, -196, 40), FVector(350, 196, 172)), FBox(FVector(-150, -115, 165), FVector(160, 115, 285)) };
		double First = 1e9;
		for (const FBox& Bx : Plate)
		{
			double T0 = 0.0, T1 = 1e9;
			for (int32 k = 0; k < 3; ++k)
			{
				if (FMath::Abs(In[k]) < 1e-4) { if (Start[k] < Bx.Min[k] || Start[k] > Bx.Max[k]) { T1 = -1.0; } continue; }
				const double Ta = (Bx.Min[k] - Start[k]) / In[k], Tb = (Bx.Max[k] - Start[k]) / In[k];
				T0 = FMath::Max(T0, FMath::Min(Ta, Tb)); T1 = FMath::Min(T1, FMath::Max(Ta, Tb));
			}
			if (T0 <= T1) { First = FMath::Min(First, T0); }
		}
		if (First < 1e8) { Q = Start + In * (First + 6.0); }
		const FVector3f P(FMath::Clamp((float)Q.X, -340.f, 480.f), FMath::Clamp((float)Q.Y, -200.f, 200.f), FMath::Clamp((float)Q.Z, 30.f, 300.f));
		FEyeWound* Near = nullptr;
		float Best = 1e9f;
		for (FEyeWound& W : U.Wounds) { const float D = FVector3f::Dist(W.P, P) - W.R; if (D < Best) { Best = D; Near = &W; } }
		if (Near && (Best < R * 0.2f || U.Wounds.Num() >= MaxWounds)) { Near->R = FMath::Min(FMath::Pow(FMath::Cube(Near->R) + FMath::Cube(R), 1.f / 3.f), 110.f); }
		else { FEyeWound& W = U.Wounds.AddDefaulted_GetRef(); W.P = P; W.R = R; }
		U.WoundSend = 3;
		return;
	}
	const float R = FMath::Clamp(U.Side == 1 ? Radius * 1.6f : Radius, U.Side == 1 ? SmallHole * 1.5f : SmallHole, Most);   // gli anelli dei Fedeli sono sottili: morsi piu' larghi
	// il colpo dato dal raggio sta in mezzo al corpo: si riporta sul lato da cui e' arrivato (i Fedeli sono anelli, piu' larghi)
	const FVector From = Dir.IsNearlyZero() ? FRotator(0.f, U.Yaw + 180.f, 0.f).Vector() : Dir.GetSafeNormal();   // non si sa da dove: davanti
	const FVector At = World - From * (U.Side == 1 ? 36.f : (U.Side == 2 ? 34.f : 15.f));
	const FVector L = FRotator(0.f, U.ShowHP < 0.f ? U.Yaw : U.ShowYaw, 0.f).UnrotateVector(At - U.Pos);
	const FVector3f P(FMath::Clamp((float)L.X, -60.f, 60.f), FMath::Clamp((float)L.Y, -60.f, 60.f), FMath::Clamp((float)L.Z, 8.f, 215.f));
	FEyeWound* Near = nullptr;
	float Best = 1e9f;
	for (FEyeWound& W : U.Wounds) { const float D = FVector3f::Dist(W.P, P) - W.R; if (D < Best) { Best = D; Near = &W; } }
	if (Near && (Best < R * 0.2f || U.Wounds.Num() >= MaxWounds)) { Near->R = FMath::Min(FMath::Pow(FMath::Cube(Near->R) + FMath::Cube(R), 1.f / 3.f), FMath::Max(Near->R, Most)); }
	else { FEyeWound& W = U.Wounds.AddDefaulted_GetRef(); W.P = P; W.R = R; }
	U.WoundSend = 3;
}

void AEyeHorde::Chips(const FUnit& U, const FVector& Point, const FVector& Dir, int32 Count) const
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!FX || !PC || !PC->PlayerCameraManager || FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(), Point) > 4500.f) { return; }
	// i colori dell'armatura e, sotto, quelli del corpo; gli operai anche l'arancione del gilet
	static const FLinearColor Shell[4] = { FLinearColor(0.42f, 0.03f, 0.025f), FLinearColor(0.75f, 0.5f, 0.12f), FLinearColor(0.06f, 0.3f, 0.07f), FLinearColor(0.2f, 0.14f, 0.09f) };
	const FLinearColor Skin = U.Kind == EyeHordeKind::Worker ? FLinearColor(0.85f, 0.32f, 0.03f) : FLinearColor(0.1f, 0.1f, 0.11f);
	FX->Debris(Point, Shell[U.Side & 3], Count, Dir * 160.f, 300.f, 6.f);
	FX->Debris(Point, Skin, Count / 2, Dir * 220.f, 340.f, 4.f);
}

void AEyeHorde::HitCorpse(FUnit& U, const FVector& Point, const FVector& Dir, float Damage)
{
	if (!U.bLaid || U.Kind == EyeHordeKind::Tank) { return; }
	const FVector L = U.LaidRoot.InverseTransformPosition(Point);
	const float R = FMath::Clamp(Damage * 0.3f, 13.f, 26.f);
	U.Torn += Damage;
	auto Put = [&U](const FVector3f& P, float Rad)
	{
		FEyeWound* Near = nullptr;
		float Best = 1e9f;
		for (FEyeWound& W : U.Wounds) { const float D = FVector3f::Dist(W.P, P) - W.R; if (D < Best) { Best = D; Near = &W; } }
		if (Near && (Best < 2.f || U.Wounds.Num() >= MaxWounds)) { Near->R = FMath::Min(FMath::Pow(FMath::Cube(Near->R) + FMath::Cube(Rad), 1.f / 3.f), 31.f); }
		else { FEyeWound& W = U.Wounds.AddDefaulted_GetRef(); W.P = P; W.R = Rad; }
	};
	if (U.Torn < 260.f) { Put(FVector3f(FMath::Clamp((float)L.X, -40.f, 40.f), FMath::Clamp((float)L.Y, -60.f, 60.f), FMath::Clamp((float)L.Z, 5.f, 185.f)), R); }
	else
	{
		// non ne resta quasi niente: sei morsi larghi lungo tutto il corpo
		U.Wounds.Reset();
		for (int32 k = 0; k < MaxWounds; ++k) { FEyeWound& W = U.Wounds.AddDefaulted_GetRef(); W.P = FVector3f(0.f, k % 2 ? 9.f : -9.f, (U.Side == 1 || U.Side == 2 ? 40.f : 18.f) + k * (U.Side == 1 || U.Side == 2 ? 26.f : 31.f)); W.R = 31.f; }
	}
	U.WoundSend = 3;
	Chips(U, Point, Dir, 8);
}

FString AEyeHorde::DebugSay(int32 I) const
{
	if (!Units.IsValidIndex(I)) { return TEXT("?"); }
	const FUnit& U = Units[I];
	FString S = FString::Printf(TEXT("id %d parte %d vivo %d vita %.0f, buchi %d, da morto %.0f:"), U.Id, U.Side, U.bAlive ? 1 : 0, U.HP, U.Wounds.Num(), U.Torn);
	for (const FEyeWound& W : U.Wounds) { S += FString::Printf(TEXT(" (%.0f %.0f %.0f r%.0f)"), W.P.X, W.P.Y, W.P.Z, W.R); }
	return S;
}

void AEyeHorde::BlastWounds(FUnit& U, const FVector& Center, float F)
{
	if (F < 0.12f) { return; }
	if (U.Kind == EyeHordeKind::Tank)
	{
		const FVector Dir = (U.Pos + FVector(0, 0, 130.f) - Center).GetSafeNormal();
		AddWound(U, U.Pos + FVector(0, 0, 130.f) - Dir * 220.f, Dir, FMath::Lerp(16.f, 38.f, F));
		return;
	}
	// le schegge: dalla parte dell'esplosione, sparse sul corpo
	const FVector Mid = U.Pos + FVector(0, 0, 100.f);
	const FVector Dir = (Mid - Center).GetSafeNormal2D(), Side = FVector::CrossProduct(FVector::UpVector, Dir);
	const int32 N = F > 0.5f ? 3 : (F > 0.25f ? 2 : 1);
	for (int32 k = 0; k < N; ++k) { AddWound(U, Mid + Side * FMath::FRandRange(-17.f, 17.f) + FVector(0, 0, FMath::FRandRange(-60.f, 55.f)), Dir, FMath::Lerp(10.f, 21.f, F)); }
}

void AEyeHorde::TakeWounds(FUnit& U, const AActor* From)
{
	TArray<FVector4> All;
	EyeCarve::Collect(From, All);
	if (All.Num() == 0) { return; }
	U.Wounds.Reset();
	const FTransform T(FRotator(0.f, From->GetActorRotation().Yaw, 0.f), From->GetActorLocation());
	for (int32 k = 0; k < All.Num() && k < MaxWounds; ++k)
	{
		FEyeWound& W = U.Wounds.AddDefaulted_GetRef();
		W.P = FVector3f(T.InverseTransformPosition(FVector(All[k])));
		W.R = FMath::Clamp((float)All[k].W, 5.f, BigHole);
	}
	U.WoundSend = 3;
}

void AEyeHorde::GiveWounds(float Dt)
{
	const bool bClient = EyeNet::IsClient(this);
	for (FUnit& U : Units)
	{
		if (!U.bUsed || !U.bAlive || !U.bRealFlag || U.bGiven || U.Wounds.Num() == 0) { continue; }
		if ((U.GiveIn -= Dt) > 0.f) { continue; }   // prima arriva la divisa
		AEyeTerraEnemy* E = U.Real.Get();
		if (!E && bClient)
		{
			// chi e' entrato non sa quale nemico vero e': il piu' vicino della stessa parte
			float Best = 260.f;
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
			{
				if (It->IsDead() || (U.Side < 3 && It->GetSoldierFaction() != U.Side)) { continue; }
				const float D = FVector::Dist2D(It->GetActorLocation(), U.Pos);
				if (D < Best) { Best = D; E = *It; }
			}
		}
		if (!E) { U.GiveIn = 0.4f; continue; }
		U.bGiven = true;
		const FTransform T(FRotator(0.f, E->GetActorRotation().Yaw, 0.f), E->GetActorLocation());
		for (const FEyeWound& W : U.Wounds) { if (W.R > 0.f) { EyeCarve::HitActor(E, T.TransformPosition(FVector(W.P)), W.R); } }
	}
}

void AEyeHorde::WriteWounds(FUnit& U, TArray<uint8>& Tail)
{
	const int32 N = FMath::Min(U.Wounds.Num(), MaxWounds);
	if (N == 0 || Tail.Num() + N * WoundBytes > MaxTail) { return; }
	if (U.WoundSend == 0 && (NetTurn + U.Id) % 9 != 0) { return; }   // ogni tanto lo si ripete: per chi e' appena arrivato
	if (U.WoundSend > 0) { --U.WoundSend; }
	for (int32 k = 0; k < N; ++k)
	{
		FEyeWound W = U.Wounds[k];
		if (U.Kind == EyeHordeKind::Tank) { W.P /= TankNet; W.R /= TankNet; }
		Tail.Add(U.Id & 0xFF); Tail.Add(U.Id >> 8);
		Tail.Add((uint8)(k | (N << 4)));
		Tail.Add((uint8)(int8)FMath::Clamp(FMath::RoundToInt(W.P.X), -127, 127));
		Tail.Add((uint8)(int8)FMath::Clamp(FMath::RoundToInt(W.P.Y), -127, 127));
		Tail.Add((uint8)FMath::Clamp(FMath::RoundToInt(W.P.Z), 0, 255));
		Tail.Add((uint8)FMath::Clamp(FMath::RoundToInt(W.R * 8.f), 1, 255));
	}
}

void AEyeHorde::ReadWounds(const TArray<uint8>& Data, int32 At)
{
	for (; At + WoundBytes <= Data.Num(); At += WoundBytes)
	{
		const int32* I = ById.Find((uint16)(Data[At] | (Data[At + 1] << 8)));
		if (!I) { continue; }
		FUnit& U = Units[*I];
		const int32 k = Data[At + 2] & 15, N = Data[At + 2] >> 4;
		if (N > MaxWounds || k >= N) { continue; }
		if (U.Wounds.Num() != N) { U.Wounds.SetNum(N); }
		FEyeWound& W = U.Wounds[k];
		const float Sc = U.Kind == EyeHordeKind::Tank ? TankNet : 1.f;
		const FVector3f P = FVector3f((int8)Data[At + 3], (int8)Data[At + 4], Data[At + 5]) * Sc;
		if (W.R <= 0.f || FVector3f::Dist(W.P, P) > 2.f * Sc) { W = FEyeWound(); W.P = P; }
		W.R = Data[At + 6] / 8.f * Sc;
	}
}

int32 AEyeHorde::DebugWounds(TArray<FVector>* Where) const
{
	int32 N = 0;
	for (const FUnit& U : Units)
	{
		if (!U.bUsed || U.Wounds.Num() == 0) { continue; }
		N += U.Wounds.Num();
		static const bool bTell = FParse::Param(FCommandLine::Get(), TEXT("EyeFollaBuchi"));
		if (bTell && Where)
		{
			FString S;
			for (const FEyeWound& W : U.Wounds) { S += FString::Printf(TEXT(" (%.0f %.0f %.0f r%.1f pezzi %d)"), W.P.X, W.P.Y, W.P.Z, W.R, W.N); }
			UE_LOG(LogTemp, Display, TEXT("EyeFollaBuchi:   id %d parte %d vero %d:%s"), U.Id, U.Side, U.bRealFlag ? 1 : 0, *S);
		}
		if (Where && !U.bRealFlag) { Where->Add(U.Pos); }
	}
	return N;
}
