// EYE IN THE SKY - (Claude di Manu) LE COSE SOTTILI: rami, tronchi, cavi, ferri, ringhiere, foglie. Si include dentro EyeVoxelWorld.cpp.
//
// Una fila di blocchi larga uno non si puo' lisciare: gli alberi e i cavi restavano scalette. Qui la fila diventa uno scheletro (il
// centro di ogni blocco, spostato verso la media dei vicini) e lo scheletro si riveste di tubi tondi che si assottigliano in punta; ogni
// blocco di foglie diventa un mazzetto di foglie vere. Sotto restano i blocchi: si rompono uno per uno come prima.
struct FThinShapes
{
	static constexpr int32 R = FSkin::Pad;
	enum : uint8 { None, Wood, Wire, Rod, Handrail, Leaf, Canvas, Bulb };
	const FSkin& K;
	TArray<uint8>& P;
	FEyeVoxMeshData& M;
	FIntPoint Key;
	int32 Section;
	double ZOff;
	bool bFine;

	static uint8 KindOf(uint8 T)
	{
		if (T == 255) { return None; }
		switch (T & 0x7F)
		{
		case Bark: case Bone: case BoneRib: case Coral: case FleshDark: case PaleCap: case Pipe:
		case WebDense: case CarvedMarble: case CarvedGold: case CarvedStone: case CarvedIron: case CarvedBone: return Wood;
		case Cable: case Web: return Wire;
		case Rebar: return Rod;
		case Rail: return Handrail;
		case LeafDark: case LeafGold: return Leaf;
		case Cloth: case Carpet: case Sofa: return Canvas;
		case Lamp: return Bulb;
		default: return None;
		}
	}
	uint8 T(const FIntVector& C) const { return !Inside(C, R) ? (uint8)0 : K.Type[K.C(C.X, C.Y, C.Z)]; }
	bool Same(const FIntVector& C, uint8 Me) const { const uint8 O = T(C); return O != 255 && ((O & 0x7F) == (Me & 0x7F) || (IsCarved(O) && IsCarved(Me))); }
	/** Quello che regge la forma: per rami e tronchi conta solo il legno; per il resto ogni blocco pieno (se no si bucano i muri di due materiali). */
	bool Holds(const FIntVector& C, uint8 Me) const { const uint8 B = Me & 0x7F, O = T(C); return (B == Bark || B == Coral || B == WebDense) ? Same(C, Me) : (O != 0 && KindOf(O) != Leaf && KindOf(O) != Wire && KindOf(O) != Handrail); }
	static bool Inside(const FIntVector& C, int32 Pad) { return C.X >= -Pad && C.Y >= -Pad && C.Z >= -Pad && C.X < ChunkSize + Pad && C.Y < ChunkSize + Pad && C.Z < ChunkSize + Pad; }
	uint32 Rnd(const FIntVector& C, uint32 S) const
	{
		uint32 H = (uint32(Key.X) * 32u + uint32(C.X)) * 73856093u ^ (uint32(Key.Y) * 32u + uint32(C.Y)) * 19349663u ^ uint32(Section * ChunkSize + C.Z) * 83492791u ^ S * 2654435761u;
		H ^= H >> 16; H *= 0x7feb352du; H ^= H >> 15; return H;
	}
	float Rnd01(const FIntVector& C, uint32 S) const { return (Rnd(C, S) & 0xFFFF) / 65535.f; }

	struct FNode { FVector At; float Rad; bool bThin; };
	TMap<int32, FNode> Nodes;
	int32 Id(const FIntVector& C) const { return K.C(C.X, C.Y, C.Z); }

