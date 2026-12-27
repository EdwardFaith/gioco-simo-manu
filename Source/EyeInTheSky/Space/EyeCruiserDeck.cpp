// EYE IN THE SKY - (Claude di Manu) L'INCROCIATORE DA VISITARE, RIFATTO DA ZERO (stessa classe di EyeSpacePirates.cpp).
//
// Manu: "non puoi atterrare, le scale sono piccole, gli interni sono una trappola". Prima c'erano due interni (lo scafo vuoto a
// cubetti da 4 m e una scatola di un piano solo). Ora ce n'e' UNO, tutto nella stessa griglia di blocchi da 50 cm in cui
// cammina il giocatore (la "cornice" di AEyeVoxelWorld): niente cambi di regole a meta' scala, niente muri che spingono.
//
//   livello 3  LA PISTA: 80 x 26 m all'aperto. Le piazzole della navetta e quella della nave-casa.
//   livello 2  IL PONTE: alla quota del dorso dello scafo. Hangar | infermeria e armeria attorno al pozzo del reattore | plancia.
//              Sei portoni larghi danno sulla TERRAZZA tutto attorno (6-8 m, con la ringhiera): si esce a piedi.
//   livello 1  GLI ALLOGGI: camerate | mensa | sala tattica.
//   livello 0  LE MACCHINE: motori | la sala del REATTORE | la stiva col bottino.
//
// Due scaloni larghi 4 m (uno a poppa, uno a prua) uniscono tutti i livelli: ogni gradino e' un blocco (50 cm) profondo un
// metro, sotto sono pieni (non ci si resta incastrati). La riga azzurra a terra porta sempre a uno scalone o a un portone.
// Ai due piani bassi le CAPSULE: F e sei a terra, anche se le scale non ci sono piu'.
#include "Space/EyeSpacePirates.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/EyeAssets.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/EyeNet.h"
#include "Core/EyeMesh.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"

using namespace EyeTerra;

namespace
{
	constexpr float DVS = EyeTerra::VoxelSize;
	constexpr int32 DLen = FEyeDeckPlan::Len, DWid = FEyeDeckPlan::Wid;
	constexpr int32 DMid = DWid / 2;              // la mezzeria (fra le celle DMid-1 e DMid)
	constexpr int32 WellX = 80;                   // il centro del pozzo del reattore
	constexpr int32 WellR = 5;
	constexpr int32 WallA = 56, WallB = 104;      // le due paratie
	constexpr int32 RoomLo = 14, RoomHi = 37;     // le pareti delle stanze ai lati (infermeria / armeria)
	inline int32 Fl(int32 Level) { return FEyeDeckPlan::Floor(Level); }

	struct FDeckStyle
	{
		uint8 Low, Mid, Up, Trim;      // le pareti: zoccolo, corpo, parte alta, la fascia accesa
		uint8 Frame;                   // cornici, colonne, ringhiere
		uint8 Floor, Line;             // il pavimento e le sue fughe
		uint8 Beam, Pad, Step;         // travi, pista, gradini
		FLinearColor Light;            // la luce delle stanze
	};

	const FDeckStyle& StyleOf(int32 Side)
	{
		static const FDeckStyle S[3] = {
			{ RustMetal, Hull, Steel, NeonRed, Steel, ConcreteDark, Hull, Steel, ConcreteDark, Hull, FLinearColor(1.f, 0.72f, 0.5f) },
			{ MarbleGold, Marble, Marble, HaloGold, MarbleGold, TileWhite, MarbleGold, Gold, Marble, MarbleGold, FLinearColor(1.f, 0.88f, 0.66f) },
			{ Chitin, BoneRib, Chitin, NeonGreen, BoneRib, BoneWall, Chitin, Chitin, BoneWall, Bone, FLinearColor(0.72f, 1.f, 0.7f) } };
		return S[FMath::Clamp(Side, 0, 2)];
	}

	/** Dentro il vano di uno scalone (coi pianerottoli): li' niente colonne, travi, arredi. */
	bool InStairs(int32 X, int32 Y)
	{
		if (X >= 1 && X <= 35 && Y >= 1 && Y <= 19) { return true; }
		return X >= DLen - 36 && X <= DLen - 2 && Y >= DWid - 20 && Y <= DWid - 2;
	}
	bool InWell(int32 X, int32 Y, int32 R) { return FMath::Square(X - WellX + 0.5f) + FMath::Square(Y - DMid + 0.5f) < (R + 0.3f) * (R + 0.3f); }
	uint32 DeckHash(const FIntVector& K) { return uint32(K.X * 73856093) ^ uint32(K.Y * 19349663) ^ uint32(K.Z * 83492791); }
}

// ---------------------------------------------------------------------------
// Le coordinate
// ---------------------------------------------------------------------------

FIntVector AEyeSpacePirateShip::CellToShip(const FIntVector& C) const
{
	if (Dir > 0) { return FIntVector(C.X - Origin.X + Len / 2, C.Y - Origin.Y + Wid / 2, C.Z - Origin.Z); }
	return FIntVector(Origin.X + Len / 2 - C.X - 1, Origin.Y + Wid / 2 - C.Y - 1, C.Z - Origin.Z);
}

int32 AEyeSpacePirateShip::LevelAt(const FVector& Feet) const
{
	const float Z = ToShip(Feet).Z;
	return FMath::Clamp(FMath::FloorToInt((Z + 0.6f - FEyeDeckPlan::Base) / FEyeDeckPlan::Storey), 0, FEyeDeckPlan::Roof);
}

bool AEyeSpacePirateShip::InDeckZone(const FVector& S) const
{
	if (S.Z > Fl(FEyeDeckPlan::Roof) + 44.f) { return false; }   // (la nave-casa posata sulla pista e' alta una ventina di celle)
	if (S.X >= 0.f && S.X <= Len && S.Y >= 0.f && S.Y <= Wid) { return S.Z >= -1.f; }
	// la terrazza e il suo scalino: dentro la cornice solo da sopra il dorso
	constexpr float Ax = FEyeDeckPlan::ApronX + FEyeDeckPlan::Kerb, Ay = FEyeDeckPlan::ApronY + FEyeDeckPlan::Kerb;
	return S.X >= -Ax && S.X <= Len + Ax && S.Y >= -Ay && S.Y <= Wid + Ay && S.Z >= DeckZ - 1.6f;
}

FVector AEyeSpacePirateShip::DeckPoint(float X, float Y, int32 Level) const
{
	if (!bCapital) { return DeckPoint(X, Y); }
	const int32 IX = FMath::FloorToInt(X), IY = FMath::FloorToInt(Y);
	const int32 F = Fl(FMath::Clamp(Level, 0, FEyeDeckPlan::Roof));
	auto Has = [&](int32 Z) { return Cells.Contains(ShipToCell(IX, IY, Z)); };
	// dal pavimento in su (un gradino, una cassa), poi in giu' (una buca: si vede il piano di sotto)
	for (int32 Z = F - 1; Z <= F + 9; ++Z) { if (Has(Z) && !Has(Z + 1) && !Has(Z + 2) && !Has(Z + 3)) { return ToWorld(FVector(X, Y, Z + 1)); } }
	for (int32 Z = F - 2; Z >= 0; --Z) { if (Has(Z)) { return ToWorld(FVector(X, Y, Z + 1)); } }
	return ToWorld(FVector(X, Y, F));
}

bool AEyeSpacePirateShip::IsWalkable(float X, float Y, int32 Level) const
{
	if (!bCapital) { return IsWalkable(X, Y); }
	const int32 IX = FMath::FloorToInt(X), IY = FMath::FloorToInt(Y);
	const int32 F = Fl(FMath::Clamp(Level, 0, FEyeDeckPlan::Roof));
	auto Has = [&](int32 Z) { return Cells.Contains(ShipToCell(IX, IY, Z)); };
	return Has(F - 1) && !Has(F) && !Has(F + 1) && !Has(F + 2) && !Has(F + 3);
}

FVector AEyeSpacePirateShip::GetHangarPoint() const { return DeckPoint(38.5f, 24.f, 2); }
FVector AEyeSpacePirateShip::GetRoofPoint(float X, float Y) const { return ToWorld(FVector(X, Y, Fl(FEyeDeckPlan::Roof))); }
FVector AEyeSpacePirateShip::GetReactorPoint() const { return ToWorld(FVector(WellX, DMid, Fl(0) + 3.f)); }
FVector AEyeSpacePirateShip::GetCaptainSeat() const { return ToWorld(FVector(149.f, 20.f, DeckZ)) + FVector(0.f, 0.f, 5.f); }
FVector AEyeSpacePirateShip::DispatchPanel() const { return ToWorld(FVector(52.f, 42.f, DeckZ)); }
bool AEyeSpacePirateShip::PanelOnline() const { return HasCell(54, 41, DeckZ + 2) || HasCell(54, 42, DeckZ + 2); }
bool AEyeSpacePirateShip::HelmOnline() const { return HasCell(149, 20, DeckZ - 1); }
// (Claude di Manu) via le macchine finte di cubi: i mezzi veri arrivano dalla stiva con la capsula. Pronto = non ancora sbarcato
bool AEyeSpacePirateShip::BayOnline(int32 Bay) const { const AEyeSkyWar* SW = AEyeSkyWar::Get(this); return SW && SW->CargoSent(CapIndex) < 5 + Bay; }
bool AEyeSpacePirateShip::StationOnline(int32 Station) const
{
	if (Station == 0) { return HasCell(80, 1, DeckZ + 2); }
	if (Station == 1) { return HasCell(80, DWid - 2, DeckZ + 2); }
	return true;
}

FVector AEyeSpacePirateShip::StationPoint(int32 Station) const
{
	switch (Station)
	{
	case 0: return ToWorld(FVector(80.f, 4.f, DeckZ));                 // l'infermeria
	case 1: return ToWorld(FVector(80.f, DWid - 4.f, DeckZ));          // l'armeria
	case 2: return ToWorld(FVector(4.f, 40.f, Fl(1)));                 // le capsule degli alloggi
	default: return ToWorld(FVector(4.f, 40.f, Fl(0)));                // le capsule delle macchine
	}
}

int32 AEyeSpacePirateShip::ServiceAt(const FVector& Feet) const
{
	for (int32 I = 0; I < 4; ++I)
	{
		const FVector At = StationPoint(I);
		if (FMath::Abs(Feet.Z - At.Z) < 120.f && FVector::DistSquared2D(Feet, At) < FMath::Square(I < 2 ? 190.f : 240.f)) { return I; }
	}
	return -1;
}

const TCHAR* AEyeSpacePirateShip::LevelName(int32 Level)
{
	static const TCHAR* N[] = { TEXT("MACCHINE"), TEXT("ALLOGGI"), TEXT("PONTE"), TEXT("PISTA") };
	return N[FMath::Clamp(Level, 0, 3)];
}

