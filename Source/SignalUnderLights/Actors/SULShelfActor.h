#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SULShelfActor.generated.h"

class UInstancedStaticMeshComponent;

/** Procedural shop shelf: frame boards + rows of small product boxes in a few flat colours (seeded). */
UCLASS()
class SIGNALUNDERLIGHTS_API ASULShelfActor : public AActor
{
	GENERATED_BODY()
public:
	ASULShelfActor();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> Frame;

	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Products;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> GlowBand;

	UPROPERTY(EditAnywhere, Category="Shelf")
	FVector Size = FVector(40.f, 180.f, 190.f); // depth (X), width (Y), height (Z)

	UPROPERTY(EditAnywhere, Category="Shelf")
	int32 Levels = 5;

	UPROPERTY(EditAnywhere, Category="Shelf")
	int32 Seed = 7;

	UPROPERTY(EditAnywhere, Category="Shelf")
	FLinearColor FrameColor = FLinearColor(0.045f, 0.07f, 0.075f);

	UPROPERTY(EditAnywhere, Category="Shelf")
	TArray<FLinearColor> Palette;

	/** Fridge-style cold light band at the top (e.g. 冰镇饮料). */
	UPROPERTY(EditAnywhere, Category="Shelf")
	bool bGlowTop = false;

	UPROPERTY(EditAnywhere, Category="Shelf")
	FLinearColor GlowColor = FLinearColor(0.55f, 0.95f, 1.f);

	UPROPERTY(EditAnywhere, Category="Shelf")
	float GlowStrength = 1.4f;

	/** Products are faintly self-lit so they read through glass at night. */
	UPROPERTY(EditAnywhere, Category="Shelf")
	float ProductGlow = 0.012f;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	void Build();
	void AddBox(UInstancedStaticMeshComponent* ISM, const FVector& Center, const FVector& Extent);
};
