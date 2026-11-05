#pragma once

#include "CoreMinimal.h"
#include "Interaction/IGDoorAnimation.h"
#include "Interaction/IGInteractableActor.h"
#include "IGFridge.generated.h"

class AIGFridge;
class UAudioComponent;
class UMaterialInterface;
class UPointLightComponent;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FIGFridgeInspectedSignature,
	AIGFridge*, Fridge);

/**
 * 작은 원룸용 냉장고. 문이 애니메이션으로 열리고 안쪽이 드러난다.
 * 문이 처음 다 열리면 '물이 없다'는 살펴보기 독백을 정확히 한 번 내고,
 * 정해 둔 스토리 상태를 기록한다.
 */
UCLASS(Blueprintable)
class INDIEGAME_API AIGFridge : public AIGInteractableActor
{
	GENERATED_BODY()

public:
	AIGFridge();
	virtual void Tick(float DeltaSeconds) override;

	/** 냉장고 안에 놓는 직접 만든 소품(Scripts/generate_meshes.py 참고). */
	struct FIGFridgeContentMeshes
	{
		UStaticMesh* KimchiTub = nullptr;
		UStaticMesh* MilkCarton = nullptr;
		UStaticMesh* SojuBottle = nullptr;
	};

	/** 안에 넣을 회전체 소품을 받는다. ConfigurePrototypeVisuals보다 먼저 호출한다. */
	void SetContentMeshes(const FIGFridgeContentMeshes& InContentMeshes)
	{
		ContentMeshes = InContentMeshes;
	}

	/** 그레이박스 껍데기를 만든다. BeginPlay 전이나 도중에 한 번 호출해도 안전하다. */
	void ConfigurePrototypeVisuals(
		UStaticMesh* CubeMesh,
		UStaticMesh* CylinderMesh,
		UMaterialInterface* BodyMaterial,
		UMaterialInterface* InteriorMaterial,
		UMaterialInterface* HandleMaterial,
		UMaterialInterface* GlassMaterial,
		UMaterialInterface* MetalMaterial,
		UMaterialInterface* AccentRedMaterial,
		UMaterialInterface* AccentYellowMaterial,
		UMaterialInterface* BottleGreenMaterial);

	UFUNCTION(BlueprintPure, Category = "Fridge")
	bool IsDoorOpen() const { return bDoorOpen; }

	UFUNCTION(BlueprintPure, Category = "Fridge")
	bool HasBeenInspected() const { return bInspectionDone; }

	/** World-space transform of the middle interior shelf surface. */
	UFUNCTION(BlueprintPure, Category = "Fridge")
	FTransform GetInteriorShelfTransform() const;

	/** Unscaled hinge pivot; dressing attached here follows the door swing. */
	UFUNCTION(BlueprintPure, Category = "Fridge")
	USceneComponent* GetDoorPivot() const { return DoorPivot; }

	/** Marks the reveal as consumed without side effects (checkpoint restore). */
	UFUNCTION(BlueprintCallable, Category = "Fridge")
	void ApplyRestoredInspectedState();

	/**
	 * Rebinds the empty-fridge reveal to a chapter-specific story state and
	 * inner-voice line. Invalid tags leave the current tag unchanged.
	 */
	UFUNCTION(BlueprintCallable, Category = "Fridge|Story")
	void ConfigureChapterState(
		FGameplayTag InInspectedStateTag,
		const FText& InInspectionThought);

	UPROPERTY(BlueprintAssignable, Category = "Fridge|Events")
	FIGFridgeInspectedSignature OnFridgeInspected;

	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual void CompleteInteraction_Implementation(const FIGInteractionContext& Context) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fridge|Components")
	TObjectPtr<USceneComponent> FridgeRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fridge|Components")
	TObjectPtr<USceneComponent> DoorPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fridge|Components")
	TObjectPtr<UStaticMeshComponent> DoorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fridge|Components")
	TObjectPtr<UStaticMeshComponent> HandleMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fridge|Components")
	TObjectPtr<UPointLightComponent> InteriorLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fridge|Components")
	TObjectPtr<UAudioComponent> HumAudioComponent;

	/** 완전히 열렸을 때 문 피벗에 주는 yaw (양수면 로컬 -X/+Y 쪽으로 열린다). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fridge", meta = (ClampMin = "-179.0", ClampMax = "179.0"))
	float OpenYaw = 118.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fridge", meta = (ClampMin = "0.05", Units = "s"))
	float DoorAnimDuration = 0.85f;

	/** 문이 다 열리고 나서 빈 선반을 깨닫기까지의 지연. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fridge", meta = (ClampMin = "0.0", Units = "s"))
	float InspectionDelay = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fridge|Story")
	FGameplayTag InspectedStateTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fridge|Story")
	FText InspectionThought;

private:
	void BeginDoorSwing(bool bOpen);
	void HandleInspectionTimer();
	void UpdateHumIntensity();

	TArray<TObjectPtr<UStaticMeshComponent>> ShellMeshes;
	FIGFridgeContentMeshes ContentMeshes;
	FIGDoorAnimation DoorAnimation;
	FTimerHandle InspectionTimerHandle;
	FVector InteriorShelfLocalCenter = FVector::ZeroVector;
	bool bDoorOpen = false;
	bool bInspectionDone = false;
	bool bVisualsConfigured = false;
};
