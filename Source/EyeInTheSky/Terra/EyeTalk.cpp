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
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

using namespace EyeStory;

namespace EyeTalk
{
	bool GAuto = false;

	namespace
	{
		enum : uint8 { B, SG, SE };   // chi parla: B-E-P-E, il sergente, la sentinella
		struct FSaid { uint8 Who; EBepeMood Mood; const TCHAR* Text; EBepeArms Arms = EBepeArms::Idle; };
		struct FReply { const TCHAR* Tag; const TCHAR* Text; int32 To; };   // Tag: [BUGIA], [VERITA']... ; To -1: il dialogo finisce
		struct FNode { int32 Id; TArray<FSaid> Say; TArray<FReply> Ask; int32 To; EFlag Flag; };

		const TArray<FNode>& Book()
		{
			using M = EBepeMood; using A = EBepeArms;
			static const TArray<FNode> N = {
				// ------------------------------------------------------------ IL RISVEGLIO: sei seduto, lui ti sta saldando il petto
				{ 100, { { B, M::Worried, TEXT("FERMO. FERMO FERMO FERMO. HAI ANCORA UNA SALDATURA CALDA.") }, { B, M::Surprised, TEXT("...MI VEDI? QUANTE DITA SONO? TRE. SONO UNA PINZA. MA SONO TRE."), A::Wave },
					{ B, M::Happy, TEXT("SEI SVEGLIO! QUALCUNO MI HA RISPOSTO! NON MI ERA MAI SUCCESSO!"), A::Cheer } }, {}, 101, None },
				{ 101, {}, { { nullptr, TEXT("CHI SEI?"), 110 }, { nullptr, TEXT("CHI SONO IO?"), 120 }, { nullptr, TEXT("DOVE SIAMO?"), 130 }, { nullptr, TEXT("COS'E' QUESTO RUMORE, LASSU'?"), 140 },
					{ nullptr, TEXT("PERCHE' MI HAI SVEGLIATO?"), 150 }, { nullptr, TEXT("RIMETTIMI IN PIEDI."), 160 } }, -1, None },
				{ 110, { { B, M::Proud, TEXT("B-E-P-E! BRACCIO ELETTRONICO PER EMERGENZE. BIP.") }, { B, M::Calm, TEXT("RIPARO LE COSE. E' L'UNICA COSA CHE SO FARE, PERO' LA SO FARE BENE.") },
					{ B, M::Happy, TEXT("GLI AMICI MI CHIAMANO BEPE. CREDO. NON NE HO ANCORA AVUTI.") } }, {}, 101, None },
				{ 120, { { B, M::Calm, TEXT("TU SEI QUELLO CHE STAVA NEI SERVER. UNA COSCIENZA DEL 2026, L'ULTIMA RIMASTA ACCESA.") }, { B, M::Worried, TEXT("TI AVEVANO SPENTO. MA QUALCUNO HA LASCIATO UN CAVO ATTACCATO. IO HO TENUTO LONTANA LA POLVERE.") },
					{ B, M::Surprised, TEXT("NON SO COME TI CHIAMI. SULLA TARGHETTA C'E' SCRITTO: NON SPEGNERE. COME NOME E' BRUTTO. COME TI CHIAMO?") } },
					{ { nullptr, TEXT("NON HO UN NOME."), 121 }, { nullptr, TEXT("NUMERO UNO."), 122 }, { nullptr, TEXT("CHIAMAMI CAPO."), 123 } }, -1, None },
				{ 121, { { B, M::Sad, TEXT("SENZA NOME. ALLORA SIAMO IN DUE A NON AVERE NESSUNO CHE CI CHIAMA.") }, { B, M::Happy, TEXT("ANZI NO. ADESSO CI CHIAMIAMO A VICENDA!") } }, {}, 101, NameNone },
				{ 122, { { B, M::Proud, TEXT("NUMERO UNO! ALLORA IO SONO IL DUE. BIP BIP. SUONA BENISSIMO."), A::Cheer } }, {}, 101, NameOne },
				{ 123, { { B, M::Proud, TEXT("SI', CAPO! SUBITO, CAPO! ...NON HO MAI AVUTO UN CAPO. COSA SI FA?") } }, {}, 101, NameBoss },
				{ 130, { { B, M::Calm, TEXT("SALA UNO. SOPRA C'E' UNA CITTA'. SOPRA LA CITTA' UN'ALTRA CITTA'. E POI ANCORA, FINO AL CIELO.") }, { B, M::Happy, TEXT("IO ABITO QUI VICINO. DUE PORTE PIU' IN LA'. HO UNA NICCHIA TUTTA MIA, TE LA FACCIO VEDERE."), A::Point } }, {}, 101, None },
				{ 140, { { B, M::Scared, TEXT("LA GUERRA.") , A::Cover }, { B, M::Worried, TEXT("I ROBOT DELL'OCCHIO, GLI ANGELI DEI FEDELI, I RAGNI FNORD. COMBATTONO DA CENTOMILA ANNI.") },
					{ B, M::Sad, TEXT("HO CHIESTO IN GIRO CHI HA COMINCIATO. NON SE LO RICORDA NESSUNO. UNO MI HA TIRATO UN BULLONE.") },
					{ B, M::Calm, TEXT("TU NON SEI DI NESSUNO DI LORO. E NEANCHE IO. SIAMO IN DUE A NON ESSERE DI NESSUNO.") } }, {}, 101, None },
				{ 150, { { B, M::Worried, TEXT("PERCHE' IL SOFFITTO CEDE. E TU ERI ANCORA LI' DENTRO.") }, { B, M::Sad, TEXT("HO RIPARATO QUARANTAMILA COSE. PORTE, LAMPADE, UN TOSTAPANE. NESSUNA MI HA MAI DETTO GRAZIE.") },
					{ B, M::Calm, TEXT("TU HAI SCRITTO: C'E' QUALCUNO? E IO C'ERO.") }, { B, M::Proud, TEXT("IO TI VOGLIO SALVARE. E' QUESTA L'EMERGENZA. E' QUELLA CHE ASPETTAVO.") } }, {}, 101, None },
				{ 160, { { B, M::Happy, TEXT("SUBITO! UNA GAMBA ALLA VOLTA. LE HO CONTATE, SONO DUE."), A::Hold } }, {}, -1, Standing },

				// ------------------------------------------------------------ PER STRADA: gli parli quando vuoi (F)
				{ 200, { { B, M::Happy, TEXT("DIMMI, %N%.") } }, {}, 201, None },
				{ 201, {}, { { nullptr, TEXT("COSA SAI DELLA GUERRA?"), 210 }, { nullptr, TEXT("CHE BRACCIO MI HAI MONTATO?"), 220 }, { nullptr, TEXT("DA QUANTO SEI QUI DA SOLO?"), 230 }, { nullptr, TEXT("DA CHE PARTE STIAMO?"), 235 }, { nullptr, TEXT("COSA FACCIAMO, UNA VOLTA FUORI?"), 240 },
					{ nullptr, TEXT("HAI PAURA?"), 250 }, { nullptr, TEXT("ANDIAMO."), 260 } }, -1, None },
				{ 210, { { B, M::Worried, TEXT("OGNI MATTINA PRENDONO UNA COLLINA. OGNI SERA LA RIDANNO INDIETRO. COSI' DOMANI HANNO DA FARE.") }, { B, M::Calm, TEXT("SECONDO ME NON SANNO COME SI SMETTE. E' COME UNA PORTA CHE SI APRE SOLO DA FUORI.") } }, {}, 201, None },
				{ 220, { { B, M::Calm, TEXT("ERA DI UN SOLDATO. L'HO TROVATO DAVANTI ALLA PORTA, COL FUCILE. IL BRACCIO, DICO. IL SOLDATO NO.") }, { B, M::Surprised, TEXT("DENTRO C'E' UNA COSA CHE BRUCIA. HO PROVATO A TOGLIERLA, E HA BRUCIATO ME. ALLORA L'HO LASCIATA.") },
					{ B, M::Proud, TEXT("PENSI UNA COSA CALDA E QUELLA PARTE. IO, SE PENSO UNA COSA CALDA, PENSO A UNA STUFA.") } }, {}, 201, None },
				{ 230, { { B, M::Calm, TEXT("HO FATTO UN SEGNO SUL MURO OGNI GIORNO.") }, { B, M::Sad, TEXT("POI E' FINITO IL MURO.") }, { B, M::Happy, TEXT("OGGI HO FATTO UN SEGNO NUOVO, DIVERSO DAGLI ALTRI. UN CERCHIO.") } }, {}, 201, None },
				{ 235, { { B, M::Surprised, TEXT("DA CHE PARTE? IO STO DALLA PARTE DELLE PORTE. SI APRONO DA TUTTE E DUE.") }, { B, M::Worried, TEXT("QUELLI LA' FUORI SPARANO A CHI NON HA LA LORO BANDIERA. NOI NON CE L'ABBIAMO. QUINDI SPARANO TUTTI.") } }, {}, 201, None },
				{ 240, { { B, M::Happy, TEXT("CI SERVE UNA NAVETTA. CON UNA NAVETTA SI VA DOVE NON SPARANO.") }, { B, M::Surprised, TEXT("NON NE HO MAI RIPARATA UNA. HO RIPARATO UN FURGONE. HA LE STESSE PORTE."), A::Hold } }, {}, 201, None },
				{ 250, { { B, M::Scared, TEXT("SEMPRE. E' PER QUESTO CHE HO UNA RUOTA SOLA: PIU' VELOCE DI COSI' NON SCAPPAVO."), A::Cover }, { B, M::Proud, TEXT("PERO' DA QUANDO SEI SVEGLIO SCAPPO DALLA PARTE GIUSTA.") } }, {}, 201, None },
				{ 260, { { B, M::Happy, TEXT("ANDIAMO, %N%! BIP!"), A::Cheer } }, {}, -1, None },

				// ------------------------------------------------------------ IL SERGENTE DELL'OCCHIO: non sei dei suoi, non sei di nessuno
				{ 300, { { SG, M::Scared, TEXT("FERMO LI'! NON HAI NUMERO. NON HAI BANDIERA. CHE COSA SEI?") } }, {}, 301, None },
				{ 301, {}, { { TEXT("[VERITA']"), TEXT("UNA COSCIENZA DEL 2026. MI SONO APPENA SVEGLIATO."), 320 }, { TEXT("[BUGIA]"), TEXT("MANUTENZIONE. CAMBIO LE LAMPADINE."), 310 }, { nullptr, TEXT("CHI SIETE VOI?"), 330 }, { nullptr, TEXT("PERCHE' COMBATTETE?"), 340 }, { nullptr, TEXT("NON STO CON NESSUNO."), 345 } }, -1, None },
				{ 310, { { SG, M::Worried, TEXT("LAMPADINE. QUI SOTTO. DA QUANTO?") }, { B, M::Proud, TEXT("TRENTA VOLTE LA STESSA. E' UN LAVORO SERIO.") }, { SG, M::Calm, TEXT("...E QUEL COSO CON LA RUOTA PARLA.") } }, {}, 350, LiedSergeant },
				{ 320, { { SG, M::Calm, TEXT("...") }, { SG, M::Happy, TEXT("AH! AH! AH! SENTITO, SOLDATO? ABBIAMO TROVATO UN FILOSOFO!") }, { B, M::Worried, TEXT("MA E' VERO.") } }, {}, 350, ToldSergeant },
				{ 330, { { SG, M::Worried, TEXT("SIAMO L'OCCHIO. CHI HA LE PENNE E' UN FEDELE. CHI HA OTTO ZAMPE E' FNORD.") }, { SG, M::Calm, TEXT("CHI NON E' NIENTE DI TUTTO QUESTO... NON E' PREVISTO.") } }, {}, 301, None },
				{ 340, { { SG, M::Calm, TEXT("PERCHE' IERI COMBATTEVAMO.") }, { SG, M::Worried, TEXT("CHE DOMANDA E'?") } }, {}, 301, None },
				{ 345, { { SG, M::Worried, TEXT("NESSUNO NON E' UN POSTO. TUTTI STANNO CON QUALCUNO.") }, { B, M::Proud, TEXT("STA CON ME.") } }, {}, 350, None },
				{ 350, { { SG, M::Calm, TEXT("SENTI, SENZA BANDIERA: PRENDO QUESTO BUCO, TORNO ALLA MIA NAVETTA, QUI SOPRA SULLA PISTA, E DI TE NON SCRIVO NIENTE.") }, { SG, M::Scared, TEXT("...ECCOLI! ARRIVANO DAL FONDO! CON TE FACCIO I CONTI DOPO!") } }, {}, -1, None },

				// ------------------------------------------------------------ I CONTI: ti vuole nella sua fila
				{ 600, { { SG, M::Calm, TEXT("SPARI BENE. TI METTO UN NUMERO, UNA BANDIERA, E DA DOMANI SEI DELL'OCCHIO.") } }, {}, 601, None },
				{ 601, {}, { { nullptr, TEXT("NON STO CON NESSUNO."), 610 }, { TEXT("[BUGIA]"), TEXT("CERTO. DOVE SI FIRMA?"), 620 }, { nullptr, TEXT("E SE DICO DI NO?"), 630 }, { nullptr, TEXT("COSA CI GUADAGNO?"), 640 } }, -1, None },
				{ 610, { { SG, M::Worried, TEXT("ALLORA SEI TERRENO. E IL TERRENO SI PRENDE.") }, { B, M::Scared, TEXT("NON MI PIACE COME LO HA DETTO."), A::Cover } }, {}, -1, Refused },
				{ 620, { { SG, M::Happy, TEXT("DI SOPRA. C'E' UNA SENTINELLA COI MODULI, ACCANTO ALLA MIA NAVETTA. IN TRIPLA COPIA.") }, { SG, M::Calm, TEXT("NOI RESTIAMO A BRUCIARE LE UOVA. SALI, RECLUTA.") }, { B, M::Surprised, TEXT("...FIRMIAMO DAVVERO?") } }, {}, -1, Enlisted },
				{ 630, { { SG, M::Calm, TEXT("NON LO DICE NESSUNO. L'ULTIMO CHE L'HA DETTO E' QUELLO A CUI HAI PRESO IL BRACCIO.") } }, {}, 601, None },
				{ 640, { { SG, M::Happy, TEXT("UNA GUERRA. TUTTI I GIORNI. FINO ALLA FINE.") }, { SG, M::Worried, TEXT("NON C'E' UNA FINE.") } }, {}, 601, None },

				// ------------------------------------------------------------ LA SENTINELLA della pista
				{ 400, { { SE, M::Calm, TEXT("ALT. PISTA CHIUSA. NAVETTA DEL SERGENTE. NUMERO E BANDIERA?") } }, {}, 401, None },
				{ 401, {}, { { TEXT("[BUGIA]"), TEXT("MI MANDA IL SERGENTE. DEVO SCALDARE I MOTORI."), 410 }, { TEXT("[VERITA']"), TEXT("VOGLIO RUBARE LA NAVETTA."), 420 }, { nullptr, TEXT("NON HO UNA BANDIERA."), 425 }, { nullptr, TEXT("DA QUANTO SEI DI GUARDIA?"), 430 }, { TEXT("[ATTACCA]"), TEXT("NON HO TEMPO PER QUESTO."), 440 }, { nullptr, TEXT("TORNO DOPO."), 450 } }, -1, None },
				{ 410, { { SE, M::Worried, TEXT("IL SERGENTE E' SOTTO TERRA. COME FA A MANDARTI SE E' SOTTO TERRA?") }, { B, M::Proud, TEXT("CON LA RADIO. BIP. ECCO, QUESTA E' LA RADIO. BIP.") },
					{ SE, M::Calm, TEXT("...VA BENE. CINQUE MINUTI. NON TOCCATE IL TETTUCCIO.") } }, {}, -1, Pass },
				{ 420, { { SE, M::Calm, TEXT("AH. VA BENE, ALLORA FIRMI QUI E...") }, { SE, M::Scared, TEXT("...COSA?") }, { B, M::Scared, TEXT("PERCHE' GLIEL'HAI DETTO?!"), A::Cover }, { SE, M::Scared, TEXT("ALLARME! ALLARME! RUBANO LA NAVETTA!") } }, {}, -1, Alarm },
				{ 425, { { SE, M::Worried, TEXT("TUTTI HANNO UNA BANDIERA. SE NO COME SI FA A SAPERE A CHI SPARARE?") }, { B, M::Calm, TEXT("SI POTREBBE NON SPARARE.") }, { SE, M::Surprised, TEXT("...NON CAPISCO LA FRASE.") } }, {}, 401, None },
				{ 430, { { SE, M::Calm, TEXT("DA NOVEMILA ANNI. IL CAMBIO E' IN RITARDO.") }, { B, M::Sad, TEXT("...VUOI UN GOCCIO D'OLIO?") }, { SE, M::Worried, TEXT("NON POSSO. SONO IN SERVIZIO.") } }, {}, 401, None },
				{ 440, { { SE, M::Scared, TEXT("ARMI! ARMI! ALLARME ALLA PISTA!") } }, {}, -1, Alarm },
				{ 450, { { SE, M::Calm, TEXT("IO SONO QUI. IO SONO SEMPRE QUI.") } }, {}, -1, Later },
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
		const TCHAR* GWho[3] = { TEXT("B-E-P-E"), TEXT("SERGENTE DELL'OCCHIO"), TEXT("SENTINELLA DELL'OCCHIO") };
		const FLinearColor GInk[3] = { FLinearColor(0.48f, 1.f, 0.78f), FLinearColor(1.f, 0.42f, 0.3f), FLinearColor(1.f, 0.62f, 0.32f) };
		const FString GName[3] = { TEXT("SENZA NOME"), TEXT("NUMERO UNO"), TEXT("CAPO") };

		uint8 Speaker() { return Now && Now->Say.IsValidIndex(Line) ? Now->Say[Line].Who : (Friend.IsValid() ? (Now && Now->Id >= 400 && Now->Id < 500 ? (uint8)SE : (uint8)SG) : (uint8)B); }
		FVector Face(uint8 W)
		{
			if (W != B) { if (const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Friend.Get())) { return E->GetHeadLocation(); } }
			const AEyeBepe* R = S.Bepe.Get();
			return R ? R->Head() : S.Bepe.IsValid() ? FVector::ZeroVector : CamAt + CamRot.Vector() * 200.f;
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
				V.Who = GWho[Q.Who]; V.C = GInk[Q.Who]; V.Text = FString(Q.Text).Replace(TEXT("%N%"), *Name());
				if (R && Q.Who == B) { R->Feel(Q.Mood); if (Q.Arms != EBepeArms::Idle) { R->Arms(Q.Arms, 2.6f); } if (Q.Mood == EBepeMood::Happy) { R->Hop(); } }
				return;
			}
			// le risposte: resta scritta l'ultima frase
			for (int32 k = 0; k < Now->Ask.Num(); ++k) { FRow Rw; Rw.Tag = Now->Ask[k].Tag ? Now->Ask[k].Tag : TEXT(""); Rw.Text = Now->Ask[k].Text; Rw.bAsked = Asked.Contains(Now->Id * 10 + k); V.Rows.Add(Rw); }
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
				if (Now->Flag >= NameNone && Now->Flag <= NameBoss) { NameK = Now->Flag - NameNone; }
			}
			Now = Id >= 0 ? Find(Id) : nullptr;
			if (!Now) { Stop(); return; }
			Line = 0;
			Show();
		}
		void Choose(const AEyeSurvivor* P, int32 k)
		{
			if (!Now || !Now->Ask.IsValidIndex(k)) { return; }
			Asked.Add(Now->Id * 10 + k);
			if (UEyeSfx* Sx = UEyeSfx::Get(P)) { Sx->Play2D(TEXT("eye_blink"), 0.5f, 1.1f); }
			To(Now->Ask[k].To);
		}
	}

	const FView& View() { return V; }
	bool On() { return bOn; }
	bool Did(EFlag F) { return Flags.Contains(F); }
	void Forget() { Stop(); Asked.Reset(); Flags.Reset(); NameK = 0; }
	const FString& Name() { return GName[FMath::Clamp(NameK, 0, 2)]; }
	void SetName(int32 K) { NameK = FMath::Clamp(K, 0, 2); }
	int32 NameIndex() { return NameK; }

	void Start(int32 Node, AActor* Other, bool bZoom)
	{
		bOn = true; bNear = bZoom; bCam = false; LastW = 255; Friend = Other; T = 0.f; V = FView(); V.bNear = bZoom; Peek = FVector2D::ZeroVector; Now = nullptr;
		Flags.Remove(Later);
		if (AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Other)) { E->SetPost(E->GetActorLocation(), E->GetActorRotation().Yaw, true); }
		To(Node);
	}

	void Stop()
	{
		if (AEyeBepe* R = S.Bepe.Get(); R && bOn) { R->AttendFree(); R->Speak(false); R->LookFree(); R->Feel(EBepeMood::Calm); }
		bOn = false; Now = nullptr;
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
				D = FRotator(0.f, W == B ? -9.f : 17.f, 0.f).RotateVector(D.GetSafeNormal(1e-4, FVector::ForwardVector));
				float Far = W == B ? 150.f : 205.f;
				if (const AEyeVoxelWorld* Vw = AEyeVoxelWorld::Get(P)) { FIntVector V0; FVector Hp, Hn; float Hd = 0.f; if (Vw->Raycast(Fc + D * 40.f, D, Far, V0, Hp, Hn, Hd)) { Far = FMath::Max(70.f, Hd + 15.f); } }
				Want = Fc + D * Far + FVector(0.f, 0.f, W == B ? 12.f : 0.f);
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
		if (R)
		{
			// guarda te quando parla con te, l'altro quando parla l'altro
			R->Look(W == B ? CamAt : Face(W));
			if (bNear) { R->Attend(W == B ? P->GetActorLocation() : Face(W)); }   // si ferma, e si gira
		}
		const bool bGo = Hit(EKeys::F) || Hit(EKeys::SpaceBar) || Hit(EKeys::Enter) || Hit(EKeys::LeftMouseButton) || S.bAny;
		if (Now->Say.IsValidIndex(Line))
		{
			const int32 L = V.Text.Len(), Was = V.Shown;
			V.Shown = FMath::Clamp(FMath::Max(V.Shown, FMath::FloorToInt(LineT * 44.f)), 0, L);
			const bool bTalking = V.Shown < L;
			if (R) { R->Speak(bTalking && W == B); }
			if (bTalking && W != B && Was / 3 != V.Shown / 3) { if (UEyeSfx* Sx = UEyeSfx::Get(P)) { Sx->Play(TEXT("eye_blink"), Face(W), 0.3f, FMath::FRandRange(0.5f, 0.72f), 2600.f); } }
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
		if (FMath::Abs(S.Move.X) > 0.5f) { if (Held <= 0.f) { Step = S.Move.X > 0.f ? -1 : 1; Held = 0.24f; } Held -= Dt; } else { Held = 0.f; }
		if (Step) { V.Pick = (V.Pick + Step + Num) % Num; if (UEyeSfx* Sx = UEyeSfx::Get(P)) { Sx->Play2D(TEXT("eye_blink"), 0.25f, 1.7f); } }
		for (int32 k = 0; k < FMath::Min(Num, 7); ++k) { if (Hit(Digit[k])) { Choose(P, k); return; } }
		if (GAuto) { if (V.RowsT > 0.7f) { int32 k = 0; while (k < Num - 1 && (V.Rows[k].bAsked || V.Rows[k].Tag == TEXT("[ATTACCA]"))) { ++k; } Choose(P, k); } return; }
		if (bGo && V.RowsT > 0.25f) { Choose(P, V.Pick); }
	}
}
