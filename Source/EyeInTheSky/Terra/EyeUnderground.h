// EYE IN THE SKY - (Claude di Manu) IL SOTTOSUOLO: come sono fatte la metropolitana e le fogne, una maniera per ogni fazione.
//  0 SEGUACI: cemento, centine d'acciaio, tubi e neon rossi; le fogne sono di mattoni, col rigagnolo tossico
//  1 FEDELI: navate di marmo con gli archi d'oro; le fogne sono un acquedotto, coi bordi dorati e l'acqua chiara
//  2 FNORD: gallerie di chitina e costole, ragnatele e uova accese; le fogne sono un budello di carne
// Sono funzioni pure: dato il punto della sezione rispondono col blocco. 0 = lascia com'e', Dig = scava.
#pragma once
#include "Terra/EyeTerraGen.h"

namespace EyeUnder
{
	using namespace EyeTerra;
	constexpr uint8 Dig = 255;

	// --- la metropolitana sotto i viali: larga 11 m, alta 7, due binari e due banchine ---
	constexpr int32 MetroDeep = 29;       // il pavimento della banchina, sotto la strada
	constexpr int32 MetroHalf = 12;       // il muro
	constexpr int32 MetroStation = 192;   // ogni quanto una scala
	// --- le fogne sotto le strade: larghe 4,5 m, alte 4 ---
	constexpr int32 SewerDeep = 13;
	constexpr int32 SewerHalf = 5;
	constexpr int32 SewerStairs = 128;

