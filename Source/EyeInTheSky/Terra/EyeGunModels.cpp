// EYE IN THE SKY - UN MODELLO UNICO PER OGNI ARMA DELL'ARSENALE (Claude di Simo).
//
// Ogni posto (1-8) ha il suo modello base (rivoltella, pompa, mitra, piccone, precisione, raggi, lanciarazzi,
// doppietta), con le mani attaccate. Quando si equipaggia un'arma dell'arsenale il modello base si nasconde e al
// suo posto si costruisce quello dell'arma, da una RICETTA: materiale, canne (quante e di che tipo), caricatore,
// calcio, mira e pezzi speciali (bobine del Fulminatore, serbatoio d'acido, cristallo del prisma, campana del
// trombone, sei canne della gatling...). Le mani e la linea di mira restano dove sono: la presa e' la stessa.
// I pezzi nuovi non si ricolorano con la fazione: ogni arma ha i suoi colori.
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeArsenal.h"
#include "Terra/EyeClimate.h"
#include "Terra/EyeTerraGen.h"
#include "Components/StaticMeshComponent.h"

namespace
{
	// --- I materiali ---
	enum EMat : uint8 { Blued, Poly, Wood, Chrome, Ivory, Gold, Chitin, TechDark, Olive, Bone, White, Tan, Gunmetal, Copper, Flesh, Lacquer, NumMats };
	struct FMatDef { FLinearColor C; float Rough; float Metal; };
	const FMatDef& Mat(uint8 M)
	{
		static const FMatDef Mats[NumMats] = {
			{ FLinearColor(0.055f, 0.058f, 0.066f), 0.3f, 1.f },    // acciaio brunito
			{ FLinearColor(0.028f, 0.03f, 0.031f), 0.8f, 0.f },     // polimero nero
			{ FLinearColor(0.2f, 0.085f, 0.035f), 0.45f, 0.f },     // legno
			{ FLinearColor(0.5f, 0.52f, 0.56f), 0.12f, 1.f },       // cromo
			{ FLinearColor(0.6f, 0.55f, 0.42f), 0.5f, 0.f },        // avorio
			{ FLinearColor(0.6f, 0.4f, 0.1f), 0.25f, 1.f },         // oro
			{ FLinearColor(0.035f, 0.075f, 0.022f), 0.22f, 0.15f }, // chitina
			{ FLinearColor(0.02f, 0.02f, 0.026f), 0.35f, 0.4f },    // tecnologia nera
			{ FLinearColor(0.11f, 0.12f, 0.06f), 0.75f, 0.f },      // verde militare
			{ FLinearColor(0.48f, 0.43f, 0.33f), 0.75f, 0.f },      // osso
			{ FLinearColor(0.68f, 0.7f, 0.72f), 0.3f, 0.1f },       // bianco
			{ FLinearColor(0.33f, 0.26f, 0.16f), 0.75f, 0.f },      // sabbia
			{ FLinearColor(0.13f, 0.13f, 0.14f), 0.35f, 1.f },      // canna di fucile
			{ FLinearColor(0.55f, 0.25f, 0.12f), 0.3f, 1.f },       // rame
			{ FLinearColor(0.22f, 0.07f, 0.06f), 0.35f, 0.f },      // carne
			{ FLinearColor(0.35f, 0.03f, 0.02f), 0.3f, 0.2f },      // lacca rossa
		};
		return Mats[FMath::Min<uint8>(M, NumMats - 1)];
	}
	bool IsOrganic(uint8 M) { return M == Chitin || M == Flesh || M == Bone; }

	// --- Le canne ---
	enum EBarrel : uint8 { BPlain, BVent, BFins, BCoils, BRibs, BSuppr, BRotary, BBell, BProngs, BTube, BHeavy, BStinger, BRail };
	// --- Il caricatore ---
	enum EMag : uint8 { MNone, MStraight, MLong, MCurved, MDrum, MBelt, MTube, MBattery, MTank, MEggs, MCrystal, MCylinder, MGrenDrum };
	// --- Il calcio ---
	enum EStock : uint8 { SNone, SSkel, SFull, SWood, SBone, SThumb };
	// --- La mira ---
	enum EOptic : uint8 { OIrons, ODot, OScope, OEye, OHalo };
	// --- I pezzi speciali ---
	enum : uint32
	{
		XSpikes = 1u << 0, XBayonet = 1u << 1, XAntenna = 1u << 2, XHaloRing = 1u << 3, XEyeSide = 1u << 4, XLimbs = 1u << 5,
		XTesla = 1u << 6, XCross = 1u << 7, XMandibles = 1u << 8, XBipod = 1u << 9, XGoldBands = 1u << 10, XHoses = 1u << 11,
		XVents = 1u << 12, XFlames = 1u << 13, XForegrip = 1u << 14, XOrb = 1u << 15, XSacs = 1u << 16, XStripes = 1u << 17,
		XBasePlate = 1u << 18, XCompensator = 1u << 19, XOverUnder = 1u << 20, XSunRays = 1u << 21, XGlowStrip = 1u << 22,
		XSlide = 1u << 23, XHammer = 1u << 24, XFangs = 1u << 25,
	};

	struct FKitDef
	{
		const TCHAR* Name;   // un pezzo del nome dell'arma
		uint8 M1, M2;        // materiale principale e secondario
		float Len;           // lunghezza della canna (1 = come il modello base)
		float Bulk;          // grossezza del corpo
		uint8 Barrels, Style, MagT, StockT, Optic;
		uint32 Fx;
	};

