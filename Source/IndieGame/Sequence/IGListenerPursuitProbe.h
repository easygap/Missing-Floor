#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IGListenerPursuitProbe.generated.h"

class ACameraActor;
class AIGListenerEntity;
class AIGPlayerCharacter;
class AIGSwingDoor;
class UIGNoiseSubsystem;

/**
 * -IGListenerPursuitProbe 전용. 위층 사람이 층을 오가며 쫓고, 놓친 뒤 둘레를 뒤지는지
 * 실제 무대에서 잰다.
 *
 * 밤2의 관리실 붕괴처럼 1층에서 큰 소리를 두 번 낸다. 4층의 위층 사람이 계단탑을 타고
 * 1층까지 내려와야 하고, 내려오는 동안 몸이 디딤판 위에 붙어 있어야 하며(공중에
 * 뜨거나 바닥에 묻히지 않는다) 한 번도 순간이동하지 않아야 한다. 소리가 끊긴 뒤에는
 * 곧바로 순찰로 돌아가지 않고 여러 자리를 들러 귀를 대야 한다. 마지막으로 유담이
 * 계단을 뛰어 올라가는 발소리를 따라 다시 4층까지 올라오는지 본다.
 */
UCLASS()
class INDIEGAME_API AIGListenerPursuitProbe : public AActor
{
	GENERATED_BODY()

public:
	AIGListenerPursuitProbe();
	virtual void Tick(float DeltaSeconds) override;

	void Configure(AIGListenerEntity* InEntity, AIGPlayerCharacter* InPlayer, UIGNoiseSubsystem* InNoise);

private:
	void Check(bool bCondition, const TCHAR* Name);
	void Finish();
	void Report(const FVector& Location, float Loudness);
	void Track(float DeltaSeconds);
	float FeetZ() const;
	/**
	 * -IGListenerPursuitShots. 내려오는 길에 4층 참, 3·4층 사이 서쪽 계단, 3층 출입구의 고정 카메라로 몸이 디딤판과
	 * 벽에 어떻게 얹히는지 찍고, 1층에서는 관리실 문(닫힌 것, 열어 둔 문 옆을 지나는 것)을 찍는다. 유담은 옥상에
	 * 둔 그대로라 위층 사람 걸음은 검사와 같다. 카메라마다 작업등을 둔다.
	 */
	void UpdateShots();
	/** -IGListenerPursuitClipShots. 남은 관통(손수레, 관리실 문간)을 그 자리에서 찍는다. */
	void UpdateClipShots(const FVector& At, float Feet);
	/** Index 카메라로 화면을 돌린다. 이번에 돌렸으면 true(그 프레임은 아직 예전 화면이다). */
	bool ViewFromShotCamera(int32 Index);
	void Shoot(const TCHAR* Name);

	TWeakObjectPtr<AIGListenerEntity> Entity;
	TWeakObjectPtr<AIGPlayerCharacter> Player;
	TWeakObjectPtr<UIGNoiseSubsystem> Noise;
	TWeakObjectPtr<AIGSwingDoor> ProbedHomeDoor;

	int32 Phase = 0;
	float PhaseSeconds = 0.0f;
	float TotalSeconds = 0.0f;
	int32 Failures = 0;

	FVector LastLocation = FVector::ZeroVector;
	bool bHasLast = false;
	float MaxStepPerTick = 0.0f;
	float LastTickDistance = 0.0f;
	float MaxFloorGapOnStairs = 0.0f;
	float MaxBodyPitch = 0.0f;
	int32 StairSamples = 0;
	float LowestFeetZ = 100000.0f;
	float HighestFeetZ = -100000.0f;
	float TrackLogSeconds = 0.0f;

	// 수색 관찰
	TArray<FVector> PauseSpots;
	float StillSeconds = 0.0f;
	float SearchingSeconds = 0.0f;
	float SilenceStartedAt = 0.0f;
	bool bReturnedToPatrolEarly = false;

	// 오르는 발소리
	TArray<FVector> ClimbNoises;
	int32 ClimbNoiseIndex = 0;
	float ClimbNoiseSeconds = 0.0f;

	// 3층 층 참에서 되돌아서기. 몇째 경우인지와 그 경우를 시작했는지.
	int32 UTurnCase = 0;
	bool bUTurnParked = false;
	/** 바로 뒤의 사람에게 돌아서 다가가는 동안 실제 회전과 완료를 각각 본다. */
	bool bCloseTurnSeen = false;
	bool bCloseTurnFaced = false;
	/** 계단 중간에서 뒤쪽 소리를 따라갈 때 참에 닿기 전 회전각. */
	float StairReversalMaxYaw = 0.0f;
	float FurnitureMaxFeetZ = 0.0f;
	float DoorBoneDepth = 0.0f;
	int32 DoorBoneSamples = 0;
	bool bFurnitureNoiseHeard = false;
	bool bStairBacktrackSeen = false;

	// 촬영
	bool bShots = false;
	bool bClipShots = false;
	/** 관리실 책상 앞까지 들어갔었다. 확인 컷에서 들어가는 길과 나오는 길을 가른다. */
	bool bBoothVisited = false;
	TArray<TWeakObjectPtr<ACameraActor>> ShotCameras;
	int32 ActiveShotCamera = INDEX_NONE;
	TSet<FName> ShotsTaken;
	double LastShotSeconds = -1000.0;
	/** 1층 로비에서 크게 돌아서기 시작한 때. 그때부터 찍는다. */
	float LobbyTurnStartedAt = -1.0f;
};
