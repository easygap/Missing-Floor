#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "IGRecordingSubsystem.generated.h"

class UAudioComponent;
class UIGNoiseSubsystem;
struct FIGNoiseEvent;

/** 폰이 향한 소리 하나와, 기계가 그걸 남겼는지. */
struct FIGRecordedSound
{
	/** 녹음이 시작된 시점부터의 초. */
	float OffsetSeconds = 0.0f;

	/** 건물이 들은 마스킹 이후의 크기. */
	float Loudness = 0.0f;

	/**
	 * 이 소리를 지웠을 때 생기는 공백의 길이. §5.5는 침묵이 대체한 소리와 정확히
	 * 같은 길이이기를 바라므로, 테이프에 남지 못하는 소리도 길이는 기록한다.
	 */
	float DurationSeconds = 0.0f;

	/** True when the machine refused it: 그 시간의 소리. */
	bool bSuppressed = false;

	/**
	 * 위층 사람이 낸 소리. 규칙이 서 있는 동안은 전부 bSuppressed이고, 밤4에 벽이
	 * 열린 뒤에만 테이프에 남는다. 한 번의 기록이 한 번의 타격으로 그려지므로
	 * 두 번 두드린 대답은 두 번 적는다.
	 */
	bool bFromEntity = false;

	/** 유담의 숨. 발소리 틱이 아니라 들이켜는 숨으로 그린다. */
	bool bBody = false;
};

/**
 * §5.5 기록되지 않는 시간 — 녹음 규칙.
 *
 * '그 시간'의 소리는 어떤 기계에도 담기지 않는다. 한 밤을 재생하면 테이프에는
 * 유담의 발소리와 숨소리가 남고, **노크가 있던 만큼의 정적**이 남는다.
 * 그 밖에는 편집하지 않는다. 공백이 곧 지워진 것의 모양이다.
 *
 * §14에 따라 실제 오디오 캡처가 아니다. 소음 이벤트 로그를 하나의 절차적 파형으로
 * 다시 재생하는 것이라서 정적을 정확하게 맞출 수 있다.
 * 지워진 이벤트는 음표를 더하지 않고 길이만 타임라인에 남긴다.
 *
 * 이 규칙은 한 번에 세 가지 일을 한다(§5.5). 유담이 경찰에 파일을 건넬 수 없는 이유,
 * 그래서 조사할 수 있는 증거가 종이와 물리적 흔적인 이유, 그리고 기록이 없는 범죄는
 * 일어나지 않은 범죄라고 믿으며 목한수가 1년을 버틴 이유다.
 *
 * 밤2에 심고, 밤4에 벽이 열린 직후에 딱 한 번 푼다. 그 시간이 끝나기 때문이다.
 * 유담의 폰이 처음으로 남기는 소리가 결말 A가 신고하는 내용이다.
 */
