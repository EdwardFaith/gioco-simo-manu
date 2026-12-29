#include "Net/EyeAvatar.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeCockpit.h"
#include "Terra/EyeClassCast.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeMotion.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeClimate.h"
#include "Terra/EyeTerraGen.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeSurvivor.h"   // EyeOutfits (i vestiti)
#include "Core/EyeAssets.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Core/EyeMesh.h"
#include "Engine/StaticMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	const TCHAR* Cube = TEXT("Cube");
	const TCHAR* Cyl = TEXT("Cylinder");
	const TCHAR* Ball = TEXT("Sphere");
	constexpr uint32 Leather = 0x120e0b, Sole = 0x050505, Belt = 0x2c1d12, Steel = 0x8a8272, Cartridge = 0x9a1410, Brass = 0xb08a3a,
		Skin = 0xc49070, Hair = 0x1a120c, GunMetal = 0x1a1a1e, Wood = 0x3a1a0a;
	// il Fnord: chitina verde scuro, ventre piu' chiaro, occhi rossi lucidi, ali grigie
	constexpr uint32 Chitin = 0x1d3324, ChitinLight = 0x4a5a2a, FnordEye = 0x8a0d06, FnordWing = 0x6a7480;

	FLinearColor HexColor(uint32 Hex)
	{
		return FLinearColor(FColor((Hex >> 16) & 255, (Hex >> 8) & 255, Hex & 255));
	}

	/** Un modello OBJ (da Blender), letto una volta sola. */
	struct FObjMesh
	{
		TArray<FVector> V;
		TArray<FVector> N;
		TArray<int32> T;
		bool bOk = false;
	};

	const FObjMesh& LoadObj(const TCHAR* Name)
	{
		static TMap<FString, FObjMesh> Cache;
		if (const FObjMesh* Found = Cache.Find(Name))
		{
			return *Found;
		}
		FObjMesh& M = Cache.Add(Name);
		FString Text;
		const FString Path = FPaths::ProjectContentDir() / TEXT("Fnord") / (FString(Name) + TEXT(".obj"));
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			UE_LOG(LogTemp, Warning, TEXT("Fnord: manca %s"), *Path);
			return M;
		}
		TArray<FVector> Pos, Nor;
		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines);
		TMap<FIntPoint, int32> Map;
		for (const FString& L : Lines)
		{
			if (L.StartsWith(TEXT("v ")) || L.StartsWith(TEXT("vn ")))
			{
				TArray<FString> P;
				L.ParseIntoArrayWS(P);
				if (P.Num() >= 4)
				{
					const FVector X(FCString::Atof(*P[1]), FCString::Atof(*P[2]), FCString::Atof(*P[3]));
					(P[0] == TEXT("v") ? Pos : Nor).Add(X);
				}
			}
			else if (L.StartsWith(TEXT("f ")))
			{
				TArray<FString> P;
				L.ParseIntoArrayWS(P);
				for (int32 k = 1; k < P.Num() && k <= 3; ++k)
				{
					FString A, B;
					P[k].Split(TEXT("//"), &A, &B);
					const FIntPoint Key(FCString::Atoi(*A) - 1, FCString::Atoi(*B) - 1);
					int32* I = Map.Find(Key);
					if (!I)
					{
						const int32 New = M.V.Num();
						M.V.Add(Pos.IsValidIndex(Key.X) ? Pos[Key.X] : FVector::ZeroVector);
						M.N.Add(Nor.IsValidIndex(Key.Y) ? Nor[Key.Y] : FVector::UpVector);
						I = &Map.Add(Key, New);
					}
					M.T.Add(*I);
				}
			}
		}
		// ogni triangolo anche al rovescio: il verso giusto si vede sempre da fuori
		// (Blender e Unreal girano i triangoli in versi opposti; cosi' non importa)
		const int32 NT = M.T.Num();
		M.T.Reserve(NT * 2);
		for (int32 i = 0; i + 2 < NT; i += 3)
		{
			const int32 A = M.T[i], B = M.T[i + 1], C = M.T[i + 2];
			M.T.Add(A); M.T.Add(C); M.T.Add(B);
		}
		M.bOk = M.T.Num() > 0;
		return M;
	}
}

USceneComponent* FEyeAvatar::Joint(USceneComponent* Parent, const FVector& At)
{
	USceneComponent* C = NewObject<USceneComponent>(Owner);
	C->SetupAttachment(Parent);
	C->SetRelativeLocation(At);
	C->RegisterComponent();
	Owner->AddInstanceComponent(C);
	AllComps.Add(C);
	return C;
}

UStaticMeshComponent* FEyeAvatar::Part(USceneComponent* Parent, const TCHAR* Shape, const FVector& At, const FVector& SizeCm, uint32 Hex, float Rough, float Metal, const FRotator& Rot)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
	C->SetupAttachment(Parent);
	C->SetStaticMesh(EyeAssets::Shape(Shape));
	C->SetRelativeLocationAndRotation(At, Rot);
	C->SetRelativeScale3D(SizeCm / 100.f);   // le forme base sono larghe 100 cm
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(true);
	C->RegisterComponent();
	Owner->AddInstanceComponent(C);
	EyeAssets::ApplySurface(C, HexColor(Hex), Rough, Metal);
	C->SetCustomPrimitiveDataFloat(7,1.f+Rough);
	AllComps.Add(C);
	return C;
}

UEyeMesh* FEyeAvatar::FnordPart(USceneComponent* Parent, const TCHAR* Name, uint32 Hex, float Rough, float Metal, const FVector& At, const FRotator& Rot, const FVector& Scale)
{
	const FObjMesh& M = LoadObj(Name);
	UEyeMesh* C = NewObject<UEyeMesh>(Owner);
	C->SetupAttachment(Parent);
	C->SetRelativeLocationAndRotation(At, Rot);
	C->SetRelativeScale3D(Scale);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(true);
	if (M.bOk)
	{
		C->CreateMeshSection_LinearColor(0, M.V, M.T, M.N, TArray<FVector2D>(), TArray<FLinearColor>(), false);
	}
	C->RegisterComponent();
	Owner->AddInstanceComponent(C);
	EyeAssets::ApplySurface(C, HexColor(Hex), Rough, Metal);
	C->SetCustomPrimitiveDataFloat(7,1.f+Rough);
	AllComps.Add(C);
	return C;
}

void FEyeAvatar::Build(AActor* InOwner, USceneComponent* Parent, int32 InFaction, int32 InOutfit, int32 InVisor, uint32 InStyle)
{
	Style = FEyeStyle::Unpack(InStyle);
	Outfit = InOutfit;
	Kind = InVisor & 15;
	Visor = 0;   // (Claude di Simo) il casco da pilota copriva le teste nuove: non c'e' piu'
	Mark = (InVisor >> 4) & 15;   // (Claude di Simo) il segno della fazione (EyeMarks::Pack)
	Owner = InOwner;
	if (!Owner || !Parent || Root)
	{
		return;
	}
	Faction = FMath::Clamp(InFaction, 0, (int32)EyeFaction::Count - 1);
	switch (Faction)
	{
	case EyeFaction::Faithful:   // i Fedeli: tonaca chiara, oro
		Coat = 0xbdb39a; Lining = 0x8a6a20; Shirt = 0xe0d9c4; Trousers = 0x4a4236; Lapel = 0xb08a3a; Emblem = 0xd4a83a;
		break;
	case EyeFaction::Fnord:
		Coat = Chitin; Trousers = Chitin;
		break;
	default:                     // i Seguaci dell'Occhio: nero e rosso, l'occhio sul petto
		Coat = 0x16110f; Lining = 0x5a0a0a; Shirt = 0x2a0606; Trousers = 0x121212; Lapel = 0x3a0808; Emblem = 0xc01010;
		break;
	}
	// IL VESTITO (editor del personaggio): lo spolverino prende il colore del vestito scelto
	if (Outfit >= 0 && Faction != EyeFaction::Fnord)
	{
		const FColor OC = EyeOutfits::Get(Outfit).Sleeve.ToFColor(true);
		Coat = ((uint32)OC.R << 16) | ((uint32)OC.G << 8) | (uint32)OC.B;
		const FColor TC = (EyeOutfits::Get(Outfit).Glove * 1.4f).ToFColor(true);
		Trousers = ((uint32)TC.R << 16) | ((uint32)TC.G << 8) | (uint32)TC.B;
	}
	Root = Joint(Parent, FVector::ZeroVector);
	const bool bModels = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Modelli/SM_R_Busto.SM_R_Busto")) != nullptr;
	bMesh = false;
	bLook = bModels && LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Modelli/SM_PG_R_Testa1.SM_PG_R_Testa1")) != nullptr;
	if (!HasKind(Faction, Kind)) { Kind = 0; }
	bHero = !Kind && Faction == EyeFaction::Eye && EyeStory::Hero(Owner);   // (Claude di Manu) il protagonista della campagna
	if (Kind)
	{
		BuildKind();
	}
	else if (bHero) { BuildHero(); }
	else if (Faction == EyeFaction::Fnord && bModels)
	{
		BuildSpiderBody();
	}
	else if (Faction == EyeFaction::Fnord)
	{
		BuildFnord();
	}
	else if (bModels && Faction == EyeFaction::Faithful)
	{
		BuildRings();
	}
	else if (bModels)
	{
		BuildRedBody();
	}
	else
	{
		BuildHuman();
	}
	BuildGuns();
	if (Kind || bHero) {}   // le classi hanno il loro modello: niente pezzi sopra
	else if (bLook) { BuildLook(); }
	else if (Outfit >= 0 && Faction == EyeFaction::Eye) { BuildGear(); }
	// (Manu) il ragno Fnord senza vestiti, visore e segno: si rivedono dopo; resta solo il jetpack dell'assalto leggero
	if (!bLook && Visor > 0 && !Core && !bSpider) { BuildVisor(); }
	if (!bLook && Mark > 0 && !Core && !bSpider) { BuildMark(); }
	{
		// tutto a cubetti come il corpo: prima il corredo era fatto di palle e cilindri lisci sopra un soldato a cubi
		const TArray<USceneComponent*> Joints = AllComps;
		for (USceneComponent* J : Joints) { if (J && !Cast<UPrimitiveComponent>(J)) { Cubes(J); } }
	}
	Root->SetRelativeScale3D(Style.Scale());
	for (USceneComponent* C : AllComps) { Style.Paint(Cast<UStaticMeshComponent>(C)); }
	SkinBody.Paint(Style);
	ShownGun = -1;
	ShownLost = 0xFF;
}

// IL JETPACK DEI SEGUACI (Claude di Simo), quando mancano i modelli dell'editor del personaggio.
void FEyeAvatar::BuildGear()
{
	if (!Root || !Neck || !AimRoot) { return; }
	USceneComponent* Back = Root;
	{
		constexpr uint32 Pack = 0x3a3f45, Flame = 0xff7a1a;
		Part(Back, Cube, FVector(-20, 0, 130), FVector(10, 24, 30), Pack, 0.4f, 0.6f);
		for (const float Side : { -1.f, 1.f })
		{
			Part(Back, Cyl, FVector(-25, Side * 8.f, 114), FVector(8, 8, 20), GunMetal, 0.35f, 0.8f);
			Part(Back, Cyl, FVector(-25, Side * 8.f, 102), FVector(6.5f, 6.5f, 4), Flame, 0.2f, 0.f);   // gli ugelli accesi
			Part(Back, Cube, FVector(-27, Side * 14.f, 138), FVector(7, 2.5f, 14), Pack, 0.4f, 0.6f);
		}
		Part(Neck, Cube, FVector(9.5f, 0, 25), FVector(5, 18, 4), 0x202226, 0.3f, 0.5f);   // gli occhiali sulla fronte
	}
}

// (Claude di Simo) IL VISORE DA PILOTA: la testa e' una palla al collo (0,0,15) larga 22 cm, la faccia guarda verso +X.
// Il vetro e' acceso (neon): si vede anche dal buio della cabina.
void FEyeAvatar::BuildVisor()
{
	if (!Neck) { return; }
	const FLinearColor Glass = EyeVisors::Get(Visor).Glass;
	auto Lit = [&](UStaticMeshComponent* C, float Power) { if (C) { EyeAssets::ApplyNeon(C, Glass, Power); } };
	constexpr uint32 Strap = 0x15120f, Frame = 0x2a2c30, Shell = 0xd8dad8, Brass2 = 0x8a6a2a;
	switch (Visor)
	{
	case 1:   // VISORE AMBRA: fascia a specchio
		Part(Neck, Cube, FVector(0, 0, 17), FVector(22.6f, 22.6f, 3.2f), Strap, 0.6f);
		Part(Neck, Cube, FVector(10.2f, 0, 17), FVector(3.5f, 22.f, 6.5f), Frame, 0.25f, 0.7f);
		Lit(Part(Neck, Cube, FVector(11.8f, 0, 17), FVector(1.2f, 20.f, 4.6f), Frame), 2.5f);
		break;
	case 2:   // CASCO DA VOLO: chiuso, visiera azzurra, cuffie
		Part(Neck, Ball, FVector(-1, 0, 18), FVector(27, 26, 29), Shell, 0.35f, 0.2f);
		Part(Neck, Cube, FVector(-2, 0, 30), FVector(18, 3, 4), 0xb01818, 0.4f);   // la striscia rossa
		Lit(Part(Neck, Ball, FVector(8.5f, 0, 21.f), FVector(11, 22, 12), Frame), 1.6f);   // la visiera, sugli occhi
		for (const float Side : { -1.f, 1.f }) { Part(Neck, Cyl, FVector(0, Side * 12.5f, 14), FVector(10, 10, 4), Frame, 0.4f, 0.4f, FRotator(0, 0, 90)); }
		Part(Neck, Cyl, FVector(9, -9, 6), FVector(1.2f, 1.2f, 10), Frame, 0.4f, 0.6f, FRotator(0, 0, 60));   // il microfono
		break;
	case 3:   // OCCHIALONI: cuoio e lenti verdi
		Part(Neck, Cube, FVector(1.5f, 0, 18), FVector(21, 23.4f, 3), Strap, 0.8f);
		for (const float Side : { -1.f, 1.f })
		{
			Part(Neck, Cyl, FVector(10.5f, Side * 4.8f, 18), FVector(8, 8, 4), Brass2, 0.35f, 0.8f, FRotator(90, 0, 0));
			Lit(Part(Neck, Cyl, FVector(12.6f, Side * 4.8f, 18), FVector(6.4f, 6.4f, 0.8f), Frame, 0.1f, 0.f, FRotator(90, 0, 0)), 1.2f);
		}
		break;
	case 4:   // MONOCOLO TATTICO: un occhio, rosso, con l'antenna
		Part(Neck, Cube, FVector(1, 0, 19), FVector(22, 23.2f, 2.2f), Strap, 0.6f);
		Part(Neck, Cyl, FVector(12, 4.6f, 17), FVector(8, 8, 6), Frame, 0.3f, 0.7f, FRotator(90, 0, 0));
		Lit(Part(Neck, Cyl, FVector(15.2f, 4.6f, 17), FVector(6, 6, 0.8f), Frame, 0.1f, 0.f, FRotator(90, 0, 0)), 3.f);
		Part(Neck, Cyl, FVector(0, 11.8f, 28), FVector(1.2f, 1.2f, 20), Frame, 0.3f, 0.8f);
		Lit(Part(Neck, Ball, FVector(0, 11.8f, 38.5f), FVector(2.4f), Frame), 4.f);
		break;
	default:
		break;
	}
}

