#include "Terra/EyeConquest.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Misc/ScopeRWLock.h"

using namespace EyeTerra;

namespace EyeConquest
{
	namespace
	{
		constexpr float VS = VoxelSize;

		FString CityName(int32 Planet, const FCity& C, int32 Slot, int32 Try = 0)
		{
			// le capitali delle fazioni hanno il loro nome
			if (Planet == 0 && C.Center == FIntPoint(0, 0)) { return TEXT("OCULUS, LA CAPITALE"); }
			if (Planet == 3 && Slot == 0) { return TEXT("CATTEDRALE D'ORO"); }
			if (Planet == 8 && Slot == 0) { return TEXT("IL GRANDE ALVEARE"); }
			static const TCHAR* Pre[] = { TEXT("PORTO"), TEXT("FORTEZZA"), TEXT("NUOVA"), TEXT("ALTA"), TEXT("VALLE"), TEXT("CAPO"), TEXT("TORRI DI"),
				TEXT("BORGO"), TEXT("ROCCA"), TEXT("PIANA"), TEXT("CITTADELLA"), TEXT("PONTE"), TEXT("CROCE"), TEXT("LAGO") };
			static const TCHAR* Post[] = { TEXT("CENERE"), TEXT("FERRO"), TEXT("LUCE"), TEXT("OSSA"), TEXT("VETRO"), TEXT("CORVI"), TEXT("RUGGINE"), TEXT("SALE"),
				TEXT("ORO"), TEXT("NEBBIA"), TEXT("SPINE"), TEXT("TUONO"), TEXT("GELO"), TEXT("BRACE"), TEXT("ABISSI"), TEXT("OCCHI"), TEXT("LUPI"), TEXT("ZOLFO"),
				TEXT("FALCHI"), TEXT("SANGUE"), TEXT("STELLE"), TEXT("AMBRA"), TEXT("PIOMBO"), TEXT("VENTO") };
			const uint32 H = Hash(C.Center.X, C.Center.Y, 0xC1A55u + (uint32)Try * 7919u);
			return FString::Printf(TEXT("%s %s"), Pre[H % UE_ARRAY_COUNT(Pre)], Post[(H >> 8) % UE_ARRAY_COUNT(Post)]);
		}

		FString FortName(const FIntPoint& At)
		{
			static const TCHAR* Names[] = { TEXT("FERRO"), TEXT("CORVO"), TEXT("LUPO"), TEXT("CENERE"), TEXT("ROVO"), TEXT("FARO"), TEXT("PIETRA"), TEXT("SALE"),
				TEXT("OSSO"), TEXT("VETRO"), TEXT("BRACE"), TEXT("NEBBIA"), TEXT("FALCO"), TEXT("RUGGINE"), TEXT("SPINA"), TEXT("TUONO"),
				TEXT("ARGINE"), TEXT("CROCE"), TEXT("POLVERE"), TEXT("MARTELLO"), TEXT("VIPERA"), TEXT("ALBA"), TEXT("CATENA"), TEXT("ZOLFO") };
			const uint32 H = Hash(At.X, At.Y, 0x5A11u);
			return FString::Printf(TEXT("FORTE %s"), Names[H % UE_ARRAY_COUNT(Names)]);
		}

		const TCHAR* DistrictName(uint32 H)
		{
			static const TCHAR* Names[] = { TEXT("DEL PORTO"), TEXT("DELLE TORRI"), TEXT("DEL MERCATO"), TEXT("DELLE FABBRICHE"), TEXT("DEI TEMPLI"),
				TEXT("DELLA STAZIONE"), TEXT("DEI CANALI"), TEXT("DEL PONTE"), TEXT("DELLE CASERME"), TEXT("DELL'ARSENALE"), TEXT("DEI GIARDINI"), TEXT("DELLE MURA") };
			return Names[H % UE_ARRAY_COUNT(Names)];
		}

		FRWLock GLayoutLock;
		TMap<uint32, TUniquePtr<FLayout>> GLayouts;

