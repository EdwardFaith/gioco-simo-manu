#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraFX.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeBlocks.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/DamageEvents.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"

using namespace EyeTerra;

namespace
{
	AEyeSurvivor* SpiderPlayer(const UObject* Ctx)
	{
		const UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		return PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	}

	// (Claude di Simo) i colori del corpo: cambiano con la forma (BuildForm)
	FLinearColor CRed(0.62f, 0.03f, 0.02f);
	FLinearColor CDarkRed(0.22f, 0.015f, 0.01f);
	const FLinearColor CSteel(0.12f, 0.12f, 0.13f);
}

AEyeSpiderBot::AEyeSpiderBot()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;   // dopo la nave-casa e chi ci cammina: niente tremolio in volo
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

AEyeSpiderBot* AEyeSpiderBot::Get(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	static TWeakObjectPtr<AEyeSpiderBot> Cached;
	if (Cached.IsValid() && Cached->GetWorld() == World)
	{
		return Cached.Get();
	}
	for (TActorIterator<AEyeSpiderBot> It(World); It; ++It)
	{
		Cached = *It;
		return *It;
	}
	return nullptr;
}

UStaticMeshComponent* AEyeSpiderBot::Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Rough, float Metal, float Em, const FRotator& Rot, const TCHAR* Shape)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	EyeAssets::PutShape(M, Shape);
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetRelativeLocationAndRotation(Loc, Rot);
	M->SetRelativeScale3D(Size / 100.f);
	EyeAssets::Smooth(M);   // (Claude di Manu) spigoli smussati veri
	M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Em));
	M->SetCustomPrimitiveDataFloat(4, Rough);
	M->SetCustomPrimitiveDataFloat(5, Metal);
	M->RegisterComponent();
	return M;
}

void AEyeSpiderBot::BeginPlay()
{
	Super::BeginPlay();
	Build();
}

void AEyeSpiderBot::BuildSpider()
{
	// (Claude di Simo) il ragno robot del disegno 12 (Tools/ragni_blender.py), lo stesso dei nemici ma piu' piccolo e con lo zaino
	const float K = 0.83f;
	auto Put = [this, K](USceneComponent* Parent, const TCHAR* Name, const FVector& At, const FRotator& Rot = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
		M->SetupAttachment(Parent);
		M->SetStaticMesh(EyeAssets::CloseBody(Name));
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetRelativeLocationAndRotation(At * K, Rot);
		M->SetRelativeScale3D(FVector(K));
		M->ComponentTags.Add(TEXT("EyeNoBlock"));
		M->RegisterComponent();
		return M;
	};
	Put(Body, TEXT("RAG_Corpo"), FVector::ZeroVector);
	Put(Body, TEXT("RAG_Zaino"), FVector::ZeroVector);
	Put(Body, TEXT("RAG_Testa"), FVector(44, 0, 4));
	Eye = Box(Body, FVector(57, 0, 7), FVector(6, 6, 6), FLinearColor(0.3f, 1.f, 0.4f), 0.2f, 0.f, 12.f, FRotator::ZeroRotator, TEXT("Sphere"));   // la spia che pulsa quando parla
	for (int32 s = -1; s <= 1; s += 2)
	{
		UStaticMeshComponent* J = Put(Body, TEXT("RAG_Fiamma"), FVector(-40, s * 18.f, -20));
		J->SetCastShadow(false);
		J->SetVisibility(false);
		Spinners.Add(J);
	}
	// le otto zampe: anca (sale), ginocchio (scende)
	for (int32 i = 0; i < 8; ++i)
	{
		const float Side = i < 4 ? 1.f : -1.f;
		const int32 k = i % 4;
		FLeg L;
		L.Side = Side;
		L.Phase = (k % 2 == 0 ? 0.f : PI) + (Side > 0 ? 0.f : PI);
		L.Hip = NewObject<USceneComponent>(this);
		L.Hip->SetupAttachment(Body);
		L.Hip->SetRelativeLocation(FVector(30.f - k * 18.f, Side * 26.f, 0.f) * K);
		L.Hip->SetRelativeRotation(FRotator(0.f, Side * (90.f - (1.5f - k) * 24.f), 0.f));   // a ventaglio sul suo lato
		L.Hip->RegisterComponent();
		Put(L.Hip, TEXT("RAG_Femore"), FVector::ZeroVector);
		L.Knee = NewObject<USceneComponent>(this);
		L.Knee->SetupAttachment(L.Hip);
		L.Knee->SetRelativeLocation(FVector(66, 0, 36) * K);
		L.Knee->RegisterComponent();
		Put(L.Knee, TEXT("RAG_Tibia"), FVector::ZeroVector);
		Legs.Add(L);
	}
}

// ----------------------------------------------------------------------
void AEyeSpiderBot::Say(const FString& InLine, float Seconds)
{
	if (InLine.IsEmpty() || InLine == Line && LineTime > 0.f)
	{
		return;
	}
	if (LineTime > 1.5f && !Queue.Contains(InLine))
	{
		Queue.Add(InLine);
		QueueAt.Add(GetWorld()->GetTimeSeconds());
		return;
	}
	Line = InLine;
	LineTime = Seconds > 0.f ? Seconds : 3.5f + InLine.Len() * 0.045f;
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("bot_talk"), 0.55f, FMath::FRandRange(0.95f, 1.1f)); }
}

FVector AEyeSpiderBot::GetBodyCenter() const
{
	return Body ? Body->GetComponentLocation() : GetActorLocation() + FVector(0, 0, 70.f);
}

bool AEyeSpiderBot::GetWaypoint(FVector& Out, FString& OutLabel) const
{
	Out = Waypoint;
	OutLabel = WaypointLabel;
	return bWaypoint;
}

bool AEyeSpiderBot::PointTo(EPlace Type, const FString& Label)
{
	AEyeTerraPlaces* Places = AEyeTerraPlaces::Get(this);
	AEyeSurvivor* P = SpiderPlayer(this);
	FPlace Found;
	if (!Places || !P || !Places->FindNearest(Type, P->GetActorLocation(), Found, false))
	{
		return false;
	}
	Places->Reveal(Found);
	Waypoint = AEyeTerraPlaces::PlaceLocation(Found) + FVector(0, 0, 200);
	WaypointLabel = Label;
	bWaypoint = true;
	return true;
}

// ----------------------------------------------------------------------
// I fatti
// ----------------------------------------------------------------------
void AEyeSpiderBot::OnCrafted(int32 Recipe)
{
	using namespace EyeItems;
	switch (Recipe)
	{
	case R_SpiderLaser: Say(TEXT("Un laser. Per me. Adesso chi ti tocca, lo buco.")); break;
	case R_Backpack: Say(TEXT("Piu' spazio nella pancia. Porto il doppio, mi lamento il doppio.")); break;
	case R_Scanner: Say(TEXT("Lo scanner vede piu' lontano. Le casse non si nascondono piu'.")); break;
	case R_PowerEye: Say(TEXT("L'Occhio. Q per guardare attraverso i muri. Non fissare il sole troppo a lungo.")); break;
	case R_PowerBlink: Say(TEXT("Il Salto. Q e sei dove guardi. Non guardare nel vuoto.")); break;
	case R_PowerStop: Say(TEXT("Il Fermo. Q e il mondo rallenta per tutti tranne te.")); break;
	case R_PowerHack: Say(TEXT("La Voce. Guarda un nemico, Q, e combattera' per te. Per un po'.")); break;
	case R_PowerLevel: Say(TEXT("I tuoi poteri sono piu' forti. Lo sento anch'io.")); break;
	default: Say(TEXT("Fatto. Lo metto nello zaino.")); break;
	}
}

void AEyeSpiderBot::OnRecruited(AEyeTerraEnemy* E)
{
	++Recruited;
	const FString Name = E && !E->NpcName.IsEmpty() ? E->NpcName : TEXT("Questo");
	Say(FString::Printf(TEXT("%s viene con noi. F su di lui: aspetta qui, o seguici."), *Name));
}

