#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IGMissingFloorNightTwoBeatDirector.generated.h"

class AIGListenerEntity;
class AIGMissingFloorEvidence;
class AIGPlayerCharacter;
class AIGPrologueWorldScene;
class UAudioComponent;
class UIGMissingFloorNarrativeSubsystem;
class UIGNoiseSubsystem;
class UIGRecordingSubsystem;

DECLARE_MULTICAST_DELEGATE(FIGNightTwoReturnedSignature);

/** 비트 2-5의 진행 단계. 2-1과는 별개이고 같은 밤만 공유한다. */
UENUM()
enum class EIGNightTwoReturnStage : uint8
{
	/** T7이 아직 확정되지 않았거나 밤2가 아니다. */
	Idle,
	/**
	 * 밑장은 이미 읽었는데 둘째 밤의 목표가 남았다. 첫째 밤에 관리실을 먼저
	 * 풀었거나, 풀고 나서 05:30을 넘긴 되풀이 밤이다. 관리실에 다시 들어서면
	 * 귀환이 걸린다.
	 */
	AwaitingBooth,
	/** T7이 들어왔다. 붕괴는 유담이 부스에서 나오기를 기다린다. */
	AwaitingExit,
	/** 낙하물 dropped, the building heard it twice, and she has to get home. */
	Chased,
	/** 403호 안으로 돌아왔다. 이 밤의 목표는 끝났고, 이걸로 밤이 끝난다. */
	Home
};

/** 비트 2-1의 진행 단계. */
UENUM()
enum class EIGNightTwoBeatStage : uint8
{
	/** 밤2가 아니거나 이미 소진된 비트. */
	Idle,
	/** 04:30이 지났고 첫 노크가 곧 온다. */
	Opening,
	/** 노크가 한 번 들렸다. 유담에게는 문구멍이 있고, 그걸 쓸 이유도 있다. */
	AwaitingPeephole,
	/** 유담이 위층 사람을 봤다. 이제 안내되는 동작은 바닥에 둔 폰이다. */
	AwaitingPhone,
	/** 노크 3연, 기다림, 끌려가는 소리 — and the tape is running. */
	Answering,
	/** 재생을 마쳤다. 이번 회차에서는 다시 나오지 않는다. */
	Spent
};

/**
 * 밤2 비트 2-1 「문 하나를 사이에 둔 첫 대면」
 * (STORY_BIBLE_MISSING_FLOOR.md §8 밤2, 【S】0.7).
 *
 * 04:30. 이번엔 노크가 403호 현관문에서 난다. 문구멍 — 복도에 위층 사람이 있다.
 * 유담이 폰 녹음을 켜고 문에 대어 둔다. 문 너머 노크 3연, 기다림,
 * 끌려가는 소리.
 *
 * 밤1은 거리를 두고 규칙을 가르쳤다. 계단실에 있는 무언가가 복도 하나 떨어져 있었다.
 * 이 비트는 그 거리를 없애고 강철 문 하나만 남긴다. 플레이어가 근처에 있는 정도를 넘어
 * 누군가에게 찾아지는 것은 이것이 처음이다.
 *
 * §5.5의 트리거이기도 하다. 녹음 규칙에는 테이프에 담겨서 거부할 만한 무언가가 있어야 하고,
 * 원래 설계가 걸어 두는 시점이 바로 여기다. 유담은 자기 집 문 앞에서 그 소리를 듣고
 * 증거를 만들기로 한다. 이 디렉터가 생기기 전에는 폰이 플레이어가 알아서 떠올려야 하는
 * 소품이어서, 아침 재생에 유담의 발소리만 담기는 일이 쉽게 생겼다.
 * 비트의 형식만 있고 내용이 없었다.
 *
 * 모든 단계는 조건으로 막지 않고 기다려 준다. 문구멍을 끝내 들여다보지 않거나
 * 폰을 내려놓지 않는 플레이어도 노크 세 번과 끌려가는 소리는 듣는다.
 * 다만 테이프에는 남지 않는다. 월드가 계속 움직여야 한다는 §20.3의 규칙은
 * 퍼즐뿐 아니라 비트에도 적용된다.
 *
 * 문 밖의 인물은 진짜 엔티티를 텔레포트해 두 지점 경로를 준 것이고,
 * 1-4가 계단실 목격을 연출하는 방식과 같다.
 * 그래서 비트 중에 문을 열면 위층 사람이 실제로 거기 서 있다.
 */
