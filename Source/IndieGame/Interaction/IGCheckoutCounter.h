#pragma once

#include "CoreMinimal.h"
#include "Interaction/IGInteractableActor.h"
#include "IGCheckoutCounter.generated.h"

class AIGCheckoutCounter;
class UMaterialInterface;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FIGCheckoutSignature,
	AIGCheckoutCounter*, Counter);

/**
 * 셀프 계산대. 플레이어가 물을 들고 있고 아직 구매하지 않았을 때만 상호작용을 내놓는다.
 * 완료하면 구매 상태를 기록하고 스캔/계산 연출을 재생한다.
 */
UCLASS(Blueprintable)
class INDIEGAME_API AIGCheckoutCounter : public AIGInteractableActor
{
	GENERATED_BODY()

public:
	AIGCheckoutCounter();

	/** 계산대 위에 놓이는 포스/스캐너 묶음을 만든다. */
	void ConfigurePrototypeVisuals(
		UStaticMesh* CubeMesh,
		UMaterialInterface* BodyMaterial,
		UMaterialInterface* ScreenMaterial);

	/** 그레이박스 비주얼을 숨긴다(스캔한 소품이 대신 선다). 콜리전은 유지한다. */
	void SetVisualsHidden(bool bInHidden);

	UPROPERTY(BlueprintAssignable, Category = "Checkout|Events")
	FIGCheckoutSignature OnPurchaseCompleted;

	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual void CompleteInteraction_Implementation(const FIGInteractionContext& Context) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Checkout|Components")
	TObjectPtr<USceneComponent> CheckoutRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Checkout|Components")
	TObjectPtr<UStaticMeshComponent> RegisterMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Checkout|Components")
	TObjectPtr<UStaticMeshComponent> ScreenMesh;

	/** 이 아이템이 있어야 계산대가 상호작용을 받는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Checkout|Story")
	FGameplayTag RequiredStateTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Checkout|Story")
	FGameplayTag PurchasedStateTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Checkout|Story")
	FText PurchaseThought;

private:
	void PlayRegisterTimerElapsed();

	FTimerHandle RegisterSoundTimerHandle;
};
