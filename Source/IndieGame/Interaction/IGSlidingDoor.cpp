#include "Interaction/IGSlidingDoor.h"

#include "Audio/IGAudioHelpers.h"
#include "Audio/IGToneSequenceSoundWave.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Entity/IGNoiseSubsystem.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

namespace IGSlidingDoor
{
	// §5.1: 레일을 긁으며 가는 소리라 여닫이문 조용히 열기보다 크다.
	// 미닫이에는 「천천히」가 없다 — 레일이 소리를 만드는 것이지
	// 손이 만드는 게 아니다.
	constexpr float SlideLoudness = 0.22f;
}

AIGSlidingDoor::AIGSlidingDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	DoorRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DoorRoot"));
	SetRootComponent(DoorRoot);

	LeftPanel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftPanel"));
	LeftPanel->SetupAttachment(DoorRoot);
	LeftPanel->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	LeftPanel->SetGenerateOverlapEvents(false);
	LeftPanel->SetCanEverAffectNavigation(false);
	LeftPanel->SetMobility(EComponentMobility::Movable);

	RightPanel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightPanel"));
	RightPanel->SetupAttachment(DoorRoot);
	RightPanel->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	RightPanel->SetGenerateOverlapEvents(false);
	RightPanel->SetCanEverAffectNavigation(false);
	RightPanel->SetMobility(EComponentMobility::Movable);

	ApproachTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("ApproachTrigger"));
	ApproachTrigger->SetupAttachment(DoorRoot);
	ApproachTrigger->SetBoxExtent(FVector(130.0f, 110.0f, 110.0f));
	ApproachTrigger->SetRelativeLocation(FVector(0.0f, 0.0f, 110.0f));
	ApproachTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ApproachTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	ApproachTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	ApproachTrigger->SetGenerateOverlapEvents(true);
}

void AIGSlidingDoor::ConfigurePrototypeVisuals(
	UStaticMesh* CubeMesh,
	UMaterialInterface* GlassMaterial,
	UMaterialInterface* FrameMaterial,
	const FVector& PanelSize)
{
	if (!CubeMesh)
	{
		return;
	}

	PanelSlideDistance = PanelSize.Y * 0.92f;

	// 패널 둘은 액터 중심에서 만나고, 각자 제 Y 부호 방향으로 바깥으로 민다.
	LeftPanel->SetStaticMesh(CubeMesh);
	LeftPanel->SetMaterial(0, GlassMaterial);
	// 반투명 유리가 불투명한 VSM 실루엣을 만들면 안 된다. 읽히는 문 그림자는 알루미늄 자식 프레임이 드리운다.
	LeftPanel->SetCastShadow(false);
	LeftPanel->SetRelativeLocation(FVector(0.0f, -PanelSize.Y * 0.5f, PanelSize.Z * 0.5f));
	LeftPanel->SetRelativeScale3D(PanelSize / 100.0f);

	RightPanel->SetStaticMesh(CubeMesh);
	RightPanel->SetMaterial(0, GlassMaterial);
	RightPanel->SetCastShadow(false);
	RightPanel->SetRelativeLocation(FVector(0.0f, PanelSize.Y * 0.5f, PanelSize.Z * 0.5f));
	RightPanel->SetRelativeScale3D(PanelSize / 100.0f);

	// 패널마다 알루미늄 프레임을 다 두른다. 세로틀, 가로틀, 중간 가로틀, 어두운 맞닿는 면 이음매가 있어서
	// 각 문짝이 진짜 가게 유리문처럼 보인다.
	int32 DetailIndex = 0;
	auto AddPanelDetail = [this, CubeMesh, &DetailIndex, &PanelSize](
		UStaticMeshComponent* Panel, UMaterialInterface* Material,
		const FVector& LocalCenterCm, const FVector& SizeCm)
	{
		UStaticMeshComponent* Detail = NewObject<UStaticMeshComponent>(
			this,
			*FString::Printf(TEXT("PanelDetail%d"), DetailIndex++));
		Detail->SetupAttachment(Panel);
		// 스케일된 패널의 자식이니 패널 로컬 프레임으로 변환한다.
		Detail->SetRelativeLocation(FVector(
			LocalCenterCm.X / PanelSize.X * 100.0f,
			LocalCenterCm.Y / PanelSize.Y * 100.0f,
			LocalCenterCm.Z / PanelSize.Z * 100.0f));
		Detail->SetStaticMesh(CubeMesh);
		Detail->SetMaterial(0, Material);
		Detail->SetRelativeScale3D(FVector(
			SizeCm.X / PanelSize.X,
			SizeCm.Y / PanelSize.Y,
			SizeCm.Z / PanelSize.Z));
		Detail->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Detail->SetGenerateOverlapEvents(false);
		Detail->SetCanEverAffectNavigation(false);
		Detail->SetMobility(EComponentMobility::Movable);
		Detail->RegisterComponent();
	};

	for (int32 PanelIdx = 0; PanelIdx < 2; ++PanelIdx)
	{
		UStaticMeshComponent* Panel = PanelIdx == 0 ? LeftPanel.Get() : RightPanel.Get();
		const float InnerSide = PanelIdx == 0 ? 1.0f : -1.0f; // toward the meeting gap
		// 세로틀(바깥쪽과 맞닿는 쪽), 위/아래/중간 가로틀이다.
		AddPanelDetail(Panel, FrameMaterial,
			FVector(0, -InnerSide * (PanelSize.Y * 0.5f - 3.5f), 0),
			FVector(PanelSize.X + 2.5f, 7, PanelSize.Z));
		AddPanelDetail(Panel, FrameMaterial,
			FVector(0, InnerSide * (PanelSize.Y * 0.5f - 3.5f), 0),
			FVector(PanelSize.X + 2.5f, 7, PanelSize.Z));
		AddPanelDetail(Panel, FrameMaterial,
			FVector(0, 0, PanelSize.Z * 0.5f - 4.0f),
			FVector(PanelSize.X + 2.5f, PanelSize.Y, 8));
		AddPanelDetail(Panel, FrameMaterial,
			FVector(0, 0, -PanelSize.Z * 0.5f + 6.0f),
			FVector(PanelSize.X + 2.5f, PanelSize.Y, 12));
		AddPanelDetail(Panel, FrameMaterial,
			FVector(0, 0, -PanelSize.Z * 0.10f),
			FVector(PanelSize.X + 3.0f, PanelSize.Y, 7));
		// 맞닿는 면의 어두운 이음매 띠다.
		AddPanelDetail(Panel, FrameMaterial,
			FVector(0, InnerSide * (PanelSize.Y * 0.5f - 0.8f), 0),
			FVector(PanelSize.X + 3.5f, 1.6f, PanelSize.Z));
	}

	// 바닥 가이드 레일과 위쪽 모션 센서 포드다(정적이고 루트에 붙는다).
	auto AddRootDetail = [this, CubeMesh, &DetailIndex](
		UMaterialInterface* Material, const FVector& Center, const FVector& Size)
	{
		UStaticMeshComponent* Detail = NewObject<UStaticMeshComponent>(
			this,
			*FString::Printf(TEXT("DoorRootDetail%d"), DetailIndex++));
		Detail->SetupAttachment(DoorRoot);
		Detail->SetStaticMesh(CubeMesh);
		Detail->SetMaterial(0, Material);
		Detail->SetRelativeLocation(Center);
		Detail->SetRelativeScale3D(Size / 100.0f);
		Detail->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Detail->SetGenerateOverlapEvents(false);
		Detail->SetCanEverAffectNavigation(false);
		Detail->SetMobility(EComponentMobility::Movable);
		Detail->RegisterComponent();
	};
	AddRootDetail(FrameMaterial, FVector(0, 0, 1.2f), FVector(10, PanelSize.Y * 2.2f, 2.4f));
	AddRootDetail(FrameMaterial, FVector(-6, 0, PanelSize.Z + 6.0f), FVector(9, 17, 5));
}

