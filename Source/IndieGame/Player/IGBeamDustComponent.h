#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "IGBeamDustComponent.generated.h"

class UInstancedStaticMeshComponent;
class UIGDustSubsystem;
class UStaticMesh;

/**
 * 빔 속 분진 — 보고 있어서만 존재하는 먼지 알갱이.
 *
 * STORY_BIBLE_MISSING_FLOOR.md §11 V1은 손전등 빔 안에 떠 있는 석고 먼지를 요구한다.
 * 위층 사람이 최근에 몸을 끌고 지나간 자리에서는 밀도가 두 배다.
 * 두 쪽 다 중요하고, 둘째가 이것을 장식이 아니라 시스템으로 만드는 이유다.
 * **빛으로 위층 사람의 최근 경로를 읽는다.** 플레이어가 손전등을 들면 반짝이는 먼지가
 * 짙게 깔린 줄이 보이고, 마커도 외곽선도 글자도 없이 위층 사람이 어느 쪽으로 갔는지 알게 된다.
 *
 * 알갱이는 조명을 받을 뿐 발광하지 않는다. 거칠고 흰빛에 가까운 비금속 알갱이는
 * 검은 복도에서는 보이지 않고 원뿔 안에서만 환하게 타오르므로, 드러내는 일은 빔이 전부 하고
 * 어둠은 정직하게 어두운 채로 남는다. 인스턴스드 메시 드로우 하나가 구름 전체를 담당하고,
 * 손전등이 꺼져 있거나 전압이 떨어진 동안은 아무것도 틱하지 않는다.
 */
UCLASS(ClassGroup = (IndieGame), meta = (BlueprintSpawnableComponent))
class INDIEGAME_API UIGBeamDustComponent final : public USceneComponent
{
	GENERATED_BODY()

public:
	UIGBeamDustComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(
		float DeltaSeconds,
		ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	/** 구름을 드러내는 빛의 원뿔 반각(도). */
	void SetBeamCone(float OuterConeDegrees);

	/**
	 * 손전등에서 구름을 구동한다. Origin과 Direction은 빔 자체의 월드 트랜스폼이라서,
	 * 먼지가 머리가 아니라 흔들리는 빔을 따라간다.
	 * BeamStrength는 실시간 깜빡임 값이다. 약해진 빔은 아무것도 드러내지 않으므로
	 * 가장 어두운 프레임에 흰 알갱이가 떠다니지 않는다.
	 */
	void UpdateBeam(
		const FVector& Origin,
		const FVector& Direction,
		float BeamStrength);

	/** 구름을 숨기고 치워 둔다. 손전등이 꺼질 때 호출한다. */
	void ClearBeam();

	UFUNCTION(BlueprintPure, Category = "Dust")
	int32 GetActiveMoteCount() const { return ActiveMoteCount; }

	/** 평범한 공기에서는 1.0, 위층 사람이 방금 기어간 통로에서는 2.0. */
	UFUNCTION(BlueprintPure, Category = "Dust")
	float GetBeamDensityMultiplier() const { return BeamDensityMultiplier; }

	/** 평범한 복도 공기에 있는 알갱이 수. */
	static constexpr int32 BaseMoteCount = 110;

	/** 빔 전체가 새 흔적 위에 있을 때 더해지는 알갱이 수. */
	static constexpr int32 TrailMoteCount = 110;

	static constexpr int32 MaxMoteCount = BaseMoteCount + TrailMoteCount;

	/** 구름이 차지하는 빔 깊이, cm. */
	static constexpr float NearDistance = 55.0f;
	static constexpr float FarDistance = 540.0f;

private:
	struct FIGMote
	{
		FVector Location = FVector::ZeroVector;
		FVector Drift = FVector::ZeroVector;
		float SizeScale = 1.0f;
		/** 재배치 직후 0에서 자라는 시간(초). 튀어나오는 것을 막는다. */
		float FadeInSeconds = 0.0f;
		bool bSeeded = false;
	};

	/**
	 * 원뿔 안에 알갱이 하나를 놓는다. Anchor가 null이 아니면 빔이 지금 가로지르는 흔적 샘플이고,
	 * 알갱이를 그 근처에 떨어뜨린다. 늘어난 밀도가 고른 안개가 아니라
	 * 읽을 수 있는 줄이 되는 이유다.
	 */
	void RespawnMote(
		FIGMote& Mote,
		const FVector& Origin,
		const FVector& Direction,
		const FVector& Right,
		const FVector& Up,
		const FVector* Anchor);

	/** 지금 빔 볼륨 안에 있는 흔적 앵커를 다시 만든다. */
	void RefreshTrailAnchors(const FVector& Origin, const FVector& Direction);

	/** 월드 점 하나의 깊이와 원뿔 판정. OutDepth는 빔을 따라 잰 값이다. */
	bool IsInsideBeam(
		const FVector& Point,
		const FVector& Origin,
		const FVector& Direction,
		float& OutDepth) const;

	UIGDustSubsystem* ResolveDustSubsystem();

	UPROPERTY(VisibleAnywhere, Category = "Dust", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInstancedStaticMeshComponent> Motes;

	UPROPERTY(Transient)
	TObjectPtr<UIGDustSubsystem> DustSubsystem;

	TArray<FIGMote> Pool;
	TArray<FTransform> InstanceTransforms;
	TArray<FVector> TrailAnchors;
	FRandomStream Random;

	FVector BeamOrigin = FVector::ZeroVector;
	FVector BeamDirection = FVector::ForwardVector;
	float CosOuterCone = 0.0f;
	float OuterConeDegrees = 34.0f;
	float BeamDensityMultiplier = 1.0f;
	float TrailRefreshAccumulator = 0.0f;
	int32 ActiveMoteCount = 0;
	bool bBeamLit = false;
};