UCLASS()
class INDIEGAME_API UIGRecordingSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** 폰을 걸어 둔다. 이전 테이크는 버린다. 유담은 메모 하나를 계속 다시 쓴다. */
	UFUNCTION(BlueprintCallable, Category = "Recording")
	void StartRecording();

	/** 테이크를 폰에 남겨 재생할 수 있게 둔다. */
	UFUNCTION(BlueprintCallable, Category = "Recording")
	void StopRecording();

	UFUNCTION(BlueprintPure, Category = "Recording")
	bool IsRecording() const { return bRecording; }

	/** 테이크가 있으면 true. 그 안에 살아남은 게 있든 없든 상관없다. */
	UFUNCTION(BlueprintPure, Category = "Recording")
	bool HasTake() const { return Recorded.Num() > 0 || TakeSeconds > 0.0f; }

	/**
	 * 폰 자체 스피커로 Location에서 테이크를 재생한다. 재생할 게 없으면 false를 반환한다.
	 * 발췌는 가장 긴 거부를 중심으로 만들어서, 플레이어가 듣는 것이 공백이 되게 한다.
	 */
	bool PlayBack(const FVector& Location);

	/** 테이크를 버린다. */
	UFUNCTION(BlueprintCallable, Category = "Recording")
	void ClearTake();

	/**
	 * 기계가 그 시간의 소리를 아직 남기고 있는지. 밤4 벽이 열릴 때까지는 게임 내내 false다.
	 * 저장하지 않고 파생해서 세이브와 어긋날 일이 없다.
	 */
	UFUNCTION(BlueprintPure, Category = "Recording")
	bool IsRuleLifted() const;

	/**
	 * 위층 사람이 낸 소리를 테이프에 직접 올린다. 소음 버스를 거치지 않는다 — 위층 사람이
	 * 자기 노크를 듣고 자기를 쫓거나 열지도를 데우면 안 된다. 순찰 노크가
	 * 테이프에 구멍을 남기는 것은 이 길 하나뿐이다.
	 */
	void RecordEntitySound(const FVector& Location, float Loudness, AActor* Instigator);

	/**
	 * 유담의 소리를 소음 버스를 거치지 않고 테이프에 적는다. 숨은 위층 사람이 듣는
	 * 소리가 아니라서 소음 이벤트가 없고, 폰을 내려놓는 소리는 녹음이 켜지기
	 * 한 틱 전에 보고된다. 둘 다 이 길이 아니면 테이프에 없다.
	 */
	void RecordPlayerBody(float Loudness, bool bBreath = true);

	/**
	 * 폰이 놓인 자리. StartRecording 뒤에 부른다. 켜 둔 폰은 제 둘레만 듣는다 —
	 * 다른 층의 발소리는 담기지 않고 먼 발소리는 작게 담긴다. 위층 사람의 소리는
	 * 거리와 상관없이 적는다. 테이프에 남기는 것이 소리가 아니라 길이라서다.
	 */
	void SetMicrophoneLocation(const FVector& Location);

	/**
	 * 방금 튼 발췌가 둘러싼 순간(가장 긴 거부, 규칙이 풀렸다면 처음 담긴 위층 사람의
	 * 소리)이 끝나는 재생 시각. 그런 순간이 없는 테이프면 -1.
	 */
	float GetLastExcerptFocusEndSeconds() const { return LastExcerptFocusEndSeconds; }
	/** 방금 튼 발췌의 길이. */
	float GetLastPlaybackSeconds() const { return LastPlaybackSeconds; }

	// -- 프로브와 계약 검사용 기록 ---------------------------
	int32 GetRecordedCount() const { return Recorded.Num(); }
	int32 GetSuppressedCount() const;
	int32 GetSurvivingCount() const;
	/** 거부된 소리를 대신한 정적의 총 길이(초). */
	float GetSuppressedSeconds() const;
	float GetTakeSeconds() const { return TakeSeconds; }
	/** 스피커로 내보낸 테이크 수. 장치가 있었는지는 상관없다. */
	int32 GetPlaybackCount() const { return PlaybackCount; }

	/** 테스트 하네스용. 월드에 엔티티가 없어도 이벤트 하나를 기록한다. */
	void RecordForTesting(float OffsetSeconds, float Loudness, bool bFromEntity);

	/** 이보다 긴 테이크는 첫 거부 부근에서 발췌한다. */
	static constexpr float MaximumPlaybackSeconds = 16.0f;

	/** 이 아래면 유담 자신의 몸에서 나는 소리라서 항상 남는다. */
	static constexpr float BreathLoudnessFloor = 0.02f;

private:
	void HandleNoiseReported(const FIGNoiseEvent& Event);
	bool ShouldSuppress(const FIGNoiseEvent& Event) const;
	void AddToTake(const FIGRecordedSound& Sound);
	float GetTakeOffsetNow() const;

	UPROPERTY(Transient)
	TObjectPtr<UIGNoiseSubsystem> NoiseSubsystem;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> PlaybackComponent;

	TArray<FIGRecordedSound> Recorded;
	FDelegateHandle NoiseHandle;
	double RecordingStartSeconds = 0.0;
	float TakeSeconds = 0.0f;
	int32 PlaybackCount = 0;
	bool bRecording = false;
	FVector MicrophoneLocation = FVector::ZeroVector;
	bool bHasMicrophoneLocation = false;
	float LastExcerptFocusEndSeconds = -1.0f;
	float LastPlaybackSeconds = 0.0f;
};