		const FEyeNetConquest* State(const UObject* Ctx)
		{
			const AEyeNetState* S = AEyeNetState::Get(Ctx);
			return (S && S->Conquest.Owners.Num() > 0) ? &S->Conquest : nullptr;
		}
	}

	FVector FPoint::Feet() const
	{
		return FVector((Center.X + 0.5f) * VS, (Center.Y + 0.5f) * VS, Ground * VS + 2.f);
	}

	FVector FPoint::BarracksFeet() const
	{
		return FVector(Barracks.X * VS, Barracks.Y * VS, Ground * VS);
	}

	FVector FPoint::BarracksDoor() const
	{
		const float A = FMath::DegreesToRadians(BarracksYaw);
		return BarracksFeet() + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * 900.f + FVector(0.f, 0.f, 2.f);
	}

	FVector FPoint::FlagTop() const
	{
		// i forti hanno il pennone alto (EyeTerraGenPlaces, la base da conquistare); in citta' l'asta la mette AEyeWar
		return Feet() + FVector(0.f, 0.f, (Kind == EPointKind::Fort ? 18.f : (Kind == EPointKind::Government ? 26.f : 16.f)) * VS);
	}

	FVector FCityInfo::Center() const
	{
		return FVector((City.Center.X + 0.5f) * VS, (City.Center.Y + 0.5f) * VS, City.Ground * VS);
	}

	const FLayout& Layout(const FGenerator& Gen)
	{
		{
			FReadScopeLock R(GLayoutLock);
			if (const TUniquePtr<FLayout>* Hit = GLayouts.Find(Gen.Seed)) { return **Hit; }
		}
		TUniquePtr<FLayout> L = MakeUnique<FLayout>();
		L->PlanetCities.SetNum(SystemCount);
		for (int32 Pl = 0; Pl < SystemCount; ++Pl)
		{
			const TArray<FCity>& Cs = Gen.WarCities(Pl);
			const uint8 Home = Planet(Pl).Owner;
			for (int32 Slot = 0; Slot < Cs.Num(); ++Slot)
			{
				const FCity& C = Cs[Slot];
				FCityInfo CI;
				CI.Planet = Pl;
				CI.City = C;
				// ogni citta' della galassia col suo nome (niente doppioni)
				CI.Name = CityName(Pl, C, Slot);
				for (int32 Try = 1; Try < 40 && L->Cities.ContainsByPredicate([&CI](const FCityInfo& O) { return O.Name == CI.Name; }); ++Try) { CI.Name = CityName(Pl, C, Slot, Try); }
				CI.StartOwner = Home <= 2 ? (int32)Home : Neutral;
				CI.FirstPoint = L->Points.Num();
				const int32 CityIdx = L->Cities.Num();
				TCHAR Letter = TEXT('A');
				// gli incroci (gli stessi del generatore, che li' lascia il lotto libero per la caserma)
				FIntPoint GovAt;
				TArray<FIntPoint> Districts;
				FGenerator::WarCrossings(C, GovAt, Districts);
				// il palazzo del governo: in mezzo alla piazza (nelle citta' piccole: a un incrocio, la caserma nel lotto accanto)
				{
					FPoint P;
					P.City = CityIdx;
					P.Kind = EPointKind::Government;
					P.Center = GovAt;
					P.Ground = C.Ground;
					P.Name = TEXT("PALAZZO DEL GOVERNO");
					P.Letter = Letter++;
					P.Barracks = C.Radius > 380.f ? GovAt : FGenerator::BarracksOfCrossing(GovAt);
					P.BarracksYaw = C.Radius > 380.f ? 90.f : 180.f;
					L->Points.Add(P);
				}
				// i quartieri: in cerchio, agli incroci; la caserma nel lotto, la porta verso la strada
				for (const FIntPoint& At : Districts)
				{
					FPoint P;
					P.City = CityIdx;
					P.Kind = EPointKind::District;
					P.Center = At;
					P.Ground = C.Ground;
					P.Name = FString::Printf(TEXT("QUARTIERE %s"), DistrictName(Hash(At.X, At.Y, 0xD15u)));
					P.Letter = Letter++;
					P.Barracks = FGenerator::BarracksOfCrossing(At);
					P.BarracksYaw = 180.f;
					L->Points.Add(P);
				}
				// i forti di cintura (le basi del generatore, se ci sono riuscite a nascere)
				{
					for (int32 k = 0; k < FGenerator::FortsPerCity; ++k)
					{
						const FIntPoint Spot = FGenerator::CityFortSpot(C, k);
						const FIntPoint Cell = FGenerator::WarCellOf(Spot.X, Spot.Y);
						FPlace F;
						if (!Gen.WarBaseInCell(Cell.X, Cell.Y, F)) { continue; }
						FPoint P;
						P.City = CityIdx;
						P.Kind = EPointKind::Fort;
						P.Center = F.Center;
						P.Ground = F.Ground;
						P.Name = FortName(F.Center);
						P.Letter = Letter++;
						P.Barracks = F.Center;   // in mezzo al forte (il generatore non ci mette piu' il bunker)
						P.BarracksYaw = 0.f;
						L->Points.Add(P);
					}
				}
				CI.NumPoints = L->Points.Num() - CI.FirstPoint;
				L->Cities.Add(CI);
				L->PlanetCities[Pl].Add(CityIdx);
			}
		}
		UE_LOG(LogTemp, Display, TEXT("EyeConquest: %d pianeti, %d citta', %d punti"), SystemCount, L->Cities.Num(), L->Points.Num());
		FWriteScopeLock W(GLayoutLock);
		if (const TUniquePtr<FLayout>* Hit = GLayouts.Find(Gen.Seed)) { return **Hit; }
		return *GLayouts.Add(Gen.Seed, MoveTemp(L));
	}

