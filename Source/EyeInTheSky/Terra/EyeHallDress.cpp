// EYE IN THE SKY - (Claude delle costruzioni) La veste delle caserme: vedi Terra/EyeHallDress.h.
#include "Terra/EyeHallDress.h"
#include "Components/StaticMeshComponent.h"
#include "Core/EyeAssets.h"
#include "Core/EyeCarve.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Terra/EyeHallKit.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVoxelWorld.h"
#if WITH_EDITOR
#include "StaticMeshAttributes.h"
#endif

namespace EyeHalls
{
	using namespace EyeTerra;

	namespace
	{
		constexpr float B = 50.f;
		struct FTailor
		{
			TArray<FDress>& Out;
			void Put(const TCHAR* Mesh, const FVector& At, float Yaw = 0.f, const FVector& Scale = FVector::OneVector) { Out.Add({ Mesh, FTransform(FRotator(0.f, Yaw, 0.f), At, Scale) }); }
		};

		// Tools/veste_tempio_blender.py: disegnato per la caserma di quartiere (sala 13, alta 9, a quota 16)
		void Temple(const EyeBase::FPlan& P, int32 Size, FTailor T)
		{
			const FTempleDim D(Size);
			const float F = D.Fl * B, C = (D.H - D.Cap) * B, Kr = D.R / 13.f, Kz = (D.High + 1) / 10.f, Rd = D.R - 0.4f;
			for (const float Sx : { -1.f, 1.f }) for (const float Sy : { -1.f, 1.f }) { T.Put(TEXT("VT_Colonna"), FVector(Sx * C, Sy * C, 0.f), Sx * Sy > 0.f ? 0.f : 90.f, FVector(D.Cap / 4.f, D.Cap / 4.f, D.Fl / 16.f)); }
			for (int32 k = 0; k < 12; ++k)
			{
				const float Y = 15.f + 30.f * k;
				const bool bDoor = k == 1 || k == 10;   // (come FTemple::Door)
				T.Put(bDoor ? TEXT("VT_BaiaPorta") : TEXT("VT_Baia"), FVector(0.f, 0.f, F), Y, FVector(Kr * (bDoor && D.R < 10 ? 0.97f : 1.f), Kr * (bDoor && D.R < 10 ? 0.97f : 1.f), Kz));
				T.Put(bDoor ? TEXT("VT_DentroPorta") : TEXT("VT_Dentro"), FVector(0.f, 0.f, F), Y, FVector((D.R - 1.5f) / 11.5f, (D.R - 1.5f) / 11.5f, D.High / 9.f));
				T.Put(TEXT("VT_Cupola"), FVector(0.f, 0.f, F + (D.High + 1) * B), Y, FVector(Rd / 12.6f));
				T.Put(TEXT("VT_CupolaDentro"), FVector(0.f, 0.f, F + (D.High + 1) * B), Y, FVector((Rd - 2.6f) / 10.5f));
				T.Put(TEXT("VT_Fascia"), FVector(0.f, 0.f, F), Y, FVector((D.R + 2.3f) / 15.3f, (D.R + 2.3f) / 15.3f, 1.f));
			}
			T.Put(TEXT("VT_Lanterna"), FVector(0.f, 0.f, F + (D.High + 1 + FMath::FloorToInt(Rd * 0.56f)) * B + 22.f));
			for (int32 i = 0; i < D.Fl; i += 2) { T.Put(TEXT("VT_Gradini"), FVector((D.H - i) * B, 0.f, i * B), 0.f, FVector(1.f, D.Sw / 6.f, 1.f)); }
			for (const float S : { -1.f, 1.f }) { T.Put(TEXT("VT_Spalla"), FVector(D.H * B, S * (D.Sw + 0.5f) * B, 0.f), 0.f, FVector(D.Fl / 16.f, 1.f, D.Fl / 16.f)); }
			// il parapetto: solo dove sotto ci sono i suoi blocchi (verso i capitelli e' aperto)
			const float Rp = D.R + 1.8f;
			for (int32 k = 0; k < 72; ++k)
			{
				auto Has = [&](float Deg) { const float A = FMath::DegreesToRadians(Deg); return P.Get(FMath::FloorToInt(Rp * FMath::Cos(A)), FMath::FloorToInt(Rp * FMath::Sin(A)), D.Fl) != 0; };
				const float A = 5.f * k + 2.5f;
				if (Has(A - 1.8f) && Has(A) && Has(A + 1.8f)) { T.Put(TEXT("VT_Balaustra"), FVector(0.f, 0.f, F), A, FVector(Rp / 14.8f, Rp / 14.8f, 1.f)); }
			}
			const FVector Kc(D.Rc / 7.f, D.Rc / 7.f, (D.Fl - 2) / 14.f), Cc(D.Xc * B, 0.f, 0.f);
			T.Put(TEXT("VT_CellaPorta"), Cc, 0.f, Kc);
			for (int32 k = 0; k < 6; ++k) { T.Put(TEXT("VT_Cella"), Cc, 67.5f + 45.f * k, Kc); }
			// dentro la cella: le pareti scolpite e la volta a raggi (il soffitto di blocchi e' a 350 cm in tutte le misure)
			const FVector Kd((D.Rc - 2.f) / 5.f, (D.Rc - 2.f) / 5.f, 1.f);
			T.Put(TEXT("VT_DentroCellaPorta"), Cc, 0.f, FVector(Kd.X, 1.f + (Kd.Y - 1.f) * 0.5f, 1.f));
			for (int32 k = 0; k < 6; ++k) { T.Put(TEXT("VT_DentroCella"), Cc, 67.5f + 45.f * k, Kd); }
			T.Put(TEXT("VT_DentroCellaVolta"), Cc, 0.f, Kd);
		}

