#include "Interaction/IGPickupItem.h"

#include "Audio/IGAudioHelpers.h"
#include "Audio/IGToneSequenceSoundWave.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Entity/IGNoiseSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "IndieGame.h"
#include "Narrative/IGMissingFloorNarrativeSubsystem.h"
#include "Narrative/IGStoryHelpers.h"
#include "Player/IGHorrorHUD.h"
#include "Player/IGPlayerCharacter.h"
#include "TimerManager.h"

namespace IGPickup
{
	// §5.1: 집어 드는 소리. 내려놓는 게 아니라 드는 쪽이라 짧다.
	constexpr float PickupLoudness = 0.14f;
}

AIGPickupItem::AIGPickupItem()
{
	PrimaryActorTick.bCanEverTick = false;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));
	SetRootComponent(MeshComponent);
	MeshComponent->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	MeshComponent->SetGenerateOverlapEvents(false);
	MeshComponent->SetCanEverAffectNavigation(false);
	MeshComponent->SetMobility(EComponentMobility::Movable);

	InteractionPrompt = NSLOCTEXT("IGPickupItem", "DefaultPrompt", "집기");
}

void AIGPickupItem::ConfigurePrototypeVisuals(
	UStaticMesh* Mesh,
	UMaterialInterface* Material,
	const FVector& Scale,
	const bool bSimulatePhysics,
	const float MassKg)
{
	if (!Mesh)
	{
		return;
	}

	MeshComponent->SetStaticMesh(Mesh);
	MeshComponent->SetMaterial(0, Material);
	MeshComponent->SetRelativeScale3D(Scale);

	if (bSimulatePhysics)
	{
		MeshComponent->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
		MeshComponent->SetSimulatePhysics(true);
		MeshComponent->SetMassOverrideInKg(NAME_None, FMath::Max(0.05f, MassKg));
		// 작은 픽업은 CCD가 없으면 얇은 선반을 뚫고 지나가고, 캡슐에 한 번 닿은 뒤에도 계속 미끄러진다.
		// 이 장면에서 상호작용하는 소품은 몇 개뿐이라 CCD 비용이 낮고, 감쇠를 더 세게 걸면 핀볼이 아니라
		// 집안 물건처럼 움직인다.
		MeshComponent->SetUseCCD(true);
		MeshComponent->SetPhysicsMaxAngularVelocityInDegrees(720.0f);
		MeshComponent->SetAngularDamping(2.0f);
		MeshComponent->SetLinearDamping(0.65f);
	}
	bInitiallySimulatedPhysics = bSimulatePhysics;
}

void AIGPickupItem::BeginPlay()
{
	Super::BeginPlay();

	if (!InteractionTag.IsValid())
	{
		InteractionTag = FGameplayTag::RequestGameplayTag(FName(TEXT("Interaction.Pickup")), false);
	}

	InitialWorldTransform = GetActorTransform();
	bInitialTransformCaptured = true;

	// 런타임에 스폰한 프로토타입 액터는 SpawnActor가 돌아온 직후에 설정되는데, 이미 돌고 있는 월드에서는
	// BeginPlay보다 뒤다. 다음 틱에 맞춰서, StateTagOnPickup, 픽업 모드, 고정 구매 프로필이
	// 저작된 값에 먼저 닿게 한다.
	bRestoreReconcilePending = true;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(
			this,
			&ThisClass::ReconcileRestoredPickedUpState);
	}
	else
	{
		bRestoreReconcilePending = false;
	}
}

bool AIGPickupItem::CanInteract_Implementation(AActor* Interactor) const
{
	if (bRestoreReconcilePending
		|| !Super::CanInteract_Implementation(Interactor)
		|| bPickedUp)
	{
		return false;
	}

	// 손에는 물건 하나만 들 수 있다. 남은 같은 물건들은 프롬프트를 더 내지 않는다.
	if (PickupMode == EIGPickupMode::CarryInHand)
	{
		if (const AIGPlayerCharacter* Character = Cast<AIGPlayerCharacter>(Interactor);
			Character && Character->GetCarriedActor() != nullptr)
		{
			const AIGPickupItem* CarriedPickup =
				Cast<AIGPickupItem>(Character->GetCarriedActor());
			const bool bCanSwapProfile =
				CarriedPickup
				&& CarriedPickup != this
				&& PurchaseProfileOnPickup != EIGPurchaseProfile::Unset
				&& CarriedPickup->PurchaseProfileOnPickup
					!= EIGPurchaseProfile::Unset
				&& !IsPurchaseCommitted();
			if (!bCanSwapProfile)
			{
				return false;
			}
		}
	}

	return true;
}

