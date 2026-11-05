#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "IGGameMode.generated.h"

/** 스토리 레벨들이 함께 쓰는 기본 게임 모드. */
UCLASS()
class INDIEGAME_API AIGGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AIGGameMode();
};
