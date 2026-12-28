// EYE IN THE SKY - (Claude di Manu) LE FACCIATE VERE. Si include dentro EyeVoxelWorld.cpp.
//
// Le finestre erano quadrati a filo del muro e i palazzi scatole lisce. Qui, dai blocchi che ci sono gia', ogni facciata prende il suo
// rilievo: il vetro sta in dentro, col telaio attorno e i montanti; sotto c'e' il davanzale e sopra l'architrave; a ogni piano corre una
// cornice e in cima al muro c'e' la copertina. E' tutta geometria della sezione: chi rompe il blocco rompe anche il suo pezzo.
// Solo vicino a chi guarda (come gli spigoli smussati): da lontano non si vedrebbe.
struct FFacade
{
	static constexpr double In = 14.0;     // quanto sta in dentro il vetro
	const TArray<uint8>& P;
	FEyeVoxMeshData& M;
	double ZOff;

	static bool IsPane(uint8 T) { const uint8 B = T & 0x7F; return T != 255 && (B == GlassDark || B == WindowLit); }
	/** Muratura: quello su cui si puo' appoggiare una cornice. */
	static bool IsWall(uint8 T)
	{
		if (T == 0 || T == 255) { return false; }
		switch (T & 0x7F) { case Concrete: case ConcreteDark: case Brick: case FactoryBrick: case Marble: case MarbleOld: case MarbleGold: case BoneWall: case Cladding: case Steel: case Tile: case TileWhite: case Plank: return true; default: return false; }
	}
	uint8 At(const int32* C) const { return (C[0] < -1 || C[1] < -1 || C[2] < -1 || C[0] > ChunkSize || C[1] > ChunkSize || C[2] > ChunkSize) ? 255 : P[PIdx(C[0], C[1], C[2])]; }
	/** Il blocco C e' un vetro in una parete che guarda Sgn lungo D: davanti aria, attorno (nel piano) tutto pieno. */
	bool Pane(const int32* C, int32 D, int32 Sgn) const
	{
		if (D == 2 || !IsPane(At(C))) { return false; }
		int32 F[3] = { C[0], C[1], C[2] };
		F[D] += Sgn;
		if (F[D] < -1 || F[D] > ChunkSize || At(F) != 0) { return false; }
		const int32 U = 1 - D;
		for (int32 k = 0; k < 4; ++k) { int32 N[3] = { C[0], C[1], C[2] }; N[k < 2 ? U : 2] += (k & 1) ? 1 : -1; if (IsThin(At(N))) { return false; } }
		return true;
	}

	/** Un quadrato con la normale N (i vertici in qualunque verso: si gira da solo). */
	void Quad(const FVector& A, const FVector& B, const FVector& C, const FVector& E, const FVector& N, const FLinearColor& Col, float Pat)
	{
		const int32 V0 = M.Verts.Num();
		for (const FVector& V : { A, B, C, E }) { M.Verts.Add(V + FVector(0.0, 0.0, ZOff)); M.Normals.Add(N); FLinearColor K = Col; K.A = 0.f; M.Colors.Add(K); M.UVs.Add(FVector2D(Pat, 1.0)); }
		// (il verso delle altre facce: il prodotto dei lati guarda in dentro)
		if (FVector::DotProduct(FVector::CrossProduct(B - A, C - A), N) > 0.0) { M.Tris.Append({ V0, V0 + 2, V0 + 1, V0, V0 + 3, V0 + 2 }); }
		else { M.Tris.Append({ V0, V0 + 1, V0 + 2, V0, V0 + 2, V0 + 3 }); }
	}
	/** Una barra attaccata al muro: da U0 a U1, da Z0 a Z1, sporge da P0 a P1 lungo la faccia. Senza il dietro. */
	void Bar(int32 D, int32 Sgn, double Plane, double U0, double U1, double Z0, double Z1, double P0, double P1, const FLinearColor& Col, float Pat, bool bEnds)
	{
		const int32 U = 1 - D;
		auto V = [&](double u, double z, double p) { FVector R; R[D] = Plane + Sgn * p; R[U] = u; R.Z = z; return R; };
		FVector Nd = FVector::ZeroVector, Nu = FVector::ZeroVector; Nd[D] = Sgn; Nu[U] = 1.0;
		Quad(V(U0, Z0, P1), V(U1, Z0, P1), V(U1, Z1, P1), V(U0, Z1, P1), Nd, Col, Pat);
		Quad(V(U0, Z1, P0), V(U1, Z1, P0), V(U1, Z1, P1), V(U0, Z1, P1), FVector::UpVector, Col * 1.06f, Pat);
		Quad(V(U0, Z0, P0), V(U1, Z0, P0), V(U1, Z0, P1), V(U0, Z0, P1), FVector::DownVector, Col * 0.62f, Pat);
		if (!bEnds) { return; }
		Quad(V(U1, Z0, P0), V(U1, Z1, P0), V(U1, Z1, P1), V(U1, Z0, P1), Nu, Col * 0.9f, Pat);
		Quad(V(U0, Z0, P0), V(U0, Z1, P0), V(U0, Z1, P1), V(U0, Z0, P1), -Nu, Col * 0.9f, Pat);
	}

