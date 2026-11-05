#include "Entity/IGMissingFloorMercyDirector.h"

#include "Audio/IGAudioHelpers.h"
#include "Audio/IGMissingFloorAudioSubsystem.h"
#include "Audio/IGToneSequenceSoundWave.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Entity/IGListenerEntity.h"
#include "Core/IGPrologueWorldScene.h"
#include "Entity/IGMissingFloorNightThreeDirector.h"
#include "Kismet/GameplayStatics.h"
#include "GameplayTagContainer.h"
#include "Narrative/IGMissingFloorNarrativeSubsystem.h"
#include "Narrative/IGStoryHelpers.h"
#include "TimerManager.h"

namespace IGMercy
{
	/** 일부러 듬성듬성 본다. 시계가 90초짜리라 촘촘히 볼 필요가 없다. */
	constexpr float TickIntervalSeconds = 0.25f;

	/**
	 * 입상관 울음소리는 플레이어가 어디 있든 마감된 벽을 통해 들린다. 그래서 §21.3 원근 4단 중
	 * 가장 먹먹한 쪽에 놓는다. 이 소리는 건물 안에 물이 있고 움직인다는 걸 알려 줄 뿐이고,
	 * 가라고 시키지는 않는다. 어디로 걸어갈지는 플레이어가 정한다.
	 */
	constexpr int32 PipeCryDistanceStep = 2;
	constexpr float PipeCryVolume = 0.66f;
	constexpr float PipeCryInnerRadius = 220.0f;
	constexpr float PipeCryFalloff = 2200.0f;
	/**
	 * 울음은 한 번의 사건이다. 걸어가 볼 만큼 울고 가라앉는다. 수류는 루프
	 * 파형이라 여기서 끊지 않으면 건물 전체에 밤새, 낮까지 깔린다.
	 */
	constexpr float PipeCrySeconds = 6.0f;
	constexpr float PipeCryFadeSeconds = 1.8f;
	/**
	 * 메모를 쓴 밤에는 배관만 남아 같은 울음이 되풀이된다. 번갈아 조금 낮게 울려
	 * 같은 소리가 두 번 나지 않게 한다. 원근 단계는 그대로다 — 3단으로 내리면 밤3
	 * P3의 「속이 찬 벽」과 겹친다.
	 */
	constexpr float PipeCryAlternatePitch = 0.93f;
	/** 5층 베이 위에 있는 공용 입상관. */
	const FVector RiserLocation = AIGPrologueWorldScene::GetSharedRiserLocation();
	/**
	 * 배관이 우는 자리. 예전에는 밤과 상관없이 5층 수직관에서만 울어서, 첫째와
	 * 둘째 밤에는 올라갈 수도 없는 층을 가리켰다. 밤마다 지금 가야 할 층의
	 * 배관에서 운다. 좌표는 각 퍼즐 감독이 쓰는 자리와 같다.
	 */
	const FVector LobbyMeterPipeLocation(401.0f, -361.0f, 180.0f);
	const FVector BoothPipeLocation(75.0f, -184.0f, 52.0f);
	const FVector RoofDrainPipeLocation(-62.0f, 166.0f, 1340.0f);
	const FVector RoofBypassPipeLocation(72.0f, 166.0f, 1340.0f);
	const FVector BoothPumpPipeLocation(64.0f, -170.0f, 112.0f);

	/**
	 * 401호 문짝은 X = -150 근처에서 폭이 약 92 cm다. 5회 포획 쪽지는 X = -150에서 나와 Y = -269.5에
	 * 멈추니, 이 쪽지는 몇 cm 옆에서 출발해 복도 안쪽으로 더 멀리 간다. 종이 두 장이 같은 타일 위에
	 * 동시에 있어도 서로 겹치지 않는다.
	 */
	const FVector NoteStartLocation(-146.0f, -239.0f, 900.12f);
	const FVector NoteRestLocation(-128.0f, -288.0f, 900.12f);
	constexpr float NoteStartYaw = 2.5f;
	constexpr float NoteRestYaw = 14.0f;
	/** 5회 포획 쪽지의 0.82초보다 느리다. 급할 게 없는 사람이 밀어 준다. */
	constexpr float NoteSlideDuration = 0.94f;
	/** 고무 문풍지, 타일, 그리고 종이가 두 번 내려앉는 소리 순서다. */
	constexpr float NoteFrictionVolume = 0.34f;
}

