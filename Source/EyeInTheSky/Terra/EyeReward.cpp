// EYE IN THE SKY - (Claude di Simo) le ricompense: vedi EyeReward.h
#include "Terra/EyeReward.h"
#include "Terra/EyeHudFocus.h"
#include "Terra/EyeMates.h"

#include "Terra/EyeSfx.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Net/EyeNet.h"
#include "Terra/EyeTerraDirector.h"
#include "UnrealClient.h"

namespace
{
	struct FBurst { FVector At; FLinearColor Color; double When; float Size; };
	struct FBook
	{
		TWeakObjectPtr<const UWorld> World;
		TArray<EyeReward::FCard> Cards;
		TArray<FBurst> Bursts;
	};
	/** Uno per computer; se si cambia mondo si riparte puliti. */
	FBook& Book(const UWorld* W)
	{
		static FBook B;
		if (B.World.Get() != W) { B = FBook(); B.World = W; }
		return B;
	}
	float LifeOf(EyeReward::ETier T) { return T == EyeReward::Epic ? 5.5f : (T == EyeReward::Great ? 4.2f : 3.f); }

	/** L'accordo che sale: piu' e' grande la cosa, piu' note. */
	void Chord(const UObject* Ctx, EyeReward::ETier T, bool bTeeth)
	{
		UEyeSfx* Sfx = UEyeSfx::Get(Ctx);
		if (!Sfx) { return; }
		static const float Notes[] = { 0.75f, 1.f, 1.26f, 1.5f, 2.f };
		const int32 From = T == EyeReward::Epic ? 0 : 1, To = T == EyeReward::Good ? 2 : (T == EyeReward::Great ? 3 : 4);
		for (int32 i = From; i <= To; ++i)
		{
			Sfx->PlayDelayed(TEXT("bell"), FVector::ZeroVector, 0.13f * (i - From), i == To ? 0.6f : 0.42f, Notes[i], true);
		}
		if (T != EyeReward::Good) { Sfx->Play2D(TEXT("ship_horn"), 0.55f, 1.35f); }
		if (T == EyeReward::Epic) { Sfx->PlayDelayed(TEXT("celestial_choir"), FVector::ZeroVector, 0.35f, 0.65f, 1.f, true); }
		if (bTeeth) { Sfx->PlayDelayed(TEXT("coins"), FVector::ZeroVector, 0.3f, 0.8f, 1.f, true); }
	}

	void Pop(const UObject* Ctx, const FBurst& B)
	{
		AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx);
		if (!FX) { return; }
		for (int32 i = 0; i < 90; ++i)
		{
			FEyeParticle P;
			P.Pos = B.At;
			P.Vel = FMath::VRand() * B.Size * FMath::FRandRange(0.75f, 1.05f);   // una sfera quasi piena: si apre tonda
			P.Size = FVector(FMath::FRandRange(130.f, 260.f), 20.f, 20.f);
			P.Life = P.MaxLife = FMath::FRandRange(1.3f, 2.3f);
			P.Gravity = 260.f;
			P.Drag = 1.1f;
			P.Color = i % 6 == 0 ? FLinearColor(1.f, 0.9f, 0.7f) : B.Color;
			P.Emissive = 26.f;
			P.Flags = EyeFX::AlignVel | EyeFX::Shrink | EyeFX::Fade | EyeFX::Streak;
			FX->Spawn(P, true);
		}
		FX->Flash(B.At, B.Color, 60000.f, 6000.f, 0.35f);
		if (UEyeSfx* Sfx = UEyeSfx::Get(Ctx)) { Sfx->Play(TEXT("explosion_far"), B.At, 0.55f, FMath::FRandRange(1.5f, 1.9f), 40000.f); }
	}
}

void EyeReward::Show(const UObject* Ctx, ETier Tier, const FString& Title, const FString& Sub, const FLinearColor& Color, int32 Amount, const TCHAR* Unit, const FVector& At, int32 Key)
{
	const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W) { return; }
	if (Tier != Good) { EyeMates::Celebrate(Ctx); }
	FBook& B = Book(W);
	const double Now = W->GetTimeSeconds();
	for (FCard& C : B.Cards)
	{
		if (Key < 0 || C.Key != Key || Now - C.Born > 6.0) { continue; }
		if (Amount > C.Amount) { C.Amount = Amount; C.Unit = Unit; C.Sub = Sub; C.Title = Title; }   // la stessa notizia: resta quella col premio
		return;
	}
	FCard C;
	C.Title = Title; C.Sub = Sub; C.Unit = Unit; C.Color = Color; C.Tier = Tier; C.Amount = Amount; C.Key = Key; C.Born = Now; C.At = At;
	// se aspettano in troppi si perde il meno importante
	if (B.Cards.Num() >= 4)
	{
		int32 Low = 1;
		for (int32 i = 2; i < B.Cards.Num(); ++i) { if (B.Cards[i].Tier < B.Cards[Low].Tier) { Low = i; } }
		B.Cards.RemoveAt(Low);
	}
	B.Cards.Add(C);
	UE_LOG(LogTemp, Display, TEXT("EyeReward: %s | %s | +%d %s"), *Title, *Sub, Amount, Unit);
}