	/** Il nodo di un blocco (bordo di uno compreso): dove passa lo scheletro e quanto e' grosso. */
	const FNode& Node(const FIntVector& C)
	{
		if (const FNode* N = Nodes.Find(Id(C))) { return *N; }
		const uint8 Me = T(C), Kd = KindOf(Me);
		FVector S = FVector::ZeroVector;
		double Wt = 0.0;
		int32 N = 0, Full = 0;
		for (int32 z = -2; z <= 2; ++z) for (int32 y = -2; y <= 2; ++y) for (int32 x = -2; x <= 2; ++x)
		{
			if (Kd == Wood && Holds(C + FIntVector(x, y, z), Me)) { ++Full; }
			if (!Same(C + FIntVector(x, y, z), Me)) { continue; }
			++N;
			const double W = 1.0 / (1.0 + 0.45 * (x * x + y * y + z * z));
			S += FVector(x, y, z) * W; Wt += W;
		}
		FNode O;
		O.bThin = Kd != Wood || (N <= 13 && Full <= 16);
		O.At = (FVector(C.X, C.Y, C.Z) + FVector(0.5) + (O.bThin ? S / Wt : FVector::ZeroVector)) * (double)VoxelSize;
		const uint8 B = Me & 0x7F;
		O.Rad = B == WebDense ? FMath::Min(4.f + N * 0.55f, 10.f) : B == Web ? 2.2f : Kd == Wire ? 4.f : (Kd == Rod ? 3.f : FMath::Clamp(50.f * FMath::Sqrt(N / 5.f / PI) * 0.86f, 13.f, 46.f) * (0.9f + 0.2f * Rnd01(C, 7)));
		return Nodes.Add(Id(C), O);
	}
	/** Una tenda: stoffa tesa, con l'aria sopra e sotto (o un palo). Tappeti e divani restano blocchi. */
	bool Tent(const FIntVector& C) const
	{
		const uint8 Me = T(C);
		if (Me == 0 || KindOf(Me) != Canvas || T(C + FIntVector(0, 0, 1)) != 0) { return false; }
		const uint8 U = T(C - FIntVector(0, 0, 1)), Ku = KindOf(U);
		return U == 0 || Ku == Wood || Ku == Rod || Ku == Wire || (U & 0x7F) == Lamp;
	}
	/** Una lampada da sola (non una fila e non murata): diventa una lanterna. */
	bool Alone(const FIntVector& C) const
	{
		int32 Air = 0;
		for (int32 k = 0; k < 6; ++k)
		{
			const uint8 O = T(C + FIntVector(k == 0 ? 1 : k == 1 ? -1 : 0, k == 2 ? 1 : k == 3 ? -1 : 0, k == 4 ? 1 : k == 5 ? -1 : 0));
			if (O != 255 && (O & 0x7F) == Lamp && O != 0) { return false; }
			Air += O == 0 ? 1 : 0;
		}
		return Air >= 4;
	}
	bool Thin(const FIntVector& C) { const uint8 Kd = KindOf(T(C)); if (Kd == Canvas) { return Tent(C); } if (Kd == Bulb) { return Alone(C); } return Kd != None && (Kd != Wood || Node(C).bThin); }

	/** I vicini a cui il blocco e' attaccato (di spigolo solo se non c'e' una strada per le facce). */
	void Links(const FIntVector& C, TArray<FIntVector, TInlineAllocator<12>>& Out) const
	{
		const uint8 Me = T(C);
		for (int32 z = -1; z <= 1; ++z) for (int32 y = -1; y <= 1; ++y) for (int32 x = -1; x <= 1; ++x)
		{
			const int32 L = FMath::Abs(x) + FMath::Abs(y) + FMath::Abs(z);
			if (L == 0 || !Same(C + FIntVector(x, y, z), Me)) { continue; }
			if (L > 1 && ((x && Same(C + FIntVector(x, 0, 0), Me)) || (y && Same(C + FIntVector(0, y, 0), Me)) || (z && Same(C + FIntVector(0, 0, z), Me)))) { continue; }
			if (L == 3 && (Same(C + FIntVector(x, y, 0), Me) || Same(C + FIntVector(x, 0, z), Me) || Same(C + FIntVector(0, y, z), Me))) { continue; }
			Out.Add(C + FIntVector(x, y, z));
		}
	}

