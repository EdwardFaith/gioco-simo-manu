// EYE IN THE SKY - TERRA: (Claude di Manu) LA CITTA' INFINITA (generatore, funzioni pure).
//
// Ogni pianeta e' UNA citta' sola, gia' distrutta, costruita da una civilta' (CityStyle):
//  - ROSSI (Seguaci dell'Occhio): cemento spaccato, ferri d'armatura, neon, schermi rotti, cavi, cavalcavia spezzati;
//  - ORO (Fedeli): guglie di marmo spezzate, costole d'oro, anelli caduti, ponti ad arco, alberi dorati;
//  - VERDI (Fnord): torri d'ossa a vertebre, ponti e fili di ragnatela, bozzoli, uova che brillano.
// Le citta' da conquistare (WarCities) sono i suoi DISTRETTI: stanno sulla stessa griglia di strade e usano gli stessi
// palazzi (StampBuildingColumn). Fra un distretto e l'altro riempie tutto SprawlLot: lotti da 64 voxel.
// Dove la citta' e' CROLLATA (FColumnSample::Collapsed) dune, neve e boschi la coprono; sott'acqua ci sono i quartieri affondati.
#include "Terra/EyeDeepCity.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraStamp.h"
#include "Terra/EyeUnderground.h"
#include "Misc/ScopeRWLock.h"

namespace EyeTown { void StampPalaces(const EyeTerra::FGenerator& Gen, EyeTerra::FStamp& St); }   // (Claude delle costruzioni) Terra/EyeTownPalace.cpp

namespace EyeTerra
{
	namespace
	{
		constexpr int32 LP = FGenerator::LotPitch;
		constexpr int32 SW = FGenerator::StreetWidth;
		constexpr int32 TallFrom = TowerFrom;   // sotto: padiglioni (oro) e cupole (verdi)

		FORCEINLINE float N2(float X, float Y) { return FMath::PerlinNoise2D(FVector2D(X, Y)); }
		FORCEINLINE float N3(float X, float Y, float Z) { return FMath::PerlinNoise3D(FVector(X, Y, Z)); }
		FORCEINLINE uint8& At(uint8* Col, int32 Z) { return Col[FMath::Clamp(Z, 1, WorldHeight - 1) * ChunkSize * ChunkSize]; }

		/** Di che cosa sono fatti i palazzi di ogni pianeta, oltre alla materia della civilta' (M = 0..1 a caso). */
		uint8 PlanetWall(int32 Pl, float M)
		{
			switch (Pl)
			{
			case 1: case 10: return (M < 0.45f) ? RustMetal : (M < 0.8f ? Brick : Concrete);         // Ruggine, Forgia
			case 2: return (M < 0.5f) ? PaleCap : BoneWall;                                          // Gran Banda
			case 3: return (M < 0.5f) ? MarbleGold : TileWhite;                                      // Corona (prima: cemento e mattoni, come Terra)
			case 13: return (M < 0.5f) ? Bone : (M < 0.75f ? Scorched : BoneWall);                   // Cineraria
			case 4: case 14: return (M < 0.5f) ? Ice : TileWhite;                                    // Gelo, Aurora
			case 5: return (M < 0.5f) ? ConcreteDark : BoneWall;                                     // Velo
			case 6: return (M < 0.5f) ? ConcreteDark : (M < 0.8f ? RustMetal : Concrete);            // Brace
			case 7: return (M < 0.5f) ? Bark : BoneWall;                                             // Selva
			case 8: return (M < 0.4f) ? FleshDark : BoneWall;                                        // Ossario
			case 9: return (M < 0.5f) ? Hull : TileWhite;                                            // Abisso
			case 11: return (M < 0.5f) ? FusedGlass : Tile;                                          // Miraggio
			case 12: return (M < 0.5f) ? Cladding : (M < 0.8f ? Hull : ConcreteDark);                // Tempesta
			default: return (M < 0.6f) ? Concrete : (M < 0.85f ? ConcreteDark : Brick);
			}
		}

		// ORO: la guglia. Meta' lato a quella quota (la base si allarga, la cima si stringe)
		FORCEINLINE float SpireHalf(float Hb, float Z, float H)
		{
			const float T = FMath::Clamp(Z / FMath::Max(H, 1.f), 0.f, 1.f);
			const float Foot = FMath::Max(0.f, 1.f - Z / 14.f);
			return FMath::Max(2.2f, Hb * (0.74f - 0.54f * FMath::Pow(T, 1.2f) + 0.26f * Foot * Foot));
		}
		// VERDI: la torre d'ossa (vertebre una sull'altra)
		FORCEINLINE float BoneRadius(float Hb, float Z, float H)
		{
			const int32 K = Mod((int32)Z, 11);
			const float Flare = (K < 4) ? (2.2f - 0.6f * K) : (K > 8 ? 0.7f * (K - 8) : 0.f);
			return FMath::Min(Hb, Hb * (0.46f + 0.5f * FMath::Exp(-Z / (0.2f * H + 4.f))) + Flare);
		}

		/** Quanto e' largo il palazzo a quella quota (mezza larghezza, dal centro): per attaccarci ponti e fili. */
		float HalfAt(const FBuilding& B, int32 Zr)
		{
			const float Hb = FMath::Min(B.Max.X - B.Min.X, B.Max.Y - B.Min.Y) * 0.5f + 0.5f;
			if (B.Style == 1 && B.Height >= TallFrom) { return SpireHalf(Hb, Zr, B.Height); }
			if (B.Style == 2 && B.Height >= TallFrom) { return BoneRadius(Hb, Zr, B.Height); }
			return Hb;
		}
	}

	float TowerHalf(const FBuilding& B, int32 Zr) { return HalfAt(B, Zr); }

	uint8 CityStyle(int32 Pl)
	{
		if (IsMoon(Pl)) { return CityStyle(MoonParent(Pl)); }
		switch (Pl)
		{
		case 3: case 4: case 9: case 11: case 14: return 1;   // Corona, Gelo, Abisso, Miraggio, Aurora
		case 2: case 5: case 7: case 8: case 13: return 2;    // Gran Banda, Velo, Selva, Ossario, Cineraria
		case 0: case 1: case 6: case 10: case 12: return 0;   // Terra, Ruggine, Brace, Forgia, Tempesta
		default: return (uint8)(Hash(Pl, 3, 0xC171u) % 3u);
		}
	}

	// ------------------------------------------------------------------
	// Le rovine
	// ------------------------------------------------------------------
	float FRuin::Keep(float X, float Y, float Z) const
	{
		float K = 1000.f;
		for (int32 i = 0; i < Num; ++i)
		{
			const FBite& B = Bites[i];
			const FVector3f D(X - B.C.X, Y - B.C.Y, Z - B.C.Z);
			float V;
			if (B.Type == 0) { V = -(D.X * B.E.X + D.Y * B.E.Y + D.Z * B.E.Z); }                                                    // piano: E = normale in su
			else if (B.Type == 1) { V = FMath::Max3(FMath::Abs(D.X) - B.E.X, FMath::Abs(D.Y) - B.E.Y, FMath::Abs(D.Z) - B.E.Z); }   // scatola: E = mezzi lati
			else { V = D.Size() - B.E.X; }                                                                                          // sfera: E.X = raggio
			K = FMath::Min(K, V);
		}
		if (K < 7.f && K > -7.f) { K += N3(X / 3.7f, Y / 3.7f, Z / 4.3f) * 3.2f; }   // il taglio e' frastagliato
		return K;
	}

	FRuin MakeRuin(const FBuilding& B)
	{
		FRuin R;
		const float Ru = B.Ruin;
		if (!B.bValid || Ru <= 0.02f) { return R; }
		FRng Rn(B.Seed * 31u + 7u);
		const float W = B.Max.X - B.Min.X + 1, L = B.Max.Y - B.Min.Y + 1, H = B.Height, G = B.Ground;
		const FVector2f C(B.Min.X + W * 0.5f, B.Min.Y + L * 0.5f);
		auto Bite = [&R](uint8 T, const FVector3f& P, const FVector3f& E)
		{
			if (R.Num < 7) { FRuin::FBite& Q = R.Bites[R.Num++]; Q.Type = T; Q.C = P; Q.E = E; }
		};
		auto Mound = [&R](float X, float Y, float Rad, float Hm) { if (R.NumMounds < 4) { R.Mounds[R.NumMounds++] = FVector4f(X, Y, Rad, Hm); } };
		if (Ru > 0.86f)
		{
			// venuto giu' quasi tutto: un moncone storto in mezzo al suo mucchio
			const float A = Rn.R(0.f, 2.f * PI), T = Rn.R(0.45f, 0.85f);
			Bite(0, FVector3f(C.X, C.Y, G + FMath::Clamp(H * Rn.R(0.08f, 0.2f), 4.f, 16.f)), FVector3f(FMath::Cos(A) * FMath::Sin(T), FMath::Sin(A) * FMath::Sin(T), FMath::Cos(T)));
			Mound(C.X, C.Y, FMath::Max(W, L) * 0.62f, FMath::Clamp(4.f + H * 0.09f, 5.f, 15.f));
			Mound(C.X + FMath::Cos(A) * W * 0.5f, C.Y + FMath::Sin(A) * L * 0.5f, 13.f, 5.f);
			return R;
		}
		if (Ru > 0.5f)
		{
			// SPEZZATO A META': un piano inclinato, il resto e' caduto da quella parte
			const float A = Rn.R(0.f, 2.f * PI), T = Rn.R(0.35f, 0.95f);
			const float Zc = G + H * FMath::Clamp(1.05f - Ru * Rn.R(0.65f, 1.05f), 0.22f, 0.85f);
			Bite(0, FVector3f(C.X, C.Y, Zc), FVector3f(FMath::Cos(A) * FMath::Sin(T), FMath::Sin(A) * FMath::Sin(T), FMath::Cos(T)));
			Mound(C.X + FMath::Cos(A) * (W * 0.5f + 1.f), C.Y + FMath::Sin(A) * (L * 0.5f + 1.f), Rn.R(11.f, 17.f), Rn.R(4.f, 8.f));
		}
		if (Ru > 0.22f)
		{
			// UN ANGOLO o UNA FACCIATA APERTA: si vedono i piani uno sull'altro
			const float SX = Rn.F() < 0.5f ? -1.f : 1.f, SY = Rn.F() < 0.5f ? -1.f : 1.f;
			if (Rn.F() < 0.55f)
			{
				const float Z0 = G + H * Rn.R(0.12f, 0.5f), Z1 = G + H * 1.2f;
				const FVector3f P(C.X + SX * W * 0.5f, C.Y + SY * L * 0.5f, (Z0 + Z1) * 0.5f);
				Bite(1, P, FVector3f(W * Rn.R(0.3f, 0.6f), L * Rn.R(0.3f, 0.6f), (Z1 - Z0) * 0.5f));
				Mound(P.X + SX * 2.f, P.Y + SY * 2.f, Rn.R(9.f, 14.f), Rn.R(3.f, 7.f));
			}
			else
			{
				const bool bX = Rn.F() < 0.5f;
				const float Z0 = G + Rn.R(6.f, FMath::Max(8.f, H * 0.35f)), Z1 = FMath::Max(Z0 + 6.f, G + H * Rn.R(0.55f, 1.15f));
				const FVector3f P(bX ? C.X + SX * W * 0.5f : C.X + Rn.R(-0.2f, 0.2f) * W, bX ? C.Y + Rn.R(-0.2f, 0.2f) * L : C.Y + SY * L * 0.5f, (Z0 + Z1) * 0.5f);
				Bite(1, P, FVector3f(bX ? Rn.R(5.f, 10.f) : W * Rn.R(0.25f, 0.45f), bX ? L * Rn.R(0.25f, 0.45f) : Rn.R(5.f, 10.f), (Z1 - Z0) * 0.5f));
				Mound(P.X + (bX ? SX * 3.f : 0.f), P.Y + (bX ? 0.f : SY * 3.f), Rn.R(8.f, 13.f), Rn.R(3.f, 6.f));
			}
		}
		// le cannonate
		const int32 Shots = (int32)(0.6f + Ru * 3.4f);
		for (int32 i = 0; i < Shots; ++i)
		{
			const bool bX = Rn.F() < 0.5f;
			Bite(2, FVector3f(bX ? (Rn.F() < 0.5f ? B.Min.X : B.Max.X) : Rn.R(B.Min.X, B.Max.X), bX ? Rn.R(B.Min.Y, B.Max.Y) : (Rn.F() < 0.5f ? B.Min.Y : B.Max.Y), G + Rn.R(5.f, H * 0.9f)),
				FVector3f(Rn.R(2.5f, 7.f), 0.f, 0.f));
		}
		return R;
	}

	// ------------------------------------------------------------------
	// I palazzi, una colonna per volta
	// ------------------------------------------------------------------
	// (Claude di Simo) LA SCALA A CHIOCCIOLA delle torri (Fl = altezza del piano): un giro per piano attorno alla colonna,
	// il solaio aperto sopra la meta' alta del giro.
	static void SpiralStair(uint8& T, bool& bSlab, float SDx, float SDy, int32 Zr, int32 Fl, uint8 Mat)
	{
		const float Rs = FMath::Sqrt(SDx * SDx + SDy * SDy);
		if (Rs < 2.2f || Rs >= 4.6f || Zr < 0) { return; }
		const float A = FMath::Atan2(SDy, SDx) / (2.f * PI) + 0.5f;
		const int32 Kf = Zr % Fl;
		if (Kf == 0) { if (Zr > 0 && A > 0.4f) { T = 0; bSlab = false; } return; }
		const int32 S = FMath::Min((int32)(A * (Fl - 1)), Fl - 2);
		if (Kf == S + 1) { T = Mat; }
	}