const TCHAR* AEyeSpacePirateShip::RoomName(const FVector& Feet) const
{
	const FVector S = ToShip(Feet);
	const int32 L = LevelAt(Feet);
	const bool bOut = S.X < 0.f || S.X > Len || S.Y < 0.f || S.Y > Wid;
	if (L == 3) { return TEXT("ALL'APERTO"); }
	if (bOut) { return TEXT("TERRAZZA"); }
	if (InStairs(FMath::FloorToInt(S.X), FMath::FloorToInt(S.Y))) { return S.X < Len / 2 ? TEXT("SCALONE DI POPPA") : TEXT("SCALONE DI PRUA"); }
	const int32 Part = S.X < WallA ? 0 : (S.X < WallB ? 1 : 2);
	if (L == 0) { return Part == 0 ? TEXT("MOTORI") : (Part == 1 ? TEXT("SALA DEL REATTORE") : TEXT("STIVA")); }
	if (L == 1) { return Part == 0 ? TEXT("CAMERATE") : (Part == 1 ? TEXT("MENSA") : TEXT("SALA TATTICA")); }
	if (Part == 1) { return S.Y < RoomLo ? TEXT("INFERMERIA") : (S.Y > RoomHi ? TEXT("ARMERIA") : TEXT("POZZO DEL REATTORE")); }
	return Part == 0 ? TEXT("HANGAR") : TEXT("PLANCIA");
}

// la strada piu' corta verso l'aperto: ai piani bassi lo scalone, sul ponte il portone, poi sei fuori
bool AEyeSpacePirateShip::WayOut(const FVector& Feet, FVector& OutAt, FString& OutText) const
{
	if (!bCapital) { return false; }
	const FVector S = ToShip(Feet);
	const int32 L = LevelAt(Feet);
	if (L >= 3 || S.X < 0.f || S.X > Len || S.Y < 0.f || S.Y > Wid) { return false; }
	float Best = 1e9f;
	auto Try = [&](float X, float Y, float Z, const TCHAR* T)
	{
		const float D = FVector2D::Distance(FVector2D(S.X, S.Y), FVector2D(X, Y));
		if (D < Best) { Best = D; OutAt = ToWorld(FVector(X, Y, Z + 3.f)); OutText = T; }
	};
	if (L == 2)
	{
		for (const FGate& G : Gates) { Try(G.X, G.Y, DeckZ, TEXT("USCITA")); }
	}
	else
	{
		// il piede della rampa che sale da questo piano (a poppa, e la sua gemella a prua)
		const FVector2D A = L == 0 ? FVector2D(8.f, 6.f) : FVector2D(30.f, 15.f);
		Try(A.X, A.Y, Fl(L), TEXT("SALI: SCALONE"));
		Try(Len - A.X, Wid - A.Y, Fl(L), TEXT("SALI: SCALONE"));
	}
	return Best < 1e8f;
}

// ---------------------------------------------------------------------------
// La nascita
// ---------------------------------------------------------------------------

void AEyeSpacePirateShip::SetupCapital(const FVector& Center, int32 InSide, int32 InCap, int32 InDir)
{
	bCapital = true;
	CapIndex = InCap;
	Dir = InDir >= 0 ? 1 : -1;
	Side = 1;
	Faction = InSide;
	// l'incrociatore della TUA fazione: la ciurma e' amica (non spara, la lasci stare)
	if (const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this)) { bFriendly = (int32)Me->GetFaction() == InSide; }
	Len = DLen; Wid = DWid; DeckZ = Fl(2);
	Health = MaxHealth = 1000.f;
	GunXs.Reset();
	// Center = la cima dello scafo spianato: lo scalino della terrazza (DeckZ - 1) ci sta sopra di 5 cm
	Offset = Center + FVector(0.f, 0.f, 5.f) - FVector(Origin.X, Origin.Y, Origin.Z + DeckZ - 1) * DVS;
	const double T0 = FPlatformTime::Seconds();
	BuildCapital();
	const double T1 = FPlatformTime::Seconds();
	RemeshDeck();
	UE_LOG(LogTemp, Display, TEXT("EyeCruiserDeck: %d blocchi, %d arredi, %d luci, %d tasselli; costruito in %.0f ms, disegnato in %.0f ms"),
		Cells.Num(), DeckProps.Num(), DeckLamps.Num(), DeckChunks.Num(), (T1 - T0) * 1000., (FPlatformTime::Seconds() - T1) * 1000.);

	// la luce del reattore, a meta' del pozzo (si vede da tutti e tre i piani)
	Lantern = NewObject<UPointLightComponent>(this);
	Lantern->SetupAttachment(RootComponent);
	Lantern->SetAbsolute(true, true, true);
	Lantern->SetIntensity(120000.f);
	Lantern->SetAttenuationRadius(3000.f);
	Lantern->SetLightColor(InSide == 0 ? FLinearColor(1.f, 0.45f, 0.15f) : (InSide == 2 ? FLinearColor(0.4f, 1.f, 0.3f) : FLinearColor(0.45f, 0.8f, 1.f)));
	Lantern->SetCastShadows(false);
	Lantern->RegisterComponent();
	InstallSigns();
	SpawnCrew();
}