	void Build()
	{
		const double S = VoxelSize;
		for (int32 D = 0; D < 2; ++D) for (int32 Sgn = -1; Sgn <= 1; Sgn += 2) for (int32 i = 0; i < ChunkSize; ++i)
		{
			const int32 U = 1 - D;
			const double Plane = (i + (Sgn > 0 ? 1 : 0)) * S;
			FVector Nd = FVector::ZeroVector, Nu = FVector::ZeroVector; Nd[D] = Sgn; Nu[U] = 1.0;
			for (int32 z = 0; z < ChunkSize; ++z)
			{
				// 1. le finestre
				for (int32 a = 0; a < ChunkSize; ++a)
				{
					int32 C[3]; C[D] = i; C[U] = a; C[2] = z;
					if (!Pane(C, D, Sgn)) { continue; }
					const double U0 = a * S, U1 = U0 + S, Z0 = z * S, Z1 = Z0 + S;
					auto V = [&](double u, double zz, double p) { FVector R; R[D] = Plane + Sgn * p; R[U] = u; R.Z = zz; return R; };
					bool bEdge[4]; uint8 Nb[4];
					for (int32 k = 0; k < 4; ++k) { int32 N[3] = { C[0], C[1], C[2] }; N[k < 2 ? U : 2] += (k & 1) ? 1 : -1; Nb[k] = At(N); bEdge[k] = !Pane(N, D, Sgn); }
					const FLinearColor Iron(0.055f, 0.058f, 0.064f);
					for (int32 k = 0; k < 4; ++k)
					{
						if (!bEdge[k]) { continue; }
						// lo spessore del muro attorno al vetro
						const uint8 T = Nb[k] == 255 ? (uint8)Concrete : Nb[k];
						const FLinearColor W = BlockColor(T) * (k == 2 ? 0.95f : (k == 3 ? 0.55f : 0.75f));
						const float Pt = IsPane(T) ? 3.f : (float)BlockPattern(T);
						if (k < 2) { const double u = k ? U1 : U0; Quad(V(u, Z0, -In), V(u, Z1, -In), V(u, Z1, 0), V(u, Z0, 0), k ? -Nu : Nu, W, Pt); }
						else { const double zz = k == 3 ? Z1 : Z0; Quad(V(U0, zz, -In), V(U1, zz, -In), V(U1, zz, 0), V(U0, zz, 0), k == 3 ? FVector::DownVector : FVector::UpVector, W, Pt); }
					}
					// il telaio: sui bordi, e un montante ogni due blocchi
					if (bEdge[0]) { Bar(D, Sgn, Plane, U0, U0 + 5.0, Z0, Z1, -In, -In + 5.0, Iron, 3.f, true); }
					if (bEdge[1]) { Bar(D, Sgn, Plane, U1 - 5.0, U1, Z0, Z1, -In, -In + 5.0, Iron, 3.f, true); }
					else if (a & 1) { Bar(D, Sgn, Plane, U1 - 2.5, U1 + 2.5, Z0, Z1, -In, -In + 4.0, Iron, 3.f, true); }
					if (bEdge[2]) { Bar(D, Sgn, Plane, U0, U1, Z0, Z0 + 5.0, -In, -In + 5.0, Iron, 3.f, false); }
					if (bEdge[3]) { Bar(D, Sgn, Plane, U0, U1, Z1 - 5.0, Z1, -In, -In + 5.0, Iron, 3.f, false); }
					// davanzale e architrave (nella muratura sotto e sopra)
					if (bEdge[2] && IsWall(Nb[2])) { Bar(D, Sgn, Plane, U0 - (bEdge[0] ? 7.0 : 0.0), U1 + (bEdge[1] ? 7.0 : 0.0), Z0 - 8.0, Z0, -In, 9.0, FMath::Lerp(BlockColor(Nb[2]), FLinearColor(0.36f, 0.35f, 0.33f), 0.45f), 8.f, bEdge[0] || bEdge[1]); }
					if (bEdge[3] && IsWall(Nb[3])) { Bar(D, Sgn, Plane, U0 - (bEdge[0] ? 9.0 : 0.0), U1 + (bEdge[1] ? 9.0 : 0.0), Z1, Z1 + 15.0, 0.0, 4.5, FMath::Lerp(BlockColor(Nb[3]), FLinearColor(0.30f, 0.29f, 0.28f), 0.4f), 8.f, bEdge[0] || bEdge[1]); }
				}
				// 2. le cornici: la fila scura del solaio (marcapiano) e la cima dei muri (copertina). A tratti, i pezzi uguali uniti
				auto Kind = [&](int32 a) -> int32
				{
					int32 C[3]; C[D] = i; C[U] = a; C[2] = z;
					const uint8 T = At(C);
					if (!IsWall(T)) { return 0; }
					int32 F[3] = { C[0], C[1], C[2] }; F[D] += Sgn;
					if (At(F) != 0) { return 0; }
					int32 Up[3] = { C[0], C[1], z + 1 }, Dn[3] = { C[0], C[1], z - 1 };
					const uint8 Tu = At(Up), Td = At(Dn);
					int32 Fd[3] = { F[0], F[1], z - 1 };
					if (Tu == 0 && Td != 0 && Td != 255 && At(Fd) == 0) { return 1 | (T << 2); }                                    // la cima
					if ((T & 0x7F) == ConcreteDark && Td != 0 && Td != 255 && Tu != 255 && (Td & 0x7F) != ConcreteDark && (Tu & 0x7F) != ConcreteDark && Tu != 0) { return 2 | (T << 2); }
					return 0;
				};
				for (int32 a = 0; a < ChunkSize;)
				{
					const int32 K = Kind(a);
					if (!K) { ++a; continue; }
					int32 b = a + 1;
					while (b < ChunkSize && Kind(b) == K) { ++b; }
					// agli spigoli del palazzo la cornice gira: si allunga di quanto sporge
					const int32 Mode = K & 3;
					const double Out = Mode == 1 ? 9.0 : 7.0;
					auto Turns = [&](int32 e, int32 Way) { int32 C[3]; C[D] = i; C[U] = e + Way; C[2] = z; int32 F[3] = { C[0], C[1], C[2] }; F[D] += Sgn; return At(C) == 0 && At(F) == 0; };
					const bool b0 = Turns(a, -1), b1 = Turns(b - 1, 1);
					const double U0 = a * S - (b0 ? Out : 0.0), U1 = b * S + (b1 ? Out : 0.0), Zt = (z + 1) * S;
					const FLinearColor Base = FMath::Lerp(BlockColor((uint8)(K >> 2)), FLinearColor(0.33f, 0.32f, 0.31f), 0.35f);
					if (Mode == 1)
					{
						Bar(D, Sgn, Plane, U0, U1, Zt - 9.0, Zt + 4.0, 0.0, Out, Base, 8.f, true);
						// sopra: la pietra copre anche il muro (la faccia in su la fa il blocco: qui il bordo rialzato)
						Bar(D, Sgn, Plane, a * S, b * S, Zt - 17.0, Zt - 9.0, 0.0, 4.0, Base * 0.9f, 8.f, true);
					}
					else
					{
						Bar(D, Sgn, Plane, U0, U1, Zt - 13.0, Zt - 1.0, 0.0, Out, Base, 8.f, true);
						Bar(D, Sgn, Plane, a * S, b * S, Zt - 21.0, Zt - 13.0, 0.0, 3.5, Base * 0.9f, 8.f, true);
					}
					a = b;
				}
			}
		}
	}
};
