#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeStory.h"   // (Claude di Manu) in campagna non sei di nessuno: SideOf
#include "Terra/EyeAncients.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeTripRide.h"
#include "Terra/EyeClassWork.h"
#include "Terra/EyeMates.h"
#include "Core/EyeCarve.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeFactionShot.h"
#include "Terra/EyeShotFx.h"
#include "Core/EyePose.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeRoadRules.h"
#include "Space/EyeSpacePirates.h"
#include "Terra/EyeMotion.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeBodies.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraItems.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/UnrealNetwork.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Terra/EyePrizes.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

using namespace EyeTerra;

namespace
{
	const FLinearColor Silhouette(0.012f, 0.011f, 0.012f);
	const FLinearColor Rag(0.045f, 0.028f, 0.02f);
	const FLinearColor GoldC(0.8f, 0.52f, 0.12f);
	const FLinearColor GoldDark(0.4f, 0.22f, 0.04f);

	AEyeSurvivor* ThePlayer(const UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		return PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	}
}

AEyeTerraEnemy::AEyeTerraEnemy()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Feet"));
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	AutoPossessAI = EAutoPossessAI::Disabled;
	SetCanBeDamaged(true);
	// in rete: lo comanda chi ospita, gli altri lo vedono (fino a 400 m)
	bReplicates = true;
	SetReplicateMovement(false);
	SetNetUpdateFrequency(20.f);
	SetMinNetUpdateFrequency(4.f);
	SetNetCullDistanceSquared(40000.f * 40000.f);
}

void AEyeTerraEnemy::Setup(EEyeEnemyKind InKind)
{
	Kind = InKind;
	switch (Kind)
	{
	case EEyeEnemyKind::Mourner: Team = EyeTeam::Civilians; bHostileToPlayer = false; bArmed = false; break;
	case EEyeEnemyKind::Celestial: case EEyeEnemyKind::Seraph: case EEyeEnemyKind::Wheel: Team = EyeTeam::Celestials; bHostileToPlayer = true; break;
	case EEyeEnemyKind::Bandit: case EEyeEnemyKind::Brute: Team = EyeTeam::Bandits; bHostileToPlayer = true; break;
	case EEyeEnemyKind::Civilian: Team = EyeTeam::Civilians; bHostileToPlayer = false; bArmed = FMath::FRand() < 0.45f; break;
	case EEyeEnemyKind::Trader: Team = EyeTeam::Civilians; bHostileToPlayer = false; bArmed = false; break;
	default: Team = EyeTeam::Monsters; bHostileToPlayer = true; break;
	}
	// (Edward) la fazione della bestia: quelle della tua fazione non ti attaccano
	const int32 F = KindFaction(Kind);
	if (F >= 0)
	{
		// ostile a chi non e' della sua fazione: lo decide IsHostileTo per ogni giocatore
		Team = (uint8)(EyeTeam::FactionFirst + F);
		bHostileToPlayer = true;
	}
}

int32 AEyeTerraEnemy::KindFaction(EEyeEnemyKind K)
{
	switch (K)
	{
	case EEyeEnemyKind::Raider: case EEyeEnemyKind::Cutter: return 0;
	// (regola di Manu) gli angeli giganti che volano non sono piu' dei Fedeli: sono di nessuno e sparano a tutti (Terra/EyeAncients.h)
	case EEyeEnemyKind::Spider: return 2;
	default: return -1;
	}
}

void AEyeTerraEnemy::SetTeam(uint8 InTeam, bool bInHostile)
{
	Team = InTeam;
	bHostileToPlayer = bInHostile;
	// i luoghi chiedono "mostri" o "celesti": diventano la fazione della loro specie
	const int32 F = KindFaction(Kind);
	if (F >= 0 && (InTeam == EyeTeam::Monsters || InTeam == EyeTeam::Celestials))
	{
		Team = (uint8)(EyeTeam::FactionFirst + F);
		bHostileToPlayer = bInHostile;
	}
}

// ----------------------------------------------------------------------
// Il corpo
// ----------------------------------------------------------------------
int32 AEyeTerraEnemy::AddPart(FName Name, int32 Parent, const FVector& PivotLoc, float HP, bool bVital, bool bDetachable)
{
	FEyeBodyPart P;
	P.Name = Name;
	P.Parent = Parent;
	// i corpi si smembrano facilmente: braccia, gambe e pezzi staccabili reggono poco
	P.HP = P.MaxHP = HP * ((bDetachable && !bVital) ? 0.55f : 1.f);
	P.bVital = bVital;
	P.bDetachable = bDetachable;
	USceneComponent* Pivot = NewObject<USceneComponent>(this);
	Pivot->SetupAttachment(Parent == INDEX_NONE ? Body.Get() : Parts[Parent].Pivot);
	Pivot->SetRelativeLocation(PivotLoc);
	Pivot->RegisterComponent();
	P.Pivot = Pivot;
	return Parts.Add(P);
}

UStaticMeshComponent* AEyeTerraEnemy::AddBox(int32 PartIdx, const FVector& Loc, const FVector& Size, const FLinearColor& Color, float Rough, float Metal, float Emissive, const FRotator& Rot, const TCHAR* Shape)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parts[PartIdx].Pivot);
	M->SetStaticMesh(EyeAssets::Shape(Shape));
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetRelativeLocationAndRotation(Loc, Rot);
	M->SetRelativeScale3D(Size / 100.f);
	M->SetCollisionObjectType(ECC_WorldDynamic);
	M->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	M->SetCollisionResponseToAllChannels(ECR_Ignore);
	M->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	// solo i colpi (tracce di visibilita'): niente sovrapposizioni, che a ogni passo costavano
	// milioni di query a fotogramma con tanti corpi in giro
	M->SetGenerateOverlapEvents(false);
	M->SetCanEverAffectNavigation(false);   // (Claude di Simo) nessuno usa la rete di navigazione: ogni pezzo ci si iscriveva per niente
	M->SetCustomPrimitiveDataVector4(0, FVector4(Color.R, Color.G, Color.B, Emissive));
	M->SetCustomPrimitiveDataFloat(4, Rough);
	M->SetCustomPrimitiveDataFloat(5, Metal);
	M->SetCastShadow(Size.GetMax() > 8.f);
	M->ComponentTags.Add(TEXT("EyeNasce"));
	M->SetHiddenInGame(true);   // (Claude di Manu) si vedono i cubetti (Blockify), non le scatole: prima entravano in scena a centinaia e ne uscivano subito
	M->RegisterComponent();
	Parts[PartIdx].Meshes.Add(M);
	PartOfMesh.Add(M, PartIdx);
	return M;
}

void AEyeTerraEnemy::BuildDaisy()
{
	const bool bRaider = Kind == EEyeEnemyKind::Raider, bCutter = Kind == EEyeEnemyKind::Cutter;
	const FLinearColor Skin = Silhouette;
	const FLinearColor Petal = (bRaider || bCutter) ? FLinearColor(0.42f, 0.015f, 0.015f) : FLinearColor(0.78f, 0.76f, 0.7f);
	Half = FVector(26.f, 26.f, 190.f);

	Torso = AddPart(TEXT("torso"), INDEX_NONE, FVector(0, 0, 96), 100.f, true, false);
	AddBox(Torso, FVector(0, 0, 4), FVector(20, 32, 18), Skin, 0.9f);
	AddBox(Torso, FVector(0, 0, 34), FVector(19, 36, 46), Skin, 0.9f);
	if (bRaider || bCutter)
	{
		AddBox(Torso, FVector(2, 0, 36), FVector(21, 37, 30), Rag, 0.95f);
		AddBox(Torso, FVector(3, 0, 18), FVector(22, 38, 5), FLinearColor(0.08f, 0.05f, 0.02f), 0.6f, 0.3f); // cinturone
		AddBox(Torso, FVector(-12, 6, 40), FVector(8, 14, 22), Rag * 0.7f, 0.95f, 0.f, 0.f, FRotator(0, 0, 25)); // zaino stracciato
	}
	Head = AddPart(TEXT("head"), Torso, FVector(0, 0, 60), 45.f, true, true);
	Parts[Head].DamageMul = 1.7f;
	AddBox(Head, FVector(0, 0, 6), FVector(9, 9, 14), Skin, 0.9f);
	AddBox(Head, FVector(5, 0, 26), FVector(28, 28, 7), FLinearColor(0.45f, 0.3f, 0.03f), 0.8f, 0.f, 0.f, FRotator(90, 0, 0), TEXT("Cylinder"));
	AddBox(Head, FVector(9, 0, 26), FVector(13, 13, 3), FLinearColor(0.005f, 0.004f, 0.004f), 0.9f, 0.f, 0.f, FRotator(90, 0, 0), TEXT("Cylinder"));
	const int32 NP = 13;
	for (int32 i = 0; i < NP; ++i)
	{
		const uint32 H = Hash(i, (int32)GetUniqueID(), 77u);
		if (Hash01(H) < 0.12f) { continue; } // petali caduti
		const float A = i * 2.f * PI / NP;
		const FVector Radial(0.f, FMath::Cos(A), FMath::Sin(A));
		const float Len = 22.f + Hash01(H * 3u) * 8.f;
		const FVector Loc = FVector(4.f, 0.f, 26.f) + Radial * (14.f + Len * 0.5f);
		const FRotator R = FRotationMatrix::MakeFromZX(Radial, FVector(1, 0, 0)).Rotator() + FRotator(Hash01(H * 5u) * 14.f - 7.f, 0, 0);
		AddBox(Head, Loc, FVector(2.5f, 9.f, Len), Petal * (0.85f + Hash01(H * 7u) * 0.25f), 0.85f, 0.f, 0.f, R);
	}
	for (int32 s = -1; s <= 1; s += 2)
	{
		const int32 U = AddPart(s < 0 ? TEXT("arm_l") : TEXT("arm_r"), Torso, FVector(0, s * 22.f, 54), 40.f, false, true);
		Parts[U].bArm = true;
		AddBox(U, FVector(0, 0, -15), FVector(9, 9, 32), Skin, 0.9f);
		const int32 L = AddPart(s < 0 ? TEXT("forearm_l") : TEXT("forearm_r"), U, FVector(0, 0, -30), 30.f, false, true);
		Parts[L].bArm = true;
		AddBox(L, FVector(0, 0, -14), FVector(8, 8, 30), Skin, 0.9f);
		AddBox(L, FVector(0, 0, -31), FVector(8, 6, 10), Skin, 0.9f);
		if (bCutter && s > 0)
		{
			AddBox(L, FVector(6, 0, -36), FVector(4, 4, 14), FLinearColor(0.06f, 0.03f, 0.01f), 0.8f);
			AddBox(L, FVector(6, 0, -56), FVector(2.5f, 16, 30), FLinearColor(0.25f, 0.24f, 0.24f), 0.3f, 0.9f);
			AddBox(L, FVector(6, 6, -62), FVector(2.6f, 4, 16), FLinearColor(0.2f, 0.0f, 0.0f), 0.5f, 0.3f);
		}
		Arms.Add(U);
		const int32 UL = AddPart(s < 0 ? TEXT("leg_l") : TEXT("leg_r"), Torso, FVector(0, s * 10.f, -4), 55.f, false, true);
		Parts[UL].bLeg = true;
		AddBox(UL, FVector(0, 0, -22), FVector(12, 12, 46), Skin, 0.9f);
		const int32 LL = AddPart(s < 0 ? TEXT("shin_l") : TEXT("shin_r"), UL, FVector(0, 0, -44), 45.f, false, true);
		Parts[LL].bLeg = true;
		AddBox(LL, FVector(0, 0, -22), FVector(10, 10, 44), Skin, 0.9f);
		AddBox(LL, FVector(6, 0, -46), FVector(22, 10, 7), (bRaider || bCutter) ? Rag : Skin, 0.9f);
		Legs.Add(UL);
	}
	if (bRaider)
	{
		Weapon = AddPart(TEXT("rifle"), Torso, FVector(22, 12, 30), 999.f, false, false);
		AddBox(Weapon, FVector(18, 0, 0), FVector(60, 5, 7), FLinearColor(0.03f, 0.03f, 0.03f), 0.4f, 0.8f);
		AddBox(Weapon, FVector(10, 0, -9), FVector(6, 4, 14), FLinearColor(0.03f, 0.03f, 0.03f), 0.4f, 0.8f, 0.f, FRotator(15, 0, 0));
		AddBox(Weapon, FVector(-16, 0, -3), FVector(18, 4, 8), Rag, 0.8f);
	}
	Health = 100.f;
}

void AEyeTerraEnemy::BuildSpider()
{
	// Il ragno robot (i modelli: Terra/EyeSpiderRobot.cpp; queste scatole restano per i colpi): addome a piastre con la clessidra rossa che brucia,
	// filiere, cefalotorace corazzato, otto occhi, cheliceri con le zanne nere,
	// pedipalpi; zampe a tre segmenti con giunti, spine e pistoni.
	Half = FVector(55.f, 55.f, 100.f);
	const FLinearColor Black(0.012f, 0.01f, 0.01f);
	const FLinearColor Ember(0.1f, 1.f, 0.25f);
	const FLinearColor SteelGreen(0.05f, 0.42f, 0.14f);
	const FLinearColor SteelDark(0.03f, 0.2f, 0.07f);
	const FLinearColor Chrome(0.55f, 0.55f, 0.57f);
	Torso = AddPart(TEXT("body"), INDEX_NONE, FVector(0, 0, 75), 260.f, true, false);
	// Quattro sagome da habitat: cristalli, falci, scudi e antenne meccaniche.
	if (IsWildForm())
	{
		const FLinearColor Signal = WildForm == 1 ? FLinearColor(0.06f,1.f,0.78f) :
			(WildForm == 2 ? FLinearColor(0.78f,0.14f,1.f) :
			(WildForm == 3 ? FLinearColor(1.f,0.31f,0.04f) : FLinearColor(0.12f,0.55f,1.f)));
		const FLinearColor Shell(0.045f,0.08f,0.115f);
		for (int32 Side : {-1,1})
		{
			const int32 Plate = AddPart(Side < 0 ? TEXT("crestL") : TEXT("crestR"), Torso,
				FVector(-35, Side * 24, 34), WildForm == 3 ? 85.f : 38.f, false, true);
			Crest.Add(Plate);
			if (WildForm == 3)
			{
				AddBox(Plate, FVector(-12,Side*17,8), FVector(79,20,43), Shell,0.35f,0.7f,0.f,FRotator(-12,0,Side*23));
				AddBox(Plate, FVector(-12,Side*29,10), FVector(49,4,6), Signal,0.3f,0.f,5.f);
			}
			else if (WildForm == 4)
			{
				AddBox(Plate,FVector(-12,0,22),FVector(8,9,54),Shell,0.24f,1.f,0.f,FRotator(-28,0,0));
				AddBox(Plate,FVector(-24,0,45),FVector(32,12,10),Signal,0.3f,0.f,4.f);
			}
			else
			{
				const bool bScythe = WildForm == 2;
				for (int32 J = 0; J < (bScythe ? 1 : 3); ++J)
				{
					AddBox(Plate,FVector(-J*17,Side*8,17-J*3),FVector(bScythe?16:12,12,bScythe?76:44-J*7),
						Signal,0.3f,0.f,2.f,FRotator(bScythe?52:-22,0,-Side*24),TEXT("Cone"));
				}
			}
		}
	}
	// l'addome
	AddBox(Torso, FVector(-52, 0, 16), FVector(86, 74, 58), SteelGreen, 0.25f, 1.f, 0.f, FRotator(-10, 0, 0), TEXT("Sphere"));
	for (int32 k = 0; k < 4; ++k)
	{
		const float X = -26.f - k * 17.f;
		const float W = 52.f - FMath::Abs(k - 1.2f) * 9.f;
		AddBox(Torso, FVector(X, 0, 41.f - k * 2.5f), FVector(15, W, 10), SteelDark, 0.3f, 1.f, 0.f, FRotator(-10.f + k * 6.f, 0, 0));
		for (int32 s = -1; s <= 1; s += 2) { AddBox(Torso, FVector(X + 4.f, s * (W * 0.5f - 3.f), 46.f - k * 2.5f), FVector(3, 3, 3), Chrome, 0.2f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere")); }
	}
	// la clessidra rossa che pulsa
	AddBox(Torso, FVector(-50, 0, 46.5f), FVector(10, 12, 2), Ember, 0.3f, 0.f, 18.f, FRotator(0, 45, 0));
	AddBox(Torso, FVector(-64, 0, 44.5f), FVector(10, 12, 2), Ember, 0.3f, 0.f, 18.f, FRotator(0, 45, 0));
	// le prese d'aria sui fianchi, le filiere dietro
	for (int32 s = -1; s <= 1; s += 2)
	{
		for (int32 v = 0; v < 3; ++v) { AddBox(Torso, FVector(-40.f - v * 10.f, s * 35.f, 14), FVector(6, 3, 14), Ember * 0.6f, 0.4f, 0.f, 6.f, FRotator(0, s * 10.f, 0)); }
	}
	for (int32 f = 0; f < 3; ++f)
	{
		AddBox(Torso, FVector(-94, (f - 1) * 8.f, 6.f + (f == 1 ? 4.f : 0.f)), FVector(8, 8, 14), SteelDark, 0.3f, 1.f, 0.f, FRotator(90, 0, 0), TEXT("Cone"));
	}
	// il peduncolo e il cefalotorace
	AddBox(Torso, FVector(-12, 0, 8), FVector(20, 20, 16), Black, 0.4f, 0.8f, 0.f, FRotator(0, 0, 90), TEXT("Cylinder"));
	AddBox(Torso, FVector(14, 0, 4), FVector(58, 54, 32), SteelGreen, 0.22f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	AddBox(Torso, FVector(14, 0, 18), FVector(42, 34, 8), SteelDark, 0.3f, 1.f);
	AddBox(Torso, FVector(14, 0, 23), FVector(36, 5, 5), SteelGreen, 0.25f, 1.f);   // la cresta
	for (int32 s = -1; s <= 1; s += 2) { AddBox(Torso, FVector(14, s * 20.f, 12), FVector(36, 4, 10), SteelDark, 0.3f, 1.f, 0.f, FRotator(0, 0, s * 25.f)); }
	// la testa: otto occhi, i cheliceri con le zanne, i pedipalpi
	Head = AddPart(TEXT("head"), Torso, FVector(44, 0, 4), 70.f, true, false);
	Parts[Head].DamageMul = 2.f;
	AddBox(Head, FVector(4, 0, 0), FVector(28, 40, 24), SteelGreen, 0.25f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	AddBox(Head, FVector(2, 0, 9), FVector(22, 30, 8), SteelDark, 0.3f, 1.f);
	for (int32 s = -1; s <= 1; s += 2)
	{
		AddBox(Head, FVector(16, s * 6.f, 4), FVector(9, 9, 9), Ember, 0.1f, 0.f, 30.f, FRotator::ZeroRotator, TEXT("Sphere"));        // i due occhi grandi
		AddBox(Head, FVector(14, s * 13.f, 9), FVector(5, 5, 5), Ember, 0.1f, 0.f, 25.f, FRotator::ZeroRotator, TEXT("Sphere"));
		AddBox(Head, FVector(10, s * 5.f, 13), FVector(4, 4, 4), Ember, 0.1f, 0.f, 25.f, FRotator::ZeroRotator, TEXT("Sphere"));
		AddBox(Head, FVector(6, s * 17.f, 6), FVector(4, 4, 4), Ember, 0.1f, 0.f, 25.f, FRotator::ZeroRotator, TEXT("Sphere"));
		AddBox(Head, FVector(19, s * 7.f, -10), FVector(11, 10, 16), SteelDark, 0.3f, 1.f, 0.f, FRotator(-20, s * 8.f, 0));             // cheliceri
		AddBox(Head, FVector(24, s * 7.f, -22), FVector(5, 5, 14), Black, 0.1f, 0.6f, 0.f, FRotator(160, 0, s * 10.f), TEXT("Cone"));   // zanne
		AddBox(Head, FVector(22, s * 17.f, -6), FVector(22, 5, 5), SteelGreen, 0.25f, 1.f, 0.f, FRotator(-35, s * 20.f, 0));                // pedipalpi
		AddBox(Head, FVector(31, s * 21.f, -16), FVector(5, 6, 6), SteelDark, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	}
	// le zampe
	for (int32 i = 0; i < 8; ++i)
	{
		const int32 Side = (i < 4) ? -1 : 1;
		const int32 k = i % 4;
		const float X = 30.f - k * 18.f;
		const int32 U = AddPart(*FString::Printf(TEXT("leg%d"), i), Torso, FVector(X, Side * 26.f, 0), 45.f, false, true);
		Parts[U].bLeg = true;
		Legs.Add(U);   // (Claude di Simo) mancava: le zampe non si muovevano e al primo colpo il ragno restava a terra
		Parts[U].Pivot->SetRelativeRotation(FRotator(0.f, Side * (90.f - (k - 1.5f) * 22.f), 0.f));
		AddBox(U, FVector(0, 0, 0), FVector(15, 15, 15), SteelDark, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));        // l'anca
		AddBox(U, FVector(34, 0, 18), FVector(72, 9, 9), SteelGreen, 0.25f, 1.f, 0.f, FRotator(28, 0, 0));                            // il femore
		AddBox(U, FVector(30, 0, 24), FVector(50, 3, 3), Chrome, 0.2f, 1.f, 0.f, FRotator(28, 0, 0), TEXT("Cylinder"));           // il pistone
		for (int32 sp = 0; sp < 3; ++sp) { AddBox(U, FVector(18.f + sp * 16.f, 0, 17.f + sp * 8.5f), FVector(3, 3, 9), Black, 0.2f, 0.6f, 0.f, FRotator(28, 0, 0) + FRotator(0, 0, 0), TEXT("Cone")); }   // le spine
		const int32 L = AddPart(*FString::Printf(TEXT("foot%d"), i), U, FVector(66, 0, 36), 30.f, false, true);
		Parts[L].bLeg = true;
		AddBox(L, FVector(0, 0, 0), FVector(13, 13, 13), SteelDark, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));        // il ginocchio
		AddBox(L, FVector(9, 0, -30), FVector(8, 8, 60), SteelGreen, 0.25f, 1.f, 0.f, FRotator(-16, 0, 0));                            // la tibia
		AddBox(L, FVector(18, 0, -60), FVector(9, 9, 9), SteelDark, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
		AddBox(L, FVector(23, 0, -78), FVector(6, 6, 36), SteelDark, 0.3f, 1.f, 0.f, FRotator(-14, 0, 0));                         // il tarso
		AddBox(L, FVector(29, 0, -98), FVector(6, 6, 12), Black, 0.2f, 0.7f, 0.f, FRotator(180, 0, 0), TEXT("Cone"));            // l'artiglio
	}
	Health = 260.f;
}

void AEyeTerraEnemy::BuildCelestial()
{
	Half = FVector(250.f, 250.f, 400.f);
	const FLinearColor Light(0.75f, 0.82f, 1.f);
	Torso = AddPart(TEXT("bell"), INDEX_NONE, FVector(0, 0, 0), 1800.f, true, false);
	AddBox(Torso, FVector(0, 0, 60), FVector(520, 520, 330), Light, 0.3f, 0.f, 1.6f, FRotator::ZeroRotator, TEXT("Sphere"));
	AddBox(Torso, FVector(0, 0, -60), FVector(460, 460, 120), FLinearColor(0.3f, 0.35f, 0.5f), 0.4f, 0.f, 0.6f, FRotator::ZeroRotator, TEXT("Cylinder"));
	// le costole d'oro della campana
	for (int32 i = 0; i < 8; ++i)
	{
		const float A = i * PI / 4.f;
		AddBox(Torso, FVector(FMath::Cos(A) * 235.f, FMath::Sin(A) * 235.f, 40.f), FVector(16, 16, 300), FLinearColor(0.9f, 0.6f, 0.15f), 0.3f, 1.f, 0.4f, FRotator(0, A * 180.f / PI, 0) + FRotator(0, 0, 0));
	}
	Eye = AddPart(TEXT("eye"), Torso, FVector(230, 0, -10), 600.f, true, false);
	Parts[Eye].DamageMul = 3.f;
	AddBox(Eye, FVector(0, 0, 0), FVector(170, 170, 170), FLinearColor(0.85f, 0.82f, 0.75f), 0.15f, 0.f, 0.3f, FRotator::ZeroRotator, TEXT("Sphere"));
	AddBox(Eye, FVector(70, 0, 0), FVector(100, 100, 30), FLinearColor(0.9f, 0.5f, 0.05f), 0.2f, 0.f, 2.f, FRotator(90, 0, 0), TEXT("Cylinder"));
	AddBox(Eye, FVector(84, 0, 0), FVector(44, 44, 10), FLinearColor(0.f, 0.f, 0.f), 0.2f, 0.f, 0.f, FRotator(90, 0, 0), TEXT("Cylinder"));
	// l'aureola
	Head = AddPart(TEXT("halo"), Torso, FVector(0, 0, 300), 999.f, false, false);
	for (int32 i = 0; i < 20; ++i)
	{
		const float A = i * 2.f * PI / 20.f;
		AddBox(Head, FVector(FMath::Cos(A) * 300.f, FMath::Sin(A) * 300.f, 0.f), FVector(70, 20, 20), FLinearColor(1.f, 0.8f, 0.35f), 0.3f, 0.f, 6.f, FRotator(0, A * 180.f / PI + 90.f, 0));
		if (i % 4 == 0)
		{
			AddBox(Head, FVector(FMath::Cos(A) * 300.f, FMath::Sin(A) * 300.f, 60.f), FVector(10, 10, 120), FLinearColor(1.f, 0.85f, 0.4f), 0.3f, 0.f, 6.f);
		}
	}
	// le ali
	for (int32 s = -1; s <= 1; s += 2)
	{
		const int32 W = AddPart(s < 0 ? TEXT("wing_l") : TEXT("wing_r"), Torso, FVector(-60, s * 220.f, 120), 160.f, false, true);
		AddBox(W, FVector(-40, s * 260.f, 80), FVector(260, 520, 10), FLinearColor(0.9f, 0.92f, 1.f), 0.4f, 0.f, 2.5f, FRotator(0, 0, s * 20.f));
		AddBox(W, FVector(-120, s * 200.f, 0), FVector(160, 380, 8), FLinearColor(0.8f, 0.85f, 1.f), 0.4f, 0.f, 1.8f, FRotator(0, 0, s * 35.f));
		Arms.Add(W);
	}
	// i tentacoli: catene di pezzi che si staccano
	for (int32 t = 0; t < 8; ++t)
	{
		const float A = t * PI / 4.f + 0.3f;
		int32 Prev = Torso;
		FVector Loc(FMath::Cos(A) * 180.f, FMath::Sin(A) * 180.f, -50.f);
		for (int32 s = 0; s < 4; ++s)
		{
			const int32 P = AddPart(*FString::Printf(TEXT("tent%d_%d"), t, s), Prev, Loc, 40.f, false, true);
			AddBox(P, FVector(0, 0, -45), FVector(20.f - s * 3.f, 20.f - s * 3.f, 95), FLinearColor(0.55f, 0.65f, 0.95f), 0.5f, 0.f, 1.2f + s * 0.4f);
			Legs.Add(P);
			Prev = P;
			Loc = FVector(0, 0, -95);
		}
	}
	Glow = NewObject<UPointLightComponent>(this);
	Glow->SetupAttachment(Body);
	Glow->SetRelativeLocation(FVector(0, 0, -200));
	Glow->SetIntensity(60000.f);
	Glow->SetAttenuationRadius(5000.f);
	Glow->SetLightColor(FLinearColor(0.6f, 0.75f, 1.f));
	Glow->SetCastShadows(false);
	Glow->RegisterComponent();
	Health = 1800.f;
	HoverHeight = FMath::FRandRange(1300.f, 2200.f);
}

void AEyeTerraEnemy::BeginPlay()
{
	Super::BeginPlay();
	switch (Kind)
	{
	case EEyeEnemyKind::Spider: BuildSpider(); break;
	case EEyeEnemyKind::Celestial: BuildCelestial(); break;
	case EEyeEnemyKind::Seraph: BuildSeraph(); break;
	case EEyeEnemyKind::Wheel: BuildWheel(); break;
	case EEyeEnemyKind::Bandit: case EEyeEnemyKind::Brute: case EEyeEnemyKind::Civilian: case EEyeEnemyKind::Trader: BuildHuman(); break;
	default: BuildDaisy(); break;
	}
	if (EyeTeam::IsFaction(Team) && IsHuman()) { ApplyFactionLook(); }
	if (Team == EyeTeam::Skulls && IsHuman()) { ApplySkullLook(); }
	// TUTTO A BLOCCHI: ogni pezzo del corpo diventa cubetti (le scatole restano solo per i colpi)
	EyeBlocks::BlockifyActor(this, BlockRes(), true);
	ApplyModelBody();
	Home = GetActorLocation();
	WanderTarget = Home;
	Yaw = FMath::FRandRange(0.f, 360.f);
	FireTimer = FMath::FRandRange(1.f, 2.5f);
	VoiceTimer = FMath::FRandRange(2.f, 8.f);
	SideSign = FMath::RandBool() ? 1.f : -1.f;
}

void AEyeTerraEnemy::MakeSoldier(int32 InFaction, bool bFriendly)
{
	Team = (uint8)(EyeTeam::FactionFirst + FMath::Clamp(InFaction, 0, 2));
	// (Edward) GUERRA CONDIVISA: un soldato combatte chi non e' della sua fazione, giocatore per giocatore
	// (IsHostileTo); bFriendly (riferito a chi ospita) non serve piu' a decidere
	(void)bFriendly;
	static const bool bOldBody = FParse::Param(FCommandLine::Get(), TEXT("EyeCorpiVecchi"));
	if (ClassKind == 0 && HasAuthority() && !bOldBody) { ClassKind = (uint8)(1 + GetUniqueID() % 3); }   // (Claude di Simo) i soldati usano le nove classi
	bHostileToPlayer = true;
	bRogue = false;
	bArmed = true;
	if (!Parts.IsEmpty() && IsHuman()) { ApplyFactionLook(); ReBlock(); ApplyModelBody(); }
}

float AEyeTerraEnemy::BlockRes() const
{
	// cubetti da 4 cm per una persona, piu' grossi per chi e' grande
	return FMath::Clamp(Half.Z / 45.f, 4.f, 12.f);
}

void AEyeTerraEnemy::ReBlock()
{
	if (Torso != INDEX_NONE) { EyeBlocks::Blockify(Parts[Torso].Pivot, BlockRes(), true); }
	if (Head != INDEX_NONE) { EyeBlocks::Blockify(Parts[Head].Pivot, BlockRes(), true); }
}

void AEyeTerraEnemy::MakeAncient(uint64 Id)
{
	PlaceId = Id;
	Team = EyeTeam::Celestials;
	bHostileToPlayer = true;
	Health *= 3.f;
	for (FEyeBodyPart& P : Parts) { P.HP *= 3.f; P.MaxHP *= 3.f; }
	SetActorScale3D(FVector(1.6f));
}

void AEyeTerraEnemy::MakeSkull()
{
	Team = EyeTeam::Skulls;
	bHostileToPlayer = true;
	bArmed = true;
	if (!Parts.IsEmpty() && IsHuman()) { ApplySkullLook(); ReBlock(); }
}

void AEyeTerraEnemy::ApplySkullLook()
{
	if (bSkullLook || Torso == INDEX_NONE)
	{
		return;
	}
	bSkullLook = true;
	const FLinearColor BoneC(0.78f, 0.74f, 0.62f), BoneD(0.5f, 0.46f, 0.36f), Hole(0.008f, 0.006f, 0.005f);
	const FLinearColor SkRag(0.035f, 0.03f, 0.028f), Rust(0.28f, 0.1f, 0.04f), SkGlow(0.6f, 1.f, 0.4f);
	// la testa vera sparisce: al suo posto il TESCHIO (cranio, orbite vuote con la luce verde, denti)
	if (Head != INDEX_NONE)
	{
		for (UStaticMeshComponent* M : Parts[Head].Meshes)
		{
			if (M) { PartOfMesh.Remove(M); M->DestroyComponent(); }
		}
		Parts[Head].Meshes.Reset();
		AddBox(Head, FVector(0, 0, 5), FVector(7, 7, 12), BoneD, 0.8f);                     // le vertebre del collo
		AddBox(Head, FVector(-1, 0, 25), FVector(21, 18, 20), BoneC, 0.75f);                // il cranio
		AddBox(Head, FVector(2, 0, 34), FVector(17, 15, 6), BoneC, 0.75f);                  // la calotta
		for (int32 s = -1; s <= 1; s += 2)
		{
			AddBox(Head, FVector(9.6f, s * 4.6f, 25), FVector(2.5f, 6, 6), Hole, 0.9f);           // le orbite
			AddBox(Head, FVector(10.2f, s * 4.6f, 25), FVector(1, 1.8f, 1.8f), SkGlow, 0.2f, 0.f, 9.f);   // la luce dentro
			AddBox(Head, FVector(6, s * 7.f, 18), FVector(8, 4, 6), BoneC * 0.9f, 0.75f);          // gli zigomi
		}
		AddBox(Head, FVector(10.1f, 0, 19.5f), FVector(1.5f, 3, 4), Hole, 0.9f);                // il naso
		AddBox(Head, FVector(4, 0, 11), FVector(14, 14, 5), BoneD, 0.75f);                      // la mandibola
		for (int32 t = 0; t < 6; ++t) { AddBox(Head, FVector(10.6f, -5.f + t * 2.f, 14.5f), FVector(1.2f, 1.4f, 2.6f), BoneC * 1.1f, 0.5f); }   // i denti
		AddBox(Head, FVector(-1, 0, 37), FVector(23, 21, 4), Rust, 0.5f, 0.7f);                 // l'elmo arrugginito spaccato
		AddBox(Head, FVector(-3, 0, 31), FVector(19, 22, 10), Rust * 0.8f, 0.5f, 0.7f);
	}
	// il cappotto a brandelli e le costole di fuori, una cartucciera di ossa
	AddBox(Torso, FVector(12.4f, 0, 40), FVector(3, 26, 26), Hole, 0.9f);
	for (int32 r = 0; r < 4; ++r)
	{
		AddBox(Torso, FVector(13.4f, 0, 31.f + r * 6.f), FVector(1.5f, 22.f - r * 1.5f, 2.f), BoneC, 0.7f);
	}
	AddBox(Torso, FVector(13.6f, 0, 40), FVector(1.5f, 3, 26), BoneC, 0.7f);   // lo sterno
	AddBox(Torso, FVector(0, 0, 2), FVector(22, 34, 22), SkRag, 0.95f);
	for (int32 s = -1; s <= 1; s += 2) { AddBox(Torso, FVector(0, s * 20.f, 55), FVector(18, 14, 10), BoneD, 0.7f, 0.f, 0.f, FRotator(0, 0, s * 14.f)); }   // spalline d'osso
}

void AEyeTerraEnemy::ApplyFactionLook()
{
	if (bFactionLook || Torso == INDEX_NONE)
	{
		return;
	}
	bFactionLook = true;
	const int32 F = GetSoldierFaction();
	const FLinearColor C = EyeFaction::Color(F);
	const FLinearColor Dark = C * 0.18f;
	const FLinearColor Plate = F == 1 ? FLinearColor(0.75f, 0.7f, 0.58f) : (F == 2 ? FLinearColor(0.05f, 0.09f, 0.04f) : FLinearColor(0.04f, 0.035f, 0.035f));
	// la corazza: piastre sul petto e sulla schiena, spalline col colore della fazione
	AddBox(Torso, FVector(12.5f, 0, 40), FVector(6, 34, 30), Plate, 0.4f, 0.6f);
	AddBox(Torso, FVector(-12.5f, 0, 40), FVector(6, 34, 30), Plate, 0.4f, 0.6f);
	for (int32 s = -1; s <= 1; s += 2)
	{
		AddBox(Torso, FVector(0, s * 21.f, 54), FVector(22, 14, 9), C, 0.5f, 0.3f, 0.6f, FRotator(0, 0, s * 12.f));
	}
	// l'emblema: Seguaci un occhio rosso, Fedeli un sole d'oro, Fnord tre punti verdi
	if (F == 0)
	{
		AddBox(Torso, FVector(15.8f, 0, 42), FVector(2, 12, 8), FLinearColor(0.8f, 0.75f, 0.7f), 0.5f, 0.f, 0.5f, FRotator::ZeroRotator, TEXT("Sphere"));
		AddBox(Torso, FVector(16.6f, 0, 42), FVector(2, 5, 5), C, 0.4f, 0.f, 8.f, FRotator::ZeroRotator, TEXT("Sphere"));
	}
	else if (F == 1)
	{
		AddBox(Torso, FVector(15.8f, 0, 42), FVector(2, 11, 11), C, 0.3f, 0.8f, 3.f, FRotator(0, 0, 45));
		AddBox(Torso, FVector(16.2f, 0, 42), FVector(2, 11, 11), C, 0.3f, 0.8f, 3.f);
	}
	else
	{
		for (int32 k = 0; k < 3; ++k) { AddBox(Torso, FVector(15.8f, -7.f + k * 7.f, 42.f + (k == 1 ? 5.f : 0.f)), FVector(2, 4, 4), C, 0.4f, 0.f, 6.f, FRotator::ZeroRotator, TEXT("Sphere")); }
	}
	// l'elmo con la visiera che brilla
	if (Head != INDEX_NONE)
	{
		AddBox(Head, FVector(0, 0, 28), FVector(22, 20, 16), Plate, 0.4f, 0.6f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
		AddBox(Head, FVector(9.5f, 0, 24), FVector(4, 16, 5), C, 0.2f, 0.f, 10.f);
		if (F == 2)
		{
			// i Fnord: antenne
			for (int32 s = -1; s <= 1; s += 2) { AddBox(Head, FVector(2, s * 6.f, 42), FVector(2, 2, 22), Dark, 0.6f, 0.f, 0.f, FRotator(0, 0, s * 20.f), TEXT("Cylinder")); }
		}
		else if (F == 1)
		{
			AddBox(Head, FVector(-4, 0, 36), FVector(6, 4, 14), C, 0.4f, 0.8f, 1.f);   // la cresta
		}
	}
}

FVector AEyeTerraEnemy::GetHeadLocation() const
{
	if (Head != INDEX_NONE && !Parts[Head].bDetached)
	{
		return Parts[Head].Pivot->GetComponentLocation() + FVector(0, 0, 20);
	}
	return GetCenter();
}

FVector AEyeTerraEnemy::GetCenter() const
{
	return Torso != INDEX_NONE ? Parts[Torso].Pivot->GetComponentLocation() + FVector(0, 0, 25) : GetActorLocation();
}

// ----------------------------------------------------------------------
// Danni, pezzi, sangue
// ----------------------------------------------------------------------
void AEyeTerraEnemy::BleedFX(const FVector& Point, const FVector& Dir, int32 Count)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (!FX)
	{
		return;
	}
	if (Kind == EEyeEnemyKind::Spider)
	{
		FX->Sparks(Point, -Dir, Count / 2 + 3, FLinearColor(0.45f, 1.f, 0.4f), 1200.f);
		FX->Blood(Point, Dir + FVector(0, 0, 0.3f), Count, 600.f, 0.5f, true);
	}
	else if (IsCelestial())
	{
		FX->LightShards(Point, Count / 2 + 2, FLinearColor(0.8f, 0.9f, 1.f), 700.f);
	}
	else
	{
		FX->Blood(Point, Dir + FVector(0, 0, 0.25f), Count, 750.f, 0.45f);
		FX->Blood(Point, -Dir + FVector(0, 0, 0.5f), Count / 3, 300.f, 0.7f);
	}
}

float AEyeTerraEnemy::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser)
{
	if (Damage <= 0.f)
	{
		return 0.f;
	}
	if (EyeImpact::Now().Hit == EyeImpact::Mend) { return 0.f; }
	if (AEyeSurvivor* Hunter = Cast<AEyeSurvivor>(DamageCauser)) { Damage *= FEyeClassWork::Hit(Hunter, this, Damage); }   // (Claude di Simo) i segnati e le doti delle classi
	// in rete: chi entra spedisce il colpo a chi ospita; chi ospita lo applica e lo fa ripetere a tutti
	if (EyeNet::ForwardHit(this, Damage, Event, DamageCauser)) { return Damage; }
	if (HasAuthority() && EyeNet::IsNet(this)) { Multicast_Hit(EyeNet::MakeHit(this, Damage, Event, DamageCauser)); }
	if (DamageCauser) { LastHitBy = DamageCauser; }
	// (Claude di Simo) chi ha sparato sente che cosa ha fatto: colpito, arto strappato, ucciso (AEyeSurvivor::HitFeel)
	struct FTell
	{
		AEyeTerraEnemy* E; AEyeSurvivor* By; float D; uint8 Blow; bool bWas; int32 Off;
		static int32 Gone(const AEyeTerraEnemy* X) { int32 N = 0; for (const FEyeBodyPart& Q : X->Parts) { N += Q.bDetached ? 1 : 0; } return N; }
		~FTell() { if (By && !bWas) { By->HitFeel(Blow, D, E->bDead ? 2 : Gone(E) > Off ? 1 : 0); } }
	} Tell{ this, Cast<AEyeSurvivor>(DamageCauser), Damage, EyeImpact::Now().Hit, bDead, FTell::Gone(this) };
	if (MateSlot >= 0 && !bDead) { return MateHurt(Damage, Event.IsOfType(FPointDamageEvent::ClassID) ? FVector(static_cast<const FPointDamageEvent&>(Event).ShotDirection).GetSafeNormal() : FVector::ZeroVector, DamageCauser); }
	if (IsWounded()) { return 0.f; }   // (Claude di Simo) su chi e' gia' a terra non si infierisce
	FVector Point = GetCenter();
	FVector Dir = FVector::ForwardVector;
	int32 PartIdx = INDEX_NONE;
	bool bExplosive = true;
	if (Event.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& P = static_cast<const FPointDamageEvent&>(Event);
		Dir = P.ShotDirection.GetSafeNormal();
		if (P.HitInfo.GetComponent())
		{
			if (const int32* Found = PartOfMesh.Find(P.HitInfo.GetComponent()))
			{
				PartIdx = *Found;
				Point = P.HitInfo.ImpactPoint;
				bExplosive = false;
			}
		}
		else
		{
			Point = P.HitInfo.ImpactPoint;
		}
	}
	if (DamageCauser && bExplosive)
	{
		Dir = (GetCenter() - Point).GetSafeNormal();
	}
	// (Claude di Simo) che colpo e' (Terra/EyeImpact): da qui in giu' lo leggono HitPart, Die, Detach
	const bool bKnown = EyeImpact::Now().Hit != EyeImpact::None;
	const EyeImpact::FNow Got = EyeImpact::Read(Damage, bExplosive && Event.IsOfType(FPointDamageEvent::ClassID));
	const EyeImpact::FStyle& Blow = EyeImpact::Style(Got.Hit);
	if (bExplosive && !Got.Dir.IsNearlyZero()) { Dir = Got.Dir.GetSafeNormal(); }
	EyeImpact::FScope Hold(Got.Hit, Got.Force, Dir);
	if (const AEyeSurvivor* By = Cast<AEyeSurvivor>(DamageCauser); By && EyePrizes::Has(this, By->GetFaction(), EyePrizes::Heart)) { Damage *= 1.2f; }   // il Cuore del Vulcano
	if (bKnown) { Damage *= (Kind == EEyeEnemyKind::Spider || GetSoldierFaction() == 2) ? Blow.Bug : Blow.Flesh; }
	if (MeltTime > 0.f) { Damage *= 1.3f; }   // l'acido ha sciolto la corazza
	if (RoleBlocks(Damage, Point, Dir, bExplosive))   // (Claude di Simo) lo scudo ferma il colpo, lo zaino del medico scoppia
	{
		if (HasAuthority()) { Alert(DamageCauser ? DamageCauser->GetActorLocation() : Point - Dir * 1000.f); }
		return Damage;
	}
	if (bExplosive)
	{
		// Esplosione / crollo: tutto il corpo
		if (Damage >= 130.f && !IsCelestial() && Blow.bGib)
		{
			if (!bDead) { Die(Dir, DamageCauser, 2); }
			Gib(Dir + FVector(0, 0, 0.6f), Damage * 6.f);
			return Damage;
		}
		// le esplosioni strappano braccia e gambe (piu' forte e', piu' pezzi)
		if (Damage >= 35.f && !IsCelestial())
		{
			TArray<int32> Can;
			for (int32 i = 0; i < Parts.Num(); ++i)
			{
				if (i != Torso && Parts[i].bDetachable && !Parts[i].bDetached && !Parts[i].bVital) { Can.Add(i); }
			}
			int32 Rip = FMath::Min(Can.Num(), FMath::RandRange(1, Damage >= 90.f ? 4 : 2));
			while (Rip-- > 0 && Can.Num())
			{
				const int32 k = FMath::RandRange(0, Can.Num() - 1);
				if (FMath::FRand() < 0.45f + Damage / 200.f) { Detach(Can[k], (Dir + FMath::VRand() * 0.5f).GetSafeNormal(), Damage); }
				Can.RemoveAtSwap(k);
			}
		}
		PartIdx = Torso;
		Point = GetCenter();
	}
	const bool bByPlayer = Cast<AEyeSurvivor>(DamageCauser) != nullptr;
	if (bByPlayer && Team == EyeTeam::Allies && !bDead)
	{
		Damage *= 0.25f;   // fuoco amico: fa poco male, si lamenta
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("civil_scream"), GetHeadLocation(), 0.7f, 1.2f, 3000.f); }
	}
	HitPart(PartIdx, Damage, Point, Dir, bExplosive);
	if (bKnown && bByPlayer) { Afflict(Got.Hit, Damage, DamageCauser); }
	if (!bDead)
	{
		if (bByPlayer && !IsHostileTo(Cast<AEyeSurvivor>(DamageCauser)) && Team != EyeTeam::Allies && Kind != EEyeEnemyKind::Mourner)
		{
			Provoke(DamageCauser->GetActorLocation());
		}
		if (AEyeTerraEnemy* By = Cast<AEyeTerraEnemy>(DamageCauser))
		{
			if (IsEnemyOf(By) || By->IsEnemyOf(this)) { Target = By; }
		}
		Alert(DamageCauser ? DamageCauser->GetActorLocation() : Point - Dir * 1000.f);
	}
	return Damage;
}

void AEyeTerraEnemy::HitPart(int32 PartIdx, float Damage, const FVector& Point, const FVector& Dir, bool bExplosive)
{
	if (PartIdx == INDEX_NONE || Parts[PartIdx].bDetached)
	{
		return;
	}
	FEyeBodyPart& P = Parts[PartIdx];
	const float D = Damage * P.DamageMul;
	P.HP -= D;
	// i cubetti saltano dove arriva il colpo
	for (USceneComponent* Ch : P.Pivot->GetAttachChildren())
	{
		if (UEyeBlockMesh* B = Cast<UEyeBlockMesh>(Ch)) { B->Blast(Point, FMath::Clamp(D * (bExplosive ? 0.25f : 0.12f), 4.f, 16.f), false); }
		// (Claude di Manu) anche il guscio realistico si apre: sotto ci sono i cubi (Core/EyeCarve.h); un corpo morto si consuma tutto
		else if (UStaticMeshComponent* Shell = Cast<UStaticMeshComponent>(Ch)) { EyeCarve::Hit(Shell, Point, FMath::Clamp(D * (bExplosive ? 0.25f : 0.12f), 3.5f, 14.f), bDead); }
	}
	BleedFX(Point, Dir, FMath::Clamp((int32)(D / 6.f), 4, 22));
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		const FName Snd = (Kind == EEyeEnemyKind::Spider) ? FName("impact_metal") : (IsCelestial() ? FName("glass_hit") : FName("impact_flesh"));
		S->Play(Snd, Point, 0.8f, FMath::FRandRange(0.85f, 1.15f), 4000.f);
	}
	FlinchTime = FMath::Max(FlinchTime, 0.18f);
	if (D >= 8.f) { HitHold = FMath::Max(HitHold, FMath::Clamp(D * 0.0009f, 0.015f, 0.11f)); }
	// (Claude di Simo) il busto va dalla parte dove spinge il colpo
	HitFront = FMath::Clamp(float(FVector::DotProduct(Dir, GetActorForwardVector())) * D * 0.05f, -1.f, 1.f);
	HitSide = FMath::Clamp(float(FVector::DotProduct(Dir, GetActorRightVector())) * D * 0.05f, -1.f, 1.f);
	if (Loose.Any())
	{
		const FVector LocalDir = GetActorRotation().UnrotateVector(Dir);
		const float Blow01 = FMath::Clamp(D * 0.03f, 0.1f, 0.8f);
		Alive.Hit(float(LocalDir.X), float(LocalDir.Y), Blow01);
		const uint8 Now = EyeImpact::Now().Hit;
		Alive.React(Now, float(LocalDir.Y), FMath::Clamp(D * 0.012f, 0.3f, 1.f));
		if (Now == EyeImpact::Holy && D >= 30.f) { FlinchTime = 0.7f; }          // stordito: non cammina e non spara
		else if (Now == EyeImpact::Blunt || Now == EyeImpact::Ion) { FlinchTime = 0.45f; }
		Loose.Hit(LocalDir, Blow01);
		if (!bDead && FMath::FRand() < 0.35f * Blow01) { if (UStaticMeshComponent* Off = Loose.Break()) { FlingOne(Off, Point, Dir, D); } }   // un cavo, un'antenna, una piuma volano via
	}
	// (Claude di Simo) LA SPINTA: ogni colpo ha la sua. I pallini dello stesso sparo non si sommano (Shove), ma insieme buttano a terra
	{
		const EyeImpact::FNow& N = EyeImpact::Now();
		const EyeImpact::FStyle& Blow = EyeImpact::Style(N.Hit);
		const float Mass = BodyMass();
		HitSum += D;
		if (bDead) { EyeImpact::Shove(Vel, EyeImpact::Launch(N, Dir, Point.X, Mass * 0.6f)); Bounces = 0; }
		else
		{
			const bool bKnock = Blow.Down > 0.f && HitSum >= 45.f && Mass >= 0.7f && KnockRest <= 0.f && !bCrawling && !IsCelestial();
			FVector Push = EyeImpact::Launch(N, Dir, Point.X, Mass * Blow.Stagger * (bKnock ? 1.f : FMath::Clamp(HitSum / 60.f, 0.25f, 1.f)));
			if (!bKnock) { Push.Z = 0.f; }
			EyeImpact::Shove(Vel, Push);
			if (bKnock)
			{
				DownTime = FMath::Max(DownTime, Blow.Down);
				KnockRest = 5.f;
				SetFall(Dir);
			}
		}
		const double Clock = GetWorld()->GetTimeSeconds();
		if (Blow.Sound && Clock - ThumpAt > 0.12)
		{
			ThumpAt = Clock;
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(Blow.Sound, Point, 0.9f, FMath::FRandRange(0.94f, 1.06f), 6000.f); }
		}
	}

	if (!P.bVital || PartIdx == Torso)
	{
		Health -= (PartIdx == Torso) ? D : D * 0.35f;
	}
	AActor* Player = LastHitBy.Get();   // il merito a chi ha colpito (in rete: anche a chi e' entrato)
	// (Claude di Manu) colpito: si gira verso chi spara e cerca subito un riparo
	if (Player && !bDead && Team != EyeTeam::Allies && IsHuman() && bArmed)
	{
		if (!bAlerted) { Alert(Player->GetActorLocation()); }
		CoverTimer = FMath::Min(CoverTimer, 0.25f);
	}
	// (Claude di Manu) il gioco e' violento: coi corpi veri un colpo di fucile su braccio, gamba o testa li fa saltare
	// (Claude di Simo) in due tempi: prima salta il guscio, poi l'arto. Un colpo forte in testa resta mortale subito
	if (bModelBody && (IsHuman() || IsDaisy()))
	{
		const bool bShelled = (D >= 12.f || P.HP <= 0.f) && !(PartIdx == Head && D >= 40.f) && BreakShell(PartIdx, Dir, D);
		if (bShelled && PartIdx != Torso) { P.HP = FMath::Max(P.HP, 6.f); }
		else if (P.bDetachable && PartIdx != Torso && D >= 18.f) { P.HP = 0.f; }
	}
	if (P.HP <= 0.f)
	{
		if (P.bDetachable)
		{
			Detach(PartIdx, Dir, D);
		}
		if (P.bVital && !bDead)
		{
			const int32 Style = (PartIdx == Head || PartIdx == Eye) ? 1 : 0;
			Die(Dir, Player, Style);
			if (bDead && PartIdx == Torso && D > 90.f && !IsCelestial())
			{
				Gib(Dir, D * 8.f);
			}
		}
	}
	if (!bDead && Health <= 0.f)
	{
		Die(Dir, Player, 0);
	}
}

