#pragma once

#include "CoreMinimal.h"

/**
 * 경첩 문과 미닫이 문 액터가 같이 쓰는 최소한의 smoothstep 트윈.
 * 소유자는 bActive가 true인 동안만 Tick을 켜서, 문이 가만히 있을 때는 틱이 돌지 않게 한다.
 */
struct FIGDoorAnimation
{
	float Elapsed = 0.0f;
	float Duration = 0.9f;
	float StartValue = 0.0f;
	float TargetValue = 0.0f;
	float CurrentValue = 0.0f;
	bool bActive = false;

	void Begin(const float FromValue, const float ToValue, const float InDuration)
	{
		StartValue = FromValue;
		TargetValue = ToValue;
		CurrentValue = FromValue;
		Duration = FMath::Max(InDuration, 0.05f);
		Elapsed = 0.0f;
		bActive = true;
	}

	/** 트윈을 진행한다. 이번 업데이트에서 끝났으면 true를 반환한다. */
	bool Advance(const float DeltaSeconds)
	{
		if (!bActive)
		{
			return false;
		}

		Elapsed += FMath::Max(0.0f, DeltaSeconds);
		const float LinearAlpha = FMath::Clamp(Elapsed / Duration, 0.0f, 1.0f);
		CurrentValue = FMath::Lerp(
			StartValue,
			TargetValue,
			FMath::SmoothStep(0.0f, 1.0f, LinearAlpha));

		if (LinearAlpha >= 1.0f)
		{
			bActive = false;
			CurrentValue = TargetValue;
			return true;
		}

		return false;
	}
};
