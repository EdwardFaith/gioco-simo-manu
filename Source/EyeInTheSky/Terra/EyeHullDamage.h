#pragma once
#include "EyeTerraGen.h"

namespace EyeHullDamage
{
	// Le celle perse sono la lista di lavoro del ragno. Una cella gia' assente
	// non causa danni doppi e non crea una seconda riparazione.
	inline bool Detach(TMap<FIntVector,uint8>& Cells, TMap<FIntVector,uint8>& Lost,
	                   const FIntVector& Cell, float Roll)
	{
		using namespace EyeTerra;
		const uint8* Material = Cells.Find(Cell);
		if (!Material) { return false; }
		if ((*Material==Steel || *Material==FusedGlass) && Roll<0.5f) { return false; }
		if (*Material==Cladding && Roll<0.8f) { return false; }
		Lost.Add(Cell,*Material);
		Cells.Remove(Cell);
		return true;
	}
}
