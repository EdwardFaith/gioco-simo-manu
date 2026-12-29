#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeCruiserTown.h"
#include "Terra/EyeDeepCity.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyePlanetSky.h"
#include "Terra/EyeLamps.h"
#include "Terra/EyeImpact.h"
#include "Misc/CommandLine.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeLook.h"
#include "Terra/EyeCitizens.h"
#include "Terra/EyePlanetRules.h"
#include "Terra/EyeHorde.h"
#include "Space/EyeSpacePirates.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeBeast.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeVehicle.h"
#include "Space/EyeTerraSpace.h"
#include "Net/EyeNet.h"
#include "Core/EyeAssets.h"
#include "EyeInTheSky.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Core/EyeMesh.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Space/EyeGroundMap.h"

using namespace EyeTerra;

namespace
{
	constexpr int32 PadN = ChunkSize + 2;
	constexpr int32 PadVolume = PadN * PadN * PadN;
	FORCEINLINE int32 PIdx(int32 X, int32 Y, int32 Z) { return (X + 1) + PadN * ((Y + 1) + PadN * (Z + 1)); }

	const float AOLevel[4] = { 0.36f, 0.58f, 0.8f, 1.f };

	/** Blocchi "naturali" (roccia, erba, sabbia, neve, carne): spigoli morbidi, niente mosaico. */
	FORCEINLINE bool IsNaturalPattern(uint8 Pat) { return Pat == 5 || Pat == 6 || Pat == 7 || Pat == 12 || Pat == 14; }
	/** Blocchi che si smussano (la forma si arrotonda): i naturali e lo scafo delle navi. */
	FORCEINLINE bool IsSmoothBlock(uint8 Blk) { return Blk != 255 && (Blk == Hull || Blk == Rubble || Blk == Scorched || Blk == Ash || Blk == AshSnow || Blk == Sand || Blk == Flesh || Blk == FleshDark || Blk == Bone || IsNaturalPattern(BlockPattern(Blk))); }

	/** (Claude di Manu) e, per la pelle liscia, anche piante, funghi, ossa e chitina: tutto quello che non ha fatto un muratore. */
	FORCEINLINE bool IsGrown(uint8 Blk)
	{
		if (IsSmoothBlock(Blk) || IsCarved(Blk)) { return true; }
		switch (Blk & 0x7F) { case Bark: case LeafDark: case LeafGold: case Coral: case JellyGlow: case FungusGlow: case EyeWhite: case Iris: case IrisGold: case Pupil: case ToxicGoo: case WebDense: case BoneRib: case BoneWall: case Chitin: case EggGlow: return true; default: return false; }
	}

	/** La mesh "greedy" di una sezione 32^3 dai voxel con il bordo (34^3). */
	/** (Claude di Manu) blocchi che non riparano dalla pioggia. */
	FORCEINLINE bool IsThin(uint8 T) { T &= 0x7F; return T == 0 || T == Cable || T == Web || T == Rebar || T == HiddenHull; }
	/** Che faccia e', per M_Voxel (il secondo numero delle UV): 0 al coperto, 1 sotto il cielo, 2 neon, 3 schermo, 4 uovo. */
	FORCEINLINE int32 GlowKind(uint8 T)
	{
		switch (T & 0x7F) { case NeonPink: case NeonCyan: return 2; case ScreenBlue: case ScreenPink: return 3; case EggGlow: return 4; default: return 0; }
	}

	// Rilievi nella stessa mesh del blocco. La faccia interna resta sepolta.
	void AddChip(FEyeVoxMeshData& M, const FVector& Center, double Half, int32 Axis, int32 Sign,
		const FLinearColor& Tint, const FVector2D& UV)
	{
		for (int32 Face=0; Face<3; ++Face)
		for (int32 Side=-1; Side<=1; Side+=2)
		{
			if (Face==Axis && Side!=Sign) { continue; }
			FVector N = FVector::ZeroVector;
			N[Face] = Side;
			const int32 Start = M.Verts.Num();
			for (int32 Corner=0; Corner<4; ++Corner)
			{
				FVector Point = Center + N*Half;
				Point[(Face+1)%3] += (Corner==1 || Corner==2) ? Half : -Half;
				Point[(Face+2)%3] += Corner>=2 ? Half : -Half;
				M.Verts.Add(Point);
				M.Normals.Add(N);
				FLinearColor Shade = Tint*(Face==Axis ? 1.f : 0.79f);
				Shade.A = Tint.A;
				M.Colors.Add(Shade);
				M.UVs.Add(UV);
			}
			if (Side>0) { M.Tris.Append({Start,Start+3,Start+2,Start,Start+2,Start+1}); }
			else { M.Tris.Append({Start,Start+2,Start+3,Start,Start+1,Start+2}); }
		}
	}

#include "Terra/EyeFacade.inl"

	// ----------------------------------------------------------------------
	// (Claude di Manu) GLI SPIGOLI SMUSSATI. Vicino a chi guarda ogni spigolo che sporge e' tagliato e arrotondato per davvero.
	// Uno spigolo sporge se attorno c'e' un blocco solo: la faccia si ritira di Bevel e una striscia (con la luce che gira da una
	// faccia all'altra) la unisce a quella accanto. Negli angoli restano dei buchi piccoli: quali, dipende solo dagli otto blocchi attorno al punto.
	// ----------------------------------------------------------------------
	constexpr double Bevel = 5.0;

	struct FCornerFix
	{
		struct FPt { int8 Off[3]; int8 N[3]; uint8 Cell; };
		TArray<FPt, TInlineAllocator<4>> Pts;       // a tre a tre
	};

	/** I tappi per una disposizione degli otto blocchi attorno a un punto: Full = pieni, Cut = quelli che si smussano. */
	void MakeCorner(uint8 Full, uint8 Cut, FCornerFix& Out)
	{
		struct FQ { int32 D, Sgn, QU, QV, Cell; int32 Link[2], Back[2]; int32 Off[3]; };
		TArray<FQ, TInlineAllocator<12>> Q;
		auto CellAt = [](int32 D, int32 A, int32 B, int32 C) { int32 X[3]; X[D] = A; X[(D + 1) % 3] = B; X[(D + 2) % 3] = C; return X[0] | (X[1] << 1) | (X[2] << 2); };
		auto Has = [Full](int32 C) { return (Full >> C) & 1; };
		// il mezzo spigolo lungo l'asse A (verso S): si smussa se ha un blocco solo attorno, e quel blocco si smussa
		auto Bev = [&](int32 A, int32 S)
		{
			int32 N = 0, One = -1;
			for (int32 k = 0; k < 4; ++k) { const int32 C = CellAt(A, S, k & 1, k >> 1); if (Has(C)) { ++N; One = C; } }
			return N == 1 && ((Cut >> One) & 1);
		};
		for (int32 D = 0; D < 3; ++D) for (int32 k = 0; k < 4; ++k)
		{
			const int32 QU = k & 1, QV = k >> 1, A = CellAt(D, 0, QU, QV), B = CellAt(D, 1, QU, QV);
			if (Has(A) == Has(B)) { continue; }
			FQ F;
			F.D = D; F.Sgn = Has(A) ? 1 : -1; F.QU = QU; F.QV = QV; F.Cell = Has(A) ? A : B; F.Link[0] = F.Link[1] = -1;
			const int32 U = (D + 1) % 3, V = (D + 2) % 3;
			F.Off[0] = F.Off[1] = F.Off[2] = 0;
			if (Bev(U, QU)) { F.Off[V] = QV ? 1 : -1; }
			if (Bev(V, QV)) { F.Off[U] = QU ? 1 : -1; }
			Q.Add(F);
		}
		// chi confina con chi: due facce sullo stesso mezzo spigolo (se sono quattro, quelle dello stesso blocco)
		auto HalfEdge = [](const FQ& F, int32 L) { return L == 0 ? ((F.D + 1) % 3) * 2 + F.QU : ((F.D + 2) % 3) * 2 + F.QV; };
		for (int32 i = 0; i < Q.Num(); ++i) for (int32 a = 0; a < 2; ++a)
		{
			if (Q[i].Link[a] >= 0) { continue; }
			int32 Same = -1, SameA = 0, Any = -1, AnyA = 0, N = 0;
			for (int32 j = 0; j < Q.Num(); ++j) for (int32 b = 0; b < 2; ++b)
			{
				if (j == i || HalfEdge(Q[j], b) != HalfEdge(Q[i], a)) { continue; }
				++N; Any = j; AnyA = b;
				if (Q[j].Cell == Q[i].Cell) { Same = j; SameA = b; }
			}
			const int32 J = N == 1 ? Any : Same, B = N == 1 ? AnyA : SameA;
			if (J >= 0) { Q[i].Link[a] = J; Q[i].Back[a] = B; Q[J].Link[B] = i; Q[J].Back[B] = a; }
		}
		uint32 Seen = 0;
		for (int32 i = 0; i < Q.Num(); ++i)
		{
			if (Seen & (1u << i)) { continue; }
			TArray<int32, TInlineAllocator<12>> Ring;
			int32 In = 1, Cur = i;   // si entra dal mezzo spigolo 1 e si esce dallo 0
			const bool bFlip = Q[i].Sgn * (Q[i].QU ? 1 : -1) * (Q[i].QV ? 1 : -1) < 0;   // il giro, visto da fuori, e' antiorario: Unreal lo vuole al contrario
			while (Cur >= 0 && !(Seen & (1u << Cur)))
			{
				Seen |= 1u << Cur;
				const FQ& F = Q[Cur];
				if (!Ring.Num() || FMemory::Memcmp(Q[Ring.Last()].Off, F.Off, sizeof(F.Off)) != 0) { Ring.Add(Cur); }
				const int32 Go = 1 - In;
				In = F.Back[Go]; Cur = F.Link[Go];
			}
			while (Ring.Num() > 1 && FMemory::Memcmp(Q[Ring.Last()].Off, Q[Ring[0]].Off, sizeof(int32) * 3) == 0) { Ring.Pop(); }
			for (int32 k = 1; k + 1 < Ring.Num(); ++k)
			{
				const FQ* T[3] = { &Q[Ring[0]], &Q[Ring[k]], &Q[Ring[k + 1]] };
				FVector P3[3];
				for (int32 t = 0; t < 3; ++t) { P3[t] = FVector(T[t]->Off[0], T[t]->Off[1], T[t]->Off[2]); }
				if (FVector::CrossProduct(P3[1] - P3[0], P3[2] - P3[0]).IsNearlyZero()) { continue; }
				for (int32 t = 0; t < 3; ++t)
				{
					const FQ& F = *T[t == 0 ? 0 : (bFlip ? 3 - t : t)];
					FCornerFix::FPt X;
					for (int32 a = 0; a < 3; ++a) { X.Off[a] = (int8)F.Off[a]; X.N[a] = a == F.D ? (int8)F.Sgn : 0; }
					X.Cell = (uint8)F.Cell;
					Out.Pts.Add(X);
				}
			}
		}
	}

	const FCornerFix& CornerOf(uint8 Full, uint8 Cut)
	{
		// tutte le disposizioni, una volta sola
		static const TArray<FCornerFix> All = []()
		{
			TArray<FCornerFix> A;
			A.SetNum(65536);
			for (int32 F = 1; F < 255; ++F) for (int32 C = F; C > 0; C = (C - 1) & F) { MakeCorner((uint8)F, (uint8)C, A[F | (C << 8)]); }
			return A;
		}();
		return All[Full | (Cut << 8)];
	}

	// ----------------------------------------------------------------------
	// (Claude di Manu) LA PELLE LISCIA SOPRA I CUBI. Il mondo resta fatto di blocchi da mezzo metro (si cammina, si spara e si rompe su
	// quelli), ma quello che si vede e' la superficie vera che ci passa in mezzo: dove il terreno, una cupola o una torre rotonda fanno i
	// gradini, i vertici scivolano sulla superficie media e la luce ci corre sopra liscia. I muri dritti e i loro spigoli restano dritti
	// (li' ci pensano le smussature). Dove qualcosa e' stato ROTTO la pelle non c'e' piu': si vedono i cubi, come dentro ai soldati.
	// ----------------------------------------------------------------------
	struct FSkin
	{
		enum : uint8 { Full = 1, Natural = 2, Scar = 4, Glass = 8, Box = 16 };
		struct FPt { FVector3f Off; FVector3f N; bool bSoft; };
		static constexpr int32 Pad = 3;
		int32 NX = 0, NY = 0, NZ = 0, SX = 0, SY = 0, SZ = 0;
		TArray<uint8> Type;           // (Claude di Manu) che blocco e', per le cose sottili (EyeThinShapes.inl)
		bool bThin = false;
		FIntVector Org = FIntVector::ZeroValue;   // il primo blocco, nel mondo: la roccia spaccata deve combaciare da una sezione all'altra
		bool bRock = false;
		TArray<uint8> Cell, Row;      // le celle col bordo di tre; Row = sei celle in fila, un bit l'una
		TArray<int32> Id;             // un angolo per volta, calcolato la prima volta che serve
		TArray<FPt> Pts;

		void Init(int32 X, int32 Y, int32 Z)
		{
			NX = X; NY = Y; NZ = Z; SX = X + 2 * Pad; SY = Y + 2 * Pad; SZ = Z + 2 * Pad;
			Cell.Reset(); Cell.SetNumZeroed(SX * SY * SZ);
			Type.Reset(); Type.SetNumZeroed(SX * SY * SZ); bThin = false;
			Id.Reset(); Id.Init(INDEX_NONE, (NX + 1) * (NY + 1) * (NZ + 1));
			Pts.Reset();
		}
		FORCEINLINE int32 C(int32 X, int32 Y, int32 Z) const { return (X + Pad) + SX * ((Y + Pad) + SY * (Z + Pad)); }
		static uint8 Kind(uint8 T)
		{
			if (T == 255) { return Full | Natural; }
			if (IsThin(T)) { return 0; }
			const uint8 B = T & 0x7F;
			if (B == LeafDark || B == LeafGold || B == Rail) { return 0; }   // (foglie e ringhiere: le fa EyeThinShapes.inl)
			if (IsCrate(T) || B == GoodsRed || B == GoodsYellow || B == GoodsBlue || B == Lamp || B == Electronics) { return Full | Box; }   // casse e merce: scatole dritte
			return Full | (IsGrown(T) && B != Hull ? Natural : 0) | (Block(T).Surface == ESurface::Glass || Block(T).Emissive > 0.f ? Glass : 0);
		}
		void Close()
		{
			Row.SetNumUninitialized(Cell.Num());
			uint8 B = 0;
			for (int32 i = Cell.Num() - 1; i >= 0; --i) { B = ((B << 1) & 63) | (Cell[i] & 1); Row[i] = B; }   // il bit 0 e' la cella i
		}
		const FPt& At(int32 X, int32 Y, int32 Z)
		{
			int32& K = Id[X + (NX + 1) * (Y + (NY + 1) * Z)];
			if (K == INDEX_NONE) { K = Pts.Add(Make(X, Y, Z)); }
			return Pts[K];
		}
		FPt Make(int32 X, int32 Y, int32 Z) const
		{
			FPt R; R.Off = FVector3f::ZeroVector; R.N = FVector3f::ZeroVector; R.bSoft = false;
			uint8 All = 0xFF, Any = 0, Bits = 0;
			for (int32 o = 0; o < 8; ++o)
			{
				const uint8 V = Cell[C(X - 1 + (o & 1), Y - 1 + ((o >> 1) & 1), Z - 1 + (o >> 2))];
				if (V & Full) { Bits |= 1 << o; All &= V; }
				Any |= V;
			}
			if (Bits == 0 || Bits == 255 || (Any & (Scar | Box))) { return R; }   // rotto: si vedono i cubi
			const bool bNat = (All & Natural) != 0;
			if (!bNat)
			{
				// costruito: se per due blocchi in ogni direzione e' uno spigolo pulito (o un muro piano) resta com'e'
				bool bClean = true;
				for (int32 k = 0; k < 4 && bClean; ++k) for (int32 j = 0; j < 4; ++j)
				{
					const uint8 Rw = (Row[C(X - 2, Y - 2 + j, Z - 2 + k)]) & 15;
					const int32 Q = ((j >> 1) << 1) | ((k >> 1) << 2);
					const uint8 Want = ((Bits >> Q) & 1 ? 3 : 0) | ((Bits >> (Q + 1)) & 1 ? 12 : 0);
					if (Rw != Want) { bClean = false; break; }
				}
				if (bClean) { return R; }
				return Built(X, Y, Z);
			}
			// quanto e' pieno attorno (sei blocchi per lato, i vicini contano di piu') e da che parte
			static const float W[6] = { 1 / 32.f, 5 / 32.f, 10 / 32.f, 10 / 32.f, 5 / 32.f, 1 / 32.f };
			static const float D[6] = { -1 / 32.f, -4 / 32.f, -5 / 32.f, 5 / 32.f, 4 / 32.f, 1 / 32.f };
			struct FTab { float W[64], D[64]; FTab() { for (int32 i = 0; i < 64; ++i) { W[i] = D[i] = 0.f; for (int32 b = 0; b < 6; ++b) { if (i >> b & 1) { W[i] += FSkinW(b); D[i] += FSkinD(b); } } } } };
			static const FTab T;
			float F = 0.f, Gx = 0.f, Gy = 0.f, Gz = 0.f;
			for (int32 k = 0; k < 6; ++k) for (int32 j = 0; j < 6; ++j)
			{
				const uint8 Rw = Row[C(X - 3, Y - 3 + j, Z - 3 + k)];
				const float A = T.W[Rw], Wj = W[j], Wk = W[k];
				F += A * Wj * Wk; Gx += T.D[Rw] * Wj * Wk; Gy += A * D[j] * Wk; Gz += A * Wj * D[k];
			}
			const float G = FMath::Sqrt(Gx * Gx + Gy * Gy + Gz * Gz);
			if (G < 0.02f) { return R; }
			R.N = FVector3f(-Gx, -Gy, -Gz) / G;
			// quanto e' lontana la superficie media: il "pieno" sfumato di un piano segue una campana (larga 1,1 blocchi), qui si legge al
			// contrario. Sui pendii obliqui i vertici arrivano tutti sullo stesso piano (prima restava una griglia di puntini). Le cose
			// sottili (rami, cavi) non sono un piano: li' la spinta resta corta, se no si rovesciano.
			struct FFar { float V[129]; FFar() { int32 q = 0; for (int32 i = 0; i <= 128; ++i) { while (q < 480 && 1.f / (1.f + FMath::Exp(-1.5976f * ((q - 240) / 200.f / 1.1f) - 0.07056f * FMath::Pow((q - 240) / 200.f / 1.1f, 3.f))) < i / 128.f) { ++q; } V[i] = (q - 240) / 200.f; } } };
			static const FFar Far;
			const float Fi = FMath::Clamp(F, 0.f, 1.f) * 128.f;
			const int32 I0 = FMath::Min((int32)Fi, 127);
			const float Q = FMath::Lerp(Far.V[I0], Far.V[I0 + 1], Fi - I0);
			bool bCarved = bRock;   // scolpito: si liscia fino in fondo anche dove e' sottile (piume, corna, denti)
			for (int32 o = 0; o < 8 && bCarved; ++o) { if (Bits >> o & 1) { const uint8 Ty = Type[C(X - 1 + (o & 1), Y - 1 + ((o >> 1) & 1), Z - 1 + (o >> 2))], Tb = Ty & 0x7F; bCarved = IsCarved(Ty) || Tb == EggGlow || Tb == FungusGlow || Tb == JellyGlow || Tb == Chitin; } }
			const float Lim = (bCarved ? 0.8f : 0.5f) + (bCarved ? 0.3f : 0.6f) * FMath::Clamp((G / (0.3125f * FMath::Exp(-Q * Q / 2.42f)) - 0.65f) / 0.25f, 0.f, 1.f);
			R.Off = R.N * (FMath::Clamp(Q, -Lim, Lim) * (float)VoxelSize);
			R.bSoft = true;
			if (bRock)
			{
				int32 Stone = 0, Num = 0;
				for (int32 o = 0; o < 8; ++o) { if (Bits >> o & 1) { ++Num; Stone += IsStone(Type[C(X - 1 + (o & 1), Y - 1 + ((o >> 1) & 1), Z - 1 + (o >> 2))]) ? 1 : 0; } }
				if (Stone * 2 > Num) { Crag(FVector3f(Org.X + X, Org.Y + Y, Org.Z + Z), (float)Stone / Num, R); }
			}
			return R;
		}
		static bool IsStone(uint8 T)
		{
			struct FTab { bool B[256]; FTab() { for (int32 i = 0; i < 256; ++i) { const int32 b = i & 0x7F; B[i] = i != 255 && (b == Rock || b == DarkRock || b == Bedrock || b == Rubble); } } };
			static const FTab T0;
			return T0.B[T];
		}
		/** (Claude di Manu) la roccia si spacca a facce: ogni pezzo (circa due metri e mezzo, piu' largo che alto) ha il suo piano storto e la
		    sua sporgenza. Prima la pelle liscia faceva dune di sasso. Pareti molto, dove si cammina poco. */
		static void Crag(const FVector3f& P0, float How, FPt& R)
		{
			const FVector3f P(P0.X / 5.2f + 0.11f * P0.Z, P0.Y / 5.2f - 0.07f * P0.Z, P0.Z / 3.6f);
			const FIntVector B(FMath::FloorToInt(P.X), FMath::FloorToInt(P.Y), FMath::FloorToInt(P.Z));
			float Best = 1e9f; uint32 HB = 0; FVector3f DB = FVector3f::ZeroVector;
			for (int32 k = -1; k <= 1; ++k) for (int32 j = -1; j <= 1; ++j) for (int32 i = -1; i <= 1; ++i)
			{
				const uint32 H = Hash3(B.X + i, B.Y + j, B.Z + k, 0xC4A6u);
				const FVector3f D = P - FVector3f(B.X + i + 0.1f + 0.8f * ((H & 255) / 255.f), B.Y + j + 0.1f + 0.8f * ((H >> 8 & 255) / 255.f), B.Z + k + 0.1f + 0.8f * ((H >> 16 & 255) / 255.f));
				const float L = D.SizeSquared();
				if (L < Best) { Best = L; HB = H; DB = D; }
			}
			const uint32 H2 = Hash3((int32)HB, 7, 3, 0x51DEu);
			const FVector3f Tilt((H2 & 255) / 127.5f - 1.f, (H2 >> 8 & 255) / 127.5f - 1.f, (H2 >> 16 & 255) / 127.5f - 1.f);
			const float Steep = FMath::Clamp((0.93f - R.N.Z) / 0.35f, 0.f, 1.f), Amp = How * FMath::Lerp(0.10f, 0.46f, Steep);
			const float Hgt = FMath::Clamp(0.7f * ((HB >> 24) / 127.5f - 1.f) + 0.9f * (Tilt | DB), -1.f, 1.f);
			R.Off += R.N * (Hgt * Amp * (float)VoxelSize);
			const FVector3f Gr = Tilt * (0.9f * Amp / 4.6f) * 2.2f;   // un po' piu' della pendenza vera: la luce deve staccare le facce
			R.N = (R.N - (Gr - R.N * (Gr | R.N))).GetSafeNormal();
		}
		/** Quello che e' COSTRUITO: si guardano le sezioni (tre piani, una fila di blocchi per volta). Dove il profilo sale o scende a
		    scalini (almeno due di fila: cupole, torri tonde, anelli, pendenze, cornici) il vertice va sulla linea media; stanze, pilastri,
		    finestre, fasce e croci hanno un salto solo e restano dritti. Le cose sottili non si consumano: si segue il loro bordo. */
		FPt Built(int32 X, int32 Y, int32 Z) const
		{
			FPt R; R.Off = FVector3f::ZeroVector; R.N = FVector3f::ZeroVector; R.bSoft = false;
			const int32 St[3] = { 1, SX, SX * SY };
			const uint8* B = &Cell[C(X, Y, Z)];
			static const float W[3] = { 10.f, 5.f, 1.f };
			float Sum = 0.f;
			for (int32 a = 0; a < 3; ++a) for (int32 Lay = -1; Lay <= 0; ++Lay) for (int32 e = 0; e < 2; ++e)
			{
				const int32 d = (a + 1 + e) % 3, u = (a + 2 - e) % 3;
				const uint8* L = B + Lay * St[a];
				for (int32 s = -1; s <= 1; s += 2)
				{
					// l'altezza del bordo nella colonna U, la piu' vicina a From (100 = li' non c'e')
					auto Height = [&](int32 U, int32 From) -> int32
					{
						const uint8* Q = L + U * St[u];
						auto On = [&](int32 T) { return (Q[(s > 0 ? T : -1 - T) * St[d]] & Full) != 0; };
						static const int32 Try[5] = { 0, 1, -1, 2, -2 };
						for (int32 k = 0; k < 5; ++k)
						{
							const int32 H = From + Try[k];
							if (H >= -2 && H <= 2 && On(H - 1) && !On(H)) { return H; }
						}
						return 100;
					};
					int32 HL[3], HR[3], NL = 0, NR = 0;
					const int32 L0 = Height(-1, 0), R0 = Height(0, 0);
					if (L0 == 100 || R0 == 100 || (L0 != 0 && R0 != 0)) { continue; }
					HL[NL++] = L0; HR[NR++] = R0;
					uint32 Seen = (1u << (L0 + 2)) | (1u << (R0 + 2));
					while (NL < 3) { const int32 H = Height(-1 - NL, HL[NL - 1]); if (H == 100) { break; } HL[NL++] = H; Seen |= 1u << (H + 2); }
					while (NR < 3) { const int32 H = Height(NR, HR[NR - 1]); if (H == 100) { break; } HR[NR++] = H; Seen |= 1u << (H + 2); }
					if (FMath::CountBits(Seen) < 3) { continue; }
					const int32 M = FMath::Min(NL, NR);
					float O = 0.f, Ws = 0.f;
					for (int32 i = 0; i < M; ++i) { O += W[i] * 0.5f * (HL[i] + HR[i]); Ws += W[i]; }
					O /= Ws;
					const float Slope = (HR[M - 1] - HL[M - 1]) / (float)(2 * M - 1), K = 1.f / FMath::Square(1.f + Slope * Slope);
					R.Off[d] += K * s * O;
					FVector3f N = FVector3f::ZeroVector; N[d] = (float)s; N[u] = -Slope;
					R.N += N.GetSafeNormal() * K;
					Sum += K;
				}
			}
			if (Sum <= 0.f || !R.N.Normalize()) { R.Off = FVector3f::ZeroVector; R.N = FVector3f::ZeroVector; return R; }
			R.Off = R.Off / Sum;
			// poi il piano che passa meglio fra le sedici colonne attorno, viste dalla parte dove la parete guarda di piu': cupole e torri
			// restavano a squame (le sezioni una per una non bastano sui pendii obliqui)
			{
				int32 d = 0;
				for (int32 a = 1; a < 3; ++a) { if (FMath::Abs(R.N[a]) > FMath::Abs(R.N[d])) { d = a; } }
				const int32 s = R.N[d] > 0.f ? 1 : -1, u = (d + 1) % 3, v = (d + 2) % 3;
				const float Su = -R.N[u] / FMath::Abs(R.N[d]), Sv = -R.N[v] / FMath::Abs(R.N[d]);
				float S0 = 0.f, Sx = 0.f, Sy = 0.f, Sxx = 0.f, Sxy = 0.f, Syy = 0.f, B0 = 0.f, Bx = 0.f, By = 0.f;
				int32 Count = 0;
				for (int32 U = -2; U <= 1; ++U) for (int32 V = -2; V <= 1; ++V)
				{
					const float Pu = U + 0.5f, Pv = V + 0.5f, Want = Su * Pu + Sv * Pv;
					const uint8* Q = B + U * St[u] + V * St[v];
					auto On = [&](int32 T) { return (Q[(s > 0 ? T : -1 - T) * St[d]] & Full) != 0; };
					float Best = 100.f, Err = 1.3f;
					for (int32 H = -2; H <= 2; ++H)
					{
						const float E = FMath::Abs(H - Want);
						if (E <= Err && On(H - 1) && !On(H)) { Err = E; Best = (float)H; }
					}
					if (Best > 50.f) { continue; }
					const float Wt = FMath::Exp(-(Pu * Pu + Pv * Pv) / 3.f);
					S0 += Wt; Sx += Wt * Pu; Sy += Wt * Pv; Sxx += Wt * Pu * Pu; Sxy += Wt * Pu * Pv; Syy += Wt * Pv * Pv;
					B0 += Wt * Best; Bx += Wt * Best * Pu; By += Wt * Best * Pv;
					++Count;
				}
				const float C00 = Sxx * Syy - Sxy * Sxy, C01 = Sxy * Sy - Sx * Syy, C02 = Sx * Sxy - Sxx * Sy, Det = S0 * C00 + Sx * C01 + Sy * C02;
				if (Count >= 7 && Det > 1e-3f)
				{
					const float A0 = (B0 * C00 + Bx * C01 + By * C02) / Det;
					const float Au = (B0 * C01 + Bx * (S0 * Syy - Sy * Sy) + By * (Sx * Sy - S0 * Sxy)) / Det;
					const float Av = (B0 * C02 + Bx * (Sx * Sy - S0 * Sxy) + By * (S0 * Sxx - Sx * Sx)) / Det;
					FVector3f N; N[d] = (float)s; N[u] = -Au; N[v] = -Av;
					const float K = 1.f / N.Size();
					R.N = N * K;
					R.Off = R.N * (A0 * K);
				}
			}
			R.Off = R.Off.GetClampedToMaxSize(0.6f) * (float)VoxelSize;
			R.bSoft = true;
			return R;
		}
		static float FSkinW(int32 i) { static const float V[6] = { 1, 5, 10, 10, 5, 1 }; return V[i] / 32.f; }
		static float FSkinD(int32 i) { static const float V[6] = { -1, -4, -5, 5, 4, 1 }; return V[i] / 32.f; }
	};

#include "Terra/EyeFringe.inl"