void FEyeAvatar::Destroy()
{
	for (int32 i = AllComps.Num() - 1; i >= 0; --i)
	{
		if (AllComps[i] && IsValid(AllComps[i])) { AllComps[i]->DestroyComponent(); }
	}
	AllComps.Reset();
	ShownHoles.Reset();
	Root = Neck = AimRoot = Core = nullptr;
	SkinBody.Reset(); OldArms.Reset(); HoldBlend = -1.f; FoldK = 1.f;
	Loose.Reset(); Living = FEyeAlive(); WasHealth = -1.f;
	Kind = ArmPick = 0; CoreZ = 118.f; DrumYaw = 0.f; Drum = nullptr;
	for (int32 k = 0; k < 3; ++k) { ArmSlot[k] = Mask[k] = nullptr; ArmOut[k] = 0.f; if (k < 2) { Blade[k] = nullptr; } }
	Holding = nullptr; bMesh = false; ShownTwo = -1; Dual = nullptr; DualOf = -1; bLeft = false;
	for (int32 k = 0; k < 3; ++k) { Rings[k] = nullptr; }
	for (USceneComponent*& W : GoldWing) { W = nullptr; }
	for (USceneComponent*& A : HaloArm) { A = nullptr; }
	Shells.Reset(); Soul.Reset(); SoulLight = nullptr; ShownBare = 0; bBareKnown = false;
	Elbow[0] = Elbow[1] = nullptr;
	for (int32 k = 0; k < 6; ++k) { SpiderLeg[k] = SpiderKnee[k] = nullptr; }
	Gait = FEyeSpiderGait();
	bSpider = false;
	Scythe[0] = Scythe[1] = ScytheLow[0] = ScytheLow[1] = nullptr;
	Motion=EyeMotion::State{};
	WingBeat=FootKick=ClimbAngle=0.f;
	bKicking=false;
	for (int32 s = 0; s < 2; ++s) { Shoulder[s] = Hip[s] = Knee[s] = Tail[s] = Wing[s] = nullptr; }
	for (int32 g = 0; g < 5; ++g) { Gun[g] = Muzzle[g] = nullptr; }
	ShownGun = -1;
	ShownLost = 0;
}

// Il corpo del sito 3D (come EyeFriend::BuildBody), con le giunture per mirare,
// accovacciarsi, sedersi e cadere. I colori sono quelli della fazione.
void FEyeAvatar::BuildHuman()
{
	// busto: camicia, spolverino, baveri, bottoni
	Part(Root, Cube, FVector(0, 0, 124), FVector(19, 27, 50), Shirt);
	Part(Root, Cube, FVector(-11, 0, 126), FVector(4, 39, 52), Coat);
	for (const float Side : { -1.f, 1.f })
	{
		Part(Root, Cube, FVector(-1, Side * 16.5f, 126), FVector(21, 6, 52), Coat);
		Part(Root, Cube, FVector(10, Side * 11.f, 126), FVector(2, 7, 50), Coat);
		Part(Root, Cube, FVector(11, Side * 9.f, 134), FVector(1.5f, 4, 29), Lapel, 0.9f, 0.f, FRotator(0, 0, Side * 6.f));
	}
	for (int32 i = 0; i < 3; ++i)
	{
		Part(Root, Ball, FVector(10, 0, 109 + i * 10), FVector(2), Brass, 0.3f, 0.9f);
	}
	// il segno della fazione sul petto: l'occhio rosso (Seguaci) o il sole d'oro (Fedeli)
	if (Faction == EyeFaction::Faithful)
	{
		Part(Root, Cyl, FVector(11.5f, -6.f, 136), FVector(9, 9, 1.2f), Emblem, 0.25f, 0.9f, FRotator(90, 0, 0));
		Part(Root, Cube, FVector(12.2f, -6.f, 136), FVector(1, 2, 12), Emblem, 0.25f, 0.9f);
		Part(Root, Cube, FVector(12.2f, -6.f, 136), FVector(1, 12, 2), Emblem, 0.25f, 0.9f);
	}
	else
	{
		Part(Root, Ball, FVector(11.5f, -6.f, 136), FVector(2.f, 10.f, 6.f), Emblem, 0.2f, 0.2f);
		Part(Root, Ball, FVector(12.5f, -6.f, 136), FVector(1.5f, 3.5f, 3.5f), Sole, 0.2f);
	}
	// cintura con le cartucce
	Part(Root, Cube, FVector(0, 0, 100), FVector(22, 37, 5), Belt, 0.55f);
	Part(Root, Cube, FVector(11.5f, 0, 100), FVector(2, 6, 5), Steel, 0.3f, 0.9f);
	for (int32 i = 0; i < 7; ++i)
	{
		const float Y = 5.f + i * 2.4f;
		Part(Root, Cyl, FVector(12, Y, 101), FVector(1.9f, 1.9f, 5), Cartridge, 0.45f);
		Part(Root, Cyl, FVector(12, Y, 98), FVector(2.1f, 2.1f, 1.3f), Brass, 0.3f, 0.9f);
	}
	Part(Root, Cube, FVector(0, 0, 96), FVector(19, 30, 14), Trousers);   // bacino

	// collo e testa (guarda su e giu' con la mira); i Fedeli hanno il cappuccio
	Neck = Joint(Root, FVector(0, 0, 155));
	Part(Neck, Cyl, FVector(0, 0, 2), FVector(9, 9, 8), Skin);
	Part(Neck, Ball, FVector(0, 0, 15), FVector(22, 21, 24), Skin, 0.7f);
	if (Faction == EyeFaction::Faithful)
	{
		Part(Neck, Ball, FVector(-3, 0, 18), FVector(27, 26, 29), Coat);
	}
	else
	{
		Part(Neck, Ball, FVector(-2, 0, 20), FVector(23, 22, 18), Hair);
	}
	for (const float Side : { -1.f, 1.f })
	{
		Part(Neck, Ball, FVector(10, Side * 4.f, 16), FVector(2), Sole, 0.4f);
	}

	// spalle: seguono lo sguardo, con le braccia e l'arma
	AimRoot = Joint(Root, FVector(0, 0, 148));
	Part(AimRoot, Cube, FVector(-1, 0, 2), FVector(22, 43, 9), Coat);
	for (int32 s = 0; s < 2; ++s)
	{
		const float Side = s == 0 ? -1.f : 1.f;
		Shoulder[s] = Joint(AimRoot, FVector(0, Side * 24.f, 0));
		Part(Shoulder[s], Cyl, FVector(0, 0, -15), FVector(10, 10, 32), Coat);
		Part(Shoulder[s], Ball, FVector(0, 0, -30), FVector(9), Coat);
		Part(Shoulder[s], Cyl, FVector(0, 0, -43), FVector(8.5f, 8.5f, 27), Coat);
		Part(Shoulder[s], Ball, FVector(0, 0, -59), FVector(8, 6, 10), Leather, 0.5f);

		Tail[s] = Joint(Root, FVector(0, Side * 10.f, 100));
		Part(Tail[s], Cube, FVector(-13, Side * 1.f, -31), FVector(3, 20, 62), Coat);
		Part(Tail[s], Cube, FVector(-4, Side * 11.f, -31), FVector(17, 3, 62), Coat);
		Part(Tail[s], Cube, FVector(-11, 0, -31), FVector(1, 18, 61), Lining, 0.8f);

		Hip[s] = Joint(Root, FVector(0, Side * 9.5f, 95));
		Part(Hip[s], Cyl, FVector(0, 0, -22), FVector(16.5f, 16.5f, 44), Trousers);
		Knee[s] = Joint(Hip[s], FVector(0, 0, -44));
		Part(Knee[s], Ball, FVector(0, 0, 0), FVector(14.5f), Trousers);
		Part(Knee[s], Cyl, FVector(0, 0, -15), FVector(13.5f, 13.5f, 30), Trousers);
		Part(Knee[s], Cyl, FVector(0, 0, -36), FVector(14.5f, 14.5f, 17), Leather, 0.48f);
		Part(Knee[s], Cube, FVector(5.5f, 0, -44.5f), FVector(27, 13, 9), Leather, 0.48f);
		Part(Knee[s], Cube, FVector(5.8f, 0, -49), FVector(29, 14, 2.8f), Sole, 0.85f);
		Part(Knee[s], Ball, FVector(16.5f, 0, -45), FVector(11, 13, 9), Leather, 0.48f);
	}
}

// Il Fnord: insetto alieno a pezzi (Content/Fnord/*.obj, fatti con Tools/fnord_blender.py).
// Stesse giunture del corpo umano: mira, cammina, si accovaccia, perde braccia e gambe.
void FEyeAvatar::BuildFnord()
{
	FnordPart(Root, TEXT("Thorax"), Chitin, 0.35f, 0.25f);
	FnordPart(Root, TEXT("Abdomen"), ChitinLight, 0.45f, 0.15f, FVector(0, 0, 100));

	Neck = Joint(Root, FVector(0, 0, 155));
	FnordPart(Neck, TEXT("Head"), Chitin, 0.3f, 0.3f);
	FnordPart(Neck, TEXT("Eyes"), FnordEye, 0.08f, 0.4f);

	AimRoot = Joint(Root, FVector(0, 0, 148));
	for (int32 s = 0; s < 2; ++s)
	{
		const float Side = s == 0 ? -1.f : 1.f;
		Shoulder[s] = Joint(AimRoot, FVector(0, Side * 22.f, 0));
		FnordPart(Shoulder[s], TEXT("Arm"), Chitin, 0.35f, 0.25f);

		// le ali: dalle scapole, all'indietro (vibrano quando corre o salta)
		Wing[s] = Joint(AimRoot, FVector(-12.f, Side * 7.f, -2.f));
		FnordPart(Wing[s], TEXT("Wing"), FnordWing, 0.25f, 0.5f, FVector::ZeroVector, FRotator(0.f, -Side * 18.f, 0.f), FVector(1.f, Side, 1.f));

		Hip[s] = Joint(Root, FVector(0, Side * 11.f, 97));
		FnordPart(Hip[s], TEXT("Thigh"), Chitin, 0.35f, 0.25f);
		Knee[s] = Joint(Hip[s], FVector(0, 0, -44));
		FnordPart(Knee[s], TEXT("Shin"), ChitinLight, 0.4f, 0.2f);
	}
}

// Le armi a blocchi, in mano davanti al petto: 0 rivoltella, 1 pompa, 2 mitra, 3 piccone, 4 precisione.
void FEyeAvatar::Cubes(USceneComponent* J)
{
	UEyeBlockMesh* M = EyeBlocks::Blockify(J, 2.5f, false);
	if (!M) { return; }
	AllComps.RemoveAll([](const USceneComponent* C) { return !IsValid(C); });   // le forme lisce non ci sono piu'
	AllComps.Add(M);
}

void FEyeAvatar::BuildGuns()
{
	// coi modelli: l'arma vera nelle mani del soldato (dove la tengono le braccia), o che fluttua davanti al Fedele
	// (Manu) il Fedele tiene il fucile nella mano di luce destra (MANO di Tools/fedeli_blender.py), non dentro gli anelli
	const FVector Hand = !bMesh ? FVector(34.f, 10.f, -22.f) : (bSpider ? FVector(36.f, 5.f, -16.f) : (Core ? FVector(40.f, 84.f, -48.f) : (Kind || bHero ? FVector(22.f, 9.f, -21.f) : FVector(14.f, 9.f, -28.f))));
	if (bSpider || Core)
	{
		// (Claude di Simo) niente armi: la vedova sputa dalla gola, il serafino lancia la luce dalla mano destra alta
		for (int32 g = 0; g < 5; ++g) { Gun[g] = Joint(AimRoot, bSpider ? FVector(32.f, 0.f, 0.f) : FVector(40.f, 72.f, 32.f)); Muzzle[g] = Joint(Gun[g], FVector::ZeroVector); }
		return;
	}
	static const TCHAR* Models[5] = { TEXT("Pistola"), TEXT("Fucile"), TEXT("Mitra"), nullptr, TEXT("Cecchino") };
	for (int32 g = 0; g < 5; ++g)
	{
		Gun[g] = Joint(AimRoot, Hand);
		if (bMesh && Models[g])
		{
			if (UStaticMeshComponent* M = Model(Gun[g], *(FString(bSpider ? TEXT("AV_") : (Core ? TEXT("AO_") : TEXT("AN_"))) + Models[g])))
			{
				Muzzle[g] = Joint(Gun[g], FVector(M->GetStaticMesh()->GetBoundingBox().Max.X, 0.f, 2.f));
				Gun[g]->SetVisibility(false, true);
				continue;
			}
		}
		float Len = 40.f;
		switch (g)
		{
		case 0:   // rivoltella
			Part(Gun[g], Cube, FVector(4, 0, 0), FVector(14, 4, 6), GunMetal, 0.35f, 0.8f);
			Part(Gun[g], Cyl, FVector(2, 0, -1), FVector(6, 6, 6), GunMetal, 0.35f, 0.8f, FRotator(90, 0, 0));
			Part(Gun[g], Cube, FVector(-6, 0, -7), FVector(5, 4, 11), Wood, 0.7f, 0.f, FRotator(-15, 0, 0));
			Len = 12.f;
			break;
		case 1:   // pompa
			Part(Gun[g], Cyl, FVector(18, 0, 2), FVector(5, 5, 60), GunMetal, 0.35f, 0.8f, FRotator(-90, 0, 0));
			Part(Gun[g], Cube, FVector(20, 0, -3), FVector(18, 6, 6), Wood, 0.7f);
			Part(Gun[g], Cube, FVector(-14, 0, -4), FVector(26, 6, 10), Wood, 0.7f);
			Len = 48.f;
			break;
		case 2:   // mitra
			Part(Gun[g], Cube, FVector(6, 0, 0), FVector(34, 6, 9), GunMetal, 0.4f, 0.7f);
			Part(Gun[g], Cube, FVector(8, 0, -10), FVector(5, 4, 16), GunMetal, 0.4f, 0.7f);
			Part(Gun[g], Cyl, FVector(28, 0, 2), FVector(3, 3, 14), GunMetal, 0.35f, 0.8f, FRotator(-90, 0, 0));
			Len = 35.f;
			break;
		case 3:   // piccone
			Part(Gun[g], Cyl, FVector(10, 0, 8), FVector(4, 4, 70), Wood, 0.8f, 0.f, FRotator(-70, 0, 0));
			Part(Gun[g], Cube, FVector(22, 0, 38), FVector(6, 4, 46), Steel, 0.4f, 0.8f, FRotator(-70, 0, 0));
			Len = 30.f;
			break;
		default:  // precisione, col cannocchiale
			Part(Gun[g], Cyl, FVector(22, 0, 2), FVector(4, 4, 72), GunMetal, 0.35f, 0.8f, FRotator(-90, 0, 0));
			Part(Gun[g], Cube, FVector(-10, 0, -3), FVector(34, 6, 10), Wood, 0.7f);
			Part(Gun[g], Cyl, FVector(4, 0, 9), FVector(5, 5, 24), GunMetal, 0.3f, 0.9f, FRotator(-90, 0, 0));
			Len = 58.f;
			break;
		}
		Muzzle[g] = Joint(Gun[g], FVector(Len, 0.f, 2.f));
		Cubes(Gun[g]);   // finche' si vede: le forme spente non si contano
		Gun[g]->SetVisibility(false, true);
	}
}

void FEyeAvatar::Shot(int32 InGun)
{
	if ((Kind || bHero) && Faction == EyeFaction::Eye && ShownGun == 3) { Swing(); }   // (Claude di Manu) il maglio dei robot
	if (Dual) { bLeft = !bLeft; } else { bLeft = false; }
	(bLeft ? KickL : Kick) = 1.f;
	static const float Shove[5] = { 0.45f, 1.1f, 0.28f, 0.f, 1.35f };   // (Claude di Manu) il rinculo passa nel corpo
	Heavy.Recoil(Shove[FMath::Clamp(ShownGun, 0, 4)], bLeft ? -0.6f : 0.6f);
}

