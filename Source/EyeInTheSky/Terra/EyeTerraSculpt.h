// EYE IN THE SKY - (Claude di Manu) LO SCULTORE: le forme a blocchi dei monumenti, delle case e delle citta' della trama
// (EyeTerraGenScenes.cpp, EyeTerraGenHomes.cpp, EyeTerraGenStory.cpp). Solo per il generatore.
#pragma once

#include "Terra/EyeTerraStamp.h"

namespace EyeTerra
{
	struct FPalette { uint8 Main, Alt, Trim, Dark, Glow, Floor, Floor2; };

	inline FPalette PaletteOf(int32 Style, int32 Pl)
	{
		if (Style == 0)
		{
			FPalette P{ ConcreteDark, Concrete, Steel, GlassDark, NeonRed, Concrete, ConcreteDark };
			if (Pl == 1 || Pl == 10) { P.Main = RustMetal; P.Alt = ScrapWall; P.Floor2 = RustMetal; }
			if (Pl == 6) { P.Main = DarkRock; P.Alt = Scorched; P.Glow = Ember; P.Floor = DarkRock; P.Floor2 = Scorched; }
			if (Pl == 12) { P.Main = Hull; P.Alt = Steel; P.Glow = NeonCyan; }
			return P;
		}
		if (Style == 1)
		{
			FPalette P{ Marble, MarbleOld, Gold, MarbleGold, HaloGold, TileWhite, MarbleGold };
			if (Pl == 4 || Pl == 14) { P.Alt = Ice; P.Floor2 = Ice; }
			if (Pl == 11) { P.Alt = Sand; P.Floor = Sand; }
			if (Pl == 9) { P.Alt = Coral; }
			return P;
		}
		FPalette P{ BoneWall, BoneRib, Chitin, FleshDark, EggGlow, DarkRock, Dirt };
		if (Pl == 2) { P.Floor = Moss; P.Glow = FungusGlow; }
		if (Pl == 5) { P.Floor = Moss; P.Floor2 = Dirt; }
		if (Pl == 7) { P.Alt = Bark; P.Floor = Moss; }
		if (Pl == 13) { P.Main = Bone; P.Floor = Ash; P.Floor2 = Scorched; }
		return P;
	}

	FORCEINLINE float SmoothV(float E0, float E1, float V) { return SmoothStep(E0, E1, V); }

	/** Lo scultore: forme in coordinate del monumento, scritte nella colonna. */
	struct FSculptor
	{
		FStamp& St;
		FVector3f O;       // il centro del lotto, a terra (voxel)
		int32 Turn;        // quarti di giro
		uint32 Seed;
		int32 Round = 0;   // dentro una forma tonda: il materiale diventa quello scolpito (Carved)
		struct FRound { int32& R; FRound(int32& X) : R(X) { ++R; } ~FRound() { --R; } };
		TArray<FVector4f, TInlineAllocator<4>> Holes;   // le cannonate (nelle citta' in guerra)