	void MeshSection(const TArray<uint8>& P, int32 Section, const TArray<uint8>& Roof, bool bFine, FIntPoint Key, uint8 AirAround, FEyeVoxMeshData& M, FSkin* Skin)
	{
		M.Verts.Reset(); M.Tris.Reset(); M.Normals.Reset(); M.UVs.Reset(); M.Colors.Reset();
		auto Get = [&P](const int32* C) -> uint8 { return P[PIdx(C[0], C[1], C[2])]; };
		auto Solid = [&P](int32 X, int32 Y, int32 Z) -> int32 { return P[PIdx(X, Y, Z)] != 0 ? 1 : 0; };
		const double ZOff = Section * ChunkSize * VoxelSize;
		int32 Mask[ChunkSize * ChunkSize];
		// (Claude di Manu) smussati solo da vicino, nello stile che li vuole (EyeLook): da lontano non si vedrebbe la differenza
		const bool bCut = bFine && EyeLook::Bevels();
		if (EyeLook::Bevels()) { bFine = false; }   // niente cubetti sparsi che spuntano avvicinandosi: le facce sono pulite
		auto Cuts = [](uint8 T) { return T != 0 && T != 255 && !IsThin(T) && !IsSmoothBlock(T); };
		// le facciate (EyeFacade.inl): i vetri stanno in dentro
		static const bool bNoFacade = FParse::Param(FCommandLine::Get(), TEXT("EyeSenzaFacciate"));   // per confrontare
		const bool bFacade = bCut && !bNoFacade;
		FFacade Facade{ P, M, ZOff };
		// i colori della terra sfumano da un blocco all'altro: a ogni angolo la media di quello che c'e' attorno
		auto Earthy = [](uint8 T) { return T != 0 && T != 255 && !IsThin(T) && IsGrown(T) && Block(T).Emissive <= 0.f; };
		auto Blend = [&](const int32* L, uint8 Me, FLinearColor& Out)
		{
			if (!Skin || !Earthy(Me)) { return false; }
			FLinearColor S(0, 0, 0, 0); int32 N = 0; bool bMix = false;
			for (int32 o = 0; o < 8; ++o)
			{
				const uint8 T = P[PIdx(L[0] - 1 + (o & 1), L[1] - 1 + ((o >> 1) & 1), L[2] - 1 + (o >> 2))];
				if (!Earthy(T)) { continue; }
				bMix |= T != Me; S += BlockColor(T); ++N;
			}
			if (!bMix) { return false; }
			Out = S / (float)N;
			return true;
		};
		// lo spigolo del blocco C fra la faccia A e la faccia B (versi lungo due assi diversi): si smussa?
		auto EdgeCut = [&](const int32* C, int32 Ax, int32 As, int32 Bx, int32 Bs)
		{
			if (!Cuts(Get(C))) { return false; }
			int32 X[3] = { C[0], C[1], C[2] };
			X[Ax] += As; if (Get(X) != 0) { return false; }
			X[Bx] += Bs; if (Get(X) != 0) { return false; }
			X[Ax] -= As; return Get(X) == 0;
		};
		auto ShadeAt = [&](const int32* Q, int32 u, int32 v, int32 su, int32 sv)
		{
			int32 r1[3] = { Q[0], Q[1], Q[2] }; r1[u] += su;
			int32 r2[3] = { Q[0], Q[1], Q[2] }; r2[v] += sv;
			int32 r3[3] = { r1[0], r1[1], r1[2] }; r3[v] += sv;
			const int32 S1 = Get(r1) != 0, S2 = Get(r2) != 0;
			return (S1 && S2) ? 0 : 3 - (S1 + S2 + (Get(r3) != 0 ? 1 : 0));
		};

		for (int32 d = 0; d < 3; ++d)
		{
			const int32 u = (d + 1) % 3, v = (d + 2) % 3;
			for (int32 sgn = -1; sgn <= 1; sgn += 2)
			{
				FVector Normal = FVector::ZeroVector;
				Normal[d] = sgn;
				int32 ChipsLeft = bFine ? (d==2 ? (sgn>0 ? 240 : 0) : 48) : 0;
				for (int32 i = 0; i < ChunkSize; ++i)
				{
					bool bAny = false;
					for (int32 b = 0; b < ChunkSize; ++b)
					{
						for (int32 a = 0; a < ChunkSize; ++a)
						{
							int32 p[3]; p[d] = i; p[u] = a; p[v] = b;
							const uint8 Blk = Get(p);
							int32& K = Mask[a + b * ChunkSize];
							K = 0;
							if (Blk == 0 || Blk == 255) { continue; }
							int32 q[3] = { p[0], p[1], p[2] };
							q[d] += sgn;
							if (Get(q) != 0) { continue; }
							int32 Ao[4] = { 3, 3, 3, 3 };
							if (Block(Blk).Emissive <= 0.f)
							{
								for (int32 k = 0; k < 4; ++k)
								{
									const int32 su = (k == 1 || k == 2) ? 1 : -1;
									const int32 sv = (k >= 2) ? 1 : -1;
									int32 r1[3] = { q[0], q[1], q[2] }; r1[u] += su;
									int32 r2[3] = { q[0], q[1], q[2] }; r2[v] += sv;
									int32 r3[3] = { q[0], q[1], q[2] }; r3[u] += su; r3[v] += sv;
									const int32 S1 = Solid(r1[0], r1[1], r1[2]);
									const int32 S2 = Solid(r2[0], r2[1], r2[2]);
									const int32 C = Solid(r3[0], r3[1], r3[2]);
									Ao[k] = (S1 && S2) ? 0 : 3 - (S1 + S2 + C);
								}
							}
							// l'aria davanti alla faccia e' sotto il cielo? allora li' ci piove
							const int32 Kind = Block(Blk).Emissive > 0.f ? GlowKind(Blk) : (q[2] + Section * ChunkSize > Roof[(q[0] + 1) + PadN * (q[1] + 1)] ? 1 : 0);
							K = (Blk + 1) | (Ao[0] << 9) | (Ao[1] << 11) | (Ao[2] << 13) | (Ao[3] << 15) | (Kind << 17);
							if (Skin)
							{
								int32 L[3]; L[d] = i + (sgn > 0 ? 1 : 0);
								for (int32 k = 0; k < 4; ++k)
								{
									L[u] = a + ((k == 1 || k == 2) ? 1 : 0); L[v] = b + (k >= 2 ? 1 : 0);
									const FSkin::FPt& S = Skin->At(L[0], L[1], L[2]);
									if (S.bSoft && (S.Off.SizeSquared() > 0.25f || FMath::Abs(S.N[d]) < 0.995f)) { K |= 1 << 24; break; }
									FLinearColor Mx;
									if (Blend(L, Blk, Mx)) { K |= 1 << 24; break; }
								}
							}
							if (bCut)
							{
								// i lati della faccia che si ritirano: -u +u -v +v
								if (EdgeCut(p, d, sgn, u, -1)) { K |= 1 << 20; }
								if (EdgeCut(p, d, sgn, u, 1)) { K |= 1 << 21; }
								if (EdgeCut(p, d, sgn, v, -1)) { K |= 1 << 22; }
								if (EdgeCut(p, d, sgn, v, 1)) { K |= 1 << 23; }
							}
							if (bFacade && Facade.Pane(p, d, sgn)) { K |= 1 << 25; }
							bAny = true;
						}
					}
					if (!bAny) { continue; }

					const int32 D = i + (sgn > 0 ? 1 : 0);
					for (int32 b = 0; b < ChunkSize; ++b)
					{
						for (int32 a = 0; a < ChunkSize;)
						{
							const int32 K = Mask[a + b * ChunkSize];
							if (!K) { ++a; continue; }
							// i blocchi naturali si uniscono al massimo 2x2: le normali morbide non si stirano su 10 metri
							const int32 MaxRun = Skin ? ((K >> 24) & 1 ? 1 : (IsGrown((uint8)((K & 0x1FF) - 1)) ? 4 : ChunkSize)) : IsSmoothBlock((uint8)((K & 0x1FF) - 1)) ? 1 : ChunkSize;   // (ogni vertice naturale si muove: niente quad lunghi)
							int32 W = 1;
							while (a + W < ChunkSize && W < MaxRun && Mask[a + W + b * ChunkSize] == K) { ++W; }
							int32 H = 1;
							for (; b + H < ChunkSize && H < MaxRun; ++H)
							{
								bool bRow = true;
								for (int32 k = 0; k < W; ++k)
								{
									if (Mask[a + k + (b + H) * ChunkSize] != K) { bRow = false; break; }
								}
								if (!bRow) { break; }
							}
							for (int32 hh = 0; hh < H; ++hh)
							{
								for (int32 k = 0; k < W; ++k) { Mask[a + k + (b + hh) * ChunkSize] = 0; }
							}

							const uint8 Blk = (uint8)((K & 0x1FF) - 1);
							const int32 Ao[4] = { (K >> 9) & 3, (K >> 11) & 3, (K >> 13) & 3, (K >> 15) & 3 };
							const double Sky = (K >> 17) & 7;
							const FBlockInfo& Info = Block(Blk);
							const FLinearColor Base = BlockColor(Blk);
							const bool bSoft = IsSmoothBlock(Blk);
							const int32 CU[4] = { a, a + W, a + W, a };
							const int32 CV[4] = { b, b, b + H, b + H };
							const int32 V0 = M.Verts.Num();
							for (int32 k = 0; k < 4; ++k)
							{
								FVector Pos;
								Pos[d] = D * VoxelSize - ((K >> 25) & 1 ? sgn * FFacade::In : 0.0);
								Pos[u] = CU[k] * VoxelSize;
								Pos[v] = CV[k] * VoxelSize;
								if ((K >> 20) & 15)
								{
									if (k == 0 || k == 3) { if (K & (1 << 20)) { Pos[u] += Bevel; } } else if (K & (1 << 21)) { Pos[u] -= Bevel; }
									if (k < 2) { if (K & (1 << 22)) { Pos[v] += Bevel; } } else if (K & (1 << 23)) { Pos[v] -= Bevel; }
								}
								Pos.Z += ZOff;
								M.Verts.Add(Pos);
								FVector Nrm = Normal;
								float AoK = AOLevel[Ao[k]];
								if (Skin)
								{
									int32 L[3]; L[d] = D; L[u] = CU[k]; L[v] = CV[k];
									const FSkin::FPt& S = Skin->At(L[0], L[1], L[2]);
									if (S.bSoft)
									{
										M.Verts.Last() += FVector(S.Off);
										const FVector Gr(S.N);
										if (FVector::DotProduct(Gr, Normal) > 0.08f) { Nrm = (Normal * 0.12f + Gr * 0.88f).GetSafeNormal(); }
										AoK = FMath::Lerp(1.f, AoK, IsGrown(Blk) ? 0.12f : 0.4f);   // il gradino non c'e' piu': via anche la sua ombra
									}
								}
								else if (bSoft)
								{
									// la normale dal "pieno" attorno allo spigolo (gli 8 blocchi che lo toccano): i gradini diventano pendii
									int32 L[3]; L[d] = D; L[u] = CU[k]; L[v] = CV[k];
									FVector Gr = FVector::ZeroVector;
									int32 NSolid = 0;
									bool bAllNatural = true;
									for (int32 o = 0; o < 8; ++o)
									{
										const int32 ox = o & 1, oy = (o >> 1) & 1, oz = (o >> 2) & 1;
										const uint8 Nb = P[PIdx(L[0] - 1 + ox, L[1] - 1 + oy, L[2] - 1 + oz)];
										if (Nb != 0)
										{
											Gr -= FVector(ox - 0.5f, oy - 0.5f, oz - 0.5f);
											++NSolid;
											if (!IsSmoothBlock(Nb)) { bAllNatural = false; }
										}
									}
									if (Gr.SizeSquared() > 0.01f)
									{
										Gr.Normalize();
										// e anche la forma: il vertice scivola verso la superficie media (spigoli tondi,
										// gradini in pendio). Solo dove attorno e' tutto naturale: contro muri e
										// costruzioni resta fermo, cosi' non si aprono fessure.
										if (bAllNatural && NSolid > 0 && NSolid < 8)
										{
											M.Verts.Last() += Gr * ((NSolid / 8.f) - 0.5f) * VoxelSize * 1.15f;
										}
										if (FVector::DotProduct(Gr, Normal) > 0.15f) { Nrm = (Normal * 0.25f + Gr * 0.75f).GetSafeNormal(); }
									}
								}
								M.Normals.Add(Nrm);
								FLinearColor C = Base;
								if (Skin && (K >> 24) & 1) { int32 L[3]; L[d] = D; L[u] = CU[k]; L[v] = CV[k]; Blend(L, Blk, C); }
								C *= AoK;
								C.A = Info.Emissive;
								M.Colors.Add(C);
								M.UVs.Add(FVector2D(BlockPattern(Blk), Sky));
							}
							const bool bDiag13 = (Ao[0] + Ao[2]) < (Ao[1] + Ao[3]);
							if (sgn > 0)
							{
								if (bDiag13) { M.Tris.Append({ V0, V0 + 3, V0 + 1, V0 + 1, V0 + 3, V0 + 2 }); }
								else { M.Tris.Append({ V0, V0 + 3, V0 + 2, V0, V0 + 2, V0 + 1 }); }
							}
							else
							{
								if (bDiag13) { M.Tris.Append({ V0, V0 + 1, V0 + 3, V0 + 1, V0 + 2, V0 + 3 }); }
								else { M.Tris.Append({ V0, V0 + 2, V0 + 3, V0, V0 + 1, V0 + 2 }); }
							}
							// (Claude di Manu) le strisce sugli spigoli: ognuna la fa la faccia con l'asse piu' piccolo delle due, blocco per blocco quanto e' lungo il lato
							for (int32 e = 0; ((K >> 20) & 15) && e < 4; ++e)
							{
								if (!(K & (1 << (20 + e)))) { continue; }
								const int32 Ex = e < 2 ? u : v, Es = (e & 1) ? 1 : -1, Run = e < 2 ? v : u;   // l'altra faccia guarda lungo Ex; lo spigolo corre lungo Run
								if (d > Ex) { continue; }
								const int32 L0 = e < 2 ? b : a, L1 = e < 2 ? b + H : a + W;
								int32 Lo[3], Hi[3];
								Lo[d] = Hi[d] = i; Lo[Ex] = Hi[Ex] = e == 0 ? a : (e == 1 ? a + W - 1 : (e == 2 ? b : b + H - 1)); Lo[Run] = L0; Hi[Run] = L1 - 1;
								const double PD = D * VoxelSize, PE = (Lo[Ex] + (Es > 0 ? 1 : 0)) * VoxelSize;
								// dove finiscono le due facce, ai due capi
								auto EndOf = [&](const int32* C, int32 Ax, int32 As, int32 Rs) { return (C[Run] + (Rs > 0 ? 1 : 0)) * VoxelSize - (EdgeCut(C, Ax, As, Run, Rs) ? Rs * Bevel : 0.0); };
								const int32 S0 = M.Verts.Num();
								FVector NE = FVector::ZeroVector; NE[Ex] = Es;
								for (int32 k = 0; k < 4; ++k)
								{
									const bool bMine = k == 0 || k == 3, bHi = k >= 2;      // 0 mia-inizio, 1 sua-inizio, 2 sua-fine, 3 mia-fine
									const int32* C = bHi ? Hi : Lo;
									FVector Pos;
									Pos[d] = PD - (bMine ? 0.0 : sgn * Bevel);
									Pos[Ex] = PE - (bMine ? Es * Bevel : 0.0);
									Pos[Run] = bMine ? EndOf(C, d, sgn, bHi ? 1 : -1) : EndOf(C, Ex, Es, bHi ? 1 : -1);
									Pos.Z += ZOff;
									FVector Bent = bMine ? Normal : NE;
									if (Skin)
									{
										int32 L[3]; L[d] = D; L[Ex] = Lo[Ex] + (Es > 0 ? 1 : 0); L[Run] = bHi ? L1 : L0;
										const FSkin::FPt& S = Skin->At(L[0], L[1], L[2]);
										Pos += FVector(S.Off);
										// sulla pelle liscia la striscia ha la luce della pelle, non quella dello spigolo
										if (S.bSoft && FVector::DotProduct(FVector(S.N), Bent) > 0.08f) { Bent = (Bent * 0.12f + FVector(S.N) * 0.88f).GetSafeNormal(); }
									}
									M.Verts.Add(Pos);
									M.Normals.Add(Bent);
									int32 Air[3] = { C[0], C[1], C[2] };
									Air[bMine ? d : Ex] += bMine ? sgn : Es;
									FLinearColor Cl = Base * (Info.Emissive > 0.f ? 1.f : AOLevel[ShadeAt(Air, bMine ? Ex : d, Run, bMine ? Es : sgn, bHi ? 1 : -1)]);
									Cl.A = Info.Emissive;
									M.Colors.Add(Cl);
									M.UVs.Add(FVector2D(BlockPattern(Blk), Sky));
								}
								const FVector G = FVector::CrossProduct(M.Verts[S0 + 1] - M.Verts[S0], M.Verts[S0 + 3] - M.Verts[S0]);
								if (FVector::DotProduct(G, Normal + NE) > 0.0) { M.Tris.Append({ S0, S0 + 2, S0 + 1, S0, S0 + 3, S0 + 2 }); }
								else { M.Tris.Append({ S0, S0 + 1, S0 + 2, S0, S0 + 2, S0 + 3 }); }
							}
							// Griglia da 12,5 cm. Coordinate globali, stesso disegno anche dopo uno scavo.
							if (ChipsLeft && !IsThin(Blk) && Info.Emissive<=0.f && Info.Surface!=ESurface::Glass)
							{
								const FVector2D UV = M.UVs[V0];
								for (int32 Y=0; Y<H && ChipsLeft; ++Y)
								for (int32 X=0; X<W && ChipsLeft; ++X)
								{
									int32 Cell[3]; Cell[d]=i; Cell[u]=a+X; Cell[v]=b+Y;
									uint32 Hash = (uint32(Key.X)*32u+uint32(Cell[0]))*73856093u
										^ (uint32(Key.Y)*32u+uint32(Cell[1]))*19349663u
										^ uint32(Section*ChunkSize+Cell[2])*83492791u ^ uint32(d*2+(sgn>0));
									Hash ^= Hash>>16; Hash *= 0x7feb352du; Hash ^= Hash>>15;
									if ((Hash&15u) >= (bSoft ? 4u : 2u)) { continue; }
									const double U = (X+(double((Hash>>4)&3u)+0.5)*0.25)/W;
									const double V = (Y+(double((Hash>>6)&3u)+0.5)*0.25)/H;
									// Interpolazione sul triangolo effettivo, anche per i pendii smussati.
									const FVector& A = M.Verts[V0];
									const FVector& B = M.Verts[V0+1];
									const FVector& C = M.Verts[V0+2];
									const FVector& E = M.Verts[V0+3];
									const FVector Anchor = bDiag13
										? (U+V<=1.0 ? A+(B-A)*U+(E-A)*V : C+(E-C)*(1.0-U)+(B-C)*(1.0-V))
										: (U>=V ? A+(B-A)*(U-V)+(C-A)*V : A+(E-A)*(V-U)+(C-A)*U);
									const double Half = (bSoft && (Hash&256u)) ? VoxelSize/8.0 : VoxelSize/16.0;
									FLinearColor Tint = Base*((Hash&512u) ? 1.14f : 0.82f);
									Tint *= 0.25f*(AOLevel[Ao[0]]+AOLevel[Ao[1]]+AOLevel[Ao[2]]+AOLevel[Ao[3]]);
									Tint.A = Info.Emissive;
									AddChip(M,Anchor-Normal*(Half*0.28),Half,d,sgn,Tint,UV);
									--ChipsLeft;
								}
							}
							a += W;
						}
					}
				}
			}
		}
		if (!bCut) { return; }
		if (bFacade) { Facade.Build(); }
		static const bool bNoFringe = FParse::Param(FCommandLine::Get(), TEXT("EyeSenzaBordi"));   // per confrontare
		if (!bNoFringe) { FFringe{ P, M, Skin, Roof, Key, Section, ZOff }.Build(); }
		// i tappi negli angoli (ogni punto appartiene alla sezione che lo ha come angolo basso; quelli sul bordo alto li fa la vicina, se non e' tutta aria)
		for (int32 z = 0; z <= ChunkSize; ++z) for (int32 y = 0; y <= ChunkSize; ++y) for (int32 x = 0; x <= ChunkSize; ++x)
		{
			const int32 Owner = (x >> 5) | ((y >> 5) << 1) | ((z >> 5) << 2);
			if (Owner && !((AirAround >> Owner) & 1)) { continue; }
			uint8 T[8], Full = 0, Cut = 0;
			for (int32 o = 0; o < 8; ++o)
			{
				T[o] = P[PIdx(x - 1 + (o & 1), y - 1 + ((o >> 1) & 1), z - 1 + (o >> 2))];
				if (T[o] != 0) { Full |= 1 << o; if (Cuts(T[o])) { Cut |= 1 << o; } }
			}
			if (Full == 0 || Full == 255 || Cut == 0) { continue; }
			const FCornerFix& Fix = CornerOf(Full, Cut);
			const FSkin::FPt* Sk = Skin ? &Skin->At(x, y, z) : nullptr;
			const FVector Slide = Sk ? FVector(Sk->Off) : FVector::ZeroVector, SkN = Sk && Sk->bSoft ? FVector(Sk->N) : FVector::ZeroVector;
			for (int32 k = 0; k < Fix.Pts.Num(); ++k)
			{
				const FCornerFix::FPt& X = Fix.Pts[k];
				const uint8 Blk = T[X.Cell] == 255 ? (uint8)Concrete : T[X.Cell];
				FVector Pos(x * VoxelSize + X.Off[0] * Bevel, y * VoxelSize + X.Off[1] * Bevel, z * VoxelSize + X.Off[2] * Bevel + ZOff);
				Pos += Slide;
				M.Tris.Add(M.Verts.Num());
				M.Verts.Add(Pos);
				const FVector Nk(X.N[0], X.N[1], X.N[2]);
				M.Normals.Add(FVector::DotProduct(SkN, Nk) > 0.08f ? (Nk * 0.12f + SkN * 0.88f).GetSafeNormal() : Nk);
				FLinearColor C = BlockColor(Blk);
				C.A = Block(Blk).Emissive;
				M.Colors.Add(C);
				const bool bWet = C.A <= 0.f && z + Section * ChunkSize > Roof[(FMath::Min(x, ChunkSize - 1) + 1) + PadN * (FMath::Min(y, ChunkSize - 1) + 1)];
				M.UVs.Add(FVector2D(BlockPattern(Blk), C.A > 0.f ? GlowKind(Blk) : (bWet ? 1 : 0)));
			}
		}
	}

#include "Terra/EyeThinShapes.inl"