void AEyeSpacePirateShip::BuildCapital()
{
	Cells.Reset();
	Gates.Reset();
	DeckLamps.Reset();
	const FDeckStyle& St = StyleOf(Faction);
	constexpr int32 Roof = FEyeDeckPlan::Roof;
	auto Fill = [this](int32 X0, int32 X1, int32 Y0, int32 Y1, int32 Z0, int32 Z1, uint8 B)
	{
		for (int32 X = X0; X <= X1; ++X) for (int32 Y = Y0; Y <= Y1; ++Y) for (int32 Z = Z0; Z <= Z1; ++Z) { Put(X, Y, Z, B); }
	};
	// lo stesso, anche per la meta' gemella girata di 180 gradi (lo scalone di prua)
	auto Both = [&](int32 X0, int32 X1, int32 Y0, int32 Y1, int32 Z0, int32 Z1, uint8 B)
	{
		Fill(X0, X1, Y0, Y1, Z0, Z1, B);
		Fill(DLen - 1 - X1, DLen - 1 - X0, DWid - 1 - Y1, DWid - 1 - Y0, Z0, Z1, B);
	};
	auto WallCell = [&](int32 H, int32 Along) -> uint8
	{
		if (H <= 1) { return St.Low; }
		if (H == 2 || H == 8) { return St.Frame; }
		if (H == 6) { return Along % 8 == 0 ? St.Frame : St.Trim; }
		return H > 6 ? St.Up : (Along % 8 == 0 ? St.Frame : St.Mid);
	};
	auto WallX = [&](int32 X, int32 Y0, int32 Y1, int32 L) { for (int32 Y = Y0; Y <= Y1; ++Y) for (int32 H = 0; H < 9; ++H) { Put(X, Y, Fl(L) + H, WallCell(H, Y)); } };
	auto WallY = [&](int32 Y, int32 X0, int32 X1, int32 L) { for (int32 X = X0; X <= X1; ++X) for (int32 H = 0; H < 9; ++H) { Put(X, Y, Fl(L) + H, WallCell(H, X)); } };
	// un'apertura alta H celle con la cornice accesa
	auto OpenX = [&](int32 X, int32 Y0, int32 Y1, int32 L, int32 H, uint8 Lit)
	{
		Fill(X, X, Y0, Y1, Fl(L), Fl(L) + H - 1, Air);
		Fill(X, X, Y0 - 1, Y0 - 1, Fl(L), Fl(L) + H, Lit); Fill(X, X, Y1 + 1, Y1 + 1, Fl(L), Fl(L) + H, Lit);
		Fill(X, X, Y0, Y1, Fl(L) + H, Fl(L) + H, Lit);
	};
	auto OpenY = [&](int32 Y, int32 X0, int32 X1, int32 L, int32 H, uint8 Lit)
	{
		Fill(X0, X1, Y, Y, Fl(L), Fl(L) + H - 1, Air);
		Fill(X0 - 1, X0 - 1, Y, Y, Fl(L), Fl(L) + H, Lit); Fill(X1 + 1, X1 + 1, Y, Y, Fl(L), Fl(L) + H, Lit);
		Fill(X0, X1, Y, Y, Fl(L) + H, Fl(L) + H, Lit);
	};

	// --- i quattro solai: lastre da 4 m con le fughe; la pista ha i suoi colori ---
	for (int32 L = 0; L <= Roof; ++L)
	{
		for (int32 X = 0; X < DLen; ++X) for (int32 Y = 0; Y < DWid; ++Y)
		{
			const bool bJoint = X % 8 == 0 || Y % 8 == 2;
			Put(X, Y, Fl(L) - 1, L == Roof ? (bJoint ? St.Line : St.Pad) : (bJoint ? St.Line : St.Floor));
		}
	}
	// --- le pareti di fuori ---
	for (int32 L = 0; L < Roof; ++L)
	{
		WallX(0, 0, DWid - 1, L); WallX(DLen - 1, 0, DWid - 1, L);
		WallY(0, 0, DLen - 1, L); WallY(DWid - 1, 0, DLen - 1, L);
	}
	// --- le due paratie, con un arco largo 8 m; ai lati dell'arco il ponte ha le stanze ---
	for (int32 L = 0; L < Roof; ++L)
	{
		for (int32 X : { WallA, WallB }) { WallX(X, 1, DWid - 2, L); OpenX(X, 18, 33, L, 7, St.Trim); }
	}
	WallY(RoomLo, WallA + 1, WallB - 1, 2); OpenY(RoomLo, 73, 86, 2, 6, NeonGreen);
	WallY(RoomHi, WallA + 1, WallB - 1, 2); OpenY(RoomHi, 73, 86, 2, 6, Hazard);

	// --- IL POZZO DEL REATTORE: un buco tondo nei due solai, il nucleo acceso che li attraversa, il parapetto attorno ---
	for (int32 X = WellX - 9; X <= WellX + 8; ++X) for (int32 Y = DMid - 9; Y <= DMid + 8; ++Y)
	{
		const float D = FVector2D(X - WellX + 0.5f, Y - DMid + 0.5f).Size();
		for (int32 L = 1; L <= 2; ++L)
		{
			if (D < WellR + 0.3f) { Put(X, Y, Fl(L) - 1, Air); }
			else if (D < WellR + 1.3f) { Put(X, Y, Fl(L), St.Frame); Put(X, Y, Fl(L) + 1, (X + Y) % 3 ? St.Frame : St.Trim); }
			else if (D < WellR + 2.3f) { Put(X, Y, Fl(L) - 1, Hazard); }
		}
		if (D < 2.3f)
		{
			for (int32 Z = Fl(0); Z <= Fl(2) + 7; ++Z) { Put(X, Y, Z, (Z - Fl(0)) % 9 == 0 || Z >= Fl(2) + 7 ? St.Frame : JellyGlow); }
			Put(X, Y, Fl(2) + 8, St.Frame);
		}
		else if (D < 3.3f) { Put(X, Y, Fl(0), St.Frame); if ((X + Y) % 2 == 0) { Put(X, Y, Fl(2) + 8, St.Trim); } }
		else if (D >= 6.f && D < 7.f && FMath::Abs(X - WellX) > 2 && FMath::Abs(Y - DMid) > 2) { Put(X, Y, Fl(0), Hazard); }
	}
	for (int32 s = 0; s < 4; ++s)   // i quattro condotti attorno al nucleo, dal fondo al soffitto del ponte
	{
		Fill(WellX - 1 + (s < 2 ? -4 : 4), WellX + (s < 2 ? -4 : 4), DMid - 1 + (s % 2 ? -4 : 4), DMid + (s % 2 ? -4 : 4), Fl(0), Fl(0) + 5, Pipe);
	}

	// --- I DUE SCALONI: tre rampe da dieci alzate, ognuna larga otto celle, in due corsie affiancate ---
	auto Flight = [&](int32 L, int32 Y0, bool bUpX)
	{
		constexpr int32 X0 = 10, X1 = 27;
		const int32 F = Fl(L), Next = Fl(L + 1);
		Both(X0, X1, Y0, Y0 + 7, Next - 1, Next - 1, Air);   // il vano nel solaio di sopra: tutta la rampa, la testa non tocca mai
		for (int32 K = 1; K <= 9; ++K)
		{
			const int32 A = bUpX ? X0 + (K - 1) * 2 : X1 - (K - 1) * 2 - 1;
			Both(A, A + 1, Y0, Y0 + 7, F, F + K - 2, St.Low);          // piena sotto
			Both(A, A + 1, Y0, Y0 + 7, F + K - 1, F + K - 1, St.Step);
			Both(A, A + 1, Y0 + 3, Y0 + 4, F + K - 1, F + K - 1, St.Line);
			for (int32 Y : { Y0 - 1, Y0 + 8 })   // le balaustre, un metro sopra il gradino, col corrimano acceso
			{
				Both(A, A + 1, Y, Y, F, F + K, St.Frame);
				Both(A, A + 1, Y, Y, F + K + 1, F + K + 1, K % 2 ? St.Trim : St.Frame);
			}
		}
		// il parapetto attorno al vano, al piano di sopra (aperto solo dove si arriva)
		const int32 Shut = bUpX ? X0 - 1 : X1 + 1;
		for (int32 H = 0; H <= 1; ++H)
		{
			const uint8 B = H ? St.Trim : St.Frame;
			Both(X0, X1, Y0 - 1, Y0 - 1, Next + H, Next + H, B);
			Both(X0, X1, Y0 + 8, Y0 + 8, Next + H, Next + H, B);
			Both(Shut, Shut, Y0 - 1, Y0 + 8, Next + H, Next + H, B);
		}
	};
	Flight(0, 2, true);
	Flight(1, 11, false);
	Flight(2, 2, true);

	// --- LA PLANCIA E' UNA VETRATA: niente vetro finto, un campo di forza (si vede fuori davvero), montanti ogni 4 m ---
	for (int32 Y = 2; Y <= DWid - 3; ++Y) { for (int32 H = 1; H <= 6; ++H) { Put(DLen - 1, Y, DeckZ + H, Y % 8 == 2 ? St.Frame : Air); } }
	for (int32 X = 124; X <= DLen - 3; ++X) { for (int32 H = 1; H <= 6; ++H) { Put(X, 0, DeckZ + H, X % 8 == 4 ? St.Frame : Air); } }

	// --- I PORTONI del ponte: larghi 6-8 m, alti 3,5, cornice azzurra accesa. Si esce sulla terrazza ---
	auto Gate = [&](bool bAlongY, int32 At, int32 A, int32 B)
	{
		if (bAlongY) { OpenX(At, A, B, 2, 7, NeonCyan); Gates.Add({ At ? float(DLen) : 0.f, (A + B + 1) * 0.5f }); }
		else { OpenY(At, A, B, 2, 7, NeonCyan); Gates.Add({ (A + B + 1) * 0.5f, At ? float(DWid) : 0.f }); }
	};
	Gate(true, 0, 20, 31);
	Gate(false, 0, 40, 51); Gate(false, DWid - 1, 40, 51);
	Gate(false, 0, 109, 120); Gate(false, DWid - 1, 109, 120);
	Gate(true, DLen - 1, 5, 14);

	// --- LA TERRAZZA tutto attorno, con la ringhiera e i passaggi; fuori, uno scalino appoggiato sul dorso dello scafo ---
	{
		constexpr int32 Ax = FEyeDeckPlan::ApronX, Ay = FEyeDeckPlan::ApronY, Kb = FEyeDeckPlan::Kerb;
		for (int32 X = -Ax - Kb; X < DLen + Ax + Kb; ++X) for (int32 Y = -Ay - Kb; Y < DWid + Ay + Kb; ++Y)
		{
			if (X >= 0 && X < DLen && Y >= 0 && Y < DWid) { continue; }
			const bool bKerb = X < -Ax || X >= DLen + Ax || Y < -Ay || Y >= DWid + Ay;
			if (bKerb) { Put(X, Y, DeckZ - 2, (X + Y) % 2 ? Hazard : St.Low); continue; }
			const bool bEdge = X == -Ax || X == DLen + Ax - 1 || Y == -Ay || Y == DWid + Ay - 1;
			Put(X, Y, DeckZ - 1, bEdge ? St.Frame : ((X & 7) == 0 || (Y & 7) == 2 ? St.Line : St.Pad));
			if (!bEdge) { continue; }
			// i passaggi: davanti ai portoni di poppa e di prua, e a meta' dei fianchi
			const bool bGap = (X == -Ax && Y >= 20 && Y <= 31) || (X == DLen + Ax - 1 && Y >= 5 && Y <= 14) || ((Y == -Ay || Y == DWid + Ay - 1) && ((X >= 40 && X <= 51) || (X >= 109 && X <= 120)));
			if (bGap) { Put(X, Y, DeckZ - 1, NeonCyan); continue; }
			const int32 Along = (X == -Ax || X == DLen + Ax - 1) ? Y : X;
			Put(X, Y, DeckZ, St.Frame);
			Put(X, Y, DeckZ + 1, Along % 6 == 0 ? Lamp : St.Frame);
			// un lampione ogni quattro fa luce davvero: nello spazio, all'ombra, la terrazza era tutta nera
			if (Along % 24 == 0) { DeckLamps.Add({ FVector(FMath::Clamp(X + 0.5f, -Ax + 2.5f, DLen + Ax - 2.5f), FMath::Clamp(Y + 0.5f, -Ay + 2.5f, DWid + Ay - 2.5f), DeckZ + 4.5f), ShipToCell(X, Y, DeckZ + 1), 2, nullptr, true }); }
		}
	}

	// --- LA PISTA: il bordo coi fari, le piazzole, la copertura degli scaloni ---
	{
		const int32 F = Fl(Roof);
		for (int32 X = 0; X < DLen; ++X) for (int32 Y : { 0, DWid - 1 }) 
		{
			Put(X, Y, F, X % 6 == 0 ? Lamp : (X % 6 < 3 ? Hazard : St.Frame));
			if (X % 24 == 0) { DeckLamps.Add({ FVector(X + 0.5f, Y ? DWid - 3.f : 3.f, F + 4.5f), ShipToCell(X, Y, F), Roof, nullptr, true }); }
		}
		for (int32 Y = 0; Y < DWid; ++Y) for (int32 X : { 0, DLen - 1 }) { Put(X, Y, F, Y % 6 == 0 ? Lamp : (Y % 6 < 3 ? Hazard : St.Frame)); }
		for (int32 P = 0; P < FEyeDeckPlan::NumPads; ++P)
		{
			const FEyeDeckPlan::FPad Pd = FEyeDeckPlan::Pad(P);
			if (Pd.bHome)
			{
				// la nave-casa: un rettangolo a strisce lungo quanto lei, i triangoli che dicono la prua
				for (int32 X = Pd.X - 33; X <= Pd.X + 32; ++X) for (int32 Y = Pd.Y - 13; Y <= Pd.Y + 12; ++Y)
				{
					const bool bRim = X == Pd.X - 33 || X == Pd.X + 32 || Y == Pd.Y - 13 || Y == Pd.Y + 12;
					if (bRim) { Put(X, Y, F - 1, (X + Y) % 4 < 2 ? Hazard : St.Trim); }
					else if (X > Pd.X + 18 && FMath::Abs(Y - Pd.Y + 0.5f) < (Pd.X + 30 - X) * 0.9f && FMath::Abs(Y - Pd.Y + 0.5f) > (Pd.X + 26 - X) * 0.9f) { Put(X, Y, F - 1, St.Trim); }
				}
				continue;
			}
			for (int32 X = Pd.X - 10; X <= Pd.X + 9; ++X) for (int32 Y = Pd.Y - 10; Y <= Pd.Y + 9; ++Y)
			{
				const float A = X - Pd.X + 0.5f, B = Y - Pd.Y + 0.5f, D = FVector2D(A, B).Size();
				if (D > 8.6f && D < 9.8f) { Put(X, Y, F - 1, Hazard); }
				else if (D > 7.4f && D <= 8.6f && FMath::Abs(FMath::Abs(A) - FMath::Abs(B)) < 1.1f) { Put(X, Y, F - 1, Lamp); }
				else if (D < 6.f && ((FMath::Abs(FMath::Abs(B) - 3.f) < 1.f && FMath::Abs(A) < 4.f) || (FMath::Abs(A) < 1.f && FMath::Abs(B) < 3.f))) { Put(X, Y, F - 1, St.Trim); }
			}
		}
		// il chiosco sopra ogni scalone: quattro pilastri, il tetto, la fascia accesa: si vede da tutta la pista
		for (int32 X : { 8, 30 }) for (int32 Y : { 1, 10 }) { Both(X, X, Y, Y, F, F + 6, St.Frame); }
		Both(8, 30, 1, 10, F + 7, F + 7, St.Low);
		Both(8, 30, 1, 1, F + 8, F + 8, NeonCyan); Both(8, 30, 10, 10, F + 8, F + 8, NeonCyan);
		Both(8, 8, 1, 10, F + 8, F + 8, NeonCyan); Both(30, 30, 1, 10, F + 8, F + 8, NeonCyan);
		for (int32 X = 12; X <= 26; X += 5) { Both(X, X + 1, 5, 6, F + 6, F + 6, Lamp); }
		Both(28, 34, 2, 9, F - 1, F - 1, NeonCyan); Both(29, 33, 3, 8, F - 1, F - 1, St.Pad);
	}

	// --- LE COLONNE, LE TRAVI, LE PLAFONIERE: uguali su ogni piano, mai negli scaloni ne' nel pozzo ---
	for (int32 L = 0; L < Roof; ++L)
	{
		const int32 F = Fl(L), Top = F + 8;
		for (int32 X = 8; X < DLen - 4; X += 16)
		{
			for (int32 Y = 1; Y < DWid - 1; ++Y)
			{
				if (InStairs(X, Y) || InWell(X, Y, 8) || Cells.Contains(ShipToCell(X, Y, Top))) { continue; }
				Put(X, Y, Top, St.Beam);
				if (Y % 16 == 9 || Y % 16 == 10) { Put(X, Y, Top - 1, St.Beam); }
			}
		}
		static const int32 ColX[] = { 38, 50, 62, 98, 108, 121 };
		for (int32 X : ColX) for (int32 Y : { 16, 34 })
		{
			if (InStairs(X, Y) || InStairs(X + 1, Y + 1) || (L == 2 && X > WallA && X < WallB)) { continue; }
			Fill(X, X + 1, Y, Y + 1, F, Top, St.Frame);
			Fill(X, X + 1, Y, Y + 1, F + 3, F + 3, St.Trim);
			Fill(X, X + 1, Y, Y + 1, F + 6, F + 6, St.Trim);
			Fill(X - 1, X + 2, Y - 1, Y + 2, F, F, St.Low);
		}
		for (int32 X = 4; X < DLen - 3; X += 8) for (int32 Y = 6; Y < DWid - 3; Y += 10)
		{
			if (InWell(X, Y, 8) || Cells.Contains(ShipToCell(X, Y, Top)) || !Cells.Contains(ShipToCell(X, Y, Top + 1))) { continue; }
			Fill(X, X + 2, Y, Y, Top, Top, Lamp);
			// una luce vera ogni due plafoniere
			if ((X / 8 + Y / 10) % 2 == 0) { DeckLamps.Add({ FVector(X + 1.5f, Y + 0.5f, Top - 1.2f), ShipToCell(X + 1, Y, Top), L, nullptr }); }
		}
	}

	// --- LA RIGA AZZURRA: lungo la nave su ogni piano, e da li' agli scaloni e ai portoni ---
	{
		auto Guide = [&](int32 X0, int32 X1, int32 Y0, int32 Y1, int32 L)
		{
			for (int32 X = X0; X <= X1; ++X) for (int32 Y = Y0; Y <= Y1; ++Y)
			{
				const FIntVector C = ShipToCell(X, Y, Fl(L) - 1);
				if (Cells.Contains(C)) { Cells.Add(C, NeonCyan); }
			}
		};
		for (int32 L = 0; L < Roof; ++L)
		{
			Guide(36, DLen - 37, 19, 19, L); Guide(36, DLen - 37, 32, 32, L);
			// verso il piede (e la cima) delle rampe
			Guide(36, 36, 6, 19, L); Guide(29, 36, 6, 6, L);
			Guide(DLen - 37, DLen - 37, 32, DWid - 7, L); Guide(DLen - 37, DLen - 30, DWid - 7, DWid - 7, L);
			Guide(1, 36, 20, 20, L); Guide(DLen - 37, DLen - 2, 31, 31, L);
			Guide(5, 5, 6, 20, L); Guide(DLen - 6, DLen - 6, 31, DWid - 7, L);
		}
		Guide(45, 45, 0, 19, 2); Guide(45, 45, 32, DWid - 1, 2); Guide(114, 114, 0, 19, 2); Guide(114, 114, 32, DWid - 1, 2);
		Guide(114, DLen - 1, 10, 10, 2);
	}

	// --- PONTE, POPPA: L'HANGAR. Due piazzole libere per lo sbarco, la consolle per mandarli giu', le casse ---
	for (int32 Y : { 33, 43 }) for (int32 X = 11; X <= 28; ++X) for (int32 s : { -1, 1 }) { Put(X, Y + s * 4, DeckZ - 1, X % 4 ? Hazard : Lamp); }
	Fill(54, 55, 39, 44, DeckZ, DeckZ + 1, St.Frame);
	Fill(54, 54, 39, 44, DeckZ + 2, DeckZ + 2, ScreenBlue);
	Fill(55, 55, 40, 43, DeckZ + 3, DeckZ + 4, ScreenBlue);
	Fill(51, 53, 39, 44, DeckZ - 1, DeckZ - 1, NeonCyan);
	Fill(31, 34, 47, 49, DeckZ, DeckZ + 1, CrateMil); Fill(32, 33, 48, 49, DeckZ + 2, DeckZ + 3, CrateMil);
	Fill(52, 54, 2, 5, DeckZ, DeckZ + 1, Crate); Fill(53, 54, 2, 3, DeckZ + 2, DeckZ + 2, Crate);
	// --- PONTE, CENTRO: infermeria a sinistra, armeria a destra ---
	for (int32 X : { 60, 66, 91, 97 }) { Fill(X, X + 2, 3, 8, DeckZ, DeckZ, Cloth); Fill(X, X + 2, 3, 4, DeckZ + 1, DeckZ + 1, TileWhite); Put(X + 1, 2, DeckZ + 1, ConsoleLit); }
	for (int32 X = 77; X <= 82; ++X) for (int32 H = 0; H <= 5; ++H)
	{
		const bool bCross = H > 0 && H < 5 && (X == 79 || X == 80 || H == 2 || H == 3) && X > 77 && X < 82;
		Put(X, 1, DeckZ + H, bCross ? NeonGreen : TileWhite);
	}
	Fill(77, 82, 2, 2, DeckZ, DeckZ, TileWhite);
	for (int32 X = 59; X <= 101; X += 3) { if (X >= 74 && X <= 85) { continue; } Fill(X, X + 1, DWid - 3, DWid - 2, DeckZ, DeckZ + 4, St.Frame); Fill(X, X + 1, DWid - 3, DWid - 3, DeckZ + 1, DeckZ + 1, Electronics); Fill(X, X + 1, DWid - 3, DWid - 3, DeckZ + 3, DeckZ + 3, Electronics); }
	Fill(77, 82, DWid - 2, DWid - 2, DeckZ, DeckZ + 4, Hazard); Fill(78, 81, DWid - 2, DWid - 2, DeckZ + 1, DeckZ + 3, GoodsYellow);
	Fill(77, 82, DWid - 3, DWid - 3, DeckZ, DeckZ, CrateMil);
	Fill(61, 65, 41, 43, DeckZ, DeckZ + 1, CrateMil); Fill(94, 98, 41, 43, DeckZ, DeckZ + 1, CrateMil); Fill(95, 97, 41, 42, DeckZ + 2, DeckZ + 2, CrateMil);
	// --- PONTE, PRUA: LA PLANCIA. Il tavolo della mappa, le consolle in fila, il timone ---
	Fill(126, 134, 14, 19, DeckZ, DeckZ, St.Frame); Fill(127, 133, 15, 18, DeckZ + 1, DeckZ + 1, ScreenBlue);
	for (int32 A = -2; A <= 2; ++A) for (int32 B = -2; B <= 1; ++B) for (int32 H = -2; H <= 2; ++H) { if (A * A + (B + 0.5f) * (B + 0.5f) + H * H < 5.2f && (A + B + H) % 2 == 0) { Put(130 + A, 17 + B, DeckZ + 5 + H, Crystal); } }
	for (int32 Y = 16; Y <= 25; ++Y) { Put(154, Y, DeckZ, St.Frame); Put(154, Y, DeckZ + 1, Y % 3 ? ConsoleLit : Electronics); }
	for (int32 Y : { 15, 26 }) { Fill(148, 154, Y, Y, DeckZ, DeckZ, St.Frame); Fill(150, 153, Y, Y, DeckZ + 1, DeckZ + 1, Electronics); }
	for (int32 X = 146; X <= 152; ++X) for (int32 Y = 17; Y <= 23; ++Y) { if (FMath::Square(X - 148.5f) + FMath::Square(Y - 19.5f) < 13.f) { Put(X, Y, DeckZ - 1, FMath::Square(X - 148.5f) + FMath::Square(Y - 19.5f) > 8.f ? St.Trim : St.Line); } }

	// --- ALLOGGI: le camerate a poppa, la mensa attorno al pozzo, la sala tattica a prua ---
	{
		const int32 F = Fl(1);
		for (int32 X = 10; X <= 50; X += 5) { Fill(X, X + 1, 42, 49, F, F, Cloth); Fill(X, X + 1, 42, 49, F + 3, F + 3, Cloth); for (int32 Y : { 42, 49 }) { Fill(X, X + 1, Y, Y, F + 1, F + 2, St.Frame); } Fill(X, X + 1, 48, 49, F + 1, F + 1, TileWhite); Put(X + 3, 50, F + 4, Lamp); }
		for (int32 X = 40; X <= 53; X += 2) { Fill(X, X, 1, 2, F, F + 4, (X / 2) % 2 ? St.Mid : St.Low); Put(X, 2, F + 3, St.Trim); }
		for (int32 Y : { 5, 9, 42, 46 }) for (int32 X : { 60, 70, 82, 92 }) { Fill(X, X + 7, Y, Y + 1, F, F, Plank); Fill(X, X + 7, Y, Y + 1, F + 1, F + 1, Plank); Fill(X, X + 7, Y - 1, Y - 1, F, F, Sofa); Fill(X, X + 7, Y + 2, Y + 2, F, F, Sofa); }
		Fill(60, 99, DWid - 2, DWid - 2, F, F + 1, St.Low); Fill(60, 99, DWid - 2, DWid - 2, F + 2, F + 2, Hob);
		Fill(110, 122, 8, 13, F, F, St.Frame); Fill(111, 121, 9, 12, F + 1, F + 1, ScreenBlue);
		Fill(136, 148, 8, 13, F, F, St.Frame); Fill(137, 147, 9, 12, F + 1, F + 1, ScreenBlue);
		for (int32 X = 108; X <= 152; X += 6) { Fill(X, X + 3, 1, 1, F + 2, F + 5, ScreenBlue); Fill(X, X + 3, 1, 2, F, F, Electronics); }
		for (int32 X : { 113, 118, 139, 144 }) { Put(X, 6, F, Sofa); Put(X, 15, F, Sofa); }
	}
	// --- MACCHINE: i motori a poppa, le consolle del reattore, la stiva col bottino a prua ---
	{
		const int32 F = Fl(0);
		for (int32 X : { 12, 24, 38 }) { Fill(X, X + 6, 40, 49, F, F + 5, Pipe); Fill(X + 1, X + 5, 39, 39, F + 1, F + 4, St.Trim); Fill(X + 1, X + 5, 40, 49, F + 6, F + 6, St.Low); Fill(X + 2, X + 4, 42, 43, F + 7, F + 8, Pipe); }
		for (int32 X : { 40, 48 }) { Fill(X, X + 4, 3, 12, F, F + 4, St.Low); Fill(X + 1, X + 3, 2, 13, F + 1, F + 3, Pipe); Fill(X, X + 4, 13, 13, F + 2, F + 2, St.Trim); }
		for (int32 X = 60; X <= 98; X += 6) for (int32 Y : { 1, DWid - 2 }) { Fill(X, X + 3, Y, Y, F, F + 1, Electronics); Fill(X, X + 3, Y, Y, F + 2, F + 3, X % 12 ? ScreenBlue : ConsoleLit); }
		for (int32 X : { 60, 97 }) for (int32 Y : { 5, 42 }) { Fill(X, X + 3, Y, Y + 3, F, F + 8, Pipe); Fill(X - 1, X + 4, Y - 1, Y + 4, F, F, Hazard); Fill(X, X + 3, Y, Y + 3, F + 4, F + 4, St.Trim); }
		for (int32 X : { 108, 116, 126, 134, 144 }) { Fill(X, X + 4, 2, 5, F, F + 2, CrateMil); Fill(X + 1, X + 3, 2, 4, F + 3, F + 4, Crate); }
		for (int32 X : { 110, 128, 142 }) { Fill(X, X + 3, 11, 14, F, F + 1, Crate); }
		Fill(120, 123, 9, 12, F, F, St.Frame); Fill(120, 123, 9, 12, F + 1, F + 1, Gold); Fill(121, 122, 10, 11, F + 2, F + 2, Gold);
	}
	// --- LE CAPSULE di salvataggio (alloggi e macchine), sulla parete di poppa ---
	for (int32 L = 0; L <= 1; ++L)
	{
		const int32 F = Fl(L);
		Fill(1, 1, 36, 44, F, F + 6, St.Low);
		for (int32 Y : { 36, 40, 44 }) { Fill(1, 2, Y, Y, F, F + 6, St.Frame); }
		for (int32 Y : { 37, 41 }) { Fill(1, 1, Y, Y + 2, F + 1, F + 4, NeonCyan); }
		Fill(1, 2, 36, 44, F + 6, F + 6, Hazard);
		Fill(2, 6, 37, 43, F - 1, F - 1, Hazard); Fill(3, 5, 38, 42, F - 1, F - 1, NeonCyan);
	}

	FurnishDeck();
	// ogni blocco ha il suo numero (uguale su tutti i computer): i danni viaggiano cosi'
	IndexCell.Reset(Cells.Num());
	for (const TPair<FIntVector, uint8>& It : Cells) { IndexCell.Add(It.Key); }
	IndexCell.Sort([](const FIntVector& A, const FIntVector& B) { return A.Z != B.Z ? A.Z < B.Z : (A.Y != B.Y ? A.Y < B.Y : A.X < B.X); });
	CellIndex.Reset();
	CellIndex.Reserve(IndexCell.Num());
	for (int32 I = 0; I < IndexCell.Num(); ++I) { CellIndex.Add(IndexCell[I], I); }
	DirtyChunks.Reset();
	for (const TPair<FIntVector, uint8>& It : Cells) { DirtyChunks.Add(ChunkOf(It.Key)); }
	ApplyDeckDamage();
	bDirty = true;
}

