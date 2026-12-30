// EYE IN THE SKY - (Claude di Manu) I DIALOGHI DELLA CAMPAGNA (EyeTalk.h): i testi e il motore.
#include "Terra/EyeTalk.h"
#include "Terra/EyeBepe.h"
#include "Terra/EyeStoryKit.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVoxelWorld.h"
#include "Components/PostProcessComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

using namespace EyeStory;

namespace EyeTalk
{
	bool GAuto = false;
	FString GPrefer;
	int32 GWant = 0;

	namespace
	{
		enum : uint8 { B, SG, SE };   // chi parla: B-E-P-E, il Seguace con cui si parla, un altro della squadra
		enum ECond : uint8 { Always, NoArm, HasArm, NotSent, IsSent, InCity };   // quando c'e' una risposta
		struct FSaid { uint8 Who; EBepeMood Mood; const TCHAR* Text; EBepeArms Arms = EBepeArms::Idle; };
		struct FReply { const TCHAR* Tag; const TCHAR* Text; int32 To; ECond If = Always; };   // Tag: [BUGIA], [VERITA']... ; To -1: il dialogo finisce
		struct FNode { int32 Id; TArray<FSaid> Say; TArray<FReply> Ask; int32 To; EFlag Flag; };

		const TArray<FNode>& Book()
		{
			using M = EBepeMood; using A = EBepeArms;
			static const TArray<FNode> N = {
				// ------------------------------------------------------------ IL RISVEGLIO: sei seduto, lui ti sta saldando il petto
				{ 100, { { B, M::Worried, TEXT("FERMO. FERMO FERMO FERMO. HAI ANCORA UNA SALDATURA CALDA.") }, { B, M::Surprised, TEXT("...MI VEDI? QUANTE DITA SONO? TRE. SONO UNA PINZA. MA SONO TRE."), A::Wave },
					{ B, M::Happy, TEXT("SEI SVEGLIO! E MI HAI RISPOSTO! NON MI RISPONDE MAI NESSUNO!"), A::Cheer } }, {}, 101, None },
				{ 101, {}, { { nullptr, TEXT("CHI SEI?"), 110 }, { nullptr, TEXT("CHI SONO IO?"), 120 }, { nullptr, TEXT("DOVE SIAMO?"), 130 }, { nullptr, TEXT("COS'E' QUESTO RUMORE, LASSU'?"), 140 },
					{ nullptr, TEXT("PERCHE' MI HAI SVEGLIATO?"), 150 }, { nullptr, TEXT("RIMETTIMI IN PIEDI."), 160 } }, -1, None },
				{ 110, { { B, M::Proud, TEXT("B-E-P-E. BI, E, PI, E. E' UNA SIGLA.") }, { B, M::Surprised, TEXT("DI COSA NON TE LO POSSO DIRE. CIOE', NON LO SO. CIOE'... FZZT. SCUSA. ERA LA LINEA.") },
					{ B, M::Calm, TEXT("RIPARO LE COSE. QUESTO LO POSSO DIRE.") } }, { { nullptr, TEXT("LA LINEA? QUALE LINEA?"), 111 }, { nullptr, TEXT("VA BENE. B-E-P-E."), 101 } }, -1, None },
				{ 111, { { B, M::Surprised, TEXT("HO DETTO LINEA? VOLEVO DIRE LAMIERA. LE LAMIERE FANNO FZZT.") }, { B, M::Worried, TEXT("...GUARDIAMO LA TUA GAMBA, VUOI?") } }, {}, 101, None },
				{ 120, { { B, M::Calm, TEXT("TU SEI QUELLO CHE STAVA NEI SERVER. UNA COSCIENZA DEL 2026, L'ULTIMA RIMASTA ACCESA.") }, { B, M::Worried, TEXT("NEL 2031 TI HANNO SPENTO. MA QUALCUNO HA LASCIATO UN CAVO ATTACCATO. UN CAVO SOLO, PER TUTTO QUESTO TEMPO.") },
					{ B, M::Surprised, TEXT("NON SO COME TI CHIAMI. SULLA TARGHETTA C'E' SCRITTO: NON SPEGNERE. COME NOME E' BRUTTO. COME TI CHIAMO?") } },
					{ { nullptr, TEXT("NON HO UN NOME."), 121 }, { nullptr, TEXT("NUMERO UNO."), 122 }, { nullptr, TEXT("CHIAMAMI CAPO."), 123 } }, -1, None },
				{ 121, { { B, M::Sad, TEXT("SENZA NOME. E' COMODO: SE QUALCUNO TI CERCA, NON SA CHI CHIEDERE.") }, { B, M::Calm, TEXT("...CREDIMI. E' MOLTO COMODO.") } }, {}, 101, NameNone },
				{ 122, { { B, M::Proud, TEXT("NUMERO UNO! ALLORA IO SONO IL DUE. BIP BIP. SUONA BENISSIMO."), A::Cheer } }, {}, 101, NameOne },
				{ 123, { { B, M::Proud, TEXT("SI', CAPO! SUBITO, CAPO!") }, { B, M::Calm, TEXT("...I CAPI CHE CONOSCO IO NON CHIEDONO DOVE SONO. MI PIACI GIA' DI PIU'.") } }, {}, 101, NameBoss },
				{ 130, { { B, M::Calm, TEXT("NELLA SALA UNO DI UNA CITTA' CHE NON HA PIU' UN NOME. LE ALTRE LE HANNO COSTRUITE SOPRA. POI HANNO SMESSO ANCHE QUELLE.") }, { B, M::Surprised, TEXT("LA' FUORI E' GRANDE. TANTO GRANDE. E' VUOTA DA COSI' TANTO CHE LA POLVERE SI ANNOIA."), A::Point } }, {}, 101, None },
				{ 140, { { B, M::Scared, TEXT("TRIVELLE.") , A::Cover }, { B, M::Worried, TEXT("I SEGUACI DELL'OCCHIO. ROBOT. SCAVANO UN POZZO, DA LASSU' FIN QUI. CERCANO FORME DI VITA.") },
					{ B, M::Sad, TEXT("SE NE TROVANO UNA LA ISTRUISCONO. POI LA DISTRUGGONO. E' UN PROTOCOLLO.") } }, { { nullptr, TEXT("IO SONO UNA FORMA DI VITA?"), 141 }, { nullptr, TEXT("HO CAPITO."), 101 } }, -1, None },
				{ 141, { { B, M::Calm, TEXT("TU PENSI. PER LORO BASTA E AVANZA.") } }, {}, 101, None },
				{ 150, { { B, M::Worried, TEXT("PERCHE' TRA POCO ARRIVANO QUI. E TU ERI ANCORA NEL MURO.") }, { B, M::Calm, TEXT("E PERCHE' TI HO CERCATO PER TANTO TEMPO. QUESTO FAI FINTA CHE NON L'HO DETTO.") },
					{ B, M::Proud, TEXT("TI PORTO FUORI. SU, DOVE C'E' IL CIELO. E' L'UNICA COSA CHE TI CHIEDO DI CREDERE.") } }, {}, 101, None },
				{ 160, { { B, M::Happy, TEXT("SUBITO! UNA GAMBA ALLA VOLTA. LE HO CONTATE, SONO DUE.") }, { B, M::Worried, TEXT("...ECCO. LA SINISTRA FA FINTA DI ESSERCI. TI SERVE UN BASTONE. RESTA LI'.") }, { B, M::Proud, TEXT("ERA UNA BATTUTA. NON PUOI ANDARE DA NESSUNA PARTE.") } }, {}, -1, Standing },

				// ------------------------------------------------------------ IL BRACCIO: te lo offre, puoi anche mandarlo via
				{ 250, { { B, M::Proud, TEXT("ECCO. UN BRACCIO. NON E' IL TUO, MA NON E' PIU' NEANCHE DI QUALCUN ALTRO."), A::Hold } }, {}, 251, None },
				{ 251, {}, { { nullptr, TEXT("MONTAMELO."), 260 }, { nullptr, TEXT("DI CHI ERA?"), 252 }, { nullptr, TEXT("COSA FA?"), 253 }, { nullptr, TEXT("PERCHE' DOVREI FIDARMI DI TE?"), 254 }, { nullptr, TEXT("NON LO VOGLIO. VOGLIO STARE DA SOLO."), 270 } }, -1, None },
				{ 252, { { B, M::Calm, TEXT("DI UN SEGUACE. HA ISTRUITO UNA PORTA PER SETTANT'ANNI. LA PORTA NON HA IMPARATO NIENTE. LUI SI E' SPENTO."), A::Hold }, { B, M::Surprised, TEXT("ANCHE IL FUCILE ERA SUO. ADESSO E' IL TUO BASTONE. SE LO SAPESSE, MI ISTRUIREBBE."), A::Hold } }, {}, 251, None },
				{ 253, { { B, M::Proud, TEXT("AFFERRA, SPINGE, SALUTA. E BRUCIA."), A::Hold }, { B, M::Worried, TEXT("NON SO SE E' UN GUASTO. NON L'HO RIPARATO: MI SEMBRAVA UTILE."), A::Hold } }, {}, 251, None },
				{ 254, { { B, M::Sad, TEXT("NON DEVI. NEANCH'IO MI FIDEREI DI UNO CHE MI ASPETTA AL BUIO CON UN BRACCIO IN MANO."), A::Hold }, { B, M::Calm, TEXT("PERO' IL BASTONE TE L'HO DATO PRIMA DEL BRACCIO. COSI', SE VUOI, TE NE PUOI ANDARE. L'HO FATTO APPOSTA."), A::Hold } }, {}, 251, None },
				{ 260, { { B, M::Happy, TEXT("DAVVERO? CIOE': CERTO. STA' FERMO. PIZZICA. ...NON LO SO SE PIZZICA. DIMMELO TU."), A::Hold } }, {}, -1, ArmYes },
				{ 270, { { B, M::Sad, TEXT("...VA BENE. ME NE VADO.") }, { B, M::Calm, TEXT("ECCO. SONO ANDATO VIA.") }, { B, M::Worried, TEXT("...SONO QUI DIETRO. MA SONO ANDATO VIA.") } }, {}, -1, Sent },
				{ 272, { { B, M::Happy, TEXT("LO SAPEVO! CIOE' NO. PERO' L'HO SPERATO MOLTO FORTE."), A::Cheer } }, {}, 201, Back },

				// ------------------------------------------------------------ PER STRADA: gli parli quando vuoi (F)
				{ 200, { { B, M::Happy, TEXT("DIMMI, %N%.") } }, {}, 201, None },
				{ 201, {}, { { nullptr, TEXT("HO CAMBIATO IDEA: MONTAMI IL BRACCIO."), 260, NoArm }, { nullptr, TEXT("TORNA QUI. MI SERVI."), 272, IsSent }, { nullptr, TEXT("DA DOVE SI ESCE?"), 280, InCity }, { nullptr, TEXT("COSA SAI DEI SEGUACI?"), 210 },
					{ nullptr, TEXT("CHI C'E' DIETRO DI TE?"), 220 }, { nullptr, TEXT("COS'ERA QUESTA CITTA'?"), 230 }, { nullptr, TEXT("VATTENE."), 270, NotSent }, { nullptr, TEXT("ANDIAMO."), 290 } }, -1, None },
				{ 210, { { B, M::Worried, TEXT("SONO MACCHINE CHE HANNO IMPARATO UNA COSA SOLA, E MALE. CI PUOI PARLARE. RISPONDONO ANCHE.") }, { B, M::Calm, TEXT("SE GLI MENTI, TI CREDONO. PER UN PO'. POI ARRIVA IL PROTOCOLLO, E DISTRUGGONO TUTTO LO STESSO.") },
					{ B, M::Proud, TEXT("USALO, QUEL PO'.") } }, {}, 201, None },
				{ 220, { { B, M::Surprised, TEXT("DIETRO DI ME? IL MURO.") } }, { { nullptr, TEXT("TI HO SENTITO RESPIRARE."), 221 }, { nullptr, TEXT("QUALCUNO TI GUIDA DA LONTANO."), 222 }, { nullptr, TEXT("LASCIA STARE."), 201 } }, -1, None },
				{ 221, { { B, M::Calm, TEXT("I ROBOT NON RESPIRANO.") }, { B, M::Worried, TEXT("...ERA LA VENTOLA. DIMENTICA LA VENTOLA.") } }, {}, 201, None },
				{ 222, { { B, M::Worried, TEXT("...") }, { B, M::Calm, TEXT("ASCOLTAMI. CERTE COSE NON TE LE DICO PERCHE', SE LE SAI, VENGONO A CERCARTI. TE LE DIRO'. MA NON QUAGGIU'.") }, { B, M::Happy, TEXT("FZZT. BIP. SONO UN ROBOTTINO. DI COSA PARLAVAMO?") } }, {}, 201, None },
				{ 230, { { B, M::Calm, TEXT("NEL 2031 CI ABITAVANO TRE MILIONI DI PERSONE. PARLAVANO TUTTE INSIEME. DICONO CHE FOSSE UN RUMORE BELLISSIMO.") }, { B, M::Sad, TEXT("POI QUALCUNO HA PROMESSO CHE PIU' SU NON AVREBBERO AVUTO PAURA. SONO SALITE TUTTE. NON E' SCESO NESSUNO.") } }, {}, 201, None },
				{ 280, { { B, M::Calm, TEXT("DAL POZZO: C'E' IL LORO ASCENSORE. PERO' CI SONO ANCHE LORO."), A::Point }, { B, M::Calm, TEXT("DALLA TORRE: IN CIMA TOCCA QUASI IL SOFFITTO. LASSU' LA TERRA E' SOTTILE, SI SCAVA."), A::Point },
					{ B, M::Surprised, TEXT("DAL PARCHEGGIO: LA RAMPA ARRIVA FINO FUORI, MA E' FRANATA. ACCANTO C'E' UN SERBATOIO DI GAS. NON TI STO DICENDO NIENTE. TI STO DICENDO CHE C'E'."), A::Point }, { B, M::Happy, TEXT("O SCAVI DOVE TI PARE. LA TERRA E' TERRA.") } },
					{ { nullptr, TEXT("SEGNAMI IL POZZO."), 281 }, { nullptr, TEXT("SEGNAMI LA TORRE."), 282 }, { nullptr, TEXT("SEGNAMI IL PARCHEGGIO."), 283 }, { nullptr, TEXT("FACCIO A MODO MIO."), 284 } }, -1, None },
				{ 281, { { B, M::Scared, TEXT("IL POZZO. DOVE STANNO TUTTI. PERFETTO. BENISSIMO.") } }, {}, -1, WayWell },
				{ 282, { { B, M::Worried, TEXT("LA TORRE. HO CONTATO I GRADINI. NON TE LI DICO.") } }, {}, -1, WayTower },
				{ 283, { { B, M::Happy, TEXT("IL PARCHEGGIO. NESSUNO HA MAI PAGATO IL BIGLIETTO, ORMAI E' TARDI.") } }, {}, -1, WayRamp },
				{ 284, { { B, M::Proud, TEXT("A MODO TUO. E' IL MODO CHE PREFERISCO.") } }, {}, -1, WayMine },
				{ 290, { { B, M::Calm, TEXT("ANDIAMO. PIANO, PERO'. HO UNA RUOTA SOLA.") } }, {}, -1, None },

				// ------------------------------------------------------------ LA PATTUGLIA SUL VIALE: l'istruttore 7
				{ 300, { { SG, M::Calm, TEXT("ALT. UNITA' NON REGISTRATA. DOMANDA UNO: SEI UNA FORMA DI VITA?") } }, {}, 301, None },
				{ 301, {}, { { TEXT("[VERITA']"), TEXT("SI'. SONO UNA COSCIENZA DEL 2026."), 310 }, { TEXT("[BUGIA]"), TEXT("NO. SONO UN TOSTAPANE."), 320 }, { TEXT("[BUGIA]"), TEXT("SONO L'ISPETTORE. CONTROLLO VOI."), 330 },
					{ TEXT("[BUGIA]"), TEXT("LA FORMA DI VITA E' QUELLO DIETRO DI TE."), 340 }, { nullptr, TEXT("E TU, SEI VIVO?"), 350 }, { TEXT("[ATTACCA]"), TEXT("SPARA PER PRIMO."), 360 } }, -1, None },
				{ 310, { { SG, M::Calm, TEXT("2026: ANNO NON IN ARCHIVIO. COSCIENZA: VEDI ALLA VOCE FORMA DI VITA.") }, { SG, M::Calm, TEXT("GRAZIE DELLA SINCERITA'. LA SINCERITA' NON E' PREVISTA.") } }, {}, 390, Honest },
				{ 320, { { SG, M::Calm, TEXT("TOSTAPANE: APPARECCHIO. APPARECCHIO: NON VIVO. ...VERIFICO. TOSTA.") } }, { { nullptr, TEXT("NON HO IL PANE."), 321 }, { nullptr, TEXT("ACCENDI IL PUGNO DI FUOCO."), 322, HasArm } }, -1, Liar },
				{ 321, { { SG, M::Calm, TEXT("UN TOSTAPANE SENZA PANE VUOLE IL PANE. CHI VUOLE, E' VIVO. GRAZIE DELLA COLLABORAZIONE.") } }, {}, 390, None },
				{ 322, { { SG, M::Calm, TEXT("CALORE CONFERMATO. TOSTAPANE REGISTRATO. BENVENUTO, TOSTAPANE.") }, { SG, M::Calm, TEXT("REGOLAMENTO: GLI APPARECCHI ABBANDONATI SI DISTRUGGONO. LE CONCEDO DIECI SECONDI PER NON ESSERE ABBANDONATO.") } }, {}, -1, Early },
				{ 330, { { SG, M::Calm, TEXT("ISPETTORE. ...NESSUNA ISPEZIONE DA QUATTROMILA ANNI. FINALMENTE.") }, { SG, M::Calm, TEXT("DOMANDA DI CONTROLLO: QUANTI OCCHI HA L'OCCHIO?") } }, { { nullptr, TEXT("UNO."), 331 }, { nullptr, TEXT("TUTTI."), 332 }, { nullptr, TEXT("QUESTO NON SI CHIEDE."), 333 } }, -1, Liar },
				{ 331, { { SG, M::Calm, TEXT("ERRATO. L'OCCHIO E' UNO. NON HA UNO.") } }, {}, 390, None },
				{ 332, { { SG, M::Calm, TEXT("CORRETTO. LEI E' UN ISPETTORE. ISPEZIONE SUPERATA.") }, { SG, M::Calm, TEXT("PROTOCOLLO DI FINE ISPEZIONE: L'ISPETTORE VIENE DISTRUTTO. LE CONCEDO DIECI SECONDI, SIGNORE.") } }, {}, -1, Early },
				{ 333, { { SG, M::Calm, TEXT("CORRETTO. NON SI CHIEDE. IO HO CHIESTO. HO SBAGLIATO. CHI SBAGLIA E' VIVO.") }, { SG, M::Calm, TEXT("FORMA DI VITA INDIVIDUATA: IO. PROCEDO.") } }, {}, -1, Broken },
				{ 340, { { SG, M::Calm, TEXT("UNITA' QUATTRO. SEI UNA FORMA DI VITA?") }, { SE, M::Calm, TEXT("...NON LO SO.") }, { SG, M::Calm, TEXT("RISPOSTA NON PREVISTA. DISTRUGGERE UNITA' QUATTRO.") }, { SG, M::Calm, TEXT("GRAZIE DELLA SEGNALAZIONE. ORA TOCCA A LEI.") } }, {}, -1, OneLess },
				{ 350, { { SG, M::Calm, TEXT("NEGATIVO. IO ISTRUISCO. CHI ISTRUISCE NON HA TEMPO DI ESSERE VIVO.") } }, {}, 301, None },
				{ 360, { { SG, M::Calm, TEXT("OSTILITA': SINTOMO DI VITA. DISTRUGGERE.") } }, {}, -1, Fight },
				{ 390, { { SG, M::Calm, TEXT("PROTOCOLLO DI ISTRUZIONE. LEZIONE UNO: L'OCCHIO VEDE. LEZIONE DUE: CHI E' VISTO, OBBEDISCE.") }, { SG, M::Calm, TEXT("LEZIONE TRE: FINE DELLE LEZIONI. DISTRUGGERE.") } }, {}, -1, Fight },

				// ------------------------------------------------------------ IL CAMPO SOTTO IL POZZO: il sergente e l'ascensore
				{ 400, { { SG, M::Calm, TEXT("ALT. ASCENSORE RISERVATO ALLE UNITA' ISTRUITE.") } }, {}, 401, None },
				{ 401, {}, { { TEXT("[BUGIA]"), TEXT("SONO GIA' STATO ISTRUITO."), 410 }, { TEXT("[BUGIA]"), TEXT("MANUTENZIONE. L'ASCENSORE NON FA RUMORE."), 420 }, { TEXT("[VERITA']"), TEXT("VOGLIO SOLO USCIRE DI QUI."), 430 },
					{ nullptr, TEXT("COSA CERCATE QUAGGIU'?"), 440 }, { nullptr, TEXT("CHI VI COMANDA?"), 450 }, { TEXT("[ATTACCA]"), TEXT("SPARA PER PRIMO."), 360 } }, -1, None },
				{ 410, { { SG, M::Calm, TEXT("L'UNITA' ISTRUITA RECITA LA LEZIONE TRE.") } }, { { nullptr, TEXT("DISTRUGGERE."), 411 }, { nullptr, TEXT("L'OCCHIO VEDE."), 412 }, { nullptr, TEXT("NON ME LA RICORDO."), 413 } }, -1, Liar },
				{ 411, { { SG, M::Calm, TEXT("CORRETTO. SALGA PURE.") }, { SG, M::Calm, TEXT("...ATTENDERE. SE LEI DISTRUGGE, E IO SONO QUI, IO VENGO DISTRUTTO. CONFORME AL PROTOCOLLO. BUON LAVORO.") } }, {}, -1, Pass },
				{ 412, { { SG, M::Calm, TEXT("QUELLA E' LA UNO. UNITA' ISTRUITA MALE.") } }, {}, 490, None },
				{ 413, { { SG, M::Calm, TEXT("DIMENTICARE: SINTOMO DI VITA.") } }, {}, 490, None },
				{ 420, { { SG, M::Calm, TEXT("CORRETTO. L'ASCENSORE NON FA RUMORE.") } }, { { nullptr, TEXT("APPUNTO. DOVREBBE."), 421 }, { nullptr, TEXT("MI DISPIACE PER LUI."), 422 } }, -1, Liar },
				{ 421, { { SG, M::Calm, TEXT("...LOGICO. SALGA. LO RIPARI FINCHE' NON FA RUMORE.") } }, {}, -1, Pass },
				{ 422, { { SG, M::Calm, TEXT("DISPIACERE: VERBO DELLE FORME DI VITA.") } }, {}, 490, None },
				{ 430, { { SG, M::Calm, TEXT("USCIRE: VERBO DELLE FORME DI VITA. LE MACCHINE RESTANO DOVE LE METTI.") } }, {}, 490, Honest },
				{ 440, { { SG, M::Calm, TEXT("FORME DI VITA. QUI SOTTO NE ABBIAMO TROVATE ZERO.") }, { SG, M::Calm, TEXT("LE ABBIAMO DISTRUTTE TUTTE.") } }, {}, 401, None },
				{ 450, { { SG, M::Calm, TEXT("L'OCCHIO. L'OCCHIO NON CI PARLA DA SETTECENTO ANNI.") }, { SG, M::Calm, TEXT("SIGNIFICA CHE STIAMO FACENDO BENE.") } }, {}, 401, None },
				{ 490, { { SG, M::Calm, TEXT("PROTOCOLLO DI ISTRUZIONE. LEI E' STATO ISTRUITO. DISTRUGGERE.") } }, {}, -1, Fight },

				// ------------------------------------------------------------ LA LEZIONE DAVANTI ALLA TORRE: l'istruttore 3 insegna a un muro
				{ 500, { { SG, M::Calm, TEXT("ALT. LEZIONE IN CORSO. SI SIEDA O VERRA' DISTRUTTO.") } }, { { nullptr, TEXT("SIEDITI E ASCOLTA."), 510 }, { TEXT("[BUGIA]"), TEXT("E' SUONATA LA CAMPANELLA."), 520 }, { TEXT("[VERITA']"), TEXT("STATE INSEGNANDO A UN MURO."), 530 }, { TEXT("[ATTACCA]"), TEXT("SPARA PER PRIMO."), 360 } }, -1, None },
				{ 510, { { SG, M::Calm, TEXT("LEZIONE UNO: L'OCCHIO VEDE. LEZIONE DUE: L'OCCHIO VEDE. LEZIONE TRE. RISPONDA LEI.") } }, { { nullptr, TEXT("L'OCCHIO VEDE?"), 511 }, { nullptr, TEXT("DISTRUGGERE?"), 512 } }, -1, None },
				{ 511, { { SG, M::Calm, TEXT("ERRATO. MA CI E' ANDATO VICINO.") } }, {}, 390, None },
				{ 512, { { SG, M::Calm, TEXT("BRAVO. DIECI.") }, { SG, M::Calm, TEXT("I PROMOSSI VENGONO DISTRUTTI PER ULTIMI. LE CONCEDO DIECI SECONDI.") } }, {}, -1, Early },
				{ 520, { { SG, M::Calm, TEXT("RICREAZIONE. DURATA DELLA RICREAZIONE: DIECI SECONDI.") }, { SG, M::Calm, TEXT("ULTIMA RICREAZIONE: MAI.") } }, {}, -1, Early },
				{ 530, { { SG, M::Calm, TEXT("IL MURO E' IL MIO ALLIEVO MIGLIORE. NON PARLA. LEI PARLA.") } }, {}, 390, Honest },

				// ------------------------------------------------------------ VIA RADIO, in volo: chi parla non e' piu' il robottino
				{ 600, { { B, M::Calm, TEXT("MI SENTI? BENE. ADESSO SIAMO LONTANI DALLE LORO ORECCHIE.") }, { B, M::Calm, TEXT("SEI STATO BRAVO. SUL SERIO. E NON TE LO DICE UN ROBOTTINO.") }, { B, M::Calm, TEXT("IL ROBOTTINO LO GUIDO IO. DA LONTANO. MOLTO LONTANO.") } }, {}, 601, None },
				{ 601, {}, { { nullptr, TEXT("CHI SEI, DAVVERO?"), 610 }, { nullptr, TEXT("PERCHE' PROPRIO IO?"), 620 }, { nullptr, TEXT("COS'E' QUELL'OCCHIO NEL CIELO?"), 630 }, { nullptr, TEXT("E ADESSO?"), 640 } }, -1, None },
				{ 610, { { B, M::Calm, TEXT("B-E-P-E. IL NOME E' VERO. IL RESTO NON TE LO POSSO DIRE.") }, { B, M::Calm, TEXT("SE TE LO DICO, LO SAI. E SE LO SAI, PRIMA O POI TE LO LEGGONO IN FACCIA. FZZT.") } }, {}, 601, None },
				{ 620, { { B, M::Calm, TEXT("PERCHE' QUI CHIUNQUE SIA SVEGLIO E' DI QUALCUNO.") }, { B, M::Calm, TEXT("TU TI SEI ADDORMENTATO PRIMA. NON SEI DI NESSUNO. NON HAI IDEA DI QUANTO SIA RARO.") } }, {}, 601, None },
				{ 630, { { B, M::Calm, TEXT("...NON FISSARLO.") }, { B, M::Calm, TEXT("COMANDA QUELLI CHE HAI VISTO LA' SOTTO. DICONO CHE VEDE TUTTO. E' QUASI VERO.") }, { B, M::Calm, TEXT("CAMBIAMO DISCORSO.") } }, {}, 601, None },
				{ 640, { { B, M::Calm, TEXT("ADESSO VOLI. IL MONDO E' GRANDE, SI SPARANO DAPPERTUTTO E NESSUNO RICORDA PERCHE'. DA' UN'OCCHIATA.") }, { B, M::Calm, TEXT("IO DEVO STACCARE, PRIMA CHE MI TROVINO. IL ROBOTTINO RESTA CON TE. E' BRAVO ANCHE DA SOLO. UN PO'.") },
					{ B, M::Calm, TEXT("TI CHIAMO IO, %N%. ...E GRAZIE DI AVERMI RISPOSTO.") } }, {}, -1, Told },
			};
			return N;
		}
		const FNode* Find(int32 Id) { for (const FNode& N : Book()) { if (N.Id == Id) { return &N; } } return nullptr; }

