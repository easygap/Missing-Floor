#pragma once

#include "CoreMinimal.h"
#include "Interaction/IGInteractableActor.h"
#include "Narrative/IGMissingFloorNarrativeTypes.h"
#include "IGMissingFloorEvidence.generated.h"

class AIGMissingFloorEvidence;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;

DECLARE_MULTICAST_DELEGATE_OneParam(
	FIGEvidenceExaminedSignature,
	AIGMissingFloorEvidence* /*Evidence*/);

/**
 * 조사하면 단서와 독백, 소리를 함께 남기는 물건.
 * 밤에는 조사할 때 난 소리도 귀신에게 들린다. 계량기를 만질 때와
 * 차단기를 내릴 때처럼 행동마다 소음 크기를 따로 정한다.
 */
UCLASS(NotBlueprintable)
class INDIEGAME_API AIGMissingFloorEvidence : public AIGInteractableActor
{
	GENERATED_BODY()

public:
	AIGMissingFloorEvidence();

	/**
	 * 상호작용 면을 만들고, 조사했을 때의 의미를 정한다.
	 * truth가 None이면 아무것도 기록하지 않는다. 차단기처럼 월드에서 무언가를 일으키는 것이
	 * 전부인 소품에 쓴다.
	 *
	 * SizeCentimeters는 메시를 맞출 **실제 바운딩 박스**다. 100cm 엔진 큐브를
	 * 가정하고 100으로 나누는 CreateBlock·ConfigurePrototypeVisuals와 다르다.
	 * 저작된 크기를 그대로 쓰려면 0을 넘겨라 — 여기에 (100,100,100)을 넘기면
	 * 스케일 1이 아니라 1m 정육면체가 된다.
	 */
	void Configure(
		UStaticMesh* Mesh,
		UMaterialInterface* Material,
		const FVector& SizeCentimeters,
		const FText& Prompt,
		const FText& Thought,
		EIGMissingFloorTruth Truth,
		EIGMissingFloorSource Source,
		float HoldSeconds,
		float NoiseLoudness,
		/**
		 * false면 표시용 메시를 그리지 않는다. 씬이 이미 그 자리에 제대로 된
		 * 소품을 세워 둔 경우, 액터는 상호작용만 맡고 그림은 씬에 맡긴다.
		 * 충돌은 그대로 남으므로 조준 트레이스는 계속 걸린다.
		 */
		bool bPresentationVisible = true);

	/** 이 기록이 한 번 이상 등록됐으면 true. */
	UFUNCTION(BlueprintPure, Category = "Evidence")
	bool HasBeenExamined() const { return bExamined; }

	/**
	 * 소품을 여러 번 반복해서 작업해야 하는 면으로 바꾼다(P2의 프로타주).
	 * 홀드를 한 번 마칠 때마다 다음 중간 독백을 띄우고 소리를 내며,
	 * 마지막 중간 대사 다음의 홀드에서야 기록을 등록하고 OnExamined를 발생시킨다.
	 * 연필이 종이 위를 한 번 이상 지나가야 한다.
	 */
	void SetProgressiveStages(TArray<FText> InStageThoughts);
	/**
	 * 끝낸 중간 단계를 서사 비트(<Prefix>.<단계>)로 남기고, ConfigureProgressReveal에서 되살린다. 비워 두면
	 * 남기지 않는다. 그전에는 문지르다 만 단계가 저장되지 않아 이어 하면 처음부터 다시 해야 했다.
	 */
	void SetStageBeatPrefix(const FString& Prefix) { StageBeatPrefix = Prefix; }
	/** 살펴본 뒤 떠올릴 속말을 바꾼다. 다른 문서를 읽었는지에 따라 견줄 말이 달라지는 단서에 쓴다. */
	void SetExamineThought(const FText& InThought) { ExamineThought = InThought; }