		FVector3f ToWorld(const FVector3f& L) const
		{
			switch (Turn & 3) { case 0: return O + L; case 1: return O + FVector3f(-L.Y, L.X, L.Z); case 2: return O + FVector3f(-L.X, -L.Y, L.Z); default: return O + FVector3f(L.Y, -L.X, L.Z); }
		}
		FVector3f ToLocal(const FVector3f& W) const
		{
			const FVector3f D = W - O;
			switch (Turn & 3) { case 0: return D; case 1: return FVector3f(D.Y, -D.X, D.Z); case 2: return FVector3f(-D.X, -D.Y, D.Z); default: return FVector3f(-D.Y, D.X, D.Z); }
		}
		/** Tutti i blocchi della scatola Lo..Hi che stanno in questa colonna. Fn(punto) = il blocco, 0 = lascia stare, Dig = scava. */
		static constexpr uint8 Dig = 255;
		template <typename F> void Vol(const FVector3f& Lo, const FVector3f& Hi, F&& Fn)
		{
			const FVector3f A = ToWorld(Lo), B = ToWorld(Hi);
			const int32 X0 = FMath::Max(St.X0, FMath::FloorToInt(FMath::Min(A.X, B.X))), X1 = FMath::Min(St.X0 + ChunkSize - 1, FMath::CeilToInt(FMath::Max(A.X, B.X)));
			const int32 Y0 = FMath::Max(St.Y0, FMath::FloorToInt(FMath::Min(A.Y, B.Y))), Y1 = FMath::Min(St.Y0 + ChunkSize - 1, FMath::CeilToInt(FMath::Max(A.Y, B.Y)));
			if (X0 > X1 || Y0 > Y1) { return; }
			const int32 Z0 = FMath::Max(2, FMath::FloorToInt(A.Z)), Z1 = FMath::Min(WorldHeight - 2, FMath::CeilToInt(B.Z));
			for (int32 z = Z0; z <= Z1; ++z) for (int32 y = Y0; y <= Y1; ++y) for (int32 x = X0; x <= X1; ++x)
			{
				const FVector3f L = ToLocal(FVector3f(x + 0.5f, y + 0.5f, z + 0.5f));
				const uint8 T = Fn(L);
				if (T == 0) { continue; }
				if (T != Dig && L.Z > 1.f)
				{
					bool bHole = false;
					for (const FVector4f& H : Holes) { bHole |= FVector3f::DistSquared(L, FVector3f(H.X, H.Y, H.Z)) < H.W * H.W * (0.75f + 0.5f * Hash01(Hash(x, y * 7 + z * 131, Seed))); }
					if (bHole) { continue; }
				}
				St.Put(x, y, z, T == Dig ? (uint8)Air : (Round ? Carved(T) : T), true);
			}
		}
		/** Capsula che si assottiglia. */
		template <typename F> void CapFn(const FVector3f& A, const FVector3f& B, float Ra, float Rb, F&& Fn)
		{
			FRound Rd(Round);
			Ra = FMath::Max(Ra, 0.72f); Rb = FMath::Max(Rb, 0.72f);   // piu' sottile di cosi' un filo in diagonale esce tratteggiato (e i pezzi restano appesi)
			const float M = FMath::Max(Ra, Rb);
			const FVector3f D = B - A; const float LL = FMath::Max(D.SizeSquared(), 0.001f);
			Vol(FVector3f::Min(A, B) - FVector3f(M), FVector3f::Max(A, B) + FVector3f(M), [&](const FVector3f& P) -> uint8
			{
				const float T = FMath::Clamp(((P - A) | D) / LL, 0.f, 1.f), R = FMath::Lerp(Ra, Rb, T);
				return FVector3f::DistSquared(P, A + D * T) <= R * R ? Fn(P, T) : (uint8)0;
			});
		}
		void Cap(const FVector3f& A, const FVector3f& B, float Ra, float Rb, uint8 T) { CapFn(A, B, Ra, Rb, [T](const FVector3f&, float) { return T; }); }
		template <typename F> void EllFn(const FVector3f& C, const FVector3f& R, F&& Fn)
		{
			FRound Rd(Round);
			Vol(C - R, C + R, [&](const FVector3f& P) -> uint8 { const FVector3f Q = (P - C) / R; const float K = Q.Size(); return K <= 1.f ? Fn(P, K) : (uint8)0; });
		}
		void Ell(const FVector3f& C, const FVector3f& R, uint8 T) { EllFn(C, R, [T](const FVector3f&, float) { return T; }); }
		template <typename F> void BoxFn(const FVector3f& Lo, const FVector3f& Hi, F&& Fn)
		{
			Vol(Lo, Hi, [&](const FVector3f& P) -> uint8 { return P.X >= Lo.X && P.X <= Hi.X && P.Y >= Lo.Y && P.Y <= Hi.Y && P.Z >= Lo.Z && P.Z <= Hi.Z ? Fn(P) : (uint8)0; });
		}
		void Box(const FVector3f& Lo, const FVector3f& Hi, uint8 T) { BoxFn(Lo, Hi, [T](const FVector3f&) { return T; }); }
		/** Un solido di rotazione: Fn(punto, distanza dall'asse, angolo). */
		template <typename F> void Turned(float Cx, float Cy, float R, float Z0, float Z1, F&& Fn)
		{
			FRound Rd(Round);
			Vol(FVector3f(Cx - R, Cy - R, Z0), FVector3f(Cx + R, Cy + R, Z1), [&](const FVector3f& P) -> uint8
			{
				if (P.Z < Z0 || P.Z > Z1) { return 0; }
				const float Dx = P.X - Cx, Dy = P.Y - Cy, D = FMath::Sqrt(Dx * Dx + Dy * Dy);
				return D <= R ? Fn(P, D, FMath::Atan2(Dy, Dx)) : (uint8)0;
			});
		}
		/** Un anello di raggio R e spessore Th nel piano U,V. Fn(giro 0..1, punto). */
		template <typename F> void RingFn(const FVector3f& C, float R, float Th, const FVector3f& U, const FVector3f& V, F&& Fn)
		{
			FRound Rd(Round);
			const FVector3f N = U ^ V;
			const FVector3f E((FMath::Abs(U.X) + FMath::Abs(V.X)) * R + Th, (FMath::Abs(U.Y) + FMath::Abs(V.Y)) * R + Th, (FMath::Abs(U.Z) + FMath::Abs(V.Z)) * R + Th);
			Vol(C - E, C + E, [&](const FVector3f& P) -> uint8
			{
				const FVector3f D = P - C;
				const float A = D | U, B = D | V, H = D | N, Q = FMath::Sqrt(A * A + B * B) - R;
				if (Q * Q + H * H > Th * Th) { return 0; }
				return Fn(FMath::Atan2(B, A) / (2.f * PI) + 0.5f, P);
			});
		}
		void Ring(const FVector3f& C, float R, float Th, const FVector3f& U, const FVector3f& V, uint8 T) { RingFn(C, R, Th, U, V, [T](float, const FVector3f&) { return T; }); }
		/** Un bulbo oculare che guarda verso Dir. */
		void Eyeball(const FVector3f& C, float R, const FVector3f& Dir, uint8 Glow)
		{
			EllFn(C, FVector3f(R), [&](const FVector3f& P, float K) -> uint8
			{
				const float A = ((P - C).GetSafeNormal() | Dir);
				if (K > 0.6f && A > 0.965f) { return Pupil; }
				if (K > 0.6f && A > 0.80f) { return A > 0.93f || A < 0.835f ? Glow : (uint8)Iris; }
				const float V = FMath::Sin(P.Y * 1.3f + FMath::Sin(P.Z * 0.7f) * 2.f) * FMath::Sin(P.Z * 0.9f);
				return A < 0.35f && V > 0.62f ? Vein : EyeWhite;
			});
		}
		/** Una curva: capsule una dopo l'altra lungo i punti di Bezier. */
		template <typename F> void Curve(const FVector3f& A, const FVector3f& B, const FVector3f& C, float Ra, float Rb, int32 N, F&& Mat)
		{
			FVector3f Prev = A;
			for (int32 i = 1; i <= N; ++i)
			{
				const float T = i / (float)N, U = 1.f - T;
				const FVector3f P = A * (U * U) + B * (2.f * U * T) + C * (T * T);
				Cap(Prev, P, FMath::Lerp(Ra, Rb, (i - 1.f) / N), FMath::Lerp(Ra, Rb, T), Mat(i, T));
				Prev = P;
			}
		}
	};

