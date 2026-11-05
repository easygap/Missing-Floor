#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

class UIGStoryStateSubsystem;

/** 지속 스토리 상태 서브시스템에 접근하는 편의 함수. */
namespace IGStory
{
	INDIEGAME_API UIGStoryStateSubsystem* GetStorySubsystem(const UObject* WorldContext);

	/** 태그가 유효하지 않거나 서브시스템이 없으면 false를 반환한다. */
	INDIEGAME_API bool HasState(const UObject* WorldContext, const FGameplayTag& StateTag);

	/** 유효하지 않은 태그는 아무 일도 하지 않는다. 새로 추가됐으면 true를 반환한다. */
	INDIEGAME_API bool AddState(const UObject* WorldContext, const FGameplayTag& StateTag);
}
