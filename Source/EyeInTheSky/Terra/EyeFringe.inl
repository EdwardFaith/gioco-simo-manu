// EYE IN THE SKY - (Claude di Manu) I BORDI DELLA TERRA. Si include dentro EyeVoxelWorld.cpp.
//
// Per terra una macchia di fango, neve o macerie finiva a scalini dritti, un quadretto alla volta: si vedevano i cubi. Qui il materiale
// "che si sparge" esce dal suo blocco con un bordo frastagliato e copre un pezzo di quello accanto. Il bordo dipende solo dalla posizione
// nel mondo, quindi combacia fra un blocco e l'altro e fra una sezione e l'altra. Solo vicino a chi guarda.
struct FFringe
{
	const TArray<uint8>& P;
	FEyeVoxMeshData& M;
	FSkin* Skin;
	const TArray<uint8>& Roof;
	FIntPoint Key;
	int32 Section;
	double ZOff;

	/** Quanto si sparge: 0 = sta fermo (muratura, metallo, vetro). */
	static int32 Loose(uint8 T)
	{
		if (T == 0 || T == 255 || IsThin(T)) { return 0; }
		switch (T & 0x7F)
		{
		case AshSnow: return 9;
		case Rubble: case Pebbles: return 8;
		case Ash: case Sand: return 7;
		case Moss: case AshGrass: case RedGrass: return 6;
		case Dirt: return 5;
		case Scorched: return 4;
		case Flesh: case FleshDark: case FleshRed: return 3;
		case Rock: case DarkRock: return 2;
		case Oil: return 1;
		default: return 0;
		}
	}
	float Rnd(int32 X, int32 Y, int32 Z, uint32 S) const
	{
		uint32 H = uint32(X) * 73856093u ^ uint32(Y) * 19349663u ^ uint32(Z) * 83492791u ^ S * 2654435761u;
		H ^= H >> 16; H *= 0x7feb352du; H ^= H >> 15;
		return (H & 0xFFFF) / 65535.f;
	}
	void Build()
	{
		constexpr int32 Cuts = 8;
		const double S = VoxelSize;
		for (int32 z = 0; z < ChunkSize; ++z) for (int32 y = 0; y < ChunkSize; ++y) for (int32 x = 0; x < ChunkSize; ++x)
		{
			// (x,y) e' chi viene coperto; Q e' la macchia che si sparge sopra di lui
			const uint8 Me = P[PIdx(x, y, z)];
			if (Me == 0 || Me == 255 || IsThin(Me) || P[PIdx(x, y, z + 1)] != 0) { continue; }
			const uint8 MeB = Me & 0x7F;
			if (Block(Me).Emissive > 0.f || MeB == GlassDark || MeB == Crate || MeB == CrateMil) { continue; }
			const int32 Mine = Loose(Me);
			for (int32 k = 0; k < 4; ++k)
			{
				const int32 Dx = k == 0 ? 1 : (k == 1 ? -1 : 0), Dy = k == 2 ? 1 : (k == 3 ? -1 : 0);
				const uint8 O = P[PIdx(x + Dx, y + Dy, z)];
				if (O == Me || Loose(O) <= Mine || P[PIdx(x + Dx, y + Dy, z + 1)] != 0) { continue; }
				// i quattro angoli della faccia: A-B e' il lato in comune, C-D quello di fronte (C di fianco ad A)
				FIntPoint A, B, C, D;
				if (Dx) { const int32 X0 = Dx > 0 ? x + 1 : x, X1 = Dx > 0 ? x : x + 1; A = FIntPoint(X0, y); B = FIntPoint(X0, y + 1); C = FIntPoint(X1, y); D = FIntPoint(X1, y + 1); }
				else { const int32 Y0 = Dy > 0 ? y + 1 : y, Y1 = Dy > 0 ? y : y + 1; A = FIntPoint(x, Y0); B = FIntPoint(x + 1, Y0); C = FIntPoint(x, Y1); D = FIntPoint(x + 1, Y1); }
				FVector Pt[4], Nr[4];
				const FIntPoint Q[4] = { A, B, C, D };
				for (int32 i = 0; i < 4; ++i)
				{
					Pt[i] = FVector(Q[i].X * S, Q[i].Y * S, (z + 1) * S + ZOff); Nr[i] = FVector::UpVector;
					if (Skin) { const FSkin::FPt& Sp = Skin->At(Q[i].X, Q[i].Y, z + 1); Pt[i] += FVector(Sp.Off); if (Sp.bSoft && Sp.N.Z > 0.08f) { Nr[i] = FVector(Sp.N); } }
				}
				FLinearColor Col = BlockColor(O); Col.A = 0.f;
				const double Sky = z + 1 + Section * ChunkSize > Roof[(x + 1) + PadN * (y + 1)] ? 1.0 : 0.0;
				const FVector2D UV((float)BlockPattern(O), Sky);
				const int32 Wx = Key.X * ChunkSize, Wy = Key.Y * ChunkSize, Wz = Section * ChunkSize + z, V0 = M.Verts.Num();
				for (int32 i = 0; i <= Cuts; ++i)
				{
					const float T = i / (float)Cuts;
					// ai capi il bordo dipende dall'angolo (che e' dei due vicini), in mezzo dal lato
					const float RA = Rnd(Wx + A.X, Wy + A.Y, Wz, 1), RB = Rnd(Wx + B.X, Wy + B.Y, Wz, 1), Sm = T * T * (3.f - 2.f * T);
					const float Bump = FMath::Sin(PI * T) * (Rnd(Wx * 2 + A.X + B.X, Wy * 2 + A.Y + B.Y, Wz, 3) - 0.35f);   // una pancia sola per lato, e sopra la grana
					const float R = FMath::Clamp(FMath::Lerp(RA, RB, Sm) * 0.8f + Bump * 0.8f + (i % Cuts ? 0.16f * (Rnd(Wx * 2 + A.X + B.X, Wy * 2 + A.Y + B.Y, Wz, 10 + i) - 0.5f) : 0.f), 0.f, 1.f);
					const float Far = 0.06f + 0.50f * R;
					const FVector E = FMath::Lerp(Pt[0], Pt[1], T), F = FMath::Lerp(Pt[2], Pt[3], T), N0 = FMath::Lerp(Nr[0], Nr[1], T).GetSafeNormal(), N1 = FMath::Lerp(Nr[2], Nr[3], T).GetSafeNormal();
					M.Verts.Add(E + N0 * 2.0); M.Normals.Add(N0); M.Colors.Add(Col); M.UVs.Add(UV);
					M.Verts.Add(FMath::Lerp(E, F, Far) + N1 * 0.6); M.Normals.Add(N1); M.Colors.Add(Col * 0.82f); M.UVs.Add(UV);
				}
				for (int32 i = 0; i < Cuts; ++i)
				{
					const int32 a = V0 + i * 2, b = a + 1, c = a + 3, d = a + 2;
					// (il verso delle altre facce: il prodotto dei lati guarda in dentro)
					if (FVector::CrossProduct(M.Verts[b] - M.Verts[a], M.Verts[c] - M.Verts[a]).Z > 0.0) { M.Tris.Append({ a, c, b, a, d, c }); }
					else { M.Tris.Append({ a, b, c, a, c, d }); }
				}
			}
		}
	}
};
