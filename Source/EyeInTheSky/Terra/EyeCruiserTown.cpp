// EYE IN THE SKY - (Claude delle costruzioni) Gli incrociatori che diventano citta': vedi Terra/EyeCruiserTown.h.
#include "Terra/EyeCruiserTown.h"
#include "Space/EyeGroundMap.h"
#include "Terra/EyePlanetMap.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/EyeAssets.h"
#include "Engine/StaticMesh.h"
#include "Engine/VolumeTexture.h"
#include "GameFramework/Actor.h"
#include "Async/Async.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/FileManager.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RenderingThread.h"
#include "RHICommandList.h"
#include "TextureResource.h"

namespace EyeCruiserTown
{
	/** Legge un file NAV1: quattro lettere, la lunghezza, i dati stretti. */
	bool Unpack(const FString& File, TArray<uint8>& Out)
	{
		TArray<uint8> D;
		const FString Path = FPaths::ProjectContentDir() / TEXT("Colossi") / File;
		if (!FFileHelper::LoadFileToArray(D, *Path) || D.Num() < 12 || FMemory::Memcmp(D.GetData(), "NAV1", 4) != 0) { UE_LOG(LogTemp, Error, TEXT("EyeNave: manca %s"), *Path); return false; }
		int32 N = 0;
		FMemory::Memcpy(&N, D.GetData() + 4, 4);
		if (N <= 0 || N > 64 * 1024 * 1024) { return false; }
		Out.SetNumUninitialized(N);
		return FCompression::UncompressMemory(NAME_Zlib, Out.GetData(), N, D.GetData() + 8, D.Num() - 8);
	}

	namespace
	{
		struct FRead
		{
			const TArray<uint8>& D; int32 At = 0;
			template <typename T> T Get() { T V{}; if (At + (int32)sizeof(T) <= D.Num()) { FMemory::Memcpy(&V, D.GetData() + At, sizeof(T)); } At += sizeof(T); return V; }
			FVector3f Vec() { const float X = Get<float>(), Y = Get<float>(), Z = Get<float>(); return FVector3f(X, Y, Z); }
			FQuat4f Quat() { const float X = Get<float>(), Y = Get<float>(), Z = Get<float>(), W = Get<float>(); return FQuat4f(X, Y, Z, W).GetNormalized(); }
			int32 Num() { const int32 N = Get<int32>(); return FMath::Clamp(N, 0, D.Num()); }
			FString Str() { const int32 N = Num(); FString S; for (int32 i = 0; i < N; ++i) { S.AppendChar((TCHAR)Get<uint8>()); } return S; }
		};