	/** Quello che serve per la mesh di una colonna: lei e le otto attorno, com'erano quando e' partito il lavoro. */
	struct FVoxShot
	{
		FEyeVoxSection S[3][3][SectionsPerColumn];
		TArray<uint8> Roof[3][3];
		TSharedPtr<TSet<int32>, ESPMode::ThreadSafe> Scars[3][3];
		bool bHas[3][3] = {};
		FIntPoint Key;
		uint8 Mask = 0;
		bool bFine = false;
	};

	/** I blocchi della sezione col bordo di uno (34^3), dalle nove colonne. */
	void PadSection(const FVoxShot& W, int32 Section, TArray<uint8>& Out)
	{
		Out.SetNumUninitialized(PadVolume);
		for (int32 z = -1; z <= ChunkSize; ++z)
		{
			const int32 Z = Section * ChunkSize + z;
			if (Z < 0 || Z >= WorldHeight) { FMemory::Memset(Out.GetData() + PIdx(-1, -1, z), Z < 0 ? (uint8)Bedrock : (uint8)0, PadN * PadN); continue; }
			const int32 s = Z >> 5, lz = Z & 31;
			for (int32 y = -1; y <= ChunkSize; ++y)
			{
				const int32 oy = y < 0 ? 0 : (y >= ChunkSize ? 2 : 1), ly = y & 31;
				uint8* Dst = Out.GetData() + PIdx(-1, y, z);
				Dst[0] = W.bHas[oy][0] ? W.S[oy][0][s].Get(Idx(ChunkSize - 1, ly, lz)) : 255;
				Dst[ChunkSize + 1] = W.bHas[oy][2] ? W.S[oy][2][s].Get(Idx(0, ly, lz)) : 255;
				if (!W.bHas[oy][1]) { FMemory::Memset(Dst + 1, 255, ChunkSize); continue; }
				const FEyeVoxSection& C = W.S[oy][1][s];
				if (C.Data.IsValid()) { FMemory::Memcpy(Dst + 1, C.Data->GetData() + Idx(0, ly, lz), ChunkSize); }
				else { FMemory::Memset(Dst + 1, C.Uniform, ChunkSize); }
			}
		}
		// (Claude di Manu) lo scafo della navetta posata lo disegna il suo modello: qui e' aria
		for (uint8& B : Out) { if ((B & 0x7F) == HiddenHull) { B = 0; } }
	}

	/** Le celle per la pelle liscia: la sezione col bordo di tre, e dove e' stato rotto qualcosa. */
	void SkinSection(const FVoxShot& W, int32 Section, FSkin& Out)
	{
		Out.Init(ChunkSize, ChunkSize, ChunkSize);
		uint8 Kinds[256];
		bool Slim[256];
		for (int32 T = 0; T < 256; ++T) { Slim[T] = FThinShapes::KindOf((uint8)T) != FThinShapes::None; }
		static const bool bNoCrag = FParse::Param(FCommandLine::Get(), TEXT("EyeSenzaRoccia"));   // per confrontare
		Out.bRock = !bNoCrag; Out.Org = FIntVector(W.Key.X * ChunkSize, W.Key.Y * ChunkSize, Section * ChunkSize);
		for (int32 T = 0; T < 256; ++T) { Kinds[T] = (T != 255 && (T & 0x7F) >= NumBlocks) ? (uint8)FSkin::Full : FSkin::Kind((uint8)T); }
		constexpr int32 R = FSkin::Pad;
		for (int32 z = -R; z < ChunkSize + R; ++z)
		{
			const int32 Z = Section * ChunkSize + z;
			if (Z >= WorldHeight) { continue; }
			const int32 s = Z >> 5, lz = Z & 31;
			for (int32 y = -R; y < ChunkSize + R; ++y)
			{
				const int32 oy = y < 0 ? 0 : (y >= ChunkSize ? 2 : 1), ly = y & 31;
				uint8* Dst = Out.Cell.GetData() + Out.C(-R, y, z);
				if (Z < 0) { FMemory::Memset(Dst, FSkin::Full | FSkin::Natural, ChunkSize + 2 * R); continue; }
				for (int32 ox = 0; ox < 3; ++ox)
				{
					const int32 X0 = ox == 0 ? -R : (ox == 1 ? 0 : ChunkSize), X1 = ox == 0 ? 0 : (ox == 1 ? ChunkSize : ChunkSize + R);
					uint8* To = Dst + X0 + R;
					if (!W.bHas[oy][ox]) { FMemory::Memset(To, FSkin::Full | FSkin::Natural, X1 - X0); continue; }
					const FEyeVoxSection& C = W.S[oy][ox][s];
					uint8* Ty = Out.Type.GetData() + (To - Out.Cell.GetData());
					if (!C.Data.IsValid()) { FMemory::Memset(To, Kinds[C.Uniform], X1 - X0); FMemory::Memset(Ty, C.Uniform, X1 - X0); continue; }
					const uint8* Src = C.Data->GetData() + Idx(X0 & 31, ly, lz);
					for (int32 x = X0; x < X1; ++x) { Out.bThin |= Slim[*Src]; *Ty++ = *Src; *To++ = Kinds[*Src++]; }
				}
			}
		}
		for (int32 oy = 0; oy < 3; ++oy) for (int32 ox = 0; ox < 3; ++ox)
		{
			if (!W.Scars[oy][ox].IsValid()) { continue; }
			for (const int32 K : *W.Scars[oy][ox])
			{
				const int32 x = (K & 31) + (ox - 1) * ChunkSize, y = ((K >> 5) & 31) + (oy - 1) * ChunkSize, z = (K >> 10) - Section * ChunkSize;
				if (x < -R || y < -R || z < -R || x >= ChunkSize + R || y >= ChunkSize + R || z >= ChunkSize + R) { continue; }
				Out.Cell[Out.C(x, y, z)] |= FSkin::Scar;
			}
		}
		Out.Close();
	}

	TSharedPtr<FEyeVoxColumnMesh> MeshColumn(const FVoxShot& W)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(EyeVoxel_Mesh);
		TSharedPtr<FEyeVoxColumnMesh> Out = MakeShared<FEyeVoxColumnMesh>();
		// i tetti, col bordo di un blocco delle colonne vicine (dove non c'e' ancora niente: cielo aperto)
		TArray<uint8> Roof;
		Roof.Init(0, PadN * PadN);
		for (int32 y = -1; y <= ChunkSize; ++y) for (int32 x = -1; x <= ChunkSize; ++x)
		{
			const TArray<uint8>& R = W.Roof[y < 0 ? 0 : (y >= ChunkSize ? 2 : 1)][x < 0 ? 0 : (x >= ChunkSize ? 2 : 1)];
			if (R.Num()) { Roof[(x + 1) + PadN * (y + 1)] = R[(x & 31) + ChunkSize * (y & 31)]; }
		}
		TArray<uint8> P;
		FEyeVoxMeshData M;
		FSkin Skin;
		const bool bSkin = EyeLook::Bevels();
		for (int32 s = 0; s < SectionsPerColumn; ++s)
		{
			const FEyeVoxSection& Me = W.S[1][1][s];
			if (!(W.Mask & (1 << s)) || (!Me.Data.IsValid() && Me.Uniform == 0)) { continue; }   // aria: niente da disegnare
			PadSection(W, s, P);
			// quali vicine verso l'alto (x, y, z) sono tutte aria: non si disegnano, quindi i loro angoli li fa questa
			uint8 AirAround = 0;
			for (int32 o = 1; o < 8 && W.bFine; ++o)
			{
				const int32 oy = 1 + ((o >> 1) & 1), ox = 1 + (o & 1), sz = s + (o >> 2);
				if (sz >= SectionsPerColumn || (W.bHas[oy][ox] && !W.S[oy][ox][sz].Data.IsValid() && W.S[oy][ox][sz].Uniform == 0)) { AirAround |= 1 << o; }
			}
			if (bSkin) { SkinSection(W, s, Skin); }
			static const bool bNoThin = FParse::Param(FCommandLine::Get(), TEXT("EyeSenzaRami"));   // per confrontare
			FEyeVoxMeshData Slim;
			if (bSkin && !bNoThin) { FThinShapes{ Skin, P, Slim, W.Key, s, s * ChunkSize * (double)VoxelSize, W.bFine }.Build(); }
			MeshSection(P, s, Roof, W.bFine, W.Key, AirAround, M, bSkin ? &Skin : nullptr);
			if (Slim.Verts.Num())
			{
				const int32 V0 = M.Verts.Num();
				M.Verts.Append(Slim.Verts); M.Normals.Append(Slim.Normals); M.UVs.Append(Slim.UVs); M.Colors.Append(Slim.Colors);
				for (const int32 I : Slim.Tris) { M.Tris.Add(V0 + I); }
			}
			Out->Parts[s] = UEyeMesh::Prepare(M.Verts, M.Tris, M.Normals, M.UVs, M.Colors, true);
		}
		return Out;
	}

	/** Terreno lontano: griglia di altezze dal generatore, con il buco dove ci sono i voxel. */
	TSharedPtr<FEyeVoxMeshData> BuildFar(const FGenerator Gen, FVector Center, double Extent, double Step, double Hole, double Drop)
	{
		TSharedPtr<FEyeVoxMeshData> Out = MakeShared<FEyeVoxMeshData>();
		FEyeVoxMeshData& M = *Out;
		const int32 Pl = PlanetAtWorld(Center.X);
		const int32 N = FMath::RoundToInt(2.0 * Extent / Step) + 1;
		TArray<float> H;
		H.SetNum(N * N);
		TArray<FLinearColor> Col;
		Col.SetNum(N * N);
		for (int32 j = 0; j < N; ++j)
		{
			for (int32 i = 0; i < N; ++i)
			{
				const double X = Center.X - Extent + i * Step, Y = Center.Y - Extent + j * Step;
				const FColumnSample S = Gen.SampleNow(FMath::FloorToInt(X / VoxelSize), FMath::FloorToInt(Y / VoxelSize));
				H[i + j * N] = S.Height * VoxelSize - Drop;
				FLinearColor C = Block(S.Biome == EBiome::City ? (uint8)ConcreteDark : S.Top).Color;
				if (S.Biome == EBiome::City && S.CityWeight <= 0.5f) { C = FMath::Lerp(C, Block(S.Top).Color, 0.5f); }   // (Claude di Manu) il clima sopra la citta' infinita
				if (S.Biome == EBiome::EyeForest) { C = FMath::Lerp(C, Block(Bark).Color, 0.35f); }
				if (S.Biome == EBiome::Fungal) { C = FMath::Lerp(C, Block(FungusCap).Color, 0.3f); }
				Col[i + j * N] = C;
			}
		}
		TArray<int32> Map;
		Map.Init(-1, N * N);
		auto Vert = [&](int32 i, int32 j) -> int32
		{
			int32& Id = Map[i + j * N];
			if (Id >= 0) { return Id; }
			Id = M.Verts.Num();
			const double X = -Extent + i * Step, Y = -Extent + j * Step;
			M.Verts.Add(FVector(X, Y, H[i + j * N]));
			const float hx = H[FMath::Min(i + 1, N - 1) + j * N] - H[FMath::Max(i - 1, 0) + j * N];
			const float hy = H[i + FMath::Min(j + 1, N - 1) * N] - H[i + FMath::Max(j - 1, 0) * N];
			M.Normals.Add(FVector(-hx, -hy, 2.0 * Step).GetSafeNormal());
			M.Colors.Add(Col[i + j * N]);
			M.UVs.Add(EyeGroundMap::UV(Pl, Center.X + X, Center.Y + Y));   // (Claude di Manu) la mappa vera del pianeta
			return Id;
		};
		const double Hole2 = Hole * Hole;
		for (int32 j = 0; j < N - 1; ++j)
		{
			for (int32 i = 0; i < N - 1; ++i)
			{
				bool bAllIn = true;
				for (int32 k = 0; k < 4 && bAllIn; ++k)
				{
					const double X = -Extent + (i + (k & 1)) * Step, Y = -Extent + (j + (k >> 1)) * Step;
					bAllIn = (X * X + Y * Y) < Hole2;
				}
				if (bAllIn) { continue; }
				const int32 A = Vert(i, j), B = Vert(i + 1, j), C = Vert(i, j + 1), E = Vert(i + 1, j + 1);
				// U = +X, V = +Y, U x V = +Z: davanti con {A,C,B},{B,C,E}
				M.Tris.Append({ A, C, B, B, C, E });
			}
		}
		return Out;
	}
}

/** (Claude di Manu) I palazzi lontani, pronti da mettere nella scena (fatti in un altro thread). */
struct FEyeFarCity
{
	TArray<FTransform> Xf[2];      // scatole, cilindri
	TArray<float> Data[2];
};

AEyeVoxelWorld::AEyeVoxelWorld()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	FarNear = CreateDefaultSubobject<UEyeMesh>(TEXT("FarNear"));
	FarNear->SetupAttachment(RootComponent);
	FarFar = CreateDefaultSubobject<UEyeMesh>(TEXT("FarFar"));
	FarFar->SetupAttachment(RootComponent);
	FarNear->SetVisibleInRayTracing(false);   // (Claude di Manu) sta sotto il suolo vero: ai raggi della luce darebbe fastidio
	FarFar->SetVisibleInRayTracing(false);
	for (UEyeMesh* F : { FarNear.Get(), FarFar.Get() })
	{
		F->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		F->SetCastShadow(false);
		F->SetAbsolute(true, true, true);
	}


	Water = CreateDefaultSubobject<UEyeMesh>(TEXT("Mare"));
	Water->SetupAttachment(RootComponent);
	Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Water->SetCastShadow(false);
	Water->SetAbsolute(true, true, true);
}

AEyeVoxelWorld* AEyeVoxelWorld::Get(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	static TWeakObjectPtr<AEyeVoxelWorld> Cached;
	if (Cached.IsValid() && Cached->GetWorld() == World)
	{
		return Cached.Get();
	}
	for (TActorIterator<AEyeVoxelWorld> It(World); It; ++It)
	{
		Cached = *It;
		return *It;
	}
	return nullptr;
}

