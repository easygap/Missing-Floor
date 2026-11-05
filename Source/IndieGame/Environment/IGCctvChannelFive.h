#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IGCctvChannelFive.generated.h"

class AIGPrologueWorldScene;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneCaptureComponent2D;
class UStaticMesh;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

/** 단 한 번의 버튼이 어디까지 진행됐는지. */
UENUM()
enum class EIGCctvChannelState : uint8
{
	/** 4분할 화면. 채널 5는 아무것도 할당되지 않았고 렌더링도 하지 않는다. */
	Idle,
	/** 이 입력을 한 번도 받아 본 적 없는 브라운관이 동기를 잡는 동안의 지직거리는 노이즈. */
	Acquiring,
	/** 있어서는 안 되는 복도. */
	Live,
	/** 다시 노이즈가 찢어진다. 채널이 죽어 가고 다시 돌아오지 않는다. */
	Collapsing,
	/** 끝났다. 4분할로 돌아가고, 이후 게임이 끝날 때까지 버튼은 아무 일도 하지 않는다. */
	Spent
};

/**
 * §14 CCTV 채널 5 — 「관측 호러는 이 한 번뿐」.
 *
 * 관리실 책상 위 모니터는 4분할이고 채널 선택기에는 다섯 번째 버튼이 있다.
 * 누르면 어느 도면에도 없는 복도가 실시간으로 비친다. 방치된 자재, 비닐 시트, 전구 하나,
 * 그리고 움직이는 것은 없다. 화면이 떠 있는 동안 복도에서 소리가 한 번 난다.
 * 화면 자체는 비어 있다(§4.6 위층 사람을 보여 주지 않는다).
 * 그러고는 채널이 찢어지며 4분할이 돌아오고, 다시는 나오지 않는다(§8 비트 2-2).
 *
 * 5층이 있다는 첫 시각적 증거이고, 플레이어가 밤3에 올라가는 이유다.
 * 관측 호러 장르를 통째로 가져오면 이것이 복제품이 된다고 §19.3이 분명히 못 박았으므로,
 * 기능 전체가 컷 하나다. 채널 전환도, 되감기도, 카메라 모드도 없다.
 *
 * §14는 렌더 예산을 지키라고 요구한다(상시 렌더 금지). Play()가 호출되기 전에는
 * 여기 아무것도 존재하지 않는다. 렌더 타깃은 버튼을 누를 때 할당하고,
 * 캡처는 화면이 떠 있는 몇 초 동안 초당 12프레임쯤 렌더하며,
 * 채널이 죽는 순간 타깃과 캡처를 모두 해제한다.
 * 비트 사이에 이 액터가 들고 있는 것은 숨긴 평면 하나뿐이다.
 *
 * §5.5와도 맞아야 한다. 채널 5는 모니터의 여분 BNC 입력에 바로 연결돼 있고
 * NVR에는 아무것도 루프스루하지 않아서, 볼 수는 있어도 복구는 할 수 없다.
 * 그래서 월드에 모니터 본체의 `AUX 5 / MONITOR ONLY` 라벨과,
 * 별관 카메라에서 나와 녹화기에 닿지 않는 동축 케이블이 있다.
 * 화면과 규칙이 서로 모순되는 것이 바로 §19.9 위험 8의 실패다.
 */
UCLASS(NotBlueprintable, Transient)
class INDIEGAME_API AIGCctvChannelFive : public AActor
{
	GENERATED_BODY()

public:
	AIGCctvChannelFive();

	/**
	 * 관리실 모니터 위에 꺼진 화면 면을, 본체에 AUX 라벨을 만든다.
	 * 모니터 머티리얼은 밤이 시작될 때 미리 로드해서,
	 * 버튼을 누른 순간 비트 한가운데서 동기 로드를 기다리는 일이 없게 한다.
	 */
	bool Configure(AIGPrologueWorldScene* InScene);

	/**
	 * 단 한 번의 버튼. 캡처를 할당하고 시퀀스를 시작한다.
	 * 이미 소진된 채널이면 false를 반환한다. 내러티브 플래그에만 기대지 않고
	 * 소스에서부터 반복이 안 되게 만드는 방법이다.
	 */
	bool Play();

	EIGCctvChannelState GetState() const { return State; }

	/** 채널을 한 번 썼으면 true. 화면에 아직 떠 있든 아니든 상관없다. */
	bool IsSpent() const { return bUsed && State == EIGCctvChannelState::Spent; }

	/** 화면이나 노이즈가 모니터에 떠 있는 동안 true. */
	bool IsOnScreen() const;

	// -- 프로브와 계약 검사용 기록 ---------------------------
	/** 지금까지 낸 씬 캡처 렌더 횟수. 채널을 재생하지 않았으면 0. */
	int32 GetCaptureCount() const { return CaptureCount; }
	/** 렌더 타깃이 있는 동안 true. 재생 전후에는 false여야 한다. */
	bool HasFeed() const { return Feed != nullptr; }
	/** 피드 해상도. 할당된 게 없으면 0. */
	FIntPoint GetFeedResolution() const;
	/**
	 * 채널에 정해 둔 CIF 해상도에 진단용 배율을 곱한 값.
	 * 일반 실행에서는 항상 1배라 출시 어서션이 정확히 맞고,
	 * -IGCctvFeedScale= 실행에서는 읽을 만큼 큰 프레임을 내보낼 수 있다.
	 */
	FIntPoint GetExpectedFeedResolution() const;
	/** 머티리얼의 `Static` 파라미터에 지금 넣고 있는 값. */
	float GetStaticMix() const { return StaticMix; }
	/** 화면이 떠 있는 동안 복도에서 소리가 났으면 true. 프로브 기록. */
	bool HasLiveSoundPlayed() const { return bLiveSoundPlayed; }
	/**
	 * 테스트 하네스용. 라이브 타깃을 내준다. 프로브가 추측하지 않고 화면을 직접 읽을 수 있다.
	 * 비트 밖에서는 null이며, §14의 예산이 요구하는 바로 그것이다.
	 */
	UTextureRenderTarget2D* GetFeedForTesting() const { return Feed; }
	/** 화면이 나오는 시간(초). 앞뒤의 노이즈는 제외. */
	static constexpr float LiveSeconds = 5.60f;

private:
	void EnterState(EIGCctvChannelState NextState);
	void ReleaseChannel();
	void UpdateLiveSound(float LiveProgress01);
	void ApplyMaterialParameters();

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(Transient)
	TWeakObjectPtr<AIGPrologueWorldScene> Scene;
	/** 씬의 층별 조명 구역을 풀어 둔 상태인지. ReleaseChannel이 한 번만 되돌린다. */
	bool bHoldsRemoteView = false;

	/** 채널 5 화면. 4분할 화면 앞에 몇 밀리미터 띄워 놓는다. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ScreenFace;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> ScreenMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ScreenInstance;

	UPROPERTY(Transient)
	TObjectPtr<USceneCaptureComponent2D> Capture;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> Feed;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> PlaneMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CubeMesh;

	EIGCctvChannelState State = EIGCctvChannelState::Idle;
	float StateSeconds = 0.0f;
	float SinceCaptureSeconds = 0.0f;
	float StaticMix = 1.0f;
	int32 CaptureCount = 0;
	/** 화면이 살아 있는 동안 위에서 난 기는 걸음 수. 셋이다. */
	int32 LiveStepsPlayed = 0;
	bool bUsed = false;
	bool bLiveSoundPlayed = false;
};