		bool Read(int32 Style, FShip& S)
		{
			static const TCHAR* const Files[] = { TEXT("Nave_R.eye"), TEXT("Nave_O.eye"), TEXT("Nave_V.eye") };
			TArray<uint8> D;
			if (!Unpack(Files[Style], D)) { return false; }
			FRead R{ D };
			S.Names.SetNum(R.Num());
			for (FString& N : S.Names) { N = R.Str(); }
			S.Nodes.SetNum(R.Num());
			for (FNode& N : S.Nodes) { N.Parent = R.Get<int16>(); N.bAlone = R.Get<uint8>() != 0; N.Morph = R.Get<int16>(); N.Fly = R.Get<int16>(); }
			S.Tracks.SetNum(R.Num());
			for (FTrack& T : S.Tracks)
			{
				T.First = S.Keys.Num(); T.Num = R.Num();
				for (int32 i = 0; i < T.Num; ++i)
				{
					FKey& K = S.Keys.AddDefaulted_GetRef();
					K.T = R.Get<uint16>() / 65535.f; K.P = R.Vec();
					const float X = R.Get<int16>() / 32767.f, Y = R.Get<int16>() / 32767.f, Z = R.Get<int16>() / 32767.f, W = R.Get<int16>() / 32767.f;
					K.Q = FQuat4f(X, Y, Z, W).GetNormalized(); K.S = R.Vec();
				}
			}
			S.Pieces.SetNum(R.Num());
			for (FPiece& P : S.Pieces) { P.Name = R.Get<int16>(); P.Node = R.Get<int16>(); P.Mode = R.Get<uint8>(); P.Speed = R.Get<float>(); const FVector3f T = R.Vec(); const FQuat4f Q = R.Quat(); const FVector3f Sc = R.Vec(); P.X = FTransform(FQuat(Q), FVector(T), FVector(Sc)); }
			S.Houses.SetNum(R.Num());
			for (FHouse& H : S.Houses) { H.Node = R.Get<int16>(); H.Style = R.Get<uint8>(); H.K = R.Get<int8>(); H.P = R.Vec(); H.Q = R.Quat(); H.S = R.Get<float>(); H.First = R.Get<int32>(); }
			S.Dust.SetNum(R.Num());
			for (FDust& E : S.Dust) { E.T = R.Get<float>(); E.P = FVector(R.Vec()); E.R = R.Get<float>(); E.Kind = R.Get<uint8>(); }
			S.Shakes.SetNum(R.Num());
			for (FShake& E : S.Shakes) { E.T = R.Get<float>(); E.Force = R.Get<float>(); }
			S.Lamps.SetNum(R.Num());
			for (FLamp& E : S.Lamps) { E.Node = R.Get<int16>(); E.P = FVector(R.Vec()); const FVector3f C = R.Vec(); E.Color = FLinearColor(C.X, C.Y, C.Z); E.Force = R.Get<float>(); if (!S.Nodes.IsValidIndex(E.Node)) { return false; } }
			S.Places.SetNum(R.Num());
			for (FPlace& E : S.Places) { E.Kind = (ESpot)FMath::Min<uint8>(R.Get<uint8>(), (uint8)ESpot::Door); E.P = FVector(R.Vec()); E.Yaw = R.Get<float>(); }
			if (R.At != D.Num()) { UE_LOG(LogTemp, Error, TEXT("EyeNave: %s letto male, %d su %d"), Files[Style], R.At, D.Num()); return false; }
			for (const FPiece& P : S.Pieces) { if (!S.Names.IsValidIndex(P.Name) || !S.Nodes.IsValidIndex(P.Node)) { return false; } }
			for (const FNode& N : S.Nodes) { if (!S.Tracks.IsValidIndex(N.Morph) || !S.Tracks.IsValidIndex(N.Fly) || N.Parent >= S.Nodes.Num()) { return false; } }

			// dove deve stare la nave in volo per combaciare con l'inizio della trasformazione: si gira e si sposta tutta insieme
			FVector Fa(0.0), Mo(0.0); int32 Num = 0;
			TArray<TPair<FTransform, FTransform>> Both;
			for (const FNode& N : S.Nodes)
			{
				if (N.Parent >= 0) { continue; }
				const FTransform A = S.At(N.Fly, 0.f), B = S.At(N.Morph, 0.f);
				if (A.GetScale3D().GetAbsMin() < 0.05 || B.GetScale3D().GetAbsMin() < 0.05) { continue; }
				Both.Emplace(A, B); Fa += A.GetLocation(); Mo += B.GetLocation(); ++Num;
			}
			if (!Num) { return false; }
			Fa /= Num; Mo /= Num;
			double Co = 0.0, Si = 0.0;
			auto Pair = [&](const FVector& A, const FVector& B) { Co += A.X * B.X + A.Y * B.Y; Si += A.X * B.Y - A.Y * B.X; };
			for (const auto& P : Both)
			{
				Pair(P.Key.GetLocation() - Fa, P.Value.GetLocation() - Mo);
				for (const EAxis::Type Ax : { EAxis::X, EAxis::Y, EAxis::Z }) { Pair(P.Key.GetUnitAxis(Ax) * 3000.0, P.Value.GetUnitAxis(Ax) * 3000.0); }
			}
			const FQuat Yaw(FVector::UpVector, FMath::Atan2(Si, Co));
			S.Arrive = FTransform(Yaw, Mo - Yaw.RotateVector(Fa));
			S.Heart = Fa;
			double Off = 0.0;
			for (const auto& P : Both) { Off = FMath::Max(Off, FVector::Dist((P.Key * S.Arrive).GetLocation(), P.Value.GetLocation())); }
			UE_LOG(LogTemp, Display, TEXT("EyeNave: %s: %d corpi, %d punti, %d pezzi, %d case, %d modelli; arriva da %s girata di %.0f gradi, scarto %.0f m"), Files[Style], S.Nodes.Num(), S.Keys.Num(), S.Pieces.Num(), S.Houses.Num(), S.Names.Num(), *S.Arrive.GetLocation().ToCompactString(), FMath::RadiansToDegrees(FMath::Atan2(Si, Co)), Off / 100.0);
			return true;
		}
	}

	const FShip* Get(int32 Style)
	{
		static TUniquePtr<FShip> All[3];
		static bool bTried[3] = {};
		static FCriticalSection Gate;   // lo chiedono anche i thread che fanno il mondo
		if (Style < 0 || Style > 2) { return nullptr; }
		FScopeLock Lk(&Gate);
		if (!bTried[Style])
		{
			bTried[Style] = true;
			TUniquePtr<FShip> S = MakeUnique<FShip>();
			if (Read(Style, *S)) { All[Style] = MoveTemp(S); }
		}
		return All[Style].Get();
	}

