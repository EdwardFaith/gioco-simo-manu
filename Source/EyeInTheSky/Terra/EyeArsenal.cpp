#include "Terra/EyeArsenal.h"

namespace EyeClass
{
	const FInfo& Get(int32 Class)
	{
		static const FInfo Classes[Num] = {
			{ TEXT("INFILTRATO"), TEXT("Leggero e invisibile. Fucili di precisione, coltelli, pistole silenziate."), TEXT("MIMETICA: 10 s invisibile ai nemici"), 1.25f, 1.08f, 25.f, 10.f, FLinearColor(0.35f, 0.75f, 1.f) },
			{ TEXT("ASSALTO LEGGERO"), TEXT("Il jetpack: tieni SPAZIO in aria per volare. Carabine, pompe, doppiette."), TEXT("BALZO: una spinta enorme verso dove guardi"), 1.1f, 1.15f, 8.f, 0.f, FLinearColor(1.f, 0.65f, 0.2f) },
			{ TEXT("MEDICO"), TEXT("Tiene in piedi la squadra. Fucili d'assalto e armi a energia."), TEXT("CURA: +60 vita a te e agli alleati vicini, riattacca gli arti"), 1.f, 1.f, 18.f, 0.f, FLinearColor(0.35f, 1.f, 0.45f) },
			{ TEXT("INGEGNERE"), TEXT("Munizioni e riparazioni. Carabine, pompe, esplosivi leggeri."), TEXT("CASSA DI MUNIZIONI: tutte le armi piene; vicino alla nave la ripara"), 1.f, 1.f, 30.f, 0.f, FLinearColor(1.f, 0.9f, 0.3f) },
			{ TEXT("ASSALTO PESANTE"), TEXT("Corazzato. Mitragliatrici pesanti e lanciarazzi."), TEXT("SCUDO: 7 s prendi un terzo dei danni"), 0.78f, 0.93f, 25.f, 7.f, FLinearColor(1.f, 0.3f, 0.25f) },
			{ TEXT("MAX"), TEXT("Un esoscheletro: resistentissimo, lento, solo armi pesanti e i pugni."), TEXT("CARICA: 3 s corri il doppio e non ti fermano"), 0.42f, 0.8f, 15.f, 3.f, FLinearColor(0.75f, 0.75f, 0.85f) },
		};
		return Classes[FMath::Clamp(Class, 0, (int32)Num - 1)];
	}
}

namespace EyeArsenal
{
	const TCHAR* SlotName(int32 Slot)
	{
		static const TCHAR* Names[NumSlots] = { TEXT("PISTOLE"), TEXT("POMPE"), TEXT("FUCILI"), TEXT("MISCHIA"), TEXT("PRECISIONE"), TEXT("ENERGIA"), TEXT("ESPLOSIVI"), TEXT("DOPPIETTE") };
		return Names[FMath::Clamp(Slot, 0, (int32)NumSlots - 1)];
	}

	namespace
	{
		constexpr uint8 KIN = 1, KLA = 2, KME = 4, KEN = 8, KHA = 16, KMX = 32, KNOMAX = 31, KALL = 63;
		enum : uint8 { Auto = 1, Scope = 2, Glow = 4 };
		const FLinearColor Red(1.f, 0.08f, 0.05f), Gold(1.f, 0.78f, 0.25f), Green(0.35f, 1.f, 0.15f), Blue(0.25f, 0.55f, 1.f), Cyan(0.2f, 1.f, 1.f),
			Purple(0.75f, 0.25f, 1.f), Magenta(1.f, 0.2f, 0.8f), Orange(1.f, 0.5f, 0.1f), Lead(1.f, 0.75f, 0.35f), White(0.9f, 0.95f, 1.f);