const EyeReward::FCard* EyeReward::Current(const UObject* Ctx, float& Age, float& Life)
{
	const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W) { return nullptr; }
	FBook& B = Book(W);
	const double Now = W->GetTimeSeconds();
	for (int32 i = B.Bursts.Num() - 1; i >= 0; --i)
	{
		if (Now < B.Bursts[i].When) { continue; }
		const FBurst Go = B.Bursts[i];
		B.Bursts.RemoveAtSwap(i);
		Pop(Ctx, Go);
	}
	while (B.Cards.Num())
	{
		FCard& C = B.Cards[0];
		if (C.Start < 0.0)
		{
			C.Start = Now;
			Chord(Ctx, C.Tier, C.Unit.StartsWith(TEXT("DENTI")));
			// i fuochi, insieme al cartello
			const int32 N = C.At.IsZero() || C.Tier == Good ? 0 : (C.Tier == Epic ? 14 : 6);
			for (int32 i = 0; i < N && B.Bursts.Num() < 24; ++i)
			{
				const FVector Off(FMath::FRandRange(-4200.f, 4200.f), FMath::FRandRange(-4200.f, 4200.f), FMath::FRandRange(4500.f, 8500.f));
				B.Bursts.Add({ C.At + Off, C.Color, Now + 0.3 + i * 0.34 + FMath::FRandRange(0.f, 0.2f), FMath::FRandRange(3200.f, 5200.f) });
			}
		}
		Age = (float)(Now - C.Start);
		Life = LifeOf(C.Tier) * (B.Cards.Num() > 1 ? 0.7f : 1.f);   // se c'e' la fila si va piu' svelti
		if (Age < Life) { return &C; }
		B.Cards.RemoveAt(0);
	}
	return nullptr;
}