/** (Claude di Manu) Chi perde le gambe CADE: conta anche lo stinco (prima, saltato solo quello, restava in piedi sul moncone). */
void AEyeTerraEnemy::CheckLegs()
{
	if (bDead || Legs.Num() == 0 || IsCelestial() || (HeldTime > 0.f && bHeldUp)) { return; }   // chi e' tenuto su da qualcuno non cade
	int32 Left = 0;
	for (const int32 L : Legs)
	{
		bool bGood = !Parts[L].bDetached;
		for (int32 c = 0; c < Parts.Num() && bGood; ++c) { bGood = !(Parts[c].Parent == L && Parts[c].bLeg && Parts[c].bDetached); }
		Left += bGood ? 1 : 0;
	}
	if (Kind == EEyeEnemyKind::Spider) { if (Left <= Legs.Num() / 2) { DownTime = 1.e6f; } return; }   // il ragno con mezze zampe non si rialza piu'
	if (Left < 2 && !bCrawling) { bCrawling = true; DownTime = 0.f; }
}

void AEyeTerraEnemy::Detach(int32 PartIdx, const FVector& Dir, float Force)
{
	FEyeBodyPart& P = Parts[PartIdx];
	if (P.bDetached)
	{
		return;
	}
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	// stacca anche i figli
	TArray<int32> Stack = { PartIdx };
	while (Stack.Num())
	{
		const int32 I = Stack.Pop();
		FEyeBodyPart& Q = Parts[I];
		if (Q.bDetached && I != PartIdx)
		{
			continue;
		}
		Q.bDetached = true;
		FlingModels(I, Dir, Force);
		// (Claude di Simo) braccia, falci, zampe e ali di Fedeli e Fnord stanno sul busto: vanno via col pezzo che le comanda
		if (bModelBody && IsHuman())
		{
			const int32 Species = EyeTeam::IsFaction(Team) ? GetSoldierFaction() : 3;
			const bool bLeft = Q.Name == TEXT("arm_l") || Q.Name == TEXT("leg_l");
			TArray<USceneComponent*> Off;
			if (Q.Name == TEXT("arm_l") || Q.Name == TEXT("arm_r")) { SideModels(bLeft ? 0 : 1, Off); }
			else if (Species == 1 && (Q.Name == TEXT("leg_l") || Q.Name == TEXT("leg_r"))) { for (int32 w = 2 + (bLeft ? 1 : 0); w < ModelWings.Num(); w += 2) { Off.Add(ModelWings[w].Get()); } }
			else if (Species == 2 && (Q.Name == TEXT("leg_l") || Q.Name == TEXT("leg_r"))) { for (int32 k = 0; k < 3; ++k) { const int32 L = k + (bLeft ? 0 : 3); if (ModelLegs.IsValidIndex(L)) { Off.Add(ModelLegs[L].Get()); } } }
			for (USceneComponent* C : Off) { if (C && !C->IsUsingAbsoluteLocation()) { FlingOne(C, C->GetComponentLocation(), Dir, Force); } }
		}
		// i cubetti del pezzo spariscono (volano via come pezzi)
		for (USceneComponent* Ch : Q.Pivot->GetAttachChildren())
		{
			if (UEyeBlockMesh* B = Cast<UEyeBlockMesh>(Ch)) { B->SetVisibility(false); }
		}
		for (UStaticMeshComponent* M : Q.Meshes)
		{
			if (!M->GetVisibleFlag())
			{
				continue;
			}
			if (FX)
			{
				const FTransform At = EyeBlocks::Where(M);
				const FVector Size = At.GetScale3D() * 100.f;
				const FVector4 CPD(M->GetCustomPrimitiveData().Data.Num() >= 3 ? M->GetCustomPrimitiveData().Data[0] : 0.f,
					M->GetCustomPrimitiveData().Data.Num() >= 3 ? M->GetCustomPrimitiveData().Data[1] : 0.f,
					M->GetCustomPrimitiveData().Data.Num() >= 3 ? M->GetCustomPrimitiveData().Data[2] : 0.f, 0.f);
				FLinearColor C(CPD.X, CPD.Y, CPD.Z);
				const FVector V = Dir * FMath::Clamp(Force * 6.f, 200.f, 900.f) + FVector(0, 0, FMath::FRandRange(250.f, 600.f)) + FMath::VRand() * 150.f;
				if (!(bModelBody && (!IsHuman() || HasFlower())) && (Size.GetMax() < 60.f || !IsCelestial()))   // (Claude di Simo) del ragno robot volano i modelli veri
				{
					FX->Gib(At.GetLocation(), V, Size, C, At.GetRotation(), IsCelestial() ? 6.f : 40.f);
				}
			}
			M->SetVisibility(false);
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			EyeBlocks::Sleep(M);
		}
		for (int32 c = 0; c < Parts.Num(); ++c)
		{
			if (Parts[c].Parent == I) { Stack.Add(c); }
		}
	}
	if (HasAuthority()) { CheckLegs(); }
	// Il moncone spruzza
	if (!IsCelestial())
	{
		FEyeBleeder B;
		B.At = (P.Parent != INDEX_NONE) ? Parts[P.Parent].Pivot : Body.Get();
		B.Time = 2.5f;
		B.bDark = Kind == EEyeEnemyKind::Spider;
		Bleeders.Add(B);
	}
	if (FX)
	{
		const FVector Where = P.Pivot->GetComponentLocation();
		BleedFX(Where, Dir, 22);
		if (PartIdx == Head && HasFlower())
		{
			FX->Petals(Where + FVector(0, 0, 25), 26, PetalColor());
			FX->Blood(Where, FVector(0, 0, 1), 40, 900.f, 0.8f);
		}
		else if (PartIdx == Head && IsHuman())
		{
			FX->Blood(Where, FVector(0, 0, 1), 60, 1100.f, 0.6f);
			FX->Debris(Where, FLinearColor(0.3f, 0.02f, 0.02f), 8, FVector(0, 0, 300.f), 400.f, 6.f);
		}
	}
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		S->Play(Kind == EEyeEnemyKind::Spider ? FName("metal_break") : FName("gore"), P.Pivot->GetComponentLocation(), 1.f, FMath::FRandRange(0.85f, 1.1f), 5000.f);
	}
	if (P.bArm && Weapon != INDEX_NONE && !Parts[Weapon].bDetached)
	{
		// senza un braccio il fucile cade
		Detach(Weapon, Dir, 100.f);
	}
}

void AEyeTerraEnemy::Gib(const FVector& Dir, float Force)
{
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		if (!Parts[i].bDetached && i != Torso)
		{
			Detach(i, (Dir + FMath::VRand() * 0.6f).GetSafeNormal(), Force * 0.15f);
		}
	}
	// anche il busto va in pezzi
	if (Torso != INDEX_NONE && !Parts[Torso].bDetached)
	{
		Parts[Torso].bDetachable = true;
		Detach(Torso, Dir, Force * 0.15f);
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		const FVector C = GetCenter();
		if (Kind == EEyeEnemyKind::Spider)
		{
			FX->Sparks(C, FVector::UpVector, 40, FLinearColor(0.45f, 1.f, 0.4f), 1800.f);
			FX->Debris(C, FLinearColor(0.05f, 0.42f, 0.14f), 20, Dir * 400.f, 700.f, 14.f);
		}
		else
		{
			FX->Blood(C, Dir + FVector(0, 0, 0.5f), 90, 1100.f, 0.9f);
			FX->Debris(C, FLinearColor(0.25f, 0.02f, 0.02f), 16, Dir * 300.f, 600.f, 10.f);
		}
	}
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		S->Play(TEXT("gib"), GetCenter(), 1.f, FMath::FRandRange(0.85f, 1.05f), 6000.f);
	}
	SetLifeSpan(20.f);
}

/** Quanto si fa spostare: 1 = un uomo. */
float AEyeTerraEnemy::BodyMass() const
{
	if (IsCelestial()) { return 0.1f; }
	return Kind == EEyeEnemyKind::Brute ? 0.55f : (Kind == EEyeEnemyKind::Spider ? 0.85f : 1.f);
}

/** Da che parte cade: colpito davanti finisce di schiena, colpito alle spalle in avanti. */
void AEyeTerraEnemy::SetFall(const FVector& Dir)
{
	FallDir = Dir.GetSafeNormal2D();
	if (FallDir.IsNearlyZero()) { FallDir = -GetActorForwardVector(); }
	bFallBack = Kind != EEyeEnemyKind::Spider && FVector::DotProduct(FallDir, FRotator(0.f, Yaw, 0.f).Vector()) < 0.f;
}

/** Quello che il colpo lascia sul corpo: fiamme, scosse, acido che scioglie, vuoto che se lo mangia. */
void AEyeTerraEnemy::DeadFx(float Dt)
{
	EyeImpact::Smoulder(this, DeadHit, GetCenter(), DeadTime, Dt);
	const float Left = EyeImpact::Left(DeadHit, DeadTime);
	if (Left < 1.f) { SetActorScale3D(FVector(DeadScale * Left)); }
}

void AEyeTerraEnemy::Die(const FVector& Dir, AActor* Killer, int32 Style)
{
	if (bDead)
	{
		return;
	}
	if (MateSlot >= 0) { MateFall(Dir); return; }   // (Claude di Simo) un compagno con un nome non muore
	OfficerDown();
	if (FallWounded(Dir, Style)) { return; }        // un soldato della tua parte, vicino a te: a volte resta a terra e si puo' salvare
	bDead = true;
	if (AEyeSurvivor* Hunter = Cast<AEyeSurvivor>(Killer)) { FEyeClassWork::Killed(Hunter, GetCenter()); }   // (Claude di Simo) la covata, il rattoppo
	EyeMates::OnKill(Cast<AEyeTerraEnemy>(Killer));
    if (auto* Ship=Cast<AEyeSpacePirateShip>(GetOwner()); Ship && !Ship->IsFriendly())
    { Ship->OnCrewDied(nullptr,Killer); }
	DeadTime = 0.f;
	SetFall(Dir);
	DeadScale = GetActorScale3D().X;
	if (const EyeImpact::FNow& N = EyeImpact::Now(); Style != 3 && N.Hit != EyeImpact::None && !IsCelestial())
	{
		// (Claude di Simo) non piu' un sacco di patate: vola via come vuole il colpo che l'ha ucciso
		const float Mass = BodyMass();
		EyeImpact::Shove(Vel, EyeImpact::Launch(N, Dir, GetActorLocation().X, Mass));
		DeadHit = N.Hit;
		AirSpin = EyeImpact::Style(N.Hit).Spin * N.Force * Mass * FMath::FRandRange(0.7f, 1.2f);
		Bounces = 0;
		DeckVel = Vel;
	}
	StartDeath(Style);
	UEyeSfx* S = UEyeSfx::Get(this);
	if (S)
	{
		const FName Snd = (Kind == EEyeEnemyKind::Spider) ? FName("spider_death") : (IsCelestial() ? FName("celestial_death") : (IsHuman() ? FName("human_death") : FName("daisy_death")));
		S->Play(Snd, GetCenter(), 1.f, FMath::FRandRange(0.9f, 1.1f), IsCelestial() ? 40000.f : 6000.f);
	}
	if (AEyeSurvivor* P = Cast<AEyeSurvivor>(Killer))
	{
		static const int32 Points[] = { 0, 100, 120, 150, 1500, 130, 250, 0, 0, 1200, 1400 };
		const int32 Pts = Points[FMath::Clamp((int32)Kind, 0, (int32)UE_ARRAY_COUNT(Points) - 1)];
		FString How;
		if (Style == 1) { How = TEXT("COLPO ALLA TESTA"); }
		if (Style == 2) { How = TEXT("A PEZZI"); }
		if (Style == 3) { How = TEXT("GIUSTIZIATO"); }
		const bool bInnocent = Kind == EEyeEnemyKind::Mourner || ((Kind == EEyeEnemyKind::Civilian || Kind == EEyeEnemyKind::Trader) && !bHostileToPlayer);
		P->AddKill(Pts * (Style ? 2 : 1), How, bInnocent);
	}
	// Chi muore lascia qualcosa
	if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this))
	{
		using namespace EyeItems;
		const FVector At = GetActorLocation() + FVector(0, 0, 30);
		const FVector Side = FVector(FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(-60.f, 60.f), 0.f);
		switch (Kind)
		{
		case EEyeEnemyKind::Raider: D->SpawnPickup(At, FMath::RandBool() ? 2 : 0); if (FMath::FRand() < 0.5f) { D->SpawnItem(At + Side, Teeth, FMath::RandRange(2, 6)); } break;
		case EEyeEnemyKind::Cutter: D->SpawnPickup(At, FMath::RandRange(0, 3) == 0 ? 3 : 1); break;
		case EEyeEnemyKind::Spider: if (FMath::FRand() < 0.5f) { D->SpawnPickup(At, 1); } D->SpawnItem(At + Side, EyeItems::Gold, FMath::RandRange(1, 2)); break;
		case EEyeEnemyKind::Bandit: D->SpawnPickup(At, FMath::RandBool() ? 2 : 0); D->SpawnItem(At + Side, Teeth, FMath::RandRange(4, 14)); if (FMath::FRand() < 0.4f) { D->SpawnItem(At - Side, Powder, 2); } break;
		case EEyeEnemyKind::Brute: D->SpawnPickup(At, 1); D->SpawnItem(At + Side, Teeth, FMath::RandRange(10, 25)); D->SpawnItem(At - Side, Scrap, FMath::RandRange(3, 6)); break;
		case EEyeEnemyKind::Civilian: case EEyeEnemyKind::Trader: D->SpawnItem(At + Side, Teeth, FMath::RandRange(1, 8)); break;
		case EEyeEnemyKind::Celestial: D->SpawnPickup(At, 4); D->SpawnPickup(At + FVector(60, 0, 0), 3); D->SpawnItem(At + Side, Crystals, FMath::RandRange(3, 5)); D->SpawnItem(At - Side, EyeItems::Gold, FMath::RandRange(2, 4)); break;
		case EEyeEnemyKind::Seraph: case EEyeEnemyKind::Wheel: D->SpawnPickup(At, 4); D->SpawnItem(At + Side, Crystals, FMath::RandRange(2, 4)); D->SpawnItem(At - Side, EyeItems::Gold, FMath::RandRange(1, 3)); break;
		default: break;
		}
		// LA CACCIA: le bestie (non le macchine, non le persone) lasciano carne da cuocere (fuoco, cucina della nave);
		// sugli altri pianeti sempre, su Terra spesso
		const bool bBeast = Kind == EEyeEnemyKind::Spider || Kind == EEyeEnemyKind::Cutter || Kind == EEyeEnemyKind::Seraph || Kind == EEyeEnemyKind::Celestial;
		if (bBeast)
		{
			const bool bAlien = EyeTerra::PlanetAtWorld(At.X) != 0;
			if (bAlien || FMath::FRand() < 0.6f) { D->SpawnItem(At + FVector(0, 0, 20), Spores, bAlien ? FMath::RandRange(1, 3) : 1); }
		}
	}
	if (AEyeTerraPlaces* Pl = AEyeTerraPlaces::Get(this))
	{
		Pl->OnNpcDied(this, Killer);
	}
	if (PlaceId >= EyeAncients::Tag && PlaceId < EyeAncients::Tag + 1000) { if (AEyeWar* War = AEyeWar::Get(this)) { War->AncientDown((int32)(PlaceId - EyeAncients::Tag), Killer, GetCenter()); } }   // (Claude di Manu)
	if (IsCelestial())
	{
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FX->LightShards(GetCenter(), 120, FLinearColor(0.85f, 0.9f, 1.f), 2200.f);
			FX->Flash(GetCenter(), FLinearColor(0.8f, 0.9f, 1.f), 3000000.f, 20000.f, 1.5f);
		}
		AEyeSurvivor::Shake(this, GetCenter(), 1.f, 8000.f);
	}
	if (Glow) { Glow->SetIntensity(0.f); }
	if (IsCelestial())
	{
		// (Claude di Manu) prima attraversava il terreno e dopo sei secondi spariva: adesso precipita e resta (FallFromSky)
		SkyFall = 1;
		SkyVel = Vel * 0.5f + FallDir * 350.f;
		FBox B(ForceInit);
		for (const FEyeBodyPart& P : Parts) { if (P.bDetached || !P.Pivot) { continue; } for (USceneComponent* Ch : P.Pivot->GetAttachChildren()) { if (const UPrimitiveComponent* M = Cast<UPrimitiveComponent>(Ch); M && M->IsVisible()) { B += M->Bounds.GetBox(); } } }
		if (B.IsValid) { SkyLow = FMath::Clamp(float(GetActorLocation().Z - B.Min.Z), 80.f, 900.f); }
		SetLifeSpan(900.f);
	}
	else { SetLifeSpan(90.f); }
}

// (Claude di Manu) L'ANGELO ABBATTUTO: si rovescia, precipita sempre piu' forte lasciando una scia, e dove arriva fa un cratere vero
// (blocchi tolti da chi ospita: li vedono tutti). Il corpo resta nel buco, fumante; se ne tengono dodici, poi va via il piu' vecchio.
void AEyeTerraEnemy::FallFromSky(float Dt)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const FVector P = GetActorLocation();
	if (SkyFall == 2)
	{
		// a terra: qualche filo di fumo, poi non pesa piu' niente
		SkyRest += Dt;
		if (FX && SkyRest < 40.f && FMath::FRand() < Dt * 1.6f) { FX->Smoke(P + FMath::VRand() * 90.f, 1, 170.f, FLinearColor(0.07f, 0.065f, 0.06f), 5.f, 110.f); }
		if (SkyRest > 40.f) { SetActorTickEnabled(false); }
		return;
	}
	if (SkyFall == 0) { SkyFall = 1; }
	SkyVel.Z = FMath::Max(SkyVel.Z - 1500.f * Dt, -5200.);
	SkyTurn.Pitch = FMath::Max(SkyTurn.Pitch - 48.f * Dt, -68.f);
	SkyTurn.Roll = FMath::Min(SkyTurn.Roll + 26.f * Dt, 38.f);
	if (FX && FMath::FRand() < Dt * 22.f)
	{
		FX->Smoke(P, 1, 230.f, FLinearColor(0.1f, 0.09f, 0.08f), 2.5f, 0.f);
		FX->Sparks(P, FVector::UpVector, 3, FLinearColor(1.f, 0.75f, 0.35f), 700.f);
	}
	const FVector Step = SkyVel * Dt;
	FIntVector V;
	FVector H, N;
	float D = 0.f;
	if (!W || !W->IsGeneratedAt(P) || P.Z < -2000.f)
	{
		SetActorLocation(P + Step);
		if (DeadTime > 20.f && HasAuthority()) { Destroy(); }   // il mondo sotto non c'e': nello spazio, o lontanissimo
		return;
	}
	if (!W->Raycast(P, Step.GetSafeNormal(), Step.Size() + SkyLow * 0.5f, V, H, N, D)) { SetActorLocation(P + Step); return; }
	// L'IMPATTO: un cratere largo e non troppo fondo (il centro dello scavo sta sopra il suolo)
	const float R = Kind == EEyeEnemyKind::Celestial ? 820.f : (Kind == EEyeEnemyKind::Wheel ? 560.f : 520.f);
	const FVector C = H + FVector(0.f, 0.f, R * 0.42f);
	if (HasAuthority()) { W->Carve(C, R, true, 60); }
	FVector Floor = H - FVector(0.f, 0.f, R * 0.55f);
	if (HasAuthority() && W->Raycast(H + FVector(0.f, 0.f, 60.f), FVector(0.f, 0.f, -1.f), R * 1.5f, V, H, N, D)) { Floor = H; }
	SetActorLocation(FVector(Floor.X, Floor.Y, Floor.Z + SkyLow * 0.38f));
	SkyFall = 2;
	SkyVel = FVector::ZeroVector;
	Vel = FVector::ZeroVector;
	if (FX)
	{
		FX->Fireball(C, R * 0.7f);
		FX->Flash(C, FLinearColor(1.f, 0.85f, 0.55f), 40.f, 9000.f, 0.5f);
		FX->LightShards(C, 60, FLinearColor(1.f, 0.88f, 0.6f), 1800.f);
		FX->Smoke(C, 10, R * 0.9f, FLinearColor(0.12f, 0.11f, 0.1f), 7.f, 130.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("explosion_near"), C, 1.f, 0.6f, 30000.f); }
	AEyeSurvivor::Shake(this, C, 0.9f, 7000.f);
	SetPartsCollision(false);   // un corpo a terra non ferma i colpi
	if (HasAuthority())
	{
		static TArray<TWeakObjectPtr<AEyeTerraEnemy>> Fallen;
		Fallen.RemoveAll([](const TWeakObjectPtr<AEyeTerraEnemy>& E) { return !E.IsValid(); });
		Fallen.Add(this);
		if (Fallen.Num() > 12) { if (AEyeTerraEnemy* Old = Fallen[0].Get()) { Old->Destroy(); } Fallen.RemoveAt(0); }
	}
}

void AEyeTerraEnemy::Kicked(const FVector& Dir, AActor* By)
{
	if (EyeNet::ForwardCommand(this, 1, 0.f, By, Dir)) { return; }
	if (HasAuthority() && EyeNet::IsNet(this)) { Multicast_Hit(EyeNet::MakeCommand(this, 1, 0.f, By, Dir)); }
	if (bDead || IsCelestial())
	{
		return;
	}
	Vel += Dir * 900.f + FVector(0, 0, 350.f);
	DownTime = (Kind == EEyeEnemyKind::Spider) ? 2.f : 3.5f;
	SetFall(Dir);
	BleedFX(GetCenter(), Dir, 6);
	Alert(By ? By->GetActorLocation() : GetActorLocation());
}

void AEyeTerraEnemy::Execute(AActor* By)
{
	if (EyeNet::ForwardCommand(this, 2, 0.f, By)) { return; }
	if (HasAuthority() && EyeNet::IsNet(this)) { Multicast_Hit(EyeNet::MakeCommand(this, 2, 0.f, By)); }
	if (bDead)
	{
		return;
	}
	const FVector Down(0, 0, -1);
	if (Head != INDEX_NONE && !IsCelestial())
	{
		Parts[Head].bDetachable = true;
		Detach(Head, FVector(0, 0, 1), 200.f);
	}
	Die(Down, By, 3);
}