void AEyeVoxelWorld::BeginPlay()
{
	Super::BeginPlay();
	Gen.Seed = (uint32)Seed;
	EyeBase::Reset();   // (Claude di Manu) le caserme come all'inizio della guerra: poi le mette a posto chi ospita
	EyeDeep::Clear(); FGenerator::ForgetLots();   // la citta' sepolta c'e' solo se la campagna la accende
	VoxelMaterial = EyeAssets::Material(TEXT("M_Voxel"));
	FarMat = UMaterialInstanceDynamic::Create(EyeAssets::Material(TEXT("M_PlanetSurface")), this);
	FarNear->SetMaterial(0, FarMat);
	FarFar->SetMaterial(0, FarMat);
	CityMat = UMaterialInstanceDynamic::Create(EyeAssets::Material(TEXT("M_FarCity")), this);
	for (int32 k = 0; k < 2; ++k)
	{
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this);
		C->SetupAttachment(RootComponent);
		C->SetAbsolute(true, true, true);
		C->SetStaticMesh(EyeAssets::Shape(k ? TEXT("Cylinder") : TEXT("Cube")));
		C->SetVisibleInRayTracing(false);   // (Claude di Manu) fuori dai raggi della luce
		C->SetMaterial(0, CityMat);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetNumCustomDataFloats(10);
		C->bNeverDistanceCull = true;
		C->SetBoundsScale(2.f);
		C->SetVisibility(false);
		C->RegisterComponent();
		(k ? CityRound : CityBox) = C;
	}
	{
		// (Claude di Manu) il mare: cerchi sempre piu' larghi attorno a te, cosi' vicino le onde sono onde e lontano costa niente
		constexpr int32 Nr = 96, Na = 128;
		TArray<FVector> V, N; TArray<int32> T; TArray<FVector2D> UV;
		for (int32 r = 0; r <= Nr; ++r)
		{
			const double K = (double)r / Nr, R = 9000.0 * K + 61000.0 * FMath::Pow(K, 5.0) ;
			for (int32 a = 0; a <= Na; ++a) { const double A = 2.0 * PI * (a % Na) / Na; V.Add(FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.0)); N.Add(FVector::UpVector); UV.Add(FVector2D::ZeroVector); }
		}
		for (int32 r = 0; r < Nr; ++r) for (int32 a = 0; a < Na; ++a) { const int32 I = r * (Na + 1) + a, J = I + Na + 1; if (r) { T.Append({ I, I + 1, J }); } T.Append({ I + 1, J + 1, J }); }
		Water->CreateMeshSection(0, V, T, N, UV, TArray<FColor>(), false);
		WaterMat = UMaterialInstanceDynamic::Create(EyeAssets::Material(TEXT("M_Acqua")), this);
		Water->SetMaterial(0, WaterMat);
		Water->SetVisibleInRayTracing(false);
		Water->bNeverDistanceCull = true;
	}
}

void AEyeVoxelWorld::EndPlay(const EEndPlayReason::Type Reason)
{
	// I compiti in volo hanno copie dei dati: li lascio finire da soli
	Columns.Empty();
	Super::EndPlay(Reason);
}

FEyeVoxColumn* AEyeVoxelWorld::FindColumn(const FIntPoint& Key) const
{
	const TUniquePtr<FEyeVoxColumn>* C = Columns.Find(Key);
	return C ? C->Get() : nullptr;
}

uint8 AEyeVoxelWorld::GetVoxel(const FIntVector& V) const
{
	if (Frame)
	{
		// dentro la nave in volo: esistono solo i suoi blocchi
		const uint8* T = Frame->Find(V);
		return T ? *T : 0;
	}
	if (V.Z < 0) { return Bedrock; }
	if (V.Z >= WorldHeight) { return 0; }
	const FEyeVoxColumn* C = FindColumn(FIntPoint(FloorDiv(V.X, ChunkSize), FloorDiv(V.Y, ChunkSize)));
	if (!C || !C->bGenerated)
	{
		return 255;
	}
	return C->Sections[V.Z >> 5].Get(Idx(Mod(V.X, ChunkSize), Mod(V.Y, ChunkSize), V.Z & 31));
}

bool AEyeVoxelWorld::IsGeneratedAt(const FVector& P) const
{
	const FEyeVoxColumn* C = FindColumn(FIntPoint(FloorDiv(FMath::FloorToInt(P.X / VoxelSize), ChunkSize), FloorDiv(FMath::FloorToInt(P.Y / VoxelSize), ChunkSize)));
	return C && C->bGenerated;
}

bool AEyeVoxelWorld::IsAreaReady(const FVector& P, int32 RadiusColumns) const
{
	const FIntPoint K(FloorDiv(FMath::FloorToInt(P.X / VoxelSize), ChunkSize), FloorDiv(FMath::FloorToInt(P.Y / VoxelSize), ChunkSize));
	for (int32 dy = -RadiusColumns; dy <= RadiusColumns; ++dy)
	{
		for (int32 dx = -RadiusColumns; dx <= RadiusColumns; ++dx)
		{
			const FEyeVoxColumn* C = FindColumn(K + FIntPoint(dx, dy));
			if (!C || !C->bGenerated || (FMath::Abs(dx) < RadiusColumns && FMath::Abs(dy) < RadiusColumns && C->MeshedMask != 0xFF))
			{
				return false;
			}
		}
	}
	return true;
}

bool AEyeVoxelWorld::IsFarReady() const
{
	return bFarShown && FarNear && FarFar && FarNear->GetNumSections() > 0 && FarFar->GetNumSections() > 0;
}

float AEyeVoxelWorld::DrawnDistance(const FVector& P) const
{
	const FIntPoint K(FloorDiv(FMath::FloorToInt(P.X / VoxelSize), ChunkSize), FloorDiv(FMath::FloorToInt(P.Y / VoxelSize), ChunkSize));
	const double Side = ChunkSize * VoxelSize;
	double Best = (LoadRadius - 0.5) * Side;
	for (int32 dy = -LoadRadius; dy <= LoadRadius; ++dy)
	{
		for (int32 dx = -LoadRadius; dx <= LoadRadius; ++dx)
		{
			// il punto piu' vicino della colonna
			const double X0 = (K.X + dx) * Side, Y0 = (K.Y + dy) * Side;
			const double D = FVector2D(P.X - FMath::Clamp(P.X, X0, X0 + Side), P.Y - FMath::Clamp(P.Y, Y0, Y0 + Side)).Size();
			if (D >= Best) { continue; }
			const FEyeVoxColumn* C = FindColumn(K + FIntPoint(dx, dy));
			if (!C || !C->bGenerated || C->MeshedMask != 0xFF) { Best = D; }
		}
	}
	return (float)Best;
}

float AEyeVoxelWorld::GroundZ(const FVector& P) const
{
	const FIntVector V = ToVoxel(P);
	const FEyeVoxColumn* C = FindColumn(FIntPoint(FloorDiv(V.X, ChunkSize), FloorDiv(V.Y, ChunkSize)));
	if (!C || !C->bGenerated)
	{
		return Gen.SampleNow(V.X, V.Y).Height * VoxelSize;
	}
	const int32 LX = Mod(V.X, ChunkSize), LY = Mod(V.Y, ChunkSize);
	for (int32 z = WorldHeight - 1; z >= 0; --z)
	{
		if (C->Sections[z >> 5].Get(Idx(LX, LY, z & 31)) != 0)
		{
			return (z + 1) * VoxelSize;
		}
	}
	return 0.f;
}

float AEyeVoxelWorld::GroundNear(const FVector& P, float Up) const
{
	if (!IsGeneratedAt(P)) { return P.Z; }
	FIntVector V = ToVoxel(P + FVector(0, 0, Up));
	if (IsSolid(V))
	{
		// dentro qualcosa: su, fino al primo vuoto (pochi blocchi)
		for (int32 k = 0; k < 8 && IsSolid(V); ++k) { ++V.Z; }
		return IsSolid(V) ? P.Z : V.Z * VoxelSize;
	}
	while (V.Z > 0 && !IsSolid(V)) { --V.Z; }
	return (V.Z + 1) * VoxelSize;
}

FString AEyeVoxelWorld::DebugLoad() const
{
	int32 Gen1 = 0, Mesh1 = 0;
	const FIntPoint Ce(FloorDiv(FMath::FloorToInt(Focus.X / VoxelSize), ChunkSize), FloorDiv(FMath::FloorToInt(Focus.Y / VoxelSize), ChunkSize));
	int32 NearGen = 0, NearMesh = 0;
	for (const TPair<FIntPoint, TUniquePtr<FEyeVoxColumn>>& It : Columns)
	{
		const bool bG = It.Value->bGenerated, bM = It.Value->MeshedMask == 0xFF;
		Gen1 += bG; Mesh1 += bM;
		if ((It.Key - Ce).SizeSquared() <= 16) { NearGen += bG; NearMesh += bM; }
	}
	return FString::Printf(TEXT("colonne %d fatte %d disegnate %d; vicine (49) fatte %d disegnate %d; in lavoro %d e %d; spento %d; lontano acceso %d pezzi %d/%d visto %d, in lavoro %d/%d; fuoco %s"),
		Columns.Num(), Gen1, Mesh1, NearGen, NearMesh, GenInFlight, MeshInFlight, bSuspended ? 1 : 0, bFarShown ? 1 : 0,
		FarNear->GetNumSections(), FarFar->GetNumSections(), FarFar->IsVisible() ? 1 : 0, bFarNearPending ? 1 : 0, bFarFarPending ? 1 : 0, *Focus.ToCompactString());
}

bool AEyeVoxelWorld::IsShownAt(const FVector& P) const
{
	return bHasFocus && FVector::Dist2D(P, Focus) < (LoadRadius - 0.5) * ChunkSize * VoxelSize && IsGeneratedAt(P);
}

FColumnSample AEyeVoxelWorld::SampleAt(const FVector& P) const
{
	const FIntVector V = ToVoxel(P);
	return Gen.Sample(V.X, V.Y);
}

EBiome AEyeVoxelWorld::BiomeAt(const FVector& P) const
{
	const FIntVector V = ToVoxel(P);
	const FEyeVoxColumn* C = FindColumn(FIntPoint(FloorDiv(V.X, ChunkSize), FloorDiv(V.Y, ChunkSize)));
	if (C && C->bGenerated && C->Biome.Num() == ChunkSize * ChunkSize)
	{
		return (EBiome)C->Biome[Mod(V.X, ChunkSize) + Mod(V.Y, ChunkSize) * ChunkSize];
	}
	return Gen.Sample(V.X, V.Y).Biome;
}

// ----------------------------------------------------------------------
// Raggi e movimento
// ----------------------------------------------------------------------
bool AEyeVoxelWorld::Raycast(const FVector& Start, const FVector& InDir, float MaxDist, FIntVector& OutVoxel, FVector& OutHit, FVector& OutNormal, float& OutDist) const
{
	const FVector Dir = InDir.GetSafeNormal();
	if (Dir.IsNearlyZero())
	{
		return false;
	}
	const FVector P = Start / VoxelSize;
	FIntVector V(FMath::FloorToInt(P.X), FMath::FloorToInt(P.Y), FMath::FloorToInt(P.Z));
	const int32 Step[3] = { Dir.X > 0 ? 1 : -1, Dir.Y > 0 ? 1 : -1, Dir.Z > 0 ? 1 : -1 };
	double TMax[3], TDelta[3];
	for (int32 a = 0; a < 3; ++a)
	{
		if (FMath::Abs(Dir[a]) < 1e-9)
		{
			TMax[a] = 1e30;
			TDelta[a] = 1e30;
		}
		else
		{
			const double Next = (Step[a] > 0) ? (V[a] + 1) : V[a];
			TMax[a] = (Next - P[a]) / Dir[a];
			TDelta[a] = FMath::Abs(1.0 / Dir[a]);
		}
	}
	const double MaxT = MaxDist / VoxelSize;
	double T = 0.0;
	int32 LastAxis = -1;
	for (int32 It = 0; It < 4000; ++It)
	{
		if (V.Z >= WorldHeight && Dir.Z >= 0.0)
		{
			return false;
		}
		if (V.Z < WorldHeight && IsSolid(V))
		{
			OutVoxel = V;
			OutDist = T * VoxelSize;
			OutHit = Start + Dir * OutDist;
			OutNormal = FVector::ZeroVector;
			if (LastAxis >= 0) { OutNormal[LastAxis] = -Step[LastAxis]; }
			else { OutNormal = -Dir; }
			return true;
		}
		int32 A = 0;
		if (TMax[1] < TMax[A]) { A = 1; }
		if (TMax[2] < TMax[A]) { A = 2; }
		T = TMax[A];
		if (T > MaxT)
		{
			return false;
		}
		V[A] += Step[A];
		TMax[A] += TDelta[A];
		LastAxis = A;
	}
	return false;
}

bool AEyeVoxelWorld::LineOfSight(const FVector& A, const FVector& B) const
{
	FIntVector V;
	FVector H, N;
	float D;
	const float Len = FVector::Dist(A, B);
	return !Raycast(A, B - A, FMath::Max(0.f, Len - 30.f), V, H, N, D);
}

bool AEyeVoxelWorld::BoxBlocked(const FVector& Feet, const FVector& Half) const
{
	const int32 X0 = FMath::FloorToInt((Feet.X - Half.X) / VoxelSize), X1 = FMath::FloorToInt((Feet.X + Half.X - 0.01) / VoxelSize);
	const int32 Y0 = FMath::FloorToInt((Feet.Y - Half.Y) / VoxelSize), Y1 = FMath::FloorToInt((Feet.Y + Half.Y - 0.01) / VoxelSize);
	const int32 Z0 = FMath::FloorToInt(Feet.Z / VoxelSize), Z1 = FMath::FloorToInt((Feet.Z + Half.Z - 0.01) / VoxelSize);
	for (int32 z = Z0; z <= Z1; ++z)
	for (int32 y = Y0; y <= Y1; ++y)
	for (int32 x = X0; x <= X1; ++x)
	{
		if (IsSolid(FIntVector(x, y, z)) || (WalkSolids && WalkSolids->Contains(FIntVector(x, y, z))))
		{
			return true;
		}
	}
	return false;
}

void AEyeVoxelWorld::MoveBox(FVector& Feet, FVector& Vel, const FVector& Half, float Dt, float StepUp, FEyeMoveResult& Out, double DeltaCorrectionZ) const
{
	const bool bWasGround = Out.bGround;
	Out = FEyeMoveResult();
	const float Dist = Vel.Size() * Dt;
	const int32 Steps = FMath::Clamp(FMath::CeilToInt(Dist / 20.f), 1, 60);
	const float SDt = Dt / Steps;
	for (int32 s = 0; s < Steps; ++s)
	{
		for (int32 a : { 0, 1, 2 })
		{
			const double Delta = Vel[a] * SDt + (a == 2 ? DeltaCorrectionZ / Steps : 0.0);
			if (FMath::Abs(Delta) < 1e-4)
			{
				continue;
			}
			const FVector Prev = Feet;
			FVector Try = Feet;
			Try[a] += Delta;
			if (!BoxBlocked(Try, Half))
			{
				Feet = Try;
				continue;
			}
			// Scalino automatico: un blocco (50 cm) si sale camminando
			if (a != 2 && StepUp > 0.f && (bWasGround || Out.bGround))
			{
				const double NextLayer = (FMath::FloorToDouble(Feet.Z / VoxelSize) + 1.0) * VoxelSize + 0.02;
				const double Lift = NextLayer - Feet.Z;
				if (Lift <= StepUp + 0.05)
				{
					FVector Up = Try;
					Up.Z = NextLayer;
					FVector Above = Feet;
					Above.Z = NextLayer;
					if (!BoxBlocked(Above, Half) && !BoxBlocked(Up, Half))
					{
						Out.SteppedUp += Lift;
						Feet = Up;
						continue;
					}
				}
			}
			if (a == 2)
			{
				if (Delta < 0)
				{
					Feet.Z = (FMath::FloorToDouble(Try.Z / VoxelSize) + 1.0) * VoxelSize + 0.01;
					Out.bGround = true;
				}
				else
				{
					Feet.Z = FMath::FloorToDouble((Try.Z + Half.Z) / VoxelSize) * VoxelSize - Half.Z - 0.01;
					Out.bHitCeiling = true;
				}
			}
			else
			{
				const double H = (a == 0) ? Half.X : Half.Y;
				if (Delta < 0)
				{
					Feet[a] = (FMath::FloorToDouble((Try[a] - H) / VoxelSize) + 1.0) * VoxelSize + H + 0.01;
				}
				else
				{
					Feet[a] = FMath::FloorToDouble((Try[a] + H) / VoxelSize) * VoxelSize - H - 0.01;
				}
				Out.bHitWall = true;
			}
			if (BoxBlocked(Feet, Half))
			{
				Feet = Prev;
			}
			if (a == 2) { DeltaCorrectionZ = 0.0; }
			Vel[a] = 0.0;
		}
	}
	if (Vel.Z <= 0.0 && BoxBlocked(Feet - FVector(0, 0, 3), Half))
	{
		// Appoggio stabile anche se il primo passo di caduta e' inferiore a 0,01 cm.
		const double FloorZ = FMath::FloorToDouble(Feet.Z / VoxelSize)*VoxelSize + 0.01;
		if (Feet.Z-FloorZ <= 3.0)
		{
			Feet.Z = FloorZ;
			Vel.Z = 0.0;
		}
		Out.bGround = true;
	}
}

// ----------------------------------------------------------------------
// Modifiche
// ----------------------------------------------------------------------
void AEyeVoxelWorld::MarkDirty(const FIntVector& V)
{
	uint64 Seen[8];
	int32 NumSeen = 0;
	for (int32 dz = -1; dz <= 1; ++dz)
	for (int32 dy = -1; dy <= 1; ++dy)
	for (int32 dx = -1; dx <= 1; ++dx)
	{
		const int32 Z = V.Z + dz * 3;   // (Claude di Manu) tre blocchi: la pelle liscia guarda fin li
		if (Z < 0 || Z >= WorldHeight) { continue; }
		const FIntPoint K(FloorDiv(V.X + dx * 3, ChunkSize), FloorDiv(V.Y + dy * 3, ChunkSize));
		const int32 S = Z >> 5;
		const uint64 Key = ((uint64)(uint32)K.X << 36) ^ ((uint64)(uint32)K.Y << 4) ^ (uint64)S;
		bool bDup = false;
		for (int32 i = 0; i < NumSeen; ++i) { bDup |= (Seen[i] == Key); }
		if (bDup) { continue; }
		if (NumSeen < 8) { Seen[NumSeen++] = Key; }
		if (FEyeVoxColumn* C = FindColumn(K))
		{
			if (C->MeshedMask & (1 << S) || (C->PendingMask & (1 << S)))
			{
				C->DirtyMask |= (1 << S);
				DirtyColumns.Add(K);
			}
		}
	}
}

TArray<uint8>& FEyeVoxSection::Edit()
{
	if (!Data.IsValid()) { Data = MakeShared<TArray<uint8>, ESPMode::ThreadSafe>(); Data->Init(Uniform, SectionVolume); }
	else if (!Data.IsUnique()) { Data = MakeShared<TArray<uint8>, ESPMode::ThreadSafe>(*Data); }   // qualcuno li sta leggendo: a lui quelli di prima
	return *Data;
}

void AEyeVoxelWorld::SetVoxel(const FIntVector& V, uint8 Type)
{
	if (V.Z < 1 || V.Z >= WorldHeight)
	{
		return;
	}
	FEyeVoxColumn* C = FindColumn(FIntPoint(FloorDiv(V.X, ChunkSize), FloorDiv(V.Y, ChunkSize)));
	if (!C || !C->bGenerated)
	{
		return;
	}
	FEyeVoxSection& S = C->Sections[V.Z >> 5];
	const int32 I = Idx(Mod(V.X, ChunkSize), Mod(V.Y, ChunkSize), V.Z & 31);
	const uint8 Old = S.Get(I);
	if (Old == Type)
	{
		return;
	}
	// (Claude di Manu) le caserme: sotto lo scudo non si rompe niente, e il pavimento (il rettangolo da conquistare) resta sempre
	const int32 Base = EyeBase::PointAt(Gen, V.X, V.Y);
	if (Base >= 0)
	{
		if (!bBaseEdit && !EyeNet::IsApplying() && IsBaseLocked(V)) { return; }
		BaseTouched.Add(Base);
	}
	S.Edit()[I] = Type;
	C->bModified = true;
	// (Claude di Manu) dove si rompe la pelle liscia se ne va e si vedono i cubi
	if (Type == 0 ? !IsThin(Old) && !bBaseEdit : (C->Scars.IsValid() && C->Scars->Contains(Mod(V.X, ChunkSize) | (Mod(V.Y, ChunkSize) << 5) | (V.Z << 10))))
	{
		if (!C->Scars.IsValid()) { C->Scars = MakeShared<TSet<int32>, ESPMode::ThreadSafe>(); }
		else if (!C->Scars.IsUnique()) { C->Scars = MakeShared<TSet<int32>, ESPMode::ThreadSafe>(*C->Scars); }
		const int32 K = Mod(V.X, ChunkSize) | (Mod(V.Y, ChunkSize) << 5) | (V.Z << 10);
		if (Type == 0) { C->Scars->Add(K); } else { C->Scars->Remove(K); }
	}
	if (C->Roof.Num())
	{
		// (Claude di Manu) il tetto cambia: da un buco nel soffitto ci piove dentro
		uint8& Rf = C->Roof[Mod(V.X, ChunkSize) + ChunkSize * Mod(V.Y, ChunkSize)];
		if (!IsThin(Type)) { Rf = FMath::Max(Rf, (uint8)V.Z); }
		else if (V.Z == Rf)
		{
			int32 z = V.Z - 1;
			while (z > 0 && IsThin(C->Sections[z >> 5].Get(Idx(Mod(V.X, ChunkSize), Mod(V.Y, ChunkSize), z & 31)))) { --z; }
			Rf = (uint8)z;
		}
	}
	EyePlanetRules::OnVoxel(this, V, Old, Type);   // (Claude di Simo) le regole dei pianeti: piante e carne che ricrescono, lava che scioglie
	AEyeCitizens::OnVoxel(this, V, Old, Type, bSettling);   // gli abitanti si segnano cosa c'era (e poi lo rimettono)
	MarkDirty(V);
	// (Edward) un blocco tolto qui: dopo si guarda se quello che ci poggiava resta appeso (chi arriva dalla rete
	// no: il crollo lo fa il computer dove e' successo, e manda i blocchi caduti)
	if (Type == 0 && !EyeNet::IsApplying() && !AEyeCitizens::IsRestoring() && PendingCollapse.Num() < 60000) { PendingCollapse.Add(V); }
	// (Claude di Simo) i muri portanti: cosa e' stato rotto (non i pezzi che cadono: quelli non reggevano niente sotto)
	if (Type == 0 && !bLoadFalling && !EyeNet::IsApplying() && !AEyeCitizens::IsRestoring() && Broken.Num() < 300000) { Broken.Add(V); }
	else if (Type != 0) { Broken.Remove(V); }
	// in rete: gli altri devono saperlo (a meno che non arrivi proprio da loro)
	if (!EyeNet::IsApplying() && bNetSync)
	{
		if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->OnLocalVoxel(V, (bSendFall && Type == 0) ? FallMark : Type); }   // (Claude di Simo) i pezzi che cadono: gli altri li vedono cadere
	}
}