	const FLayout* Get(const UObject* Ctx)
	{
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		return W ? &Layout(W->GetGen()) : nullptr;
	}

	bool IsRunning(const UObject* Ctx) { return State(Ctx) != nullptr; }

	int32 BarracksHP(const UObject* Ctx, int32 Point)
	{
		const FEyeNetConquest* S = State(Ctx);
		return (S && S->Barracks.IsValidIndex(Point)) ? (int32)S->Barracks[Point] : 100;
	}

	// (Claude di Manu) il valore del generatore: 1..100 acceso (la sua vita), 0 spento, 101..199 spento e in riparazione
	int32 GeneratorHP(const UObject* Ctx, int32 Point)
	{
		const FEyeNetConquest* S = State(Ctx);
		const int32 G = (S && S->Generators.IsValidIndex(Point)) ? (int32)S->Generators[Point] : 100;
		return G <= 100 ? G : 0;
	}

	int32 GeneratorRepair(const UObject* Ctx, int32 Point)
	{
		const FEyeNetConquest* S = State(Ctx);
		const int32 G = (S && S->Generators.IsValidIndex(Point)) ? (int32)S->Generators[Point] : 100;
		return G > 100 ? G - 100 : 0;
	}

	bool IsShielded(const UObject* Ctx, int32 Point)
	{
		return BarracksHP(Ctx, Point) > 0 && GeneratorHP(Ctx, Point) > 0;
	}

	int32 PointOwner(const UObject* Ctx, int32 Point)
	{
		if (const FEyeNetConquest* S = State(Ctx); S && S->Owners.IsValidIndex(Point)) { return S->Owners[Point]; }
		const FLayout* L = Get(Ctx);
		return (L && L->Points.IsValidIndex(Point)) ? L->Cities[L->Points[Point].City].StartOwner : Neutral;
	}

	void CityShares(const UObject* Ctx, int32 City, int32 Out[Sides])
	{
		for (int32 i = 0; i < Sides; ++i) { Out[i] = 0; }
		const FLayout* L = Get(Ctx);
		if (!L || !L->Cities.IsValidIndex(City)) { return; }
		const FCityInfo& C = L->Cities[City];
		for (int32 p = C.FirstPoint; p < C.FirstPoint + C.NumPoints; ++p) { ++Out[FMath::Clamp(PointOwner(Ctx, p), 0, Sides - 1)]; }
	}