void AEyeSpiderBot::OnRespawn()
{
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	FVector Bed;
	FVector Spot; float SpotYaw = 0.f;
	if (Base && Base->GetRespawnSpot(Spot, SpotYaw))
	{
		Say(TEXT("Sei tornato. Ti ho riportato a bordo, armi cariche. Lo zaino e' rimasto la' fuori."));   // (Claude di Simo) si rinasce sulla nave
	}
	else if (Base && Base->GetBed(Bed))
	{
		Say(TEXT("Sei tornato. Al letto, come sempre. Lo zaino e' rimasto la' fuori."));
	}
	else
	{
		Say(TEXT("Sei tornato. Senza un letto ti risvegli qui. Costruiscine uno (B). Lo zaino e' rimasto la' fuori."));
	}
}

void AEyeSpiderBot::OnBuilt(int32 B)
{
	using namespace EyeItems;
	switch (B)
	{
	case B_Campfire: Say(TEXT("Un fuoco. Ci si scalda, ci si cura e si fabbricano le cose difficili.")); break;
	case B_Bed: Say(TEXT("Un letto. Se muori, ti risvegli qui. Di notte ci puoi dormire fino all'alba.")); break;
	case B_Chest: Say(TEXT("La cassa delle munizioni. F e le armi sono piene: paga la fazione.")); break;
	case B_Turret: Say(TEXT("Una torretta. F per ricaricarla: paga la fazione.")); break;
	case B_Shipyard: Say(TEXT("Il cantiere. Qui nasce la nave. Ogni tappa costa risorse alla fazione: F per costruire.")); break;
	case B_Gate: Say(TEXT("Un cancello. F lo apre e lo chiude. Un muro tutto intorno e siamo un forte.")); break;
	case B_Wire: Say(TEXT("Filo spinato. Chi ci passa si taglia. Mettilo davanti ai muri, non dietro.")); break;
	case B_Searchlight: Say(TEXT("Un faro. Di notte spazza il buio e si incolla a chi arriva.")); break;
	case B_HeavyTurret: Say(TEXT("La mitragliera. Tira lontano e fa male. F per ricaricarla.")); break;
	default: break;
	}
}

void AEyeSpiderBot::OnShipStage(int32 S)
{
	static const TCHAR* Lines[] = {
		TEXT("La chiglia e' su, con la rampa. E' una nave, se strizzi gli occhi."),
		TEXT("Lo scafo e' chiuso. Oblo', parabrezza, la porta sul fianco. Entra pure."),
		TEXT("Gli interni: officina, soggiorno con la TV, cucina, camera col letto vero. E' casa."),
		TEXT("I motori e le ali. Quando li accendi tremera' mezza citta'."),
		TEXT("Il nucleo celeste batte. La nave e' pronta. Sali dalla rampa, in plancia premi F."),
	};
	Say(Lines[FMath::Clamp(S - 1, 0, 4)]);
}

void AEyeSpiderBot::OnLaunch()
{
	Say(TEXT("Tieniti. Io mi tengo a te."), 9.f);
}

void AEyeSpiderBot::OnPlaceFound(const FPlace& P)
{
	switch (P.Type)
	{
	case EPlace::BanditOutpost: Say(TEXT("Banditi. Se non spari per primo, commerciano. Il capo e' quello col cappotto lungo.")); break;
	case EPlace::BanditFort: Say(TEXT("Il covo. Qui sparano e basta. Ma il bunker e' pieno di casse.")); break;
	case EPlace::CivilOutpost: Say(TEXT("Sopravvissuti. Gente come te. Con i denti li convinci a venire con noi.")); break;
	case EPlace::CelestialBase: Say(TEXT("Una torre dei celesti. Reliquie... e guardiani. Non da solo.")); break;
	case EPlace::Metro: Say(TEXT("La metro. Giu' ci sono i mercanti: armi, pezzi, progetti. Paga in denti.")); break;
	case EPlace::Bunker: Say(TEXT("Casa. La nave e' sul tetto del bunker: si scende dalla rampa a sud o dallo scalone a nord.")); break;
	default: break;
	}
}

// ----------------------------------------------------------------------
// (Claude di Manu) GLI OBIETTIVI DELLA GUERRA: sempre la cosa piu' utile da fare adesso, letta dallo stato della conquista.
// Prima l'assedio dove sei, poi la battaglia vicina, poi le mosse del turno sulla mappa, poi la battaglia lontana.
// ----------------------------------------------------------------------
void AEyeSpiderBot::UpdateQuest(AEyeSurvivor* P)
{
	bWaypoint = false;
	Objective.Reset();
	const AEyeNetState* NS = AEyeNetState::Get(this);
	const EyeConquest::FLayout* L = EyeConquest::Get(this);
	if (!NS || !L || !EyeConquest::IsRunning(this) || NS->Conquest.Turn < 1 || NS->Conquest.Winner != 255) { return; }
	const FEyeNetConquest& S = NS->Conquest;
	const int32 F = P->GetFaction();
	const FVector At = P->GetActorLocation();
	auto Mark = [&](const FVector& To, const FString& Label) { Waypoint = To + FVector(0, 0, 300); WaypointLabel = Label; bWaypoint = true; };
	auto Aim = [&](int32 Kind, const FString& What, const TCHAR* Intro)
	{
		Objective = What;
		if ((AimSaid & (1 << Kind)) == 0) { AimSaid |= 1 << Kind; Say(Intro); }   // si spiega una volta sola
	};

	// 1) l'assedio dove sei
	const int32 Here = EyeConquest::CityAt(this, At, 0.f);
	const FEyeNetCityRound* R = S.Rounds.FindByPredicate([Here](const FEyeNetCityRound& X) { return X.City == Here && X.Winner == 255; });
	if (Here >= 0 && R)
	{
		const EyeConquest::FCityInfo& CI = L->Cities[Here];
		if (R->Attacker == F)
		{
			int32 Done = 0, Total = 0;
			const int32 Ph = EyeConquest::Siege(this, Here, F, Done, Total);
			int32 Best = -1;
			float BestD = 1e18f;
			for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
			{
				if (!EyeConquest::IsSiegeTarget(this, Here, F, p)) { continue; }
				const float D = FVector::DistSquared2D(At, L->Points[p].Feet());
				if (D < BestD) { BestD = D; Best = p; }
			}
			bool bGenOn = false;
			if (Best >= 0)
			{
				const AEyeWar* War = AEyeWar::Get(this);
				bGenOn = EyeConquest::IsShielded(this, Best);
				Mark(bGenOn && War ? War->GeneratorFeet(Best) : L->Points[Best].BarracksFeet(), EyeConquest::PhaseName(Ph));
			}
			switch (Ph)
			{
			case 1: Aim(0, FString::Printf(TEXT("%s   %d/%d"), bGenOn ? TEXT("SPEGNI IL GENERATORE DELLA CASERMA") : TEXT("ENTRA NEL RETTANGOLO E CONQUISTA"), Done, Total), TEXT("Le caserme si prendono una per volta. Luce azzurra: il generatore, sparaci. Caduto lo scudo, entra nel rettangolo e restaci.")); break;
			case 2: Aim(1, FString::Printf(TEXT("SPEGNI IL GENERATORE DEL PALAZZO   %d%%"), Done), TEXT("Meta' delle caserme e' nostra. Ora il generatore del palazzo, in centro.")); break;
			case 3: Aim(2, FString::Printf(TEXT("PRENDI IL PALAZZO   %d%%"), R->Flag), TEXT("Scudo giu'! Entra nel palazzo e resta nel rettangolo: preso quello, la citta' e' nostra.")); break;
			default: break;
			}
			return;
		}
		if (EyeConquest::CityGovernor(this, Here) == F)
		{
			Mark(L->Points[CI.FirstPoint].Feet(), TEXT("PALAZZO"));
			Aim(4, FString::Printf(TEXT("DIFENDI %s DAI %s"), *CI.Name, EyeConquest::SideName(R->Attacker)), TEXT("Ci assediano. Difendete i generatori: finche' girano, le caserme non cadono."));
			return;
		}
	}

	// 2) la battaglia dei nostri piu' vicina: su questo pianeta subito, su un altro dopo le mosse del turno
	const int32 Pl = EyeTerra::PlanetAtWorld(At.X);
	int32 Near = -1, Far = -1;
	float NearD = 1e18f;
	for (int32 k = 0; k < L->Cities.Num(); ++k)
	{
		const bool bOurs = EyeConquest::IsFriendly(this, k, F);
		bool bFight = S.Offensives.ContainsByPredicate([k, F, bOurs](const FEyeNetOffensive& O) { return O.City == k && (bOurs ? O.Faction != F : O.Faction == F); });
		if (bOurs) { for (int32 s = 0; s < EyeConquest::Sides; ++s) { bFight |= s != F && EyeConquest::Garrison(this, k, s) > 0; } }
		else { bFight |= EyeConquest::Garrison(this, k, F) > 0; }
		if (!bFight) { continue; }
		if (L->Cities[k].Planet != Pl) { if (Far < 0) { Far = k; } continue; }
		const float D = EyeConquest::WrapDist2D(At, L->Cities[k].Center());
		if (D < NearD) { NearD = D; Near = k; }
	}
	auto March = [&](int32 k)
	{
		const EyeConquest::FCityInfo& CI = L->Cities[k];
		const bool bOurs = EyeConquest::IsFriendly(this, k, F);
		Mark(CI.Planet == Pl ? At + EyeConquest::WrapDelta(At, CI.Center()) : CI.Center(), CI.Name);
		Aim(bOurs ? 5 : 6, FString::Printf(TEXT("%s %s%s"), bOurs ? TEXT("CORRI A DIFENDERE") : TEXT("RAGGIUNGI L'ATTACCO A"), *CI.Name, CI.Planet == Pl ? TEXT("") : *(TEXT(" (") + EyeTerra::Planet(CI.Planet).Name + TEXT(")"))),
			bOurs ? TEXT("Attaccano una delle nostre citta'. Ti segno la strada.") : TEXT("I nostri attaccano. Con te la' in mezzo e' un'altra battaglia: ti segno la strada."));
	};
	if (Near >= 0) { March(Near); return; }

	// 3) le mosse del turno, sulla mappa della guerra
	if (S.Reserve.IsValidIndex(F) && S.Reserve[F] >= AEyeWar::PlaceStep)
	{
		Aim(7, FString::Printf(TEXT("METTI LE ARMATE SULLA MAPPA (M)   %d PRONTE"), S.Reserve[F]), TEXT("A ogni turno arrivano armate nuove. Apri la mappa (M) e mettile nelle citta' di confine."));
		return;
	}
	if (S.Attacks.IsValidIndex(F) && S.Attacks[F] < (EyeConquest::HasPower(this, F, EyeConquest::Fleet) ? 2 : 1))
	{
		Aim(8, TEXT("SCEGLI UNA CITTA' ACCANTO E ATTACCA (M)"), TEXT("Un attacco per turno. Sulla mappa scegli una citta' accanto alle nostre e premi ATTACCA. Guarda il bonus che ti da'."));
		return;
	}
	if (Far >= 0) { March(Far); return; }
	Aim(9, FString::Printf(TEXT("PROSSIMO TURNO FRA %d s"), FMath::Max(0, FMath::CeilToInt(S.TurnEnd - S.Clock))), TEXT("Mosse finite per questo turno. Intanto si puo' combattere al fronte."));
}

