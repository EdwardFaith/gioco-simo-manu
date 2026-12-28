// EYE IN THE SKY - (Claude di Simo) l'aspetto unico del personaggio: vedi EyeStyle.h
#include "Net/EyeStyle.h"

#include "Core/EyeAssets.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/ConfigCacheIni.h"
#include "Materials/MaterialInterface.h"

namespace
{
	const uint8 Bits[FEyeStyle::Num] = { 4, 4, 4, 3, 2, 2, 4, 4, 4, 0 };
	const uint8 Counts[FEyeStyle::Num] = { 11, 11, 11, 8, 4, 4, 16, 16, 16, 1 };
	struct FTint { const TCHAR* Name; uint32 Hex; };
	const FTint Tints[16] = {
		{ TEXT("DI SERIE"), 0x000000 }, { TEXT("ROSSO SANGUE"), 0xc01818 }, { TEXT("ARANCIO"), 0xe8661a }, { TEXT("ORO"), 0xe0a42a },
		{ TEXT("GIALLO ACIDO"), 0xd8e020 }, { TEXT("VERDE BOSCO"), 0x2c7a34 }, { TEXT("VERDE NEON"), 0x38f060 }, { TEXT("TURCHESE"), 0x1cb8a8 },
		{ TEXT("AZZURRO GHIACCIO"), 0x7cc8f0 }, { TEXT("BLU NOTTE"), 0x2438a8 }, { TEXT("VIOLA"), 0x7a30c8 }, { TEXT("ROSA"), 0xf060a8 },
		{ TEXT("BIANCO OSSO"), 0xe8e0cc }, { TEXT("GRIGIO ACCIAIO"), 0x808890 }, { TEXT("NERO"), 0x1c1c22 }, { TEXT("BRONZO"), 0x9a5a30 } };
}

uint32 FEyeStyle::Pack() const
{
	uint32 P = 0; int32 At = 0;
	for (int32 i = 0; i < Num; ++i) { P |= (uint32)(V[i] & ((1 << Bits[i]) - 1)) << At; At += Bits[i]; }
	return P;
}

FEyeStyle FEyeStyle::Unpack(uint32 P)
{
	FEyeStyle S; int32 At = 0;
	for (int32 i = 0; i < Num; ++i) { S.V[i] = (uint8)FMath::Min<int32>((P >> At) & ((1 << Bits[i]) - 1), Counts[i] - 1); At += Bits[i]; }
	return S;
}

FEyeStyle FEyeStyle::Random()
{
	FEyeStyle S;
	for (int32 i = 0; i < Deco; ++i) { S.V[i] = (uint8)FMath::RandRange(0, Counts[i] - 1); }
	return S;
}

int32 FEyeStyle::Count(int32 Part) { return Counts[FMath::Clamp(Part, 0, Num - 1)]; }

const TCHAR* FEyeStyle::Title(int32 Part)
{
	static const TCHAR* T[Num] = { TEXT("TESTA"), TEXT("SPALLE"), TEXT("SCHIENA"), TEXT("DISEGNO"), TEXT("FINITURA"), TEXT("CORPORATURA"), TEXT("COLORE PRINCIPALE"), TEXT("COLORE SECONDARIO"), TEXT("COLORE DELLE LUCI"), TEXT("DECORAZIONE") };
	return T[FMath::Clamp(Part, 0, Num - 1)];
}

