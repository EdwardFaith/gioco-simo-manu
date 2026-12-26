// EYE IN THE SKY - accesso centralizzato agli asset base.
// Materiali in /Game/Materials (creati da Tools/build_materials.py),
// forme base dall'engine. Se un materiale manca si usa quello di default.
#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UMaterialInstanceDynamic;
class UPrimitiveComponent;
class UStaticMesh;
class UStaticMeshComponent;

namespace EyeAssets
{
	/** "Cube", "Sphere", "Cylinder", "Cone", "Plane" da /Engine/BasicShapes. */
	EYEINTHESKY_API UStaticMesh* Shape(const TCHAR* Name);
	/** Le stesse forme, ma fatte a gradini di cubetti (Tools/forme_blender.py): per tutto quello che si vede. Il cubo resta il cubo. */
	EYEINTHESKY_API UStaticMesh* CubeShape(const TCHAR* Name);
	/** (Claude di Manu) Mette la forma al pezzo. Palle, cilindri e coni sono TONDI DAVVERO: lisci, senza i gradini e senza il disegno dei cubetti. */
	EYEINTHESKY_API void PutShape(UStaticMeshComponent* C, const TCHAR* Name);
	/** (Claude di Manu) Gli spigoli veri: un pezzo a cubo o a cilindro, gia' scalato alla sua misura, prende la stessa forma con gli spigoli
	 *  smussati e arrotondati dalla luce (Edge = quanto e' larga la smussatura, in cm; 0 la sceglie da solo). Misure e scala non cambiano. */
	EYEINTHESKY_API void Smooth(UStaticMeshComponent* C, float Edge = 0.f);
	/** (Claude di Manu) i dettagli del suolo: 0 un ciuffo d'erba (alto 100), 1 una foglia o un petalo (lungo 100), 2 un sasso (largo 100). */
	UStaticMesh* Ground(int32 Kind);
	UStaticMesh* CloseBody(const TCHAR* Name);

	/** All'avvio, dietro al menu e alla schermata di caricamento: tutti i modelli in memoria e tutti gli shader dei materiali pronti,
	 *  cosi' in gioco niente compare a pezzi e niente si blocca. Si chiama a ogni fotogramma; vero quando ha finito. */
	EYEINTHESKY_API bool Warm();
	/** Quanto manca (modelli + shader), per la schermata di caricamento. */
	EYEINTHESKY_API int32 WarmLeft();

	/** Materiale da /Game/Materials (es. "M_Neon"). */
	EYEINTHESKY_API UMaterialInterface* Material(const TCHAR* Name);

	/** Applica un neon luminoso (unlit) al componente. */
	EYEINTHESKY_API UMaterialInstanceDynamic* ApplyNeon(UPrimitiveComponent* Comp, const FLinearColor& Color, float Intensity = 10.f);

	/** Applica una superficie illuminata (colore, ruvidita', metallo). */
	EYEINTHESKY_API UMaterialInstanceDynamic* ApplySurface(UPrimitiveComponent* Comp, const FLinearColor& Color, float Roughness = 0.5f, float Metallic = 0.f);
}
