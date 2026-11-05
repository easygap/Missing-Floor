#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IGMissingFloorMercyDirector.generated.h"

class AIGListenerEntity;
class AIGMissingFloorNightThreeDirector;
class UAudioComponent;
class UIGMissingFloorNarrativeSubsystem;

/** 안전망이 꺼낸 월드 반응의 종류. 메트로놈처럼 단조롭지 않게 돌아가며 쓴다. */
UENUM(BlueprintType)
enum class EIGMercyResponse : uint8
{
	None,
	/** 배관이 운다 — the riser carries water where it did not a moment ago. */
	PipeCry,
	/** 존재가 필요한 벽에 귀를 댄다 — he stops at the wall that matters. */
	EarToWall,
	/**
	 * 문 아래로 메모가 밀린다. 401호 문 밑으로 접은 메모가 나온다.
	 *
	 * 「낮에 와.」 「문 열어 둘게.」 황순금의 글씨로 두 줄이고, 퍼즐 이야기는 아니다.
	 * 새벽 4시 반에 깨어 있는 사람이 있고, 이 시간에는 문 너머로 도와줄 수 없으니
	 * 언제 도울 수 있는지 알려 주는 것이다. 그래서 같은 안전망을 되풀이하지 않고
	 * 세 번째 안전망인 황순금으로 플레이어를 보낸다. 안전망이 이어지는 고리가 이 메모다.
	 * 다음 날 낮에 황순금이 먼저 문을 연다는 §20.3의 약속과도 정확히 맞는다.
	 *
	 * 다섯 번 잡혔을 때 나오는 메모와 같은 원칙이다. 상호작용도, 외곽선도, 조사 패널도,
	 * 자막도, 목표도 없다. 아래를 내려다보면 발견하고, 월드에서 다가가 바라보면 읽는다.
	 */
	NoteUnderDoor
};

/**
 * §20.3 좌절 방지 안전망 — 자동으로 작동하는 두 가지.
 *
 * 1. 관찰 재료 증가: 새로 알아낸 것 없이 연속으로 두 번 리셋되면 환경 힌트를 하나 띄운다.
 * 2. 세계의 90초 반응: 새 소스 없이 90초가 지나면 월드가 스스로 움직인다.
 *    배관이 울거나, 위층 사람이 벽에 귀를 대러 간다.
 *
 * 세 번째 안전망은 낮의 황순금이고, 이미 월드에 있다.
 *
 * **막힌 플레이어에게 주는 것은 답이 아니라 볼 곳이다.** 여기서는 무엇을 하라고 말하지 않는다.
 * 목표를 표시하지도, 힌트를 띄우지도, 단계를 열어 주지도 않는다. 안전망이 더하는 건
 * 관찰 재료, 곧 플레이어가 마음먹으면 걸어가 볼 수 있는 일이 건물 안에서 하나 더 일어나는 것뿐이다.
 * "쉬워지는" 게 아니라 "관찰 재료가 늘어나는" 방향으로만 돕는다 (§7 난이도 보정).
 *
 * 진행은 걸은 거리가 아니라 등록한 소스 수로 잰다. 두 층을 돌아다녀도 배운 게 없다면
 * 막힌 것이고, 가만히 서서 종이에서 날짜 하나를 찾았다면 막힌 게 아니다.
 */
UCLASS()
class INDIEGAME_API AIGMissingFloorMercyDirector : public AActor
{
	GENERATED_BODY()

public:
	AIGMissingFloorMercyDirector();

	virtual void Tick(float DeltaSeconds) override;

	/** 무대가 안전망이 움직이는 데 필요한 것을 넘겨 준다. */
	void Configure(
		AIGListenerEntity* InEntity,
		AIGMissingFloorNightThreeDirector* InNightThree);

	/** 밤 루프 디렉터가 포획 리셋 때마다 호출한다. */
	void NotifyCaptureReset();

