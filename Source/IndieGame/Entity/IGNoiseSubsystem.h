#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "IGNoiseSubsystem.generated.h"

/**
 * 마스킹을 거친 소리 하나. Radius는 소리가 닿는 거리다.
 * 반응할지는 듣는 쪽이 정할 일이고 보고하는 쪽이 정할 일이 아니다.
 */
USTRUCT(BlueprintType)
struct FIGNoiseEvent
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Noise")
	FVector Location = FVector::ZeroVector;

	/** 마스킹 이후의 크기, 0..1. 크기가 0인 이벤트는 브로드캐스트하지 않는다. */
	UPROPERTY(BlueprintReadOnly, Category = "Noise")
	float Loudness = 0.0f;

	/** 도달 거리(cm). 마스킹 이후의 크기에서 계산한다. */
	UPROPERTY(BlueprintReadOnly, Category = "Noise")
	float Radius = 0.0f;

	/** 소리를 낸 주체. 약한 참조라서 소리 기록이 보고자의 수명을 늘리지 않는다. */
	UPROPERTY()
	TWeakObjectPtr<AActor> Instigator;

	/** 소리가 난 게임 시각(일시정지 중에는 멈춘다). 최근성 판정에 쓴다. */
	UPROPERTY(BlueprintReadOnly, Category = "Noise")
	double TimeSeconds = 0.0;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FIGNoiseReportedSignature, const FIGNoiseEvent&);

/**
 * 건물의 귀. 플레이어가 의도했든 아니든 내는 소리, 곧 발소리, 문, 서랍, 떨어뜨린 소품,
 * 밸브, 망치질, 들리는 심장 소리를 전부 [0..1] 범위의 크기로 여기에 보고한다.
 * 서브시스템이 마스킹을 적용하고, 살아남은 이벤트를 듣는 쪽(위층 사람)에 브로드캐스트한다.
 *
 * 마스킹은 두 겹이다.
 *  - 험 소스: 등록된 기계 소리 베드(냉장고, 보일러, 분전반)가 가까이서 난 작은 소리를 삼킨다.
 *  - 위층 사람이 노크로 건물을 채우는 동안 올리는 전역 창: 플레이어가 안전하게 움직일 수 있는 구간.
 *
 * 서브시스템은 누가 들었는지 결정하지 않는다. 무슨 소리가 났는지만 알려 준다.
 */