	struct FPalette { uint8 Wall, Wall2, Rib, Floor, Edge, Glow, Light, Step, Column, Cap; };
	inline const FPalette& Metro(int32 Style)
	{
		static const FPalette P[3] = {
			{ TileWhite, ConcreteDark, Steel, Concrete, Hazard, NeonRed, Lamp, Concrete, Steel, ConcreteDark },
			{ Marble, MarbleOld, MarbleGold, TileWhite, Gold, HaloGold, Lamp, Marble, Marble, Gold },
			{ Chitin, FleshDark, BoneRib, BoneWall, Chitin, NeonGreen, Lamp, BoneWall, BoneRib, Bone } };
		return P[FMath::Clamp(Style, 0, 2)];
	}
	inline const FPalette& Sewer(int32 Style)
	{
		static const FPalette P[3] = {
			{ Brick, Moss, ConcreteDark, Concrete, ConcreteDark, NeonRed, Lamp, Concrete, Pipe, ToxicGoo },
			{ MarbleOld, Marble, MarbleGold, TileWhite, Gold, HaloGold, Lamp, Marble, Marble, FusedGlass },
			{ FleshDark, Flesh, BoneRib, BoneWall, Bone, NeonGreen, EggGlow, BoneWall, Vein, ToxicGoo } };
		return P[FMath::Clamp(Style, 0, 2)];
	}
	/** Il muro con le sue macchie (muschio, vene, lastre piu' scure). */
	inline uint8 Skin(const FPalette& P, int32 Style, int32 Al, int32 D, int32 Z, uint32 Salt)
	{
		const float Big = Hash01(Hash3(FloorDiv(Al, 4), D < 0 ? -1 : 1, FloorDiv(Z, 3), Salt)), Small = Hash01(Hash3(Al, D, Z, Salt ^ 0x77u));
		return Small < (Big < 0.25f ? 0.6f : (Style == 2 ? 0.14f : 0.05f)) ? P.Wall2 : P.Wall;
	}
	/** Il muro della metro: uno zoccolo scuro, le lastre pulite sopra, una costa ogni sei metri; per i Fnord la carne viva di Skin. */
	inline uint8 Tiled(const FPalette& P, int32 Style, int32 Al, int32 D, int32 Z, uint32 Salt)
	{
		if (Style == 2) { return Skin(P, Style, Al, D, Z, Salt); }
		if (Z <= 1 || Mod(Al, 12) == 0) { return P.Wall2; }
		return Hash01(Hash3(Al, D, Z, Salt ^ 0x77u)) < 0.012f ? P.Wall2 : P.Wall;
	}
	/** L'OCCHIO sulla parete: V lungo il muro, Z in alto (0,0 il centro). */
	inline uint8 Eye(float V, float Z, int32 Style)
	{
		const float R = FMath::Sqrt(V * V + Z * Z);
		return R < 1.1f ? Pupil : (R < 2.2f ? (Style == 1 ? IrisGold : (Style == 2 ? NeonGreen : NeonRed)) : (R < 3.3f ? EyeWhite : 0));
	}
	/** Al lungo il viale, D dalla mezzeria (con segno), Z dal piano della banchina. bCross: qui passa anche l'altro viale. */
	inline uint8 MetroAt(int32 Style, int32 Al, int32 D, int32 Z, bool bCross, uint32 Seed)
	{
		const int32 A = FMath::Abs(D);
		if (A > MetroHalf || Z < -3) { return 0; }
		const FPalette& P = Metro(Style);
		const int32 Top = 14 - FMath::RoundToInt(6.f * A * A / 144.f);
		// la scala che sale in strada
		const int32 Sa = Mod(Al - 30, MetroStation);   // 30: mai dentro un incrocio (28) ne' sopra una fogna (64)
		if (Sa < 28 && D >= 7 && Z > 0 && !bCross)
		{
			if (D >= 8 && D <= 11) { return Z <= 1 + Sa ? (Z == 1 + Sa && (D == 8 || D == 11) ? P.Edge : P.Step) : (Z <= MetroDeep + 4 ? Dig : 0); }
			if (Z == MetroDeep && Sa < 24) { return P.Rib; }                                      // il parapetto
			if (Z < MetroDeep && (D == 12 || Z >= Top)) { return Z == Sa + 6 ? P.Glow : P.Wall; }  // la riga di luce che accompagna la salita
			// l'insegna in strada: due pali e un architrave acceso
			if (Sa == 24 && Z <= MetroDeep + 6) { return P.Rib; }
			if (D == 12 && Z >= MetroDeep) { return 0; }
		}
		if (Z > Top + 3) { return 0; }   // volta spessa: dove la galleria sale di un gradino non si vede la roccia
		const int32 Rb = Mod(Al, 12);
		if (A == MetroHalf || Z >= Top)
		{
			if (Z == Top && A == 4 && Rb >= 4 && Rb <= 8) { return P.Light; }
			if (A == MetroHalf && Z > 0)
			{
				if (const uint8 E = Eye(Mod(Al, 48) - 30.f, Z - 4.f, Style)) { return E; }
				if (Style == 0 && Z >= 2 && Z <= 5 && Mod(Al, 48) >= 8 && Mod(Al, 48) <= 14) { return Mod(Al, 96) < 48 ? ScreenBlue : ScreenPink; }
				if (Z == 7) { return P.Glow; }
			}
			return Tiled(P, Style, Al, D, Z, Seed);
		}
		if (A <= 6)
		{
			// i binari
			if (Z == -3) { return P.Wall2; }
			if (Z == -2) { return Mod(Al, 3) == 0 ? (Style == 2 ? Bone : (Style == 1 ? MarbleOld : Plank)) : Rubble; }
			if (Z == -1) { return (A == 2 || A == 5) ? Rail : Dig; }
			if (Rb == 0 && Z == Top - 1 && !bCross) { return P.Rib; }
			return Dig;
		}
		if (Z <= 0) { return Z < 0 ? P.Wall2 : (A == 7 ? P.Edge : (Style == 1 && ((Al ^ A) & 1) ? Tile : P.Floor)); }
		if (bCross) { return Dig; }
		if (Rb == 0 && (A == 7 || A == 11 || Z == Top - 1)) { return (A == 7 && (Z == 1 || Z == Top - 2)) ? P.Cap : (A == 7 ? P.Column : P.Rib); }
		if (Style == 0 && A == 10 && Z == Top - 1) { return Pipe; }
		if (A == 11 && Z == 1 && Mod(Al, 24) >= 16 && Mod(Al, 24) <= 19 && Style != 2) { return Style == 1 ? MarbleOld : Plank; }   // le panchine
		if (Style == 2)
		{
			const float Q = Hash01(Hash3(Al, D, Z, Seed ^ 0x3C1u));
			if (A >= 10 && Z <= 2 && Hash01(Hash(FloorDiv(Al, 6), D < 0 ? 1 : 2, Seed)) < 0.22f && Q < 0.55f) { return Q < 0.2f ? EggGlow : WebDense; }
			if (Z >= Top - 3 && Rb <= 2 && Q < 0.4f) { return Web; }
		}
		return Dig;
	}
	/** La fogna: Z dal fondo del canale. Every: ogni quanto un tombino (0 = nessuno). */
	inline uint8 SewerAt(int32 Style, int32 Al, int32 D, int32 Z, bool bCross, int32 Every, uint32 Seed)
	{
		const int32 A = FMath::Abs(D);
		if (A > SewerHalf || Z < -1) { return 0; }
		const FPalette& P = Sewer(Style);
		const int32 Sa = Every > 0 ? Mod(Al - 30, Every) : 99;
		if (Sa < 11 && !bCross && (D == 2 || D == 3) && Z > 1) { return Z <= 2 + Sa ? P.Step : (Z <= SewerDeep + 3 ? Dig : 0); }
		const int32 Top = 9 - FMath::RoundToInt(3.f * A * A / 25.f);
		if (Z > Top + 1) { return 0; }
		const int32 Rb = Mod(Al, Style == 2 ? 6 : 8);
		if (A == SewerHalf || Z >= Top || Z < 0)
		{
			if (A == SewerHalf && Z == 4 && Mod(Al, 24) == 12) { return P.Light; }
			if (A == SewerHalf && Z == 4 && Sa < 11) { return P.Glow; }   // la luce che dice dove si sale
			if (A == SewerHalf && Style == 2 && Z > 1 && Hash01(Hash3(FloorDiv(Al + Z, 3), D, Z, Seed)) < 0.12f) { return Vein; }
			return Skin(P, Style, Al, D, Z, Seed);
		}
		if (A <= 1) { if (Z == 0) { return P.Cap; } }
		else if (Z <= 1) { return Z == 1 ? (A == 2 ? P.Edge : P.Floor) : P.Wall; }
		if (bCross) { return Dig; }
		if (Rb == 0 && (A == 4 || Z == Top - 1)) { return P.Rib; }
		if (Style == 0 && D == -4 && (Z == 5 || Z == 3)) { return Pipe; }
		if (Style == 2)
		{
			const float Q = Hash01(Hash3(Al, D, Z, Seed ^ 0x3C1u));
			if (Z >= Top - 2 && Rb <= 2 && Q < 0.3f) { return Web; }
			if (A == 4 && Z == 2 && Q < 0.12f) { return EggGlow; }
		}
		return Dig;
	}
}