void FEyeAvatar::UpdateDual(bool bWant, float Dt)
{
	KickL *= FMath::Exp(-12.f * Dt);
	bWant = bWant && ShownGun >= 0 && ShownGun < 5 && ShownGun != 3 && Gun[ShownGun] && !(ShownLost & EyeLimb::ArmL);
	if (Dual && (!bWant || DualOf != ShownGun))
	{
		TArray<USceneComponent*> Kids;
		Dual->GetChildrenComponents(true, Kids);
		for (USceneComponent* K : Kids) { AllComps.Remove(K); K->DestroyComponent(); }
		AllComps.Remove(Dual);
		Dual->DestroyComponent();
		Dual = nullptr;
	}
	if (!bWant) { return; }
	USceneComponent* G = Gun[ShownGun];
	if (!Dual)
	{
		DualOf = ShownGun;
		Dual = Joint(AimRoot, FVector::ZeroVector);
		TArray<USceneComponent*> Kids;
		G->GetChildrenComponents(true, Kids);
		for (USceneComponent* K : Kids)
		{
			UStaticMeshComponent* M = Cast<UStaticMeshComponent>(K);
			if (!M || !M->GetStaticMesh() || !M->IsVisible()) { continue; }
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
			C->SetStaticMesh(M->GetStaticMesh());
			C->SetupAttachment(Dual);
			C->SetRelativeTransform(M->GetComponentTransform().GetRelativeTransform(G->GetComponentTransform()));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			for (int32 i = 0; i < M->GetNumMaterials(); ++i) { C->SetMaterial(i, M->GetMaterial(i)); }
			const TArray<float>& D = M->GetCustomPrimitiveData().Data;
			for (int32 i = 0; i < D.Num(); ++i) { C->SetCustomPrimitiveDataFloat(i, D[i]); }
			C->RegisterComponent();
			AllComps.Add(C);
		}
	}
	FVector At = G->GetRelativeLocation();
	const FRotator R = G->GetRelativeRotation();
	At.Y = At.Y > 25.f ? -At.Y : -FMath::Max(At.Y, 22.f);
	At.X -= KickL * 8.f;
	Dual->SetRelativeLocationAndRotation(At, FRotator(R.Pitch + KickL * 6.f, -R.Yaw, -R.Roll));
}

void FEyeAvatar::Swing()
{
	SwingStyle = SwingAgo < 1.05f ? (SwingStyle + 1) % 4 : 0;
	SwingAgo = 0.f;
	SwingT = 0.42f;
}

void FEyeAvatar::Melee(int32 Limb)
{ UE_LOG(LogTemp, Verbose, TEXT("EyeAvatar: mischia %d"), Limb);
	if (Limb == 3) { FootKick = 0.55f; return; }
	MeleeLimb = Limb; MeleeT = 0.4f;
}

FVector FEyeAvatar::GetMuzzle() const
{
	if (ShownGun >= 0 && ShownGun < 5 && Muzzle[ShownGun])
	{
		if (bLeft && Dual) { return Dual->GetComponentTransform().TransformPosition(Muzzle[ShownGun]->GetRelativeLocation()); }
		return Muzzle[ShownGun]->GetComponentLocation();
	}
	return AimRoot ? AimRoot->GetComponentLocation() + AimRoot->GetForwardVector() * 40.f : (Owner ? Owner->GetActorLocation() : FVector::ZeroVector);
}

FVector FEyeAvatar::GetHead() const
{
	return Neck ? Neck->GetComponentLocation() + FVector(0, 0, 25.f) : (Owner ? Owner->GetActorLocation() + FVector(0, 0, 180.f) : FVector::ZeroVector);
}

void FEyeAvatar::LoseFX(USceneComponent* Limb, bool bArm)
{
	if (!Limb || !Owner)
	{
		return;
	}
	const FVector At = Limb->GetComponentLocation() + (bArm ? FVector(0, 0, -25.f) : FVector(0, 0, -40.f));
	const bool bBug = Faction == EyeFaction::Fnord;
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(Owner))
	{
		// il Fnord sanguina verde
		FX->Blood(At, FVector::UpVector, 24, 500.f);
		if (bBug) { FX->Debris(At, FLinearColor(0.2f, 0.6f, 0.1f), 10, FVector(0, 0, 250.f), 350.f, 5.f); }
		const FVector Size = Limb == Neck ? FVector(22.f, 22.f, 26.f) : (bArm ? FVector(10.f, 10.f, 55.f) : FVector(15.f, 15.f, 85.f));
		FX->Gib(At, FVector(FMath::FRandRange(-200.f, 200.f), FMath::FRandRange(-200.f, 200.f), 300.f), Size, HexColor(bArm ? Coat : Trousers), FMath::VRand().ToOrientationQuat());
	}
	if (UEyeSfx* S = UEyeSfx::Get(Owner)) { S->Play(TEXT("gib"), At, 1.f, bBug ? 1.3f : 1.f, 4000.f); }
}

bool FEyeAvatar::OwnerSees(const USceneComponent* C) const
{
	// (Claude di Simo) la schiena non te la vedi: l'obice sulla spalla dell'Artigliere copriva mezzo schermo
	for (const FShell& Sh : Shells) { if (Sh.C == C && Sh.Bits == EyeLimb::Back) { return false; } }
	for (; C && C != Root; C = C->GetAttachParent())
	{
		if (C == Neck || C == AimRoot || Face.Contains(C)) { return false; }
		for (const USceneComponent* A : HaloArm) { if (A && C == A) { return false; } }
	}
	return bMesh && C != nullptr;
}