	namespace { struct FBeacon { FVector C; float R, Low; double When; }; TMap<int32, FBeacon> Lit; }
	void Beacon(int32 Id, const FVector& Center, float Radius, float Low)
	{
		if (Radius <= 0.f) { Lit.Remove(Id); } else { Lit.Add(Id, FBeacon{ Center, Radius, Low, FPlatformTime::Seconds() }); }
	}
	void Beacons(const FVector& Cam, FVector4* Two, FVector4& Low)
	{
		Two[0] = Two[1] = Low = FVector4(0.0, 0.0, 0.0, 0.0);
		double Best[2] = { 4.0e5, 4.0e5 };      // oltre i 4 km non si vedono piu'
		for (const auto& E : Lit)
		{
			if (FPlatformTime::Seconds() - E.Value.When > 2.0) { continue; }      // di una partita di prima
			const FVector D = E.Value.C - Cam;
			const double Far = FMath::Max(0.0, D.Size2D() - E.Value.R);
			const int32 k = Far < Best[0] ? 0 : (Far < Best[1] ? 1 : -1);
			if (k < 0) { continue; }
			if (k == 0) { Best[1] = Best[0]; Two[1] = Two[0]; Low.Z = Low.X; Low.W = Low.Y; }
			Best[k] = Far;
			// vicino si legge bene, poi si perde piano
			const double Force = 0.78 * (1.0 - FMath::SmoothStep(30000.0, 400000.0, Far));
			Two[k] = FVector4(D.X, D.Y, D.Z, E.Value.R);
			if (k == 0) { Low.X = E.Value.Low - Cam.Z; Low.Y = Force; } else { Low.Z = E.Value.Low - Cam.Z; Low.W = Force; }
		}
	}

	void Warm()
	{
		static bool bAsked = false;
		if (bAsked) { return; }
		bAsked = true;
		for (int32 s = 0; s < 3; ++s) { Async(EAsyncExecution::ThreadPool, [s]() { Radius(s); }); }
	}

	int32 NumSpots(int32 Style, ESpot Kind)
	{
		int32 N = 0;
		if (const FShip* S = Get(Style)) { for (const FPlace& P : S->Places) { N += P.Kind == Kind ? 1 : 0; } }
		return N;
	}

	bool CruiserSpot(const FLanded& L, ESpot Kind, int32 Index, FTransform& Out)
	{
		const FShip* S = Get(L.Style);
		if (!S) { return false; }
		for (const FPlace& P : S->Places)
		{
			if (P.Kind == Kind && Index-- == 0) { Out = FTransform(FRotator(0.f, P.Yaw, 0.f), P.P) * L.Where(); return true; }
		}
		return false;
	}

	bool HouseAt(const FLanded& L, int32 Index, FTransform& Out, int32& K)
	{
		const FShip* S = Get(L.Style);
		if (!S || !S->Houses.IsValidIndex(Index)) { return false; }
		TArray<FTransform> P;
		S->Pose(0.f, 1.f, 1.f, P);
		const FHouse& H = S->Houses[Index];
		Out = FTransform(FQuat(H.Q), FVector(H.P), FVector(H.S));
		for (int32 n = H.Node; n >= 0; n = S->Nodes[n].Parent) { Out = Out * P[n]; }
		Out = Out * L.Where();
		K = H.K;
		return true;
	}

	FTransform FShip::At(int32 Track, float T) const
	{
		const FTrack& R = Tracks[Track];
		const FKey* K = Keys.GetData() + R.First;
		int32 Lo = 0, Hi = R.Num - 1;
		if (Hi <= 0 || T <= K[0].T) { return FTransform(FQuat(K[0].Q), FVector(K[0].P), FVector(K[0].S)); }
		if (T >= K[Hi].T) { return FTransform(FQuat(K[Hi].Q), FVector(K[Hi].P), FVector(K[Hi].S)); }
		while (Hi - Lo > 1) { const int32 M = (Lo + Hi) / 2; (K[M].T <= T ? Lo : Hi) = M; }
		const float U = (T - K[Lo].T) / FMath::Max(1e-6f, K[Hi].T - K[Lo].T);
		return FTransform(FQuat(FQuat4f::FastLerp(K[Lo].Q, K[Hi].Q, U).GetNormalized()), FVector(FMath::Lerp(K[Lo].P, K[Hi].P, U)), FVector(FMath::Lerp(K[Lo].S, K[Hi].S, U)));
	}

