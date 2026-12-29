#include "Terra/EyeConquest.h"
#include "Terra/EyeFieldProps.h"
#include "Terra/EyeFrontline.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeBarracksPlan.h"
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

		// ------------------------------------------------------------------
		// (Claude di Manu) IL CORRIDOIO: quali citta' sono "accanto"
		//  - STRADE: fra le citta' dello stesso pianeta, il grafo dei VICINI RELATIVI (A e B sono collegate se nessuna
		//    terza citta' e' piu' vicina a tutte e due): niente strade che scavalcano una citta', e il pianeta e' tutto
		//    collegato. Chi ha una sola strada ne prende una seconda (la citta' piu' vicina), per avere sempre due fronti.
		//  - CITTA' DI SBARCO: su ogni pianeta le 1-2 citta' piu' piccole (non le capitali): poca contraerea, ci si
		//    sbarca dallo spazio.
		//  - PONTI ORBITALI: le citta' di sbarco di due pianeti vicini d'orbita sono collegate. Cosi' il corridoio passa
		//    da un pianeta all'altro, un'orbita alla volta.
		// ------------------------------------------------------------------
		float WrapAxis(float D)
		{
			const float T = PlanetTile * VS;
			D = FMath::Fmod(D + T * 0.5f, T);
			if (D < 0.f) { D += T; }
			return D - T * 0.5f;
		}

		void BuildCorridors(FLayout& L)
		{
			auto Dist = [&L](int32 A, int32 B) { return WrapDist2D(L.Cities[A].Center(), L.Cities[B].Center()); };
			for (int32 Pl = 0; Pl < L.PlanetCities.Num(); ++Pl)
			{
				const TArray<int32>& Cs = L.PlanetCities[Pl];
				for (int32 i = 0; i < Cs.Num(); ++i)
				for (int32 j = i + 1; j < Cs.Num(); ++j)
				{
					const float Dab = Dist(Cs[i], Cs[j]);
					bool bBlocked = false;
					for (int32 k = 0; k < Cs.Num() && !bBlocked; ++k)
					{
						if (k == i || k == j) { continue; }
						bBlocked = FMath::Max(Dist(Cs[i], Cs[k]), Dist(Cs[j], Cs[k])) < Dab;
					}
					if (!bBlocked) { L.Cities[Cs[i]].Roads.AddUnique(Cs[j]); L.Cities[Cs[j]].Roads.AddUnique(Cs[i]); }
				}
				if (Cs.Num() >= 3)
				{
					for (int32 i = 0; i < Cs.Num(); ++i)
					{
						FCityInfo& CI = L.Cities[Cs[i]];
						if (CI.Roads.Num() >= 2) { continue; }
						int32 Best = -1;
						float BestD = TNumericLimits<float>::Max();
						for (int32 j = 0; j < Cs.Num(); ++j)
						{
							if (j == i || CI.Roads.Contains(Cs[j])) { continue; }
							const float D = Dist(Cs[i], Cs[j]);
							if (D < BestD) { BestD = D; Best = Cs[j]; }
						}
						if (Best >= 0) { CI.Roads.AddUnique(Best); L.Cities[Best].Roads.AddUnique(Cs[i]); }
					}
				}
				// le citta' di sbarco: le piu' piccole (le capitali mai), a parita' decide il seme
				TArray<int32> Cand;
				for (int32 c : Cs) { if (L.Cities[c].City.Capital >= 3) { Cand.Add(c); } }
				Cand.Sort([&L](int32 A, int32 B)
				{
					const float RA = L.Cities[A].City.Radius + Hash01(L.Cities[A].City.Seed * 31u + 3u) * 40.f;
					const float RB = L.Cities[B].City.Radius + Hash01(L.Cities[B].City.Seed * 31u + 3u) * 40.f;
					return RA < RB;
				});
				const int32 Want = FMath::Min(Cand.Num(), Cs.Num() >= 6 ? 2 : 1);
				for (int32 k = 0; k < Want; ++k) { L.Cities[Cand[k]].bLanding = true; }
				if (Want == 0 && Cs.Num() > 0) { L.Cities[Cs.Last()].bLanding = true; }
			}
			// i ponti orbitali: i pianeti in ordine d'orbita, ogni pianeta col precedente e col seguente
			TArray<int32> Order;
			for (int32 Pl = 0; Pl < L.PlanetCities.Num(); ++Pl) { Order.Add(Pl); }
			Order.Sort([](int32 A, int32 B) { return Planet(A).OrbitRadius < Planet(B).OrbitRadius; });
			for (int32 k = 0; k + 1 < Order.Num(); ++k)
			{
				for (int32 a : L.PlanetCities[Order[k]])
				{
					if (!L.Cities[a].bLanding) { continue; }
					for (int32 b : L.PlanetCities[Order[k + 1]])
					{
						if (!L.Cities[b].bLanding) { continue; }
						L.Cities[a].Sky.AddUnique(b);
						L.Cities[b].Sky.AddUnique(a);
					}
				}
			}
			int32 NRoads = 0, NSky = 0, NLand = 0;
			for (const FCityInfo& CI : L.Cities) { NRoads += CI.Roads.Num(); NSky += CI.Sky.Num(); NLand += CI.bLanding ? 1 : 0; }
			UE_LOG(LogTemp, Display, TEXT("EyeConquest: corridoi: %d strade, %d ponti orbitali, %d citta' di sbarco"), NRoads / 2, NSky / 2, NLand);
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
		return BarracksFeet() + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * (Half + 260.f) + FVector(0.f, 0.f, 2.f);
	}

	bool FPoint::Contains(const FVector& At) const
	{
		const FVector D = At - BarracksFeet();
		return FMath::Abs(D.X) < Half && FMath::Abs(D.Y) < Half && D.Z > -1300.f && D.Z < 2600.f;   // (Claude di Manu) anche nel cratere: le bombe scavano, e chi ci stava dentro non contava piu'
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
				for (int32 p = CI.FirstPoint; p < L->Points.Num(); ++p) { L->Points[p].Half = EyeBase::RectOf(EyeBase::SizeFor(L->Points[p].Kind, C.Radius)); }
				L->Cities.Add(CI);
				L->PlanetCities[Pl].Add(CityIdx);
			}
		}
		BuildCorridors(*L);
		AssignBonuses(*L);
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

	// (Claude di Manu) lo scudo e il cuore: 1..100 la vita, 0 giu', 101..199 giu' e in riparazione
	static int32 LifeOf(const TArray<uint8>* A, int32 Point) { return A && A->IsValidIndex(Point) ? (int32)(*A)[Point] : 100; }
	int32 ShieldHP(const UObject* Ctx, int32 Point) { const FEyeNetConquest* S = State(Ctx); const int32 G = LifeOf(S ? &S->Generators : nullptr, Point); return G <= 100 ? G : 0; }
	int32 ShieldRepair(const UObject* Ctx, int32 Point) { const FEyeNetConquest* S = State(Ctx); const int32 G = LifeOf(S ? &S->Generators : nullptr, Point); return G > 100 ? G - 100 : 0; }
	int32 HeartHP(const UObject* Ctx, int32 Point) { const FEyeNetConquest* S = State(Ctx); const int32 G = LifeOf(S ? &S->Hearts : nullptr, Point); return G <= 100 ? G : 0; }
	int32 HeartRepair(const UObject* Ctx, int32 Point) { const FEyeNetConquest* S = State(Ctx); const int32 G = LifeOf(S ? &S->Hearts : nullptr, Point); return G > 100 ? G - 100 : 0; }

	bool HasFlak(const FLayout& L, int32 Point)
	{
		if (!L.Points.IsValidIndex(Point)) { return false; }
		const FPoint& Pt = L.Points[Point];
		return !L.Cities[Pt.City].bLanding || Pt.Kind == EPointKind::Government;
	}

	int32 FlakHP(const UObject* Ctx, int32 Point)
	{
		const FLayout* L = Get(Ctx);
		if (!L || !HasFlak(*L, Point) || BarracksHP(Ctx, Point) <= 0) { return 0; }
		const FEyeNetConquest* S = State(Ctx);
		return (S && S->Flaks.IsValidIndex(Point)) ? (int32)S->Flaks[Point] : 100;
	}

	int32 FlakAgainst(const UObject* Ctx, int32 City, int32 Side)
	{
		const FLayout* L = Get(Ctx);
		if (!L || !L->Cities.IsValidIndex(City)) { return 0; }
		const FCityInfo& CI = L->Cities[City];
		int32 N = 0;
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { N += (PointOwner(Ctx, p) != Side && FlakHP(Ctx, p) > 0 && !AEyeFieldProps::PowerCut(Ctx, L->Points[p].BarracksFeet(), PointOwner(Ctx, p))) ? 1 : 0; }
		return N;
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

	// ----------------------------------------------------------------------
	// (Claude di Manu) LA GUERRA A CORRIDOIO
	// ----------------------------------------------------------------------
	FVector WrapDelta(const FVector& A, const FVector& B)
	{
		return FVector(WrapAxis(B.X - A.X), WrapAxis(B.Y - A.Y), B.Z - A.Z);
	}

	float WrapDist2D(const FVector& A, const FVector& B)
	{
		const FVector D = WrapDelta(A, B);
		return FMath::Sqrt(D.X * D.X + D.Y * D.Y);
	}

	bool AreLinked(const FLayout& L, int32 A, int32 B)
	{
		if (!L.Cities.IsValidIndex(A) || !L.Cities.IsValidIndex(B)) { return false; }
		return L.Cities[A].Roads.Contains(B) || L.Cities[A].Sky.Contains(B);
	}

	bool IsFriendly(const UObject* Ctx, int32 City, int32 Side)
	{
		if (Side < 0 || Side > 2) { return false; }
		return CityGovernor(Ctx, City) == Side || CityOwner(Ctx, City) == Side;
	}

	bool IsFrontier(const UObject* Ctx, int32 City, int32 Side)
	{
		const FLayout* L = Get(Ctx);
		if (!L || !L->Cities.IsValidIndex(City) || Side < 0 || Side > 2 || IsFriendly(Ctx, City, Side)) { return false; }
		const FCityInfo& CI = L->Cities[City];
		// (una citta' accerchiata non apre strade)
		for (int32 o : CI.Roads) { if (IsFriendly(Ctx, o, Side) && !IsCut(Ctx, o)) { return true; } }
		for (int32 o : CI.Sky) { if (IsFriendly(Ctx, o, Side) && !IsCut(Ctx, o)) { return true; } }
		// una fazione senza piu' nessuna citta': la sua flotta puo' ancora sbarcare sul pianeta di casa
		if (CI.bLanding && CI.Planet == HomePlanet(Side))
		{
			for (int32 c = 0; c < L->Cities.Num(); ++c) { if (IsFriendly(Ctx, c, Side)) { return false; } }
			return true;
		}
		return false;
	}

	int32 ZoneAt(const UObject* Ctx, const FVector& At)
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
			if (At.Z - CI.Center().Z > 60000.f) { continue; }   // in volo alto (nello spazio) non si e' in nessuna zona
			// la distanza dal bordo delle case: le citta' grandi hanno una zona piu' grande
			const float D = WrapDist2D(CI.Center(), At) - CI.Radius() * 0.5f;
			if (D < BestD) { BestD = D; Best = C; }
		}
		return Best;
	}

	bool FrontAt(const FLayout& L, int32 City, int32 Other, FVector& OutAt, FVector& OutDir)
	{
		if (!L.Cities.IsValidIndex(City) || !L.Cities.IsValidIndex(Other) || !L.Cities[City].Roads.Contains(Other)) { return false; }
		const FCityInfo& A = L.Cities[City];
		const FVector D = WrapDelta(A.Center(), L.Cities[Other].Center());
		OutDir = D.GetSafeNormal2D();
		const float Gap = D.Size2D();
		const float Edge = FMath::Min(A.Radius() + 9000.f, Gap * 0.45f);
		OutAt = A.Center() + OutDir * Edge;
		OutAt.Z = 0.f;
		return true;
	}

	bool CanCallHelp(const UObject* Ctx, const FVector& At, int32 Side, FString* Why)
	{
		const FLayout* L = Get(Ctx);
		if (!L || !IsRunning(Ctx)) { return true; }   // senza la guerra (prove, menu) niente regola
		static const bool bFree = FParse::Param(FCommandLine::Get(), TEXT("EyeSenzaCorridoio"));
		if (bFree) { return true; }
		const int32 Z = ZoneAt(Ctx, At);
		// (Claude di Simo) nella Conquista il corridoio non c'e': gli aiuti arrivano dappertutto nella citta' del fronte
		if (const FEyeNetFrontline* Fr = EyeFrontline::State(Ctx))
		{
			// (Claude di Manu, regola di Manu) gli aiuti partono dalla CASA BASE: serve un incrociatore a terra (o la citta' dev'essere vostra)
			if (Z >= 0 && CityGovernor(Ctx, Z) == Side) { return true; }
			const int32 C = EyeFrontline::CityFor(Ctx, At);
			bool bNear = Z >= 0 && Z == C;
			for (int32 k = 0; k < 2 && !bNear; ++k) { const FEyeNetBase* B = EyeFrontline::BaseIn(Ctx, C, Side, k); bNear = B && FVector::Dist2D(B->At, At) < 40000.f; }
			if (bNear && EyeFrontline::BaseUp(Ctx, C, Side)) { return true; }
			if (Why) { *Why = bNear || Z == Fr->City ? TEXT("PRIMA FATE ATTERRARE L'INCROCIATORE: E' LA CASA BASE DA CUI PARTONO GLI AIUTI") : TEXT("GLI AIUTI ARRIVANO SOLO AL FRONTE, O DOVE C'E' UN VOSTRO INCROCIATORE A TERRA"); }
			return false;
		}
		if (Z < 0)
		{
			if (Why) { *Why = TEXT("QUI NON SEI IN NESSUNA ZONA DELLA GUERRA: NON PUOI CHIAMARE NESSUNO"); }
			return false;
		}
		if (IsCut(Ctx, Z) && IsFriendly(Ctx, Z, Side))
		{
			if (Why) { *Why = FString::Printf(TEXT("%s E' ACCERCHIATA: NIENTE AIUTI FINCHE' NON RIAPRITE LA STRADA VERSO LE VOSTRE CITTA'"), *L->Cities[Z].Name); }
			return false;
		}
		if (InCorridor(Ctx, Z, Side)) { return true; }
		if (Why)
		{
			// il consiglio: la citta' del corridoio piu' vicina da prendere (accanto a una vostra)
			int32 Hint = -1;
			float HintD = TNumericLimits<float>::Max();
			for (int32 c : L->PlanetCities[L->Cities[Z].Planet])
			{
				if (!IsFrontier(Ctx, c, Side)) { continue; }
				const float D = WrapDist2D(L->Cities[c].Center(), L->Cities[Z].Center());
				if (D < HintD) { HintD = D; Hint = c; }
			}
			*Why = Hint >= 0
				? FString::Printf(TEXT("FUORI DAL CORRIDOIO (%s): NIENTE AIUTI. PRIMA PRENDETE %s, LA CITTA' ACCANTO ALLE VOSTRE"), *L->Cities[Z].Name, *L->Cities[Hint].Name)
				: FString::Printf(TEXT("FUORI DAL CORRIDOIO (%s): NIENTE AIUTI. SU QUESTO PIANETA SI ENTRA DALLE CITTA' DI SBARCO"), *L->Cities[Z].Name);
		}
		return false;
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