void AEyeSpiderBot::UpdateAdvice(float Dt, AEyeSurvivor* P)
{
	for (TPair<FName, float>& It : AdviceLast) { It.Value -= Dt; }
	AdviceTimer -= Dt;
	if (AdviceTimer > 0.f || LineTime > 0.f)
	{
		return;
	}
	AdviceTimer = 6.f;
	using namespace EyeItems;
	const FInventory& Inv = P->GetInv();
	auto Tip = [&](const TCHAR* Key, bool bWhen, const FString& Text, float Again) -> bool
	{
		if (!bWhen || AdviceLast.FindRef(Key) > 0.f) { return false; }
		AdviceLast.Add(Key, Again);
		Say(Text);
		return true;
	};
	AEyeTerraSky* Sky = AEyeTerraSky::Get(this);
	if (Tip(TEXT("hurt"), P->GetHealth() < 30.f && Inv.Get(Medkit) > 0, TEXT("Stai sanguinando. H per la siringa."), 30.f)) { return; }
	if (Tip(TEXT("hurtnokit"), P->GetHealth() < 30.f && Inv.Get(Medkit) == 0, TEXT("Sei messo male. Al riparo guarisci da solo. O ti fabbrico una siringa (Tab)."), 60.f)) { return; }
	if (Tip(TEXT("night"), Sky && Sky->IsNight(), TEXT("E' notte. Scendono i celesti. Stai vicino a un fuoco, o dormi (letto, F)."), 400.f)) { return; }
	if (Tip(TEXT("ammo"), P->GetGun().Reserve + P->GetGun().Ammo < 6 && !P->GetGun().bMelee, TEXT("Sei a secco. Le munizioni le fabbrico io, le paga la fazione (Tab)."), 90.f)) { return; }
	if (Tip(TEXT("teeth"), Inv.Get(Teeth) >= 200, TEXT("Hai un sacco di denti. In metro c'e' chi vende il fucile di precisione."), 300.f)) { return; }
	if (Tip(TEXT("crate"), bCrate, TEXT("Una cassa qui vicino. Quello che c'e' dentro va alla fazione."), 120.f)) { return; }
	// una nostra citta' accerchiata
	if (const EyeConquest::FLayout* L = EyeConquest::Get(this))
	{
		for (int32 k = 0; k < L->Cities.Num(); ++k)
		{
			if (!EyeConquest::IsCut(this, k) || !EyeConquest::IsFriendly(this, k, P->GetFaction())) { continue; }
			if (Tip(TEXT("cut"), true, FString::Printf(TEXT("%s e' accerchiata: niente scudi e niente rinforzi. Riapriamo la strada."), *L->Cities[k].Name), 240.f)) { return; }
			break;
		}
	}
}

// ----------------------------------------------------------------------
// Lo scanner e il laser
// ----------------------------------------------------------------------
void AEyeSpiderBot::UpdateScanner(AEyeSurvivor* P)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W)
	{
		return;
	}
	const int32 R = P->HasUpgrade(EyeItems::R_Scanner) ? 30 : 16;
	const FIntVector C = AEyeVoxelWorld::ToVoxel(P->GetActorLocation());
	float Best = 1e9f;
	bCrate = false;
	for (int32 dx = -R; dx <= R; ++dx)
	{
		for (int32 dy = -R; dy <= R; ++dy)
		{
			const float D2 = dx * dx + dy * dy;
			if (D2 > R * R || D2 >= Best) { continue; }
			for (int32 dz = -8; dz <= 8; ++dz)
			{
				const FIntVector V(C.X + dx, C.Y + dy, C.Z + dz);
				if (V.Z < 0 || V.Z >= WorldHeight) { continue; }
				const uint8 T = W->GetVoxel(V);
				if (T != 255 && IsCrate(T))
				{
					Best = D2;
					CratePos = AEyeVoxelWorld::VoxelCenter(V);
					bCrate = true;
					break;
				}
			}
		}
	}
}