	void FShip::Pose(float Phase, float T, float W, TArray<FTransform>& Out, bool bArrive) const
	{
		Out.SetNumUninitialized(Nodes.Num());
		for (int32 i = 0; i < Nodes.Num(); ++i)
		{
			const FNode& N = Nodes[i];
			if (W >= 1.f) { Out[i] = At(N.Morph, T); continue; }
			FTransform A = At(N.Fly, Phase);
			if (W <= 0.f) { Out[i] = bArrive && N.Parent < 0 ? A * Arrive : A; continue; }
			if (N.Parent < 0) { A = A * Arrive; }   // la trasformazione e' scritta rispetto al posto dove atterra
			const FTransform B = At(N.Morph, T);
			Out[i] = FTransform(FQuat::Slerp(A.GetRotation(), B.GetRotation(), W), FMath::Lerp(A.GetLocation(), B.GetLocation(), (double)W), FMath::Lerp(A.GetScale3D(), B.GetScale3D(), (double)W));
		}
	}

	void Land(AEyeVoxelWorld* W, const FLanded& S)
	{
		TArray<FLanded> L;
		GetLanded(L);
		if (L.Contains(S)) { return; }
		// al posto di quella che c'era li' (la stessa nave che si apre, o che riparte e lascia l'impronta)
		L.RemoveAll([&](const FLanded& E) { return E.O == S.O || (EyeTerra::PlanetAt(E.O.X) == EyeTerra::PlanetAt(S.O.X) && !E.bHull && FVector::Dist2D(FVector(E.O), FVector(S.O)) < Radius(S.Style)); });
		while (L.Num() > 11) { const int32 Old = L.IndexOfByPredicate([](const FLanded& E) { return !E.bHull; }); if (Old == INDEX_NONE) { break; } L.RemoveAt(Old); }   // le impronte piu' vecchie si richiudono
		L.Add(S);
		SetLanded(L);
		EyeGroundMap::Forget();
		EyePlanetMap::Forget();
		if (W) { W->RenewArea(FVector(S.O) * EyeTerra::VoxelSize, RedoRadius(S.Style) * EyeTerra::VoxelSize); }
	}

	// ------------------------------------------------------------------
	// La nave da vedere
	// ------------------------------------------------------------------
	bool FRig::Start(AActor* Owner, USceneComponent* InRoot, int32 InStyle)
	{
		Clear();
		Ship = Get(InStyle); Style = InStyle; Root = InRoot;
		if (!Ship || !Owner || !InRoot) { Ship = nullptr; return false; }
		const int32 N = Ship->Nodes.Num();
		Bodies.SetNum(N); Seen.Init(true, N);
		Ship->Pose(0.f, 0.f, 0.f, Now);
		Was.Reset();
		for (int32 i = 0; i < N; ++i)
		{
			if (Ship->Nodes[i].bAlone) { continue; }
			USceneComponent* C = NewObject<USceneComponent>(Owner);
			C->SetMobility(EComponentMobility::Movable);
			const int32 P = Ship->Nodes[i].Parent;
			C->SetupAttachment(P >= 0 && Bodies[P].IsValid() ? Bodies[P].Get() : InRoot);   // chi porta viene sempre prima di chi e' portato
			C->SetRelativeTransform(Now[i]);   // subito: quelli che in volo stanno fermi (porte, piedi) poi non si riscrivono piu'
			C->RegisterComponent();
			Bodies[i] = C; ++Made;
		}
		// i pezzi uguali dello stesso corpo stanno in un mucchio solo
		TMap<uint64, int32> Find;
		for (const FPiece& P : Ship->Pieces)
		{
			int32 Host = P.Node;
			while (Host >= 0 && Ship->Nodes[Host].bAlone) { Host = Ship->Nodes[Host].Parent; }
			if (Host < 0) { continue; }
			const bool bOwn = Ship->Nodes[P.Node].bAlone, bMirror = P.X.GetDeterminant() < 0.f;
			const uint64 Key = (uint64)Host << 32 | (uint64)P.Name << 2 | (bMirror ? 2 : 0) | (bOwn ? 1 : 0);
			int32* At = Find.Find(Key);
			if (!At) { At = &Find.Add(Key, Groups.Num()); FGroup& G = Groups.AddDefaulted_GetRef(); G.Host = Host; G.Name = P.Name; G.bMirror = bMirror; G.bMoves = bOwn; }
			Groups[*At].X.Add(P.X); Groups[*At].Own.Add(bOwn ? P.Node : -1);
		}
		return true;
	}

	/** Il corpo piccolo rispetto al corpo grande che lo porta. */
	FTransform FRig::Alone(int32 Node, int32 Host) const
	{
		FTransform X = Now[Node];
		for (int32 P = Ship->Nodes[Node].Parent; P >= 0 && P != Host; P = Ship->Nodes[P].Parent) { X = X * Now[P]; }
		return X;
	}