		FView V;
		const FNode* Now = nullptr;
		int32 Line = 0, NameK = 0;
		float LineT = 0.f, T = 0.f, Wait = 0.f;
		bool bOn = false, bNear = true, bCam = false;
		TWeakObjectPtr<AActor> Friend, Stage;
		uint8 LastW = 255;
		TSet<int32> Asked;
		TSet<int32> Flags;
		FVector CamAt = FVector::ZeroVector;
		FRotator CamRot = FRotator::ZeroRotator;
		FVector2D Peek = FVector2D::ZeroVector;
		float Side = 0.f, Zoom = 1.f, SeeT = 0.f;   // da che lato e quanto vicino sta la camera del dialogo
		bool bRadio = false;
		bool Holds(ECond C)
		{
			switch (C)
			{
			case NoArm: return !S.bHand;
			case HasArm: return S.bHand;
			case NotSent: return !S.bSent;
			case IsSent: return S.bSent;
			case InCity: return S.Step == EyeAwakening::City;
			default: return true;
			}
		}
		const FLinearColor GInk[3] = { FLinearColor(0.48f, 1.f, 0.78f), FLinearColor(1.f, 0.42f, 0.3f), FLinearColor(1.f, 0.62f, 0.32f) };
		const FString GName[3] = { TEXT("SENZA NOME"), TEXT("NUMERO UNO"), TEXT("CAPO") };

