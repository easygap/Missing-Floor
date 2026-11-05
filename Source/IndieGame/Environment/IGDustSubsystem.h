#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "IGDustSubsystem.generated.h"

/**
 * 공기가 휘저어진 곳 하나와 그 세기. 세기는 시간이 지나며 줄어들고,
 * 호출하는 쪽은 원본이 아니라 감쇠된 값을 읽는다.
 */
struct FIGDustDisturbance
{
	FVector Location = FVector::ZeroVector;

	/** 보고된 세기, 0..1. 시간 경과는 조회할 때 적용한다. */
	float Strength = 0.0f;

	/** 휘저어진 월드 시간. */
	double TimeSeconds = 0.0;
};

/** 가라앉은 먼지를 누른 것의 종류. 둘 다 회백색을 남기지만 모양이 다르다. */
enum class EIGDustPrintKind : uint8
{
	/** 신발. 낱개로 쌍을 이루고, 플레이어가 가던 방향을 가리킨다. */
	Footfall,
	/** 위층 사람의 팔꿈치와 끌리는 몸무게. 길게 번지고 방향이 거의 없다. */
	Drag
};

/** 이미 가라앉은 먼지에 남은 자국 하나. */
struct FIGDustPrint
{
	FVector Location = FVector::ZeroVector;
	float YawDegrees = 0.0f;
	EIGDustPrintKind Kind = EIGDustPrintKind::Footfall;
};

/**
 * 공기 중 석고 가루 — the building's other memory.
 *
 * 위층 사람이 벽 사이를 기어 지나가면 미장이 부스러져 가루가 뜬다. 그 가루는
 * 어두운 복도에서 보이지 않고, 손전등 빔을 통과할 때만 반짝인다. 그래서 이
 * 서브시스템은 조명 장식이 아니라 정보다: 플레이어는 빛을 들어 위층 사람이 방금
 * 어디를 지나갔는지 읽는다 (STORY_BIBLE_MISSING_FLOOR.md §11 V1).
 *
 * UIGNoiseSubsystem과 대칭으로 설계했다. 존재가 흔적을 보고하고, 렌더가 그
 * 자리의 밀도를 질의한다. 어느 쪽도 상대를 알지 않으며, 이 서브시스템은
 * 아무것도 틱하지 않는다 — 감쇠는 질의 시점에 계산된다.
 */
