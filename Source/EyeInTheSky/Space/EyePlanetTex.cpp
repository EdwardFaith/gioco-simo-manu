// EYE IN THE SKY - LE FACCE DEI PIANETI (vedi EyePlanetTex.h).
#include "Space/EyePlanetTex.h"

#include "Async/Async.h"
#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "TextureResource.h"
#include "UObject/StrongObjectPtr.h"

using namespace EyeTerra;

namespace
{
	// ------------------------------------------------------------------
	// Rumore sulla sfera (3D: niente cuciture ne' poli tirati)
	// ------------------------------------------------------------------
	float Fbm(const FVector& P, int32 Oct)
	{
		float Sum = 0.f, Amp = 1.f, Norm = 0.f, F = 1.f;
		for (int32 i = 0; i < Oct; ++i)
		{
			Sum += FMath::PerlinNoise3D(P * F + FVector(i * 17.3f, i * -9.1f, i * 5.7f)) * Amp;
			Norm += Amp;
			Amp *= 0.5f;
			F *= 2.03f;
		}
		return Sum / Norm;
	}

	float Ridged(const FVector& P, int32 Oct)
	{
		float Sum = 0.f, Amp = 1.f, Norm = 0.f, F = 1.f;
		for (int32 i = 0; i < Oct; ++i)
		{
			const float N = 1.f - FMath::Abs(FMath::PerlinNoise3D(P * F + FVector(i * 31.7f, i * 13.3f, -i * 7.9f)));
			Sum += N * N * Amp;
			Norm += Amp;
			Amp *= 0.5f;
			F *= 2.1f;
		}
		return Sum / Norm;
	}