	using V3 = FVector3f;

	/** La piazza: fondamenta (il terreno puo' scendere) e pavimento a disegni. */
	inline void Plaza(FSculptor& S, const FPalette& P, float Q, int32 Style)
	{
		S.Vol(V3(-Q, -Q, -12.f), V3(Q, Q, 0.f), [&](const V3& L) -> uint8
		{
			if (FMath::Abs(L.X) > Q || FMath::Abs(L.Y) > Q || L.Z > 0.f) { return 0; }
			if (L.Z < -1.f) { return P.Alt; }
			const float D = FMath::Sqrt(L.X * L.X + L.Y * L.Y), Ed = FMath::Max(FMath::Abs(L.X), FMath::Abs(L.Y));
			if (Ed > Q - 1.1f) { return Style == 2 ? P.Alt : P.Trim; }
			if (Style == 0) { return FMath::Abs(FMath::Fmod(Ed, 6.f) - 3.f) < 0.55f ? P.Trim : (((int32)FMath::Floor(L.X / 3.f) + (int32)FMath::Floor(L.Y / 3.f)) & 1 ? P.Floor : P.Floor2); }
			if (Style == 1)
			{
				const float A = FMath::Atan2(L.Y, L.X);
				if (FMath::Abs(FMath::Fmod(D, 7.f) - 3.5f) < 0.6f) { return Gold; }
				return FMath::Cos(A * 12.f) > 0.f ? P.Floor : P.Floor2;
			}
			const float N = FMath::Sin(L.X * 0.55f + FMath::Sin(L.Y * 0.4f) * 1.8f) + FMath::Sin(L.Y * 0.5f + FMath::Sin(L.X * 0.35f) * 1.6f);
			if (FMath::Abs(N) < 0.07f) { return P.Glow; }   // vene accese fra le placche
			return N > 1.3f ? P.Main : (N > 0.f ? P.Floor : P.Floor2);
		});
		// l'aria sopra: niente dune o macerie in mezzo al monumento
		S.Vol(V3(-Q, -Q, 0.f), V3(Q, Q, 26.f), [&](const V3& L) -> uint8 { return FMath::Abs(L.X) <= Q && FMath::Abs(L.Y) <= Q && L.Z > 0.f ? FSculptor::Dig : (uint8)0; });
	}