// ---------------------------------------------------------------------------
// Gli arredi fatti in Blender (Tools/interni_blender.py). I solidi riempiono la griglia di blocchi "fantasma": non si vedono
// ma ci sbatti, e i colpi li prendono. Rotto un fantasma su tre, l'arredo salta.
// ---------------------------------------------------------------------------
void AEyeSpacePirateShip::FurnishDeck()
{
	static const TCHAR* Letter[3] = { TEXT("R"), TEXT("O"), TEXT("V") };
	const int32 Fc = FMath::Clamp(Faction, 0, 2);
	auto Prop = [&](const TCHAR* Kind, float X, float Y, int32 L, float Yaw, float MaxH, bool bHang, bool bSolid)
	{
		const FString N = FString::Printf(TEXT("SM_INT_%s_%s"), Letter[Fc], Kind);
		UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/%s.%s"), *N, *N));
		if (!SM) { UE_LOG(LogTemp, Warning, TEXT("EyeCruiserDeck: manca %s"), *N); return; }
		const FBox B = SM->GetBoundingBox();
		const float Scale = FMath::Min(1.f, MaxH / FMath::Max(1.f, float(B.GetSize().Z)));
		const int32 I = DeckProps.Num();
		FDeckProp& P = DeckProps.AddDefaulted_GetRef();
		const FVector At = ToWorld(FVector(X, Y, bHang ? Fl(L) + 9.f : Fl(L)));
		P.C = NewObject<UStaticMeshComponent>(this);
		P.C->SetupAttachment(RootComponent);
		P.C->SetAbsolute(true, true, true);
		P.C->SetStaticMesh(SM);
		P.C->SetWorldTransform(FTransform(FRotator(0.f, Yaw + DeckYaw(), 0.f), At, FVector(Scale)));
		P.C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P.C->SetCastShadow(!bHang);
		P.C->SetCullDistance(9000.f);
		P.C->RegisterComponent();
		if (!bSolid) { return; }
		const FBox W = B.TransformBy(FTransform(FRotator(0.f, Yaw, 0.f), FVector::ZeroVector, FVector(Scale / DVS)));
		for (int32 x = FMath::FloorToInt(X + W.Min.X * 0.8f + 0.25f); x <= FMath::FloorToInt(X + W.Max.X * 0.8f - 0.25f); ++x)
		for (int32 y = FMath::FloorToInt(Y + W.Min.Y * 0.8f + 0.25f); y <= FMath::FloorToInt(Y + W.Max.Y * 0.8f - 0.25f); ++y)
		for (int32 z = 0; z < FMath::Min(8, FMath::CeilToInt(W.Max.Z * 0.9f)); ++z)
		{
			const FIntVector C = ShipToCell(x, y, Fl(L) + z);
			if (Cells.Contains(C)) { continue; }
			Cells.Add(C, GhostProp);
			PropAt.Add(C, I);
			++P.Left;
		}
		P.Left = FMath::Max(1, P.Left * 2 / 3);
	};
	// alle pareti e in fila lungo la nave; appesi sopra la mensa, la plancia, l'hangar
	static const TCHAR* Stand[3] = { TEXT("Vasca"), TEXT("Pilastro"), TEXT("Uova") };
	static const TCHAR* Hang[3] = { TEXT("Occhio"), TEXT("Lampadario"), TEXT("Ragno") };
	Prop(Stand[Fc], 62.f, 11.f, 0, 90.f, 330.f, false, true);  Prop(Stand[Fc], 92.f, 11.f, 0, 90.f, 330.f, false, true);
	Prop(Stand[Fc], 68.f, 45.f, 0, -90.f, 330.f, false, true); Prop(Stand[Fc], 90.f, 45.f, 0, -90.f, 330.f, false, true);
	Prop(Stand[Fc], 128.f, 24.f, 1, 180.f, 330.f, false, true); Prop(Stand[Fc], 146.f, 24.f, 1, 180.f, 330.f, false, true);
	Prop(Stand[Fc], 122.f, 5.f, 2, 90.f, 330.f, false, true);
	Prop(Hang[Fc], 65.f, 8.f, 1, 0.f, 190.f, true, false);  Prop(Hang[Fc], 95.f, 8.f, 1, 0.f, 190.f, true, false);
	Prop(Hang[Fc], 65.f, 44.f, 1, 0.f, 190.f, true, false); Prop(Hang[Fc], 95.f, 44.f, 1, 0.f, 190.f, true, false);
	Prop(Hang[Fc], 142.f, 11.f, 2, 0.f, 190.f, true, false); Prop(Hang[Fc], 20.f, 26.f, 2, 0.f, 190.f, true, false);
}