void AEyeTerraEnemy::Alert(const FVector& Where)
{
	if (bDead)
	{
		return;
	}
	LastSeen = Where;
	if (Kind == EEyeEnemyKind::Mourner)
	{
		// le margherite dolenti scappano piangendo
		if (!bAlerted)
		{
			bAlerted = true;
			StateTime = 0.f;
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("daisy_wail"), GetHeadLocation(), 0.9f, FMath::FRandRange(0.9f, 1.1f), 6000.f); }
		}
		return;
	}
	if (!bAlerted)
	{
		bAlerted = true;
		StateTime = 0.f;
		if (UEyeSfx* S = UEyeSfx::Get(this))
		{
			const FName Snd = (Kind == EEyeEnemyKind::Spider) ? FName("spider_screech") : (IsCelestial() ? FName("celestial_choir") : (IsHuman() ? (Team == EyeTeam::Bandits ? FName("bandit_shout") : FName("civil_scream")) : FName("raider_shout")));
			S->Play(Snd, GetHeadLocation(), 1.f, FMath::FRandRange(0.9f, 1.1f), IsCelestial() ? 30000.f : 7000.f);
		}
		// (Claude di Manu) CHIAMA I COMPAGNI: chi vede il nemico lo grida, e i suoi li' vicino si girano e vengono
		if (!bCallingMates && (IsHuman() || IsSkull()) && bArmed && Team != EyeTeam::Civilians && Team != EyeTeam::Allies)
		{
			bCallingMates = true;
			const FVector Me = GetActorLocation();
			int32 Called = 0;
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It && Called < 8; ++It)
			{
				AEyeTerraEnemy* O = *It;
				if (O == this || O->bDead || O->bAlerted || O->Team != Team || O->bRogue != bRogue) { continue; }
				if (FVector::DistSquared(O->GetActorLocation(), Me) > 2800.f * 2800.f) { continue; }
				O->Alert(Where);
				++Called;
			}
			bCallingMates = false;
		}
	}
}

bool AEyeTerraEnemy::bCallingMates = false;

// (Claude di Manu) LA GRANATA DEI SOLDATI: se ti nascondi dietro un muro, te la tirano dove ti hanno visto l'ultima volta.
// Vola ad arco (si vede), si posa lampeggiando rossa e dopo un attimo scoppia: c'e' il tempo per scappare.
void AEyeTerraEnemy::ThrowGrenade(const FVector& At)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W || bDead) { return; }
	const FVector From = GetHeadLocation() + FRotator(0.f, Yaw, 0.f).Vector() * 40.f;
	FVector To = At;
	if (W->IsGeneratedAt(To)) { To.Z = W->GroundZ(To) + 15.f; }
	const float Fly = FMath::Clamp(FVector::Dist2D(From, To) / 1000.f, 0.7f, 1.8f);
	const FVector V = (To - From) / Fly + FVector(0.f, 0.f, 0.5f * 980.f * Fly);
	UE_LOG(LogTemp, Display, TEXT("EyeAI: granata lanciata a %.0f m"), FVector::Dist2D(From, To) / 100.f);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FEyeParticle P;
		P.Pos = From;
		P.Vel = V;
		P.Size = FVector(16.f);
		P.Life = P.MaxLife = Fly;
		P.Gravity = 980.f;
		P.Color = FLinearColor(0.08f, 0.09f, 0.06f);
		P.Emissive = 0.f;
		P.Spin = FVector(6.f, 3.f, 0.f);
		FX->Spawn(P, true);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("swing"), From, 0.8f, 1.3f, 2500.f); S->Play(TEXT("bandit_shout"), GetHeadLocation(), 0.8f, 1.25f, 5000.f); }
	TWeakObjectPtr<AEyeTerraEnemy> WeakMe(this);
	TWeakObjectPtr<AEyeVoxelWorld> WeakW(W);
	FTimerHandle H1, H2;
	// posata: lampeggia
	GetWorldTimerManager().SetTimer(H1, FTimerDelegate::CreateLambda([WeakMe, To]()
	{
		if (!WeakMe.IsValid()) { return; }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(WeakMe.Get())) { for (int32 k = 0; k < 3; ++k) { FX->Flash(To + FVector(0, 0, 10.f), FLinearColor(1.f, 0.05f, 0.02f), 6.f, 350.f, 0.15f); } }
	}), Fly, false);
	// e scoppia
	GetWorldTimerManager().SetTimer(H2, FTimerDelegate::CreateLambda([WeakMe, WeakW, To]()
	{
		if (!WeakW.IsValid()) { return; }
		WeakW->Detonate(To + FVector(0, 0, 20.f), 240.f, 55.f, WeakMe.IsValid() ? (AActor*)WeakMe.Get() : nullptr);
	}), Fly + 0.9f, false);
}

// ----------------------------------------------------------------------
// Comportamento
// ----------------------------------------------------------------------
namespace
{
	FVector EyeOf(const AActor* A)
	{
		if (const AEyeSurvivor* S = Cast<AEyeSurvivor>(A)) { return S->GetEye(); }
		if (const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(A)) { return E->GetCenter() + FVector(0, 0, 40); }
		return A ? A->GetActorLocation() : FVector::ZeroVector;
	}
	bool IsGone(const AActor* A)
	{
		if (!A) { return true; }
		if (const AEyeSurvivor* S = Cast<AEyeSurvivor>(A)) { return S->IsDead(); }
		if (const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(A)) { return E->IsDead(); }
		if (const AEyeVehicle* V = Cast<AEyeVehicle>(A)) { return V->IsWrecked(); }
		return false;
	}
}

bool AEyeTerraEnemy::CanSee(AActor* At) const
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!At || !W || IsGone(At))
	{
		return false;
	}
	// l'INFILTRATO con la mimetica accesa: lo vedi solo a due passi
	if (const AEyeSurvivor* S = Cast<AEyeSurvivor>(At))
	{
		if (S->IsCloaked() && FVector::Dist(S->GetActorLocation(), GetActorLocation()) > 350.f) { return false; }
	}
	return W->LineOfSight(GetHeadLocation(), EyeOf(At));
}

/** (Claude di Simo) LE DOTI DEI SOLDATI: una per classe, piu' deboli di quelle dei giocatori. Usano solo cose che viaggiano gia' in rete. */
void AEyeTerraEnemy::ClassSkill(float Dt, AActor* T, bool bSee, float Dist)
{
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	const int32 F = GetSoldierFaction();
	if (!D || !T || F < 0 || F > 2 || !HasAuthority()) { return; }
	SkillWait -= Dt;
	if (SkillWait > 0.f || !bSee) { return; }
	const FVector Me = GetCenter(), To = EyeOf(T), Dir = (To - Me).GetSafeNormal(), Muz = Me + FVector(0.f, 0.f, 45.f) + Dir * 90.f;
	SkillWait = FMath::FRandRange(13.f, 21.f);
	switch (F * 3 + FMath::Clamp((int32)ClassKind, 1, 3) - 1)
	{
	case 0:   // Il Fonditore: tre colate che scoppiano
		if (Dist > 2200.f) { SkillWait = 2.f; return; }
		for (int32 i = -1; i <= 1; ++i) { D->FireBullet(Muz, (Dir.RotateAngleAxis(i * 6.f, FVector::UpVector) + FVector(0.f, 0.f, 0.06f)) * 3800.f, 12.f, this, FLinearColor(1.f, 0.4f, 0.05f), 160.f); }
		break;
	case 1:   // L'Artigliere: l'obice
		if (Dist < 900.f) { SkillWait = 2.f; return; }
		D->FireBullet(Muz, Dir * 4200.f, 22.f, this, FLinearColor(1.f, 0.25f, 0.08f), 300.f);
		break;
	case 2:   // Il Falconiere: un colpo preciso da lontano
		D->FireBullet(Muz, ((To + T->GetVelocity() * FMath::Min(0.6f, Dist / 14500.f)) - Muz).GetSafeNormal() * 14500.f, 30.f, this, FLinearColor(1.f, 0.7f, 0.3f));
		break;
	case 3:   // Il Giudice: la lancia di luce
		D->FireRite(Muz, To - FVector(0.f, 0.f, 40.f), 1, 38.f, this, 0.3f, -1);
		break;
	case 4:   // L'Arcangelo: un balzo con le ali e tre raggi dall'alto
		Vel = Dir.GetSafeNormal2D() * 500.f + FVector(0.f, 0.f, 760.f);
		for (int32 i = 0; i < 3; ++i) { D->FireRite(Muz + FVector(0.f, 0.f, 60.f), To, 1, 14.f, this, 2.5f, -1); }
		break;
	case 5:   // Il Cantore: guarisce chi gli sta intorno
	{
		int32 Healed = 0;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (It->bDead || It->Team != Team || FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) > 1100.f * 1100.f || It->Health >= It->FullHealth) { continue; }
			It->Health = FMath::Min(It->FullHealth, It->Health + 35.f); ++Healed;
		}
		if (Healed == 0) { SkillWait = 4.f; }
		return;
	}
	case 6:   // La Regina: una covata, se intorno non ce n'e' gia' tanti
	{
		int32 Near = 0;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { Near += !It->bDead && It->Team == Team && FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) < 4000.f * 4000.f ? 1 : 0; }
		SkillWait = FMath::FRandRange(38.f, 55.f);
		if (Near < 8) { D->SpawnSquad(2, GetActorLocation() + Dir.GetSafeNormal2D() * 200.f, T->GetActorLocation(), IsAlly() || !bHostileToPlayer, 2); }
		return;
	}
	case 7:   // La Vedova: il salto addosso
		if (Dist > 1300.f) { D->FireRite(Muz, To - FVector(0.f, 0.f, 40.f), 2, 20.f, this, 0.5f, -1); break; }   // da lontano il dardo velenoso
		if (Dist < 400.f) { SkillWait = 2.f; return; }
		Vel = Dir.GetSafeNormal2D() * FMath::Clamp(Dist * 1.05f, 500.f, 1500.f) + FVector(0.f, 0.f, 520.f);
		AttackTimer = 0.f;
		break;
	default:   // Il Parassita: una pozza d'acido sotto il nemico, e si nutre
		if (Dist > 2600.f) { SkillWait = 2.f; return; }
		D->FireRite(GetHeadLocation() + Dir * 45.f, To - FVector(0.f, 0.f, 90.f), 2, 24.f, this, 1.f, -1);
		Health = FMath::Min(FullHealth, Health + 25.f);
		break;
	}
	RifleKick = 1.f; ++ShotsFired;
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(F == 0 ? FName(TEXT("weapon_switch")) : EyeImpact::SoldierShot(F, 0), Me, 1.f, 0.75f, 12000.f); }
}

void AEyeTerraEnemy::FireBurstShot(AActor* At)
{
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	if (!D || !At || Weapon == INDEX_NONE || Parts[Weapon].bDetached)
	{
		return;
	}
	const int32 Rite = RiteSide();
	const bool bRite = Rite == 1 || Rite == 2;
	const FVector Aim2 = (EyeOf(At) - GetHeadLocation()).GetSafeNormal();
	// (Claude di Simo) la luce parte dalle mani, l'acido dalla bocca
	const FVector Muzzle = Rite == 2 ? GetHeadLocation() + Aim2 * 45.f - FVector(0, 0, 12.f)
		: (Rite == 1 ? GetHeadLocation() + Aim2 * 55.f + FVector(-Aim2.Y, Aim2.X, 0.f) * ((ShotsFired & 1) ? 24.f : -24.f) - FVector(0, 0, 35.f)
		: Parts[Weapon].Pivot->GetComponentTransform().TransformPosition(FVector(52, 0, 2)));
	AEyeVoxelWorld* World = AEyeVoxelWorld::Get(this);
	const bool bClear = World && World->LineOfSight(Muzzle, EyeOf(At));
	if (!World || (!bClear && Rite != 1)) { return; }   // i Fedeli tirano anche attraverso il muro
	RifleKick = 1.f;
	++ShotsFired;
	const FVector AimAt = (bClear ? EyeOf(At) : LastSeen + FVector(0, 0, 120)) - FVector(0, 0, 40) + (bClear ? At->GetVelocity() : FVector::ZeroVector) * (bMarksman ? FMath::Min(0.65f,float(FVector::Dist(Muzzle, EyeOf(At)) / 14500.f)) : 0.12f);
	const float Dist = FVector::Dist(Muzzle, AimAt);
	const FVector Dir = FMath::VRandCone((AimAt - Muzzle).GetSafeNormal(), FMath::DegreesToRadians(bMarksman ? 0.25f : (MateSlot >= 0 ? 0.8f : 1.8f + Dist / 2500.f)));
	const float Dmg = (Kind == EEyeEnemyKind::Raider) ? 16.f : (Team == EyeTeam::Allies ? 22.f : (Kind == EEyeEnemyKind::Civilian ? 12.f : 14.f));
	// i soldati delle fazioni: ognuno con la tecnologia sua
	if (bRite)
	{
		const float Base = Rite == 1 ? 17.f : 20.f;
		const float Hurt = MateSlot >= 0 ? (bMarksman ? 60.f : 24.f) * MatePower : (bMarksman ? 42.f : Base);
		D->FireRite(Muzzle, AimAt, Rite, Hurt, this, bMarksman ? 0.25f : (MateSlot >= 0 ? 0.8f : 1.8f + Dist / 2500.f), -1);
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { EyeShotFx::Muzzle(FX, Rite == 1 ? EyeShotFx::Halo : EyeShotFx::Acid, Muzzle, Dir, EyeFactionShot::Color(Rite), 0.3f, 1); }
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(EyeImpact::SoldierShot(Rite, 0), Muzzle, 0.9f, FMath::FRandRange(0.94f, 1.06f), 15000.f); }
		return;
	}
	if (MateSlot >= 0)
	{
		// (Claude di Simo) i compagni: il colore della loro gente, e colpi piu' forti a ogni grado
		static const FLinearColor Tint[3] = { FLinearColor(1.f, 0.08f, 0.05f), FLinearColor(1.f, 0.8f, 0.25f), FLinearColor(0.35f, 1.f, 0.15f) };
		D->FireBullet(Muzzle, Dir * (bMarksman ? 14500.f : 7500.f), (bMarksman ? 60.f : 18.f) * MatePower, this, Tint[FMath::Clamp(MateSide, 0, 2)]);
	}
	else if (bMarksman)
	{
		D->FireBullet(Muzzle, Dir * 14500.f, 42.f, this, FLinearColor(1.f,0.73f,0.32f));
	}
	else switch (GetSoldierFaction())
	{
	case 0: D->FireBullet(Muzzle, Dir * 9500.f, 13.f, this, FLinearColor(1.f, 0.08f, 0.05f)); break;                 // Seguaci: laser rosso, velocissimo
	case 1: D->FireBullet(Muzzle, Dir * 4200.f, 16.f, this, FLinearColor(1.f, 0.8f, 0.25f), 140.f); break;         // Fedeli: plasma d'oro che scoppia
	case 2: for (int32 k = 0; k < 3; ++k) { D->FireBullet(Muzzle, FMath::VRandCone(Dir, 0.06f) * 4800.f, 7.f, this, FLinearColor(0.35f, 1.f, 0.15f)); } break;   // Fnord: acido a spruzzo
	default: D->FireBullet(Muzzle, Dir * 5200.f, Dmg, this); break;
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Flash(Muzzle + Dir * 95.f + FVector(0, 0, 25), FLinearColor(1.f, 0.5f, 0.2f), 24000.f, 900.f, 0.06f);   // (Claude di Manu) davanti alla canna: appiccicata al petto sbiancava la sagoma nera
		FEyeParticle P;
		P.Pos = Muzzle;
		P.Size = FVector(14.f);
		P.Life = 0.05f;
		P.Gravity = 0.f;
		P.Color = FLinearColor(1.f, 0.55f, 0.2f);
		P.Emissive = 40.f;
		P.Flags = EyeFX::Shrink;
		FX->Spawn(P, true);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		S->Play(bMarksman ? FName(TEXT("sol_cecchino")) : (GetSoldierFaction() >= 0 ? EyeImpact::SoldierShot(GetSoldierFaction(), 0) : FName(TEXT("arm_mitra"))), Muzzle, 0.9f, FMath::FRandRange(0.96f, 1.04f), 15000.f);
	}
}

void AEyeTerraEnemy::Think(float Dt, AEyeSurvivor* Player)
{
	StateTime += Dt;
	WishDir = FVector::ZeroVector;
	WishSpeed = 0.f;
	const FVector Me = GetActorLocation();
	SeenTimer -= Dt;
	TargetTimer -= Dt;
	if (TargetTimer <= 0.f)
	{
		TargetTimer = FMath::FRandRange(0.4f, 0.8f);
		ChooseTarget(Player);
	}
	AActor* T = Target.Get();
	if (IsGone(T)) { T = nullptr; Target = nullptr; }
	bool bSee = false;
	if (T)
	{
		const FVector TP = T->GetActorLocation();
		const float D = FVector::Dist(Me, TP);
		bSee = D < (ActorHasTag(TEXT("RoofScout")) ? 14500.f : (bMarksman ? 13000.f : 6500.f)) && CanSee(T);
		UnseenTime = bSee ? 0.f : UnseenTime + Dt;
		if (bSee)
		{
			const FVector ToP = (TP - Me).GetSafeNormal2D();
			const bool bFacing = FVector::DotProduct(ToP, FRotator(0, Yaw, 0).Vector()) > 0.2f;
			if (!bAlerted && Kind != EEyeEnemyKind::Mourner && (bFacing || D < 1200.f || Team == EyeTeam::Allies) && D < (bMarksman ? 12000.f : (Kind == EEyeEnemyKind::Spider ? 4000.f : 5500.f)))
			{
				Alert(TP);
			}
			if (bAlerted) { LastSeen = TP; }
		}
	}
	else if (bAlerted && Team != EyeTeam::Monsters && StateTime > 6.f)
	{
		bAlerted = false;   // nessuno da combattere: si torna a casa
	}
	// A marksman has to reacquire a moving or concealed target before firing.
    if (ActorHasTag(TEXT("RoofScout")))
    {
        ThinkPost(Dt,Me,T,bSee);
        FireTimer=FMath::Max(0.f,FireTimer-Dt);
        if (!T || !bSee || DownTime>0.f || Weapon==INDEX_NONE || Parts[Weapon].bDetached)
        {
            BurstTimer=0.f;
            return;
        }
        const FVector Origin=GetHeadLocation()-FVector(0,0,9);
        const FVector Aim=EyeOf(T)-FVector(0,0,32);
        const float Error=FRotator::NormalizeAxis((Aim-Origin).Rotation().Yaw-Yaw);
        Yaw+=FMath::Clamp(Error,-105.f*Dt,105.f*Dt);
        if (FireTimer>0 || FMath::Abs(Error)>5.f) { BurstTimer=0; return; }
        const AEyeVoxelWorld* Map=AEyeVoxelWorld::Get(this);
        if (!Map || !Map->LineOfSight(Origin,Aim)) { BurstTimer=0; return; }
        const FLinearColor Tint=GetSoldierFaction()==2 ? FLinearColor(.42f,1,.1f) :
            GetSoldierFaction()==1 ? FLinearColor(1,.75f,.15f) : FLinearColor(1,.07f,.03f);
        const float Before=BurstTimer;
        BurstTimer=EyeRoadRules::Lock(BurstTimer,Dt,bSee,FMath::Abs(Error)<=5.f);
        if (FMath::FloorToInt(Before*10)!=FMath::FloorToInt(BurstTimer*10))
        {
            if (AEyeTerraFX* Flash=AEyeTerraFX::Get(this)) { Flash->Beam(Origin,Aim,Tint,1.f+BurstTimer,.115f); }
        }
        if (BurstTimer>=EyeRoadRules::Warning)
        {
            const FVector Shot=(Aim-Origin+T->GetVelocity().GetClampedToMaxSize(750)*(.65f*FVector::Dist(Aim,Origin)/18000.f)).GetSafeNormal();
            if (AEyeTerraDirector* Dir=AEyeTerraDirector::Get(this))
            {
                Dir->FireBullet(Origin,FMath::VRandCone(Shot,.0025f)*18000.f,27.f,this,Tint,0.f,GetSoldierFaction());
                if (UEyeSfx* Audio=UEyeSfx::Get(this)) { Audio->Play(TEXT("sol_cecchino"),Origin,1.f,1.f,20000.f); }
            }
            BurstTimer=0;
            FireTimer=FMath::FRandRange(2.6f,4.2f);
        }
        return;
    }
    const FVector ToLast = LastSeen - Me;
	const float DistLast = FVector(ToLast.X, ToLast.Y, 0).Size();

	if (Kind == EEyeEnemyKind::Mourner)
	{
		if (bAlerted && StateTime < 6.f)
		{
			WishDir = -ToLast.GetSafeNormal2D();
			WishSpeed = 380.f;
		}
		else
		{
			bAlerted = false;
			VoiceTimer -= Dt;
			if (VoiceTimer <= 0.f)
			{
				VoiceTimer = FMath::FRandRange(5.f, 12.f);
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("daisy_sob"), GetHeadLocation(), 0.6f, FMath::FRandRange(0.85f, 1.15f), 3500.f); }
			}
		}
		return;
	}

	// I sopravvissuti disarmati e i mercanti scappano dai mostri
	if (bAlerted && (!bArmed || Kind == EEyeEnemyKind::Trader) && IsHuman())
	{
		WishDir = -(LastSeen - Me).GetSafeNormal2D();
		WishSpeed = 420.f;
		if (StateTime > 5.f) { bAlerted = false; }
		return;
	}
	if (!bAlerted && bPost && IsHuman())
	{
		ThinkPost(Dt, Me, nullptr, false);
		return;
	}
	if (!bAlerted)
	{
		// Gli alleati ti seguono (se non gli hai detto di aspettare)
		if (Team == EyeTeam::Allies && Player && !Player->IsDead() && !bWaiting)
		{
			// (Claude di Manu) in formazione: ognuno il suo posto a ventaglio dietro di te, non tutti addosso
			const FVector PFwd = Player->GetView().Vector().GetSafeNormal2D();
			const float Slot = (float)((int32)(GetUniqueID() % 5) - 2);
			FVector Spot = Player->GetActorLocation() - PFwd * (320.f + FMath::Abs(Slot) * 90.f) + FVector(-PFwd.Y, PFwd.X, 0.f) * Slot * 230.f;
			if (MateSlot >= 0)
			{
				// (Claude di Simo) i compagni con un nome: uno per lato e uno dietro, larghi (i Fedeli con le ali di piu'); se gli vai addosso si scansano
				const float Wide = MateSide == 1 ? 1.6f : 1.f;
				static const FVector2D At[3] = { FVector2D(-150.f, 380.f), FVector2D(-250.f, -420.f), FVector2D(-520.f, 60.f) };
				const FVector2D Q = At[MateSlot % 3] * Wide;
				Spot = Player->GetActorLocation() + PFwd * Q.X + FVector(-PFwd.Y, PFwd.X, 0.f) * Q.Y;
				const FVector Off = Me - Player->GetActorLocation();
				if (Off.Size2D() < 230.f * Wide && FMath::Abs(Off.Z) < 250.f)
				{
					WishDir = Off.Size2D() > 5.f ? Off.GetSafeNormal2D() : -PFwd;
					WishSpeed = 330.f;
					return;
				}
			}
			const FVector To = (FVector::Dist2D(Player->GetActorLocation(), Me) > 1400.f ? Player->GetActorLocation() : Spot) - Me;
			const float D = To.Size2D();
			WishDir = To.GetSafeNormal2D();
			WishSpeed = D > 1400.f ? 560.f : (D > 120.f ? 330.f : 0.f);
			if (D > 6000.f && !bAlerted)
			{
				// troppo lontano: ti raggiunge (ombra fra le rovine)
				SetActorLocation(Player->GetActorLocation() - Player->GetView().Vector().GetSafeNormal2D() * 400.f + FVector(0, 0, 50));
			}
			return;
		}
		// I mercanti stanno al banco e ti guardano
		if (Kind == EEyeEnemyKind::Trader)
		{
			WishSpeed = 0.f;
			if (Player && FVector::Dist2D(Player->GetActorLocation(), Me) < 900.f)
			{
				Yaw = FMath::FInterpTo(Yaw, Yaw + FRotator::NormalizeAxis((Player->GetActorLocation() - Me).Rotation().Yaw - Yaw), Dt, 3.f);
			}
			else if (FVector::Dist2D(Me, Home) > 120.f)
			{
				WishDir = (Home - Me).GetSafeNormal2D();
				WishSpeed = 150.f;
			}
			return;
		}
		// Rotte libere, con brevi soste. La normale IA riprende il controllo in battaglia.
		if (IsWildForm() && Team != EyeTeam::Allies && !bHomeSet)
		{
			WildRest -= Dt;
			if (WildRest > 0.f) { return; }
			if (FVector::Dist2D(Me, WanderTarget) < 170.f || StateTime > 12.f)
			{
				StateTime = 0.f;
				WanderTarget = Me;
				AEyeVoxelWorld* WorldGrid = AEyeVoxelWorld::Get(this);
				AEyeTerraDirector* Director = AEyeTerraDirector::Get(this);
				for (int32 Try = 0; WorldGrid && Director && Try < 6; ++Try)
				{
					const float Angle = FMath::FRandRange(-180.f,180.f);
					FVector Goal = Me + FRotator(0, Angle, 0).Vector() * FMath::FRandRange(1200.f,3400.f);
					if (EyeTerra::PlanetAtWorld(Goal.X) != EyeTerra::PlanetAtWorld(Home.X) ||
						!WorldGrid->IsGeneratedAt(Goal) || Director->IsSafeZone(Goal, 900.f)) { continue; }
					Goal.Z = WorldGrid->GroundZ(Goal) + 2.f;
					if (Goal.Z < (WaterLevel + 1) * VoxelSize || FMath::Abs(Goal.Z-Me.Z) > 720.f ||
						WorldGrid->BoxBlocked(Goal, Half)) { continue; }
					WanderTarget = Goal;
					break;
				}
				WildRest = FMath::FRandRange(0.6f, 2.2f);
				return;
			}
			WishDir = (WanderTarget - Me).GetSafeNormal2D();
			WishSpeed = WildForm == 3 ? 185.f : (WildForm == 2 ? 365.f : 270.f);
			return;
		}
		if (bArmed && IsHuman() && Team != EyeTeam::Allies) { ThinkDuty(Dt, Me); return; }
		// Vagano attorno a casa (bestie e civili)
		const float R = bHomeSet ? HomeRadius : 1500.f;
		if (FVector::Dist2D(Me, WanderTarget) < 150.f || StateTime > 8.f)
		{
			WanderTarget = Home + FVector(FMath::FRandRange(-R, R), FMath::FRandRange(-R, R), 0.f);
			StateTime = 0.f;
		}
		WishDir = (WanderTarget - Me).GetSafeNormal2D();
		WishSpeed = (Kind == EEyeEnemyKind::Spider) ? 300.f : (FMath::Fmod(StateTime, 8.f) > 5.f ? 0.f : 170.f);
		return;
	}

	VoiceTimer -= Dt;
	if (VoiceTimer <= 0.f)
	{
		VoiceTimer = FMath::FRandRange(4.f, 9.f);
		if (UEyeSfx* S = UEyeSfx::Get(this))
		{
			S->Play(Kind == EEyeEnemyKind::Spider ? FName("spider_chitter") : (IsHuman() ? FName("bandit_shout") : FName("raider_shout")), GetHeadLocation(), 0.7f, FMath::FRandRange(0.85f, 1.15f), 5000.f);
		}
	}

	SideTimer -= Dt;
	if (SideTimer <= 0.f)
	{
		SideTimer = FMath::FRandRange(1.2f, 2.8f);
		SideSign = -SideSign;
	}
	const FVector Fwd = ToLast.GetSafeNormal2D();
	const FVector Side = FVector(-Fwd.Y, Fwd.X, 0.f) * SideSign;

	switch (Kind)
	{
	case EEyeEnemyKind::Raider:
	case EEyeEnemyKind::Bandit:
	case EEyeEnemyKind::Civilian:
	{
		if (bArmed && (Kind == EEyeEnemyKind::Bandit || GetSoldierFaction() >= 0 || IsSkull()))
		{
			ThinkSoldier(Dt, Me, T, bSee, DistLast, Fwd, Side);
		}
		else if (!bSee || DistLast > 3000.f) { WishDir = Fwd; WishSpeed = 520.f; }
		else if (DistLast < 1100.f) { WishDir = (-Fwd + Side).GetSafeNormal(); WishSpeed = 420.f; }
		else { WishDir = Side; WishSpeed = 330.f; }
		// i difensori non escono dal recinto
		if (bHomeSet && Team != EyeTeam::Allies && FVector::Dist2D(Me + WishDir * 200.f, Home) > HomeRadius + 600.f) { WishDir = (Home - Me).GetSafeNormal2D(); }
		ScopeTime = bSee && T && Vel.Size2D() < 90.f ? ScopeTime + Dt : 0.f;
		// (Claude di Simo) i Fedeli sentono chi si e' appena nascosto e bucano il muro; gli Fnord sputano di rado, e da vicino usano le falci
		const int32 Rite = RiteSide();
		const bool bFeel = !bSee && Rite == 1 && T && UnseenTime < 3.f && DistLast < 4500.f;
		if ((!bSee && !bFeel) || DownTime > 0.f) { BurstLeft = 0; }
		if (Rite == 2 && T && DownTime <= 0.f)
		{
			AttackTimer -= Dt;
			const FVector Gap = T->GetActorLocation() - Me;
			if (Gap.Size2D() < 260.f && FMath::Abs(Gap.Z) < 260.f)
			{
				BurstLeft = 0; FireTimer = FMath::Max(FireTimer, 1.2f);
				if (AttackTimer <= 0.f)
				{
					AttackTimer = FMath::FRandRange(0.85f, 1.25f);
					RifleKick = 1.f; ++ShotsFired;
					FPointDamageEvent Ev;
					Ev.Damage = MateSlot >= 0 ? 55.f * MatePower : 24.f;
					Ev.ShotDirection = Gap.GetSafeNormal();
					Ev.HitInfo.ImpactPoint = T->GetActorLocation() + FVector(0, 0, 100.f) - Ev.ShotDirection * 25.f;
					EyeImpact::FScope Blow(EyeImpact::Claw, 0.8f, Ev.ShotDirection);
					T->TakeDamage(Ev.Damage, Ev, nullptr, this);
					if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("swing"), GetCenter(), 1.f, FMath::FRandRange(0.8f, 0.95f), 3000.f); S->Play(TEXT("hit_carne"), Ev.HitInfo.ImpactPoint, 0.8f, 1.f, 3000.f); }
				}
			}
		}
		if ((!bMarksman || ScopeTime >= 0.9f) && (bSee || bFeel) && T && DownTime <= 0.f && Weapon != INDEX_NONE && !Parts[Weapon].bDetached)
		{
			FireTimer -= Dt;
			if (FireTimer <= 0.f)
			{
				FireTimer = FMath::FRandRange(1.6f, 3.0f) * (Kind == EEyeEnemyKind::Civilian ? 1.4f : 1.f);
				BurstLeft = (Kind == EEyeEnemyKind::Civilian) ? FMath::RandRange(1, 2) : FMath::RandRange(3, 5);
				if (Rite == 1) { FireTimer = FMath::FRandRange(1.2f, 2.1f); BurstLeft = FMath::RandRange(2, 3); if (bFeel) { FireTimer *= 1.4f; } }
				if (Rite == 2) { BurstLeft = 1; FireTimer = FMath::FRandRange(2.2f, 3.6f); }
				if (bMarksman) { FireTimer = 3.6f; BurstLeft = 1; }
				BurstTimer = 0.f;
			}
		}
		if (!bSee && !bFeel) { BurstLeft=0; }
		if (ClassKind > 0 && DownTime <= 0.f) { ClassSkill(Dt, T, bSee, DistLast); }
		if (BurstLeft > 0 && T)
		{
			BurstTimer -= Dt;
			if (BurstTimer <= 0.f)
			{
				BurstTimer = (Kind == EEyeEnemyKind::Civilian) ? 0.3f : (Rite == 1 ? 0.26f : 0.11f);
				--BurstLeft;
				FireBurstShot(T);
			}
		}
		break;
	}
	case EEyeEnemyKind::Brute:
	{
		// avanza dritto, spara da vicino col fucile a pompa
		WishDir = (DistLast > 700.f) ? (Fwd + Side * 0.2f).GetSafeNormal() : Side;
		WishSpeed = (DistLast > 700.f) ? 300.f : 160.f;
		FireTimer -= Dt;
		if (bSee && T && DownTime <= 0.f && DistLast < 1600.f && FireTimer <= 0.f && Weapon != INDEX_NONE && !Parts[Weapon].bDetached)
		{
			FireTimer = FMath::FRandRange(1.3f, 2.0f);
			FireShotgun(T);
		}
		break;
	}
	case EEyeEnemyKind::Cutter:
	{
		WishDir = (DistLast > 600.f) ? (Fwd + Side * 0.35f).GetSafeNormal() : Fwd;
		WishSpeed = 820.f;
		AttackTimer -= Dt;
		if (T && bSee && DistLast < 190.f && AttackTimer <= 0.f)
		{
			AttackTimer = 1.1f;
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("swing"), GetCenter(), 1.f, 0.8f, 3000.f); }
			FPointDamageEvent Ev;
			Ev.Damage = 38.f;
			Ev.ShotDirection = Fwd;
			T->TakeDamage(Ev.Damage, Ev, nullptr, this);
		}
		break;
	}
	case EEyeEnemyKind::Spider:
	{
		WishDir = (DistLast > 900.f) ? (Fwd + Side * 0.5f).GetSafeNormal() : Fwd;
		WishSpeed = JetTime > 0.f ? 1250.f : 980.f;
		AttackTimer -= Dt;
		// (Claude di Simo) i propulsori: ti raggiungono se sei lontano o piu' in alto
		if (T && bSee && MoveState.bGround && !bClimbing && DistLast < 5000.f && (DistLast > 1400.f || T->GetActorLocation().Z - Me.Z > 350.f)) { StartJet(1.8f); }
		if (T && bSee && DistLast < 750.f && DistLast > 200.f && MoveState.bGround && AttackTimer <= 0.f)
		{
			AttackTimer = 2.2f;
			LeapTime = 1.f;
			const FVector To = (T->GetActorLocation() - Me);
			Vel = To.GetSafeNormal2D() * 1350.f + FVector(0, 0, 480.f + FMath::Max(0.f, (float)To.Z) * 0.8f);
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("spider_screech"), GetCenter(), 1.f, 1.2f, 5000.f); }
		}
		if (LeapTime > 0.f && T && FVector::Dist(GetCenter(), T->GetActorLocation() + FVector(0, 0, 90)) < 170.f)
		{
			LeapTime = 0.f;
			FPointDamageEvent Ev;
			Ev.Damage = 30.f;
			Ev.ShotDirection = Fwd;
			T->TakeDamage(Ev.Damage, Ev, nullptr, this);
			Vel = -Fwd * 500.f + FVector(0, 0, 300.f);
		}
		break;
	}
	default:
		break;
	}
	if (bPost && IsHuman() && (bUrgentPost || !T || (!bSee && UnseenTime > 5.f) || FVector::Dist2D(Me,Post) > 2500.f))
	{
		ThinkPost(Dt, Me, T, bSee);
	}
	if (Team == EyeTeam::Allies && Player && !bWaiting && !Player->IsDead() && FVector::Dist2D(Me,Player->GetActorLocation()) > 1800.f)
	{
		WishDir = (Player->GetActorLocation()-Me).GetSafeNormal2D();
		WishSpeed = 560.f;
	}
}

bool AEyeTerraEnemy::FindCover(const FVector& From, const FVector& Threat, FVector& Out) const
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return false; }
	const FVector Away = (From - Threat).GetSafeNormal2D();
	float BestScore = -1e9f;
	bool bFound = false;
	for (int32 i = 0; i < 12; ++i)
	{
		const float A = (i / 12.f) * 2.f * PI + FMath::FRandRange(-0.2f, 0.2f);
		const float R = FMath::FRandRange(250.f, 900.f);
		FVector C = From + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * R;
		if (!W->IsGeneratedAt(C)) { continue; }
		const float G = W->GroundZ(C);
		if (FMath::Abs(G - From.Z) > 160.f) { continue; }   // niente salti o buche
		C.Z = G + 2.f;
		const FVector CEye = C + FVector(0, 0, 120.f);   // accucciato
		if (W->IsSolid(AEyeVoxelWorld::ToVoxel(CEye)) || W->IsSolid(AEyeVoxelWorld::ToVoxel(C + FVector(0, 0, 60.f)))) { continue; }
		// un riparo vero: da li' (giu') il nemico non si vede, ma un muro e' vicino verso di lui
		if (W->LineOfSight(CEye, Threat + FVector(0, 0, 120.f))) { continue; }
		const float DT = FVector::Dist2D(C, Threat);
		if (DT < 700.f) { continue; }
		// meglio vicino, non troppo indietro e ne' troppo avanti
		const float Score = -R * 0.6f - FMath::Abs(DT - 1500.f) * 0.4f + FVector::DotProduct((C - From).GetSafeNormal2D(), Away) * 150.f;
		if (Score > BestScore) { BestScore = Score; Out = C; bFound = true; }
	}
	return bFound;
}