	void FRig::Push(FGroup& G, bool bAll)
	{
		UInstancedStaticMeshComponent* C = Cast<UInstancedStaticMeshComponent>(G.C.Get());
		if (!C) { return; }
		const FTransform Flip(FQuat::Identity, FVector::ZeroVector, FVector(1.0, -1.0, 1.0));
		TArray<FTransform> X;
		X.Reserve(G.X.Num());
		for (int32 i = 0; i < G.X.Num(); ++i)
		{
			FMatrix M = G.X[i].ToMatrixWithScale();
			if (G.Own[i] >= 0) { M = M * Alone(G.Own[i], G.Host).ToMatrixWithScale(); }
			if (G.bMirror) { M = M * Flip.ToMatrixWithScale(); }   // il mucchio e' specchiato tutto intero: il motore sceglie il verso delle facce per componente
			X.Add(FTransform(M));
		}
		for (const int32 i : G.Torn) { X[i].SetScale3D(FVector(0.0001)); }   // quelle bucate sono un pezzo a parte
		if (bAll) { C->AddInstances(X, false, false); } else { C->BatchUpdateInstancesTransforms(0, X, false, true, true); }
	}

	bool FRig::Step(double MaxSeconds)
	{
		if (!Ship || !Root.IsValid()) { return false; }
		const double T0 = FPlatformTime::Seconds();
		AActor* Owner = Root->GetOwner();
		while (NextGroup < Groups.Num())
		{
			FGroup& G = Groups[NextGroup++];
			const FString& Name = Ship->Names[G.Name];
			UStaticMesh* SM = EyeAssets::CloseBody(*Name);
			USceneComponent* Host = Bodies[G.Host].Get();
			if (!SM) { UE_LOG(LogTemp, Warning, TEXT("EyeNave: manca il modello SM_%s"), *Name); continue; }
			if (!Host) { continue; }
			const bool bOne = G.X.Num() == 1 && !G.bMoves, bTown = Name.StartsWith(TEXT("TC_"));
			UStaticMeshComponent* C = bOne ? NewObject<UStaticMeshComponent>(Owner) : NewObject<UInstancedStaticMeshComponent>(Owner);
			C->SetMobility(EComponentMobility::Movable);
			C->SetupAttachment(Host);
			C->SetStaticMesh(SM);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(!bTown);                      // da lontano le case la prendono dallo scafo; da vicino, a terra, ci pensa la veste delle citta'
			C->SetAffectDynamicIndirectLighting(!bTown);
			C->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Rigid;
			if (bOne) { C->SetRelativeTransform(G.X[0]); } else if (G.bMirror) { C->SetRelativeScale3D(FVector(1.0, -1.0, 1.0)); }
			if (Name.Contains(TEXT("dentro_"))) { C->SetCullDistance(9000.f + (float)SM->GetBounds().SphereRadius); C->SetAffectDistanceFieldLighting(false); }   // gli interni si disegnano solo da vicino
			C->SetVisibility(bShown && Seen[G.Host]);
			C->RegisterComponent();
			G.C = C; ++Made;
			if (!bOne) { Push(G, true); }
			if (FPlatformTime::Seconds() - T0 > MaxSeconds) { break; }
		}
		if (NextGroup >= Groups.Num() && Lamps.Num() == 0)
		{
			for (const FLamp& E : Ship->Lamps)      // le luci degli interni: senza ombre, e spente da lontano
			{
				int32 Host = E.Node;
				while (Host >= 0 && Ship->Nodes[Host].bAlone) { Host = Ship->Nodes[Host].Parent; }
				UPointLightComponent* L = Host >= 0 && Bodies[Host].IsValid() ? NewObject<UPointLightComponent>(Owner) : nullptr;
				if (!L) { continue; }
				L->SetMobility(EComponentMobility::Movable);
				L->SetupAttachment(Bodies[Host].Get());
				L->SetRelativeLocation(E.P);
				L->SetAttenuationRadius(FMath::Clamp(FMath::Sqrt(E.Force) * 22.f, 1200.f, 6000.f));
				L->SetIntensityUnits(ELightUnits::Lumens);
				L->SetIntensity(E.Force * 2.5f);
				L->SetLightColor(E.Color);
				L->SetCastShadows(false);
				L->SetSourceRadius(60.f);
				L->MaxDrawDistance = 14000.f; L->MaxDistanceFadeRange = 3000.f;
				L->SetVisibility(bLampsOn);
				L->RegisterComponent();
				Lamps.Add(L); ++Made;
			}
		}
		return IsReady();
	}

