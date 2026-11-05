#pragma once

#include "CoreMinimal.h"
#include "Interaction/IGInteractableActor.h"
#include "IGInspectable.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * 몇 번이고 다시 읽을 수 있는 분위기용 오브젝트. 상호작용하면 속말 대사 한 줄을 띄운다.
 * 욕실 문, 창문 같은 장식에 쓴다.
 */
UCLASS(Blueprintable)
class INDIEGAME_API AIGInspectable : public AIGInteractableActor
{
	GENERATED_BODY()

public:
	AIGInspectable();

	void ConfigurePrototypeVisuals(
		UStaticMesh* Mesh,
		UMaterialInterface* Material,
		const FVector& Scale);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inspect")
	FText ThoughtText;

	virtual void CompleteInteraction_Implementation(const FIGInteractionContext& Context) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspect|Components")
	TObjectPtr<UStaticMeshComponent> MeshComponent;
};