	/** Le case delle razze (Scene 5..8), le citta' della trama (Scene 11..54): in Q voxel dal centro del lotto. */
	void StampHome(FSculptor& S, const FPalette& P, float Q, uint8 Style, int32 K, bool bAlive);

	// (Claude delle costruzioni) LE CITTA' DELLE FAZIONI (EyeTerraGenTown.cpp): sopra i blocchi vanno i modelli scolpiti (Terra/EyeTownDress.h), da soli.
	/** La casa K (0..3) dello stile al centro del lotto: ci sta in 50 x 50 blocchi. La porta guarda +X (la 1 degli Fnord l'incrocio). */
	void StampTownHouse(FSculptor& S, const FPalette& P, float Q, uint8 Style, int32 K, bool bAlive);
	/** Il palazzo: raggio 53 blocchi (davanti 56, lo scalone), la porta verso +X. Il terreno sotto deve essere piano. */
	void StampPalace(FSculptor& S, const FPalette& P, float Q, uint8 Style, bool bAlive);
	/** Quanto e' alto (blocchi): la casa K, o il palazzo (K = -1). */
	int32 TownHeight(uint8 Style, int32 K);
	/** Solo i blocchi, senza dirlo alla veste (serve alla veste). */
	void TownBlocks(FSculptor& S, const FPalette& P, uint8 Style, int32 K, bool bAlive);
	/** (Claude di Manu) Le rovine antiche (EyeTerraGenRuins.cpp): su un lotto (K 0..3) e quelle immense (10..15). */
	void StampOld(FSculptor& S, float Q, int32 K);
	void StampMega(FSculptor& S, int32 Kind);
	void StampStory(FSculptor& S, float Q, int32 Theme, int32 K);
}

// (Claude delle costruzioni) I PALAZZI DELLE CAPITALI (Terra/EyeTownPalace.cpp)
namespace EyeTown
{
	/** Dove sta il palazzo della capitale: il centro (voxel, l'incrocio di quattro lotti) e dove guarda la porta (0 +X, 1 +Y, 2 -X, 3 -Y). Falso: non ce l'ha. */
	bool PalaceSpot(const EyeTerra::FCity& C, FIntPoint& OutAt, int32& OutTurn);
	/** Il lotto e' sotto il palazzo? Uno dei quattro porta il palazzo (Scene 9), gli altri restano vuoti. */
	bool PalaceLot(const EyeTerra::FCity& C, int32 LotX, int32 LotY, EyeTerra::FBuilding& B);
	void StampPalaces(const EyeTerra::FGenerator& Gen, EyeTerra::FStamp& St);
}