	void FRig::Pose(const FTransform& X, float Phase, float T, float W, bool bArrive)
	{
		USceneComponent* R = Root.Get();
		if (!Ship || !R) { return; }
		Swap(Now, Was);
		Ship->Pose(Phase, T, W, Now, bArrive);
		const bool bFirst = Was.Num() != Now.Num();
		TArray<int32, TInlineAllocator<16>> Flip;
		for (int32 i = 0; i < Now.Num(); ++i)
		{
			USceneComponent* C = Bodies[i].Get();
			if (!C) { continue; }
			const bool bSee = Now[i].GetScale3D().GetAbsMax() > 0.012;
			if (bSee != Seen[i]) { Seen[i] = bSee; Flip.Add(i); }
			if (!bFirst && Now[i].Equals(Was[i], 0.001)) { continue; }
			// si scrivono tutti, poi si muove la radice una volta sola: se no ogni pezzo si sposterebbe due volte
			C->SetRelativeLocation_Direct(Now[i].GetLocation());
			C->SetRelativeRotation_Direct(Now[i].GetRotation().Rotator());
			C->SetRelativeScale3D_Direct(Now[i].GetScale3D());
		}
		R->SetRelativeLocation_Direct(R->GetAttachParent() ? R->GetRelativeLocation() : X.GetLocation());
		if (R->GetAttachParent()) { R->SetWorldTransform(X); }
		else { R->SetRelativeRotation_Direct(X.Rotator()); R->SetRelativeScale3D_Direct(X.GetScale3D()); }
		R->UpdateComponentToWorld();
		// le luci degli interni si accendono quando e' aperta: in volo passerebbero attraverso lo scafo
		const bool bLamps = bShown && W >= 1.f && T > 0.92f;
		if (bLamps != bLampsOn) { bLampsOn = bLamps; for (const TWeakObjectPtr<UPointLightComponent>& L : Lamps) { if (L.IsValid()) { L->SetVisibility(bLampsOn); } } }
		for (FGroup& G : Groups)
		{
			if (!G.bMoves || !G.C.IsValid() || !Seen[G.Host]) { continue; }
			bool bMoved = bFirst;
			for (int32 i = 0; i < G.Own.Num() && !bMoved; ++i) { bMoved = !Now[G.Own[i]].Equals(Was[G.Own[i]], 0.001); }
			if (bMoved) { Push(G, false); }
		}
		for (const int32 i : Flip) { if (USceneComponent* C = Bodies[i].Get()) { for (const FGroup& G : Groups) { if (G.Host == i && G.C.IsValid()) { G.C->SetVisibility(bShown && Seen[i]); } } } }
	}

	// ------------------------------------------------------------------
	// I buchi: dove il mondo ha perso un blocco della nave, li' il modello non si disegna piu' (M_CorpoRiccoScavo) e si vedono i blocchi sotto
	// ------------------------------------------------------------------
	void FRig::Bite(AEyeVoxelWorld* W, const FLanded& L)
	{
		using namespace EyeTerra;
		if (!Ship || !IsReady() || !W || !L.bHull) { return; }
		if (!(Site == L)) { Site = L; Heal(); }
		const int32 R = FMath::CeilToInt(FMath::Max(Radius(L.Style), Reach(L.Style)));
		if (Bites.Num() == 0)
		{
			const FIntPoint Lo(FloorDiv(L.O.X - R, ChunkSize), FloorDiv(L.O.Y - R, ChunkSize)), Hi(FloorDiv(L.O.X + R, ChunkSize), FloorDiv(L.O.Y + R, ChunkSize));
			W->NewScars(Lo, Hi, Told, Bites);
			Lost += Bites.Num();
			if (Bites.Num() == 0) { return; }
		}
		if (Boxes.Num() == 0)
		{
			// dove sta ogni copia, rispetto alla nave aperta (una volta sola)
			TArray<FTransform> P;
			Ship->Pose(0.f, 1.f, 1.f, P);
			for (int32 g = 0; g < Groups.Num(); ++g)
			{
				const FGroup& G = Groups[g];
				if (!G.C.IsValid() || !G.C->GetStaticMesh()) { continue; }
				const FBox B = G.C->GetStaticMesh()->GetBoundingBox();
				for (int32 i = 0; i < G.X.Num(); ++i)
				{
					FMatrix M = G.X[i].ToMatrixWithScale();
					for (int32 n = G.Own[i] >= 0 ? G.Own[i] : G.Host; n >= 0; n = Ship->Nodes[n].Parent) { M = M * P[n].ToMatrixWithScale(); }
					if (FMath::Abs(M.Determinant()) < 1e-6) { continue; }
					FCopy& C = Boxes.AddDefaulted_GetRef();
					C.Group = g; C.Item = i; C.M = M; C.Box = B.TransformBy(M).ExpandBy(35.0);
				}
			}
		}
		const FMatrix Home = L.Where().ToInverseMatrixWithScale();
		TSet<int32> Hit;
		for (int32 n = FMath::Min(Bites.Num(), 160); n > 0; --n)
		{
			const FVector At = Home.TransformPosition((FVector(Bites.Pop(EAllowShrinking::No)) + 0.5) * VoxelSize);
			for (int32 c = 0; c < Boxes.Num(); ++c) { if (Boxes[c].Box.IsInsideOrOn(At)) { Boxes[c].Holes.Add(At); Hit.Add(c); } }
		}
		for (const int32 c : Hit) { Carve(Boxes[c]); }
	}