AIGMissingFloorMercyDirector::AIGMissingFloorMercyDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = IGMercy::TickIntervalSeconds;
	// 시간이 열리기 전에는 볼 게 없다.
	PrimaryActorTick.bStartWithTickEnabled = false;
}

void AIGMissingFloorMercyDirector::Configure(
	AIGListenerEntity* InEntity,
	AIGMissingFloorNightThreeDirector* InNightThree)
{
	Entity = InEntity;
	NightThree = InNightThree;
}

void AIGMissingFloorMercyDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(PipeCryFadeTimer);
	// 끊어 줄 타이머가 없어졌으니 울음도 여기서 멈춘다.
	if (UAudioComponent* Cry = PipeCryVoice.Get())
	{
		Cry->Stop();
	}
	Super::EndPlay(EndPlayReason);
}

UIGMissingFloorNarrativeSubsystem*
AIGMissingFloorMercyDirector::GetNarrative() const
{
	const UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance
		? GameInstance->GetSubsystem<UIGMissingFloorNarrativeSubsystem>()
		: nullptr;
}

void AIGMissingFloorMercyDirector::SetHourActive(const bool bActive)
{
	bHourActive = bActive;
	SetActorTickEnabled(bActive);
	if (!bActive)
	{
		// 낮은 막혀 있을 곳이 아니고, 어젯밤의 답답함이 다음 밤의 시계로 넘어가도 안 된다.
		StuckSeconds = 0.0f;
		ResetsSinceNewSource = 0;
		LastSourceCount = -1;
		return;
	}
	// 쪽지는 밤마다 한 장이다. 황순금은 이웃이지 힌트 자판기가 아니고, 같은 밤에 종이가 또 나오면
	// 사람이 아니라 시스템으로 읽힌다. 복도는 밤 사이에 치우니 쪽지도 같이 사라진다.
	bNoteDelivered = false;
	bNoteSliding = false;
	NoteSlideSeconds = 0.0f;
	if (Note)
	{
		Note->SetWorldLocation(IGMercy::NoteStartLocation);
		Note->SetWorldRotation(FRotator(0.0f, IGMercy::NoteStartYaw, 0.0f));
		Note->SetVisibility(false, true);
		Note->SetHiddenInGame(true, true);
	}
}

void AIGMissingFloorMercyDirector::FadeOutPipeCry(const float FadeSeconds)
{
	// 연출이 무대를 가져간 순간이다. 막힌 시간을 처음부터 다시 센다. 정적이
	// 걸리기 전의 한 틈에 90초가 차서 새 울음이 정적 속으로 번지는 일도 막는다.
	StuckSeconds = 0.0f;
	// 6초 뒤에 걷으려던 타이머는 지운다. 여기서 먼저 걷는다.
	GetWorldTimerManager().ClearTimer(PipeCryFadeTimer);
	UAudioComponent* Cry = PipeCryVoice.Get();
	if (!Cry || !Cry->IsPlaying())
	{
		return;
	}
	if (FadeSeconds > 0.0f)
	{
		Cry->FadeOut(FadeSeconds, 0.0f);
	}
	else
	{
		Cry->Stop();
	}
}

