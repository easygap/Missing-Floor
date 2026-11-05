#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Narrative/IGMissingFloorNarrativeTypes.h"
#include "IGMissingFloorNightThreeDirector.generated.h"

class AIGDoorLatch;
class AIGHidingSpot;
class AIGListenerEntity;
class AIGMissingFloorEvidence;
class AIGPlayerCharacter;
class AIGPrologueWorldScene;
class AIGReadableNote;
class AIGSeoRecorder;
class AIGSwingDoor;
class UAudioComponent;
class UStaticMeshComponent;
class UIGMissingFloorNarrativeSubsystem;

DECLARE_MULTICAST_DELEGATE(FIGNightThreeSolvedSignature);
DECLARE_MULTICAST_DELEGATE(FIGNightThreeReturnedSignature);
DECLARE_MULTICAST_DELEGATE(FIGNightThreeSeoDroppedSignature);

/** 비트 3-7의 진행 단계. */
UENUM()
enum class EIGNightThreeReturnStage : uint8
{
	/** T9가 아직 안 들어왔거나 밤3이 아니다. */
	Idle,
	/** 위층 사람이 계단실과 유담네 문 사이 복도에 서 있다. */
	Passing,
	/** 403호 안으로 돌아왔다. 이 밤의 목표는 끝났다. */
	Home
};

/** 낮의 서일영 한 컷이 어디까지 왔는가. 반사 정보가 필요 없는 내부 상태다. */
enum class EIGDistantSeoStage : uint8
{
	/** 낮이 아니거나, 이미 한 번 보였다. */
	Idle,
	/** 편의점에 들어서기를 기다린다. */
	Armed,
	/** 골목 건너 샛길 입구에 서 있다. 아직 유담이 알아보지 못했다. */
	Shown,
	/** 유담이 한 번 똑바로 봤다. 눈을 돌리면 없다. */
	Seen,
	/** 다가오는 유담 앞에서 샛길 안쪽으로 비켜선다. */
	Retreating
};

/**
 * 밤3 「조율」 — 플레이어가 없는 층으로 올라가는 밤 (STORY_BIBLE_MISSING_FLOOR.md §7 P3/P4, §8 밤3).
 *
 * 해방 경로는 물리적으로 존재한다. 보이는 4층 계단 -> 옥상 문 -> 6.4 m 물탱크 옆 통로 ->
 * 별관 문이고, 포털 액터는 없다. 위층 사람은 따라오지 않는다. 벽에 갇혀 있던 방에는
 * 들어갈 수 없어서, 5층이 가장 조용한 곳이 된다.
 *
 * P3은 똑같이 생긴 벽 셋을 소리로 구분하는 것이다. 조율사의 노트가 기준을 알려 주고
 * (공명하는 벽은 속이 빈 벽이다), 라이저 밸브는 차분히 쓰는 도구(한 칸 뒤에서 물이 움직인다),
 * 주먹은 막무가내로 쓰는 도구다. 어느 쪽이든 정답은 가운데 칸이고,
 * 기준을 알면 T6이 기록한 위치와 맞아떨어진다.
 *
 * P4는 대답이다. T6을 알고 가족의 리듬을 배웠다면 벽이 둘-쉬고-하나를 받아 주고,
 * 8초 동안 아무 일도 없다가 스터드 사이로 대답이 돌아온다. 그것이 T9이고 이 밤의 목표다.
 *
 * 이 디렉터는 낮의 진실 문서(배송 라벨, 포럼 출력물, 황순금의 집계 장부)도 맡는다.
 * 이 밤이 완성하는 진실 판에 같이 들어가기 때문이다.
 */
UCLASS(NotBlueprintable, Transient)
class INDIEGAME_API AIGMissingFloorNightThreeDirector : public AActor
{
	GENERATED_BODY()

public:
	AIGMissingFloorNightThreeDirector();

	/**
	 * 벽 안에서 돌아오는 둘, 쉬고, 하나. 밤3의 대답(T9)과 밤4 망치질 사이의 대답이 같은
	 * 손이라 한곳에서 낸다. 셋째 노크는 Owner의 타이머로 늦게 오고, OutTimers(둘)가 있으면
	 * 그 핸들을 쥐여 준다. 녹음 샘플이 없으면 합성 패턴 하나로 대신한다.
	 */
	static void PlayWallAnswerKnocks(AActor* Owner, FTimerHandle* OutTimers = nullptr);
	/** 그 소리가 나는 자리. 벽 가운데 칸, 스터드 너머다. */
	static FVector GetWallAnswerLocation();
	/**
	 * 대답 박자의 소리 자막. 앞의 두 번은 첫 노크와 같이, 마지막 한 번은 그 노크가 날 때
	 * 띄운다. 자막이 소리보다 먼저 박자를 다 말해 버리지 않게 한다.
	 */
	static void PushAnswerRhythmCaptions(AActor* Owner, const FText& FirstTwo, const FVector& Where);

