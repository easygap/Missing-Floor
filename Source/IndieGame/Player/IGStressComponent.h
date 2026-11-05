#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IGStressComponent.generated.h"

class UAudioComponent;
class UCameraComponent;
class UPostProcessComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FIGStressChangedSignature,
	float, Stress);

/**
 * 플레이어의 공포 상태. 0(차분함)부터 1(패닉)까지 숫자 하나다.
 *
 * 스트레스는 세 곳에서 오른다. 어둠 속에 서 있는 것, 자신을 사냥하는 것 가까이에 있는 것,
 * 스크립트된 놀람이다. 이 셋이 없으면 천천히 빠진다. 일부러 느리게 내려오게 했다.
 * 불이 돌아온 뒤에도 복도가 한동안 무서워야 하기 때문이다.
 *
 * 이 값이 구동하는 것:
 *  - 심장 박동 속도와 크기 (절차적, 오디오 에셋 없음)
 *  - 호흡 속도. 캐릭터 카메라 흔들림이 읽는다
 *  - 그 호흡 소리: 겁에 질린 숨이 반복되며 공포와 운동량에 따라 커지고,
 *    놀라면 헉 하는 숨, 추격이 풀리면 떨리는 날숨이 난다.
 *    §21.1이 「호흡」을 플레이어 버스에 두었는데 그 자리가 여기다
 *  - 후처리 램프: 비네트가 좁아지고, 색이 빠지고, 가장자리에 렌즈 수차가 약간 생긴다
 *  - 스트레스가 높을 때의 잔 카메라 떨림
 *
 * 여기서 플레이어를 죽이는 것은 없다. 공포는 체력 바가 아니라 렌즈다.
 */