	void FRig::Carve(FCopy& Q)
	{
		FGroup& G = Groups[Q.Group];
		UStaticMeshComponent* From = G.C.Get();
		UStaticMesh* SM = From ? From->GetStaticMesh().Get() : nullptr;
		if (!SM) { Q.Holes.Reset(); return; }
		const FMatrix Inv = Q.M.Inverse();
		if (!Q.C.IsValid())
		{
			// la copia bucata diventa un pezzo suo, con la sua mappa dei cubetti tolti
			const FBox B = SM->GetBoundingBox();
			const FVector Sc = Q.M.GetScaleVector();
			Q.Res = (float)(50.0 / FMath::Max(0.05, Sc.GetMax()));
			for (;;)
			{
				Q.Lo = FIntVector(FMath::FloorToInt(B.Min.X / Q.Res) - 1, FMath::FloorToInt(B.Min.Y / Q.Res) - 1, FMath::FloorToInt(B.Min.Z / Q.Res) - 1);
				Q.Dim = FIntVector(FMath::CeilToInt(B.Max.X / Q.Res), FMath::CeilToInt(B.Max.Y / Q.Res), FMath::CeilToInt(B.Max.Z / Q.Res)) + FIntVector(1) - Q.Lo;
				if (Q.Dim.GetMax() <= 400 && (int64)Q.Dim.X * Q.Dim.Y * Q.Dim.Z <= 6000000) { break; }
				Q.Res *= 1.3f;
			}
			Q.Gone.SetNumZeroed(Q.Dim.X * Q.Dim.Y * Q.Dim.Z);
			UStaticMeshComponent* C = From;
			if (Cast<UInstancedStaticMeshComponent>(From) || G.X.Num() > 1)
			{
				USceneComponent* Host = Bodies[G.Host].Get();
				if (!Host) { return; }
				C = NewObject<UStaticMeshComponent>(Host->GetOwner());
				C->SetMobility(EComponentMobility::Movable);
				C->SetupAttachment(Host);
				C->SetStaticMesh(SM);
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetCastShadow(From->CastShadow);
				C->SetAffectDynamicIndirectLighting(false);
				FMatrix M = G.X[Q.Item].ToMatrixWithScale();
				if (G.Own[Q.Item] >= 0) { M = M * Alone(G.Own[Q.Item], G.Host).ToMatrixWithScale(); }
				C->SetRelativeTransform(FTransform(M));
				C->RegisterComponent();
				if (UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(From))
				{
					FTransform Off; I->GetInstanceTransform(Q.Item, Off);
					Off.SetScale3D(FVector(0.0001)); I->UpdateInstanceTransform(Q.Item, Off, false, true, true);
				}
				G.Torn.Add(Q.Item); Extra.Add(C); ++Made;
			}
			Q.C = C;
		}
		bool bNew = false;
		for (const FVector& At : Q.Holes)
		{
			// i cubetti del pezzo che stanno (quasi) dentro quel blocco del mondo: la pelle sporge un filo dai suoi blocchi
			const FVector C = Inv.TransformPosition(At) / Q.Res;
			for (int32 z = -1; z <= 1; ++z) for (int32 y = -1; y <= 1; ++y) for (int32 x = -1; x <= 1; ++x)
			{
				const FIntVector V(FMath::FloorToInt(C.X) + x, FMath::FloorToInt(C.Y) + y, FMath::FloorToInt(C.Z) + z), K = V - Q.Lo;
				if (K.X < 0 || K.Y < 0 || K.Z < 0 || K.X >= Q.Dim.X || K.Y >= Q.Dim.Y || K.Z >= Q.Dim.Z) { continue; }
				const FVector D = (FVector(Q.M.TransformPosition((FVector(V) + 0.5) * Q.Res)) - At).GetAbs();
				if (D.GetMax() > 25.0 + 14.0) { continue; }
				uint8& G8 = Q.Gone[K.X + Q.Dim.X * (K.Y + Q.Dim.Y * K.Z)];
				bNew |= G8 == 0; G8 = 255;
			}
		}
		Q.Holes.Reset();
		if (!bNew) { return; }
		if (UVolumeTexture* T = Q.Tex.Get())
		{
			if (FTextureResource* R = T->GetResource())
			{
				ENQUEUE_RENDER_COMMAND(EyeShipHoles)([R, D = Q.Gone, Dim = Q.Dim](FRHICommandListImmediate& Cmd)
				{
					if (R->TextureRHI.IsValid()) { Cmd.UpdateTexture3D(R->TextureRHI, 0, FUpdateTextureRegion3D(0, 0, 0, 0, 0, 0, Dim.X, Dim.Y, Dim.Z), Dim.X, Dim.X * Dim.Y, D.GetData()); }
				});
			}
			return;
		}
		UVolumeTexture* T = UVolumeTexture::CreateTransient(Q.Dim.X, Q.Dim.Y, Q.Dim.Z, PF_G8);
		UMaterialInterface* Mat = EyeAssets::Material(TEXT("M_CorpoRiccoScavo"));
		if (!Mat) { Mat = EyeAssets::Material(TEXT("M_CorpoScavo")); }
		UMaterialInstanceDynamic* M = T && Mat ? UMaterialInstanceDynamic::Create(Mat, Q.C.Get()) : nullptr;
		if (!M) { return; }
		T->SRGB = false; T->Filter = TF_Bilinear; T->AddressMode = TA_Clamp; T->NeverStream = true;
		FTexture2DMipMap& Mip = T->GetPlatformData()->Mips[0];
		if (void* To = Mip.BulkData.Lock(LOCK_READ_WRITE)) { FMemory::Memcpy(To, Q.Gone.GetData(), FMath::Min<int64>(Q.Gone.Num(), Mip.BulkData.GetBulkDataSize())); }
		Mip.BulkData.Unlock();
		T->UpdateResource();
		Q.Tex = T;
		M->SetTextureParameterValue(TEXT("Tolti"), T);
		M->SetVectorParameterValue(TEXT("Angolo"), FLinearColor(Q.Lo.X, Q.Lo.Y, Q.Lo.Z, Q.Res));
		M->SetVectorParameterValue(TEXT("Quanti"), FLinearColor(Q.Dim.X, Q.Dim.Y, Q.Dim.Z, 1.f));
		for (int32 i = 0; i < Q.C->GetNumMaterials(); ++i) { Q.C->SetMaterial(i, M); }
		++Torn;
	}