	/**
	 * 게이트, 별관 내용물, 낮의 종이들을 스폰한다.
	 *
	 * 추격자, 폰, 복도 경로도 함께 받는다. §8 비트 3-7이 위층 사람 옆을 지나 돌아오는 장면을
	 * 연출하고, 끝나면 경로를 돌려줘야 하기 때문이다.
	 */
	bool Configure(
		AIGPrologueWorldScene* InScene,
		AIGListenerEntity* InEntity = nullptr,
		AIGPlayerCharacter* InPlayer = nullptr,
		const TArray<FVector>& InCorridorPatrolPoints = TArray<FVector>());

	/**
	 * 비트 3-7 「귀환길」을 걸어 둔다 — P4의 대답이 돌아온 순간에 불린다.
	 *
	 * §8의 밤3도 벽에서 끝나지 않는다. T9이 귀가길을 걸어 두면 위층 사람은 4층 복도의
	 * 계단실과 403호 사이, 깊이 160 cm짜리 복도에서 노크하며 서 있다. 유담은 방금 P4에서
	 * 둘-쉬고-하나를 배웠고, 대답하면 위층 사람이 Waiting으로 얼어붙어
	 * 자기를 위해 멈춰 귀를 기울이는 존재 옆을 지나 걸어간다.
	 * 「회피 대상이 애도 대상으로」.
	 *
	 * 대답을 강제하지 않는다. 들키지 않고 몰래 지나가는 것도 정당한 해법이고 처음부터 그랬다.
	 * 그저 이 비트가 아닐 뿐이다.
	 */
	void ArmReturnPass();

	/** 잡혀서 403호 안에서 깨어난 것이 도착으로 세어지면 안 된다. */
	void NotifyCaptureReset();

	/** 한 번만 발생한다. 유담이 403호 안으로 돌아온 순간이며, 이것이 밤3을 끝낸다. */
	FIGNightThreeReturnedSignature OnReturnedHome;

	EIGNightThreeReturnStage GetReturnStage() const { return ReturnStage; }
	/** 귀가길에 위층 사람이 복도에 서 있는 동안 true. */
	bool IsFigureInCorridor() const { return bFigureStaged; }
	/** 둘-쉬고-하나를 두드리고 벽의 대답을 기다리는 8초다. 그동안 다른 괴이는 오지 않는다. */
	bool IsAwaitingWallAnswer() const { return bAnswerPending; }
	/**
	 * 박자를 두드린 뒤 벽이 대답하고 그 여운이 끝나기 전이다. 05:30이 이 사이에 오면 새벽 유예가
	 * 기다린다(모두 합쳐 40초). 대답을 듣는 순간을 시간 전환이 자르지 않는다.
	 */
	static bool IsHoldingDawn(const UWorld* World);
	/** 검사 전용. 벽의 대답을 기다리는 8초를 흉내 낸다. */
	void SetAnswerPendingForProbe(const bool bPending) { bAnswerPending = bPending; }
	/** 5층 녹음기를 듣고 있다. 그동안 다른 괴이는 오지 않는다. */
	bool IsSeoRecorderPlaying() const;
	/** 소리가 다 난 뒤에 독백을 띄운다. 같은 프레임에 띄우면 글이 소리보다 먼저 답을 말한다. */
	void PushThoughtAfter(const FText& Thought, float Duration, float Delay);
	/**
	 * 유담이 어딘가를 두드렸다. 5층에서 단서를 다 모으기 전에 둘-쉬고-하나를 쳤으면 벽은
	 * 대답하지 않지만 그 밤에 한 번 짧게 알아챈다. 진실과 대답 조건은 바꾸지 않는다.
	 */
	void NoteEarlyRhythmTap(const FVector& PlayerLocation);
	/** 5층 증축부 안(씬 BuildFifthFloorAnnex)인지. 이른 박자와 힌트가 같은 범위를 쓴다. */
	static bool IsInFifthFloorAnnex(const FVector& Location);
	/** 위층 사람이 대답을 기다리는 동안 유담이 그 옆을 지나갔으면 true. */
	bool HasPassedWhileWaiting() const { return bPassedWhileWaiting; }
	FVector GetReturnPassPoint() const;

