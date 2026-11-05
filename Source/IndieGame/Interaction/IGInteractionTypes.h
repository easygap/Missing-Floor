#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "GameplayTagContainer.h"
#include "IGInteractionTypes.generated.h"

class AActor;
class UActorComponent;

/** 상호작용이 끝난 이유. 성공으로 끝나는 건 Completed뿐이다. */
UENUM(BlueprintType)
enum class EIGInteractionEndReason : uint8
{
	Released UMETA(DisplayName = "Released Early"),
	FocusLost UMETA(DisplayName = "Focus Lost"),
	Cancelled UMETA(DisplayName = "Cancelled"),
	Completed UMETA(DisplayName = "Completed"),
	OwnerEndPlay UMETA(DisplayName = "Owner End Play")
};

/**
 * 상호작용 콜백에 넘기는 안정된 페이로드.
 * 문맥 데이터가 더 필요하면 인터페이스 함수마다 인자를 늘리지 말고 여기에 추가한다.
 */
USTRUCT(BlueprintType)
struct INDIEGAME_API FIGInteractionContext
{
	GENERATED_BODY()

	/** 상호작용을 시작한 액터(보통 소유 폰). */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<AActor> Interactor = nullptr;

	/** 상호작용을 조율하는 컴포넌트. */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UActorComponent> SourceComponent = nullptr;

	/** 상호작용을 받는 액터. */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<AActor> TargetActor = nullptr;

	/** 상호작용이 시작될 때 잡아 둔 트레이스 결과. */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	FHitResult HitResult;

	/** 대상이 정해 주는 의미 식별자. 유효하지 않을 수 있다. */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	FGameplayTag InteractionTag;

	/** 입력을 누르고 있던 게임 시간(초). */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	float HeldDuration = 0.0f;

	/** 0~1로 정규화한 홀드 진행도. */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	float HoldProgress = 0.0f;
};