UCLASS()
class INDIEGAME_API UIGNoiseSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * 소리 하나를 보고한다. Loudness는 마스킹 전 값으로, 디자인 표에서 가져온다
	 * (걷기 0.15, 문 0.35, 망치 1.0 ...). 브로드캐스트된 이벤트를 반환하고,
	 * 마스킹이 삼켰으면 크기 0인 이벤트를 반환한다.
	 */
	FIGNoiseEvent ReportNoise(
		const FVector& Location,
		float Loudness,
		AActor* Instigator = nullptr);

	/**
	 * 대본 사건이 낸 소리를 마스킹 없이 알린다. 험이 삼키는 것은 조용한 소리이고,
	 * 무너지는 자재처럼 반드시 위층 사람에게 닿아야 하는 비트가 밸브를 열어 둔 자리에서
	 * 조용히 사라지면 안 된다. 유담의 습관이 아니므로 §5.6 열지도도 데우지 않는다.
	 */
	FIGNoiseEvent ReportNoiseUnmasked(
		const FVector& Location,
		float Loudness,
		AActor* Instigator = nullptr);

	/**
	 * 근처 소리를 가리는 기계 소리를 등록한다. 등록 해제에 쓸 핸들을 반환한다.
	 * 소스는 고정된 지점이다(기계는 걷지 않는다).
	 */
	int32 RegisterHumSource(const FVector& Location, float Radius, float Masking);
	void UnregisterHumSource(int32 Handle);

	/**
	 * 위층 사람의 노크(또는 피날레의 열린 탭)가 모든 소리를 덮는 동안의 건물 전체 마스킹.
	 * 시끄러운 베드를 만드는 쪽이 소유한다.
	 */
	void SetGlobalMasking(float Masking);
	float GetGlobalMasking() const { return GlobalMasking; }

	/** Location에서 낸 소리에 적용되는 총 마스킹, 0..1. */
	UFUNCTION(BlueprintPure, Category = "Noise")
	float GetMaskingAt(const FVector& Location) const;

	/**
	 * 장롱이나 침대 밑처럼 소리가 덜 새는 자리에 들어간 사람. 위층 사람이 낸 소리는
	 * Scale배로 줄어 나간다(숨는 자리 0.55, §4). 1 이상이거나 nullptr이면 푼다.
	 * 한 번에 한 사람만 숨으므로 한 자리만 기억한다.
	 */
	void SetInstigatorMuffle(const AActor* Instigator, float Scale);
	float GetInstigatorMuffle(const AActor* Instigator) const;

	/** 코드 리스너(엔티티, 텔레메트리, 파문 HUD). */
	FIGNoiseReportedSignature OnNoiseReported;

	/**
	 * §19.8 대체 채널만 듣는 신호. 존재가 낸 사건성 소리(노크, 대답, 추격 진입,
	 * 들숨, 가까이 기는 걸음)를 노크 진동과 노크 파문에 알린다. 마스킹도 히트맵도
	 * 거치지 않고, 존재 자신과 녹음은 이 신호를 듣지 않는다. 세기는 보내는 쪽이
	 * 플레이어 자리에 닿는 만큼으로 줄여서 준다.
	 */
	FIGNoiseReportedSignature OnPresentationCue;
	void BroadcastPresentationCue(
		const FVector& Location,
		float Loudness,
		AActor* Instigator);

	/** 크기 1.0인 소리가 닿는 거리, cm. */
	static constexpr float CarryPerLoudness = 2600.0f;

	// -- §5.6 적응 청각 -----------------------------------------------------
	//
	// 존재는 소음의 누적 히트맵을 가진다. 플레이어가 자주 소리 낸 구역일수록
	// 순찰 경유 확률이 오르고, 티어3에서는 가장 뜨거운 구역에 미리 가서
	// 두드리지 않고 기다린다. 구현은 생성형이 아니라 순수 통계다 — 구역별
	// 카운트와 감쇠뿐이므로 재현 가능하고 검증 가능하다.

	/** 이 지점의 누적 열, 0~1로 정규화된 값. */
	UFUNCTION(BlueprintPure, Category = "Noise")
	float GetHeatAt(const FVector& Location) const;

	/**
	 * 가장 뜨거운 구역의 중심을 돌려준다. 동률이면 먼저 뜨거워진 구역이
	 * 이기므로 같은 플레이는 같은 매복 지점을 만든다.
	 */
	bool GetHottestZone(FVector& OutCenter, float& OutHeat) const;

	/** 밤이 끝나면 절반으로. 어제의 습관이 오늘 완전히 사라지지는 않는다. */
	void DecayHeatmapForNewNight();

	/** 회차 시작과 포획 리셋이 쓰는 완전 초기화. */
	void ResetHeatmap();

	int32 GetHeatZoneCount() const { return HeatZones.Num(); }

	/** 구역 한 변의 길이. 복도 한 구간에 대응하는 굵기다. */
	static constexpr float HeatZoneSize = 400.0f;

	/** 한 구역이 포화되는 누적 소음량. 이보다 뜨거워지지는 않는다. */
	static constexpr float HeatSaturation = 6.0f;

	/** 밤 단위 감쇠 계수. */
	static constexpr float HeatNightDecay = 0.5f;

private:
	/** 좌표를 구역 키로 접는다. 결정적이며 해시 순서에 의존하지 않는다. */
	static FIntVector ToHeatZoneKey(const FVector& Location);
	static FVector FromHeatZoneKey(const FIntVector& Key);
	void AccumulateHeat(const FVector& Location, float Loudness);

	struct FIGHumSource
	{
		int32 Handle = 0;
		FVector Location = FVector::ZeroVector;
		float Radius = 0.0f;
		float Masking = 0.0f;
	};

	struct FIGHeatZone
	{
		FIntVector Key = FIntVector::ZeroValue;
		float Heat = 0.0f;
		/** 먼저 뜨거워진 구역이 동률에서 이기도록 하는 순번. */
		int32 Serial = 0;
	};

	TArray<FIGHumSource> HumSources;
	/** 배열이라 순회 순서가 고정된다. TMap 해시 순서는 결정적이지 않다. */
	TArray<FIGHeatZone> HeatZones;
	int32 NextHumHandle = 1;
	int32 NextHeatSerial = 1;
	float GlobalMasking = 0.0f;
	TWeakObjectPtr<const AActor> MuffledInstigator;
	float InstigatorMuffleScale = 1.0f;
};