		/** Copre di sotto un solaio (la fila di blocchi Z) con piastrelle da 6 x 4 blocchi, tirate quel tanto che basta per finire giuste contro i muri. */
		void Cover(const EyeBase::FPlan& P, FTailor T, const TCHAR* Mesh, int32 Z, int32 X0, int32 X1, int32 Y0, int32 Y1)
		{
			const int32 W = X1 - X0;
			TArray<bool> Free;
			Free.Init(false, W * (Y1 - Y0));
			auto At = [&](int32 X, int32 Y) -> bool& { return Free[(Y - Y0) * W + X - X0]; };
			for (int32 y = Y0; y < Y1; ++y) for (int32 x = X0; x < X1; ++x) { const uint8 V = P.In(x, y, Z) ? P.Get(x, y, Z) : (uint8)0; At(x, y) = V != 0 && (V & 0x7F) != HiddenHull && P.Get(x, y, Z - 1) == 0 && P.Get(x, y, Z - 2) == 0; }
			for (int32 y = Y0; y < Y1; ++y) for (int32 x = X0; x < X1; ++x)
			{
				if (!At(x, y)) { continue; }
				int32 Ex = x, Ey = y + 1;
				while (Ex < X1 && At(Ex, y)) { ++Ex; }
				for (bool bRow = true; bRow && Ey < Y1 && Ey - y < 4; ) { for (int32 i = x; i < Ex; ++i) { bRow &= At(i, Ey); } if (bRow) { ++Ey; } }
				for (int32 k = y; k < Ey; ++k) for (int32 i = x; i < Ex; ++i) { At(i, k) = false; }
				if ((Ex - x) * (Ey - y) < 3) { continue; }
				const int32 N = FMath::Max(1, FMath::RoundToInt((Ex - x) / 6.f));
				const float L = (Ex - x) / (float)N;
				for (int32 i = 0; i < N; ++i) { T.Put(Mesh, FVector(x + L * (i + 0.5f), (y + Ey) * 0.5f, Z) * B, 0.f, FVector(L / 6.f, (Ey - y) / 4.f, 1.f)); }
			}
		}