float AEyeTerraHUD::DrawReward(AEyeSurvivor* P)
{
	// prova: -EyeCartelloTest, i tre cartelli e i fuochi con le foto
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCartelloTest"));
	if (bTest && P->IsReady())
	{
		static float TT = 0.f;
		static int32 Step = 0;
		TT += FMath::Min(0.1f, GetWorld()->GetDeltaSeconds());
		const FVector Ahead = P->GetActorLocation() + FRotator(0.f, P->GetControlRotation().Yaw, 0.f).Vector() * 9000.f;
		if (Step == 0 && TT > 14.f)
		{
			++Step;
			P->SetView(P->GetControlRotation().Yaw, 14.f);
			P->ShowMessage(TEXT("UN MESSAGGIO DI PROVA PIUTTOSTO LUNGO PER VEDERE SE IL CARTELLO LO COPRE"), 12.f, true);
			EyeReward::Show(this, EyeReward::Good, TEXT("MISSIONE COMPIUTA"), TEXT("ELIMINA I NEMICI DELLA FAZIONE"), FLinearColor(1.f, 0.8f, 0.3f), 64, TEXT("DENTI D'ORO"));
			EyeReward::Show(this, EyeReward::Great, TEXT("QUARTIERE DELLE MURA E' VOSTRO"), TEXT("LA CASERMA CAMBIA BANDIERA"), FLinearColor(1.f, 0.2f, 0.12f), 0, TEXT(""), Ahead, 7);
			EyeReward::Show(this, EyeReward::Great, TEXT("QUARTIERE DELLE MURA E' VOSTRO"), TEXT("RADAR"), FLinearColor(1.f, 0.2f, 0.12f), 50, TEXT("ONORE"), Ahead, 7);
			EyeReward::Show(this, EyeReward::Epic, TEXT("VITTORIA!"), TEXT("SELVA E' DEI SEGUACI DELL'OCCHIO"), FLinearColor(1.f, 0.2f, 0.12f), 200, TEXT("ONORE"), Ahead);
		}
		static const float When[] = { 15.2f, 17.4f, 19.f, 21.5f, 23.5f };
		if (Step >= 1 && Step <= 5 && TT > When[Step - 1]) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeCartello_%d"), Step), true, false); ++Step; }
	}

	float Age = 0.f, Life = 1.f;
	const EyeReward::FCard* C = EyeReward::Current(this, Age, Life);
	if (!C || P->IsDead()) { return 0.f; }
	EyeHudFocus::NoteCard();
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const float Out = FMath::Clamp((Life - Age) / 0.35f, 0.f, 1.f);
	const float Open = 1.f - FMath::Pow(1.f - FMath::Clamp(Age / 0.28f, 0.f, 1.f), 3.f);   // si apre di scatto e rallenta
	const bool bEpic = C->Tier == EyeReward::Epic;
	const float TS0 = (C->Tier == EyeReward::Good ? 0.95f : (bEpic ? 2.3f : 1.35f)) * U;
	const FString Title = AEyeSpiderBot::RenameText(P, C->Title);
	const float MaxW = SW - 2.f * 440.f * U;   // fra i riquadri di sinistra e di destra
	const float TS = TS0 * FMath::Min(1.f, MaxW / FMath::Max(1.f, TextWidth(Title, TS0)));
	const float SS0 = (bEpic ? 0.7f : 0.58f) * U;
	const float SS = SS0 * FMath::Min(1.f, MaxW / FMath::Max(1.f, TextWidth(C->Sub, SS0)));
	const float CX = SW * 0.5f, Top = SH * 0.172f, H = (bEpic ? 158.f : (C->Tier == EyeReward::Great ? 100.f : 84.f)) * U;
	const float W = FMath::Max3(TextWidth(Title, TS), TextWidth(C->Sub, SS) + TextWidth(C->Unit, SS), (bEpic ? 620.f : 320.f) * U) + 180.f * U;
	const float Half = W * 0.5f * Open;
	// la fascia: scura al centro, sfuma ai lati
	for (int32 i = 0; i < 28; ++i)
	{
		const float In = Half * (1.f - i / 40.f);
		DrawRect(FLinearColor(0.004f, 0.008f, 0.014f, 0.055f * Out), CX - In, Top, In * 2.f, H);
	}
	const FLinearColor Edge(C->Color.R, C->Color.G, C->Color.B, 0.95f * Out);
	for (int32 i = 0; i < 10; ++i)
	{
		// anche i bordi sfumano verso le punte
		const float In = Half * (1.f - i / 14.f);
		const FLinearColor EC(Edge.R, Edge.G, Edge.B, Edge.A * 0.25f);
		DrawRect(EC, CX - In, Top, In * 2.f, 3.f * U);
		DrawRect(EC, CX - In, Top + H - 3.f * U, In * 2.f, 3.f * U);
	}
	// un lampo che passa da sinistra a destra
	const float Sweep = (Age - 0.15f) / 0.55f;
	if (Sweep > 0.f && Sweep < 1.f)
	{
		for (int32 i = 0; i < 6; ++i)
		{
			const float X = CX - Half + (Half * 2.f - 40.f * U) * Sweep + i * 6.f * U;
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.07f * (i + 1) * (1.f - Sweep)), X, Top, 7.f * U, H);
		}
	}
	const float TA = FMath::Clamp((Age - 0.1f) / 0.15f, 0.f, 1.f) * Out;
	const float Pop = 1.f + 0.45f * FMath::Square(1.f - FMath::Clamp((Age - 0.1f) / 0.25f, 0.f, 1.f));   // il titolo arriva grande e si posa
	const FLinearColor TC = FMath::Lerp(FLinearColor::White, C->Color, bEpic ? 0.12f : 0.25f);
	Text(Title, CX, Top + 9.f * U - (Pop - 1.f) * 14.f * U, FLinearColor(TC.R, TC.G, TC.B, TA), TS * Pop, true);
	const float SA = FMath::Clamp((Age - 0.35f) / 0.2f, 0.f, 1.f) * Out;
	FString Sub = C->Sub;
	if (C->Amount > 0)
	{
		const int32 Now = FMath::RoundToInt(C->Amount * FMath::Clamp((Age - 0.4f) / 0.7f, 0.f, 1.f));   // il numero sale
		Sub += FString::Printf(TEXT("%s+%d %s"), Sub.IsEmpty() ? TEXT("") : TEXT("     "), Now, *C->Unit);
	}
	const float SS2 = SS0 * FMath::Min(1.f, MaxW / FMath::Max(1.f, TextWidth(Sub, SS0)));
	Text(Sub, CX, Top + H - (bEpic ? 46.f : 39.f) * U, FLinearColor(1.f, 0.85f, 0.45f, SA), SS2, true);
	return Top + H * Out;
}