	/** Un tubo da A a B; TA e TB dicono come sono girati gli anelli ai due capi (cosi' i pezzi vicini combaciano). */
	void Tube(const FVector& A, const FVector& B, FVector TA, FVector TB, float Ra, float Rb, const FLinearColor& Col, float Pat, int32 Sides)
	{
		const FVector Dir = (B - A).GetSafeNormal();
		if (Dir.IsNearlyZero()) { return; }
		if (FVector::DotProduct(TA, Dir) < 0.0) { TA = -TA; }
		if (FVector::DotProduct(TB, Dir) < 0.0) { TB = -TB; }
		const FVector Ref = FMath::Abs(Dir.Z) > 0.8 ? FVector(1, 0, 0) : FVector(0, 0, 1);
		const int32 V0 = M.Verts.Num();
		for (int32 e = 0; e < 2; ++e)
		{
			const FVector Tn = (e ? TB : TA).GetSafeNormal();
			const FVector X = (Ref - Tn * FVector::DotProduct(Ref, Tn)).GetSafeNormal(), Y = FVector::CrossProduct(Tn, X);
			for (int32 k = 0; k < Sides; ++k)
			{
				const double An = 2.0 * PI * k / Sides;
				const FVector N = X * FMath::Cos(An) + Y * FMath::Sin(An);
				M.Verts.Add((e ? B : A) + N * (e ? Rb : Ra) + FVector(0.0, 0.0, ZOff));
				M.Normals.Add(N);
				FLinearColor C = Col * (0.74f + 0.26f * (float)(N.Z * 0.5 + 0.5)); C.A = Col.A;
				M.Colors.Add(C);
				M.UVs.Add(FVector2D(Pat, 1.0));
			}
		}
		for (int32 k = 0; k < Sides; ++k)
		{
			const int32 q = (k + 1) % Sides, a = V0 + k, b = V0 + q, c = V0 + Sides + q, d = V0 + Sides + k;
			const FVector G = FVector::CrossProduct(M.Verts[b] - M.Verts[a], M.Verts[c] - M.Verts[a]);
			if (FVector::DotProduct(G, M.Normals[a] + M.Normals[b]) > 0.0) { M.Tris.Append({ a, c, b, a, d, c }); }
			else { M.Tris.Append({ a, b, c, a, c, d }); }
		}
	}

	FVector Tangent(const FIntVector& C, const TArray<FIntVector, TInlineAllocator<12>>& L, const FVector& Else)
	{
		if (L.Num() != 2) { return Else; }
		const FVector D = Node(L[1]).At - Node(L[0]).At;
		return D.IsNearlyZero() ? Else : D.GetSafeNormal();
	}

	void Build()
	{
		if (!K.bThin) { return; }
		TArray<FIntVector> Cells, Border;
		for (int32 z = -1; z <= ChunkSize; ++z) for (int32 y = -1; y <= ChunkSize; ++y) for (int32 x = -1; x <= ChunkSize; ++x)
		{
			const FIntVector C(x, y, z);
			if (KindOf(T(C)) == None || !Thin(C)) { continue; }
			(Inside(C, 0) ? Cells : Border).Add(C);
		}
		// per la mesh dei blocchi qui adesso e' aria (anche nel bordo: la vicina fa lo stesso conto)
		for (const FIntVector& C : Cells) { P[PIdx(C.X, C.Y, C.Z)] = 0; }
		for (const FIntVector& C : Border) { P[PIdx(C.X, C.Y, C.Z)] = 0; }
		const int32 Sides = bFine ? 8 : 5;
		// le foglie degli altri pianeti: la stessa foglia vera, col colore della flora di quel pianeta (Terra e Selva restano verdi)
		FLinearColor LeafTint(0.f, 0.f, 0.f, -1.f);
		if (const int32 Pl = PlanetAt(Key.X * ChunkSize + ChunkSize / 2); Pl != 0)
		{
			const uint8 PL = Planet(Pl).Leaf;
			if (PL != 0 && PL != LeafDark) { const FLinearColor A = BlockColor(PL); LeafTint = A * (0.17f / FMath::Max3(A.R, A.G, FMath::Max(A.B, 0.05f))); LeafTint.A = 0.f; }
		}
		TArray<FIntVector, TInlineAllocator<12>> L, L2;
		auto Before = [](const FIntVector& A, const FIntVector& B) { return A.Z != B.Z ? A.Z < B.Z : (A.Y != B.Y ? A.Y < B.Y : A.X < B.X); };
		for (const FIntVector& C : Cells)
		{
			const uint8 Me = T(C), Kd = KindOf(Me);
			FLinearColor Col = BlockColor(Me); Col.A = Block(Me).Emissive;
			const float Pat = (float)BlockPattern(Me);
			if (Kd == Leaf) { Leaves(C, (LeafTint.A >= 0.f && (Me & 0x7F) == LeafDark) ? LeafTint : Col); continue; }
			if (Kd == Handrail) { Railing(C, Col); continue; }
			if (Kd == Canvas) { Fabric(C, Col); continue; }
			if (Kd == Bulb) { Lantern(C, Col); continue; }
			const FNode N = Node(C);
			L.Reset(); Links(C, L);
			// un blocco da solo o la punta: finisce sottile
			const FIntVector Under = C - FIntVector(0, 0, 1);
			const uint8 Tu = T(Under);
			const bool bStands = Tu != 0 && KindOf(Tu) == None;
			for (const FIntVector& Q : L)
			{
				const FNode O = Node(Q);
				if (O.bThin && !Before(C, Q)) { continue; }     // l'altro capo lo disegna gia'
				const FVector D = O.At - N.At;
				if (D.SizeSquared() < 1.0) { continue; }
				L2.Reset(); if (O.bThin && Inside(Q, 1)) { Links(Q, L2); }
				const bool bTipA = Kd == Wood && L.Num() == 1 && !bStands;
				const uint8 QU = T(Q - FIntVector(0, 0, 1));
				const bool bTipB = Kd == Wood && O.bThin && L2.Num() == 1 && !(QU != 0 && KindOf(QU) == None);
				Tube(N.At - (bTipA ? D * 0.5 : FVector::ZeroVector), O.At + (bTipB ? D * 0.5 : FVector::ZeroVector), Tangent(C, L, D), O.bThin ? Tangent(Q, L2, D) : D, bTipA ? 1.5f : N.Rad, bTipB ? 1.5f : (O.bThin ? O.Rad : N.Rad * 1.1f), Col, Pat, Kd == Wood ? Sides : 5);
			}
			// il piede: si allarga dove entra nel terreno
			if (Kd == Wood && bStands) { const FVector Foot(N.At.X, N.At.Y, C.Z * (double)VoxelSize - 22.0); Tube(Foot, N.At, FVector::UpVector, L.Num() == 1 ? Node(L[0]).At - N.At : FVector::UpVector, N.Rad * 1.75f, N.Rad, Col, Pat, Sides); }
			else if (L.IsEmpty()) { const FVector U(0.0, 0.0, 24.0); Tube(N.At - U, N.At + U, U, U, N.Rad, N.Rad * 0.6f, Col, Pat, Sides); }
		}
	}