void AEyeTerraEnemy::ThinkSoldier(float Dt, const FVector& Me, AActor* T, bool bSee, float DistLast, const FVector& Fwd, const FVector& Side)
{
	if (StartHealth <= 0.f) { StartHealth = FMath::Max(Health, 1.f); }
	const bool bHurt = Health < StartHealth * 0.35f;
	CoverTimer -= Dt;
	if (bMarksman && T && bSee && !bHurt && DistLast > 1600.f)
	{
		WishDir = FVector::ZeroVector;
		WishSpeed = 0.f;
		return;
	}
	if (RiteSide() == 2 && T && !bHurt && (bSee || UnseenTime < 4.f) && DistLast < 4200.f)
	{
		// (Claude di Simo) GLI FNORD CARICANO: niente ripari, corrono addosso a zig zag e colpiscono con le falci
		const float D2 = FVector::Dist2D(T->GetActorLocation(), Me);
		WishDir = D2 > 900.f ? (Fwd + Side * 0.45f).GetSafeNormal() : Fwd;
		WishSpeed = D2 > 165.f ? (D2 > 900.f ? 620.f : 700.f) : 0.f;
		if (D2 < 260.f) { Yaw = FMath::FInterpTo(Yaw, Yaw + FRotator::NormalizeAxis((T->GetActorLocation() - Me).Rotation().Yaw - Yaw), Dt, 9.f); }
		return;
	}
	// (Claude di Manu) LA GRANATA: il bersaglio si e' nascosto da poco, a tiro di lancio, e nessun compagno e' li'
	GrenadeTimer -= Dt;
	if (T && !bSee && UnseenTime > 1.5f && UnseenTime < 8.f && DistLast > 500.f && DistLast < 2200.f && GrenadeTimer <= 0.f && DownTime <= 0.f && Team != EyeTeam::Allies)
	{
		GrenadeTimer = FMath::FRandRange(12.f, 20.f);
		bool bMates = false;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (*It != this && !It->IsDead() && !IsEnemyOf(*It) && FVector::DistSquared(It->GetActorLocation(), LastSeen) < 450.f * 450.f) { bMates = true; break; }
		}
		if (!bMates) { ThrowGrenade(LastSeen); }
	}
	// il riparo si cerca quando si vede il nemico (o da feriti), e si cambia ogni tanto
	if (T && (bSee || bHurt) && CoverTimer <= 0.f)
	{
		CoverTimer = FMath::FRandRange(3.f, 6.f);
		FVector C;
		bCover = FindCover(Me + (bHurt ? -Fwd * 500.f : FVector::ZeroVector), LastSeen, C);
		if (bCover) { CoverPoint = C; }
	}
	if (bCover && FVector::Dist2D(CoverPoint, LastSeen) < 600.f) { bCover = false; }   // il nemico e' arrivato li'
	if (bCover)
	{
		const float DC = FVector::Dist2D(Me, CoverPoint);
		if (DC > 90.f)
		{
			// corre al riparo, a zig zag
			WishDir = ((CoverPoint - Me).GetSafeNormal2D() + Side * 0.25f).GetSafeNormal();
			WishSpeed = 560.f;
		}
		else
		{
			// al riparo: ogni tanto si sporge di lato per sparare, poi torna giu'
			const bool bPeek = !bHurt && FMath::Fmod(StateTime + (float)(GetUniqueID() % 7), 4.f) > 2.4f;
			WishDir = bPeek ? Side : FVector::ZeroVector;
			WishSpeed = bPeek ? 220.f : 0.f;
			Yaw = FMath::FInterpTo(Yaw, Yaw + FRotator::NormalizeAxis(Fwd.Rotation().Yaw - Yaw), Dt, 6.f);
		}
	}
	else if (bHurt)
	{
		// ferito e senza riparo: si ritira sparando
		WishDir = (-Fwd + Side * 0.5f).GetSafeNormal();
		WishSpeed = 450.f;
	}
	else if (T && !bSee && UnseenTime > 2.f && DistLast < 3000.f && DistLast > 500.f && (GetUniqueID() & 1))
	{
		// (Claude di Manu) AGGIRA: il nemico si e' nascosto vicino; uno su due gli gira intorno, gli altri restano di fronte
		const FVector Perp(-Fwd.Y, Fwd.X, 0.f);
		const float Sgn = (GetUniqueID() & 2) ? 1.f : -1.f;
		const FVector Flank = LastSeen + Perp * Sgn * 1100.f - Fwd * 250.f;
		const bool bThere = FVector::Dist2D(Me, Flank) < 250.f;
		WishDir = bThere ? Fwd : (Flank - Me).GetSafeNormal2D();
		WishSpeed = bThere ? 300.f : 520.f;
	}
	else if (!bSee || DistLast > 2800.f)
	{
		// avanza a sbalzi: corre, si ferma, corre (non tutti insieme)
		const bool bDash = FMath::Fmod(StateTime + (float)(GetUniqueID() % 5), 3.f) < 2.1f;
		WishDir = (Fwd + Side * 0.3f).GetSafeNormal();
		WishSpeed = bDash ? 540.f : 0.f;
	}
	else if (DistLast < 900.f)
	{
		WishDir = (-Fwd + Side).GetSafeNormal();
		WishSpeed = 420.f;
	}
	else
	{
		WishDir = Side;
		WishSpeed = 300.f;
	}
}

void AEyeTerraEnemy::ThinkPost(float Dt, const FVector& Me, AActor* T, bool bSee)
{
	// AL FRONTE: chi tiene la trincea resta sul suo gradino (un passo a destra e a sinistra), chi va
	// all'assalto corre dritto verso la trincea nemica sparando e poi la tiene.
	const FVector To = Post - Me;
	const float D = To.Size2D();
	if (!bHoldPost && D > 250.f)
	{
		WishDir = To.GetSafeNormal2D();
		WishSpeed = bAlerted ? 560.f : FMath::Clamp(D * 0.9f, 190.f, 480.f);   // (Claude di Manu) in ronda si cammina, si corre solo in battaglia
		return;
	}
	if (!bHoldPost) { bHoldPost = true; }
	if (D > 70.f)
	{
		WishDir = To.GetSafeNormal2D();
		WishSpeed = FMath::Min(380.f, D * 3.f);
	}
	else
	{
		WishDir = FVector::ZeroVector;
		WishSpeed = 0.f;
		if (!T || !bSee) { Yaw = FMath::FInterpTo(Yaw, Yaw + FRotator::NormalizeAxis(PostYaw - Yaw), Dt, 2.f); }
	}
}

void AEyeTerraEnemy::ThinkDuty(float Dt, const FVector& Me)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	DutyTimer -= Dt;
	if (DutyTimer <= 0.f)
	{
		DutyTimer = 6.f;
		// chi sta in un luogo (avamposto, covo, base) lo difende: la ronda sul bordo
		const bool bGarrison = bHomeSet && HomeRadius < 2400.f;
		FVector C = bHomeSet ? Home : (DutyRadius > 0.f ? DutyCenter : Me);
		float R = bGarrison ? FMath::Clamp(HomeRadius * 0.75f, 200.f, 1900.f) : 1100.f;
		bool bAssault = false;
		const int32 F = GetSoldierFaction();
		const EyeConquest::FLayout* L = EyeConquest::Get(this);
		if (!bGarrison && F >= 0 && F < 3 && L && EyeConquest::IsRunning(this))
		{
			const int32 City = EyeConquest::ZoneAt(this, Me);
			int32 Best = -1;
			float BestD = 60000.f;
			for (int32 p = L->Cities.IsValidIndex(City) ? L->Cities[City].FirstPoint : 0; L->Cities.IsValidIndex(City) && p < L->Cities[City].FirstPoint + L->Cities[City].NumPoints; ++p)
			{
				// un punto nemico conta come se fosse piu' vicino: prima si conquista, poi si difende
				const float D = FVector::Dist2D(L->Points[p].Feet(), Me) * (EyeConquest::PointOwner(this, p) == F ? 1.6f : 1.f);
				if (D < BestD) { BestD = D; Best = p; }
			}
			if (Best >= 0)
			{
				bAssault = EyeConquest::PointOwner(this, Best) != F;
				C = L->Points[Best].Feet();
				R = bAssault ? L->Points[Best].ZoneRadius() * 0.6f : 1700.f;
			}
		}
		if (FVector::DistSquared2D(C, DutyCenter) > 300.f * 300.f || DutyRadius <= 0.f) { DutyLeg = -1; }
		DutyCenter = C;
		DutyRadius = R;
		bDutyAssault = bAssault;
	}
	if (DutyWait > 0.f)
	{
		// la sosta: sorveglia verso fuori
		DutyWait -= Dt;
		StateTime = 0.f;
		const float Out = (Me - DutyCenter).Rotation().Yaw;
		Yaw = FMath::FixedTurn(Yaw, Out, 90.f * Dt);
		return;
	}
	const bool bArrived = FVector::Dist2D(Me, WanderTarget) < 160.f;
	if (DutyLeg < 0 || bArrived || StateTime > 14.f)
	{
		if (DutyLeg >= 0 && bArrived && FVector::Dist2D(Me, DutyCenter) < DutyRadius * 1.6f) { DutyWait = 2.5f + (GetUniqueID() % 4) * 0.5f; }
		if (DutyLeg < 0) { DutyLeg = GetUniqueID() % 6; }
		StateTime = 0.f;
		const FVector To = DutyCenter - Me;
		const float D = To.Size2D();
		for (int32 Try = 0; Try < 6; ++Try)
		{
			++DutyLeg;
			FVector Goal;
			if (D > DutyRadius + 1500.f)
			{
				// lontano: in marcia, a tratti (il mondo c'e' solo vicino ai giocatori)
				Goal = Me + To.GetSafeNormal2D().RotateAngleAxis((Try % 2 ? 1.f : -1.f) * ((Try + 1) / 2) * 25.f, FVector::UpVector) * FMath::Min(D, 1800.f);
			}
			else { Goal = DutyCenter + FRotator(0.f, DutyLeg * 60.f, 0.f).Vector() * DutyRadius; }
			if (!W->IsGeneratedAt(Goal)) { continue; }
			Goal.Z = W->GroundNear(FVector(Goal.X, Goal.Y, Me.Z), 200.f) + 2.f;
			if (Goal.Z < (WaterLevel + 1) * VoxelSize || W->BoxBlocked(Goal, Half)) { continue; }
			WanderTarget = Goal;
			break;
		}
		if (DutyWait > 0.f) { return; }
	}
	WishDir = (WanderTarget - Me).GetSafeNormal2D();
	WishSpeed = bDutyAssault ? 340.f : 210.f;
}

void AEyeTerraEnemy::ThinkCelestial(float Dt, AEyeSurvivor* Player)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FVector Me = GetActorLocation();
	if (!Player || !W)
	{
		return;
	}
	const FVector P = Player->GetEye();
	// Galleggia a distanza, in alto, girando attorno
	const FVector Flat = (Me - P).GetSafeNormal2D();
	const FVector Orbit = FVector(-Flat.Y, Flat.X, 0.f) * SideSign;
	const float Ground = W->GroundZ(Me);
	FVector Goal = P + Flat * 3000.f + Orbit * 800.f;
	Goal.Z = FMath::Max(Ground, W->GroundZ(Goal)) + HoverHeight;
	const FVector Acc = (Goal - Me).GetClampedToMaxSize(1000.f) * 0.9f;
	Vel = FMath::VInterpTo(Vel, Acc, Dt, 0.8f);
	FVector NewPos = Me + Vel * Dt;
	NewPos.Z = FMath::Max(NewPos.Z, Ground + 700.f);
	SetActorLocation(NewPos);
	Yaw = FMath::FInterpTo(Yaw, Yaw + FRotator::NormalizeAxis((P - Me).Rotation().Yaw - Yaw), Dt, 1.5f);

	if (!bAlerted && FVector::Dist(Me, P) < 9000.f)
	{
		Alert(P);
	}
	if (!bAlerted || Eye == INDEX_NONE || Parts[Eye].bDetached)
	{
		return;
	}
	const FVector EyePos = Parts[Eye].Pivot->GetComponentLocation();
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	switch (BeamPhase)
	{
	case 0:
		BeamCooldown -= Dt;
		VolleyTimer -= Dt;
		if (VolleyTimer <= 0.f && W->LineOfSight(EyePos, P))
		{
			// una raffica di schegge di luce, a ventaglio
			VolleyTimer = FMath::FRandRange(2.5f, 4.f);
			if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this))
			{
				const FVector To = (P - EyePos).GetSafeNormal();
				for (int32 i = 0; i < 6; ++i)
				{
					D->FireBullet(EyePos + To * 200.f, FMath::VRandCone(To, FMath::DegreesToRadians(7.f)) * 3600.f, 12.f, this, FLinearColor(0.7f, 0.85f, 1.f), 0.f);
				}
			}
			if (S) { S->Play(TEXT("celestial_charge"), EyePos, 0.6f, 1.6f, 20000.f); }
		}
		if (BeamCooldown <= 0.f && W->LineOfSight(EyePos, P))
		{
			BeamPhase = 1;
			BeamTime = 1.15f;
			BeamAim = P;
			if (S) { S->Play(TEXT("celestial_charge"), EyePos, 1.f, 1.f, 25000.f); }
		}
		break;
	case 1:
	{
		// mira: un filo rosso che insegue (in ritardo) il giocatore
		BeamTime -= Dt;
		BeamAim = FMath::VInterpTo(BeamAim, P - FVector(0, 0, 30), Dt, 3.f);
		BeamDir = (BeamAim - EyePos).GetSafeNormal();
		if (FX) { FX->Beam(EyePos, EyePos + BeamDir * 12000.f, FLinearColor(1.f, 0.1f, 0.05f), 3.f, 0.03f); }
		if (BeamTime <= 0.f)
		{
			BeamPhase = 2;
			BeamTime = 0.6f;
			// il raggio: scava dove tocca, uccide chi attraversa
			FIntVector V;
			FVector Hit, N;
			float D = 12000.f;
			const bool bHit = W->Raycast(EyePos + BeamDir * 300.f, BeamDir, 12000.f, V, Hit, N, D);
			const FVector End = bHit ? Hit : EyePos + BeamDir * 12000.f;
			if (FX)
			{
				FX->Beam(EyePos, End, FLinearColor(1.f, 0.92f, 0.7f), 70.f, 0.6f);
				FX->Beam(EyePos, End, FLinearColor(1.f, 1.f, 1.f), 25.f, 0.6f);
				FX->Flash(End, FLinearColor(1.f, 0.85f, 0.6f), 900000.f, 4000.f, 0.8f);
				FX->LightShards(End, 30, FLinearColor(1.f, 0.9f, 0.7f), 1200.f);
			}
			if (bHit)
			{
				W->CarveLine(End - BeamDir * 100.f, End + BeamDir * 1100.f, 170.f);
				if (FX) { FX->Fireball(End, 200.f); }
			}
			if (S)
			{
				S->Play(TEXT("celestial_beam"), EyePos, 1.f, 1.f, 30000.f);
				S->Play(TEXT("explosion_near"), End, 0.8f, 1.2f, 15000.f);
			}
			AEyeSurvivor::Shake(this, End, 0.9f, 4000.f);
			const float Miss = FMath::PointDistToSegment(P, EyePos, End);
			if (Miss < 180.f)
			{
				FPointDamageEvent Ev;
				Ev.Damage = 95.f;
				Ev.ShotDirection = BeamDir;
				Player->TakeDamage(Ev.Damage, Ev, nullptr, this);
			}
		}
		break;
	}
	case 2:
		BeamTime -= Dt;
		if (BeamTime <= 0.f)
		{
			BeamPhase = 0;
			BeamCooldown = FMath::FRandRange(2.5f, 4.5f);
		}
		break;
	}
}

void AEyeTerraEnemy::Move(float Dt)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W)
	{
		return;
	}
	FVector Feet = GetActorLocation();
	if (!W->IsGeneratedAt(Feet))
	{
		return; // fuori dal mondo caricato: fermo
	}
	const bool bDown = DownTime > 0.f || bDead;
	float Speed = WishSpeed;
	if (bCrawling) { Speed = FMath::Min(Speed, 140.f); }
	if (FlinchTime > 0.f) { Speed *= 0.3f; }
	const bool bGround = MoveState.bGround;
	if (!bDown && (bGround || bClimbing))
	{
		// Mantieni per un breve tratto il lato scelto per evitare oscillazioni davanti alle porte.
		if ((Team == EyeTeam::Allies || bPost) && Speed > 80.f && !bClimbing)
		{
			DetourTime -= Dt;
			if (DetourTime <= 0.f)
			{
				DetourDir = FVector::ZeroVector;
				DetourTime = 0.15f;
				const FVector Start = Feet + FVector(0,0,85);
				const auto Clear = [&](const FVector& V)
				{
					const FVector Pad(-V.Y*26.f,V.X*26.f,0.f);
					return W->LineOfSight(Start+Pad,Start+Pad+V*185.f) && W->LineOfSight(Start-Pad,Start-Pad+V*185.f);
				};
				if (!Clear(WishDir))
				{
					const float Hand = (GetUniqueID() & 1) ? 1.f : -1.f;
					for (float Angle : {42.f,-42.f,83.f,-83.f,120.f,-120.f})
					{
						const FVector Route = WishDir.RotateAngleAxis(Angle*Hand,FVector::UpVector);
						if (Clear(Route)) { DetourDir = Route; DetourTime = 0.42f; break; }
					}
				}
			}
			if (!DetourDir.IsNearlyZero()) { WishDir = DetourDir; }
		}
		const FVector WantVel = WishDir * Speed;
		const float Acc = 3000.f * Dt;
		Vel.X = FMath::FInterpConstantTo(Vel.X, WantVel.X, Dt, 3000.f);
		Vel.Y = FMath::FInterpConstantTo(Vel.Y, WantVel.Y, Dt, 3000.f);
		(void)Acc;
	}
	else if (bGround)
	{
		Vel.X = FMath::FInterpTo(Vel.X, 0.f, Dt, 4.f);
		Vel.Y = FMath::FInterpTo(Vel.Y, 0.f, Dt, 4.f);
	}
	double CorrectionZ = 0.0;
	if (bClimbing && !bDown)
	{
		Vel.Z = 450.f;
	}
	else if (JetTime > 0.f && !bDown)
	{
		Vel.Z = FMath::FInterpTo((float)Vel.Z, JetTime > 0.6f ? 330.f : -80.f, Dt, 4.f);   // sale, poi plana
	}
	else
	{
		const auto Fall = EyeTerra::AirStep(Vel.Z,Dt,5000.0,EyeTerra::GravityAt(GetActorLocation().X));
		Vel.Z = Fall.Speed;
		if (Vel.Z >= -5000.0) { CorrectionZ = Fall.DeltaZ-Vel.Z*Dt; }
	}
	Vel.Z = FMath::Max(Vel.Z, -5000.f);
	FEyeMoveResult R;
	R.bGround = bGround;
	const FVector H = (bDead || bCrawling) ? FVector(Half.X, Half.Y, FMath::Min(Half.Z, 50.f)) : Half;
	const FVector Before = Vel;
	const TSet<FIntVector>* Deck = AEyeTripRide::DeckAt(Feet);   // (Claude di Simo) gli assalitori sul ponte di un mezzo di squadra
	if (Deck) { W->SetWalkSolids(Deck); }
	W->MoveBox(Feet, Vel, H, Dt, bDown ? 14.f : 52.f, R, CorrectionZ);
	if (Deck) { W->SetWalkSolids(nullptr); }
	if (bDown)
	{
		// (Claude di Simo) il corpo che vola: sbatte sui muri, tocca terra con un tonfo e rimbalza
		if (R.bHitWall && Before.Size2D() > 350.f)
		{
			EyeImpact::Thud(this, Feet + FVector(0, 0, 60.f), -Before.GetSafeNormal2D(), Before.Size2D(), !IsCelestial() && Kind != EEyeEnemyKind::Spider);
			Vel.X = -Before.X * 0.12f; Vel.Y = -Before.Y * 0.12f;
		}
		if (R.bGround && !bGround && Before.Z < -160.f && Bounces < 2)
		{
			EyeImpact::Thud(this, Feet, FVector::UpVector, -Before.Z, Bounces == 0 && Kind != EEyeEnemyKind::Spider);
			++Bounces;
			Vel.X *= 0.6f; Vel.Y *= 0.6f;
			if (bDead) { Vel.Z = FMath::Min(-Before.Z * 0.28f, 260.f); AirSpin *= 0.4f; R.bGround = false; }
		}
		if (!bDead && !R.bGround) { DownTime = FMath::Max(DownTime, 0.4f); }   // non ci si rialza a mezz'aria (sulle lune si vola a lungo)
	}
	else { Bounces = 0; }
	// Ostacolo: si salta (le margherite) o ci si arrampica (i ragni)
	bClimbing = false;
	if (R.bHitWall && !bDown && WishSpeed > 0.f)
	{
		if (Kind == EEyeEnemyKind::Spider || (GetSoldierFaction()==2 && !bCrawling))
		{
			bClimbing = true;
			const FVector Approach=WishDir.GetSafeNormal2D();
			WallHeading=FMath::RoundToFloat(float(Approach.Rotation().Yaw)/90.f)*90.f;
			FIntVector Cell; FVector Contact, N; float Distance=0.f;
			if (W->Raycast(Feet+FVector(0,0,Half.Z*.7f),Approach,Half.X+65.f,Cell,Contact,N,Distance) && !N.IsNearlyZero() && FMath::Abs(N.Z)<.4f)
			{
				WallHeading=(-N).Rotation().Yaw;
			}
		}
		else if (R.bGround || bGround)
		{
			Vel.Z = 501.f;   // salta il muretto come prima (1,3 m) con la gravita' vera
			if (FMath::FRand() < 0.3f) { SideTimer = 0.f; }
		}
	}
	MoveState = R;
	SetActorLocation(Feet);
	// Caduto nel vuoto (sotto il mondo): via
	if (Feet.Z < -2000.f && HasAuthority())
	{
		Destroy();
	}
}

void AEyeTerraEnemy::Animate(float Dt)
{
	const float HS = bClimbing ? float(Vel.Size()) : float(Vel.Size2D());
	WallBlend=EyeMotion::Follow(WallBlend,bClimbing && !bDead && DownTime<=0.f ? 1.f : 0.f,18.f,Dt);
	if (Kind == EEyeEnemyKind::Spider)
	{
		WalkPhase += HS * Dt * 0.025f;
	}
	else
	{
		// In appoggio il piede arretra di due semi-falcate in mezzo ciclo.
		const float Span = FMath::Lerp(28.f,44.f,EyeMotion::Unit((HS-250.f)/350.f))*EyeMotion::Unit(HS/300.f);
		WalkPhase += Dt*PI*FMath::Min(HS/FMath::Max(2.f*Span,1.f),8.f);
	}
	AnimMove = FMath::FInterpTo(AnimMove, FMath::Clamp(HS / 300.f, 0.f, 1.2f), Dt, 6.f);
	if (bClimbing && !bDead && !IsCelestial())
	{
		Yaw+=FRotator::NormalizeAxis(WallHeading-Yaw)*(1.f-FMath::Exp(-16.f*Dt));
	}
	else if (!bDead && HS > 50.f && !IsCelestial())
	{
		const float MoveYaw = FMath::RadiansToDegrees(FMath::Atan2(Vel.Y, Vel.X));
		const bool bFaceTarget = bAlerted && bArmed && (Kind == EEyeEnemyKind::Raider || IsHuman());
		const float Want = bFaceTarget ? (LastSeen - GetActorLocation()).Rotation().Yaw : MoveYaw;
		Yaw = FMath::FInterpTo(Yaw, Yaw + FRotator::NormalizeAxis(Want - Yaw), Dt, 8.f);
	}
	else if (!bDead && bAlerted && bArmed && (Kind == EEyeEnemyKind::Raider || IsHuman()))
	{
		Yaw = FMath::FInterpTo(Yaw, Yaw + FRotator::NormalizeAxis((LastSeen - GetActorLocation()).Rotation().Yaw - Yaw), Dt, 6.f);
	}
	if (!IsCelestial())
	{
		SetActorRotation(FRotator(0.f, Yaw, 0.f));
	}

	// Il corpo intero: a terra, morto, strisciante, arrampicato
	float BodyPitch = 0.f;
	if (bDead || DownTime > 0.f)
	{
		FallAngle = FMath::FInterpTo(FallAngle, 88.f, Dt, bDead ? 5.f : 9.f);
	}
	else
	{
		FallAngle = FMath::FInterpTo(FallAngle, bCrawling ? 82.f : 0.f, Dt, 6.f);
	}
	// (Claude di Simo) sbalzato: gira in aria attorno al centro; a terra finisce il giro e resta disteso
	const bool bThrown = bDead || DownTime > 0.f;
	const bool bInAir = bThrown && !IsCelestial() && !MoveState.bGround;
	AirBlend = FMath::FInterpTo(AirBlend, bInAir ? 1.f : 0.f, Dt, bInAir ? 12.f : 7.f);
	if (bInAir) { AirTurn += AirSpin * Dt; }
	else if (!bThrown) { AirTurn = AirSpin = 0.f; }
	else { AirTurn = FMath::FInterpTo(AirTurn, FMath::RoundToFloat(AirTurn / 360.f) * 360.f, Dt, 12.f); }
	const float FallSign = bFallBack && !bCrawling && WallBlend < 0.01f ? 1.f : -1.f;
	BodyPitch = FallSign * FallAngle;
	BodyPitch = FMath::Lerp(BodyPitch, 90.f, WallBlend);
	const float Flinch = bDead ? 0.f : EyeMotion::Gesture(1.f-FMath::Min(1.f,FlinchTime/0.18f),0.2f);
	BodyPitch += Flinch*10.f;
	if (IsCelestial())
	{
		EyePose::Turn(Body, bDead ? FRotator(SkyTurn.Pitch, Yaw, SkyTurn.Roll) : FRotator(FMath::Sin(WalkPhase * 0.3f) * 4.f, Yaw, 0.f));
	}
	else
	{
		const float RelYaw = (bDead || DownTime > 0.f) ? FRotator::NormalizeAxis(FallDir.Rotation().Yaw + (FallSign > 0.f ? 180.f : 0.f) - Yaw) : 0.f;
		const bool bSpiderKind = Kind == EEyeEnemyKind::Spider;
		const bool bSkitter = bSpiderKind && !bDead && !bClimbing && DownTime<=0.f;
		const float PivotZ = bSpiderKind ? 0.f : FMath::Sin(FMath::DegreesToRadians(FallAngle))*20.f;
		const float Bounce = bSkitter ? 2.4f*AnimMove*FMath::Cos(2.f*WalkPhase)-4.f*Flinch : 0.f;
		const float Bank = bSkitter ? 3.2f*AnimMove*FMath::Sin(WalkPhase) : 0.f;
		const FQuat BodyQ = FRotator(BodyPitch,RelYaw,Bank).Quaternion();
		// (Astra) sul muro il corpo si appoggia alla parete girando attorno al centro
		const FVector Center(0.f,0.f,bSpiderKind ? Half.Z : 78.f);
		const FVector Anchor = Center-BodyQ.RotateVector(Center)+FVector(Half.X-Center.Z,0.f,0.f);
		if (FMath::Abs(AirTurn) > 0.5f)
		{
			const FQuat SpinQ = FRotator(BodyPitch + FallSign * AirTurn, RelYaw, Bank).Quaternion();
			const FVector Mid = FVector(0.f, 0.f, PivotZ) + BodyQ.RotateVector(Center);
			EyePose::Set(Body, Mid - SpinQ.RotateVector(Center), SpinQ);
		}
		else { EyePose::Set(Body, FMath::Lerp(FVector(0.f,0.f,PivotZ+Bounce),Anchor,WallBlend),BodyQ); }
	}

	const float T = GetWorld()->GetTimeSeconds();
	// (Claude di Simo) braccia e gambe restano indietro mentre vola; la scossa e lo sciame lo fanno contorcere
	const uint8 DeadMark = bDead ? EyeImpact::Style(DeadHit).Mark : (uint8)EyeImpact::MNone;
	const float Jerk = DeadMark == EyeImpact::MShock ? FMath::Clamp(1.8f - DeadTime, 0.f, 1.f) : (DeadMark == EyeImpact::MSwarm ? 0.6f * FMath::Clamp(3.2f - DeadTime, 0.f, 1.f) : 0.f);
	const float Trail = (FallSign > 0.f ? 1.f : -0.8f) * AirBlend;
	if (bDead && Death.bOn) { PoseDeath(Dt); }   // (Claude di Simo) ogni colpo ha la sua morte: Terra/EyeDeath.cpp
	else switch (Kind)
	{
	case EEyeEnemyKind::Spider:
	{
		for (int32 J = 0; J < Crest.Num(); ++J)
		{
			FEyeBodyPart& Fin = Parts[Crest[J]];
			if (Fin.bDetached) { continue; }
			const float Wave = FMath::Sin(T * 2.4f + J) * 4.f + AnimMove * FMath::Sin(WalkPhase) * 6.f;
			const float Spread = bDead ? -28.f : (bAlerted ? 28.f : 8.f) + Wave;
			const float Lunge = FMath::Sin(LeapTime * PI) * 22.f;
			EyePose::Turn(Fin.Pivot, FRotator(FMath::Min(FlinchTime, 0.18f) * 80.f - Lunge, 0.f, J ? Spread : -Spread));
		}
		for (int32 i = 0; i < Legs.Num(); ++i)
		{
			const int32 L = Legs[i];
			const int32 Side = (i < 4) ? -1 : 1;
			const int32 k = i % 4;
			const float Ph = WalkPhase + ((k + (Side > 0 ? 1 : 0)) % 2) * PI;
			if (Parts[L].bDetached) { continue; }
			const EyeMotion::FStep Foot = EyeMotion::Step(Ph+0.12f*k);
			const float Fold = bDead ? 0.f : EyeMotion::Gesture(1.f-LeapTime,0.32f);
			const float Swing = Foot.Reach*22.f*AnimMove*(1.f-Fold);
			const float Lift = Foot.Lift*25.f*AnimMove+Fold*(k<2 ? 31.f : 17.f);
			float Splay = bDead ? 35.f : 0.f;
			const float BaseYaw = Side * (90.f - (k - 1.5f) * 22.f);
			EyePose::Turn(Parts[L].Pivot, FRotator(Lift + Splay + (DownTime > 0.f ? FMath::Sin(T * 30.f + i) * 15.f : 0.f), BaseYaw + Swing * Side, 0.f));
		}
		break;
	}
	case EEyeEnemyKind::Wheel:
	{
		// i due anelli girano uno dentro l'altro
		SpinAngle += Dt * (bDead ? 20.f : 70.f);
		if (Rings.Num() == 3)
		{
			EyePose::Turn(Parts[Rings[0]].Pivot, FRotator(0.f, 8.f + FMath::Sin(SpinAngle * 0.012f) * 24.f, 0.f).Quaternion() * FRotator(SpinAngle * 0.35f, 0.f, 0.f).Quaternion());
			EyePose::Turn(Parts[Rings[1]].Pivot, FRotator(0.f, 90.f, SpinAngle * 0.8f));
			EyePose::Turn(Parts[Rings[2]].Pivot, FRotator(0.f, 25.f + SpinAngle * 0.5f, 72.f).Quaternion() * FRotator(-SpinAngle * 1.2f, 0.f, 0.f).Quaternion());
		}
		break;
	}
	case EEyeEnemyKind::Seraph:
	{
		// sei ali che battono, a coppie sfasate
		for (int32 i = 0; i < Wings.Num(); ++i)
		{
			const float S = (i % 2) ? 1.f : -1.f;
			if (Parts[Wings[i]].bDetached) { continue; }
			const float Beat = T*5.f-(i/2)*0.63f;
			const float Flap = (FMath::Sin(Beat)+0.21f*FMath::Sin(2.f*Beat-0.65f))*
				(bDead?3.f:19.f+FMath::Clamp(float(Vel.Z)/140.f,-5.f,9.f));
			// (Claude di Simo) a ventaglio davanti a chi guarda: una coppia in alto, una larga, una in basso
			const float Fan = ((i / 2) - 1) * 52.f;
			EyePose::Turn(Parts[Wings[i]].Pivot, FRotator(0.f, S * Flap * 0.5f, -S * (Fan + Flap * 0.45f)));
		}
		if (Head != INDEX_NONE) { EyePose::Turn(Parts[Head].Pivot, FRotator(FMath::Sin(T * 0.9f) * 5.f, FMath::Sin(T * 0.55f) * 12.f, FMath::Sin(T * 0.7f) * 9.f)); }
		break;
	}
	case EEyeEnemyKind::Celestial:
	{
		if (Head != INDEX_NONE) { EyePose::Turn(Parts[Head].Pivot, FRotator(FMath::Sin(T * 0.7f) * 6.f, T * 25.f, 0.f)); }
		for (int32 i = 0; i < Legs.Num(); ++i)
		{
			const float Ph = T * 1.6f + i * 0.7f;
			EyePose::Turn(Parts[Legs[i]].Pivot, FRotator(FMath::Sin(Ph) * 14.f, 0.f, FMath::Cos(Ph * 0.8f) * 14.f));
		}
		for (int32 i = 0; i < Arms.Num(); ++i)
		{
			const float S = (i == 0) ? -1.f : 1.f;
			EyePose::Turn(Parts[Arms[i]].Pivot, FRotator(0.f, 0.f, S * FMath::Sin(T * 2.2f) * 18.f));
		}
		break;
	}
	default:
	{
		// Umani e margherite: un passo vero. La fase avanza con la lunghezza del passo (piu' corri, piu'
		// lungo il passo e piu' alta la cadenza); il ginocchio si piega nella fase di volo e appena
		// all'appoggio; il bacino scende quando le gambe sono aperte; il busto ondeggia, ruota contro
		// le anche e si inclina in corsa; da fermi si respira e si sposta il peso.
		const bool bKneel = (Kind == EEyeEnemyKind::Mourner) && !bAlerted && HS < 30.f;
		const bool bAim = (Kind == EEyeEnemyKind::Raider || (IsHuman() && bArmed && Weapon != INDEX_NONE)) && bAlerted && !bDead && DownTime <= 0.f;
		AimBlend = FMath::FInterpTo(AimBlend,bAim ? 1.f : 0.f,Dt,9.f);
		RifleKick *= FMath::Exp(-12.f*Dt);
		// (Claude di Simo) girato da fermo rifa' i passi; parte buttandosi avanti, frena col peso indietro; ferito zoppica
		const float Spin = FMath::Abs(FRotator::NormalizeAxis(Yaw - LastYaw)) / FMath::Max(Dt, 0.001f);
		LastYaw = Yaw;
		TurnBlend = EyeMotion::Follow(TurnBlend, HS < 40.f && !bThrown ? EyeMotion::Unit((Spin - 15.f) / 70.f) : 0.f, 7.f, Dt);
		if (HS < 40.f) { WalkPhase += Dt * 8.f * TurnBlend; }
		{
			const FVector VL = GetActorRotation().UnrotateVector(FVector(Vel.X, Vel.Y, 0.f));
			const FVector2f Push = FVector2f(VL.X, VL.Y) - GaitVel;
			GaitVel += Push * EyeMotion::Blend(6.f, Dt);
			GaitTilt += (FVector2f(FMath::Clamp(Push.X * 0.05f, -12.f, 13.f), FMath::Clamp(Push.Y * 0.045f, -11.f, 11.f)) - GaitTilt) * EyeMotion::Blend(12.f, Dt);
		}
		HitFront *= FMath::Exp(-7.f * Dt);
		HitSide *= FMath::Exp(-7.f * Dt);
		FullHealth = FMath::Max(FullHealth, Health);
		HurtBlend = EyeMotion::Follow(HurtBlend, bDead ? 0.f : EyeMotion::Unit((0.45f - Health / FullHealth) / 0.3f), 2.f, Dt);
		const float Lateral = FMath::Clamp(float(FVector::DotProduct(Vel,GetActorRightVector()))/380.f,-1.f,1.f);
		const float ForwardWeight = FMath::Clamp(float(FVector::DotProduct(Vel,GetActorForwardVector()))/FMath::Max(1.f,HS),-1.f,1.f);
		const float M = AnimMove;
		const float Run = FMath::Clamp((HS - 250.f) / 350.f, 0.f, 1.f);
		const float LegReach = FMath::Lerp(28.f,44.f,Run)*EyeMotion::Unit(M);
		const float Planted = LegReach*EyeMotion::Support(WalkPhase);
		const float Ready = AimBlend * (1.f - 0.55f * FMath::Min(M, 1.f)), Rest01 = 1.f - EyeMotion::Unit(M / 0.35f);
		const float LegHeight = FMath::Sqrt(85.f*85.f-Planted*Planted) - (bThrown ? 0.f : 8.f * Ready + 2.f * HurtBlend + HurtBlend * FMath::Min(M, 1.f) * 6.f * FMath::Max(0.f, -FMath::Sin(WalkPhase)));

		// (Claude di Manu) ogni piede segue il suo gradino, e da fermi non striscia quando il busto si gira. Solo da vicino e per chi ha due gambe
		{
			const APawn* Eyes = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
			const bool bFeet = Legs.Num() == 2 && (!bModelBody || GetSoldierFaction() == 0 || GetSoldierFaction() > 2) && !bDead && !bThrown && !bKneel && !bCrawling && !bClimbing && AirBlend < 0.2f && (!Eyes || FVector::DistSquared(Eyes->GetActorLocation(), GetActorLocation()) < FMath::Square(4500.f));
			if (bFeet)
			{
				const FTransform At = GetActorTransform();
				FVector FootAt[2];
				for (int32 i = 0; i < 2; ++i)
				{
					const EyeMotion::FStep St = EyeMotion::Step(WalkPhase + (i == 0 ? 0.f : PI));
					FootAt[i] = At.TransformPosition(FVector(St.Reach * LegReach * ForwardWeight, (i == 0 ? -10.f : 10.f) + St.Reach * LegReach * Lateral, 0.f));
				}
				const float FeetZ = float(At.GetLocation().Z);
				const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
				Stance.Tick(Dt, FootAt, FeetZ, float(At.Rotator().Yaw), HS, MoveState.bGround, [&](const FVector& P, float& Z)
				{
					if (!VW) { return false; }
					Z = VW->GroundNear(FVector(P.X, P.Y, FeetZ), 52.f);
					return true;
				});
			}
			else { Stance.Reset(); }
		}
		for (int32 i = 0; i < Legs.Num(); ++i)
		{
			const int32 UL = Legs[i];
			const float Ph = WalkPhase + (i == 0 ? 0.f : PI);
			if (Parts[UL].bDetached) { continue; }
			const EyeMotion::FStep Foot = EyeMotion::Step(Ph);
			const float Weak = i == 1 ? HurtBlend : 0.f;   // la destra ferita: mezzo passo, striscia
			const float Stand = (i == 0 ? 1.f : -1.f) * FMath::Lerp(5.f, 15.f, Ready) * Rest01;   // da fermo un piede davanti all'altro
			const EyeMotion::FLeg Leg = EyeMotion::Solve(Foot.Reach*LegReach*ForwardWeight*(1.f-0.4f*Weak) + Stand,
				LegHeight-Foot.Lift*(LegReach*0.52f*(1.f-0.6f*Weak) + 9.f*TurnBlend) - Stance.Up[FMath::Min(i, 1)],44.f,43.f);

			float Hip = Leg.Hip;
			float Knee = -Leg.Knee;
			if (M < 0.05f && !bDead) { Hip += (i == 0 ? 1.f : -1.f) * FMath::Sin(T * 0.35f) * 1.5f; }   // il peso che passa da un piede all'altro
			if (bKneel) { Hip = 85.f; Knee = 100.f; }
			if (!MoveState.bGround && !bThrown) { Hip = i == 0 ? 35.f : 10.f; Knee = i == 0 ? 70.f : 30.f; }   // in aria: una gamba raccolta, l'altra pronta ad atterrare
			if (AirBlend > 0.01f || Jerk > 0.f)
			{
				Hip = FMath::Lerp(Hip, (i == 0 ? 52.f : 30.f) * FMath::Sign(Trail), FMath::Abs(Trail)) + Jerk * FMath::Sin(T * 37.f + i * 2.f) * 24.f;
				Knee = FMath::Lerp(Knee, i == 0 ? 38.f : 16.f, AirBlend) + Jerk * 18.f * (1.f + FMath::Sin(T * 31.f + i));
			}
			EyePose::Turn(Parts[UL].Pivot, FRotator(Hip, (i == 0 ? -7.f : 7.f) * Rest01 * (1.f + Ready) + Stance.Yaw, -Foot.Reach*Lateral*19.f + (i == 0 ? -3.f : 3.f) * Rest01));
			for (int32 c = 0; c < Parts.Num(); ++c)
			{
				if (Parts[c].Parent == UL && !Parts[c].bDetached) { EyePose::Turn(Parts[c].Pivot, FRotator(-Knee, 0.f, 0.f)); }
			}
		}
		for (int32 i = 0; i < Arms.Num(); ++i)
		{
			const int32 U = Arms[i];
			if (Parts[U].bDetached) { continue; }
			const float S = (i == 0) ? -1.f : 1.f;
			// le braccia contro le gambe, piu' larghe e piegate in corsa; da fermi pendono e respirano
			float Sh = -FMath::Sin(WalkPhase) * FMath::Lerp(22.f, 48.f, Run) * FMath::Min(M, 1.f) * S + Run * 12.f;
			float Roll = S * (4.f + Run * 6.f);
			if (M < 0.05f) { Sh = 3.f + FMath::Sin(T * 1.1f + i) * 1.5f; }
			Sh = FMath::Lerp(Sh,75.f + FMath::Sin(T*1.7f)*1.2f + RifleKick*6.f,AimBlend);
			Roll = FMath::Lerp(Roll,S * -15.f,AimBlend);
			if (Kind == EEyeEnemyKind::Cutter && bAlerted && AttackTimer > 0.48f)
			{
				const float Slash = EyeMotion::Unit((1.1f-AttackTimer)/0.62f);
				if (i==1) { Sh = FMath::Lerp(132.f,-34.f,EyeMotion::Ease(Slash/0.48f)); Sh = FMath::Lerp(Sh,12.f,EyeMotion::Ease((Slash-0.48f)/0.52f)); }
				Roll += S*EyeMotion::Gesture(Slash,0.4f)*27.f;
			}
			if (bKneel) { Sh = 40.f + FMath::Sin(T * 1.3f + i) * 6.f; Roll = S * 20.f; }
			if (AirBlend > 0.01f) { Sh = FMath::Lerp(Sh, Trail > 0.f ? 96.f + FMath::Sin(T * 9.f + i * 2.f) * 16.f : -55.f, AirBlend); Roll = FMath::Lerp(Roll, S * 34.f, AirBlend); }
			if (Jerk > 0.f) { Sh += Jerk * FMath::Sin(T * 41.f + i * 3.f) * 38.f; Roll += Jerk * FMath::Sin(T * 33.f + i) * 22.f; }
			if (bCrawling && !bDead) { Sh = 160.f + FMath::Sin(T * 4.f + i * PI) * 30.f; }
			EyePose::Turn(Parts[U].Pivot, FMath::RInterpTo(Parts[U].Pivot->GetRelativeRotation(), FRotator(Sh, 0.f, Roll), Dt, 18.f));
		}
		if (Torso != INDEX_NONE && Head != INDEX_NONE && !Parts[Head].bDetached)
		{
			float Bow = 0.f;
			if (bKneel) { Bow = -35.f + FMath::Sin(T * 2.7f) * 4.f; } // singhiozzi
			const float Mv = FMath::Min(M, 1.f);
			const float Bob = (LegHeight-85.f)*Mv + FMath::Sin(T * 1.6f) * 0.6f * (1.f - Mv);   // giu' a gambe aperte; il respiro
			const float Lean = FMath::Lerp(-Run*10.f*Mv*ForwardWeight,-7.f + AimTilt * 0.3f,AimBlend)+RifleKick*2.5f - GaitTilt.X - HurtBlend*7.f - HitFront*17.f - TurnBlend*2.f;                                  // in corsa ci si butta avanti
			const float Sway = FMath::Sin(WalkPhase)*3.f*Mv + Lateral*4.f + GaitTilt.Y + HitSide*13.f + HurtBlend*(3.f + 4.f*Mv*FMath::Max(0.f, -FMath::Sin(WalkPhase)));                                 // il peso da un lato all'altro
			const float Twist = FMath::Sin(WalkPhase) * FMath::Lerp(5.f, 10.f, Run) * Mv + HitSide*12.f;        // le spalle contro le anche
			// la testa resta piu' ferma del busto (gli occhi stabilizzano)
			// (Claude di Simo) chi non ha nessuno da mirare si guarda intorno (ognuno coi suoi tempi); chi mira segue il bersaglio; chi ricarica guarda le mani
			const float Own = GetUniqueID() % 97 * 0.37f;
			const float Look = bDead || bKneel || Loose.Any() ? 0.f : (FMath::Sin(T * 0.43f + Own) + 0.6f * FMath::Sin(T * 0.97f + Own * 2.f)) * 20.f * (1.f - AimBlend) * (1.f - 0.6f * Mv);
			const float Down = ReloadAnim > 0.f ? 24.f * EyeMotion::Gesture(1.f - ReloadAnim / 1.5f, 0.35f) : 0.f;
			EyePose::Turn(Parts[Head].Pivot, FRotator(Bow * 0.6f - Lean * 0.75f + AimTilt * 0.5f * AimBlend - Down, -Twist * 0.7f + Look,
 FMath::Sin(T * 0.8f) * 4.f * (1.f - Mv) - Sway * 0.6f));
			EyePose::Turn(Parts[Torso].Pivot, FRotator(bKneel ? Bow * 0.5f : Lean, Twist, Sway));
			if (bKneel) { EyePose::Place(Parts[Torso].Pivot, FVector(0, 0, 60)); }
			else if (!bDead) { EyePose::Place(Parts[Torso].Pivot, FVector(0, 0, 96.f - Stance.Drop + FMath::Lerp(LegHeight - 85.f, Bob, FMath::Min(M, 1.f)) + (1.f - FMath::Min(M, 1.f)) * FMath::Sin(T * 1.6f) * 0.5f)); }
		}
		if (!bThrown && !bKneel && !bCrawling) { PoseHands(Dt, Run, FMath::Min(M, 1.f)); }
		break;
	}
	}

	// I monconi spruzzano
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		for (int32 i = Bleeders.Num() - 1; i >= 0; --i)
		{
			FEyeBleeder& B = Bleeders[i];
			B.Time -= Dt;
			if (B.Time <= 0.f || !B.At)
			{
				Bleeders.RemoveAtSwap(i);
				continue;
			}
			if (FMath::FRand() < 0.6f)
			{
				FX->Blood(B.At->GetComponentLocation(), B.At->GetUpVector() + FMath::VRand() * 0.3f, 2, 350.f * B.Time, 0.25f, B.bDark);
			}
		}
	}
	PoseHeld(Dt);
	PoseAlive(Dt);
	UpdateReactions(Dt);   // REAZIONI AI POTERI: colore e movimento sopra l'animazione
}