void AEyeVoxelWorld::Stain(const FIntVector& V)
{
	const uint8 T = GetVoxel(V);
	if (T == 0 || T == 255 || (T & BloodFlag) || Block(T).Emissive > 0.f || (T & ~BloodFlag) == Bedrock)
	{
		return;
	}
	SetVoxel(V, T | BloodFlag);
}

bool AEyeVoxelWorld::CollectLamps(const FIntVector& Section, float (*Power)(uint8), TArray<FEyeLamp>& Out) const
{
	if (Section.Z < 0 || Section.Z >= SectionsPerColumn) { return true; }
	const FEyeVoxColumn* C = FindColumn(FIntPoint(Section.X, Section.Y));
	if (!C || !C->bGenerated) { return false; }
	const FEyeVoxSection& S = C->Sections[Section.Z];
	if (!S.Data.IsValid()) { return true; }   // tutta uguale: aria o roccia
	float Table[128];
	for (int32 t = 0; t < 128; ++t) { Table[t] = Power((uint8)t); }
	struct FAcc { FVector Sum = FVector::ZeroVector, Out = FVector::ZeroVector; FLinearColor Color = FLinearColor::Black; float W = 0.f; int32 N = 0; FIntVector V; bool bDown = false; };
	TMap<int32, FAcc> Acc;
	const TArray<uint8>& D = *S.Data;
	static const FIntVector Six[6] = { FIntVector(0, 0, -1), FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, 1) };
	for (int32 z = 0; z < 32; ++z) for (int32 y = 0; y < 32; ++y) for (int32 x = 0; x < 32; ++x)
	{
		const uint8 T = D[Idx(x, y, z)] & 0x7F;
		const float P = Table[T];
		if (P <= 0.f) { continue; }
		const FIntVector V(Section.X * 32 + x, Section.Y * 32 + y, Section.Z * 32 + z);
		FVector Free = FVector::ZeroVector;
		int32 Open = 0;
		for (int32 k = 0; k < 6; ++k) { if (!IsSolid(V + Six[k])) { Free += FVector(Six[k]); ++Open; } }
		if (!Open) { continue; }
		FAcc& A = Acc.FindOrAdd((x >> 2) | ((y >> 2) << 3) | ((z >> 2) << 6));
		A.Sum += VoxelCenter(V) * P;
		A.Out += Free;
		A.bDown |= !IsSolid(V + Six[0]);
		A.Color += Block(T).Color * P;
		A.W += P;
		if (A.N++ == 0) { A.V = V; }
	}
	for (const TPair<int32, FAcc>& It : Acc)
	{
		const FAcc& A = It.Value;
		FVector N = A.Out.GetSafeNormal();
		if (A.Out.Size() < 0.5f) { N = A.bDown ? FVector(0.f, 0.f, -1.f) : FVector(0.f, 0.f, 1.f); }
		FEyeLamp L;
		L.Voxel = A.V;
		L.At = A.Sum / A.W;
		// fuori dal blocco, se no la sua ombra la copre tutta
		bool bFree = false;
		for (int32 k = 0; k < 4 && !bFree; ++k) { L.At += N * (k ? 30.f : 45.f); bFree = !IsSolid(ToVoxel(L.At)); }
		if (!bFree) { continue; }
		L.Color = A.Color / A.W;
		const float Top = FMath::Max(L.Color.GetMax(), 0.05f);
		L.Color = FMath::Lerp(L.Color / Top, FLinearColor::White, 0.12f);
		L.Power = FMath::Sqrt((float)A.N) * A.W / A.N;
		Out.Add(L);
	}
	return true;
}

bool AEyeVoxelWorld::HitVoxel(const FIntVector& V, int32 Damage, const FVector& HitPoint, const FVector& Normal)
{
	const uint8 T = GetVoxel(V);
	if (T == 0 || T == 255)
	{
		return false;
	}
	const FBlockInfo& Info = Block(T);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	const FLinearColor Col = BlockColor(T);
	if (FX)
	{
		FX->Debris(HitPoint + Normal * 4.f, Col, 2, Normal * 350.f, 250.f, 7.f);
		FX->Smoke(HitPoint + Normal * 10.f, 1, 18.f, Col * 1.4f + FLinearColor(0.05f, 0.05f, 0.05f), 1.2f, 40.f);
		if (Info.Surface == ESurface::Metal)
		{
			FX->Sparks(HitPoint, Normal, 6, FLinearColor(1.f, 0.7f, 0.3f));
		}
	}
	if (Sfx)
	{
		const FName Snd = (Info.Surface == ESurface::Metal) ? FName("impact_metal") : (Info.Surface == ESurface::Soft || Info.Surface == ESurface::Flesh) ? FName("impact_dirt") : FName("impact_stone");
		Sfx->Play(Snd, HitPoint, 0.55f, FMath::FRandRange(0.85f, 1.15f), 3000.f);
	}
	if (Info.Hits == 255 || IsBaseLocked(V))
	{
		return false;
	}
	uint8& D = BlockDamage.FindOrAdd(V);
	D = (uint8)FMath::Min(255, D + Damage);
	if (D < Info.Hits)
	{
		return false;
	}
	BlockDamage.Remove(V);
	SetVoxel(V, 0);
	if (FX)
	{
		FX->Debris(VoxelCenter(V), Col, 5, Normal * 200.f, 300.f, 16.f);
	}
	if (Sfx)
	{
		Sfx->Play(TEXT("block_break"), HitPoint, 0.7f, FMath::FRandRange(0.8f, 1.2f), 3500.f);
	}
	// Chi stava appoggiato su questo blocco?
	TArray<FIntVector> Seeds;
	for (const FIntVector& O : { FIntVector(0, 0, 1), FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0) })
	{
		if (IsSolid(V + O)) { Seeds.Add(V + O); }
	}
	CheckCollapse(Seeds);
	return true;
}

int32 AEyeVoxelWorld::Carve(const FVector& Center, float Radius, bool bScorch, int32 MaxDebris)
{
	if (EyeStory::Guarded(Center, Radius)) { return 0; }   // (Claude di Manu) la guerra non scava il percorso della campagna
	const FVector C = Center / VoxelSize;
	const float R = Radius / VoxelSize;
	const int32 Ri = FMath::CeilToInt(R * 1.3f);
	const FIntVector CV = ToVoxel(Center);
	TArray<TPair<FIntVector, uint8>> Removed;
	const bool bBase = EyeBase::PointAt(Gen, CV.X, CV.Y, Ri + 1) >= 0;   // (Claude di Manu) vicino a una caserma: lo scudo e il pavimento
	for (int32 z = -Ri; z <= Ri; ++z)
	for (int32 y = -Ri; y <= Ri; ++y)
	for (int32 x = -Ri; x <= Ri; ++x)
	{
		const FIntVector V = CV + FIntVector(x, y, z);
		const FVector D = FVector(V.X + 0.5, V.Y + 0.5, V.Z + 0.5) - C;
		const float L = D.Size();
		const float J = 0.82f + 0.36f * Hash01(Hash3(V.X, V.Y, V.Z, 991u));
		const uint8 T = GetVoxel(V);
		if (T == 0 || T == 255 || Block(T).Hits == 255 || (bBase && IsBaseLocked(V)))
		{
			continue;
		}
		if (L < R * J)
		{
			Removed.Add({ V, T });
			SetVoxel(V, 0);
		}
		else if (bScorch && L < R * 1.3f && Hash01(Hash3(V.X, V.Y, V.Z, 17u)) < 0.6f && Block(T).Surface != ESurface::Metal)
		{
			SetVoxel(V, Scorched);
		}
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		const int32 N = FMath::Min(MaxDebris, Removed.Num());
		for (int32 i = 0; i < N; ++i)
		{
			const TPair<FIntVector, uint8>& It = Removed[FMath::RandRange(0, Removed.Num() - 1)];
			const FVector P = VoxelCenter(It.Key);
			const FVector Out = (P - Center).GetSafeNormal();
			FX->Debris(P, BlockColor(It.Value), 1, Out * Radius * 3.f + FVector(0, 0, Radius * 2.f), Radius * 1.5f, 22.f);
		}
	}
	// Chi resta appeso? Semi sul guscio della sfera
	TArray<FIntVector> Seeds;
	for (int32 i = 0; i < 90; ++i)
	{
		const FVector Dir = FMath::VRand();
		const FIntVector V = ToVoxel(Center + Dir * (Radius + VoxelSize * 1.6f));
		if (IsSolid(V) && GetVoxel(V) != 255) { Seeds.AddUnique(V); }
	}
	CheckCollapse(Seeds);
	return Removed.Num();
}

void AEyeVoxelWorld::CarveLine(const FVector& A, const FVector& B, float Radius)
{
	const float Len = FVector::Dist(A, B);
	const int32 Steps = FMath::Clamp(FMath::CeilToInt(Len / (Radius * 0.8f)), 1, 400);
	for (int32 i = 0; i <= Steps; ++i)
	{
		Carve(FMath::Lerp(A, B, i / (float)Steps), Radius, true, 3);
	}
}

void AEyeVoxelWorld::DetonateFX(const FVector& Center, float Radius)
{
	EyePlanetRules::OnBoom(this, Center, Radius);   // (Claude di Simo) il gas di Velo, la giungla che prende fuoco
	if (AEyeTerraPlaces* Pl = AEyeTerraPlaces::Get(this)) { Pl->BreakScreensNear(Center, Radius); }   // anche gli schermi si rompono
	if (AEyeWar* War = AEyeWar::Get(this)) { War->BlastFurnish(Center, Radius); War->BlastTrench(Center, Radius); War->BlastCores(Center, Radius); }   // (Claude di Manu) e i mobili delle caserme
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Fireball(Center, Radius);
	}
	if (UEyeSfx* Sfx = UEyeSfx::Get(this))
	{
		const float D = FVector::Dist(Sfx->GetListener(), Center);
		if (D < 8000.f)
		{
			Sfx->Play(TEXT("explosion_near"), Center, 1.f, FMath::FRandRange(0.85f, 1.1f), 30000.f);
		}
		else
		{
			Sfx->PlayFar(TEXT("explosion_far"), Center, 1.f, 1.f, 400000.f);
		}
	}
	AEyeSurvivor::Shake(this, Center, Radius / 300.f, Radius * 12.f);
	// FASE D: un'esplosione addosso alla nave-casa in volo le stacca i blocchi li' (e lo scafo cala)
	TArray<AEyeTerraBase*> Fleet;
	AEyeTerraBase::All(this, Fleet);   // (Claude di Manu) la mia e quelle degli altri (il danno lo conta il padrone)
	for (AEyeTerraBase* B : Fleet)
	{
		if (B->IsFlying() && FVector::Dist(B->GetShipCenter(), Center) < Radius + 6000.f) { B->BlastShip(Center, Radius * 0.6f); }
	}
	AEyeBeast::OnExplosion(this, Center, Radius);
	AEyeGiant::OnExplosion(this, Center, Radius);   // FASE E: e ai giganti
}

void AEyeVoxelWorld::Detonate(const FVector& InCenter, float Radius, float Damage, AActor* Cause)
{
	// (Claude di Manu) lo scudo di una caserma ferma granate, razzi e cannonate di chi sta fuori: scoppiano sulla cupola
	FVector Center = InCenter, Skin;
	const int32 ShotBy = AEyeWar::ShotSide(Cause);
	TGuardValue<int32> ByWho(AEyeWar::BoomSide, ShotBy >= 0 ? ShotBy : AEyeWar::BoomSide);   // gli scudi della sua fazione non lo fermano
	if (!EyeNet::IsApplying()) { AEyeWar::ShieldBoom(this, Center, Cause); EyeCityShield::Boom(this, Center, Cause); }   // (e quello della citta' i colpi di mezzi e navi)
	// (Claude di Manu) i pezzi della nave-casa vicini all'esplosione perdono vita (si staccano e cadono)
	{ TArray<AEyeTerraBase*> Fleet; AEyeTerraBase::All(this, Fleet); for (AEyeTerraBase* LookB : Fleet) { LookB->BlastLook(Center, Radius, Damage); } }
	if (EyeNet::IsNet(this) && !EyeNet::IsApplying())
	{
		if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->OnLocalBoom(Center, Radius); }
	}
	Carve(Center, Radius, true, 70);
	DetonateFX(Center, Radius);
	// (Edward) le navi pirata: buchi nello scafo, danno, e la ciurma vicina
	AEyeSpacePirateShip::BlastAll(this, Center, Radius, Damage, Cause);
	AEyeHorde::Blast(this, Center, Radius, Damage, Cause);   // (Manu) i soldati della guerra galattica
	// (Claude di Manu) gli incrociatori del cielo: granate, razzi, colpi dei carri e del gundam li bucano (una volta sola, da chi l'ha fatta)
	if (!EyeNet::IsApplying()) { if (AEyeSkyWar* Sky = AEyeSkyWar::Get(this)) { Sky->OnExplosion(Center, Radius); } }
	// (Claude di Simo) la vita invisibile dei pezzi della base (torrette, fari, cancelli...)
	if (AEyeTerraBase* OB = AEyeTerraBase::Mine(this)) { OB->BlastObjects(Center, Radius, Damage); }
	const EyeImpact::FNow Boom = EyeImpact::Read(Damage, true);   // (Claude di Simo) che botta e': sbalza tutti lontano dal centro
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		APawn* P = *It;
		// chi e' al volante lo protegge il veicolo (che prende il colpo qui sotto)
		if (const AEyeSurvivor* S = Cast<AEyeSurvivor>(P)) { if (S->GetDriving()) { continue; } }
		const FVector PC = P->GetActorLocation() + FVector(0, 0, 80);
		const float D = FVector::Dist(PC, Center);
		const float Reach = Radius * 2.4f;
		if (D > Reach || AEyeWar::ShieldHit(this, Center, PC, Skin))
		{
			continue;
		}
		const float F = FMath::Clamp(1.f - D / Reach, 0.f, 1.f);
		FPointDamageEvent Ev;
		Ev.Damage = Damage * F * F;
		Ev.ShotDirection = (PC - Center).GetSafeNormal();
		Ev.HitInfo.ImpactPoint = Center;
		Ev.HitInfo.Location = Center;
		EyeImpact::FScope Blow(Boom.Hit, Boom.Force * FMath::Lerp(0.45f, 1.15f, F), Ev.ShotDirection);
		P->TakeDamage(Ev.Damage, Ev, Cause ? Cause->GetInstigatorController() : nullptr, Cause);
	}
	// i veicoli: la corazza prende l'esplosione (il carro regge, la jeep salta)
	TArray<AEyeVehicle*> Hit;
	for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It)
	{
		if (*It == Cause || It->IsWrecked()) { continue; }
		const float D = FVector::Dist(It->GetActorLocation() + FVector(0, 0, 100), Center);
		if (D < Radius * 2.4f && !AEyeWar::ShieldHit(this, Center, It->GetActorLocation() + FVector(0, 0, 100), Skin)) { Hit.Add(*It); }
	}
	for (AEyeVehicle* V : Hit)
	{
		const FVector VC = V->GetActorLocation() + FVector(0, 0, 100);
		const float F = FMath::Clamp(1.f - FVector::Dist(VC, Center) / (Radius * 2.4f), 0.f, 1.f);
		FPointDamageEvent Ev;
		Ev.Damage = Damage * F * F * 1.5f;
		Ev.ShotDirection = (VC - Center).GetSafeNormal();
		Ev.HitInfo.ImpactPoint = VC - Ev.ShotDirection * 100.f;
		EyeImpact::FScope Blow(Boom.Hit, Boom.Force * F, Ev.ShotDirection);
		V->TakeDamage(Ev.Damage, Ev, Cause ? Cause->GetInstigatorController() : nullptr, Cause);
	}
}

// ----------------------------------------------------------------------
// Crolli
// ----------------------------------------------------------------------
void AEyeVoxelWorld::CheckCollapse(const TArray<FIntVector>& Seeds)
{
	constexpr int32 Limit = 24000;   // (Claude di Manu: le statue grandi) (Edward) anche i pezzi grossi appesi cadono (prima oltre 6000 blocchi restavano in aria)
	TSet<FIntVector> Supported;
	TArray<FIntVector> Corners;   // (Claude di Manu) chi toccava solo di spigolo un pezzo caduto (anelli, cavi): si ricontrolla, se no resta appeso a niente
	static const FIntVector Order[6] = { FIntVector(0, 0, 1), FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, -1) };
	for (const FIntVector& Seed0 : Seeds)
	{
		if (!IsSolid(Seed0) || Supported.Contains(Seed0) || GetVoxel(Seed0) == 255)
		{
			continue;
		}
		TArray<FIntVector> Stack;
		TSet<FIntVector> Seen;
		Stack.Add(Seed0);
		Seen.Add(Seed0);
		bool bSupported = false;
		while (Stack.Num() && !bSupported)
		{
			const FIntVector V = Stack.Pop(EAllowShrinking::No);
			if (V.Z <= 2 || Supported.Contains(V) || Seen.Num() > Limit)
			{
				bSupported = true;
				break;
			}
			for (const FIntVector& O : Order)
			{
				const FIntVector N = V + O;
				const uint8 T = GetVoxel(N);
				if (T == 255)
				{
					bSupported = true;
					break;
				}
				if (T != 0 && !Seen.Contains(N))
				{
					Seen.Add(N);
					Stack.Add(N);
				}
			}
		}
		if (bSupported)
		{
			Supported.Append(Seen);
		}
		else
		{
			// (Claude delle costruzioni) sotto lo scudo di una caserma i blocchi non si tolgono: un pezzo appeso li' resta dov'e'. Prima si
			// provava a farlo cadere, restava, e due pezzi che si toccano di spigolo si richiamavano a vicenda per sempre: gioco bloccato
			const FIntVector* Lock = nullptr;
			if (!bBaseEdit) { for (const FIntVector& V : Seen) { if (IsBaseLocked(V)) { Lock = &V; break; } } }
			if (Lock)
			{
				static int32 Said = 0;
				if (Said < 40) { ++Said; const int32 Pb = EyeBase::PointAt(Gen, Lock->X, Lock->Y); const EyeBase::FSite& Sb = EyeBase::Sites(Gen)[Pb]; const FIntPoint Lp = Sb.ToLocal(Lock->X, Lock->Y); UE_LOG(LogEye, Display, TEXT("Crollo: %d blocchi appesi restano, sotto lo scudo della caserma %d (blocco %d in %d %d %d)"), Seen.Num(), Pb, (int32)GetVoxel(*Lock), Lp.X, Lp.Y, Lock->Z - Sb.Ground); }
				Supported.Append(Seen);
				continue;
			}
			SpawnFalling(Seen.Array());
			for (const FIntVector& V : Seen)
			{
				for (int32 dz = -1; dz <= 1; ++dz) for (int32 dy = -1; dy <= 1; ++dy) for (int32 dx = -1; dx <= 1; ++dx)
				{
					if (FMath::Abs(dx) + FMath::Abs(dy) + FMath::Abs(dz) < 2) { continue; }
					const FIntVector N = V + FIntVector(dx, dy, dz);
					if (Seen.Contains(N)) { continue; }
					const uint8 T = GetVoxel(N);
					if (T != 0 && T != 255) { Corners.Add(N); }
				}
			}
		}
	}
	if (Corners.Num()) { CheckCollapse(Corners); }
}

void AEyeVoxelWorld::UpdatePendingCollapse()
{
	if (PendingCollapse.Num() == 0) { return; }
	// fino a 500 posti per giro: i vicini ancora pieni sono i semi del controllo
	TArray<FIntVector> Seeds;
	int32 Taken = 0;
	for (auto It = PendingCollapse.CreateIterator(); It && Taken < 500; ++It, ++Taken)
	{
		const FIntVector V = *It;
		It.RemoveCurrent();
		for (const FIntVector& O : { FIntVector(0, 0, 1), FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, -1) })
		{
			const FIntVector N = V + O;
			const uint8 T = GetVoxel(N);
			if (T != 0 && T != 255) { Seeds.AddUnique(N); }
		}
	}
	CheckCollapse(Seeds);
	// (Claude di Simo) poi i muri portanti dei palazzi colpiti (pochi per volta)
	for (const FIntVector& S : Seeds) { if (LoadSeeds.Num() < 48) { LoadSeeds.Add(S); } }
}