void FEyeAvatar::Tick(float Dt, const FEyeAvatarIn& In)
{
	if (!Root)
	{
		return;
	}
	// (Claude di Simo) il gesto dell'abilita' di classe: le braccia, il busto, le gambe
	FEyeCastPose Cp = EyeCast::At(In.Cast, In.CastT);
	if (In.Seat || In.bPilot || In.bDriving || In.bSeated || (In.Flags & EyePoseFlags::Dead)) { Cp = FEyeCastPose(); }
	auto CastArm = [&Cp](int32 s)
	{
		// prima alzato in avanti, poi aperto di lato
		const float Side = s ? 1.f : -1.f;
		return FQuat::FindBetweenNormals(EyeCast::ArmDir(Cp.Up[s], 0.f, Side), EyeCast::ArmDir(Cp.Up[s], Cp.Out[s], Side)) * FRotator(Cp.Up[s], 0.f, 0.f).Quaternion();
	};
	Time += Dt;
	if (Owner && Root && FMath::FloorToInt(Time*2.f)!=FMath::FloorToInt((Time-Dt)*2.f))
	{
		const float Wet=EyeClimate::Wetness(Owner,EyeTerra::PlanetAtWorld(Root->GetComponentLocation().X));
		for (USceneComponent* PartComp : AllComps)
		{
			UPrimitiveComponent* Surface=Cast<UPrimitiveComponent>(PartComp);
			if (!Surface) { continue; }
			const auto& Data=Surface->GetCustomPrimitiveData().Data;
			if (Data.Num()!=8 || Data[7]<1.f) { continue; }
			if (auto* Mat=Cast<UMaterialInstanceDynamic>(Surface->GetMaterial(0)))
			{
				const float Dry=Data[7]-1.f;
				Mat->SetScalarParameterValue(TEXT("Roughness"),FMath::Lerp(Dry,FMath::Min(0.17f,Dry),Wet));
			}
		}
	}

	// dentro il carro armato non si vede
	if (In.bHidden != bShownHidden)
	{
		bShownHidden = In.bHidden;
		Root->SetVisibility(!bShownHidden, true);
		ShownGun = -1;   // rimette a posto braccia e arma qui sotto
		ShownTwo = -1;
		ShownLost = 0xFF;
	}
	if (bShownHidden)
	{
		return;
	}
	// (Claude di Manu) IL CORPO UNICO: mentre colpisce le braccia sono quelle vere del giocatore, le nostre si spengono
	if (In.bRig != bRigOn)
	{
		bRigOn = In.bRig;
		if (AimRoot) { AimRoot->SetVisibility(!bRigOn, true); }
		ShownGun = -2; ShownTwo = -1; ShownLost = 0xFF;   // rimette a posto braccia e arma qui sotto
	}

	// braccia, gambe e testa perse: spariscono, sangue e un pezzo che vola via
	if (In.Lost != ShownLost)
	{
		const uint8 Before = ShownLost == 0xFF ? In.Lost : ShownLost;
		const uint8 Bits[5] = { EyeLimb::ArmL, EyeLimb::ArmR, EyeLimb::LegL, EyeLimb::LegR, EyeLimb::Head };
		USceneComponent* Limbs[5] = { Shoulder[0], Shoulder[1], Hip[0], Hip[1], Neck };
		for (int32 i = 0; i < 5; ++i)
		{
			const bool bLost = (In.Lost & Bits[i]) != 0;
			if (Limbs[i]) { Limbs[i]->SetVisibility(!bLost && !(bRigOn && i < 2), true); }
			if (bLost && !(Before & Bits[i]) && ShownLost != 0xFF) { LoseFX(Limbs[i], i < 2 || i == 4); }
		}
		ShownLost = In.Lost;
		ShownGun = -1;
		ShownTwo = -1;
	}

	ShowBare(In.Bare, In.Lost);
	// l'arma in mano (niente arma senza braccio destro, o alla guida)
	const int32 WantGun = bRigOn || In.bNoGun || (In.Lost & EyeLimb::ArmR) || In.bDriving || (In.Flags & EyePoseFlags::Dead) ? -1 : FMath::Clamp(In.Gun == 5 ? 2 : (In.Gun == 6 ? 4 : (In.Gun == 7 ? 1 : In.Gun)), 0, 4);   // le armi nuove: il modello piu' simile
	if (WantGun != ShownGun)
	{
		for (int32 g = 0; g < 5; ++g)
		{
			if (Gun[g]) { Gun[g]->SetVisibility(g == WantGun, true); }
		}
		ShownGun = WantGun;
		ShownTwo = -1;
	}

	// il soldato rosso: con l'arma in mano le due braccia che la tengono, senza (o senza un braccio) quelle che pendono
	if (Holding)
	{
		const int8 Two = (ShownGun >= 0 && ShownGun != 3 && !In.bDriving && !In.bPilot && !(In.Lost & (EyeLimb::ArmL | EyeLimb::ArmR))) ? 1 : 0;
		if (Two != ShownTwo)
		{
			ShownTwo = Two;
			Holding->SetVisibility(Two == 1 && !bRigOn, false);
			const uint8 ArmBit[2] = { EyeLimb::ArmL, EyeLimb::ArmR };
			for (int32 s = 0; s < 2; ++s) { if (Shoulder[s]) { Shoulder[s]->SetVisibility(Two == 0 && !bRigOn && !(In.Lost & ArmBit[s]), true); } }
		}
	}
	UpdateDual(In.bDual, Dt);
	const bool bDead = (In.Flags & EyePoseFlags::Dead) != 0;
	const bool bCrouch = (In.Flags & EyePoseFlags::Crouch) != 0;
	const bool bReload = (In.Flags & EyePoseFlags::Reload) != 0;
	const bool bSprint = (In.Flags & EyePoseFlags::Sprint) != 0;
	const bool bSlide = In.bSliding || In.bSlide;
	DeadAlpha = FMath::FInterpTo(DeadAlpha, bDead ? 1.f : 0.f, Dt, bDead ? 5.f : 10.f);
	CrouchAlpha = FMath::FInterpTo(CrouchAlpha, bCrouch ? 1.f : 0.f, Dt, 10.f);
	ReloadAlpha = FMath::FInterpTo(ReloadAlpha, bReload ? 1.f : 0.f, Dt, 9.f);
	SitAlpha = In.bPilot ? 1.f : FMath::FInterpTo(SitAlpha, (In.bDriving || In.bSeated) ? 1.f : 0.f, Dt, 8.f);
	// (Claude di Manu) su un veicolo: seduto (o in piedi nel portello), rimpicciolito quanto serve, ali e zampe raccolte
	if (In.Seat) { SitAlpha = In.Seat == 3 ? 0.f : 1.f; }
	if (const FVector RootK(In.Seat ? In.SeatScale : 1.f); !Root->GetRelativeScale3D().Equals(RootK, 0.001f)) { Root->SetRelativeScale3D(RootK); }
	if (const float WantK = In.Seat == 2 ? 0.3f : (In.Seat || In.bPilot ? 0.55f : 1.f); WantK != FoldK)
	{
		const float Mul = WantK / FoldK;
		FoldK = WantK;
		for (int32 k = 0; k < 2; ++k) { if (Wing[k]) { Wing[k]->SetRelativeScale3D(Wing[k]->GetRelativeScale3D() * Mul); } }
		for (USceneComponent* W : GoldWing) { if (W) { W->SetRelativeScale3D(W->GetRelativeScale3D() * Mul); } }
	}
	if (In.Seat) { WalkAmount = SmoothSpeed = Lean = CrouchAlpha = 0.f; Motion = EyeMotion::State{}; SwingT = 0.f; }
	if (In.bPilot)
	{
		// (Astra) al timone: subito seduto, niente resti della corsa
		WalkAmount = CrouchAlpha = SmoothSpeed = SmoothPitch = Lean = ReloadAlpha = 0.f;
		FootKick = SwingT = 0.f;
		Motion = EyeMotion::State{};
	}
	RingPhase += Dt * (1.f + SmoothSpeed / 500.f);
	Kick *= FMath::Exp(-12.f * Dt);
	SwingT = FMath::Max(0.f, SwingT - Dt); SwingAgo += Dt;
	MeleeT = FMath::Max(0.f, MeleeT - Dt);

	// (Astra) aria, muro (il ragno che si arrampica) e atterraggio
	const bool bSit = In.bDriving || In.bSeated;
	const bool bClimb = In.bWall && bSpider && !bSit && !bDead;
	Motion.Update(Dt, In.Vertical, In.bAir && !bSit && !bDead, bClimb, bSprint && !bSit && !bDead);
	if (bClimb) { ClimbAngle = In.WallYaw; }
	const float Active = (1.f - SitAlpha) * (1.f - DeadAlpha);
	const float Air = Motion.Air * Active, Land = Motion.Landing * Active, Wall = Motion.Wall * Active;
	const EyeMotion::Attack Arc(SwingT, SwingStyle);
	// (Claude di Manu) i pugni: MW si carica, MH il colpo; il destro gira le spalle a sinistra, il gancio sinistro al contrario
	const float Mt = 0.4f - MeleeT, MSide = MeleeLimb == 1 ? 1.f : -1.f;
	const float MW = MeleeT > 0.f ? EyeMotion::Pulse(Mt, 0.f, 0.07f, 0.13f) * Active : 0.f, MH = MeleeT > 0.f ? EyeMotion::Pulse(Mt, 0.07f, 0.13f, 0.4f) * Active : 0.f;
	const float MUp = MeleeLimb == 2 ? 1.f : (MeleeLimb == 4 && bSpider ? 0.5f : 0.f);
	const float Twist = Arc.Twist() * Active + (MeleeLimb == 4 ? 0.f : MSide * (MH * 34.f - MW * 24.f));
	// il calcio: da questo computer arriva la fase esatta, dalla rete solo "sta calciando"
	if (In.bKick && !bKicking) { FootKick = 0.55f; }
	bKicking = In.bKick;
	FootKick = FMath::Max(0.f, FootKick - Dt);
	const float KickPose = EyeMotion::Gesture(EyeMotion::Unit(In.KickPhase < 1.f ? In.KickPhase : 1.f - FootKick / 0.55f), 0.28f) * Active;

	// tutto piu' morbido: velocita' e sguardo filtrati (le pose arrivano a scatti dalla rete)
	const float MoveBlend = EyeMotion::Blend(11.f,Dt);
	const float SpeedForPose = bSit ? 0.f : (bClimb ? FMath::Max(In.Speed, FMath::Abs(In.Vertical)) : In.Speed);
	SmoothSpeed = FMath::Lerp(SmoothSpeed,FMath::Min(950.f,SpeedForPose),MoveBlend);
	const float Divisor = FMath::Max(1.f,In.Speed);
	const bool bNoDir = bClimb || In.LocalVelocity.IsNearlyZero();
	TravelFront = FMath::Lerp(TravelFront,bNoDir?1.f:FMath::Clamp(float(In.LocalVelocity.X)/Divisor,-1.f,1.f),MoveBlend);
	TravelSide = FMath::Lerp(TravelSide,bNoDir?0.f:FMath::Clamp(float(In.LocalVelocity.Y)/Divisor,-1.f,1.f),MoveBlend);
	SlideBlend = FMath::Lerp(SlideBlend,bSlide?1.f:0.f,MoveBlend);
	SmoothPitch = FMath::FInterpTo(SmoothPitch, In.bPilot ? 0.f : In.Pitch, Dt, 12.f);
	Breath += Dt * (1.4f + FMath::Min(SmoothSpeed, 900.f) / 600.f);
	const bool bOwn = In.OwnEye > 0.f;   // coi tuoi occhi: il busto non si piega in avanti, finirebbe davanti alla faccia
	Lean = FMath::FInterpTo(Lean, bOwn ? 0.f : (bSprint ? 12.f : FMath::Clamp(SmoothSpeed / 600.f, 0.f, 1.f) * 5.f) * (1.f - DeadAlpha), Dt, 5.f);

	// camminare (senza gambe: si striscia, con una sola: saltelli)
	// (Claude di Simo) lo strato vivo: respiro, istinto di fazione, la molla dei colpi (Terra/EyeAlive.h)
	const bool bLive = Loose.Any() && !bOwn && !In.Seat && !bSit && !In.bPilot && !bDead && Wall < 0.05f;
	if (Loose.Any())
	{
		if (In.Health >= 0.f)
		{
			if (WasHealth >= 0.f && In.Health < WasHealth - 0.004f) { Struck(FMath::Clamp((WasHealth - In.Health) * 4.f, 0.15f, 0.9f)); }
			else if (WasHealth >= 0.f && WasHealth < 0.5f && In.Health > 0.95f) { Loose.Mend(); }
			WasHealth = In.Health;
		}
		Living.Tick(Dt, Faction, uint32(PTRINT(this) >> 4), FMath::Min(1.f, SmoothSpeed / 300.f), bDead || In.Health < 0.f ? 0.f : 1.f - In.Health, (In.Flags & EyePoseFlags::Aim) != 0 || Kick > 0.05f, WalkPhase);
		if (!bLive) { const bool bEye = Living.bShut || bDead; const float Fo = Living.Focus; const float Sw = bDead ? 0.f : Living.Swell; Living.Body = Living.Head = FRotator::ZeroRotator; Living.Shift = FVector::ZeroVector; Living.Arm[0] = Living.Arm[1] = 0.f; for (float& X : Living.Leg) { X = 0.f; } Living.bShut = bEye; Living.Focus = Fo; Living.Swell = Sw; }
		// (Claude di Manu) il peso: parte, frena e curva col corpo (Terra/EyeBodyWeight.h)
		const float FaceYaw = Root->GetAttachParent() ? float(Root->GetAttachParent()->GetComponentRotation().Yaw) : 0.f;
		Heavy.Tick(Dt, Faction, bNoDir || bSit ? FVector::ZeroVector : In.LocalVelocity, FaceYaw);
		if (bLive) { const float Ba = Core ? 1.f : 1.7f; Living.Body += Heavy.Body * Ba; Living.Shift.Z -= Heavy.Dip * Ba; Living.Head -= Heavy.Body * 0.7f; }
		Loose.Tick(Dt, Living, In.LocalVelocity, FQuat::Identity, !bOwn && !(In.Lost & EyeLimb::Head), Time);
	}
	const float Walk = FMath::Lerp(FMath::Clamp(SmoothSpeed / 320.f, 0.f, 1.4f),0.25f,Air);
	WalkAmount = FMath::FInterpTo(WalkAmount, Walk * Active, Dt, 6.f);
	const float RunBlend = FMath::Clamp((SmoothSpeed - 230.f)/420.f,0.f,1.f);
	const float Travel = FMath::Lerp(30.f,49.f,RunBlend)*EyeMotion::Unit(SmoothSpeed/250.f);
	const float Reach = Travel*Active*(1.f-Air)*(1.f-SlideBlend)*(1.f-0.64f*CrouchAlpha);
	WalkPhase += PI*Dt*FMath::Min(SmoothSpeed/(2.f*FMath::Max(Travel*(1.f-0.64f*CrouchAlpha),1.f)),8.f)*(1.f-Air)*Active;
	WingBeat = FMath::Fmod(WingBeat + Dt*(2.25f+WalkAmount*4.f+Air*3.f), 4.f*PI);

	// (Claude di Manu) il ragno Fnord: sei zampe, tre per lato a passo alterno, si alzano mentre vanno avanti
	float LegRaise[6] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
	if (bSpider)
	{
		// coi tuoi occhi le zampe davanti stanno piu' di lato: non coprono gli angoli dello schermo
		const float A[3] = { In.OwnEye > 0.f ? 84.f : 50.f, In.OwnEye > 0.f ? 112.f : 92.f, In.OwnEye > 0.f ? 144.f : 138.f };
		const float Amp = SpiderKnee[0] ? 0.f : WalkAmount;   // coi ginocchi il passo lo fanno i piedi piantati (TickSpiderLegs)
		for (int32 i = 0; i < 6; ++i)
		{
			if (!SpiderLeg[i]) { continue; }
			if (i % 3 != 0) { const bool bLeg = !(In.Lost & (i < 3 ? EyeLimb::LegL : EyeLimb::LegR)); if (SpiderLeg[i]->IsVisible() != bLeg) { SpiderLeg[i]->SetVisibility(bLeg, true); } }
			const int32 sd = i < 3 ? -1 : 1, k = i % 3;
			const float P = WalkPhase * 1.6f + ((k + (sd > 0 ? 1 : 0)) % 2) * PI + 0.14f * k;
			const float Sw = FMath::Sin(P) * (16.f + Wall * 9.f) * Amp;
			const float Up = FMath::Square(FMath::Max(0.f, FMath::Cos(P))) * (18.f + Wall * 10.f) * Amp + CrouchAlpha * 14.f + Air * (18.f + k * 4.f) + Land * 14.f + FMath::Sin(Breath + i) * 1.5f
				+ (k == 0 ? KickPose * 46.f + (((sd > 0) == (MeleeLimb != 1) || MeleeLimb == 4 || MUp > 0.f) ? MW * 52.f + MH * (14.f + 40.f * MUp) : 0.f) : 0.f);   // colpisce con la zampa davanti
			if (In.Seat)
			{
				// seduto: le due davanti sul volante, quelle in mezzo puntate a terra, quelle dietro raccolte sotto la schiena
				static const float Ys[3] = { 20.f, 52.f, 158.f }, Ps[3] = { 16.f, -14.f, -10.f };
				SpiderLeg[i]->SetRelativeRotation(FRotator(Ps[k] + FMath::Sin(Breath + i) * 1.2f, sd * Ys[k], 0.f));
				if (SpiderKnee[i]) { SpiderKnee[i]->SetRelativeRotation(FRotator::ZeroRotator); }
				continue;
			}
			if (SpiderKnee[i])
			{
				LegRaise[i] = Living.Leg[i] + (k == 0 ? KickPose * 46.f + (((sd > 0) == (MeleeLimb != 1) || MeleeLimb == 4 || MUp > 0.f) ? MW * 52.f + MH * (14.f + 40.f * MUp) : 0.f) : 0.f);
				continue;
			}
			SpiderLeg[i]->SetRelativeRotation(FRotator(Up + Living.Leg[i], sd * (A[k] + (k % 2 ? 6.f : -6.f)) - Sw * sd, 0.f));
		}
	}
	// (Claude di Simo) le falci della vedova: ferme stanno alzate e raccolte; il colpo le carica indietro e le abbatte, una dopo l'altra
	for (int32 s = 0; s < 2; ++s)
	{
		if (!Scythe[s]) { continue; }
		const float Side = s == 0 ? -1.f : 1.f;
		const bool bShow = !In.bRigLegs && !(In.Lost & (s == 0 ? EyeLimb::ArmL : EyeLimb::ArmR));
		if (Scythe[s]->IsVisible() != bShow) { Scythe[s]->SetVisibility(bShow, true); }
		const float Late = s == 1 ? 1.f : 0.72f;   // la destra guida
		const float Up = Arc.Wind * 34.f * Late - Arc.Hit * 46.f * Late - Arc.Finish * 20.f + ((MeleeLimb == 4 || MeleeLimb == 2 || (s == 1) == (MeleeLimb != 1)) ? MW * 40.f - MH * 52.f : 0.f) + SmoothPitch * 0.3f + Air * 12.f + FMath::Sin(Breath + s * 0.8f) * 2.5f + FMath::Sin(WalkPhase * 1.6f + s * PI) * 5.f * WalkAmount;
		Scythe[s]->SetRelativeRotation(FRotator(Up + (In.Seat ? -20.f : (In.bPilot ? 32.f : 0.f)), Side * (27.f - Arc.Hit * 30.f + Arc.Wind * 14.f - MH * 30.f + MW * 12.f), 0.f));
		if (bLive) { Scythe[s]->AddLocalRotation(FRotator(Living.Arm[s], 0.f, 0.f)); }
		if (Cp.K > 0.f) { Scythe[s]->SetRelativeRotation(FQuat::Slerp(Scythe[s]->GetRelativeRotation().Quaternion(), FRotator((Cp.Up[s] - 90.f) * 0.6f, Side * (27.f + Cp.Out[s] * 0.6f), 0.f).Quaternion(), Cp.K)); }
		if (Style.V[FEyeStyle::Head] && Pieces.Num() > 0)
		{
			// una testa scelta nell'editor e' piu' larga di quella della classe: la falce alzata le passa di fianco (la posa e' misurata in Tools/pezzi_misura.py)
			FRotator Fr = Scythe[s]->GetRelativeRotation();
			const float Wide = FMath::Lerp(8.f, 28.f, FMath::Clamp(Fr.Pitch / 20.f, 0.f, 1.f));
			if (Fr.Pitch > 0.f && Side * Fr.Yaw < Wide) { Fr.Yaw = Side * Wide; Scythe[s]->SetRelativeRotation(Fr); }
		}
		if (ScytheLow[s]) { ScytheLow[s]->SetRelativeRotation(FRotator((s == 1 ? 14.f : -22.f) - Arc.Wind * 26.f + Arc.Hit * 30.f - MW * 26.f + MH * 34.f + Kick * 8.f + FMath::Sin(Breath * 0.8f + s * 2.f) * 3.f, 0.f, 0.f)); }
	}
	// il Fedele: gli anelli girano, il nucleo ondeggia, le ali battono piano, le quattro mani d'oro stanno a raggiera
	if (Core)
	{
		// (Claude di Simo) il serafino spezzato: l'aureola gira piano dietro la testa; coi tuoi occhi il busto sta sotto lo sguardo, senza testa e senza aureola
		Core->SetRelativeLocation(FVector(0.f, 0.f, (bOwn ? 86.f : CoreZ) + FMath::Sin(Time * 1.7f) * 3.f));
		if (Loose.Any()) { Core->SetRelativeRotation(Living.Body); Core->AddRelativeLocation(Living.Shift); }
		Core->SetRelativeScale3D(FVector(bOwn ? 0.84f : 1.f));
		if (Rings[0])
		{
			Rings[0]->SetRelativeRotation(FQuat(FVector::ForwardVector, RingPhase * 0.35f));
			if (Rings[0]->IsVisible() == bOwn) { Rings[0]->SetVisibility(!bOwn, true); }
		}
		if (Rings[1]) { Rings[1]->SetRelativeRotation(FRotator(-FMath::Min(SmoothSpeed, 900.f) * 0.026f + FMath::Sin(Time * 1.3f) * 2.5f, 0.f, FMath::Sin(Time * 0.9f) * 2.f + Twist * 0.3f)); }   // la veste resta indietro
		Plumes.Tick(Dt, SmoothSpeed, In.Vertical, Air, FMath::Max(Arc.Wind, MH), (In.Flags & EyePoseFlags::Aim) != 0 || Kick > 0.05f, bDead);
		if (!bOwn && !In.Seat) { Core->AddRelativeLocation(FVector(0.f, 0.f, Plumes.Heave)); }
		if (Neck && Neck->IsVisible() == bOwn) { Neck->SetVisibility(!bOwn, true); }
		static const float Rest[4] = { 38.f, -20.f, -38.f, 20.f };
		const float Span = 6.f + FMath::Min(SmoothSpeed, 900.f)*0.018f + Air*9.f;
		const float Open = Air*21.f + Arc.Wind*14.f - Land*13.f;
		for (int32 w = 0; w < 6; ++w)
		{
			if (!GoldWing[w]) { continue; }
			// sei ali su tre piani: battono insieme, quelle sotto un soffio dopo e meno, cosi' le piume non si incrociano
			const float S = (w & 1) ? -1.f : 1.f, Tier = float(w / 2);
			const float Bt = RingPhase * 1.95f - Tier * 0.35f, Beat = FMath::Sin(Bt + 0.55f * FMath::Sin(Bt)) * Span   /* (Claude di Manu) giu' di forza, su piano: come ali vere */ * (1.f - 0.24f * Tier);
			const bool bWing = Tier < 1.f || !(In.Lost & (S > 0.f ? EyeLimb::LegR : EyeLimb::LegL));
			if (GoldWing[w]->IsVisible() != bWing) { GoldWing[w]->SetVisibility(bWing, true); }
			if (!In.Seat && !bOwn) { GoldWing[w]->SetRelativeRotation(Plumes.Pose(S, Tier)); continue; }   // (Claude di Manu) si aprono e si chiudono
			GoldWing[w]->SetRelativeRotation(FRotator(Beat * 0.25f, S * (Open * 0.5f - 3.f), 0.f).Quaternion() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(S * (Beat + Open * (0.5f - 0.2f * Tier)))));
		}
		for (int32 w = 0; w < 4; ++w)
		{
			if (!HaloArm[w]) { continue; }
			// (Astra) le mani: 0 e 1 a destra, 2 e 3 a sinistra; quella alta colpisce, quella bassa accompagna
			const float Hand = w < 2 ? 1.f : -1.f;
			const bool bUpper = w % 2 == 0;
			const bool bShow = !bRigOn && !(In.Lost & (w < 2 ? EyeLimb::ArmR : EyeLimb::ArmL));
			if (HaloArm[w]->IsVisible() != bShow) { HaloArm[w]->SetVisibility(bShow, true); }
			const float Sweep = FMath::Sin(WalkPhase + Hand * 1.57f + w * 0.4f) * WalkAmount * 13.f;
			const float Fan = FMath::Sin(WingBeat * 0.5f + w * 0.9f) * 4.f + Air * 17.f + Arc.Wind * 18.f;
			const float Strike = (bUpper ? (Arc.Hit * 54.f + Arc.Finish * 24.f) : -Arc.Wind * 12.f) + (MeleeLimb == 4 || (w < 2) == (MeleeLimb != 1) ? MH * 74.f - MW * 30.f : 0.f);
			const float Turn = Hand * (Sweep - Strike - (bUpper ? 14.f : 6.f) - ReloadAlpha * 24.f + Kick * 7.f + Motion.Run * 13.f);
			const float Roll = Rest[w] + Hand * (bUpper ? Fan : -Fan) + Twist * 0.4f + (bUpper ? Hand * ReloadAlpha * 12.f : 0.f);
			FQuat Hq = FRotator(SmoothPitch * 0.32f + Arc.Pitch() * 0.65f, Turn, 0.f).Quaternion() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Roll));
			if (Cp.K > 0.f && bUpper) { const int32 s = w < 2 ? 1 : 0; Hq = FQuat::Slerp(Hq, FQuat::FindBetweenNormals(FVector(22.f, Hand * 43.f, -5.f).GetSafeNormal(), EyeCast::ArmDir(Cp.Up[s], Cp.Out[s], Hand)), Cp.K); }
			float ArmK = 1.f;
			if (In.bPilot && bUpper && Root->GetAttachParent())
			{
				// (Claude di Manu) l'angelo che guida: le due mani alte sulla manetta e sulla cloche, quelle basse in grembo
				const FVector G = Core->GetComponentTransform().InverseTransformPosition(Root->GetAttachParent()->GetComponentTransform().TransformPosition(FEyeCockpit::GripAt(w < 2 ? 1 : 0))) - HaloArm[w]->GetRelativeLocation();
				const FVector Pm(PalmAt.X, Hand * PalmAt.Y, PalmAt.Z);
				Hq = FQuat::FindBetweenNormals(Pm.GetSafeNormal(), G.GetSafeNormal());
				ArmK = FMath::Clamp(float(G.Size() / Pm.Size()), 0.75f, 1.3f);
			}
			HaloArm[w]->SetRelativeScale3D(FVector(ArmK));
			HaloArm[w]->SetRelativeRotation(Hq);
		}
	}

	// (Claude di Manu) i robot: ogni piede segue il suo gradino, e da fermi i piedi non strisciano quando il busto si gira
	const bool bFeet = !bSpider && !Core && Hip[0] && Hip[1] && !In.Seat && Active > 0.9f && !(In.Lost & (EyeLimb::LegL | EyeLimb::LegR));
	if (bFeet)
	{
		const USceneComponent* Under = Root->GetAttachParent();
		const FTransform At = Under ? Under->GetComponentTransform() : Root->GetComponentTransform();
		FVector FootAt[2];
		for (int32 s = 0; s < 2; ++s)
		{
			const EyeMotion::FStep St = EyeMotion::Step(WalkPhase + s * PI);
			FootAt[s] = At.TransformPosition(FVector(St.Reach * Reach * TravelFront, Hip[s]->GetRelativeLocation().Y + St.Reach * Reach * TravelSide, 0.f));
		}
		const float FeetZ = float(At.GetLocation().Z);
		const AEyeVoxelWorld* VW = Owner ? AEyeVoxelWorld::Get(Owner) : nullptr;
		Stance.Tick(Dt, FootAt, FeetZ, float(At.Rotator().Yaw), SmoothSpeed, Air < 0.2f && SlideBlend < 0.2f, [&](const FVector& P, float& Z)
		{
			if (!VW) { return false; }
			Z = VW->GroundNear(FVector(P.X, P.Y, FeetZ), 52.f);
			return true;
		});
		if (Stance.bStep) { WalkPhase += Dt * 11.f; }
	}
	else { Stance.Reset(); }

	const int32 Legs = ((In.Lost & EyeLimb::LegL) ? 0 : 1) + ((In.Lost & EyeLimb::LegR) ? 0 : 1);

	// tutto il corpo: accovacciato, seduto, senza gambe, morto (cade all'indietro); su e giu' col passo
	float Drop = CrouchAlpha * 28.f + SitAlpha * 40.f + Land * 14.f + (Arc.Wind * 3.f + Arc.Finish * 5.f) * Active;
	if (!bOwn) { Drop += Stance.Drop; }
	if (Legs == 0) { Drop = FMath::Max(Drop, 88.f); }
	const float Contact = EyeMotion::Support(WalkPhase)*Reach;
	const float Height = FMath::Sqrt(85.f*85.f-Contact*Contact);
	const float Bob = (Core ? 0.f : Height-85.f) + FMath::Sin(Breath)*0.55f*Active;
	const float Sway = (FMath::Cos(WalkPhase)*2.1f*WalkAmount-TravelSide*4.f)*Active;
	Drop += 26.f*SlideBlend + (bOwn ? 0.f : Cp.Drop * Cp.K);
	if (bOwn) { Drop = FMath::Max(Drop, (bSpider ? 120.f : (Core ? 158.f : 162.f)) - In.OwnEye); }   // il petto resta sempre sotto gli occhi
	const FVector Stand(bOwn ? 0.f : (Arc.Hit * 16.f - Arc.Wind * 6.f + Arc.Finish * 9.f) * Active + MH * 20.f - MW * 8.f, 0.f, (-Drop + Bob) * (1.f - DeadAlpha) + DeadAlpha * 10.f);
	const FQuat Upright = FRotator(-88.f * DeadAlpha + (Legs == 0 ? 25.f : 0.f) - Lean * (1.f - DeadAlpha) - (bOwn ? 0.f : Land * 8.f - (Arc.Wind * 9.f - Arc.Hit * 12.f - Arc.Finish * 9.f) * Active), Twist * 0.45f, Sway * (1.f - DeadAlpha) + (bOwn ? 0.f : Arc.Roll() * 0.18f * Active)).Quaternion();
	if (In.Seat)
	{
		// il sedile (o il portello) decide tutto: chi chiama mette Root nel punto giusto; il busto appena reclinato
		const FVector Pv(0.f, 0.f, SeatLift(Faction) * In.SeatScale);
		const FQuat Rec = FRotator(In.Seat == 2 ? 13.f : (In.Seat == 1 ? 5.f : 0.f), 0.f, 0.f).Quaternion();
		Root->SetRelativeLocationAndRotation(Pv - Rec.RotateVector(Pv), Rec);
	}
	else if (Wall > 0.001f)
	{
		// (Astra) sul muro si gira attorno al torace: la testa in su, la schiena lontana dalla facciata, le zampe sulla parete
		const FQuat BodyQ = FQuat::Slerp(Upright, FRotator(90.f, ClimbAngle, 0.f).Quaternion(), Wall).GetNormalized();
		const FVector Pivot(0.f, 0.f, 78.f);
		const FVector Grip = FRotator(0.f, ClimbAngle, 0.f).Vector() * (In.Reach - 78.f) + Pivot + FVector(0.f, 0.f, Bob);
		Root->SetRelativeLocationAndRotation(FMath::Lerp(Stand + Upright.RotateVector(Pivot), Grip, Wall) - BodyQ.RotateVector(Pivot), BodyQ);
	}
	else
	{
		// (Claude di Simo) il gesto: si inarca, si gira, si alza da terra
		Root->SetRelativeLocationAndRotation(Stand + FVector(0.f, 0.f, bOwn ? 0.f : Cp.Rise * Cp.K), bOwn ? Upright : Upright * FRotator(Cp.Body * 0.6f * Cp.K, Cp.Twist * Cp.K, 0.f).Quaternion());
	}
	// (Claude di Manu) il ragno sul sedile: petto indietro e in alto, cosi' le zampe davanti arrivano ai comandi e la testa non ci finisce sopra
	if (bSpider && In.bPilot) { Root->SetRelativeLocationAndRotation(FVector(-34.f, 0.f, -24.f), FRotator(4.f, 0.f, 0.f)); }
	if (bSpider && SpiderKnee[0] && !In.Seat) { TickSpiderLegs(Dt, In, Air, Wall, LegRaise); }
	// (Claude di Manu) il ragno che guida: le due zampe davanti nelle prese di manetta e cloche
	if (bSpider && SpiderKnee[0] && In.bPilot && Root && Root->GetAttachParent())
	{
		const FTransform Seat = Root->GetAttachParent()->GetComponentTransform();
		for (int32 s = 0; s < 2; ++s)
		{
			const int32 i = s ? 3 : 0;
			if (!SpiderLeg[i] || !SpiderKnee[i]) { continue; }
			FTransform Fe, Ti;
			FEyeCockpit::SolveLeg(SpiderLeg[i]->GetComponentLocation(), Seat.TransformPosition(FEyeCockpit::JointAt(s) + FEyeCockpit::SocketTip(s)),
				Seat.TransformVectorNoScale(FVector(0.f, s ? 0.75f : -0.75f, 0.8f)), (float)SpiderLeg[i]->GetComponentScale().GetAbsMax(), Fe, Ti);
			SpiderLeg[i]->SetWorldRotation(Fe.GetRotation());
			SpiderKnee[i]->SetWorldRotation(Ti.GetRotation());
		}
	}

	for (int32 s = 0; s < 2; ++s)
	{
		if (bSpider && Wing[s] && Wing[s]->IsVisible() == In.bRigPalps) { Wing[s]->SetVisibility(!In.bRigPalps, true); }
		const float F = WalkPhase + s * PI;
		const EyeMotion::FStep Foot = EyeMotion::Step(F);
		const float Swing = Foot.Reach*28.f*WalkAmount;
		const float Lift = Foot.Lift*(Reach*0.52f + (Stance.bStep ? 10.f : 0.f)) + (bOwn ? 0.f : Stance.Up[s]);
		const float SideStep = Foot.Reach*Reach*TravelSide;
		// in salto: salendo la gamba davanti si raccoglie, scendendo si distendono tutte e due
		const float Tuck = Air*(s ? 8.f+14.f*Motion.Rise : 5.f+10.f*Motion.Rise);
		const float Down = FMath::Max(22.f, Height-Drop-Lift-Tuck);
		const EyeMotion::FLeg Leg = EyeMotion::Solve(Foot.Reach*Reach*TravelFront+Air*(s?6.f+20.f*Motion.Rise:7.f),
			FMath::Sqrt(Down*Down+SideStep*SideStep),44.f,43.f);
		const float Boot = s==1 ? KickPose : 0.f;
		const float HipPose = FMath::Lerp(FMath::Lerp(Leg.Hip,78.f,SlideBlend),89.f,Boot);
		const float KneePose = FMath::Lerp(FMath::Lerp(Leg.Knee,-16.f,SlideBlend),-9.f,Boot);
		const float Abduction = FMath::RadiansToDegrees(FMath::Atan2(-SideStep,Down));
		if (Hip[s]) { Hip[s]->SetRelativeRotation(FRotator(FMath::Lerp(HipPose+Lean,In.Seat == 2 ? 72.f : 86.f,SitAlpha)*(1.f-DeadAlpha),bFeet ? Stance.Yaw : 0.f,Abduction)); }
		if (Knee[s]) { Knee[s]->SetRelativeRotation(FRotator(FMath::Lerp(KneePose,In.Seat == 2 ? -38.f : -78.f,SitAlpha)*(1.f-DeadAlpha),0.f,0.f)); }
		if (Tail[s] && Holding && Hip[s])
		{
			// il giaccone: la falda va con la coscia e resta un po' indietro col vento della corsa
			const float Thigh = FRotator::NormalizeAxis(Hip[s]->GetRelativeRotation().Pitch);
			Tail[s]->SetRelativeRotation(FRotator(Thigh * (Thigh > 0.f ? 0.62f : 0.8f) - RunBlend * 7.f * Active - Air * 12.f + FMath::Sin(Time * 2.3f + s) * (1.f + 2.f * WalkAmount), 0.f, 0.f));
		}
		else if (Tail[s]) { Tail[s]->SetRelativeRotation(FRotator(Swing * 0.5f + SitAlpha * 70.f + FMath::Sin(Time * 2.f + s) * 2.f * WalkAmount, 0.f, 0.f)); }
		// le ali del Fnord: chiuse da fermo, vibrano correndo o in aria
		if (Wing[s] && bMesh && Holding)
		{
			const float Side = s==0 ? -1.f : 1.f;
			const float Open = FMath::Max(Air,RunBlend*0.68f*Active);
			const float Flex = FMath::Sin(Breath+0.35f*s)*3.f + Open*FMath::Sin(RingPhase*2.7f)*10.f;
			// (Claude di Simo) i reattori: tremano accesi, si inclinano per spingere avanti
			Wing[s]->SetRelativeRotation(FRotator(FMath::Sin(Time*47.f+s)*0.7f*Air - FMath::Min(SmoothSpeed,900.f)*0.024f*Open - 10.f*SitAlpha + Flex*0.15f, Side*Open*5.f, Side*(Open*7.f-Land*5.f)));
		}
		else if (Wing[s] && bSpider && bMesh)
		{
			const float Snap = Active*(5.f+FMath::Sin(Breath*2.7f+s*0.25f)*4.f+RunBlend*9.f+Kick*18.f);
			Wing[s]->SetRelativeRotation(FRotator(-Snap*0.45f,(s==0?-1.f:1.f)*Snap,0.f));
		}
		else if (Wing[s])
		{
			const float Open = FMath::Lerp(FMath::Clamp(SmoothSpeed / 900.f, 0.f, 0.6f),1.f,Air) * (1.f - DeadAlpha);
			const float Buzz = FMath::Sin(Time * 60.f) * 14.f * Open;
			Wing[s]->SetRelativeRotation(FRotator(0.f, (s == 0 ? 1.f : -1.f) * (Open * 35.f), (s == 0 ? -1.f : 1.f) * (Buzz + Open * 20.f)));
		}
	}

	// le spalle seguono lo sguardo; il rinculo le spinge indietro, la ricarica abbassa l'arma
	const float AimPitch = FMath::Clamp(SmoothPitch, -70.f, 70.f) * (1.f - DeadAlpha) * (In.bGrip ? 0.f : 1.f);
	const float LookYaw = In.Seat ? FMath::Clamp(In.LookYaw, -80.f, 80.f) : 0.f;
	const float Pick = Arc.Pitch() / 65.f;
	const float Weight = ShownGun==4 ? 1.24f : (ShownGun==0 ? 0.65f : 1.f);
	const float Draw = FMath::Sin(PI*ReloadAlpha)*Active;
	const float Drift = FMath::Sin(WalkPhase-0.42f)*WalkAmount*Weight;
	if (AimRoot)
	{
		// (Astra) correndo senza mirare l'arma si abbassa e si mette di traverso; sul muro lo sguardo non piega il busto
		const float Run = Motion.Run*Active*(1.f-ReloadAlpha)*((In.Flags & EyePoseFlags::Aim) ? 0.f : 1.f);
		AimRoot->SetRelativeLocationAndRotation(FVector((bSpider?13.f:0.f)-Kick*5.f*Weight-Draw*3.f+(bRigOn?0.f:Arc.Hit*12.f-Arc.Wind*5.f+(MeleeLimb!=1?MH*30.f-MW*12.f:0.f)), Drift*1.4f, (bSpider?73.f:148.f)+FMath::Sin(Breath)*0.5f-Land*4.f),
			FRotator(AimPitch*(1.f-Wall)+Kick*7.f*Weight-ReloadAlpha*24.f+Lean-Land*8.f+(bRigOn?0.f:Arc.Pitch()*0.52f*Active+MUp*(MH*42.f-MW*30.f))-Run*13.f, Twist*0.55f+ReloadAlpha*9.f+Drift+(In.bGrip ? 0.f : LookYaw), ReloadAlpha*20.f+Draw*7.f-Sway*0.5f+Run*10.f));
	}
	if (Neck) { Neck->SetRelativeRotation(FRotator((In.bGrip ? SmoothPitch : AimPitch) * 0.4f + Lean * 0.5f + Cp.Head * Cp.K, LookYaw + FMath::Sin(Time * 0.7f) * 3.f * (1.f - WalkAmount), 0.f)); }
	const bool bHolding = ShownGun >= 0;
	for (int32 s = 0; s < 2; ++s)
	{
		if (!Shoulder[s]) { continue; }
		const float Free = FMath::Sin(WalkPhase + s * PI + PI) * 22.f * WalkAmount*TravelFront;
		float P = bHolding ? (s == 1 ? 80.f : 70.f) : -Free;
		float Y = bHolding ? (s == 1 ? 0.f : 28.f) : 0.f;
		if (In.bNoGun && !In.bDriving && Active > 0.f)
		{
			// (Claude di Simo) i Fedeli: mani avanti pronte a benedire, e spingono quando lanciano
			P = FMath::Lerp(34.f - Free * 0.5f, 78.f, FMath::Max(Kick, (In.Flags & EyePoseFlags::Aim) ? 0.7f : 0.f)); Y = s == 0 ? 10.f : -10.f;
		}
		if (Drum && !In.bDriving && Active > 0.f)
		{
			// il braccio armato segue la mira, l'altro bilancia
			const float Up = FMath::Max(Kick, (In.Flags & EyePoseFlags::Aim) ? 0.8f : 0.f);
			P = s == 1 ? FMath::Lerp(46.f - Free * 0.3f, 66.f, Up) : 14.f - Free * 0.8f; Y = s == 1 ? -4.f : 0.f;
		}
		if (In.bDriving) { P = 60.f; Y = s == 0 ? 15.f : -15.f; }
		if (In.bPilot) { P = 42.f; Y = s == 0 ? -10.f : 10.f; }   // (Claude di Simo) mani sulla manetta e sulla cloche della cabina
		if (ShownGun == 3) { P += (Pick * 32.f + Arc.Hit * 24.f) * Active; Y += Twist * 0.4f; }
		if (!In.bDriving && !In.bPilot)
		{
			const float Throw = EyeMotion::Gesture(In.ThrowPhase,0.37f)*Active;
			P += s==0 ? Throw*68.f-ReloadAlpha*24.f : -Throw*14.f+Kick*5.f;
			Y += s==0 ? -Throw*19.f+Draw*17.f : -ReloadAlpha*5.f;
		}
		const bool bCabin = In.bPilot && Root && Root->GetAttachParent();   // (Claude di Manu) in cabina: su cloche e manetta, dove le vede chi guida
		if ((In.bGrip || bCabin) && Elbow[s] && !(In.Lost & (s == 0 ? EyeLimb::ArmL : EyeLimb::ArmR)))
		{
			// (Claude di Manu) la mano sul volante davvero: spalla e gomito calcolati fino all'impugnatura
			const FVector G = AimRoot->GetComponentTransform().InverseTransformPosition(In.bGrip ? In.Grip[s] : Root->GetAttachParent()->GetComponentTransform().TransformPosition(FEyeCockpit::GripAt(s))) - Shoulder[s]->GetRelativeLocation();
			const float L1 = FMath::Max(10.f, (float)Elbow[s]->GetRelativeLocation().Size()), L2 = L1 * 1.18f, Fl = FVector2D(G.X, G.Y).Size();
			const EyeMotion::FLeg Arm = EyeMotion::Solve(Fl, -G.Z, L1, L2);
			const float Th = FMath::RadiansToDegrees(FMath::Atan2(Fl, -(float)G.Z));
			Shoulder[s]->SetRelativeRotation(FRotator(2.f * Th - Arm.Hip, FMath::RadiansToDegrees(FMath::Atan2(G.Y, G.X)), 0.f));
			Elbow[s]->SetRelativeRotation(FRotator(-Arm.Knee, 0.f, 0.f));
			continue;
		}
		if (!In.bDriving && !In.bPilot && MeleeT <= 0.f && (In.ThrowPhase <= 0.f || In.ThrowPhase >= 1.f) && Cp.K <= 0.f && Active > 0.5f && !(In.Lost & (s == 0 ? EyeLimb::ArmL : EyeLimb::ArmR)) && HoldGun(s, ReloadAlpha)) { continue; }   // (Claude di Manu) i robot impugnano l'arma
		if (s == 0 && MeleeLimb == 1 && MeleeT > 0.f) { P = 86.f; Y = -52.f * MW + 46.f * MH; }   // il gancio sinistro
		// un po' di molla: le braccia arrivano alla posa, non ci saltano
		const FRotator Want(P + FMath::Sin(Breath + s) * 1.2f + (bLive ? Living.Arm[s] : 0.f), Y, 0.f);
		Shoulder[s]->SetRelativeRotation(FMath::RInterpTo(Shoulder[s]->GetRelativeRotation(), Want, Dt, MeleeT > 0.f ? 34.f : 16.f));
		if (Elbow[s]) { Elbow[s]->SetRelativeRotation(FRotator(FMath::Lerp(12.f + FMath::Max(0.f, P) * 0.5f, 14.f, Cp.K) + FMath::Sin(Breath + s) * 1.f, 0.f, 0.f)); }
		if (Cp.K > 0.f) { Shoulder[s]->SetRelativeRotation(FQuat::Slerp(Shoulder[s]->GetRelativeRotation().Quaternion(), CastArm(s), Cp.K)); }
	}
	if (ShownGun == 3 && Gun[3])
	{
		Gun[3]->SetRelativeRotation(FRotator(Arc.Pitch()*.62f,Arc.Side()*.7f,Arc.Roll()*.8f));
	}
	if (bLive)
	{
		if (Neck) { Neck->AddLocalRotation(Living.Head); }
		if (!Core) { Root->AddLocalRotation(FRotator(Living.Body.Pitch * 0.55f, Living.Body.Yaw * 0.6f, Living.Body.Roll * 0.55f)); Root->AddRelativeLocation(Living.Shift * 0.6f); }
	}
    // Rotate about the pelvis, after gait and before skinning. The camera and damage volumes stay untouched.
    const bool bFreeSpine = !bSit && !In.Seat && !In.bGrip && !bDead && !bClimb && Legs > 0;
    const float LoadSpine = bFreeSpine ? Active*(1.f-Wall)*(1.f-SlideBlend)*(1.f-0.65f*Air)*(1.f-Cp.K) : 0.f;
    const float FocusSpine = (In.Flags & EyePoseFlags::Aim) ? 1.f : 0.f;
    const float FaceSpine = Root->GetAttachParent() ? Root->GetAttachParent()->GetComponentRotation().Yaw : 0.f;
    const FRotator Bend = Spine.Advance(Dt, FaceSpine, In.LocalVelocity, WalkPhase, LoadSpine, FocusSpine, AimPitch, 0.f);
    if (!Bend.IsNearlyZero())
    {
        const float ScaleSpine = bOwn ? 0.18f : (bSpider ? 0.35f : 1.f);
        const FQuat DeltaSpine = FRotator(bOwn ? 0.f : Bend.Pitch*ScaleSpine,Bend.Yaw*ScaleSpine,Bend.Roll*ScaleSpine).Quaternion();
        const FVector Centre(0.,0.,bSpider ? 64. : 96.);
        const FQuat BeforeSpine = Root->GetRelativeRotation().Quaternion();
        Root->SetRelativeLocationAndRotation(Root->GetRelativeLocation()+BeforeSpine.RotateVector(Centre-DeltaSpine.RotateVector(Centre)),BeforeSpine*DeltaSpine);
        const FQuat CounterSpine = DeltaSpine.Inverse();
        for (auto* JointLeg : Hip)
        {
            if (JointLeg && JointLeg->GetAttachParent()==Root)
                JointLeg->SetRelativeRotation(CounterSpine*JointLeg->GetRelativeRotation().Quaternion());
        }
        if (AimRoot && AimRoot->GetAttachParent()==Root)
            AimRoot->SetRelativeRotation(CounterSpine*AimRoot->GetRelativeRotation().Quaternion());
        if (Neck && Neck->GetAttachParent()==Root)
            Neck->SetRelativeRotation(FQuat::Slerp(FQuat::Identity,CounterSpine,0.72f)*Neck->GetRelativeRotation().Quaternion());
    }
    TickKind(Dt, In);
	for (const FPiece& Pz : Pieces)   // coi tuoi occhi spalle e schiena non coprono la vista; l'arto perso porta via il suo pezzo
	{
		const bool bShow = !bOwn && !(In.Lost & Pz.Limb);
		if (Pz.C && Pz.C->IsVisible() != bShow) { Pz.C->SetVisibility(bShow); }
	}
	TickSoul(bOwn);
	PoseSkin(bOwn, In.Lost, Dt);
}