// ----------------------------------------------------------------------
// (Claude di Simo) LE MANI: il fucile e' una cosa vera, tenuta con due mani. Punta in alto e in basso, sta basso quando non c'e'
// nessuno, il rinculo lo spinge nella spalla, e ogni tanto si cambia il caricatore. I gomiti si piegano da soli (EyeBody::Bend).
// ----------------------------------------------------------------------
void AEyeTerraEnemy::PoseHands(float Dt, float Run, float Move)
{
	const int32 F = GetSoldierFaction();
	if (F == 1 || F == 2 || Torso == INDEX_NONE || Kind == EEyeEnemyKind::Cutter) { return; }
	const float T = GetWorld()->GetTimeSeconds() + GetUniqueID() % 89 * 0.41f;
	auto Fore = [this](int32 U) { for (int32 c = 0; c < Parts.Num(); ++c) { if (Parts[c].Parent == U && Parts[c].bArm) { return c; } } return (int32)INDEX_NONE; };
	const bool bGun = Weapon != INDEX_NONE && !Parts[Weapon].bDetached && bArmed;
	if (!bGun)
	{
		// a mani vuote: il gomito si piega col passo, di piu' in corsa
		for (int32 i = 0; i < Arms.Num(); ++i)
		{
			const int32 Lo = Fore(Arms[i]);
			if (Parts[Arms[i]].bDetached || Lo == INDEX_NONE || Parts[Lo].bDetached) { continue; }
			const float S = i == 0 ? -1.f : 1.f;
			EyePose::Turn(Parts[Lo].Pivot, FRotator(FMath::Lerp(11.f + FMath::Sin(T * 0.9f + i) * 3.f, 18.f + Run * 62.f - S * FMath::Sin(WalkPhase) * 12.f, Move), 0.f, 0.f));
		}
		return;
	}
	// dove punta: il bersaglio dall'altezza degli occhi
	const FVector To = LastSeen - (GetActorLocation() + FVector(0.f, 0.f, 130.f));
	const float WantTilt = AimBlend > 0.05f && HasAuthority() ? FMath::Clamp(float(To.Rotation().Pitch), -38.f, 48.f) : 0.f;
	AimTilt = EyeMotion::Follow(AimTilt, WantTilt, 10.f, Dt);
	// il caricatore: ogni tanti colpi, appena finisce la raffica
	if (ShotsFired >= 13 && RiteSide() != 1 && RiteSide() != 2 && BurstLeft <= 0 && ReloadAnim <= 0.f && !bMarksman)
	{
		ShotsFired = 0;
		ReloadAnim = 1.5f;
		bReloadClick = false;
		FireTimer = FMath::Max(FireTimer, 1.6f);
	}
	ReloadAnim = FMath::Max(0.f, ReloadAnim - Dt);
	const float Rl = 1.f - ReloadAnim / 1.5f, Work = ReloadAnim > 0.f ? EyeMotion::Gesture(Rl, 0.22f) : 0.f;
	if (ReloadAnim > 0.f && Rl > 0.35f && !bReloadClick)
	{
		bReloadClick = true;
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("reload_mag"), GetActorLocation() + FVector(0.f, 0.f, 120.f), 0.55f, 1.f, 1800.f); }
	}
	// il fucile rispetto al petto: alla spalla quando mira, di traverso e basso quando no, dondola col passo. Il petto e' gia' inclinato: si toglie
	const FRotator Chest = Parts[Torso].Pivot->GetRelativeRotation();
	const float Aim = AimBlend, Bob = FMath::Sin(WalkPhase * 2.f) * Move;
	const FVector Rest(20.f, 6.f, FMath::Lerp(17.f, 21.f, Run) + Bob * 1.2f), Up(20.f - RifleKick * 5.f, 11.f, 37.f + Bob * 0.6f);
	const FVector At = FMath::Lerp(Rest, Up, Aim) + FVector(-3.f, -2.f, -5.f) * Work;
	const FQuat Held = FRotator(FMath::Lerp(FMath::Lerp(-31.f, 22.f, Run) + FMath::Sin(T * 1.4f) * 1.5f, 0.f, Aim), FMath::Lerp(-38.f, 0.f, Aim), 0.f).Quaternion();
	const FQuat Aimed = Chest.Quaternion().Inverse() * FRotator(AimTilt + RifleKick * 4.f, 0.f, 0.f).Quaternion();
	const FQuat Gun = FQuat::Slerp(Held, Aimed, Aim) * FRotator(16.f * Work, 0.f, 28.f * Work).Quaternion();
	EyePose::Set(Parts[Weapon].Pivot, At, Gun);
	// le mani sul fucile; la sinistra va alla cintura a prendere il caricatore e lo batte sotto
	const FVector Grip = At + Gun.RotateVector(FVector(-3.f, 0.f, -7.f));
	FVector Front = At + Gun.RotateVector(FVector(bMarksman ? 27.f : 23.f, 0.f, -3.f));
	if (Work > 0.f)
	{
		const FVector Belt(9.f, -17.f, 1.f), Well = At + Gun.RotateVector(FVector(7.f, 0.f, -11.f));
		const float Go = EyeMotion::Ease(Rl / 0.25f), Back = EyeMotion::Ease((Rl - 0.38f) / 0.22f), Closed = EyeMotion::Ease((Rl - 0.74f) / 0.2f);
		Front = FMath::Lerp(FMath::Lerp(FMath::Lerp(Front, Belt, Go), Well, Back), Front, Closed);
	}
	for (int32 i = 0; i < Arms.Num() && i < 2; ++i)
	{
		const int32 U = Arms[i], Lo = Fore(U);
		if (Parts[U].bDetached || Lo == INDEX_NONE) { continue; }
		const float S = i == 0 ? -1.f : 1.f;
		FQuat QU, QF;
		EyeBody::Bend(FVector(0.f, S * 22.f, 54.f), i == 0 ? Front : Grip, FVector(-0.35f, S * 0.75f, -0.75f), 30.f, 32.f, QU, QF);
		EyePose::Turn(Parts[U].Pivot, QU);
		if (!Parts[Lo].bDetached) { EyePose::Turn(Parts[Lo].Pivot, QU.Inverse() * QF); }
	}
}

void AEyeTerraEnemy::SetPartsCollision(bool bOn)

{
	for (FEyeBodyPart& P : Parts)
	{
		if (P.bDetached) { continue; }
		for (UStaticMeshComponent* M : P.Meshes)
		{
			if (!M || !M->GetVisibleFlag()) { continue; }
			if (bOn) { EyeBlocks::Wake(M); }
			M->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
			if (!bOn) { EyeBlocks::Sleep(M); }
		}
	}
}

void AEyeTerraEnemy::SlimParts()
{
	for (FEyeBodyPart& P : Parts)
	{
		if (P.bDetached || !EyeBlocks::MeshOf(P.Pivot)) { continue; }
		auto Vol = [](const UStaticMeshComponent& M) { const FVector S = M.GetRelativeScale3D().GetAbs(); return S.X * S.Y * S.Z; };
		P.Meshes.RemoveAll([](const UStaticMeshComponent* M) { return !IsValid(M); });
		P.Meshes.Sort([&Vol](const UStaticMeshComponent& A, const UStaticMeshComponent& B) { return Vol(A) > Vol(B); });
		TArray<UStaticMeshComponent*> Keep;
		const int32 MaxBoxes = (&P == &Parts[FMath::Max(0, Torso)]) ? 4 : 2;
		for (UStaticMeshComponent* M : P.Meshes)
		{
			bool bKeep = Keep.Num() < MaxBoxes && (Keep.IsEmpty() || M->GetRelativeScale3D().GetAbsMax() > 0.07f);
			for (const UStaticMeshComponent* K : Keep)
			{
				// gia' dentro una piu' grossa: non serve
				if (!bKeep) { break; }
				const FVector C = K->GetRelativeTransform().InverseTransformPosition(M->GetRelativeLocation());
				bKeep = C.GetAbsMax() > 42.f;
			}
			if (bKeep)
			{
				M->SetHiddenInGame(true);   // fuori dalla scena: resta solo per i colpi
				Keep.Add(M);
			}
			else
			{
				PartOfMesh.Remove(M);
				M->DestroyComponent();
			}
		}
		// (Claude di Manu) braccia, gambe, testa: un bersaglio solo, grande come i due che teneva
		if (Keep.Num() == 2 && MaxBoxes == 2)
		{
			const FBox Unit(FVector(-50.f), FVector(50.f));
			const FBox B = Unit.TransformBy(Keep[0]->GetRelativeTransform()) + Unit.TransformBy(Keep[1]->GetRelativeTransform());
			PartOfMesh.Remove(Keep[1]);
			Keep[1]->DestroyComponent();
			Keep.SetNum(1);
			Keep[0]->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
			Keep[0]->SetRelativeTransform(FTransform(FQuat::Identity, B.GetCenter(), B.GetSize() / 100.f));
		}
		P.Meshes = MoveTemp(Keep);
	}
}

extern int32 GEyePose;   // (Claude di Simo) la prova delle pose: Terra/EyePosaTest.cpp
extern float GEyePoseTime, GEyePoseSpeed;

void AEyeTerraEnemy::Tick(float DeltaSeconds)
{
	if (GEyePose >= 0)
	{
		const float Dt = FMath::Min(DeltaSeconds, 0.05f);
		EyePose::FOnce Once(RootComponent);
		if (bModelBody) { TickModelBody(Dt); }
		Vel = FRotator(0.f, 25.f, 0.f).Vector() * GEyePoseSpeed * (GEyePose == 5 ? -0.7f : 1.f);
		MoveState.bGround = true;
		bAlerted = GEyePose == 3 || GEyePose == 4 || GEyePose == 5 || GEyePose == 6 || GEyePose == 8;
		LastSeen = GetActorLocation() + FRotator(GEyePose == 4 ? 35.f : 0.f, GEyePose == 8 ? 25.f + GEyePoseTime * 150.f : 25.f, 0.f).Vector() * 3000.f + FVector(0.f, 0.f, 130.f);
		if (GEyePose == 3 && FMath::Fmod(GEyePoseTime, 0.3f) < Dt) { RifleKick = 1.f; }
		BurstLeft = 0;
		ShotsFired = GEyePose == 6 && GEyePoseTime < 0.1f ? 20 : 0;
		if (GEyePose == 7) { Health = FullHealth * 0.12f; } else { Health = FMath::Max(Health, FullHealth); }
		Animate(Dt);
		return;
	}
	if (SlimTimer > 0.f && (SlimTimer -= DeltaSeconds) <= 0.f && ReactSaved.IsEmpty()) { SlimParts(); }
	if (SlowTime > 0.f)
	{
		// il tempo dell'orologio vero, non quello rallentato
		SlowTime -= DeltaSeconds / FMath::Max(CustomTimeDilation, 0.01f);
		if (SlowTime <= 0.f) { CustomTimeDilation = 1.f; }
	}
	Super::Tick(DeltaSeconds);
	if (DotTime > 0.f || MeltTime > 0.f || PinTime > 0.f || HaltTime > 0.f) { TickAfflict(FMath::Min(DeltaSeconds, 0.2f)); }
	if (SoldierRole != RoleNone || GearShown != RoleNone || PanicTime > 0.f || Spurred > 0.f) { TickRole(FMath::Min(DeltaSeconds, 0.2f)); }   // (Claude di Simo) i ruoli
	if (!HasAuthority())
	{
		EyePose::FOnce Once(RootComponent);
		if (bModelBody || FlyModels.Num() > 0) { TickModelBody(FMath::Min(DeltaSeconds, 0.1f)); }
		TickRemote(FMath::Min(DeltaSeconds, 0.1f));
		return;
	}
	if (AEyeSpacePirateShip* Ship=Cast<AEyeSpacePirateShip>(GetOwner()))
    {
        const float Frame=FMath::Min(DeltaSeconds,.05f);
        EyePose::FOnce Once(RootComponent);
        if (bModelBody || FlyModels.Num() > 0) { TickModelBody(FMath::Min(DeltaSeconds, 0.1f)); }
        if (bDead)
        {
            DeadTime+=Frame;
            // (Claude di Simo) sbalzato sul ponte: rotola, sbatte, e se passa la murata va alla deriva nello spazio (li' non c'e' gravita')
            if (!DeckVel.IsNearlyZero(5.f) || DeckHigh>0.f || bOverboard)
            {
                const int32 Lv=int32(Post.Z);
                if (bOverboard) { SetActorLocation(GetActorLocation()+(DeckVel+Ship->GetVelocity())*Frame); AirTurn+=AirSpin*Frame; }
                else
                {
                    const FVector From=Ship->DeckPoint(Post.X,Post.Y,Lv);
                    const FVector Step=Ship->ToShip(From+FVector(DeckVel.X,DeckVel.Y,0)*Frame)-Ship->ToShip(From);
                    const FVector Next=Post+FVector(Step.X,Step.Y,0);
                    DeckVel.Z-=620.f*Frame;
                    DeckHigh+=DeckVel.Z*Frame;
                    MoveState.bGround=DeckHigh<=0.f;
                    if (DeckHigh<=0.f)
                    {
                        DeckHigh=0.f;
                        if (DeckVel.Z<-160.f && Bounces<2) { EyeImpact::Thud(this,From,FVector::UpVector,-DeckVel.Z,true); ++Bounces; DeckVel*=FVector(.6,.6,-.28); }
                        else { DeckVel=FVector(FMath::FInterpTo((float)DeckVel.X,0.f,Frame,4.f),FMath::FInterpTo((float)DeckVel.Y,0.f,Frame,4.f),0); }
                    }
                    if (Ship->IsWalkable(Next.X,Next.Y,Lv)) { Post.X=Next.X; Post.Y=Next.Y; SetActorLocation(Ship->DeckPoint(Post.X,Post.Y,Lv)+FVector(0,0,DeckHigh)); }
                    else if (const FVector Out=From+FVector(0,0,DeckHigh+70.f)+DeckVel.GetSafeNormal2D()*110.f; !Ship->HitsHull(Out))
                    { bOverboard=true; MoveState.bGround=false; DeckVel.Z=FMath::Max(DeckVel.Z,60.); }
                    else
                    {
                        if (DeckVel.Size2D()>350.f) { EyeImpact::Thud(this,From+FVector(0,0,60),-DeckVel.GetSafeNormal2D(),DeckVel.Size2D(),true); }
                        DeckVel.X*=-.12; DeckVel.Y*=-.12;
                        SetActorLocation(From+FVector(0,0,DeckHigh));
                    }
                }
            }
            DeadFx(Frame);
            Animate(Frame);
            if (DeadTime>10.f) { Destroy(); }
            return;
        }
        if (GetSoldierFaction()!=Ship->GetFaction()) { MakeSoldier(Ship->GetFaction(),false); }
        FlinchTime=FMath::Max(0.f,FlinchTime-Frame);
        DownTime=FMath::Max(0.f,DownTime-Frame);
        FireTimer-=Frame; TargetTimer-=Frame;
        const int32 Level=int32(Post.Z);   // (Claude di Manu) il livello dell'incrociatore dove sta di guardia
        const FVector Origin=Ship->DeckPoint(Post.X,Post.Y,Level);
        const FVector SightOrigin=Origin+FVector(0,0,143);
        auto Visible=[&](AEyeSurvivor* S)
        {
            if (!S || S->IsDead() || S->IsRiding() || S->GetFaction()==Ship->GetFaction() ||
                !Ship->ContainsFeet(S->GetActorLocation()) || S->IsCloaked()) { return false; }
            const FVector Aim=S->GetActorLocation()+FVector(0,0,116);
            const double Gap=FVector::Dist(Aim,SightOrigin);
            if (Gap>3100) { return false; }
            const int32 Count=FMath::CeilToInt(Gap/18.);
            for (int32 J=1;J<Count;++J)
            {
                if (Ship->HitsHull(FMath::Lerp(SightOrigin,Aim,double(J)/Count))) { return false; }
            }
            return true;
        };
        if (TargetTimer<=0)
        {
            TargetTimer=.24f;
            TArray<AEyeSurvivor*> Players;
            EyeNet::Survivors(this,Players);
            float Best=3200;
            AEyeSurvivor* Pick=nullptr;
            for (auto* S:Players)
            {
                if (!Visible(S)) { continue; }
                const float Gap=FVector::Dist(S->GetActorLocation(),Origin);
                if (Gap<Best) { Pick=S; Best=Gap; }
            }
            if (Target.Get()!=Pick) { FireTimer=.85f; BurstLeft=0; }
            Target=Pick;
        }
        auto* Threat=Cast<AEyeSurvivor>(Target.Get());
        bAlerted=Threat!=nullptr;
        if (Threat) { LastSeen=Threat->GetActorLocation(); }
        const float Phase=GetWorld()->GetTimeSeconds()*.64f+GetUniqueID()%31;
        FVector Goal=Home+FVector(FMath::Sin(Phase)*3.6,FMath::Cos(Phase*.75f)*1.6,0);
        if (Threat)
        {
            const FVector Delta=(Ship->ToShip(LastSeen)-Post).GetSafeNormal2D();
            Goal=FVector::Dist2D(LastSeen,Origin)>950 ? Post+Delta*3. : Post;
        }
        const FVector Direction=(Goal-Post).GetSafeNormal2D();
        const FVector Step=Direction*(Frame*(Threat?4.8f:2.f));
        if (DownTime<=0 && FlinchTime<=0 && FVector::Dist2D(Goal,Post)>.22f)
        {
            const FVector Next=Post+Step;
            if (Ship->IsWalkable(Next.X,Next.Y,Level) && Ship->IsWalkable(Next.X+.55*Direction.X,Next.Y+.55*Direction.Y,Level))
            { Post=Next; }
        }
        const FVector Feet=Ship->DeckPoint(Post.X,Post.Y,Level);
        Vel=(Feet-Origin)/FMath::Max(.001f,Frame);
        const FVector Look=Threat?LastSeen-Feet:Vel;
        if (Look.SizeSquared2D()>1) { Yaw=FMath::FixedTurn(Yaw,Look.Rotation().Yaw,300.f*Frame); }
        SetActorLocationAndRotation(Feet,FRotator(0,Yaw,0));
        if (Threat && FireTimer<=0 && DownTime<=0 && FlinchTime<=0 && Visible(Threat) &&
            FVector::DotProduct(GetActorForwardVector(),Look.GetSafeNormal2D())>.94)
        {
            if (BurstLeft<=0) { BurstLeft=3; }
            FireBurstShot(Threat);
            FireTimer=--BurstLeft>0?.16f:FMath::FRandRange(1.7f,2.7f);
        }
        Animate(Frame);
        if (EyeNet::IsNet(this)) { WriteNet(); }
        return;
    }
    if (EyeNet::IsNet(this)) { WriteNet(); }
	// i lontani pensano piu' di rado (vedi in fondo): il loro passo di tempo e' piu' lungo
	const float Dt = FMath::Min(DeltaSeconds, PrimaryActorTick.TickInterval > 0.f ? 0.25f : 0.05f);
	// il giocatore a cui badare: in rete il piu' vicino (gli alleati: chi li ha reclutati)
	AEyeSurvivor* Player = EyeNet::IsNet(this) ? EyeNet::NearestSurvivor(this, GetActorLocation()) : ThePlayer(GetWorld());
	if (Team == EyeTeam::Allies && Leader.IsValid() && !Leader->IsDead()) { Player = Leader.Get(); }
	FlinchTime = FMath::Max(0.f, FlinchTime - Dt);
	HitSum = FMath::Max(0.f, HitSum - 160.f * Dt);
	KnockRest = FMath::Max(0.f, KnockRest - Dt);
	LeapTime = FMath::Max(0.f, LeapTime - Dt);
	JetTime = FMath::Max(0.f, JetTime - Dt);
	JetRest = FMath::Max(0.f, JetRest - Dt);
	if (bDead)
	{
		EyePose::FOnce Once(RootComponent);
		if (bModelBody || FlyModels.Num() > 0) { TickModelBody(FMath::Min(DeltaSeconds, 0.1f)); }
		DeadTime += Dt;
		WishDir = FVector::ZeroVector;
		if (IsCelestial())
		{
			FallFromSky(Dt);
			if (SkyFall == 2) { return; }   // a terra: resta com'e' caduto
		}
		else { Move(Dt); DeadFx(Dt); }
		Animate(Dt);
		return;
	}
	TickMate(Dt);
	if (MateSlot < 0) { TickWounded(Dt); if (bDead) { return; } }
	const bool bHeld = TickHeld(Dt);
	if (DownTime > 0.f && !bCrawling && !bHeld)
	{
		DownTime -= Dt;
		if (DownTime <= 0.f) { FallAngle = 60.f; }
	}
	if (HackTime > 0.f)
	{
		HackTime -= Dt;
		if (HackTime <= 0.f)
		{
			// l'effetto finisce: torna quello che era
			Team = TeamBeforeHack;
			bHostileToPlayer = bHostileBeforeHack;
			Target = nullptr;
			if (Glow && !IsCelestial()) { Glow->SetIntensity(0.f); }
		}
	}
	// (Edward) GUERRA CONDIVISA: gli angeli (Fedeli) inseguono il giocatore ostile piu' vicino, non chi e' dei Fedeli
	AEyeSurvivor* Prey = nullptr;
	if (IsCelestial())
	{
		TArray<AEyeSurvivor*> All;
		if (EyeNet::IsNet(this)) { EyeNet::Survivors(this, All); } else if (Player) { All.Add(Player); }
		float BestPrey = TNumericLimits<float>::Max();
		for (AEyeSurvivor* S : All)
		{
			if (!S || S->IsDead() || !IsHostileTo(S)) { continue; }
			const float D = FVector::DistSquared(S->GetActorLocation(), GetActorLocation());
			if (D < BestPrey) { BestPrey = D; Prey = S; }
		}
	}
	if (!bHeld && !IsCelestial() && (DownTime <= 0.f || bCrawling)) { Think(Dt, Player); RoleAfterThink(Dt); }   // spara da dov'era: la posa e' ancora quella intera
	if (IsActorBeingDestroyed()) { return; }
	EyePose::FOnce Once(RootComponent);
	if (Kind == EEyeEnemyKind::Seraph)
	{
		ThinkSeraph(Dt, Prey);
	}
	else if (Kind == EEyeEnemyKind::Wheel)
	{
		ThinkWheel(Dt, Prey);
	}
	else if (IsCelestial())
	{
		ThinkCelestial(Dt, Prey);
	}
	else
	{
		Move(Dt);
	}
	// Il livello di dettaglio: vicino l'animazione a ogni fotogramma, oltre 35 m una volta su due;
	// oltre 150 m (dentro il fumo, non si vede) i pezzi smettono anche di prendere colpi
	const float PD = Player ? FVector::Dist(GetActorLocation(), Player->GetActorLocation()) : 0.f;
	if (!bFarAway && PD > 16000.f) { bFarAway = true; SetPartsCollision(false); }
	else if (bFarAway && PD < 14000.f) { bFarAway = false; SetPartsCollision(true); }
	// e pensano di rado: 30 volte al secondo oltre 50 m, 10 oltre 100 m (vicino: ogni fotogramma)
	const float WantInterval = PD > 10000.f ? 0.1f : (PD > 5000.f ? 0.033f : 0.f);
	if (!FMath::IsNearlyEqual(PrimaryActorTick.TickInterval, WantInterval)) { SetActorTickInterval(WantInterval); }
	const int32 Every = PD > 3500.f ? 2 : 1;
	// chi non si vede (dietro di te, dietro un muro, sopra la metro) non muove le ossa:
	// l'animazione e' solo per gli occhi
	bool bSeen = true;
	for (const FEyeBodyPart& BP : Parts)
	{
		// (le scatole non si disegnano: conta la mesh a blocchi del pezzo)
		const UPrimitiveComponent* Vis = BP.Meshes.Num() ? BP.Meshes[0] : nullptr;
		// coi modelli di Blender i vecchi cubetti sono nascosti: conta il modello (prima braccia e gambe restavano ferme)
		for (USceneComponent* Ch : BP.Pivot->GetAttachChildren())
		{
			if (bModelBody ? (Ch && Ch->ComponentHasTag(TEXT("EyeModel"))) : Ch && Ch->IsA<UEyeBlockMesh>()) { Vis = Cast<UPrimitiveComponent>(Ch); if (Vis) { break; } }
		}
		if (Vis) { bSeen = Vis->WasRecentlyRendered(0.25f); break; }
	}
	AnimSkipDt += Dt;
	if (HitHold > 0.f && !bDead) { HitHold -= Dt; AnimSkipDt = 0.f; }   // il fermo sul colpo: tutti lo vedono, anche in rete, senza rallentare nessuno
	else if ((bSeen && ++AnimFrame % Every == 0) || FlinchTime > 0.f)
	{
		if (bModelBody) { TickModelBody(FMath::Min(AnimSkipDt, 0.2f)); }
		Animate(FMath::Min(AnimSkipDt, 0.2f));
		AnimSkipDt = 0.f;
	}
	// Troppo lontano dal giocatore: sparisce (il regista ne mette altri). Gli
	// abitanti dei luoghi li toglie EyeTerraPlaces; gli alleati ti seguono.
	if (Player && PlaceId == 0 && Team != EyeTeam::Allies && FVector::Dist2D(GetActorLocation(), Player->GetActorLocation()) > 26000.f)
	{
		Destroy();
	}
}

