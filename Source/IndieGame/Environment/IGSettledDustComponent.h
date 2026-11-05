#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "IGSettledDustComponent.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;
class UIGDustSubsystem;

/**
 * 분진 퇴적 — 5층의 바닥과 거기 남는 자국(§11 V2).
 *
 * 벽을 1년 동안 덮어 가리느라 떨어진 석고 가루가 이곳에 내려앉아, 눌리는 건 뭐든 붙든다.
 * 플레이어의 신발과 위층 사람이 끌고 간 팔꿈치다. 이 자국을 읽는 건 게임에서 플레이어뿐이고,
 * 그게 가치다. 똑같은 칸이 늘어선 어둡고 덜 지은 층에서는 뒤에 남은 자국만이
 * 이미 어디를 뒤졌는지 보여 주는 유일한 증거다.
 *
 * 이 필드는 자기 범위를 스스로 가지므로 보고하는 쪽이 먼지가 어디 깔렸는지 알 필요가 없다.
 * 맨 복도 타일 위의 발걸음도 보고는 되고 그려지지만 않는다.
 * 소음, 먼지, 발소리 시스템이 서로 독립으로 남는다.
 *
 * V2 데칼 계약을 따른다. 받는 평면은 바닥에서 0.15 cm 띄우고, 그림자를 드리우지 않고,
 * 콜리전이 없고, 자체 데칼도 받지 않는다.
 * 빛 색과 접촉 그림자는 월드가 계산하고, 자국은 놓인 머티리얼만 적신다.
 */
UCLASS(ClassGroup = (IndieGame), meta = (BlueprintSpawnableComponent))
class INDIEGAME_API UIGSettledDustComponent final : public USceneComponent
{
	GENERATED_BODY()

public:
	UIGSettledDustComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(
		float DeltaSeconds,
		ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	/** 먼지 영역의 평면 범위와 바닥 높이. 다른 층의 흔적은 그리지 않는다. */
	void ConfigureField(const FBox& WorldBoundsXY, float FloorZ);

	UFUNCTION(BlueprintPure, Category = "Dust")
	int32 GetDrawnFootfallCount() const { return DrawnFootfalls; }

	UFUNCTION(BlueprintPure, Category = "Dust")
	int32 GetDrawnDragCount() const { return DrawnDrags; }

	/** 필드에 범위가 생기고 자국 레이어 두 개가 모두 있으면 true. */
	UFUNCTION(BlueprintPure, Category = "Dust")
	bool IsFieldReady() const;

	/** §11 V2: 수광 평면은 벽/바닥에서 0.15cm만 띄운다. */
	static constexpr float SurfaceOffset = 0.15f;

	/** 1:1 크기의 신발 밑창. 도식화한 화살표가 아니라 실제 자국이다. */
	static constexpr float FootfallLengthCentimeters = 27.0f;
	static constexpr float FootfallWidthCentimeters = 10.0f;

	/** 끌린 몸통은 길이보다 훨씬 넓게 번진다. */
	static constexpr float DragLengthCentimeters = 62.0f;
	static constexpr float DragWidthCentimeters = 44.0f;

private:
	void RebuildMarks();
	UInstancedStaticMeshComponent* CreateMarkLayer(
		const TCHAR* Name,
		UMaterialInterface* Material);

	UPROPERTY()
	TObjectPtr<UStaticMesh> MarkPlaneMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> FootfallMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> DragMaterial;

	UPROPERTY(VisibleAnywhere, Category = "Dust", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInstancedStaticMeshComponent> Footfalls;

	UPROPERTY(VisibleAnywhere, Category = "Dust", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInstancedStaticMeshComponent> Drags;

	UPROPERTY(Transient)
	TObjectPtr<UIGDustSubsystem> DustSubsystem;

	FBox FieldBounds = FBox(ForceInit);
	float FieldFloorZ = 0.0f;
	int32 DrawnFootfalls = 0;
	int32 DrawnDrags = 0;
	uint64 LastPrintRevision = 0;
	bool bPrintsDirty = true;
	bool bFieldConfigured = false;
};