void AEyeVoxelWorld::SpawnFalling(const TArray<FIntVector>& Cells)
{
	if (Cells.Num() == 0)
	{
		return;
	}
	FIntVector Min = Cells[0];
	for (const FIntVector& V : Cells)
	{
		Min.X = FMath::Min(Min.X, V.X); Min.Y = FMath::Min(Min.Y, V.Y); Min.Z = FMath::Min(Min.Z, V.Z);
	}
	FEyeFallingCluster F;
	F.Origin = FVector(Min) * VoxelSize;
	TSet<FIntVector> Set;
	for (const FIntVector& V : Cells)
	{
		F.Cells.Add(V - Min);
		F.Types.Add(GetVoxel(V));
		Set.Add(V - Min);
	}
	{
		TGuardValue<bool> SendGuard(bSendFall, true);
		for (const FIntVector& V : Cells)
		{
			SetVoxel(V, 0);
		}
	}
	F.bGhost = bGhostSpawn;
	// Mesh semplice: le facce verso il vuoto
	FEyeVoxMeshData M;
	static const FIntVector Dirs[6] = { FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, 1), FIntVector(0, 0, -1) };
	for (int32 i = 0; i < F.Cells.Num(); ++i)
	{
		const FIntVector C = F.Cells[i];
		if (!Set.Contains(C - FIntVector(0, 0, 1))) { F.Bottom.Add(C); }
		const FLinearColor Col = BlockColor(F.Types[i]);
		for (const FIntVector& D : Dirs)
		{
			if (Set.Contains(C + D)) { continue; }
			const FVector N(D);
			const int32 d = (D.X != 0) ? 0 : (D.Y != 0 ? 1 : 2);
			const int32 u = (d + 1) % 3, v = (d + 2) % 3;
			const int32 sgn = D.X + D.Y + D.Z;
			const int32 V0 = M.Verts.Num();
			for (int32 k = 0; k < 4; ++k)
			{
				FVector P;
				P[d] = C[d] + (sgn > 0 ? 1 : 0);
				P[u] = C[u] + ((k == 1 || k == 2) ? 1 : 0);
				P[v] = C[v] + (k >= 2 ? 1 : 0);
				M.Verts.Add(P * VoxelSize);
				M.Normals.Add(N);
				FLinearColor VC = Col * 0.85f;
				VC.A = Block(F.Types[i]).Emissive;
				M.Colors.Add(VC);
				M.UVs.Add(FVector2D(BlockPattern(F.Types[i]), 0.0));
			}
			if (sgn > 0) { M.Tris.Append({ V0, V0 + 3, V0 + 1, V0 + 1, V0 + 3, V0 + 2 }); }
			else { M.Tris.Append({ V0, V0 + 1, V0 + 3, V0 + 1, V0 + 2, V0 + 3 }); }
		}
	}
	UEyeMesh* PM = NewObject<UEyeMesh>(this);
	PM->SetupAttachment(RootComponent);
	PM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PM->RegisterComponent();
	PM->SetWorldLocation(F.Origin);
	PM->CreateMeshSection_LinearColor(0, M.Verts, M.Tris, M.Normals, M.UVs, M.Colors, false, true);
	if (UMaterialInterface* SM = EyeAssets::Material(TEXT("M_VoxelShip"))) { PM->SetMaterial(0, SM); } else { PM->SetMaterial(0, VoxelMaterial); }   // (Claude di Simo) il pezzo che cade: disegno locale
	PM->SetCustomPrimitiveDataFloat(9, 1.f);
	F.Mesh = PM;
	F.TiltRate = FRotator(FMath::FRandRange(-6.f, 6.f), 0.f, FMath::FRandRange(-6.f, 6.f));
	const FVector Center = F.Origin + FVector(Cells.Num() > 0 ? 25.f : 0.f);
	if (UEyeSfx* Sfx = UEyeSfx::Get(this))
	{
		// (Claude di Manu) il rumore di quello che cade davvero: partiva "crolla un palazzo" per ogni sasso, cinque volte al secondo in
		// ogni citta', ed era il brontolio che copriva tutto il resto
		const int32 Many = Cells.Num();
		if (Many >= 160) { Sfx->Play(TEXT("collapse"), Center, FMath::Clamp(Many / 700.f, 0.45f, 1.f), FMath::FRandRange(0.85f, 1.1f), 12000.f); }
		else if (Many >= 6) { Sfx->Play(TEXT("block_break"), Center, FMath::Clamp(Many / 160.f, 0.2f, 0.7f), FMath::FRandRange(0.75f, 1.f), 4000.f); }
	}
	Falling.Add(MoveTemp(F));
	UE_LOG(LogEye, Log, TEXT("Crollo: %d blocchi"), Cells.Num());
}

void AEyeVoxelWorld::UpdateFalling(float Dt)
{
	for (int32 i = Falling.Num() - 1; i >= 0; --i)
	{
		FEyeFallingCluster& F = Falling[i];
		F.Age += Dt;
		const auto Fall = EyeTerra::AirStep(F.Vel.Z,Dt,5500.0,EyeTerra::GravityAt(F.Origin.X));
		F.Vel.Z = Fall.Speed;
		const FVector Next = F.Origin + FVector(F.Vel.X*Dt,F.Vel.Y*Dt,Fall.DeltaZ);
		bool bHit = F.Age > 10.f;
		// Non saltare un solaio di un solo voxel fra due fotogrammi.
		const int32 Steps = FMath::Max(1,FMath::CeilToInt(FVector::Dist(Next,F.Origin)/(0.5*VoxelSize)));
		const FVector Start = F.Origin;
		for (int32 Step=1; Step<=Steps && !bHit; ++Step)
		{
			const FVector Probe = Start+(Next-Start)*(double(Step)/Steps);
			for (const FIntVector& B : F.Bottom)
			{
				if (IsSolid(ToVoxel(Probe + (FVector(B) + FVector(0.5f, 0.5f, 0.02f)) * VoxelSize)))
				{
					bHit = true;
					break;
				}
			}
			if (!bHit) { F.Origin = Probe; }
		}
		if (!bHit)
		{
			F.Origin = Next;
			F.Tilt += F.TiltRate * Dt;
			F.Mesh->SetWorldLocationAndRotation(F.Origin, F.Tilt);
			continue;
		}
		// Impatto: si sbriciola. Parte resta come macerie, parte vola via
		AEyeTerraFX* FX = AEyeTerraFX::Get(this);
		int32 Debris = 0;
		FVector Sum = FVector::ZeroVector;
		for (int32 c = 0; c < F.Cells.Num(); ++c)
		{
			const FVector P = F.Origin + (FVector(F.Cells[c]) + FVector(0.5f)) * VoxelSize;
			Sum += P;
			FIntVector T = ToVoxel(P);
			while (IsSolid(T) && T.Z < WorldHeight - 1) { T.Z += 1; }
			const float R = FMath::FRand();
			const uint8 Type = F.Types[c];
			if (R < 0.6f && F.bGhost) { continue; }   // (Claude di Simo) le macerie le manda chi l'ha fatto cadere
			if (R < 0.6f)
			{
				// cade giu' finche' trova appoggio
				while (T.Z > 1 && !IsSolid(T - FIntVector(0, 0, 1)) && GetVoxel(T - FIntVector(0, 0, 1)) != 255) { T.Z -= 1; }
				if (EyeBase::PointAt(Gen, T.X, T.Y) >= 0) { continue; }   // (Claude di Manu) sul rettangolo di una caserma niente macerie: si deve vedere dove entrare
				TGuardValue<bool> Guard(bSettling, true);
				SetVoxel(T, (FMath::FRand() < 0.5f) ? Type : (uint8)Rubble);
			}
			else if (FX && Debris < 140)
			{
				FX->Debris(P, BlockColor(Type), 1, FVector(FMath::FRandRange(-300.f, 300.f), FMath::FRandRange(-300.f, 300.f), 400.f), 500.f, 22.f);
				++Debris;
			}
		}
		const FVector C = Sum / FMath::Max(1, F.Cells.Num());
		if (FX)
		{
			// (Claude di Simo) pochi blocchi = poca polvere: prima un muretto bucato copriva tutto di fumo nero
			if (F.Cells.Num() < 40) { FX->Smoke(C, 1 + F.Cells.Num() / 14, 55.f, FLinearColor(0.4f, 0.38f, 0.34f), 1.4f, 50.f); }
			else { FX->Smoke(C, FMath::Clamp(F.Cells.Num() / 30, 6, 30), 160.f, FLinearColor(0.2f, 0.19f, 0.17f), 6.f, 120.f); }
		}
		if (UEyeSfx* Sfx = UEyeSfx::Get(this))
		{
			const int32 Many = F.Cells.Num();
			if (Many >= 160) { Sfx->Play(TEXT("collapse"), C, FMath::Clamp(Many / 500.f, 0.5f, 1.f), 0.75f, 20000.f); }
			else { Sfx->Play(TEXT("block_break"), C, FMath::Clamp(Many / 120.f, 0.15f, 0.8f), Many < 6 ? 1.2f : 0.85f, Many < 6 ? 2000.f : 6000.f); }
		}
		AEyeSurvivor::Shake(this, C, FMath::Clamp(F.Cells.Num() / 500.f, 0.3f, 1.5f), 6000.f);
		// Chi sta sotto viene schiacciato: (Edward) quanto fa male dipende da quanto pesa e da quanto e' caduto;
		// un sasso fa un livido, un muro ti ammazza. E solo se ci sei proprio sotto.
		const int32 NC = F.Cells.Num();
		const float Speed = FMath::Abs(F.Vel.Z);
		const float Crush = FMath::Min(260.f, NC * 6.f * FMath::Clamp(Speed / 600.f, 0.3f, 2.f));
		FVector BMin(1e12f), BMax(-1e12f);
		for (const FIntVector& Cc : F.Cells) { const FVector P = F.Origin + FVector(Cc) * VoxelSize; BMin = BMin.ComponentMin(P); BMax = BMax.ComponentMax(P + FVector(VoxelSize)); }
		for (TActorIterator<APawn> It(GetWorld()); It; ++It)
		{
			const FVector PL = It->GetActorLocation();
			const bool bUnder = PL.X > BMin.X - 40.f && PL.X < BMax.X + 40.f && PL.Y > BMin.Y - 40.f && PL.Y < BMax.Y + 40.f && PL.Z < BMax.Z + 60.f && PL.Z > BMin.Z - 260.f;
			if (bUnder && Crush >= 1.f && (!F.bGhost || It->IsLocallyControlled()))   // (Claude di Simo) il pezzo arrivato dalla rete schiaccia solo me
			{
				FPointDamageEvent Ev;
				Ev.Damage = Crush;
				Ev.ShotDirection = FVector(0, 0, -1);
				Ev.HitInfo.ImpactPoint = PL + FVector(0, 0, 150);
				It->TakeDamage(Ev.Damage, Ev, nullptr, this);
			}
		}
		if (F.Mesh)
		{
			F.Mesh->DestroyComponent();
		}
		Falling.RemoveAt(i);
	}
}

// ----------------------------------------------------------------------
// Colonne
// ----------------------------------------------------------------------
UEyeMesh* AEyeVoxelWorld::AcquireMesh(const FIntPoint& Key)
{
	UEyeMesh* M = nullptr;
	if (MeshPool.Num()) { M = MeshPool.Pop(); }
	else
	{
		M = NewObject<UEyeMesh>(this);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(true);
		for (int32 s = 0; s < SectionsPerColumn; ++s) { M->SetMaterial(s, VoxelMaterial); }
		AllMeshes.Add(M);
	}
	M->PlaceStatic(FVector(Key.X * ChunkSize * VoxelSize, Key.Y * ChunkSize * VoxelSize, 0.0));   // fermo: le sue ombre restano pronte
	return M;
}

void AEyeVoxelWorld::ReleaseColumn(FEyeVoxColumn& C)
{
	if (C.Mesh)
	{
		C.Mesh->ClearAllMeshSections();
		C.Mesh->UnregisterComponent();
		MeshPool.Add(C.Mesh);
		C.Mesh = nullptr;
	}
	C.MeshedMask = 0;
	C.DirtyMask = 0;
}

bool AEyeVoxelWorld::NeighborsGenerated(const FIntPoint& Key) const
{
	for (int32 dy = -1; dy <= 1; ++dy)
	{
		for (int32 dx = -1; dx <= 1; ++dx)
		{
			const FEyeVoxColumn* N = FindColumn(Key + FIntPoint(dx, dy));
			if (!N || !N->bGenerated)
			{
				return false;
			}
		}
	}
	return true;
}

void AEyeVoxelWorld::RegenArea(const FVector& Center, double Radius)
{
	// (Claude di Simo) una luna e' caduta (o la guerra ricomincia): le colonne si rifanno da capo, anche quelle toccate dai giocatori
	int32 N = 0;
	for (TPair<FIntPoint, TUniquePtr<FEyeVoxColumn>>& It : Columns)
	{
		const FVector2D C((It.Key.X + 0.5) * ChunkSize * VoxelSize, (It.Key.Y + 0.5) * ChunkSize * VoxelSize);
		if (FVector2D::Distance(C, FVector2D(Center)) < Radius + ChunkSize * VoxelSize) { It.Value->bStale = true; ++N; }
	}
	for (int32 i = Falling.Num() - 1; i >= 0; --i) { if (FVector::Dist2D(Falling[i].Origin, Center) < Radius) { Falling[i].Age = 1e6f; } }
	CityCenter = FarNearCenter = FarFarCenter = FVector(1e12);   // anche il suolo e i palazzi lontani
	UE_LOG(LogTemp, Display, TEXT("EyeVoxelWorld: %d colonne da rifare"), N);
}

/** (Claude delle costruzioni) Le case lontane sotto un incrociatore-citta': si rimpiccioliscono a niente una per una, e tornano quando riparte. Rifarle tutte (26 mila) fermava il gioco per un momento. */
namespace
{
	TMap<TWeakObjectPtr<const UInstancedStaticMeshComponent>, TMap<int32, FTransform>> GFarHidden;

	int32 HideFarHouses(UInstancedStaticMeshComponent* C)
	{
		if (!C || C->GetInstanceCount() == 0) { return 0; }
		TMap<int32, FTransform>& Was = GFarHidden.FindOrAdd(C);
		TArray<TPair<int32, FTransform>> Set;
		const FVector At = C->GetComponentLocation();
		for (int32 i = 0, N = C->GetInstanceCount(); i < N; ++i)
		{
			const FTransform* Old = Was.Find(i);
			FTransform T;
			if (Old) { T = *Old; } else { C->GetInstanceTransform(i, T, false); }
			const FVector P = At + T.GetLocation();
			const bool bUnder = EyeCruiserTown::Covers(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize));
			if (bUnder == (Old != nullptr)) { continue; }
			if (bUnder) { Was.Add(i, T); T.SetScale3D(FVector::ZeroVector); } else { Was.Remove(i); }
			Set.Emplace(i, T);
		}
		for (int32 k = 0; k < Set.Num(); ++k) { C->UpdateInstanceTransform(Set[k].Key, Set[k].Value, false, k + 1 == Set.Num(), true); }
		return Set.Num();
	}
}

void AEyeVoxelWorld::RenewArea(const FVector& Center, double Radius)
{
	int32 N = 0;
	for (TPair<FIntPoint, TUniquePtr<FEyeVoxColumn>>& It : Columns)
	{
		const FVector2D C((It.Key.X + 0.5) * ChunkSize * VoxelSize, (It.Key.Y + 0.5) * ChunkSize * VoxelSize);
		if (FVector2D::Distance(C, FVector2D(Center)) < Radius + ChunkSize * VoxelSize * 0.75) { It.Value->bRenew = true; ++N; }
	}
	auto In = [&](const FIntVector& V) { return FVector2D::Distance(FVector2D(V.X, V.Y) * VoxelSize, FVector2D(Center)) < Radius + ChunkSize * VoxelSize; };
	for (auto It = BlockDamage.CreateIterator(); It; ++It) { if (In(It.Key())) { It.RemoveCurrent(); } }
	for (auto It = PendingCollapse.CreateIterator(); It; ++It) { if (In(*It)) { It.RemoveCurrent(); } }
	for (auto It = Broken.CreateIterator(); It; ++It) { if (In(*It)) { It.RemoveCurrent(); } }
	LoadSeeds.RemoveAll(In);
	FarNearCenter = FarFarCenter = FVector(1e12);   // anche il suolo lontano
	const double T0 = FPlatformTime::Seconds();
	const int32 Far = HideFarHouses(CityBox) + HideFarHouses(CityRound);
	// ripartito, ma le case erano state fatte quando lui c'era gia': non ci sono proprio, si rifanno
	if (Far == 0 && !EyeCruiserTown::Covers(FMath::FloorToInt(Center.X / VoxelSize), FMath::FloorToInt(Center.Y / VoxelSize))) { CityCenter = FVector(1e12); }
	UE_LOG(LogTemp, Display, TEXT("EyeVoxelWorld: %d colonne da rinnovare, %d case lontane cambiate in %.1f ms"), N, Far, (FPlatformTime::Seconds() - T0) * 1000.0);
}

int32 AEyeVoxelWorld::RenewLeft(const FVector& Center, double Radius) const
{
	int32 N = 0;
	for (const TPair<FIntPoint, TUniquePtr<FEyeVoxColumn>>& It : Columns)
	{
		const FVector2D C((It.Key.X + 0.5) * ChunkSize * VoxelSize, (It.Key.Y + 0.5) * ChunkSize * VoxelSize);
		if (FVector2D::Distance(C, FVector2D(Center)) < Radius && (It.Value->bRenew || It.Value->bGenPending)) { ++N; }
	}
	return N;
}

void AEyeVoxelWorld::NewScars(const FIntPoint& Lo, const FIntPoint& Hi, TMap<FIntPoint, TSet<int32>>& Seen, TArray<FIntVector>& Out) const
{
	for (int32 y = Lo.Y; y <= Hi.Y; ++y) for (int32 x = Lo.X; x <= Hi.X; ++x)
	{
		const TUniquePtr<FEyeVoxColumn>* C = Columns.Find(FIntPoint(x, y));
		if (!C || !(*C)->Scars.IsValid()) { continue; }
		TSet<int32>& S = Seen.FindOrAdd(FIntPoint(x, y));
		if (S.Num() == (*C)->Scars->Num()) { continue; }
		for (const int32 K : *(*C)->Scars) { bool bHad = false; S.Add(K, &bHad); if (!bHad) { Out.Add(FIntVector(x * ChunkSize + (K & 31), y * ChunkSize + ((K >> 5) & 31), K >> 10)); } }
	}
}

void AEyeVoxelWorld::LaunchGen(FEyeVoxColumn& C)
{
	const FGenerator G = Gen;
	const FIntPoint K = C.Key;
	C.bGenPending = true;
	C.BaseSerial = EyeBase::Serial();
	++GenInFlight;
	C.GenTask = UE::Tasks::Launch(UE_SOURCE_LOCATION, [G, K]()
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(EyeVoxel_Gen);
		TSharedPtr<FEyeVoxGenResult> R = MakeShared<FEyeVoxGenResult>();
		TArray<uint8> Raw;
		Raw.SetNumUninitialized(ColumnVolume);
		R->Samples.SetNum(ChunkSize * ChunkSize);
		G.GenerateColumn(K.X, K.Y, Raw.GetData(), R->Samples.GetData());
		for (int32 s = 0; s < SectionsPerColumn; ++s)
		{
			const uint8* Src = Raw.GetData() + s * SectionVolume;
			bool bUniform = true;
			for (int32 i = 1; i < SectionVolume; ++i)
			{
				if (Src[i] != Src[0]) { bUniform = false; break; }
			}
			if (bUniform)
			{
				R->Sections[s].Uniform = Src[0];
			}
			else
			{
				R->Sections[s].Data = MakeShared<TArray<uint8>, ESPMode::ThreadSafe>(Src, SectionVolume);
			}
		}
		R->Roof.SetNumZeroed(ChunkSize * ChunkSize);
		for (int32 i = 0; i < ChunkSize * ChunkSize; ++i)
		{
			for (int32 z = WorldHeight - 1; z > 0; --z) { if (!IsThin(Raw[i + z * ChunkSize * ChunkSize])) { R->Roof[i] = (uint8)z; break; } }
		}
		return R;
	}, UE::Tasks::ETaskPriority::BackgroundNormal);   // (Claude di Manu) in sottofondo: non ruba i nuclei al fotogramma
}

void AEyeVoxelWorld::FinishGen(FEyeVoxColumn& C)
{
	TSharedPtr<FEyeVoxGenResult> R = C.GenTask.GetResult();
	C.bGenPending = false;
	--GenInFlight;
	if (!R.IsValid())
	{
		return;
	}
	for (int32 s = 0; s < SectionsPerColumn; ++s)
	{
		C.Sections[s] = MoveTemp(R->Sections[s]);
	}
	C.Roof = MoveTemp(R->Roof);
	if (C.bGenerated)
	{
		// (Claude delle costruzioni) una colonna rinnovata: il disegno vecchio resta finche' non c'e' il nuovo; quelle accanto rifanno i bordi
		C.Scars.Reset();
		C.bModified = false;
		for (int32 dy = -1; dy <= 1; ++dy) for (int32 dx = -1; dx <= 1; ++dx)
		{
			const FIntPoint N = C.Key + FIntPoint(dx, dy);
			if (FEyeVoxColumn* Nc = FindColumn(N)) { if (Nc->MeshedMask | Nc->PendingMask) { Nc->DirtyMask = 0xFF; } }
		}
	}
	C.TopZ.SetNum(ChunkSize * ChunkSize);
	C.Biome.SetNum(ChunkSize * ChunkSize);
	for (int32 i = 0; i < ChunkSize * ChunkSize; ++i)
	{
		C.TopZ[i] = (uint8)FMath::Clamp(R->Samples[i].Height, 0, 255);
		C.Biome[i] = (uint8)R->Samples[i].Biome;
	}
	C.bGenerated = true;
	// (Claude di Manu) una caserma e' cambiata mentre questa colonna nasceva: la si riscrive
	if (C.BaseSerial != EyeBase::Serial())
	{
		for (int32 k = 0; k < 4; ++k)
		{
			const int32 P = EyeBase::PointAt(Gen, C.Key.X * ChunkSize + ((k & 1) ? ChunkSize - 1 : 0), C.Key.Y * ChunkSize + ((k & 2) ? ChunkSize - 1 : 0));
			if (P >= 0) { RestampBase(P); }
		}
	}
	// blocchi cambiati dagli altri giocatori quando questa colonna non c'era ancora
	if (TArray<TPair<FIntVector, uint8>>* Pend = PendingRemote.Find(C.Key))
	{
		EyeNet::FApplyScope Scope;
		for (const TPair<FIntVector, uint8>& E : *Pend) { SetVoxel(E.Key, E.Value); }
		PendingRemote.Remove(C.Key);
	}
}

void AEyeVoxelWorld::LaunchMesh(FEyeVoxColumn& C, uint8 Mask, bool bUrgent)
{
	C.DirtyMask &= ~Mask;
	C.PendingMask = Mask;
	++MeshInFlight;
	TSharedPtr<FVoxShot> W = MakeShared<FVoxShot>();
	W->Key = C.Key;
	W->Mask = Mask;
	W->bFine = C.bFine;
	for (int32 dy = 0; dy < 3; ++dy) for (int32 dx = 0; dx < 3; ++dx)
	{
		const FEyeVoxColumn* N = (dx == 1 && dy == 1) ? &C : FindColumn(C.Key + FIntPoint(dx - 1, dy - 1));
		if (!N || !N->bGenerated) { continue; }
		W->bHas[dy][dx] = true;
		W->Roof[dy][dx] = N->Roof;
		W->Scars[dy][dx] = N->Scars;
		for (int32 s = 0; s < SectionsPerColumn; ++s) { W->S[dy][dx][s] = N->Sections[s]; }
	}
	static const bool bSpy = FParse::Param(FCommandLine::Get(), TEXT("EyePelleSpia"));   // quanti blocchi rotti (li' niente pelle) ha ogni colonna
	if (bSpy && C.Scars.IsValid() && C.Scars->Num()) { UE_LOG(LogTemp, Display, TEXT("EyePelle: colonna %d %d, %d rotti, a %.0f s"), C.Key.X, C.Key.Y, C.Scars->Num(), GetWorld()->GetTimeSeconds()); }
	// quello che si rompe sotto gli occhi passa davanti; il mondo che arriva da lontano sta in sottofondo
	C.MeshTask = UE::Tasks::Launch(UE_SOURCE_LOCATION, [W]() { return MeshColumn(*W); }, bUrgent ? UE::Tasks::ETaskPriority::High : UE::Tasks::ETaskPriority::BackgroundNormal);
}

