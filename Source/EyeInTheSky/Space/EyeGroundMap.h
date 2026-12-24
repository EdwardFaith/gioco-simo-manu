// EYE IN THE SKY - (Claude di Manu) LA MAPPA VERA DEL PIANETA, vista dall'alto.
//
// Un'immagine di 2048 x 2048 dei 8 x 8 km del pianeta, fatta dal generatore in un altro thread: terreno, mare, strade,
// tetti dei palazzi e le loro ombre. La usano il suolo lontano (M_PlanetSurface) quando si vola e la sfera del pianeta
// (M_PlanetTex) quando si e' in orbita: cosi' sotto si vede sempre lo stesso posto, non una palla di un colore.
#pragma once

#include "CoreMinimal.h"
#include "Terra/EyeTerraGen.h"

class UTexture2D;

namespace EyeGroundMap
{
	/** La mappa del pianeta (nullptr finche' non e' pronta). OutAvg = il suo colore medio (lineare). Se ne tengono 2. */
	/** (Claude di Simo) Il pianeta e' cambiato (una luna caduta): la sua mappa si rifa'. */
	void Forget();
	UTexture2D* Get(const EyeTerra::FGenerator& Gen, int32 Planet, FLinearColor& OutAvg);
	/** Il punto della mappa (0..1) di una posizione del mondo. */
	inline FVector2D UV(int32 Planet, double X, double Y)
	{
		const double Tile = (double)EyeTerra::TileOf(Planet) * EyeTerra::VoxelSize;
		return FVector2D((X - EyeTerra::PlanetCenterX(Planet)) / Tile + 0.5, Y / Tile + 0.5);
	}

	/** Un pezzo di palazzo lontano: una scatola (o un cilindro) col colore del muro. Un palazzo ne ha da 1 a 8, uno sull'altro. */
	struct FFarHouse
	{
		FVector Pos;       // il centro della base (uu, dal punto Center)
		FVector Size;      // uu
		FLinearColor Color;
		float Lit = 0.f;   // quante finestre accese
		bool bRound = false;
		uint8 Style = 0;       // la civilta' (0 rossi, 1 oro, 2 verdi): decide la facciata (M_FarCity)
		float Foot = 0.f;      // la quota del suolo (uu): i piani combaciano fra un pezzo e l'altro
		FVector2D Mid = FVector2D::ZeroVector;   // il centro del palazzo (uguale per tutti i suoi pezzi: spariscono insieme)
	};
	/** I palazzi entro Extent da Center (da chiamare in un altro thread). */
	void Houses(const EyeTerra::FGenerator& Gen, const FVector& Center, double Extent, TArray<FFarHouse>& Out);
}