void AEyeSpacePirateShip::BreakProp(int32 I)
{
	if (!DeckProps.IsValidIndex(I) || !DeckProps[I].C) { return; }
	const FVector At = DeckProps[I].C->Bounds.Origin;
	DeckProps[I].C->DestroyComponent();
	DeckProps[I].C = nullptr;
	for (auto It = PropAt.CreateIterator(); It; ++It) { if (It->Value == I) { Cells.Remove(It->Key); It.RemoveCurrent(); } }
	if (Time < 1.f) { return; }   // appena costruito: era gia' rotto prima
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Debris(At, FLinearColor(0.3f, 0.25f, 0.22f), 26, FVector::ZeroVector, 700.f, 14.f); FX->Sparks(At, FVector::UpVector, 24, FLinearColor(1.f, 0.6f, 0.2f), 900.f); FX->Smoke(At, 3, 160.f, FLinearColor(0.2f, 0.2f, 0.2f), 2.f, 60.f); }
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), At, 0.8f, 0.9f, 5000.f); }
}

// ---------------------------------------------------------------------------
// Il disegno: tasselli da 32 x 32 x 16 blocchi (un colpo ne rifa' uno solo), le facce in fila unite in una.
// Gli schermi sono fatti di quadretti veri (8 x 8 per faccia), non di righe appoggiate sopra: quelle sfarfallavano.
// ---------------------------------------------------------------------------
void AEyeSpacePirateShip::TouchDeck(const FIntVector& C)
{
	for (const FIntVector& D : { FIntVector(0, 0, 0), FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, 1), FIntVector(0, 0, -1) }) { DirtyChunks.Add(ChunkOf(C + D)); }
	bDirty = true;
}

