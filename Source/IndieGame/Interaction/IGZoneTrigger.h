#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "IGZoneTrigger.generated.h"

class AIGZoneTrigger;
class UBoxComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FIGZoneTriggeredSignature,
	AIGZoneTrigger*, Zone);

/**
 * 한 번만 작동하는 플레이어 볼륨. 플레이어가 처음 들어오면 스토리 상태(선택)를 기록하고,
 * 생각 한 줄(선택)을 띄우고, 리스너에게 알린다.
 * 그 상태가 이미 있으면(체크포인트 복원) 조용히 스스로 소진된다.
 */
UCLASS(Blueprintable)
class INDIEGAME_API AIGZoneTrigger : public AActor
{
	GENERATED_BODY()

public:
	AIGZoneTrigger();

	UFUNCTION(BlueprintPure, Category = "Zone")
	bool WasTriggered() const { return bTriggered; }

	UFUNCTION(BlueprintCallable, Category = "Zone")
	void SetZoneExtent(const FVector& HalfExtent);

	UPROPERTY(BlueprintAssignable, Category = "Zone|Events")
	FIGZoneTriggeredSignature OnZoneTriggered;

	/** 처음 들어올 때 기록하는 스토리 상태(선택). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone|Story")
	FGameplayTag StateTagOnEnter;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone|Story")
	FText ThoughtOnEnter;

	/** 해당 밤·선행 사건이 오기 전에는 들어가도 소모되지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone|Story")
	int32 RequiredNightIndex = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone|Story")
	FName RequiredNarrativeBeat;

	/** 그 시간에만 성립하는 비트. 조건이 안 맞으면 소모하지 않고 다음 방문을 기다린다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone|Story")
	bool bRequireSealedHour = false;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComponent,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	UFUNCTION()
	void HandleStoryStateChanged(FGameplayTag StateTag, bool bAdded);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zone|Components")
	TObjectPtr<UBoxComponent> ZoneBox;

private:
	void ReconcileWithStoryState();

	bool bTriggered = false;
};
