#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/IGDoorAnimation.h"
#include "IGSlidingDoor.generated.h"

class UBoxComponent;
class UMaterialInterface;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * 편의점 입구 차임이 달린 전형적인 자동 양문 미닫이 문. 폰이 겹치면 열리고,
 * 마지막 폰이 떠나고 잠시 뒤에 닫힌다. 디렉터는 문이 닫힌 채로도 PlayChime()으로 차임을 울릴 수 있다.
 */
UCLASS(Blueprintable)
class INDIEGAME_API AIGSlidingDoor : public AActor
{
	GENERATED_BODY()

public:
	AIGSlidingDoor();
	virtual void Tick(float DeltaSeconds) override;

	/** 문짝 두 개를 만든다. PanelSize는 문짝 한 개 크기다(두께 X, 폭 Y, 높이 Z). */
	void ConfigurePrototypeVisuals(
		UStaticMesh* CubeMesh,
		UMaterialInterface* GlassMaterial,
		UMaterialInterface* FrameMaterial,
		const FVector& PanelSize);

	/** 문짝은 건드리지 않고 입구 차임만 울린다. */
	UFUNCTION(BlueprintCallable, Category = "Door")
	void PlayChime(float VolumeMultiplier = 1.0f);

	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsOpen() const { return bOpen; }

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleTriggerBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComponent,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	UFUNCTION()
	void HandleTriggerEndOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComponent,
		int32 OtherBodyIndex);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|Components")
	TObjectPtr<USceneComponent> DoorRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|Components")
	TObjectPtr<UStaticMeshComponent> LeftPanel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|Components")
	TObjectPtr<UStaticMeshComponent> RightPanel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|Components")
	TObjectPtr<UBoxComponent> ApproachTrigger;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = "0.05", Units = "s"))
	float SlideDuration = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = "0.0", Units = "s"))
	float CloseDelay = 2.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door")
	bool bChimeEnabled = true;

private:
	void SetDoorOpen(bool bInOpen);
	void HandleCloseTimer();

	FIGDoorAnimation SlideAnimation;
	FTimerHandle CloseTimerHandle;
	float PanelSlideDistance = 55.0f;
	int32 OverlappingPawnCount = 0;
	bool bOpen = false;
};