	float S01(float A, float B, float X)
	{
		const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	FLinearColor Mix(const FLinearColor& A, const FLinearColor& B, float T) { return A + (B - A) * FMath::Clamp(T, 0.f, 1.f); }

	/** Un cratere: dove (direzione), quanto e' largo (radianti), quanto e' fondo. */
	struct FCrater { FVector Dir; float Cos; float CosRim; float Rad; float Depth; };

	void MakeCraters(FRandomStream& R, int32 Num, float MinRad, float MaxRad, TArray<FCrater>& Out)
	{
		for (int32 i = 0; i < Num; ++i)
		{
			FCrater C;
			C.Dir = R.GetUnitVector();
			// tanti piccoli, pochi grandi
			const float U = R.FRand();
			C.Rad = FMath::Lerp(MinRad, MaxRad, U * U * U);
			C.Cos = FMath::Cos(C.Rad);
			C.CosRim = FMath::Cos(C.Rad * 1.35f);
			C.Depth = R.FRandRange(0.5f, 1.f);
			Out.Add(C);
		}
	}

	/** Quanto i crateri scuriscono (fondo) o schiariscono (bordo) questo punto: -1..1. */
	float CraterShade(const FVector& D, const TArray<FCrater>& Craters)
	{
		float Shade = 0.f;
		for (const FCrater& C : Craters)
		{
			const float Dot = FVector::DotProduct(D, C.Dir);
			if (Dot < C.CosRim) { continue; }
			const float A = FMath::Acos(FMath::Clamp(Dot, -1.f, 1.f)) / C.Rad;   // 0 centro, 1 bordo, 1.35 fuori
			if (A < 0.85f) { Shade -= 0.35f * C.Depth * (1.f - A * 0.5f); }          // il fondo
			else if (A < 1.1f) { Shade += 0.45f * C.Depth * (1.f - FMath::Abs(A - 0.97f) / 0.13f); }   // il bordo alzato
			else { Shade += 0.08f * C.Depth * (1.35f - A) / 0.25f; }              // la polvere sparsa attorno
		}
		return FMath::Clamp(Shade, -0.6f, 0.6f);
	}

	/** Le bande dei giganti: colore alla latitudine (con le turbolenze). */
	FLinearColor Bands(const FVector& D, float Lat, const FVector& O, const FLinearColor* Pal, int32 NPal, float Freq, float Turb)
	{
		const float Warp = Fbm(D * 3.f + O, 4) * Turb + Fbm(FVector(D.X * 9.f, D.Y * 9.f, D.Z * 2.f) + O, 3) * Turb * 0.35f;
		const float L = Lat + Warp;
		const float T = 0.5f + 0.5f * FMath::Sin(L * Freq + 0.7f * FMath::Sin(L * Freq * 2.3f));
		const float K = FMath::Frac(L * Freq * 0.21f + 7.f) * NPal;
		const int32 i0 = FMath::FloorToInt(K) % NPal;
		const FLinearColor A = Mix(Pal[i0], Pal[(i0 + 1) % NPal], K - FMath::FloorToFloat(K));
		// le righe sottili lungo i paralleli
		const float Fine = Fbm(FVector(D.X * 2.f, D.Y * 2.f, L * 60.f) + O, 2) * 0.12f;
		return Mix(A, Pal[(i0 + 2) % NPal], T * 0.45f) * (1.f + Fine);
	}

	FColor ToColor(const FLinearColor& C, float Glow)
	{
		return FColor((uint8)FMath::Clamp(FMath::RoundToInt(C.R * 255.f), 0, 255), (uint8)FMath::Clamp(FMath::RoundToInt(C.G * 255.f), 0, 255),
			(uint8)FMath::Clamp(FMath::RoundToInt(C.B * 255.f), 0, 255), (uint8)FMath::Clamp(FMath::RoundToInt(Glow * 255.f), 0, 255));
	}
}

void EyePlanetTex::Paint(EPlanetLook Look, int32 Seed, int32 W, int32 H, TArray<FColor>& Out)
{
	Out.SetNumUninitialized(W * H);
	FRandomStream R(Seed * 7919 + (int32)Look * 131 + 17);
	const FVector O(R.FRandRange(-500.f, 500.f), R.FRandRange(-500.f, 500.f), R.FRandRange(-500.f, 500.f));
	TArray<FCrater> Craters;
	switch (Look)
	{
	case EPlanetLook::Rust: MakeCraters(R, 90, 0.015f, 0.2f, Craters); break;
	case EPlanetLook::Moon: MakeCraters(R, 160, 0.02f, 0.3f, Craters); break;
	case EPlanetLook::MoonIce: MakeCraters(R, 30, 0.02f, 0.12f, Craters); break;
	case EPlanetLook::Lava: MakeCraters(R, 25, 0.03f, 0.14f, Craters); break;
	default: break;
	}
	// la grande macchia dei giganti
	const FVector Spot = FRotator(-22.f, R.FRandRange(0.f, 360.f), 0.f).Vector();

	ParallelFor(TEXT("EyePlanetFace"), H, 64, [&](int32 y)
	{
		const float Lat = HALF_PI - (y + 0.5f) / H * PI;          // +90 in alto
		const float CL = FMath::Cos(Lat), SL = FMath::Sin(Lat);
		for (int32 x = 0; x < W; ++x)
		{
			const float Lon = (x + 0.5f) / W * 2.f * PI;
			const FVector D(CL * FMath::Cos(Lon), CL * FMath::Sin(Lon), SL);
			FLinearColor C;
			float Glow = 0.f;
			switch (Look)
			{
			case EPlanetLook::Terra:
			{
				// continenti e oceani
				const float Hgt = Fbm(D * 1.5f + O, 6) + 0.3f * Fbm(D * 5.f + O * 1.3f, 3);
				const float Moist = Fbm(D * 2.2f - O, 4);
				const float Land = S01(0.02f, 0.06f, Hgt);
				const FLinearColor Deep(0.02f, 0.06f, 0.2f), Shallow(0.05f, 0.22f, 0.36f);
				const FLinearColor Sea = Mix(Deep, Shallow, S01(-0.25f, 0.03f, Hgt));
				FLinearColor Ground = Mix(FLinearColor(0.2f, 0.3f, 0.12f), FLinearColor(0.3f, 0.27f, 0.17f), S01(-0.2f, 0.3f, -Moist));
				Ground = Mix(Ground, FLinearColor(0.62f, 0.5f, 0.32f), S01(0.15f, 0.4f, -Moist) * S01(0.6f, 0.2f, FMath::Abs(SL)));   // deserti
				Ground = Mix(Ground, FLinearColor(0.42f, 0.4f, 0.36f), S01(0.25f, 0.5f, Hgt));                                   // montagne
				C = Mix(Sea, Ground, Land);
				// il ghiaccio ai poli
				const float Ice = S01(0.94f, 0.97f, FMath::Abs(SL) + Fbm(D * 4.f + O, 3) * 0.04f);
				C = Mix(C, FLinearColor(0.9f, 0.93f, 0.96f), Ice);
				// le nuvole: vortici
				const FVector Wd = D * 2.6f + FVector(Fbm(D * 1.3f + O, 3), Fbm(D * 1.3f - O, 3), 0.f) * 1.4f;
				const float Cl = S01(0.08f, 0.5f, Fbm(Wd + O * 0.7f, 5) + 0.15f * (1.f - FMath::Abs(SL)) - 0.05f);
				C = Mix(C, FLinearColor(0.95f, 0.95f, 0.97f), Cl * 0.85f);
				Glow = (1.f - Land) * (1.f - Ice) * (1.f - Cl * 0.9f);   // qui l'alfa e' il MARE (riflette l'Occhio): M_PlanetTex, "Sea"
				break;
			}
			case EPlanetLook::Rust:
			{
				const float N = Fbm(D * 2.f + O, 6);
				C = Mix(FLinearColor(0.32f, 0.13f, 0.07f), FLinearColor(0.78f, 0.42f, 0.22f), S01(-0.4f, 0.4f, N));
				C = Mix(C, FLinearColor(0.55f, 0.24f, 0.12f), S01(0.f, 0.5f, Fbm(D * 7.f - O, 3)) * 0.4f);
				C *= 1.f + CraterShade(D, Craters);
				C = Mix(C, FLinearColor(0.92f, 0.9f, 0.88f), S01(0.975f, 0.985f, FMath::Abs(SL) + Fbm(D * 5.f, 2) * 0.01f));
				break;
			}
			case EPlanetLook::Bands:
			{
				static const FLinearColor Pal[] = { FLinearColor(0.92f, 0.86f, 0.72f), FLinearColor(0.74f, 0.53f, 0.34f), FLinearColor(0.5f, 0.3f, 0.18f),
					FLinearColor(0.86f, 0.55f, 0.28f), FLinearColor(0.82f, 0.74f, 0.6f) };
				C = Bands(D, Lat, O, Pal, UE_ARRAY_COUNT(Pal), 12.f, 0.09f);
				// la grande macchia: un ovale rosso che gira
				const FVector Rel = D - Spot;
				const float E = FMath::Sqrt(FMath::Square(FVector::DotProduct(Rel, FVector(0, 0, 1)) * 2.2f) + FMath::Square(FVector2D(Rel.X, Rel.Y).Size()));
				const float SpotK = S01(0.2f, 0.12f, E + Fbm(D * 12.f + O, 2) * 0.03f);
				C = Mix(C, FLinearColor(0.75f, 0.3f, 0.18f), SpotK);
				break;
			}
			case EPlanetLook::Ringed:
			{
				static const FLinearColor Pal[] = { FLinearColor(0.93f, 0.86f, 0.62f), FLinearColor(0.82f, 0.71f, 0.47f), FLinearColor(0.88f, 0.8f, 0.58f),
					FLinearColor(0.74f, 0.62f, 0.42f) };
				C = Bands(D, Lat, O, Pal, UE_ARRAY_COUNT(Pal), 16.f, 0.04f);
				break;
			}
			case EPlanetLook::Ice:
			{
				static const FLinearColor Pal[] = { FLinearColor(0.55f, 0.8f, 0.9f), FLinearColor(0.62f, 0.86f, 0.94f), FLinearColor(0.48f, 0.72f, 0.86f) };
				C = Bands(D, Lat, O, Pal, UE_ARRAY_COUNT(Pal), 7.f, 0.05f);
				C = Mix(C, FLinearColor(0.92f, 0.96f, 1.f), S01(0.25f, 0.6f, Fbm(D * 3.f + O, 4)) * 0.6f);
				break;
			}
			case EPlanetLook::Toxic:
			{
				const FVector Wd = D * 2.f + FVector(Fbm(D * 1.5f + O, 3), Fbm(D * 1.5f - O, 3), Fbm(D * 1.5f + O * 2.f, 3)) * 1.8f;
				const float N = Fbm(Wd + O, 5);
				C = Mix(FLinearColor(0.72f, 0.6f, 0.3f), FLinearColor(0.96f, 0.9f, 0.62f), S01(-0.35f, 0.35f, N));
				C = Mix(C, FLinearColor(0.85f, 0.7f, 0.35f), S01(0.2f, 0.5f, Fbm(D * 6.f - O, 3)) * 0.3f);
				break;
			}
			case EPlanetLook::Lava:
			{
				const float N = Fbm(D * 2.5f + O, 5);
				C = Mix(FLinearColor(0.06f, 0.05f, 0.05f), FLinearColor(0.2f, 0.16f, 0.14f), S01(-0.4f, 0.5f, N));
				C *= 1.f + CraterShade(D, Craters);
				const float Crack = Ridged(D * 3.f + O, 5);
				const float Hot = S01(0.72f, 0.9f, Crack) + S01(0.3f, 0.55f, -N) * 0.6f;   // crepe e laghi di lava
				C = Mix(C, FLinearColor(1.f, 0.42f, 0.08f), FMath::Min(Hot, 1.f));
				Glow = FMath::Min(Hot, 1.f);
				break;
			}
			case EPlanetLook::MoonSulfur:
			{
				const float N = Fbm(D * 3.f + O, 5);
				C = Mix(FLinearColor(0.85f, 0.75f, 0.3f), FLinearColor(0.95f, 0.9f, 0.55f), S01(-0.3f, 0.4f, N));
				C = Mix(C, FLinearColor(0.7f, 0.4f, 0.15f), S01(0.25f, 0.45f, Fbm(D * 6.f - O, 3)));
				C = Mix(C, FLinearColor(0.1f, 0.06f, 0.04f), S01(0.42f, 0.5f, Fbm(D * 9.f + O, 2)));   // i vulcani
				break;
			}
			case EPlanetLook::MoonIce:
			{
				C = Mix(FLinearColor(0.82f, 0.86f, 0.9f), FLinearColor(0.95f, 0.96f, 0.98f), S01(-0.3f, 0.4f, Fbm(D * 3.f + O, 4)));
				C = Mix(C, FLinearColor(0.55f, 0.38f, 0.25f), S01(0.86f, 0.93f, Ridged(D * 2.5f + O, 4)));      // le crepe
				C *= 1.f + CraterShade(D, Craters) * 0.6f;
				break;
			}
			case EPlanetLook::Moon:
			default:
			{
				const float N = Fbm(D * 2.f + O, 6);
				const float Grey = FMath::Lerp(0.32f, 0.62f, S01(-0.4f, 0.4f, N));
				C = FLinearColor(Grey, Grey * 0.98f, Grey * 0.95f);
				C = Mix(C, FLinearColor(0.2f, 0.2f, 0.21f), S01(0.15f, 0.35f, Fbm(D * 1.2f - O, 3)) * 0.7f);   // i "mari" scuri
				C *= 1.f + CraterShade(D, Craters);
				break;
			}
			}
			Out[y * W + x] = ToColor(C, Glow);
		}
	}, EParallelForFlags::BackgroundPriority);
}

namespace
{
	struct FTexEntry
	{
		TFuture<TArray<TArray<FColor>>> Job;   // la faccia e le sue copie piccole
		TStrongObjectPtr<UTexture2D> Tex;
		int32 W = 0, H = 0;
		bool bStarted = false;
	};
	TMap<uint32, FTexEntry>& Entries()
	{
		static TMap<uint32, FTexEntry> E;
		return E;
	}