void AEyeVoxelWorld::FinishMeshes(double MaxSeconds)
{
	const double End = FPlatformTime::Seconds() + MaxSeconds;
	for (TPair<FIntPoint, TUniquePtr<FEyeVoxColumn>>& It : Columns)
	{
		FEyeVoxColumn& C = *It.Value;
		if (!C.PendingMask || !C.MeshTask.IsCompleted()) { continue; }
		const TSharedPtr<FEyeVoxColumnMesh> R = C.MeshTask.GetResult();
		C.MeshTask = UE::Tasks::TTask<TSharedPtr<FEyeVoxColumnMesh>>();
		const uint8 Done = C.PendingMask;
		C.PendingMask = 0;
		--MeshInFlight;
		if (!C.Mesh) { C.Mesh = AcquireMesh(C.Key); }
		// tutta la colonna in un colpo (quelle non rifatte restano com'erano)
		TArray<FEyeMeshPartPtr, TInlineAllocator<SectionsPerColumn>> All;
		const TArray<FEyeMeshPartPtr>& Old = C.Mesh->GetParts();
		for (int32 s = 0; s < SectionsPerColumn; ++s) { All.Add((Done & (1 << s)) ? R->Parts[s] : (Old.IsValidIndex(s) ? Old[s] : nullptr)); }
		C.Mesh->Set(0, All);
		C.MeshedMask |= Done;
		if (FPlatformTime::Seconds() > End) { break; }
	}
}

void AEyeVoxelWorld::UpdateColumns(double Now)
{
	static TArray<FIntPoint> Offsets;
	static int32 OffsetsRadius = -1;
	const int32 GenR = LoadRadius + 1;
	if (OffsetsRadius != GenR)
	{
		Offsets.Reset();
		for (int32 y = -GenR; y <= GenR; ++y)
		{
			for (int32 x = -GenR; x <= GenR; ++x)
			{
				if (x * x + y * y <= (GenR + 0.5f) * (GenR + 0.5f)) { Offsets.Add(FIntPoint(x, y)); }
			}
		}
		Offsets.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.SizeSquared() < B.SizeSquared(); });
		OffsetsRadius = GenR;
	}

	// Generazioni finite
	for (TPair<FIntPoint, TUniquePtr<FEyeVoxColumn>>& It : Columns)
	{
		FEyeVoxColumn& C = *It.Value;
		if (C.bGenPending && C.GenTask.IsCompleted())
		{
			FinishGen(C);
		}
	}
	// (Claude delle costruzioni) mentre si rifa' il suolo sotto un incrociatore si lavora con meta' dei processori: con tutti, il disegno
	// restava in coda ad aspettare (scatti di mezzo secondo). Quello che manca del tutto passa come sempre
	static double RenewAt = -100.0;
	const bool bCalm = Now >= RenewAt && Now - RenewAt < 12.0;
	const int32 CalmTasks = FMath::Clamp(FTaskGraphInterface::Get().GetNumWorkerThreads() / 2, 2, 8);
	auto WaitsRenewal = [&](const FIntPoint& Key)   // si ridisegna una volta sola, quando anche le otto accanto sono rifatte
	{
		for (int32 dy = -1; dy <= 1; ++dy) for (int32 dx = -1; dx <= 1; ++dx) { const FEyeVoxColumn* N = FindColumn(Key + FIntPoint(dx, dy)); if (N && N->bGenerated && (N->bRenew || N->bGenPending)) { return true; } }
		return false;
	};

	Focus = EyeDeep::Pull(Focus);   // (Claude di Manu) la citta' di sotto della campagna si carica tutta
	const FIntPoint Center(FloorDiv(FMath::FloorToInt(Focus.X / VoxelSize), ChunkSize), FloorDiv(FMath::FloorToInt(Focus.Y / VoxelSize), ChunkSize));
	for (const FIntPoint& O : Offsets)
	{
		if (bSuspended)
		{
			break;   // in orbita: niente mondo attorno a te
		}
		const FIntPoint K = Center + O;
		TUniquePtr<FEyeVoxColumn>* Found = Columns.Find(K);
		FEyeVoxColumn* C = Found ? Found->Get() : nullptr;
		if (!C)
		{
			if (GenInFlight >= MaxGenTasks)
			{
				continue;
			}
			TUniquePtr<FEyeVoxColumn> New = MakeUnique<FEyeVoxColumn>();
			New->Key = K;
			C = New.Get();
			Columns.Add(K, MoveTemp(New));
		}
		C->LastWanted = Now;
		if (!C->bGenerated)
		{
			if (!C->bGenPending && GenInFlight < MaxGenTasks)
			{
				LaunchGen(*C);
			}
			continue;
		}
		const bool bMeshRange = O.SizeSquared() <= LoadRadius * LoadRadius + LoadRadius;
		if (!bMeshRange || C->PendingMask) { continue; }
		// Isteresi: resta la geometria di prima finche' il nuovo dettaglio e' pronto.
		const bool bWantFine = O.SizeSquared() <= (C->bFine ? 9 : 4);
		if (C->bFine != bWantFine) { C->bFine = bWantFine; C->DirtyMask = 0xFF; }
		const uint8 Need = C->DirtyMask | (uint8)~C->MeshedMask;
		if (!Need || MeshInFlight >= MaxMeshTasks || !NeighborsGenerated(K)) { continue; }
		if (bCalm && C->MeshedMask == 0xFF && ((MeshInFlight >= CalmTasks && O.SizeSquared() > 4) || WaitsRenewal(K))) { continue; }
		LaunchMesh(*C, Need, C->MeshedMask == 0xFF && O.SizeSquared() <= 4);
	}
	// (Claude delle costruzioni) le colonne da rinnovare, prima le piu' vicine a chi guarda, coi posti rimasti liberi
	if (!bSuspended)
	{
		TArray<TPair<int32, FEyeVoxColumn*>, TInlineAllocator<64>> Redo;
		for (TPair<FIntPoint, TUniquePtr<FEyeVoxColumn>>& It : Columns) { if (It.Value->bRenew && It.Value->bGenerated && !It.Value->bGenPending) { Redo.Emplace((It.Key - Center).SizeSquared(), It.Value.Get()); } }
		if (Redo.Num()) { RenewAt = Now; }
		Redo.Sort([](const TPair<int32, FEyeVoxColumn*>& A, const TPair<int32, FEyeVoxColumn*>& B) { return A.Key < B.Key; });
		for (const TPair<int32, FEyeVoxColumn*>& Q : Redo) { if (GenInFlight + MeshInFlight >= CalmTasks) { break; } Q.Value->bRenew = false; LaunchGen(*Q.Value); }
	}

	// In rete (chi ospita): il mondo resta vivo anche attorno agli altri giocatori (solo i dati, senza mesh:
	// servono ai nemici, ai colpi e ai blocchi che rompono)
	const int32 ExtraR = FMath::Min(GenR, 9);
	for (const FVector& F : ExtraFoci)
	{
		const FIntPoint EC(FloorDiv(FMath::FloorToInt(F.X / VoxelSize), ChunkSize), FloorDiv(FMath::FloorToInt(F.Y / VoxelSize), ChunkSize));
		for (const FIntPoint& O : Offsets)
		{
			if (O.SizeSquared() > ExtraR * ExtraR) { break; }
			const FIntPoint K = EC + O;
			TUniquePtr<FEyeVoxColumn>* Found = Columns.Find(K);
			FEyeVoxColumn* C = Found ? Found->Get() : nullptr;
			if (!C)
			{
				if (GenInFlight >= MaxGenTasks) { continue; }
				TUniquePtr<FEyeVoxColumn> New = MakeUnique<FEyeVoxColumn>();
				New->Key = K;
				C = New.Get();
				Columns.Add(K, MoveTemp(New));
			}
			C->LastWanted = Now;
			if (!C->bGenerated && !C->bGenPending && GenInFlight < MaxGenTasks) { LaunchGen(*C); }
		}
	}

	// Modifiche: si rifanno subito (sono vicine al giocatore); se la colonna e' gia' in lavorazione, appena finisce
	TSet<FIntPoint> Later;
	for (const FIntPoint& K : DirtyColumns)
	{
		FEyeVoxColumn* C = FindColumn(K);
		if (!C || !C->bGenerated || !C->DirtyMask) { continue; }
		if (C->PendingMask) { Later.Add(K); continue; }
		LaunchMesh(*C, C->DirtyMask, true);
	}
	DirtyColumns = MoveTemp(Later);

	// (Claude di Manu) cambiato lo stile (F9): gli spigoli vicini si rifanno
	static bool bBevels = EyeLook::Bevels();
	if (bBevels != EyeLook::Bevels())
	{
		bBevels = !bBevels;
		for (TPair<FIntPoint, TUniquePtr<FEyeVoxColumn>>& It : Columns) { It.Value->DirtyMask = 0xFF; }
	}

	// Lontane: via la mesh; via anche i dati se nessuno le ha toccate
	TArray<FIntPoint> ToRemove;
	for (TPair<FIntPoint, TUniquePtr<FEyeVoxColumn>>& It : Columns)
	{
		FEyeVoxColumn& C = *It.Value;
		if ((!C.bStale && Now - C.LastWanted < 1.5) || C.bGenPending || C.PendingMask)
		{
			continue;
		}
		if (C.bStale) { ReleaseColumn(C); ToRemove.Add(It.Key); continue; }
		if (C.Mesh || C.MeshedMask)
		{
			ReleaseColumn(C);
		}
		if (!C.bModified)
		{
			ToRemove.Add(It.Key);
		}
	}
	for (const FIntPoint& K : ToRemove)
	{
		Columns.Remove(K);
	}
}

void AEyeVoxelWorld::UpdateFar(double Now)
{
	const double Moved = FVector::Dist2D(Focus, FarNearCenter);
	if (bFarNearPending && FarNearTask.IsCompleted())
	{
		TSharedPtr<FEyeVoxMeshData> R = FarNearTask.GetResult();
		bFarNearPending = false;
		if (R.IsValid() && FarNearCenter.X < 1e11)   // (appena azzerato: era il suolo di prima)
		{
			if (FarNear->GetNumSections() == 0) { UE_LOG(LogTemp, Display, TEXT("EyeVoxelWorld: suolo lontano (1,2 km) pronto a %.2f s"), Now); }
			FarNear->SetWorldLocation(FVector(FarNearCenter.X, FarNearCenter.Y, 0.0));
			FarNear->CreateMeshSection_LinearColor(0, R->Verts, R->Tris, R->Normals, R->UVs, R->Colors, false);
		}
	}
	if (bFarFarPending && FarFarTask.IsCompleted())
	{
		TSharedPtr<FEyeVoxMeshData> R = FarFarTask.GetResult();
		bFarFarPending = false;
		if (R.IsValid() && FarFarCenter.X < 1e11)
		{
			if (FarFar->GetNumSections() == 0) { UE_LOG(LogTemp, Display, TEXT("EyeVoxelWorld: suolo lontano (7 km) pronto a %.2f s"), Now); }
			FarFar->SetWorldLocation(FVector(FarFarCenter.X, FarFarCenter.Y, 0.0));
			FarFar->CreateMeshSection_LinearColor(0, R->Verts, R->Tris, R->Normals, R->UVs, R->Colors, false);
		}
	}
	// IL PAESAGGIO LONTANO NON C'E' PIU' (chiesto: le sagome dei palazzi e le colline finte spuntavano male). Da terra il
	// mondo finisce dove finiscono i blocchi, dentro la nebbia (AEyeTerraDirector). Solo in volo, in alto, resta il suolo
	// nudo sotto la nave: senza, si atterrerebbe nel vuoto
	const FGenerator G = Gen;
	{
		const bool bMoon = IsMoon(PlanetAtWorld(Focus.X));   // (Claude di Simo) sulla luna niente aria: il suolo lontano si vede sempre, anche a piedi
		const float Up = Focus.Z - Gen.SampleNow(FMath::FloorToInt(Focus.X / VoxelSize), FMath::FloorToInt(Focus.Y / VoxelSize)).Height * VoxelSize;
		static const bool bNoFar = FParse::Param(FCommandLine::Get(), TEXT("EyeSenzaLontano"));   // per misurare quanto costa
		const bool bWant = !bNoFar && !bSuspended && (bMoon || Up > (bFarShown ? 5000.f : 7000.f));   // (Claude di Manu) prima da 160 m: in volo radente non si vedeva niente
		if ((Up > 2500.f || bMoon) && !bNoFar) { FLinearColor Avg; EyeGroundMap::Get(Gen, PlanetAtWorld(Focus.X), Avg); }   // la mappa si prepara appena ci si alza
		if (bWant != bFarShown)
		{
			bFarShown = bWant;
			FarNear->SetVisibility(bWant);
			FarFar->SetVisibility(bWant);
			CityBox->SetVisibility(bWant);
			CityRound->SetVisibility(bWant);
			if (bWant) { CityCenter = FarNearCenter = FarFarCenter = FVector(1e12); CityBox->ClearInstances(); CityRound->ClearInstances(); FarNear->ClearAllMeshSections(); FarFar->ClearAllMeshSections(); }   // via quello vecchio: era di un altro posto
		}
	}
	if (bFarShown && !bFarNearPending && Moved > 20000.0)
	{
		FarNearCenter = FVector(FMath::GridSnap(Focus.X, 800.0), FMath::GridSnap(Focus.Y, 800.0), 0.0);
		const FVector C = FarNearCenter;
		const double Hole = 0.0;   // (Claude di Manu) niente buco: dove ci sono i blocchi lo abbassa il materiale (parametro Hole), cosi' correndo non si vede il vuoto
		bFarNearPending = true;
		FarNearTask = UE::Tasks::Launch(UE_SOURCE_LOCATION, [G, C, Hole]() { return BuildFar(G, C, 120000.0, 800.0, Hole, 150.0); });
	}
	if (bFarShown && !bFarFarPending && FVector::Dist2D(Focus, FarFarCenter) > 30000.0)
	{
		FarFarCenter = FVector(FMath::GridSnap(Focus.X, 4800.0), FMath::GridSnap(Focus.Y, 4800.0), 0.0);
		const FVector C = FarFarCenter;
		bFarFarPending = true;
		FarFarTask = UE::Tasks::Launch(UE_SOURCE_LOCATION, [G, C]() { return BuildFar(G, C, 700000.0, 4800.0, 60000.0, 450.0); });
	}
	// (Claude di Manu) I PALAZZI LONTANI (3 km attorno): stesse case, stesso posto e stessa altezza di quelle a blocchi
	if (bCityPending && CityTask.IsCompleted())
	{
		const TSharedPtr<FEyeFarCity> R = CityTask.GetResult();
		bCityPending = false;
		if (R.IsValid() && CityCenter.X < 1e11 && bFarShown)
		{
			for (int32 k = 0; k < 2; ++k)
			{
				UInstancedStaticMeshComponent* C = k ? CityRound : CityBox;
				C->ClearInstances();
				GFarHidden.Remove(C);
				C->SetWorldLocation(CityCenter);
				if (R->Xf[k].Num() == 0) { continue; }
				C->PreAllocateInstancesMemory(R->Xf[k].Num());
				C->AddInstances(R->Xf[k], false, false, false);
				C->SetCustomData(0, R->Xf[k].Num() - 1, R->Data[k], true);
				HideFarHouses(C);   // e' atterrato un incrociatore mentre si facevano
			}
			UE_LOG(LogTemp, Display, TEXT("EyeVoxelWorld: palazzi lontani %d + %d"), R->Xf[0].Num(), R->Xf[1].Num());
		}
	}
	if (bFarShown && !bCityPending && FVector::Dist2D(Focus, CityCenter) > 60000.0)
	{
		CityCenter = FVector(FMath::GridSnap(Focus.X, 3200.0), FMath::GridSnap(Focus.Y, 3200.0), 0.0);
		const FVector C = CityCenter;
		bCityPending = true;
		CityTask = UE::Tasks::Launch(UE_SOURCE_LOCATION, [G, C]()
		{
			TSharedPtr<FEyeFarCity> Out = MakeShared<FEyeFarCity>();
			TArray<EyeGroundMap::FFarHouse> H;
			EyeGroundMap::Houses(G, C, 320000.0, H);
			for (const EyeGroundMap::FFarHouse& B : H)
			{
				const int32 k = B.bRound ? 1 : 0;
				Out->Xf[k].Add(FTransform(FQuat::Identity, B.Pos + FVector(0, 0, B.Size.Z * 0.5), B.Size / 100.0));
				Out->Data[k].Append({ B.Color.R, B.Color.G, B.Color.B, B.Lit, (float)B.Mid.X, (float)B.Mid.Y, (float)(FMath::Max(B.Size.X, B.Size.Y) * (B.bRound ? PI : 1.0) / 100.0), (float)(B.Size.Z / 100.0), (float)B.Style, B.Foot / 100.f });
			}
			return Out;
		}, UE::Tasks::ETaskPriority::BackgroundNormal);
	}
	UpdateFarLook(Focus);
	Water->SetWorldLocation(FVector(FMath::GridSnap(Focus.X, 100.0), FMath::GridSnap(Focus.Y, 100.0), WaterLevel * VoxelSize - 12.0 + EyePlanetRules::Tide(this, PlanetAtWorld(Focus.X))));   // (Claude di Simo) con la marea
	if (const int32 WPl = PlanetAtWorld(Focus.X); WaterMat && WPl != WaterPlanet)
	{
		WaterPlanet = WPl;
		const FEyePlanetSky& Sea = EyePlanetSky::Of(WPl);
		WaterMat->SetVectorParameterValue(TEXT("Diffonde"), Sea.Scatter); WaterMat->SetVectorParameterValue(TEXT("Assorbe"), Sea.Absorb); WaterMat->SetVectorParameterValue(TEXT("Vene"), Sea.Glow);
		WaterMat->SetScalarParameterValue(TEXT("Onda"), Sea.Wave); WaterMat->SetScalarParameterValue(TEXT("Schiuma"), Sea.Foam);
	}
	// sotto il livello del mare ma sulla terraferma (una buca, una base scavata): il piano del mare visto da sotto
	// copriva tutto il mondo. Lo si spegne finche' non si torna su (o nel mare vero).
	if (!bSuspended)
	{
		const FIntVector FV = ToVoxel(Focus);
		const bool bDryPit = IsMoon(PlanetAt(FV.X)) || Focus.Z < WaterLevel * VoxelSize + 120.0 && !EyePlanetRules::IsSea(this, this, FV.X, FV.Y) && !EyeDeep::Covers(FV.X, FV.Y);
		if (Water->IsVisible() == bDryPit) { Water->SetVisibility(!bDryPit); }
	}
}

void AEyeVoxelWorld::UpdateFarLook(const FVector& Focus0)
{
	// fin dove i blocchi sono pronti: li' il suolo e i palazzi lontani si nascondono (se correndo mancano, restano loro)
	if (!bFarShown || !FarMat) { return; }
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FVector Cam = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : Focus0;
	FarHoleTimer -= GetWorld()->GetDeltaSeconds();
	if (FarHoleTimer <= 0.f)
	{
		FarHoleTimer = 0.1f;
		FarHole = FMath::Max(0.f, DrawnDistance(Cam) - 1200.f);
	}
	FLinearColor Avg;
	UTexture2D* Map = EyeGroundMap::Get(Gen, PlanetAtWorld(Cam.X), Avg);
	FarMat->SetScalarParameterValue(TEXT("Hole"), FarHole);
	FarMat->SetScalarParameterValue(TEXT("MapOn"), Map ? 1.f : 0.f);
	if (Map) { FarMat->SetTextureParameterValue(TEXT("MapTex"), Map); }
	if (CityMat)
	{
		CityMat->SetScalarParameterValue(TEXT("Hole"), FarHole - 1600.f);
		CityMat->SetVectorParameterValue(TEXT("CamRel"), FLinearColor((float)(Cam.X - CityBox->GetComponentLocation().X), (float)(Cam.Y - CityBox->GetComponentLocation().Y), 0.f, 0.f));
	}
}

void AEyeVoxelWorld::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	bNetSync = EyeNet::IsNet(this);
	if (!bHasFocus)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	// in ORBITA il mondo a blocchi si spegne (la citta' non serve, sotto c'e' la sfera del pianeta):
	// le colonne se ne vanno da sole (restano solo i dati di quelle cambiate), via il lontano e il mare
	const bool bOrbit = AEyeTerraSpace::InOrbit(this);
	if (bOrbit != bSuspended)
	{
		bSuspended = bOrbit;
		if (FarNear) { FarNear->ClearAllMeshSections(); }
		if (FarFar) { FarFar->ClearAllMeshSections(); }
		if (Water) { Water->SetVisibility(!bOrbit); }
		CityCenter = FarNearCenter = FarFarCenter = FVector(1e12);
		if (CityBox) { CityBox->ClearInstances(); CityRound->ClearInstances(); CityBox->SetVisibility(false); CityRound->SetVisibility(false); }
		bFarShown = false;
		UE_LOG(LogTemp, Display, TEXT("EyeVoxelWorld: %s a %.2f s"), bOrbit ? TEXT("in orbita, mondo spento") : TEXT("giu' dall'orbita, mondo acceso"), Now);
	}
	UpdateColumns(Now);
	FinishMeshes(0.002);
	UpdatePendingCollapse();
	// (Claude di Simo) prova dei muri portanti
	static const bool bLoadTest = FParse::Param(FCommandLine::Get(), TEXT("EyeLoadTest"));
	if (bLoadTest)
	{
		static float LT = 0.f; static int32 LStep = 0;
		LT += DeltaSeconds;
		APawn* LP = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
		if (LStep == 0 && LT > 25.f && LP) { LStep = DebugBlowGroundFloor(LP->GetActorLocation()) > 0 ? 1 : 0; if (!LStep) { LT = 15.f; } else { LT = 0.f; } }
		if (LStep == 1 && LT > 2.f && LP) { LStep = 2; FVector At = LP->GetActorLocation(); if (Falling.Num()) { At = Falling[0].Origin; } if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->ConsoleCommand(TEXT("HighResShot 1")); } }
		if (LStep == 2 && LT > 12.f) { LStep = 3; UE_LOG(LogTemp, Display, TEXT("EyeLoadTest: palazzi crollati %d, pezzi che cadono ancora %d"), LoadCollapses, Falling.Num()); FPlatformMisc::RequestExit(false); }
	}
	// (Claude di Simo) i muri portanti: un palazzo ogni 0,2 s
	LoadTimer -= DeltaSeconds;
	if (LoadSeeds.Num() && LoadTimer <= 0.f && !Frame)
	{
		LoadTimer = 0.2f;
		const FIntVector S = LoadSeeds.Pop(EAllowShrinking::No);
		CheckLoad(S);
	}
	UpdateFalling(FMath::Min(DeltaSeconds, 0.05f));
	if (!bSuspended)
	{
		UpdateFar(Now);
	}
	else if (MeshPool.Num())
	{
		// le mesh liberate non si tengono in serbo: la memoria torna libera
		for (UEyeMesh* M : MeshPool)
		{
			if (M) { AllMeshes.RemoveSwap(M); M->DestroyComponent(); }
		}
		MeshPool.Reset();
	}
}