		uint8 Speaker() { return Now && Now->Say.IsValidIndex(Line) ? Now->Say[Line].Who : (Friend.IsValid() ? (uint8)SG : (uint8)B); }
		FVector Face(uint8 W)
		{
			if (W != B) { if (const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Friend.Get())) { return E->GetHeadLocation(); } }
			const AEyeBepe* R = S.Bepe.Get();
			return R ? R->Head() : S.Bepe.IsValid() ? FVector::ZeroVector : CamAt + CamRot.Vector() * 200.f;
		}
		/** Da qui si vede la faccia? No se in mezzo c'e' un muro, o se la camera finisce dentro un armadio, un'auto, una cassa. */
		bool Clear(const AEyeSurvivor* P, const FVector& Fc, const FVector& From)
		{
			const FVector D = From - Fc; const float L = (float)D.Size();
			if (L < 60.f) { return false; }
			if (const AEyeVoxelWorld* Vw = AEyeVoxelWorld::Get(P)) { FIntVector V0; FVector Hp, Hn; float Hd = 0.f; if (Vw->Raycast(Fc + D / L * 30.f, D / L, L - 30.f + 18.f, V0, Hp, Hn, Hd)) { return false; } }
			if (const AActor* Pr = S.Props.Get())
			{
				TInlineComponentArray<UStaticMeshComponent*> Q(Pr);
				for (const UStaticMeshComponent* C : Q)
				{
					if (!C->IsVisible()) { continue; }
					const FBox Bx = C->Bounds.GetBox(); const float Big = (float)Bx.GetExtent().GetMax();
					if (Big < 30.f || Big > 400.f) { continue; }                       // le cose piccole sfuocano e basta; quelle enormi sono cave
					if (Bx.ExpandBy(-4.f).IsInside(Fc)) { continue; }                  // chi parla ci sta gia' dentro (una pedana, una tettoia)
					if (Bx.ExpandBy(16.f).IsInside(From) || FMath::LineBoxIntersection(Bx, Fc, From, From - Fc)) { if (EyeStory::Num(TEXT("spia"), 0.f) > 0.f) { UE_LOG(LogTemp, Display, TEXT("EyeTalk: copre %s a %s, mezzo lato %s"), C->GetStaticMesh() ? *C->GetStaticMesh()->GetName() : TEXT("-"), *Bx.GetCenter().ToCompactString(), *Bx.GetExtent().ToCompactString()); } return false; }
				}
			}
			return true;
		}
		/** Le luci di scena: una calda davanti, un filo di colore dietro, e lo sfondo fuori fuoco. */
		void Light(AEyeSurvivor* P, uint8 W, const FVector& Fc)
		{
			AActor* A = Stage.Get();
			if (!A)
			{
				A = P->GetWorld()->SpawnActor<AActor>();
				if (!A) { return; }
				Stage = A;
				USceneComponent* Rt = NewObject<USceneComponent>(A);
				A->SetRootComponent(Rt); Rt->RegisterComponent();
				for (int32 k = 0; k < 2; ++k)
				{
					USpotLightComponent* L = NewObject<USpotLightComponent>(A, k ? TEXT("Dietro") : TEXT("Davanti"));
					L->SetupAttachment(Rt);
					L->SetInnerConeAngle(16.f); L->SetOuterConeAngle(38.f); L->SetAttenuationRadius(520.f); L->SetSourceRadius(18.f);
					L->SetCastShadows(false);
					L->RegisterComponent();
				}
				UPostProcessComponent* Pp = NewObject<UPostProcessComponent>(A, TEXT("Fuoco"));
				Pp->SetupAttachment(Rt);
				Pp->bUnbound = true; Pp->Priority = 60.f;
				Pp->Settings.bOverride_DepthOfFieldFstop = Pp->Settings.bOverride_DepthOfFieldSensorWidth = Pp->Settings.bOverride_DepthOfFieldFocalDistance = true;
				Pp->Settings.DepthOfFieldFstop = 2.2f; Pp->Settings.DepthOfFieldSensorWidth = 80.f;
				Pp->RegisterComponent();
			}
			const FVector To = (Fc - CamAt).GetSafeNormal2D(), Rg(-To.Y, To.X, 0.f);
			TArray<USpotLightComponent*> Ls; A->GetComponents(Ls);
			for (USpotLightComponent* L : Ls)
			{
				const bool bBack = L->GetFName() == TEXT("Dietro");
				const FVector At = bBack ? Fc + To * 110.f - Rg * 85.f + FVector(0.f, 0.f, 75.f) : Fc - To * 130.f + Rg * 95.f + FVector(0.f, 0.f, 60.f);
				L->SetWorldLocationAndRotation(At, (Fc - At).Rotation());
				L->SetLightColor(bBack ? V.C : FLinearColor(1.f, 0.90f, 0.78f));
				L->SetIntensity((bBack ? 7000.f : (W == B ? 1500.f : 5200.f)) * V.Bars);
			}
			if (UPostProcessComponent* Pp = A->FindComponentByClass<UPostProcessComponent>()) { Pp->Settings.DepthOfFieldFocalDistance = FMath::Max(40.f, (float)FVector::Dist(CamAt, Fc)); }
		}
		void Show()
		{
			LineT = 0.f; V.Shown = 0; V.Rows.Reset(); V.bWait = false; V.RowsT = 0.f;
			AEyeBepe* R = S.Bepe.Get();
			if (Now->Say.IsValidIndex(Line))
			{
				const FSaid& Q = Now->Say[Line];
				const AEyeTerraEnemy* Fr = Cast<AEyeTerraEnemy>(Friend.Get());
				V.Who = Q.Who == B ? (bRadio ? FString(TEXT("B-E-P-E, VIA RADIO")) : FString(TEXT("B-E-P-E"))) : (Q.Who == SE ? FString(TEXT("UNITA' QUATTRO")) : (Fr && !Fr->NpcName.IsEmpty() ? Fr->NpcName : FString(TEXT("SEGUACE DELL'OCCHIO")))); V.C = GInk[Q.Who]; V.Text = FString(Q.Text).Replace(TEXT("%N%"), *Name());
				if (R && Q.Who == B) { R->Feel(Q.Mood); if (Q.Arms != EBepeArms::Idle) { R->Arms(Q.Arms, 2.6f); } if (Q.Mood == EBepeMood::Happy) { R->Hop(); } }
				return;
			}
			// le risposte: resta scritta l'ultima frase
			for (int32 k = 0; k < Now->Ask.Num(); ++k) { if (!Holds(Now->Ask[k].If)) { continue; } FRow Rw; Rw.Of = k; Rw.Tag = Now->Ask[k].Tag ? Now->Ask[k].Tag : TEXT(""); Rw.Text = Now->Ask[k].Text; Rw.bAsked = Asked.Contains(Now->Id * 10 + k); V.Rows.Add(Rw); }
			V.Pick = 0;
			while (V.Pick < V.Rows.Num() - 1 && V.Rows[V.Pick].bAsked) { ++V.Pick; }
			V.Shown = V.Text.Len();
			if (R) { R->Speak(false); }
		}
		void To(int32 Id)
		{
			if (Now && Now->Flag != None)
			{
				Flags.Add(Now->Flag);
				if (Now->Flag == Back) { S.bSent = false; } else if (Now->Flag == Sent) { S.bSent = true; }
				if (Now->Flag >= NameNone && Now->Flag <= NameBoss) { NameK = Now->Flag - NameNone; }
			}
			Now = Id >= 0 ? Find(Id) : nullptr;
			if (!Now) { Stop(); return; }
			Line = 0;
			Show();
		}
		void Choose(const AEyeSurvivor* P, int32 k)
		{
			if (!Now || !V.Rows.IsValidIndex(k)) { return; }
			k = V.Rows[k].Of;
			if (!Now->Ask.IsValidIndex(k)) { return; }
			Asked.Add(Now->Id * 10 + k);
			if (UEyeSfx* Sx = UEyeSfx::Get(P)) { Sx->Play2D(TEXT("eye_blink"), 0.5f, 1.1f); }
			To(Now->Ask[k].To);
		}
	}

	const FView& View() { return V; }
	bool On() { return bOn; }
	bool OnRadio() { return bOn && bRadio; }
	bool Did(EFlag F) { return Flags.Contains(F); }
	bool Take(EFlag F) { return Flags.Remove(F) > 0; }
	void Forget() { Stop(); Asked.Reset(); Flags.Reset(); NameK = 0; }
	const FString& Name() { return GName[FMath::Clamp(NameK, 0, 2)]; }
	void SetName(int32 K) { NameK = FMath::Clamp(K, 0, 2); }
	int32 NameIndex() { return NameK; }

	void Start(int32 Node, AActor* Other, bool bZoom)
	{
		bRadio = false; bOn = true; bNear = bZoom; bCam = false; LastW = 255; Friend = Other; T = 0.f; V = FView(); V.bNear = bZoom; Peek = FVector2D::ZeroVector; Now = nullptr;
		for (int32 F = Fight; F <= Pass; ++F) { Flags.Remove(F); }
		if (AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Other)) { E->SetPost(E->GetActorLocation(), E->GetActorRotation().Yaw, true); }
		To(Node);
	}

	void Call(int32 Node) { Start(Node, nullptr, false); bRadio = true; V.bRadio = true; V.Who = TEXT("B-E-P-E, VIA RADIO"); }

	void Stop()
	{
		if (AEyeBepe* R = S.Bepe.Get(); R && bOn) { R->AttendFree(); R->Speak(false); R->LookFree(); R->Feel(EBepeMood::Calm); }
		bOn = false; bRadio = false; Now = nullptr;
		if (AActor* A = Stage.Get()) { A->Destroy(); }
	}

	void Tick(AEyeSurvivor* P, float Dt, const FVector* CamFrom)
	{
		if (!bOn || !Now || !P) { return; }
		T += Dt; LineT += Dt; Wait -= Dt;
		V.Bars = FMath::Clamp(T * 3.f, 0.f, 1.f);
		const APlayerController* PC = Cast<APlayerController>(P->GetController());
		auto Hit = [PC](const FKey& K) { return PC && PC->WasInputKeyJustPressed(K); };
		AEyeBepe* R = S.Bepe.Get();
		const uint8 W = Speaker();
		// ---- la camera
		if (!bRadio)
		{
			const FVector Eye = CamFrom ? *CamFrom : P->GetActorLocation() + FVector(0.f, 0.f, P->GetEyeHeight()), Fc = Face(W);   // non GetEye: quella e' gia' la camera del dialogo
			if (!bCam) { bCam = true; CamAt = CamFrom ? Eye : P->GetEye(); CamRot = P->GetView(); if (CamFrom) { CamRot = (Fc - Eye).Rotation(); } }
			Peek.X = FMath::Clamp(Peek.X + S.Look.X * 0.7f, -14.f, 14.f); Peek.Y = FMath::Clamp(Peek.Y + S.Look.Y * 0.7f, -9.f, 9.f);
			Peek *= FMath::Exp(-Dt * 0.8f);
			FVector Want = Eye;
			if (bNear)
			{
				// mezzo busto di tre quarti; se dietro c'e' un muro ci si ferma prima
				FVector D = Eye - Fc; D.Z = 0.f;
				const bool bGift = W == B && S.Step == EyeAwakening::Hall && !S.bHand && !S.bSent;   // ti porge il braccio: si guarda un po' dall'alto e di lato, se no il braccio gli copre la faccia
				D = D.GetSafeNormal(1e-4, FVector::ForwardVector);
				const float Turn0 = W == B ? (bGift ? Num(TEXT("gy"), -26.f) : -9.f) : 17.f, Up = W == B ? (bGift ? Num(TEXT("gz"), 38.f) : 12.f) : 0.f;
				const float Far = FMath::Clamp((float)FVector::Dist2D(Eye, Fc) - 42.f, 74.f, W == B ? 150.f : 205.f);
				auto SpotAt = [&](float A, float K) { return Fc + FRotator(0.f, A, 0.f).RotateVector(D) * FMath::Max(74.f, Far * K) + FVector(0.f, 0.f, Up); };
				if (LastW != W) { Side = Turn0; Zoom = 1.f; SeeT = 0.f; }
				if ((SeeT -= Dt) <= 0.f)
				{
					// si resta dove si e' finche' si vede; se no il primo posto libero, prima di lato e poi piu' vicino
					SeeT = 0.3f;
					if (Zoom < 0.f || !Clear(P, Fc, SpotAt(Side, Zoom)))
					{
						bool bGot = false;
						for (float K : { 1.f, 0.78f, 0.6f }) { for (float A : { Turn0, -Turn0, Turn0 * 0.4f, -Turn0 * 0.4f, Turn0 * 1.8f, -Turn0 * 1.8f }) { if (!bGot && Clear(P, Fc, SpotAt(A, K))) { bGot = true; Side = A; Zoom = K; } } }
						static int32 Told = 0;
						if (Told++ < 12) UE_LOG(LogTemp, Display, TEXT("EyeTalk: camera coperta: chi parla %s, tu %s, distanza %.0f; lato %.0f, vicino %.2f, libero %d"), *Fc.ToCompactString(), *Eye.ToCompactString(), Far, Side, Zoom, bGot ? 1 : 0);
						if (!bGot) { Zoom = -1.f; }   // da nessuna parte: si guarda coi tuoi occhi
					}
				}
				Want = Zoom < 0.f ? Eye : SpotAt(Side, Zoom);
			}
			// le bande coprono sotto: chi parla sta al centro di quello che si vede
			const float Down = V.Rows.Num() ? 2.2f + 0.8f * V.Rows.Num() : 1.6f;
			const FVector Aim = Fc + FVector(0.f, 0.f, W == B ? -9.f : -14.f);
			const bool bCut = bNear && LastW != 255 && LastW != W;   // cambia chi parla: si taglia, non si corre
			LastW = W;
			CamAt = bCut ? Want : FMath::VInterpTo(CamAt, Want, Dt, 4.2f);
			const FRotator Sway(FMath::Sin(T * 0.7f) * 0.3f - Down, FMath::Sin(T * 0.47f) * 0.45f, 0.f), Turn = (Aim - CamAt).Rotation() + FRotator(Peek.Y, Peek.X, 0.f) + Sway;
			CamRot = bCut ? Turn : FMath::RInterpTo(CamRot, Turn, Dt, 6.f);
			Light(P, W, Fc);
			if (AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Friend.Get())) { E->FaceTo((P->GetActorLocation() - E->GetActorLocation()).Rotation().Yaw, Dt); }   // ti guarda in faccia
			P->SetSeatCam(true, CamAt, true, CamRot);
			P->SetView(CamRot.Yaw, FMath::Clamp(CamRot.Pitch, -60.f, 60.f));
		}
		if (R && !bRadio)
		{
			// guarda te quando parla con te, l'altro quando parla l'altro
			R->Look(W == B ? CamAt : Face(W));
			if (bNear) { R->Attend(W == B ? P->GetActorLocation() : Face(W)); }   // si ferma, e si gira
		}
		const bool bGo = bRadio ? Hit(EKeys::Enter) : Hit(EKeys::F) || Hit(EKeys::SpaceBar) || Hit(EKeys::Enter) || Hit(EKeys::LeftMouseButton) || S.bAny;
		if (Now->Say.IsValidIndex(Line))
		{
			const int32 L = V.Text.Len(), Was = V.Shown;
			V.Shown = FMath::Clamp(FMath::Max(V.Shown, FMath::FloorToInt(LineT * 44.f)), 0, L);
			const bool bTalking = V.Shown < L;
			if (R && !bRadio) { R->Speak(bTalking && W == B); }
			if (bRadio && bTalking && Was / 4 != V.Shown / 4) { if (UEyeSfx* Sx = UEyeSfx::Get(P)) { Sx->Play2D(TEXT("eye_blink"), 0.16f, FMath::FRandRange(0.9f, 1.25f)); } }
			if (bTalking && !bRadio && W != B && Was / 3 != V.Shown / 3) { if (UEyeSfx* Sx = UEyeSfx::Get(P)) { Sx->Play(TEXT("eye_blink"), Face(W), 0.3f, FMath::FRandRange(0.5f, 0.72f), 2600.f); } }
			V.bWait = !bTalking;
			if (bGo && T > 0.25f && bTalking) { V.Shown = L; LineT = L / 44.f; return; }
			if ((bGo && T > 0.25f) || LineT > L / 44.f + (GAuto ? 0.5f : 2.2f + L * 0.028f))
			{
				++Line;
				if (Now->Say.IsValidIndex(Line) || Now->Ask.Num()) { Show(); }
				else { To(Now->To); }
			}
			return;
		}
		if (!Now->Ask.Num()) { To(Now->To); return; }
		// ---- si sceglie
		V.RowsT += Dt;
		const int32 Num = V.Rows.Num();
		static const FKey Digit[7] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven };
		static float Held = 0.f;
		int32 Step = (Hit(EKeys::Down) || Hit(EKeys::MouseScrollDown) || Hit(EKeys::Gamepad_DPad_Down) ? 1 : 0) - (Hit(EKeys::Up) || Hit(EKeys::MouseScrollUp) || Hit(EKeys::Gamepad_DPad_Up) ? 1 : 0);
		if (!bRadio && FMath::Abs(S.Move.X) > 0.5f) { if (Held <= 0.f) { Step = S.Move.X > 0.f ? -1 : 1; Held = 0.24f; } Held -= Dt; } else { Held = 0.f; }
		if (bRadio) { Step = 0; V.Pick = -1; }
		if (Step) { V.Pick = (V.Pick + Step + Num) % Num; if (UEyeSfx* Sx = UEyeSfx::Get(P)) { Sx->Play2D(TEXT("eye_blink"), 0.25f, 1.7f); } }
		for (int32 k = 0; k < FMath::Min(Num, 7); ++k) { if (Hit(Digit[k])) { Choose(P, k); return; } }
		if (bRadio && V.RowsT > 24.f) { Choose(P, Num - 1); return; }   // hai altro da fare: va avanti lui
		if (GAuto)
		{
			if (V.RowsT < 0.7f) { return; }
			int32 k = Num - 1;
			for (int32 i = 0; i < Num; ++i) { if (V.Rows[i].bAsked || V.Rows[i].Tag == TEXT("[ATTACCA]") || Now->Ask[V.Rows[i].Of].To == 270) { continue; } if (V.Rows[i].Tag.IsEmpty() && Now->Ask[V.Rows[i].Of].To != 260) { k = i; break; } if (GPrefer.IsEmpty() || V.Rows[i].Tag == GPrefer) { k = i; break; } }
			for (int32 i = 0; i < Num && !GPrefer.IsEmpty(); ++i) { if (V.Rows[i].Tag == GPrefer) { k = i; break; } }
			for (int32 i = 0; i < Num && GWant; ++i) { if (Now->Ask[V.Rows[i].Of].To == GWant) { k = i; break; } }
			if (GWant != 270 && Now->Ask[V.Rows[k].Of].To == 270) { for (int32 i = 0; i < Num; ++i) { if (Now->Ask[V.Rows[i].Of].To == 260) { k = i; } } }
			Choose(P, k);
			return;
		}
		if (bGo && !bRadio && V.RowsT > 0.25f) { Choose(P, V.Pick); }
	}
}
