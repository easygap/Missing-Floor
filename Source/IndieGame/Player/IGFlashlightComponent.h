#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "GameplayTagContainer.h"
#include "IGFlashlightComponent.generated.h"

class USpotLightComponent;
class UIGAccessibilitySubsystem;
class UIGBeamDustComponent;

/**
 * 현관 신발장 위에서 챙긴 뒤 가지고 다니는 손전등. 챙긴 기록(State.MissingFloor.HasFlashlight)이
 * 저장되고, 밤이 손전등을 몰래 쥐여 주지 않는다.
 *
 * 일부러 형편없는 손전등이다. 편의점에서 파는 싸구려 토치의 따뜻하고 좁고
 * 약간 고르지 않은 빔이다. 머리에 단 게 아니라 손에 든 느낌을 주는 것이 세 가지다.
 * 빔이 시야보다 몇 도 늦게 따라오고, 걸음 주기에 맞춰 흔들리고, 발이 닿을 때 살짝 밀린다.
 *
 * 건전지는 켜 둔 만큼 닳는다(새것으로 12분). 다 닳아도 빛이 꺼지지는 않고 발밑을
 * 비출 만큼은 남아 진행이 막히지 않는다. 꺼 두면 조금 살아나고, 20% 아래에서는
 * 깜박인다. 남은 양은 게이지가 아니라 빛의 세기로 읽는다.
 */