UCLASS(ClassGroup = (IndieGame), meta = (BlueprintSpawnableComponent))
class INDIEGAME_API UIGStressComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIGStressComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(
		float DeltaSeconds,
		ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Current fear, 0..1. */
	UFUNCTION(BlueprintPure, Category = "Stress")
	float GetStress() const { return Stress; }

	/** 순간적인 충격: 쾅 소리, 나타난 인물, 꺼지는 불빛. */
	UFUNCTION(BlueprintCallable, Category = "Stress")
	void ApplyScare(float Amount);

	/**
	 * 이번 프레임에 사냥꾼이 주는 지속 압박, 0..1. 추격 디렉터가 틱마다 설정한다.
	 * 아무도 설정하지 않으면 스스로 줄어들므로, 죽은 추격자가 플레이어를 붙잡아 둘 수 없다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Stress")
	void SetThreatPressure(float Pressure);

	/** 플레이어 폰이 서 있는 자리의 어둠(0..1)을 알려 준다. */
	UFUNCTION(BlueprintCallable, Category = "Stress")
	void SetDarkness(float InDarkness);

	/**
	 * 연출된 공개 구간 동안 몸의 맥박을 끈다. 이미 울리던 맥박은 멈추고,
	 * 구간이 끝날 때 맥박 하나로 정적을 풀어 줄 수도 있다.
	 */
	void SuppressHeartbeat(float DurationSeconds, bool bPlayOneBeatOnRelease);

	/**
	 * §5.2 숨 참기. 참는 동안 심박은 소리도 소음도 아니다. 놓으면 1.5배 반동이
	 * 몇 초 온다 — 스트레스 0.85 위에서는 그 반동이 그대로 새는 소음이다.
	 */
	void BeginBreathHold(float MaximumSeconds);
	void EndBreathHold(bool bRebound);
	bool IsBreathHeld() const { return bBreathHeld; }

	/** 현재 분당 호흡수. 폰의 호흡 흔들림에 쓴다. */
	UFUNCTION(BlueprintPure, Category = "Stress")
	float GetBreathsPerMinute() const;

	/**
	 * 숨이 찬 정도 0~1. 폰이 달리는 동안 매 프레임 넣고, 넣는 값이 0으로
	 * 떨어져도 여기서 6초에 걸쳐 스스로 가라앉는다 — 멈춰 섰다고 바로 숨이
	 * 고르지는 않는다. 스트레스와 따로 숨소리를 올린다.
	 */
	void SetExertion(float Exertion01);

	/**
	 * 놀라서 들이켜는 숨 한 번. 0.4 넘는 놀람이 스스로 부르고, 참았던 숨을
	 * 놓을 때도 온다. 7초에 한 번 — 놀람마다 헐떡이면 몸이 아니라 효과음이다.
	 */
	void PlayGasp(bool bIgnoreCooldown = false);

	/** 추격이 끝났거나 아침이 왔을 때 떨리며 내쉬는 숨. 10초에 한 번. 겁먹은 몸만 쉰다. */
	void PlayReliefExhale();

	/**
	 * 공포가 무너지는 자리(§20.1 밤3 P4의 0.90 → 0.30). 스트레스를 Ceiling까지
	 * Seconds에 걸쳐 내리고, 쌓여 있던 놀람과 위협 압박을 비운다. 한 번에
	 * 떨어뜨리면 숨 루프와 비네트가 튄다. 이미 Ceiling 아래면 아무것도 안 한다.
	 */
	void ApplyRelief(float Ceiling, float Seconds);

	UPROPERTY(BlueprintAssignable, Category = "Stress|Events")
	FIGStressChangedSignature OnStressChanged;

protected:
	/**
	 * 완전한 어둠에 서 있을 때 초당 오르는 스트레스.
	 *
	 * 초당 값이라 오해하기 쉽다. 원래 0.055일 때는 미터가 9초 만에 절반, 18초 만에 꽉 찼다.
	 * 한 번 건너는 복도라면 괜찮지만, 어둠 속에서 몇 분을 보내는 챕터에서는 소용이 없다.
	 * 포화된 미터는 아무 의미가 없기 때문이다. 0.012에서는 완전한 어둠에서 절반까지 약 42초,
	 * 포화까지 약 83초가 걸린다. 어둠은 하한선을 정하고, 놀람은 그 위로 올라갈 여지가 남는다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stress", meta = (ClampMin = "0.0"))
	float DarknessRate = 0.012f;

	/** 위협 압박이 최대일 때 초당 오르는 스트레스. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stress", meta = (ClampMin = "0.0"))
	float ThreatRate = 0.42f;

	/** 아무 압박도 없을 때 초당 줄어드는 스트레스. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stress", meta = (ClampMin = "0.0"))
	float RecoveryRate = 0.075f;

	/** 안정 시와 공황 시 심박수, 분당 박동. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stress", meta = (ClampMin = "30.0"))
	float RestingBPM = 62.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stress", meta = (ClampMin = "60.0"))
	float PanicBPM = 148.0f;

private:
	friend class AIGAudioPresentationProbe;
	friend class AIGGameplayRealismProbe;
	bool IsBreathPresentationSuppressed() const;
	/** 공포 상태가 바뀌거나 들리는 동안에만 프레임 업데이트를 켠다. */
	void RefreshTickState();
	void UpdateStress(float DeltaSeconds);
	void UpdateHeartbeat(float DeltaSeconds);
	void PlayHeartbeat(float EffectiveStress);
	/** 숨의 루프. 스트레스·숨참·반동으로 볼륨, 숨을 참는 동안 0. */
	void UpdateBreathLayer(float DeltaSeconds);
	/** 2D 숨 한 번. CutSeconds가 양수면 그 뒤로 잘라 낸다 — 녹음이 길 때. */
	void PlayBreathOneShot(USoundBase* Sound, float Volume, float CutSeconds);
	/** §19.8. 심박 경고가 켜져 있을 때 비네트가 부푸는 배율. */
	float GetHeartbeatWarningScale() const;

	/** §18.3. 접근성의 멀미 완화 비네트 세기. 없으면 0이다. */
	float GetComfortVignetteStrength() const;
	void UpdatePostProcess();

	UPROPERTY(Transient)
	TObjectPtr<UPostProcessComponent> FearPostProcess;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> HeartbeatComponent;

	/** 유담의 숨. 2D, PLAYER 버스, 상시 베드. 배수는 1이고 페이더가 볼륨이다. */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> BreathComponent;
	/** 들이켜거나 내쉬는 숨은 한 번에 하나만 낸다. */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> BreathOneShotComponent;
	/** 폰이 넣은 숨찬 정도와, 거기서 스스로 가라앉는 값. */
	float ExertionReported = 0.0f;
	float Exertion = 0.0f;
	float BreathLevelTarget = 0.0f;
	float BreathPitchTarget = 1.0f;
	double LastGaspSeconds = -1000.0;
	double LastReliefSeconds = -1000.0;

	float Stress = 0.0f;
	float Darkness = 0.0f;
	float ThreatPressure = 0.0f;
	/** 놀람 충격은 따로 줄어들어서, 평탄하게 이어지지 않고 순간 스파이크로 읽힌다. */
	float ScareCharge = 0.0f;
	float BeatPhase = 0.0f;
	float HeartbeatSuppressionRemaining = 0.0f;
	/** ApplyRelief가 건 하강. 남은 시간 동안 초당 ReliefRate씩 ReliefCeiling까지. */
	float ReliefCeiling = 1.0f;
	float ReliefRate = 0.0f;
	float ReliefRemaining = 0.0f;
	bool bPlayHeartbeatOnSuppressionRelease = false;
	bool bBreathHeld = false;
	/** 숨을 놓은 뒤 반동이 남은 시간. 심박이 커지고 빨라진다. */
	float HeartbeatReboundRemaining = 0.0f;
	/** 지금 만드는 박동에 걸 반동 배율. UpdateHeartbeat이 정하고 PlayHeartbeat이 읽는다. */
	float HeartbeatReboundScaleNow = 1.0f;
};