	void Leaves(const FIntVector& C, const FLinearColor& Col)
	{
		bool bOut = false;
		FVector Out = FVector::ZeroVector;
		for (int32 k = 0; k < 6; ++k) { FIntVector Q = C; Q[k >> 1] += (k & 1) ? 1 : -1; const uint8 O = T(Q); if (O == 0 || KindOf(O) != Leaf) { bOut = true; FVector D = FVector::ZeroVector; D[k >> 1] = (k & 1) ? 1.0 : -1.0; Out += D; } }
		if (!bOut) { return; }
		const int32 Num = bFine ? 9 : 4;
		const float Big = bFine ? 17.f : 27.f;
		const FVector Mid = (FVector(C.X, C.Y, C.Z) + FVector(0.5)) * (double)VoxelSize;
		for (int32 i = 0; i < Num; ++i)
		{
			const float a = Rnd01(C, i * 5 + 1) * 2.f * PI, b = Rnd01(C, i * 5 + 2) * 2.f - 1.f, s = FMath::Sqrt(1.f - b * b);
			const FVector Dir(FMath::Cos(a) * s, FMath::Sin(a) * s, b * 0.7f);
			const FVector At = Mid + Dir * (12.0 + 26.0 * Rnd01(C, i * 5 + 3));
			const FVector Long = (Dir + FVector(0.0, 0.0, -0.45)).GetSafeNormal();
			const float Tw = Rnd01(C, i * 5 + 4) * PI;
			const FVector S0 = FVector::CrossProduct(Long, FMath::Abs(Long.Z) > 0.9 ? FVector(1, 0, 0) : FVector(0, 0, 1)).GetSafeNormal();
			const FVector Side = S0 * FMath::Cos(Tw) + FVector::CrossProduct(Long, S0) * FMath::Sin(Tw), Up = FVector::CrossProduct(Side, Long);
			const float Sz = Big * (0.75f + 0.6f * Rnd01(C, i * 5 + 5));
			const FVector N = (Dir * 0.55 + FVector(0.0, 0.0, 0.7) + Out.GetSafeNormal() * 0.4).GetSafeNormal();
			FLinearColor Cl = Col * (0.7f + 0.6f * Rnd01(C, i + 90)); Cl.A = Col.A;
			// la foglia: un rombo piegato lungo la nervatura
			const FVector Pt[4] = { At - Long * Sz, At + Side * Sz * 0.42 + Up * Sz * 0.16, At + Long * Sz, At - Side * Sz * 0.42 + Up * Sz * 0.16 };
			const int32 V0 = M.Verts.Num();
			for (int32 k = 0; k < 4; ++k) { M.Verts.Add(Pt[k] + FVector(0.0, 0.0, ZOff)); M.Normals.Add(N); M.Colors.Add(Cl); M.UVs.Add(FVector2D(6.0, 1.0)); }
			M.Tris.Append({ V0, V0 + 1, V0 + 2, V0, V0 + 2, V0 + 3, V0, V0 + 2, V0 + 1, V0, V0 + 3, V0 + 2 });   // si vede da tutte e due le parti
		}
	}