// ======================================================================
// Gli altri abitanti: umani (banditi, bruti, sopravvissuti, mercanti),
// serafini e ruote. Fazioni, bersagli, reclute, hacking.
// ======================================================================
void AEyeTerraEnemy::BuildHuman()
{
	// Persone vere, a blocchi ma con tutto: faccia (occhi, sopracciglia, naso,
	// bocca, orecchie), capelli e barbe, giacca aperta con colletto e tasche,
	// cintura con fibbia e tasche, mani, ginocchiere, stivali con suola.
	const bool bBandit = Kind == EEyeEnemyKind::Bandit, bBrute = Kind == EEyeEnemyKind::Brute;
	const bool bTrader = Kind == EEyeEnemyKind::Trader;
	const bool bGang = bBandit || bBrute;
	const uint32 Hs = (uint32)GetUniqueID() * 2654435761u;
	auto R01 = [Hs](uint32 k) { return Hash01(Hs ^ (k * 0x9E3779B9u)); };
	static const FLinearColor Skins[] = { FLinearColor(0.55f, 0.36f, 0.25f), FLinearColor(0.42f, 0.27f, 0.18f), FLinearColor(0.3f, 0.18f, 0.11f), FLinearColor(0.16f, 0.09f, 0.055f), FLinearColor(0.62f, 0.44f, 0.33f) };
	static const FLinearColor Hairs[] = { FLinearColor(0.015f, 0.012f, 0.01f), FLinearColor(0.08f, 0.04f, 0.02f), FLinearColor(0.3f, 0.09f, 0.03f), FLinearColor(0.35f, 0.34f, 0.32f), FLinearColor(0.4f, 0.3f, 0.14f) };
	const FLinearColor SkinC = Skins[Hs % 5];
	const FLinearColor HairC = Hairs[(Hs >> 3) % 5];
	// i banditi: cuoio nero e rosso; i sopravvissuti: giacche e stracci di colori spenti
	static const FLinearColor Coats[] = { FLinearColor(0.16f, 0.12f, 0.06f), FLinearColor(0.06f, 0.09f, 0.13f), FLinearColor(0.2f, 0.06f, 0.04f), FLinearColor(0.1f, 0.12f, 0.05f), FLinearColor(0.22f, 0.18f, 0.13f), FLinearColor(0.05f, 0.05f, 0.06f) };
	static const FLinearColor Shirts[] = { FLinearColor(0.5f, 0.48f, 0.42f), FLinearColor(0.35f, 0.08f, 0.06f), FLinearColor(0.12f, 0.2f, 0.3f), FLinearColor(0.3f, 0.28f, 0.12f) };
	const FLinearColor Coat = bGang ? FLinearColor(0.03f, 0.025f, 0.024f) : Coats[(Hs >> 4) % 6];
	const FLinearColor Shirt = bGang ? FLinearColor(0.32f, 0.03f, 0.02f) : Shirts[(Hs >> 7) % 4];
	const FLinearColor Pants = bGang ? FLinearColor(0.06f, 0.05f, 0.045f) : ((R01(11) < 0.5f) ? FLinearColor(0.05f, 0.07f, 0.12f) : Coat * 0.55f + FLinearColor(0.03f, 0.03f, 0.025f));
	const FLinearColor RedBand(0.5f, 0.025f, 0.02f);
	const FLinearColor Leather(0.09f, 0.045f, 0.02f);
	const FLinearColor LeatherDark(0.035f, 0.02f, 0.012f);
	const FLinearColor Metal(0.14f, 0.14f, 0.15f);
	const FLinearColor Brass(0.6f, 0.42f, 0.12f);
	const FLinearColor Sole(0.015f, 0.013f, 0.012f);
	const FLinearColor EyeWhite(0.62f, 0.6f, 0.54f);
	const FLinearColor Pupil(0.02f, 0.015f, 0.01f);
	Half = FVector(26.f, 26.f, 182.f);

	// ---- il busto
	Torso = AddPart(TEXT("torso"), INDEX_NONE, FVector(0, 0, 96), bBrute ? 260.f : 100.f, true, false);
	AddBox(Torso, FVector(0, 0, 4), FVector(19, 31, 18), Pants, 0.9f);                       // bacino
	AddBox(Torso, FVector(0, 0, 22), FVector(18, 29, 18), Shirt, 0.9f);                      // pancia
	AddBox(Torso, FVector(0, 0, 41), FVector(21, 36, 26), Coat, 0.85f);                      // petto
	for (int32 s = -1; s <= 1; s += 2)
	{
		AddBox(Torso, FVector(0, s * 18.f, 51), FVector(17, 15, 14), Coat, 0.85f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));   // spalle
		AddBox(Torso, FVector(10.f, s * 9.f, 30), FVector(3, 11, 38), Coat * 1.15f, 0.85f, 0.f, 0.f, FRotator(0, 0, -s * 6.f));       // i lembi della giacca aperta
		AddBox(Torso, FVector(11.2f, s * 9.f, 22), FVector(1.5f, 7, 7), Coat * 0.7f, 0.9f);                                              // le tasche
		AddBox(Torso, FVector(11.4f, s * 9.f, 26), FVector(1.6f, 7.5f, 1.5f), Coat * 1.3f, 0.9f);                                        // la patta
		AddBox(Torso, FVector(5.f, s * 16.f, 10), FVector(8, 6, 9), LeatherDark, 0.7f);                                                  // tasche della cintura
		AddBox(Torso, FVector(11.f, s * 6.f, 55), FVector(4, 9, 6), Coat * 1.25f, 0.85f, 0.f, 0.f, FRotator(0, 0, s * 25.f));            // il colletto
	}
	AddBox(Torso, FVector(9.8f, 0, 36), FVector(1.5f, 8, 30), Shirt * 1.1f, 0.9f);           // la maglia sotto
	AddBox(Torso, FVector(0, 0, 13), FVector(21, 33, 4), Leather, 0.55f, 0.1f);             // cintura
	AddBox(Torso, FVector(10.8f, 0, 13), FVector(1.5f, 6, 5), Brass, 0.3f, 1.f);            // fibbia
	AddBox(Torso, FVector(-1, 0, 57), FVector(17, 24, 5), Coat * 0.8f, 0.85f);              // collo della giacca dietro
	if (bGang)
	{
		// bandoliera di proiettili, fascia rossa al braccio, il cappotto lungo dietro
		AddBox(Torso, FVector(11.5f, 0, 34), FVector(2, 6, 54), Leather, 0.6f, 0.f, 0.f, FRotator(0, 0, 38));
		for (int32 i = 0; i < 6; ++i) { AddBox(Torso, FVector(12.6f, -14.f + i * 5.6f, 18.f + i * 6.4f), FVector(2.5f, 2.2f, 5), Brass, 0.3f, 1.f, 0.f, FRotator(0, 0, 38)); }
		AddBox(Torso, FVector(-6, 0, -10), FVector(5, 30, 34), Coat, 0.85f);                 // le falde del cappotto
		AddBox(Torso, FVector(-11, 0, 38), FVector(3, 26, 22), RedBand, 0.8f);               // il simbolo dipinto sulla schiena
		AddBox(Torso, FVector(-11.6f, 0, 38), FVector(2, 6, 18), FLinearColor(0.7f, 0.68f, 0.6f), 0.8f);
		AddBox(Torso, FVector(-11.6f, 0, 41), FVector(2, 16, 4), FLinearColor(0.7f, 0.68f, 0.6f), 0.8f);
	}
	if (bBrute)
	{
		// piastre di lamiera inchiodate, catena
		AddBox(Torso, FVector(13, 0, 40), FVector(5, 32, 30), Metal, 0.45f, 0.8f);
		AddBox(Torso, FVector(-13, 0, 40), FVector(5, 32, 30), Metal, 0.45f, 0.8f);
		for (int32 r = 0; r < 4; ++r) { AddBox(Torso, FVector(15.6f, (r % 2 ? 12.f : -12.f), 28.f + (r / 2) * 22.f), FVector(1.5f, 2.5f, 2.5f), Brass, 0.3f, 1.f); }
		for (int32 c = 0; c < 7; ++c) { AddBox(Torso, FVector(14.5f, -16.f + c * 5.3f, 56.f - c * 4.f), FVector(2.5f, 4.5f, 3), Metal * 1.5f, 0.3f, 1.f, 0.f, FRotator(0, 0, c % 2 ? 0.f : 90.f), TEXT("Cylinder")); }
	}
	if (bTrader)
	{
		// lo zaino enorme del mercante: il sacco a pelo, le pentole, la lanterna accesa
		AddBox(Torso, FVector(-22, 0, 36), FVector(22, 32, 50), FLinearColor(0.24f, 0.17f, 0.08f), 0.95f);
		AddBox(Torso, FVector(-23, 0, 66), FVector(16, 40, 14), FLinearColor(0.12f, 0.2f, 0.1f), 0.9f, 0.f, 0.f, FRotator(0, 0, 90), TEXT("Cylinder"));
		AddBox(Torso, FVector(-34, 0, 30), FVector(2, 26, 30), FLinearColor(0.18f, 0.12f, 0.06f), 0.9f);
		AddBox(Torso, FVector(-30, 20, 26), FVector(12, 12, 9), FLinearColor(0.35f, 0.35f, 0.37f), 0.35f, 0.9f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		AddBox(Torso, FVector(-30, -20, 46), FVector(7, 7, 11), FLinearColor(1.f, 0.6f, 0.2f), 0.4f, 0.f, 6.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		AddBox(Torso, FVector(-30, -20, 53), FVector(8, 8, 2), Metal, 0.4f, 0.8f);
		for (int32 s = -1; s <= 1; s += 2) { AddBox(Torso, FVector(10.5f, s * 11.f, 42), FVector(1.5f, 4, 34), Leather, 0.7f); }   // le cinghie
	}
	else if (!bGang && R01(1) < 0.5f)
	{
		AddBox(Torso, FVector(-16, 0, 36), FVector(12, 26, 30), Coat * 0.7f, 0.95f);   // zainetto
		AddBox(Torso, FVector(-22.5f, 0, 32), FVector(1.5f, 18, 12), Coat * 0.5f, 0.95f);
		for (int32 s = -1; s <= 1; s += 2) { AddBox(Torso, FVector(10.3f, s * 11.f, 42), FVector(1.5f, 4, 32), Leather, 0.7f); }
	}

	// ---- la testa
	Head = AddPart(TEXT("head"), Torso, FVector(0, 0, 60), bBrute ? 90.f : 45.f, true, true);
	Parts[Head].DamageMul = 1.8f;
	AddBox(Head, FVector(0, 0, 5), FVector(9, 9, 12), SkinC, 0.75f);                            // collo
	AddBox(Head, FVector(0, 0, 23), FVector(19, 17, 21), SkinC, 0.7f);                          // cranio
	AddBox(Head, FVector(2, 0, 13), FVector(15, 14, 6), SkinC * 0.95f, 0.7f);                   // mascella
	AddBox(Head, FVector(10.3f, 0, 21), FVector(3, 3, 6), SkinC * 0.92f, 0.7f);                 // naso
	for (int32 s = -1; s <= 1; s += 2) { AddBox(Head, FVector(0, s * 9.f, 22), FVector(4, 2, 6), SkinC * 0.9f, 0.7f); }   // orecchie
	auto Face = [&](bool bEyes)
	{
		for (int32 s = -1; s <= 1; s += 2)
		{
			if (bEyes)
			{
				AddBox(Head, FVector(9.6f, s * 4.2f, 25), FVector(1, 4.2f, 2.4f), EyeWhite, 0.3f);
				AddBox(Head, FVector(10.1f, s * 4.f, 25), FVector(0.6f, 1.9f, 2.1f), Pupil, 0.2f);
			}
			AddBox(Head, FVector(10.f, s * 4.4f, 28.2f), FVector(1.5f, 5.2f, 1.3f), HairC, 0.9f, 0.f, 0.f, FRotator(0, 0, s * (R01(12) < 0.5f ? 8.f : -6.f)));   // sopracciglia
		}
		AddBox(Head, FVector(9.8f, 0, 16.5f), FVector(1, 6, 1.3f), FLinearColor(0.2f, 0.05f, 0.04f), 0.5f);   // bocca
	};
	if (bGang)
	{
		const float Look = R01(2);
		if (bBrute)
		{
			// l'elmo saldato: visiera a fessura che brucia di rosso
			AddBox(Head, FVector(0, 0, 24), FVector(22, 20, 26), Metal, 0.4f, 0.85f);
			AddBox(Head, FVector(11.2f, 0, 25), FVector(1.5f, 15, 2.5f), FLinearColor(1.f, 0.12f, 0.04f), 0.2f, 0.f, 6.f);
			for (int32 r = 0; r < 5; ++r) { AddBox(Head, FVector(11.3f, -6.f + r * 3.f, 17), FVector(1.2f, 1.2f, 4), Metal * 0.5f, 0.4f, 0.6f); }
			AddBox(Head, FVector(0, 0, 39), FVector(5, 4, 14), RedBand, 0.6f, 0.f, 0.f, FRotator(0, 90, 0));   // la cresta
			for (int32 s = -1; s <= 1; s += 2) { AddBox(Head, FVector(2, s * 11.f, 34), FVector(4, 4, 12), FLinearColor(0.65f, 0.6f, 0.5f), 0.5f, 0.f, 0.f, FRotator(0, 0, s * -35.f), TEXT("Cone")); }   // corna
		}
		else if (Look < 0.4f)
		{
			// maschera antigas: occhi tondi che brillano, filtro, cappuccio
			AddBox(Head, FVector(8, 0, 20), FVector(8, 18, 20), FLinearColor(0.04f, 0.04f, 0.04f), 0.5f, 0.2f);
			for (int32 s = -1; s <= 1; s += 2)
			{
				AddBox(Head, FVector(12.2f, s * 4.5f, 25), FVector(6, 6, 1.5f), Metal, 0.3f, 0.9f, 0.f, FRotator(90, 0, 0), TEXT("Cylinder"));
				AddBox(Head, FVector(12.9f, s * 4.5f, 25), FVector(4.5f, 4.5f, 1), FLinearColor(0.9f, 0.15f, 0.05f), 0.2f, 0.f, 4.f, FRotator(90, 0, 0), TEXT("Cylinder"));
			}
			AddBox(Head, FVector(14, 0, 14), FVector(8, 8, 7), Metal, 0.45f, 0.8f, 0.f, FRotator(90, 0, 0), TEXT("Cylinder"));
			AddBox(Head, FVector(17.6f, 0, 14), FVector(6, 6, 1), Metal * 0.4f, 0.6f, 0.4f, 0.f, FRotator(90, 0, 0), TEXT("Cylinder"));
			AddBox(Head, FVector(-2, 0, 28), FVector(23, 22, 20), Coat * 1.2f, 0.95f);   // cappuccio
		}
		else if (Look < 0.75f)
		{
			// bandana rossa sul viso, occhiali da saldatore sulla fronte, cresta
			Face(true);
			AddBox(Head, FVector(9.6f, 0, 15), FVector(3, 18, 10), RedBand, 0.85f);
			AddBox(Head, FVector(10.8f, 0, 11), FVector(2, 8, 5), RedBand * 0.8f, 0.85f, 0.f, 0.f, FRotator(0, 0, 45));
			AddBox(Head, FVector(0, 0, 31), FVector(21, 19, 1.5f), LeatherDark, 0.6f);
			for (int32 s = -1; s <= 1; s += 2) { AddBox(Head, FVector(9.f, s * 4.5f, 31.5f), FVector(5, 5, 3), FLinearColor(0.15f, 0.3f, 0.25f), 0.1f, 0.5f, 0.3f, FRotator(90, 0, 0), TEXT("Cylinder")); }
			for (int32 k = 0; k < 5; ++k) { AddBox(Head, FVector(6.f - k * 4.f, 0, 35.f), FVector(3.5f, 2.5f, 7.f - FMath::Abs(k - 1.5f)), HairC * 0.5f + RedBand * 0.6f, 0.9f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cone")); }
		}
		else
		{
			// la faccia dipinta a teschio, testa rasata, cicatrice
			Face(false);
			AddBox(Head, FVector(9.65f, 0, 22), FVector(1, 15, 13), FLinearColor(0.75f, 0.72f, 0.66f), 0.6f);
			for (int32 s = -1; s <= 1; s += 2) { AddBox(Head, FVector(10.f, s * 4.2f, 24.5f), FVector(1, 5, 4.5f), FLinearColor(0.01f, 0.01f, 0.01f), 0.6f); }
			AddBox(Head, FVector(10.f, 0, 20.5f), FVector(1, 2.5f, 2.5f), FLinearColor(0.01f, 0.01f, 0.01f), 0.6f);
			for (int32 t = 0; t < 4; ++t) { AddBox(Head, FVector(10.f, -4.5f + t * 3.f, 16.5f), FVector(1, 1, 3.5f), FLinearColor(0.01f, 0.01f, 0.01f), 0.6f); }
			AddBox(Head, FVector(9.f, 6.5f, 27), FVector(1.5f, 1, 9), FLinearColor(0.35f, 0.05f, 0.04f), 0.6f, 0.f, 0.f, FRotator(0, 0, 20));
			AddBox(Head, FVector(0, 0, 33.5f), FVector(19, 17, 1.5f), HairC * 0.6f + SkinC * 0.4f, 0.9f);
		}
	}
	else
	{
		Face(true);
		// i capelli: corti, lunghi, raccolti, calvo; a volte la barba; cappuccio o cappello
		const float HairR = R01(3);
		if (HairR < 0.3f)
		{
			AddBox(Head, FVector(-1, 0, 33), FVector(21, 19, 6), HairC, 0.9f);
			AddBox(Head, FVector(-7, 0, 26), FVector(7, 19, 14), HairC, 0.9f);
			AddBox(Head, FVector(7, 0, 32.5f), FVector(6, 18, 4), HairC, 0.9f, 0.f, 0.f, FRotator(-15, 0, 0));   // il ciuffo
		}
		else if (HairR < 0.55f)
		{
			AddBox(Head, FVector(-1, 0, 33), FVector(21, 19, 6), HairC, 0.9f);
			AddBox(Head, FVector(-7, 0, 18), FVector(7, 20, 28), HairC, 0.9f);
			for (int32 s = -1; s <= 1; s += 2) { AddBox(Head, FVector(1, s * 9.5f, 20), FVector(12, 2.5f, 22), HairC, 0.9f); }
		}
		else if (HairR < 0.7f)
		{
			AddBox(Head, FVector(-1, 0, 33), FVector(21, 19, 5), HairC, 0.9f);
			AddBox(Head, FVector(-11, 0, 27), FVector(7, 7, 7), HairC, 0.9f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));   // la crocchia
		}
		else if (HairR < 0.85f)
		{
			AddBox(Head, FVector(-2, 0, 29), FVector(25, 23, 18), Coat * 0.85f, 0.95f);   // cappuccio
			AddBox(Head, FVector(9.5f, 0, 31), FVector(3, 21, 6), Coat * 0.7f, 0.95f);
		}
		else
		{
			AddBox(Head, FVector(-1, 0, 33), FVector(21, 19, 4), HairC, 0.9f);
			AddBox(Head, FVector(1, 0, 35), FVector(32, 32, 2), FLinearColor(0.22f, 0.17f, 0.1f), 0.9f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));   // cappello
			AddBox(Head, FVector(0, 0, 39), FVector(19, 19, 9), FLinearColor(0.22f, 0.17f, 0.1f), 0.9f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
			AddBox(Head, FVector(0, 0, 36.5f), FVector(19.5f, 19.5f, 2), FLinearColor(0.08f, 0.05f, 0.03f), 0.9f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		}
		if (R01(4) < 0.35f)
		{
			AddBox(Head, FVector(7, 0, 13), FVector(9, 16, 10), HairC, 0.95f);       // barba
			AddBox(Head, FVector(10.3f, 0, 18.3f), FVector(1.5f, 8, 2), HairC, 0.95f);   // baffi
		}
		if (R01(5) < 0.2f)
		{
			// la benda sull'occhio
			AddBox(Head, FVector(10.4f, 4.2f, 25), FVector(1, 5, 4), LeatherDark, 0.6f);
			AddBox(Head, FVector(0, 0, 27), FVector(20.5f, 18.5f, 1.2f), LeatherDark, 0.6f, 0.f, 0.f, FRotator(0, 0, 12));
		}
		if (bTrader) { AddBox(Head, FVector(5, 0, 9), FVector(14, 20, 8), FLinearColor(0.32f, 0.24f, 0.16f), 0.9f); }   // la sciarpa
	}

	// ---- braccia e gambe
	const FLinearColor Glove = bGang ? LeatherDark : (R01(6) < 0.4f ? Leather : SkinC);
	for (int32 s = -1; s <= 1; s += 2)
	{
		const int32 U = AddPart(s < 0 ? TEXT("arm_l") : TEXT("arm_r"), Torso, FVector(0, s * 22.f, 54), bBrute ? 90.f : 40.f, false, true);
		Parts[U].bArm = true;
		AddBox(U, FVector(0, 0, -15), FVector(10, 10, 32), Coat, 0.85f);
		if (bGang && s < 0)
		{
			AddBox(U, FVector(0, 0, -10), FVector(10.6f, 10.6f, 5), RedBand, 0.8f);   // la fascia
		}
		if (bGang && (bBrute || R01(7) < 0.5f))
		{
			// lo spallaccio di lamiera con le punte
			AddBox(U, FVector(0, s * 2.f, 0), FVector(15, 13, 7), Metal, 0.45f, 0.8f, 0.f, FRotator(0, 0, s * 15.f));
			for (int32 k = 0; k < 3; ++k) { AddBox(U, FVector(-5.f + k * 5.f, s * 5.f, 6), FVector(2.5f, 2.5f, 7), Metal * 1.6f, 0.3f, 1.f, 0.f, FRotator(0, 0, s * 25.f), TEXT("Cone")); }
		}
		const int32 L = AddPart(s < 0 ? TEXT("forearm_l") : TEXT("forearm_r"), U, FVector(0, 0, -30), bBrute ? 70.f : 30.f, false, true);
		Parts[L].bArm = true;
		AddBox(L, FVector(0, 0, -12), FVector(9, 9, 26), Coat, 0.85f);
		AddBox(L, FVector(0, 0, -25), FVector(10, 10, 4), Coat * 0.7f, 0.85f);              // polsino
		AddBox(L, FVector(0, 0, -31), FVector(6, 8, 9), Glove, 0.75f);                      // palmo
		AddBox(L, FVector(1, 0, -37.5f), FVector(5, 7.5f, 5), Glove * 0.92f, 0.75f);        // dita
		AddBox(L, FVector(3.5f, -s * 3.5f, -31), FVector(2.5f, 2.5f, 5), Glove, 0.75f, 0.f, 0.f, FRotator(0, 0, -s * 30.f));   // pollice
		Arms.Add(U);
		const int32 UL = AddPart(s < 0 ? TEXT("leg_l") : TEXT("leg_r"), Torso, FVector(0, s * 10.f, -4), bBrute ? 120.f : 55.f, false, true);
		Parts[UL].bLeg = true;
		AddBox(UL, FVector(0, 0, -22), FVector(13, 13, 46), Pants, 0.9f);
		AddBox(UL, FVector(0, s * 6.8f, -22), FVector(8, 1.5f, 10), Pants * 0.75f, 0.9f);    // la tasca laterale
		const int32 LL = AddPart(s < 0 ? TEXT("shin_l") : TEXT("shin_r"), UL, FVector(0, 0, -44), bBrute ? 100.f : 45.f, false, true);
		Parts[LL].bLeg = true;
		AddBox(LL, FVector(0, 0, -18), FVector(11, 11, 36), Pants, 0.9f);
		if (bGang || R01(8) < 0.3f) { AddBox(LL, FVector(6.5f, 0, -3), FVector(4, 11, 9), bGang ? Metal : LeatherDark, 0.5f, bGang ? 0.7f : 0.f); }   // ginocchiera
		AddBox(LL, FVector(1, 0, -39), FVector(14, 13, 12), LeatherDark, 0.7f);             // lo stivale
		AddBox(LL, FVector(9, 0, -42.5f), FVector(10, 12, 7), LeatherDark, 0.7f);            // la punta
		AddBox(LL, FVector(5, 0, -47.5f), FVector(26, 13.5f, 3), Sole, 0.9f);              // la suola
		AddBox(LL, FVector(8.2f, 0, -36), FVector(1, 4, 8), Leather * 1.5f, 0.8f);          // i lacci
		AddBox(LL, FVector(1, 0, -32.5f), FVector(14.5f, 13.5f, 2), Leather, 0.6f);          // il bordo
		Legs.Add(UL);
	}
	if (bArmed && !bTrader)
	{
		Weapon = AddPart(TEXT("rifle"), Torso, FVector(22, 12, 30), 999.f, false, false);
		const FLinearColor Gun(0.035f, 0.035f, 0.038f);
		if (bBrute)
		{
			// fucile a pompa a canne mozze
			AddBox(Weapon, FVector(14, 0, 1), FVector(46, 7, 5), Gun, 0.35f, 0.85f);
			AddBox(Weapon, FVector(14, 0, -4), FVector(42, 6, 4), Gun, 0.35f, 0.85f);
			AddBox(Weapon, FVector(16, 0, -6), FVector(18, 7, 6), Leather, 0.7f);
			AddBox(Weapon, FVector(-14, 0, -4), FVector(18, 5, 10), Leather, 0.8f, 0.f, 0.f, FRotator(-10, 0, 0));
			AddBox(Weapon, FVector(-2, 0, -8), FVector(4, 3, 9), Gun, 0.4f, 0.8f, 0.f, FRotator(15, 0, 0));
		}
		else
		{
			// fucile d'assalto: canna, caricatore curvo, mirino, calcio di legno
			AddBox(Weapon, FVector(14, 0, 0), FVector(42, 6, 8), Gun, 0.35f, 0.85f);
			AddBox(Weapon, FVector(45, 0, 1), FVector(24, 2.5f, 2.5f), Gun, 0.35f, 0.9f, 0.f, FRotator(90, 0, 0), TEXT("Cylinder"));
			AddBox(Weapon, FVector(23, 0, 0), FVector(16, 7, 7), Leather * 1.3f, 0.8f);   // guardamano
			AddBox(Weapon, FVector(10, 0, -11), FVector(6, 4, 14), Gun, 0.4f, 0.8f, 0.f, FRotator(20, 0, 0));
			AddBox(Weapon, FVector(2, 0, -8), FVector(4, 4, 9), Gun, 0.4f, 0.8f, 0.f, FRotator(-15, 0, 0));
			AddBox(Weapon, FVector(-16, 0, -3), FVector(20, 5, 9), Leather * 1.3f, 0.8f);
			AddBox(Weapon, FVector(12, 0, 6), FVector(12, 3, 3), Gun, 0.3f, 0.9f, 0.f, FRotator(90, 0, 0), TEXT("Cylinder"));
		}
	}
	if (bBrute)
	{
		Body->SetRelativeScale3D(FVector(1.25f));
		Half = FVector(34.f, 34.f, 225.f);
	}
	Health = bBrute ? 420.f : 100.f;
	if (NpcName.IsEmpty())
	{
		static const TCHAR* Names[] = { TEXT("Ugo"), TEXT("Marta"), TEXT("Nadia"), TEXT("Il Corvo"), TEXT("Tobia"), TEXT("Irene"), TEXT("Sandro"), TEXT("Vera"), TEXT("Brando"), TEXT("Lia"), TEXT("Dente"), TEXT("Cenere"), TEXT("Elio"), TEXT("Rosa"), TEXT("Gemma"), TEXT("Nico") };
		NpcName = Names[(Hs >> 8) % UE_ARRAY_COUNT(Names)];
	}
}

void AEyeTerraEnemy::BuildSeraph()
{
	// Sei ali di fuoco attorno a una faccia che brucia. Niente corpo.
	Half = FVector(150.f, 150.f, 300.f);
	const FLinearColor Fire(1.f, 0.42f, 0.08f), Core(1.f, 0.85f, 0.5f);
	Torso = AddPart(TEXT("core"), INDEX_NONE, FVector(0, 0, 0), 1100.f, true, false);
	AddBox(Torso, FVector(0, 0, 0), FVector(150, 150, 150), Core, 0.3f, 0.f, 8.f, FRotator::ZeroRotator, TEXT("Sphere"));
	AddBox(Torso, FVector(0, 0, 0), FVector(200, 200, 200), Fire * 0.6f, 0.4f, 0.f, 3.f, FRotator::ZeroRotator, TEXT("Sphere"));
	// la faccia: un volto liscio d'oro, occhi chiusi, bocca aperta
	Head = AddPart(TEXT("face"), Torso, FVector(95, 0, 0), 420.f, true, false);
	Parts[Head].DamageMul = 2.5f;
	AddBox(Head, FVector(0, 0, 0), FVector(30, 90, 120), FLinearColor(0.95f, 0.7f, 0.25f), 0.2f, 1.f, 0.6f);
	for (int32 s = -1; s <= 1; s += 2) { AddBox(Head, FVector(16, s * 22.f, 20), FVector(4, 26, 4), FLinearColor(0.05f, 0.02f, 0.f), 0.5f); }
	AddBox(Head, FVector(16, 0, -30), FVector(4, 22, 26), FLinearColor(1.f, 0.95f, 0.8f), 0.3f, 0.f, 20.f);   // la bocca accesa
	Eye = Head;
	// sei ali: tre coppie
	for (int32 i = 0; i < 6; ++i)
	{
		const float S = (i % 2) ? 1.f : -1.f;
		const int32 W = AddPart(*FString::Printf(TEXT("wing%d"), i), Torso, FVector(-20, S * 60.f, ((i / 2) - 1) * 70.f), 160.f, false, true);
		for (int32 f = 0; f < 5; ++f)
		{
			// le penne: lame di fuoco sempre piu' lunghe verso fuori
			const float Len = 120.f + f * 40.f;
			AddBox(W, FVector(-f * 10.f, S * (60.f + f * 55.f), 0.f), FVector(Len, 26, 8), FMath::Lerp(Core, Fire, f / 4.f), 0.4f, 0.f, 6.f - f * 0.6f, FRotator(0, S * (8.f + f * 6.f), 0));
		}
		Wings.Add(W);
	}
	Glow = NewObject<UPointLightComponent>(this);
	Glow->SetupAttachment(Body);
	Glow->SetIntensity(90000.f);
	Glow->SetAttenuationRadius(4500.f);
	Glow->SetLightColor(FLinearColor(1.f, 0.5f, 0.15f));
	Glow->SetCastShadows(false);
	Glow->RegisterComponent();
	Health = 1100.f;
	HoverHeight = FMath::FRandRange(900.f, 1500.f);
	VolleyTimer = 2.f;
}

void AEyeTerraEnemy::BuildWheel()
{
	// (Claude di Simo) tre anelli d'occhi, uno dentro l'altro, che girano. Al centro un fuoco.
	Half = FVector(260.f, 260.f, 300.f);
	const FLinearColor Bronze(0.55f, 0.36f, 0.12f);
	Torso = AddPart(TEXT("hub"), INDEX_NONE, FVector(0, 0, 0), 1300.f, true, false);
	AddBox(Torso, FVector::ZeroVector, FVector(90, 90, 90), FLinearColor(0.7f, 0.85f, 1.f), 0.2f, 0.f, 12.f, FRotator::ZeroRotator, TEXT("Sphere"));
	Eye = Torso;
	Parts[Torso].DamageMul = 2.f;
	for (int32 r = 0; r < 3; ++r)
	{
		const float Rad = r == 0 ? 290.f : (r == 1 ? 222.f : 156.f);
		const int32 Ring = AddPart(r == 0 ? TEXT("ring_out") : (r == 1 ? TEXT("ring_in") : TEXT("ring_core")), Torso, FVector::ZeroVector, 999.f, false, false);
		const int32 Seg = 24;
		for (int32 i = 0; i < Seg; ++i)
		{
			const float A = i * 2.f * PI / Seg;
			const FVector P(FMath::Cos(A) * Rad, 0.f, FMath::Sin(A) * Rad);
			const FRotator Rot(-A * 180.f / PI, 0.f, 0.f);
			AddBox(Ring, P, FVector(44, 32, r == 0 ? 78 : (r == 1 ? 60 : 43)), Bronze, 0.35f, 1.f, 0.f, Rot);
			if (false)
			{
				// un occhio sul cerchio: bianco, iride, pupilla
				const FVector Out = P.GetSafeNormal();
				AddBox(Ring, P + FVector(0, 24, 0), FVector(30, 12, 30), FLinearColor(0.85f, 0.8f, 0.7f), 0.2f, 0.f, 0.5f, FRotator::ZeroRotator, TEXT("Sphere"));
				AddBox(Ring, P + FVector(0, 30, 0), FVector(16, 6, 16), FLinearColor(0.9f, 0.4f, 0.05f), 0.2f, 0.f, 3.f, FRotator::ZeroRotator, TEXT("Sphere"));
				AddBox(Ring, P + FVector(0, 33, 0), FVector(7, 3, 7), FLinearColor::Black, 0.2f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
				AddBox(Ring, P - FVector(0, 24, 0), FVector(30, 12, 30), FLinearColor(0.85f, 0.8f, 0.7f), 0.2f, 0.f, 0.5f, FRotator::ZeroRotator, TEXT("Sphere"));
				(void)Out;
			}
		}
		Rings.Add(Ring);
		// gli occhi: pezzi a parte, si accecano uno a uno
		const int32 Many = 10 - r * 2;
		for (int32 k = 0; k < Many; ++k)
		{
			const float A = k * 2.f * PI / Many;
			const int32 Ball = AddPart(*FString::Printf(TEXT("sight%d_%d"), r, k), Ring, FVector(FMath::Cos(A) * Rad, 0.f, FMath::Sin(A) * Rad), 45.f, false, true);
			AddBox(Ball, FVector::ZeroVector, FVector(42, 78, 42), FLinearColor(0.85f, 0.8f, 0.7f), 0.2f, 0.f, 0.5f, FRotator::ZeroRotator, TEXT("Sphere"));
			WheelEyes.Add(Ball);
		}
	}
	Glow = NewObject<UPointLightComponent>(this);
	Glow->SetupAttachment(Body);
	Glow->SetIntensity(70000.f);
	Glow->SetAttenuationRadius(5000.f);
	Glow->SetLightColor(FLinearColor(0.7f, 0.85f, 1.f));
	Glow->SetCastShadows(false);
	Glow->RegisterComponent();
	Health = 1300.f;
	HoverHeight = FMath::FRandRange(1400.f, 2400.f);
	VolleyTimer = 1.5f;
}

bool AEyeTerraEnemy::IsHostileTo(const AEyeSurvivor* P) const
{
	if (bDead) { return false; }
	if (EyeTeam::IsFaction(Team) && !bRogue)
	{
		// (Claude di Manu) in campagna non sei di nessuno: ti spara anche l'Occhio, tranne chi sta parlando con te
		if (EyeStory::Loner(P)) { static const FName Truce(TEXT("Tregua")); return bHostileToPlayer && !ActorHasTag(Truce); }
		return bHostileToPlayer && (!P || P->GetFaction() != GetSoldierFaction());
	}
	return bHostileToPlayer;
}

bool AEyeTerraEnemy::IsHostile() const
{
	return IsHostileTo(EyeNet::LocalSurvivor(this));
}

bool AEyeTerraEnemy::IsEnemyOf(const AEyeTerraEnemy* Other) const
{
	if (!Other || Other == this || Other->bDead || bDead)
	{
		return false;
	}
	const uint8 A = Team, B = Other->Team;
	if (A == B)
	{
		return false;
	}
	// gli uomini teschio contro tutti i vivi
	if (A == EyeTeam::Skulls || B == EyeTeam::Skulls)
	{
		return Other->Kind != EEyeEnemyKind::Mourner && Kind != EEyeEnemyKind::Mourner;
	}
	// mostri e celesti contro tutti (ma non fra loro: hanno altro da fare)
	if ((A == EyeTeam::Monsters || A == EyeTeam::Celestials) && (B == EyeTeam::Monsters || B == EyeTeam::Celestials))
	{
		return false;
	}
	if (A == EyeTeam::Monsters || A == EyeTeam::Celestials || B == EyeTeam::Monsters || B == EyeTeam::Celestials)
	{
		// le margherite dolenti non le tocca nessuno
		return Other->Kind != EEyeEnemyKind::Mourner && Kind != EEyeEnemyKind::Mourner;
	}
	// la guerra: le fazioni diverse si sparano sempre
	if (EyeTeam::IsFaction(A) && EyeTeam::IsFaction(B)) { return true; }
	// i tuoi alleati combattono chi ti e' ostile; chi ti e' ostile combatte i tuoi alleati
	if (A == EyeTeam::Allies) { return Other->IsHostileTo(Leader.IsValid() ? Leader.Get() : EyeNet::LocalSurvivor(this)); }
	if (B == EyeTeam::Allies) { return IsHostileTo(Other->Leader.IsValid() ? Other->Leader.Get() : EyeNet::LocalSurvivor(this)); }
	// banditi e sopravvissuti: si odiano, ma si sparano solo se ostili (i covi)
	return (A == EyeTeam::Bandits && bHostileToPlayer) || (B == EyeTeam::Bandits && Other->bHostileToPlayer);
}

void AEyeTerraEnemy::ChooseTarget(AEyeSurvivor* Player)
{
	if (Kind == EEyeEnemyKind::Mourner || (Kind == EEyeEnemyKind::Trader && !bHostileToPlayer))
	{
		Target = nullptr;
		return;
	}
	if (MateFoe.IsValid()) { Target = MateFoe; if (!bAlerted) { Alert(MateFoe->GetActorLocation()); } LastSeen = MateFoe->GetActorLocation(); return; }   // l'ordine: proprio lui
	const FVector Me = GetActorLocation();
	AActor* Best = nullptr;
	// (Astra) chi ha un posto preciso (vedette sui tetti, unita' sul campo) sceglie solo bersagli che vede davvero
	const bool Roof = ActorHasTag(TEXT("RoofScout"));
	const bool Tactical = Roof || ActorHasTag(TEXT("FieldUnit"));
	const float Range = Roof ? 14500.f : (bMarksman ? 12000.f : 6500.f);
	float BestD = Team == EyeTeam::Allies && !Roof && !bMarksman ? 5000.f : Range;
	auto Eligible = [&](AActor* Candidate, float Score)
	{
		if (Score >= BestD) { return false; }
		if (!Tactical) { return true; }
		return FVector::DistSquared(Me, Candidate->GetActorLocation()) < FMath::Square(Range) && CanSee(Candidate);
	};
	// i giocatori sono il bersaglio preferito; in rete TUTTI, ognuno con la sua fazione (GUERRA CONDIVISA)
	TArray<AEyeSurvivor*> Players;
	if (EyeNet::IsNet(this)) { EyeNet::Survivors(this, Players); }
	else if (Player) { Players.Add(Player); }
	for (AEyeSurvivor* Pl : Players)
	{
		if (!Pl || Pl->IsDead() || Pl->IsSafeFromEnemies() || !IsHostileTo(Pl)) { continue; }   // (Edward) nell'hangar non ti vedono; (Simo) neanche negli altri editor e sul pianeta di casa
		const float D = FVector::Dist(Me, Pl->GetActorLocation()) * 0.75f * (Pl == Target.Get() ? 0.8f : 1.f);   // (Claude di Manu) non cambiano bersaglio a ogni passo
		if (Eligible(Pl,D)) { BestD = D; Best = Pl; }
	}
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		AEyeTerraEnemy* O = *It;
		if (O == this || !IsEnemyOf(O) || O->IsMateDown()) { continue; }   // chi e' a terra non lo finiscono
		const float D = FVector::Dist(Me, O->GetActorLocation()) * (O == Target.Get() ? 0.8f : 1.f);
		if (Eligible(O,D)) { BestD = D; Best = O; }
	}
	// i carri degli eserciti nemici (un po' meno attraenti di un uomo: non si buca la corazza col fucile)
	if (IsHuman() || IsSkull())
	{
		for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It)
		{
			if (!It->IsArmy() || !It->IsArmyEnemyOf(Team, bHostileToPlayer)) { continue; }
			const float D = FVector::Dist(Me, It->GetActorLocation()) * 1.4f;
			if (Eligible(*It,D)) { BestD = D; Best = *It; }
		}
	}
	if (Best != Target.Get())
	{
		ScopeTime = 0.f;
		BurstLeft = 0;
		if (Roof) { BurstTimer = 0.f; }
	}
	Target = Best;
	if (Best && !Cast<AEyeSurvivor>(Best) && !bAlerted && Team != EyeTeam::Monsters && Kind != EEyeEnemyKind::Mourner && BestD < 3500.f)
	{
		// banditi e sopravvissuti si accorgono dei mostri vicini
		Alert(Best->GetActorLocation());
	}
}

void AEyeTerraEnemy::Provoke(const FVector& From)
{
	if (bDead || Team == EyeTeam::Allies)
	{
		return;
	}
	if (EyeTeam::IsFaction(Team))
	{
		// un soldato colpito da uno della sua fazione: diventa ostile a tutti
		if (bRogue) { return; }
		bRogue = true;
		bHostileToPlayer = true;
	}
	else
	{
		if (bHostileToPlayer) { return; }
		bHostileToPlayer = true;
	}
	if (Kind == EEyeEnemyKind::Trader || Kind == EEyeEnemyKind::Civilian)
	{
		// i civili scappano; chi e' armato risponde
		bArmed = bArmed && Weapon != INDEX_NONE;
	}
	Alert(From);
	if (AEyeTerraPlaces* Pl = AEyeTerraPlaces::Get(this))
	{
		Pl->OnProvoked(this);
	}
}

void AEyeTerraEnemy::Recruit(AEyeSurvivor* By)
{
	if (!By && !EyeNet::IsApplying()) { By = EyeNet::LocalSurvivor(this); }
	if (EyeNet::ForwardCommand(this, 3, 0.f, By)) { return; }
	if (HasAuthority() && EyeNet::IsNet(this) && !bDead) { Multicast_Hit(EyeNet::MakeCommand(this, 3, 0.f, By)); }
	Leader = By;
	if (bDead)
	{
		return;
	}
	Team = EyeTeam::Allies;
	bHostileToPlayer = false;
	bHomeSet = false;
	bAlerted = false;
	Target = nullptr;
	PlaceId = 0;
	if (!bArmed || Weapon == INDEX_NONE)
	{
		// gli dai un fucile
		bArmed = true;
		if (Weapon == INDEX_NONE && Torso != INDEX_NONE)
		{
			Weapon = AddPart(TEXT("rifle"), Torso, FVector(22, 12, 30), 999.f, false, false);
			AddBox(Weapon, FVector(18, 0, 0), FVector(60, 5, 7), FLinearColor(0.03f, 0.03f, 0.03f), 0.4f, 0.8f);
			AddBox(Weapon, FVector(-16, 0, -3), FVector(18, 4, 8), FLinearColor(0.1f, 0.05f, 0.02f), 0.8f);
		}
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("trader_greet"), GetHeadLocation(), 0.9f, 0.9f, 3000.f); }
}

void AEyeTerraEnemy::Hack(float Seconds)
{
	if (EyeNet::ForwardCommand(this, 4, Seconds, EyeNet::LocalSurvivor(this))) { return; }
	if (bDead || Team == EyeTeam::Allies)
	{
		return;
	}
	if (HackTime <= 0.f)
	{
		TeamBeforeHack = Team;
		bHostileBeforeHack = bHostileToPlayer;
	}
	HackTime = Seconds;
	Team = EyeTeam::Allies;
	bHostileToPlayer = false;
	Target = nullptr;
	bAlerted = false;
	if (!Glow)
	{
		Glow = NewObject<UPointLightComponent>(this);
		Glow->SetupAttachment(Body);
		Glow->SetRelativeLocation(FVector(0, 0, 200));
		Glow->SetAttenuationRadius(600.f);
		Glow->SetCastShadows(false);
		Glow->RegisterComponent();
	}
	Glow->SetLightColor(FLinearColor(0.2f, 1.f, 0.4f));
	if (!IsCelestial()) { Glow->SetIntensity(30000.f); }
}

void AEyeTerraEnemy::FireShotgun(AActor* At)
{
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	if (!D || !At || Weapon == INDEX_NONE || Parts[Weapon].bDetached)
	{
		return;
	}
	const FVector Muzzle = Parts[Weapon].Pivot->GetComponentTransform().TransformPosition(FVector(40, 0, 2));
	const FVector To = (EyeOf(At) - FVector(0, 0, 50) - Muzzle).GetSafeNormal();
	for (int32 i = 0; i < 7; ++i)
	{
		D->FireBullet(Muzzle, FMath::VRandCone(To, FMath::DegreesToRadians(6.5f)) * 4200.f, 9.f, this);
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Flash(Muzzle + To * 95.f + FVector(0, 0, 25), FLinearColor(1.f, 0.5f, 0.2f), 48000.f, 1200.f, 0.08f);
		FX->Smoke(Muzzle + To * 20.f, 4, 12.f, FLinearColor(0.25f, 0.24f, 0.22f), 1.f, 40.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("arm_pompa"), Muzzle, 0.9f, 0.96f, 18000.f); }
}

void AEyeTerraEnemy::Fly(float Dt, const FVector& To, float MaxSpeed, float Response)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FVector Me = GetActorLocation();
	const FVector Acc = (To - Me).GetClampedToMaxSize(MaxSpeed);
	Vel = FMath::VInterpTo(Vel, Acc, Dt, Response);
	FVector NewPos = Me + Vel * Dt;
	if (W) { NewPos.Z = FMath::Max(NewPos.Z, W->GroundZ(Me) + 400.f); }
	SetActorLocation(NewPos);
}