		FWeapon Make(const TCHAR* Name, uint8 Slot, int8 Fac, uint8 Cls, float Dmg, float Rate, int32 Mag, int32 Pel, float Spread, float Explode, const FLinearColor& C, uint8 Flags, const TCHAR* Desc, float Reach = 260.f)
		{
			static const float Reloads[NumSlots] = { 1.4f, 2.4f, 2.2f, 0.f, 2.6f, 1.9f, 2.8f, 1.6f };
			FWeapon W;
			W.Name = Name; W.Slot = Slot; W.Faction = Fac; W.Classes = Cls;
			W.Damage = Dmg; W.Rate = Rate; W.Mag = Mag; W.Pellets = Pel; W.Spread = Spread; W.Explode = Explode;
			W.Color = C; W.bAuto = (Flags & Auto) != 0; W.bScope = (Flags & Scope) != 0; W.bGlow = (Flags & Glow) != 0 || Fac >= 0;
			W.Reload = Reloads[Slot] * (Mag > 60 ? 1.6f : 1.f);
			W.Recoil = FMath::Clamp(Dmg * Pel / 38.f, 0.5f, 14.f);
			W.Reach = Reach;
			W.Desc = Desc;
			return W;
		}

		const TArray<FWeapon>& All()
		{
			static TArray<FWeapon> L;
			if (L.Num()) { return L; }
			// --- PISTOLE (posto 1) ---
			L.Add(Make(TEXT("PISTOLA SILENZIATA"), SPistol, -1, KIN, 70, 4.f, 12, 1, 0.6f, 0, Lead, 0, TEXT("Non la sente nessuno.")));
			L.Add(Make(TEXT("MAGNUM DEL GIUDIZIO"), SPistol, -1, KNOMAX, 160, 1.6f, 6, 1, 0.4f, 0, Lead, 0, TEXT("Sei colpi, sei morti.")));
			L.Add(Make(TEXT("PISTOLA MITRAGLIATRICE"), SPistol, -1, KNOMAX, 22, 14.f, 24, 1, 2.f, 0, Lead, Auto, TEXT("Svuota il caricatore in un secondo.")));
			L.Add(Make(TEXT("LANCIARAZZI TASCABILE"), SPistol, -1, KLA | KEN | KHA, 80, 1.f, 2, 1, 0.5f, 220, Orange, Glow, TEXT("Due razzetti, per le emergenze.")));
			L.Add(Make(TEXT("PISTOLA DEL MEDICO"), SPistol, -1, KME, 40, 5.f, 15, 1, 0.7f, 0, Green, Glow, TEXT("Leggera e precisa.")));
			L.Add(Make(TEXT("PISTOLA A RAGGI ROSSI"), SPistol, 0, KNOMAX, 45, 6.f, 20, 1, 0.3f, 0, Red, 0, TEXT("SEGUACI: laser dell'Occhio.")));
			L.Add(Make(TEXT("SOLE TASCABILE"), SPistol, 1, KNOMAX, 60, 2.f, 8, 1, 0.5f, 120, Gold, 0, TEXT("FEDELI: plasma d'oro che scoppia.")));
			L.Add(Make(TEXT("SPUTA-ACIDO"), SPistol, 2, KNOMAX, 18, 4.f, 15, 3, 2.f, 0, Green, 0, TEXT("FNORD: tre gocce di acido.")));
			// --- POMPE (posto 2) ---
			L.Add(Make(TEXT("POMPA DA ASSALTO"), SShotgun, -1, KLA | KME | KEN | KHA, 26, 3.f, 8, 8, 5.f, 0, Lead, Auto, TEXT("Automatica: tieni premuto.")));
			L.Add(Make(TEXT("CANNONE A PALLETTONI"), SShotgun, -1, KLA | KEN | KHA, 50, 1.2f, 5, 6, 3.f, 0, Lead, 0, TEXT("Pallettoni enormi.")));
			L.Add(Make(TEXT("POMPA A FRECCETTE"), SShotgun, -1, KLA | KME | KEN, 60, 1.5f, 6, 4, 1.5f, 0, White, 0, TEXT("Arriva lontano.")));
			L.Add(Make(TEXT("POMPA DEL MAX"), SShotgun, -1, KMX, 30, 2.5f, 12, 10, 4.5f, 0, Lead, Auto, TEXT("Montata sul braccio dell'esoscheletro.")));
			L.Add(Make(TEXT("BORDATA DELL'OCCHIO"), SShotgun, 0, KLA | KME | KEN | KHA | KMX, 40, 2.f, 7, 6, 3.f, 0, Red, 0, TEXT("SEGUACI: sei laser a ventaglio.")));
			L.Add(Make(TEXT("TROMBONE DEI FEDELI"), SShotgun, 1, KLA | KME | KEN | KHA | KMX, 30, 1.4f, 5, 12, 5.f, 40, Gold, 0, TEXT("FEDELI: schegge d'oro che bruciano.")));
			L.Add(Make(TEXT("BOCCA DI SCIAME"), SShotgun, 2, KLA | KME | KEN | KHA | KMX, 14, 2.5f, 10, 16, 6.f, 0, Green, 0, TEXT("FNORD: sputa uno sciame di larve.")));
			// --- FUCILI (posto 3) ---
			L.Add(Make(TEXT("CARABINA LEGGERA"), SRifle, -1, KLA | KME | KEN, 28, 12.f, 30, 1, 1.2f, 0, Lead, Auto, TEXT("Agile, per chi salta.")));
			L.Add(Make(TEXT("FUCILE D'ASSALTO"), SRifle, -1, KME | KHA, 36, 9.f, 30, 1, 1.f, 0, Lead, Auto, TEXT("Il fucile di tutti i giorni.")));
			L.Add(Make(TEXT("MITRAGLIATRICE PESANTE"), SRifle, -1, KHA, 32, 11.f, 100, 1, 2.2f, 0, Lead, Auto, TEXT("Cento colpi senza fermarsi.")));
			L.Add(Make(TEXT("FUCILE A RAFFICA"), SRifle, -1, KME | KEN | KHA, 45, 6.f, 24, 1, 0.8f, 0, Lead, 0, TEXT("Colpo singolo, preciso.")));
			L.Add(Make(TEXT("GATLING DEL MAX"), SRifle, -1, KMX, 26, 20.f, 200, 1, 3.f, 0, Lead, Auto, TEXT("Sei canne che girano.")));
			L.Add(Make(TEXT("MITRAGLIETTA"), SRifle, -1, KIN | KLA | KEN, 20, 16.f, 40, 1, 2.5f, 0, Lead, Auto, TEXT("Corta, cattiva.")));
			L.Add(Make(TEXT("FUCILE OCCHIO ROSSO"), SRifle, 0, KALL, 30, 13.f, 40, 1, 0.7f, 0, Red, Auto, TEXT("SEGUACI: raggi rossi a raffica.")));
			L.Add(Make(TEXT("ARCHIBUGIO SANTO"), SRifle, 1, KALL, 75, 3.f, 12, 1, 0.6f, 90, Gold, 0, TEXT("FEDELI: palle di luce che esplodono.")));
			L.Add(Make(TEXT("LANCIA-SPINE"), SRifle, 2, KALL, 24, 15.f, 50, 1, 1.6f, 0, Green, Auto, TEXT("FNORD: spine velenose.")));
			// --- MISCHIA (posto 4): le spade laser ---
			L.Add(Make(TEXT("SPADA LASER"), SMelee, -1, KNOMAX, 140, 2.2f, 0, 1, 0, 0, Blue, Glow, TEXT("Una lama di luce blu."), 330.f));
			L.Add(Make(TEXT("SPADA LASER DOPPIA"), SMelee, -1, KNOMAX, 110, 3.4f, 0, 1, 0, 0, Purple, Glow, TEXT("Due lame: si gira veloce."), 300.f));
			L.Add(Make(TEXT("FRUSTA AL PLASMA"), SMelee, -1, KNOMAX, 70, 3.f, 0, 1, 0, 0, Cyan, Glow, TEXT("Arriva a quattro metri e mezzo."), 450.f));
			L.Add(Make(TEXT("COLTELLO DA INFILTRATO"), SMelee, -1, KIN, 120, 3.f, 0, 1, 0, 0, Lead, 0, TEXT("Alle spalle: un colpo."), 200.f));
			L.Add(Make(TEXT("MACHETE"), SMelee, -1, KNOMAX, 90, 2.6f, 0, 1, 0, 0, Lead, 0, TEXT("Taglia rami e braccia."), 250.f));
			L.Add(Make(TEXT("MARTELLO DA GUERRA"), SMelee, -1, KEN | KHA, 180, 1.f, 0, 1, 0, 0, Lead, 0, TEXT("Lento. Definitivo."), 280.f));
			L.Add(Make(TEXT("PUGNO DEL MAX"), SMelee, -1, KMX, 200, 1.4f, 0, 1, 0, 0, White, Glow, TEXT("Il pugno idraulico dell'esoscheletro."), 260.f));
			L.Add(Make(TEXT("LAMA DELL'OCCHIO"), SMelee, 0, KALL, 170, 2.f, 0, 1, 0, 0, Red, Glow, TEXT("SEGUACI: la spada laser rossa."), 330.f));
			L.Add(Make(TEXT("MAZZA SOLARE"), SMelee, 1, KALL, 210, 1.2f, 0, 1, 0, 120, Gold, Glow, TEXT("FEDELI: ogni colpo una piccola esplosione."), 300.f));
			L.Add(Make(TEXT("ARTIGLI FNORD"), SMelee, 2, KALL, 80, 4.5f, 0, 1, 0, 0, Green, Glow, TEXT("FNORD: artigli d'insetto, velocissimi."), 220.f));
			// --- PRECISIONE (posto 5) ---
			L.Add(Make(TEXT("PRECISIONE A RAGGI"), SSniper, -1, KIN, 260, 1.f, 6, 1, 0.05f, 0, Cyan, Scope | Glow, TEXT("Un raggio che non cade.")));
			L.Add(Make(TEXT("CECCHINO SEMIAUTOMATICO"), SSniper, -1, KIN | KEN, 150, 2.5f, 10, 1, 0.12f, 0, Lead, Scope, TEXT("Dieci colpi svelti.")));
			L.Add(Make(TEXT("FUCILE ANTIMATERIA"), SSniper, -1, KIN, 600, 0.4f, 3, 1, 0.05f, 150, Orange, Scope, TEXT("Buca i muri e i colossi.")));
			L.Add(Make(TEXT("BALESTRA SILENZIOSA"), SSniper, -1, KIN | KLA, 220, 1.1f, 1, 1, 0.2f, 0, Lead, 0, TEXT("Un dardo, nessun rumore.")));
			L.Add(Make(TEXT("OCCHIO DEL GIUDIZIO"), SSniper, 0, KIN | KEN | KHA, 350, 0.8f, 5, 1, 0.04f, 0, Red, Scope, TEXT("SEGUACI: il raggio che guarda lontano.")));
			L.Add(Make(TEXT("DARDO DEL SOLE"), SSniper, 1, KIN | KEN | KHA, 280, 0.7f, 4, 1, 0.06f, 200, Gold, Scope, TEXT("FEDELI: scoppia dove arriva.")));
			L.Add(Make(TEXT("SPINA DEL NIDO"), SSniper, 2, KIN | KEN | KHA, 200, 1.5f, 8, 1, 0.08f, 0, Green, Scope, TEXT("FNORD: un pungiglione lungo un metro.")));
			// --- ENERGIA (posto 6) ---
			L.Add(Make(TEXT("FUCILE A PLASMA"), SEnergy, -1, KME | KEN | KHA, 40, 7.f, 30, 1, 0.8f, 60, Magenta, Auto | Glow, TEXT("Bolle di plasma che scoppiano.")));
			L.Add(Make(TEXT("RAGGIO CONTINUO"), SEnergy, -1, KALL, 14, 24.f, 80, 1, 0.3f, 0, Cyan, Auto | Glow, TEXT("Non smette mai.")));
			L.Add(Make(TEXT("FULMINATORE"), SEnergy, -1, KME | KEN | KIN, 55, 3.f, 15, 3, 3.f, 0, Blue, Glow, TEXT("Tre fulmini insieme.")));
			L.Add(Make(TEXT("CANNONE A IONI DEL MAX"), SEnergy, -1, KMX, 120, 1.2f, 10, 1, 0.4f, 180, Cyan, Glow, TEXT("Una palla di ioni.")));
			L.Add(Make(TEXT("PRISMA DELL'OCCHIO"), SEnergy, 0, KALL, 20, 20.f, 60, 1, 0.4f, 0, Red, Auto, TEXT("SEGUACI: un fascio rosso continuo.")));
			L.Add(Make(TEXT("AUREOLA"), SEnergy, 1, KALL, 60, 5.f, 20, 1, 0.6f, 80, Gold, Auto, TEXT("FEDELI: anelli di luce.")));
			L.Add(Make(TEXT("NUBE DI SPORE"), SEnergy, 2, KALL, 12, 6.f, 30, 6, 5.f, 0, Green, Auto, TEXT("FNORD: una nuvola che morde.")));
			// --- ESPLOSIVI (posto 7) ---
			L.Add(Make(TEXT("LANCIAGRANATE"), SExplosive, -1, KEN | KHA | KMX, 120, 1.4f, 6, 1, 0.8f, 380, Orange, 0, TEXT("Sei granate a tamburo.")));
			L.Add(Make(TEXT("LANCIARAZZI QUADRUPLO"), SExplosive, -1, KHA | KMX, 120, 3.f, 4, 1, 0.6f, 400, Orange, 0, TEXT("Quattro razzi di fila.")));
			L.Add(Make(TEXT("MORTAIO PORTATILE"), SExplosive, -1, KHA | KEN, 200, 0.5f, 1, 1, 0.5f, 650, Orange, 0, TEXT("Scava un cratere.")));
			L.Add(Make(TEXT("BOMBARDA DEL MAX"), SExplosive, -1, KMX, 150, 1.f, 4, 1, 0.5f, 500, Orange, 0, TEXT("Due cannoni sulle spalle.")));
			L.Add(Make(TEXT("LACRIMA DELL'OCCHIO"), SExplosive, 0, KHA | KEN | KMX, 220, 0.6f, 2, 1, 0.3f, 600, Red, 0, TEXT("SEGUACI: una goccia rossa che fa un buco nel mondo.")));
			L.Add(Make(TEXT("TROMBA DEL GIUDIZIO"), SExplosive, 1, KHA | KEN | KMX, 260, 0.4f, 1, 1, 0.3f, 800, Gold, 0, TEXT("FEDELI: un colpo solo, enorme.")));
			L.Add(Make(TEXT("UOVO DI NIDO"), SExplosive, 2, KHA | KEN | KMX, 100, 0.8f, 3, 3, 3.f, 300, Green, 0, TEXT("FNORD: tre uova che scoppiano.")));
			// --- DOPPIETTE (posto 8) ---
			L.Add(Make(TEXT("LUPARA"), SDouble, -1, KLA | KEN | KHA, 40, 4.f, 2, 10, 6.f, 0, Lead, 0, TEXT("Canne mozze, da tasca.")));
			L.Add(Make(TEXT("DOPPIETTA A DRAGO"), SDouble, -1, KLA | KEN | KHA, 30, 3.f, 2, 12, 6.f, 30, Orange, Glow, TEXT("Cartucce incendiarie.")));
			L.Add(Make(TEXT("QUADRICANNA"), SDouble, -1, KLA | KHA, 34, 3.f, 4, 14, 6.5f, 0, Lead, 0, TEXT("Quattro canne, quattro colpi.")));
			L.Add(Make(TEXT("DOPPIETTA AL PLASMA"), SDouble, -1, KEN | KME, 25, 3.f, 2, 10, 5.f, 40, Magenta, Glow, TEXT("Due bolle di plasma.")));
			L.Add(Make(TEXT("CANNE MOZZE DEL NIDO"), SDouble, 2, KLA | KEN | KHA | KMX, 16, 3.5f, 2, 20, 8.f, 0, Green, 0, TEXT("FNORD: venti spine insieme.")));
			L.Add(Make(TEXT("DOPPIA CROCE"), SDouble, 1, KLA | KEN | KHA | KMX, 38, 3.f, 2, 10, 5.f, 50, Gold, 0, TEXT("FEDELI: pallettoni benedetti.")));
			L.Add(Make(TEXT("DOPPIO SGUARDO"), SDouble, 0, KLA | KEN | KHA | KMX, 42, 3.5f, 2, 8, 4.f, 0, Red, 0, TEXT("SEGUACI: otto laser a bruciapelo.")));
			return L;
		}
	}

