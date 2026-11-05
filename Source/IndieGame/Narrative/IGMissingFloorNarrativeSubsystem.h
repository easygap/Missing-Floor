#pragma once

#include "CoreMinimal.h"
#include "Narrative/IGMissingFloorNarrativeTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IGMissingFloorNarrativeSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FIGMissingFloorTruthSignature, EIGMissingFloorTruth);

/**
 * 없는 층의 진실 라우터 (STORY_BIBLE_MISSING_FLOOR.md §12).
 *
 * 모든 진실은 같은 방식으로 확정된다. 서로 독립된 **두 범주**의 증거를 교차시키는 것이다.
 * 이 일관성이 곧 이걸 맞춤 판정 사슬이 아니라 표로 만든 이유다. 설계의 교차 규칙이
 * 들어 있는 유일한 자리는 .cpp의 규칙 표다.
 *
 * 확정은 항상 기록된 소스에서 새로 계산하고 래치하지 않는다. 세이브를 복원하거나
 * 손으로 고쳐도 증거 없는 진실이 생길 수 없다. 마지막 선택은 T6 + T7 + T9로만 열린다.
 */
UCLASS()
class INDIEGAME_API UIGMissingFloorNarrativeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** 진실에 등록된 태그. 등록되지 않았으면 유효하지 않은 태그. */
	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	static FGameplayTag GetTruthTag(EIGMissingFloorTruth Truth);

	/** 증거 기록의 직렬화 이름. */
	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	static FName GetSourceId(EIGMissingFloorSource Source);

	/**
	 * 증거 하나를 기록하고, 그것이 먹이는 진실을 다시 계산한다.
	 * 이 기록이 교차를 완성했으면 true를 반환한다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	bool RegisterTruthSource(EIGMissingFloorTruth Truth, EIGMissingFloorSource Source);

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	bool HasTruth(EIGMissingFloorTruth Truth) const;

	/** 바로 이 기록을 한 번이라도 확인했으면 true. */
	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	bool HasSource(EIGMissingFloorTruth Truth, EIGMissingFloorSource Source) const;

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	int32 GetConfirmedTruthCount() const;

	/**
	 * 모든 진실에 접수된 서로 다른 소스를 전부 합한 수.
	 *
	 * §20.3의 자동 안전망 둘은 모두 '새 소스 없음'을 기준으로 한다. 이 게임의 진행은
	 * 걸은 거리나 연 문이 아니라 뭔가 말해 주는 것을 하나 더 찾았다는 것이다.
	 * 90초 동안 새로 배운 게 없는 플레이어는 아무리 걸었어도 막힌 것이다.
	 */
	UFUNCTION(BlueprintPure, Category = "Missing Floor|Narrative")
	int32 GetTotalSourceCount() const;

	/** T6 + T7 + T9. 벽, 그 안의 생명, 그리고 기다림. */
	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	bool IsFinalChoiceUnlocked() const;

	// -- 선택적 목격 (§22.3) -----------------------------------------------

	/** 선택 목격 하나의 직렬화 이름. */
	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	static FName GetWitnessId(EIGMissingFloorWitness Witness);

	/**
	 * 본 것을 적어 둔다. 처음 본 것이면 true.
	 *
	 * 진실도 게이트도 건드리지 않으므로 `RegisterTruthSource`와 달리
	 * 반환값에 진행이 걸리지 않는다. 호출부는 두 번 적히지 않게만 쓰면 된다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	bool RecordWitness(EIGMissingFloorWitness Witness);

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	bool HasWitness(EIGMissingFloorWitness Witness) const;

	/** 몇 개를 봤는지. 플레이어에게 보여 주는 숫자가 아니라 문장 선택용이다. */
	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	int32 GetWitnessCount() const { return Snapshot.Night.Witnesses.Num(); }

	// -- 편의점 물 ----------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	EIGPurchaseProfile GetStorePurchaseProfile() const
	{
		return Snapshot.StorePurchaseProfile;
	}

	/** 손에 든 병을 적는다. 계산한 뒤에는 부르는 쪽이 더 부르지 않는다. */
	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	void SetStorePurchaseProfile(EIGPurchaseProfile Profile);

	// -- 시간대의 지속 런타임 사실 (§5.4) ------------------------

	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	void SetNightIndex(int32 NightIndex);

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	int32 GetNightIndex() const { return Snapshot.Night.NightIndex; }

	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	void SetHourSealed(bool bSealed);

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	bool IsHourSealed() const { return Snapshot.Night.bTheHourSealed; }

	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	void SetNightElapsedSeconds(float Seconds);

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	float GetNightElapsedSeconds() const { return Snapshot.Night.NightElapsedSeconds; }

	/** 포획을 센 뒤 그 결과인 공격 단계(0..3)를 반환한다. */
	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	int32 RecordCapture(bool bRaiseTier = true);

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	int32 GetAggressionTier() const { return Snapshot.Night.AggressionTier; }

	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	void SetAggressionTier(int32 Tier);

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	int32 GetCaptureCount() const { return Snapshot.Night.CaptureCount; }

	/** 비트를 이미 재생했으면 false를 반환한다. */
	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	bool MarkBeatPlayed(FName BeatId);

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	bool HasBeatPlayed(FName BeatId) const;

	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	bool MarkPuzzleSolved(FName PuzzleId);

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	bool IsPuzzleSolved(FName PuzzleId) const;

	// -- 밤4: 수압 마스크, 벽, 결말 -------------------------

	/** P5 조작을 한 번만 기록하고, 처음 작동한 순서를 보존한다. */
	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	bool ActivateNightFourControl(FName ControlId);

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	bool HasNightFourControl(FName ControlId) const;

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	bool IsNightFourMaskRunning() const;

	const TArray<FName>& GetNightFourControlOrder() const
	{
		return Snapshot.Night.NightFourControlOrder;
	}

	/** 실제로 휘두른 망치 한 번을 더하고 그 수를 돌려준다. 확장판은 빗나간 것도 센다. */
	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	int32 RecordNightFourWallStrike();

	/**
	 * 벽을 어디까지 뜯었나(0..5). 확장판은 유효 단계, 망치질을 시작한 확장 전 저장은 예전
	 * 다섯 번 순서의 망치질 수다. 정전·대답·개방은 이 값으로 정한다.
	 */
	int32 GetNightFourWallProgress() const;

	/** 망치질 수의 상한. 빗나간 것까지 세므로 다섯보다 넉넉하다. */
	static constexpr int32 MaxNightFourWallStrikes = 99;

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	int32 GetNightFourWallStrikeCount() const
	{
		return Snapshot.Night.NightFourWallStrikeCount;
	}

	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	void SetNightFourWallOpened(bool bOpened);

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	bool IsNightFourWallOpened() const { return Snapshot.Night.bNightFourWallOpened; }

	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	void SetFirstReportMade(bool bMade);

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	bool WasFirstReportMade() const { return Snapshot.Night.bFirstReportMade; }

	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	void SetSecondReportMade(bool bMade);

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	bool WasSecondReportMade() const { return Snapshot.Night.bSecondReportMade; }

	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	void SetFifthDawnInterludeCompleted(bool bCompleted);

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	bool WasFifthDawnInterludeCompleted() const
	{
		return Snapshot.Night.bFifthDawnInterludeCompleted;
	}

	/** Ending.A/B/C만 받고, 이미 정한 선택은 덮어쓰지 않는다. */
	UFUNCTION(BlueprintCallable, Category = "Narrative|MissingFloor")
	bool SelectEnding(FName EndingId);

	UFUNCTION(BlueprintPure, Category = "Narrative|MissingFloor")
	FName GetEndingChoice() const { return Snapshot.Night.EndingChoice; }

	/**
	 * 밤 4에서 소비된 플레이 상태만 되돌린다. 확인한 진실, 첫 신고,
	 * 다섯 번째 새벽의 기억과 누적 포획은 이미 일어난 역사로 보존한다.
	 * 확장판에서 걷어 낸 벽의 층과 조립·조사는 그대로 남는다.
	 */
	void ResetNightFourForRetry();

	// -- 302호에 남은 짐 ----------------------------------------------------

	const FIGLeftoverState& GetLeftover() const { return Snapshot.Leftover; }
	/** 단계·정우 상태처럼 이름 목록이 아닌 칸을 고칠 때. */
	FIGLeftoverState& MutableLeftover() { return Snapshot.Leftover; }
	/** 목록에 이름을 더한다. 처음 더하면 true. */
	bool AddLeftover(EIGLeftoverList List, FName Name);
	bool RemoveLeftover(EIGLeftoverList List, FName Name);
	bool HasLeftover(EIGLeftoverList List, FName Name) const;
	/** 확장 전 판을 이어 온 저장이다. */
	bool IsLegacyRun() const { return Snapshot.Leftover.Version <= 0; }

	// -- 들은 말 -----------------------------------------------------------

	/** 끝까지 들은 대사를 남긴다. 바로 앞 줄과 같으면 다시 적지 않는다. */
	void RecordHeardLine(const FText& Speaker, const FText& Line);
	const TArray<FIGHeardLine>& GetHeardLines() const { return Snapshot.Heard; }
	static constexpr int32 MaximumHeardLines = 80;

	// -- persistence -------------------------------------------------------

	const FIGMissingFloorNarrativeSnapshot& GetSnapshot() const { return Snapshot; }
	void RestoreSnapshot(const FIGMissingFloorNarrativeSnapshot& InSnapshot);
	void ResetNarrative();

	/** 진실이 처음 교차할 때 한 번 발생한다. */
	FIGMissingFloorTruthSignature OnTruthConfirmed;

	/**
	 * 현재 스냅샷 스키마 버전. 대응하는 마이그레이션이 있을 때만 올린다.
	 *
	 * 3 — §22.3 선택적 목격이 밤 상태에 덧붙었다. 마이그레이션이 따로 없는
	 * 것이 마이그레이션이다: v2 저장은 아무것도 못 본 회차로 읽히고, 그게
	 * 실제로 그 회차의 사실이다.
	 * 4 — 「302호에 남은 짐」(Leftover)이 붙었다. 3 이하 저장은 Version 0(확장 전 판)으로
	 * 읽고, 밤4 망치질을 1~4번 한 저장은 예전 다섯 번 순서로 끝내게 표시한다.
	 */
	static constexpr int32 SnapshotSchemaVersion = 4;

private:
	/** 소스만 보고 모든 기록의 bConfirmed를 다시 만든다. */
	void RecomputeConfirmations(bool bBroadcastNewlyConfirmed);
	/** 예전 빌드가 남긴 알 수 없는 태그와 중복 기록을 버린다. */
	void NormalizeSnapshot();
	FIGMissingFloorTruthRecord* FindRecord(const FGameplayTag& TruthTag);
	TArray<FName>* LeftoverList(EIGLeftoverList List);
	const TArray<FName>* LeftoverList(EIGLeftoverList List) const;
	const FIGMissingFloorTruthRecord* FindRecord(const FGameplayTag& TruthTag) const;

	FIGMissingFloorNarrativeSnapshot Snapshot;
};