		// Tools/veste_fonderia_blender.py: disegnata per la caserma di quartiere (meta' lato 19, navata 10, torre 10, due piani)
		void Forge(const EyeBase::FPlan& P, int32 Size, FTailor T)
		{
			const FForgeDim D(Size);
			const int32 H = D.H, N = D.Nave;
			auto Put = [&T](const TCHAR* Mesh, float X, float Y, float Z, float Yaw = 0.f, const FVector& Scale = FVector::OneVector) { T.Put(Mesh, FVector(X, Y, Z) * B, Yaw, Scale); };
			const float Ym = (N + H) * 0.5f, Ky = (H - N) / 9.f;
			for (const int32 S : { -1, 1 })
			{
				for (int32 f = 0; f < D.Floors; ++f)
				{
					for (float X = H - 0.5f; X > D.Xa + 2.f; X -= 6.f)
					{
						const float W = X - 6.f >= D.Xa - 0.6f ? 6.f : X - D.Xa;   // l'ultima campata, se non ci sta intera
						Put(TEXT("VF_Pannello"), X - W * 0.5f, S * H, f * 8, 90.f * S, FVector(1.f, W / 6.f, 1.f));
					}
					Put(f ? TEXT("VF_LargoFin") : TEXT("VF_LargoCieco"), H, S * Ym, f * 8, 0.f, FVector(1.f, S * Ky, 1.f));
					Put(f ? TEXT("VF_LargoFin") : TEXT("VF_LargoPorta"), D.Xa, S * Ym, f * 8, 180.f, FVector(1.f, -S * Ky, 1.f));
					Put(TEXT("VF_Spigolo"), H, S * H, f * 8, 0.f, FVector(1.f, S, 1.f));
					for (int32 x = H - 7; x > D.Xs; x -= 6)
					{
						Put(TEXT("VF_Pilastro"), x + 0.5f, S * (N + 0.5f), f * 8);
						Put(TEXT("VF_Trave"), x + 3.5f, S * (N + 0.5f), f * 8 + 7, -90.f * S);
					}
				}
				for (int32 x = H - 1; x >= D.Xa; x -= 6) { Put(TEXT("VF_Contrafforte"), x + 0.5f, S * H, 0.f, 90.f * S, FVector(1.f, 1.f, (D.Roof - 2) / 13.f)); }
				// il parapetto: i merli cadono dove sono quelli di blocchi
				for (int32 x = D.Xa; x < H;) { const int32 E = FMath::Min(H, x + 4 - ((x + 64) & 3)); if (E - x > 1) { Put(TEXT("VF_Parapetto"), x, S * H, D.Roof + 1, 90.f * S, FVector(1.f, -S * (E - x) / 4.f, 1.f)); } x = E; }
				for (int32 y = N; y < H;) { const int32 E = FMath::Min(H, y + 4 - (y & 3)); if (E - y > 1) { Put(TEXT("VF_Parapetto"), H, S * y, D.Roof + 1, 0.f, FVector(1.f, S * (E - y) / 4.f, 1.f)); Put(TEXT("VF_Parapetto"), D.Xa, S * y, D.Roof + 1, 180.f, FVector(1.f, -S * (E - y) / 4.f, 1.f)); } y = E; }
				// le ciminiere e il tubo dei fumi
				const int32 Hc = D.Roof + FMath::RoundToInt(D.H * 1.1f) + 1;
				const float Cx = -H + D.Rc, Cy = S * (H - D.Rc), Kc = (D.Rc + 0.7f) / 3.42f;
				for (int32 i = 0; i < 3; ++i) { T.Put(*FString::Printf(TEXT("VF_Canna%d"), i + 1), FVector(Cx, Cy, Hc * i / 3.f) * B, 135.f * S, FVector(Kc * (i == 1 ? 0.95f : 1.f), Kc * (i == 1 ? 0.95f : 1.f), Hc * B / 3.f / 620.f)); }
				const float R = D.TowerR(D.Top - 5);
				const FVector A(D.Tx - R * 0.35f, S * (R * 0.9f), D.Top - 5.f), E(Cx, Cy - S * (D.Rc * 0.5f), D.Top - 9.f);
				T.Out.Add({ TEXT("VF_Fumi"), FTransform((E - A).Rotation(), A * B, FVector((E - A).Size() / 20.f, 1.4f, 1.4f)) });
				Put(TEXT("VF_Fianco"), H, S * (D.Door + 3 + N) * 0.5f, 0.f, 0.f, FVector(1.f, (N - D.Door - 3) / 3.f, 1.f));
			}
			// il tetto a denti di sega: solo le campate intere (verso la torre il dente e' tagliato)
			const int32 Tiles = FMath::RoundToInt((2 * N + 2) / 5.5f);
			const float Tw = (2 * N + 2) / (float)Tiles;
			for (int32 x = H; x > D.Xs; x -= 6)
			{
				for (int32 i = 0; i < Tiles; ++i)
				{
					const float Y0 = -N - 1 + Tw * i;
					bool bAll = true;
					for (const float Y : { Y0 + 0.5f, Y0 + Tw - 0.5f }) { bAll &= P.Get(x - 1, FMath::FloorToInt(Y), D.Roof + 6) != 0 && P.Get(x - 6, FMath::FloorToInt(Y), D.Roof + 1) != 0; }
					if (bAll) { Put(TEXT("VF_Dente"), x, Y0 + Tw * 0.5f, D.Roof, 0.f, FVector(1.f, Tw / 5.5f, 1.f)); }
				}
				for (const int32 S : { -1, 1 }) { if (P.Get(x - 6, S > 0 ? N : -N - 1, D.Roof + 1)) { Put(TEXT("VF_DenteLato"), x, S * (N + 1), D.Roof, 90.f * S, FVector(1.f, S, 1.f)); } }
			}
			// la torre
			const int32 Arch = FMath::Max(4, N - 4);
			const float ArchDeg = FMath::RadiansToDegrees(FMath::Asin(FMath::Min(1.f, Arch / D.Rt)));
			const float K0 = (D.Rt + 0.7f) / 10.f, In = (D.Rt - 2.35f) / 7.96f, Ha = (float)(D.Top - D.Roof - 1);
			const float K2 = FMath::Max((D.TowerR(D.Roof + 1) + 0.7f) / 8.88f, (D.TowerR(D.Top) + 0.7f) / 6.8f), K3 = (D.TowerR(D.Top) + 1.9f) / 8.04f;
			for (int32 k = 0; k < 12; ++k)
			{
				const float Y = 15.f + 30.f * k, Off = FMath::Abs(FMath::FindDeltaAngleDegrees(0.f, Y));
				const bool bBack = Off > 160.f;
				if (Off - 9.f > ArchDeg)
				{
					Put(bBack ? TEXT("VF_TorrePorta") : TEXT("VF_TorreBassa"), D.Tx, 0.f, 0.f, Y, FVector(K0, k == 6 ? -K0 : K0, 1.f));
					Put(TEXT("VF_TorreMedia"), D.Tx, 0.f, 8.f, Y, FVector(K0, K0, (D.Roof - 7) / 8.f));
					if (!bBack) { Put(TEXT("VF_DentroBasso"), D.Tx, 0.f, 0.f, Y, FVector(In, In, 1.f)); }
					Put(TEXT("VF_DentroAlto"), D.Tx, 0.f, 8.f, Y, FVector(In, In, (D.Top - 10) / 20.f));
				}
				const float A = FMath::DegreesToRadians(Y), Rp = D.TowerR(D.Roof + 5) + 0.7f;
				if (P.Get(FMath::FloorToInt(D.Tx + Rp * FMath::Cos(A)), FMath::FloorToInt(Rp * FMath::Sin(A)), D.Roof + 5)) { Put(TEXT("VF_TuboAria"), D.Tx, 0.f, D.Roof + 6.1f, Y, FVector((Rp + 0.15f) / 9.4f, (Rp + 0.15f) / 9.4f, 1.f)); }
				Put(TEXT("VF_TorreAlta"), D.Tx, 0.f, D.Roof + 1, Y, FVector(K2, K2, Ha / 15.f));
				Put(TEXT("VF_Corona"), D.Tx, 0.f, D.Top, Y, FVector(K3, K3, 1.f));
			}
			Put(H < 16 ? TEXT("VF_Arco0") : (H > 20 ? TEXT("VF_Arco2") : TEXT("VF_Arco1")), H > 20 ? D.Tx - 0.35f : D.Tx, 0.f, 0.f, 0.f);
			// le scale delle ali (come FForge::Wings)
			for (const int32 S : { -1, 1 }) for (int32 f = 0; f < D.Floors; ++f)
			{
				const int32 Dir = (f & 1) ? 1 : -1, X0 = (f & 1) ? (D.Floors == 2 ? (H < 16 ? -3 : -1) : D.Xa + 4) : H - 5;
				Put(TEXT("VF_Scala"), Dir > 0 ? X0 : X0 + 1, S * (H - 2.5f), f * 8, Dir > 0 ? 0.f : 180.f);
			}
			// i soffitti delle ali: lamiere, travetti, tubi e una lampada in gabbia
			for (int32 f = 1; f <= D.Floors; ++f) { Cover(P, T, TEXT("VF_Soffitto"), f * 8 - 1, D.Xa + 1, H - 1, -H + 1, -N); Cover(P, T, TEXT("VF_Soffitto"), f * 8 - 1, D.Xa + 1, H - 1, N, H - 1); }
			// la facciata
			Put(TEXT("VF_Bocca"), H, 0.f, 0.f, 0.f, FVector(1.f, (D.Door + 3) / 7.f, 1.f));
			Put(TEXT("VF_Frontone"), H, 0.f, D.Roof - 6, 0.f, FVector(1.f, N / 10.f, 1.f));
			if (D.Roof > 20) { const int32 M = FMath::RoundToInt(N / 3.f); for (int32 i = 0; i < M; ++i) { Put(TEXT("VF_Pannello"), H, -N + 2.f * N * (i + 0.5f) / M, D.Roof - 14, 0.f, FVector(1.f, 2.f * N / M / 6.f, 1.f)); } }
		}

