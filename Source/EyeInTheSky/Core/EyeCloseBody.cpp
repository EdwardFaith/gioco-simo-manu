#include "Core/EyeAssets.h"
#include "Engine/StaticMesh.h"

namespace EyeAssets
{
	// (Claude di Manu) Il pezzo di un corpo o un'arma. Prima da vicino si costruiva a mano un secondo modello liscio (Content/Detail/*.eye);
	// adesso i modelli sono a cubetti e la grana fine e' gia' il loro primo LOD: uno solo per tutti.
	UStaticMesh* CloseBody(const TCHAR* Name)
	{
		static TMap<FName, TWeakObjectPtr<UStaticMesh>> Cache;
		const FName Key(Name);
		if (const auto* Found = Cache.Find(Key)) { if (Found->IsValid()) { return Found->Get(); } }
		static const bool bTrue = FParse::Param(FCommandLine::Get(), TEXT("EyeVeri"));   // (Claude di Manu) vedi EyeBodies.cpp
		UStaticMesh* Mesh = bTrue ? LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Lisci/SM_%s.SM_%s"), Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
		if (!Mesh) { Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_%s.SM_%s"), Name, Name)); }
		Cache.Add(Key, Mesh);
		return Mesh;
	}
}
