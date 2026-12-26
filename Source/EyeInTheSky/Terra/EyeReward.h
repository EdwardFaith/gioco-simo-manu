// EYE IN THE SKY - (Claude di Simo) LE RICOMPENSE CHE SI SENTONO. Un punto preso, una citta', un grado, una vittoria: non una riga come le altre
// ma un cartello che si apre, un accordo che sale e, per le cose grandi, i fuochi del colore della fazione sopra il posto.
// Tutto locale: ogni computer festeggia quello che ha vinto la SUA fazione. Il disegno: AEyeTerraHUD::DrawReward.
#pragma once

#include "CoreMinimal.h"

namespace EyeReward
{
	enum ETier : uint8 { Good, Great, Epic };

	struct FCard
	{
		FString Title, Sub, Unit;
		FLinearColor Color = FLinearColor::White;
		ETier Tier = Good;
		int32 Amount = 0;     // il numero che sale ("+50 ONORE")
		int32 Key = -1;
		FVector At = FVector::ZeroVector;   // sopra dove si aprono i fuochi
		double Born = 0.0;    // quando e' stato chiesto
		double Start = -1.0;  // quando si e' aperto (-1 = aspetta il suo turno)
	};

	/** Key uguale entro qualche secondo = la stessa notizia: resta quella col premio. At zero = niente fuochi. */
	EYEINTHESKY_API void Show(const UObject* Ctx, ETier Tier, const FString& Title, const FString& Sub, const FLinearColor& Color,
		int32 Amount = 0, const TCHAR* Unit = TEXT(""), const FVector& At = FVector::ZeroVector, int32 Key = -1);
	/** I fuochi e il turno dei cartelli. La carta da disegnare adesso, o nullptr; Age = secondi da quando si e' aperta. */
	const FCard* Current(const UObject* Ctx, float& Age, float& Life);
}