		// Tools/veste_nido_blender.py: la forma di FNestDim per la caserma di quartiere (coda -18, bocca 17, meta' largo 13.68, alto 23)
		void Nest(const EyeBase::FPlan& P, int32 Size, FTailor T)
		{
			const FNestDim D(Size);
			const FVector K((D.Xf - D.Xb) / 35.f, D.Wm / 13.68f, D.High / 23.f), Kin(K.X, (D.Wm * 0.85f - 2.88f) / (13.68f * 0.85f - 2.88f), (D.High * 0.85f - 2.88f) / (23.f * 0.85f - 2.88f));   // dentro lo spessore e' lo stesso in tutte le misure
			const FVector At((D.Xb + 18.f * K.X) * B, 0.f, 0.f);
			for (int32 k = 0; k < 7; ++k)
			{
				for (const TCHAR* Skin : { TEXT("Pelle"), TEXT("Carne") })
				{
					const FVector& Q = Skin[0] == TEXT('C') ? Kin : K;
					T.Put(*FString::Printf(TEXT("VN_%s%dD"), Skin, k), At, 0.f, Q);
					for (const float S : { -1.f, 1.f }) { T.Put(*FString::Printf(TEXT("VN_%s%dF"), Skin, k), At, 0.f, FVector(Q.X, S * Q.Y, Q.Z)); }
				}
			}
			T.Put(*FString::Printf(TEXT("VN_Fondo%d"), Size), FVector::ZeroVector);   // la parete dietro la regina: una per misura
			T.Put(TEXT("VN_Faccia"), FVector(D.Xf * B, 0.f, 0.f), 0.f, FVector(1.f, K.Y, K.Z));
			T.Put(TEXT("VN_Gola"), FVector(FMath::FloorToInt(D.Xf) * B, 0.f, 0.f), 0.f, FVector(0.58f, (D.Door + 0.5f) / 4.5f, 1.f));
			if (K.Z > 1.15f) { T.Put(TEXT("VN_Labbro"), FVector(D.Xf * B, 0.f, 0.f), 0.f, FVector(1.f, (D.Door + 0.5f) / 4.5f, 1.f)); }   // il palazzo: la fronte cresce, la bocca no
			T.Put(TEXT("VN_Bocca"), FVector(D.Xf * B, 0.f, 0.f), 0.f, FVector(1.f, (D.Door + 0.5f) / 4.5f, 1.f));
			const int32 Cs = Size == EyeBase::Palace ? 5 : 4, C = D.H - Cs, Top = FMath::RoundToInt(D.High * 0.6f);
			for (const int32 Sx : { -1, 1 }) for (const int32 Sy : { -1, 1 }) { T.Put(TEXT("VN_Gambo"), FVector(Sx * C, Sy * C, 0.f) * B, 37.f * (Sx + 2 * Sy), FVector(Cs / 4.f, Cs / 4.f, (Top + 1) / 15.f)); }
			auto Limb = [&T](const TCHAR* Mesh, const FVector& A, const FVector& E) { T.Out.Add({ Mesh, FTransform(FRotationMatrix::MakeFromXZ(E - A, FMath::Abs((E - A).GetSafeNormal().Z) > 0.9 ? FVector::ForwardVector : FVector::UpVector).ToQuat(), A * B, FVector((E - A).Size() * 0.5, 1.0, 1.0)) }); };
			for (const int32 S : { -1, 1 }) for (int32 i = -1; i <= 1; ++i)
			{
				const float X = i * D.H * 0.34f - 1.f, F = D.Wide(X);   // (come FNest::Legs)
				const FVector A(X, S * D.Wm * F * 0.86f, D.High * F * 0.5f), Knee(X + i * 1.5f, S * (D.H - 2.6f), D.High * 0.80f), Foot(X + i * 2.5f, S * (D.H - 1.6f), 0.f);
				Limb(TEXT("VN_Femore"), A, Knee);
				Limb(TEXT("VN_Tibia"), Knee, Foot);
				T.Put(TEXT("VN_Ginocchio"), Knee * B, -90.f * S);
				T.Put(TEXT("VN_Piede"), Foot * B, 60.f * i);
			}
			// il soppalco: sotto un soffitto di carne, sul bordo le zanne
			if (D.Loft)
			{
				const int32 Z = D.Loft;
				Cover(P, T, TEXT("VN_Volta"), Z - 1, D.X2, FMath::FloorToInt(D.Xf) - 3, -D.H, D.H);   // (la gola ha la sua volta: oltre, il soffitto sporgeva dalla bocca)
				for (const float S : { -1.f, 1.f }) { T.Put(TEXT("VN_Rampa"), FVector(D.X2 - Z, S * (D.Ramp + 1.5f), 0.f) * B); }
				for (int32 x = D.X2; x < D.H; ++x) for (int32 y = -D.H; y < D.H; ++y) { if ((y & 1) && P.Get(x, y, Z) == BoneWall && P.Get(x, y, Z + 1) == HiddenHull) { T.Put(TEXT("VN_Zanna"), FVector(x + 0.5f, y + 0.5f, Z) * B, x == D.X2 ? 180.f : 0.f); } }
			}
			for (int32 x = -D.H + 6; x < D.H - 6; x += 6) { T.Put(TEXT("VN_Aculeo"), FVector(x + 1.f, 0.f, D.High * D.Wide(x + 1.f) + 0.6f) * B); }
		}

