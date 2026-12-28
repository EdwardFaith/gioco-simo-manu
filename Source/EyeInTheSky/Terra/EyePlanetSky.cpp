#include "Terra/EyePlanetSky.h"

namespace
{
	using C = FLinearColor;
	const FEyePlanetSky::FMoon None{ 0.f, 0.f, 0.f, 0, C::Black };

	const TArray<FEyePlanetSky>& Rows()
	{
		static const TArray<FEyePlanetSky> R = {
			// 0 TERRA: pioggia grigia; dietro le nubi quello che resta della Luna, spezzata, coi pezzi in fila
			{ C(0.84f, 0.98f, 1.2f), C(1.1f, 1.f, 0.92f), C(1.f, 0.98f, 0.95f), 0.6f, 0.55f, 1.05f, 1.05f,
			  C(0.55f, 1.1f, 1.5f, 1.4f), C(0.86f, 0.90f, 0.95f, 0.35f), C(0.30f, 0.34f, 0.40f, 0.95f), C(0, 0, 1, 0), C::Black,
			  { 20.f, 34.f, 7.5f, 3, C(0.95f, 0.92f, 0.85f) }, None, C(0, 0, 0, 0), C::Black, C(0.16f, 0.2f, 0.36f, 0.f),
			  C(0.12f, 0.20f, 0.19f), C(4.2f, 1.9f, 1.7f), C(0, 0, 0, 0), 1.f, 0.4f, false },
			// 1 RUGGINE: polvere rossa stirata dal vento, due lunette di ferro
			{ C(0.98f, 0.98f, 1.04f), C(1.14f, 0.98f, 0.84f), C(1.f, 0.95f, 0.90f), 0.62f, 0.6f, 1.1f, 0.95f,
			  C(0.42f, 0.35f, 2.6f, 3.f), C(1.f, 0.88f, 0.76f, 0.8f), C(0.34f, 0.29f, 0.27f, 0.8f), C(0, 0, 1, 0), C::Black,
			  { 60.f, 40.f, 3.2f, 0, C(0.9f, 0.62f, 0.46f) }, { 38.f, 27.f, 1.5f, 0, C(0.8f, 0.7f, 0.6f) }, C(0, 0, 0, 0), C::Black, C(0.4f, 0.14f, 0.06f, 0.f),
			  C(0.42f, 0.13f, 0.05f), C(1.3f, 3.4f, 5.2f), C(0, 0, 0, 0), 0.5f, 0.2f, false },
			// 2 GRAN BANDA: fasce di nubi larghe come continenti, una luna pallida enorme
			{ C(1.3f, 1.04f, 0.72f), C(1.18f, 1.02f, 0.78f), C(1.f, 0.9f, 0.7f), 0.8f, 1.f, 1.15f, 1.5f,
			  C(0.8f, 0.22f, 3.4f, 4.5f), C(1.f, 0.84f, 0.62f, 0.7f), C(0.52f, 0.33f, 0.24f, 0.8f), C(0, 0, 1, 0), C::Black,
			  { 330.f, 30.f, 16.f, 1, C(0.95f, 0.82f, 0.66f) }, None, C(0, 0, 0, 0), C::Black, C(0.3f, 0.2f, 0.1f, 0.f),
			  C(0.40f, 0.27f, 0.08f), C(1.1f, 2.0f, 5.0f), C(0, 0, 0, 0), 1.3f, 0.5f, false },
			// 3 CORONA: azzurro pulito, veli d'oro e il grande anello da un orizzonte all'altro
			{ C(0.36f, 0.84f, 1.80f), C(0.95f, 1.f, 1.09f), C(1.f, 0.95f, 0.84f), 1.35f, 0.6f, 1.4f, 0.85f,
			  C(0.17f, 0.9f, 1.4f, 0.8f), C(1.f, 0.95f, 0.86f, 1.1f), C(0.62f, 0.62f, 0.74f, 0.9f), C(0.72f, 0.34f, 0.6f, 1.f), C(1.f, 0.84f, 0.55f, 0.13f),
			  None, None, C(0, 0, 0, 0), C::Black, C(0.3f, 0.24f, 0.14f, 0.f),
			  C(0.10f, 0.52f, 0.55f), C(3.0f, 0.42f, 0.30f), C(0, 0, 0, 0), 0.7f, 0.35f, false },
			// 4 GELO: aria di vetro, una luna di ghiaccio a falce, un filo d'aurora
			{ C(0.66f, 1.f, 1.34f), C(0.86f, 1.f, 1.18f), C(0.9f, 0.97f, 1.f), 0.95f, 0.75f, 1.1f, 1.f,
			  C(0.2f, 0.5f, 1.8f, 1.2f), C(0.92f, 0.98f, 1.f, 1.3f), C(0.55f, 0.68f, 0.82f, 0.7f), C(0, 0, 1, 0), C::Black,
			  { 350.f, 36.f, 11.f, 0, C(0.72f, 0.9f, 1.f) }, None, C(0.2f, 0.95f, 0.85f, 0.5f), C(0.25f, 0.4f, 1.f), C(0.12f, 0.24f, 0.45f, 0.1f),
			  C(0.10f, 0.34f, 0.46f), C(2.6f, 0.6f, 0.36f), C(0, 0, 0, 0), 0.5f, 0.3f, false },
			// 5 VELO: una coltre gialla senza buchi, il sole e' una macchia
			{ C(1.18f, 1.18f, 0.44f), C(1.12f, 1.16f, 0.56f), C(1.f, 0.96f, 0.6f), 0.55f, 0.75f, 0.8f, 1.f,
			  C(0.95f, 0.8f, 1.6f, 2.4f), C(0.92f, 0.88f, 0.42f, 0.6f), C(0.36f, 0.38f, 0.14f, 0.96f), C(0, 0, 1, 0), C::Black,
			  None, None, C(0, 0, 0, 0), C::Black, C(0.2f, 0.3f, 0.05f, 0.f),
			  C(0.34f, 0.44f, 0.05f), C(1.7f, 1.0f, 5.f), C(0.5f, 1.f, 0.1f, 0.12f), 0.6f, 0.6f, false },
			// 6 BRACE: fumo nero acceso da sotto, un mondo spaccato e pieno di lava appeso sopra la testa
			{ C(0.84f, 0.94f, 1.18f), C(1.18f, 0.93f, 0.80f), C(1.f, 0.92f, 0.86f), 0.4f, 0.5f, 1.1f, 0.85f,
			  C(0.62f, 0.8f, 1.3f, 2.2f), C(0.60f, 0.47f, 0.40f, 0.5f), C(0.07f, 0.05f, 0.05f, 0.95f), C(0, 0, 1, 0), C::Black,
			  { 25.f, 32.f, 17.f, 2, C(0.34f, 0.24f, 0.21f) }, None, C(0, 0, 0, 0), C::Black, C(0.5f, 0.1f, 0.03f, 0.1f),
			  C(0.05f, 0.02f, 0.015f), C(6.f, 9.f, 11.f), C(1.f, 0.24f, 0.03f, 9.f), 0.35f, 0.f, false },
			// 7 SELVA: cumuli gonfi d'acqua, un gigante verde a fasce
			{ C(0.6f, 1.2f, 1.06f), C(0.86f, 1.14f, 0.92f), C(1.f, 1.f, 0.85f), 0.7f, 0.6f, 1.15f, 0.9f,
			  C(0.5f, 1.5f, 1.7f, 0.7f), C(0.96f, 1.f, 0.92f, 0.3f), C(0.33f, 0.45f, 0.42f, 1.f), C(0, 0, 1, 0), C::Black,
			  { 340.f, 26.f, 21.f, 1, C(0.42f, 0.86f, 0.62f) }, { 62.f, 46.f, 1.6f, 0, C(0.9f, 0.9f, 0.8f) }, C(0, 0, 0, 0), C::Black, C(0.06f, 0.3f, 0.2f, 0.f),
			  C(0.09f, 0.36f, 0.20f), C(3.2f, 0.75f, 1.5f), C(0, 0, 0, 0), 0.5f, 0.3f, false },
			// 8 OSSARIO: verde petrolio, nubi a costole, due lune d'osso
			{ C(0.5f, 1.02f, 1.36f), C(0.82f, 1.18f, 0.94f), C(0.95f, 1.f, 0.9f), 0.5f, 0.5f, 1.05f, 0.7f,
			  C(0.6f, 3.2f, 0.55f, 0.8f), C(0.60f, 0.76f, 0.66f, 0.4f), C(0.13f, 0.20f, 0.19f, 0.95f), C(0, 0, 1, 0), C::Black,
			  { 12.f, 38.f, 8.5f, 0, C(0.92f, 0.86f, 0.70f) }, { 34.f, 24.f, 3.4f, 0, C(0.86f, 0.74f, 0.6f) }, C(0, 0, 0, 0), C::Black, C(0.1f, 0.26f, 0.2f, 0.f),
			  C(0.24f, 0.06f, 0.05f), C(1.7f, 4.6f, 4.4f), C(0, 0, 0, 0), 0.7f, 0.4f, false },
			// 9 ABISSO: blu profondo anche di giorno, anello freddo, una luna tutta d'acqua
			{ C(0.4f, 0.8f, 1.8f), C(0.7f, 0.96f, 1.34f), C(0.86f, 0.94f, 1.f), 0.6f, 0.6f, 1.1f, 0.95f,
			  C(0.44f, 0.7f, 1.6f, 1.3f), C(0.80f, 0.92f, 1.f, 0.7f), C(0.16f, 0.26f, 0.42f, 0.9f), C(0.55f, -0.5f, 0.67f, 0.8f), C(0.55f, 0.78f, 1.f, 0.09f),
			  { 15.f, 22.f, 9.f, 1, C(0.32f, 0.6f, 1.f) }, None, C(0, 0, 0, 0), C::Black, C(0.06f, 0.16f, 0.5f, 0.2f),
			  C(0.03f, 0.17f, 0.42f), C(4.4f, 1.1f, 0.42f), C(0.1f, 0.6f, 1.f, 0.10f), 1.8f, 0.8f, false },
			// 10 FORGIA: smog color rame, un anello di rottami
			{ C(0.98f, 1.00f, 1.00f), C(1.16f, 0.98f, 0.82f), C(1.f, 0.92f, 0.82f), 0.5f, 0.75f, 0.9f, 1.f,
			  C(0.75f, 0.6f, 1.2f, 1.6f), C(0.74f, 0.54f, 0.38f, 0.6f), C(0.20f, 0.16f, 0.14f, 0.92f), C(0.8f, 0.1f, 0.58f, 0.75f), C(0.7f, 0.5f, 0.36f, 0.06f),
			  None, None, C(0, 0, 0, 0), C::Black, C(0.3f, 0.12f, 0.05f, 0.f),
			  C(0.05f, 0.045f, 0.035f), C(6.f, 6.6f, 7.4f), C(1.f, 0.45f, 0.1f, 0.25f), 0.4f, 0.2f, false },
			// 11 MIRAGGIO: rosa e turchese, tre veli sottili, la nebulosa che si vede di giorno
			{ C(1.24f, 0.86f, 1.1f), C(1.3f, 0.95f, 0.84f), C(1.f, 0.86f, 0.74f), 0.9f, 0.65f, 1.3f, 0.95f,
			  C(0.12f, 0.4f, 1.9f, 1.f), C(1.f, 0.82f, 0.78f, 1.3f), C(0.66f, 0.46f, 0.6f, 0.6f), C(0, 0, 1, 0), C::Black,
			  { 40.f, 30.f, 6.f, 0, C(1.f, 0.7f, 0.62f) }, { 52.f, 37.f, 4.f, 0, C(0.62f, 0.86f, 0.95f) }, C(0, 0, 0, 0), C::Black, C(0.75f, 0.24f, 0.6f, 0.4f),
			  C(0.16f, 0.56f, 0.50f), C(2.2f, 0.4f, 0.5f), C(0, 0, 0, 0), 0.4f, 0.3f, false },
			// 12 TEMPESTA: un soffitto di nubi vere, scure, che girano
			{ C(0.72f, 0.92f, 1.4f), C(0.9f, 0.98f, 1.14f), C(0.9f, 0.95f, 1.f), 0.45f, 0.55f, 0.9f, 1.f,
			  C(0.9f, 1.1f, 1.9f, 6.f), C(0.52f, 0.60f, 0.78f, 0.3f), C(0.08f, 0.10f, 0.16f, 0.95f), C(0, 0, 1, 0), C::Black,
			  None, None, C(0, 0, 0, 0), C::Black, C(0.1f, 0.12f, 0.3f, 0.f),
			  C(0.09f, 0.15f, 0.21f), C(4.6f, 2.3f, 1.7f), C(0, 0, 0, 0), 2.6f, 1.f, true },
			// 13 CINERARIA: cenere che cade, strisce nere, un sole malato e una luna morta
			{ C(1.02f, 1.02f, 0.9f), C(1.02f, 1.0f, 0.86f), C(0.95f, 0.9f, 0.76f), 0.42f, 0.6f, 0.75f, 0.95f,
			  C(0.68f, 0.45f, 2.f, 1.6f), C(0.64f, 0.62f, 0.52f, 0.7f), C(0.11f, 0.11f, 0.10f, 0.92f), C(0, 0, 1, 0), C::Black,
			  { 355.f, 28.f, 13.f, 0, C(0.42f, 0.40f, 0.36f) }, None, C(0, 0, 0, 0), C::Black, C(0.2f, 0.2f, 0.12f, 0.f),
			  C(0.15f, 0.15f, 0.13f), C(3.4f, 3.2f, 3.4f), C(0, 0, 0, 0), 0.3f, 0.2f, false },
			// 14 AURORA: quasi notte anche di giorno, tende di luce, stelle e un anello sottile
			{ C(0.5f, 1.02f, 1.3f), C(0.74f, 1.1f, 1.14f), C(0.86f, 1.f, 1.f), 0.42f, 0.6f, 0.9f, 1.15f,
			  C(0.1f, 0.5f, 1.6f, 0.8f), C(0.6f, 0.86f, 0.9f, 0.6f), C(0.2f, 0.34f, 0.44f, 0.6f), C(0.2f, 0.75f, 0.63f, 0.6f), C(0.7f, 0.95f, 1.f, 0.05f),
			  { 70.f, 44.f, 3.f, 0, C(0.8f, 0.95f, 1.f) }, None, C(0.12f, 1.f, 0.55f, 2.2f), C(0.55f, 0.2f, 1.f), C(0.1f, 0.3f, 0.4f, 0.65f),
			  C(0.06f, 0.36f, 0.38f), C(3.4f, 0.7f, 0.6f), C(0.15f, 1.f, 0.8f, 0.35f), 0.6f, 0.3f, false },
		};
		return R;
	}
}

const FEyePlanetSky& EyePlanetSky::Of(int32 Pl) { const TArray<FEyePlanetSky>& R = Rows(); return R[R.IsValidIndex(Pl) ? Pl : 0]; }