void AIGSlidingDoor::BeginPlay()
{
	Super::BeginPlay();
	ApproachTrigger->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::HandleTriggerBeginOverlap);
	ApproachTrigger->OnComponentEndOverlap.AddDynamic(this, &ThisClass::HandleTriggerEndOverlap);
}

void AIGSlidingDoor::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const bool bFinished = SlideAnimation.Advance(DeltaSeconds);
	const float Offset = SlideAnimation.CurrentValue;
	const float PanelHalfWidth = PanelSlideDistance / 0.92f * 0.5f;
	LeftPanel->SetRelativeLocation(FVector(
		0.0f,
		-PanelHalfWidth - Offset,
		LeftPanel->GetRelativeLocation().Z));
	RightPanel->SetRelativeLocation(FVector(
		0.0f,
		PanelHalfWidth + Offset,
		RightPanel->GetRelativeLocation().Z));

	if (bFinished)
	{
		if (!bOpen)
		{
			LeftPanel->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			RightPanel->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		}
		SetActorTickEnabled(false);
	}
}

void AIGSlidingDoor::PlayChime(const float VolumeMultiplier)
{
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateDoorChime(this),
		GetActorLocation() + FVector(0.0f, 0.0f, 200.0f),
		VolumeMultiplier,
		1.0f,
		220.0f,
		2600.0f);
}

void AIGSlidingDoor::HandleTriggerBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComponent,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}

	++OverlappingPawnCount;
	GetWorldTimerManager().ClearTimer(CloseTimerHandle);
	SetDoorOpen(true);
}

void AIGSlidingDoor::HandleTriggerEndOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComponent,
	int32 OtherBodyIndex)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}

	OverlappingPawnCount = FMath::Max(0, OverlappingPawnCount - 1);
	if (OverlappingPawnCount == 0 && bOpen)
	{
		GetWorldTimerManager().SetTimer(
			CloseTimerHandle,
			this,
			&ThisClass::HandleCloseTimer,
			FMath::Max(CloseDelay, 0.05f),
			false);
	}
}

void AIGSlidingDoor::SetDoorOpen(const bool bInOpen)
{
	if (bOpen == bInOpen)
	{
		return;
	}

	bOpen = bInOpen;
	// 문짝은 자식 컴포넌트로 움직여서 훑기할 수 없다. 열리는 중, 열린 중, 닫히는 중에는 막지 않게 두고
	// 두 문짝이 완전히 닫힌 뒤에만 콜리전을 복원한다. 자동문이 센서 경계에서 폰을 밀거나 가두는 일이 없다.
	LeftPanel->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	RightPanel->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	SlideAnimation.Begin(
		SlideAnimation.CurrentValue,
		bOpen ? PanelSlideDistance : 0.0f,
		SlideDuration);
	SetActorTickEnabled(true);

	if (bOpen && bChimeEnabled)
	{
		PlayChime();
	}

	// 가게 자동문은 상호작용 대상이 아니다. 폰이 센서에 걸어 들어가는 게 동작의 전부다.
	// 그래서 보고는 움직임이 실제로 확정되는 이 한 곳에서 한다.
	if (UWorld* World = GetWorld())
	{
		if (UIGNoiseSubsystem* Noise = World->GetSubsystem<UIGNoiseSubsystem>())
		{
			Noise->ReportNoise(GetActorLocation(), IGSlidingDoor::SlideLoudness, this);
		}
	}
}

void AIGSlidingDoor::HandleCloseTimer()
{
	if (OverlappingPawnCount == 0)
	{
		SetDoorOpen(false);
	}
}