		/** I blocchi del progetto dentro la scatola del modello. */
		void CellsIn(const EyeBase::FPlan& P, const FBox& Box, const FTransform& X, TArray<FIntVector>& Out, bool bHidden)
		{
			const FBox Big = Box.TransformBy(X);
			for (int32 z = FMath::Max(0, FMath::FloorToInt(Big.Min.Z / B)); z <= FMath::Min(P.Top - 1, FMath::FloorToInt(Big.Max.Z / B)); ++z)
			for (int32 y = FMath::FloorToInt(Big.Min.Y / B); y <= FMath::FloorToInt(Big.Max.Y / B); ++y)
			for (int32 x = FMath::FloorToInt(Big.Min.X / B); x <= FMath::FloorToInt(Big.Max.X / B); ++x)
			{
				const uint8 V = P.Get(x, y, z);
				if (V == 0 || (!bHidden && (V & 0x7F) == HiddenHull)) { continue; }   // (il cuore ha i suoi)
				if (Box.IsInsideOrOn(X.InverseTransformPosition(FVector(x + 0.5f, y + 0.5f, z + 0.5f) * B))) { Out.Add(FIntVector(x, y, z)); }
			}
		}

		/** I blocchi di un pezzo. Chi sta tutto DAVANTI al suo muro (i rivestimenti di dentro) non ne contiene nessuno: allora i suoi sono quelli appena dietro. */
		void CellsOf(const EyeBase::FPlan& P, const FBox& Box, const FTransform& X, TArray<FIntVector>& Out, bool bHidden)
		{
			const FVector K = X.GetScale3D().GetAbs();
			for (float Grow = 0.f; Grow <= 60.f && !Out.Num(); Grow += 20.f) { CellsIn(P, Box.ExpandBy(FVector(Grow / FMath::Max(0.01, K.X), Grow / FMath::Max(0.01, K.Y), 0.f)), X, Out, bHidden); }
		}
	}