void AEyeSpiderBot::UpdateLaser(float Dt, AEyeSurvivor* P)
{
	BeamTime -= Dt;
	WorkTime -= Dt;
	if (WorkTime > 0.f && Eye)
	{
		// il laser da saldatore: azzurro, tremolante, sul pezzo che sta mettendo
		const FVector From = Eye->GetComponentLocation();
		const FVector To = WeldAt + FMath::VRand() * 8.f;
		Beam->SetWorldLocationAndRotation((From + To) * 0.5f, FRotationMatrix::MakeFromZ(To - From).Rotator());
		Beam->SetWorldScale3D(FVector(0.03f + FMath::FRand() * 0.02f, 0.03f, FVector::Dist(From, To) / 100.f));
		Beam->SetCustomPrimitiveDataVector4(0, FVector4(0.5f, 0.8f, 1.f, 40.f));
		Beam->SetVisibility(true);
		return;
	}
	Beam->SetCustomPrimitiveDataVector4(0, FVector4(1.f, 0.08f, 0.03f, 30.f));
	Beam->SetVisibility(BeamTime > 0.f && IsOut());
	if (!IsOut() || !P->HasUpgrade(EyeItems::R_SpiderLaser))
	{
		return;
	}
	LaserTimer -= Dt;
	if (LaserTimer > 0.f)
	{
		return;
	}
	LaserTimer = 0.7f;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FVector From = Eye->GetComponentLocation();
	AEyeTerraEnemy* Best = nullptr;
	float BestD = 2600.f;
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		AEyeTerraEnemy* E = *It;
		if (!E->IsHostile() || E->IsAlly() || E->IsHacked()) { continue; }
		const float D = FVector::Dist(E->GetCenter(), From);
		if (D < BestD && (!W || W->LineOfSight(From, E->GetCenter()))) { BestD = D; Best = E; }
	}
	if (!Best)
	{
		return;
	}
	const FVector To = Best->GetCenter();
	FDamageEvent Ev;
	Best->TakeDamage(14.f, Ev, nullptr, this);
	const FVector Mid = (From + To) * 0.5f;
	Beam->SetWorldLocationAndRotation(Mid, FRotationMatrix::MakeFromZ(To - From).Rotator());
	Beam->SetWorldScale3D(FVector(0.04f, 0.04f, FVector::Dist(From, To) / 100.f));
	BeamTime = 0.12f;
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("celestial_beam"), From, 0.35f, 2.2f, 3000.f); }
}

// ----------------------------------------------------------------------
// Cammina dietro di te
// ----------------------------------------------------------------------
void AEyeSpiderBot::UpdateMove(float Dt, AEyeSurvivor* P)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FVector PF = P->GetFeet();
	const FRotator View(0.f, P->GetView().Yaw, 0.f);
	const FVector Fwd = View.Vector();
	const FVector Right = FRotationMatrix(View).GetUnitAxis(EAxis::Y);

	// la tua scia: un punto ogni 60 cm (le ultime decine di metri)
	if (Trail.Num() == 0 || FVector::Dist(Trail.Last(), PF) > 60.f)
	{
		if (Trail.Num() > 0 && FVector::Dist(Trail.Last(), PF) > 600.f) { Trail.Reset(); }   // un salto (teletrasporto, respawn): la scia ricomincia
		Trail.Add(PF);
		if (Trail.Num() > 90) { Trail.RemoveAt(0, 1, EAllowShrinking::No); }
	}
	// dove stare: sulla scia, 2,5 m dietro di te. Non davanti, non di lato: se giri la testa lui non si muove
	auto TrailPoint = [this, &PF](float Back)
	{
		float Acc = 0.f;
		FVector Prev = PF;
		for (int32 i = Trail.Num() - 1; i >= 0; --i)
		{
			const float Seg = FVector::Dist(Prev, Trail[i]);
			if (Acc + Seg >= Back) { return FMath::Lerp(Prev, Trail[i], (Back - Acc) / FMath::Max(Seg, 1.f)); }
			Acc += Seg;
			Prev = Trail[i];
		}
		return Prev;
	};
	// (Claude di Manu) appena arrivato in un posto (navetta, scale, teletrasporto) la scia e' corta: il punto era proprio dove stai tu
	// e il compagno ti compariva in faccia. Allora sta alle tue spalle
	auto SpotBehind = [&](float Back) { const FVector At = TrailPoint(Back); return FVector::Dist2D(At, PF) > 160.f ? At : FVector(PF - Fwd * Back); };
	const float Gap = FVector::Dist2D(Feet, PF);
	FVector Want = Feet;
	if (Gap > 330.f || FMath::Abs(Feet.Z - PF.Z) > 160.f)
	{
		Want = SpotBehind(250.f);
	}
	else if (Gap < 160.f)
	{
		// troppo addosso: un passo indietro, lontano da te
		const FVector Away = (Feet - PF).GetSafeNormal2D();
		Want = PF + (Away.IsNearlyZero() ? -Fwd : Away) * 230.f;
	}
	// al cantiere: sta al fianco della nave e salda
	const bool bWork = WorkTime > 0.f && !bStay;
	if (bWork) { Want = WorkSpot; }
	if (!bPlaced || (!bStay && !bWork && P->IsRiding()))
	{
		Feet = PF - Fwd * 230.f;
		Feet.Z = PF.Z;
		bPlaced = true;
		StuckTime = 0.f;
	}
	// bloccato o perso: se in 2,5 s non si e' avvicinato a te, o e' troppo lontano, o a un'altra quota
	// (sul tetto del bunker mentre tu sei dentro, caduto in un buco), riappare dietro di te
	if (!bStay && !bWork)
	{
		const float Dist3 = FVector::Dist(Feet, PF);
		const bool bOtherFloor = FMath::Abs(Feet.Z - PF.Z) > 260.f && Gap < 1500.f;
		if (Dist3 < 420.f && !bOtherFloor)
		{
			StuckTime = 0.f;
			BestGap = Dist3;
		}
		else
		{
			if (Dist3 < BestGap - 60.f && !bOtherFloor) { BestGap = Dist3; StuckTime = 0.f; }
			StuckTime += Dt;
			if (StuckTime > 2.5f || Dist3 > 2800.f)
			{
				if (Dist3 > 2800.f) { BlinkSaid = GetWorld()->GetTimeSeconds(); }   // (sei tu che ti sei spostato: non era incastrato)
				BlinkTo(SpotBehind(230.f));
				Want = Feet;
			}
		}
	}
	if (bStay) { Want = Feet; }
	// in volo sulla nave-casa: ti sta accanto e basta (sotto i suoi piedi c'e' la nave, non il mondo)
	// (Claude di Simo) prima era incollato davanti-a-destra della TUA VISTA: girando la testa girava con te e non
	// si riusciva mai a puntarlo (F). Ora cammina sul ponte, in coordinate della nave: ti segue a qualche passo
	// e resta fermo dov'e' se ti giri. Al timone sta accanto al sedile.
	FVector AboardOff;
	if (const AEyeTerraBase* SB = AEyeTerraBase::Get(this); SB && SB->IsFlying() && (SB->GetPilot() == P || SB->IsAboard(PF, AboardOff)))
	{
		const FVector LP = SB->FlyLocal(PF);
		const FVector LFwd = FRotator(0.f, P->GetView().Yaw - SB->GetShipYaw(), 0.f).Vector();
		const FVector LRight = FRotator(0.f, P->GetView().Yaw - SB->GetShipYaw() + 90.f, 0.f).Vector();
		if (!bShipFeet || FVector::Dist(ShipFeet, LP) > 1800.f)
		{
			ShipFeet = LP + LRight * 160.f - LFwd * 60.f;   // appena salito (o rimasto indietro): accanto a te
			bShipFeet = true;
		}
		const float LGap = FVector::Dist2D(ShipFeet, LP);
		FVector LWant = ShipFeet;
		if (LGap > 320.f) { LWant = LP + (ShipFeet - LP).GetSafeNormal2D() * 200.f; }
		else if (LGap < 100.f) { LWant = LP + ((ShipFeet - LP).GetSafeNormal2D().IsNearlyZero() ? LRight : (ShipFeet - LP).GetSafeNormal2D()) * 170.f; }
		FVector LD = LWant - ShipFeet;
		LD.Z = 0.f;
		const float LDist = LD.Size();
		const float LStep = FMath::Min(LDist, 520.f * Dt);
		const FVector Prev = ShipFeet;
		if (LDist > 2.f) { ShipFeet += LD / LDist * LStep; }
		ShipFeet.Z = FMath::FInterpTo(ShipFeet.Z, LP.Z, Dt, 10.f);   // sullo stesso ponte su cui stai tu
		Speed = Dt > 0.f ? FVector::Dist2D(Prev, ShipFeet) / Dt : 0.f;
		Walk += Dt * (Speed / 55.f);
		Vel = FVector::ZeroVector;
		Feet = SB->FlyPoint(ShipFeet);
		const FVector LLook = Speed > 40.f ? (ShipFeet - Prev) : (LP - ShipFeet);
		if (!LLook.IsNearlyZero()) { Yaw = FMath::FixedTurn(Yaw, LLook.Rotation().Yaw + SB->GetShipYaw(), 360.f * Dt); }
		SetActorLocationAndRotation(Feet, SB->GetShipTilt() * FRotator(0.f, Yaw, 0.f).Quaternion());
		const float Bob = FMath::Sin(Walk * 2.f) * FMath::Min(1.f, Speed / 300.f) * 4.f;
		Body->SetRelativeLocation(FVector(0, 0, BodyZ + Bob + FMath::Sin(GetWorld()->GetTimeSeconds() * 2.f) * 1.5f));
		return;
	}
	bShipFeet = false;
	FVector Delta = Want - Feet;
	Delta.Z = 0.f;
	const float Dist = Delta.Size();
	const float Max = FMath::Max(700.f, P->GetVelocity().Size2D() * 1.25f);
	const float TargetSpeed = Dist < 80.f ? 0.f : FMath::Min(Max, Dist * 3.f);
	const FVector TargetVel = Dist > 1.f ? Delta / Dist * TargetSpeed : FVector::ZeroVector;
	Vel = FMath::VInterpTo(Vel, TargetVel, Dt, 6.f);
	Feet += Vel * Dt;
	// il ragno si arrampica: sta sempre sul primo appoggio sotto di se'
	float GroundZ = PF.Z;
	if (W)
	{
		FIntVector Hv;
		FVector Hit, N;
		float HD;
		// cerca l'appoggio poco sopra di se' (non dal cielo: sotto un tetto, nel bunker, troverebbe il tetto)
		const float From = FMath::Max(Feet.Z, PF.Z) + 140.f;
		if (W->Raycast(FVector(Feet.X, Feet.Y, From), FVector(0, 0, -1), 1400.f, Hv, Hit, N, HD)) { GroundZ = Hit.Z; }
	}
	Feet.Z = FMath::FInterpTo(Feet.Z, GroundZ, Dt, 12.f);
	Speed = Vel.Size2D();
	Walk += Dt * (Speed / 55.f);
	// guarda dove va, o te
	const FVector Look = Speed > 60.f ? Vel : (bWork ? WeldAt - Feet : PF - Feet);
	if (!Look.IsNearlyZero()) { Yaw = FMath::FixedTurn(Yaw, Look.Rotation().Yaw, 360.f * Dt); }
	SetActorLocationAndRotation(Feet, FRotator(0.f, Yaw, 0.f));
	// il corpo sobbalza e si inclina
	const float Bob = FMath::Sin(Walk * 2.f) * FMath::Min(1.f, Speed / 300.f) * 4.f;
	const float Breath = FMath::Sin(GetWorld()->GetTimeSeconds() * 2.f) * 1.5f;
	Body->SetRelativeLocationAndRotation(FVector(0, 0, BodyZ + Bob + Breath), FRotator(-FMath::Min(1.f, Speed / 600.f) * 6.f, 0.f, 0.f));
}