UCLASS(ClassGroup = (IndieGame), meta = (BlueprintSpawnableComponent))
class INDIEGAME_API UIGFlashlightComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UIGFlashlightComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	static FGameplayTag GetOwnershipTag();
	/** 저장된 소유 기록을 읽어 쓸 수 있는지 정한다. 켜는 소리는 내지 않는다. */
	void RefreshOwnership();
	virtual void TickComponent(
		float DeltaSeconds,
		ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	/** 손전등을 켜거나 끈다. 바뀐 상태를 반환한다. */
	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	bool Toggle();

	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void SetOn(bool bNewOn);

	UFUNCTION(BlueprintPure, Category = "Flashlight")
	bool IsOn() const { return bOn; }

	/**
	 * 빔이 지금 쓸 만한 빛을 실제로 내고 있는지.
	 *
	 * IsOn()과 다르다. 압박 연출이 스위치는 켜 둔 채 빔을 한 번에 아주 잠깐
	 * 10분의 1쯤으로 약하게 만들 수 있다. 공포 모델은 그 프레임을 어둠으로 봐야 한다.
	 * 그렇지 않으면 게임에서 시각적으로 가장 까만 순간이 완전히 밝은 것으로 읽혀서,
	 * 플레이어의 맥박이 올라가야 할 바로 그때 떨어진다.
	 */
	UFUNCTION(BlueprintPure, Category = "Flashlight")
	bool IsProvidingLight() const { return bOn && BrownOutTimer <= 0.0f; }

	/** 플레이어가 손전등을 집은 적이 있는지. */
	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void SetAvailable(bool bNewAvailable);

	UFUNCTION(BlueprintPure, Category = "Flashlight")
	bool IsAvailable() const { return bAvailable; }

	/** 남은 건전지(0~1). HUD에는 내보내지 않는다. */
	UFUNCTION(BlueprintPure, Category = "Flashlight")
	float GetBatteryFraction() const { return BatteryFraction; }

	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void RefillBattery(float Fraction);
	/** 어둑시니에게 잡혀 빛을 먹힌 만큼 건전지가 준다. */
	void DrainBattery(const float Fraction) { RefillBattery(-FMath::Max(Fraction, 0.0f)); }

	/**
	 * 위층 사람에게 잡히며 손에서 떨어뜨렸다. 잡힌 자리의 바닥에 놓인 손전등
	 * (AIGDroppedFlashlight)을 주울 때까지 쓸 수 없다. 소유 기록은 그대로다.
	 */
	void SetDropped(bool bInDropped);
	bool IsDropped() const { return bDropped; }

	/** 지금 건전지로 낼 수 있는 빛의 비율. 다 닳아도 바닥값 아래로는 내려가지 않는다. */
	float GetCellOutput() const;

	/** 주머니에 넣어 둔 건전지. 약해진 손전등을 다시 켤 때 하나씩 갈아 끼운다. */
	void AddSpareBattery() { ++SpareBatteries; }
	int32 GetSpareBatteries() const { return SpareBatteries; }

	/** 빔을 툭 민다. 발소리나 놀람 연출 때 쓴다. */
	void AddImpulse(const FRotator& Impulse);

	/** 연출 전용 어둠 큐. 스위치와 사용 가능 여부는 그대로다. */
	void TriggerBrownOut(float DurationSeconds);

	/**
	 * 잡히는 순간 손에서 튕겨 나간 손전등. 빛이 천장을 한 번 쓸고 바닥에 떨어져
	 * 한두 번 튄다. 화면만 바꾸고 켜짐 상태는 그대로 둔다. 동작 감소에서는 쓰지 않는다.
	 */
	void PlayKnockLoose();
	void ClearKnockLoose();

	/** 이 빔이 드러내는 공중의 석고 먼지. §11 V1 참고. */
	UFUNCTION(BlueprintPure, Category = "Flashlight")
	UIGBeamDustComponent* GetBeamDust() const { return BeamDust; }

protected:
	/** 완충 상태에서 빔의 세기(칸델라). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flashlight", meta = (ClampMin = "0.0"))
	float BeamIntensity = 7600.0f;

	/** 빔이 시야를 따라잡는 속도. 낮을수록 손에 묵직하다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flashlight", meta = (ClampMin = "0.5"))
	float SwayFollowSpeed = 7.5f;

private:
	friend class AIGGameplayRealismProbe;
	UFUNCTION()
	void HandleStoryStateChanged(FGameplayTag StateTag, bool bAdded);
	void UpdateSway(float DeltaSeconds);
	float SampleFlicker(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category = "Flashlight", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpotLightComponent> Beam;

	/** 발밑까지 비추는 넓은 빛. 벽이나 문을 통과하지 않는다. */
	UPROPERTY(VisibleAnywhere, Category = "Flashlight", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpotLightComponent> Spill;

	/**
	 * 원뿔 안에 떠 있는 석고 먼지. 손전등만 이것을 드러낼 수 있으니 손전등 소속이고,
	 * 흔들린 빔 자체의 트랜스폼으로 구동하므로 알갱이는 시야가 아니라 건물에 걸려 있다.
	 */
	UPROPERTY(VisibleAnywhere, Category = "Flashlight", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UIGBeamDustComponent> BeamDust;

	UPROPERTY(Transient)
	TObjectPtr<UIGAccessibilitySubsystem> AccessibilitySubsystem;

	FRotator SwayOffset = FRotator::ZeroRotator;
	FRotator ImpulseOffset = FRotator::ZeroRotator;
	FRotator PreviousWorldRotation = FRotator::ZeroRotator;
	float BatteryFraction = 1.0f;
	/** 꺼진 시각. 다시 켤 때 그동안 살아난 만큼을 더한다(꺼진 동안은 틱이 없다). */
	double SwitchedOffSeconds = -1.0;
	/** 건전지가 약하다는 속말을 이번 건전지에서 이미 했다. */
	bool bLowBatteryNoticed = false;
	int32 SpareBatteries = 0;
	float FlickerTime = 0.0f;
	float FlickerValue = 1.0f;
	float BrownOutTimer = 0.0f;
	/** 손을 떠난 뒤 흐른 시간. 음수면 손에 쥐고 있다. */
	float KnockLooseAge = -1.0f;
	/** 손을 떠나던 순간 빛이 향하던 높이(월드 피치). */
	float KnockLooseStartPitch = 0.0f;
	uint32 NoiseCounter = 0;
	bool bOn = false;
	bool bAvailable = false;
	bool bDropped = false;
};