	void DressOf(const EyeBase::FPlan& P, int32 Style, int32 Size, TArray<FDress>& Out)
	{
		Out.Reset();
		if (!IsNew(Style, Size)) { return; }
		if (Style == 0) { Forge(P, Size, FTailor{ Out }); }
		else if (Style == 1) { Temple(P, Size, FTailor{ Out }); }
		else { Nest(P, Size, FTailor{ Out }); }
	}

	int32 CheckDress(const EyeBase::FPlan& P, int32 Style, int32 Size, const TBitArray<>& Walk)
	{
		int32 Bad = 0;
#if WITH_EDITOR
		TArray<FDress> L;
		DressOf(P, Style, Size, L);
		struct FSum { int32 Num = 0, In = 0, Of = 0, Cells = 0; float Deep = 0.f; FVector At = FVector::ZeroVector; };
		TMap<FString, FSum> Sum;
		TMap<FString, TArray<FVector3f>> Pts;
		for (const FDress& D : L)
		{
			FSum& S = Sum.FindOrAdd(D.Mesh);
			++S.Num;
			UStaticMesh* SM = EyeAssets::CloseBody(*D.Mesh);
			if (!SM) { if (S.Num == 1) { ++Bad; UE_LOG(LogTemp, Display, TEXT("EyeVeste: SBAGLIATO manca il modello %s"), *D.Mesh); } continue; }
			TArray<FVector3f>* V = Pts.Find(D.Mesh);
			if (!V)
			{
				V = &Pts.Add(D.Mesh);
				if (const FMeshDescription* M = SM->GetMeshDescription(0)) { FStaticMeshConstAttributes At(*M); int32 k = 0; for (const FVertexID I : M->Vertices().GetElementIDs()) { if (k++ % 4 == 0) { V->Add(At.GetVertexPositions()[I]); } } }
			}
			TArray<FIntVector> Cells;
			CellsOf(P, SM->GetBoundingBox(), D.X, Cells, D.OnHidden());
			S.Cells += Cells.Num();
			if (!Cells.Num()) { ++Bad; UE_LOG(LogTemp, Display, TEXT("EyeVeste: stile %d misura %d SBAGLIATO %s non ha blocchi suoi: non si accenderebbe mai"), Style, Size, *D.Mesh); }
			const bool bSkin = D.Mesh.StartsWith(TEXT("VN_Pelle")) || D.Mesh.StartsWith(TEXT("VN_Carne"));   // una pelle curva su blocchi a gradini: fra un gradino e l'altro c'e' fino a una diagonale di blocco (87 cm)
			for (const FVector3f& Q : *V)
			{
				// un punto della veste nell'aria dove cammina qualcuno (piedi o testa), e quanto e' lontano dal blocco piu' vicino
				const FVector W = D.X.TransformPosition(FVector(Q));
				const FIntVector C(FMath::FloorToInt(W.X / B), FMath::FloorToInt(W.Y / B), FMath::FloorToInt(W.Z / B));
				++S.Of;
				if (!P.In(C.X, C.Y, C.Z) || P.Get(C.X, C.Y, C.Z) != 0) { continue; }
				bool bWalk = false;
				for (int32 k = 0; k < 4 && !bWalk; ++k) { bWalk = P.In(C.X, C.Y, C.Z - k) && Walk[P.Id(C.X, C.Y, C.Z - k)]; }
				if (!bWalk) { continue; }
				float Near = 200.f;
				for (int32 z = -2; z <= 2; ++z) for (int32 y = -2; y <= 2; ++y) for (int32 x = -2; x <= 2; ++x)
				{
					if (C.Z + z >= 0 && P.Get(C.X + x, C.Y + y, C.Z + z) == 0) { continue; }
					const FBox Bx(FVector(C.X + x, C.Y + y, C.Z + z) * B, FVector(C.X + x + 1, C.Y + y + 1, C.Z + z + 1) * B);
					Near = FMath::Min(Near, (float)FMath::Sqrt(Bx.ComputeSquaredDistanceToPoint(W)));
				}
				if (Near > S.Deep) { S.Deep = Near; S.At = W / B; }
				S.In += Near > (bSkin ? 90.f : 50.f);
			}
		}
		for (const TPair<FString, FSum>& It : Sum)
		{
			const FSum& S = It.Value;
			const bool bOk = S.In * 50 <= S.Of;   // sporgere un po' va bene: le cornici, i capitelli
			Bad += bOk ? 0 : 1;
			UE_LOG(LogTemp, Display, TEXT("EyeVeste: stile %d misura %d %s %s x%d, blocchi per pezzo %d, punti dove si cammina oltre il limite: %d su %d, il piu' lontano %.0f cm (a %.1f %.1f %.1f)"), Style, Size, bOk ? TEXT("OK") : TEXT("SBAGLIATO"), *It.Key, S.Num, S.Cells / S.Num, S.In, S.Of, S.Deep, S.At.X, S.At.Y, S.At.Z);
		}
#endif
		return Bad;
	}
}