// (Claude di Simo) IL SEGNO DELLA FAZIONE: l'editor del corpo e' diverso per ogni fazione (vedi EyeMenu, EyeCharPreview).
const TCHAR* EyeMarks::Name(int32 Faction, int32 Mark)
{
	static const TCHAR* N[3][Num] = {
		{ TEXT("NIENTE"), TEXT("ALI DI PIPISTRELLO"), TEXT("VENE ACCESE E SPINE"), TEXT("L'OCCHIO SUL PETTO") },
		{ TEXT("NIENTE"), TEXT("AUREOLA D'ORO"), TEXT("ALI DA SERAFINO"), TEXT("QUARTO CERCHIO D'OCCHI") },
		{ TEXT("NIENTE"), TEXT("FALCI DA MANTIDE"), TEXT("MANDIBOLE"), TEXT("BOZZOLI SULLA SCHIENA") } };
	return N[FMath::Clamp(Faction, 0, 2)][FMath::Clamp(Mark, 0, Num - 1)];
}

// Le stesse posizioni di "addosso" in Tools/aspetto_blender.py: si provano li' con le foto.
bool FEyeAvatar::BuildLook()
{
	const TCHAR F = TEXT("ROV")[FMath::Clamp(Faction, 0, 2)];
	auto Put = [this, F](USceneComponent* On, const TCHAR* Kind, int32 N, const FVector& At, float Scale = 1.f, const FRotator& Rot = FRotator::ZeroRotator, bool bFlip = false)
	{
		return On ? Model(On, *FString::Printf(TEXT("PG_%c_%s%d"), F, Kind, N), At, Rot, FVector(Scale, bFlip ? -Scale : Scale, Scale)) : nullptr;
	};
	const int32 Hd = Style.V[FEyeStyle::Head], Sh = Style.V[FEyeStyle::Pauldron], Bk = Style.V[FEyeStyle::Back], Gr = Style.V[FEyeStyle::Deco];
	const int32 Dress = FMath::Clamp(Outfit, 0, 4), Vz = FMath::Clamp(Visor, 0, 4), Cl = -1;   // (Claude di Simo) il jetpack adesso fa parte del corpo dei Seguaci
	const bool bLow = Bk >= 2;   // sulla schiena c'e' gia' altro: il jetpack scende alla cintura
	if (Core)
	{
		Face.Reset();   // (Claude di Simo) i pezzi vecchi erano fatti per gli anelli: quelli del serafino arrivano con Tools/pezzi_nuovi
		return true;
	}
	if (bSpider)
	{
		if (Hd) { Put(Neck, TEXT("Testa"), Hd, FVector::ZeroVector); }
		if (Vz) { Put(Neck, TEXT("Visore"), Vz, FVector::ZeroVector); }
		if (Dress) { Put(Root, TEXT("Veste"), Dress, FVector(0.f, 0.f, 78.f)); }
		if (Sh) { Put(Root, TEXT("Spalla"), Sh, FVector(10.f, 17.f, 86.f)); Put(Root, TEXT("Spalla"), Sh, FVector(10.f, -17.f, 86.f), 1.f, FRotator::ZeroRotator, true); }
		if (Gr) { Put(Root, TEXT("Grado"), Gr, FVector(0.f, 0.f, 78.f)); }
		if (Bk) { Put(Root, TEXT("Dorso"), Bk, Bk == 1 ? FVector(-28.f, 0.f, 80.f) : FVector(-52.f, 0.f, 118.f)); }
		if (Cl >= 0) { Put(Root, TEXT("Classe"), Cl, FVector(-20.f, 0.f, 98.f), 1.f, FRotator(-70.f, 0.f, 0.f)); }
		if (Mark == 1) { Put(Root, TEXT("Segno"), 1, FVector(8.f, 14.f, 90.f)); Put(Root, TEXT("Segno"), 1, FVector(8.f, -14.f, 90.f), 1.f, FRotator::ZeroRotator, true); }
		else if (Mark == 2) { Put(Neck, TEXT("Segno"), 2, FVector::ZeroVector); }
		else if (Mark == 3) { Put(Root, TEXT("Segno"), 3, FVector(-28.f, 0.f, 80.f)); }
		return true;
	}
	if (Hd) { Put(Neck, TEXT("Testa"), Hd, FVector::ZeroVector); }
	if (Vz) { Put(Neck, TEXT("Visore"), Vz, FVector::ZeroVector); }
	if (Dress) { Put(Root, TEXT("Veste"), Dress, FVector(0.f, 0.f, 96.f)); }
	if (Sh) { Put(AimRoot, TEXT("Spalla"), Sh, FVector(-2.2f, 20.3f, -1.9f)); Put(AimRoot, TEXT("Spalla"), Sh, FVector(-2.2f, -20.3f, -1.9f), 1.f, FRotator::ZeroRotator, true); }
	if (Gr) { Put(Root, TEXT("Grado"), Gr, FVector(0.f, 0.f, 96.f)); }
	if (Bk) { Put(Root, TEXT("Dorso"), Bk, FVector(-21.f, 0.f, 143.f)); }
	if (Cl >= 0) { Put(Root, TEXT("Classe"), Cl, bLow ? FVector(-21.f, 0.f, 101.f) : FVector(-23.f, 0.f, 122.f), bLow ? 0.72f : 1.f); }
	if (Mark >= 2) { Put(Root, TEXT("Segno"), FMath::Min(Mark, 3), FVector(0.f, 0.f, 96.f)); }
	return true;
}

