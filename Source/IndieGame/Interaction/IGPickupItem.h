#pragma once

#include "CoreMinimal.h"
#include "Interaction/IGInteractableActor.h"
#include "Narrative/IGMissingFloorNarrativeTypes.h"
#include "IGPickupItem.generated.h"

class AIGPickupItem;
class AIGPlayerCharacter;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FIGPickupSignature,
	AIGPickupItem*, Item);

/** 줍기에 성공한 뒤 아이템이 어떻게 되는지. */
UENUM(BlueprintType)
enum class EIGPickupMode : uint8
{
	/** 플레이어 카메라에 붙여서 계속 보이게 한다(물병). */
	CarryInHand,
	/** 주머니에 들어가 사라지고 생각 한 줄만 남긴다(지갑). */
	Pocket
};

/**
 * 집을 수 있는 월드 아이템. 월드에 놓여 있는 동안 물리 시뮬레이션을 켤 수도 있다.
 * 주우면 스토리 상태를 기록하고, 메시를 플레이어 카메라에 붙이거나
 * 보이지 않게 주머니에 넣는다.
 */
UCLASS(Blueprintable)
class INDIEGAME_API AIGPickupItem : public AIGInteractableActor
{
	GENERATED_BODY()

public:
	AIGPickupItem();

	/** 메시/머티리얼/스케일을 지정하고, 필요하면 시뮬레이션을 켠다. */
	void ConfigurePrototypeVisuals(
		UStaticMesh* Mesh,
		UMaterialInterface* Material,
		const FVector& Scale,
		bool bSimulatePhysics,
		float MassKg = 0.6f);

	UFUNCTION(BlueprintPure, Category = "Pickup")
	bool WasPickedUp() const { return bPickedUp; }

	UFUNCTION(BlueprintPure, Category = "Pickup")
	UStaticMeshComponent* GetMeshComponent() const { return MeshComponent; }

	/** 체크포인트 복원 때 줍기를 조용히 소비한 것으로 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Pickup")
	void ApplyRestoredPickedUpState(bool bAttachToPlayer);

	UPROPERTY(BlueprintAssignable, Category = "Pickup|Events")
	FIGPickupSignature OnPickedUp;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	EIGPickupMode PickupMode = EIGPickupMode::CarryInHand;

	/** 아이템을 집을 때 기록하는 스토리 상태. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup|Story")
	FGameplayTag StateTagOnPickup;

	/**
	 * 이 줍기 아이템이 나타내는 고정 매장 구매 프로필(선택).
	 * StateTagOnPickup보다 먼저 확정해서, 계산대나 자동 저장이
	 * Unset이거나 어긋난 상품을 스냅샷에 찍는 일을 막는다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup|Story")
	EIGPurchaseProfile PurchaseProfileOnPickup = EIGPurchaseProfile::Unset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup|Story")
	FText ThoughtOnPickup;

	/** CarryInHand 모드에서 쓰는 카메라 기준 자세. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	FVector CarryOffset = FVector(34.0f, 15.0f, -14.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	FRotator CarryRotation = FRotator(0.0f, -12.0f, 0.0f);

	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual void CompleteInteraction_Implementation(const FIGInteractionContext& Context) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pickup|Components")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

private:
	void CommitPurchaseProfile();
	bool IsPurchaseCommitted() const;
	bool MatchesRestoredPurchaseProfile() const;
	bool ReturnForProfileSwap(AIGPlayerCharacter* Character);
	void ReconcileRestoredPickedUpState();
	void TryAttachRestoredPickup();
	bool FinishPickup(
		AActor* Interactor,
		bool bBroadcast,
		bool bPlayFeedback,
		bool bAllowCarry = true);

	static constexpr int32 MaxRestoreAttachAttempts = 120;

	bool bPickedUp = false;
	bool bRestoreReconcilePending = true;
	bool bInitialTransformCaptured = false;
	bool bInitiallySimulatedPhysics = false;
	int32 RestoreAttachAttemptCount = 0;
	FTransform InitialWorldTransform;
};