UEyeMesh* AEyeVoxelWorld::DetachToMesh(const TArray<FIntVector>& Cells, FVector& OutOrigin)
{
	if (Cells.Num() == 0)
	{
		return nullptr;
	}
	FIntVector Min = Cells[0];
	for (const FIntVector& V : Cells)
	{
		Min.X = FMath::Min(Min.X, V.X); Min.Y = FMath::Min(Min.Y, V.Y); Min.Z = FMath::Min(Min.Z, V.Z);
	}
	TMap<FIntVector, uint8> World;
	for (const FIntVector& V : Cells)
	{
		World.Add(V, GetVoxel(V));
	}
	{
		const AEyeCitizens::FMute Mute;   // una nave che parte non e' un danno alla citta'
		for (const FIntVector& V : Cells)
		{
			SetVoxel(V, 0);
		}
	}
	OutOrigin = FVector(Min) * VoxelSize;
	UEyeMesh* PM = NewObject<UEyeMesh>(this);
	PM->SetupAttachment(RootComponent);
	PM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PM->SetAbsolute(true, true, true);
	PM->RegisterComponent();
	PM->SetWorldLocation(OutOrigin);
	PM->SetMaterial(0, VoxelMaterial);
	PM->bNeverDistanceCull = true;
	BuildCellMesh(World, Min, PM, false, true);
	return PM;
}

UEyeMesh* AEyeVoxelWorld::MeshFromCells(const TMap<FIntVector, uint8>& Cells, FVector& OutOrigin)
{
	if (Cells.Num() == 0)
	{
		return nullptr;
	}
	FIntVector Min(INT_MAX);
	for (const TPair<FIntVector, uint8>& C : Cells)
	{
		Min = FIntVector(FMath::Min(Min.X, C.Key.X), FMath::Min(Min.Y, C.Key.Y), FMath::Min(Min.Z, C.Key.Z));
	}
	// quello che doveva ancora arrivare in quei posti (la nave posata) non va piu' rimesso
	for (TPair<FIntPoint, TArray<TPair<FIntVector, uint8>>>& P : PendingRemote)
	{
		P.Value.RemoveAll([&Cells](const TPair<FIntVector, uint8>& E) { return Cells.Contains(E.Key); });
	}
	OutOrigin = FVector(Min) * VoxelSize;
	UEyeMesh* PM = NewObject<UEyeMesh>(this);
	PM->SetupAttachment(RootComponent);
	PM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PM->SetAbsolute(true, true, true);
	PM->RegisterComponent();
	PM->SetWorldLocation(OutOrigin);
	PM->SetMaterial(0, VoxelMaterial);
	PM->bNeverDistanceCull = true;
	BuildCellMesh(Cells, Min, PM);
	return PM;
}

void AEyeVoxelWorld::BuildCellMesh(const TMap<FIntVector, uint8>& Cells, const FIntVector& Min, UEyeMesh* PM, bool bSolid, bool bSmooth) const
{
	if (!PM)
	{
		return;
	}
	// navi, giganti, pezzi staccati: niente curva del pianeta (M_Voxel, dato 9 = Flat). Con la curva i blocchi
	// si spostavano ognuno un po' diverso secondo la distanza dalla telecamera e in volo "viaggiavano" sulla nave.
	PM->SetCustomPrimitiveDataFloat(9, 1.f);
	TMap<FIntVector, uint8> Set;
	Set.Reserve(Cells.Num());
	for (const TPair<FIntVector, uint8>& C : Cells)
	{
		if (C.Value) { Set.Add(C.Key - Min, C.Value); }
	}
	FEyeVoxMeshData M;
	// (Claude di Manu) la pelle liscia anche per navi e giganti (i pezzi che cadono restano cubi: sono rotti)
	FSkin Skin;
	bool bSkin = false;
	if (bSmooth && EyeLook::Bevels() && Set.Num())
	{
		FIntVector Mx(0), Mn(MAX_int32);
		for (const TPair<FIntVector, uint8>& C : Set) { Mx = FIntVector(FMath::Max(Mx.X, C.Key.X), FMath::Max(Mx.Y, C.Key.Y), FMath::Max(Mx.Z, C.Key.Z)); Mn = FIntVector(FMath::Min(Mn.X, C.Key.X), FMath::Min(Mn.Y, C.Key.Y), FMath::Min(Mn.Z, C.Key.Z)); }
		bSkin = Mn.GetMin() >= 0 && (int64)(Mx.X + 7) * (Mx.Y + 7) * (Mx.Z + 7) < 12000000;
		if (bSkin)
		{
			Skin.Init(Mx.X + 1, Mx.Y + 1, Mx.Z + 1);
			for (const TPair<FIntVector, uint8>& C : Set) { Skin.Cell[Skin.C(C.Key.X, C.Key.Y, C.Key.Z)] = FSkin::Kind(C.Value); }
			Skin.Close();
		}
	}
	static const FIntVector Dirs[6] = { FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, 1), FIntVector(0, 0, -1) };
	for (const TPair<FIntVector, uint8>& It : Set)
	{
		const FIntVector C = It.Key;
		const FLinearColor Col = BlockColor(It.Value);
		for (const FIntVector& D : Dirs)
		{
			if (Set.Contains(C + D)) { continue; }
			const FVector N(D);
			const int32 d = (D.X != 0) ? 0 : (D.Y != 0 ? 1 : 2);
			const int32 u = (d + 1) % 3, v = (d + 2) % 3;
			const int32 sgn = D.X + D.Y + D.Z;
			const int32 V0 = M.Verts.Num();
			for (int32 k = 0; k < 4; ++k)
			{
				FVector P;
				P[d] = C[d] + (sgn > 0 ? 1 : 0);
				P[u] = C[u] + ((k == 1 || k == 2) ? 1 : 0);
				P[v] = C[v] + (k >= 2 ? 1 : 0);
				// come nel mondo: lo scafo si arrotonda (vertici verso la superficie media degli 8 blocchi attorno)
				FVector Nrm = N;
				FVector Pos = P * VoxelSize;
				if (bSkin)
				{
					const FSkin::FPt& S = Skin.At(FMath::RoundToInt(P.X), FMath::RoundToInt(P.Y), FMath::RoundToInt(P.Z));
					if (S.bSoft) { Pos += FVector(S.Off); const FVector Gr(S.N); if (FVector::DotProduct(Gr, N) > 0.08f) { Nrm = (N * 0.12f + Gr * 0.88f).GetSafeNormal(); } }
				}
				else if (IsSmoothBlock(It.Value))
				{
					const FIntVector L(FMath::RoundToInt(P.X), FMath::RoundToInt(P.Y), FMath::RoundToInt(P.Z));
					FVector Gr = FVector::ZeroVector;
					int32 NSolid = 0;
					bool bAll = true;
					for (int32 o = 0; o < 8; ++o)
					{
						const int32 ox = o & 1, oy = (o >> 1) & 1, oz = (o >> 2) & 1;
						if (const uint8* Nb = Set.Find(L + FIntVector(ox - 1, oy - 1, oz - 1)))
						{
							if (*Nb == 0) { continue; }
							Gr -= FVector(ox - 0.5f, oy - 0.5f, oz - 0.5f);
							++NSolid;
							bAll &= IsSmoothBlock(*Nb);
						}
					}
					if (Gr.SizeSquared() > 0.01f)
					{
						Gr.Normalize();
						if (bAll && NSolid > 0 && NSolid < 8) { Pos += Gr * ((NSolid / 8.f) - 0.5f) * VoxelSize * 1.15f; }
						if (FVector::DotProduct(Gr, N) > 0.15f) { Nrm = (N * 0.25f + Gr * 0.75f).GetSafeNormal(); }
					}
				}
				M.Verts.Add(Pos);
				M.Normals.Add(Nrm);
				FLinearColor VC = Col;
				VC.A = Block(It.Value).Emissive;
				M.Colors.Add(VC);
				M.UVs.Add(FVector2D(BlockPattern(It.Value), 0.0));
			}
			if (sgn > 0) { M.Tris.Append({ V0, V0 + 3, V0 + 1, V0 + 1, V0 + 3, V0 + 2 }); }
			else { M.Tris.Append({ V0, V0 + 1, V0 + 3, V0 + 1, V0 + 2, V0 + 3 }); }
		}
	}
	PM->ClearAllMeshSections();
	PM->CreateMeshSection_LinearColor(0, M.Verts, M.Tris, M.Normals, M.UVs, M.Colors, bSolid, true);
	PM->SetMaterial(0, VoxelMaterial);
}

void AEyeVoxelWorld::ApplyRemoteVoxel(const FIntVector& V, uint8 Type)
{
	// (Claude di Simo) un blocco caduto su un altro computer: qui cade davvero (dopo il pacchetto, FlushRemoteFalls)
	if (Type == FallMark)
	{
		const uint8 Now = GetVoxel(V);
		if (Now != 0 && Now != 255 && RemoteFall.Num() < 40000) { RemoteFall.Add(V); return; }
		Type = 0;
	}
	if (Type >= BaseMark && Type < BaseMark + 8)
	{
		// (Claude di Manu) una caserma rasa al suolo, finita dagli operai o passata di mano
		const int32 P = EyeBase::PointAt(Gen, V.X, V.Y);
		if (P < 0) { return; }
		FlushRemoteFalls();   // prima cadono i pezzi arrivati fin qui
		EyeBase::SetState(P, { (uint8)(Type & 3), (Type & 4) != 0 });
		RestampBase(P);
		return;
	}
	if (V.Z < 1 || V.Z >= WorldHeight)
	{
		return;
	}
	const FIntPoint K(FloorDiv(V.X, ChunkSize), FloorDiv(V.Y, ChunkSize));
	FEyeVoxColumn* C = FindColumn(K);
	if (!C || !C->bGenerated)
	{
		// la colonna qui non esiste ancora: il cambio aspetta che venga generata
		PendingRemote.FindOrAdd(K).Add(TPair<FIntVector, uint8>(V, Type));
		return;
	}
	SetVoxel(V, Type);
}

// ----------------------------------------------------------------------
// (Claude di Simo) I MURI PORTANTI
// Un palazzo e' l'insieme dei blocchi costruiti attaccati fra loro sopra il terreno (strade e terreno esclusi). Piano per
// piano si confronta quanti blocchi ci sono adesso con quanti ce n'erano (adesso + quelli rotti, `Broken`): se a un piano
// resta meno del 45% e sopra c'e' abbastanza peso, quel piano cede e tutto quello che sta sopra crolla a lastre.
// ----------------------------------------------------------------------
int32 AEyeVoxelWorld::TopAt(int32 X, int32 Y) const
{
	const FEyeVoxColumn* C = FindColumn(FIntPoint(FloorDiv(X, ChunkSize), FloorDiv(Y, ChunkSize)));
	if (!C || !C->bGenerated || C->TopZ.Num() != ChunkSize * ChunkSize) { return WorldHeight; }
	return C->TopZ[Mod(X, ChunkSize) + Mod(Y, ChunkSize) * ChunkSize];
}

namespace
{
	/** Fa parte di un palazzo? (no terreno, piante, carne, macerie) */
	bool IsLoadBlock(uint8 T)
	{
		T &= 0x7F;
		switch (T)
		{
		case Air: case Bedrock: case Dirt: case AshGrass: case RedGrass: case Rock: case DarkRock: case Ash: case AshSnow:
		case Bark: case LeafDark: case FungusCap: case FungusGlow: case PaleCap: case EyeWhite: case Iris: case Pupil: case IrisGold:
		case ToxicGoo: case Flesh: case FleshDark: case Vein: case Bone: case Coral: case JellyGlow: case Moss: case Sand:
		case Ice: case Crystal: case Seaweed: case Pebbles: case Oil: case Rubble: case Ember:
			return false;
		default:
			return true;
		}
	}
}

void AEyeVoxelWorld::CheckLoad(const FIntVector& Start)
{
	constexpr int32 Limit = 60000;
	const uint8 T0 = GetVoxel(Start);
	if (T0 == 0 || T0 == 255 || !IsLoadBlock(T0) || Start.Z <= TopAt(Start.X, Start.Y)) { return; }
	// il palazzo
	TArray<FIntVector> Stack;
	TSet<FIntVector> Seen;
	Stack.Add(Start);
	Seen.Add(Start);
	static const FIntVector Order[6] = { FIntVector(0, 0, 1), FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, -1) };
	while (Stack.Num())
	{
		const FIntVector V = Stack.Pop(EAllowShrinking::No);
		for (const FIntVector& O : Order)
		{
			const FIntVector N = V + O;
			if (Seen.Contains(N)) { continue; }
			const uint8 T = GetVoxel(N);
			if (T == 255) { return; }   // il palazzo finisce dove il mondo non c'e': meglio non toccarlo
			if (T == 0 || !IsLoadBlock(T) || N.Z <= TopAt(N.X, N.Y)) { continue; }
			Seen.Add(N);
			Stack.Add(N);
		}
		if (Seen.Num() > Limit) { return; }
	}
	if (Seen.Num() < 300) { return; }
	// piano per piano: quanti blocchi ci sono, quanti ce n'erano
	FIntVector Min(INT32_MAX), Max(INT32_MIN);
	for (const FIntVector& V : Seen) { Min = Min.ComponentMin(V); Max = Max.ComponentMax(V); }
	if (Max.Z - Min.Z < 6) { return; }
	TArray<int32> Now, Was;
	Now.Init(0, Max.Z - Min.Z + 1);
	Was.Init(0, Max.Z - Min.Z + 1);
	for (const FIntVector& V : Seen) { ++Now[V.Z - Min.Z]; }
	for (const FIntVector& B : Broken)
	{
		if (B.X < Min.X || B.X > Max.X || B.Y < Min.Y || B.Y > Max.Y || B.Z < Min.Z || B.Z > Max.Z) { continue; }
		if (B.Z <= TopAt(B.X, B.Y)) { continue; }
		++Was[B.Z - Min.Z];
	}
	// i blocchi tolti dai seed di altri palazzi vicini: li togliamo dalla coda (questo e' gia' controllato)
	LoadSeeds.RemoveAll([&](const FIntVector& S) { return S.X >= Min.X - 1 && S.X <= Max.X + 1 && S.Y >= Min.Y - 1 && S.Y <= Max.Y + 1 && S.Z >= Min.Z - 1 && S.Z <= Max.Z + 1; });
	int32 Above = Seen.Num();
	int32 Cut = -1;
	for (int32 z = 0; z < Now.Num(); ++z)
	{
		Above -= Now[z];
		const int32 Orig = Now[z] + Was[z];
		if (Orig >= 12 && Was[z] >= 6 && Now[z] < Orig * 0.45f && Above >= 150) { Cut = z; break; }
	}
	if (Cut < 0 && FParse::Param(FCommandLine::Get(), TEXT("EyeLoadTest")) && Seen.Num() > 1000)
	{
		FString Lv; for (int32 z = 0; z < FMath::Min(6, Now.Num()); ++z) { Lv += FString::Printf(TEXT(" %d/%d"), Now[z], Now[z] + Was[z]); }
		UE_LOG(LogTemp, Display, TEXT("EyeLoad: regge (%d blocchi, piani:%s)"), Seen.Num(), *Lv);
	}
	if (Cut < 0) { return; }
	// crolla tutto da li' in su: a lastre di 8 piani, prima quelle in basso
	const int32 ZC = Min.Z + Cut;
	TMap<int32, TArray<FIntVector>> Bands;
	for (const FIntVector& V : Seen) { if (V.Z >= ZC) { Bands.FindOrAdd((V.Z - ZC) / 8).Add(V); } }
	TArray<int32> Keys;
	Bands.GetKeys(Keys);
	Keys.Sort();
	int32 Total = 0;
	{
		TGuardValue<bool> Guard(bLoadFalling, true);
		for (int32 k : Keys) { Total += Bands[k].Num(); SpawnFalling(Bands[k]); }
	}
	// i rotti di questo palazzo non servono piu'
	for (auto It = Broken.CreateIterator(); It; ++It)
	{
		const FIntVector& B = *It;
		if (B.X >= Min.X && B.X <= Max.X && B.Y >= Min.Y && B.Y <= Max.Y && B.Z >= ZC) { It.RemoveCurrent(); }
	}
	++LoadCollapses;
	const FVector Mid = (FVector(Min + Max) * 0.5f + FVector(0.5f)) * VoxelSize;
	AEyeSurvivor::Shake(this, Mid, 1.2f, 15000.f);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		// il piano che cede: uno sbuffo di polvere e calcinacci tutto attorno
		const float ZW = (ZC + 0.5f) * VoxelSize;
		for (int32 k = 0; k < 10; ++k)
		{
			const FVector P(FMath::FRandRange(float(Min.X), float(Max.X + 1)) * VoxelSize, FMath::FRandRange(float(Min.Y), float(Max.Y + 1)) * VoxelSize, ZW);
			FX->Smoke(P, 6, 260.f, FLinearColor(0.32f, 0.3f, 0.27f), 7.f, 220.f);
		}
	}
	UE_LOG(LogTemp, Display, TEXT("EyeLoad: il piano %d ha ceduto (%d di %d blocchi rimasti): crollano %d blocchi in %d lastre"), ZC, Now[Cut], Now[Cut] + Was[Cut], Total, Keys.Num());
}

// -EyeLoadTest: trova un palazzo vicino, gli toglie i muri del piano terra e guarda se crolla
int32 AEyeVoxelWorld::DebugBlowGroundFloor(const FVector& Near)
{
	const FIntVector C0 = ToVoxel(Near);
	TSet<FIntVector> Tried;
	for (int32 R = 4; R < 700; R += 3)
	{
		for (int32 a = 0; a < 32; ++a)
		{
			const float Ang = a * PI / 16.f;
			const int32 X = C0.X + FMath::RoundToInt(FMath::Cos(Ang) * R), Y = C0.Y + FMath::RoundToInt(FMath::Sin(Ang) * R);
			const int32 Top = TopAt(X, Y);
			if (Top >= WorldHeight - 30) { continue; }
			const FIntVector S(X, Y, Top + 12);
			if (Tried.Contains(S)) { continue; }
			if (!IsLoadBlock(GetVoxel(S)) || !IsLoadBlock(GetVoxel(FIntVector(X, Y, Top + 1)))) { continue; }
			// il palazzo
			TArray<FIntVector> Stack; TSet<FIntVector> Seen;
			Stack.Add(S); Seen.Add(S);
			static const FIntVector Order[6] = { FIntVector(0, 0, 1), FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, -1) };
			while (Stack.Num() && Seen.Num() < 60000)
			{
				const FIntVector V = Stack.Pop(EAllowShrinking::No);
				for (const FIntVector& O : Order)
				{
					const FIntVector N = V + O;
					if (Seen.Contains(N)) { continue; }
					const uint8 T = GetVoxel(N);
					if (T == 0 || T == 255 || !IsLoadBlock(T) || N.Z <= TopAt(N.X, N.Y)) { continue; }
					Seen.Add(N); Stack.Add(N);
				}
			}
			Tried.Append(Seen);
			int32 MaxZ = 0; for (const FIntVector& V : Seen) { MaxZ = FMath::Max(MaxZ, V.Z); }
			if (Seen.Num() < 3000 || Seen.Num() >= 60000 || MaxZ - Top < 25) { continue; }
			int32 MinZ = INT32_MAX;
			for (const FIntVector& V : Seen) { MinZ = FMath::Min(MinZ, V.Z); }
			int32 Gone = 0;
			for (const FIntVector& V : Seen) { if (V.Z <= MinZ + 2 && FMath::FRand() < 0.8f) { SetVoxel(V, 0); ++Gone; } }
			UE_LOG(LogTemp, Display, TEXT("EyeLoadTest: palazzo di %d blocchi a %s, tolti %d blocchi del piano terra"), Seen.Num(), *(FVector(S) * VoxelSize).ToString(), Gone);
			return Seen.Num();
		}
	}
	return 0;
}

// (Claude di Simo) IN RETE: i blocchi arrivati come FallMark (un pezzo che si e' staccato su un altro computer) qui cadono
// davvero: si raggruppano i pezzi attaccati fra loro e ognuno cade come un pezzo vero (forma, colori, polvere). Le macerie a
// terra no: quelle le manda il computer dove e' successo, cosi' i due mondi restano uguali.
void AEyeVoxelWorld::FlushRemoteFalls()
{
	if (RemoteFall.Num() == 0) { return; }
	TSet<FIntVector> Left(RemoteFall);
	RemoteFall.Reset();
	TGuardValue<bool> Ghost(bGhostSpawn, true);
	static const FIntVector Order[6] = { FIntVector(0, 0, 1), FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, -1) };
	int32 Pieces = 0;
	while (Left.Num() > 0)
	{
		const FIntVector S = *Left.CreateConstIterator();
		Left.Remove(S);
		TArray<FIntVector> Piece, Stack;
		Stack.Add(S);
		while (Stack.Num())
		{
			const FIntVector V = Stack.Pop(EAllowShrinking::No);
			Piece.Add(V);
			for (const FIntVector& O : Order) { if (Left.Remove(V + O) > 0) { Stack.Add(V + O); } }
		}
		SpawnFalling(Piece);
		++Pieces;
	}
	UE_LOG(LogTemp, Log, TEXT("EyeNetFall: dalla rete %d pezzi che cadono"), Pieces);
}