	// LE RICETTE: una per arma (il primo nome che corrisponde vince)
	const FKitDef Kits[] = {
		// --- PISTOLE ---
		{ TEXT("PISTOLA SILENZIATA"), Poly, Blued, 1.f, 0.9f, 1, BSuppr, MStraight, SNone, OIrons, XSlide },
		{ TEXT("MAGNUM DEL GIUDIZIO"), Chrome, Wood, 1.45f, 1.15f, 1, BVent, MCylinder, SNone, OIrons, XHammer },
		{ TEXT("PISTOLA MITRAGLIATRICE"), Poly, Gunmetal, 0.7f, 1.f, 1, BPlain, MLong, SNone, ODot, XSlide | XCompensator | XForegrip },
		{ TEXT("LANCIARAZZI TASCABILE"), Olive, Blued, 0.9f, 1.25f, 2, BTube, MNone, SNone, OIrons, XStripes | XOverUnder },
		{ TEXT("PISTOLA DEL MEDICO"), White, Gunmetal, 0.85f, 1.f, 1, BPlain, MBattery, SNone, ODot, XCross | XGlowStrip },
		{ TEXT("PISTOLA A RAGGI ROSSI"), TechDark, Lacquer, 0.95f, 1.f, 1, BProngs, MBattery, SNone, OEye, XVents | XGlowStrip },
		{ TEXT("SOLE TASCABILE"), Ivory, Gold, 0.9f, 1.05f, 1, BPlain, MNone, SNone, OHalo, XOrb | XSunRays | XGoldBands },
		{ TEXT("SPUTA-ACIDO"), Chitin, Flesh, 0.8f, 1.1f, 3, BRibs, MTank, SNone, OIrons, XSacs | XHoses | XFangs },
		// --- POMPE ---
		{ TEXT("POMPA DA ASSALTO"), Poly, Blued, 0.75f, 1.1f, 1, BVent, MDrum, SFull, ODot, XForegrip },
		{ TEXT("CANNONE A PALLETTONI"), Blued, Wood, 0.72f, 1.2f, 1, BHeavy, MTube, SWood, OIrons, XGoldBands },
		{ TEXT("POMPA A FRECCETTE"), White, Gunmetal, 1.15f, 0.9f, 1, BPlain, MTube, SSkel, ODot, XCompensator },
		{ TEXT("POMPA DEL MAX"), Olive, Gunmetal, 0.6f, 1.35f, 2, BHeavy, MDrum, SNone, OIrons, XStripes | XHoses },
		{ TEXT("BORDATA DELL'OCCHIO"), TechDark, Lacquer, 0.6f, 1.1f, 6, BProngs, MBattery, SFull, OEye, XEyeSide | XVents },
		{ TEXT("TROMBONE DEI FEDELI"), Gold, Wood, 0.85f, 1.f, 1, BBell, MNone, SWood, OIrons, XGoldBands | XCross },
		{ TEXT("BOCCA DI SCIAME"), Chitin, Bone, 0.62f, 1.2f, 1, BRibs, MEggs, SBone, OIrons, XMandibles | XSacs },
		// --- FUCILI ---
		{ TEXT("CARABINA LEGGERA"), Tan, Poly, 0.8f, 0.9f, 1, BPlain, MCurved, SSkel, ODot, XCompensator },
		{ TEXT("FUCILE D'ASSALTO"), Blued, Poly, 1.f, 1.f, 1, BVent, MCurved, SFull, OIrons, XForegrip },
		{ TEXT("MITRAGLIATRICE PESANTE"), Gunmetal, Olive, 1.1f, 1.3f, 1, BFins, MBelt, SFull, OIrons, XBipod | XHoses },
		{ TEXT("FUCILE A RAFFICA"), Wood, Blued, 1.12f, 0.95f, 1, BPlain, MStraight, SWood, ODot, XBayonet },
		{ TEXT("GATLING DEL MAX"), Olive, Gunmetal, 0.95f, 1.4f, 6, BRotary, MBelt, SNone, OIrons, XStripes },
		{ TEXT("MITRAGLIETTA"), Poly, Gunmetal, 0.55f, 0.85f, 1, BSuppr, MLong, SSkel, OIrons, XForegrip },
		{ TEXT("FUCILE OCCHIO ROSSO"), TechDark, Lacquer, 1.f, 1.f, 1, BCoils, MBattery, SFull, OEye, XVents | XGlowStrip },
		{ TEXT("ARCHIBUGIO SANTO"), Ivory, Gold, 1.25f, 1.f, 1, BBell, MNone, SWood, OHalo, XOrb | XGoldBands | XCross },
		{ TEXT("LANCIA-SPINE"), Chitin, Bone, 1.05f, 1.f, 1, BStinger, MEggs, SBone, OIrons, XSpikes | XSacs },
		// --- PRECISIONE ---
		{ TEXT("PRECISIONE A RAGGI"), White, TechDark, 1.f, 0.95f, 1, BRail, MBattery, SSkel, OScope, XGlowStrip | XVents },
		{ TEXT("CECCHINO SEMIAUTOMATICO"), Poly, Gunmetal, 0.9f, 1.f, 1, BPlain, MStraight, SThumb, OScope, XCompensator | XBipod },
		{ TEXT("FUCILE ANTIMATERIA"), Olive, Gunmetal, 1.1f, 1.45f, 1, BHeavy, MStraight, SFull, OScope, XBipod | XStripes },
		{ TEXT("BALESTRA SILENZIOSA"), Wood, Blued, 0.55f, 0.9f, 1, BPlain, MNone, SWood, OScope, XLimbs },
		{ TEXT("OCCHIO DEL GIUDIZIO"), TechDark, Lacquer, 1.f, 1.05f, 1, BProngs, MBattery, SFull, OScope, XEyeSide | XGlowStrip },
		{ TEXT("DARDO DEL SOLE"), Ivory, Gold, 1.05f, 1.f, 1, BCoils, MNone, SWood, OScope, XOrb | XSunRays | XGoldBands },
		{ TEXT("SPINA DEL NIDO"), Chitin, Flesh, 1.f, 1.1f, 1, BStinger, MEggs, SBone, OScope, XSacs | XSpikes },
		// --- ENERGIA ---
		{ TEXT("FUCILE A PLASMA"), White, TechDark, 0.95f, 1.1f, 1, BFins, MTank, SFull, ODot, XVents | XHoses },
		{ TEXT("RAGGIO CONTINUO"), White, Gunmetal, 1.f, 0.95f, 1, BCoils, MBattery, SSkel, ODot, XGlowStrip },
		{ TEXT("FULMINATORE"), Gunmetal, Copper, 0.9f, 1.1f, 3, BProngs, MBattery, SSkel, OIrons, XTesla | XAntenna | XHoses },
		{ TEXT("CANNONE A IONI DEL MAX"), Gunmetal, White, 0.9f, 1.4f, 1, BTube, MBattery, SNone, OIrons, XHaloRing | XVents | XStripes },
		{ TEXT("PRISMA DELL'OCCHIO"), TechDark, Lacquer, 0.9f, 1.f, 1, BProngs, MCrystal, SFull, OEye, XGlowStrip },
		{ TEXT("AUREOLA"), Ivory, Gold, 0.9f, 1.f, 1, BPlain, MNone, SWood, OHalo, XHaloRing | XGoldBands | XCross },
		{ TEXT("NUBE DI SPORE"), Chitin, Flesh, 0.7f, 1.2f, 1, BBell, MEggs, SBone, OIrons, XSacs | XHoses },
		// --- ESPLOSIVI ---
		{ TEXT("LANCIAGRANATE"), Olive, Blued, 0.7f, 1.f, 1, BTube, MGrenDrum, SSkel, ODot, XForegrip },
		{ TEXT("LANCIARAZZI QUADRUPLO"), Olive, Gunmetal, 1.f, 1.f, 4, BTube, MNone, SNone, ODot, XStripes },
		{ TEXT("MORTAIO PORTATILE"), Blued, Olive, 1.05f, 1.2f, 1, BTube, MNone, SNone, OIrons, XBipod | XForegrip | XStripes },
		{ TEXT("BOMBARDA DEL MAX"), Gunmetal, Olive, 0.9f, 1.3f, 2, BTube, MNone, SNone, OIrons, XStripes | XHoses },
		{ TEXT("LACRIMA DELL'OCCHIO"), TechDark, Lacquer, 0.9f, 1.f, 1, BTube, MNone, SNone, OEye, XOrb | XGlowStrip },
		{ TEXT("TROMBA DEL GIUDIZIO"), Gold, Ivory, 1.f, 1.f, 1, BBell, MNone, SNone, OHalo, XGoldBands | XSunRays },
		{ TEXT("UOVO DI NIDO"), Chitin, Flesh, 0.9f, 1.1f, 1, BTube, MEggs, SNone, OIrons, XSacs | XMandibles },
		// --- DOPPIETTE ---
		{ TEXT("LUPARA"), Wood, Blued, 0.55f, 1.f, 2, BPlain, MNone, SNone, OIrons, XHammer },
		{ TEXT("DOPPIETTA A DRAGO"), Blued, Lacquer, 0.95f, 1.f, 2, BPlain, MNone, SWood, OIrons, XFlames | XFangs },
		{ TEXT("QUADRICANNA"), Blued, Wood, 0.9f, 1.1f, 4, BPlain, MNone, SWood, OIrons, XGoldBands },
		{ TEXT("DOPPIETTA AL PLASMA"), White, TechDark, 0.85f, 1.f, 2, BCoils, MBattery, SSkel, ODot, XVents },
		{ TEXT("CANNE MOZZE DEL NIDO"), Chitin, Bone, 0.6f, 1.05f, 2, BRibs, MNone, SBone, OIrons, XSpikes | XMandibles },
		{ TEXT("DOPPIA CROCE"), Ivory, Gold, 1.f, 1.f, 2, BPlain, MNone, SWood, OIrons, XOverUnder | XCross | XGoldBands },
		{ TEXT("DOPPIO SGUARDO"), TechDark, Lacquer, 0.85f, 1.f, 2, BProngs, MBattery, SFull, OEye, XEyeSide },
	};

	// --- MISCHIA ---
	enum EMelee : uint8 { MeSaber, MeSaberDouble, MeWhip, MeKnife, MeMachete, MeHammer, MeFist, MeSaberEye, MeMace, MeClaws };
	struct FMeleeDef { const TCHAR* Name; uint8 Kind; uint8 M1, M2; };
	const FMeleeDef Melees[] = {
		{ TEXT("SPADA LASER DOPPIA"), MeSaberDouble, Chrome, TechDark },
		{ TEXT("SPADA LASER"), MeSaber, Chrome, Poly },
		{ TEXT("FRUSTA AL PLASMA"), MeWhip, Gunmetal, Poly },
		{ TEXT("COLTELLO DA INFILTRATO"), MeKnife, Poly, Gunmetal },
		{ TEXT("MACHETE"), MeMachete, Wood, Chrome },
		{ TEXT("MARTELLO DA GUERRA"), MeHammer, Wood, Gunmetal },
		{ TEXT("PUGNO DEL MAX"), MeFist, Olive, Gunmetal },
		{ TEXT("LAMA DELL'OCCHIO"), MeSaberEye, TechDark, Lacquer },
		{ TEXT("MAZZA SOLARE"), MeMace, Gold, Ivory },
		{ TEXT("ARTIGLI FNORD"), MeClaws, Chitin, Flesh },
	};

	const FKitDef* FindKit(const TCHAR* Name)
	{
		const FString N(Name);
		for (const FKitDef& K : Kits) { if (N.Contains(K.Name)) { return &K; } }
		return nullptr;
	}
	const FMeleeDef* FindMelee(const TCHAR* Name)
	{
		const FString N(Name);
		for (const FMeleeDef& K : Melees) { if (N.Contains(K.Name)) { return &K; } }
		return nullptr;
	}
	// la spada di luce (Blade del modello base) resta accesa solo per le spade
	bool KeepsBlade(const FMeleeDef* D) { return D && (D->Kind == MeSaber || D->Kind == MeSaberDouble || D->Kind == MeSaberEye); }

	// le mani stanno qui sul modello base (spazio del modello)
	const float ForeRadius[8] = { 2.f, 2.4f, 2.3f, 1.7f, 2.6f, 2.4f, 2.6f, 2.4f };
	const float BarrelDia[8] = { 2.2f, 2.7f, 2.0f, 0.f, 2.2f, 2.4f, 7.5f, 2.6f };
}

void AEyeSurvivor::ShowBaseGun(int32 Slot, bool bShow)
{
	const int32 Holder = GunOfBody(Slot);   // Slot e' il posto del modello
	if (Holder < 0 || !Guns[Holder].Model) { return; }
	if (KitHidden.Num() < NumGuns) { KitHidden.SetNum(NumGuns); }
	FEyeGun& G = Guns[Holder];
	if (bShow)
	{
		for (const TWeakObjectPtr<UPrimitiveComponent>& P : KitHidden[Slot]) { if (P.IsValid()) { P->SetHiddenInGame(false); } }
		KitHidden[Slot].Reset();
		// come li vuole ApplyGunLook: la striscia accesa, la lama di luce o la testa del piccone
		if (GunAccents.IsValidIndex(Slot) && GunAccents[Slot]) { GunAccents[Slot]->SetHiddenInGame(!G.bGlow); }
		if (Slot == EyeArsenal::SMelee)
		{
			if (Blade) { Blade->SetHiddenInGame(!G.bGlow); }
			for (UStaticMeshComponent* H : PickHead) { if (H) { H->SetHiddenInGame(G.bGlow); } }
		}
		return;
	}
	// le mani e il modello nuovo non si toccano
	TSet<USceneComponent*> Keep;
	for (const TPair<TWeakObjectPtr<USceneComponent>, uint8>& H : HandBones)
	{
		if (!H.Key.IsValid()) { continue; }
		Keep.Add(H.Key.Get());
		TArray<USceneComponent*> HK;
		H.Key->GetChildrenComponents(true, HK);
		Keep.Append(HK);
	}
	if (GunKits.IsValidIndex(Slot) && GunKits[Slot])
	{
		Keep.Add(GunKits[Slot]);
		TArray<USceneComponent*> KK;
		GunKits[Slot]->GetChildrenComponents(true, KK);
		Keep.Append(KK);
	}
	const bool bKeepBlade = Slot == EyeArsenal::SMelee && G.Looks() >= 0 && KeepsBlade(FindMelee(EyeArsenal::Get(G.Looks()).Name));
	TArray<USceneComponent*> Kids;
	G.Model->GetChildrenComponents(true, Kids);
	for (USceneComponent* K : Kids)
	{
		UPrimitiveComponent* P = Cast<UPrimitiveComponent>(K);
		if (!P || Keep.Contains(K)) { continue; }
		if (P == Blade && bKeepBlade) { continue; }
		if (!P->bHiddenInGame)
		{
			P->SetHiddenInGame(true);
			KitHidden[Slot].AddUnique(P);
		}
	}
}

