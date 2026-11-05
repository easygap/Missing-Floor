#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Interaction/IGInteractionTypes.h"
#include "IGInteractable.generated.h"

UINTERFACE(BlueprintType, Blueprintable)
class INDIEGAME_API UIGInteractable : public UInterface
{
	GENERATED_BODY()
};

/** UIGInteractionComponent가 구동할 수 있는 액터의 계약. */
class INDIEGAME_API IIGInteractable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	bool CanInteract(AActor* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FText GetInteractionPrompt(AActor* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FGameplayTag GetInteractionTag(AActor* Interactor) const;

	/** 0이면 누르는 즉시 상호작용이 완료된다. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	float GetInteractionHoldDuration(AActor* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void BeginInteraction(const FIGInteractionContext& Context);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void UpdateInteraction(const FIGInteractionContext& Context);

	/** 성공한 상호작용마다 한 번, EndInteraction 전에 호출된다. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void CompleteInteraction(const FIGInteractionContext& Context);

	/** 정상적으로 시작된 상호작용마다 정확히 한 번 호출된다. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void EndInteraction(const FIGInteractionContext& Context, EIGInteractionEndReason EndReason);
};