void AEyeSpacePirateShip::RemeshDeck()
{
	constexpr int32 SX = 32, SY = 32, SZ = 16;
	constexpr int32 PX = SX + 2, PY = SY + 2, PZ = SZ + 2;
	TArray<uint8> Near;
	Near.SetNumUninitialized(PX * PY * PZ);
	const FLinearColor Glow = Faction == 0 ? FLinearColor(1.f, 0.24f, 0.06f, 1.4f) : (Faction == 1 ? FLinearColor(1.f, 0.74f, 0.22f, 1.2f) : FLinearColor(0.2f, 1.f, 0.4f, 1.3f));
	const FLinearColor Cyan(0.12f, 0.8f, 1.f, 1.4f), Ink(0.006f, 0.014f, 0.024f, 0.f), Rim(0.05f, 0.055f, 0.065f, 0.f);
	for (const FIntVector& Key : DirtyChunks)
	{
		const FIntVector Lo(Key.X * SX, Key.Y * SY, Key.Z * SZ);
		int32 Any = 0;
		for (int32 z = 0; z < PZ; ++z) for (int32 y = 0; y < PY; ++y) for (int32 x = 0; x < PX; ++x)
		{
			const uint8* T = Cells.Find(Lo + FIntVector(x - 1, y - 1, z - 1));
			uint8 V = T ? (*T & 0x7F) : 0;
			if (V >= GhostShip) { V = 0; }
			Near[x + PX * (y + PY * z)] = V;
			Any += V;
		}
		TObjectPtr<UEyeMesh>& M = DeckChunks.FindOrAdd(Key);
		if (Any == 0) { if (M) { M->ClearAllMeshSections(); } continue; }
		TArray<FVector> V, N;
		TArray<int32> Tr;
		TArray<FVector2D> UV;
		TArray<FLinearColor> Col;
		auto Quad = [&](const FVector& A, const FVector& U, const FVector& W, const FVector& Nm, bool bFlip, const FLinearColor& C, float Pattern)
		{
			const int32 I = V.Num();
			V.Append({ A * DVS, (A + U) * DVS, (A + U + W) * DVS, (A + W) * DVS });
			for (int32 k = 0; k < 4; ++k) { N.Add(Nm); Col.Add(C); UV.Add(FVector2D(Pattern, 0.f)); }
			if (!bFlip) { Tr.Append({ I, I + 3, I + 1, I + 1, I + 3, I + 2 }); } else { Tr.Append({ I, I + 1, I + 3, I + 1, I + 2, I + 3 }); }
		};
		const int32 Size[3] = { SX, SY, SZ };
		for (int32 d = 0; d < 3; ++d) for (int32 s = -1; s <= 1; s += 2)
		{
			const int32 u = (d + 1) % 3, v = (d + 2) % 3;
			FIntVector Step(0);
			Step[d] = s;
			FVector Nm(0.f);
			Nm[d] = s;
			for (int32 i = 0; i < Size[d]; ++i) for (int32 k = 0; k < Size[v]; ++k)
			{
				int32 Run = 0;
				int32 RunKey = -1;
				for (int32 j = 0; j <= Size[u]; ++j)
				{
					int32 KeyNow = -1;
					FIntVector L(0);
					L[d] = i; L[u] = j; L[v] = k;
					uint8 T = 0;
					if (j < Size[u])
					{
						const int32 At = (L.X + 1) + PX * ((L.Y + 1) + PY * (L.Z + 1));
						T = Near[At];
						if (T && !Near[At + Step.X + PX * (Step.Y + PY * Step.Z)])
						{
							const FIntVector C = Lo + L;
							// sotto il ponte, la faccia di fuori sta contro lo scafo: non la vede nessuno
							bool bBuried = false;
							if (C.Z - Origin.Z < DeckZ - 1) { const FIntVector O = CellToShip(C + Step); bBuried = O.X < 0 || O.X >= Len || O.Y < 0 || O.Y >= Wid || O.Z < 0; }
							if (!bBuried)
							{
								if (d != 2 && (T == ScreenBlue || T == Electronics || T == ConsoleLit))
								{
									// uno schermo: cornice scura e otto righe di segni accesi
									const uint32 H = DeckHash(C);
									const FVector Base = FVector(C) + (s > 0 ? FVector(Step) : FVector::ZeroVector);
									for (int32 a = 0; a < 8; ++a)
									{
										int32 b0 = 0;
										auto Ink8 = [&](int32 b)
										{
											if (a == 0 || a == 7 || b == 0 || b == 7) { return 0; }
											const int32 Bar = 1 + int32((H >> ((a % 5) * 5)) & 7);
											if (T == ScreenBlue) { return b <= Bar && a % 2 ? 2 : 1; }
											return ((H >> ((a * 3 + b) % 24)) & 3) == 0 ? 3 : 1;
										};
										for (int32 b = 1; b <= 8; ++b)
										{
											if (b < 8 && Ink8(b) == Ink8(b0)) { continue; }
											const int32 What = Ink8(b0);
											FVector A = Base, U(0.f), W(0.f);
											const int32 Hor = 1 - d;   // l'asse orizzontale della faccia
											A[Hor] += b0 / 8.f; A.Z += a / 8.f;
											U[Hor] = (b - b0) / 8.f; W.Z = 1.f / 8.f;
											Quad(A, U, W, Nm, d == 0 ? s < 0 : s > 0, What == 0 ? Rim : (What == 1 ? Ink : (What == 2 ? Cyan : Glow)), 0.f);
											b0 = b;
										}
									}
								}
								else { KeyNow = int32(T) | (int32(DeckHash(FIntVector(C.X >> 3, C.Y >> 3, C.Z >> 3)) & 3) << 8); }   // lastre da 4 m, ognuna un filo diversa
							}
						}
					}
					if (KeyNow == RunKey) { ++Run; continue; }
					if (RunKey >= 0)
					{
						const uint8 B = uint8(RunKey & 0xFF);
						FLinearColor C = BlockColor(B) * (0.9f + 0.07f * (RunKey >> 8));
						C.A = Block(B).Emissive;
						FVector A(0.f), U(0.f), W(0.f);
						A[d] = Lo[d] + i + (s > 0 ? 1 : 0); A[u] = Lo[u] + j - Run; A[v] = Lo[v] + k;
						U[u] = Run; W[v] = 1.f;
						Quad(A, U, W, Nm, s < 0, C, BlockPattern(B));
					}
					RunKey = KeyNow;
					Run = 1;
				}
			}
		}
		if (!M)
		{
			M = NewObject<UEyeMesh>(this);
			M->SetupAttachment(RootComponent);
			M->SetAbsolute(true, true, true);
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			M->bNeverDistanceCull = true;
			M->RegisterComponent();
			M->SetMaterial(0, EyeAssets::Material(TEXT("M_VoxelShip")));
			M->SetCustomPrimitiveDataFloat(9, 1.f);   // niente curva del pianeta sulla nave
		}
		M->ClearAllMeshSections();
		M->CreateMeshSection_LinearColor(0, V, Tr, N, UV, Col, false, false);
		M->SetMaterial(0, EyeAssets::Material(TEXT("M_VoxelShip")));
		if (!bHung) { M->SetWorldLocation(Offset); }   // (sul relitto resta attaccato allo scafo)
	}
	DirtyChunks.Reset();
	bDirty = false;
	RemeshTimer = 0.1f;
}

// ---------------------------------------------------------------------------
// I cartelli e le luci
// ---------------------------------------------------------------------------
void AEyeSpacePirateShip::InstallSigns()
{
	const FColor Accent = Faction == 0 ? FColor(255, 150, 110) : (Faction == 1 ? FColor(120, 70, 10) : FColor(150, 255, 190));
	const FColor Out(90, 230, 255);
	// Angle: verso dove guarda la scritta (gradi nella nave: 0 = prua). X,Y: il muro a cui sta attaccata.
	auto Sign = [&](const TCHAR* NameText, int32 X, int32 Y, int32 L, int32 H, float Angle, float Size, const FColor& C)
	{
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(this);
		T->SetupAttachment(RootComponent);
		T->SetAbsolute(true, true, true);
		T->SetHorizontalAlignment(EHTA_Center);
		T->SetVerticalAlignment(EVRTA_TextCenter);
		T->SetWorldSize(Size);
		T->SetTextRenderColor(C);
		T->SetText(FText::FromString(NameText));
		T->SetCastShadow(false);
		T->SetCullDistance(8000.f);
		const FVector Local = FVector(X + 0.5f, Y + 0.5f, Fl(L) + H + 0.5f) + FRotator(0.f, Angle, 0.f).Vector() * 0.6f;
		T->SetWorldLocationAndRotation(ToWorld(Local), FRotator(0.f, Angle + DeckYaw(), 0.f));
		T->RegisterComponent();
		DeckSigns.Add(T);
		SignSupports.Add(ShipToCell(X, Y, Fl(L) + H));
	};
	// i portoni, da dentro
	Sign(TEXT("USCITA"), 0, 25, 2, 8, 0.f, 55.f, Out);
	Sign(TEXT("USCITA"), 45, 0, 2, 8, 90.f, 55.f, Out); Sign(TEXT("USCITA"), 45, DWid - 1, 2, 8, -90.f, 55.f, Out);
	Sign(TEXT("USCITA"), 114, 0, 2, 8, 90.f, 55.f, Out); Sign(TEXT("USCITA"), 114, DWid - 1, 2, 8, -90.f, 55.f, Out);
	Sign(TEXT("USCITA"), DLen - 1, 9, 2, 8, 180.f, 55.f, Out);
	// da fuori
	Sign(TEXT("HANGAR"), 0, 25, 2, 8, 180.f, 70.f, Out);
	Sign(TEXT("HANGAR"), 45, 0, 2, 8, -90.f, 70.f, Out); Sign(TEXT("HANGAR"), 45, DWid - 1, 2, 8, 90.f, 70.f, Out);
	Sign(TEXT("PLANCIA"), 114, 0, 2, 8, -90.f, 70.f, Out); Sign(TEXT("PLANCIA"), 114, DWid - 1, 2, 8, 90.f, 70.f, Out);
	Sign(TEXT("PLANCIA"), DLen - 1, 9, 2, 8, 0.f, 70.f, Out);
	// le paratie: cosa c'e' di la'
	static const TCHAR* Mid3[3] = { TEXT("REATTORE"), TEXT("MENSA"), TEXT("REATTORE  /  INFERMERIA  /  ARMERIA") };
	static const TCHAR* Aft3[3] = { TEXT("MOTORI"), TEXT("CAMERATE"), TEXT("HANGAR") };
	static const TCHAR* Bow3[3] = { TEXT("STIVA"), TEXT("SALA TATTICA"), TEXT("PLANCIA") };
	for (int32 L = 0; L < 3; ++L)
	{
		Sign(Mid3[L], WallA, 25, L, 8, 180.f, 48.f, Accent); Sign(Aft3[L], WallA, 25, L, 8, 0.f, 48.f, Accent);
		Sign(Bow3[L], WallB, 25, L, 8, 180.f, 48.f, Accent); Sign(Mid3[L], WallB, 25, L, 8, 0.f, 48.f, Accent);
	}
	Sign(TEXT("INFERMERIA"), 79, RoomLo, 2, 7, 90.f, 48.f, FColor(90, 255, 130)); Sign(TEXT("ARMERIA"), 79, RoomHi, 2, 7, -90.f, 48.f, FColor(255, 210, 60));
	Sign(TEXT("SBARCO"), 55, 41, 2, 4, 180.f, 40.f, Out);
	for (int32 L = 0; L < 2; ++L) { Sign(TEXT("CAPSULE: A TERRA"), 1, 40, L, 5, 0.f, 42.f, Out); }
	// gli scaloni: cosa trovi salendo e scendendo, sul fianco della balaustra
	Sign(TEXT("SU: ALLOGGI"), 9, 10, 0, 1, 90.f, 34.f, Out);
	Sign(TEXT("SCALE"), 30, 10, 3, 7, 90.f, 70.f, Out); Sign(TEXT("SCALE"), DLen - 31, DWid - 11, 3, 7, -90.f, 70.f, Out);
	Sign(TEXT("SCALE"), 30, 5, 3, 7, 0.f, 70.f, Out); Sign(TEXT("SCALE"), DLen - 31, DWid - 6, 3, 7, 180.f, 70.f, Out);
}