	/** 시간대가 열리고 닫힐 때 호출한다. 시계는 그 안에서만 돈다. */
	void SetHourActive(bool bActive);

	/**
	 * 울고 있는 배관을 걷는다. 연출이 정적을 만드는 자리(밤3의 대답, 밤4의
	 * 리빌)에서 부른다. 울음은 PUZZLE이라 저작 침묵이 누르지 않는다. 90초
	 * 시계도 처음으로 돌린다 — 연출이 무대를 가진 동안은 막힌 시간이 아니다.
	 */
	void FadeOutPipeCry(float FadeSeconds);

	UFUNCTION(BlueprintPure, Category = "Mercy")
	int32 GetResponseCount() const { return ResponseCount; }

	UFUNCTION(BlueprintPure, Category = "Mercy")
	int32 GetResetHintCount() const { return ResetHintCount; }

	UFUNCTION(BlueprintPure, Category = "Mercy")
	EIGMercyResponse GetLastResponse() const { return LastResponse; }

	UFUNCTION(BlueprintPure, Category = "Mercy")
	float GetSecondsWithoutNewSource() const { return StuckSeconds; }

	UFUNCTION(BlueprintPure, Category = "Mercy")
	bool IsNoteDelivered() const { return bNoteDelivered; }

	UFUNCTION(BlueprintPure, Category = "Mercy")
	bool IsNoteSliding() const { return bNoteSliding; }

	/** 메모가 지금 있는 위치. 계약 검사와 진단용. */
	FVector GetNoteLocation() const;
	/** 문 아래 메모가 지금 바닥에 보이는가. 다른 언어에서 그 글을 읽어 줄 때 본다. */
	bool IsNoteVisible() const;
	/** 배관이 우는 자리. 그 밤에 가야 할 층의 배관이다. */
	FVector ResolvePipeCryLocation() const;

	/** 테스트 하네스용. 시계를 기다리지 않고 안전망 하나를 바로 실행한다. */
	bool ForceWorldResponseForTesting();

	/** §20.3: 새 출처 없이 90초. */
	static constexpr float StuckResponseSeconds = 90.0f;

	/** §20.3-1: 2회 연속 리셋. */
	static constexpr int32 ResetsForEnvironmentHint = 2;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UIGMissingFloorNarrativeSubsystem* GetNarrative() const;

	/** 반응 하나를 실행하고, 다음에 쓸 반응을 돌려 놓는다. 실행한 것을 반환한다. */
	EIGMercyResponse FireWorldResponse();
	bool TryEarToWall();
	bool TryPipeCry();
	bool TryNoteUnderDoor();
	bool InitializeNote();
	void UpdateNoteSlide(float DeltaSeconds);

	UPROPERTY(Transient)
	TWeakObjectPtr<AIGListenerEntity> Entity;

	UPROPERTY(Transient)
	TWeakObjectPtr<AIGMissingFloorNightThreeDirector> NightThree;

	/** 401호 문 밑으로 나오는 접힌 메모. 숨겨 둔 채 한 번만 만든다. */
	UPROPERTY(Transient)
	TObjectPtr<class UStaticMeshComponent> Note;

	/** 배관 울음은 루프 파형이다. 한 번 울고 멎게 이 핸들로 걷는다. */
	TWeakObjectPtr<UAudioComponent> PipeCryVoice;
	FTimerHandle PipeCryFadeTimer;
	/** 배관 울음 횟수. 번갈아 피치를 바꾸는 데만 쓴다. */
	int32 PipeCryCount = 0;

	float StuckSeconds = 0.0f;
	float NoteSlideSeconds = 0.0f;
	bool bNoteDelivered = false;
	bool bNoteSliding = false;
	int32 LastSourceCount = -1;
	int32 ResetsSinceNewSource = 0;
	int32 ResponseCount = 0;
	int32 ResetHintCount = 0;
	EIGMercyResponse LastResponse = EIGMercyResponse::None;
	bool bHourActive = false;
};