// Le giunture: Root ai piedi (la faccia guarda +X), il collo a 155 cm, le spalle (AimRoot) a 148 cm.
void FEyeAvatar::BuildMark()
{
	if (!Root || !Neck || !AimRoot) { return; }
	auto Neon = [](UStaticMeshComponent* C, const FLinearColor& Col, float P) { if (C) { EyeAssets::ApplyNeon(C, Col, P); } };
	switch (Faction * 10 + Mark)
	{
	case 1:   // SEGUACI: ali di pipistrello (membrana nera, dita d'osso rosse)
		for (const float S : { -1.f, 1.f })
		{
			for (int32 k = 0; k < 3; ++k)
			{
				const float A = 20.f + k * 22.f;
				Part(AimRoot, Cyl, FVector(-16, S * (20.f + k * 9.f), 8.f + k * 6.f), FVector(2.2f, 2.2f, 62.f - k * 10.f), 0x5a1010, 0.5f, 0.2f, FRotator(0, 0, S * (-A - 25.f)));
			}
			Part(AimRoot, Cube, FVector(-18, S * 40.f, 4.f), FVector(1.5f, 58.f, 46.f), 0x0c0a0a, 0.9f, 0.f, FRotator(0, S * -12.f, S * -18.f));
		}
		break;
	case 2:   // SEGUACI: corna e vene rosse sul collo
		for (const float S : { -1.f, 1.f })
		{
			Part(Neck, Cyl, FVector(2, S * 8.f, 30), FVector(3.5f, 3.5f, 14.f), 0x1a1210, 0.5f, 0.1f, FRotator(-20.f, 0, S * -25.f));
			Part(Neck, Cyl, FVector(-2, S * 13.f, 40), FVector(2.2f, 2.2f, 12.f), 0x2a0606, 0.5f, 0.1f, FRotator(-45.f, 0, S * -40.f));
			Neon(Part(Neck, Cube, FVector(4, S * 9.f, 0), FVector(1.f, 1.2f, 16.f), 0x600808, 0.6f, 0.f, FRotator(0, 0, S * 15.f)), FLinearColor(1.f, 0.05f, 0.02f), 0.8f);
		}
		break;
	case 3:   // SEGUACI: il grande occhio sul petto, che si accende
		Part(AimRoot, Ball, FVector(13, 0, -22), FVector(5, 20, 14), 0x2a0606, 0.5f);
		Part(AimRoot, Ball, FVector(15, 0, -22), FVector(4, 15, 10), 0xe8e0d0, 0.3f);
		Neon(Part(AimRoot, Ball, FVector(17, 0, -22), FVector(3, 7, 7), 0x800000), FLinearColor(1.f, 0.08f, 0.03f), 3.f);
		break;
	case 11:   // FEDELI: l'aureola d'oro sopra la testa
		Neon(Part(Neck, Cyl, FVector(-4, 0, 42), FVector(30, 30, 1.6f), 0xd4a83a, 0.2f, 0.9f, FRotator(-12.f, 0, 0)), FLinearColor(1.f, 0.78f, 0.3f), 1.2f);
		Part(Neck, Cyl, FVector(-4, 0, 42.5f), FVector(24, 24, 2.f), 0x101010, 0.5f, 0.f, FRotator(-12.f, 0, 0));
		break;
	case 12:   // FEDELI: ali di piume bianche
		for (const float S : { -1.f, 1.f })
		{
			for (int32 k = 0; k < 5; ++k)
			{
				Part(AimRoot, Cube, FVector(-16.f - k, S * (22.f + k * 9.f), 14.f - k * 8.f), FVector(3.f, 9.f, 40.f - k * 4.f), k == 0 ? 0xd4a83a : 0xeae6da, 0.7f, k == 0 ? 0.8f : 0.f, FRotator(0, S * -10.f, S * (-20.f - k * 8.f)));
			}
		}
		break;
	case 13:   // FEDELI: l'anello d'occhi d'oro attorno alla testa
		for (int32 k = 0; k < 8; ++k)
		{
			const float A = k * 2.f * PI / 8.f;
			const FVector P(FMath::Cos(A) * 22.f, FMath::Sin(A) * 22.f, 22.f);
			Part(Neck, Ball, P, FVector(6.f), 0xd4a83a, 0.2f, 0.9f);
			Neon(Part(Neck, Ball, P + FVector(FMath::Cos(A) * 2.5f, FMath::Sin(A) * 2.5f, 0.f), FVector(2.6f), 0x302010), FLinearColor(1.f, 0.7f, 0.2f), 2.f);
		}
		break;
	case 21:   // FNORD: quattro zampe da ragno che escono dalla schiena
		for (const float S : { -1.f, 1.f })
		{
			for (int32 k = 0; k < 2; ++k)
			{
				const float Z = 4.f - k * 18.f;
				Part(AimRoot, Cyl, FVector(-18, S * 20.f, Z + 12.f), FVector(3.f, 3.f, 34.f), 0x10300e, 0.3f, 0.3f, FRotator(0, 0, S * (-60.f + k * 15.f)));
				Part(AimRoot, Cyl, FVector(-20, S * 44.f, Z + 14.f), FVector(2.4f, 2.4f, 36.f), 0x8a7d5a, 0.5f, 0.1f, FRotator(0, 0, S * (35.f + k * 10.f)));
			}
		}
		break;
	case 22:   // FNORD: le mandibole davanti alla bocca
		for (const float S : { -1.f, 1.f })
		{
			Part(Neck, Cyl, FVector(14, S * 5.f, 6), FVector(2.4f, 2.4f, 13.f), 0x8a7d5a, 0.4f, 0.2f, FRotator(-70.f, S * 20.f, 0));
			Part(Neck, Ball, FVector(19, S * 2.5f, 2), FVector(3.f), 0x10300e, 0.3f, 0.3f);
		}
		break;
	case 23:   // FNORD: i bozzoli (uova verdi che brillano) sulla schiena
		for (int32 k = 0; k < 5; ++k)
		{
			const FVector P(-17.f - (k % 2) * 5.f, (k - 2) * 7.f, -8.f - (k % 3) * 9.f);
			Part(AimRoot, Ball, P, FVector(10.f, 9.f, 13.f), 0xcfd8c0, 0.9f);
			Neon(Part(AimRoot, Ball, P + FVector(-3.f, 0.f, 0.f), FVector(5.f, 5.f, 7.f), 0x204010), FLinearColor(0.3f, 1.f, 0.2f), 1.5f);
		}
		break;
	default:
		break;
	}
}