UCLASS(NotBlueprintable, Transient)
class INDIEGAME_API AIGMissingFloorNightTwoBeatDirector : public AActor
{
	GENERATED_BODY()

public:
	AIGMissingFloorNightTwoBeatDirector();

	/** 이미 지어진 403호에 문구멍을 만들고 경로를 받는다. */
	bool Configure(
		AIGPrologueWorldScene* InScene,
		AIGListenerEntity* InEntity,
		AIGPlayerCharacter* InPlayer,
		const TArray<FVector>& InCorridorPatrolPoints);

	/** 시간대 경계. 밤2는 비트를 걸어 두고 다른 밤은 해제한다. */
	void SetHourActive(bool bHourActive);

	/**
	 * 비트 2-5 「귀환 추격」을 걸어 둔다 — T7이 확정된 순간에 불린다.
	 *
	 * §8의 밤2는 종이가 스스로 모순되는 지점에서 끝나지 않는다. 끝은 403호 문 앞이고,
	 * 집으로 가는 길이 밤에서 가장 시끄러운 1분이다. 부스를 나서면 쌓아 둔 짐이 무너지고,
	 * 건물이 그 소리를 두 번 듣고, 소리 둘이면 누군가가 있는 것이다.
	 * 그래서 별도의 추격 코드 없이 진짜 AI가 CHASE에 들어가고,
	 * 1-5가 INVESTIGATE를 얻는 방식과 같다. 【S】0.95이고, §10의 추격 큐가 게임에서 처음 쓰인다.
	 *
	 * 이것이 생기기 전에는 T7이 확정되는 순간 밤이 완료 처리됐고,
	 * 플레이어는 관리실 안에서 곧장 새벽으로 풀려나 비트 전체가 건너뛰어졌다.
	 */
	/**
	 * bWithConclusion이면 장부를 맞춘 결론과 「403호까지」 두 줄을 먼저 띄운다. 관리실 안쪽 방
	 * 장면(짐 줄기 감독)이 결론을 먼저 띄운 뒤 나서는 순간에 부를 때는 false다.
	 */
	void ArmReturnChase(bool bWithConclusion = true);
	/** 관리인이 잡아 집 문 앞까지 데려다 놓았다. 그 밤은 집에 돌아온 것으로 끝난다. */
	void CompleteReturnAfterEscort();

	/**
	 * 잡히면 403호 현관에서 깨어날 수도 있다(손님, 관리인). 그것이 「집에 도착」으로
	 * 세어지면 잡히는 것이 목표 달성이 되어 버리므로, 잡힌 뒤에는 한 번 밖으로
	 * 나갔다 와야 다시 집으로 인정한다.
	 */
	void NotifyCaptureReset();

	/** 한 번만 발생한다. 유담이 403호 안으로 돌아온 순간이며, 이것이 밤2를 끝낸다. */
	FIGNightTwoReturnedSignature OnReturnedHome;

	// -- 프로브와 계약 검사용 기록 ---------------------------
	EIGNightTwoBeatStage GetStage() const { return Stage; }
	bool HasPlayed() const { return bPlayed; }
	/** 403호 밖 복도에 위층 사람이 서 있는 동안 true. */
	bool IsFigureAtDoor() const { return bFigureStaged; }
	/** 밤 촬영(-IGNightCapture) 전용. 노크를 기다리지 않고 위층 사람을 문 옆 벽에 엎드리게 하고, 끝나면 거둔다. */
	void StageFigureForCapture() { StageFigure(); }
	void ReleaseFigureForCapture() { ReleaseFigure(); }
	AIGMissingFloorEvidence* GetPeephole() const { return Peephole; }
	int32 GetKnockCount() const { return KnockCount; }
	/** 노크 세 번이 닿았을 때 폰이 녹음 중이었으면 true. */
	bool WasRecordingDuringAnswer() const { return bRecordedAnswer; }

	EIGNightTwoReturnStage GetReturnStage() const { return ReturnStage; }
	/** 붕괴가 떨어지고 건물이 그 소리를 두 번 들었으면 true. */
	bool HasReturnChaseFired() const { return bReturnChaseFired; }
	/** 포획 리셋 뒤 403호 밖으로 나갔다 돌아오는 일이 아직 남았으면 true. */
	bool IsReturnOwedAnotherTrip() const { return bMustLeaveHomeAgain; }

