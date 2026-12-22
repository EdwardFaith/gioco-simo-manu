// EYE IN THE SKY - accesso centralizzato agli asset base.
// Materiali in /Game/Materials (creati da Tools/build_materials.py),
// forme base dall'engine. Se un materiale manca si usa quello di default.
#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UMaterialInstanceDynamic;
class UPrimitiveComponent;
class UStaticMesh;

namespace EyeAssets
{
	/** "Cube", "Sphere", "Cylinder", "Cone", "Plane" da /Engine/BasicShapes. */
	EYEINTHESKY_API UStaticMesh* Shape(const TCHAR* Name);
	/** Le stesse forme, ma fatte a gradini di cubetti (Tools/forme_blender.py): per tutto quello che si vede. Il cubo resta il cubo. */
	EYEINTHESKY_API UStaticMesh* CubeShape(const TCHAR* Name);
	UStaticMesh* CloseBody(const TCHAR* Name);

	/** Materiale da /Game/Materials (es. "M_Neon"). */
	EYEINTHESKY_API UMaterialInterface* Material(const TCHAR* Name);

	/** Applica un neon luminoso (unlit) al componente. */
	EYEINTHESKY_API UMaterialInstanceDynamic* ApplyNeon(UPrimitiveComponent* Comp, const FLinearColor& Color, float Intensity = 10.f);

	/** Applica una superficie illuminata (colore, ruvidita', metallo). */
	EYEINTHESKY_API UMaterialInstanceDynamic* ApplySurface(UPrimitiveComponent* Comp, const FLinearColor& Color, float Roughness = 0.5f, float Metallic = 0.f);
}