// ----------------------------------------------------------------------
// (Claude di Manu) I CORPI FATTI IN BLENDER (/Game/Modelli, Tools/soldati_blender.py)
// ----------------------------------------------------------------------
UStaticMeshComponent* FEyeAvatar::Model(USceneComponent* Parent, const TCHAR* Name, const FVector& At, const FRotator& Rot, const FVector& Scale)
{
	UStaticMesh* SM = EyeAssets::CloseBody(Name);
	if (!SM || !Owner)
	{
		return nullptr;
	}
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
	C->SetupAttachment(Parent);
	C->SetStaticMesh(SM);
	C->SetRelativeLocationAndRotation(At, Rot);
	C->SetRelativeScale3D(Scale);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(true);
	C->RegisterComponent();
	Owner->AddInstanceComponent(C);
	AllComps.Add(C);
	return C;
}

// ----------------------------------------------------------------------
// (Claude di Simo) I GUSCI: il primo colpo su un pezzo fa saltare il guscio, il secondo stacca l'arto (AEyeSurvivor::HurtLimb)
// ----------------------------------------------------------------------
void FEyeAvatar::Shell(UStaticMeshComponent* C, uint8 Bits, const TCHAR* Broken)
{
	if (!C) { return; }
	FShell Sh;
	Sh.C = C; Sh.Bits = Bits; Sh.Full = TStrongObjectPtr<UStaticMesh>(C->GetStaticMesh());
	Sh.Broken = TStrongObjectPtr<UStaticMesh>(Broken ? EyeAssets::CloseBody(Broken) : nullptr);
	Shells.Add(Sh);
}

void FEyeAvatar::BreakFX(const FShell& Sh)
{
	AEyeTerraFX* FX = Owner ? AEyeTerraFX::Get(Owner) : nullptr;
	if (!FX || !Sh.C || !Sh.C->IsVisible()) { return; }
	const FVector At = Sh.C->Bounds.Origin;
	static const FLinearColor Main[3] = { FLinearColor(0.12f, 0.07f, 0.045f), FLinearColor(0.60f, 0.60f, 0.58f), FLinearColor(0.02f, 0.045f, 0.02f) };
	static const FLinearColor Trim[3] = { FLinearColor(0.27f, 0.058f, 0.04f), FLinearColor(0.60f, 0.40f, 0.13f), FLinearColor(0.10f, 0.30f, 0.05f) };
	const int32 F = FMath::Clamp(Faction, 0, 2);
	FX->Debris(At, Main[F], 12, FVector(0.f, 0.f, 220.f), 380.f, 4.f);
	FX->Debris(At, Trim[F], 6, FVector(0.f, 0.f, 260.f), 420.f, 2.5f);
	const float Big = FMath::Clamp(float(Sh.C->Bounds.SphereRadius) * 0.42f, 6.f, 17.f);
	for (int32 k = 0; k < 3; ++k) { FX->Gib(At, FMath::VRand() * 260.f + FVector(0.f, 0.f, 280.f), FVector(Big, Big * 0.8f, 1.6f), k ? Main[F] : Trim[F], FMath::VRand().ToOrientationQuat(), 14.f); }
	if (F == 1) { FX->LightShards(At, 9, FLinearColor(1.f, 0.85f, 0.5f), 260.f); }
	else if (F == 0) { FX->Sparks(At, FVector::UpVector, 10, FLinearColor(1.f, 0.6f, 0.25f), 420.f); }
	else { FX->Blood(At, FVector::UpVector, 10, 260.f); }
}

void FEyeAvatar::ShowBare(uint8 Bare, uint8 Lost)
{
	if (bBareKnown && Bare == ShownBare) { return; }
	const uint8 New = bBareKnown ? uint8(Bare & ~ShownBare) : 0;
	uint8 Burst = 0;
	for (const FShell& Sh : Shells)
	{
		if (!Sh.C) { continue; }
		const bool bOff = (Bare & Sh.Bits) != 0;
		if ((New & Sh.Bits) && !Sh.bUnder && Burst < 3) { BreakFX(Sh); ++Burst; }
		// (hidden, non visibility: la visibilita' la muovono gia' arti persi, corpo unico e veicoli)
		if (Sh.Broken.IsValid()) { UStaticMesh* Want = bOff ? Sh.Broken.Get() : Sh.Full.Get(); if (Sh.C->GetStaticMesh() != Want) { Sh.C->SetStaticMesh(Want); } }
		else { Sh.C->SetHiddenInGame(bOff != Sh.bUnder); }
	}
	if (New && Owner) { if (UEyeSfx* S = UEyeSfx::Get(Owner)) { S->Play(Faction == 1 ? TEXT("glass_hit") : TEXT("metal_break"), Root->GetComponentLocation() + FVector(0.f, 0.f, 110.f), 1.f, FMath::FRandRange(0.8f, 1.05f), 5000.f); } }
	ShownBare = Bare; bBareKnown = true;
}

/** Aloni morbidi che respirano ognuno per conto suo: nessuna forma. Rotto brilla di piu', da morto si spegne. */
void FEyeAvatar::TickSoul(bool bOwn)
{
	if (Soul.Num() == 0) { return; }
	const float Broken = FMath::Min(1.f, FMath::CountBits(uint32(ShownBare)) / 4.f), Alive = 1.f - DeadAlpha;
	static const FVector At[4] = { FVector(-22.f, 0.f, 66.f), FVector(0.f, 0.f, 24.f), FVector(4.f, 0.f, 68.f), FVector(-4.f, 0.f, 46.f) };
	static const float Size[4] = { 1.15f, 0.72f, 0.58f, 0.95f }, Pow[4] = { 0.34f, 0.24f, 0.26f, 0.20f };
	for (int32 k = 0; k < Soul.Num(); ++k)
	{
		UStaticMeshComponent* C = Soul[k];
		if (!C) { continue; }
		const float T = Time * (0.7f + 0.13f * k) + k * 2.1f;
		C->SetRelativeLocation(At[k] + FVector(FMath::Sin(T) * 3.f, FMath::Sin(T * 1.3f + 1.f) * 5.f, FMath::Cos(T * 0.9f) * 4.f));
		C->SetRelativeScale3D(FVector(1.f + 0.10f * FMath::Sin(T * 1.7f), 1.f + 0.14f * FMath::Sin(T * 1.1f + 2.f), 1.f + 0.12f * FMath::Cos(T * 1.4f)) * Size[k] * (0.9f + 0.35f * Broken));
		C->SetHiddenInGame(bOwn);
		if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(C->GetMaterial(0))) { M->SetScalarParameterValue(TEXT("Forza"), Pow[k] * (1.f + 1.6f * Broken) * Alive * (0.9f + 0.1f * FMath::Sin(T * 2.3f))); }
	}
	if (SoulLight) { SoulLight->SetIntensity((900.f + 2600.f * Broken) * Alive * (0.92f + 0.08f * FMath::Sin(Time * 5.1f))); }
}


// Il Seguace dell'Occhio: il soldato rosso (rif. 17), sulle stesse giunture di prima (anche, ginocchia, collo, spalle)
void FEyeAvatar::BuildRedBody()
{
	bMesh = true;
	// (Claude di Simo) I SEGUACI SONO CYBORG (Tools/veterano_blender.py): sotto l'esperimento, sopra il giaccone di pelle e le lastre, un guscio per
	// pezzo. Tutto rigido, coi giunti di ferro: si stacca pulito. Il corpo con lo scheletro (SK_R_Corpo) resta per chi non ha i modelli nuovi
	const bool bCyborg = EyeAssets::CloseBody(TEXT("I_GuscioPetto")) != nullptr;
	const bool bSkin = !bCyborg && SkinBody.Build(Owner, Root) != nullptr;
	const FString Pre = bCyborg ? TEXT("I_") : TEXT("R_");
	if (bSkin) { AllComps.Add(SkinBody.Mesh); }
	else { Model(Root, *(Pre + TEXT("Busto")), FVector(0.f, 0.f, 96.f)); }
	if (bCyborg)
	{
		Shell(Model(Root, TEXT("I_GuscioPetto"), FVector(0.f, 0.f, 96.f)), EyeLimb::Chest);
		Shell(Model(Root, TEXT("I_GuscioSchiena"), FVector(0.f, 0.f, 96.f)), EyeLimb::Back);
	}
	else { Part(Root, Cyl, FVector(-1.3f, 0.f, 141.f), FVector(13.f, 13.f, 12.f), 0x1a1718, 0.9f, 0.f); }   // il collo della sottotuta
	Wing[1] = Model(Root, *(Pre + TEXT("AlaD")), FVector(-19.f, 9.f, 146.f));
	Wing[0] = Model(Root, *(Pre + TEXT("AlaS")), FVector(-19.f, -9.f, 146.f));
	Neck = Joint(Root, FVector(-1.3f, 0.f, 154.8f));
	Model(Neck, *(Pre + TEXT("Testa")));
	if (bCyborg) { Shell(Model(Neck, TEXT("I_GuscioTesta")), EyeLimb::Head); }
	AimRoot = Joint(Root, FVector(0.f, 0.f, 148.f));
	Holding = Model(AimRoot, *(Pre + TEXT("Braccia")), FVector(0.f, 0.f, -1.9f));
	if (bCyborg) { Shell(Holding, EyeLimb::ArmL | EyeLimb::ArmR, TEXT("IR_Braccia")); }
	for (int32 s = 0; s < 2; ++s)
	{
		const float Side = s == 0 ? -1.f : 1.f;
		const FString L = s == 0 ? TEXT("S") : TEXT("");
		auto Limb = [&](USceneComponent* J, const TCHAR* N, uint8 Bit)
		{
			UStaticMeshComponent* C = Model(J, *(Pre + N + L));
			if (bCyborg) { Shell(Model(J, *(FString(TEXT("I_Guscio")) + N + L)), Bit); }
			return C;
		};
		const uint8 Arm = s == 0 ? EyeLimb::ArmL : EyeLimb::ArmR, Leg = s == 0 ? EyeLimb::LegL : EyeLimb::LegR;
		Shoulder[s] = Joint(AimRoot, FVector(-2.2f, Side * 20.3f, -1.9f));
		// braccio e avambraccio col gomito (il braccio si apre un po' di lato come nel modello)
		USceneComponent* Out = Joint(Shoulder[s], FVector::ZeroVector);
		Out->SetRelativeRotation(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Side * 7.f)));
		UStaticMeshComponent* Upper = Limb(Out, TEXT("Braccio"), Arm);
		Elbow[s] = Joint(Out, FVector(0.f, 0.f, -27.7f));
		UStaticMeshComponent* Lower = Limb(Elbow[s], TEXT("Avambraccio"), Arm);
		if (bSkin) { if (Upper) { OldArms.Add(Upper); } if (Lower) { OldArms.Add(Lower); } }
		Hip[s] = Joint(Root, FVector(2.7f, Side * 11.1f, 97.6f));
		if (!bSkin) { Limb(Hip[s], TEXT("Coscia"), Leg); }
		Knee[s] = Joint(Hip[s], FVector(0.f, 0.f, -46.8f));
		if (!bSkin) { Limb(Knee[s], TEXT("Stinco"), Leg); }
		if (bCyborg)
		{
			// la falda del giaccone: segue la sua gamba, cosi' correndo non ci passa in mezzo
			Tail[s] = Joint(Root, FVector(0.f, 0.f, 105.f));
			Shell(Model(Tail[s], s == 0 ? TEXT("I_CappottoS") : TEXT("I_CappottoD"), FVector(0.f, 0.f, -9.f)), EyeLimb::Back);
		}
	}
	if (bSkin && Holding) { OldArms.Add(Holding); }
	HoldBlend = -1.f;
}