void AIGPickupItem::CompleteInteraction_Implementation(const FIGInteractionContext& Context)
{
	Super::CompleteInteraction_Implementation(Context);

	if (bPickedUp)
	{
		return;
	}

	AIGPlayerCharacter* Character =
		Cast<AIGPlayerCharacter>(Context.Interactor);
	if (PickupMode == EIGPickupMode::CarryInHand
		&& Character
		&& Character->GetCarriedActor()
		&& Character->GetCarriedActor() != this)
	{
		AIGPickupItem* PreviousPickup =
			Cast<AIGPickupItem>(Character->GetCarriedActor());
		if (!PreviousPickup || !PreviousPickup->ReturnForProfileSwap(Character))
		{
			return;
		}
	}

	if (!FinishPickup(
			Character ? static_cast<AActor*>(Character) : Context.Interactor.Get(),
			false,
			true))
	{
		return;
	}

	// 손에 들거나 주머니에 넣는 전환이 성공한 뒤에만 확정한다. 관찰자는 OnPickedUp이 방송되기 전에
	// 안정된 프로필과 스토리 상태를 본다.
	CommitPurchaseProfile();
	if (StateTagOnPickup.IsValid())
	{
		IGStory::AddState(this, StateTagOnPickup);
	}
	OnPickedUp.Broadcast(this);
}