namespace
{
	constexpr float SuitIn = 15000.f, SuitOut = 18000.f;
	constexpr int32 MountPerTick = 2, WatchPerTick = 14;
}

void UEyeHallDress::Tick(float Dt)
{
	Super::Tick(Dt);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W || GetWorld()->GetNetMode() == NM_DedicatedServer) { return; }
	static const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("EyeSenzaVeste"));
	if (bOff) { return; }
	ScanT -= Dt;
	if (ScanT <= 0.f)
	{
		ScanT = 0.5f;
		if (const APlayerController* PC = GetWorld()->GetFirstPlayerController()) { FVector At; FRotator R; PC->GetPlayerViewPoint(At, R); Scan(W, At); }
	}
	const TArray<EyeBase::FSite>& Sites = EyeBase::Sites(W->GetGen());
	int32 Left = MountPerTick;
	for (TPair<int32, FSuit>& It : Suits)
	{
		FSuit& S = It.Value;
		while (Left > 0 && S.Pieces.Num() < S.List.Num() && Sites.IsValidIndex(It.Key)) { Mount(Sites[It.Key], S); --Left; }
		for (int32 k = 0; k < FMath::Min(WatchPerTick, S.Pieces.Num()); ++k) { S.Next = (S.Next + 1) % S.Pieces.Num(); Watch(W, S, S.Pieces[S.Next]); }
	}
}

void UEyeHallDress::Scan(AEyeVoxelWorld* W, const FVector& View)
{
	const TArray<EyeBase::FSite>& Sites = EyeBase::Sites(W->GetGen());
	for (auto It = Suits.CreateIterator(); It; ++It)
	{
		if (Sites.IsValidIndex(It.Key()))
		{
			const EyeBase::FSite& Si = Sites[It.Key()];
			const EyeBase::FState St = EyeBase::StateOf(Si, It.Key());
			if (It.Value().Actor.IsValid() && !St.bRazed && St.Style == It.Value().Style && FVector::Dist2D(Si.ToWorldPos(FVector3f::ZeroVector), View) < SuitOut) { continue; }
		}
		if (AActor* A = It.Value().Actor.Get()) { A->Destroy(); }
		It.RemoveCurrent();
	}
	for (int32 p = 0; p < Sites.Num(); ++p)
	{
		const EyeBase::FSite& Si = Sites[p];
		const FVector At = Si.ToWorldPos(FVector3f::ZeroVector);
		if (Suits.Contains(p) || FVector::DistSquared2D(At, View) > FMath::Square(SuitIn) || !W->IsGeneratedAt(At)) { continue; }
		const EyeBase::FState St = EyeBase::StateOf(Si, p);
		if (St.bRazed) { continue; }
		TArray<EyeHalls::FDress> L;
		EyeHalls::DressOf(EyeBase::Plan(St.Style, Si.Size), St.Style, Si.Size, L);
		if (!L.Num()) { continue; }
		FActorSpawnParameters Sp;
		Sp.ObjectFlags |= RF_Transient;
		AActor* A = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Sp);
		if (!A) { continue; }
		USceneComponent* Root = NewObject<USceneComponent>(A);
		A->SetRootComponent(Root);
		Root->RegisterComponent();
		FSuit& S = Suits.Add(p);
		S.Actor = A;
		S.Style = St.Style;
		S.List = MoveTemp(L);
		return;   // una alla volta
	}
}