void AEyeTerraEnemy::ThinkSeraph(float Dt, AEyeSurvivor* Player)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Player || !W)
	{
		return;
	}
	const FVector Me = GetActorLocation();
	const FVector P = Player->GetEye();
	const float Dist = FVector::Dist(Me, P);
	if (!bAlerted && Dist < 9000.f) { Alert(P); }
	Yaw = FMath::FInterpTo(Yaw, Yaw + FRotator::NormalizeAxis((P - Me).Rotation().Yaw - Yaw), Dt, 2.5f);
	if (Glow) { Glow->SetIntensity(80000.f + FMath::Sin(GetWorld()->GetTimeSeconds() * 9.f) * 25000.f); }
	UEyeSfx* S = UEyeSfx::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (FX && FMath::FRand() < Dt * 14.f)
	{
		// scintille che cadono dalle ali
		FX->Sparks(Me + FMath::VRand() * 200.f, FVector(0, 0, -1), 2, FLinearColor(1.f, 0.5f, 0.1f), 300.f);
	}
	if (!bAlerted)
	{
		Fly(Dt, Home + FVector(FMath::Sin(StateTime * 0.3f) * 1500.f, FMath::Cos(StateTime * 0.3f) * 1500.f, HoverHeight), 600.f, 0.8f);
		StateTime += Dt;
		return;
	}
	StateTime += Dt;
	if (SwoopTime > 0.f)
	{
		// picchiata: giu' dritto sul giocatore, poi risale
		SwoopTime -= Dt;
		Fly(Dt, P + FVector(0, 0, 60.f), 3200.f, 3.f);
		if (Dist < 260.f && AttackTimer <= 0.f)
		{
			AttackTimer = 1.2f;
			FPointDamageEvent Ev;
			Ev.Damage = 40.f;
			Ev.ShotDirection = (P - Me).GetSafeNormal();
			Player->TakeDamage(Ev.Damage, Ev, nullptr, this);
			SwoopTime = 0.f;
			if (FX) { FX->Fireball(Me, 260.f); }
			if (S) { S->Play(TEXT("explosion_near"), Me, 0.7f, 1.3f, 8000.f); }
		}
	}
	else
	{
		const FVector Flat = (Me - P).GetSafeNormal2D();
		const FVector Orbit = FVector(-Flat.Y, Flat.X, 0.f) * SideSign;
		FVector Goal = P + Flat * 2200.f + Orbit * 1200.f;
		Goal.Z = FMath::Max(W->GroundZ(Goal), W->GroundZ(P)) + HoverHeight;
		Fly(Dt, Goal, 1500.f, 1.2f);
		VolleyTimer -= Dt;
		if (VolleyTimer <= 0.f && W->LineOfSight(Me, P))
		{
			// palle di fuoco che esplodono dove cadono
			VolleyTimer = FMath::FRandRange(1.8f, 3.f);
			if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this))
			{
				for (int32 i = 0; i < 3; ++i)
				{
					const FVector Lead = P + Player->GetVelocity() * FMath::FRandRange(0.2f, 0.6f) - FVector(0, 0, 80);
					const FVector Dir = FMath::VRandCone((Lead - Me).GetSafeNormal(), FMath::DegreesToRadians(4.f));
					D->FireBullet(Me + Dir * 180.f, Dir * 2400.f, 25.f, this, FLinearColor(1.f, 0.45f, 0.1f), 220.f);
				}
			}
			if (S) { S->Play(TEXT("celestial_charge"), Me, 0.8f, 1.9f, 15000.f); }
		}
		AttackTimer -= Dt;
		SideTimer -= Dt;
		if (SideTimer <= 0.f)
		{
			SideTimer = FMath::FRandRange(5.f, 9.f);
			SideSign = -SideSign;
			if (W->LineOfSight(Me, P) && Dist < 5000.f)
			{
				SwoopTime = 2.f;
				if (S) { S->Play(TEXT("celestial_choir"), Me, 1.f, 1.6f, 20000.f); }
			}
		}
	}
	// l'aura: chi e' troppo vicino brucia
	AuraTimer -= Dt;
	if (AuraTimer <= 0.f)
	{
		AuraTimer = 0.4f;
		if (Dist < 450.f)
		{
			FPointDamageEvent Ev;
			Ev.Damage = 6.f;
			Ev.ShotDirection = (P - Me).GetSafeNormal();
			Player->TakeDamage(Ev.Damage, Ev, nullptr, this);
		}
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (*It != this && IsEnemyOf(*It) && FVector::Dist(It->GetActorLocation(), Me) < 500.f)
			{
				FPointDamageEvent Ev;
				Ev.Damage = 15.f;
				Ev.ShotDirection = FVector(0, 0, -1);
				It->TakeDamage(Ev.Damage, Ev, nullptr, this);
			}
		}
	}
}

void AEyeTerraEnemy::DebugHole(const FVector& At, float Radius)
{
	const int32 N = EyeCarve::HitActor(this, At, Radius);
	UE_LOG(LogTemp, Display, TEXT("EyeBuchi: soldato, pezzi presi %d"), N);
}

void AEyeTerraEnemy::ThinkWheel(float Dt, AEyeSurvivor* Player)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Player || !W)
	{
		return;
	}
	const FVector Me = GetActorLocation();
	const FVector P = Player->GetEye();
	if (!bAlerted && FVector::Dist(Me, P) < 10000.f) { Alert(P); }
	StateTime += Dt;
	// rotola nell'aria, lento, sempre di fronte
	const FVector Flat = (Me - P).GetSafeNormal2D();
	const FVector Orbit = FVector(-Flat.Y, Flat.X, 0.f) * SideSign;
	FVector Goal = P + Flat * 3400.f + Orbit * 600.f;
	Goal.Z = FMath::Max(W->GroundZ(Goal), W->GroundZ(P)) + HoverHeight;
	Fly(Dt, Goal, 700.f, 0.6f);
	Yaw = FMath::FInterpTo(Yaw, Yaw + FRotator::NormalizeAxis((P - Me).Rotation().Yaw - Yaw), Dt, 1.f);
	if (Glow) { Glow->SetIntensity(60000.f + FMath::Sin(StateTime * 4.f) * 30000.f); }
	if (!bAlerted)
	{
		return;
	}
	// spirali di luce: una raffica che gira
	VolleyTimer -= Dt;
	if (VolleyTimer <= 0.f && BurstLeft <= 0 && W->LineOfSight(Me, P))
	{
		VolleyTimer = FMath::FRandRange(3.5f, 5.f);
		BurstLeft = FMath::Max(4, FMath::RoundToInt(18.f * WheelSight()));   // accecata spara meno
		BurstTimer = 0.f;
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("celestial_choir"), Me, 0.9f, 1.3f, 25000.f); }
	}
	if (BurstLeft > 0)
	{
		BurstTimer -= Dt;
		if (BurstTimer <= 0.f)
		{
			BurstTimer = 0.07f;
			--BurstLeft;
			if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this))
			{
				const FVector To = (P - Me).GetSafeNormal();
				const FVector Right = FVector::CrossProduct(To, FVector::UpVector).GetSafeNormal();
				const FVector Up = FVector::CrossProduct(Right, To);
				const float A = BurstLeft * 0.7f;
				const FVector Off = (Right * FMath::Cos(A) + Up * FMath::Sin(A)) * 0.09f;
				D->FireBullet(Me + To * 150.f, (To + Off).GetSafeNormal() * 3000.f, 11.f, this, FLinearColor(0.75f, 0.9f, 1.f), 0.f);
			}
		}
	}
}

void AEyeTerraEnemy::SetSlowed(float Seconds)
{
	if (EyeNet::ForwardCommand(this, 5, Seconds, EyeNet::LocalSurvivor(this))) { return; }
	SlowTime = FMath::Max(SlowTime, Seconds);
	CustomTimeDilation = 0.12f;
}

// ======================================================================
// Rete: chi ospita comanda i nemici; chi entra li vede muoversi e ripete i colpi
// ======================================================================
void AEyeTerraEnemy::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// questi servono prima che nasca il corpo (arrivano insieme all'attore)
	DOREPLIFETIME(AEyeTerraEnemy, Kind);
	DOREPLIFETIME(AEyeTerraEnemy, WildForm);
	DOREPLIFETIME(AEyeTerraEnemy, ClassKind);
	DOREPLIFETIME(AEyeTerraEnemy, Team);
	DOREPLIFETIME(AEyeTerraEnemy, SoldierRole);
	DOREPLIFETIME(AEyeTerraEnemy, bHostileToPlayer);
	DOREPLIFETIME(AEyeTerraEnemy, bRogue);
	DOREPLIFETIME(AEyeTerraEnemy, bArmed);
	DOREPLIFETIME(AEyeTerraEnemy, PlaceId);
	DOREPLIFETIME(AEyeTerraEnemy, TraderKind);
	DOREPLIFETIME(AEyeTerraEnemy, NpcName);
	DOREPLIFETIME(AEyeTerraEnemy, Net);
}

void AEyeTerraEnemy::ToggleWait()
{
	if (EyeNet::ForwardCommand(this, 6, 0.f, EyeNet::LocalSurvivor(this))) { return; }
	bWaiting = !bWaiting;
	Home = GetActorLocation();
	HomeRadius = 300.f;
	bHomeSet = bWaiting;
}

UPrimitiveComponent* AEyeTerraEnemy::LimbMesh() const
{
	TArray<int32> Can;
	for (int32 i = 0; i < Parts.Num(); ++i) { if ((Parts[i].bArm || Parts[i].bLeg) && Parts[i].bDetachable && !Parts[i].bDetached && !Parts[i].bVital && GetPartMesh(i)) { Can.Add(i); } }
	return Can.Num() ? GetPartMesh(Can[FMath::RandRange(0, Can.Num() - 1)]) : nullptr;
}

int32 AEyeTerraEnemy::GetPartOf(const UPrimitiveComponent* Mesh) const
{
	const int32* Found = Mesh ? PartOfMesh.Find(Mesh) : nullptr;
	return Found ? *Found : INDEX_NONE;
}

UPrimitiveComponent* AEyeTerraEnemy::GetPartMesh(int32 Part) const
{
	if (!Parts.IsValidIndex(Part)) { return nullptr; }
	for (UStaticMeshComponent* M : Parts[Part].Meshes)
	{
		if (M) { return M; }
	}
	return nullptr;
}

void AEyeTerraEnemy::Multicast_Hit_Implementation(const FEyeNetHit& Hit)
{
	if (HasAuthority()) { return; }
	EyeNet::ApplyHit(this, Hit);
}

void AEyeTerraEnemy::WriteNet()
{
	Net.Pos = GetActorLocation();
	Net.Yaw = Yaw;
	uint8 F = 0;
	if (bDead) { F |= 1; }
	if (DownTime > 0.f) { F |= 2; }
	if (bCrawling) { F |= 4; }
	if (bClimbing) { F |= 8; }
	if (bAlerted) { F |= 16; }
	if (JetsOn()) { F |= 32; }
	if (IsWounded()) { F |= 64; }
	else if (!bDead && MayBeWounded()) { F |= 128; }   // se cade adesso, resta ferito
	Net.Flags = F;
	// un attacco nuovo (il timer risale): gli altri vedono il colpo di mannaia / il salto
	if (AttackTimer > LastAttackTimer + 0.2f) { ++Net.Attack; }
	LastAttackTimer = AttackTimer;
}

void AEyeTerraEnemy::TickRemote(float Dt)
{
	if (bDead) { DeadTime += Dt; }
	const FVector Old = GetActorLocation();
	FVector New = Net.Pos;
	if (!New.IsZero())
	{
		// fra un aggiornamento e l'altro si scivola verso dove e': niente scatti
		New = FVector::Dist(Old, New) > 2500.f ? New : FMath::VInterpTo(Old, New, Dt, 10.f);
		if (!bDead) { SetActorLocation(New); }
	}
	// (Claude di Simo) il corpo di chi muore vola anche qui: stesso colpo, stessa spinta (FEyeNetHit)
	if (bDead) { if (!IsCelestial()) { Move(Dt); DeadFx(Dt); } }
	else { Vel = (New - Old) / FMath::Max(Dt, 0.001f); }
	Yaw = FMath::FInterpTo(Yaw, Yaw + FRotator::NormalizeAxis(Net.Yaw - Yaw), Dt, 10.f);
	bAlerted = (Net.Flags & 16) != 0;
	bCrawling = (Net.Flags & 4) != 0;
	bClimbing = (Net.Flags & 8) != 0;
	bNetJet = (Net.Flags & 32) != 0;
	if (bClimbing) { WallHeading=Net.Yaw; }
	DownTime = (Net.Flags & 2) ? FMath::Max(DownTime, 0.3f) : 0.f;
	if (TickHeld(Dt)) { DownTime = bHeldUp ? 0.f : FMath::Max(DownTime, 0.3f); }
	if (bNetWounded && !(Net.Flags & 64) && !(Net.Flags & 1)) { WoundHeal(); }   // l'hanno rialzato
	bNetWounded = (Net.Flags & 64) != 0;
	if (!bDead) { MoveState.bGround = FMath::Abs(Vel.Z) < 150.f; }
	FlinchTime = FMath::Max(0.f, FlinchTime - Dt);
	AttackTimer = FMath::Max(0.f, AttackTimer - Dt);
	if (Net.Attack != SeenAttack)
	{
		SeenAttack = Net.Attack;
		AttackTimer = 1.1f;
	}
	// morto per chi comanda ma non qui (un colpo perso): muore anche qui
	if ((Net.Flags & 1) && !bDead)
	{
		EyeNet::FApplyScope Scope;
		Die(-GetActorForwardVector(), nullptr, 0);
	}
	if (bDead && IsCelestial())
	{
		FallFromSky(Dt);
		if (SkyFall == 2) { return; }
	}
	// lontano non serve animare spesso
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	const float PD = Me ? FVector::Dist(Me->GetActorLocation(), GetActorLocation()) : 0.f;
	AnimSkipDt += Dt;
	if (PD < 3500.f || ++AnimFrame % 2 == 0)
	{
		Animate(FMath::Min(AnimSkipDt, 0.2f));
		AnimSkipDt = 0.f;
	}
}

// ----------------------------------------------------------------------
// REAZIONI AI POTERI (Claude di Simo): uno strato colorato sopra tutto il corpo (M_PowerOverlay) e un movimento
// sopra l'animazione. Ghiaccio azzurro e fermo; fuoco arancio che si agita; scossa bianca che trema; vortice viola
// che gira; sanguisuga rossa che si piega; sciame giallo-verde che si contorce; hackerato verde (IsHacked).
// Si chiama in fondo ad Animate: vale anche per chi guarda da lontano in rete.
// ----------------------------------------------------------------------
void AEyeTerraEnemy::PowerReact(int32 R, float Seconds)
{
	if (R < 0 || R >= R_Num || bDead) { return; }
	ReactTime[R] = FMath::Max(ReactTime[R], Seconds);
	ReactLast = R;   // l'ultimo potere ricevuto si vede sopra gli altri
}

void AEyeTerraEnemy::UpdateReactions(float Dt)
{
	for (float& T : ReactTime) { T = FMath::Max(0.f, T - Dt); }
	if (bDead) { for (float& T : ReactTime) { T = 0.f; } }
	// il piu' importante si vede
	static const int32 Order[R_Num] = { R_Shock, R_Frozen, R_Burning, R_Drain, R_Vortex, R_Swarm };
	int32 Top = -1;
	if (ReactTime[ReactLast] > 0.f) { Top = ReactLast; }
	else { for (int32 R : Order) { if (ReactTime[R] > 0.f) { Top = R; break; } } }
	const bool bHackGlow = !bDead && IsHacked();
	if (Top < 0 && !bHackGlow)
	{
		if (bReactOverlay)
		{
			TArray<UMeshComponent*> Comps;
			GetComponents<UMeshComponent>(Comps);
			for (UMeshComponent* C : Comps) { C->SetOverlayMaterial(nullptr); }
			// i blocchi riprendono il loro materiale
			for (const TPair<TWeakObjectPtr<UMeshComponent>, TWeakObjectPtr<UMaterialInterface>>& P : ReactSaved)
			{
				if (P.Key.IsValid() && P.Value.IsValid()) { P.Key->SetMaterial(0, P.Value.Get()); }
			}
			ReactSaved.Reset();
			bReactOverlay = false;
		}
		return;
	}
	// lo strato
	if (!ReactMID)
	{
		static TWeakObjectPtr<UMaterialInterface> Base;
		if (!Base.IsValid()) { Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_PowerOverlay.M_PowerOverlay")); }
		if (!Base.IsValid()) { return; }
		ReactMID = UMaterialInstanceDynamic::Create(Base.Get(), this);
		static TWeakObjectPtr<UMaterialInterface> BlockBase;
		if (!BlockBase.IsValid()) { BlockBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_PowerBlock.M_PowerBlock")); }
		if (BlockBase.IsValid()) { ReactBlockMID = UMaterialInstanceDynamic::Create(BlockBase.Get(), this); }
	}
	const float T = GetWorld()->GetTimeSeconds();
	FLinearColor C(0.3f, 1.f, 0.4f, 2.f);   // hackerato
	float Amount = 0.45f, Flick = 0.f;
	const float Fade = Top >= 0 ? FMath::Clamp(ReactTime[Top] / 0.4f, 0.f, 1.f) : 1.f;
	switch (Top)
	{
	case R_Frozen: C = FLinearColor(0.25f, 0.65f, 1.f, 2.5f); Amount = 0.9f; break;
	case R_Burning: C = FLinearColor(1.f, 0.4f, 0.05f, 4.f + FMath::Sin(T * 23.f) * 1.5f); Amount = 0.8f; Flick = 0.8f; break;
	case R_Shock: C = FLinearColor(0.6f, 0.85f, 1.f, FMath::FRand() < 0.5f ? 9.f : 1.5f); Amount = 0.8f; Flick = 1.f; break;
	case R_Vortex: C = FLinearColor(0.55f, 0.15f, 1.f, 3.5f); Amount = 0.8f; Flick = 0.3f; break;
	case R_Drain: C = FLinearColor(1.f, 0.03f, 0.1f, 3.f + FMath::Sin(T * 9.f) * 1.5f); Amount = 0.85f; break;
	case R_Swarm: C = FLinearColor(0.7f, 1.f, 0.1f, 2.5f); Amount = 0.7f; Flick = 0.9f; break;
	default: break;
	}
	for (UMaterialInstanceDynamic* MID : { ReactMID.Get(), ReactBlockMID.Get() })
	{
		if (!MID) { continue; }
		MID->SetVectorParameterValue(TEXT("Tint"), C);
		MID->SetScalarParameterValue(TEXT("Amount"), Amount * Fade);
		MID->SetScalarParameterValue(TEXT("Flicker"), Flick);
	}
	if (!bReactOverlay)
	{
		TArray<UMeshComponent*> Comps;
		GetComponents<UMeshComponent>(Comps);
		for (UMeshComponent* M : Comps)
		{
			// i blocchi (mesh procedurali) non disegnano lo strato sopra: a loro si cambia il materiale finche' dura
			if (ReactBlockMID && M->IsA<UEyeMesh>())
			{
				ReactSaved.Add(M, M->GetMaterial(0));
				M->SetMaterial(0, ReactBlockMID);
			}
			else { M->SetOverlayMaterial(ReactMID); }
		}
		UE_LOG(LogTemp, Verbose, TEXT("EyeReact: %s strato su %d pezzi, blocchi col materiale cambiato %d, mid blocchi %d"), *GetName(), Comps.Num(), ReactSaved.Num(), ReactBlockMID ? 1 : 0);
		bReactOverlay = true;
	}
	// il movimento: sopra quello che Animate ha appena messo (Body viene rimesso a posto ogni volta)
	if (!Body || Top < 0) { return; }
	switch (Top)
	{
	case R_Shock:   // trema tutto
		EyePose::Add(Body, FRotator(FMath::FRandRange(-7.f, 7.f), FMath::FRandRange(-5.f, 5.f), FMath::FRandRange(-7.f, 7.f)));
		break;
	case R_Burning:   // si agita
		EyePose::Add(Body, FRotator(FMath::Sin(T * 11.f) * 6.f, FMath::Sin(T * 7.f) * 14.f, FMath::Sin(T * 13.f) * 12.f));
		break;
	case R_Vortex:   // gira su se stesso, inclinato verso il centro
		ReactSpin += Dt * 720.f;
		EyePose::Add(Body, FRotator(-15.f, ReactSpin, 10.f));
		break;
	case R_Drain:   // piegato indietro, tremante
		EyePose::Add(Body, FRotator(-14.f + FMath::Sin(T * 40.f) * 2.f, 0.f, FMath::Sin(T * 33.f) * 2.f));
		break;
	case R_Swarm:   // si contorce e si gratta
		EyePose::Add(Body, FRotator(FMath::Sin(T * 17.f) * 5.f, FMath::Sin(T * 9.f) * 18.f, FMath::Sin(T * 21.f) * 7.f));
		break;
	default:   // ghiaccio: fermo, un tremito di freddo
		EyePose::Add(Body, FRotator(0.f, 0.f, FMath::Sin(T * 60.f) * 0.6f));
		break;
	}
}

// ----------------------------------------------------------------------
// (Claude di Manu) I CORPI VERI DEI SOLDATI VICINI: gli stessi modelli Blender della folla e del giocatore,
// messi sui pezzi (busto, testa, braccia, gambe, fucile). Colpi, smembramento, sangue: tutto come prima.
// ----------------------------------------------------------------------
UStaticMeshComponent* AEyeTerraEnemy::ModelOn(int32 PartIdx, const TCHAR* Name, const FVector& At, const FRotator& Rot, float Scale)
{
	if (!Parts.IsValidIndex(PartIdx) || !Parts[PartIdx].Pivot) { return nullptr; }
	UStaticMesh* SM = EyeAssets::CloseBody(Name);
	if (!SM) { return nullptr; }
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetupAttachment(Parts[PartIdx].Pivot);
	C->SetStaticMesh(SM);
	C->SetRelativeLocationAndRotation(At, Rot);
	C->SetRelativeScale3D(FVector(Scale));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->ComponentTags.Add(TEXT("EyeNoBlock"));
	C->ComponentTags.Add(TEXT("EyeModel"));
	C->RegisterComponent();
	return C;
}

// ----------------------------------------------------------------------
// (Claude di Simo) I GUSCI: il primo colpo su un pezzo fa volare via la corazza e scopre la rovina, il secondo stacca l'arto
// ----------------------------------------------------------------------
void AEyeTerraEnemy::ShellOn(UStaticMeshComponent* C, int32 PartIdx, const TCHAR* Broken)
{
	if (!C || !Parts.IsValidIndex(PartIdx)) { return; }
	FModelShell S;
	S.C = C; S.Part = PartIdx;
	S.Broken = TStrongObjectPtr<UStaticMesh>(Broken ? EyeAssets::CloseBody(Broken) : nullptr);
	ModelShells.Add(S);
}

/** (Claude di Manu) Una zampa di ragno: femore sull'anca e tibia sul ginocchio (se mancano i pezzi, quella intera di prima). */
void AEyeTerraEnemy::AddSpiderLeg(const TCHAR* Prefix, int32 LegKind, const FVector& Hip, float Turned, int32 PartIdx)
{
	// i nomi restano in memoria: i gusci li ricordano fino al colpo
	auto N = [&](const TCHAR* Piece) -> const TCHAR*
	{
		static TMap<FString, TUniquePtr<FString>> Names;
		const FString Full = FString(Prefix) + Piece;
		TUniquePtr<FString>& Q = Names.FindOrAdd(Full);
		if (!Q) { Q = MakeUnique<FString>(Full); }
		return **Q;
	};
	UStaticMeshComponent* Z = ModelOn(Torso, N(TEXT("Femore")), Hip, FRotator(0.f, Turned, 0.f));
	const FVector2f K = EyeSpider::Geom(LegKind).Knee;
	UStaticMeshComponent* T = Z ? ModelOn(Torso, N(TEXT("Tibia")), FVector(K.X, 0.f, K.Y)) : nullptr;
	if (!T)
	{
		if (Z) { Z->DestroyComponent(); }
		Z = ModelOn(Torso, N(TEXT("Zampa")), Hip, FRotator(0.f, Turned, 0.f));
		ModelLegs.Add(Z);
		ShellOn(Z, PartIdx, N(TEXT("ZampaOssa")));
		return;
	}
	T->AttachToComponent(Z, FAttachmentTransformRules::KeepRelativeTransform);
	ModelLegs.Add(Z); ModelKnees.Add(T);
	ShellOn(Z, PartIdx, N(TEXT("FemoreOssa"))); ShellOn(T, PartIdx, N(TEXT("TibiaOssa")));
}

void AEyeTerraEnemy::TickSpiderLegs(float Dt)
{
	if (Torso == INDEX_NONE || !Parts[Torso].Pivot || ModelLegs.Num() != 6) { return; }
	const FTransform W = Parts[Torso].Pivot->GetComponentTransform();
	const int32 LegKind = FMath::Clamp((int32)ClassKind, 0, 3);
	static const FVector Big[4] = { FVector(1.f), FVector(1.12f, 1.18f, 1.12f), FVector(0.92f, 0.74f, 1.14f), FVector(0.80f, 0.86f, 0.74f) };
	static const float A[3] = { 50.f, 92.f, 138.f };
	FVector Hips[6];
	for (int32 i = 0; i < 6; ++i)
	{
		const float Ar = FMath::DegreesToRadians(A[i % 3]);
		Hips[i] = FVector(0.f, 0.f, -18.f) + FVector(21.f * FMath::Cos(Ar) + 1.f, EyeSpider::Side(i) * 17.5f * FMath::Sin(Ar), -5.f) * Big[LegKind];
	}
	// il corpo si alza e si abbassa, il terreno resta sotto i piedi dell'attore
	const bool bWall = bClimbing || WallBlend > 0.3f;
	const float Sc = FMath::Max(0.1f, float(W.GetScale3D().Z));
	const float Floor = bWall ? -96.f : float(GetActorLocation().Z - W.GetLocation().Z) / Sc;
	const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
	const float Feet = float(GetActorLocation().Z);
	Gait.Tick(Dt, W, Hips, Floor, bWall ? Vel : FVector(Vel.X, Vel.Y, 0.f), LegKind, FMath::Clamp(AirBlend, 0.f, 1.f), float(GetWorld()->GetTimeSeconds()) + GetUniqueID() % 31, [&](const FVector& P, float& Z)
	{
		if (!VW) { return false; }
		Z = VW->GroundNear(FVector(P.X, P.Y, Feet), 75.f);
		return true;
	});
	for (int32 i = 0; i < 6; ++i)
	{
		if (USceneComponent* Z = ModelLegs[i].Get()) { FRotator H = Gait.Out[i].Hip; H.Pitch += Alive.Leg[i]; EyePose::Turn(Z, H); if (USceneComponent* T = ModelKnees[i].Get()) { EyePose::Turn(T, FRotator(Gait.Out[i].Knee, 0.f, 0.f)); } }
	}
}

bool AEyeTerraEnemy::WholeOn(int32 PartIdx, const TCHAR* Whole, const TCHAR* Inner, std::initializer_list<const TCHAR*> Shells, const FVector& At, const FRotator& Rot)
{
	UStaticMeshComponent* C = ModelOn(PartIdx, Whole, At, Rot);
	if (!C) { return false; }
	ShellOn(C, PartIdx, Inner);
	int32 n = 0;
	for (const TCHAR* S : Shells) { if (S && n < 4) { ModelShells.Last().Fly[n++] = S; EyeAssets::CloseBody(S); } }   // gia' caricati: al colpo niente scatto
	return true;
}

/** Vero se il guscio di quel pezzo ha preso il colpo (c'era ancora, o e' saltato in questo istante). */
bool AEyeTerraEnemy::BreakShell(int32 PartIdx, const FVector& Dir, float Force)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (const float* At = ShellGone.Find(PartIdx)) { return Now - *At < 0.12f; }   // i pallini dello stesso sparo contano uno
	bool bAny = false;
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	static const FLinearColor Main[3] = { FLinearColor(0.12f, 0.07f, 0.045f), FLinearColor(0.60f, 0.60f, 0.58f), FLinearColor(0.02f, 0.045f, 0.02f) };
	const bool bFlower = HasFlower();
	const int32 F = bFlower ? 0 : FMath::Clamp(GetSoldierFaction(), 0, 2);
	for (int32 i = ModelShells.Num() - 1; i >= 0; --i)
	{
		if (ModelShells[i].Part != PartIdx) { continue; }
		const FModelShell S = ModelShells[i];
		ModelShells.RemoveAtSwap(i);
		UStaticMeshComponent* C = S.C.Get();
		if (!C || C->IsUsingAbsoluteLocation()) { continue; }
		bAny = true;
		if (FX && bFlower) { FX->Petals(C->Bounds.Origin, 34, PetalColor()); }   // il primo colpo in testa sfoglia la margherita
		else if (FX) { FX->Debris(C->Bounds.Origin, Main[F], 8, Dir * 160.f + FVector(0.f, 0.f, 200.f), 340.f, 3.5f); if (F == 1) { FX->LightShards(C->Bounds.Origin, 5, FLinearColor(1.f, 0.85f, 0.5f), 240.f); } }
		if (S.Broken.IsValid())
		{
			C->SetStaticMesh(S.Broken.Get());
			// i gusci nascono adesso, solo per volare via
			for (const TCHAR* N : S.Fly) { if (UStaticMeshComponent* G = N ? ModelOn(PartIdx, N, C->GetRelativeLocation(), C->GetRelativeRotation()) : nullptr) { FlingOne(G, G->Bounds.Origin, Dir + FMath::VRand() * 0.5f, FMath::Min(Force, 60.f)); } }
		}
		else { FlingOne(C, C->Bounds.Origin, Dir, FMath::Min(Force, 60.f)); }
	}
	if (!bAny) { return false; }
	ShellGone.Add(PartIdx, Now);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(F == 1 ? FName("glass_hit") : FName("metal_break"), Parts[PartIdx].Pivot->GetComponentLocation(), 0.8f, FMath::FRandRange(0.95f, 1.2f), 4500.f); }
	return true;
}

