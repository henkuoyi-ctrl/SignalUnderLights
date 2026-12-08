#include "Feedback/SULVisual.h"
#include "Components/PrimitiveComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"

namespace
{
	template <typename T>
	T* LoadCached(TWeakObjectPtr<T>& Cache, const TCHAR* Path)
	{
		if (!Cache.IsValid())
		{
			Cache = LoadObject<T>(nullptr, Path);
		}
		return Cache.Get();
	}
}

namespace SULVisual
{
	UMaterialInterface* FlatMaterial()
	{
		static TWeakObjectPtr<UMaterialInterface> C;
		return LoadCached(C, TEXT("/Game/SUL/Materials/M_SUL_Flat.M_SUL_Flat"));
	}

	UMaterialInterface* GlassMaterial()
	{
		static TWeakObjectPtr<UMaterialInterface> C;
		return LoadCached(C, TEXT("/Game/SUL/Materials/M_SUL_Glass.M_SUL_Glass"));
	}

	UMaterialInterface* RainMaterial()
	{
		static TWeakObjectPtr<UMaterialInterface> C;
		return LoadCached(C, TEXT("/Game/SUL/Materials/M_SUL_Rain.M_SUL_Rain"));
	}

	UMaterialInstanceDynamic* Paint(UPrimitiveComponent* Comp, const FLinearColor& Color, float Roughness, const FLinearColor& Emissive, float EmissiveStrength)
	{
		UMaterialInterface* Base = FlatMaterial();
		if (!Comp || !Base)
		{
			return nullptr;
		}
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, Comp);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		MID->SetScalarParameterValue(TEXT("Roughness"), Roughness);
		SetEmissive(MID, Emissive, EmissiveStrength);
		const int32 Num = FMath::Max(1, Comp->GetNumMaterials());
		for (int32 i = 0; i < Num; ++i)
		{
			Comp->SetMaterial(i, MID);
		}
		return MID;
	}

	void SetEmissive(UMaterialInstanceDynamic* MID, const FLinearColor& Emissive, float Strength)
	{
		if (!MID) return;
		MID->SetVectorParameterValue(TEXT("Emissive"), Emissive);
		MID->SetScalarParameterValue(TEXT("EmissiveStrength"), Strength);
	}

	FLinearColor Hex(const TCHAR* InHex)
	{
		return FLinearColor(FColor::FromHex(FString(InHex)));
	}

	UStaticMesh* CubeMesh()     { static TWeakObjectPtr<UStaticMesh> C; return LoadCached(C, TEXT("/Engine/BasicShapes/Cube.Cube")); }
	UStaticMesh* CylinderMesh() { static TWeakObjectPtr<UStaticMesh> C; return LoadCached(C, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")); }
	UStaticMesh* ConeMesh()     { static TWeakObjectPtr<UStaticMesh> C; return LoadCached(C, TEXT("/Engine/BasicShapes/Cone.Cone")); }
	UStaticMesh* SphereMesh()   { static TWeakObjectPtr<UStaticMesh> C; return LoadCached(C, TEXT("/Engine/BasicShapes/Sphere.Sphere")); }
}