	/** 낮/밤 경계. 낮에 T7을 알게 되면 장부를 드러낸다. */
	void SetHourActive(bool bHourActive);

	/**
	 * 자재 위의 조율 렌치를 챙겼거나 밤4 벽이 열렸으면 치운다. 막간이 끝나는
	 * 검은 화면에서 그레이박스가 한 번 더 부른다.
	 */
	void RefreshTuningHammerAvailability();

	/** 한 번만 발생한다. T9이 넘어간 순간이며 밤3의 목표다. */
	FIGNightThreeSolvedSignature OnSolved;

	/**
	 * 골목 건너 서일영이 비켜서거나 사라질 때 한 번. 서일영이 서 있던 자리에 약봉투가
	 * 떨어져 있다. 받는 쪽에서 여러 번 와도 같은 결과가 되게 둔다.
	 */
	FIGNightThreeSeoDroppedSignature OnDistantSeoDropped;

	/**
	 * 플레이어 전용 Q/B 노크와 듣기 입력이 쓰는 컨텍스트 동작.
	 * CompleteInteraction 밖에 둔 이유는, 같은 E/A 입력 하나로 문을 여는 동시에
	 * P4의 타이밍 탭 하나가 기록되는 것을 막기 위해서다.
	 */
	bool IsPlayerKnockTarget(const AActor* FocusedActor) const;
	bool IsPlayerListenTarget(const AActor* FocusedActor) const;
	bool TryPlayerKnock(AActor* FocusedActor, AActor* NoiseInstigator = nullptr);
	bool TryPlayerListen(AActor* FocusedActor, AActor* NoiseInstigator = nullptr);

	/** Probe queries. */
	bool ValidateFixtures() const;
	AIGSwingDoor* GetStairGate() const { return StairGate; }
	AIGSwingDoor* GetAnnexGate() const { return AnnexGate; }
	/** 5층 철문 안쪽 빗장. 손님이 열쇠를 돌려도 이게 걸려 있으면 문이 걸린다. */
	AIGDoorLatch* GetAnnexBolt() const { return AnnexBolt; }
	AIGMissingFloorEvidence* GetKeyring() const { return Keyring; }
	AIGReadableNote* GetTunerNotebook() const { return TunerNotebook; }
	AIGMissingFloorEvidence* GetRiserValve() const { return RiserValve; }
	AIGMissingFloorEvidence* GetWallListen(int32 BayIndex) const;