bool AIGMissingFloorMercyDirector::InitializeNote()
{
	if (Note)
	{
		return true;
	}
	// 5회 포획 쪽지의 종이 모양을 그대로 쓴다. 앞쪽 모서리가 살짝 들린 18 x 11 cm 접힌 종이이고,
	// 머티리얼도 같은 메모지에서 뜯은 것이라 재생지 섬유, 거칠기 0.92, 볼펜 질감이 같다.
	// 문장만 다르다. 황순금은 메모지를 하나만 쓰니 쪽지 두 장은 물건으로는 구별이 안 되고
	// 적힌 내용으로만 구별돼야 한다.
	UStaticMesh* NoteMesh = LoadObject<UStaticMesh>(
		nullptr,
		TEXT("/Game/Meshes/SM_CaptureMercyNote.SM_CaptureMercyNote"));
	UMaterialInterface* NoteMaterial = LoadObject<UMaterialInterface>(
		nullptr,
		TEXT("/Game/Prototype/Materials/M_MercyNoteUnderDoor."
			"M_MercyNoteUnderDoor"));
	if (!NoteMesh || !NoteMaterial)
	{
		return false;
	}
	Note = NewObject<UStaticMeshComponent>(this, TEXT("MercyNoteUnderDoor"));
	if (!Note)
	{
		return false;
	}
	Note->SetMobility(EComponentMobility::Movable);
	Note->SetStaticMesh(NoteMesh);
	Note->SetMaterial(0, NoteMaterial);
	// 5회 포획 쪽지와 같은 블렌딩 방식이다. 이렇게 얇은 종이가 움직이는 그림자를 드리우면 테라조 바닥에서
	// 번져 보인다. 알베도와 거칠기만으로도 바닥에 앉히기에 충분하다.
	Note->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Note->SetGenerateOverlapEvents(false);
	Note->SetCanEverAffectNavigation(false);
	Note->SetCastShadow(false);
	Note->SetReceivesDecals(false);
	Note->SetCullDistance(850.0f);
	Note->SetAffectDistanceFieldLighting(false);
	Note->ComponentTags.AddUnique(FName(TEXT("MissingFloor.MercyNoteUnderDoor")));
	AddInstanceComponent(Note);
	Note->RegisterComponent();
	Note->SetWorldLocation(IGMercy::NoteStartLocation);
	Note->SetWorldRotation(FRotator(0.0f, IGMercy::NoteStartYaw, 0.0f));
	Note->SetVisibility(false, true);
	Note->SetHiddenInGame(true, true);
	return true;
}

FVector AIGMissingFloorMercyDirector::GetNoteLocation() const
{
	return Note ? Note->GetComponentLocation() : FVector::ZeroVector;
}

bool AIGMissingFloorMercyDirector::IsNoteVisible() const
{
	return Note && Note->IsVisible() && !Note->bHiddenInGame;
}

void AIGMissingFloorMercyDirector::UpdateNoteSlide(const float DeltaSeconds)
{
	if (!bNoteSliding || !Note)
	{
		return;
	}
	NoteSlideSeconds += DeltaSeconds;
	const float Alpha = FMath::Clamp(
		NoteSlideSeconds / IGMercy::NoteSlideDuration,
		0.0f,
		1.0f);
	// SmoothStep을 쓴다. 손으로 종이를 밀면 천천히 나가기 시작해서 천천히 멈춘다.
	const float Eased = FMath::SmoothStep(0.0f, 1.0f, Alpha);
	Note->SetWorldLocation(FMath::Lerp(
		IGMercy::NoteStartLocation,
		IGMercy::NoteRestLocation,
		Eased));
	Note->SetWorldRotation(FRotator(
		0.0f,
		FMath::Lerp(IGMercy::NoteStartYaw, IGMercy::NoteRestYaw, Eased),
		0.0f));
	if (Alpha < 1.0f)
	{
		return;
	}
	bNoteSliding = false;
	// 다시 듬성듬성 보는 주기로 돌린다. 시계가 90초짜리라 이 밖에는 프레임마다 할 일이 없다.
	PrimaryActorTick.TickInterval = IGMercy::TickIntervalSeconds;
}