	int32 CityOwner(const UObject* Ctx, int32 City)
	{
		int32 N[Sides];
		CityShares(Ctx, City, N);
		const FLayout* L = Get(Ctx);
		if (!L || !L->Cities.IsValidIndex(City)) { return -1; }
		for (int32 s = 0; s < Sides; ++s) { if (N[s] == L->Cities[City].NumPoints) { return s; } }
		return -1;
	}

	int32 CityGovernor(const UObject* Ctx, int32 City)
	{
		const FLayout* L = Get(Ctx);
		if (!L || !L->Cities.IsValidIndex(City)) { return Neutral; }
		return PointOwner(Ctx, L->Cities[City].FirstPoint);   // il primo punto e' sempre il palazzo del governo
	}

	void PlanetShares(const UObject* Ctx, int32 Pl, int32 Out[Sides])
	{
		for (int32 i = 0; i < Sides; ++i) { Out[i] = 0; }
		const FLayout* L = Get(Ctx);
		if (!L) { return; }
		for (int32 p = 0; p < L->Points.Num(); ++p)
		{
			if (Pl >= 0 && L->Cities[L->Points[p].City].Planet != Pl) { continue; }
			++Out[FMath::Clamp(PointOwner(Ctx, p), 0, Sides - 1)];
		}
	}

	int32 PlanetOwner(const UObject* Ctx, int32 Pl)
	{
		const FLayout* L = Get(Ctx);
		if (!L || !L->PlanetCities.IsValidIndex(Pl) || L->PlanetCities[Pl].Num() == 0) { return -1; }
		int32 Who = -2;
		for (int32 C : L->PlanetCities[Pl])
		{
			const int32 O = CityOwner(Ctx, C);
			if (O < 0) { return -1; }
			if (Who == -2) { Who = O; }
			else if (Who != O) { return -1; }
		}
		return Who;
	}

	int32 Garrison(const UObject* Ctx, int32 City, int32 Side)
	{
		const FEyeNetConquest* S = State(Ctx);
		const int32 I = City * Sides + Side;
		return (S && S->Garrison.IsValidIndex(I)) ? S->Garrison[I] : 0;
	}

	int32 CityAt(const UObject* Ctx, const FVector& At, float Extra)
	{
		const FLayout* L = Get(Ctx);
		if (!L) { return -1; }
		const int32 Pl = PlanetAtWorld(At.X);
		if (!L->PlanetCities.IsValidIndex(Pl)) { return -1; }
		int32 Best = -1;
		float BestD = TNumericLimits<float>::Max();
		for (int32 C : L->PlanetCities[Pl])
		{
			const FCityInfo& CI = L->Cities[C];
			const float D = FVector::Dist2D(CI.Center(), At);
			if (D < CI.BattleRadius() + Extra && D < BestD) { BestD = D; Best = C; }
		}
		return Best;
	}

	const FEyeNetFront* Front(const UObject* Ctx, int32 Point)
	{
		const FEyeNetConquest* S = State(Ctx);
		if (!S) { return nullptr; }
		for (const FEyeNetFront& F : S->Fronts) { if (F.Point == Point) { return &F; } }
		return nullptr;
	}

	const TCHAR* SideName(int32 Side)
	{
		switch (Side)
		{
		case 0: return TEXT("SEGUACI DELL'OCCHIO");
		case 1: return TEXT("FEDELI");
		case 2: return TEXT("FNORD");
		default: return TEXT("PREDONI");
		}
	}

	FLinearColor SideColor(int32 Side)
	{
		switch (Side)
		{
		case 0: return FLinearColor(1.f, 0.2f, 0.15f);
		case 1: return FLinearColor(1.f, 0.85f, 0.35f);
		case 2: return FLinearColor(0.35f, 1.f, 0.45f);
		default: return FLinearColor(0.62f, 0.55f, 0.48f);
		}
	}

	float OrbitGap(int32 A, int32 B)
	{
		if (A == B) { return 0.f; }
		return (float)(FMath::Abs(Planet(A).OrbitRadius - Planet(B).OrbitRadius) / 1.0e8) + 0.15f;
	}
}