	int32 Num() { return All().Num(); }
	const FWeapon& Get(int32 Index) { return All()[FMath::Clamp(Index, 0, Num() - 1)]; }

	bool CanUse(const FWeapon& W, int32 Class, int32 Faction)
	{
		// TUTTO SBLOCCATO (chiesto): ogni arma per ogni classe e fazione
		return true;
	}

	FName ShotSound(int32 Index, int32 Slot)
	{
		// nell'ordine dell'elenco qui sopra
		static const TCHAR* const Voice[] = {
			TEXT("arm_silenziata"), TEXT("arm_magnum"), TEXT("arm_pistola_mitra"), TEXT("arm_razzo_tascabile"), TEXT("arm_medico"), TEXT("arm_raggi_rossi"), TEXT("arm_sole_tascabile"), TEXT("arm_sputa_acido"),
			TEXT("arm_pompa_auto"), TEXT("arm_pallettoni"), TEXT("arm_freccette"), TEXT("arm_pompa_max"), TEXT("arm_bordata"), TEXT("arm_trombone"), TEXT("arm_sciame"),
			TEXT("arm_carabina"), TEXT("arm_assalto"), TEXT("arm_pesante"), TEXT("arm_raffica"), TEXT("arm_gatling"), TEXT("arm_mitraglietta"), TEXT("arm_occhio_rosso"), TEXT("arm_archibugio"), TEXT("arm_spine"),
			TEXT("mis_spada"), TEXT("mis_spada_doppia"), TEXT("mis_frusta"), TEXT("mis_coltello"), TEXT("mis_machete"), TEXT("mis_martello"), TEXT("mis_pugno"), TEXT("mis_occhio"), TEXT("mis_solare"), TEXT("mis_artigli"),
			TEXT("arm_precisione_raggi"), TEXT("arm_cecchino_semi"), TEXT("arm_antimateria"), TEXT("arm_balestra"), TEXT("arm_occhio_giudizio"), TEXT("arm_dardo_sole"), TEXT("arm_spina_nido"),
			TEXT("arm_plasma"), TEXT("arm_raggio_continuo"), TEXT("arm_fulminatore"), TEXT("arm_ioni"), TEXT("arm_prisma"), TEXT("arm_aureola"), TEXT("arm_spore"),
			TEXT("arm_lanciagranate"), TEXT("arm_quadruplo"), TEXT("arm_mortaio"), TEXT("arm_bombarda"), TEXT("arm_lacrima"), TEXT("arm_tromba"), TEXT("arm_uovo"),
			TEXT("arm_lupara"), TEXT("arm_drago"), TEXT("arm_quadricanna"), TEXT("arm_doppietta_plasma"), TEXT("arm_mozze_nido"), TEXT("arm_doppia_croce"), TEXT("arm_doppio_sguardo") };
		static const TCHAR* const Base[NumSlots] = { TEXT("arm_rivoltella"), TEXT("arm_pompa"), TEXT("arm_mitra"), TEXT("swing"), TEXT("arm_cecchino"), TEXT("arm_raggi"), TEXT("arm_lanciarazzi"), TEXT("arm_doppietta") };
		if (Index >= 0 && Index < (int32)UE_ARRAY_COUNT(Voice)) { ensure((int32)UE_ARRAY_COUNT(Voice) == Num()); return Voice[Index]; }
		return Base[FMath::Clamp(Slot, 0, (int32)NumSlots - 1)];
	}
}
