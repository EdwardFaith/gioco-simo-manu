// EYE IN THE SKY - LA NAVE DA VIVERE (stessa classe di EyeTerraBase.cpp).
//
// (Claude di Manu) LA NAVE COMPATTA, un piano solo. Le cose da usare a bordo (F), anche in volo:
//  - ARMERIA (a sinistra, dopo l'hangar): classe e armi;  MENSA (a destra): il fornello cuoce tutta la carne,
//    la DISPENSA vende cibo e acqua per i denti;
//  - ALLOGGI: la BRANDA (riposo);  GUARDAROBA (l'armadio con lo specchio): vestito, visore, segno;
//  - PLANCIA: la CARTA STELLARE (i pianeti vicini, quanto distano, chi li tiene, che bestie ci sono) e il TIMONE
//    (prendi il comando: in volo ti siedi alla guida, posata la fa decollare).
// La campana e il cannocchiale stavano sul casseretto, che non c'e' piu': restano nel codice ma non si trovano.
// I blocchi sono in EyeTerraBase.cpp (ShipStageBlocksRaw), i modelli in EyeShipLook.cpp.
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeWingShip.h"
#include "Space/EyeTerraSpace.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeSpiderBot.h"
#include "Net/EyeNetTypes.h"

using namespace EyeTerra;
using namespace EyeItems;

namespace
{
	enum ESpot : int32 { SChart = 0, SArmory, SBunk, SStove, SPantry, SBell, SSpyglass, SWheel, SWardrobe, SShuttle, NumSpots };
	struct FSpotDef { FVector U; };   // in voxel della nave (x poppa->prua, y, z)
	const FSpotDef Spots[NumSpots] = {
		{ FVector(50.5f, 14.f, 3.6f) },    // carta stellare, lo schermo in plancia
		{ FVector(39.5f, 3.5f, 3.5f) },    // armeria, il banco delle classi
		{ FVector(46.f, 15.5f, 3.f) },     // branda
		{ FVector(38.5f, 17.5f, 3.f) },    // fornello della mensa
		{ FVector(42.5f, 16.5f, 4.f) },    // dispensa (il frigo)
		{ FVector(-9999.f) },              // campana (non c'e' piu')
		{ FVector(-9999.f) },              // cannocchiale (non c'e' piu')
		{ FVector(56.5f, 10.f, 3.5f) },    // timone, il cruscotto davanti al posto di guida
		{ FVector(46.f, 2.f, 4.f) },       // guardaroba, lo specchio
		{ FVector(18.f, 4.5f, 3.5f) },     // la navetta nell'hangar (il muso di lato: davanti al fianco)
	};
	constexpr int32 PantryCost = 5;
}

int32 AEyeTerraBase::FindShipSpot(const FVector& Eye, const FVector& Dir, FString& OutPrompt) const
{
	if (Shipyard == INDEX_NONE || ShipStage < 4)
	{
		return INDEX_NONE;
	}
	int32 Best = INDEX_NONE;
	float BestD = 230.f;
	for (int32 i = 0; i < NumSpots; ++i)
	{
		const FVector At = FlyPoint(ShipLocal(Spots[i].U));
		const FVector To = At - Eye;
		const float D = To.Size();
		if (i == SShuttle && !IsShuttleHome()) { continue; }   // (Claude di Manu) la navetta e' fuori o rotta
		if (D < BestD && FVector::DotProduct(To.GetSafeNormal(), Dir) > 0.55f)
		{
			BestD = D;
			Best = i;
		}
	}
	switch (Best)
	{
	case SChart: OutPrompt = TEXT("[F] CARTA STELLARE: I PIANETI VICINI"); break;
	case SArmory: OutPrompt = TEXT("[F] ARMERIA: CLASSE E ARMI"); break;
	case SBunk: OutPrompt = TEXT("[F] BRANDA: RIPOSA (+50 VITA)"); break;
	case SStove: OutPrompt = TEXT("[F] FORNELLO: CUOCI TUTTA LA CARNE"); break;
	case SPantry: OutPrompt = FString::Printf(TEXT("[F] DISPENSA: 2 CIBO E 2 ACQUA PER %d DENTI"), PantryCost); break;
	case SBell: OutPrompt = TEXT("[F] SUONA LA CAMPANA (TUTTI A BORDO!)"); break;
	case SSpyglass: OutPrompt = TEXT("[F] CANNOCCHIALE (MUOVITI PER LASCIARLO)"); break;
	case SWheel: OutPrompt = bFlying ? TEXT("[F] TIMONE: PRENDI IL COMANDO") : TEXT("[F] TIMONE: SALPA (DECOLLA)"); break;
	case SWardrobe: OutPrompt = TEXT("[F] GUARDAROBA: VESTITO, VISORE, SEGNO"); break;
	case SShuttle: OutPrompt = TEXT("[F] NAVETTA: PARTI DAL PORTELLONE"); break;
	default: break;
	}
	return Best;
}