void AIGPickupItem::CommitPurchaseProfile()
{
	if (PurchaseProfileOnPickup == EIGPurchaseProfile::Unset)
	{
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	UIGMissingFloorNarrativeSubsystem* Narrative = GameInstance
		? GameInstance->GetSubsystem<UIGMissingFloorNarrativeSubsystem>()
		: nullptr;
	if (!Narrative)
	{
		return;
	}

	if (IsPurchaseCommitted())
	{
		return;
	}
	Narrative->SetStorePurchaseProfile(PurchaseProfileOnPickup);
}

bool AIGPickupItem::IsPurchaseCommitted() const
{
	return IGStory::HasState(
		this,
		FGameplayTag::RequestGameplayTag(
			FName(TEXT("State.CH01.Morning.WaterPurchased")),
			false));
}

bool AIGPickupItem::ReturnForProfileSwap(AIGPlayerCharacter* Character)
{
	if (!Character
		|| !bPickedUp
		|| PurchaseProfileOnPickup == EIGPurchaseProfile::Unset
		|| IsPurchaseCommitted()
		|| !Character->ReleaseCarriedActor(this))
	{
		return false;
	}

	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	if (bInitialTransformCaptured)
	{
		SetActorTransform(
			InitialWorldTransform,
			false,
			nullptr,
			ETeleportType::TeleportPhysics);
	}
	SetActorHiddenInGame(false);
	MeshComponent->SetCollisionProfileName(
		bInitiallySimulatedPhysics
			? UCollisionProfile::PhysicsActor_ProfileName
			: UCollisionProfile::BlockAll_ProfileName);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	MeshComponent->SetSimulatePhysics(bInitiallySimulatedPhysics);
	SetInteractionEnabled(true);
	bPickedUp = false;
	bRestoreReconcilePending = false;
	return true;
}

bool AIGPickupItem::MatchesRestoredPurchaseProfile() const
{
	if (PurchaseProfileOnPickup == EIGPurchaseProfile::Unset)
	{
		return true;
	}

	const UGameInstance* GameInstance = GetGameInstance();
	const UIGMissingFloorNarrativeSubsystem* Narrative = GameInstance
		? GameInstance->GetSubsystem<UIGMissingFloorNarrativeSubsystem>()
		: nullptr;
	if (!Narrative)
	{
		return true;
	}

	const EIGPurchaseProfile SelectedProfile =
		Narrative->GetStorePurchaseProfile();
	return SelectedProfile == EIGPurchaseProfile::Unset
		|| SelectedProfile == PurchaseProfileOnPickup;
}

void AIGPickupItem::ReconcileRestoredPickedUpState()
{
	if (bPickedUp)
	{
		bRestoreReconcilePending = false;
		return;
	}

	// 체크포인트 뒤에 재시작하면 같은 물건을 두 번 내놓지 않는다. bInteractionEnabled는 건드리지 않고
	// 대기 중인 게이트만 지운다. 다음 챕터용 픽업을 일부러 치워 둔 호출자는 그대로 보존된다.
	if (!StateTagOnPickup.IsValid()
		|| !IGStory::HasState(this, StateTagOnPickup))
	{
		bRestoreReconcilePending = false;
		return;
	}

	if (PickupMode == EIGPickupMode::CarryInHand
		&& PurchaseProfileOnPickup != EIGPurchaseProfile::Unset
		&& !MatchesRestoredPurchaseProfile()
		&& !IsPurchaseCommitted())
	{
		// 계산 전 세이브는 고른 병을 손에 돌려주고, 나머지 저작 프로필은 다른 선택을 위해 선반에 남긴다.
		bRestoreReconcilePending = false;
		return;
	}

	ApplyRestoredPickedUpState(
		PickupMode == EIGPickupMode::CarryInHand
		&& MatchesRestoredPurchaseProfile());
}

void AIGPickupItem::ApplyRestoredPickedUpState(const bool bAttachToPlayer)
{
	if (bPickedUp)
	{
		bRestoreReconcilePending = false;
		return;
	}

	if (bAttachToPlayer)
	{
		bRestoreReconcilePending = true;
		RestoreAttachAttemptCount = 0;
		TryAttachRestoredPickup();
		return;
	}

	bRestoreReconcilePending = false;
	FinishPickup(nullptr, false, false, false);
}

void AIGPickupItem::TryAttachRestoredPickup()
{
	if (bPickedUp)
	{
		bRestoreReconcilePending = false;
		return;
	}

	UWorld* World = GetWorld();
	APlayerController* PlayerController =
		World ? World->GetFirstPlayerController() : nullptr;
	AIGPlayerCharacter* Character = PlayerController
		? Cast<AIGPlayerCharacter>(PlayerController->GetPawn())
		: nullptr;
	if (Character)
	{
		if (FinishPickup(Character, false, false))
		{
			bRestoreReconcilePending = false;
			return;
		}
	}

	++RestoreAttachAttemptCount;
	if (World && RestoreAttachAttemptCount < MaxRestoreAttachAttempts)
	{
		World->GetTimerManager().SetTimerForNextTick(
			this,
			&ThisClass::TryAttachRestoredPickup);
		return;
	}

	// 폰이 끝내 준비되지 않으면 하나뿐인 물건을 소모하거나 숨기지 않는다. 액터는 호출자가 정한
	// 활성/치워 둔 상태로 돌아가니, 나중에 챕터가 공개하거나 플레이어가 직접 상호작용해서 복구할 수 있다.
	bRestoreReconcilePending = false;
	UE_LOG(
		LogIndieGame,
		Error,
		TEXT(
			"Pickup restore could not find the player pawn after %d attempts; "
			"leaving %s recoverable in the world."),
		RestoreAttachAttemptCount,
		*GetName());
}

bool AIGPickupItem::FinishPickup(
	AActor* Interactor,
	const bool bBroadcast,
	const bool bPlayFeedback,
	const bool bAllowCarry)
{
	AIGPlayerCharacter* Character = Cast<AIGPlayerCharacter>(Interactor);
	if (!Character && GetWorld())
	{
		const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
		Character = PlayerController
			? Cast<AIGPlayerCharacter>(PlayerController->GetPawn())
			: nullptr;
	}

	// 손에는 하나만 놓을 수 있다. 같은 물건이 더 있으면(예: 체크포인트 복원으로 소비되는 나머지 물 두 병)
	// 주머니 경로로 들어가 사라진다.
	const bool bShouldCarry =
		bAllowCarry
		&& PickupMode == EIGPickupMode::CarryInHand
		&& Character
		&& Character->GetCarriedActor() == nullptr;
	if (bAllowCarry
		&& PickupMode == EIGPickupMode::CarryInHand
		&& !bShouldCarry)
	{
		return false;
	}

	MeshComponent->SetSimulatePhysics(false);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (bShouldCarry
		&& !Character->CarryActor(this, CarryOffset, CarryRotation))
	{
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		MeshComponent->SetSimulatePhysics(bInitiallySimulatedPhysics);
		return false;
	}

	bPickedUp = true;
	bRestoreReconcilePending = false;
	SetInteractionEnabled(false);
	if (!bShouldCarry)
	{
		SetActorHiddenInGame(true);
	}

	if (bPlayFeedback)
	{
		// 예전엔 발소리를 1.6배로 올려 썼다. 손에 드는 소리는 손 소리여야 하고,
		// 내 손 소리는 다른 손 소리(노크·가방)와 같은 버스를 탄다.
		IGAudio::SpawnOneShotAt(
			this,
			UIGToneSequenceSoundWave::CreatePickupRustle(this),
			GetActorLocation(),
			0.6f,
			1.0f,
			90.0f,
			700.0f,
			EIGAudioBus::Player);
		if (!ThoughtOnPickup.IsEmpty())
		{
			AIGHorrorHUD::PushThought(this, ThoughtOnPickup, 3.4f);
		}
		// 진짜 줍기일 때만 소리가 난다. 체크포인트 복원은 피드백을 끈 채 여기를 지나므로 조용해야 한다.
		// 아니면 불러올 때마다 건물의 귀가 울린다.
		if (UWorld* World = GetWorld())
		{
			if (UIGNoiseSubsystem* Noise = World->GetSubsystem<UIGNoiseSubsystem>())
			{
				Noise->ReportNoise(GetActorLocation(), IGPickup::PickupLoudness, Character);
			}
		}
	}

	if (bBroadcast)
	{
		OnPickedUp.Broadcast(this);
	}
	return true;
}