void AEyeSpiderBot::Call(bool bCome)
{
	AEyeSurvivor* P = SpiderPlayer(this);
	if (!P || bCome == bCalled) { return; }
	bCalled = bCome;
	const FLinearColor C = Form == 0 ? FLinearColor(1.f, 0.35f, 0.18f) : Form == 1 ? FLinearColor(0.75f, 0.88f, 1.f) : FLinearColor(0.45f, 0.9f, 0.25f);
	if (bCome)
	{
		// arriva due metri dietro la tua spalla destra, non davanti agli occhi
		const FRotator V(0.f, P->GetView().Yaw, 0.f);
		if (!P->IsRiding()) { Feet = P->GetFeet() + V.RotateVector(FVector(-150.f, 170.f, 0.f)); Vel = FVector::ZeroVector; Trail.Reset(); StuckTime = 0.f; BestGap = 1e9f; SetActorLocation(Feet); }
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Flash(GetBodyCenter(), C, 24000.f, 500.f, 0.16f);
		FX->Sparks(GetBodyCenter(), FVector::UpVector, 18, C, 420.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("celestial_beam"), GetBodyCenter(), 0.4f, bCome ? 1.3f : 0.8f, 2500.f); }
	P->ShowMessage(bCome ? TEXT("IL RAGNO E' CON TE  -  U LO MANDA VIA") : TEXT("IL RAGNO SE NE VA  -  U LO RICHIAMA"), 2.f);
}

void AEyeSpiderBot::BlinkTo(const FVector& At)
{
	const FVector From = Feet;
	if (!IsOut()) { Feet = At; Vel = FVector::ZeroVector; StuckTime = 0.f; BestGap = 1e9f; SetActorLocation(Feet); return; }   // non c'e': niente lampi e niente scuse
	UE_LOG(LogTemp, Display, TEXT("EyeSpiderBot: salta da te (era a %.0f m, bloccato %.1f s)"), FVector::Dist(From, At) / 100.f, StuckTime);
	Feet = At;
	Vel = FVector::ZeroVector;
	StuckTime = 0.f;
	BestGap = 1e9f;
	SetActorLocation(Feet);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Flash(From + FVector(0, 0, 60), FLinearColor(0.4f, 0.8f, 1.f), 20000.f, 500.f, 0.12f);
		FX->Flash(At + FVector(0, 0, 60), FLinearColor(0.4f, 0.8f, 1.f), 30000.f, 600.f, 0.15f);
		FX->Sparks(At + FVector(0, 0, 50), FVector::UpVector, 14, FLinearColor(0.5f, 0.85f, 1.f), 500.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("celestial_beam"), At, 0.4f, 1.6f, 2500.f); }
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - BlinkSaid > 40.f)
	{
		BlinkSaid = Now;
		Say(TEXT("Eccomi. Mi ero incastrato: salto da te."));
	}
}

void AEyeSpiderBot::UpdateLegs(float Dt)
{
	// andatura a tetrapode: quattro zampe spingono a terra (lente, all'indietro), le altre quattro
	// si alzano e tornano avanti (veloci). Da fermo le zampe si assestano una alla volta.
	LegAmt = FMath::Lerp(LegAmt,EyeMotion::Unit(Speed/250.f),EyeMotion::Blend(8.f,Dt));
	const float Amt = LegAmt;
	const float T = GetWorld()->GetTimeSeconds();
	int32 Idx = 0;
	for (FLeg& L : Legs)
	{
		const float Ph = FMath::Fmod(Walk + L.Phase, 2.f * PI) / (2.f * PI);   // 0..1
		// 0..0.6 appoggio (la zampa scorre indietro), 0.6..1 volo (si alza e torna avanti)
		float Sweep, Lift;
		if (Ph < 0.6f) { Sweep = FMath::Lerp(1.f, -1.f, Ph / 0.6f); Lift = 0.f; }
		else { const float Q = (Ph - 0.6f) / 0.4f; Sweep = FMath::Lerp(-1.f, 1.f, FMath::SmoothStep(0.f, 1.f, Q)); Lift = FMath::Square(FMath::Sin(Q * PI)); }
		// da fermo: ogni tanto una zampa si solleva e si riappoggia
		const float Fidget = (1.f - Amt) * FMath::Max(0.f, FMath::Sin(T * 0.9f + Idx * 2.3f) - 0.93f) * 14.f;
		const FRotator Base = L.Hip->GetRelativeRotation();
		L.Hip->SetRelativeRotation(FRotator((Lift * Amt + Fidget) * 20.f, Base.Yaw, 0.f));
		L.Knee->SetRelativeRotation(FRotator(-(Lift * Amt + Fidget) * 16.f + (1.f - Lift) * Amt * 4.f, Sweep * 20.f * Amt, 0.f));
		++Idx;
	}
	UpdateForm(Dt);
	// il corpo: ondeggia di lato al ritmo del passo, beccheggia quando frena
	if (Body)
	{
		const FRotator R = Body->GetRelativeRotation();
		Body->SetRelativeRotation(FRotator(R.Pitch, 0.f, FMath::Sin(Walk-0.32f)*2.6f*Amt + FMath::Sin(T*1.7f)*0.65f*(1.f-Amt)));
	}
}