const TCHAR* FEyeStyle::Name(int32 Part, int32 Choice, int32 Faction)
{
	const int32 F = FMath::Clamp(Faction, 0, 2);
	const int32 C = FMath::Clamp(Choice, 0, Count(Part) - 1);
	// i novanta pezzi scelti da Simo il 28/12/2026 (Tools/pezzi_blender.py): dieci per parte, diversi per ogni fazione. 0 = quello della classe
	static const TCHAR* H[3][11] = {
		{ TEXT("QUELLA DELLA CLASSE"), TEXT("OCCHIO UNICO"), TEXT("SALDATORE"), TEXT("ANTENNE"), TEXT("GRATA"), TEXT("TRE OCCHI"), TEXT("PALOMBARO"), TEXT("TESCHIO DI FERRO"), TEXT("TELEVISORE"), TEXT("MASCHERA ANTIGAS"), TEXT("CRESTA A SEGA") },
		{ TEXT("QUELLA DELLA CLASSE"), TEXT("VOLTO CREPATO"), TEXT("MITRA"), TEXT("CANDELE"), TEXT("VELO"), TEXT("ELMO ALATO"), TEXT("AQUILA"), TEXT("CORONA DI SPINE"), TEXT("SENZA VOLTO"), TEXT("TRE VOLTI"), TEXT("CAPPUCCIO") },
		{ TEXT("QUELLA DELLA CLASSE"), TEXT("CORNA DI CERVO"), TEXT("MOLTI OCCHI"), TEXT("MANTIDE"), TEXT("MANDIBOLE"), TEXT("RINOCERONTE"), TEXT("FALENA"), TEXT("TESCHIO DI PREDA"), TEXT("FUNGO"), TEXT("SANGUISUGA"), TEXT("CRESTA DI SPINE") } };
	static const TCHAR* P[3][11] = {
		{ TEXT("QUELLE DELLA CLASSE"), TEXT("TUBI DI SCARICO"), TEXT("PISTONI"), TEXT("LAMA TONDA"), TEXT("FARO"), TEXT("CINGOLO"), TEXT("PUNTE SALDATE"), TEXT("SERBATOIO"), TEXT("GANCIO DA GRU"), TEXT("TARGA"), TEXT("BOMBOLE") },
		{ TEXT("QUELLE DELLA CLASSE"), TEXT("ALA DI MARMO"), TEXT("LEONE"), TEXT("CAMPANELLE"), TEXT("LIBRO APERTO"), TEXT("GUGLIE"), TEXT("MANI GIUNTE"), TEXT("STOLA"), TEXT("SCUDO DEL SOLE"), TEXT("COLOMBA"), TEXT("CANDELABRO") },
		{ TEXT("QUELLE DELLA CLASSE"), TEXT("ACULEI"), TEXT("LUMACA"), TEXT("SACCHE"), TEXT("ZAMPETTE"), TEXT("OCCHI"), TEXT("CHELA"), TEXT("MUSCHIO"), TEXT("COSTOLE"), TEXT("ALVEARE"), TEXT("RAGNATELA") } };
	static const TCHAR* B[3][11] = {
		{ TEXT("QUELLA DELLA CLASSE"), TEXT("CIMINIERE"), TEXT("BOBINA"), TEXT("CALDAIA"), TEXT("BRACCIA DI SCORTA"), TEXT("TURBINA"), TEXT("ROTORI"), TEXT("RADIATORE"), TEXT("MOTORE"), TEXT("ATTREZZI"), TEXT("BANDIERA DI LATTA") },
		{ TEXT("QUELLA DELLA CLASSE"), TEXT("RAGGIERA"), TEXT("VETRATA"), TEXT("QUATTRO ALI"), TEXT("CROCE DI SPADE"), TEXT("ORGANO"), TEXT("MANTELLO DI MARMO"), TEXT("DOPPIA AUREOLA"), TEXT("RELIQUIARIO"), TEXT("STENDARDI"), TEXT("RUOTA D'OCCHI") },
		{ TEXT("QUELLA DELLA CLASSE"), TEXT("ELITRE"), TEXT("COVATA"), TEXT("LIBELLULA"), TEXT("SCORPIONE"), TEXT("TARTARUGA"), TEXT("ZAMPE DI RAGNO"), TEXT("ALI DI FALENA"), TEXT("SPINA DORSALE"), TEXT("BOZZOLO"), TEXT("TENTACOLI") } };
	static const TCHAR* D[8] = { TEXT("TINTA UNITA"), TEXT("STRISCE"), TEXT("MIMETICA"), TEXT("NIDO D'APE"), TEXT("VENE ACCESE"), TEXT("SCAGLIE"), TEXT("CIRCUITI ACCESI"), TEXT("SFUMATURA") };
	static const TCHAR* N[4] = { TEXT("DI SERIE"), TEXT("OPACA"), TEXT("LACCATA"), TEXT("CROMATA") };
	static const TCHAR* K[4] = { TEXT("NORMALE"), TEXT("SNELLO"), TEXT("MASSICCIO"), TEXT("ALTO") };
	switch (Part)
	{
	case Deco: return TEXT("NESSUNA");
	case Head: return H[F][C];
	case Pauldron: return P[F][C];
	case Back: return B[F][C];
	case Pattern: return D[C];
	case Finish: return N[C];
	case Build: return K[C];
	default: return Tints[C].Name;
	}
}