void AEyeSurvivor::UpdateGunKits(float Dt)
{
	// i pezzi di fazione rifatti, la camera della plancia che riaccende tutto: ogni mezzo secondo si rinasconde il modello base
	// i pezzi che si muovono, sull'arma in mano
	if (Current >= 0 && Current < NumGuns && KitSpin.IsValidIndex(Guns[Current].Body))
	{
		const FEyeGun& G = Guns[Current];
		const int32 B = G.Body;
		if (USceneComponent* Sp = KitSpin[B].Get())
		{
			if (B == EyeArsenal::SRifle)
			{
				// le canne della Gatling: prendono velocita' mentre spari, poi rallentano
				const float Want = Kick > 0.02f ? 1500.f : 0.f;
				KitSpinSpeed = FMath::FInterpTo(KitSpinSpeed, Want, Dt, Want > 0.f ? 6.f : 1.5f);
				KitSpinAngle = FMath::Fmod(KitSpinAngle + KitSpinSpeed * Dt, 360.f);
				Sp->SetRelativeRotation(FRotator(0.f, 0.f, KitSpinAngle));
			}
			else
			{
				// il tamburo (della rivoltella o delle granate) scatta di un sesto a ogni colpo
				Sp->SetRelativeRotation(FRotator(0.f, 0.f, (G.Mag - G.Ammo) * 60.f + Kick * 30.f));
			}
		}
		if (USceneComponent* Sl = KitSlide[B].Get())
		{
			float P = 0.f;
			if (PumpTimer > 0.f && PumpTimer < 0.5f) { P = FMath::Sin((0.5f - PumpTimer) / 0.5f * PI); }
			Sl->SetRelativeLocation(KitSlideAt[B] - FVector(P * 9.f, 0.f, 0.f));
		}
	}
	KitCheck -= Dt;
	if (KitCheck > 0.f) { return; }
	KitCheck = 0.5f;
	if (Current>=0 && Current<NumGuns && Guns[Current].Model)
	{
		const float Wet=EyeClimate::Wetness(this,EyeTerra::PlanetAtWorld(GetActorLocation().X));
		TArray<USceneComponent*> Pieces;
		Guns[Current].Model->GetChildrenComponents(true,Pieces);
		for (auto* Piece : Pieces)
		{
			auto* Mesh=Cast<UStaticMeshComponent>(Piece);
			if (!Mesh) { continue; }
			const auto& Params=Mesh->GetCustomPrimitiveData().Data;
			if (Params.Num()!=6 && Params.Num()!=8) { continue; }
			const float Dry=Params.Num()==6 ? Params[4] : Params[7]-1.f;
			if (Dry<0.f || Dry>1.f) { continue; }
			if (Params.Num()==6) { Mesh->SetCustomPrimitiveDataFloat(7,Dry+1.f); }
			Mesh->SetCustomPrimitiveDataFloat(4,FMath::Lerp(Dry,FMath::Min(0.14f,Dry),Wet));
		}
	}
	for (int32 s = 0; s < GunKits.Num(); ++s)
	{
		if (GunKits[s]) { ShowBaseGun(s, false); }
	}
}

int32 AEyeSurvivor::GunOfBody(int32 Body) const
{
	for (int32 i = 0; i < NumGuns; ++i) { if (Guns[i].Body == Body) { return i; } }
	return -1;
}