void AIGMissingFloorMercyDirector::NotifyCaptureReset()
{
	if (!bHourActive)
	{
		return;
	}
	++ResetsSinceNewSource;
	// 시계는 포획 당시 값이 아니라 깨어난 시점부터 다시 센다. 방금 그 시간을 잃은 플레이어는
	// 아직 90초를 쓰지 못했다.
	StuckSeconds = 0.0f;
	if (ResetsSinceNewSource < ResetsForEnvironmentHint)
	{
		return;
	}
	// §20.3-1. 알아낸 게 없이 두 번 초기화했다면, 게임이 보여 주는 걸 플레이어가 못 보고 있다는
	// 가장 확실한 신호다.
	if (FireWorldResponse() != EIGMercyResponse::None)
	{
		++ResetHintCount;
		ResetsSinceNewSource = 0;
	}
}

void AIGMissingFloorMercyDirector::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// 시계가 쉬는 중에도 종이는 계속 움직인다. 이미 월드에 있는 물건인데 슬라이드 도중에 멈추면 버그처럼 보인다.
	UpdateNoteSlide(DeltaSeconds);

	const UWorld* World = GetWorld();
	if (!bHourActive || !World || World->IsPaused())
	{
		// 쪽지를 읽거나 설정 메뉴를 연 건 막힌 게 아니다. 압박 시계도 그동안 멈추니(§19.7) 이 시계도 같이 멈춘다.
		return;
	}

	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative)
	{
		return;
	}
	const int32 SourceCount = Narrative->GetTotalSourceCount();
	if (SourceCount != LastSourceCount)
	{
		// 뭔가를 알아냈다. 여기서는 그게 진행이라는 뜻이고, 두 안전망 모두 물러난다. 두 번 잡힌 뒤에
		// 뭔가를 찾았다면 더는 막힌 게 아니니 리셋 횟수도 같이 지운다.
		LastSourceCount = SourceCount;
		StuckSeconds = 0.0f;
		ResetsSinceNewSource = 0;
		return;
	}
	// 연출이 비운 정적(밤3 대답의 8초, 밤4 리빌의 두 번째 완전 침묵)은 막힌
	// 시간이 아니다. 거기서 배관이 울면 그 정적이 깨진다. 시계도 세지 않는다.
	if (const UIGMissingFloorAudioSubsystem* AudioDirector =
		World->GetSubsystem<UIGMissingFloorAudioSubsystem>())
	{
		if (AudioDirector->IsAuthoredSilence())
		{
			return;
		}
	}

	StuckSeconds += DeltaSeconds;
	if (StuckSeconds < StuckResponseSeconds)
	{
		return;
	}
	// §20.3-2. 발동하면 시계가 초기화되니 월드는 90초에 한 번 넘게 말하지 않는다.
	// 플레이어가 박자 맞추듯 기다리게 되는 일은 없다.
	StuckSeconds = 0.0f;
	FireWorldResponse();
}