UCLASS()
class INDIEGAME_API UIGDustSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * 무언가 여기를 끌고 지나갔다는 것을 기록한다. 가장 최근 샘플의 MergeDistance 안에서
	 * 반복된 보고는 새로 쌓지 않고 그 샘플을 갱신한다.
	 * 그래서 느리게 기는 흔적이 뭉개진 선이 아니라 읽을 수 있는 점선으로 남는다.
	 */
	void ReportDisturbance(const FVector& Location, float Strength = 1.0f);

	/**
	 * Location의 공기가 얼마나 더 짙은지. 1.0은 평범한 복도 공기이고,
	 * MaxDensityMultiplier는 위층 사람이 방금 기어간 통로다.
	 */
	UFUNCTION(BlueprintPure, Category = "Dust")
	float GetDensityMultiplierAt(const FVector& Location) const;

	/**
	 * 구 안의 살아 있는 샘플을 최신순으로, 시간 경과를 Strength에 이미 반영해서 돌려준다.
	 * 세기가 0인 샘플은 반환하지 않는다.
	 */
	void CollectDisturbances(
		const FVector& Center,
		float Radius,
		TArray<FIGDustDisturbance>& OutSamples) const;

	/**
	 * 포획 리셋은 시간을 04:30으로 되돌리므로 공기도 잊어야 한다.
	 * 그렇지 않으면 리셋된 플레이어가 이미 없어진 길을 읽게 된다(§5.4).
	 */
	void ClearDisturbances();

	/** 지금 세기가 남아 있는 샘플 수. 진단과 계약 검사용. */
	UFUNCTION(BlueprintPure, Category = "Dust")
	int32 GetLiveDisturbanceCount() const;

	// -- §11 V2 분진 퇴적 ---------------------------------------------------
	//
	// 공중 먼지는 지난 1분 동안 위층 사람이 어디를 지나갔는지를 알려 준다.
	// 이쪽은 느린 기록이다. 5층에 이미 내려앉은 먼지는 시간대가 다시 시작될 때까지
	// 자국을 붙들고 있다. 같은 증거의 두 시간 척도이고, 플레이어도 자기 자국을 남긴다.
	// 이미 어디를 뒤졌는지 읽을 수 있다는 것이 요점이다. 위층 사람은 앞을 못 보니
	// 읽을 사람은 플레이어뿐이다. 스스로 그린 지도다.

	/**
	 * 가라앉은 먼지에 자국을 찍는다. 보고하는 쪽은 먼지가 실제로 어디에 깔려 있는지 알 필요가 없다.
	 * 이 자국을 그리는 필드가 자기 범위로 걸러내므로,
	 * 맨 타일 위의 발걸음도 기록은 되고 그려지지만 않는다.
	 */
	void ReportSettledPrint(
		const FVector& Location,
		float YawDegrees,
		EIGDustPrintKind Kind);

	/** 살아 있는 자국 전부, 오래된 것부터. 렌더러가 꼬리를 흐리게 할 수 있다. */
	void CollectSettledPrints(TArray<FIGDustPrint>& OutPrints) const;

	/** 개수가 같아도 위치 갱신이나 오래된 자국 교체가 있으면 바뀐다. */
	uint64 GetSettledPrintRevision() const { return SettledPrintRevision; }

	/** 리셋은 시간을 04:30으로 되돌리고, 바닥도 같이 되돌린다. */
	void ClearSettledPrints();

	UFUNCTION(BlueprintPure, Category = "Dust")
	int32 GetSettledPrintCount() const { return SettledPrints.Num(); }

	/** 링 버퍼 용량. 5층을 수색하는 걸음으로 마흔 걸음쯤. */
	static constexpr int32 MaxSettledPrints = 96;

	/** 이보다 가까운 자국은 쌓이지 않고 대체된다. */
	static constexpr float PrintMergeDistance = 26.0f;

	/**
	 * 휘저은 흔적이 읽히는 시간. 위층 사람이 지나가는 소리를 들은 플레이어가
	 * 아직 불을 비춰 보고 흔적을 읽을 수 있을 만큼은 길고,
	 * 복도가 영구히 지도처럼 남지 않을 만큼은 짧다.
	 */
	static constexpr float DisturbanceLifetimeSeconds = 52.0f;

	/** 샘플 하나가 공기를 짙게 하는 반경, cm. */
	static constexpr float DisturbanceRadius = 165.0f;

	/** §11 V1: 존재가 지나간 자리는 모트 밀도 2배. Exactly twice, never more. */
	static constexpr float MaxDensityMultiplier = 2.0f;

	/** 가장 최근 샘플에서 이보다 가까운 보고는 그 샘플을 제자리에서 갱신한다. */
	static constexpr float MergeDistance = 42.0f;

	/** 링 버퍼 용량. 40 cm 간격이면 기어간 통로 약 19 m. */
	static constexpr int32 MaxDisturbances = 48;

private:
	/** 완전히 감쇠한 샘플을 버린다. 보고와 수집 경로에서 호출한다. */
	void PruneExpired() const;

	double GetNow() const;

	/** const 조회가 죽은 샘플을 지나가면서 치울 수 있게 mutable이다. */
	mutable TArray<FIGDustDisturbance> Disturbances;

	/** 오래된 것부터. 가라앉은 먼지는 시간이 아니라 시간대가 바뀔 때만 사라진다. */
	TArray<FIGDustPrint> SettledPrints;
	uint64 SettledPrintRevision = 0;
};