void AEyeTerraEnemy::ApplyModelBody()
{
	if (Kind == EEyeEnemyKind::Spider) { ApplySpiderModel(); return; }
	if (IsCelestial()) { ApplyCelestialModel(); return; }
	if (!(IsHuman() || IsDaisy()) || Torso == INDEX_NONE) { return; }
	static const bool bNoModels = FParse::Param(FCommandLine::Get(), TEXT("EyeNoModelBody"));
	if (bNoModels || !LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Modelli/SM_R_Busto.SM_R_Busto"))) { return; }
	// via quelli vecchi (MakeSoldier dopo BeginPlay rifa tutto)
	for (const FEyeBodyPart& P : Parts)
	{
		if (!P.Pivot) { continue; }
		TArray<USceneComponent*> Ch;
		P.Pivot->GetChildrenComponents(false, Ch);
		for (USceneComponent* C : Ch) { if (C && C->ComponentHasTag(TEXT("EyeModel"))) { C->DestroyComponent(); } }
	}
	ModelRings.Reset(); ModelWings.Reset(); ModelLegs.Reset(); ModelKnees.Reset(); Gait = FEyeSpiderGait(); Plumes.Seed((GetUniqueID() % 97) * 0.37f); ModelHaloArms.Reset(); ModelTails.Reset(); ModelShells.Reset(); ShellGone.Reset(); Loose.Reset();
	bModelBody = true;
	// i cubetti restano (nascosti) per i colpi e i buchi
	for (const FEyeBodyPart& P : Parts)
	{
		if (!P.Pivot) { continue; }
		for (USceneComponent* Ch : P.Pivot->GetAttachChildren()) { if (UEyeBlockMesh* B = Cast<UEyeBlockMesh>(Ch)) { B->SetVisibility(false); EyeBlocks::Sleep(B); } }
	}
	const int32 F = EyeTeam::IsFaction(Team) && !IsDaisy() ? GetSoldierFaction() : 3;   // (Claude di Manu) 3: banditi e gente, anche loro col corpo vero
	const bool bBig = Kind == EEyeEnemyKind::Brute;
	int32 ArmIdx[2] = { INDEX_NONE, INDEX_NONE }, ForeIdx[2] = { INDEX_NONE, INDEX_NONE }, LegIdx[2] = { INDEX_NONE, INDEX_NONE }, ShinIdx[2] = { INDEX_NONE, INDEX_NONE };
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		const FName N = Parts[i].Name;
		if (N == TEXT("arm_l")) { ArmIdx[0] = i; } else if (N == TEXT("arm_r")) { ArmIdx[1] = i; }
		else if (N == TEXT("forearm_l")) { ForeIdx[0] = i; } else if (N == TEXT("forearm_r")) { ForeIdx[1] = i; }
		else if (N == TEXT("leg_l")) { LegIdx[0] = i; } else if (N == TEXT("leg_r")) { LegIdx[1] = i; }
		else if (N == TEXT("shin_l")) { ShinIdx[0] = i; } else if (N == TEXT("shin_r")) { ShinIdx[1] = i; }
	}
	if (F < 3 && ClassKind > 0 && ApplyClassBody(F, ArmIdx, ForeIdx, LegIdx, ShinIdx)) { BuildAlive(F); return; }   // (Claude di Simo) le nove classi
	static const TCHAR* GunsN[3][2] = { { TEXT("AN_Fucile"), TEXT("AN_Mitra") }, { TEXT("AO_Fucile"), TEXT("AO_Mitra") }, { TEXT("AV_Fucile"), TEXT("AV_Mitra") } };
	if (F == 1)
	{
		// (Claude di Simo) I FEDELI: la statua viva (Tools/statua_blender.py), gli stessi pezzi del giocatore. Niente armi: le magie partono dalle mani
		if (Head != INDEX_NONE) { Parts[Head].Pivot->SetRelativeLocation(FVector(-1.43f, 0.f, 74.3f)); }
		const FVector C(0.f, 0.f, 22.f);
		auto Idx = [&](int32 i) { return i != INDEX_NONE ? i : Torso; };
		const bool bWhole = WholeOn(Torso, TEXT("S_InteroCorpo"), TEXT("S_CorpoVeste"), { TEXT("S_Guscio1"), TEXT("S_Guscio2"), TEXT("S_Guscio4"), TEXT("S_Guscio5") }, C);
		if (!bWhole) { ModelOn(Torso, TEXT("S_Corpo"), C); }
		const int32 Where[5] = { Torso, Torso, Idx(ArmIdx[0]), Torso, Torso };
		for (int32 n = 0; n < 5; ++n) { if (bWhole && n != 2) { continue; } ShellOn(ModelOn(Torso, *FString::Printf(TEXT("S_Guscio%d"), n + 1), C), Where[n]); }
		if (!bWhole) { ModelOn(Torso, TEXT("S_Veste"), C); }
		if (UStaticMeshComponent* R = ModelOn(Torso, TEXT("S_Aureola"), FVector(-27.f, 0.f, 96.f))) { ModelRings.Add(R); }
		static const TCHAR* WingN[6] = { TEXT("S_AlaD"), TEXT("S_AlaS"), TEXT("S_AlaBassaD"), TEXT("S_AlaBassaS"), TEXT("S_AlaGiuD"), TEXT("S_AlaGiuS") };
		static const FVector WingAt[3] = { FVector(-10.f, 7.f, 58.f), FVector(-15.f, 7.f, 46.f), FVector(-20.f, 6.f, 34.f) };
		for (int32 w = 0; w < 6; ++w)
		{
			UStaticMeshComponent* W = ModelOn(Torso, WingN[w], WingAt[w / 2] * FVector(1.f, w & 1 ? -1.f : 1.f, 1.f));
			if (W) { ModelWings.Add(W); }
			if (w < 2) { ShellOn(W, Idx(LegIdx[w & 1 ? 0 : 1]), w & 1 ? TEXT("S_AlaOssaS") : TEXT("S_AlaOssaD")); }
		}
		if (!WholeOn(Head, TEXT("S_InteroTesta"), TEXT("S_Testa"), { TEXT("S_GuscioTesta") }, FVector::ZeroVector))
		{
			ModelOn(Head, TEXT("S_Testa"), FVector::ZeroVector);
			ShellOn(ModelOn(Head, TEXT("S_GuscioTesta"), FVector::ZeroVector), Head);
		}
		for (int32 k = 0; k < 4; ++k)
		{
			const float S = k < 2 ? 1.f : -1.f;
			UStaticMeshComponent* A = ModelOn(Torso, k % 2 ? (S > 0 ? TEXT("S_BraccioAperto") : TEXT("S_BraccioApertoS")) : (S > 0 ? TEXT("S_Braccio") : TEXT("S_BraccioS")),
				k % 2 ? FVector(-1.5f, S * 17.5f, 47.f) : FVector(-2.42f, S * 22.33f, 64.7f));
			ModelHaloArms.Add(A);
			if (k % 2 == 0) { ShellOn(A, Idx(ArmIdx[S > 0 ? 1 : 0]), S > 0 ? TEXT("S_BraccioRotto") : TEXT("S_BraccioRottoS")); }
		}
		// l'anima: due aloni senza forma, dietro la testa e nel petto
		for (int32 k = 0; k < 2; ++k)
		{
			if (UStaticMeshComponent* A = ModelOn(Torso, TEXT("S_Alone"), k ? FVector(0.f, 0.f, 50.f) : FVector(-22.f, 0.f, 88.f), FRotator::ZeroRotator, k ? 0.8f : 1.15f)) { A->SetCastShadow(false); A->ComponentTags.Add(TEXT("EyeAnima")); }
		}
	}
	else if (F == 2)
	{
		// (Claude di Simo) I FNORD: la cacciatrice (Tools/cacciatrice_blender.py), gli stessi pezzi del giocatore. Niente fucile: falci e acido
		if (Head != INDEX_NONE) { Parts[Head].Pivot->SetRelativeLocation(FVector(44.f, 0.f, 44.f)); }
		const FVector C(0.f, 0.f, -18.f), Waist(-26.f, 0.f, -16.f);
		auto Idx = [&](int32 i) { return i != INDEX_NONE ? i : Torso; };
		WholeOn(Torso, TEXT("W_InteroCorpo"), TEXT("W_Corpo"), { TEXT("W_GuscioPetto"), TEXT("W_GuscioDorso"), TEXT("W_GuscioAnche") }, C);
		WholeOn(Torso, TEXT("W_InteroAddome"), TEXT("W_Addome"), { TEXT("W_GuscioVentre"), TEXT("W_GuscioCoda") }, Waist);
		WholeOn(Head, TEXT("W_InteroTesta"), TEXT("W_Testa"), { TEXT("W_GuscioTesta") }, FVector::ZeroVector);
		static const float A[3] = { 50.f, 92.f, 138.f };
		for (int32 s = -1; s <= 1; s += 2)
		{
			for (int32 k = 0; k < 3; ++k)
			{
				const float Ar = FMath::DegreesToRadians(A[k]);
				AddSpiderLeg(TEXT("W_"), 0, FVector(21.f * FMath::Cos(Ar) + 1.f, s * 17.5f * FMath::Sin(Ar), -23.f), s * A[k], Idx(LegIdx[s < 0 ? 0 : 1]));
			}
		}
		// le falci: 0 e 1 la destra (sopra, sotto), 2 e 3 la sinistra
		for (int32 S = 1; S >= -1; S -= 2)
		{
			UStaticMeshComponent* Up = ModelOn(Torso, TEXT("W_FalceSu"), FVector(32.f, S * 14.f, 13.f));
			UStaticMeshComponent* Low = ModelOn(Torso, TEXT("W_FalceGiu"), FVector(15.f, 0.f, 29.f));
			if (Up && Low) { Low->AttachToComponent(Up, FAttachmentTransformRules::KeepRelativeTransform); }
			ModelHaloArms.Add(Up); ModelHaloArms.Add(Low);
			ShellOn(Up, Idx(ArmIdx[S > 0 ? 1 : 0]), TEXT("W_FalceSuOssa"));
		}
	}
	else if (F == 3)
	{
		// I BANDITI (sagome nere con la testa a margherita) e LA GENTE (tre facce, due vestiti): gli stessi pezzi della folla e degli abitanti
		const bool bCivil = Kind == EEyeEnemyKind::Civilian || Kind == EEyeEnemyKind::Trader;
		static const TCHAR* Faces[3] = { TEXT("PC_TestaA"), TEXT("PC_TestaB"), TEXT("PC_TestaC") };
		const uint32 Who = GetUniqueID();
		const bool bFlower = HasFlower();
		ModelOn(Torso, bCivil ? (Who % 2 ? TEXT("PC_Busto") : TEXT("PC_Busto2")) : (bFlower ? TEXT("MG_Busto") : TEXT("P_Busto")), FVector::ZeroVector);
		if (Head != INDEX_NONE && bFlower)
		{
			const float Big = bBig ? 1.18f : 1.f;
			ModelOn(Head, TEXT("MG_Testa"), FVector(-1.3f, 0.f, -1.2f), FRotator::ZeroRotator, Big);
			const bool bRed = Kind == EEyeEnemyKind::Raider || Kind == EEyeEnemyKind::Cutter;
			ShellOn(ModelOn(Head, bRed ? TEXT("MG_PetaliR") : (Who % 3 == 0 ? TEXT("MG_PetaliB") : TEXT("MG_Petali")), FVector(-1.3f, 0.f, -1.2f), FRotator::ZeroRotator, Big), Head);
		}
		else if (Head != INDEX_NONE) { ModelOn(Head, bCivil ? Faces[Who % 3] : TEXT("P_Testa"), FVector(-1.3f, 0.f, -1.2f)); }
		for (int32 i = 0; i < 2; ++i)
		{
			const float S = i == 0 ? -1.f : 1.f;
			const FString C = bCivil ? TEXT("PC_") : (bFlower ? TEXT("MG_") : TEXT("P_")), Lg = bFlower ? TEXT("MG_") : TEXT("P_"), L = i == 0 ? TEXT("S") : TEXT("");
			ModelOn(ArmIdx[i], *(C + TEXT("Braccio") + L), FVector(-2.2f, -S * 1.7f, -3.9f), FRotator(0.f, 0.f, S * 7.f));
			ModelOn(ForeIdx[i], *(C + TEXT("Avambraccio") + L), FVector(-2.2f, -S * 1.7f + S * 3.4f, -1.6f));
			ModelOn(LegIdx[i], *(Lg + TEXT("Coscia") + L), FVector(2.7f, S * 1.1f, 5.6f));
			ModelOn(ShinIdx[i], *(Lg + TEXT("Stinco") + L), FVector(2.7f, S * 1.1f, 2.8f));
		}
		if (Kind == EEyeEnemyKind::Cutter) { ModelOn(ForeIdx[1], TEXT("MG_Lama"), FVector(0.f, 1.7f, -33.f), FRotator(-38.f, 0.f, 0.f)); }
		if (Weapon != INDEX_NONE) { ModelOn(Weapon, bMarksman ? TEXT("AN_Cecchino") : GunsN[0][bBig ? 1 : 0], FVector(-8.f, 0.f, -2.f)); }
	}
	else
	{
		// (Claude di Simo) I SEGUACI: il cyborg col giaccone (Tools/veterano_blender.py), pezzo per pezzo sulle giunture, ognuno col suo guscio
		WholeOn(Torso, TEXT("I_InteroBusto"), TEXT("I_Busto"), { TEXT("I_GuscioPetto"), TEXT("I_GuscioSchiena") }, FVector::ZeroVector);
		for (int32 s : {-1,1})
		{
			if (auto* Pod = ModelOn(Torso, s>0 ? TEXT("I_AlaD") : TEXT("I_AlaS"), FVector(-19.f,s*9.f,50.f))) { ModelWings.Add(Pod); }
			UStaticMeshComponent* Flap = ModelOn(Torso, s>0 ? TEXT("I_CappottoD") : TEXT("I_CappottoS"), FVector::ZeroVector);
			ModelTails.Add(Flap); ShellOn(Flap, Torso);
		}
		if (Head != INDEX_NONE) { WholeOn(Head, TEXT("I_InteroTesta"), TEXT("I_Testa"), { TEXT("I_GuscioTesta") }, FVector(-1.3f, 0.f, -1.2f)); }
		for (int32 i = 0; i < 2; ++i)
		{
			const float S = i == 0 ? -1.f : 1.f;
			const FString L = i == 0 ? TEXT("S") : TEXT("");
			auto Limb = [&](int32 P, const TCHAR* N, const FVector& At, const FRotator& R = FRotator::ZeroRotator)
			{
				static const TCHAR* GuscioN[8] = { TEXT("I_GuscioBraccio"), TEXT("I_GuscioBraccioS"), TEXT("I_GuscioAvambraccio"), TEXT("I_GuscioAvambraccioS"), TEXT("I_GuscioCoscia"), TEXT("I_GuscioCosciaS"), TEXT("I_GuscioStinco"), TEXT("I_GuscioStincoS") };
				const FString Gn = FString(TEXT("I_Guscio")) + N + L;
				const TCHAR* Fixed = nullptr;
				for (const TCHAR* G : GuscioN) { if (Gn == G) { Fixed = G; } }
				WholeOn(P, *(FString(TEXT("I_Intero")) + N + L), *(FString(TEXT("I_")) + N + L), { Fixed }, At, R);
			};
			Limb(ArmIdx[i], TEXT("Braccio"), FVector(-2.2f, -S * 1.7f, -3.9f), FRotator(0.f, 0.f, S * 7.f));
			Limb(ForeIdx[i], TEXT("Avambraccio"), FVector(-2.2f, -S * 1.7f + S * 3.4f, -1.6f));
			Limb(LegIdx[i], TEXT("Coscia"), FVector(2.7f, S * 1.1f, 5.6f));
			Limb(ShinIdx[i], TEXT("Stinco"), FVector(2.7f, S * 1.1f, 2.8f));
		}
		if (Weapon != INDEX_NONE) { ModelOn(Weapon, bMarksman ? TEXT("AN_Cecchino") : GunsN[0][bBig ? 1 : 0], FVector(-8.f, 0.f, -2.f)); }
	}
}

/** (Claude di Simo) IL SOLDATO COL CORPO DELLA SUA CLASSE: gli stessi pezzi del giocatore (Net/EyeAvatarClass.cpp) sulle giunture del nemico. */
bool AEyeTerraEnemy::ApplyClassBody(int32 F, const int32 (&ArmIdx)[2], const int32 (&ForeIdx)[2], const int32 (&LegIdx)[2], const int32 (&ShinIdx)[2])
{
	static const TCHAR* const Pre[3][3] = { { TEXT("KF_"), TEXT("KA_"), TEXT("KN_") }, { TEXT("FG_"), TEXT("FA_"), TEXT("FC_") }, { TEXT("QR_"), TEXT("QV_"), TEXT("QP_") } };
	const int32 Kd = FMath::Clamp((int32)ClassKind, 1, 3);
	// i nomi restano in memoria: i gusci li ricordano fino al colpo
	auto N = [&](const FString& Piece) -> const TCHAR*
	{
		static TMap<FString, TUniquePtr<FString>> Names;
		const FString Full = FString(Pre[F][Kd - 1]) + Piece;
		TUniquePtr<FString>& Q = Names.FindOrAdd(Full);
		if (!Q) { Q = MakeUnique<FString>(Full); }
		return **Q;
	};
	if (!EyeAssets::CloseBody(N(F == 0 ? TEXT("InteroBusto") : TEXT("Corpo")))) { return false; }
	auto Idx = [&](int32 i) { return i != INDEX_NONE ? i : Torso; };
	const FVector O = FVector::ZeroVector;
	if (F == 0)
	{
		WholeOn(Torso, N(TEXT("InteroBusto")), N(TEXT("Busto")), { N(TEXT("GuscioPetto")), N(TEXT("GuscioSchiena")) }, O);
		if (Head != INDEX_NONE) { WholeOn(Head, N(TEXT("InteroTesta")), N(TEXT("Testa")), { N(TEXT("GuscioTesta")) }, FVector(-1.3f, 0.f, -1.2f)); }
		for (int32 i = 0; i < 2; ++i)
		{
			const float S = i == 0 ? -1.f : 1.f;
			const FString L = i == 0 ? TEXT("S") : TEXT("");
			auto Limb = [&](int32 P, const TCHAR* Bone, const FVector& At, const FRotator& R = FRotator::ZeroRotator) { WholeOn(P, N(FString(TEXT("Intero")) + Bone + L), N(FString(Bone) + L), { N(FString(TEXT("Guscio")) + Bone + L) }, At, R); };
			Limb(ArmIdx[i], TEXT("Braccio"), FVector(-2.2f, -S * 1.7f, -3.9f), FRotator(0.f, 0.f, S * 7.f));
			Limb(ForeIdx[i], TEXT("Avambraccio"), FVector(-2.2f, S * 1.7f, -1.6f));
			Limb(LegIdx[i], TEXT("Coscia"), FVector(2.7f, S * 1.1f, 5.6f));
			Limb(ShinIdx[i], TEXT("Stinco"), FVector(2.7f, S * 1.1f, 2.8f));
		}
		// (Claude di Manu) il fucile in mano, come lo vede chi gioca: mitra, pompa o precisione secondo la classe e il ruolo
		if (Weapon != INDEX_NONE)
		{
			static const TCHAR* const Hold[3][2] = { { TEXT("AN_Mitra"), TEXT("AN_Fucile") }, { TEXT("AN_Mitra"), TEXT("AN_Fucile") }, { TEXT("AN_Cecchino"), TEXT("AN_Mitra") } };
			ModelOn(Weapon, SoldierRole == RoleSniper ? TEXT("AN_Cecchino") : Hold[Kd - 1][SoldierRole % 2], FVector(-8.f, 0.f, -2.f));
		}
		return true;
	}
	if (F == 1)
	{
		const FVector Up(0.f, 0.f, Kd == 1 ? 14.f : (Kd == 2 ? 10.f : 0.f)), C = FVector(0.f, 0.f, 22.f) + Up;
		if (Head != INDEX_NONE) { Parts[Head].Pivot->SetRelativeLocation(FVector(-1.43f, 0.f, 74.3f) + Up); }
		ModelOn(Torso, N(TEXT("Corpo")), C);
		ShellOn(ModelOn(Torso, N(TEXT("GuscioPetto")), C), Torso);
		ShellOn(ModelOn(Torso, N(TEXT("GuscioSchiena")), C), Torso);
		if (Kd != 2) { ShellOn(ModelOn(Torso, N(TEXT("GuscioGonna")), C), Idx(LegIdx[0])); }
		ModelOn(Head, TEXT("S_Testa"), O);
		ShellOn(ModelOn(Head, N(TEXT("GuscioTesta")), O), Head);
		if (Kd == 1) { if (UStaticMeshComponent* R = ModelOn(Torso, N(TEXT("Aureola")), C + FVector(-24.f, 0.f, 66.f))) { ModelRings.Add(R); } }
		if (Kd == 3)
		{
			ShellOn(ModelOn(Torso, N(TEXT("Organo")), C), Torso, N(TEXT("OrganoRotto")));
			static const FVector At[3] = { FVector(14.f, -58.f, 44.f), FVector(14.f, 60.f, 58.f), FVector(14.f, 52.f, -8.f) };
			for (const FVector& P : At) { ModelOn(Torso, N(TEXT("Maschera")), C + P); }
		}
		if (Kd == 2)
		{
			for (int32 w = 0; w < 4; ++w)
			{
				const bool bLeft = w & 1, bLow = w >= 2;
				const float S = bLeft ? -1.f : 1.f;
				UStaticMeshComponent* W = ModelOn(Torso, N(FString(bLow ? TEXT("AlaBassa") : TEXT("Ala")) + (bLeft ? TEXT("S") : TEXT(""))), C + (bLow ? FVector(-15.f, S * 7.f, 14.f) : FVector(-13.f, S * 7.f, 38.f)));
				if (W) { ModelWings.Add(W); }
				if (!bLow) { ShellOn(W, Idx(LegIdx[bLeft ? 0 : 1]), N(bLeft ? TEXT("AlaOssaS") : TEXT("AlaOssa"))); }
			}
			for (int32 i = 0; i < 2; ++i)
			{
				const float S = i == 0 ? -1.f : 1.f;
				const TCHAR* L = i == 0 ? TEXT("S") : TEXT("");
				ModelOn(Torso, N(FString(TEXT("Gamba")) + L), C + FVector(-2.f, S * 7.f, -16.f));
				ShellOn(ModelOn(Torso, N(FString(TEXT("GuscioGamba")) + L), C + FVector(-2.f, S * 7.f, -16.f)), Idx(LegIdx[i]));
			}
		}
		for (int32 k = 0; k < 2; ++k)
		{
			const float S = k == 0 ? 1.f : -1.f;
			const int32 Arm = Idx(ArmIdx[k == 0 ? 1 : 0]);
			UStaticMeshComponent* A = ModelOn(Torso, k == 0 ? TEXT("S_Braccio") : TEXT("S_BraccioS"), C + FVector(-2.42f, S * 22.33f, 42.7f));
			ModelHaloArms.Add(A); ModelHaloArms.Add(nullptr);   // il posto delle mani basse resta vuoto
			ShellOn(A, Arm, k == 0 ? TEXT("S_BraccioRotto") : TEXT("S_BraccioRottoS"));
			auto Held = [&](const TCHAR* Piece, const FVector& At, const FRotator& R, bool bShell)
			{
				UStaticMeshComponent* H = ModelOn(Torso, N(Piece), At, R);
				if (!H || !A) { return; }
				H->AttachToComponent(A, FAttachmentTransformRules::KeepRelativeTransform);
				if (bShell) { ShellOn(H, Arm); }
			};
			Held(k == 0 ? TEXT("GuscioSpalla") : TEXT("GuscioSpallaS"), O, FRotator::ZeroRotator, true);
			const FVector Palm(26.f, S * 51.f, -4.f);
			if (Kd == 1) { Held(k == 0 ? TEXT("Lancia") : TEXT("Bilancia"), Palm, k == 0 ? FRotator(62.f, 0.f, 0.f) : FRotator::ZeroRotator, false); }
			if (Kd == 2) { Held(TEXT("Anello"), Palm, FRotator::ZeroRotator, false); }
		}
		if (UStaticMeshComponent* A = ModelOn(Torso, TEXT("S_Alone"), C + FVector(-22.f, 0.f, 66.f), FRotator::ZeroRotator, 1.15f)) { A->SetCastShadow(false); }
		return true;
	}
	static const FVector Big[3] = { FVector(1.12f, 1.18f, 1.12f), FVector(0.92f, 0.74f, 1.14f), FVector(0.80f, 0.86f, 0.74f) };
	const FVector K = Big[Kd - 1], C(0.f, 0.f, -18.f), Waist = C + FVector(-26.f, 0.f, 2.f) * K;
	if (Head != INDEX_NONE) { Parts[Head].Pivot->SetRelativeLocation(C + FVector(44.f, 0.f, 62.f) * K); }
	ModelOn(Torso, N(TEXT("Corpo")), C);
	for (const TCHAR* G : { TEXT("GuscioPetto"), TEXT("GuscioDorso"), TEXT("GuscioAnche") }) { ShellOn(ModelOn(Torso, N(G), C), Torso); }
	if (Kd == 2) { ShellOn(ModelOn(Torso, N(TEXT("GuscioManto")), C), Torso); }
	Loose.Pump(ModelOn(Torso, N(TEXT("Addome")), Waist));
	for (const TCHAR* G : { TEXT("GuscioVentre"), TEXT("GuscioCoda") }) { UStaticMeshComponent* Gut = ModelOn(Torso, N(G), Waist); Loose.Pump(Gut); ShellOn(Gut, Torso); }
	if (Kd == 1) { ShellOn(ModelOn(Torso, N(TEXT("GuscioUovaD")), Waist), Idx(LegIdx[1])); ShellOn(ModelOn(Torso, N(TEXT("GuscioUovaS")), Waist), Idx(LegIdx[0])); }
	ModelOn(Head, N(TEXT("Testa")), O);
	ShellOn(ModelOn(Head, N(TEXT("GuscioTesta")), O), Head);
	static const float A[3] = { 50.f, 92.f, 138.f };
	for (int32 s = -1; s <= 1; s += 2)
	{
		for (int32 k = 0; k < 3; ++k)
		{
			const float Ar = FMath::DegreesToRadians(A[k]);
			AddSpiderLeg(Pre[F][Kd - 1], Kd, C + FVector(21.f * FMath::Cos(Ar) + 1.f, s * 17.5f * FMath::Sin(Ar), -5.f) * K, s * A[k], Idx(LegIdx[s < 0 ? 0 : 1]));
		}
	}
	for (int32 S = 1; S >= -1; S -= 2)
	{
		UStaticMeshComponent* Up = ModelOn(Torso, N(TEXT("Braccio")), C + FVector(32.f, S * 14.f, 31.f) * K);
		UStaticMeshComponent* Low = ModelOn(Torso, N(TEXT("Arma")), FVector(15.f, 0.f, 29.f) * K);
		if (Up && Low) { Low->AttachToComponent(Up, FAttachmentTransformRules::KeepRelativeTransform); }
		ModelHaloArms.Add(Up); ModelHaloArms.Add(Low);
		ShellOn(Up, Idx(ArmIdx[S > 0 ? 1 : 0]), N(TEXT("BraccioOssa")));
	}
	return true;
}

/** (Claude di Simo) i pezzetti che pendono, attaccati alle giunture del nemico. */
void AEyeTerraEnemy::BuildAlive(int32 F)
{
	static const FVector Big[3] = { FVector(1.12f, 1.18f, 1.12f), FVector(0.92f, 0.74f, 1.14f), FVector(0.80f, 0.86f, 0.74f) };
	const int32 Kd = FMath::Clamp((int32)ClassKind, 1, 3);
	const FVector Chest = F == 0 ? FVector::ZeroVector : (F == 1 ? FVector(0.f, 0.f, 22.f + (Kd == 1 ? 14.f : (Kd == 2 ? 10.f : 0.f))) : FVector(0.f, 0.f, -18.f));
	Loose.Build(F, Kd, [&](uint8 Where, const TCHAR* Mesh, const FVector& At, const FRotator& Rot, float Scale) -> UStaticMeshComponent*
	{
		if (Where == FEyeLoose::Head) { return ModelOn(Head, Mesh, At + (F == 0 ? FVector(-1.3f, 0.f, -1.2f) : FVector::ZeroVector), Rot, Scale); }
		if (Where == FEyeLoose::Chest) { return ModelOn(Torso, Mesh, Chest + At, Rot, Scale); }
		if (Where == FEyeLoose::Belly) { return ModelOn(Torso, Mesh, Chest + FVector(-26.f, 0.f, 2.f) * Big[Kd - 1] + At, Rot, Scale); }
		const TArray<TWeakObjectPtr<USceneComponent>>& List = Where <= FEyeLoose::HandL ? ModelHaloArms : ModelWings;
		const int32 I = Where == FEyeLoose::HandR || Where == FEyeLoose::WingR ? 0 : (Where == FEyeLoose::HandL ? 2 : 1);
		USceneComponent* On = List.IsValidIndex(I) ? List[I].Get() : nullptr;
		UStaticMeshComponent* C = On ? ModelOn(Torso, Mesh, At, Rot, Scale) : nullptr;
		if (C) { C->AttachToComponent(On, FAttachmentTransformRules::KeepRelativeTransform); }
		return C;
	});
}

/** Sopra ogni posa: respiro, istinto di fazione, la molla dei colpi. */
void AEyeTerraEnemy::PoseAlive(float Dt)
{
	if (!bModelBody || !Loose.Any()) { return; }
	const bool bPose = !bDead && DownTime <= 0.f && !bCrawling && !bClimbing && Torso != INDEX_NONE && HeldBlend < 0.01f && AirBlend < 0.05f;
	Alive.Tick(Dt, GetSoldierFaction(), GetUniqueID() * 2654435761u, FMath::Min(AnimMove, 1.f), bDead ? 0.f : 1.f - FMath::Clamp(Health / FMath::Max(1.f, FullHealth), 0.f, 1.f), bAlerted, WalkPhase);
	if (bDead) { Alive.bShut = true; Alive.Swell = 0.f; Alive.Jaw = 0.f; }
	if (bPose)
	{
		USceneComponent* P = Parts[Torso].Pivot;
		EyePose::Turn(P, P->GetRelativeRotation().Quaternion() * Alive.Body.Quaternion());
		EyePose::Place(P, P->GetRelativeLocation() + Alive.Shift);
		// (Claude di Manu) il ragno segue la pendenza; l'angelo si inclina in curva e sale quando le ali spingono giu'
		if (GetSoldierFaction() == 2 && ModelKnees.Num() == 6) { EyePose::Turn(P, Gait.Tilt.Quaternion() * P->GetRelativeRotation().Quaternion()); }
		else if (GetSoldierFaction() == 1)
		{
			Heavy.Tick(Dt, 1, GetActorRotation().UnrotateVector(Vel), float(GetActorRotation().Yaw));
			EyePose::Turn(P, P->GetRelativeRotation().Quaternion() * (Heavy.Body * 0.7f).Quaternion());
			EyePose::Place(P, P->GetRelativeLocation() + FVector(0.f, 0.f, Plumes.Heave));
		}
		if (Head != INDEX_NONE && !Parts[Head].bDetached) { USceneComponent* H = Parts[Head].Pivot; EyePose::Turn(H, H->GetRelativeRotation().Quaternion() * Alive.Head.Quaternion()); }
	}
	else { for (float& X : Alive.Leg) { X = 0.f; } }
	const APawn* Me = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
	if (!Me || FVector::DistSquared(Me->GetActorLocation(), GetActorLocation()) < 3600.f * 3600.f)
	{
		Loose.Tick(Dt, Alive, Vel, GetActorQuat(), Head != INDEX_NONE && !Parts[Head].bDetached, float(GetWorld()->GetTimeSeconds()));
	}
}

void AEyeTerraEnemy::TickModelBody(float Dt)
{
	ModelSpeed = FMath::Lerp(ModelSpeed, bClimbing ? float(Vel.Size()) : float(Vel.Size2D()), 1.f-FMath::Exp(-9.f*Dt));
	if (Kind == EEyeEnemyKind::Spider) { TickSpiderModel(Dt); }
	else if (Kind == EEyeEnemyKind::Seraph) { TickCelestialModel(); }
	const float Run = FMath::Clamp(ModelSpeed / 350.f, 0.f, 1.f);
	WingPhase = FMath::Fmod(WingPhase + Dt*(2.f+Run*5.f), 2.f*PI);
	// gli anelli d'oro: girano piu' forte quando corre o spara
	WingClock=FMath::Fmod(WingClock+Dt*(2.5f+Run*5.f+(bAlerted?1.f:0.f)),10.f*PI);
	const int32 Mine = GetSoldierFaction();
	for (int32 j = 0; j < ModelHaloArms.Num() && j < 4; ++j)
	{
		USceneComponent* Arm = ModelHaloArms[j].Get();
		if (!Arm) { continue; }
		const float Hand = j < 2 ? 1.f : -1.f, Own = GetUniqueID() % 53 * 0.31f;
		if (Mine == 2)
		{
			// (Claude di Simo) le falci: alzate quando ha visto qualcuno, si abbattono a ogni colpo; ferme respirano
			const float Up = bAlerted && !bDead ? 22.f : 0.f;
			if (j % 2 == 0) { EyePose::Turn(Arm, FRotator(Up - RifleKick * 58.f + FMath::Sin(WingClock * 0.5f + Own + j) * 3.f + FMath::Sin(WalkPhase + j) * Run * 7.f, Hand * (27.f - RifleKick * 22.f), 0.f)); }
			else { EyePose::Turn(Arm, FRotator((Hand > 0.f ? 14.f : -22.f) - Up * 0.4f + RifleKick * 34.f, 0.f, 0.f)); }
			continue;
		}
		// i Fedeli: le mani alte benedicono (e scagliano la magia), quelle basse stanno aperte
		static const float Rest[4] = { 38.f, -20.f, -38.f, 20.f };
		const bool bHigh = j % 2 == 0;
		const float Fan = FMath::Sin(WingClock * 0.6f + j * 0.7f + Own) * 5.f, Guard = bAlerted && !bDead ? 20.f : 0.f;
		const float Turn = Hand * (FMath::Sin(WalkPhase + j) * Run * 12.f - (bHigh ? 14.f + Guard + RifleKick * 34.f : 6.f));
		EyePose::Turn(Arm, FRotator(bHigh ? RifleKick * 16.f : 0.f, Turn, 0.f).Quaternion() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Rest[j] + Hand * (bHigh ? Fan : -Fan))));
	}
	// il giaccone dei Seguaci: ogni falda segue la sua coscia
	for (int32 s = 0; s < ModelTails.Num() && s < 2; ++s)
	{
		USceneComponent* Flap = ModelTails[s].Get();
		if (!Flap || !Legs.IsValidIndex(s) || !Parts[Legs[s]].Pivot) { continue; }
		const float Thigh = FRotator::NormalizeAxis(Parts[Legs[s]].Pivot->GetRelativeRotation().Pitch);
		const FQuat Q = FRotator(FMath::Clamp(Thigh * (Thigh > 0.f ? 0.62f : 0.8f) - Run * 6.f, -50.f, 60.f), 0.f, 0.f).Quaternion();
		const FVector Pv(0.f, 0.f, 9.f);
		EyePose::Set(Flap, Pv - Q.RotateVector(Pv), Q);
	}
	const float RingSpd = 0.6f + Run * 1.6f + (bAlerted ? 0.8f : 0.f);
	for (int32 k = 0; k < ModelRings.Num(); ++k)
	{
		if (USceneComponent* R = ModelRings[k].Get()) { EyePose::Spin(R, FQuat(Mine == 1 ? FVector::ForwardVector : FVector::UpVector, Dt * RingSpd * 0.4f)); }
	}
	if (Mine == 1 && ModelWings.Num() > 0) { Plumes.Tick(Dt, ModelSpeed, float(Vel.Z), FMath::Clamp(AirBlend, 0.f, 1.f), RifleKick, bAlerted, bDead); }   // (Claude di Manu) le ali si aprono e si chiudono
	for (int32 k = 0; k < ModelWings.Num(); ++k)
	{
		USceneComponent* W = ModelWings[k].Get();
		if (!W) { continue; }
		const int32 Species = GetSoldierFaction();
		const float Side = W->GetRelativeLocation().Y<0.f ? -1.f : 1.f;
		if (Species!=1)
		{
			const float Phase = WingPhase+(GetUniqueID()%37)*0.43f;
			if (Species==2)
			{
				const float Snap = 5.f+FMath::Sin(Phase*2.f+k*0.32f)*4.f+Run*9.f+(bAlerted?8.f:0.f);
				EyePose::Turn(W, FRotator(-Snap*0.45f,Side*Snap,0.f));
			}
			else
			{
				const float Flex=FMath::Sin(Phase)*(3.f+Run*8.f);
				EyePose::Turn(W, FRotator(Flex,Side*(Flex+Run*13.f),Side*Run*9.f));
			}
			continue;
		}
		const float Tier = float(k / 2);   // sei ali su tre piani: quelle sotto un soffio dopo e meno, cosi' le piume non si incrociano
		EyePose::Turn(W, Plumes.Pose(Side, Tier));
	}
	// le sei zampe del ragno: tre per lato a passo alterno
	const float Amp = FMath::Clamp(ModelSpeed / 200.f, 0.f, 1.f);
	static const float A[3] = { 50.f, 92.f, 138.f };
	const bool bKnees = ModelKnees.Num() == 6;
	if (bKnees && !bDead) { TickSpiderLegs(Dt); }
	for (int32 i = 0; i < ModelLegs.Num() && !bKnees; ++i)
	{
		USceneComponent* Z = ModelLegs[i].Get();
		if (!Z) { continue; }
		const int32 s = i < 3 ? -1 : 1, k = i % 3;
		const float P = WalkPhase + ((k + (s > 0 ? 1 : 0)) % 2) * PI;
		const float Sw = FMath::Sin(P) * (14.f + 9.f * WallBlend) * Amp, Up = FMath::Square(FMath::Max(0.f, FMath::Cos(P))) * (15.f + 13.f * WallBlend) * Amp;
		EyePose::Turn(Z, FRotator(Up + Alive.Leg[i], s * (A[k] + (k % 2 ? 6.f : -6.f)) - Sw * s, 0.f));
	}
	// i pezzi staccati: volano, girano, cadono e restano a terra
	for (int32 i = FlyModels.Num() - 1; i >= 0; --i)
	{
		FFlyModel& M = FlyModels[i];
		USceneComponent* C = M.C.Get();
		if (!C) { FlyModels.RemoveAtSwap(i); continue; }
		M.Time += Dt;
		if (M.Time > 20.f) { if (M.bGun) { C->SetVisibility(false, true); } else { TArray<USceneComponent*> Sub; C->GetChildrenComponents(true, Sub); for (USceneComponent* Q : Sub) { if (Q) { Q->DestroyComponent(); } } C->DestroyComponent(); } FlyModels.RemoveAtSwap(i); continue; }   // l'arma si nasconde: il corpo la conta ancora fra i suoi pezzi
		if (M.Vel.IsNearlyZero()) { continue; }
		M.Vel.Z -= EyeTerra::GravityAt(C->GetComponentLocation().X) * Dt;
		const FVector From = C->GetComponentLocation(), To = From + M.Vel * Dt;
		FHitResult H;
		if (GetWorld()->LineTraceSingleByChannel(H, From, To - FVector(0, 0, 6.f), ECC_Visibility, FCollisionQueryParams(NAME_None, false, this)))
		{
			C->SetWorldLocation(H.ImpactPoint + FVector(0, 0, 4.f));
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { if (M.bGun) { FX->Sparks(H.ImpactPoint, FVector(0, 0, 1), 3, FLinearColor(1.f, 0.7f, 0.3f), 260.f); } else if (Kind == EEyeEnemyKind::Spider) { FX->Sparks(H.ImpactPoint, FVector(0, 0, 1), 6, FLinearColor(0.45f, 1.f, 0.4f), 400.f); } else { FX->Blood(H.ImpactPoint, FVector(0, 0, 1), 8, 200.f, 0.5f); } }
			M.Vel = M.Vel.Size() > 300.f ? FVector(M.Vel.X * 0.3f, M.Vel.Y * 0.3f, -M.Vel.Z * 0.25f) : FVector::ZeroVector;
			M.Spin *= 0.4f;
			if (M.bGun && M.Vel.IsZero()) { C->SetWorldRotation(FRotator(0.f, C->GetComponentRotation().Yaw, 90.f)); }   // l'arma resta coricata
			continue;
		}
		C->SetWorldLocation(To);
		C->AddWorldRotation(M.Spin * Dt);
	}
}

void AEyeTerraEnemy::FlingOne(USceneComponent* C, const FVector& From, const FVector& Dir, float Force)
{
	C->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true);
	EyeCarve::Hit(Cast<UStaticMeshComponent>(C), From, 8.f);   // (Claude di Manu) lo strappo, a cubi
	// (Claude di Simo) il posto resta, vuoto: gli altri pezzi tengono il loro numero
	for (TArray<TWeakObjectPtr<USceneComponent>>* L : { &ModelRings, &ModelWings, &ModelLegs, &ModelHaloArms, &ModelTails }) { for (TWeakObjectPtr<USceneComponent>& W : *L) { if (W.Get() == C) { W = nullptr; } } }
	FFlyModel M;
	M.C = C;
	M.Vel = Dir.GetSafeNormal() * FMath::Clamp(Force * 6.f, 200.f, 900.f) + FVector(0, 0, FMath::FRandRange(250.f, 600.f)) + FMath::VRand() * 150.f;
	M.Spin = FRotator(FMath::FRandRange(-500.f, 500.f), FMath::FRandRange(-500.f, 500.f), FMath::FRandRange(-500.f, 500.f));
	FlyModels.Add(M);
}

void AEyeTerraEnemy::FlingModels(int32 PartIdx, const FVector& Dir, float Force)
{
	if (!bModelBody || !Parts.IsValidIndex(PartIdx) || !Parts[PartIdx].Pivot) { return; }
	TArray<USceneComponent*> Ch;
	Parts[PartIdx].Pivot->GetChildrenComponents(false, Ch);
	for (USceneComponent* C : Ch)
	{
		if (!C || !C->ComponentHasTag(TEXT("EyeModel")) || !C->IsVisible()) { continue; }
		FlingOne(C, Parts[PartIdx].Pivot->GetComponentLocation(), Dir, Force);
	}
}