EIGMercyResponse AIGMissingFloorMercyDirector::FireWorldResponse()
{
	// 직전에 실행한 것 다음부터 돌려서 같은 신호가 연달아 나오지 않게 한다. 셋 중 둘은 조건이 붙는다.
	// 벽에 귀를 대는 건 P3가 안 풀렸을 때만 있고, 쪽지는 밤에 한 번이다. 그래서 차례가 오면
	// 건물에 늘 있는 배관으로 넘어간다.
	// 벽에 귀를 대는 위층 사람은 밤3에, 유담이 같은 층에서 볼 수 있을 때만 나온다.
	static const EIGMercyResponse Order[] =
	{
		EIGMercyResponse::EarToWall,
		EIGMercyResponse::NoteUnderDoor,
		EIGMercyResponse::PipeCry
	};
	constexpr int32 OrderCount = UE_ARRAY_COUNT(Order);

	int32 StartIndex = 0;
	for (int32 Index = 0; Index < OrderCount; ++Index)
	{
		if (Order[Index] == LastResponse)
		{
			StartIndex = (Index + 1) % OrderCount;
			break;
		}
	}

	EIGMercyResponse Fired = EIGMercyResponse::None;
	for (int32 Offset = 0; Offset < OrderCount && Fired == EIGMercyResponse::None; ++Offset)
	{
		switch (Order[(StartIndex + Offset) % OrderCount])
		{
		case EIGMercyResponse::EarToWall:
			if (TryEarToWall())
			{
				Fired = EIGMercyResponse::EarToWall;
			}
			break;
		case EIGMercyResponse::NoteUnderDoor:
			if (TryNoteUnderDoor())
			{
				Fired = EIGMercyResponse::NoteUnderDoor;
			}
			break;
		case EIGMercyResponse::PipeCry:
			if (TryPipeCry())
			{
				Fired = EIGMercyResponse::PipeCry;
			}
			break;
		default:
			break;
		}
	}
	if (Fired == EIGMercyResponse::None)
	{
		return Fired;
	}

	LastResponse = Fired;
	++ResponseCount;
	const TCHAR* FiredName = TEXT("pipe_cry");
	if (Fired == EIGMercyResponse::EarToWall)
	{
		FiredName = TEXT("ear_to_wall");
	}
	else if (Fired == EIGMercyResponse::NoteUnderDoor)
	{
		FiredName = TEXT("note_under_door");
	}
	UE_LOG(
		LogTemp,
		Display,
		TEXT("MISSINGFLOOR_MERCY response=%s count=%d resets=%d"),
		FiredName,
		ResponseCount,
		ResetHintCount);
	return Fired;
}

bool AIGMissingFloorMercyDirector::TryNoteUnderDoor()
{
	if (bNoteDelivered || bNoteSliding || !InitializeNote())
	{
		return false;
	}
	bNoteDelivered = true;
	bNoteSliding = true;
	NoteSlideSeconds = 0.0f;
	Note->SetWorldLocation(IGMercy::NoteStartLocation);
	Note->SetWorldRotation(FRotator(0.0f, IGMercy::NoteStartYaw, 0.0f));
	Note->SetVisibility(true, true);
	Note->SetHiddenInGame(false, true);
	// 종이가 움직이는 동안은 매 프레임 보고, 멈추면 다시 듬성듬성 본다.
	PrimaryActorTick.TickInterval = 0.0f;

	// 반대쪽을 보고 있는 플레이어에게는 소리가 메시지의 전부다. 고무 문풍지 소리에 이어 타일 위로 종이
	// 끌리는 소리가 난다. WORLD 버스로 내보낸다. 이웃이 쪽지를 미는 건 건물이 평소처럼 돌아가는
	// 소리이지 위협이 아니다.
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreatePaperDoorSlide(this),
		IGMercy::NoteStartLocation,
		IGMercy::NoteFrictionVolume,
		1.0f,
		90.0f,
		760.0f,
		EIGAudioBus::World);
	return true;
}