	/** 테스트 하네스용. 인내 타이머를 기다리지 않고 비트를 진행한다. */
	void AdvanceForTesting();

	/** 비트별 【S】 값. §8 표에서 그대로 가져왔다. */
	static constexpr float ScareAmount = 0.7f;
	static constexpr float ChaseScareAmount = 0.95f;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void AdvanceStage();
	void EnterStage(EIGNightTwoBeatStage NextStage);
	void AdvanceReturn();
	void PlayMaterialCollapse();
	bool IsPlayerInsideUnit403() const;
	bool IsPlayerOutsideBooth() const;
	bool IsPlayerInsideBooth() const;
	/**
	 * 되풀이 밤의 귀환 다시 걸기. P2 신호는 세션에 한 번만 나가서, 그 신호를 이미
	 * 써 버린 밤2는 끝낼 길이 없었다. 밤3의 RearmReturnPassForRepeatedNight와 같은
	 * 자리에서 저장된 사실로 다시 건다.
	 */
	void RearmReturnIfOwed();
	void PlayFirstKnock();
	void PlayAnswer();
	/** 3연의 철문 녹음 한 타. 0.62초 간격으로 스스로 다음 타를 건다. */
	void PlayAnswerSteelHit();
	/** 3연 첫 타 뒤에 들이켜는 숨. 녹음 중이면 공백 한가운데 이것만 남는다. */
	void PlayAnswerGasp();
	void PlayDragAway();
	/** 끌려가는 소리를 계단코어 쪽으로 옮긴다. */
	void AdvanceDragAway();
	void StageFigure();
	void ReleaseFigure();
	void HandlePeepholeExamined(AIGMissingFloorEvidence* Evidence);
	/**
	 * 문구멍 뒤 1.4초. 복도는 캄캄한데 위층 사람은 선 사람의 눈높이에 없다 — 문 바로
	 * 아래에서 석고가 갈라진다. 위층 사람이 실제로 거기 있을 때만 난다. 그다음에
	 * 폰을 가리키는 말이 온다.
	 */
	void PlayPeepholeAftermath();
	/** 2-4의 한기. T7 뒤 관리실 위층 바닥이 한 번 운다 — 곧 무너질 자리의 예고. */
	void PlayReturnChill();

	UIGMissingFloorNarrativeSubsystem* GetNarrative() const;
	UIGNoiseSubsystem* GetNoise() const;
	UIGRecordingSubsystem* GetRecording() const;

	UPROPERTY(Transient)
	TWeakObjectPtr<AIGPrologueWorldScene> Scene;

	UPROPERTY(Transient)
	TWeakObjectPtr<AIGListenerEntity> Entity;

	UPROPERTY(Transient)
	TWeakObjectPtr<AIGPlayerCharacter> Player;

	UPROPERTY(Transient)
	TObjectPtr<AIGMissingFloorEvidence> Peephole;

	TArray<FVector> CorridorPatrolPoints;

	FTimerHandle StageTimer;
	FTimerHandle ReturnTimer;
	FTimerHandle CollapseTimer;
	/** 끌려가는 소리를 복도 끝에서 멎게 하는 시계. 루프 파형이라 잘라 줘야 한다. */
	FTimerHandle DragFadeTimer;
	FTimerHandle DragMoveTimer;
	FTimerHandle AnswerKnockTimer;
	FTimerHandle AnswerGaspTimer;
	FTimerHandle PeepholeTimer;
	/** 두 번째 충돌 뒤 판재에서 가루가 떨어지는 시각. */
	FTimerHandle CollapseDustTimer;
	FTimerHandle ReturnChillTimer;
	TWeakObjectPtr<UAudioComponent> DragAwayLoop;
	float DragElapsedSeconds = 0.0f;
	int32 AnswerSteelHits = 0;
	/** 폰을 가리키는 말은 한 번만. 문구멍을 안 본 사람에게는 이것이 유일한 줄이다. */
	bool bPhoneNudged = false;
	EIGNightTwoBeatStage Stage = EIGNightTwoBeatStage::Idle;
	EIGNightTwoReturnStage ReturnStage = EIGNightTwoReturnStage::Idle;
	float StageSeconds = 0.0f;
	int32 KnockCount = 0;
	bool bPlayed = false;
	bool bFigureStaged = false;
	bool bPeepholeSeen = false;
	bool bRecordedAnswer = false;
	bool bReturnChaseFired = false;
	bool bMustLeaveHomeAgain = false;
};
