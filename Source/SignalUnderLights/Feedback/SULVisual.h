#pragma once
#include "CoreMinimal.h"

class UPrimitiveComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMesh;

/**
 * Tiny helper for the "whole colour plane" look: every mesh gets a dynamic
 * instance of one flat material (Color / Roughness / Emissive / EmissiveStrength).
 * Materials are created by Scripts/build_materials.py under /Game/SUL/Materials.
 */
namespace SULVisual
{
	SIGNALUNDERLIGHTS_API UMaterialInterface* FlatMaterial();
	SIGNALUNDERLIGHTS_API UMaterialInterface* GlassMaterial();
	SIGNALUNDERLIGHTS_API UMaterialInterface* RainMaterial();

	/** Assigns a new MID of the flat material to every slot of Comp and returns it. */
	SIGNALUNDERLIGHTS_API UMaterialInstanceDynamic* Paint(UPrimitiveComponent* Comp, const FLinearColor& Color, float Roughness = 0.8f,
		const FLinearColor& Emissive = FLinearColor::Black, float EmissiveStrength = 0.f);

	SIGNALUNDERLIGHTS_API void SetEmissive(UMaterialInstanceDynamic* MID, const FLinearColor& Emissive, float Strength);

	/** sRGB hex ("262E3A") to linear colour. */
	SIGNALUNDERLIGHTS_API FLinearColor Hex(const TCHAR* InHex);

	SIGNALUNDERLIGHTS_API UStaticMesh* CubeMesh();
	SIGNALUNDERLIGHTS_API UStaticMesh* CylinderMesh();
	SIGNALUNDERLIGHTS_API UStaticMesh* ConeMesh();
	SIGNALUNDERLIGHTS_API UStaticMesh* SphereMesh();
}