	/**
	 * 이 소품이 홀드하는 내내 들리는 소리를 내게 한다(§21.3 프로타주). 먹지 원장에만 쓴다.
	 * 0.25짜리 지속 소음이 있는데 플레이어가 들을 수 없다면 선택할 수 없는 비용이 된다.
	 * 여기 있는 다른 소품은 모두 탭이고, 소음 보고는 상호작용 시점에 이미 들어간다.
	 */
	void SetSustainedRubCue(bool bEnabled);

	/** 종이 위의 복원 흔적을 홀드 진행과 연결한다. 끝낸 기록은 저장 상태에서 복구한다. */
	bool ConfigureProgressReveal(UMaterialInterface* Material, const FVector& Offset,
		const FVector2D& Size, const FText& FinishedPrompt);
	float GetRevealFraction() const { return RevealFraction; }
	virtual float GetInteractionHoldDuration_Implementation(AActor* Interactor) const override;

	UFUNCTION(BlueprintPure, Category = "Evidence")
	int32 GetCompletedStageCount() const { return CompletedStages; }

	UFUNCTION(BlueprintPure, Category = "Evidence")
	UStaticMeshComponent* GetPresentationMesh() const { return PresentationMesh; }

	/** 조사가 끝날 때마다 발생한다. 반복 조사도 포함한다. */
	FIGEvidenceExaminedSignature OnExamined;

	/** 마지막으로 끝낸 상호작용이 조준한 자리. 조준 정보가 없으면(검사) 액터 위치다. */
	FVector GetLastInteractionPoint() const { return LastInteractionPoint; }

	virtual void BeginInteraction_Implementation(
		const FIGInteractionContext& Context) override;
	virtual void UpdateInteraction_Implementation(
		const FIGInteractionContext& Context) override;
	virtual void CompleteInteraction_Implementation(
		const FIGInteractionContext& Context) override;
	virtual void EndInteraction_Implementation(
		const FIGInteractionContext& Context,
		EIGInteractionEndReason EndReason) override;

private:
	void StartRubCue();
	void StopRubCue();
	void RefreshReveal();
	void ReportRubNoise(const FIGInteractionContext& Context);

	/**
	 * 단순 충돌이 없는 메시(계산대 벨처럼 UCX 없이 만든 작은 소품)에 붙이는 조준 상자. 상호작용은
	 * 가시성 트레이스로 잡는데, 단순 충돌이 없으면 시선이 메시를 그냥 지나가 손을 댈 수 없었다.
	 */
	UPROPERTY(Transient)
	TObjectPtr<class UBoxComponent> AimVolume;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> RevealSurface;
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> RevealMaterial;
	FText RevealFinishedPrompt;
	float RevealFraction = 0.f;
	float PartialStageProgress = 0.f;
	float HoldStartPartial = 0.f;
	double NextRubNoiseTime = 0.0;

	UPROPERTY(Transient)
	TObjectPtr<class UAudioComponent> RubCueComponent;

	bool bSustainedRubCue = false;

	UPROPERTY(VisibleAnywhere, Category = "Evidence")
	TObjectPtr<UStaticMeshComponent> PresentationMesh;

	UPROPERTY(EditAnywhere, Category = "Evidence")
	FText ExamineThought;

	UPROPERTY(EditAnywhere, Category = "Evidence")
	EIGMissingFloorTruth EvidenceTruth = EIGMissingFloorTruth::None;

	UPROPERTY(EditAnywhere, Category = "Evidence")
	EIGMissingFloorSource EvidenceSource = EIGMissingFloorSource::None;

	UPROPERTY(EditAnywhere, Category = "Evidence", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ExamineNoiseLoudness = 0.05f;

	/** 여러 번 홀드하는 면의 중간 대사. 비어 있으면 한 번에 끝난다. */
	UPROPERTY(EditAnywhere, Category = "Evidence")
	TArray<FText> StageThoughts;

	int32 CompletedStages = 0;
	FString StageBeatPrefix;
	bool bExamined = false;
	FVector LastInteractionPoint = FVector::ZeroVector;
};
