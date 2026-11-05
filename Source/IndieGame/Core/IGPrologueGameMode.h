#pragma once

#include "CoreMinimal.h"
#include "Core/IGGameMode.h"
#include "IGPrologueGameMode.generated.h"

class AIGPrologueWorldScene;

/**
 * 프롤로그 아침 루틴 전용 맵의 게임 모드.
 * 생성형 월드는 일부러 여기에 가둔다. 앞으로 만들 스토리 맵이 프로젝트 공용
 * 게임 모드에서 프로토타입 지오메트리를 물려받지 않게 하려는 것이다.
 */
UCLASS()
class INDIEGAME_API AIGPrologueGameMode : public AIGGameMode
{
	GENERATED_BODY()

public:
	AIGPrologueGameMode();
	virtual void StartPlay() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<AIGPrologueWorldScene> WorldScene;
};