void AEyeSpiderBot::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AEyeSurvivor* P = SpiderPlayer(this);
	// (Claude di Simo) la forma segue la tua fazione (anche se la scegli o la cambi a partita iniziata)
	if (P && P->IsReady() && CurrentForm(this) != Form) { BuildForm(); }
	if (!P || !P->IsReady() || !Body)
	{
		return;
	}
	if (!bAfterShipTick) { if (AEyeTerraBase* SB = AEyeTerraBase::Get(this)) { AddTickPrerequisiteActor(SB); bAfterShipTick = true; } }   // (Claude di Simo) prima la nave, poi il ragno: in volo non trema
	OutTime = WorkTime > 0.f ? 2.5f : FMath::Max(0.f, OutTime - DeltaSeconds);
	UpdateMove(DeltaSeconds, P);
	{
		// (Claude di Manu) mai davanti agli occhi: a meno di un metro dalla telecamera non si disegna (riempiva tutto lo schermo di cubetti)
		const APlayerController* PC = GetWorld()->GetFirstPlayerController();
		const float Eyes = PC && PC->PlayerCameraManager ? FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(), GetBodyCenter()) : 1000.f;
		// (Claude di Simo) e quando guidi un mezzo guardandolo da fuori sta a bordo: davanti alla telecamera copriva tutto
		// compare e sparisce crescendo in un quarto di secondo
		Show = FMath::FInterpConstantTo(Show, IsOut() ? 1.f : 0.f, DeltaSeconds, 4.f);
		SetActorScale3D(FVector(FMath::Max(0.02f, FMath::InterpEaseOut(0.f, 1.f, Show, 2.f))));
		const bool bHide = Show <= 0.f || Eyes < (IsHidden() ? 150.f : 120.f) || (P->bSeatCam && P->bSeatCamExternal && P->IsRiding());
		if (bHide != IsHidden()) { SetActorHiddenInGame(bHide); }
	}
	UpdateLegs(DeltaSeconds);
	UpdateLaser(DeltaSeconds, P);
	ScanTimer -= DeltaSeconds;
	if (ScanTimer <= 0.f)
	{
		ScanTimer = 2.5f;
		UpdateScanner(P);
	}
	QuestTimer -= DeltaSeconds;
	if (QuestTimer <= 0.f && !P->IsDead())
	{
		QuestTimer = 0.5f;
		UpdateQuest(P);
	}
	if (!P->IsDead()) { UpdateAdvice(DeltaSeconds, P); }
	// le parole
	if (LineTime > 0.f)
	{
		LineTime -= DeltaSeconds;
		if (LineTime <= 0.f && Queue.Num())
		{
			// (Claude di Simo) in fila piu' di 12 secondi = riguarda un posto da cui sei gia' andato via: si butta
			FString Next;
			while (Queue.Num() && Next.IsEmpty())
			{
				if (GetWorld()->GetTimeSeconds() - QueueAt[0] < 12.0) { Next = Queue[0]; }
				Queue.RemoveAt(0);
				QueueAt.RemoveAt(0);
			}
			Line.Reset();
			Say(Next);
		}
	}
	// l'occhio pulsa quando parla
	const float Talk = LineTime > 0.f ? 0.5f + 0.5f * FMath::Abs(FMath::Sin(GetWorld()->GetTimeSeconds() * 14.f)) : 0.f;
	Eye->SetCustomPrimitiveDataFloat(3, 8.f + Talk * 20.f);
	Glow->SetIntensity((700.f + Talk * 1500.f) * (Form == 2 ? 0.3f : 1.f));   // il ragno ha gia' gli occhi accesi
}

// ======================================================================
// (Claude di Simo) IL COMPAGNO DELLA TUA FAZIONE
//  - SEGUACI DELL'OCCHIO: IL VEGGENTE. Un grande occhio che vola con due ali da pipistrello e quattro tentacoli;
//  - FEDELI: IL SERAFINO. Una sfera di marmo con il cuore d'oro, tre anelli d'oro che girano e sei piume;
//  - FNORD: IL RAGNO. Il ragno-zaino di sempre, con la corazza di chitina verde.
// Fa tutto quello che faceva il ragno (zaino, fabbrica, cantiere, laser); cambia solo come e' fatto e come si chiama.
// ======================================================================
int32 AEyeSpiderBot::TestForm = -1;

int32 AEyeSpiderBot::CurrentForm(const UObject* Ctx)
{
	if (TestForm >= 0) { return TestForm; }
	const AEyeSurvivor* P = SpiderPlayer(Ctx);
	return P ? FMath::Clamp((int32)P->GetFaction(), 0, 2) : 2;
}

const TCHAR* AEyeSpiderBot::FormName(const UObject* Ctx)
{
	switch (CurrentForm(Ctx))
	{
	case 0: return TEXT("VEGGENTE");
	case 1: return TEXT("SERAFINO");
	default: return TEXT("RAGNO");
	}
}

FString AEyeSpiderBot::RenameText(const UObject* Ctx, const FString& S)
{
	const int32 F = CurrentForm(Ctx);
	if (F == 2 || !S.Contains(TEXT("agno"), ESearchCase::IgnoreCase))
	{
		return S;
	}
	const TCHAR* Up = F == 0 ? TEXT("VEGGENTE") : TEXT("SERAFINO");
	const TCHAR* Cap = F == 0 ? TEXT("Veggente") : TEXT("Serafino");
	const TCHAR* Low = F == 0 ? TEXT("veggente") : TEXT("serafino");
	FString R = S;
	R.ReplaceInline(TEXT("RAGNO"), Up, ESearchCase::CaseSensitive);
	R.ReplaceInline(TEXT("Ragno"), Cap, ESearchCase::CaseSensitive);
	R.ReplaceInline(TEXT("ragno"), Low, ESearchCase::CaseSensitive);
	return R;
}

void AEyeSpiderBot::Build()
{
	// il laser (un filo, acceso per un attimo)
	Beam = NewObject<UStaticMeshComponent>(this);
	Beam->SetupAttachment(RootComponent);
	Beam->SetStaticMesh(EyeAssets::Shape(TEXT("Cylinder")));
	Beam->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraGlowParticle")));
	Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beam->SetCustomPrimitiveDataVector4(0, FVector4(1.f, 0.08f, 0.03f, 30.f));
	Beam->SetAbsolute(true, true, true);
	Beam->SetCastShadow(false);
	Beam->SetVisibility(false);
	Beam->RegisterComponent();
	BuildForm();
}

void AEyeSpiderBot::ClearForm()
{
	if (Body)
	{
		TArray<USceneComponent*> Kids;
		Body->GetChildrenComponents(true, Kids);
		for (USceneComponent* K : Kids) { if (K) { K->DestroyComponent(); } }
		Body->DestroyComponent();
	}
	Body = nullptr;
	Eye = nullptr;
	Glow = nullptr;
	Legs.Reset();
	Spinners.Reset();
}