void UEyeHallDress::Mount(const EyeBase::FSite& Si, FSuit& S)
{
	FPiece& P = S.Pieces.AddDefaulted_GetRef();
	const EyeHalls::FDress& D = S.List[S.Pieces.Num() - 1];
	AActor* A = S.Actor.Get();
	UStaticMesh* SM = EyeAssets::CloseBody(*D.Mesh);
	if (!A || !SM) { return; }
	EyeHalls::CellsOf(EyeBase::Plan(S.Style, Si.Size), SM->GetBoundingBox(), D.X, P.Cells, D.OnHidden());
	for (FIntVector& V : P.Cells) { V = Si.ToWorld(V); }
	P.Lost.Init(false, P.Cells.Num());
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(A);
	C->SetupAttachment(A->GetRootComponent());
	C->SetStaticMesh(SM);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // solidi sono i blocchi sotto
	C->SetWorldTransform(D.X * FTransform(FRotator(0.f, Si.Yaw(), 0.f), Si.ToWorldPos(FVector3f::ZeroVector)));
	if (D.Inner()) { C->SetCastShadow(false); C->SetCullDistance(5500.f); }   // da fuori non si vede: non pesa
	C->SetVisibility(false);   // si accende quando i suoi blocchi ci sono
	C->RegisterComponent();
	P.C = C;
}

void UEyeHallDress::Watch(AEyeVoxelWorld* W, FSuit& S, FPiece& P)
{
	UStaticMeshComponent* C = P.C.Get();
	if (!C || !P.Cells.Num()) { return; }
	int32 Gone = 0, New = 0;
	FVector Hole[4];
	for (int32 i = 0; i < P.Cells.Num(); ++i)
	{
		const uint8 T = W->GetVoxel(P.Cells[i]);
		if (T == 255) { return; }   // non ancora caricato
		const bool bLost = (T & 0x7F) == EyeTerra::Air;
		Gone += bLost;
		if (bLost && !P.Lost[i] && New < 4) { Hole[New++] = (FVector(P.Cells[i]) + 0.5) * EyeTerra::VoxelSize; P.Lost[i] = true; }
		else if (!bLost && P.Lost[i]) { P.Lost[i] = false; }
	}
	const float Share = 1.f - Gone / (float)P.Cells.Num();
	const int32 Was = P.NumLost;
	P.NumLost = Gone;
	if (!P.bOn)
	{
		if (Share < 0.94f) { return; }
		EyeCarve::Heal(C);
		C->SetVisibility(true);
		P.bOn = true;
		return;
	}
	if (Share < 0.62f)
	{
		// troppi blocchi in meno: il pezzo crolla
		P.bOn = false;
		C->SetVisibility(false);
		const FBoxSphereBounds Bo = C->Bounds;
		const FLinearColor Col = S.Style == 1 ? FLinearColor(0.42f, 0.41f, 0.40f) : (S.Style == 2 ? FLinearColor(0.10f, 0.03f, 0.025f) : FLinearColor(0.09f, 0.07f, 0.06f));
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FX->Debris(Bo.Origin, Col, FMath::Clamp(FMath::RoundToInt(Bo.SphereRadius * 0.09f), 8, 34), FVector(0.f, 0.f, 120.f), 420.f, FMath::Clamp(Bo.SphereRadius * 0.07f, 9.f, 26.f));
			FX->Smoke(Bo.Origin, 2, FMath::Min(260.f, Bo.SphereRadius * 0.7f), Col * 0.6f, 3.5f, 40.f);
		}
		if (UEyeSfx* Sx = UEyeSfx::Get(this)) { Sx->Play(TEXT("block_break"), Bo.Origin, 1.f, 0.6f, 6000.f); }
		return;
	}
	if (Gone < Was && Gone * 50 < P.Cells.Num()) { EyeCarve::Heal(C); }   // rifatto dagli operai
	for (int32 k = 0; k < New; ++k) { EyeCarve::Hit(C, Hole[k], 44.f); }
}