	/**
	 * 뒤에 공동이 있는 칸 하나의 월드 위치. §20.3의 관찰 안전망에 쓴다.
	 * 5층이 꾸며지기 전에는 false를 반환하고, P3이 풀린 뒤에도 false를 반환한다.
	 * 이미 아는 플레이어에게 알려 줄 필요가 없고, 그래도 보여 주면
	 * 게임이 듣고 있지 않은 것처럼 읽히기 때문이다.
	 */
	bool GetCavityWallObservationPoint(FVector& OutLocation) const;
	AIGMissingFloorEvidence* GetImpactMark() const { return ImpactMark; }
	AIGSeoRecorder* GetSeoRecorder() const { return SeoRecorder; }
	AIGHidingSpot* GetCartHidingSpot() const { return CartHidingSpot; }
	AIGMissingFloorEvidence* GetAnswerTarget() const { return AnswerTarget; }
	AIGReadableNote* GetLabelsNote() const { return LabelsNote; }
	AIGReadableNote* GetForumNote() const { return ForumNote; }
	AIGReadableNote* GetJournalNote() const { return JournalNote; }
	bool IsValveOpen() const { return bValveOpen; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	/** 계단 열쇠가 없으면 관리실 상판에 열쇠 꾸러미를 둔다. 관리인이 거둬 간 뒤에도 부른다. */
	void RefreshKeyringAvailability();
	/** 넷째 밤에 벽이 열리면 세 칸을 듣고 두드리던 표적을 거둔다. 벽이 열리는 순간 넷째 밤 감독이 부른다. */
	void RefreshWallReadingAvailability();

private:
	void HandleKeyringTaken(AIGMissingFloorEvidence* Evidence);
	void HandleValveOpened(AIGMissingFloorEvidence* Evidence);
	void HandleWallListened(int32 BayIndex);
	void HandlePlasterDatingExamined(AIGMissingFloorEvidence* Evidence);
	UFUNCTION()
	void HandleAnnexRecognitionZone(class AIGZoneTrigger* Zone);
	void HandleTuningHammerExamined(AIGMissingFloorEvidence* Evidence);
	/** 공구 카트를 한 번 민다. 입주 저녁 천장 너머에서 구르던 그 바퀴 소리가 난다. */
	void HandleTunerCartPushed(AIGMissingFloorEvidence* Evidence);
	void HandleWorkGloveExamined(AIGMissingFloorEvidence* Evidence);
	void HandleTankAuditionExamined(AIGMissingFloorEvidence* Evidence);

	/**
	 * 벽에 귀를 댔을 때 벽이 실제로 어떻게 들리는지를 재생한다.
	 * 공동의 길게 울리는 질량-공기-질량 공진이나 속이 찬 보드의 둔탁한 소리,
	 * 그리고 구조가 남긴 대역대에 맞춘 라이저 물소리다.
	 * 뒤따르는 독백은 이것을 확인해 줄 뿐이고, 독백만으로 알려 주면 안 된다.
	 */
	void PlayWallListenResponse(int32 BayIndex, bool bHollow);
	/**
	 * P3의 비교가 끝났는가. 공동 칸과 다른 칸 하나를 귀든 주먹이든 한 번씩
	 * 들어 봐야 「이 벽만」이라고 말할 수 있다. 밸브 전의 청음은 세 벽이 다
	 * 같아서 세지 않는다.
	 */
	bool HasComparedWalls() const;
	void HandleWallKnocked(int32 BayIndex);
	void HandleImpactMarkExamined(AIGMissingFloorEvidence* Evidence);
	void HandleAnswerKnock(AIGMissingFloorEvidence* Evidence);
	void DeliverWallAnswer();
	/**
	 * 대답을 기다리며 걷어 둔 라이저 물길을 되살린다. 밸브를 연 뒤로 물은
	 * 밤낮없이 흐른다. 대답이 온 뒤에도, 05:30에 끊긴 뒤에도 여기로 온다.
	 */
	void ResumeRiserFlow(float FadeInSeconds);
	void EndAnswerSilence();
	/** 대답 뒤의 여운. 공기가 돌아오기 시작한 직후에 숨과 한 줄이 온다. */
	void AnswerAftermath();
	void HandleTruthConfirmed(EIGMissingFloorTruth Truth);
	void AdvanceReturn();
	void StageReturnFigure();
	void ReleaseReturnFigure();
	/** 귀가 뒤, 유담이 위층 사람을 보지 않는 때를 골라 순찰로 돌려보낸다. */
	void PollReturnFigureRelease();
	/**
	 * 대답을 받고도 05:30을 넘긴 밤3이 되풀이될 때 귀환길을 다시 세운다.
	 * T9는 새로 확정되지 않으므로 OnSolved가 다시 오지 않는다.
	 */
	void RearmReturnPassForRepeatedNight();
	/** 복도의 위층 사람이 유담 눈앞에 있는가. 가르침 한 줄의 조건이다. */
	bool IsReturnFigureInSight() const;
	bool IsPlayerInsideUnit403() const;
	void RefreshAnswerTargetAvailability();
	void RefreshJournalAvailability(bool bHourActive);
	void SetJournalShown(bool bShown);
	/**
	 * 황순금이 일지를 401호 문에 거는 아침. 새벽 연출과 대사가 다 지나가고,
	 * 유담이 그 문을 보고 있지 않을 때 문이 열렸다 닫힌다.
	 */
	void TickJournalHandover();
	void PlayJournalHandoverSound();
	bool IsJournalDoorInView() const;
	void RefreshDistantSeoVisibility();
	/** 서일영의 한 컷. 틱 대신 짧은 타이머로 유담의 시선과 거리를 본다. */
	void TickDistantSeo();
	void HideDistantSeo(bool bSeenOnce);

	UFUNCTION()
	void HandleNotebookRead(AIGReadableNote* Note, bool bOpened);

	UFUNCTION()
	void HandleLabelsRead(AIGReadableNote* Note, bool bOpened);

	UFUNCTION()
	void HandleForumRead(AIGReadableNote* Note, bool bOpened);

	UFUNCTION()
	void HandleJournalRead(AIGReadableNote* Note, bool bOpened);

	UIGMissingFloorNarrativeSubsystem* GetNarrative() const;

	UPROPERTY(Transient)
	TWeakObjectPtr<AIGPrologueWorldScene> Scene;

	UPROPERTY(Transient)
	TWeakObjectPtr<AIGListenerEntity> Entity;

	UPROPERTY(Transient)
	TWeakObjectPtr<AIGPlayerCharacter> Player;

	/** §8 비트 3-7. Handed back to him when the beat lets go of the corridor. */
	TArray<FVector> CorridorPatrolPoints;

	FTimerHandle ReturnTimer;
	FTimerHandle FigureReleaseTimer;
	float FigureUnseenSeconds = 0.0f;
	EIGNightThreeReturnStage ReturnStage = EIGNightThreeReturnStage::Idle;
	bool bFigureStaged = false;
	bool bPassedWhileWaiting = false;
	bool bWasWestOfHim = false;
	bool bMustLeaveHomeAgain = false;
	/** 되풀이 밤에 침대에서 다시 세운 귀환길. 독백이 다르다. */
	bool bRepeatedPass = false;
	/** 복도에서 위층 사람을 처음 본 순간의 한 줄. 잡힌 뒤에는 한 번 더. */
	bool bReturnHintShown = false;
	bool bCaughtDuringReturn = false;
	/** 귀환길에 잡혀 다시 세워진 때. 깨어나는 생각이 지나간 뒤에야 위층 사람을 다시 짚는다. */
	double ReturnCaughtAtSeconds = -1000.0;
	/** 계단을 내려오는 동안 위층 사람을 벽 앞에 붙들어 둔다. 유담이 보거나 가까이 오면 푼다. */
	bool bReturnHoldsFigure = false;
	/** 옆을 지난 뒤 몇 걸음 더 가면 참았던 숨이 나간다. */
	bool bReliefPending = false;
	/** 문턱이 아니라 방 안에 머문 시간. 돌아볼 틈을 둔다. */
	float HomeDwellSeconds = 0.0f;
	FTimerHandle RepeatPassTimer;
	FTimerHandle ReturnThoughtTimer;

	UPROPERTY(Transient)
	TObjectPtr<AIGSwingDoor> StairGate;

	UPROPERTY(Transient)
	TObjectPtr<AIGSwingDoor> AnnexGate;

	UPROPERTY(Transient)
	TObjectPtr<AIGDoorLatch> AnnexBolt;

	UPROPERTY(Transient)
	TObjectPtr<AIGMissingFloorEvidence> Keyring;

	UPROPERTY(Transient)
	TObjectPtr<AIGReadableNote> TunerNotebook;

	UPROPERTY(Transient)
	TObjectPtr<AIGMissingFloorEvidence> TuningHammer;

	/** 이미지 시안을 바탕으로 만든 완전 3D 작업 카트. 상호작용하는 스프라이트가 아니다. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> TunerToolCart;

	/** 카트를 미는 판정. 그림은 없고 한 번 밀면 꺼진다. */
	UPROPERTY(Transient)
	TObjectPtr<AIGMissingFloorEvidence> TunerCartPush;
	/** 밀린 카트가 한 뼘 구르다 서는 동안의 위치와, 바퀴가 멎은 뒤의 한 줄. */
	FTimerHandle TunerCartRollTimer;
	FTimerHandle TunerCartThoughtTimer;
	FVector TunerCartRollFrom = FVector::ZeroVector;
	FVector TunerCartRollTo = FVector::ZeroVector;
	double TunerCartRollStartSeconds = 0.0;

	UPROPERTY(Transient)
	TObjectPtr<AIGMissingFloorEvidence> RiserValve;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AIGMissingFloorEvidence>> WallListens;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AIGMissingFloorEvidence>> WallKnocks;

	UPROPERTY(Transient)
	TObjectPtr<AIGMissingFloorEvidence> ImpactMark;

	UPROPERTY(Transient)
	TObjectPtr<AIGMissingFloorEvidence> AnswerTarget;

	/**
	 * T5 두 번째 출처. 새 벽이 언제 발라졌는지는 벽 자신이 말한다.
	 *
	 * 세 칸 전부에 둔다. 벽 전체가 한 번에 발린 새 벽이라 어느 칸에서 읽어도
	 * 같은 사실이고, 공동 칸에만 두면 「여기가 그 벽이다」를 공짜로 주어
	 * P3가 무너진다. 반대로 한 칸에만 두면 기록 화면이 말하는 자리와
	 * 실제로 읽는 자리가 어긋난다.
	 */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AIGMissingFloorEvidence>> PlasterDatings;

	/** T8 두 번째 출처. 갈증으로 죽은 사람의 벽 하나 옆에 물 2톤이 있었다. */
	UPROPERTY(Transient)
	TObjectPtr<AIGMissingFloorEvidence> TankAudition;

	/** §13 12행의 회수. 채널 5에서 본 화각에 직접 서는 자리. */
	UPROPERTY(Transient)
	TObjectPtr<class AIGZoneTrigger> AnnexRecognitionZone;

	/** §22.3 선택적 목격. 자재 더미 위에 남은 큰 손의 장갑 한 짝. */
	UPROPERTY(Transient)
	TObjectPtr<AIGMissingFloorEvidence> WorkGlove;

	/** §3.4 서일영 녹음기. 판재 더미 밑에서 끈만 나와 있다. 메시가 없으면 스폰하지 않는다. */
	UPROPERTY(Transient)
	TObjectPtr<AIGSeoRecorder> SeoRecorder;

	/** 5층의 숨을 자리. 공구 카트와 북서쪽 구석 사이에 웅크린다. 밤4 철문으로 들어오는 손님을 피한다. */
	UPROPERTY(Transient)
	TObjectPtr<AIGHidingSpot> CartHidingSpot;


	UPROPERTY(Transient)
	TObjectPtr<AIGReadableNote> LabelsNote;

	UPROPERTY(Transient)
	TObjectPtr<AIGReadableNote> ForumNote;

	UPROPERTY(Transient)
	TObjectPtr<AIGReadableNote> JournalNote;

	/** 밸브를 열면 라이저에서 물이 흐른다. */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> RiserFlow;

	/** 셋째 날 고정 카메라에 나오는 인물. 가까이서 보거나 상호작용하는 NPC로는 쓰지 않는다. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> DistantSeo;

	/** 한 번 들어 본 칸. 밸브 뒤의 귀와 주먹만 센다. */
	TSet<int32> ComparedBays;
	/** 밸브 전에 귀를 대 본 칸. 세 벽이 다 똑같다는 말은 세 칸을 다 들은 뒤에 한다. */
	TSet<int32> DryListenedBays;

	FTimerHandle JournalHandoverTimer;
	FTimerHandle JournalHandoverSoundTimer;

	FTimerHandle SeoWatchTimer;
	EIGDistantSeoStage SeoStage = EIGDistantSeoStage::Idle;
	float SeoSeenSeconds = 0.0f;
	float SeoAwaySeconds = 0.0f;
	float SeoRetreatSeconds = 0.0f;
	FVector SeoRetreatTarget = FVector::ZeroVector;

	FDelegateHandle TruthHandle;
	FTimerHandle AnswerTimer;
	/** 벽 안에서 돌아오는 둘-쉬고-하나의 둘째와 셋째 타격. */
	FTimerHandle AnswerHitTimers[2];
	/** P4 탭마다 녹음을 바꿔 친다. 같은 녹음이 세 번이면 손이 아니라 기계다. */
	uint32 AnswerTapSerial = 0;
	FTimerHandle AnswerSilenceReleaseTimer;
	FTimerHandle AnswerAftermathTimer;
	/** 대답 동안 걷어 둔 라이저 물소리를 되살린다. */
	FTimerHandle RiserResumeTimer;
	/**
	 * 벽 청음의 물과 저수조 출렁임은 루프 파형이다. 한 번에 하나만 두고
	 * 독백이 끝날 무렵 걷는다. 놓아두면 들은 벽마다 밤새 흐른다.
	 */
	TWeakObjectPtr<UAudioComponent> WallWaterVoice;
	TWeakObjectPtr<UAudioComponent> TankSloshVoice;
	FTimerHandle WallWaterFadeTimer;
	FTimerHandle TankSloshFadeTimer;
	TArray<double> AnswerTapTimes;
	bool bValveOpen = false;
	bool bAnswerPending = false;
	/** 표적이 서기 전 5층에서 친 탭의 시각. 마지막 셋으로 박자를 본다. */
	TArray<double> EarlyRhythmTaps;
	bool bAnswerDelivered = false;
	bool bSolvedAnnounced = false;
	bool bAnswerTargetAnnounced = false;
	/** 편의점을 나서는 유담의 눈을 끄는 발소리 하나. 한 번 세울 때마다 한 번. */
	bool bSeoAnnounced = false;
	bool bHourCurrentlyActive = true;
};