	/** Quanto sta giu' la stoffa in un angolo: tesa ai bordi e sui pali, molle in mezzo. */
	double Sag(int32 X, int32 Y, int32 Z) const
	{
		int32 N = 0; bool bPole = false;
		for (int32 o = 0; o < 4; ++o)
		{
			const FIntVector C(X - 1 + (o & 1), Y - 1 + (o >> 1), Z);
			N += Tent(C) ? 1 : 0; const uint8 Ku = KindOf(T(C - FIntVector(0, 0, 1))); bPole |= Ku == Wood || Ku == Rod;
		}
		return bPole ? 6.0 : (N == 4 ? 24.0 + 9.0 * Rnd01(FIntVector(X, Y, Z), 31) : 15.0);
	}
	void Fabric(const FIntVector& C, const FLinearColor& Col)
	{
		const double S = VoxelSize;
		auto At = [&](int32 X, int32 Y) { return FVector(X * S, Y * S, (C.Z + 1) * S - Sag(X, Y, C.Z) + ZOff); };
		auto Face = [&](const FVector& A, const FVector& B, const FVector& E, const FVector& D, const FVector& Na, const FVector& Nb, const FVector& Ne, const FVector& Nd, float Light)
		{
			// davanti e dietro: la stoffa si vede da tutte e due le parti
			for (int32 s = 0; s < 2; ++s)
			{
				const int32 V0 = M.Verts.Num(); const double Sg = s ? -1.0 : 1.0;
				const FVector V[4] = { A, B, E, D }, N[4] = { Na, Nb, Ne, Nd };
				for (int32 k = 0; k < 4; ++k) { M.Verts.Add(V[k] + N[k] * (Sg * 0.6)); M.Normals.Add(N[k] * Sg); FLinearColor K = Col * (Light * (s ? 0.62f : 1.f)); K.A = 0.f; M.Colors.Add(K); M.UVs.Add(FVector2D(18.0, s ? 0.0 : 1.0)); }
				const FVector G = FVector::CrossProduct(M.Verts[V0 + 1] - M.Verts[V0], M.Verts[V0 + 2] - M.Verts[V0]);
				if (FVector::DotProduct(G, M.Normals[V0]) > 0.0) { M.Tris.Append({ V0, V0 + 2, V0 + 1, V0, V0 + 3, V0 + 2 }); }
				else { M.Tris.Append({ V0, V0 + 1, V0 + 2, V0, V0 + 2, V0 + 3 }); }
			}
		};
		auto Nrm = [&](int32 X, int32 Y) { return FVector(Sag(X + 1, Y, C.Z) - Sag(X - 1, Y, C.Z), Sag(X, Y + 1, C.Z) - Sag(X, Y - 1, C.Z), 2.0 * S).GetSafeNormal(); };
		const int32 X = C.X, Y = C.Y;
		Face(At(X, Y), At(X + 1, Y), At(X + 1, Y + 1), At(X, Y + 1), Nrm(X, Y), Nrm(X + 1, Y), Nrm(X + 1, Y + 1), Nrm(X, Y + 1), 1.f);
		// la balza che pende dal bordo, a smerli
		static const int32 Dx[4] = { 1, -1, 0, 0 }, Dy[4] = { 0, 0, 1, -1 };
		for (int32 k = 0; k < 4; ++k)
		{
			if (Tent(C + FIntVector(Dx[k], Dy[k], 0))) { continue; }
			const FIntPoint P0(X + (Dx[k] > 0 ? 1 : 0), Y + (Dy[k] > 0 ? 1 : 0)), P1(P0.X + (Dx[k] ? 0 : 1), P0.Y + (Dx[k] ? 1 : 0));
			const FVector A = At(P0.X, P0.Y), B = At(P1.X, P1.Y), N(Dx[k], Dy[k], 0.0);
			for (int32 i = 0; i < 6; ++i)
			{
				const double T0 = i / 6.0, T1 = (i + 1) / 6.0;
				auto Low = [&](double t) { return FMath::Lerp(A, B, t) - FVector(0.0, 0.0, 9.0 + 9.0 * FMath::Abs(FMath::Sin(t * 2.0 * PI))) + N * 2.5; };
				Face(FMath::Lerp(A, B, T0), FMath::Lerp(A, B, T1), Low(T1), Low(T0), N, N, N, N, 0.9f);
			}
		}
	}