void AEyeTerraBase::UseShipSpot(int32 Spot, AEyeSurvivor* By)
{
	if (!By)
	{
		return;
	}
	UEyeSfx* S = UEyeSfx::Get(this);
	FInventory& Inv = By->GetInv();
	switch (Spot)
	{
	case SChart:
	{
		// i pianeti vicini: nome, distanza, chi li tiene, che vita c'e'
		const int32 Here = PlanetAtWorld(GetShipCenter().X);
		FString T = FString::Printf(TEXT("SEI SU %s.  "), *Planet(Here).Name);
		static const TCHAR* FaunaName[] = { TEXT("come Terra"), TEXT("sciami"), TEXT("bestie grosse"), TEXT("macchine"), TEXT("niente di vivo") };
		// SISTEMA: tutti i pianeti dell'Occhio, dal piu' vicino all'Occhio al piu' lontano
		const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this);
		TArray<int32> Order;
		for (int32 j = 0; j < SystemCount; ++j) { if (j != Here) { Order.Add(j); } }
		Order.Sort([](int32 L, int32 R) { return Planet(L).OrbitRadius < Planet(R).OrbitRadius; });
		for (int32 j : Order)
		{
			const FPlanetInfo& P = Planet(j);
			const FString Who = P.Owner < 3 ? FString::Printf(TEXT(", %s"), EyeFaction::Name(P.Owner)) : FString();
			const int32 Secs = Sp ? FMath::RoundToInt(Sp->VoyageSeconds(Here, j)) : 0;
			T += FString::Printf(TEXT("%s: %d s di viaggio (%s%s)   "), *P.Name, Secs, FaunaName[FMath::Clamp((int32)P.Fauna, 0, 4)], *Who);
		}
		By->ShowMessage(T, 9.f, false);
		if (S) { S->Play2D(TEXT("craft"), 0.5f, 1.3f); }
		break;
	}
	case SArmory:
		By->OpenMenu(EEyeMenu::Spider);
		By->MenuTab = EyeTab::Class;
		if (S) { S->Play2D(TEXT("weapon_switch"), 0.7f, 0.9f); }
		break;
	case SShuttle:
		if (By->CheckPilotVisor()) { AEyeWingShip::LaunchFromHangar(By); }
		break;
	case SWardrobe:
		By->OpenMenu(EEyeMenu::Spider);
		By->MenuTab = EyeTab::Wardrobe;
		if (S) { S->Play2D(TEXT("crate_open"), 0.5f, 1.3f); }
		break;
	case SBunk:
		By->Heal(50.f);
		By->ShowMessage(TEXT("UN'ORA DI SONNO IN BRANDA. LA NAVE TI CULLA."), 2.5f);
		if (S) { S->Play2D(TEXT("heal"), 0.6f, 0.7f); }
		break;
	case SStove:
	{
		const int32 N = Inv.Get(Meat);
		if (N <= 0) { By->ShowMessage(TEXT("NIENTE CARNE: CACCIA LE BESTIE DEI PIANETI (E LE TRAPPOLE NON SERVONO)"), 2.5f); break; }
		Inv.Take(Meat, N);
		By->GiveItem(Food, N * 2);
		By->ShowMessage(FString::Printf(TEXT("%d CARNE IN PADELLA: %d CIBO"), N, N * 2), 2.5f);
		if (S) { S->Play2D(TEXT("eat"), 0.6f, 0.7f); S->Play2D(TEXT("craft"), 0.4f, 0.6f); }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(FlyPoint(ShipLocal(Spots[SStove].U)) + FVector(0, 0, 40), 3, 40.f, FLinearColor(0.5f, 0.5f, 0.5f), 1.5f, 30.f); }
		break;
	}
	case SPantry:
		if (!Inv.Take(Teeth, PantryCost)) { By->ShowMessage(FString::Printf(TEXT("SERVONO %d DENTI (LI LASCIANO I NEMICI E LE CASSE)"), PantryCost), 2.f); break; }
		By->GiveItem(Food, 2);
		By->GiveItem(Water, 2);
		By->ShowMessage(TEXT("DALLA DISPENSA: 2 CIBO, 2 ACQUA"), 2.f);
		if (S) { S->Play2D(TEXT("coins"), 0.7f, 1.f); S->Play2D(TEXT("crate_open"), 0.5f, 1.2f); }
		break;
	case SBell:
		if (S) { S->Play(TEXT("bell"), FlyPoint(ShipLocal(Spots[SBell].U)), 1.f, 1.f, 20000.f); }
		AEyeSurvivor::Shake(this, FlyPoint(ShipLocal(Spots[SBell].U)), 0.25f, 1500.f);
		By->ShowMessage(TEXT("DIN DON! TUTTI A BORDO!"), 2.f, true);
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(TEXT("Agli ordini, capitano.")); }
		break;
	case SSpyglass:
		By->ToggleSpyglass();
		if (S) { S->Play2D(TEXT("slide"), 0.5f, 1.3f); }
		break;
	case SWheel:
		if (bFlying)
		{
			if (bSeated) { By->ShowMessage(TEXT("C'E' GIA' QUALCUNO ALLA GUIDA"), 2.f); break; }
			WheelRequest = By;   // la prossima volta che la nave si muove, ti siedi in plancia
		}
		else if (ShipStage >= ShipFlyStage && !bShipWork && !bLaunching && By->CheckPilotVisor())
		{
			Launch(By);
		}
		else
		{
			By->ShowMessage(TEXT("LA NAVE NON E' PRONTA PER SALPARE"), 2.f);
		}
		if (S) { S->Play2D(TEXT("ship_horn"), 0.6f, 1.f); }
		break;
	default:
		break;
	}
}
