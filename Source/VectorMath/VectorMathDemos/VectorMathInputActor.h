#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VectorMathInputActor.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * A small, reusable draggable handle actor: a visible marker + label with no math logic of its own.
 * Vector math demo controllers reference one or more of these for their inputs (points, positions,
 * facings) and read/write their transform directly.
 */
UCLASS()
class AVectorMathInputActor : public AActor
{
	GENERATED_BODY()

public:
	AVectorMathInputActor();

	UPROPERTY(EditAnywhere, Category = "Vector Math")
	FLinearColor HandleColor = FLinearColor(1.f, 0.8f, 0.1f);

	UPROPERTY(EditAnywhere, Category = "Vector Math")
	FString DisplayLabel = TEXT("Point");

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, Category = "Vector Math", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> MarkerMesh;

	UPROPERTY(VisibleAnywhere, Category = "Vector Math", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTextRenderComponent> Label;

private:
	void RefreshVisuals();
	void FaceCameraTowardsLabel();
};