	/** Le copie sempre piu' piccole (lontano il pianeta e' piccolo: senza, sfarfalla). (Claude di Simo) Si fanno nell'altro filo:
	    prima fermavano il gioco 35 millesimi per ogni pianeta nei primi secondi di partita. */
	void Shrink(TArray<TArray<FColor>>& Mips, int32 PW, int32 PH)
	{
		while (PW >= 8 && PH >= 4)
		{
			const int32 MW = PW / 2, MH = PH / 2;
			TArray<FColor> Mip;
			Mip.SetNumUninitialized(MW * MH);
			const TArray<FColor>& Prev = Mips.Last();
			for (int32 y = 0; y < MH; ++y)
			{
				for (int32 x = 0; x < MW; ++x)
				{
					const FColor& A = Prev[(y * 2) * PW + x * 2];
					const FColor& B = Prev[(y * 2) * PW + x * 2 + 1];
					const FColor& C = Prev[(y * 2 + 1) * PW + x * 2];
					const FColor& D = Prev[(y * 2 + 1) * PW + x * 2 + 1];
					Mip[y * MW + x] = FColor((A.R + B.R + C.R + D.R) / 4, (A.G + B.G + C.G + D.G) / 4, (A.B + B.B + C.B + D.B) / 4, (A.A + B.A + C.A + D.A) / 4);
				}
			}
			Mips.Add(MoveTemp(Mip));
			PW = MW;
			PH = MH;
		}
	}