void AEyeSpiderBot::BuildForm()
{
	ClearForm();
	Form = CurrentForm(this);
	static const FLinearColor Shell[3][2] = {
		{ FLinearColor(0.32f, 0.05f, 0.05f), FLinearColor(0.06f, 0.01f, 0.012f) },   // il Veggente: carne scura
		{ FLinearColor(0.85f, 0.83f, 0.78f), FLinearColor(0.55f, 0.42f, 0.12f) },    // il Serafino: marmo e oro
		{ FLinearColor(0.07f, 0.3f, 0.06f), FLinearColor(0.02f, 0.08f, 0.02f) } };   // il Ragno: chitina verde
	CRed = Shell[Form][0];
	CDarkRed = Shell[Form][1];
	BodyZ = Form == 2 ? 62.f : 125.f;
	Body = NewObject<USceneComponent>(this);
	Body->SetupAttachment(RootComponent);
	Body->SetRelativeLocation(FVector(0, 0, BodyZ));
	Body->RegisterComponent();
	if (Form == 0) { BuildSeer(); }
	else if (Form == 1) { BuildSeraph(); }
	else { BuildSpider(); }
	// (Claude di Manu) A CUBETTI come tutto il resto: ogni gruppo di forme (corpo, anelli, ali, zampe) diventa cubetti veri da 2,5 cm.
	// L'occhio che parla resta com'e' (la sua luce cambia mentre parla).
	if (Eye) { Eye->ComponentTags.AddUnique(TEXT("EyeNoBlock")); }
	EyeBlocks::BlockifyActor(this, 2.5f, true);
	static const FLinearColor GlowC[3] = { FLinearColor(1.f, 0.25f, 0.15f), FLinearColor(1.f, 0.85f, 0.5f), FLinearColor(0.6f, 1.f, 0.4f) };
	Glow = NewObject<UPointLightComponent>(this);
	Glow->SetupAttachment(Body);
	Glow->SetRelativeLocation(FVector(70, 0, 10));
	Glow->SetIntensity(900.f);
	Glow->SetAttenuationRadius(500.f);
	Glow->SetLightColor(GlowC[Form]);
	Glow->SetCastShadows(false);
	Glow->RegisterComponent();
	UE_LOG(LogTemp, Display, TEXT("EyeCompagno: forma %d (%s)"), Form, FormName(this));
}

UStaticMeshComponent* AEyeSpiderBot::Piece(USceneComponent* Parent, const TCHAR* Name, const FVector& At, const FVector& Scale)
{
	UStaticMesh* SM = EyeAssets::CloseBody(Name);
	if (!SM) { return nullptr; }
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	M->SetStaticMesh(SM);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetRelativeLocation(At);
	M->SetRelativeScale3D(Scale);
	M->ComponentTags.Add(TEXT("EyeNoBlock"));
	M->RegisterComponent();
	return M;
}

USceneComponent* AEyeSpiderBot::Spinner(const FVector& At, const FRotator& Rot)
{
	USceneComponent* J = NewObject<USceneComponent>(this);
	J->SetupAttachment(Body);
	J->SetRelativeLocationAndRotation(At, Rot);
	J->RegisterComponent();
	Spinners.Add(J);
	return J;
}

