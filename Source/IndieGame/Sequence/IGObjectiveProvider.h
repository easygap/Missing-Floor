#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "IGObjectiveProvider.generated.h"

/**
 * 현재 스토리 목표를 가진 액터나 객체를 표시하는 마커 UObject 인터페이스.
 * 구현은 네이티브로 두어서, 목표 평가가 HUD에서 부르는 작은 무할당 쿼리로 남게 한다.
 */
UINTERFACE(MinimalAPI)
class UIGObjectiveProvider : public UInterface
{
	GENERATED_BODY()
};

class INDIEGAME_API IIGObjectiveProvider
{
	GENERATED_BODY()

public:
	/** 화면 위쪽에 잠깐 뜨는 목표 한 줄. 표시 언어를 따른다. */
	virtual FText GetObjectiveText() const = 0;

	/**
	 * 제공자의 목표 시퀀스에서 정규화한 진행도.
	 * 비활성이면 0을 반환하고, 시퀀스를 마치면 1을 반환한다.
	 */
	virtual float GetObjectiveProgress() const = 0;
};