	void StampBuildingColumn(uint8* Col, const FBuilding& B, const FRuin& R, int32 X, int32 Y, uint32 Seed, bool bAlive, uint8 Accent)
	{
		const int32 RX = X - B.Min.X, RY = Y - B.Min.Y, W = B.Max.X - B.Min.X + 1, L = B.Max.Y - B.Min.Y + 1, H = B.Height;
		const uint32 Bs = B.Seed;
		const uint8 Style = B.Style;
		const bool bTall = H >= TallFrom;

		// cose uguali per tutta la colonna
		const float Hb = FMath::Min(W, L) * 0.5f;
		const float Dx = X + 0.5f - (B.Min.X + W * 0.5f), Dy = Y + 0.5f - (B.Min.Y + L * 0.5f);
		const float Ax = FMath::Abs(Dx), Ay = FMath::Abs(Dy);
		const float Oct = FMath::Max3(Ax, Ay, (Ax + Ay) * 0.76f), Near = FMath::Min(Ax, Ay);
		const float Rr = FMath::Sqrt(Dx * Dx + Dy * Dy);
		const float Turn = (Style == 2) ? (FMath::Atan2(Dy, Dx) / (2.f * PI) + 0.5f) : 0.f;
		const uint8 OwnWall = (bAlive || (Bs >> 5) % 3u == 0u) ? B.Wall : (Style == 1 ? (uint8)(B.Ruin < 0.35f ? Marble : MarbleOld) : (uint8)BoneWall);
		const uint8 Main = Style == 0 ? B.Wall : OwnWall;
		const bool bLitHouse = bAlive || Hash01(Bs * 41u) < 0.3f;

		// rossi: il ritmo della facciata
		const bool bWall = RX == 0 || RY == 0 || RX == W - 1 || RY == L - 1;
		const bool bSideX = RX == 0 || RX == W - 1;
		const int32 Along = bSideX ? RY : RX;
		const bool bCorner = bSideX && (RY == 0 || RY == L - 1);
		const bool bPillar = (RX % 8 == 4) && (RY % 8 == 4);
		const bool bCore = FMath::Abs(RX - W / 2) <= 3 && FMath::Abs(RY - L / 2) <= 3 && (FMath::Abs(RX - W / 2) == 3 || FMath::Abs(RY - L / 2) == 3);
		const int32 Facade = (int32)(Bs % 4u);
		const bool bInset = Facade == 3 && W > 20 && L > 20;   // balconi: il muro sta due voxel indietro
		const bool bIn = RX >= 2 && RY >= 2 && RX <= W - 3 && RY <= L - 3;
		const bool bInWall = bIn && (RX == 2 || RY == 2 || RX == W - 3 || RY == L - 3);

		const uint32 ColH = Hash(X, Y, Bs);
		const bool bBar = (Bs & 64u) ? Mod(X, 4) == 0 : Mod(Y, 4) == 0;   // i ferri escono tutti dalla stessa parte

		for (int32 Zr = -4; Zr < H; ++Zr)
		{
			const int32 Z = B.Ground + Zr;
			if (Z < 2) { continue; }
			if (Z >= WorldHeight - 1) { break; }
			uint8 T = 0;
			bool bSlab = false, bBone = false;   // solaio; colonna o muro portante (dentro ha i ferri)
			if (Style == 0)
			{
				if (Zr < 0) { T = (bWall || bPillar || bCore) ? ConcreteDark : 0; }
				else
				{
					const int32 K = Zr % 7;
					if (K == 0 && Zr > 0) { T = bWall ? ConcreteDark : Concrete; bSlab = true; }
					else if (bInset ? bInWall : bWall)
					{
						const int32 Al = bInset ? (RX == 2 || RX == W - 3 ? RY : RX) : Along;
						bool bOpen = false;
						uint8 Frame = B.Wall;
						if (Zr <= 5)
						{
							// piano terra: vetrine, saracinesche
							const int32 Bay = Al / 8, In = Al % 8;
							bOpen = In >= 2 && In <= 6 && Zr >= (In == 4 ? 0 : 1) && Zr <= 4;
							if (bOpen && !bAlive && Hash01(Hash(Bay, bSideX ? 1 : 2, Bs)) < 0.45f) { bOpen = false; Frame = ScrapWall; }
						}
						else if (Facade == 0) { bOpen = K >= 3 && K <= 5 && Al % 9 != 0; }                       // finestre a nastro
						else if (Facade == 1) { bOpen = K >= 2 && K <= 4 && (Al % 5 == 2 || Al % 5 == 3); }      // finestre a quadretti
						else if (Facade == 2) { bOpen = Al % 6 != 0; Frame = Steel; }                            // facciata di vetro
						else { bOpen = K >= 1 && K <= 4 && Al % 7 >= 2 && Al % 7 <= 5; }                         // porte-finestre dei balconi
						if (bCorner) { bOpen = false; }
						if (bOpen)
						{
							const uint32 Wh = Hash3(Al / (Facade == 0 ? 3 : 2) + (bSideX ? 900 : 0), RX < 3 || RY < 3 ? 1 : 2, Zr / 7, Bs);
							const float Lit = Hash01(Wh);
							if (Zr <= 5) { T = (Lit < 0.15f && Al % 8 != 4) ? GlassDark : 0; }   // le vetrine sono sfondate: ci si entra
							else if (bAlive) { T = (Lit < 0.3f) ? WindowLit : GlassDark; }
							else if (Lit < 0.02f && bLitHouse) { T = WindowLit; }
							else if (Lit < (Facade == 2 ? 0.6f : 0.22f)) { T = (Hash01(Hash3(X, Y, Z, Bs)) < 0.75f) ? GlassDark : 0; }
						}
						else
						{
							T = Frame;
							bBone = true;
							if (bAlive && Along % 8 == 4) { T = Vein; }   // (Claude di Simo) la capitale rossa: carne con le vene. (Claude di Manu) che salgono dritte lungo il palazzo: a macchie erano scalini
							// (Claude di Manu) la muffa e il fumo li disegna il materiale (i segni del tempo): a blocchi facevano una scacchiera
						}
					}
					else if (bInset && bWall) { T = (K == 1 && Zr > 7 && (Along % 2)) ? Rail : 0; }               // la ringhiera
					else if (bPillar || bCore) { T = ConcreteDark; bBone = true; if (bCore && K >= 1 && K <= 4 && RX == W / 2) { T = 0; } }
					// (Claude di Simo) GLI INTERNI (ordini di Manu, punto 6): una scala in un angolo che sale piano per piano
					// (le rampe vanno avanti e indietro), le stanze con le porte, gli uffici con le scrivanie e gli schermi
					if (Zr >= 0 && bIn && !bWall && !(bInset && bInWall) && W >= 18 && L >= 18 && Zr < H - 1 && !bPillar && !bCore)
					{
						const int32 Fi = Zr / 7, Sx = RX - 4, Sy = RY - 3;
						const bool bStairRow = Sy >= 0 && Sy < 2;
						if (bStairRow && Sx >= -1 && Sx <= 7)
						{
							if (K == 0)
							{
								// il buco nel solaio sopra la rampa del piano di sotto
								const bool bHole = Fi >= 1 && ((Fi - 1) % 2 == 0 ? (Sx >= 0 && Sx <= 5) : (Sx >= 1 && Sx <= 6));
								if (bHole) { T = 0; bSlab = false; }
							}
							else
							{
								const int32 Step = (Fi % 2 == 0) ? Sx + 1 : 6 - Sx;   // l'altezza del gradino in questa colonna
								T = (Sx >= 0 && Sx <= 5 && Fi % 2 == 0 && K == Step) || (Sx >= 1 && Sx <= 6 && Fi % 2 == 1 && K == Step) ? Concrete : 0;
							}
						}
						else if (K >= 1 && !(RY >= 2 && RY <= 5 && RX <= 12))
						{
							const int32 Ra = Mod(RX - 8, 12), Rb = Mod(RY - 8, 12);
							const bool bPart = (Ra == 0 || Rb == 0) && RX > 3 && RY > 3 && RX < W - 4 && RY < L - 4;
							const bool bDoor = K <= 4 && ((Ra == 0 && (Rb == 5 || Rb == 6)) || (Rb == 0 && (Ra == 5 || Ra == 6)));
							if (bPart && !bDoor) { if (!T) { T = (Hash01(Hash3(X, Y, Fi, Bs ^ 0xD00Du)) < 0.12f) ? Brick : Concrete; } }
							else if (!T && !bPart)
							{
								const uint32 Hr = Hash3(FloorDiv(RX - 8, 12), FloorDiv(RY - 8, 12), Fi, Bs ^ 0x0FF1u);
								const bool bDeskA = (Ra == 3 || Ra == 4 || Ra == 8 || Ra == 9), bDeskB = (Rb >= 3 && Rb <= 4) || (Rb >= 8 && Rb <= 9);
								// Laboratori e sale radio. Corridoi centrali e vani scala restano liberi.
								if (K==6 && bLitHouse && (Ra==3 || Ra==9) && Rb>=4 && Rb<=7) { T=LampShade; }
								else if (Hash01(Hr)>=0.68f && Hash01(Hr)<0.84f && (Ra==2 || Ra==9) && Rb>=2 && Rb<=4)
								{
									if (K==1) { T=Steel; }
									else if (K==2) { T=Rb==2 ? Electronics : Sofa; }
									else if (K==3 && Rb==2) { T=bLitHouse ? ScreenBlue : GlassDark; }
								}
								else if (Hash01(Hr)>=0.84f && Ra==1 && Rb>=7 && Rb<=10 && K<=5)
								{
									T=K==1 || K==5 ? Steel : (Rb==8 && K==3 && bLitHouse ? NeonRed : Electronics);
								}
								else if (Hash01(Hr) < 0.5f && bDeskA && bDeskB)
								{
									// UFFICIO: le scrivanie, sopra uno schermo (acceso se nel palazzo c'e' ancora corrente)
									if (K == 1) { T = Plank; }
									else if (K == 2 && (Ra == 3 || Ra == 8) && (Rb == 4 || Rb == 9)) { T = bLitHouse ? ScreenBlue : GlassDark; }
								}
								else if (Hash01(Hr) >= 0.5f && Hash01(Hr) < 0.68f && (Ra == 1 || Ra == 2) && Rb % 2 == 1 && K <= 2)
								{
									T = (Hash01(Hr * 7u + Rb) < 0.2f) ? CrateMil : Crate;   // MAGAZZINO: casse lungo il muro
								}
							}
						}
					}
					if (bAlive && Zr == H - 1 && bWall) { T = Accent; }
					// (Claude di Simo) LA CAPITALE ROSSA: un occhio gigante su ogni facciata, in alto (palpebra di carne, iride rossa accesa)
					if (bAlive && bTall && bWall && !bCorner)
					{
						const float Face = (float)(bSideX ? L : W);
						const float Re = FMath::Min(11.f, Face * 0.5f - 3.f);
						const float Ed = FMath::Sqrt(FMath::Square(Along + 0.5f - Face * 0.5f) + FMath::Square((Zr - (H - 18.f)) * 1.7f));
						if (Re > 4.f && Ed < Re) { T = Ed > Re - 1.3f ? FleshRed : (Ed < Re * 0.2f ? Pupil : (Ed < Re * 0.5f ? NeonRed : EyeWhite)); }
					}
				}
			}
			else if (Style == 1)
			{
				if (Zr < 0) { T = Oct < Hb ? Main : 0; }
				else if (bTall)
				{
					// LA GUGLIA: guscio di marmo ottagonale, costole d'oro, una fessura di luce per lato, la cima divisa in due lame
					const float Hs = SpireHalf(Hb, Zr, H);
					if (Oct > Hs) { continue; }
					const float Tz = (float)Zr / H;
					const bool bShell = Oct > Hs - 1.7f || Oct > SpireHalf(Hb, Zr + 1, H);
					const int32 K = Zr % 9, K2 = Zr % 18;
					if (Tz > 0.6f && Ax < FMath::Min(1.6f, Hs * 0.35f)) { T = (bLitHouse && Ax < 0.6f && Ay < 0.6f) ? HaloGold : 0; }
					else if (bShell)
					{
						T = Main; bBone = true;
						const float Arch = 5.f - FMath::Max(0, Zr - 4) * 0.9f;
						if (Zr < 9 && Near < Arch) { T = 0; }                                                               // i portali ad arco
						else if (Zr < 11 && Near < Arch + 1.6f) { T = Gold; }
						else if (FMath::Abs(Ax - Ay) < 0.8f || Zr % 36 == 0 || (bAlive && (Zr % 12 == 0 || (Zr % 12 == 1 && Mod(X + Y, 3) == 0)))) { T = Gold; }   // (Claude di Simo) i fregi della capitale                                  // costole e cornici
						else if (Near < 0.8f && K2 >= 3 && K2 <= 14) { T = bLitHouse ? ((Hash01(Hash(Zr / 18, 5, Bs)) < 0.5f) ? HaloGold : GlassDark) : (Hash01(ColH + Zr) < 0.5f ? GlassDark : 0); }
						else if (Near > 3.f && Near < 4.4f && K >= 3 && K <= 6) { T = GlassDark; }
					}
					else if (K == 0 && Zr > 0) { T = MarbleOld; bSlab = true; }
					else if (Ax < 1.6f && Ay < 1.6f && Tz < 0.6f) { T = MarbleOld; bBone = true; }
					if (!bShell && Hs > 7.5f) { SpiralStair(T, bSlab, Dx, Dy, Zr, 9, MarbleOld); }   // (Claude di Simo) la scala a chiocciola
				}
				else
				{
					// IL PADIGLIONE: colonnato, terrazze con la cornice d'oro, il giardino sul tetto
					const int32 K = Zr % 10;
					const int32 Step = (Zr / 10) * 4;   // ogni piano un po' piu' indietro
					const int32 Ex = FMath::Min(RX, W - 1 - RX), Ey = FMath::Min(RY, L - 1 - RY);
					const int32 Ed = FMath::Min(Ex, Ey) - Step;
					if (Ed < 0) { continue; }
					if (K == 9 || Zr == H - 1) { T = (Ed == 0) ? Gold : MarbleOld; bSlab = true; }
					else if (K == 8) { T = Ed < 2 ? Main : 0; bBone = Ed < 2; }
					else if (Ed < 2) { T = (Ex % 7 < 2 && Ey % 7 < 2) ? Main : 0; bBone = true; }
					else if (Ed == 6) { const int32 Al = (Ex - Step == 6) ? RY : RX; T = (Al % 8 >= 3 && Al % 8 <= 5 && K <= 5 + (Al % 8 == 4 ? 1 : 0)) ? 0 : Main; bBone = true; }
					else if (K == 0 && Zr > 0 && Ed < 5 && Hash01(ColH) < 0.35f) { T = (Hash01(ColH * 3u) < 0.4f) ? LeafGold : Moss; }
				}
			}
			else
			{
				if (Zr < 0) { T = Rr < Hb ? Main : 0; }
				else if (bTall)
				{
					// LA TORRE D'OSSA: vertebre cave, archi ai piedi, finestre ovali, una costola a spirale, la corona di punte
					const float Rz = BoneRadius(Hb, Zr, H);
					const float Spiral = FMath::Frac(Turn * 2.f + Zr / 41.f);
					const bool bRib = Spiral < 0.09f && Zr > 8 && Zr < H - 12;
					// (Claude di Simo) LA CAPITALE VERDE: bozzoli di ragnatela attaccati alle torri, con l'uovo acceso dentro
					if (bAlive && Zr > 12 && Zr < H - 16)
					{
						const int32 Cc = FMath::FloorToInt(Turn * 7.f), Cb = Zr / 26;
						if (Hash01(Hash(Cc, Cb, Bs ^ 0xC0C0u)) < 0.45f)
						{
							const float Zc = Cb * 26.f + 13.f;
							const float Rc = FMath::Min(BoneRadius(Hb, Zc, H) + 1.5f, Hb - 3.f);
							const float Arc = (Turn * 7.f - (Cc + 0.5f)) / 7.f * 2.f * PI * FMath::Max(Rr, 1.f);
							const float Q = FMath::Square(Arc / 3.2f) + FMath::Square((Rr - Rc) / 2.6f) + FMath::Square((Zr - Zc) / 6.f);
							if (Q < 1.f) { At(Col, Z) = Q < 0.3f ? EggGlow : WebDense; continue; }
						}
					}
					if (Rr > Rz + (bRib ? 1.8f : 0.f) || Rr > Hb + 0.4f) { continue; }
					const int32 K = Zr % 11;
					const bool bShell = Rr > Rz - 2.f;
					if (bRib && Rr > Rz - 1.f) { T = BoneWall; bBone = true; }
					else if (Zr > H - 14)
					{
						// la corona: punte sempre piu' sottili
						const float Fr = FMath::Abs(FMath::Frac(Turn * 7.f) - 0.5f) * 2.f;
						T = (bShell && Fr < 0.75f * (H - Zr) / 14.f) ? Main : 0;
						bBone = true;
					}
					else if (bShell)
					{
						T = Main; bBone = true;
						if (Zr < 11)
						{
							const float Fr = FMath::Abs(FMath::Frac(Turn * 8.f) - 0.5f) * 2.f;
							if (Fr < 0.74f * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square(Zr / 11.f)))) { T = 0; }
						}
						else if (K >= 3 && K <= 9)
						{
							const float Nw = FMath::Max(5.f, FMath::RoundToFloat(2.f * PI * Hb * 0.62f / 9.f));
							const float Cell = Turn * Nw + (Zr / 11) * 0.37f;
							const float U = (FMath::Frac(Cell) - 0.5f) * 2.f, V = (K - 6.f) / 3.4f;
							if (U * U * 3.f + V * V < 1.f)
							{
								const uint32 Wh = Hash3((int32)Cell, Zr / 11, 3, Bs);
								T = (Hash01(Wh) < 0.2f && Mod(X + Y + Z, 3) != 0) ? Web : ((Hash01(Wh * 7u) < 0.12f && U * U + V * V < 0.3f) ? EggGlow : 0);
							}
						}
					}
					else if (K == 0 && Zr > 0) { T = BoneWall; bSlab = true; }
					else if (Rr < 1.8f) { T = BoneWall; bBone = true; }
					if (!bShell && Zr <= H - 14 && Rz > 7.f) { SpiralStair(T, bSlab, Dx, Dy, Zr, 11, BoneWall); }   // (Claude di Simo) la scala a chiocciola
				}
				else
				{
					// LA CUPOLA a nido d'ape (bozzoli di osso, uova dentro)
					const float V = FMath::Clamp((float)Zr / H, 0.f, 1.f);
					const float Rz = Hb * FMath::Sqrt(FMath::Max(0.f, 1.f - V * V)) * (V < 0.2f ? 0.9f + 0.5f * V : 1.f);
					if (Rr > Rz) { continue; }
					const bool bShell = Rr > Rz - 2.f || Rr > Hb * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square((Zr + 2.f) / H)));
					if (bShell)
					{
						T = Main; bBone = true;
						const float Row = FMath::FloorToFloat(Zr / 6.f);
						const float U = (FMath::Frac(Turn * 11.f + Row * 0.5f) - 0.5f) * 2.f, Q = (FMath::Frac(Zr / 6.f) - 0.5f) * 2.f;
						if (V < 0.85f && U * U * 1.7f + Q * Q * 1.5f < 0.75f) { T = (Hash01(Hash((int32)(Turn * 11.f + Row * 0.5f), (int32)Row, Bs)) < 0.12f) ? EggGlow : 0; }
					}
				}
			}
			// una cassa sul pavimento, ogni tanto
			if (!T && Zr >= 0 && bIn && Hash01(ColH) < 0.05f)
			{
				const int32 Fl = Style == 0 ? 7 : (Style == 1 ? 9 : 11);
				if ((Zr == 0 || (Zr % Fl == 1 && (bTall || Style == 0))) && Hash01(Hash3(X, Y, Z, Bs ^ 0xC8A7Eu)) < 0.07f) { T = (Hash01(Hash3(X, Y, Z, Bs)) < 0.15f) ? CrateMil : Crate; }
			}
			if (!T) { continue; }
			// LA GUERRA: quello che sta oltre il taglio non c'e' piu'; i solai restano un po' piu' in fuori, con i ferri che escono
			if (R.Num && Zr >= 0)
			{
				const float K = R.Keep(X + 0.5f, Y + 0.5f, Z + 0.5f);
				if (K <= 0.f)
				{
					if (bSlab && K > -2.2f) { /* il bordo del solaio che pende */ }
					else if (Style == 2) { T = (bBone && K > -3.f && Hash01(ColH * 5u) < 0.12f) ? T : 0; }
					else
					{
						// un ferro c'e' solo se parte da un pezzo ancora in piedi (niente barre che galleggiano)
						bool bIron = false;
						if (K > -10.f && bSlab && bBar)
						{
							const bool bAlongY = (Bs & 64u) != 0;
							const int32 Reach = 2 + (int32)(ColH % 2u);
							for (int32 q = 1; q <= Reach && !bIron; ++q)
							for (int32 s = -1; s <= 1 && !bIron; s += 2)
							{
								const int32 Nx = X + (bAlongY ? 0 : s * q), Ny = Y + (bAlongY ? s * q : 0);
								bIron = Nx >= B.Min.X && Nx <= B.Max.X && Ny >= B.Min.Y && Ny <= B.Max.Y && R.Keep(Nx + 0.5f, Ny + 0.5f, Z + 0.5f) > -2.2f;
							}
						}
						else if (K > -10.f && bBone && Mod(X * 5 + Y * 3, 11) == 0)
						{
							for (int32 q = 1; q <= 3 && !bIron; ++q) { bIron = R.Keep(X + 0.5f, Y + 0.5f, Z - q + 0.5f) > 0.f; }
						}
						T = bIron ? Rebar : 0;
					}
				}
			}
			if (T) { At(Col, Z) = T; }
		}
	}

	// ------------------------------------------------------------------
	// I lotti della citta' infinita
	// ------------------------------------------------------------------
	static FRWLock GSprawlLock;
	static TMap<uint64, FSprawlLot> GSprawl;

	void FGenerator::ForgetLots() { FWriteScopeLock WL(GSprawlLock); GSprawl.Reset(); }
	void FGenerator::DeepStreets(uint8* Out, int32 X0, int32 Y0, FColumnSample* Samples) const
	{
		PaveSprawl(X0, Y0, Samples);
		for (int32 i = 0; i < ChunkSize * ChunkSize; ++i) { Out[(EyeDeep::Floor - 1) * ChunkSize * ChunkSize + i] = Samples[i].Top; }
		StampSprawl(Out, X0, Y0, Samples);
	}

	FSprawlLot FGenerator::SprawlLot(int32 AX, int32 AY) const
	{
		if (EyeDeep::Building()) { FSprawlLot D; if (EyeDeep::Lot(AX, AY, D)) { return D; } }   // (Claude di Manu) la citta' sepolta della campagna ha i suoi lotti
		const uint64 Key = ((uint64)(uint32)(AX + 100000) << 40) ^ ((uint64)(uint32)(AY + 100000) << 16) ^ (uint64)(Seed & 0xFFFF);
		{
			FReadScopeLock R(GSprawlLock);
			if (const FSprawlLot* Hit = GSprawl.Find(Key)) { return *Hit; }
		}
		FSprawlLot L;
		[&]()
		{
			const int32 BX = AX * LP, BY = AY * LP;
			int32 Cx = BX + LP / 2, Cy = BY + LP / 2;
			WrapVoxel(Cx, Cy);
			if (IsMoon(PlanetAt(Cx))) { return; }   // (Claude di Simo) sulle lune niente citta' ne' strade
			const FColumnSample S = Sample(Cx, Cy);
			const uint32 H = Hash(FloorDiv(Cx, LP), FloorDiv(Cy, LP), Seed ^ 0x5B0Fu);
			L.Seed = H;
			L.Collapsed = S.Collapsed;
			L.Ground = S.StreetZ;
			if (S.CityWeight > 0.f)
			{
				FCity C;
				if (FindCity(Cx, Cy, C) && FVector2f(Cx - C.Center.X, Cy - C.Center.Y).Size() <= C.Radius - 20.f)
				{
					// un DISTRETTO di guerra: il palazzo lo decide BuildingAt (caserme, governo e piazze restano libere)
					L.bDistrict = true;
					L.Collapsed = 0.f;
					L.Ground = C.Ground;
					L.Capital = C.Capital < 3 ? (uint8)C.Capital : 255;
					const FBuilding B = BuildingAt(C, FloorDiv(Cx - C.Center.X, LP), FloorDiv(Cy - C.Center.Y, LP));
					if (B.bValid && B.Kind == 0)
					{
						L.B = B;
						const FIntPoint Sh(BX + LP / 2 - Cx, BY + LP / 2 - Cy);   // oltre il bordo: la copia
						L.B.Min += Sh;
						L.B.Max += Sh;
					}
					return;
				}
			}
			if (S.Urban < 0.5f || S.StreetZ < WaterLevel - 13) { return; }   // monti, lava, mare aperto
			// i luoghi (avamposti, forti, fronti, basi): il loro spazio resta libero
			TArray<FPlace> Places;
			PlacesNear(Cx, Cy, 60, Places);
			for (const FPlace& P : Places)
			{
				if (P.Type == EPlace::Metro) { continue; }
				const float Px = FMath::Max(0.f, FMath::Abs(P.Center.X - (Cx + 7.f)) - 25.f), Py = FMath::Max(0.f, FMath::Abs(P.Center.Y - (Cy + 7.f)) - 25.f);
				if (FMath::Sqrt(Px * Px + Py * Py) < P.Radius + (P.Type == EPlace::Bunker ? 40.f : 14.f)) { return; }
			}
			if (MegaNear(Cx, Cy, 58.f)) { return; }   // (Claude di Manu) attorno a una rovina immensa: vuoto
			for (int32 i = 0; i < 2; ++i) { const FIntPoint Sh = ShipSite(i); if (FMath::Abs(Sh.X - Cx) < 70 && FMath::Abs(Sh.Y - Cy) < 70) { return; } }
			L.bStreets = true;
			if (Hash01(H * 13u + 1u) < 0.13f)
			{
				// UNA BOMBA: un cratere, dove capita (anche sotto un palazzo)
				L.CraterR = 8.f + FMath::Square(Hash01(H * 17u)) * 19.f;
				L.Crater = FVector2f(BX + Hash01(H * 23u) * LP, BY + Hash01(H * 29u) * LP);
			}
			// (Claude di Manu) UN GRANDE SCENARIO: uno ogni quattro isolati, mai sui viali larghi (li' manca lo spazio)
			// Attorno, a macchie, le citta' della trama; e sparse le case della razza che ha costruito il pianeta (queste stanno anche sui viali)
			uint8 Sc = 0;
			if (S.Collapsed < 0.6f && S.StreetZ > WaterLevel - 6)
			{
				const int32 Lx = FloorDiv(Cx, LP), Ly = FloorDiv(Cy, LP);
				const uint8 Th = StoryTheme(Lx, Ly, 12, Seed);
				if (!Th && StreetW(AX) == SW && StreetW(AY) == SW) { Sc = SceneAt(Lx, Ly, 4, Seed); }
				if (!Sc && Hash01(H * 43u) < (Th == 1 ? 0.4f : (Th ? 0.72f : 0.2f))) { Sc = (uint8)((Th ? Th * 10 + 1 : 5) + (Hash(Lx, Ly, 5u) >> 4) % 4u); }
			}
			if (Sc)
			{
				FBuilding& M = L.B;
				M.bValid = true; M.Scene = Sc;
				M.Seed = H * 2654435761u + 91u;
				M.Style = CityStyle(PlanetAt(Cx));
				M.Ground = S.StreetZ;
				M.Wall = PlanetWall(PlanetAt(Cx), 0.3f);
				M.Min = FIntPoint(BX + SW, BY + SW);
				M.Max = FIntPoint(BX + LP - 1, BY + LP - 1);
				M.Height = FMath::Min(SceneHeight(M.Scene, M.Style), WorldHeight - M.Ground - 8);
				L.CraterR = 0.f;
				return;
			}
			const float Deep = FMath::Clamp((float)(WaterLevel - S.StreetZ) / 13.f, 0.f, 1.f);
			const float Chance = FMath::Lerp(0.92f, 0.5f, FMath::Max(S.Collapsed, Deep));
			if (Hash01(H * 3u) > Chance) { return; }   // una piazza
			FBuilding& B = L.B;
			const int32 Pl = PlanetAt(Cx);
			B.bValid = true;
			B.Seed = H * 2654435761u + 91u;
			B.Style = CityStyle(Pl);
			B.Ground = S.StreetZ;
			B.Wall = PlanetWall(Pl, Hash01(H * 37u));
			int32 W = 28 + (int32)(Hash01(H * 5u) * 19.f), D = 28 + (int32)(Hash01(H * 7u) * 19.f);
			if (B.Style != 0) { W = D = FMath::Max(W, D); }
			// (Claude di Simo) sui viali (larghi il doppio) il palazzo sta piu' indietro
			const int32 SWx = StreetW(AX), SWy = StreetW(AY);
			if (B.Style != 0) { W = D = FMath::Min3(W, LP - SWx - 3, LP - SWy - 3); }
			else { W = FMath::Min(W, LP - SWx - 3); D = FMath::Min(D, LP - SWy - 3); }
			const int32 OX = SWx + 2 + (int32)(Hash01(H * 11u) * FMath::Max(0, LP - SWx - 3 - W)), OY = SWy + 2 + (int32)(Hash01(H * 19u) * FMath::Max(0, LP - SWy - 3 - D));
			B.Min = FIntPoint(BX + OX, BY + OY);
			B.Max = FIntPoint(B.Min.X + W - 1, B.Min.Y + D - 1);
			// QUARTIERI: centri altissimi e periferie basse, a macchie di qualche centinaio di metri
			const float Core = FMath::Clamp(0.42f + Fbm(Cx / 620.f, Cy / 620.f, 2, 55.5f) * 1.25f, 0.f, 1.f);
			const float Tall = 15.f + Core * Core * 120.f + Hash01(H * 31u) * (12.f + Core * 45.f);
			B.Height = FMath::Clamp((int32)Tall / 7 * 7 + 1, 15, WorldHeight - B.Ground - 8);
			const float War = FMath::Clamp(0.5f + Fbm(Cx / 400.f, Cy / 400.f, 2, 909.f) * 1.3f, 0.f, 1.f);
			B.Ruin = FMath::Clamp(0.08f + Hash01(H * 41u) * 0.55f + War * 0.32f + S.Collapsed * 0.25f, 0.f, 1.f);
		}();
		FWriteScopeLock WL(GSprawlLock);
		if (GSprawl.Num() > 150000) { GSprawl.Reset(); }
		return GSprawl.Add(Key, L);
	}

	// ------------------------------------------------------------------
	// (Claude di Manu) I relitti: le rovine immense, il colosso, la chiglia, il cimitero dei robot, il pozzo dei server
	// ------------------------------------------------------------------
	static FRWLock GRelicLock;
	static TMap<uint64, FGenerator::FRelic> GRelics;

	/** C'e' posto per una rovina larga 240 voxel? bCity: dentro la citta' infinita, se no nel paese vuoto. */
	static bool RoomForMega(const FGenerator& G, int32 X, int32 Y, bool bCity)
	{
		int32 Lo = 9999, Hi = -9999;
		for (int32 q = 0; q < 25; ++q)
		{
			const FColumnSample S = G.Sample(X + (q % 5 - 2) * 55, Y + (q / 5 - 2) * 55);
			if (S.CityWeight > 0.f || (bCity ? S.Urban < 0.5f : S.Urban > 0.35f)) { return false; }
			const int32 Z = bCity ? S.StreetZ : S.Height; if (Z < WaterLevel - 5) { return false; }
			Lo = FMath::Min(Lo, Z); Hi = FMath::Max(Hi, Z);
		}
		if (Hi - Lo > 16) { return false; }
		TArray<FPlace> Pl; G.PlacesNear(X, Y, 150, Pl);
		for (const FPlace& P : Pl) { if (P.Type != EPlace::Metro) { return false; } }
		for (int32 i = 0; i < 2; ++i) { const FIntPoint Sh = G.ShipSite(i); if (FMath::Abs(Sh.X - X) < 200 && FMath::Abs(Sh.Y - Y) < 200) { return false; } }
		return true;
	}

	static TMap<uint64, FGenerator::FRelic> GMegas;
	bool FGenerator::MegaIn(int32 CellX, int32 CellY, FRelic& Out) const
	{
		static_assert(MegaCell == LotPitch * 12, "le macchie della trama sono di 12 lotti");
		const uint64 Key = ((uint64)(uint32)(CellX + 100000) << 40) ^ ((uint64)(uint32)(CellY + 100000) << 16) ^ (uint64)(Seed & 0xFFFF);
		{
			FReadScopeLock R(GRelicLock);
			if (const FRelic* Hit = GMegas.Find(Key)) { Out = *Hit; return Out.Kind >= 0 && !EyeDeep::Covers(Out.X, Out.Y, 90.f); }
		}
		FRelic Re;
		if (StoryTheme(CellX * 12 + 6, CellY * 12 + 6, 12, Seed) == 1)
		{
			const int32 X = CellX * MegaCell + MegaCell / 2, Y = CellY * MegaCell + MegaCell / 2;
			if (!IsMoon(PlanetAt(X)) && EdgeDistance(X, Y) > EdgeSea + 160 && RoomForMega(*this, X, Y, true))
			{
				Re.Seed = Hash(CellX, CellY, Seed ^ 0x3E6Au); Re.X = X; Re.Y = Y; Re.Z = (float)Sample(X, Y).StreetZ; Re.Kind = 10 + (int32)((Re.Seed >> 6) % 6u);
			}
		}
		FWriteScopeLock WL(GRelicLock);
		if (GMegas.Num() > 20000) { GMegas.Reset(); }
		Out = GMegas.Add(Key, Re);
		return Out.Kind >= 0;
	}

	/** Dist: quanto spazio lasciare oltre il bordo della rovina (larga 120 voxel per parte). */
	bool FGenerator::MegaNear(int32 X, int32 Y, float Dist) const
	{
		FRelic R; return MegaIn(FloorDiv(X, MegaCell), FloorDiv(Y, MegaCell), R) && FMath::Square(R.X - X) + FMath::Square(R.Y - Y) < FMath::Square(Dist + 90.f);
	}

	bool FGenerator::RelicIn(int32 CellX, int32 CellY, FRelic& Out) const
	{
		const uint64 Key = ((uint64)(uint32)(CellX + 100000) << 40) ^ ((uint64)(uint32)(CellY + 100000) << 16) ^ (uint64)(Seed & 0xFFFF);
		{
			FReadScopeLock R(GRelicLock);
			if (const FRelic* Hit = GRelics.Find(Key)) { Out = *Hit; return Out.Kind >= 0 && !EyeDeep::Covers(Out.X, Out.Y, 60.f); }
		}
		FRelic Re;
		const uint32 H = Hash(CellX, CellY, Seed ^ 0x9E11Cu);
		for (int32 k = 0; k < 7 && Re.Kind < 0 && Hash01(H) < 0.8f; ++k)
		{
			const uint32 Hk = Hash(k, 77, H);
			const int32 X = CellX * RelicCell + 48 + (int32)(Hash01(Hk) * (RelicCell - 96)), Y = CellY * RelicCell + 48 + (int32)(Hash01(Hk * 5u) * (RelicCell - 96));
			if (IsMoon(PlanetAt(X)) || EdgeDistance(X, Y) < EdgeSea + 60) { continue; }
			// tutto attorno: niente citta', niente acqua, e abbastanza in piano
			int32 Lo = 9999, Hi = -9999; bool bOk = true;
			for (int32 q = 0; q < 9 && bOk; ++q)
			{
				const FColumnSample S = Sample(X + (q % 3 - 1) * 30, Y + (q / 3 - 1) * 30);
				bOk = S.Urban < 0.35f && S.CityWeight <= 0.f && S.Height > WaterLevel + 1;
				Lo = FMath::Min(Lo, S.Height); Hi = FMath::Max(Hi, S.Height);
			}
			if (!bOk || Hi - Lo > 9) { continue; }
			TArray<FPlace> Pl;
			PlacesNear(X, Y, 80, Pl);
			if (Pl.Num()) { continue; }
			for (int32 i = 0; i < 2; ++i) { const FIntPoint Sh = ShipSite(i); bOk &= FMath::Abs(Sh.X - X) > 130 || FMath::Abs(Sh.Y - Y) > 130; }
			if (!bOk) { continue; }
			Re.X = X; Re.Y = Y; Re.Z = (float)Sample(X, Y).Height; Re.Seed = Hk;
			Re.Kind = 1 + (int32)((Hk >> 7) % 4u);
			// due volte su tre una ROVINA IMMENSA, se c'e' posto: il suolo in piano e libero per 120 metri
			if (Hash01(Hk * 7u) < 0.67f && RoomForMega(*this, X, Y, false)) { Re.Kind = 10 + (int32)((Hk >> 11) % 6u); }
			else if (Re.Kind == 4 && Re.Z < WaterLevel + 6) { Re.Kind = 3; }   // il pozzo si allagherebbe
		}
		FWriteScopeLock WL(GRelicLock);
		if (GRelics.Num() > 40000) { GRelics.Reset(); }
		Out = GRelics.Add(Key, Re);
		return Out.Kind >= 0;
	}

	bool FGenerator::RelicNear(int32 X, int32 Y, float Dist) const
	{
		const int32 D = FMath::CeilToInt(Dist) + 80;   // le rovine immense sono piu' larghe
		for (int32 cy = FloorDiv(Y - D, RelicCell); cy <= FloorDiv(Y + D, RelicCell); ++cy)
		for (int32 cx = FloorDiv(X - D, RelicCell); cx <= FloorDiv(X + D, RelicCell); ++cx)
		{
			if (FRelic R; RelicIn(cx, cy, R) && FMath::Square(R.X - X) + FMath::Square(R.Y - Y) < FMath::Square(Dist + (R.Kind >= 10 ? 80.f : 0.f))) { return true; }
		}
		return false;
	}

	// ------------------------------------------------------------------
	// Le strade (prima del terreno: decide solo il blocco di sopra)
	// ------------------------------------------------------------------
	void FGenerator::PaveSprawl(int32 X0, int32 Y0, FColumnSample* Samples) const
	{
		const int32 Pl = PlanetAt(X0 + ChunkSize / 2);
		const uint8 Style = EyeDeep::Building() ? 0 : CityStyle(Pl);
		const float CoverFrom = (Pl == 4 || Pl == 14) ? -0.05f : 0.36f;   // su Gelo e Aurora la neve copre piu' di mezza strada
		for (int32 ly = 0; ly < ChunkSize; ++ly)
		for (int32 lx = 0; lx < ChunkSize; ++lx)
		{
			FColumnSample& S = Samples[lx + ly * ChunkSize];
			if (S.Sprawl <= 0.5f || S.CityWeight > 0.5f) { continue; }
			const int32 X = X0 + lx, Y = Y0 + ly;
			// il clima copre l'asfalto a chiazze: di piu' vicino alle zone crollate e sott'acqua
			const float Cover = N2(X / 23.f + 3.f, Y / 23.f) + 0.35f * N2(X / 6.f, Y / 6.f + 9.f) + S.Collapsed * 1.5f + (S.Height <= WaterLevel ? 0.3f : 0.f);
			if (Cover > CoverFrom) { S.Sub = Dirt; continue; }
			const int32 U = Mod(X, LP), V = Mod(Y, LP);
			const int32 SWx = StreetW(FloorDiv(X, LP)), SWy = StreetW(FloorDiv(Y, LP));   // (Claude di Simo) i viali
			const bool bStreet = U < SWx || V < SWy;
			const bool bCross = U < SWx && V < SWy;
			const bool bWalk = !bStreet && (U < SWx + 2 || V < SWy + 2 || U >= LP - 1 || V >= LP - 1);
			const float Pt = N2(X / 9.f - 4.f, Y / 9.f + 2.f);
			uint8 T;
			if (Style == 0)
			{
				T = bStreet ? (Pt > 0.5f ? ConcreteDark : Asphalt) : (bWalk ? Tile : (Pt > 0.2f ? ConcreteDark : Concrete));
				if (bStreet && !bCross && ((U == SWx / 2 && Mod(V, 6) < 3) || (V == SWy / 2 && Mod(U, 6) < 3))) { T = Concrete; }
				if (bStreet && !bCross && ((U < SWx && V >= SWy && V < SWy + 4 && (U & 1)) || (V < SWy && U >= SWx && U < SWx + 4 && (V & 1)))) { T = Concrete; }   // le strisce
			}
			else if (Style == 1)
			{
				T = (!bStreet && bWalk) ? TileWhite : MarbleOld;
				if (bStreet ? (!bCross && (U == 2 || V == 2 || U == SWx - 3 || V == SWy - 3)) : (Mod(U - SWx, 12) == 5 || Mod(V - SWy, 12) == 5)) { T = (Pt > 0.15f) ? MarbleOld : Gold; }
				if (Pt > 0.5f) { T = ConcreteDark; }
			}
			else
			{
				T = bStreet ? (Pt > 0.1f ? ConcreteDark : Dirt) : (bWalk ? BoneWall : (Pt > 0.25f ? BoneWall : Dirt));
				if (Pt < -0.5f) { T = Web; }
			}
			S.Top = T;
			S.Sub = Dirt;
		}
	}

	// ------------------------------------------------------------------
	// Gli oggetti
	// ------------------------------------------------------------------
	namespace
	{
		/** Un filo (o un ponte) fra due punti, che scende di Sag in mezzo. From..To: il pezzo che c'e'. */
		template <typename F>
		void Hang(const FVector& A, const FVector& B, float Sag, float From, float To, F&& Fn)
		{
			const int32 N = FMath::Max(2, FMath::CeilToInt(FVector::Dist(A, B) * 1.6f));
			for (int32 i = 0; i <= N; ++i)
			{
				const float T = i / (float)N;
				if (T < From || T > To) { continue; }
				FVector P = FMath::Lerp(A, B, T);
				P.Z -= Sag * 4.f * T * (1.f - T);
				Fn(P, T);
			}
		}

		void Box(FStamp& St, int32 X, int32 Y, int32 Z, int32 SX, int32 SY, int32 SZ, uint8 T)
		{
			for (int32 z = 0; z < SZ; ++z) for (int32 y = 0; y < SY; ++y) for (int32 x = 0; x < SX; ++x) { St.Put(X + x, Y + y, Z + z, T, true); }
		}

		/** Un lastrone caduto, storto, coi ferri che escono dai bordi. */
		void Slab(FStamp& St, const FVector& C, FRng& Rn, uint8 T, uint8 Bar)
		{
			const float A = Rn.R(0.f, 2.f * PI), Tilt = Rn.R(0.15f, 0.7f);
			const float Lu = Rn.R(4.f, 8.f), Lv = Rn.R(2.5f, 5.f);
			const uint32 Sub = (uint32)Rn.I(1, 1 << 20);
			if (C.X + 14 < St.X0 || C.X - 14 > St.X0 + ChunkSize || C.Y + 14 < St.Y0 || C.Y - 14 > St.Y0 + ChunkSize) { return; }
			FRng Rb(Sub);
			const FVector U(FMath::Cos(A) * FMath::Cos(Tilt), FMath::Sin(A) * FMath::Cos(Tilt), FMath::Sin(Tilt)), V(-FMath::Sin(A), FMath::Cos(A), 0.f);
			const FVector N = FVector::CrossProduct(U, V);
			const FVector O = C + FVector(0, 0, FMath::Sin(Tilt) * Lu * 0.75f);
			for (float u = -Lu; u <= Lu; u += 0.6f)
			for (float v = -Lv; v <= Lv; v += 0.6f)
			for (float n = 0.f; n <= 1.2f; n += 0.6f)
			{
				const FVector P = O + U * u + V * v + N * n;
				St.Put(FMath::FloorToInt(P.X), FMath::FloorToInt(P.Y), FMath::FloorToInt(P.Z), T, true);
			}
			if (!Bar) { return; }
			for (float v = -Lv + 1.f; v < Lv; v += 2.f)
			{
				const FVector P = O + U * Lu + V * v;
				const FVector E = P + U * Rb.R(2.f, 4.f) + FVector(0, 0, Rb.R(-1.5f, 1.f));
				St.Line(P, E, 0.4f, Bar);
			}
		}

		void DryTree(FStamp& St, const FVector& Base, FRng& Rn, uint8 Wood, uint8 Leaf)
		{
			const float H = Rn.R(6.f, 11.f);
			const float Tx = Rn.R(-2.f, 2.f), Ty = Rn.R(-2.f, 2.f);
			const FVector Top = Base + FVector(Tx, Ty, H);
			St.Line(Base - FVector(0, 0, 2), Top, 0.5f, Wood);
			for (int32 b = Rn.I(3, 5); b > 0; --b)
			{
				const FVector F = FMath::Lerp(Base, Top, Rn.R(0.5f, 1.f));
				const float A = Rn.R(0.f, 2.f * PI), Up = Rn.R(0.3f, 1.f), Ln = Rn.R(2.5f, 4.5f), Rl = Rn.R(1.6f, 2.8f);
				const uint32 Ls = (uint32)Rn.I(1, 1 << 20);
				const FVector E = F + FVector(FMath::Cos(A), FMath::Sin(A), Up) * Ln;
				St.Line(F, E, 0.5f, Wood);
				if (Leaf) { St.Sphere(E, Rl, [Ls, Leaf](const FVector& D, float) { return (uint8)(Hash01(Hash3(FMath::FloorToInt(D.X * 2.f), FMath::FloorToInt(D.Y * 2.f), FMath::FloorToInt(D.Z * 2.f), Ls)) < 0.6f ? Leaf : 0); }); }
			}
		}

		/** Un anello (caduto o attorno a una guglia), rotto fra Gap0 e Gap1 (frazioni di giro). */
		void Ring(FStamp& St, const FVector& C, float Rad, const FVector& U, const FVector& V, float Gap0, float Gap1, float Thick, uint8 T1, uint8 T2)
		{
			if (C.X + Rad + 3 < St.X0 || C.X - Rad - 3 > St.X0 + ChunkSize || C.Y + Rad + 3 < St.Y0 || C.Y - Rad - 3 > St.Y0 + ChunkSize) { return; }
			const int32 N = FMath::CeilToInt(2.f * PI * Rad * 1.1f);
			for (int32 i = 0; i < N; ++i)
			{
				const float F = i / (float)N;
				if (F > Gap0 && F < Gap1) { continue; }
				const float A = F * 2.f * PI;
				const uint8 T = (Mod(i, 24) < 5) ? T2 : T1;
				St.Sphere(C + (U * FMath::Cos(A) + V * FMath::Sin(A)) * Rad, Thick, [T](const FVector&, float) { return T; });
			}
		}
	}

	int32 FGenerator::UnderZ(bool bAlongY, int32 Base, int32 Width, int32 Al) const
	{
		const int32 Off = Width > StreetWidth ? 26 : 10;   // la cima delle scale: 58 nella metro, 42 nelle fogne (Terra/EyeUnderground.h)
		const int32 N = FloorDiv(Al - Off, 32) * 32 + Off;
		auto At = [&](int32 K)
		{
			const FColumnSample Q = bAlongY ? Sample(Base + Width / 2, K) : Sample(K, Base + Width / 2);
			return Q.CityWeight > 0.5f ? Q.CityGround : Q.StreetZ;
		};
		const int32 A = At(N), B = At(N + 32);
		return A + FMath::RoundToInt((B - A) * (Al - N) / 32.f);
	}

	void FGenerator::StampSprawl(uint8* Out, int32 X0, int32 Y0, const FColumnSample* Samples) const
	{
		// una colonna (32) sta tutta in un lotto (64): servono lui e i suoi 8 vicini
		const int32 AX = FloorDiv(X0, LP), AY = FloorDiv(Y0, LP);
		FSprawlLot L[3][3];
		FRuin R[3][3];
		FBuilding Scenes[3][3];   // i lotti che sono un monumento: per il resto valgono come piazze vuote
		bool bAny = false;
		for (int32 j = 0; j < 3; ++j)
		for (int32 i = 0; i < 3; ++i)
		{
			L[j][i] = SprawlLot(AX + i - 1, AY + j - 1);
			bAny |= L[j][i].bStreets || L[j][i].B.bValid;
			if (L[j][i].B.Scene) { Scenes[j][i] = L[j][i].B; L[j][i].B = FBuilding(); }
			if (L[j][i].B.bValid) { R[j][i] = MakeRuin(L[j][i].B); }
		}
		if (!bAny) { return; }
		// le bombe scavano anche i palazzi
		for (int32 j = 0; j < 3; ++j)
		for (int32 i = 0; i < 3; ++i)
		{
			const FSprawlLot& C = L[j][i];
			if (C.CraterR <= 0.f) { continue; }
			for (int32 b = 0; b < 3; ++b)
			for (int32 a = 0; a < 3; ++a)
			{
				const FBuilding& B = L[b][a].B;
				FRuin& Q = R[b][a];
				if (!B.bValid || L[b][a].bDistrict || Q.Num >= 8) { continue; }
				const float Dx = FMath::Max3(B.Min.X - C.Crater.X, 0.f, C.Crater.X - B.Max.X), Dy = FMath::Max3(B.Min.Y - C.Crater.Y, 0.f, C.Crater.Y - B.Max.Y);
				if (Dx * Dx + Dy * Dy < FMath::Square(C.CraterR * 1.25f))
				{
					FRuin::FBite& Bt = Q.Bites[Q.Num++];
					Bt.Type = 2;
					Bt.C = FVector3f(C.Crater.X, C.Crater.Y, C.Ground + 2.f);
					Bt.E = FVector3f(C.CraterR * 1.25f, 0.f, 0.f);
				}
			}
		}
		FStamp St{ Out, X0, Y0 };
		const FSprawlLot& Me = L[1][1];
		const uint8 Style = EyeDeep::Building() ? 0 : CityStyle(PlanetAt(X0 + ChunkSize / 2));
		const int32 BX = AX * LP, BY = AY * LP;

		// i cavalcavia (solo i rossi): certe strade, per tutta la loro lunghezza, hanno un'altra strada sopra
		const bool bOverY = Style == 0 && !EyeDeep::Building() && Hash01(Hash(AX, 71, Seed ^ 0xCA7Au)) < 0.24f && Me.bStreets;
		const bool bOverX = Style == 0 && !EyeDeep::Building() && Hash01(Hash(AY, 72, Seed ^ 0xCA7Bu)) < 0.24f && Me.bStreets;

		// la quota della strada a mezzeria, riga per riga (Way 0: la strada lungo Y; 1: lungo X). Serve al sottosuolo
		int32 Mid[2][ChunkSize];
		FMemory::Memzero(Mid, sizeof(Mid));
		auto MidZ = [&](int32 Way, int32 I, int32 W) -> int32
		{
			int32& M = Mid[Way][I];
			if (M == 0)
			{
				M = FMath::Max(1, UnderZ(Way == 0, Way == 0 ? BX : BY, W, (Way == 0 ? Y0 : X0) + I));
			}
			return M;
		};
		bool bNoStairs = false;   // sotto il porto spaziale delle capitali niente tombini
		if (Me.Capital < 3) { FCity C; if (FindCity(BX + LP / 2, BY + LP / 2, C)) { bNoStairs = IsCapitalBase(C, FloorDiv(BX + LP / 2 - C.Center.X, LP), FloorDiv(BY + LP / 2 - C.Center.Y, LP)); } }

		for (int32 ly = 0; ly < ChunkSize; ++ly)
		for (int32 lx = 0; lx < ChunkSize; ++lx)
		{
			const FColumnSample& S = Samples[lx + ly * ChunkSize];
			const int32 X = X0 + lx, Y = Y0 + ly;
			const int32 U = X - BX, V = Y - BY;
			uint8* Col = Out + lx + ly * ChunkSize;
			const uint32 CH = Hash(X, Y, Seed ^ 0x51DEu);
			const bool bPaved = Me.bStreets && (S.Urban > 0.5f || S.CityWeight > 0.5f);
			const FBuilding& B = Me.B;
			const bool bInB = B.bValid && X >= B.Min.X && X <= B.Max.X && Y >= B.Min.Y && Y <= B.Max.Y;
			int32 G = S.CityWeight > 0.5f ? S.CityGround : S.Height;

			if (bPaved)
			{
				// sotto i palazzi il terreno e' in piano (tranne dove la citta' e' sepolta)
				if (bInB && S.Collapsed < 0.15f && S.CityWeight <= 0.5f)
				{
					const uint8 Fl = Style == 0 ? Concrete : (Style == 1 ? MarbleOld : BoneWall);
					for (int32 z = G; z < B.Ground; ++z) { At(Col, z) = Dirt; }
					for (int32 z = B.Ground; z < G; ++z) { At(Col, z) = 0; }
					G = B.Ground;
					At(Col, G - 1) = Fl;
				}
				// --- i crateri ---
				for (int32 j = 0; j < 3; ++j)
				for (int32 i = 0; i < 3; ++i)
				{
					const FSprawlLot& C = L[j][i];
					if (C.CraterR <= 0.f) { continue; }
					const float D = FVector2f(X + 0.5f - C.Crater.X, Y + 0.5f - C.Crater.Y).Size() / C.CraterR + N2(X / 5.f, Y / 5.f) * 0.12f;
					if (D < 1.f)
					{
						const int32 To = FMath::Max(4, G - FMath::RoundToInt((1.f - D * D) * C.CraterR * 0.5f));
						for (int32 z = To; z < G; ++z) { At(Col, z) = 0; }
						At(Col, To - 1) = (D < 0.3f && Hash01(CH) < 0.2f && To > WaterLevel) ? Ember : (D < 0.75f ? Scorched : Rubble);
						G = To;
					}
					else if (D < 1.35f)
					{
						const int32 Up = FMath::Max(0, FMath::RoundToInt((1.f - FMath::Abs(D - 1.15f) / 0.2f) * 2.4f));
						for (int32 z = 0; z < Up; ++z) { At(Col, G + z) = Rubble; }
						G += Up;
					}
				}
			}
			// --- le macerie ai piedi dei palazzi crollati (arrivano in strada) ---
			int32 Mi = 0;
			if (bPaved || (Me.bDistrict && Me.Capital > 2 && S.CityWeight > 0.5f))
			{
				float Mh = 0.f;
				uint8 MWall = Concrete;
				for (int32 j = 0; j < 3; ++j)
				for (int32 i = 0; i < 3; ++i)
				{
					for (int32 m = 0; m < R[j][i].NumMounds; ++m)
					{
						const FVector4f& Mo = R[j][i].Mounds[m];
						const float D = FVector2f(X + 0.5f - Mo.X, Y + 0.5f - Mo.Y).Size() / Mo.Z;
						if (D >= 1.f) { continue; }
						const float Hm = FMath::Pow(1.f - D, 0.85f) * Mo.W * (1.f + 0.9f * N2(X / 3.3f, Y / 3.3f));
						if (Hm > Mh) { Mh = Hm; MWall = L[j][i].B.Style == 2 ? BoneWall : (L[j][i].B.Style == 1 ? MarbleOld : L[j][i].B.Wall); }
					}
				}
				// nei distretti di guerra i viali restano sgombri: ci passano gli eserciti
				if (Me.bDistrict && U >= 4 && U < SW - 3) { Mh = FMath::Min(Mh, 1.f); }
				if (Me.bDistrict && V >= 4 && V < SW - 3) { Mh = FMath::Min(Mh, 1.f); }
				if (Me.bDistrict && !bInB && !B.bValid && U >= SW && V >= SW) { Mh = 0.f; }   // le piazze, le caserme
				Mi = FMath::RoundToInt(Mh);
				for (int32 z = 0; z < Mi; ++z)
				{
					const float Q = Hash01(CH + z * 31u);
					At(Col, G + z) = (Q < 0.07f && MWall != BoneWall) ? Rebar : (Q < 0.45f ? MWall : Rubble);
				}
			}
			// --- il palazzo ---
			if (bInB) { StampBuildingColumn(Col, B, R[1][1], X, Y, Seed, Me.Capital < 3, Me.Capital == 1 ? HaloGold : (Me.Capital == 2 ? NeonGreen : NeonRed)); }

			// (Claude di Simo, rifatto da Claude di Manu) IL SOTTOSUOLO: sotto le strade le FOGNE, sotto i viali larghi la METROPOLITANA,
			// una maniera per ogni fazione (Terra/EyeUnderground.h), e qua e la' i NIDI DI RAGNO. Le fogne passano anche sotto i distretti
			// e le capitali. La quota e' quella della mezzeria: pavimento e volta restano in piano di traverso.
			const bool bUnderCity = Me.bDistrict && S.CityWeight > 0.5f;
			if (((bPaved && !Me.bDistrict) || bUnderCity) && !bInB)
			{
				const int32 SWx = bUnderCity ? SW : StreetW(AX), SWy = bUnderCity ? SW : StreetW(AY);
				const int32 Gs = U < SWx ? MidZ(0, ly, SWx) : (V < SWy ? MidZ(1, lx, SWy) : (S.CityWeight > 0.5f ? S.CityGround : S.Height));
				if (Gs > WaterLevel + 4 && Gs > 36)
				{
					constexpr int32 UBase = 34, UNum = 52;   // Put[k] = il blocco a Gs - UBase + k (255 = aria scavata)
					uint8 Put[UNum];
					FMemory::Memzero(Put, sizeof(Put));
					auto Set = [&](int32 Z, uint8 T, bool bOver) { const int32 k = Z - (Gs - UBase); if (k >= 0 && k < UNum && T && (bOver || Put[k] == 0)) { Put[k] = T; } };
					const bool bCross = U < SWx && V < SWy;
					for (int32 Way = 0; Way < 2; ++Way)
					{
						const int32 Cr = Way == 0 ? U : V, SWc = Way == 0 ? SWx : SWy, Al = Way == 0 ? Y : X;
						if (Cr >= SWc) { continue; }
						const int32 D = Cr - SWc / 2;
						const uint32 Us = Seed ^ (Way == 0 ? 0x5E3u : 0x5E4u);
						if (SWc > SW)
						{
							const int32 F = Gs - EyeUnder::MetroDeep;
							for (int32 z = -3; z <= EyeUnder::MetroDeep + 6; ++z) { const uint8 T = EyeUnder::MetroAt(Style, Al, D, z, bCross, Us); Set(F + z, T, T == EyeUnder::Dig); }
						}
						else
						{
							const int32 F = Gs - EyeUnder::SewerDeep;
							for (int32 z = -1; z <= EyeUnder::SewerDeep + 3; ++z) { const uint8 T = EyeUnder::SewerAt(Style, Al, D, z, bCross, bNoStairs ? 0 : EyeUnder::SewerStairs, Us); Set(F + z, T, T == EyeUnder::Dig); }
						}
					}
					// IL NIDO DI RAGNO: in qualche lotto, nella fogna lungo la strada, una caverna di ragnatela con le uova
					if (Hash01(Hash(AX, AY, Seed ^ 0x9E57u)) < (Style == 2 ? 0.35f : (Style == 0 ? 0.1f : 0.f)))
					{
						const float Cx = BX + SWx / 2 + 0.5f, Cy = BY + 50.5f, Cz = Gs - 10.f;
						const float Dx = (X + 0.5f - Cx) / 6.5f, Dy = (Y + 0.5f - Cy) / 6.5f;
						const float Q2 = Dx * Dx + Dy * Dy;
						if (Q2 < 1.f)
						{
							for (int32 z = Gs - 17; z <= Gs - 4; ++z)
							{
								const float Dz = (z + 0.5f - Cz) / 5.5f;
								const float Q = Q2 + Dz * Dz;
								if (Q >= 1.f) { continue; }
								const uint32 Hn = Hash3(X, Y, z, Seed ^ 0x9E58u);
								if (Q > 0.72f) { Set(z, Hash01(Hn) < 0.55f ? WebDense : (Hash01(Hn) < 0.8f ? Chitin : BoneRib), true); }
								else if (Dz < -0.55f) { Set(z, Hash01(Hn) < 0.25f ? EggGlow : WebDense, true); }   // il fondo: le uova
								else { Set(z, (Hash01(Hn) < 0.06f) ? Web : 255, true); }                            // fili tesi nel vuoto
							}
						}
					}
					for (int32 k = 0; k < UNum; ++k)
					{
						if (Put[k]) { At(Col, Gs - UBase + k) = Put[k] == 255 ? (uint8)0 : Put[k]; }
					}
				}
			}

			// --- i cavalcavia ---
			for (int32 Way = 0; Way < 2; ++Way)
			{
				if (!(Way == 0 ? bOverY : bOverX) || !bPaved) { continue; }
				const int32 Cr = Way == 0 ? U : V, Al = Way == 0 ? Y : X, Line = Way == 0 ? AX : AY;
				if (Cr < 2 || Cr > 11) { continue; }
				const int32 Dz = S.StreetZ + (Way == 0 ? 15 : 24);
				// ogni 48 voxel una campata: una su tre e' venuta giu'
				const int32 Seg = FloorDiv(Al, 48);
				const uint32 Hs = Hash(Seg, Line, Seed ^ (0xB0DEu + Way));
				float Solid = 99.f;
				if (Hash01(Hs) < 0.36f) { Solid = FMath::Abs(Mod(Al, 48) + 0.5f - 24.f) - (6.f + Hash01(Hs * 3u) * 13.f) + N2(Cr / 2.5f, Al / 2.5f + Line) * 3.5f; }
				const bool bPier = Mod(Al, 32) >= 14 && Mod(Al, 32) <= 16;
				if (bPier && Cr >= 5 && Cr <= 8)
				{
					const int32 Top = Solid > 0.f ? Dz - 1 : Dz - 5 - (int32)(Hash01(Hs * 7u) * 6.f);
					for (int32 z = FMath::Max(4, G - 3); z < Top; ++z) { At(Col, z) = ConcreteDark; }
				}
				if (bPier && Solid > 0.f) { At(Col, Dz - 2) = ConcreteDark; }
				if (Solid > 0.f)
				{
					if (Cr == 3 || Cr == 4 || Cr == 9 || Cr == 10) { At(Col, Dz - 1) = RustMetal; }
					At(Col, Dz) = Concrete;
					At(Col, Dz + 1) = (Cr == 2 || Cr == 11 || (Cr == 6 && Mod(Al, 6) < 3)) ? Concrete : Asphalt;
					if (Cr == 2 || Cr == 11)
					{
						At(Col, Dz + 2) = Concrete;
						if (Solid > 2.f) { if (Mod(Al, 4) == 0) { At(Col, Dz + 3) = Rail; } At(Col, Dz + 4) = Rail; }
					}
				}
				else if (Solid > -5.f && Mod(Cr, 3) == 0) { At(Col, Dz + (Solid < -3.f ? -1 : 0)) = Rebar; }   // i ferri che escono dal moncone
			}
		}

		// ------------------------------------------------------------------
		// Oggetti grandi: ogni lotto ha i suoi (stessi numeri da ogni colonna), FStamp taglia quello che non sta qui
		// ------------------------------------------------------------------
		auto Wallpoint = [&](int32 j, int32 i, int32 Face, float Frac, int32 Zr, FVector& P, FVector& N) -> bool
		{
			// un punto sulla facciata (0 -X, 1 +X, 2 -Y, 3 +Y), solo se quel muro c'e' ancora
			const FBuilding& B = L[j][i].B;
			if (!B.bValid || Zr >= B.Height) { return false; }
			const FVector C((B.Min.X + B.Max.X + 1) * 0.5f, (B.Min.Y + B.Max.Y + 1) * 0.5f, B.Ground + Zr + 0.5f);
			const bool bRound = B.Style != 0;
			const float Hx = bRound ? HalfAt(B, Zr) : (B.Max.X - B.Min.X + 1) * 0.5f, Hy = bRound ? HalfAt(B, Zr) : (B.Max.Y - B.Min.Y + 1) * 0.5f;
			const float Off = bRound ? 0.f : (Frac - 0.5f) * 2.f;
			switch (Face)
			{
			case 0: P = C + FVector(-Hx - 0.5f, Off * (Hy - 4.f), 0.f); N = FVector(-1, 0, 0); break;
			case 1: P = C + FVector(Hx + 0.5f, Off * (Hy - 4.f), 0.f); N = FVector(1, 0, 0); break;
			case 2: P = C + FVector(Off * (Hx - 4.f), -Hy - 0.5f, 0.f); N = FVector(0, -1, 0); break;
			default: P = C + FVector(Off * (Hx - 4.f), Hy + 0.5f, 0.f); N = FVector(0, 1, 0); break;
			}
			const FVector In = P - N * 1.2f;
			return R[j][i].Keep(In.X, In.Y, In.Z) > 1.5f;
		};
		auto PutAt = [&St](const FVector& P, uint8 T, bool bOver) { St.Put(FMath::FloorToInt(P.X), FMath::FloorToInt(P.Y), FMath::FloorToInt(P.Z), T, bOver); };

		for (int32 j = 0; j < 3; ++j)
		for (int32 i = 0; i < 3; ++i)
		{
			const FSprawlLot& Lo = L[j][i];
			const FBuilding& B = Lo.B;
			// (Claude di Manu) GLI INCROCI: ogni tanto qualcosa di grande in mezzo (solo fra due strade normali; nei distretti e nelle capitali di piu')
			{
				const int32 Cax = AX + i - 1, Cay = AY + j - 1;
				const bool bCity = Lo.bDistrict || Lo.bStreets;
				const uint8 Cs = B.bValid ? B.Style : (Scenes[j][i].bValid ? Scenes[j][i].Style : (Lo.Capital < 3 ? Lo.Capital : Style));
				const uint32 Ch = Hash(Lo.Seed & 0xFFFFFF, 41, Seed ^ 0xC2055u);
				if (bCity && !Scenes[j][i].bValid && Lo.Collapsed < 0.4f && Lo.Ground > WaterLevel - 3 && (Lo.bDistrict || (StreetW(Cax) == SW && StreetW(Cay) == SW)) && Hash01(Ch) < (Lo.Capital < 3 ? 0.3f : 0.17f))
				{
					StampCrossing(St, Cax * LP + SW / 2, Cay * LP + SW / 2, Lo.Ground, Cs, PlanetAt(X0 + ChunkSize / 2), Ch | 1u, Lo.Capital < 3);
				}
			}
			if (Scenes[j][i].bValid)
			{
				const int32 Sax = AX + i - 1, Say = AY + j - 1;
				StampScene(St, Scenes[j][i], Sax * LP, Say * LP, Lo.bDistrict ? SW : StreetW(Sax), Lo.bDistrict ? SW : StreetW(Say), PlanetAt(X0 + ChunkSize / 2), Lo.Capital < 3);
				continue;
			}
			if (!Lo.bStreets && !B.bValid) { continue; }
			const FRuin& Ru = R[j][i];
			const int32 Lx = (AX + i - 1) * LP, Ly = (AY + j - 1) * LP, G = Lo.Ground;
			const bool bOpenAir = Lo.bStreets && Lo.Collapsed < 0.4f;   // nei distretti niente ostacoli in strada
			const bool bAlive = Lo.Capital < 3;
			const uint8 LotStyle = B.bValid ? B.Style : Style;
			const int32 SWx = StreetW(AX + i - 1), SWy = StreetW(AY + j - 1);   // (Claude di Simo) i viali
			FRng Rn(Lo.Seed * 7919u + 13u);

			// i lastroni sopra le macerie
			for (int32 m = 0; m < Ru.NumMounds && Lo.bStreets; ++m)
			{
				for (int32 k = Rn.I(1, 3); k > 0; --k)
				{
					const float Qx = Rn.R(-0.6f, 0.6f), Qy = Rn.R(-0.6f, 0.6f), Qz = Rn.R(0.15f, 0.5f);
					const FVector P(Ru.Mounds[m].X + Qx * Ru.Mounds[m].Z, Ru.Mounds[m].Y + Qy * Ru.Mounds[m].Z, G + Ru.Mounds[m].W * Qz);
					Slab(St, P, Rn, LotStyle == 2 ? BoneWall : (LotStyle == 1 ? MarbleOld : Concrete), LotStyle == 2 ? 0 : Rebar);
				}
			}

			if (LotStyle == 0)
			{
				// --- INSEGNE AL NEON: verticali, a bandiera sulla strada, mezze spente ---
				for (int32 k = Rn.I(0, 2); k > 0 && B.bValid; --k)
				{
					const int32 Face = Rn.I(0, 3), Hn = Rn.I(8, 17), Z0 = Rn.I(8, 20);
					const float Fr = Rn.F(), Qc = Rn.F();
					const uint8 Glow = bAlive ? (Qc < 0.6f ? NeonRed : NeonPink) : (Qc < 0.5f ? NeonPink : (Qc < 0.85f ? NeonCyan : NeonGreen));
					const uint32 Gl = (uint32)Rn.I(1, 1 << 20);
					FVector P, N;
					if (!Wallpoint(j, i, Face, Fr, Z0, P, N) || !Wallpoint(j, i, Face, Fr, Z0 + Hn, P, N)) { continue; }
					P.Z = G + Z0 + 0.5f;
					// (Claude di Manu) un'insegna vera: il cassone scuro tutto pieno, la cornice di ferro, e le LETTERE (3 x 4) scritte coi tubi accesi. Prima i pezzi
					// spenti erano fili sottili e quelli accesi restavano per aria: da lontano sembravano dadi rosa appesi
					static const uint16 Font[10] = { 0x5757, 0x7467, 0x7557, 0x5575, 0x7444, 0x2227, 0x7555, 0x7217, 0x4657, 0x2525 };   // quattro righe di tre, dal basso
					const int32 Hs = Hn / 5 * 5;
					for (int32 z = -1; z < Hs; ++z)
					for (int32 n = 0; n < 5; ++n)
					{
						const int32 Rw = Mod(z, 5), Wd = FloorDiv(z, 5);
						if (n == 0) { if (Rw == 1 && z >= 0) { PutAt(P + FVector(0, 0, z), Steel, false); } continue; }
						const bool bLit = z >= 0 && Rw < 4 && n < 4 && ((Font[Hash(Wd, 3, Gl) % 10] >> (12 - Rw * 4)) >> (3 - n) & 1) != 0;
						const bool bDead = !bAlive && Hash01(Hash(Wd, 9, Gl)) < 0.3f;
						if (n == 4 || z == -1) { PutAt(P + N * n + FVector(0, 0, z), Steel, false); continue; }
						if (bDead && Hash01(Hash3(n, z, 5, Gl)) < 0.3f) { continue; }   // le lettere rotte
						PutAt(P + N * n + FVector(0, 0, z), bLit && !bDead ? Glow : GlassDark, false);
					}
				}
				// --- SCHERMI GIGANTI SPACCATI ---
				if (B.bValid && B.Height > 22 && Rn.F() < 0.42f)
				{
					const int32 Face = Rn.I(0, 3), Sw = Rn.I(5, 8), Sh = Rn.I(7, 11), Z0 = Rn.I(9, FMath::Max(10, FMath::Min(30, B.Height - 14)));
					const uint32 Gl = (uint32)Rn.I(1, 1 << 20);
					const float Hx = Rn.R(-4.f, 4.f), Hz = Rn.R(2.f, 8.f), HoleR = bAlive ? 0.f : Rn.R(1.5f, 3.2f);
					FVector P, N;
					if (Wallpoint(j, i, Face, 0.5f, Z0, P, N) && Wallpoint(j, i, Face, 0.5f, Z0 + Sh, P, N))
					{
						P.Z = G + Z0 + 0.5f;
						const FVector T(-N.Y, N.X, 0.f);
						for (int32 z = -1; z <= Sh; ++z)
						for (int32 t = -Sw - 1; t <= Sw + 1; ++t)
						{
							const bool bEdge = z < 0 || z == Sh || FMath::Abs(t) > Sw;
							uint8 C = Cable;
							if (!bEdge)
							{
								if (FVector2f(t - Hx, z - Hz).Size() < HoleR) { continue; }
								const float Q = Hash01(Hash(FloorDiv(t + (z / 2) * 3, 4), z / 2, Gl));
								C = Q < 0.34f ? ScreenBlue : (Q < 0.62f ? ScreenPink : GlassDark);
							}
							PutAt(P + T * t + N * (bEdge ? 1.f : 0.f) + FVector(0, 0, z), C, true);
						}
					}
				}
				// --- condizionatori sulle facciate ---
				for (int32 k = Rn.I(3, 8); k > 0 && B.bValid; --k)
				{
					const int32 Face = Rn.I(0, 3), Fl = Rn.I(1, FMath::Max(1, FMath::Min(8, B.Height / 7 - 1)));
					const float Fr = Rn.F();
					FVector P, N;
					if (!Wallpoint(j, i, Face, Fr, Fl * 7 + 1, P, N)) { continue; }
					const FVector T(-N.Y, N.X, 0.f);
					for (int32 a = 0; a < 2; ++a) { PutAt(P + T * a, Hull, false); }
				}
				// --- CAVI fra un palazzo e l'altro, e passerelle di ferro (quasi tutte spezzate) ---
				for (int32 Way = 0; Way < 2; ++Way)
				{
					const int32 i2 = i + (Way == 0 ? 1 : 0), j2 = j + (Way == 0 ? 0 : 1);
					const int32 Wires = Rn.I(0, 4);
					const bool bBridge = Rn.F() < 0.22f;
					FRng Rw((uint32)Rn.I(1, 1 << 20) * 31u + 5u);
					if (i2 > 2 || j2 > 2 || !L[j2][i2].B.bValid || !B.bValid || L[j2][i2].B.Style != 0) { continue; }
					const int32 Low = FMath::Min(B.Height, L[j2][i2].B.Height);
					for (int32 w = 0; w < Wires; ++w)
					{
						const float Fr = Rw.F(), Fr2 = Rw.F(), Sag = Rw.R(2.f, 7.f);
						const int32 Span = FMath::Clamp(Low - 12, 1, 30);
						const int32 Za = 9 + (int32)(Rw.F() * Span), Zb = 9 + (int32)(Rw.F() * Span);
						FVector A, C, N;
						if (!Wallpoint(j, i, Way == 0 ? 1 : 3, Fr, Za, A, N) || !Wallpoint(j2, i2, Way == 0 ? 0 : 2, Fr2, Zb, C, N)) { continue; }
						Hang(A, C, Sag, 0.f, 1.f, [&](const FVector& P, float) { PutAt(P, Cable, false); });
					}
					if (bBridge && Low > 24)
					{
						const int32 Zb = 14 + 7 * (int32)(Rw.F() * FMath::Clamp((Low - 20) / 7, 1, 4));
						const float Qb = Rw.F(), Q0 = Rw.R(0.25f, 0.45f), Q1 = Rw.R(0.55f, 0.75f);
						FVector A, C, N;
						const bool bA = Wallpoint(j, i, Way == 0 ? 1 : 3, 0.5f, Zb, A, N), bC = Wallpoint(j2, i2, Way == 0 ? 0 : 2, 0.5f, Zb, C, N);
						if (!bA && !bC) { continue; }
						C.Z = A.Z;
						if (Way == 0) { C.Y = A.Y; } else { C.X = A.X; }
						const bool bBroken = (Qb < 0.7f && !bAlive) || !bA || !bC;
						const float G0 = bA ? (bBroken ? Q0 : 1.f) : -1.f, G1 = bC ? (bBroken ? Q1 : 0.f) : 2.f;
						const FVector T = Way == 0 ? FVector(0, 1, 0) : FVector(1, 0, 0);
						const int32 Len = FMath::CeilToInt(FVector::Dist(A, C));
						for (int32 s = 0; s <= Len; ++s)
						{
							const float F = s / (float)FMath::Max(1, Len);
							if (F > G0 && F < G1) { continue; }
							const bool bTip = bBroken && ((F > G0 - 0.12f && F <= G0) || (F >= G1 && F < G1 + 0.12f));
							const FVector P = FMath::Lerp(A, C, F);
							for (int32 t = -2; t <= 2; ++t)
							{
								if (bTip && Mod(t + s, 2)) { continue; }
								PutAt(P + T * t, RustMetal, true);
								if (bTip) { continue; }
								PutAt(P + T * t + FVector(0, 0, 5), Steel, true);
								if (FMath::Abs(t) == 2) { for (int32 z = 1; z < 5; ++z) { if (z == 1 || s % 5 == 0 || s % 5 == z) { PutAt(P + T * t + FVector(0, 0, z), Steel, true); } } }
							}
						}
					}
				}
				if (!bOpenAir) { continue; }
				// --- LAMPIONI: dritti, piegati, caduti; pochi ancora accesi ---
				for (int32 k = 0; k < 4; ++k)
				{
					const bool bX = (k & 1) != 0;
					const int32 Al = SW + 9 + (k / 2) * 24;
					const FVector P(Lx + (bX ? Al : SWx) + 0.5f, Ly + (bX ? SWy : Al) + 0.5f, G);
					const FVector Arm = bX ? FVector(0, -1, 0) : FVector(-1, 0, 0);
					const float Q = Rn.F();
					const uint8 Bulb = Rn.F() < 0.3f ? Lamp : GlassDark;
					if (Q < 0.25f) { continue; }
					const FVector Top = P + (Q < 0.4f ? Arm * 8.f + FVector(Arm.Y * 2.f, Arm.X * 2.f, 1.f) : (Q < 0.6f ? Arm * 3.f + FVector(0, 0, 7.f) : FVector(0, 0, 9.f)));
					St.Line(P, Top, 0.4f, Steel);
					St.Line(Top, Top + Arm * 3.f, 0.4f, Steel);
					PutAt(Top + Arm * 3.f - FVector(0, 0, 1), Bulb, false);
				}
				// --- BARRICATE: cubi di cemento a quadretti e new jersey ---
				if (Rn.F() < 0.5f)
				{
					const bool bX = Rn.F() < 0.5f;   // di traverso alla strada
					const int32 Al = Rn.I(18, 56);
					for (int32 c = 0; c < 3; ++c)
					{
						const int32 Ac = 1 + c * 4 + Rn.I(0, 1), Sz = Rn.I(3, 4), Off = Rn.I(-3, 3);
						const bool bCube = Rn.F() < 0.6f;
						const uint32 Hc = (uint32)Rn.I(1, 1 << 20);
						if (Rn.F() < 0.25f) { continue; }
						const int32 X1 = bX ? Lx + Al + Off : Lx + Ac, Y1 = bX ? Ly + Ac : Ly + Al + Off;
						if (bCube)
						{
							for (int32 z = 0; z < Sz; ++z) for (int32 y = 0; y < Sz; ++y) for (int32 x = 0; x < Sz; ++x)
							{
								if (z == Sz - 1 && Hash01(Hash3(x, y, z, Hc)) < 0.35f) { continue; }
								St.Put(X1 + x, Y1 + y, G + z, Tile, true);
							}
						}
						else { Box(St, X1, Y1, G, bX ? 1 : 4, bX ? 4 : 1, 2, Concrete); St.Put(X1, Y1, G + 2, Rebar); }
					}
				}
				if (Rn.F() < 0.3f) { const int32 Tx = Rn.I(SWx, SWx + 1), Ty = Rn.I(SW + 4, 60); DryTree(St, FVector(Lx + Tx + 0.5f, Ly + Ty + 0.5f, G), Rn, Bark, 0); }
				// l'insegna caduta in mezzo alla strada, ancora accesa a pezzi
				if (Rn.F() < 0.16f)
				{
					const int32 X1 = Lx + Rn.I(2, 5), Y1 = Ly + Rn.I(20, 50);
					const uint8 C1 = Rn.F() < 0.5f ? NeonPink : NeonCyan;
					for (int32 a = 0; a < 9; ++a) for (int32 z = 0; z < 4; ++z) { St.Put(X1 + z / 2, Y1 + a, G + z, (z == 1 || z == 2) && Rn.F() < 0.5f ? C1 : Cable); }
				}
			}
			else if (LotStyle == 1)
			{
				// --- L'ANELLO attorno alla guglia (rotto), tenuto da due bracci ---
				for (int32 Rg = bAlive ? 3 : 1; Rg > 0; --Rg) if (B.bValid && B.Height > 60 && Rn.F() < (bAlive ? 0.95f : 0.4f))   // (Claude di Simo) la capitale d'oro: anelli enormi, uno sopra l'altro
				{
					const int32 Zr = (int32)(B.Height * Rn.R(0.35f, 0.6f));
					const float Rad = HalfAt(B, Zr) + Rn.R(5.f, 9.f) + (bAlive ? 6.f + Rg * 4.f : 0.f), Ti = Rn.R(-0.25f, 0.25f), G0 = Rn.R(0.05f, 0.5f), Gw = bAlive ? 0.02f : Rn.R(0.12f, 0.45f);
					const FVector C((B.Min.X + B.Max.X + 1) * 0.5f, (B.Min.Y + B.Max.Y + 1) * 0.5f, B.Ground + Zr);
					if (Ru.Keep(C.X, C.Y, C.Z) > 4.f)
					{
						const FVector U(FMath::Cos(Ti), 0.f, FMath::Sin(Ti)), V(0, 1, 0);
						Ring(St, C, Rad, U, V, G0, G0 + Gw, 1.3f, MarbleOld, Gold);
						for (float F : { G0 - 0.03f, G0 + Gw + 0.03f }) { const float A = F * 2.f * PI; St.Line(C, C + (U * FMath::Cos(A) + V * FMath::Sin(A)) * Rad, 0.9f, Gold); }
					}
				}
				// --- GLI ANELLI CADUTI, piantati di traverso nella strada o nelle piazze ---
				if (Rn.F() < (B.bValid ? 0.14f : 0.7f) && Lo.bStreets)
				{
					const float Rad = Rn.R(9.f, 17.f), A = Rn.R(0.f, PI), Ti = Rn.R(0.5f, 1.35f), G0 = Rn.R(0.1f, 0.5f), Gw = Rn.R(0.08f, 0.3f), Qz = Rn.R(0.35f, 0.75f);
					const FVector C(B.bValid ? Lx + 7 : Lx + 38, Ly + Rn.I(22, 46), G + Rad * FMath::Sin(Ti) * Qz);
					Ring(St, C, Rad, FVector(FMath::Cos(A), FMath::Sin(A), 0.f), FVector(-FMath::Sin(A) * FMath::Cos(Ti), FMath::Cos(A) * FMath::Cos(Ti), FMath::Sin(Ti)), G0, G0 + Gw, 1.5f, MarbleOld, Gold);
				}
				// --- PONTI AD ARCO fra le guglie ---
				for (int32 Way = 0; Way < 2; ++Way)
				{
					const int32 i2 = i + (Way == 0 ? 1 : 0), j2 = j + (Way == 0 ? 0 : 1);
					const bool bGo = Rn.F() < 0.34f, bBroken = Rn.F() < 0.6f && !bAlive;
					const float Cut0 = Rn.R(0.25f, 0.45f), Cut1 = Rn.R(0.55f, 0.8f), Zf = Rn.F();
					if (!bGo || i2 > 2 || j2 > 2 || !B.bValid || !L[j2][i2].B.bValid || L[j2][i2].B.Style != 1) { continue; }
					const int32 Low = FMath::Min(B.Height, L[j2][i2].B.Height);
					if (Low < TallFrom) { continue; }
					const int32 Zb = 18 + (int32)(Zf * FMath::Clamp(Low - 34, 0, 26));
					FVector A, C, N;
					const bool bA = Wallpoint(j, i, Way == 0 ? 1 : 3, 0.5f, Zb, A, N), bC = Wallpoint(j2, i2, Way == 0 ? 0 : 2, 0.5f, Zb, C, N);
					if (!bA && !bC) { continue; }
					const FVector T = Way == 0 ? FVector(0, 1, 0) : FVector(1, 0, 0);
					auto Span = [&](float F0, float F1)
					{
						Hang(A, C, -4.f, F0, F1, [&](const FVector& P, float F)
						{
							const float Q = FMath::Abs(2.f * F - 1.f);
							const int32 Dn = FMath::RoundToInt(9.f * Q * Q * Q);
							for (int32 t = -3; t <= 3; ++t)
							{
								PutAt(P + T * t, MarbleOld, false);
								if (FMath::Abs(t) == 3) { PutAt(P + T * t + FVector(0, 0, 1), Gold, false); }
								if (FMath::Abs(t) == 2) { for (int32 z = 1; z <= Dn; ++z) { PutAt(P + T * t - FVector(0, 0, z), z == Dn ? Gold : MarbleOld, false); } }
							}
						});
					};
					if (bBroken || !bA || !bC) { if (bA) { Span(0.f, Cut0); } if (bC) { Span(Cut1, 1.f); } }
					else { Span(0.f, 1.f); }
				}
				if (!bOpenAir) { continue; }
				// --- alberi dorati (mezzi spogli) e obelischi ---
				for (int32 k = Rn.I(1, 4); k > 0; --k)
				{
					const bool bX = Rn.F() < 0.5f;
					const int32 Al = Rn.I(SW + 3, 60);
					const uint8 Leaf = Rn.F() < 0.75f ? LeafGold : 0;
					DryTree(St, FVector(Lx + (bX ? Al : SWx) + 0.5f, Ly + (bX ? SWy : Al) + 0.5f, G), Rn, Bark, Leaf);
				}
				if (Rn.F() < 0.4f)
				{
					const int32 Hh = Rn.I(7, 13);
					for (int32 z = 0; z < Hh; ++z) { const int32 Sz = z < Hh - 4 ? 3 : 1; Box(St, Lx + SWx - (Sz / 2) + 1, Ly + SWy - (Sz / 2) + 1, G + z, Sz, Sz, 1, z % 5 == 4 ? Gold : MarbleOld); }
					St.Put(Lx + SWx + 1, Ly + SWy + 1, G + Hh, Rn.F() < 0.5f ? HaloGold : Gold);
				}
			}
			else
			{
				// --- FILI E PONTI DI RAGNATELA fra le torri, coi bozzoli appesi ---
				const uint8 WebT = bAlive ? WebDense : Web;   // (Claude di Simo) nella capitale la ragnatela e' fitta
				for (int32 Way = 0; Way < 4; ++Way)
				{
					const int32 i2 = i + (Way == 1 ? 0 : (Way == 3 ? -1 : 1)), j2 = j + (Way == 0 ? 0 : 1);   // anche in diagonale
					const int32 Wires = Rn.I(1, 4);
					const bool bBridge = Rn.F() < (bAlive ? 0.9f : 0.45f) && Way < 2;   // (Claude di Simo) la capitale verde: ponti di ragnatela dappertutto
					FRng Rw((uint32)Rn.I(1, 1 << 20) * 31u + 5u);
					if (i2 > 2 || i2 < 0 || j2 > 2 || !B.bValid || !L[j2][i2].B.bValid || L[j2][i2].B.Style != 2) { continue; }
					const FBuilding& O = L[j2][i2].B;
					const FVector Ca((B.Min.X + B.Max.X + 1) * 0.5f, (B.Min.Y + B.Max.Y + 1) * 0.5f, B.Ground), Cb((O.Min.X + O.Max.X + 1) * 0.5f, (O.Min.Y + O.Max.Y + 1) * 0.5f, O.Ground);
					const FVector Dir = (Cb - Ca).GetSafeNormal2D();
					auto Hook = [&](int32 Jj, int32 Ii, const FBuilding& Bb, const FVector& C, const FVector& D, int32 Zr, FVector& P) -> bool
					{
						if (Bb.Height < TallFrom || Zr >= Bb.Height - 3) { return false; }
						P = C + D * (HalfAt(Bb, Zr) - 0.6f) + FVector(0, 0, Zr);
						const FVector In = P - D * 1.5f;
						return R[Jj][Ii].Keep(In.X, In.Y, In.Z) > 1.f;
					};
					for (int32 w = 0; w < Wires; ++w)
					{
						const int32 Za = 10 + (int32)(Rw.F() * FMath::Max(1, B.Height - 16)), Zb = 10 + (int32)(Rw.F() * FMath::Max(1, O.Height - 16));
						const float Sag = Rw.R(2.f, 9.f);
						const bool bPod = Rw.F() < (bAlive ? 0.75f : 0.35f);
						const float PodT = Rw.R(0.3f, 0.7f), PodR = Rw.R(1.6f, 3.f), Drop = Rw.R(3.f, 8.f);
						FVector A, C;
						if (!Hook(j, i, B, Ca, Dir, Za, A) || !Hook(j2, i2, O, Cb, -Dir, Zb, C)) { continue; }
						Hang(A, C, Sag, 0.f, 1.f, [&](const FVector& P, float) { PutAt(P, WebT, false); });
						// i fili che si aprono a ventaglio sull'attacco
						for (int32 f = -1; f <= 1; f += 2) { const FVector Q = FMath::Lerp(A, C, 0.22f) - FVector(0, 0, Sag * 0.7f); St.Line(A + FVector(0, 0, f * 5.f), Q, 0.4f, WebT); }
						if (bPod)
						{
							FVector P = FMath::Lerp(A, C, PodT);
							P.Z -= Sag * 4.f * PodT * (1.f - PodT);
							const FVector Q = P - FVector(0, 0, Drop + PodR);
							if (Q.Z - PodR < G + 4.f) { continue; }
							St.Line(P, P - FVector(0, 0, Drop), 0.4f, WebT);
							// (Claude di Manu) una goccia piena, liscia, col cappuccio di chitina: prima era un reticolo di uova e ragnatela, e da lontano sembrava una croce di dadi verdi
							const float Pr = FMath::Max(PodR, 2.1f), Ph = Pr * 1.45f;
							St.Sphere(Q - FVector(0, 0, Ph - PodR), Ph, [&](const FVector& D, float) { const float U = FMath::Clamp((float)D.Z / Ph, -1.f, 1.f), Wd = Pr * FMath::Sqrt(1.f - U * U) * (U > 0.f ? 1.f - 0.5f * U : 1.f); return (uint8)(D.Size2D() > Wd ? 0 : (U > 0.62f ? Chitin : EggGlow)); });
						}
					}
					if (bBridge)
					{
						const int32 Zb = 12 + 11 * (int32)(Rw.F() * 3.f);
						const bool bCut = Rw.F() < 0.3f;
						FVector A, C;
						if (!Hook(j, i, B, Ca, Dir, Zb, A) || !Hook(j2, i2, O, Cb, -Dir, Zb, C)) { continue; }
						const FVector T(-Dir.Y, Dir.X, 0.f);
						Hang(A, C, 4.f, 0.f, bCut ? 0.42f : 1.f, [&](const FVector& P, float F)
						{
							for (float t = -2.f; t <= 2.01f; t += 0.5f) { PutAt(P + T * t, WebT, false); }
							const bool bPost = ((int32)(F * 40.f)) % 5 == 0;
							for (float s = -2.5f; s <= 2.6f; s += 5.f) { PutAt(P + T * s + FVector(0, 0, 2), WebT, false); if (bPost) { PutAt(P + T * s + FVector(0, 0, 1), BoneWall, false); } }
						});
					}
				}
				if (!bOpenAir) { continue; }
				// --- UOVA luminose ai piedi delle torri e negli angoli ---
				for (int32 k = Rn.I(1, 3); k > 0; --k)
				{
					const float Qx = Rn.R(SWx, SWx + 3.f), Qy = Rn.R(SW + 2.f, 60.f);
					for (int32 e = Rn.I(2, 5); e > 0; --e)
					{
						const float Re = Rn.R(0.9f, 2.f), Ex = Rn.R(-3.f, 3.f), Ey = Rn.R(-3.f, 3.f);
						St.Sphere(FVector(Lx + Qx + Ex, Ly + Qy + Ey, G + Re * 0.6f), Re, [](const FVector&, float) { return (uint8)EggGlow; });
					}
				}
				// --- COSTOLE che fanno arco sopra la strada ---
				if (Rn.F() < 0.35f)
				{
					const bool bX = Rn.F() < 0.5f;
					const int32 Al = Rn.I(18, 40);
					for (int32 n = 0; n < 3; ++n)
					{
						const float Rad = 10.f + Rn.R(0.f, 2.f), Qc = Rn.F(), Cut = Qc < 0.4f ? 0.4f + Qc : 1.f;
						const FVector C(bX ? Lx + Al + n * 7 : Lx + SWx * 0.5f, bX ? Ly + SWy * 0.5f : Ly + Al + n * 7, G - 2);
						const FVector S1 = bX ? FVector(0, 1, 0) : FVector(1, 0, 0);
						FVector Prev = C + S1 * Rad;
						for (int32 s = 1; s <= 12 && s / 12.f <= Cut; ++s)
						{
							const float A = s / 12.f * PI;
							const FVector P = C + S1 * FMath::Cos(A) * Rad + FVector(0, 0, FMath::Sin(A) * Rad * 1.5f);
							St.Line(Prev, P, 1.f, BoneWall);
							Prev = P;
						}
					}
				}
			}
		}
		// (Claude di Manu) LE USCITE SONO LIBERE: davanti alla scala della metro e sopra il tombino niente muri, pali o macerie (alti 3 m)
		for (int32 Way = 0; Way < 2; ++Way)
		{
			const int32 Wd = Me.bDistrict ? SW : StreetW(Way == 0 ? AX : AY);
			if (!Me.bStreets && !Me.bDistrict) { continue; }
			const bool bWide = Wd > SW;
			if (!bWide && bNoStairs) { continue; }
			for (int32 I = 0; I < ChunkSize; ++I)
			{
				const int32 Al = (Way == 0 ? Y0 : X0) + I;
				const int32 Sa = bWide ? Mod(Al - 30, EyeUnder::MetroStation) : Mod(Al - 30, EyeUnder::SewerStairs);
				if (bWide ? (Sa < 24 || Sa > 40) : (Sa < 8 || Sa > 17)) { continue; }
				const int32 Gs = MidZ(Way, I, Wd);
				if (Gs <= WaterLevel + 4 || Gs <= 36) { continue; }
				for (int32 D = bWide ? 8 : 2; D <= (bWide ? 11 : 3); ++D)
				{
					const int32 X = Way == 0 ? BX + Wd / 2 + D : Al, Y = Way == 0 ? Al : BY + Wd / 2 + D;
					if (X < X0 || X >= X0 + ChunkSize || Y < Y0 || Y >= Y0 + ChunkSize) { continue; }
					const FColumnSample& Q = Samples[(X - X0) + (Y - Y0) * ChunkSize];
					const int32 G = FMath::Max(Gs, Q.CityWeight > 0.5f ? Q.CityGround : Q.StreetZ);
					uint8* Col = Out + (X - X0) + (Y - Y0) * ChunkSize;
					for (int32 z = G; z < G + 6; ++z) { At(Col, z) = 0; }
				}
			}
		}
		EyeTown::StampPalaces(*this, St);   // (Claude delle costruzioni) il palazzo della capitale, sopra i suoi quattro lotti
	}

	// ------------------------------------------------------------------
	// (Claude di Simo) LE BOMBE ENORMI: conche di 50..150 m dove tutto e' stato spazzato via; i palazzi sul bordo
	// restano tagliati di netto e bruciati, attorno un argine di macerie. Mai sui distretti di guerra, sulle capitali,
	// sui luoghi (basi, forti, avamposti) e sull'acqua.
	// ------------------------------------------------------------------
	static FRWLock GBigLock;
	static TMap<uint64, FGenerator::FBigCrater> GBig;

	FGenerator::FBigCrater FGenerator::BigCrater(int32 MX, int32 MY) const
	{
		const uint64 Key = ((uint64)(uint32)(MX + 100000) << 40) ^ ((uint64)(uint32)(MY + 100000) << 16) ^ (uint64)(Seed & 0xFFFF);
		{
			FReadScopeLock Rl(GBigLock);
			if (const FBigCrater* Hit = GBig.Find(Key)) { return *Hit; }
		}
		FBigCrater K;
		[&]()
		{
			const uint32 H = Hash(MX, MY, Seed ^ 0xB16Bu);
			if (Hash01(H) > 0.45f) { return; }
			const float R = 50.f + FMath::Pow(Hash01(H * 3u), 1.5f) * 100.f;
			const int32 Cx = MX * BigCraterCell + (int32)(R + Hash01(H * 5u) * (BigCraterCell - 2.f * R));
			const int32 Cy = MY * BigCraterCell + (int32)(R + Hash01(H * 7u) * (BigCraterCell - 2.f * R));
			if (EdgeDistance(Cx, Cy) < EdgeSea + R + 60.f) { return; }
			const FColumnSample S = Sample(Cx, Cy);
			if (S.Sprawl < 0.5f || S.CityWeight > 0.f || S.StreetZ < WaterLevel + 2) { return; }
			for (int32 k = 0; k < 8; ++k)
			{
				const float A = k * PI / 4.f;
				const FColumnSample Q = Sample(Cx + (int32)(FMath::Cos(A) * R), Cy + (int32)(FMath::Sin(A) * R));
				if (Q.CityWeight > 0.f || Q.Urban < 0.5f || FMath::Abs(Q.StreetZ - S.StreetZ) > 12) { return; }
			}
			if (FCity C; FindCity(Cx, Cy, C) && FVector2f(Cx - C.Center.X, Cy - C.Center.Y).Size() < C.Radius + R + 40.f) { return; }
			TArray<FPlace> Places;
			PlacesNear(Cx, Cy, (int32)R + 160, Places);
			for (const FPlace& P : Places)
			{
				if (P.Type == EPlace::Metro) { continue; }
				if (FVector2f(P.Center.X - Cx, P.Center.Y - Cy).Size() < R * 1.4f + P.Radius + 40.f) { return; }
			}
			for (int32 i = 0; i < 2; ++i) { const FIntPoint Sh = ShipSite(i); if (FVector2f(Sh.X - Cx, Sh.Y - Cy).Size() < R + 120.f) { return; } }
			K.C = FVector2f(Cx + 0.5f, Cy + 0.5f);
			K.R = R;
			K.Ground = S.StreetZ;
		}();
		FWriteScopeLock Wl(GBigLock);
		if (GBig.Num() > 40000) { GBig.Reset(); }
		return GBig.Add(Key, K);
	}

	void FGenerator::CarveBigCraters(uint8* Out, int32 X0, int32 Y0, const FColumnSample* Samples) const
	{
		constexpr int32 Reach = 215;   // 150 * 1.4 e un po'
		const int32 M0x = FloorDiv(X0 - Reach, BigCraterCell), M1x = FloorDiv(X0 + ChunkSize + Reach, BigCraterCell);
		const int32 M0y = FloorDiv(Y0 - Reach, BigCraterCell), M1y = FloorDiv(Y0 + ChunkSize + Reach, BigCraterCell);
		for (int32 my = M0y; my <= M1y; ++my)
		for (int32 mx = M0x; mx <= M1x; ++mx)
		{
			const FBigCrater K = BigCrater(mx, my);
			if (K.R <= 0.f) { continue; }
			const float Out2 = K.R * 1.45f;
			if (K.C.X + Out2 < X0 || K.C.X - Out2 > X0 + ChunkSize || K.C.Y + Out2 < Y0 || K.C.Y - Out2 > Y0 + ChunkSize) { continue; }
			for (int32 ly = 0; ly < ChunkSize; ++ly)
			for (int32 lx = 0; lx < ChunkSize; ++lx)
			{
				const int32 X = X0 + lx, Y = Y0 + ly;
				const float D = FVector2f(X + 0.5f - K.C.X, Y + 0.5f - K.C.Y).Size() / K.R + N2(X / 11.f, Y / 11.f) * 0.05f;
				if (D >= 1.45f) { continue; }
				uint8* Col = Out + lx + ly * ChunkSize;
				const uint32 CH = Hash(X, Y, Seed ^ 0xB0B0u);
				if (D < 1.f)
				{
					// la conca: tutto quello che c'era sopra (strade, palazzi, macerie) non c'e' piu'
					const int32 Floor = FMath::Max(4, K.Ground - FMath::RoundToInt((1.f - D * D) * K.R * 0.32f));
					for (int32 z = Floor; z < WorldHeight - 1; ++z) { At(Col, z) = 0; }
					At(Col, Floor - 1) = (D < 0.22f && Hash01(CH) < 0.3f) ? Ember : (D < 0.65f || Hash01(CH * 3u) < 0.5f ? Scorched : Rubble);
					At(Col, Floor - 2) = Scorched;
					// qualche lastrone piantato nella conca
					if (D > 0.3f && D < 0.9f && Hash01(Hash(X / 5, Y / 5, Seed ^ 0xB0B1u)) < 0.06f && Mod(X, 5) < 3 && Mod(Y, 5) < 2)
					{
						const int32 Hs = 2 + (int32)(Hash01(Hash(X / 5, Y / 5, Seed ^ 0xB0B2u)) * 5.f);
						for (int32 z = 0; z < Hs; ++z) { At(Col, Floor + z) = (z == Hs - 1 && Hash01(CH * 5u) < 0.4f) ? Rebar : ConcreteDark; }
					}
				}
				else
				{
					// l'argine di macerie, e i muri del bordo bruciati
					const float Up = FMath::Max(0.f, 1.f - FMath::Abs(D - 1.1f) / 0.3f) * K.R * 0.07f * (0.8f + 0.4f * N2(X / 4.f, Y / 4.f));
					const int32 G = Samples[lx + ly * ChunkSize].CityWeight > 0.5f ? Samples[lx + ly * ChunkSize].CityGround : FMath::Max(Samples[lx + ly * ChunkSize].StreetZ, K.Ground);
					for (int32 z = 0; z < FMath::RoundToInt(Up); ++z)
					{
						uint8& V = At(Col, G + z);
						if (!V) { V = (Hash01(CH + z * 17u) < 0.6f) ? Rubble : Scorched; }
					}
					const float Burn = 1.f - (D - 1.f) / 0.45f;
					for (int32 z = G; z < FMath::Min(G + 90, WorldHeight - 1); ++z)
					{
						uint8& V = At(Col, z);
						// (a chiazze grandi, col bordo sfrangiato: un cubo si' e uno no faceva una scacchiera)
						if (V && V != Rubble && FMath::PerlinNoise3D(FVector(X / 6.3f, Y / 6.3f, z / 7.9f)) + Hash01(CH * 7u + z * 131u) * 0.16f < (Burn * 0.55f - 0.5f) * 0.9f + 0.04f) { V = Scorched; }
					}
				}
			}
		}
	}
}
