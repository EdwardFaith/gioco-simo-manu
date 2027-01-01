#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class USceneComponent;

// Tutta la grafica del gioco e' fatta con le forme base del motore
// (/Engine/BasicShapes) colorate con materiali dinamici.
// Materiali del progetto (creati da Scripts/setup_content.py):
//   M_GlowSolid  opaco, emissivo           -> vele, nuclei luminosi
//   M_GlowAdd    additivo, emissivo        -> lampi, scie, stelle
//   M_Halo       additivo con fresnel      -> atmosfere e aloni
enum class ECSMat : uint8
{
	Lit,
	Glow,
	Additive,
	Halo
};

// Scala del mondo: le navi sono 10 volte piu' grandi del primo prototipo
// (scafo ~120 m, calpestabile), quindi pianeti, distanze e velocita' sono
// moltiplicati per questo fattore.
constexpr float CSWorld = 10.f;

namespace CSVis
{
	// Shape: "Cube", "Sphere", "Cylinder", "Cone" (tutti alti/larghi 100 unita')
	UStaticMesh* Mesh(const TCHAR* Shape);
	UMaterialInterface* Material(ECSMat Mat);

	UStaticMeshComponent* AddPart(AActor* Owner, USceneComponent* Parent, const TCHAR* Shape,
		const FVector& Loc, const FRotator& Rot, const FVector& Scale,
		const FLinearColor& Color, ECSMat Mat = ECSMat::Lit, float Intensity = 1.f);

	template <class T>
	T* SpawnAt(UWorld* World, const FVector& Loc, const FRotator& Rot = FRotator::ZeroRotator)
	{
		if (!World)
		{
			return nullptr;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World->SpawnActor<T>(T::StaticClass(), Loc, Rot, Params);
	}
}