	/** La lanterna: il bulbo caldo, la gabbia di ferro, il cappello; appesa, posata o su una mensola secondo cosa ha vicino. */
	void Lantern(const FIntVector& C, const FLinearColor& Col)
	{
		const FVector O = (FVector(C.X, C.Y, C.Z) + 0.5) * (double)VoxelSize, U(0, 0, 1);
		FLinearColor Iron = BlockColor(Steel) * 0.45f; Iron.A = 0.f;
		FLinearColor Glow(1.f, 0.60f, 0.24f, Col.A * 0.55f);
		const float Pi = (float)BlockPattern(Steel), Pg = (float)BlockPattern(Lamp);
		const int32 S = bFine ? 8 : 6;
		auto Tb = [&](double Z0, double Z1, float R0, float R1, const FLinearColor& Cl, float Pt) { Tube(O + U * Z0, O + U * Z1, U, U, R0, R1, Cl, Pt, S); };
		Tb(-14.0, -5.0, 4.f, 10.f, Glow, Pg); Tb(-5.0, 5.0, 10.f, 9.f, Glow, Pg); Tb(5.0, 14.0, 9.f, 4.f, Glow, Pg);
		Tb(14.0, 15.5, 1.f, 19.f, Iron, Pi); Tb(15.5, 22.0, 19.f, 4.f, Iron, Pi); Tb(-19.0, -14.5, 17.f, 15.f, Iron, Pi); Tb(-14.5, -14.0, 15.f, 0.5f, Iron, Pi);
		for (int32 k = 0; k < 4; ++k)
		{
			const FVector D(k < 2 ? 14.0 : -14.0, k & 1 ? 14.0 : -14.0, 0.0);
			Tube(O + D * 0.8 - U * 16.0, O + D * 0.8 + U * 15.0, U, U, 1.4f, 1.4f, Iron, Pi, 4);
		}
		const bool bUp = T(C + FIntVector(0, 0, 1)) != 0, bDown = T(C - FIntVector(0, 0, 1)) != 0;
		if (bUp) { Tb(20.0, 27.0, 2.f, 2.f, Iron, Pi); }
		if (bDown) { Tb(-27.0, -19.0, 9.f, 6.f, Iron, Pi); }
		if (!bUp && !bDown)
		{
			static const int32 Dx[4] = { 1, -1, 0, 0 }, Dy[4] = { 0, 0, 1, -1 };
			for (int32 k = 0; k < 4; ++k)
			{
				if (T(C + FIntVector(Dx[k], Dy[k], 0)) == 0) { continue; }
				const FVector D(Dx[k], Dy[k], 0.0);
				Tube(O + U * 20.0, O + U * 20.0 + D * 28.0, D, D, 2.f, 2.6f, Iron, Pi, 6); Tube(O + D * 27.0 + U * 2.0, O + D * 12.0 + U * 20.0, D, D, 1.8f, 1.8f, Iron, Pi, 6);
				break;
			}
		}
	}

	void Railing(const FIntVector& C, const FLinearColor& Col)
	{
		const double S = VoxelSize;
		const FVector B((C.X + 0.5) * S, (C.Y + 0.5) * S, C.Z * S), Up(0.0, 0.0, 1.0);
		Tube(B, B + Up * 50.0, Up, Up, 2.4f, 2.4f, Col, 3.f, 6);
		if (Same(C + FIntVector(0, 0, 1), T(C))) { return; }
		for (int32 a = 0; a < 2; ++a) for (int32 q = 1; q <= 2; ++q)
		{
			FIntVector Q = C; Q[a] += q;
			if (!Same(Q, T(C))) { continue; }
			const FVector E((Q.X + 0.5) * S, (Q.Y + 0.5) * S, Q.Z * S), D = E - B;
			Tube(B + Up * 49.0, E + Up * 49.0, D, D, 3.2f, 3.2f, Col, 3.f, 6);
			Tube(B + Up * 24.0, E + Up * 24.0, D, D, 1.6f, 1.6f, Col, 3.f, 5);
			break;
		}
	}
};