void AEyeSpiderBot::BuildSeer()
{
	// (Claude di Manu) il modello vero (Tools/compagni_blender.py); le forme semplici qui sotto solo se manca
	if (Piece(Body, TEXT("SRF_R_Corpo"), FVector::ZeroVector))
	{
		Eye = Box(Body, FVector(47, 0, 0), FVector(5, 7, 24), FLinearColor(1.f, 0.15f, 0.08f), 0.2f, 0.f, 12.f, FRotator::ZeroRotator, TEXT("Sphere"));   // la pupilla a fessura che parla
		for (int32 s = -1; s <= 1; s += 2) { Piece(Spinner(FVector(-14, s * 34.f, 18)), TEXT("SRF_R_Ala"), FVector::ZeroVector, FVector(1.f, s, 1.f)); }
		for (int32 k = 0; k < 4; ++k) { Piece(Spinner(FVector(-16, (k - 1.5f) * 16.f, -34)), TEXT("SRF_R_Tentacolo"), FVector::ZeroVector); }
		return;
	}
	// IL VEGGENTE: il bulbo (carne scura dietro, bianco davanti), l'iride rossa che e' l'occhio che parla, le palpebre
	const FLinearColor White(0.82f, 0.78f, 0.72f);
	const FLinearColor Bone(0.7f, 0.65f, 0.55f);
	Box(Body, FVector(-6, 0, 0), FVector(86, 86, 86), CRed, 0.5f, 0.1f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	Box(Body, FVector(8, 0, 0), FVector(76, 80, 80), White, 0.25f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	Box(Body, FVector(40, 0, 0), FVector(14, 44, 44), FLinearColor(0.7f, 0.04f, 0.03f), 0.3f, 0.f, 2.f, FRotator(0.f, 0.f, 0.f), TEXT("Sphere"));
	Eye = Box(Body, FVector(46, 0, 0), FVector(10, 22, 22), FLinearColor(1.f, 0.15f, 0.08f), 0.2f, 0.f, 12.f, FRotator::ZeroRotator, TEXT("Sphere"));
	Box(Body, FVector(51, 0, 0), FVector(4, 9, 16), FLinearColor(0.01f, 0.01f, 0.01f), 0.2f, 0.f);   // la pupilla a fessura
	for (int32 s = -1; s <= 1; s += 2)
	{
		// le palpebre (meta' sfere schiacciate sopra e sotto) e le vene
		Box(Body, FVector(18, 0, s * 30.f), FVector(70, 84, 30), CDarkRed, 0.6f, 0.1f, 0.f, FRotator(s * -12.f, 0.f, 0.f), TEXT("Sphere"));
		Box(Body, FVector(30, s * 26.f, 8), FVector(30, 2, 2), FLinearColor(0.5f, 0.02f, 0.02f), 0.5f, 0.f, 0.5f, FRotator(-10.f, s * 30.f, 0.f), TEXT("Cylinder"));
		// le ali da pipistrello: un'anca che sbatte (Spinners), tre dita d'osso e la membrana fra le dita
		USceneComponent* Wing = NewObject<USceneComponent>(this);
		Wing->SetupAttachment(Body);
		Wing->SetRelativeLocation(FVector(-14, s * 34.f, 18));
		Wing->RegisterComponent();
		Spinners.Add(Wing);
		Box(Wing, FVector(0, 0, 0), FVector(14, 14, 14), Bone, 0.5f, 0.2f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
		Box(Wing, FVector(-6, s * 40.f, 12), FVector(8, 80, 8), Bone, 0.5f, 0.2f, 0.f, FRotator(0.f, 0.f, s * -14.f));
		for (int32 f = 0; f < 3; ++f)
		{
			const float Ang = -20.f - f * 28.f;
			Box(Wing, FVector(-20.f - f * 14.f, s * 70.f, 18.f + Ang * 0.6f), FVector(5, 5, 70), Bone, 0.5f, 0.2f, 0.f, FRotator(0.f, 0.f, s * (180.f + Ang)));
			Box(Wing, FVector(-24.f - f * 14.f, s * 56.f, -2.f + Ang * 0.4f), FVector(26, 52, 2), CDarkRed, 0.7f, 0.f, 0.f, FRotator(0.f, 0.f, s * (30.f + Ang * 0.5f)));
		}
		Box(Wing, FVector(-6, s * 82.f, 18), FVector(6, 6, 14), FLinearColor(1.f, 0.15f, 0.05f), 0.3f, 0.f, 6.f, FRotator::ZeroRotator, TEXT("Cone"));   // l'artiglio in cima
	}
	// i quattro tentacoli che pendono sotto (si muovono con le ali)
	for (int32 t = 0; t < 4; ++t)
	{
		const float Yt = (t - 1.5f) * 16.f;
		USceneComponent* Tent = NewObject<USceneComponent>(this);
		Tent->SetupAttachment(Body);
		Tent->SetRelativeLocation(FVector(-16, Yt, -34));
		Tent->RegisterComponent();
		Spinners.Add(Tent);
		Box(Tent, FVector(0, 0, -26), FVector(7, 7, 52), CRed, 0.5f, 0.1f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		Box(Tent, FVector(-4, 0, -62), FVector(4, 4, 30), CDarkRed, 0.5f, 0.1f, 0.f, FRotator(12.f, 0.f, 0.f), TEXT("Cylinder"));
		Box(Tent, FVector(-7, 0, -78), FVector(4, 4, 4), FLinearColor(1.f, 0.2f, 0.05f), 0.3f, 0.f, 5.f, FRotator::ZeroRotator, TEXT("Sphere"));
	}
	// lo zaino: due casse legate dietro (ci tiene le tue cose)
	Box(Body, FVector(-50, 0, 10), FVector(26, 34, 30), FLinearColor(0.3f, 0.18f, 0.08f), 0.8f, 0.f);
	Box(Body, FVector(-50, 0, 10), FVector(27, 4, 31), FLinearColor(0.06f, 0.04f, 0.03f), 0.7f);
}

void AEyeSpiderBot::BuildSeraph()
{
	if (Piece(Body, TEXT("SRF_O_Corpo"), FVector::ZeroVector))
	{
		Eye = Box(Body, FVector(33, 0, 4), FVector(12, 17, 17), FLinearColor(1.f, 0.85f, 0.4f), 0.2f, 0.f, 12.f, FRotator::ZeroRotator, TEXT("Sphere"));
		for (int32 r = 0; r < 3; ++r) { Piece(Spinner(FVector::ZeroVector, FRotator(r == 1 ? 90.f : 0.f, 0.f, r == 2 ? 90.f : 0.f)), TEXT("SRF_O_Anello"), FVector::ZeroVector, FVector((56.f + r * 9.f) / 56.f)); }
		for (int32 s = -1; s <= 1; s += 2) { Piece(Spinner(FVector(-20, s * 30.f, 10)), TEXT("SRF_O_Ala"), FVector::ZeroVector, FVector(1.f, s, 1.f)); }
		return;
	}
	// IL SERAFINO: la sfera di marmo, la fascia e il cuore d'oro (l'occhio che parla), l'aureola, tre anelli che girano
	const FLinearColor Gold(1.f, 0.72f, 0.25f);
	Box(Body, FVector(0, 0, 0), FVector(70, 70, 70), CRed, 0.3f, 0.05f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	Box(Body, FVector(0, 0, 0), FVector(72, 72, 10), Gold, 0.25f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
	Eye = Box(Body, FVector(32, 0, 4), FVector(18, 18, 18), FLinearColor(1.f, 0.85f, 0.4f), 0.2f, 0.f, 12.f, FRotator::ZeroRotator, TEXT("Sphere"));
	Box(Body, FVector(28, 0, 4), FVector(6, 26, 26), Gold, 0.3f, 1.f, 0.f, FRotator(0.f, 0.f, 45.f));   // la cornice a rombo
	// l'aureola, sopra, che non gira
	for (int32 k = 0; k < 16; ++k)
	{
		const float A = k * 2.f * PI / 16.f;
		Box(Body, FVector(FMath::Cos(A) * 34.f, FMath::Sin(A) * 34.f, 62.f), FVector(15, 6, 4), Gold, 0.2f, 1.f, 3.f, FRotator(0.f, FMath::RadiansToDegrees(A) + 90.f, 0.f));
	}
	// tre anelli d'oro (ognuno su un asse diverso): girano piano
	for (int32 r = 0; r < 3; ++r)
	{
		USceneComponent* Ring = NewObject<USceneComponent>(this);
		Ring->SetupAttachment(Body);
		Ring->SetRelativeRotation(FRotator(r == 1 ? 90.f : 0.f, 0.f, r == 2 ? 90.f : 0.f));
		Ring->RegisterComponent();
		Spinners.Add(Ring);
		const float Rad = 56.f + r * 9.f;
		for (int32 k = 0; k < 20; ++k)
		{
			const float A = k * 2.f * PI / 20.f;
			Box(Ring, FVector(FMath::Cos(A) * Rad, FMath::Sin(A) * Rad, 0.f), FVector(18, 4, 4), (k % 5 == 0) ? FLinearColor(1.f, 0.95f, 0.7f) : Gold, 0.2f, 1.f, (k % 5 == 0) ? 6.f : 0.5f, FRotator(0.f, FMath::RadiansToDegrees(A) + 90.f, 0.f));
		}
	}
	// sei piume di marmo bordate d'oro, tre per lato, aperte all'indietro
	for (int32 s = -1; s <= 1; s += 2)
	{
		USceneComponent* Wing = NewObject<USceneComponent>(this);
		Wing->SetupAttachment(Body);
		Wing->SetRelativeLocation(FVector(-20, s * 30.f, 10));
		Wing->RegisterComponent();
		Spinners.Add(Wing);
		for (int32 f = 0; f < 3; ++f)
		{
			const FRotator R(10.f - f * 22.f, s * (120.f + f * 12.f), 0.f);
			Box(Wing, R.RotateVector(FVector(40, 0, 0)), FVector(80, 18, 3), CRed, 0.3f, 0.05f, 0.f, R);
			Box(Wing, R.RotateVector(FVector(40, 0, 1.5f)), FVector(82, 3, 4), Gold, 0.2f, 1.f, 1.f, R);
		}
	}
	// la piccola lanterna che pende sotto (ci tiene le tue cose: e' lo zaino)
	Box(Body, FVector(0, 0, -44), FVector(3, 3, 20), Gold, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
	Box(Body, FVector(0, 0, -62), FVector(22, 22, 22), FLinearColor(0.95f, 0.9f, 0.7f), 0.2f, 0.f, 4.f, FRotator(0.f, 45.f, 0.f));
}

void AEyeSpiderBot::UpdateForm(float Dt)
{
	if (!Body) { return; }
	if (Form == 2)
	{
		// i propulsori: accesi quando sale o scende in fretta (muri, tetti)
		const float Rate = Dt > 0.f ? FMath::Abs((float)Feet.Z - LastZ) / Dt : 0.f;
		LastZ = Feet.Z;
		JetGlow = FMath::FInterpTo(JetGlow, Rate > 220.f && !bShipFeet ? 1.f : 0.f, Dt, 7.f);
		for (USceneComponent* J : Spinners)
		{
			if (!J) { continue; }
			const bool bShow = JetGlow > 0.08f;
			if (J->GetVisibleFlag() != bShow) { J->SetVisibility(bShow); }
			if (bShow) { J->SetRelativeScale3D(FVector(0.83f, 0.83f, JetGlow * (0.8f + 0.2f * FMath::Sin(GetWorld()->GetTimeSeconds() * 47.f)))); }
		}
		return;
	}
	const float T = GetWorld()->GetTimeSeconds();
	// vola: sale e scende piano (UpdateMove usa BodyZ)
	BodyZ = 125.f + FMath::Sin(T * 2.1f) * 9.f;
	if (Form == 0)
	{
		// le ali sbattono (piu' veloci quando corre), i tentacoli ondeggiano
		const float Flap = FMath::Sin(T * (6.f + Speed / 120.f)) * 28.f;
		for (int32 i = 0; i < Spinners.Num(); ++i)
		{
			if (!Spinners[i]) { continue; }
			if (i < 2) { Spinners[i]->SetRelativeRotation(FRotator(0.f, 0.f, (i == 0 ? -1.f : 1.f) * Flap)); }
			else { Spinners[i]->SetRelativeRotation(FRotator(FMath::Sin(T * 2.5f + i) * 12.f - FMath::Min(1.f, Speed / 400.f) * 25.f, 0.f, FMath::Cos(T * 1.9f + i * 1.7f) * 10.f)); }
		}
		return;
	}
	// il Serafino: gli anelli girano, le piume si aprono e si chiudono come un respiro
	for (int32 i = 0; i < Spinners.Num(); ++i)
	{
		if (!Spinners[i]) { continue; }
		if (i < 3)
		{
			const FRotator Base(i == 1 ? 90.f : 0.f, 0.f, i == 2 ? 90.f : 0.f);
			Spinners[i]->SetRelativeRotation((Base.Quaternion() * FRotator(0.f, T * (40.f + i * 25.f) * (i == 1 ? -1.f : 1.f), 0.f).Quaternion()).Rotator());
		}
		else { Spinners[i]->SetRelativeRotation(FRotator(0.f, (i == 3 ? -1.f : 1.f) * FMath::Sin(T * 1.6f) * 12.f, 0.f)); }
	}
}