FLinearColor FEyeStyle::Swatch(int32 Choice)
{
	const uint32 H = Tints[FMath::Clamp(Choice, 0, 15)].Hex;
	return FLinearColor(FColor((H >> 16) & 255, (H >> 8) & 255, H & 255));
}

FVector FEyeStyle::Scale() const
{
	switch (V[Build])
	{
	case 1: return FVector(0.90, 0.88, 1.0);
	case 2: return FVector(1.13, 1.15, 1.0);
	case 3: return FVector(1.0, 0.98, 1.08);
	default: return FVector(1.0);
	}
}

void FEyeStyle::Paint(UStaticMeshComponent* C) const
{
	if (!C || !HasPaint()) { return; }
	static UMaterialInterface* Whole = EyeAssets::Material(TEXT("M_CorpoVero"));
	static UMaterialInterface* Mine = EyeAssets::Material(TEXT("M_CorpoMio"));
	static UMaterialInterface* Rich = EyeAssets::Material(TEXT("M_CorpoRicco"));   // i corpi nuovi (Tools/materiale_ricco.py)
	if (!Mine || (C->GetMaterial(0) != Whole && C->GetMaterial(0) != Rich && C->GetMaterial(0) != Mine)) { return; }
	C->SetMaterial(0, Mine);
	PaintData(C);
}

void FEyeStyle::PaintData(UPrimitiveComponent* C) const
{
	auto Packed = [](uint8 I) { return I ? (float)(Tints[I].Hex + 1) : 0.f; };   // sta esatto in un float (24 bit)
	C->SetCustomPrimitiveDataVector4(5, FVector4(Packed(V[ColorA]), Packed(V[ColorB]), Packed(V[Glow]), V[Pattern] + 10.f * V[Finish]));
}

void FEyeStyle::Upgrade()
{
	// l'aspetto salvato prima dei novanta pezzi era scritto in un altro ordine: si tengono colori, disegno, finitura e corporatura
	int32 Done = 0;
	const TCHAR* Sec = TEXT("EyeInTheSky");
	if (!GConfig || (GConfig->GetInt(Sec, TEXT("StyleVer"), Done, GGameUserSettingsIni) && Done >= 2)) { return; }
	int32 Was = 0;
	GConfig->GetInt(Sec, TEXT("Style"), Was, GGameUserSettingsIni);
	static const uint8 OldBits[Num] = { 3, 2, 3, 3, 2, 2, 4, 4, 4, 4 };
	FEyeStyle S;
	int32 At = 0;
	for (int32 i = 0; i < Num; ++i) { if (i >= Pattern && i < Deco) { S.V[i] = (uint8)FMath::Min<int32>(((uint32)Was >> At) & ((1 << OldBits[i]) - 1), Counts[i] - 1); } At += OldBits[i]; }
	GConfig->SetInt(Sec, TEXT("Style"), (int32)S.Pack(), GGameUserSettingsIni);
	GConfig->SetInt(Sec, TEXT("StyleVer"), 2, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}