	UTexture2D* MakeTexture(const TArray<TArray<FColor>>& Mips, int32 W, int32 H)
	{
		UTexture2D* T = UTexture2D::CreateTransient(W, H, PF_B8G8R8A8);
		if (!T) { return nullptr; }
		T->SRGB = true;
		T->AddressX = TA_Wrap;
		T->AddressY = TA_Clamp;
		T->Filter = TF_Trilinear;
		FTexturePlatformData* PD = T->GetPlatformData();
		{
			void* Data = PD->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
			FMemory::Memcpy(Data, Mips[0].GetData(), (int64)W * H * 4);
			PD->Mips[0].BulkData.Unlock();
		}
		for (int32 k = 1; k < Mips.Num(); ++k)
		{
			FTexture2DMipMap* M = new FTexture2DMipMap(W >> k, H >> k, 1);
			PD->Mips.Add(M);
			M->BulkData.Lock(LOCK_READ_WRITE);
			void* Data = M->BulkData.Realloc((int64)Mips[k].Num() * 4);
			FMemory::Memcpy(Data, Mips[k].GetData(), (int64)Mips[k].Num() * 4);
			M->BulkData.Unlock();
		}
		T->UpdateResource();
		return T;
	}
}

UTexture2D* EyePlanetTex::Get(EPlanetLook Look, int32 Seed, bool bSmall)
{
	check(IsInGameThread());
	const uint32 Key = HashCombine(HashCombine(GetTypeHash((int32)Look), GetTypeHash(Seed)), GetTypeHash(bSmall));
	FTexEntry& E = Entries().FindOrAdd(Key);
	if (E.Tex.IsValid())
	{
		return E.Tex.Get();
	}
	if (!E.bStarted)
	{
		// due alla volta: farle tutte insieme toglieva i fili al mondo a blocchi che si carica
		int32 Busy = 0;
		for (const TPair<uint32, FTexEntry>& Q : Entries()) { Busy += Q.Value.bStarted && Q.Value.Job.IsValid() ? 1 : 0; }
		if (Busy >= 2) { return nullptr; }
		E.bStarted = true;
		E.W = bSmall ? 512 : 2048;
		E.H = E.W / 2;
		const int32 W = E.W, H = E.H;
		E.Job = Async(EAsyncExecution::ThreadPool, [Look, Seed, W, H]()
		{
			TArray<TArray<FColor>> Mips;
			Paint(Look, Seed, W, H, Mips.AddDefaulted_GetRef());
			Shrink(Mips, W, H);
			return Mips;
		});
		return nullptr;
	}
	if (E.Job.IsValid() && E.Job.IsReady())
	{
		const TArray<TArray<FColor>>& Mips = E.Job.Get();
		E.Tex.Reset(MakeTexture(Mips, E.W, E.H));
		E.Job = TFuture<TArray<TArray<FColor>>>();
		return E.Tex.Get();
	}
	return nullptr;
}