void AEyeSpacePirateShip::DeckLighting()
{
	for (int32 I = 0; I < DeckSigns.Num(); ++I) { DeckSigns[I]->SetVisibility(Cells.Contains(SignSupports[I])); }
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	const FVector Eye = Me ? Me->GetActorLocation() : GetCenter();
	const int32 MyLevel = LevelAt(Eye);
	const bool bInside = ContainsFeet(Eye);
	const FDeckStyle& St = StyleOf(Faction);
	const float Pulse = 0.5f + 0.5f * FMath::Sin(Time * 2.6f);
	const bool bAlert = bBreach || bSinking;
	// le plafoniere: accese solo quelle attorno a te (le altre restano blocchi luminosi). Rotto il blocco, buio
	for (FDeckLamp& L : DeckLamps)
	{
		const FVector At = ToWorld(L.At);
		const bool bWant = bInside && (!L.bOut || L.Level == MyLevel) && FMath::Abs(L.Level - MyLevel) <= 1 && FVector::DistSquared2D(At, Eye) < FMath::Square(L.Level == MyLevel ? 3000.f : 1500.f) && Cells.Contains(L.Support);
		if (bWant && !L.C)
		{
			L.C = NewObject<UPointLightComponent>(this);
			L.C->SetupAttachment(RootComponent);
			L.C->SetAbsolute(true, true, true);
			L.C->SetCastShadows(false);
			L.C->SetAttenuationRadius(L.bOut && L.Level == 2 ? 1050.f : 1500.f);   // la terrazza e' larga 6 m: la luce non deve passare i muri
			L.C->SetSourceRadius(30.f);
			L.C->RegisterComponent();
			L.C->SetWorldLocation(At);
		}
		if (!L.C) { continue; }
		L.C->SetVisibility(bWant);
		if (!bWant) { continue; }
		L.C->SetLightColor(bAlert ? FLinearColor(1.f, 0.05f, 0.02f) : St.Light);
		L.C->SetIntensity(bAlert ? 6000.f + 60000.f * Pulse : 34000.f);
	}
	if (Lantern && !bAlert)
	{
		Lantern->SetIntensity(90000.f + 50000.f * Pulse);
	}
}

// ---------------------------------------------------------------------------
// I danni
// ---------------------------------------------------------------------------
bool AEyeSpacePirateShip::IsArmour(const FIntVector& C) const
{
	// la corazza: il guscio dei due piani sotto il dorso, la chiglia, la terrazza. Se si bucassero si cadrebbe nel vuoto fra
	// l'interno e lo scafo, senza piu' uscita
	const FIntVector S = CellToShip(C);
	if (S.Z <= FEyeDeckPlan::Base - 1) { return true; }
	const bool bShell = S.X <= 0 || S.X >= Len - 1 || S.Y <= 0 || S.Y >= Wid - 1;
	return bShell && S.Z <= DeckZ - 1;
}

bool AEyeSpacePirateShip::RemoveDeckCell(const FIntVector& C, bool bRecord)
{
	const uint8* T = Cells.Find(C);
	if (!T || (*T & 0x7F) == GhostShip || (!bHung && IsArmour(C))) { return false; }
	Cells.Remove(C);
	TouchDeck(C);
	if (const int32* I = PropAt.Find(C))
	{
		const int32 Prop = *I;
		PropAt.Remove(C);
		if (DeckProps.IsValidIndex(Prop) && --DeckProps[Prop].Left <= 0) { BreakProp(Prop); }
	}
	if (bRecord)
	{
		if (const int32* N = CellIndex.Find(C)) { if (AEyeSkyWar* Fleet = AEyeSkyWar::Get(this)) { Fleet->RecordDeckHit(CapIndex, *N, !PanelOnline(), false, false); } }
	}
	return true;
}

void AEyeSpacePirateShip::ApplyDeckDamage()
{
	AEyeSkyWar* Fleet = AEyeSkyWar::Get(this);
	const FEyeCapital* State = Fleet ? Fleet->DeckState(CapIndex) : nullptr;
	if (!State) { return; }
	ReactorHP = State->CoreHP;
	if (ReactorHP <= 0.f && !bBreach) { bBreach = true; BreachLeft = BreachTime; AlarmT = 0.f; }
	if (AppliedRevision == State->DeckRevision) { return; }
	AppliedRevision = State->DeckRevision;
	for (int32 I = 0; I < State->DeckDamage.Num(); ++I)
	{
		const uint64 Word = State->DeckDamage[I];
		if (!Word) { continue; }
		for (int32 B = 0; B < 64; ++B)
		{
			if ((Word & (uint64(1) << B)) && IndexCell.IsValidIndex(I * 64 + B)) { RemoveDeckCell(IndexCell[I * 64 + B], false); }
		}
	}
}

// ---------------------------------------------------------------------------
// Le postazioni
// ---------------------------------------------------------------------------
void AEyeSpacePirateShip::UseService(AEyeSurvivor* P, int32 Station)
{
	if (!P || Station < 0 || Station > 3 || bSinking || ServiceAt(P->GetActorLocation()) != Station) { return; }
	if (Station >= 2) { LaunchPod(P); return; }
	if (bBreach) { return; }
	if (!StationOnline(Station)) { P->ShowMessage(TEXT("POSTAZIONE DISTRUTTA"), 2.f); return; }
	if (ServiceReady[Station] > Time)
	{
		P->ShowMessage(FString::Printf(TEXT("RICARICA TRA %d s"), FMath::CeilToInt(ServiceReady[Station] - Time)), 1.5f);
		return;
	}
	if (Station == 0)
	{
		if (P->GetHealth() >= 100.f) { P->ShowMessage(TEXT("SALUTE AL MASSIMO"), 1.5f); return; }
		P->Heal(35.f);
		P->ShowMessage(TEXT("INFERMERIA: CURA FATTA"), 2.f);
	}
	else
	{
		const FEyeGun& Weapon = P->GetGun();
		if (Weapon.bMelee || Weapon.Reserve >= Weapon.MaxReserve) { P->ShowMessage(TEXT("SCEGLI UN'ARMA DA RIFORNIRE"), 1.5f); return; }
		P->GiveAmmo(P->GetGunIndex(), Weapon.Mag);
		P->ShowMessage(TEXT("ARMERIA: MUNIZIONI PRESE"), 2.f);
	}
	ServiceReady[Station] = Time + 45.f;
}

// la capsula: la via d'uscita che c'e' sempre
void AEyeSpacePirateShip::LaunchPod(AEyeSurvivor* P)
{
	if (!P) { return; }
	const FVector From = P->GetActorLocation();
	if (!P->PodToGround()) { P->ShowMessage(TEXT("SOTTO C'E' SOLO MARE: LA CAPSULA NON PARTE. SALI SULLA PISTA"), 3.f, true); return; }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(From, FLinearColor(0.4f, 0.9f, 1.f), 30.f, 4000.f, 0.3f); FX->Smoke(From, 8, 260.f, FLinearColor(0.6f, 0.65f, 0.7f), 3.f, 80.f); }
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("ship_launch"), 0.9f, 1.3f); }
	P->ShowMessage(TEXT("CAPSULA SGANCIATA: SCENDI A TERRA. PREMI U PER RICHIAMARE LA NAVE"), 5.f, true);
}

// lo scafo precipita: i tasselli, gli arredi e i cartelli si attaccano a lui e cadono insieme
void AEyeSpacePirateShip::FollowWreck()
{
	const AEyeSkyWar* SW = AEyeSkyWar::Get(this);
	const FEyeCapital* C = SW ? SW->DeckState(CapIndex) : nullptr;
	if (!C || !C->Root || !C->bSinking || RootComponent->GetAttachParent() == C->Root) { return; }
	const FAttachmentTransformRules Keep = FAttachmentTransformRules::KeepWorldTransform;
	auto Hang = [&](USceneComponent* S)
	{
		if (!S) { return; }
		const FTransform W = S->GetComponentTransform();
		S->SetAbsolute(false, false, false);
		S->AttachToComponent(C->Root, Keep);
		S->SetWorldTransform(W);
	};
	for (const TPair<FIntVector, TObjectPtr<UEyeMesh>>& It : DeckChunks) { Hang(It.Value); }
	for (const FDeckProp& P : DeckProps) { Hang(P.C); }
	for (UTextRenderComponent* T : DeckSigns) { if (T) { T->SetVisibility(false); } }
	for (const FDeckLamp& L : DeckLamps) { if (L.C) { L.C->SetVisibility(false); } }
	CapCockpit.SetVisible(false);
	RootComponent->AttachToComponent(C->Root, Keep);
	HungAt = RootComponent->GetComponentTransform();
	bHung = true;
}

// ---------------------------------------------------------------------------
// (Claude di Manu) IL RELITTO E' SOLIDO: il ponte cade storto con lo scafo e prima ci si passava dentro. I blocchi restano quelli:
// un punto del mondo si riporta a quando la nave era dritta, si guarda li', e la spinta torna indietro.
// ---------------------------------------------------------------------------
FVector AEyeSpacePirateShip::ToUpright(const FVector& W) const { return bHung ? HungAt.TransformPositionNoScale(RootComponent->GetComponentTransform().InverseTransformPositionNoScale(W)) : W; }
FVector AEyeSpacePirateShip::FromUpright(const FVector& W) const { return bHung ? RootComponent->GetComponentTransform().TransformPositionNoScale(HungAt.InverseTransformPositionNoScale(W)) : W; }

AEyeSpacePirateShip* AEyeSpacePirateShip::WreckOf(const UObject* Ctx, int32 Cap)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W) { return nullptr; }
	for (TActorIterator<AEyeSpacePirateShip> It(W); It; ++It) { if (It->bHung && It->CapIndex == Cap && !It->IsActorBeingDestroyed()) { return *It; } }
	return nullptr;
}

bool AEyeSpacePirateShip::NearDeck(const FVector& Upright, float Radius) const
{
	const FVector S = ToShip(Upright);
	const float R = Radius / DVS + 1.f;
	return S.X > -FEyeDeckPlan::ApronX - R && S.X < Len + FEyeDeckPlan::ApronX + R && S.Y > -FEyeDeckPlan::ApronY - R && S.Y < Wid + FEyeDeckPlan::ApronY + R
		&& S.Z > -R && S.Z < Fl(FEyeDeckPlan::Roof) + 14.f + R;
}

bool AEyeSpacePirateShip::PushWreck(FVector& Center, float Radius) const
{
	if (!bHung) { return false; }
	FVector L = ToUpright(Center);
	if (!NearDeck(L, Radius)) { return false; }
	L -= Offset;
	bool bAny = false;
	auto Solid = [this](const FIntVector& C) { const uint8* T = Cells.Find(C); return T && (*T & 0x7F) != GhostShip; };
	const FIntVector A = AEyeVoxelWorld::ToVoxel(L - FVector(Radius)), B = AEyeVoxelWorld::ToVoxel(L + FVector(Radius));
	for (int32 z = A.Z; z <= B.Z; ++z) for (int32 y = A.Y; y <= B.Y; ++y) for (int32 x = A.X; x <= B.X; ++x)
	{
		if (!Solid(FIntVector(x, y, z))) { continue; }
		const FVector Lo = FVector(x, y, z) * DVS, Hi = Lo + FVector(DVS);
		const FVector Q(FMath::Clamp(L.X, Lo.X, Hi.X), FMath::Clamp(L.Y, Lo.Y, Hi.Y), FMath::Clamp(L.Z, Lo.Z, Hi.Z));
		const FVector D = L - Q;
		const double Dist = D.Size();
		if (Dist >= Radius) { continue; }
		if (Dist > KINDA_SMALL_NUMBER) { L = Q + D / Dist * Radius; }
		else
		{
			// il centro e' dentro il blocco: dalla faccia libera piu' vicina
			double Best = 1e9; FVector Go = FVector(0., 0., Hi.Z - L.Z + Radius);
			for (int32 a = 0; a < 3; ++a) for (int32 s = -1; s <= 1; s += 2)
			{
				FIntVector N(x, y, z); N[a] += s;
				const double Out = s > 0 ? Hi[a] - L[a] : L[a] - Lo[a];
				if (Out < Best && !Solid(N)) { Best = Out; Go = FVector::ZeroVector; Go[a] = s * (Out + Radius); }
			}
			L += Go;
		}
		bAny = true;
	}
	if (bAny) { Center = FromUpright(L + Offset); }
	return bAny;
}