void AEyeSurvivor::RebuildGunKit(int32 Index)
{
	if (Index < 0 || Index >= NumGuns) { return; }
	FEyeGun& G = Guns[Index];
	const int32 Slot = G.Body;   // da qui in poi conta il posto del modello
	if (!G.Model || !G.Muzzle) { return; }
	if (GunKits.Num() < NumGuns) { GunKits.SetNum(NumGuns); }
	if (BaseMuzzle.Num() != NumGuns)
	{
		BaseMuzzle.SetNum(NumGuns);
		for (int32 i = 0; i < NumGuns; ++i) { BaseMuzzle[Guns[i].Body] = Guns[i].Muzzle ? Guns[i].Muzzle->GetRelativeLocation() : FVector::ZeroVector; }
	}
	// via il modello di prima
	if (GunKits[Slot])
	{
		TArray<USceneComponent*> Old;
		GunKits[Slot]->GetChildrenComponents(true, Old);
		for (USceneComponent* O : Old) { if (O) { O->DestroyComponent(); } }
		GunKits[Slot]->DestroyComponent();
		GunKits[Slot] = nullptr;
	}
	if (KitSpin.Num() < NumGuns) { KitSpin.SetNum(NumGuns); KitSlide.SetNum(NumGuns); KitSlideAt.SetNum(NumGuns); }
	if (KitMag.Num() < NumGuns) { KitMag.SetNum(NumGuns); KitMagAt.SetNum(NumGuns); }
	KitMag[Slot] = nullptr;
	KitSpin[Slot] = nullptr;
	KitSlide[Slot] = nullptr;
	G.Muzzle->SetRelativeLocation(BaseMuzzle[Slot]);
	ShowBaseGun(Slot, true);
	if (G.Looks() < 0 || G.Looks() >= EyeArsenal::Num()) { return; }
	const EyeArsenal::FWeapon& W = EyeArsenal::Get(G.Looks());
	const FKitDef* D = Slot == EyeArsenal::SMelee ? nullptr : FindKit(W.Name);
	const FMeleeDef* MD = Slot == EyeArsenal::SMelee ? FindMelee(W.Name) : nullptr;
	if (!D && !MD) { return; }

	const uint8 OldTag = BuildTag;
	BuildTag = 0;   // niente ricolore di fazione: l'arma tiene i suoi colori
	USceneComponent* Kit = Part(MD && G.Moving ? G.Moving : G.Model, FVector::ZeroVector);
	GunKits[Slot] = Kit;
	const FLinearColor Tint = W.Color;
	const FLinearColor Bore(0.004f, 0.004f, 0.004f);
	USceneComponent* Par = Kit;   // dove si attaccano i pezzi: il modello, o un gruppo che si muove (tamburo, pompa, canne)
	FVector ParAt = FVector::ZeroVector;
	auto MkBox = [this, &Par, &ParAt](const FVector& L, const FVector& S, uint8 M, float Em = 0.f, const FRotator& R = FRotator::ZeroRotator, const TCHAR* Sh = TEXT("Cube"))
	{
		const FMatDef& Md = Mat(M);
		return Box(Par, L - ParAt, S, Md.C, Md.Rough, Md.Metal, Em, R, Sh);
	};
	auto MkCol = [this, &Par, &ParAt](const FVector& L, const FVector& S, const FLinearColor& Col, float Em, float Rough = 0.4f, float Metal = 0.f, const FRotator& R = FRotator::ZeroRotator, const TCHAR* Sh = TEXT("Cube"))
	{
		if (FCString::Strcmp(Sh, TEXT("Cylinder")) == 0)
		{
			// un disco o un anello steso lungo X (S.X = spessore), come fa Cyl
			const FRotator Rc = (R.Quaternion() * FRotator(90.f, 0.f, 0.f).Quaternion()).Rotator();
			return Box(Par, L - ParAt, FVector(S.Z, S.Y, S.X), Col, Rough, Metal, Em, Rc, Sh);
		}
		return Box(Par, L - ParAt, S, Col, Rough, Metal, Em, R, Sh);
	};
	auto MkCyl = [this, &Par, &ParAt](const FVector& L, float Len, float Dia, uint8 M, float Em = 0.f, const FRotator& R = FRotator::ZeroRotator)
	{
		const FMatDef& Md = Mat(M);
		return Cyl(Par, L - ParAt, Len, Dia, Md.C, Md.Rough, Md.Metal, Em, R);
	};
	auto MkGlowCyl = [this, &Par, &ParAt](const FVector& L, float Len, float Dia, const FLinearColor& Col, float Em, const FRotator& R = FRotator::ZeroRotator)
	{
		return Cyl(Par, L - ParAt, Len, Dia, Col, 0.3f, 0.f, Em, R);
	};

	if (MD)
	{
		// ===================== MISCHIA: tutto in piedi lungo Z (le mani a Z -4 e 12), la testa verso Z 30 =====================
		const float X0 = 6.f;
		switch (MD->Kind)
		{
		case MeSaber: case MeSaberEye: case MeSaberDouble:
		{
			const bool bDouble = MD->Kind == MeSaberDouble;
			const float Bot = bDouble ? -16.f : -11.f, Top = 24.f;
			MkCyl(FVector(X0, 0, (Bot + Top) * 0.5f), Top - Bot, 3.4f, MD->M1, 0.f, FRotator(-90, 0, 0));                  // l'elsa
			for (int32 i = 0; i < 7; ++i) { MkCyl(FVector(X0, 0, Bot + 4.f + i * 3.6f), 1.2f, 3.8f, MD->M2, 0.f, FRotator(-90, 0, 0)); }   // gli anelli della presa
			MkCyl(FVector(X0, 0, Top + 1.f), 3.f, 4.4f, MD->M1, 0.f, FRotator(-90, 0, 0));                                   // l'emettitore
			MkGlowCyl(FVector(X0, 0, Top + 2.7f), 0.6f, 3.4f, Tint, 6.f, FRotator(-90, 0, 0));
			MkBox(FVector(X0 + 2.4f, 0, Top - 3.f), FVector(1.6f, 1.2f, 5.f), MD->M2);                                       // il pulsante
			MkCol(FVector(X0 + 3.1f, 0, Top - 2.f), FVector(0.4f, 0.8f, 1.2f), Tint, 5.f);
			if (MD->Kind == MeSaberEye)
			{
				MkCol(FVector(X0 - 2.2f, 0, 8.f), FVector(1.4f, 2.6f, 2.6f), FLinearColor(0.9f, 0.88f, 0.85f), 0.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
				MkCol(FVector(X0 - 2.9f, 0, 8.f), FVector(0.6f, 1.3f, 1.3f), Tint, 8.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));   // l'occhio sull'elsa
				for (int32 s : { -1, 1 }) { MkBox(FVector(X0, s * 3.f, Top - 1.f), FVector(1.2f, 2.f, 4.f), MD->M2, 0.f, FRotator(0, 0, s * 25.f), TEXT("Cone")); }   // le alette
			}
			if (bDouble)
			{
				MkCyl(FVector(X0, 0, Bot - 1.f), 3.f, 4.4f, MD->M1, 0.f, FRotator(-90, 0, 0));
				MkGlowCyl(FVector(X0, 0, Bot - 22.f), 40.f, 2.6f, Tint, 25.f, FRotator(-90, 0, 0));                         // la seconda lama, in basso
			}
			break;
		}
		case MeWhip:
		{
			MkCyl(FVector(X0, 0, 6.f), 34.f, 3.2f, MD->M1, 0.f, FRotator(-90, 0, 0));
			MkCyl(FVector(X0, 0, 24.f), 3.f, 4.6f, MD->M2, 0.f, FRotator(-90, 0, 0));
			// la frusta: anelli di luce che salgono e si piegano in avanti
			FVector P(X0, 0, 26.f);
			for (int32 i = 0; i < 16; ++i)
			{
				const float A = FMath::DegreesToRadians(i * 6.5f);
				P += FVector(FMath::Sin(A), 0.f, FMath::Cos(A)) * 3.4f;
				MkCol(P, FVector(2.2f - i * 0.07f), Tint, 14.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			}
			break;
		}
		case MeKnife:
			MkCyl(FVector(X0, 0, 4.f), 20.f, 3.f, MD->M1, 0.f, FRotator(-90, 0, 0));
			MkBox(FVector(X0, 0, 14.6f), FVector(5.f, 4.f, 1.f), MD->M2);                                                       // la guardia
			MkBox(FVector(X0 + 0.4f, 0, 23.f), FVector(3.2f, 0.5f, 16.f), MD->M2);                                              // la lama brunita
			MkBox(FVector(X0 + 2.f, 0, 23.f), FVector(0.4f, 0.3f, 15.f), Chrome);                                               // il filo
			MkBox(FVector(X0 + 0.9f, 0, 31.5f), FVector(2.2f, 0.5f, 3.f), MD->M2, 0.f, FRotator(-30, 0, 0), TEXT("Cone"));     // la punta
			break;
		case MeMachete:
			MkCyl(FVector(X0, 0, 4.f), 22.f, 3.2f, MD->M1, 0.f, FRotator(-90, 0, 0));
			for (int32 i = 0; i < 3; ++i) { MkBox(FVector(X0, 0, -2.f + i * 6.f), FVector(1.f, 3.4f, 1.f), Blued, 0.f, FRotator::ZeroRotator, TEXT("Sphere")); }   // i rivetti
			MkBox(FVector(X0 + 1.2f, 0, 33.f), FVector(6.f, 0.6f, 36.f), MD->M2);
			MkBox(FVector(X0 + 2.8f, 0, 52.f), FVector(6.f, 0.6f, 6.f), MD->M2, 0.f, FRotator(-35, 0, 0));                       // la punta piegata
			MkBox(FVector(X0 - 1.6f, 0, 33.f), FVector(0.5f, 0.7f, 36.f), Blued);                                              // il dorso
			break;
		case MeHammer:
			MkCyl(FVector(X0, 0, 14.f), 52.f, 3.2f, MD->M1, 0.f, FRotator(-90, 0, 0));
			MkBox(FVector(X0 + 2.f, 0, 40.f), FVector(16.f, 7.5f, 7.5f), MD->M2);                                               // la testa
			MkBox(FVector(X0 + 11.f, 0, 40.f), FVector(2.f, 8.5f, 8.5f), Chrome);                                               // la faccia battente
			MkBox(FVector(X0 - 9.f, 0, 40.f), FVector(3.6f, 3.6f, 9.f), MD->M2, 0.f, FRotator(90, 0, 0), TEXT("Cone"));        // il becco
			for (int32 s : { -1, 1 }) { MkBox(FVector(X0 + 2.f, s * 3.9f, 40.f), FVector(12.f, 0.4f, 5.f), Gold); }
			break;
		case MeFist:
			// il guanto idraulico attorno alla mano
			MkBox(FVector(X0 + 3.f, 0, -2.f), FVector(12.f, 10.f, 13.f), MD->M1, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			MkBox(FVector(X0 + 8.f, 0, -1.f), FVector(4.f, 10.5f, 9.f), MD->M2);                                               // le nocche
			for (int32 i = 0; i < 4; ++i) { MkBox(FVector(X0 + 10.5f, -3.9f + i * 2.6f, -1.f), FVector(2.f, 2.f, 2.f), Chrome, 0.f, FRotator::ZeroRotator, TEXT("Sphere")); }
			for (int32 s : { -1, 1 }) { MkCyl(FVector(X0 - 4.f, s * 4.f, -2.f), 12.f, 2.f, Chrome); MkCyl(FVector(X0 - 10.f, s * 4.f, -2.f), 8.f, 2.8f, MD->M2); }   // i pistoni
			MkCol(FVector(X0 + 3.f, 5.2f, 2.f), FVector(3.f, 0.4f, 1.f), Tint, 5.f);
			break;
		case MeMace:
		{
			MkCyl(FVector(X0, 0, 10.f), 40.f, 3.f, MD->M2, 0.f, FRotator(-90, 0, 0));
			for (int32 i = 0; i < 3; ++i) { MkCyl(FVector(X0, 0, -6.f + i * 12.f), 1.4f, 3.8f, MD->M1, 0.f, FRotator(-90, 0, 0)); }
			MkCol(FVector(X0, 0, 34.f), FVector(10.f), Tint, 8.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));          // il sole
			MkBox(FVector(X0, 0, 34.f), FVector(11.f, 4.f, 11.f), MD->M1, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			for (int32 i = 0; i < 8; ++i)
			{
				const float A = i * 45.f;
				const FVector Dir = FRotator(A, 0, 0).Vector();
				MkBox(FVector(X0, 0, 34.f) + Dir * 7.f, FVector(2.2f, 2.2f, 5.f), MD->M1, 0.f, FRotator(A - 90.f, 0, 0), TEXT("Cone"));   // i raggi
			}
			break;
		}
		case MeClaws:
			// tre artigli d'insetto che escono dalle nocche
			MkBox(FVector(X0 + 2.f, 0, -2.f), FVector(9.f, 8.f, 10.f), MD->M1, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			for (int32 i = 0; i < 3; ++i)
			{
				const float Y = (i - 1) * 2.4f;
				MkBox(FVector(X0 + 7.f, Y, 8.f), FVector(2.f, 1.4f, 22.f), MD->M1, 0.f, FRotator(-20, 0, 0), TEXT("Cone"));
				MkCol(FVector(X0 + 5.5f, Y, 1.5f), FVector(1.6f), FLinearColor(0.3f, 1.f, 0.35f), 6.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			}
			break;
		default: break;
		}
	}
	else
	{
		// ===================== ARMI DA FUOCO =====================
		// dove stanno le mani su questo posto (le mani del modello base restano)
		FVector GripP(-6.f, 0.f, -6.f), ForeP(16.f, 0.f, -1.f);
		for (const TPair<TWeakObjectPtr<USceneComponent>, uint8>& H : HandBones)
		{
			if (!H.Key.IsValid() || H.Key->GetAttachParent() != G.Model) { continue; }
			if (H.Value == 0) { GripP = H.Key->GetRelativeLocation(); }
			else if (H.Value == 2) { ForeP = H.Key->GetRelativeLocation(); }
		}
		const bool bPistol = Slot == EyeArsenal::SPistol;
		const bool bLauncher = Slot == EyeArsenal::SExplosive;
		const FMatDef& M1d = Mat(D->M1);
		const bool bOrg = IsOrganic(D->M1);
		const float SightZ = -G.Ads.Z;                                 // l'occhio guarda lungo questa linea
		const FVector Mz0 = BaseMuzzle[Slot];
		const float ForeR = ForeRadius[Slot];
		const float Bulk = D->Bulk;
		// il corpo
		const float RecvRear = GripP.X - (bPistol ? 4.5f : 6.f);
		const float RecvFront = bPistol ? FMath::Max(ForeP.X + 7.f, GripP.X + 12.f) : (bLauncher ? ForeP.X + 6.f : ForeP.X - 5.f);
		const float RecvTop = SightZ - (bLauncher ? 2.f : 0.9f);
		const float RecvBot = RecvTop - (RecvTop - (GripP.Z + 3.6f)) * (bPistol ? 0.62f : (bLauncher ? 1.f : 0.8f)) * FMath::Clamp(Bulk, 0.8f, 1.5f);
		const float Wd = (bPistol ? 2.4f : 3.6f) * FMath::Clamp(Bulk, 0.85f, 1.5f);
		const float BodyZ = (RecvTop + RecvBot) * 0.5f, BodyH = RecvTop - RecvBot, BodyX = (RecvRear + RecvFront) * 0.5f, BodyL = RecvFront - RecvRear;
		const float MzX = RecvFront + (Mz0.X - RecvFront) * D->Len;
		const float MzZ = FMath::Min(Mz0.Z, SightZ - 1.6f);
		const float BDia = BarrelDia[Slot] * FMath::Sqrt(Bulk);

		// Il lato rivolto al tiratore resta sotto la linea di mira.
		const FVector Panel(RecvRear+BodyL*0.32f,-Wd*(bOrg ? 0.61f : 0.54f),BodyZ);
		MkBox(Panel,FVector(BodyL*0.39f,0.48f,BodyH*0.54f),TechDark);
		for (int32 i=0;i<4;++i)
		{
			const FVector Stripe=Panel+FVector((i-1.5f)*BodyL*0.075f,-0.27f,0);
			MkCol(Stripe,FVector(BodyL*0.043f,0.086f,BodyH*(0.36f-i*0.047f)),Tint,1.35f,0.22f,0.22f,FRotator(-19.f,0,0));
		}
		// --- IL CASTELLO ---
		if (bOrg)
		{
			MkBox(FVector(BodyX, 0, BodyZ), FVector(BodyL * 1.08f, Wd * 1.25f, BodyH * 1.15f), D->M1, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			for (int32 i = 0; i < 4; ++i) { MkBox(FVector(RecvRear + BodyL * (0.2f + i * 0.2f), 0, BodyZ + BodyH * 0.35f), FVector(BodyL * 0.16f, Wd * 1.3f, BodyH * 0.5f), D->M2, 0.f, FRotator(0, 0, 0), TEXT("Sphere")); }   // le placche
		}
		else
		{
			MkBox(FVector(BodyX, 0, BodyZ), FVector(BodyL, Wd, BodyH), D->M1);
			MkBox(FVector(BodyX, 0, RecvTop - 0.25f), FVector(BodyL * 0.96f, Wd * 0.82f, 0.5f), D->M2);                       // la slitta sopra
			for (int32 s : { -1, 1 }) { MkBox(FVector(BodyX, s * (Wd * 0.5f + 0.05f), BodyZ - BodyH * 0.18f), FVector(BodyL * 0.8f, 0.1f, 0.35f), D->M2); }   // la riga sul fianco
			if (D->Fx & XSlide) { for (int32 i = 0; i < 5; ++i) { MkBox(FVector(RecvRear + 1.2f + i * 0.9f, 0, BodyZ + BodyH * 0.2f), FVector(0.35f, Wd * 1.04f, BodyH * 0.4f), D->M2); } }   // le zigrinature del carrello
			if (M1d.Metal > 0.5f && !(D->Fx & XGlowStrip)) { MkCol(FVector(BodyX + BodyL * 0.12f, Wd * 0.5f + 0.06f, BodyZ + BodyH * 0.15f), FVector(BodyL * 0.3f, 0.1f, BodyH * 0.32f), Bore, 0.f, 1.f); }   // la finestra di espulsione
		}
		// --- L'IMPUGNATURA (sotto la mano destra) ---
		MkBox(GripP + FVector(-0.4f, 0, 0), FVector(bPistol ? 3.4f : 4.4f, Wd * (bPistol ? 0.8f : 0.92f), bPistol ? 9.f : 10.f), bOrg ? D->M2 : (bPistol ? D->M2 : D->M1), 0.f, FRotator(-16, 0, 0), bOrg ? TEXT("Sphere") : TEXT("Cube"));
		MkBox(GripP + FVector(4.6f, 0, 2.2f), FVector(6.f, 0.8f, 0.7f), D->M1);                                               // il ponticello
		MkBox(GripP + FVector(7.2f, 0, 3.4f), FVector(0.7f, 0.8f, 2.8f), D->M1, 0.f, FRotator(15, 0, 0));
		MkBox(GripP + FVector(4.f, 0, 3.6f), FVector(0.8f, 0.7f, 2.6f), Chrome, 0.f, FRotator(16, 0, 0));                     // il grilletto
		if (D->Fx & XHammer) { MkBox(FVector(RecvRear - 0.6f, 0, RecvTop - 0.6f), FVector(2.2f, 1.2f, 2.4f), Chrome, 0.f, FRotator(-30, 0, 0)); }   // il cane

		// --- IL PARAMANO (sotto la mano sinistra) ---
		// la pompa: il paramano scorre (solo sulle pompe)
		const bool bPumpKit = Slot == EyeArsenal::SShotgun && G.bPump && !bOrg;
		if (bPumpKit) { USceneComponent* Grp = Part(Kit, FVector(ForeP.X, 0, ForeP.Z)); KitSlide[Slot] = Grp; KitSlideAt[Slot] = Grp->GetRelativeLocation(); Par = Grp; ParAt = FVector(ForeP.X, 0, ForeP.Z); }
		if (!bPistol && !bLauncher)
		{
			const float HgLen = 15.f;
			if (bOrg)
			{
				for (int32 i = 0; i < 4; ++i) { MkBox(FVector(ForeP.X - 5.f + i * 4.f, 0, ForeP.Z), FVector(4.6f, ForeR * 2.2f, ForeR * 2.2f), i % 2 ? D->M1 : D->M2, 0.f, FRotator::ZeroRotator, TEXT("Sphere")); }
			}
			else
			{
				MkCyl(FVector(ForeP.X + 1.5f, 0, ForeP.Z), HgLen, ForeR * 2.f, D->Style == BVent || D->Style == BFins ? D->M2 : D->M1);
				if (D->Style == BVent) { for (int32 i = 0; i < 5; ++i) { for (int32 s : { -1, 1 }) { MkCol(FVector(ForeP.X - 4.f + i * 2.8f, s * (ForeR - 0.05f), ForeP.Z + 0.6f), FVector(1.4f, 0.12f, 0.9f), Bore, 0.f, 1.f); } } }
			}
			if (bPumpKit) { for (int32 i = 0; i < 6; ++i) { MkCyl(FVector(ForeP.X - 4.5f + i * 2.f, 0, ForeP.Z), 0.6f, ForeR * 2.15f, Poly); } }   // le scanalature della pompa
			Par = Kit; ParAt = FVector::ZeroVector;
			// il pezzo che unisce paramano e castello
			MkBox(FVector((RecvFront + ForeP.X - 6.f) * 0.5f, 0, (ForeP.Z + BodyZ) * 0.5f), FVector(FMath::Max(2.f, ForeP.X - 6.f - RecvFront + 4.f), Wd * 0.9f, FMath::Max(2.f, BodyZ - ForeP.Z + ForeR)), D->M1);
		}
		if (D->Fx & XForegrip) { MkBox(FVector((bPistol ? RecvFront - 2.f : ForeP.X + 6.5f), 0, (bPistol ? RecvBot : ForeP.Z - ForeR) - 3.f), FVector(2.4f, 2.2f, 6.f), Poly, 0.f, FRotator(-8, 0, 0)); }

		// --- LE CANNE ---
		const float BStart = bPistol ? RecvFront - 2.f : (bLauncher ? RecvRear + 2.f : ForeP.X + 5.f);
		const float BLen = FMath::Max(4.f, MzX - BStart);
		TArray<FVector2D> Offs;   // (Y, Z) di ogni canna attorno all'asse
		const float Sp = BDia * 0.58f;
		switch (D->Barrels)
		{
		case 2: if (D->Fx & XOverUnder) { Offs = { FVector2D(0, Sp), FVector2D(0, -Sp) }; } else { Offs = { FVector2D(-Sp, 0), FVector2D(Sp, 0) }; } break;
		case 3: Offs = { FVector2D(0, Sp * 0.9f), FVector2D(-Sp, -Sp * 0.6f), FVector2D(Sp, -Sp * 0.6f) }; break;
		case 4: Offs = { FVector2D(-Sp, Sp), FVector2D(Sp, Sp), FVector2D(-Sp, -Sp), FVector2D(Sp, -Sp) }; break;
		case 6: for (int32 i = 0; i < 6; ++i) { const float A = i * PI / 3.f; Offs.Add(FVector2D(FMath::Cos(A), FMath::Sin(A)) * Sp * 1.3f); } break;
		default: Offs = { FVector2D(0, 0) }; break;
		}
		// l'asse non deve salire sopra la linea di mira
		float AxisZ = MzZ;
		for (const FVector2D& O : Offs) { AxisZ = FMath::Min(AxisZ, SightZ - BDia * 0.55f - O.Y - 0.6f); }
		const float BarDia = (D->Style == BTube) ? BDia : (D->Barrels > 1 ? BDia * 0.92f : BDia);
		const float Mid = BStart + BLen * 0.5f;
		if (D->Style == BRotary) { USceneComponent* Grp = Part(Kit, FVector(Mid, 0, AxisZ)); KitSpin[Slot] = Grp; Par = Grp; ParAt = FVector(Mid, 0, AxisZ); }
		if (D->Style == BRotary)
		{
			MkCyl(FVector(BStart + 1.f, 0, AxisZ), 2.f, Sp * 3.6f, D->M2);
			MkCyl(FVector(MzX - 2.f, 0, AxisZ), 1.6f, Sp * 3.4f, D->M2);
			MkCyl(FVector(Mid, 0, AxisZ), 1.6f, Sp * 3.4f, D->M2);
			MkCyl(FVector(Mid, 0, AxisZ), BLen, 1.4f, D->M2);
		}
		for (const FVector2D& O : Offs)
		{
			const FVector At(Mid, O.X, AxisZ + O.Y);
			if (D->Style == BRibs)
			{
				const int32 N = FMath::Max(3, FMath::RoundToInt(BLen / 3.4f));
				for (int32 i = 0; i < N; ++i)
				{
					const float T = (float)i / N;
					MkBox(FVector(BStart + BLen * T + 1.7f, O.X, AxisZ + O.Y), FVector(3.6f, BarDia * (1.15f - T * 0.3f), BarDia * (1.15f - T * 0.3f)), i % 2 ? D->M1 : D->M2, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
				}
				MkCol(FVector(MzX - 0.6f, O.X, AxisZ + O.Y), FVector(1.2f, BarDia * 0.6f, BarDia * 0.6f), Tint, 4.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));   // la bocca che brilla
				continue;
			}
			if (D->Style == BStinger)
			{
				MkBox(FVector(BStart + BLen * 0.5f, O.X, AxisZ + O.Y), FVector(BarDia * 1.5f, BarDia * 1.5f, BLen), D->M2, 0.f, FRotator(-90, 0, 0), TEXT("Cone"));   // il pungiglione
				MkCol(FVector(MzX - 1.f, O.X, AxisZ + O.Y), FVector(1.2f), Tint, 5.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
				continue;
			}
			if (D->Style == BProngs)
			{
				// l'emettitore: tre punte attorno a un nucleo acceso
				MkCyl(At - FVector(BLen * 0.2f, 0, 0), BLen * 0.6f, BarDia * 0.9f, D->M1);
				MkGlowCyl(FVector(MzX - BLen * 0.18f, O.X, AxisZ + O.Y), BLen * 0.35f, BarDia * 0.45f, Tint, 6.f);
				for (int32 k = 0; k < 3; ++k)
				{
					const float A = k * 2.f * PI / 3.f + PI / 2.f;
					const FVector R(0.f, FMath::Cos(A), FMath::Sin(A));
					MkBox(FVector(MzX - BLen * 0.2f, O.X, AxisZ + O.Y) + R * BarDia * 0.55f, FVector(BLen * 0.42f, 0.5f, 0.6f), D->M2, 0.f, FRotator(0, 0, A * 180.f / PI));
				}
				continue;
			}
			MkCyl(At, BLen, BarDia, D->Style == BTube ? D->M1 : (D->Style == BHeavy ? D->M2 : (bOrg ? D->M2 : Gunmetal)));
			MkCyl(FVector(MzX + 0.05f, O.X, AxisZ + O.Y), 0.3f, BarDia * (D->Style == BTube ? 0.82f : 0.55f), Blued, 0.f);
			MkCol(FVector(MzX + 0.1f, O.X, AxisZ + O.Y), FVector(0.3f, BarDia * (D->Style == BTube ? 0.78f : 0.5f), BarDia * (D->Style == BTube ? 0.78f : 0.5f)), Bore, 0.f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
			if (D->Style == BTube)
			{
				MkCyl(FVector(MzX - 1.5f, O.X, AxisZ + O.Y), 3.f, BarDia * 1.12f, D->M2);   // l'anello davanti
				MkCyl(FVector(BStart + 1.5f, O.X, AxisZ + O.Y), 3.f, BarDia * 1.12f, D->M2); // e dietro
			}
		}
		Par = Kit; ParAt = FVector::ZeroVector;
		// lo stile della canna (attorno all'asse)
		const float AxisDia = D->Barrels > 1 ? Sp * 2.f + BarDia : BarDia;
		switch (D->Style)
		{
		case BVent:
			MkCyl(FVector(Mid - BLen * 0.15f, 0, AxisZ), BLen * 0.55f, AxisDia * 1.35f, D->M1);
			for (int32 i = 0; i < 6; ++i) { for (int32 s : { -1, 1 }) { MkCol(FVector(BStart + BLen * 0.06f + i * BLen * 0.085f, s * AxisDia * 0.66f, AxisZ), FVector(BLen * 0.04f, 0.15f, AxisDia * 0.45f), Bore, 0.f, 1.f); } }
			break;
		case BFins:
			for (int32 i = 0; i < 8; ++i) { MkCyl(FVector(BStart + 2.f + i * (BLen * 0.65f / 8.f), 0, AxisZ), 0.6f, AxisDia * 1.8f, D->M2); }
			break;
		case BCoils:
			for (int32 i = 0; i < 6; ++i)
			{
				const float X = BStart + 3.f + i * (BLen * 0.8f / 6.f);
				MkCyl(FVector(X, 0, AxisZ), 1.2f, AxisDia * 1.55f, Copper);
				MkGlowCyl(FVector(X + 1.f, 0, AxisZ), 0.5f, AxisDia * 1.3f, Tint, 5.f);
			}
			break;
		case BSuppr:
			MkCyl(FVector(MzX - BLen * 0.22f, 0, AxisZ), BLen * 0.44f + 3.f, AxisDia * 1.9f, Poly);
			MkCol(FVector(MzX + 1.6f, 0, AxisZ), FVector(0.4f, AxisDia * 0.5f, AxisDia * 0.5f), Bore, 0.f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
			break;
		case BBell:
			MkBox(FVector(MzX - 3.f, 0, AxisZ), FVector(AxisDia * 3.f, AxisDia * 3.f, 10.f), D->Style == BBell && D->M1 == Chitin ? D->M2 : D->M1, 0.f, FRotator(90, 0, 0), TEXT("Cone"));   // la campana
			MkCol(FVector(MzX + 1.6f, 0, AxisZ), FVector(0.3f, AxisDia * 2.6f, AxisDia * 2.6f), Bore, 0.f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
			break;
		case BHeavy:
			MkBox(FVector(MzX - 2.f, 0, AxisZ), FVector(6.f, AxisDia * 1.7f, AxisDia * 1.3f), Gunmetal);                        // il freno di bocca
			for (int32 i = 0; i < 3; ++i) { for (int32 s : { -1, 1 }) { MkCol(FVector(MzX - 4.f + i * 1.8f, s * AxisDia * 0.86f, AxisZ), FVector(0.8f, 0.15f, AxisDia * 0.9f), Bore, 0.f, 1.f); } }
			break;
		case BRail:
			for (int32 s : { -1, 1 }) { MkBox(FVector(Mid, 0, AxisZ + s * AxisDia * 0.55f), FVector(BLen, AxisDia * 1.1f, 0.6f), D->M2); }
			MkGlowCyl(FVector(Mid, 0, AxisZ), BLen * 0.95f, AxisDia * 0.35f, Tint, 6.f);
			for (int32 i = 0; i < 5; ++i) { MkCyl(FVector(BStart + 3.f + i * BLen * 0.2f, 0, AxisZ), 1.f, AxisDia * 1.4f, D->M1); }
			break;
		default: break;
		}
		const float MuzzleOut = MzX + (D->Style == BSuppr ? 2.f : (D->Style == BBell ? 2.f : 0.6f));
		G.Muzzle->SetRelativeLocation(FVector(MuzzleOut, 0.f, AxisZ));

		// --- IL CARICATORE ---
		const float MagX = bPistol ? GripP.X - 0.6f : GripP.X + 8.f;
		if (D->MagT != MNone && D->MagT != MCylinder && D->MagT != MGrenDrum && D->MagT != MTube)
		{
			// (Claude di Manu) il caricatore e' un pezzo a parte: ricaricando la mano lo toglie e ne mette un altro (AnimateGunHands)
			const FVector At = bPistol ? GripP + FVector(-2.f, 0, -7.f) : (D->MagT == MTank || D->MagT == MCrystal ? FVector(BodyX, -Wd * 0.5f - 2.f, BodyZ) : FVector(MagX, 0, RecvBot - 4.f));
			USceneComponent* Grp = Part(Kit, At); KitMag[Slot] = Grp; KitMagAt[Slot] = At; Par = Grp; ParAt = At;
		}
		switch (D->MagT)
		{
		case MStraight: case MLong:
		{
			const float L = D->MagT == MLong ? 15.f : 9.f;
			if (bPistol)
			{
				MkBox(GripP + FVector(-1.6f, 0, -5.f - (L - 9.f) * 0.5f), FVector(3.6f, Wd * 0.8f, L - 4.f), Blued, 0.f, FRotator(-16, 0, 0));
				MkBox(GripP + FVector(-3.f - (L - 9.f) * 0.15f, 0, -6.f - (L - 9.f)), FVector(4.4f, Wd * 0.95f, 1.f), D->M2, 0.f, FRotator(-16, 0, 0));
			}
			else
			{
				MkBox(FVector(MagX, 0, RecvBot - L * 0.5f + 0.5f), FVector(3.4f, Wd * 0.75f, L), Blued, 0.f, FRotator(8, 0, 0));
				MkBox(FVector(MagX - L * 0.07f, 0, RecvBot - L + 0.2f), FVector(4.f, Wd * 0.85f, 0.9f), D->M2, 0.f, FRotator(8, 0, 0));
			}
			break;
		}
		case MCurved:
			for (int32 i = 0; i < 3; ++i) { MkBox(FVector(MagX + i * 1.5f, 0, RecvBot - 3.6f - i * 4.f), FVector(3.6f, Wd * 0.72f, 5.f), D->M2 == Poly ? Poly : Blued, 0.f, FRotator(10.f + i * 10.f, 0, 0)); }
			break;
		case MDrum:
			MkCyl(FVector(MagX + 1.f, 0, RecvBot - 4.f), 4.2f, 10.f, D->M2, 0.f, FRotator(0, 90, 0));
			MkCyl(FVector(MagX + 1.f, 0, RecvBot - 4.f), 4.4f, 3.f, Chrome, 0.f, FRotator(0, 90, 0));
			break;
		case MBelt:
			MkBox(FVector(MagX, -Wd * 0.5f - 3.f, RecvBot - 1.f), FVector(9.f, 6.f, 8.f), Olive);                                 // la cassetta
			for (int32 i = 0; i < 5; ++i) { MkCyl(FVector(MagX + 2.f, -Wd * 0.5f - 0.6f + i * 0.02f, RecvBot + 2.4f - i * 0.2f), 2.6f, 0.9f, Gold, 0.f, FRotator(0, 0, 0)); }   // le cartucce del nastro
			break;
		case MTube:
			MkCyl(FVector(BStart + BLen * 0.38f, 0, AxisZ - AxisDia * 0.5f - 1.4f), BLen * 0.72f, 2.4f, D->M1 == White ? Gunmetal : Blued);
			break;
		case MBattery:
			MkBox(FVector(MagX, 0, RecvBot - 3.5f), FVector(4.f, Wd * 0.86f, 7.f), TechDark);
			MkCol(FVector(MagX + 2.05f, 0, RecvBot - 3.5f), FVector(0.15f, Wd * 0.5f, 5.f), Tint, 5.f);                          // la carica che brilla
			for (int32 i = 0; i < 3; ++i) { MkCol(FVector(MagX, Wd * 0.43f + 0.05f, RecvBot - 1.5f - i * 2.f), FVector(2.4f, 0.1f, 0.9f), Tint, 3.f); }
			break;
		case MTank:
			// il serbatoio di vetro sul fianco sinistro, col liquido che brilla
			MkGlowCyl(FVector(BodyX + 1.f, -Wd * 0.5f - 2.f, BodyZ), BodyL * 0.75f, 3.4f, Tint * 0.6f, 3.f);
			for (int32 s : { -1, 1 }) { MkCyl(FVector(BodyX + 1.f + s * BodyL * 0.38f, -Wd * 0.5f - 2.f, BodyZ), 1.2f, 4.f, D->M2 == Flesh ? Bone : Gunmetal); }
			break;
		case MEggs:
			for (int32 i = 0; i < 3; ++i) { MkCol(FVector(MagX + i * 3.2f, 0, RecvBot - 2.8f - (i % 2) * 1.2f), FVector(4.f, 3.4f, 4.6f), FLinearColor(0.55f, 0.6f, 0.3f), 1.5f, 0.3f, 0.f, FRotator(0, 0, 0), TEXT("Sphere")); }
			break;
		case MCrystal:
			MkCol(FVector(BodyX, -Wd * 0.5f - 1.4f, BodyZ + 1.f), FVector(3.f, 3.f, 6.f), Tint, 6.f, 0.1f, 0.f, FRotator(0, 0, -20), TEXT("Cone"));
			MkCol(FVector(BodyX, -Wd * 0.5f - 1.4f, BodyZ - 2.f), FVector(3.f, 3.f, 4.f), Tint, 6.f, 0.1f, 0.f, FRotator(180, 0, 20), TEXT("Cone"));
			MkBox(FVector(BodyX, -Wd * 0.5f - 0.4f, BodyZ), FVector(5.f, 0.8f, 2.f), D->M2);
			break;
		case MCylinder:
			{ const FVector Cc(BodyX + BodyL * 0.15f, 0, BodyZ + 0.3f); USceneComponent* Grp = Part(Kit, Cc); KitSpin[Slot] = Grp; Par = Grp; ParAt = Cc; }
			MkCyl(FVector(BodyX + BodyL * 0.15f, 0, BodyZ + 0.3f), 6.4f, 6.2f, D->M1 == Chrome ? Gunmetal : D->M1);
			for (int32 i = 0; i < 6; ++i)
			{
				const float A = i * PI / 3.f;
				MkCyl(FVector(BodyX + BodyL * 0.15f, FMath::Cos(A) * 2.9f, BodyZ + 0.3f + FMath::Sin(A) * 2.9f), 6.6f, 1.1f, Chrome);   // le scanalature
			}
			break;
		case MGrenDrum:
			{ const FVector Cc(BodyX + 2.f, 0, BodyZ - 2.f); USceneComponent* Grp = Part(Kit, Cc); KitSpin[Slot] = Grp; Par = Grp; ParAt = Cc; }
			MkCyl(FVector(BodyX + 2.f, 0, BodyZ - 2.f), 10.f, 11.f, D->M2);
			for (int32 i = 0; i < 6; ++i)
			{
				const float A = i * PI / 3.f;
				MkCyl(FVector(BodyX - 3.4f, FMath::Cos(A) * 3.6f, BodyZ - 2.f + FMath::Sin(A) * 3.6f), 0.5f, 2.6f, Gold);   // i fondelli delle granate
			}
			break;
		default: break;
		}

		Par = Kit; ParAt = FVector::ZeroVector;
		// --- IL CALCIO ---
		const float SX = RecvRear;
		const float StockZ = BodyZ - 1.f;
		switch (D->StockT)
		{
		case SSkel:
			for (int32 s : { -1, 1 }) { MkBox(FVector(SX - 9.f, 0, StockZ + s * 1.8f), FVector(18.f, 0.9f, 0.9f), D->M2 == Copper ? Gunmetal : D->M2); }
			MkBox(FVector(SX - 18.5f, 0, StockZ - 0.8f), FVector(1.6f, Wd, 8.f), Poly);
			break;
		case SFull: case SThumb:
			MkBox(FVector(SX - 10.f, 0, StockZ - 1.4f), FVector(20.f, Wd * 0.95f, BodyH * 1.05f + 1.f), D->StockT == SThumb ? D->M2 : D->M1, 0.f, FRotator(6, 0, 0));
			MkBox(FVector(SX - 20.6f, 0, StockZ - 2.6f), FVector(1.6f, Wd, BodyH + 3.f), Poly, 0.f, FRotator(6, 0, 0));
			if (D->StockT == SThumb) { MkCol(FVector(SX - 4.f, 0, StockZ - 2.4f), FVector(5.f, Wd * 1.02f, 2.6f), Bore, 0.f, 1.f); }
			break;
		case SWood:
			MkBox(FVector(SX - 11.f, 0, StockZ - 2.2f), FVector(22.f, Wd * 1.02f, BodyH + 2.f), Wood, 0.f, FRotator(9, 0, 0));
			MkBox(FVector(SX - 11.f, 0, StockZ - 0.2f), FVector(20.f, Wd * 0.85f, 2.f), Wood, 0.f, FRotator(9, 0, 0), TEXT("Sphere"));
			MkBox(FVector(SX - 22.3f, 0, StockZ - 4.f), FVector(1.4f, Wd * 1.05f, BodyH + 3.f), D->M2 == Gold ? Gold : Poly, 0.f, FRotator(9, 0, 0));
			break;
		case SBone:
			for (int32 i = 0; i < 5; ++i) { MkBox(FVector(SX - 3.f - i * 4.2f, 0, StockZ - 1.f - i * 0.5f), FVector(5.f, Wd * 0.9f, BodyH * (0.9f - i * 0.05f)), i % 2 ? Bone : D->M1, 0.f, FRotator::ZeroRotator, TEXT("Sphere")); }
			break;
		default:
			if (!bPistol) { MkBox(FVector(SX - 1.f, 0, BodyZ), FVector(2.f, Wd * 1.05f, BodyH * 0.9f), D->M2); }   // il tappo dietro
			break;
		}

		// --- LA MIRA (sopra la linea di mira niente: il centro resta libero) ---
		const float FrontX = FMath::Min(MzX - 2.f, RecvFront + (MzX - RecvFront) * 0.85f);
		switch (D->Optic)
		{
		case ODot:
		{
			const float OX = RecvRear + BodyL * 0.45f;
			MkBox(FVector(OX, 0, RecvTop + 0.3f), FVector(4.f, 2.6f, 0.6f), Poly);
			for (int32 s : { -1, 1 }) { MkBox(FVector(OX, s * 1.5f, SightZ + 0.2f), FVector(3.f, 0.35f, 3.2f), Poly); }
			MkBox(FVector(OX, 0, SightZ + 1.9f), FVector(3.f, 3.3f, 0.4f), Poly);
			MkCol(FVector(OX + 1.4f, 0, SightZ), FVector(0.1f, 0.22f, 0.22f), FLinearColor(1.f, 0.05f, 0.02f), 12.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));   // il punto rosso
			break;
		}
		case OScope:
		{
			const float OX = RecvRear + BodyL * 0.4f;
			MkCyl(FVector(OX + 4.f, 0, SightZ), 18.f, 3.f, Poly);
			MkCyl(FVector(OX - 5.f, 0, SightZ), 3.f, 3.8f, Poly);
			MkCyl(FVector(OX + 13.f, 0, SightZ), 3.f, 4.4f, Poly);
			MkCol(FVector(OX + 14.6f, 0, SightZ), FVector(0.2f, 3.6f, 3.6f), D->Fx & XGlowStrip ? Tint : FLinearColor(0.1f, 0.2f, 0.3f), D->Fx & XGlowStrip ? 2.f : 0.5f, 0.05f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
			for (int32 s : { -1, 1 }) { MkBox(FVector(OX + 4.f + s * 5.f, 0, (SightZ + RecvTop) * 0.5f), FVector(1.6f, 1.6f, SightZ - RecvTop), Poly); }
			break;
		}
		case OEye:
		{
			// un occhio che guarda in avanti sul fianco sinistro + il mirino acceso
			MkCol(FVector(RecvRear + BodyL * 0.5f, -Wd * 0.5f - 0.9f, RecvTop - 1.2f), FVector(2.4f, 2.4f, 2.4f), FLinearColor(0.85f, 0.82f, 0.8f), 0.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			MkCol(FVector(RecvRear + BodyL * 0.5f + 1.f, -Wd * 0.5f - 0.9f, RecvTop - 1.2f), FVector(0.6f, 1.2f, 1.2f), Tint, 8.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			for (int32 s : { -1, 1 }) { MkBox(FVector(RecvRear + 1.5f, s * 0.85f, SightZ - 0.2f), FVector(1.f, 0.5f, 1.2f), D->M1); }
			MkCol(FVector(FrontX, 0, SightZ - 0.5f), FVector(0.6f, 0.5f, 1.f), Tint, 6.f);
			MkBox(FVector(FrontX, 0, SightZ - 1.4f), FVector(1.2f, 0.6f, 1.2f), D->M1);
			break;
		}
		case OHalo:
		{
			// il mirino ad anello: un cerchio di luce attorno alla linea di mira, davanti
			for (int32 i = 0; i < 10; ++i)
			{
				const float A = i * 2.f * PI / 10.f;
				MkCol(FVector(FrontX, FMath::Cos(A) * 1.7f, SightZ + FMath::Sin(A) * 1.7f), FVector(0.4f, 0.55f, 0.55f), Tint, 5.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			}
			MkBox(FVector(FrontX, 0, (SightZ - 1.7f + RecvTop) * 0.5f), FVector(0.6f, 0.6f, FMath::Max(0.6f, SightZ - 1.7f - RecvTop + 0.6f)), D->M2);
			for (int32 s : { -1, 1 }) { MkBox(FVector(RecvRear + 1.5f, s * 0.85f, SightZ - 0.2f), FVector(1.f, 0.5f, 1.2f), D->M2); }
			break;
		}
		default:   // tacca e mirino
			for (int32 s : { -1, 1 }) { MkBox(FVector(RecvRear + 1.5f, s * 0.85f, SightZ - 0.2f), FVector(1.2f, 0.5f, 1.2f), D->M1 == Wood ? Blued : D->M1); }
			MkBox(FVector(FrontX, 0, (SightZ + AxisZ) * 0.5f), FVector(1.2f, 0.5f, FMath::Max(0.6f, SightZ - AxisZ)), D->M1 == Wood ? Blued : D->M1);
			MkCol(FVector(FrontX + 0.3f, 0, SightZ - 0.25f), FVector(0.3f, 0.52f, 0.3f), FLinearColor(0.9f, 0.4f, 0.05f), 2.f);
			break;
		}

		// --- I PEZZI SPECIALI ---
		const uint32 Fx = D->Fx;
		if (Fx & XSpikes) { for (int32 i = 0; i < 4; ++i) { for (int32 s : { -1, 1 }) { MkBox(FVector(RecvRear + 2.f + i * BodyL * 0.25f, s * (Wd * 0.5f + 1.2f), BodyZ + 0.5f), FVector(1.2f, 1.2f, 3.4f), Bone, 0.f, FRotator(0, 0, s * -60.f), TEXT("Cone")); } } }
		if (Fx & XBayonet) { MkBox(FVector(MzX + 6.f, 0, AxisZ - AxisDia * 0.9f), FVector(14.f, 0.4f, 1.6f), Chrome); MkBox(FVector(MzX + 13.5f, 0, AxisZ - AxisDia * 0.9f), FVector(1.6f, 0.4f, 2.6f), Chrome, 0.f, FRotator(-90, 0, 0), TEXT("Cone")); }
		if (Fx & XAntenna) { MkCyl(FVector(RecvRear + 2.f, -Wd * 0.5f - 0.6f, RecvTop + 4.f), 10.f, 0.4f, Gunmetal, 0.f, FRotator(-80, 0, 0)); MkCol(FVector(RecvRear + 2.9f, -Wd * 0.5f - 0.6f, RecvTop + 9.f), FVector(1.f), Tint, 6.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere")); }
		if (Fx & XHaloRing)
		{
			for (int32 i = 0; i < 12; ++i)
			{
				const float A = i * 2.f * PI / 12.f;
				MkCol(FVector(MzX - 3.f, FMath::Cos(A) * AxisDia * 1.3f, AxisZ + FMath::Sin(A) * AxisDia * 1.3f), FVector(1.f, 0.9f, 0.9f), Tint, 5.f);
			}
		}
		if (Fx & XEyeSide)
		{
			MkCol(FVector(BodyX, Wd * 0.5f + 0.6f, BodyZ), FVector(2.f, 1.4f, 3.f), FLinearColor(0.85f, 0.82f, 0.8f), 0.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			MkCol(FVector(BodyX, Wd * 0.5f + 1.2f, BodyZ), FVector(1.2f, 0.4f, 1.2f), Tint, 8.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
		}
		if (Fx & XLimbs)
		{
			// la balestra: due bracci che si aprono davanti e la corda tesa
			for (int32 s : { -1, 1 })
			{
				MkBox(FVector(MzX - 4.f, s * 9.f, AxisZ), FVector(2.f, 18.f, 1.4f), Wood, 0.f, FRotator(0, s * 22.f, 0));
				MkBox(FVector(MzX - 9.5f, s * 8.5f, AxisZ), FVector(13.f, 0.2f, 0.2f), Bone, 0.f, FRotator(0, s * -40.f, 0));
			}
			MkBox(FVector(MzX - 12.f, 0, AxisZ + 1.f), FVector(22.f, 0.5f, 0.5f), Wood);   // il dardo pronto
			MkBox(FVector(MzX - 0.5f, 0, AxisZ + 1.f), FVector(1.6f, 1.f, 2.2f), Chrome, 0.f, FRotator(-90, 0, 0), TEXT("Cone"));
		}
		if (Fx & XTesla)
		{
			// le bobine di Tesla: due colonnine di rame con la sfera che brilla
			for (int32 s : { -1, 1 })
			{
				const FVector Base(BodyX + BodyL * 0.3f, s * (Wd * 0.5f + 1.6f), BodyZ);
				MkCyl(Base, 2.f, 3.2f, Copper, 0.f, FRotator(-90, 0, 0));
				for (int32 k = 0; k < 4; ++k) { MkCyl(Base + FVector(0, 0, 1.6f + k * 0.9f), 0.5f, 2.6f, Copper, 0.f, FRotator(-90, 0, 0)); }
				MkCol(Base + FVector(0, 0, 5.6f), FVector(2.2f), Tint, 7.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			}
			MkCyl(FVector(BStart + 2.f, 0, AxisZ), 3.f, AxisDia * 2.2f, Copper);
		}
		if (Fx & XCross)
		{
			MkBox(FVector(BodyX, -Wd * 0.5f - 0.15f, BodyZ), FVector(1.f, 0.3f, BodyH * 0.8f), Gold, 1.f);
			MkBox(FVector(BodyX, -Wd * 0.5f - 0.15f, BodyZ + BodyH * 0.15f), FVector(BodyH * 0.55f, 0.3f, 1.f), Gold, 1.f);
		}
		if (Fx & XMandibles)
		{
			for (int32 s : { -1, 1 }) { MkBox(FVector(MzX + 1.f, s * (AxisDia * 0.9f + 1.f), AxisZ - 0.5f), FVector(1.6f, 1.6f, 7.f), Bone, 0.f, FRotator(-90, s * 18.f, 0), TEXT("Cone")); }
		}
		if (Fx & XFangs)
		{
			for (int32 s : { -1, 1 }) { MkBox(FVector(MzX - 1.f, s * AxisDia * 0.6f, AxisZ - AxisDia * 0.8f), FVector(0.9f, 0.9f, 3.f), Bone, 0.f, FRotator(-150, 0, 0), TEXT("Cone")); }
		}
		if (Fx & XBipod)
		{
			for (int32 s : { -1, 1 }) { MkBox(FVector(MzX - BLen * 0.35f, s * 1.6f, AxisZ - AxisDia * 0.5f - 1.f), FVector(12.f, 0.8f, 0.8f), Gunmetal, 0.f, FRotator(8, s * 6.f, 0)); }
		}
		if (Fx & XGoldBands)
		{
			for (int32 i = 0; i < 3; ++i) { MkCyl(FVector(BStart + BLen * (0.25f + i * 0.28f), 0, AxisZ), 1.f, AxisDia * 1.22f, Gold, 0.5f); }
		}
		if (Fx & XHoses)
		{
			for (int32 i = 0; i < 7; ++i)
			{
				const float T = i / 6.f;
				MkBox(FVector(FMath::Lerp(BodyX, BStart + BLen * 0.3f, T), Wd * 0.5f + 0.9f, FMath::Lerp(RecvBot, AxisZ, T) - FMath::Sin(T * PI) * 1.5f), FVector(1.6f), bOrg ? Flesh : Poly, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			}
		}
		if (Fx & XVents) { for (int32 i = 0; i < 4; ++i) { MkCol(FVector(RecvRear + BodyL * (0.3f + i * 0.12f), Wd * 0.5f + 0.06f, BodyZ + 0.5f), FVector(0.5f, 0.1f, BodyH * 0.45f), Tint, 4.f); } }
		if (Fx & XGlowStrip) { MkCol(FVector(BodyX, -Wd * 0.5f - 0.06f, BodyZ - BodyH * 0.2f), FVector(BodyL * 0.85f, 0.1f, 0.4f), Tint, 5.f); MkCol(FVector(BodyX, Wd * 0.5f + 0.06f, BodyZ - BodyH * 0.2f), FVector(BodyL * 0.85f, 0.1f, 0.4f), Tint, 5.f); }
		if (Fx & XFlames)
		{
			// le fiamme dipinte sul fianco (la doppietta a drago)
			for (int32 i = 0; i < 5; ++i) { for (int32 s : { -1, 1 }) { MkCol(FVector(RecvRear + 2.f + i * 2.4f, s * (Wd * 0.5f + 0.1f), BodyZ - 0.5f), FVector(1.6f, 0.15f, 3.f + (i % 2) * 1.6f), i % 2 ? FLinearColor(1.f, 0.4f, 0.05f) : FLinearColor(1.f, 0.75f, 0.1f), 2.f, 0.4f, 0.f, FRotator(-20, 0, 0), TEXT("Cone")); } }
		}
		if (Fx & XOrb)
		{
			// la camera di luce: una sfera accesa nel castello, con l'anello attorno
			MkCol(FVector(BodyX + BodyL * 0.15f, 0, BodyZ - 0.4f), FVector(BodyH * 0.85f), Tint, 6.f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			MkCyl(FVector(BodyX + BodyL * 0.15f, 0, BodyZ - 0.4f), 0.8f, BodyH * 1.05f, D->M2, 0.f, FRotator(0, 90, 0));
		}
		if (Fx & XSacs) { for (int32 s : { -1, 1 }) { MkCol(FVector(BodyX - BodyL * 0.1f, s * (Wd * 0.5f + 1.f), BodyZ - 0.8f), FVector(4.f, 2.4f, 3.f), FLinearColor(0.3f, 1.f, 0.35f), 2.5f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere")); } }
		if ((Fx & XStripes) && D->Style != BRotary)
		{
			for (int32 i = 0; i < 4; ++i) { MkCol(FVector(MzX - 6.f - i * 2.2f, 0, AxisZ), FVector(1.1f, AxisDia * 1.03f + (D->Barrels > 1 ? Sp * 2.f : 0.f), AxisDia * 1.03f), i % 2 ? FLinearColor(0.02f, 0.02f, 0.02f) : FLinearColor(0.9f, 0.7f, 0.05f), 0.f, 0.6f, 0.f, FRotator::ZeroRotator, D->Barrels > 1 ? TEXT("Cube") : TEXT("Cylinder")); }
		}
		if (Fx & XBasePlate) { MkCyl(FVector(BStart - 1.f, 0, AxisZ), 1.f, AxisDia * 2.2f, Blued); }
		if (Fx & XCompensator)
		{
			MkBox(FVector(MzX + 1.6f, 0, AxisZ), FVector(3.4f, AxisDia * 1.25f, AxisDia * 1.25f), Gunmetal);
			for (int32 s : { -1, 1 }) { MkCol(FVector(MzX + 1.6f, s * AxisDia * 0.63f, AxisZ), FVector(0.6f, 0.1f, AxisDia * 0.8f), Bore, 0.f, 1.f); }
			G.Muzzle->SetRelativeLocation(FVector(MzX + 3.4f, 0.f, AxisZ));
		}
		if (Fx & XSunRays)
		{
			for (int32 i = 0; i < 8; ++i)
			{
				const float A = i * 45.f;
				const FVector R = FRotator(0, 0, A).RotateVector(FVector(0, 0, 1));
				MkCol(FVector(BStart + 2.f, 0, AxisZ) + R * (AxisDia * 1.2f + 1.6f), FVector(1.f, 1.f, 3.2f), FLinearColor(1.f, 0.75f, 0.25f), 3.f, 0.3f, 1.f, FRotator(0, 0, A), TEXT("Cone"));
			}
		}
	}
	// i pezzi nuovi si disegnano in prima persona come il resto dell'arma, e si vedono solo se l'arma e' in mano
	{
		TArray<USceneComponent*> NewKids;
		Kit->GetChildrenComponents(true, NewKids);
		for (USceneComponent* K : NewKids)
		{
			if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(K)) { P->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson); }
		}
		Kit->SetVisibility(G.Model->IsVisible(), true);
	}
	BuildTag = OldTag;
	ShowBaseGun(Slot, false);
}
