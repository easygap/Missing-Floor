#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "IGAmbienceSoundWave.generated.h"

/** 이 웨이브 인스턴스가 렌더하는 루핑 앰비언스 레이어. */
UENUM()
enum class EIGAmbienceMode : uint8
{
	/** 조용한 실내 룸톤에 냉장고 등 가전의 교류 험이 섞여 있다. */
	RoomTone,
	/** 새벽 골목 바람이다. 느린 돌풍과 희미한 먼 울림이 있다. */
	StreetWind,
	/** 편의점 형광등 안정기 소리다. 얇고 높게 앵 하는 소리가 섞인다. */
	StoreBuzz,
	/** 밤의 4층 복도. 안정기 120Hz, 벽 사이의 공기, 멀리 도로, 가끔 창틀 휘파람. */
	CorridorNight,
	/** 계단실. 속이 빈 콘크리트의 공명 잡음, 샤프트를 타는 바람, 아주 낮은 저역. */
	Stairwell,
	/** 불법 5층. 먼지 바람, 뒤틀리는 목재, 느린 저역 맥박. */
	UpperFloor
};

/**
 * 루핑 환경음 베드를 만드는 절차적 PCM 소스다. 재생 중 할당이 늘지 않는다.
 *
 * 웨이브를 오디오 컴포넌트에 넘기기 전에 게임 스레드에서 Configure()를 불러야 한다. 그 뒤로는 노이즈와
 * 적분기 상태를 OnGeneratePCMAudio를 통해 오디오 렌더 스레드가 독점한다.
 */
UCLASS()
class INDIEGAME_API UIGAmbienceSoundWave final : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	explicit UIGAmbienceSoundWave(const FObjectInitializer& ObjectInitializer);

	/** 재생 전에 한 번 하는 설정이다. 시드가 동시에 도는 인스턴스끼리 상관이 생기지 않게 한다. */
	void Configure(EIGAmbienceMode InMode, uint32 InNoiseSeed = 0x1F123BB5u);

	virtual int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples) override;

private:
	float NextWhiteSample();

	UPROPERTY()
	EIGAmbienceMode Mode = EIGAmbienceMode::RoomTone;

	// 렌더 스레드가 소유하는 생성기 상태.
	uint64 GeneratedSampleCount = 0;
	uint32 NoiseState = 0x1F123BB5u;
	float BrownAccumulator = 0.0f;
	/** 공진 대역통과 둘의 기억. 복도·계단실·5층 베드가 쓴다. */
	float BandLowA = 0.0f;
	float BandBandA = 0.0f;
	float BandLowB = 0.0f;
	float BandBandB = 0.0f;
	float BandLowC = 0.0f;
	float BandBandC = 0.0f;
	float BandPass(float Input, float& Low, float& Band, float CenterHz, float Q) const;
};