bool AIGMissingFloorMercyDirector::TryEarToWall()
{
	AIGListenerEntity* EntityActor = Entity.Get();
	AIGMissingFloorNightThreeDirector* NightThreeActor = NightThree.Get();
	if (!EntityActor || !NightThreeActor || EntityActor->IsDormant())
	{
		return false;
	}
	// 5층 공동 벽은 밤3의 벽이다. 밤1·2에 보내면 벽 아래의 4층 자리가 403호 현관
	// 앞이라 막 잡혔다 깬 유담의 문 앞에 위층 사람을 세운다. 3-7에 세워 둔 것을 끌어내지도
	// 않는다.
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative
		|| Narrative->GetNightIndex() != 3
		|| NightThreeActor->IsFigureInCorridor())
	{
		return false;
	}
	// 목격이어야 도움이다. 위층 사람은 층을 오르지 못해 5층 벽을 향해서는 계단 아래에서
	// 귀를 세운다. 유담이 같은 층에 없거나 갈 길 곁에 있으면 걸지 않고 메모와
	// 배관 차례로 넘긴다(CanBeginObservationHold).
	const APawn* Witness = UGameplayStatics::GetPlayerPawn(this, 0);
	FVector Observation = FVector::ZeroVector;
	if (!Witness
		|| !NightThreeActor->GetCavityWallObservationPoint(Observation)
		|| !EntityActor->CanBeginObservationHold(
			Observation,
			Witness->GetActorLocation()))
	{
		return false;
	}
	// 위층 사람에게 거기 가라고 시키는 것도 아니다. 형이 벽 너머에 있으니 끌려가는 것이고,
	// 지금까지 계속 그래 왔다(§4.2 적의가 아니라 갈망). 플레이어가 마침 그걸 보고 있을 뿐이다.
	EntityActor->BeginObservationHold(Observation);
	return true;
}

bool AIGMissingFloorMercyDirector::TryPipeCry()
{
	if (!GetWorld())
	{
		return false;
	}
	// 앞의 울음이 아직 남아 있으면 먼저 걷는다. 겹쳐 울면 사건이 아니라 배경이 된다.
	if (UAudioComponent* Previous = PipeCryVoice.Get())
	{
		Previous->FadeOut(0.5f, 0.0f);
	}
	PipeCryVoice = IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreatePipeWaterFlow(
			this,
			IGMercy::PipeCryDistanceStep),
		ResolvePipeCryLocation(),
		IGMercy::PipeCryVolume,
		(PipeCryCount++ % 2 == 0) ? 1.0f : IGMercy::PipeCryAlternatePitch,
		IGMercy::PipeCryInnerRadius,
		IGMercy::PipeCryFalloff,
		EIGAudioBus::Puzzle);
	GetWorldTimerManager().SetTimer(
		PipeCryFadeTimer,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (UAudioComponent* Cry = PipeCryVoice.Get())
			{
				Cry->FadeOut(IGMercy::PipeCryFadeSeconds, 0.0f);
			}
		}),
		IGMercy::PipeCrySeconds,
		false);
	return true;
}

FVector AIGMissingFloorMercyDirector::ResolvePipeCryLocation() const
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative)
	{
		return IGMercy::RiserLocation;
	}
	switch (Narrative->GetNightIndex())
	{
	case 1:
		return IGMercy::LobbyMeterPipeLocation;
	case 2:
		return IGMercy::BoothPipeLocation;
	case 3:
	{
		// 열쇠가 없으면 옥상에도 못 오른다. 열쇠가 놓인 관리실이 먼저다.
		const bool bHasKey = IGStory::HasState(
			this,
			FGameplayTag::RequestGameplayTag(FName(TEXT("State.MissingFloor.HasStairKey")), false));
		return bHasKey ? IGMercy::RiserLocation : IGMercy::BoothPipeLocation;
	}
	case 4:
		if (Narrative->IsPuzzleSolved(FName(TEXT("P5"))))
		{
			return IGMercy::RiserLocation;
		}
		if (!Narrative->HasNightFourControl(FName(TEXT("P5.RoofCleaningDrain"))))
		{
			return IGMercy::RoofDrainPipeLocation;
		}
		if (!Narrative->HasNightFourControl(FName(TEXT("P5.RoofFloatBypass"))))
		{
			return IGMercy::RoofBypassPipeLocation;
		}
		return IGMercy::BoothPumpPipeLocation;
	default:
		return IGMercy::RiserLocation;
	}
}

bool AIGMissingFloorMercyDirector::ForceWorldResponseForTesting()
{
	return FireWorldResponse() != EIGMercyResponse::None;
}