bool AEyeSpacePirateShip::RayWreck(const FVector& Start, const FVector& Way, float& Best) const
{
	if (!bHung) { return false; }
	const FVector A = ToUpright(Start), D = ToUpright(Start + Way * 100.f) - A;   // D: un metro
	const FVector Mid = ToWorld(FVector(Len * 0.5f, Wid * 0.5f, DeckZ));
	const float Reach = (Len + 2 * FEyeDeckPlan::ApronX) * DVS;
	const float Along = FVector::DotProduct(Mid - A, D / 100.f);
	for (float T = FMath::Max(0.f, Along - Reach); T < FMath::Min(Best, Along + Reach); T += 20.f)
	{
		const uint8* C = Cells.Find(AEyeVoxelWorld::ToVoxel(A + D * (T / 100.f) - Offset));
		if (C && (*C & 0x7F) != GhostShip) { Best = T; return true; }
	}
	return false;
}

int32 AEyeSpacePirateShip::HitWreck(const FVector& At, float Radius)
{
	if (!bHung) { return 0; }
	const FVector P = ToUpright(At);
	if (!NearDeck(P, Radius)) { return 0; }
	const FIntVector Mid = AEyeVoxelWorld::ToVoxel(P - Offset);
	const int32 R = FMath::Clamp(FMath::CeilToInt(Radius / DVS), 0, 24);
	int32 Gone = 0;
	for (int32 z = -R; z <= R; ++z) for (int32 y = -R; y <= R; ++y) for (int32 x = -R; x <= R; ++x)
	{
		if (x * x + y * y + z * z <= R * R + 1) { Gone += RemoveDeckCell(Mid + FIntVector(x, y, z), false); }
	}
	if (Gone > 0) { if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Debris(At, FLinearColor(0.2f, 0.2f, 0.22f), FMath::Min(24, 3 + Gone), FVector(0.f, 0.f, 200.f), 600.f, 14.f); } }
	return Gone;
}

AEyeSpacePirateShip* AEyeSpacePirateShip::OfCapital(const UObject* Ctx, int32 Cap)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W || Cap < 0) { return nullptr; }
	for (TActorIterator<AEyeSpacePirateShip> It(W); It; ++It) { if (It->bCapital && !It->bSinking && It->CapIndex == Cap && !It->IsActorBeingDestroyed()) { return *It; } }
	return nullptr;
}

// ---------------------------------------------------------------------------
// Il giro di ogni fotogramma
// ---------------------------------------------------------------------------
void AEyeSpacePirateShip::UpdateCapital(float Dt, AEyeSurvivor* P)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (bSinking) { return; }   // cade con lo scafo: ci pensa FollowWreck
	// la cabina di guida sulla plancia (come quella della nave-casa): qui ci si siede e si guida
	{
		const AEyeSkyWar* CSW = AEyeSkyWar::Get(this);
		const bool bCmd = CSW && P && CSW->IsCommanding(P);
		if (!CapCockpit.IsBuilt() && RootComponent) { CapCockpit.Build(this, RootComponent, FEyeCockpit::HomeShip, Faction == 0 ? FLinearColor(1.f, 0.45f, 0.15f) : FLinearColor(0.45f, 0.8f, 1.f), Faction); }
		CapCockpit.Place(ToWorld(FVector(149.f, 20.f, DeckZ)), FRotator(0.f, DeckYaw(), 0.f).Quaternion());
		CapCockpit.SetVisible(HelmOnline());
		if (HelmOnline()) { CapCockpit.Tick(Dt, FVector2D::ZeroVector, bCmd ? 1.f : 0.f, bCmd); }
	}
	if (Lantern) { Lantern->SetWorldLocation(ToWorld(FVector(WellX, DMid - 4.5f, Fl(1) + 4.f))); }
	// l'incrociatore e' precipitato da solo (cannonate dell'altra flotta): l'interno se ne va con lui
	AEyeSkyWar* SW = AEyeSkyWar::Get(this);
	if (!bSinking && !bBreach && SW && SW->IsCapitalSinking(CapIndex)) { Sink(true); return; }
	if (SW && !bBreach && !bSinking) { ApplyDeckDamage(); }
	DeckLighting();
	if (!bBreach) { return; }
	BreachLeft -= Dt;
	AlarmT -= Dt;
	const bool bOn = P && ContainsFeet(P->GetActorLocation());
	if (Lantern) { Lantern->SetIntensity(FMath::Frac(Time * 1.5f) < 0.5f ? 400000.f : 40000.f); Lantern->SetLightColor(FLinearColor(1.f, 0.15f, 0.05f)); }
	if (AlarmT <= 0.f)
	{
		AlarmT = 1.f;
		if (bOn) { P->ShowMessage(FString::Printf(TEXT("IL REATTORE SALTA TRA %d s! CAPSULE A POPPA, O SALI E RIPARTI DALLA PISTA"), FMath::Max(0, FMath::CeilToInt(BreachLeft))), 1.1f, true); }
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), GetReactorPoint(), 1.f, 0.6f, 9000.f); }
		if (FX) { FX->Fireball(GetReactorPoint() + FMath::VRand() * 300.f, 160.f); }
		AEyeSurvivor::Shake(this, GetReactorPoint(), 0.35f, 6000.f);
	}
	if (BreachLeft <= 0.f)
	{
		if (SW) { SW->BlowCapital(CapIndex); }
		Sink(true);
	}
}

// ---------------------------------------------------------------------------
// LE NAVI SULLA PISTA
// ---------------------------------------------------------------------------

// per le navi (sfere grandi) il ponte e' fatto di scatole: la sovrastruttura, la terrazza, i due chioschi degli scaloni
bool AEyeSpacePirateShip::PushShip(FVector& Center, float Radius) const
{
	if (!bCapital || (bSinking && !bHung)) { return false; }
	const FVector S = ToShip(ToUpright(Center));   // (il relitto: storto, ma le scatole sono le stesse)
	const float R = Radius / DVS;
	constexpr int32 Ax = FEyeDeckPlan::ApronX, Ay = FEyeDeckPlan::ApronY;
	const float F = Fl(FEyeDeckPlan::Roof);
	if (S.X < -Ax - R || S.X > Len + Ax + R || S.Y < -Ay - R || S.Y > Wid + Ay + R || S.Z > F + 10.f + R || S.Z < DeckZ - 4.f - R) { return false; }
	const FBox Boxes[4] = {
		FBox(FVector(0.f, 0.f, DeckZ - 6.f), FVector(Len, Wid, F)),
		FBox(FVector(-Ax, -Ay, DeckZ - 6.f), FVector(Len + Ax, Wid + Ay, DeckZ)),
		FBox(FVector(8.f, 1.f, F), FVector(31.f, 11.f, F + 9.f)),
		FBox(FVector(Len - 31.f, Wid - 11.f, F), FVector(Len - 8.f, Wid - 1.f, F + 9.f)) };
	FVector L = S;
	bool bAny = false;
	for (const FBox& B : Boxes)
	{
		const FVector Q(FMath::Clamp(L.X, B.Min.X, B.Max.X), FMath::Clamp(L.Y, B.Min.Y, B.Max.Y), FMath::Clamp(L.Z, B.Min.Z, B.Max.Z));
		const FVector D = L - Q;
		const float Dist = D.Size();
		if (Dist >= R) { continue; }
		if (Dist < 0.001f) { L.Z = B.Max.Z + R; }   // il centro e' dentro: su, sopra il tetto
		else { L = Q + D / Dist * R; }
		bAny = true;
	}
	if (bAny) { Center = FromUpright(ToWorld(L)); }
	return bAny;
}

/** Una nave posata: i suoi blocchi (centri, nel mondo) diventano solidi anche per chi cammina qui. Steps: gradini che si vedono. */
void AEyeSpacePirateShip::StampShip(const AActor* Who, const TArray<FVector>& Centers, const TArray<FVector>* Steps)
{
	UnstampShip(Who);
	TArray<FIntVector>& L = Stamped.Add(Who);
	if (Steps)
	{
		for (const FVector& W : *Steps)
		{
			const FIntVector C = AEyeVoxelWorld::ToVoxel(W - Offset);
			if (Cells.Contains(C)) { continue; }
			Cells.Add(C, Hazard);
			L.Add(C);
			TouchDeck(C);
		}
	}
	for (const FVector& W : Centers)
	{
		const FIntVector C = AEyeVoxelWorld::ToVoxel(W - Offset);
		if (Cells.Contains(C)) { continue; }
		Cells.Add(C, GhostShip);
		L.Add(C);
	}
}

void AEyeSpacePirateShip::UnstampShip(const AActor* Who)
{
	if (const TArray<FIntVector>* L = Stamped.Find(Who))
	{
		for (const FIntVector& C : *L)
		{
			const uint8* T = Cells.Find(C);
			if (!T) { continue; }
			if (*T != GhostShip) { TouchDeck(C); }
			Cells.Remove(C);
		}
		Stamped.Remove(Who);
	}
}

int32 AEyeSpacePirateShip::FreePad(const FVector& Near, bool bHome, const AActor* Self) const
{
	int32 Best = -1;
	float BestD = 1e12f;
	for (int32 P = 0; P < FEyeDeckPlan::NumPads; ++P)
	{
		const FEyeDeckPlan::FPad Pd = FEyeDeckPlan::Pad(P);
		if (Pd.bHome && !bHome) { continue; }
		if (!Pd.bHome && bHome) { continue; }
		// occupata? (un blocco di nave posata vicino al centro)
		bool bBusy = false;
		for (const auto& It : Stamped)
		{
			if (It.Key == TObjectKey<const AActor>(Self)) { continue; }
			for (int32 k = 0; k < It.Value.Num() && !bBusy; k += 5) { const FIntVector S = CellToShip(It.Value[k]); bBusy = FMath::Abs(S.X - Pd.X) < (bHome ? 34 : 11) && FMath::Abs(S.Y - Pd.Y) < (bHome ? 16 : 11); }
		}
		if (bBusy) { continue; }
		const float D = FVector::DistSquared(PadPoint(P), Near);
		if (D < BestD) { BestD = D; Best = P; }
	}
	return Best;
}

FVector AEyeSpacePirateShip::PadPoint(int32 Pad) const
{
	const FEyeDeckPlan::FPad Pd = FEyeDeckPlan::Pad(Pad);
	return GetRoofPoint(Pd.X, Pd.Y);
}