	/** Riparata: i pezzi tornano interi (quando riparte, o atterra altrove). */
	void FRig::Heal()
	{
		for (const TWeakObjectPtr<UStaticMeshComponent>& C : Extra) { if (C.IsValid()) { C->DestroyComponent(); --Made; } }
		Extra.Reset();
		for (FCopy& Q : Boxes) { if (Q.C.IsValid() && Q.C == Groups[Q.Group].C) { Q.C->EmptyOverrideMaterials(); } }
		for (FGroup& G : Groups) { if (G.Torn.Num()) { G.Torn.Reset(); Push(G, false); } }
		Boxes.Reset(); Bites.Reset(); Told.Reset(); Torn = 0;
	}

	void FRig::Show(bool bOn)
	{
		if (bShown == bOn) { return; }
		bShown = bOn;
		for (const FGroup& G : Groups) { if (G.C.IsValid()) { G.C->SetVisibility(bShown && Seen[G.Host]); } }
		for (const TWeakObjectPtr<UStaticMeshComponent>& C : Extra) { if (C.IsValid()) { C->SetVisibility(bShown); } }
		if (!bShown && bLampsOn) { bLampsOn = false; for (const TWeakObjectPtr<UPointLightComponent>& L : Lamps) { if (L.IsValid()) { L->SetVisibility(false); } } }
	}

	void FRig::Clear()
	{
		for (const TWeakObjectPtr<UStaticMeshComponent>& C : Extra) { if (C.IsValid()) { C->DestroyComponent(); } }
		for (const TWeakObjectPtr<UPointLightComponent>& L : Lamps) { if (L.IsValid()) { L->DestroyComponent(); } }
		Lamps.Reset(); bLampsOn = false;
		Extra.Reset(); Boxes.Reset(); Bites.Reset(); Told.Reset(); Torn = 0;
		for (const FGroup& G : Groups) { if (UStaticMeshComponent* C = G.C.Get()) { C->DestroyComponent(); } }
		for (int32 i = Bodies.Num() - 1; i >= 0; --i) { if (USceneComponent* C = Bodies[i].Get()) { C->DestroyComponent(); } }
		Groups.Reset(); Bodies.Reset(); Now.Reset(); Was.Reset(); Seen.Reset();
		NextGroup = Made = 0; Ship = nullptr;
	}
}