void FEyeAvatar::PoseSkin(bool bOwn, uint8 Lost, float Dt)
{
	if (!SkinBody.IsOn() || !Root) { return; }
	for (UStaticMeshComponent* A : OldArms) { if (A && A->bHiddenInGame == bOwn) { A->SetHiddenInGame(!bOwn); } }
	const FTransform Base = Root->GetComponentTransform();
	auto Of = [&Base](const USceneComponent* C) { return C->GetComponentTransform().GetRelativeTransform(Base); };
	const float Want = ShownTwo == 1 ? 1.f : 0.f;
	HoldBlend = HoldBlend < 0.f ? Want : FMath::FInterpConstantTo(HoldBlend, Want, Dt, 5.f);
	const float K = FMath::SmoothStep(0.f, 1.f, HoldBlend);
	const float FreeL = MeleeLimb == 1 && MeleeT > 0.f ? EyeMotion::Pulse(0.4f - MeleeT, 0.f, 0.06f, 0.4f) : 0.f;   // il gancio stacca la sinistra dall'arma
	FTransform Now[FEyeSkinBody::NumBones];
	Now[FEyeSkinBody::Chest] = FTransform(FVector(0.f, 0.f, 96.f));
	const FTransform Aim = FTransform(FVector(0.f, 0.f, -1.9f)) * Of(AimRoot);
	for (int32 s = 0; s < 2; ++s)
	{
		const int32 b = s == 0 ? FEyeSkinBody::ArmL : FEyeSkinBody::ArmR;
		FTransform Arm, Fore;
		FEyeSkinBody::Holding(s, Arm, Fore);
		Arm = Arm * Aim; Fore = Fore * Aim;
		const float Kh = s == 0 ? K * (1.f - FreeL) : K;
		const FTransform FreeArm = Of(Elbow[s]->GetAttachParent()), FreeFore = Of(Elbow[s]);
		// dalle braccia che pendono a quelle sull'arma senza scatti; il gomito resta sempre in fondo al braccio
		Now[b] = FTransform(FQuat::Slerp(FreeArm.GetRotation(), Arm.GetRotation(), Kh), FMath::Lerp(FreeArm.GetLocation(), Arm.GetLocation(), Kh));
		Now[b + 1] = FTransform(FQuat::Slerp(FreeFore.GetRotation(), Fore.GetRotation(), Kh), Now[b].TransformPosition(FVector(0.f, 0.f, -27.7f)));
		Now[b + 2] = Of(Hip[s]);
		Now[b + 3] = Of(Knee[s]);
	}
	auto Pair = [](int32 b) { return 3u << b; };
	uint32 Hide = 0;
	if (bOwn || bRigOn || (Lost & EyeLimb::ArmL)) { Hide |= Pair(FEyeSkinBody::ArmL); }   // coi tuoi occhi le braccia sono quelle con l'arma
	if (bOwn || bRigOn || (Lost & EyeLimb::ArmR)) { Hide |= Pair(FEyeSkinBody::ArmR); }
	if (Lost & EyeLimb::LegL) { Hide |= Pair(FEyeSkinBody::ThighL); }
	if (Lost & EyeLimb::LegR) { Hide |= Pair(FEyeSkinBody::ThighR); }
	SkinBody.Pose(Now, Hide);
}

// Il Fedele (rif. 15): tre anelli d'occhi attorno al nucleo di luce, braccia di luce, quattro ali; l'arma d'oro fluttua davanti
void FEyeAvatar::BuildRings()
{
	bMesh = true;
	// (Claude di Simo) IL SERAFINO DEI FEDELI (Tools/statua_blender.py): una statua viva di marmo coi finimenti d'oro. Colpita perde i gusci e
	// resta la rovina: costole, spina, filamenti, e l'anima che esce. Sei ali, quattro braccia, la veste, l'aureola dietro la testa
	Core = Joint(Root, FVector(0.f, 0.f, 118.f));
	Model(Core, TEXT("S_Corpo"));
	static const uint8 Where[5] = { EyeLimb::Chest, EyeLimb::Chest, EyeLimb::ArmL, EyeLimb::Back, EyeLimb::Chest };
	for (int32 n = 0; n < 5; ++n) { Shell(Model(Core, *FString::Printf(TEXT("S_Guscio%d"), n + 1)), Where[n]); }
	Rings[0] = Joint(Core, FVector(-27.f, 0.f, 74.f));
	Model(Rings[0], TEXT("S_Aureola"));
	Rings[1] = Joint(Core, FVector(0.f, 0.f, -10.f));
	Model(Rings[1], TEXT("S_Veste"), FVector(0.f, 0.f, 10.f));
	static const TCHAR* WingN[6] = { TEXT("S_AlaD"), TEXT("S_AlaS"), TEXT("S_AlaBassaD"), TEXT("S_AlaBassaS"), TEXT("S_AlaGiuD"), TEXT("S_AlaGiuS") };
	static const FVector WingAt[3] = { FVector(-10.f, 7.f, 36.f), FVector(-15.f, 7.f, 24.f), FVector(-20.f, 6.f, 12.f) };
	for (int32 w = 0; w < 6; ++w)
	{
		const float S = (w & 1) ? -1.f : 1.f;
		GoldWing[w] = Joint(Core, WingAt[w / 2] * FVector(1.f, S, 1.f));
		UStaticMeshComponent* W = Model(GoldWing[w], WingN[w]);
		// l'ala alta, colpita, resta spolpata
		if (w < 2) { Shell(W, S > 0.f ? EyeLimb::LegR : EyeLimb::LegL, S > 0.f ? TEXT("S_AlaOssaD") : TEXT("S_AlaOssaS")); }
	}
	Neck = Joint(Core, FVector(-1.43f, 0.f, 52.28f));
	Model(Neck, TEXT("S_Testa"));
	Shell(Model(Neck, TEXT("S_GuscioTesta")), EyeLimb::Head);
	AimRoot = Joint(Root, FVector(0.f, 0.f, 148.f));
	// 0 e 1 a destra (alta, bassa), 2 e 3 a sinistra
	for (int32 K = 0; K < 4; ++K)
	{
		const float S = K < 2 ? 1.f : -1.f;
		HaloArm[K] = Joint(Core, K % 2 ? FVector(-1.5f, S * 17.5f, 25.f) : FVector(-2.42f, S * 22.33f, 42.7f));
		UStaticMeshComponent* A = Model(HaloArm[K], K % 2 ? (S > 0 ? TEXT("S_BraccioAperto") : TEXT("S_BraccioApertoS")) : (S > 0 ? TEXT("S_Braccio") : TEXT("S_BraccioS")));
		if (K % 2 == 0) { Shell(A, S > 0 ? EyeLimb::ArmR : EyeLimb::ArmL, S > 0 ? TEXT("S_BraccioRotto") : TEXT("S_BraccioRottoS")); }
	}
	BuildSoul();
}

/** L'anima: aloni bianchi e oro, e la luce. */
void FEyeAvatar::BuildSoul()
{
	static const FVector At[4] = { FVector(-22.f, 0.f, 66.f), FVector(0.f, 0.f, 24.f), FVector(4.f, 0.f, 68.f), FVector(-4.f, 0.f, 46.f) };
	for (int32 k = 0; k < 4; ++k)
	{
		UStaticMeshComponent* C = Model(Core, TEXT("S_Alone"), At[k]);
		if (!C) { break; }
		C->SetCastShadow(false);
		if (UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(0)) { M->SetVectorParameterValue(TEXT("Colore"), k % 2 ? FLinearColor(1.f, 0.93f, 0.80f) : FLinearColor(1.f, 0.56f, 0.15f)); }
		Soul.Add(C);
	}
	SoulLight = NewObject<UPointLightComponent>(Owner);
	SoulLight->SetupAttachment(Core);
	SoulLight->SetRelativeLocation(FVector(30.f, 0.f, 40.f));
	SoulLight->SetLightColor(FLinearColor(1.f, 0.80f, 0.48f));
	SoulLight->SetIntensity(1500.f);
	SoulLight->SetAttenuationRadius(260.f);
	SoulLight->SetCastShadows(false);
	SoulLight->RegisterComponent();
	Owner->AddInstanceComponent(SoulLight);
	AllComps.Add(SoulLight);
}

/** (Claude di Manu) Una zampa in due pezzi: il femore sull'anca, la tibia sul ginocchio. */
void FEyeAvatar::BuildSpiderLeg(int32 i, const TCHAR* Prefix)
{
	const uint8 Bit = i < 3 ? EyeLimb::LegL : EyeLimb::LegR;
	const FString P(Prefix);
	if (!EyeAssets::CloseBody(*(P + TEXT("Femore"))) || !EyeAssets::CloseBody(*(P + TEXT("Tibia"))))
	{
		Shell(Model(SpiderLeg[i], *(P + TEXT("Zampa"))), Bit, *(P + TEXT("ZampaOssa")));
		return;
	}
	const FVector2f K = EyeSpider::Geom(Kind).Knee;
	SpiderKnee[i] = Joint(SpiderLeg[i], FVector(K.X, 0.f, K.Y));
	Shell(Model(SpiderLeg[i], *(P + TEXT("Femore"))), Bit, *(P + TEXT("FemoreOssa")));
	Shell(Model(SpiderKnee[i], *(P + TEXT("Tibia"))), Bit, *(P + TEXT("TibiaOssa")));
}

void FEyeAvatar::TickSpiderLegs(float Dt, const FEyeAvatarIn& In, float Air, float Wall, const float (&Raise)[6])
{
	FVector Hips[6];
	for (int32 i = 0; i < 6; ++i) { if (!SpiderLeg[i]) { return; } Hips[i] = SpiderLeg[i]->GetRelativeLocation(); }
	const FTransform W = Root->GetComponentTransform();
	const AEyeVoxelWorld* VW = Owner ? AEyeVoxelWorld::Get(Owner) : nullptr;
	const FVector Vel = Gait.bSet && Dt > 0.0001f && FVector::DistSquared(W.GetLocation(), LastRoot) < FMath::Square(400.f) ? (W.GetLocation() - LastRoot) / Dt : FVector::ZeroVector;
	LastRoot = W.GetLocation();
	if (In.OwnEye <= 0.f && Wall < 0.05f) { Root->AddLocalRotation(Gait.Tilt); }   // il corpo segue la pendenza sotto le zampe
	RootVel = FMath::Lerp(RootVel, Wall > 0.5f ? Vel : FVector(Vel.X, Vel.Y, 0.f), EyeMotion::Blend(14.f, Dt));
	const bool bDead = (In.Flags & EyePoseFlags::Dead) != 0;
	const float Floor = Wall > 0.05f ? 0.f : -float(Root->GetRelativeLocation().Z);   // il corpo si abbassa, il terreno no
	const float Feet = float(W.GetLocation().Z) + Floor;
	Gait.Tick(Dt, W, Hips, Floor, RootVel, Kind, bDead ? 1.f : Air, Time, [&](const FVector& P, float& Z)
	{
		if (!VW) { return false; }
		Z = VW->GroundNear(FVector(P.X, P.Y, Feet), 75.f);
		return true;
	});
	for (int32 i = 0; i < 6; ++i)
	{
		FRotator H = Gait.Out[i].Hip; H.Pitch += Raise[i];
		SpiderLeg[i]->SetRelativeRotation(H);
		SpiderKnee[i]->SetRelativeRotation(FRotator(Gait.Out[i].Knee + (bDead ? -38.f * DeadAlpha : 0.f) + Raise[i] * 0.35f, 0.f, 0.f));
	}
	if (In.OwnEye <= 0.f && Wall < 0.05f && !bDead) { Root->AddRelativeLocation(FVector(0.f, 0.f, Gait.Bob)); }
}

// (Claude di Manu) Il Fnord coi modelli (Tools/soldati_blender.py): corpo e addome di ragno, testa davanti, sei zampe,
// le braccia col fucile verde che girano con la mira. Lo vede cosi' anche l'amico (stesso corpo).
void FEyeAvatar::BuildSpiderBody()
{
	bMesh = true;
	bSpider = true;
	// (Claude di Simo) LA CACCIATRICE DEI FNORD (Tools/cacciatrice_blender.py): la vedova alta con la maschera da mantide e due falci lunghe. Colpita
	// perde le corazze: costole, tendini, il ventre di membrana con le larve
	auto On = [this](USceneComponent* J, const TCHAR* N, uint8 Bit, const FVector& At = FVector::ZeroVector) { Shell(Model(J, N, At), Bit); };
	const FVector C(0.f, 0.f, 78.f), Waist(-26.f, 0.f, 80.f);
	Model(Root, TEXT("W_Corpo"), C);
	On(Root, TEXT("W_GuscioPetto"), EyeLimb::Chest, C);
	On(Root, TEXT("W_GuscioDorso"), EyeLimb::Back, C);
	On(Root, TEXT("W_GuscioAnche"), EyeLimb::Chest, C);
	Model(Root, TEXT("W_Addome"), Waist);
	On(Root, TEXT("W_GuscioVentre"), EyeLimb::Chest, Waist);
	On(Root, TEXT("W_GuscioCoda"), EyeLimb::Back, Waist);
	Neck = Joint(Root, FVector(44.f, 0.f, 140.f));
	Model(Neck, TEXT("W_Testa"));
	On(Neck, TEXT("W_GuscioTesta"), EyeLimb::Head);
	static const float A[3] = { 50.f, 92.f, 138.f };
	for (int32 i = 0; i < 6; ++i)
	{
		const int32 sd = i < 3 ? -1 : 1, k = i % 3;
		const float Ar = FMath::DegreesToRadians(A[k]);
		SpiderLeg[i] = Joint(Root, FVector(21.f * FMath::Cos(Ar) + 1.f, sd * 17.5f * FMath::Sin(Ar), 73.f));
		SpiderLeg[i]->SetRelativeRotation(FRotator(0.f, sd * A[k], 0.f));
		BuildSpiderLeg(i, TEXT("W_"));
	}
	AimRoot = Joint(Root, FVector(13.f, 0.f, 73.f));
	for (int32 s = 0; s < 2; ++s)
	{
		// niente braccia: due falci davanti (solo queste hanno l'artiglio lungo). Stanno sul petto, non sull'attacco dell'arma
		Scythe[s] = Joint(Root, FVector(32.f, s == 0 ? -14.f : 14.f, 109.f));
		Shell(Model(Scythe[s], TEXT("W_FalceSu")), s == 0 ? EyeLimb::ArmL : EyeLimb::ArmR, TEXT("W_FalceSuOssa"));
		ScytheLow[s] = Joint(Scythe[s], FVector(15.f, 0.f, 29.f));
		Model(ScytheLow[s], TEXT("W_FalceGiu"));
	}
}
