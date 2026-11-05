#include "Entity/IGNightThreatDirector.h"

#include "Audio/IGAudioHelpers.h"
#include "Audio/IGMissingFloorAudioSubsystem.h"
#include "Audio/IGToneSequenceSoundWave.h"
#include "Audio/IGVoice.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IGPrologueWorldScene.h"
#include "Engine/CollisionProfile.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Environment/IGStairSensorLights.h"
#include "Entity/IGListenerEntity.h"
#include "Entity/IGLiningEntity.h"
#include "Entity/IGManagerPatrol.h"
#include "Entity/IGMissingFloorLeftoverDirector.h"
#include "Entity/IGStairwellPresence.h"
#include "Entity/IGMissingFloorEpilogueDirector.h"
#include "Entity/IGMissingFloorEvidence.h"
#include "Entity/IGMissingFloorFifthDawnDirector.h"
#include "Entity/IGMissingFloorNightThreeDirector.h"
#include "Entity/IGMissingFloorNightTwoBeatDirector.h"
#include "Entity/IGNightLoopDirector.h"
#include "Entity/IGNightOneBeatDirector.h"
#include "Entity/IGNightPhaseDirector.h"
#include "Entity/IGNoiseSubsystem.h"
#include "Entity/IGShadowFigure.h"
#include "Interaction/IGBathroomRefuge.h"
#include "Interaction/IGHidingSpot.h"
#include "Interaction/IGSwingDoor.h"
#include "Materials/MaterialInterface.h"
#include "Narrative/IGMissingFloorNarrativeSubsystem.h"
#include "Player/IGFlashlightComponent.h"
#include "Player/IGHorrorHUD.h"
#include "Player/IGPlayerCharacter.h"
#include "Player/IGStressComponent.h"
#include "Interaction/IGDoorLatch.h"
#include "Save/IGSaveSubsystem.h"
#include "TimerManager.h"

namespace IGNightThreat
{
	constexpr float UpdateSeconds = 0.1f;
	/** 문밖 손님이 그 자리에서 낸 말. 문 앞을 떠나거나 단계가 바뀌면 밀린 말은 꺼내지 않는다. */
	const FName GuestSpeechContext(TEXT("Guest.Speech"));
	/** 계단의 뒤따르는 발이 끝나고 다른 괴이가 오기까지 쉬는 시간. */
	constexpr double StairwellAfterglowSeconds = 60.0;
	// §7. 잡혔다 깬 뒤 이만큼은 아무것도 오지 않는다.
	constexpr double CaptureGraceSeconds = 40.0;
	// 쫓거나 찾던 것이 끝나고 다른 것이 오기까지. 쫓기다 숨을 돌리자마자 손님이 문을 두드리지 않게 한다.
	// 망치질 동안은 겹치는 게 그 장면이라 이 간격을 두지 않는다.
	constexpr double PursuitAfterglowSeconds = 20.0;

	// --- 어둑시니 ---
	// 손전등을 끈 이만큼 어두운 자리에서 시간이 쌓인다(0~1, 1이 칠흑).
	constexpr float DarkThreshold = 0.7f;
	// 방의 불빛(손전등 제외)이 이보다 밝으면 견디지 못하고 사라진다.
	constexpr float LitThreshold = 0.4f;
	// 밤마다 나타나기까지 쌓여야 하는 어둠(초). 밤이 깊을수록 짧다.
	constexpr float DarknessSecondsByNight[] = {30.0f, 30.0f, 24.0f, 18.0f, 14.0f};
	// 처음 서는 크기. 1.1 m 남짓, 웅크린 어둠이다.
	constexpr float StartGrowth = 0.15f;
	// 쳐다보는 동안 1초에 크는 양. 손전등을 비추면 두 배.
	constexpr float GrowthPerSecond = 0.10f;
	// 눈을 돌리면 1초에 줄어드는 양.
	constexpr float ShrinkPerSecond = 0.06f;
	// 이만큼 눈을 돌리고 있으면 사라진다.
	constexpr float UnseenVanishSeconds = 3.0f;
	// 시선이 닿았다고 보는 반각. 화면 가운데에서 이 안이면 「쳐다본다」.
	constexpr float LookHalfAngle = 28.0f;
	// 손전등 원뿔의 반각(바깥 원뿔 34도의 절반).
	constexpr float TorchHalfAngle = 17.0f;
	// 다가오는 빠르기(cm/s). 클수록 빨라지고, 손전등을 비추면 1.5배.
	constexpr float ApproachBaseSpeed = 30.0f;
	constexpr float ApproachGrowthSpeed = 90.0f;
	// 몸이 멈추는 거리. 이보다 가까이는 오지 않고, 다 자라면 덮친다.
	constexpr float ApproachStopDistance = 120.0f;
	constexpr float CaptureGrowth = 0.95f;
	constexpr float CaptureDistance = 220.0f;
	// 다 자란 어둠은 달려들지 않는다. 이 거리까지 천천히 숙여 들어온다.
	constexpr float CaptureLeanDistance = 70.0f;
	constexpr float CaptureLeanSpeed = 60.0f;
	// 잡히는 동안 시선이 저절로 들리는 자리. 다 자란 몸의 얼굴 없는 머리다.
	constexpr float CaptureHeadHeight = 240.0f;
	// 사라진 뒤 다시 어둠이 쌓이기 시작하기까지.
	constexpr double ManifestCooldownSeconds = 25.0;
	// 밤4 정전 뒤 망치질 동안(§2.3 넷째 밤). 손전등 하나뿐이라 어둠은 상시다. 금방 서고 금방 다시 온다.
	constexpr float HammerPhaseDarknessSeconds = 6.0f;
	constexpr double HammerPhaseCooldownSeconds = 10.0;
	// 플레이어의 방 밝기는 0.25초마다 재서 절반씩 따라간다. 등이 막 꺼진 자리에 선
	// 어둑시니를 꺼지기 전의 밝기로 지우지 않도록, 서고 이만큼은 그 값을 보지 않는다.
	constexpr double RoomLightGraceSeconds = 1.0;

	// --- 계단 센서등 ---
	// 첫째 밤 3층 참(1층이 0이라 2번)의 등이 어둑시니를 처음 보여 준다.
	constexpr int32 SensorIntroLamp = 2;
	// 유담이 멈춰 서면 그 등은 이만큼 만에 꺼진다. 오래된 빌라 센서등은 원래 그렇다.
	constexpr float SensorIntroCutoffSeconds = 3.0f;
	// 등이 꺼진 뒤 유담이 계단 아래에서 눈을 돌리는 틈을 이만큼 기다린다.
	constexpr double SensorIntroPlacementSeconds = 6.0;
	// 시야 밖으로 치는 각도. 화면 가장자리에서라도 생겨나는 게 보이면 안 된다.
	constexpr float SensorIntroHiddenHalfAngle = 50.0f;

	// --- 손님 ---
	// 403호 안에 이만큼 머물러야 온다.
	constexpr float RequiredHomeDwellSeconds = 25.0f;
	// 문을 닫고 403호에 이만큼 있으면 걸쇠를 알아챈다. 손님이 오기까지보다 한참 짧다.
	constexpr float LatchHintDwellSeconds = 4.0f;
	// 그 시간이 시작되고 이만큼 지난 뒤, 이만큼 전까지만 온다(05:30 마감 앞은 비운다).
	constexpr float GuestEarliestHourSeconds = 150.0f;
	constexpr float GuestLatestHourSeconds = 960.0f;
	// 대본 시각(초). 노크 → 말 → 노크 → 말 → 도어락 → 풀림 → 문.
	constexpr float KnockOneAt = 0.0f;
	constexpr float LineOneAt = 2.4f;
	constexpr float KnockTwoAt = 6.0f;
	constexpr float LineTwoAt = 8.2f;
	// 처음 누른 번호는 틀린다. 경고음 뒤 다시 누를 때까지가 걸쇠를 걸 마지막 틈이다.
	constexpr float KeypadAt = 12.0f;
	constexpr float WrongCodeAt = 13.7f;
	constexpr float KeypadAgainAt = 16.0f;
	constexpr float UnlockedAt = 17.9f;
	constexpr float DoorAt = 18.4f;
	// 두드리기 시작하고 이만큼 안에 문이 열렸으면 마침 열고 있던 문이다(길게 눌러 여는 데 1.4초).
	// 이번에는 오지 않고, 문이 다시 닫히면 그 밤 안에 온다.
	constexpr float GuestDoorOpenGraceSeconds = 1.0f;
	// 들어온 몸이 숨는 순간을 볼 수 있는 거리.
	constexpr float GuestSeeHideDistance = 400.0f;
	/** 밤3, 403호에 오기 전. 0초에 401호를 두드리고 말을 건 뒤 402호를 두드린다. */
	constexpr float CanvassLineAt = 2.4f;
	constexpr float CanvassThoughtAt = 5.8f;
	constexpr float CanvassNextDoorAt = 7.6f;
	constexpr float CanvassArriveAt = 11.4f;
	/** 옆집 문 앞에서 403호 문간으로 오는 몸이 이만큼 붙으면 다 왔다. */
	constexpr float LureArriveDistance = 30.0f;
	/**
	 * 403호 문 쪽으로 돌아선 몸이 걷기 전에 서 있는 시간. 402호 문 앞에서는 0.9초면 문간에
	 * 닿는데 문을 끝까지 닫는 데 1.0~1.8초가 걸려서, 열자마자 알아채고 닫아도 늦었다.
	 */
	constexpr float LureTurnSeconds = 1.2f;
	/** 밤4, 열린 5층 철문간. 두드리고 말을 건 뒤 이 시각까지 닫지 않으면 들어온다. */
	constexpr float OpenDoorLineAt = 1.6f;
	constexpr float OpenDoorStepInAt = 6.4f;
	/** 문간에 선 몸이 손을 뻗는 거리. 안에서 문을 닫으러 온 유담은 여기 들지 않는다. */
	constexpr float OpenDoorReach = 95.0f;
	// 걸쇠에 걸린 뒤.
	constexpr float LatchLineDelay = 1.2f;
	constexpr float LatchLeaveDelay = 4.6f;
	// 들어온 몸이 걷는 빠르기(cm/s). 숨은 사람을 찾을 때는 느리게, 보이면 빠르게.
	constexpr float SearchSpeed = 60.0f;
	constexpr float PursueSpeed = 150.0f;
	constexpr float GuestReach = 140.0f;
	// 숨은 사람의 소리를 듣는 거리.
	constexpr float GuestHearing = 320.0f;
	// 들어와 찾는 시간. 그 뒤로는 문으로 돌아가 나간다.
	constexpr float SearchHoldSeconds = 5.0f;
	// 보이는 사람을 쫓다 이보다 멀어지면 포기한다.
	constexpr float GiveUpDistance = 900.0f;
	// 잠긴 욕실 손잡이를 돌려 본 뒤 문 앞에 서 있는 시간.
	constexpr float GuestRoomGiveUpSeconds = 4.0f;
	// 잠긴 방문 앞에서 기다릴 때 문 앞 점(문면 30 cm)에서 더 물러서는 거리. 손님은 머리와 등을 앞으로 숙여 2 m
	// 높이에서 30 cm 넘게 나오므로, 문 앞 점에 서면 상체가 문짝 속으로 들어간다.
	constexpr float GuestRoomDoorStandBack = 20.0f;
	// 403호 현관문은 복도 쪽으로 열린다(경첩 X 78, 문짝 106 cm, 다 열면 복도 140 cm 중 106 cm를 덮는다).
	// 문이 도는 동안 손님이 서 있는 자리. 경첩에서 문짝 쪽(+X)으로 137, 복도 쪽(−Y)으로 80 cm라 문짝 길이에
	// 몸 반지름을 더한 것보다 멀고, 집 안에서 문간 너머로 비스듬히 보인다. 문간 30 cm 앞에 섰을 때는
	// 열리고 닫히는 문짝이 몸을 쓸고 지나갔다.
	constexpr float HomeDoorWaitAlong = 137.0f;
	constexpr float HomeDoorWaitOut = 80.0f;
	// 문 안팎을 오가는 길목(문 액터 좌표 X, +X가 바깥). 문짝 가운데 줄을 따라 문 앞에서 문간을 똑바로
	// 지나고, 안쪽 점을 지나서 꺾는다. 403호는 신발장 앞, 5층은 안으로 다 열린 문짝 끝 너머다. 곧장
	// 가면 몸이 문틀과 신발장 모서리, 열린 철문 문짝을 지났다.
	constexpr float HomeLaneOuter = 40.0f;
	constexpr float HomeLaneInner = -80.0f;
	constexpr float AnnexLaneOuter = 45.0f;
	constexpr float AnnexLaneInner = -125.0f;
	// 문짝 가운데 줄 양옆으로 이만큼 안이면 길목 위다. 길목 점은 이만큼 지나면 지난 것으로 친다.
	constexpr float LaneHalfWidth = 12.0f;
	constexpr float LanePassed = 8.0f;
	// 발 높이가 이만큼 넘게 다르면 다른 층이다. 계단으로 달아났으면 손이 닿지 않고
	// 소리도 듣지 못한다. 문 너머 층까지 따라가지 않는다.
	constexpr float SameFloorTolerance = 150.0f;
	// 손님의 몸 크기(0~1). 2.1 m, 문틀만 하다. 고개를 숙이고 들어온다.
	constexpr float GuestGrowth = 0.55f;
	// 철문 너머 말소리의 높낮이. 밤2 나린(젊은 여자), 밤3 배달 기사, 밤4 오빠.
	constexpr float MurmurPitchByNight[] = {1.0f, 1.0f, 1.32f, 0.92f, 0.86f};
	// 들어와 움직이는 동안 종이가 스치는 간격.
	constexpr float RustleSeconds = 0.6f;
	// 문 밑으로 들어오는 종이. 두 번째 말 뒤, 도어락을 누르기 전에 민다.
	constexpr float PaperSlideAt = 9.6f;
	// 세 번에 나눠 민다. 민 시각(초)과 그때 앞 가장자리가 문짝 안쪽 면을 넘어 들어온
	// 거리(cm). 처음에는 문짝 밖에 숨어 있다. 마지막에는 현관 바닥에 한 뼘쯤 나온다.
	constexpr float PaperShoveTimes[] = {0.0f, 0.55f, 1.3f};
	constexpr float PaperShoveReach[] = {2.0f, 13.0f, 27.0f};
	constexpr float PaperStartReach = -4.0f;
	constexpr float PaperShoveSeconds = 0.2f;
	// A4를 세로로 민다. 문 가운데에서 조금 비켜서, 조금 비뚤게. 전단 메시의 크기와 같다.
	constexpr float PaperLengthCm = 29.7f;
	constexpr float PaperWidthCm = 21.0f;
	constexpr float PaperOffsetX = -7.0f;
	constexpr float PaperYawDegrees = 5.0f;
	// 문짝 두께의 절반. 문짝 안쪽 면이 HomeDoorY에서 이만큼 안쪽(+Y)이다.
	constexpr float DoorHalfThickness = 2.5f;
	// 들어와 돌아다니는 동안 떨어지는 종이. 스치는 소리 세 번에 한 장, 한 번 오면 넷까지.
	constexpr int32 RustlesPerFallenPaper = 3;
	constexpr int32 MaxFallenPapers = 4;
	// 손님에게 잡히고 화면이 끊기기까지(밤 루프 감독의 손님 Cut과 같다). 문이 이때 닫힌다.
	constexpr float GuestCaptureCutSeconds = 1.30f;
	// 잡은 뒤 그 밤 안에 다시 오기까지(밤 경과 초).
	constexpr float GuestReturnDelaySeconds = 240.0f;
	constexpr float FallenPaperSpread = 28.0f;
}

AIGNightThreatDirector::AIGNightThreatDirector()
{
	PrimaryActorTick.bCanEverTick = false;
}

const FName AIGNightThreatDirector::SensorIntroBeat(TEXT("Night1.StairSensorIntro"));

namespace IGNightThreat
{
	static FText EoduksiniLightThought()
	{
		return NSLOCTEXT("IGMissingFloor", "YudamEoduksiniLight", "불이 켜지니까 안 보이네.");
	}
}

void AIGNightThreatDirector::Configure(
	AIGPrologueWorldScene* InScene,
	AIGPlayerCharacter* InPlayer,
	AIGListenerEntity* InListener,
	AIGNightLoopDirector* InNightLoop,
	AIGNightPhaseDirector* InNightPhase)
{
	Scene = InScene;
	PlayerPawn = InPlayer;
	Listener = InListener;
	NightLoop = InNightLoop;
	NightPhase = InNightPhase;
	HomeDoor = InScene ? InScene->GetHomeDoor() : nullptr;
	if (AIGStairSensorLights* Sensors = SensorLights.Get())
	{
		Sensors->OnLampSwitched.Remove(SensorLampHandle);
	}
	SensorLights = InScene ? InScene->GetStairSensorLights() : nullptr;
	if (AIGStairSensorLights* Sensors = SensorLights.Get())
	{
		SensorLampHandle = Sensors->OnLampSwitched.AddUObject(this, &AIGNightThreatDirector::HandleSensorLamp);
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	FActorSpawnParameters FigureParameters;
	FigureParameters.Owner = this;
	FigureParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (!Eoduksini)
	{
		Eoduksini = World->SpawnActor<AIGShadowFigure>(
			AIGShadowFigure::StaticClass(), FTransform::Identity, FigureParameters);
		if (Eoduksini)
		{
			Eoduksini->DressAsEoduksini();
		}
	}
	if (!Guest)
	{
		Guest = World->SpawnActor<AIGShadowFigure>(
			AIGShadowFigure::StaticClass(), FTransform::Identity, FigureParameters);
		if (Guest)
		{
			Guest->DressAsPaper();
		}
	}
	if (Eoduksini && !EoduksiniBreath)
	{
		// 어둑시니의 숨. 몸을 따라다니고, 크기에 맞춰 볼륨과 높이가 오른다.
		EoduksiniBreath = NewObject<UAudioComponent>(this);
		EoduksiniBreath->bAutoActivate = false;
		EoduksiniBreath->RegisterComponent();
		EoduksiniBreath->AttachToComponent(
			Eoduksini->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
		EoduksiniBreath->SetRelativeLocation(FVector(0.0f, 0.0f, 150.0f));
		EoduksiniBreath->SetSound(UIGToneSequenceSoundWave::CreateDarknessBreathLoop(this));
		EoduksiniBreath->AttenuationSettings = IGAudio::MakeAttenuation(
			this, 140.0f, 1300.0f, EIGAudioBus::Entity);
		EoduksiniBreath->bAllowSpatialization = true;
		if (UIGMissingFloorAudioSubsystem* AudioDirector = World->GetSubsystem<UIGMissingFloorAudioSubsystem>())
		{
			AudioDirector->PrepareSound(EoduksiniBreath->Sound, EIGAudioBus::Entity);
		}
	}
	if (!PaperUnderDoor)
	{
		PaperUnderDoor = NewObject<UStaticMeshComponent>(this, TEXT("GuestPaperUnderDoor"));
		PaperUnderDoor->SetMobility(EComponentMobility::Movable);
		// 공동현관 옆에 붙어 있던 「원룸 있습니다」 전단과 같은 종이다. 메시가 없으면 흰 종이.
		if (UStaticMesh* Notice = LoadObject<UStaticMesh>(
				nullptr, TEXT("/Game/Meshes/SM_RentalNoticeA4.SM_RentalNoticeA4"), nullptr, LOAD_NoWarn))
		{
			PaperUnderDoor->SetStaticMesh(Notice);
		}
		else
		{
			bPaperUnderDoorIsCube = true;
			PaperUnderDoor->SetStaticMesh(
				LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"), nullptr, LOAD_NoWarn));
			if (UMaterialInterface* Blank = LoadObject<UMaterialInterface>(
					nullptr, TEXT("/Game/Prototype/Materials/M_PaperClean.M_PaperClean"), nullptr, LOAD_NoWarn))
			{
				PaperUnderDoor->SetMaterial(0, Blank);
			}
			// 큐브는 100 cm다. 두께는 1 mm로 둔다. 더 얇으면 멀리서 깜박인다.
			PaperUnderDoor->SetRelativeScale3D(FVector(
				IGNightThreat::PaperWidthCm / 100.0f, IGNightThreat::PaperLengthCm / 100.0f, 0.001f));
		}
		PaperUnderDoor->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		PaperUnderDoor->SetGenerateOverlapEvents(false);
		PaperUnderDoor->SetCanEverAffectNavigation(false);
		PaperUnderDoor->SetCastShadow(false);
		PaperUnderDoor->SetVisibility(false);
		PaperUnderDoor->RegisterComponent();
	}
	if (UIGNoiseSubsystem* Noise = World->GetSubsystem<UIGNoiseSubsystem>())
	{
		Noise->OnNoiseReported.Remove(NoiseHandle);
		NoiseHandle = Noise->OnNoiseReported.AddUObject(this, &AIGNightThreatDirector::HandleNoise);
	}
	if (InNightLoop)
	{
		InNightLoop->OnCaptureSettled.Remove(CaptureSettledHandle);
		CaptureSettledHandle = InNightLoop->OnCaptureSettled.AddUObject(
			this, &AIGNightThreatDirector::HandleCaptureSettled);
	}
	if (InNightPhase)
	{
		InNightPhase->OnHourActiveChanged.Remove(HourActiveHandle);
		HourActiveHandle = InNightPhase->OnHourActiveChanged.AddUObject(
			this, &AIGNightThreatDirector::HandleHourActiveChanged);
	}
	GetWorldTimerManager().SetTimer(
		UpdateTimer, this, &AIGNightThreatDirector::Update, IGNightThreat::UpdateSeconds, true);
}

void AIGNightThreatDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(UpdateTimer);
	GetWorldTimerManager().ClearTimer(GuestBehindTimer);
	GetWorldTimerManager().ClearTimer(GuestSlamTimer);
	GetWorldTimerManager().ClearTimer(GuestWakeThoughtTimer);
	if (AIGNightLoopDirector* Loop = NightLoop.Get())
	{
		Loop->OnCaptureSettled.Remove(CaptureSettledHandle);
	}
	if (AIGNightPhaseDirector* Phase = NightPhase.Get())
	{
		Phase->OnHourActiveChanged.Remove(HourActiveHandle);
	}
	// 빌려 쓴 문구멍과 화면 가장자리는 돌려놓고 간다.
	SetPeepholeOffered(false);
	if (AIGPlayerCharacter* Player = PlayerPawn.Get())
	{
		Player->SetThreatVignetteTarget(0.0f);
	}
	// 두 몸은 이 디렉터가 세웠다. 스테이지를 다시 세울 때 남아 있으면 안 된다.
	for (AIGShadowFigure* Figure : {Eoduksini.Get(), Guest.Get()})
	{
		if (IsValid(Figure))
		{
			Figure->Destroy();
		}
	}
	Eoduksini = nullptr;
	Guest = nullptr;
	if (UWorld* World = GetWorld())
	{
		if (UIGNoiseSubsystem* Noise = World->GetSubsystem<UIGNoiseSubsystem>())
		{
			Noise->OnNoiseReported.Remove(NoiseHandle);
		}
	}
	if (AIGStairSensorLights* Sensors = SensorLights.Get())
	{
		Sensors->OnLampSwitched.Remove(SensorLampHandle);
	}
	Super::EndPlay(EndPlayReason);
}

UIGMissingFloorNarrativeSubsystem* AIGNightThreatDirector::GetNarrative() const
{
	const UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UIGMissingFloorNarrativeSubsystem>() : nullptr;
}

void AIGNightThreatDirector::ThinkOnce(const TCHAR* BeatId, const FText& Thought, const float DelaySeconds)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (Narrative && Narrative->HasBeatPlayed(FName(BeatId)))
	{
		return;
	}
	if (Narrative)
	{
		Narrative->MarkBeatPlayed(FName(BeatId));
	}
	if (DelaySeconds <= 0.0f)
	{
		AIGHorrorHUD::PushThought(this, Thought, 3.2f);
		return;
	}
	FTimerHandle ThoughtTimer;
	GetWorldTimerManager().SetTimer(
		ThoughtTimer,
		FTimerDelegate::CreateWeakLambda(this, [this, Thought]()
		{
			AIGHorrorHUD::PushThought(this, Thought, 3.2f);
		}),
		DelaySeconds,
		false);
}

void AIGNightThreatDirector::Update()
{
	const UWorld* World = GetWorld();
	AIGPlayerCharacter* Player = PlayerPawn.Get();
	if (!World || !Player)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	const float DeltaSeconds = LastUpdateSeconds < 0.0
		? IGNightThreat::UpdateSeconds
		: FMath::Clamp(static_cast<float>(Now - LastUpdateSeconds), 0.0f, 0.5f);
	LastUpdateSeconds = Now;

	const AIGNightPhaseDirector* Phase = NightPhase.Get();
	if (!Phase || !Phase->IsHourActive())
	{
		// 낮이나 막간. 남아 있던 것은 거둔다.
		if (IsEoduksiniManifested())
		{
			DismissEoduksini(true);
		}
		if (GuestStage != EIGGuestStage::Idle && GuestStage != EIGGuestStage::Spent)
		{
			EndGuest(true);
		}
		DarknessSeconds = 0.0f;
		HomeDwellSeconds = 0.0f;
		AnnexDwellSeconds = 0.0f;
		bHammerCallUsed = false;
		HideGuestPapers();
		bQuietAutosavePending = false;
		return;
	}

	if (IsPursuitActive())
	{
		LastPursuitSeconds = Now;
	}
	UpdateGuest(DeltaSeconds);
	UpdatePaperUnderDoor(DeltaSeconds);
	UpdateEoduksini(DeltaSeconds);
	if (bQuietAutosavePending && !IsEventInProgress())
	{
		bQuietAutosavePending = false;
		if (UGameInstance* GameInstance = GetGameInstance())
		{
			if (UIGSaveSubsystem* Save = GameInstance->GetSubsystem<UIGSaveSubsystem>())
			{
				Save->RequestAutosave(PendingAutosaveChapter, PendingAutosaveMap, PendingAutosaveCheckpoint);
			}
		}
	}
}

void AIGNightThreatDirector::HoldQuietAfterDiscovery(const UObject* WorldContext, const float Seconds)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	for (TActorIterator<AIGNightThreatDirector> It(World); It; ++It)
	{
		It->DiscoveryQuietUntil = FMath::Max(It->DiscoveryQuietUntil, World->GetTimeSeconds() + Seconds);
	}
}

void AIGNightThreatDirector::RequestAutosaveWhenQuiet(
	const UObject* WorldContext,
	const FGameplayTag ChapterId,
	const FName MapPackageName,
	const FGameplayTag CheckpointTag)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	for (TActorIterator<AIGNightThreatDirector> It(World); It; ++It)
	{
		const AIGNightPhaseDirector* Phase = It->NightPhase.Get();
		if (Phase && Phase->IsHourActive() && It->IsEventInProgress())
		{
			It->bQuietAutosavePending = true;
			It->PendingAutosaveChapter = ChapterId;
			It->PendingAutosaveMap = MapPackageName;
			It->PendingAutosaveCheckpoint = CheckpointTag;
			return;
		}
		break;
	}
	if (UGameInstance* GameInstance = World->GetGameInstance())
	{
		if (UIGSaveSubsystem* Save = GameInstance->GetSubsystem<UIGSaveSubsystem>())
		{
			Save->RequestAutosave(ChapterId, MapPackageName, CheckpointTag);
		}
	}
}

bool AIGNightThreatDirector::IsEventInProgress() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	if ((GuestStage != EIGGuestStage::Idle && GuestStage != EIGGuestStage::Spent)
		|| IsEoduksiniManifested()
		|| IsPursuitActive()
		|| AIGManagerPatrol::IsAnyOnKeyHunt(World)
		|| AIGManagerPatrol::IsAnyOnErrand(World)
		|| AIGLiningEntity::IsAnyBusy(World)
		|| AIGMissingFloorLeftoverDirector::IsAnySceneActive(World))
	{
		return true;
	}
	if (const AIGNightLoopDirector* Loop = NightLoop.Get(); Loop && Loop->IsCaptureResetInFlight())
	{
		return true;
	}
	for (TActorIterator<AIGMissingFloorNightThreeDirector> It(World); It; ++It)
	{
		if (It->IsAwaitingWallAnswer() || It->IsSeoRecorderPlaying())
		{
			return true;
		}
	}
	return false;
}

bool AIGNightThreatDirector::IsCaptureAllowed() const
{
	// 난이도는 위층 사람의 튜닝이 들고 있다. 잡지 않는 밤이면 아무도 잡지 않는다.
	const AIGListenerEntity* Upstairs = Listener.Get();
	return !Upstairs || Upstairs->GetTuning().bCaptureEnabled;
}

bool AIGNightThreatDirector::IsQuietWindow() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	// §7. 위층 사람이나 밤3의 관리인이 쫓거나 찾는 동안에는 다른 것이 끼어들지 않는다. 한 번에
	// 하나다. 끝나고도 잠깐은 오지 않는다. 쫓기다 숨을 돌리자마자 다른 것이 몰려오면 안 된다.
	if (IsPursuitActive()
		|| (!IsHammerPhase() && World->GetTimeSeconds() - LastPursuitSeconds < IGNightThreat::PursuitAfterglowSeconds))
	{
		return false;
	}
	if (const AIGNightLoopDirector* Loop = NightLoop.Get())
	{
		if (Loop->IsCaptureResetInFlight()
			|| World->GetTimeSeconds() - Loop->GetLastCaptureSeconds() < IGNightThreat::CaptureGraceSeconds)
		{
			return false;
		}
	}
	// 큰 발견 바로 뒤. 읽은 것과 본 것을 받아들일 틈을 둔다.
	if (World->GetTimeSeconds() < DiscoveryQuietUntil)
	{
		return false;
	}
	// 관리인이 열쇠를 찾아 403호 문까지 오는 밤에는 손님이 같은 문을 두드리지 않는다.
	if (AIGManagerPatrol::IsAnyOnKeyHunt(World))
	{
		return false;
	}
	// 밤2 관리인의 손수레 심부름, 덧댄 것이 움직이거나 누르는 동안, 정우와의 장면. 지금 보고
	// 들어야 할 것 위로 다른 것이 오지 않는다.
	if (AIGManagerPatrol::IsAnyOnErrand(World)
		|| AIGLiningEntity::IsAnyBusy(World)
		|| AIGMissingFloorLeftoverDirector::IsAnySceneActive(World))
	{
		return false;
	}
	// 벽의 대답을 기다리는 8초와 5층 녹음기를 듣는 동안. 들어야 할 소리 위로 다른 것이 오지 않는다.
	for (TActorIterator<AIGMissingFloorNightThreeDirector> It(World); It; ++It)
	{
		if (It->IsAwaitingWallAnswer() || It->IsSeoRecorderPlaying())
		{
			return false;
		}
	}
	// 밤2 계단의 뒤따르는 발. 따라오는 동안과 끝나고 1분은 다른 것이 오지 않는다.
	if (AIGStairwellPresence::IsActiveOrRecent(World, IGNightThreat::StairwellAfterglowSeconds))
	{
		return false;
	}
	// 밤4 마지막 대치(가면)는 결말 C가 혼자 맡는다. 거기에 다른 괴이의 포획이
	// 끼어들면 타임라인 둘이 부딪친다. 정전 뒤 망치질 동안만은 어둑시니와 철문 밖의 부름이
	// 온다. 그때 잡히면 위층 사람에게 잡힌 것과 똑같이 다룬다(밤 루프 감독).
	if (const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		Narrative && Narrative->GetNightIndex() == 4 && Narrative->IsNightFourMaskRunning() && !IsHammerPhase())
	{
		return false;
	}
	for (TActorIterator<AIGMissingFloorFifthDawnDirector> It(World); It; ++It)
	{
		if (It->IsActive())
		{
			return false;
		}
	}
	for (TActorIterator<AIGMissingFloorEpilogueDirector> It(World); It; ++It)
	{
		if (It->IsActive())
		{
			return false;
		}
	}
	return true;
}

bool AIGNightThreatDirector::IsPursuitActive() const
{
	// 잠재운(틱이 꺼진) 위층 사람은 하던 상태 그대로 멈춰 있다. 조사하던 채로 세워 두면 밤새
	// 쫓는 중으로 읽혀서 다른 괴이가 하나도 오지 않았다.
	if (const AIGListenerEntity* Upstairs = Listener.Get();
		Upstairs && !Upstairs->IsDormant() && Upstairs->IsActorTickEnabled())
	{
		const EIGListenerState State = Upstairs->GetListenerState();
		if (State == EIGListenerState::Chasing
			|| State == EIGListenerState::Searching
			|| State == EIGListenerState::Investigating
			|| State == EIGListenerState::CaptureHold)
		{
			return true;
		}
	}
	return AIGManagerPatrol::IsAnyPursuing(GetWorld());
}

bool AIGNightThreatDirector::HasGuestLineOfSight(const FVector& BodyLocation, const FVector& Target) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(IGGuestSight), false);
	Params.AddIgnoredActor(Guest.Get());
	Params.AddIgnoredActor(PlayerPawn.Get());
	FHitResult Hit;
	return !World->LineTraceSingleByChannel(
		Hit, BodyLocation + FVector(0.0f, 0.0f, 150.0f), Target, ECC_Visibility, Params);
}

FVector AIGNightThreatDirector::GetPlayerEye() const
{
	const AIGPlayerCharacter* Player = PlayerPawn.Get();
	return Player ? Player->GetActorLocation() + Player->GetEyeOffsetFromActor() : FVector::ZeroVector;
}

FVector AIGNightThreatDirector::GetPlayerSightOrigin() const
{
	// 숨어 있으면 눈이 가구 안에 있다. 문짝과 침대 틀이 시선 추적을 막으므로
	// 무엇이 보이는지는 가구 앞면 바로 바깥에서 잰다.
	const AIGPlayerCharacter* Player = PlayerPawn.Get();
	if (Player && Player->IsConcealedInHidingSpot())
	{
		if (const AIGHidingSpot* Spot = Player->GetHidingSpot())
		{
			return Spot->GetPeekLocation();
		}
	}
	return GetPlayerEye();
}

float AIGNightThreatDirector::GetPlayerFeetZ() const
{
	const AIGPlayerCharacter* Player = PlayerPawn.Get();
	if (!Player)
	{
		return 0.0f;
	}
	const UCapsuleComponent* Capsule = Player->GetCapsuleComponent();
	return Player->GetActorLocation().Z - (Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 88.0f);
}

bool AIGNightThreatDirector::HasLineOfSight(const FVector& From, const FVector& To, const AActor* Ignored) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(IGNightThreatSight), false, PlayerPawn.Get());
	if (Ignored)
	{
		Params.AddIgnoredActor(Ignored);
	}
	// 숨은 자리의 상호작용 상자도 시선 추적을 막는다. 숨은 사람 자신의 자리는 뺀다.
	if (const AIGPlayerCharacter* Player = PlayerPawn.Get())
	{
		if (const AIGHidingSpot* Spot = Player->GetHidingSpot())
		{
			Params.AddIgnoredActor(Spot);
		}
	}
	FHitResult Hit;
	return !World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params);
}

bool AIGNightThreatDirector::IsPlayerLookingAt(
	const FVector& Target, const float HalfAngleDegrees, const AActor* Ignored) const
{
	const AIGPlayerCharacter* Player = PlayerPawn.Get();
	if (!Player || !Player->GetController())
	{
		return false;
	}
	const FVector Eye = GetPlayerEye();
	const FVector View = Player->GetControlRotation().Vector();
	const FVector ToTarget = (Target - Eye).GetSafeNormal();
	if (FVector::DotProduct(View, ToTarget) < FMath::Cos(FMath::DegreesToRadians(HalfAngleDegrees)))
	{
		return false;
	}
	return HasLineOfSight(GetPlayerSightOrigin(), Target, Ignored);
}

bool AIGNightThreatDirector::IsTorchOn(const FVector& Target) const
{
	const AIGPlayerCharacter* Player = PlayerPawn.Get();
	const UIGFlashlightComponent* Torch = Player ? Player->GetFlashlight() : nullptr;
	if (!Torch || !Torch->IsProvidingLight())
	{
		return false;
	}
	const FVector Eye = GetPlayerEye();
	const FVector ToTarget = (Target - Eye).GetSafeNormal();
	return FVector::DotProduct(Player->GetControlRotation().Vector(), ToTarget)
		>= FMath::Cos(FMath::DegreesToRadians(IGNightThreat::TorchHalfAngle));
}

// ---------------------------------------------------------------------------
// 어둑시니
// ---------------------------------------------------------------------------

bool AIGNightThreatDirector::IsEoduksiniManifested() const
{
	return Eoduksini && Eoduksini->IsManifested();
}

FVector AIGNightThreatDirector::GetEoduksiniLocation() const
{
	return Eoduksini ? Eoduksini->GetActorLocation() : FVector::ZeroVector;
}

float AIGNightThreatDirector::GetDarknessThresholdSeconds() const
{
	if (IsHammerPhase())
	{
		return IGNightThreat::HammerPhaseDarknessSeconds;
	}
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const int32 Night = FMath::Clamp(Narrative ? Narrative->GetNightIndex() : 1, 0, 4);
	return IGNightThreat::DarknessSecondsByNight[Night];
}

bool AIGNightThreatDirector::IsHammerPhase() const
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const AIGPrologueWorldScene* Building = Scene.Get();
	return Narrative && Building
		&& Narrative->GetNightIndex() == 4
		&& Narrative->IsNightFourMaskRunning()
		&& !Building->IsMissingFloorAnnexPowered()
		&& !Narrative->IsNightFourWallOpened();
}

void AIGNightThreatDirector::UpdateEoduksini(const float DeltaSeconds)
{
	AIGPlayerCharacter* Player = PlayerPawn.Get();
	AIGShadowFigure* Figure = Eoduksini.Get();
	const UWorld* World = GetWorld();
	if (!Player || !Figure || !World)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();

	if (EoduksiniCaptureSeconds >= 0.0)
	{
		// 덮는 중. 화면이 다 덮이면 밤 루프 감독이 알려 주고(HandleCaptureSettled) 그때
		// 거둔다. 그 전에 사라지면 덮이는 화면 한가운데서 몸이 꺼진다. 잡지 않는 난이도는
		// 숙여 오는 1.4초를 다 보여 주고 흩어진다. 6초는 알림이 끊겼을 때의 그물이다.
		const double Since = Now - EoduksiniCaptureSeconds;
		if ((bEoduksiniHarmlessLunge && Since > 1.4) || Since > 6.0)
		{
			const bool bWasHarmless = bEoduksiniHarmlessLunge;
			EoduksiniCaptureSeconds = -1.0;
			bEoduksiniHarmlessLunge = false;
			DismissEoduksini(!bWasHarmless);
		}
		return;
	}

	const bool bGuestBusy = GuestStage != EIGGuestStage::Idle && GuestStage != EIGGuestStage::Spent;
	if (!Figure->IsManifested())
	{
		UpdateSensorIntro();
		if (SensorIntroDeadline >= 0.0)
		{
			if (TryManifestSensorIntro())
			{
				DarknessSeconds = 0.0f;
				return;
			}
			if (Now > SensorIntroDeadline)
			{
				SensorIntroDeadline = -1.0;
			}
		}
		// 평소에는 손전등을 끈 어둠에서만 쌓인다. 정전 뒤 망치질 동안은 손전등 하나로 벽을 치는
		// 유담의 등 뒤가 어둠이라, 손전등을 뺀 방의 어둠으로 잰다(§2.3 넷째 밤).
		const float Darkness = IsHammerPhase() ? Player->GetRoomDarkness() : Player->GetDarkness();
		const bool bDark = Darkness >= IGNightThreat::DarkThreshold;
		// 첫째 밤에는 3층 참 센서등이 어둑시니를 먼저 보여 준 뒤에야 어둠이 쌓인다(EXPANSION_PLAN
		// §7). 예전에는 그 전에 어두운 데 오래 있으면 아무 소개 없이 먼저 나왔다.
		const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		const bool bIntroOutstanding = Narrative && Narrative->GetNightIndex() == 1
			&& !Narrative->HasBeatPlayed(SensorIntroBeat);
		if (bDark && !bGuestBusy && !bIntroOutstanding && Now >= EoduksiniCooldownUntil && IsQuietWindow())
		{
			DarknessSeconds += DeltaSeconds;
		}
		else
		{
			DarknessSeconds = FMath::Max(0.0f, DarknessSeconds - DeltaSeconds * 2.0f);
		}
		// 처음 만나기 전에 한 번, 어둠이 길어진다는 것을 몸으로 먼저 느낀다.
		if (!bEoduksiniWarned && DarknessSeconds >= GetDarknessThresholdSeconds() * 0.6f)
		{
			bEoduksiniWarned = true;
			ThinkOnce(
				TEXT("Threat.Eoduksini.Warning"),
				NSLOCTEXT("IGMissingFloor", "YudamDarknessWarning", "아까보다 더 어두워졌는데."));
		}
		if (DarknessSeconds >= GetDarknessThresholdSeconds())
		{
			if (TryManifestEoduksini())
			{
				DarknessSeconds = 0.0f;
			}
			else
			{
				// 설 자리가 없었다. 조금 뒤에 다시 본다.
				DarknessSeconds = GetDarknessThresholdSeconds() * 0.85f;
			}
		}
		return;
	}

	if (!IsQuietWindow() || bGuestBusy)
	{
		DismissEoduksini(false);
		return;
	}
	// 불이 켜진 곳에서는 견디지 못한다. 손전등은 불빛으로 치지 않는다. 계단 센서등은
	// 유담이 서 있는 자리가 아니라 어둑시니가 선 자리를 비추면 사라진다.
	const AIGStairSensorLights* Sensors = SensorLights.Get();
	const bool bRoomLit = Player->GetRoomDarkness() < IGNightThreat::LitThreshold
		&& Now - EoduksiniManifestedAt > IGNightThreat::RoomLightGraceSeconds;
	if (bRoomLit || (Sensors && Sensors->IsLitAt(Figure->GetChestLocation())))
	{
		const bool bWasSeen = bEoduksiniSeenThisTime
			&& IsPlayerLookingAt(Figure->GetChestLocation(), IGNightThreat::LookHalfAngle, Figure);
		DismissEoduksini(false);
		if (bWasSeen)
		{
			ThinkOnce(TEXT("Threat.Eoduksini.Light"), IGNightThreat::EoduksiniLightThought(), 0.6f);
		}
		return;
	}

	const FVector Chest = Figure->GetChestLocation();
	const bool bLooked = IsPlayerLookingAt(Chest, IGNightThreat::LookHalfAngle, Figure);
	const bool bLit = bLooked && IsTorchOn(Chest);
	if (bLooked)
	{
		bEoduksiniSeenThisTime = true;
		EoduksiniUnseenSeconds = 0.0f;
		const float PreviousGrowth = EoduksiniGrowth;
		EoduksiniGrowth = FMath::Min(
			1.0f, EoduksiniGrowth + DeltaSeconds * IGNightThreat::GrowthPerSecond * (bLit ? 2.0f : 1.0f));
		// 쳐다보는 동안 다가온다. 클수록 빠르고, 손전등을 비추면 더 빠르다. 계단 아래에
		// 선 어둑시니는 제자리에서 커지기만 한다. 다가오면 수평으로 움직여 단을 뚫는다.
		if (bEoduksiniPinned)
		{
			Figure->SetTargetLocation(Figure->GetActorLocation(), 0.0f);
		}
		else
		{
			const FVector Here = Figure->GetActorLocation();
			const FVector PlayerFloor(Player->GetActorLocation().X, Player->GetActorLocation().Y, Here.Z);
			const FVector Toward = (PlayerFloor - Here).GetSafeNormal2D();
			const FVector Stop = PlayerFloor - Toward * IGNightThreat::ApproachStopDistance;
			const float Speed = (IGNightThreat::ApproachBaseSpeed + IGNightThreat::ApproachGrowthSpeed * EoduksiniGrowth)
				* (bLit ? 1.5f : 1.0f);
			Figure->SetTargetLocation(Stop, Speed);
		}
		Figure->SetTrembling(true);
		// 반쯤 커지면 숨이 한 번 더 깊어진다. 소리 자막만 보는 사람도 커졌다는 걸 안다.
		if (PreviousGrowth < 0.5f && EoduksiniGrowth >= 0.5f)
		{
			IGAudio::SpawnOneShotAt(
				this,
				UIGToneSequenceSoundWave::CreateDarknessInhale(this),
				Chest,
				0.9f,
				0.86f,
				140.0f,
				1600.0f,
				EIGAudioBus::Entity);
			AIGHorrorHUD::PushAudioCaptionAt(
				this,
				NSLOCTEXT("IGMissingFloor", "CaptionDarknessGrows", "[숨소리가 더 깊고 가까워진다]"),
				2.4f,
				Chest);
		}
		if (UIGStressComponent* Stress = Player->GetStress())
		{
			if (PreviousGrowth < 0.5f && EoduksiniGrowth >= 0.5f)
			{
				Stress->ApplyScare(0.35f);
			}
			else if (PreviousGrowth < 0.8f && EoduksiniGrowth >= 0.8f)
			{
				Stress->ApplyScare(0.5f);
				Player->PlayScareKick(1.2f);
			}
		}
		// 처음 눈에 들어온 순간에 말한다. 생겨난 뒤 시간이 흘렀다고 말하지 않는다.
		ThinkOnce(
			TEXT("Threat.Eoduksini.First"),
			NSLOCTEXT("IGMissingFloor", "YudamEoduksiniFirst", "저게 뭐야… 사람인가?"),
			0.3f);
		// 커지는 것을 본 뒤에도 아직 규칙은 모른다. 본 것만 말한다. 401호 할머니의 말을
		// 들었으면 그 말이 떠오른다. 눈을 돌리면 사라진다는 것은 그걸 겪은 뒤에 안다.
		if (EoduksiniGrowth >= 0.45f)
		{
			const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
			const bool bWarned = Narrative && Narrative->HasBeatPlayed(FName(TEXT("Arrival.HwangWarning")));
			ThinkOnce(
				TEXT("Threat.Eoduksini.Growth"),
				bWarned
					? NSLOCTEXT("IGMissingFloor", "YudamEoduksiniGrowthWarned", "할머니가 쳐다보지 말랬는데… 볼수록 커지네.")
					: NSLOCTEXT("IGMissingFloor", "YudamEoduksiniGrowth", "볼수록 커지는 것 같은데."));
		}
	}
	else
	{
		EoduksiniUnseenSeconds += DeltaSeconds;
		EoduksiniGrowth = FMath::Max(0.0f, EoduksiniGrowth - DeltaSeconds * IGNightThreat::ShrinkPerSecond);
		Figure->SetTargetLocation(Figure->GetActorLocation(), 0.0f);
		Figure->SetTrembling(false);
		if (EoduksiniUnseenSeconds >= IGNightThreat::UnseenVanishSeconds)
		{
			// 한 번도 못 본 채 사라졌으면 유담은 그것이 있었는지도 모른다.
			const bool bWasSeen = bEoduksiniSeenThisTime;
			DismissEoduksini(false);
			if (bWasSeen)
			{
				ThinkOnce(
					TEXT("Threat.Eoduksini.LookAway"),
					NSLOCTEXT("IGMissingFloor", "YudamEoduksiniLookAway", "숨소리가 멎었어."),
					0.5f);
			}
			return;
		}
	}
	Figure->SetTargetGrowth(EoduksiniGrowth);
	// 커지는 만큼 화면 가장자리가 먹힌다. 눈을 돌리면 절반으로 풀린다.
	Player->SetThreatVignetteTarget(EoduksiniGrowth * (bLooked ? 1.0f : 0.5f));
	const FVector ToPlayer = Player->GetActorLocation() - Figure->GetActorLocation();
	Figure->SetTargetYaw(ToPlayer.Rotation().Yaw);
	if (EoduksiniBreath)
	{
		EoduksiniBreath->SetVolumeMultiplier(0.12f + 0.75f * EoduksiniGrowth);
		EoduksiniBreath->SetPitchMultiplier(0.85f + 0.25f * EoduksiniGrowth);
	}

	if (EoduksiniGrowth >= IGNightThreat::CaptureGrowth
		&& FVector::Dist2D(Player->GetActorLocation(), Figure->GetActorLocation()) <= IGNightThreat::CaptureDistance)
	{
		BeginEoduksiniCapture(*Player, *Figure);
	}
}

void AIGNightThreatDirector::BeginEoduksiniCapture(AIGPlayerCharacter& Player, AIGShadowFigure& Figure)
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	// 다 자란 어둠이 덮는다. 달려들지 않고 유담 위로 천천히 숙여 온다. 고개가 저절로
	// 들려 얼굴 없는 머리를 올려다보는 동안 손전등 빛과 소리가 함께 빠져나간다.
	EoduksiniCaptureSeconds = World->GetTimeSeconds();
	EoduksiniGrowth = 1.0f;
	Figure.SetTargetGrowth(1.0f);
	{
		const FVector Here = Figure.GetActorLocation();
		const FVector PlayerFloor(Player.GetActorLocation().X, Player.GetActorLocation().Y, Here.Z);
		const FVector Toward = (PlayerFloor - Here).GetSafeNormal2D();
		Figure.SetTargetLocation(
			PlayerFloor - Toward * IGNightThreat::CaptureLeanDistance, IGNightThreat::CaptureLeanSpeed);
	}
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateDarknessInhale(this),
		Player.GetActorLocation(),
		1.0f,
		0.8f,
		200.0f,
		1200.0f,
		EIGAudioBus::Entity);
	if (!IsCaptureAllowed())
	{
		// 추격 없음. 숙여 오다 흩어진다. 놀람만 남고 다른 자리로 옮겨지지 않는다.
		bEoduksiniHarmlessLunge = true;
		if (UIGStressComponent* Stress = Player.GetStress())
		{
			Stress->ApplyScare(0.6f);
		}
		Player.PlayScareKick(1.3f);
	}
	else if (AIGNightLoopDirector* Loop = NightLoop.Get())
	{
		Player.SetCaptureLookTarget(&Figure, FVector(0.0f, 0.0f, IGNightThreat::CaptureHeadHeight));
		Loop->RequestExternalCapture(&Player, EIGCaptureKind::Eoduksini);
	}
}

void AIGNightThreatDirector::BeginEoduksiniCaptureForProbe(const FVector& Spot)
{
	AIGPlayerCharacter* Player = PlayerPawn.Get();
	AIGShadowFigure* Figure = Eoduksini.Get();
	if (!Player || !Figure)
	{
		return;
	}
	ManifestEoduksiniAt(Spot);
	BeginEoduksiniCapture(*Player, *Figure);
}

void AIGNightThreatDirector::StartHomeGuestForProbe()
{
	StartGuest(EIGGuestDoor::Home);
	// 밤3은 401·402호부터 들르지만 검사는 403호 현관에서 바로 시작한다.
	GuestStage = EIGGuestStage::Knocking;
}

bool AIGNightThreatDirector::IsValidManifestSpot(const FVector& Candidate, FVector& OutFloor) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(IGEoduksiniSpot), false, PlayerPawn.Get());
	if (Eoduksini)
	{
		Params.AddIgnoredActor(Eoduksini);
	}
	// 플레이어가 선 바닥과 같은 층이어야 한다. 발 높이에서 위아래 60 cm 안. 숨어서
	// 눈이 바닥 가까이 있어도 몸이 선 바닥으로 잰다.
	const float FeetZ = GetPlayerFeetZ();
	FHitResult Floor;
	const FVector Top(Candidate.X, Candidate.Y, FeetZ + 180.0f);
	if (!World->LineTraceSingleByChannel(Floor, Top, Top - FVector(0.0f, 0.0f, 420.0f), ECC_Visibility, Params))
	{
		return false;
	}
	if (FMath::Abs(Floor.ImpactPoint.Z - FeetZ) > 60.0f)
	{
		return false;
	}
	OutFloor = Floor.ImpactPoint;
	// 벽이나 가구 속이면 안 된다. 사람 하나 설 자리.
	if (World->OverlapBlockingTestByChannel(
			OutFloor + FVector(0.0f, 0.0f, 100.0f),
			FQuat::Identity,
			ECC_Pawn,
			FCollisionShape::MakeCapsule(28.0f, 80.0f),
			Params))
	{
		return false;
	}
	// 그 자리가 눈에 보여야 한다. 고개를 돌리면 거기 있다.
	return HasLineOfSight(GetPlayerSightOrigin(), OutFloor + FVector(0.0f, 0.0f, 120.0f), Eoduksini);
}

bool AIGNightThreatDirector::FindManifestSpot(FVector& OutLocation) const
{
	const AIGPlayerCharacter* Player = PlayerPawn.Get();
	if (!Player)
	{
		return false;
	}
	const FVector Eye = GetPlayerEye();
	FVector Floor;
	// 숨어 있으면 틈 앞. 어둠은 숨어 있어도 쌓인다.
	if (const AIGHidingSpot* Spot = Player->IsConcealedInHidingSpot() ? Player->GetHidingSpot() : nullptr)
	{
		const FVector Forward = Spot->GetActorForwardVector().GetSafeNormal2D();
		for (const float Distance : {300.0f, 240.0f, 380.0f})
		{
			if (IsValidManifestSpot(Spot->GetActorLocation() + Forward * Distance, Floor))
			{
				OutLocation = Floor;
				return true;
			}
		}
		return false;
	}
	// 등 뒤와 옆이 먼저다. 숨소리가 들리고, 돌아보면 거기 있다. 눈앞(시야 안)에서 생겨나는
	// 것은 보이면 안 된다. 예전에는 ±35°도 후보여서 화면 가장자리에서 솟아오를 수 있었다.
	const float ViewYaw = Player->GetControlRotation().Yaw;
	for (const float Distance : {650.0f, 500.0f, 380.0f})
	{
		for (const float Angle : {150.0f, -150.0f, 180.0f, 120.0f, -120.0f, 90.0f, -90.0f})
		{
			const FVector Direction = FRotator(0.0f, ViewYaw + Angle, 0.0f).Vector();
			if (IsValidManifestSpot(Eye + Direction * Distance, Floor))
			{
				OutLocation = Floor;
				return true;
			}
		}
	}
	return false;
}

bool AIGNightThreatDirector::TryManifestEoduksini()
{
	if (!PlayerPawn.IsValid() || !Eoduksini)
	{
		return false;
	}
	FVector Spot;
	if (!FindManifestSpot(Spot))
	{
		return false;
	}
	ManifestEoduksiniAt(Spot);
	return true;
}

void AIGNightThreatDirector::ManifestEoduksiniAt(const FVector& Spot)
{
	AIGPlayerCharacter* Player = PlayerPawn.Get();
	AIGShadowFigure* Figure = Eoduksini.Get();
	if (!Player || !Figure)
	{
		return;
	}
	EoduksiniGrowth = IGNightThreat::StartGrowth;
	EoduksiniUnseenSeconds = 0.0f;
	bEoduksiniSeenThisTime = false;
	if (const UWorld* World = GetWorld())
	{
		EoduksiniManifestedAt = World->GetTimeSeconds();
	}
	const float Yaw = (Player->GetActorLocation() - Spot).Rotation().Yaw;
	Figure->Manifest(Spot, Yaw, EoduksiniGrowth);
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateDarknessInhale(this),
		Spot + FVector(0.0f, 0.0f, 130.0f),
		0.8f,
		1.0f,
		140.0f,
		1600.0f,
		EIGAudioBus::Entity);
	AIGHorrorHUD::PushAudioCaptionAt(
		this,
		NSLOCTEXT("IGMissingFloor", "CaptionDarknessInhale", "[어둠 속에서 숨 들이쉬는 소리]"),
		2.8f,
		Spot + FVector(0.0f, 0.0f, 130.0f));
	if (EoduksiniBreath)
	{
		EoduksiniBreath->SetVolumeMultiplier(0.12f);
		EoduksiniBreath->Play();
	}
	if (UIGStressComponent* Stress = Player->GetStress())
	{
		Stress->ApplyScare(0.2f);
	}
	// 첫마디는 유담이 처음 쳐다본 순간에 한다(UpdateEoduksini). 등 뒤에 생겨났는데 시간만
	// 흘렀다고 "저게 뭐야"라고 하지 않는다.
}

void AIGNightThreatDirector::DismissEoduksini(const bool bSilently)
{
	if (AIGShadowFigure* Figure = Eoduksini.Get(); Figure && Figure->IsManifested())
	{
		if (!bSilently)
		{
			// 사라질 때 공기가 한 번 빠진다. 숨을 내쉬는 것처럼.
			IGAudio::SpawnOneShotAt(
				this,
				UIGToneSequenceSoundWave::CreateClothSettle(this),
				Figure->GetChestLocation(),
				0.35f,
				0.62f,
				120.0f,
				1000.0f,
				EIGAudioBus::Entity);
		}
		Figure->Vanish();
	}
	if (EoduksiniBreath)
	{
		EoduksiniBreath->Stop();
	}
	if (AIGPlayerCharacter* Player = PlayerPawn.Get())
	{
		Player->SetThreatVignetteTarget(0.0f);
	}
	EoduksiniGrowth = 0.0f;
	EoduksiniUnseenSeconds = 0.0f;
	// 덮치던 중에 밤이 끝나도 다음 밤에 그 상태가 남지 않게 한다.
	EoduksiniCaptureSeconds = -1.0;
	bEoduksiniHarmlessLunge = false;
	bEoduksiniPinned = false;
	if (const UWorld* World = GetWorld())
	{
		EoduksiniCooldownUntil = World->GetTimeSeconds()
			+ (IsHammerPhase() ? IGNightThreat::HammerPhaseCooldownSeconds : IGNightThreat::ManifestCooldownSeconds);
	}
}

// ---------------------------------------------------------------------------
// 계단 센서등
// ---------------------------------------------------------------------------

bool AIGNightThreatDirector::IsNightOneSightingRunning() const
{
	// 첫째 밤 3.5층 참의 첫 목격 중에는 위층 사람이 주인공이다. 바로 아래 참에서 다른 것이
	// 서면 둘이 겹친다.
	for (TActorIterator<AIGNightOneBeatDirector> It(GetWorld()); It; ++It)
	{
		if (It->IsSightingStaged() && !It->HasSightingCompleted())
		{
			return true;
		}
	}
	return false;
}

bool AIGNightThreatDirector::CanRunSensorIntro() const
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const UWorld* World = GetWorld();
	if (!Narrative || !World || !Eoduksini || Eoduksini->IsManifested())
	{
		return false;
	}
	if (Narrative->GetNightIndex() != 1 || Narrative->HasBeatPlayed(SensorIntroBeat))
	{
		return false;
	}
	const bool bGuestBusy = GuestStage != EIGGuestStage::Idle && GuestStage != EIGGuestStage::Spent;
	return !bGuestBusy
		&& World->GetTimeSeconds() >= EoduksiniCooldownUntil
		&& IsQuietWindow()
		&& !IsNightOneSightingRunning();
}

void AIGNightThreatDirector::UpdateSensorIntro()
{
	AIGStairSensorLights* Sensors = SensorLights.Get();
	const AIGPlayerCharacter* Player = PlayerPawn.Get();
	if (!Sensors || !Player || SensorIntroDeadline >= 0.0)
	{
		return;
	}
	const int32 Lamp = IGNightThreat::SensorIntroLamp;
	const FVector Feet(Player->GetActorLocation().X, Player->GetActorLocation().Y, GetPlayerFeetZ());
	const bool bArm = Sensors->IsLampOn(Lamp) && Sensors->FindLampForFeet(Feet) == Lamp && CanRunSensorIntro();
	// 걸어 두지 않을 때는 풀어 둔다. 그래야 다른 밤과 다른 사람에게는 보통 센서등이다.
	Sensors->SetEarlyCutoff(Lamp, bArm ? IGNightThreat::SensorIntroCutoffSeconds : 0.0f);
}

void AIGNightThreatDirector::HandleSensorLamp(const int32 LampIndex, const bool bOn)
{
	const AIGNightPhaseDirector* Phase = NightPhase.Get();
	AIGStairSensorLights* Sensors = SensorLights.Get();
	const AIGPlayerCharacter* Player = PlayerPawn.Get();
	const UWorld* World = GetWorld();
	if (!Phase || !Phase->IsHourActive() || !Sensors || !Player || !World)
	{
		return;
	}
	if (bOn)
	{
		// 등이 다시 켜졌다. 아직 서지 못했으면 이번에는 넘어간다.
		if (LampIndex == IGNightThreat::SensorIntroLamp)
		{
			SensorIntroDeadline = -1.0;
		}
		AIGShadowFigure* Figure = Eoduksini.Get();
		if (Figure && Figure->IsManifested() && EoduksiniCaptureSeconds < 0.0
			&& Sensors->IsLitAt(Figure->GetChestLocation()))
		{
			const bool bWasSeen = bEoduksiniSeenThisTime;
			DismissEoduksini(false);
			if (bWasSeen)
			{
				ThinkOnce(TEXT("Threat.Eoduksini.Light"), IGNightThreat::EoduksiniLightThought(), 0.6f);
			}
		}
		return;
	}
	if (LampIndex != IGNightThreat::SensorIntroLamp || !CanRunSensorIntro())
	{
		return;
	}
	const FVector Feet(Player->GetActorLocation().X, Player->GetActorLocation().Y, GetPlayerFeetZ());
	if (Sensors->FindLampForFeet(Feet) != LampIndex)
	{
		return;
	}
	SensorIntroDeadline = World->GetTimeSeconds() + IGNightThreat::SensorIntroPlacementSeconds;
	TryManifestSensorIntro();
}

bool AIGNightThreatDirector::TryManifestSensorIntro()
{
	AIGStairSensorLights* Sensors = SensorLights.Get();
	const AIGPlayerCharacter* Player = PlayerPawn.Get();
	UWorld* World = GetWorld();
	if (!Sensors || !Player || !World || !Eoduksini || SensorIntroDeadline < 0.0)
	{
		return false;
	}
	const int32 Lamp = IGNightThreat::SensorIntroLamp;
	const FVector Feet(Player->GetActorLocation().X, Player->GetActorLocation().Y, GetPlayerFeetZ());
	// 등이 다시 켜졌거나 유담이 참을 떠났으면 그만둔다.
	if (Sensors->IsLampOn(Lamp) || Sensors->FindLampForFeet(Feet) != Lamp || !CanRunSensorIntro())
	{
		SensorIntroDeadline = -1.0;
		return false;
	}
	// 계단 아래. 3층 참에서 동쪽 계단이 2.5층 참으로 내려간다. 그 참의 동쪽 끝, 참
	// 가운데, 동쪽 계단의 아래쪽 단 순서로 본다. 2층에서 3층으로 오르는 길의 점을 쓴다.
	TArray<FVector> Climb;
	AIGPrologueWorldScene::GetStairClimbFeet(1, Climb);
	if (Climb.Num() < 8)
	{
		return false;
	}
	const FVector Candidates[] = {
		Climb[5],
		(Climb[4] + Climb[5]) * 0.5f,
		FMath::Lerp(Climb[6], Climb[7], 0.3f),
	};
	FCollisionQueryParams Params(SCENE_QUERY_STAT(IGEoduksiniStairSpot), false, Player);
	Params.AddIgnoredActor(Eoduksini);
	const FVector Eye = GetPlayerEye();
	const FVector View = Player->GetControlRotation().Vector();
	const float HiddenDot = FMath::Cos(FMath::DegreesToRadians(IGNightThreat::SensorIntroHiddenHalfAngle));
	for (const FVector& Candidate : Candidates)
	{
		FHitResult Floor;
		const FVector Top = Candidate + FVector(0.0f, 0.0f, 120.0f);
		if (!World->LineTraceSingleByChannel(Floor, Top, Top - FVector(0.0f, 0.0f, 240.0f), ECC_Visibility, Params))
		{
			continue;
		}
		if (World->OverlapBlockingTestByChannel(
				Floor.ImpactPoint + FVector(0.0f, 0.0f, 100.0f),
				FQuat::Identity,
				ECC_Pawn,
				FCollisionShape::MakeCapsule(28.0f, 80.0f),
				Params))
		{
			continue;
		}
		const FVector Chest = Floor.ImpactPoint + FVector(0.0f, 0.0f, 120.0f);
		// 고개를 돌리면 보이는 자리여야 하고, 지금 보고 있는 자리면 안 된다.
		if (FVector::DotProduct(View, (Chest - Eye).GetSafeNormal()) >= HiddenDot)
		{
			continue;
		}
		if (!HasLineOfSight(GetPlayerSightOrigin(), Chest, Eoduksini))
		{
			continue;
		}
		ManifestEoduksiniAt(Floor.ImpactPoint);
		bEoduksiniPinned = true;
		SensorIntroDeadline = -1.0;
		if (UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative())
		{
			Narrative->MarkBeatPlayed(SensorIntroBeat);
		}
		UE_LOG(LogTemp, Display, TEXT("STAIR_SENSOR_INTRO manifested at %s"), *Floor.ImpactPoint.ToString());
		return true;
	}
	return false;
}

// ---------------------------------------------------------------------------
// 손님
// ---------------------------------------------------------------------------

bool AIGNightThreatDirector::UpdateGuestAtRoomDoor(
	const AIGBathroomRefuge& Room,
	AIGShadowFigure& Body,
	const FVector& BodyLocation)
{
	AIGSwingDoor* Door = Room.GetDoor();
	if (!Door)
	{
		return false;
	}
	const FVector Outside(Room.GetOutsideApproach().X, Room.GetOutsideApproach().Y, BodyLocation.Z);
	const FVector Inside(Room.GetInsideApproach().X, Room.GetInsideApproach().Y, BodyLocation.Z);
	if (Door->IsOpen())
	{
		// 열린 문. 문 앞을 거쳐 안으로 든다. 안에 들면 여느 추격으로 돌아간다. 아직 현관 밖이면 현관
		// 문간부터 지난다.
		Body.SetTargetLocation(
			RouteGuestTo(BodyLocation,
				BodyLocation.X < Outside.X - 5.0f && FVector::Dist2D(BodyLocation, Outside) > 30.0f ? Outside : Inside),
			IGNightThreat::PursueSpeed);
		return true;
	}
	const FVector Wait = Outside + (Outside - Inside).GetSafeNormal2D() * IGNightThreat::GuestRoomDoorStandBack;
	if (FVector::Dist2D(BodyLocation, Wait) > 25.0f)
	{
		Body.SetTargetLocation(RouteGuestTo(BodyLocation, Wait), IGNightThreat::PursueSpeed);
		return true;
	}
	if (!Door->IsLatched())
	{
		Door->BeginScriptedSwing(true);
		return true;
	}
	if (!bGuestRattledRoom)
	{
		// 잠긴 손잡이를 돌려 본다. 유담은 문 하나를 사이에 두고 그 소리를 듣는다.
		bGuestRattledRoom = true;
		GuestRoomWaitStart = GuestElapsed;
		Door->PlayHandleRattle();
		if (AIGPlayerCharacter* Player = PlayerPawn.Get())
		{
			if (UIGStressComponent* Stress = Player->GetStress())
			{
				Stress->ApplyScare(0.45f);
			}
			Player->PlayScareKick(1.4f);
		}
	}
	else if (GuestElapsed - GuestRoomWaitStart >= IGNightThreat::GuestRoomGiveUpSeconds)
	{
		ThinkOnce(
			*FString::Printf(TEXT("Threat.Guest.RoomGone.N%d"), GuestNight),
			NSLOCTEXT("IGMissingFloor", "YudamGuestGone", "현관문 닫히는 소리… 나갔나?"),
			1.0f);
		EndGuest(true);
	}
	return true;
}

bool AIGNightThreatDirector::IsPlayerInHome() const
{
	const AIGPlayerCharacter* Player = PlayerPawn.Get();
	if (!Player)
	{
		return false;
	}
	// 403호 안. 문면 안쪽부터 북쪽 벽까지, 현관 옆 욕실(X 410까지)도 집이다.
	const FBox Home(
		FVector(-190.0f, AIGPrologueWorldScene::HomeDoorY + 10.0f, AIGPrologueWorldScene::FourthFloorZ - 20.0f),
		FVector(410.0f, 235.0f, AIGPrologueWorldScene::FourthFloorZ + 230.0f));
	return Home.IsInsideOrOn(Player->GetActorLocation());
}

bool AIGNightThreatDirector::IsPlayerInAnnex() const
{
	const AIGPlayerCharacter* Player = PlayerPawn.Get();
	if (!Player)
	{
		return false;
	}
	// 5층 증축부 안. 남쪽 벽 안쪽 면(Y 460)부터 북쪽 벽, 동서 벽 사이다(씬 BuildFifthFloorAnnex).
	const FBox Annex(FVector(-390.0f, 460.0f, 1180.0f), FVector(390.0f, 940.0f, 1440.0f));
	return Annex.IsInsideOrOn(Player->GetActorLocation());
}

bool AIGNightThreatDirector::CanVisitAnnex() const
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const AIGPrologueWorldScene* Building = Scene.Get();
	// 벽을 치기 시작하면 그 뒤는 밤4의 마지막이 맡는다.
	return AnnexDoor.IsValid()
		&& AnnexDwellSeconds >= IGNightThreat::RequiredHomeDwellSeconds
		&& Narrative && Narrative->GetNightFourWallStrikeCount() == 0
		&& Building && !Building->IsMissingFloorCavityOpen();
}

void AIGNightThreatDirector::SetAnnexDoor(AIGSwingDoor* InDoor)
{
	AnnexDoor = InDoor;
}

bool AIGNightThreatDirector::BeginHammerCall()
{
	if (bHammerCallUsed || !IsHammerPhase() || !AnnexDoor.IsValid() || !CanRunHammerCall()
		|| (GuestStage != EIGGuestStage::Idle && GuestStage != EIGGuestStage::Spent))
	{
		const AIGListenerEntity* Upstairs = Listener.Get();
		const AIGNightLoopDirector* Loop = NightLoop.Get();
		UE_LOG(LogTemp, Display, TEXT("NIGHT4_HAMMER_CALL refused used=%d phase=%d door=%d can=%d guest=%d listener=%d reset=%d since_capture=%.1f"),
			bHammerCallUsed ? 1 : 0, IsHammerPhase() ? 1 : 0, AnnexDoor.IsValid() ? 1 : 0,
			CanRunHammerCall() ? 1 : 0, static_cast<int32>(GuestStage),
			Upstairs ? static_cast<int32>(Upstairs->GetListenerState()) : -1,
			Loop && Loop->IsCaptureResetInFlight() ? 1 : 0,
			Loop ? GetWorld()->GetTimeSeconds() - Loop->GetLastCaptureSeconds() : -1.0);
		return false;
	}
	// 한 번에 하나다. 서 있던 어둠은 물러난다.
	if (IsEoduksiniManifested())
	{
		DismissEoduksini(false);
	}
	bHammerCallUsed = true;
	bHammerCall = true;
	StartGuest(EIGGuestDoor::Annex);
	UE_LOG(LogTemp, Display, TEXT("NIGHT4_HAMMER_CALL begin stage=%d"), static_cast<int32>(GuestStage));
	return true;
}

bool AIGNightThreatDirector::CanRunHammerCall() const
{
	// 넷째 밤 망치질 사이의 부름은 그 밤의 마지막 장면이다. 망치 소리를 들은 위층 사람이 아래층에서
	// 소리를 찾아다니는 것으로는 막지 않는다(위층 사람은 5층에 오르지 않는다). 예전에는 그것 때문에 실제
	// 플레이에서 부름이 거의 오지 않았다. 쫓거나 잡는 중, 잡혔다 깨는 중일 때만 미룬다.
	if (const AIGListenerEntity* Upstairs = Listener.Get())
	{
		const EIGListenerState State = Upstairs->GetListenerState();
		if (State == EIGListenerState::Chasing || State == EIGListenerState::CaptureHold)
		{
			return false;
		}
	}
	// 덧댄 것에 눌린 것은 짧은 눌림이다(0.10.0). 그걸로 40초를 미루면 넷째 단계의 부름이
	// 통째로 빠진다. 깨는 중이면 그래도 기다린다.
	if (const AIGNightLoopDirector* Loop = NightLoop.Get(); Loop
		&& (Loop->IsCaptureResetInFlight()
			|| (Loop->GetLastCaptureKind() != EIGCaptureKind::Lining
				&& GetWorld()->GetTimeSeconds() - Loop->GetLastCaptureSeconds() < IGNightThreat::CaptureGraceSeconds)))
	{
		return false;
	}
	return IsHammerPhase();
}

AIGSwingDoor* AIGNightThreatDirector::GetGuestDoorActor() const
{
	return GuestDoor == EIGGuestDoor::Annex ? AnnexDoor.Get() : HomeDoor.Get();
}

namespace IGNightThreat
{
	/**
	 * 5층 철문 문짝 가운데를 문 액터 좌표로 잡는다. 경첩 축이 원점이고 닫힌 문짝이 +Y로 88 cm,
	 * +X가 옥상 쪽이다. Up은 바닥에서의 높이.
	 */
	static FVector AnnexDoorPoint(const AIGSwingDoor& Door, const float Outward, const float Up)
	{
		return Door.GetActorTransform().TransformPosition(FVector(Outward, 44.0f, Up));
	}
}

FVector AIGNightThreatDirector::GetDoorOutside() const
{
	if (const AIGSwingDoor* Gate = AnnexDoor.Get(); Gate && GuestDoor == EIGGuestDoor::Annex)
	{
		// 5층 철문 문짝 가운데의 옥상 쪽, 노크하는 손 높이.
		return IGNightThreat::AnnexDoorPoint(*Gate, 8.0f, 140.0f);
	}
	// 403호 문짝 가운데의 복도 쪽, 노크하는 손 높이.
	return FVector(
		AIGPrologueWorldScene::HomeDoorX + AIGPrologueWorldScene::WideDoorLeafWidth * 0.5f,
		AIGPrologueWorldScene::HomeDoorY - 8.0f,
		AIGPrologueWorldScene::FourthFloorZ + 140.0f);
}

FVector AIGNightThreatDirector::GetDoorThreshold() const
{
	if (const AIGSwingDoor* Gate = AnnexDoor.Get(); Gate && GuestDoor == EIGGuestDoor::Annex)
	{
		// 옥상 통로 쪽 문간. 안으로 열린 문을 닫으러 온 유담과 한 팔 넘게 떨어진다.
		return IGNightThreat::AnnexDoorPoint(*Gate, 45.0f, 0.0f);
	}
	return FVector(
		AIGPrologueWorldScene::HomeDoorX + AIGPrologueWorldScene::WideDoorLeafWidth * 0.5f,
		AIGPrologueWorldScene::HomeDoorY - 30.0f,
		AIGPrologueWorldScene::FourthFloorZ);
}

FVector AIGNightThreatDirector::GetGuestDoorWait() const
{
	if (GuestDoor == EIGGuestDoor::Annex)
	{
		// 철문은 안으로 열린다. 문간 바깥 자리는 문짝이 쓸고 가지 않는다.
		return GetDoorThreshold();
	}
	return FVector(
		AIGPrologueWorldScene::HomeDoorX + IGNightThreat::HomeDoorWaitAlong,
		AIGPrologueWorldScene::HomeDoorY - IGNightThreat::HomeDoorWaitOut,
		AIGPrologueWorldScene::FourthFloorZ);
}

FVector AIGNightThreatDirector::RouteGuestTo(const FVector& From, const FVector& Goal) const
{
	using namespace IGNightThreat;
	const AIGSwingDoor* Door = GetGuestDoorActor();
	if (!Door)
	{
		return Goal;
	}
	const bool bAnnex = GuestDoor == EIGGuestDoor::Annex;
	// 문 액터 좌표. 경첩 축이 원점, 닫힌 문짝이 +Y, 바깥이 +X다.
	const FTransform& Frame = Door->GetActorTransform();
	const float LaneY = bAnnex ? 44.0f : AIGPrologueWorldScene::WideDoorLeafWidth * 0.5f;
	const float Outer = bAnnex ? AnnexLaneOuter : HomeLaneOuter;
	const float Inner = bAnnex ? AnnexLaneInner : HomeLaneInner;
	const FVector A = Frame.InverseTransformPosition(From);
	const bool bFromInside = A.X < 0.0f;
	const bool bGoalInside = Frame.InverseTransformPosition(Goal).X < 0.0f;
	const bool bInLane = FMath::Abs(A.Y - LaneY) <= LaneHalfWidth;
	const auto LanePoint = [&Frame, &From, LaneY](const float X)
	{
		const FVector At = Frame.TransformPosition(FVector(X, LaneY, 0.0f));
		return FVector(At.X, At.Y, From.Z);
	};
	if (bGoalInside)
	{
		// 들어간다. 문 앞에 서서 문간을 똑바로 지나고, 안쪽 점을 지나서 꺾는다.
		if (!bFromInside && !(bInLane && A.X <= Outer + LanePassed))
		{
			return LanePoint(Outer);
		}
		return A.X > Inner + LanePassed ? LanePoint(Inner) : Goal;
	}
	if (bFromInside)
	{
		// 나간다. 안쪽 점으로 와서 문간을 똑바로 지난다.
		return bInLane && A.X >= Inner - LanePassed ? LanePoint(Outer) : LanePoint(Inner);
	}
	// 문간을 막 나섰으면 문 앞까지는 똑바로 간다.
	return bInLane && A.X < Outer - LanePassed ? LanePoint(Outer) : Goal;
}

float AIGNightThreatDirector::GetGuestRouteLength(const FVector& From, const FVector& Goal) const
{
	float Length = 0.0f;
	FVector At = From;
	// 길목 점은 둘이라 네 번 안에 Goal에 닿는다.
	for (int32 Leg = 0; Leg < 4; ++Leg)
	{
		const FVector Next = RouteGuestTo(At, Goal);
		Length += FVector::Dist2D(At, Next);
		if (FVector::DistSquared2D(Next, Goal) < 1.0f)
		{
			break;
		}
		At = Next;
	}
	return Length;
}

FVector AIGNightThreatDirector::GetGuestRoomCenter() const
{
	if (const AIGSwingDoor* Gate = AnnexDoor.Get(); Gate && GuestDoor == EIGGuestDoor::Annex)
	{
		// 증축부 가운데. 문에서 2.5 m 들어간 자리다.
		return IGNightThreat::AnnexDoorPoint(*Gate, -250.0f, 0.0f);
	}
	return FVector(-10.0f, 20.0f, AIGPrologueWorldScene::FourthFloorZ);
}

FVector AIGNightThreatDirector::GetNeighborDoorOutside(const int32 Stop)
{
	// 401·402호 문짝 가운데의 복도 쪽, 노크하는 손 높이. 문짝 앞면은 Y -237.35다.
	return FVector(Stop <= 0 ? -150.0f : -30.0f, -245.0f, AIGPrologueWorldScene::FourthFloorZ + 140.0f);
}

FVector AIGNightThreatDirector::GetGuestKnockLocation() const
{
	switch (GuestStage)
	{
	case EIGGuestStage::Idle:
	case EIGGuestStage::Spent:
		return FVector::ZeroVector;
	case EIGGuestStage::Canvassing:
		return GetNeighborDoorOutside(CanvassStop);
	default:
		return GetDoorOutside();
	}
}

bool AIGNightThreatDirector::GetGuestBodyLocation(FVector& OutLocation) const
{
	if (!Guest || !Guest->IsManifested())
	{
		return false;
	}
	OutLocation = Guest->GetActorLocation();
	return true;
}

bool AIGNightThreatDirector::CanStartGuest(EIGGuestDoor& OutDoor) const
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const AIGNightPhaseDirector* Phase = NightPhase.Get();
	const AIGSwingDoor* Door = HomeDoor.Get();
	if (!Narrative || !Phase || !Door)
	{
		return false;
	}
	const int32 Night = Narrative->GetNightIndex();
	// 한 밤에 한 번 온다. 잡혀서 걸쇠가 뜯긴 밤에만 한 번 더 온다.
	const bool bReturning = bGuestReturnOwed && GuestReturnNight == Night
		&& Phase->GetHourElapsedSeconds() >= GuestReturnAtHourSeconds;
	// 첫 노크와 거의 같이 문이 열려 미룬 방문은 아직 온 게 아니다.
	const bool bDeferred = bGuestStartDeferred && GuestNight == Night;
	if (Night < 2 || Night > 4
		|| (!bReturning && !bDeferred
			&& Narrative->HasBeatPlayed(FName(*FString::Printf(TEXT("Threat.Guest.N%d"), Night)))))
	{
		return false;
	}
	if (Phase->GetHourElapsedSeconds() < IGNightThreat::GuestEarliestHourSeconds
		|| Phase->GetHourElapsedSeconds() > IGNightThreat::GuestLatestHourSeconds)
	{
		return false;
	}
	// 403호에 오래 있었으면 현관으로, 밤4에 5층에 오래 있었으면 5층 철문으로 온다.
	// 문을 열어 둔 채 집에 있어도 온다. 예전에는 닫힌 문만 봐서, 현관을 열어 두기만 하면 손님이
	// 아예 오지 않았다. 열려 있으면 문간에 선다(StartGuest).
	const bool bHome = HomeDwellSeconds >= IGNightThreat::RequiredHomeDwellSeconds && !Door->IsSwinging();
	const bool bAnnex = !bHome && Night == 4 && CanVisitAnnex();
	if (!bHome && !bAnnex)
	{
		return false;
	}
	if (const AIGListenerEntity* Upstairs = Listener.Get(); bHome && Upstairs && Upstairs->IsAtHomeDoor())
	{
		return false;
	}
	if (Night == 4 && Narrative->IsNightFourMaskRunning())
	{
		return false;
	}
	if (Night == 2)
	{
		// 밤2의 첫 대면(2-1)이 같은 문을 쓴다. 그 비트가 끝난 뒤에만 온다.
		for (TActorIterator<AIGMissingFloorNightTwoBeatDirector> It(GetWorld()); It; ++It)
		{
			if (!It->HasPlayed())
			{
				return false;
			}
		}
	}
	if (IsEoduksiniManifested() || !IsQuietWindow())
	{
		return false;
	}
	OutDoor = bHome ? EIGGuestDoor::Home : EIGGuestDoor::Annex;
	return true;
}

void AIGNightThreatDirector::StartGuest(const EIGGuestDoor Door)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	GuestNight = Narrative ? Narrative->GetNightIndex() : 2;
	if (Narrative)
	{
		Narrative->MarkBeatPlayed(FName(*FString::Printf(TEXT("Threat.Guest.N%d"), GuestNight)));
	}
	bGuestReturnVisit = bGuestReturnOwed && GuestReturnNight == GuestNight;
	bGuestReturnOwed = false;
	bGuestStartDeferred = false;
	bGuestSawHide = false;
	bGuestPlayerWasConcealed = false;
	GuestDoor = Door;
	GuestStage = EIGGuestStage::Knocking;
	CanvassStop = 0;
	bCanvassLured = false;
	GuestElapsed = 0.0f;
	GuestStep = 0;
	GuestRustleSeconds = 0.0f;
	bPaperUnderDoorPlayed = false;
	GuestRustleCount = 0;
	HideGuestPapers();
	// 문구멍은 403호 현관에만 있다.
	SetPeepholeOffered(GuestDoor == EIGGuestDoor::Home);
	PlayerDoorKnockTimes.Reset();
	bGuestAnswered = false;
	bGuestHeardPlayer = false;
	bGuestRattledRoom = false;
	bGuestCapturing = false;
	GuestCaptureSeconds = -1.0;
	if (GuestDoor == EIGGuestDoor::Home && GuestNight == 3)
	{
		// 밤3에는 401호와 402호부터 들른다.
		GuestStage = EIGGuestStage::Canvassing;
	}
	else if (AIGSwingDoor* Gate = AnnexDoor.Get(); GuestDoor == EIGGuestDoor::Annex && Gate && Gate->IsOpen() && Guest)
	{
		// 열어 둔 철문. 문간에 서서 안을 들여다본다.
		GuestStage = EIGGuestStage::AtOpenDoor;
		Guest->Manifest(GetDoorThreshold(), Gate->GetActorRotation().Yaw + 180.0f, IGNightThreat::GuestGrowth);
	}
	else if (AIGSwingDoor* Front = HomeDoor.Get(); GuestDoor == EIGGuestDoor::Home && Front && Front->IsOpen() && Guest)
	{
		// 열어 둔 현관. 두드릴 문이 없으니 문 앞 복도에 서서 안을 들여다본다. 문간 바로 앞에 서면
		// 유담이 닫는 문짝이 몸을 쓸고 지나간다.
		GuestStage = EIGGuestStage::AtOpenDoor;
		const FVector Wait = GetGuestDoorWait();
		Guest->Manifest(Wait, (GetGuestRoomCenter() - Wait).Rotation().Yaw, IGNightThreat::GuestGrowth);
	}
}

void AIGNightThreatDirector::GuestKnock(const int32 Count, const float Volume)
{
	// 강철 문을 손등으로 친다. 위층 사람의 세 번(0.62초)보다 빠르고 고르다.
	const FVector KnockAt = GetGuestKnockLocation();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FTimerHandle KnockTimer;
		GetWorldTimerManager().SetTimer(
			KnockTimer,
			FTimerDelegate::CreateWeakLambda(this, [this, Index, Volume, KnockAt]()
			{
				IGAudio::SpawnOneShotAt(
					this,
					IGAudio::SampleVariantOr(
						TEXT("Knock_Steel"), 3, static_cast<uint32>(Index + 31) * 2654435761u,
						[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreateWallKnockSingle(this, 0.0f); }),
					KnockAt,
					Volume,
					1.0f,
					160.0f,
					1400.0f,
					EIGAudioBus::World);
			}),
			0.05f + 0.3f * Index,
			false);
	}
	// 몇 번, 어떤 박자로 쳤는지까지 적는다. 오빠의 둘, 쉬고, 하나와 견줄 수 있어야 한다.
	const FText Caption = Count == 2
		? NSLOCTEXT("IGMissingFloor", "CaptionGuestKnockTwice", "[문을 두 번 두드리고 멈추는 소리]")
		: GuestStage == EIGGuestStage::Canvassing
			? NSLOCTEXT("IGMissingFloor", "CaptionGuestKnockNeighbor", "[옆집 문을 빠르게 세 번 두드리는 소리]")
			: GuestDoor == EIGGuestDoor::Annex
				? NSLOCTEXT("IGMissingFloor", "CaptionGuestKnockAnnex", "[철문을 빠르게 세 번 두드리는 소리]")
				: NSLOCTEXT("IGMissingFloor", "CaptionGuestKnock", "[현관문을 빠르게 세 번 두드리는 소리]");
	AIGHorrorHUD::PushAudioCaptionAt(this, Caption, 2.0f, KnockAt);
}

void AIGNightThreatDirector::GuestSpeak(const int32 LineIndex)
{
	const FText Speaker = NSLOCTEXT("IGMissingFloor", "GuestSpeaker", "문밖");
	FText Line;
	switch (GuestNight)
	{
	case 2:
		// 편의점의 나린. 새벽 근무 중이어야 할 사람이다.
		Line = GuestStage == EIGGuestStage::AtOpenDoor
			? NSLOCTEXT("IGMissingFloor", "GuestN2OpenDoor", "언니, 저 나린이에요. 문이 열려 있길래요. 지갑 두고 가셨어요.")
			: LineIndex == 0
			? NSLOCTEXT("IGMissingFloor", "GuestN2Line1", "언니, 저 편의점 나린이에요. 아까 지갑 두고 가셨어요.")
			: LineIndex == 1
				? NSLOCTEXT("IGMissingFloor", "GuestN2Line2", "언니. 문 좀 열어 주세요. 지갑… 두고 가셨어요.")
				: LineIndex == 2
					? NSLOCTEXT("IGMissingFloor", "GuestN2Line3", "…열어 줘요.")
					: NSLOCTEXT("IGMissingFloor", "GuestN2Line4", "언니?");
		break;
	case 3:
		// 새벽배송은 서명을 받지 않는다. 문 앞에 두고 사진을 찍고 간다.
		Line = LineIndex == 0
			? NSLOCTEXT("IGMissingFloor", "GuestN3Line1", "새벽배송입니다. 서명을 받아야 해서요, 잠깐만 열어 주세요.")
			: LineIndex == 1
				? NSLOCTEXT("IGMissingFloor", "GuestN3Line2", "고객님. 문 열어 주세요. 서명만 받으면 돼요.")
				: LineIndex == 2
					? NSLOCTEXT("IGMissingFloor", "GuestN3Line3", "…열어.")
					: NSLOCTEXT("IGMissingFloor", "GuestN3Line4", "고객님?");
		break;
	default:
		// 오빠의 목소리. 오빠는 늘 둘, 하나로 두드렸다. 열어 둔 철문간에서는 들어가도 되느냐고 묻는다.
		// 망치질 사이의 부름은 벽이 열리기 직전에 온다. 그 첫 말은 계획서(§2.3 넷째 밤) 그대로다.
		Line = GuestStage == EIGGuestStage::AtOpenDoor
			? NSLOCTEXT("IGMissingFloor", "GuestN4OpenDoor", "유담아, 나야. 들어가도 돼?")
			: bHammerCall && LineIndex == 0
			? NSLOCTEXT("IGMissingFloor", "GuestN4HammerCall", "유담아. 오빠야. 문 좀 열어 줘.")
			: LineIndex == 0
			? NSLOCTEXT("IGMissingFloor", "GuestN4Line1", "유담아, 나야. 문 좀 열어 봐.")
			: LineIndex == 1
				? NSLOCTEXT("IGMissingFloor", "GuestN4Line2", "유담아. 오빠 왔어. 춥다, 문 열어.")
				: LineIndex == 2
					? NSLOCTEXT("IGMissingFloor", "GuestN4Line3", "…유담아.")
					: NSLOCTEXT("IGMissingFloor", "GuestN4Line4", "유담아, 어디 있어.");
		break;
	}
	// 들어온 뒤나 문간에 선 뒤에는 몸에서 난다.
	const bool bInside = (GuestStage == EIGGuestStage::Inside || GuestStage == EIGGuestStage::AtOpenDoor)
		&& Guest && Guest->IsManifested();
	// 그 자리에서 낸 말이다. 손님이 문 앞을 떠나거나 다음 단계로 넘어가면 밀린 말은 꺼내지 않는다.
	FIGDialogueScope Scope;
	Scope.Context = IGNightThreat::GuestSpeechContext;
	Scope.Owner = this;
	TWeakObjectPtr<AIGNightThreatDirector> WeakThis(this);
	const EIGGuestStage SpokenAt = GuestStage;
	Scope.StillValid = [WeakThis, SpokenAt]() { return WeakThis.IsValid() && WeakThis->GuestStage == SpokenAt; };
	// 녹음이 있으면 아는 사람의 목소리가 철문 너머(들어왔으면 그 몸)에서 난다. 없으면 말은 자막이
	// 맡고 귀에는 웅얼거림만 온다. 넷째 밤의 오빠 목소리에는 목소리를 입히지 않는다. 죽은 사람의
	// 말은 노크로만 온다(설정집 §3).
	const bool bMayVoice = GuestNight < 4;
	const bool bVoiced = bMayVoice && IGVoice::Find(IGVoice::LineIdOf(Line)) != nullptr;
	if (!bMayVoice)
	{
		AIGHorrorHUD::PushDialogueScoped(this, Speaker, Line, EIGDialogueChannel::Conversation, 3.2f,
			EIGDialoguePriority::Story, MoveTemp(Scope));
	}
	else
	{
		IGVoice::Say(
			this,
			Speaker,
			Line,
			MoveTemp(Scope),
			[WeakThis, bInside]() -> FVector
			{
				const AIGNightThreatDirector* Self = WeakThis.Get();
				if (!Self)
				{
					return FVector::ZeroVector;
				}
				return bInside && Self->Guest
					? Self->Guest->GetChestLocation() + FVector(0.0f, 0.0f, 40.0f)
					: Self->GetDoorOutside() + FVector(0.0f, 0.0f, 60.0f);
			},
			bInside ? IGVoice::ESource::Person : IGVoice::ESource::ThroughDoor,
			EIGDialogueChannel::Conversation,
			3.2f);
	}
	if (bVoiced)
	{
		return;
	}
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateDoorMurmur(this),
		bInside ? Guest->GetChestLocation() + FVector(0.0f, 0.0f, 40.0f) : GetDoorOutside() + FVector(0.0f, 0.0f, 20.0f),
		bInside ? 0.45f : 0.6f,
		IGNightThreat::MurmurPitchByNight[FMath::Clamp(GuestNight, 0, 4)],
		140.0f,
		1100.0f,
		EIGAudioBus::World);
}

void AIGNightThreatDirector::GuestSpeakAtNeighbor()
{
	// 401호 할머니에게 403호 사람의 목소리로 말한다. 그 사람은 지금 403호 안에 있다. 녹음이 있으면 그
	// 목소리가 401호 문 앞에서 나고, 없으면 말은 자막이 맡고 귀에는 웅얼거림만 온다(GuestSpeak와 같다).
	const FText Line = NSLOCTEXT("IGMissingFloor", "GuestN3Neighbor", "할머니, 저 403호예요. 문 좀 열어 주세요.");
	const bool bVoiced = IGVoice::Find(IGVoice::LineIdOf(Line)) != nullptr;
	IGVoice::Say(
		this,
		NSLOCTEXT("IGMissingFloor", "GuestSpeakerCorridor", "복도"),
		Line,
		FIGDialogueScope(),
		[]() { return GetNeighborDoorOutside(0) + FVector(0.0f, 0.0f, 60.0f); },
		IGVoice::ESource::ThroughDoor,
		EIGDialogueChannel::Conversation,
		3.2f);
	if (bVoiced)
	{
		return;
	}
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateDoorMurmur(this),
		GetNeighborDoorOutside(0) + FVector(0.0f, 0.0f, 20.0f),
		0.5f,
		IGNightThreat::MurmurPitchByNight[2],
		140.0f,
		1100.0f,
		EIGAudioBus::World);
}

void AIGNightThreatDirector::PlayGuestLockStep(const int32 Step)
{
	const FVector Outside = GetDoorOutside();
	const FVector LockAt = Outside + FVector(0.0f, 0.0f, -20.0f);
	if (GuestDoor == EIGGuestDoor::Home)
	{
		if (Step == 0 || Step == 2)
		{
			IGAudio::SpawnOneShotAt(
				this,
				UIGToneSequenceSoundWave::CreateDoorlockCode(this, Step == 2),
				LockAt,
				0.75f,
				1.0f,
				140.0f,
				1300.0f,
				EIGAudioBus::World);
		}
		const FText Caption = Step == 0
			? NSLOCTEXT("IGMissingFloor", "CaptionGuestKeypad", "[밖에서 도어락 번호 누르는 소리]")
			: Step == 1
				? NSLOCTEXT("IGMissingFloor", "CaptionGuestWrongCode", "[번호가 틀렸다는 경고음]")
				: Step == 2
					? NSLOCTEXT("IGMissingFloor", "CaptionGuestKeypadAgain", "[도어락 번호를 다시 누르는 소리]")
					: NSLOCTEXT("IGMissingFloor", "CaptionGuestUnlocked", "[도어락이 풀리는 소리]");
		AIGHorrorHUD::PushAudioCaptionAt(this, Caption, Step == 0 ? 2.0f : Step == 3 ? 1.6f : 1.8f, Outside);
		return;
	}
	// 5층 철문에는 도어락이 없다. 오빠 목소리를 낸 것이 열쇠 꾸러미를 꺼낸다.
	USoundBase* Sound = nullptr;
	float Volume = 0.7f;
	FText Caption;
	switch (Step)
	{
	case 0:
	case 2:
		Sound = UIGToneSequenceSoundWave::CreateKeyRingJingle(this, Step == 2);
		Caption = Step == 0
			? NSLOCTEXT("IGMissingFloor", "CaptionGuestKeyring", "[밖에서 열쇠 꾸러미 짤랑거리는 소리]")
			: NSLOCTEXT("IGMissingFloor", "CaptionGuestKeyAgain", "[다른 열쇠를 꽂는 소리]");
		break;
	case 1:
		Sound = IGAudio::SampleOr(
			TEXT("Lock_Rattle"),
			[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreateLockedRattle(this); });
		Volume = 0.55f;
		Caption = NSLOCTEXT("IGMissingFloor", "CaptionGuestWrongKey", "[맞지 않는 열쇠가 덜컥거리는 소리]");
		break;
	default:
		Sound = IGAudio::SampleOr(
			TEXT("Lock_Open"),
			[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreateSwitchClick(this, true); });
		Volume = 0.75f;
		Caption = NSLOCTEXT("IGMissingFloor", "CaptionGuestKeyTurns", "[자물쇠 돌아가는 소리]");
		break;
	}
	IGAudio::SpawnOneShotAt(this, Sound, LockAt, Volume, 1.0f, 140.0f, 1300.0f, EIGAudioBus::World);
	AIGHorrorHUD::PushAudioCaptionAt(this, Caption, 1.8f, Outside);
}

void AIGNightThreatDirector::SetPeepholeOffered(const bool bOffered)
{
	// 밤2 첫 대면의 문구멍을 빌려 쓴다. 그 비트의 문구멍 장면이 이미 지났을 때만이다.
	// 아니면 그쪽 처리기가 밤2 장면을 다시 튼다.
	if (!bOffered)
	{
		if (AIGMissingFloorEvidence* Hole = Peephole.Get())
		{
			Hole->OnExamined.Remove(PeepholeHandle);
			Hole->SetInteractionEnabled(false);
		}
		Peephole.Reset();
		PeepholeHandle.Reset();
		return;
	}
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !Narrative->HasBeatPlayed(FName(TEXT("Night2.Peephole"))))
	{
		return;
	}
	for (TActorIterator<AIGMissingFloorNightTwoBeatDirector> It(GetWorld()); It; ++It)
	{
		if (AIGMissingFloorEvidence* Hole = It->GetPeephole())
		{
			Peephole = Hole;
			PeepholeHandle = Hole->OnExamined.AddUObject(this, &AIGNightThreatDirector::HandlePeepholeExamined);
			Hole->SetInteractionEnabled(true);
		}
		break;
	}
}

void AIGNightThreatDirector::HandlePeepholeExamined(AIGMissingFloorEvidence* Evidence)
{
	if (GuestStage == EIGGuestStage::Canvassing && !bCanvassLured)
	{
		AIGHorrorHUD::PushThought(
			this, NSLOCTEXT("IGMissingFloor", "YudamGuestPeepholeNeighbor", "아무도 없어. 할머니네 문 앞에도."), 3.0f);
		return;
	}
	if (GuestStage != EIGGuestStage::Knocking && GuestStage != EIGGuestStage::Keypad)
	{
		return;
	}
	AIGHorrorHUD::PushThought(
		this,
		NSLOCTEXT("IGMissingFloor", "YudamGuestPeephole", "복도에 아무도 없어. …목소리는 문 바로 앞에서 났는데."),
		3.4f);
	if (AIGPlayerCharacter* Player = PlayerPawn.Get())
	{
		if (UIGStressComponent* Stress = Player->GetStress())
		{
			Stress->ApplyScare(0.3f);
		}
	}
}

namespace IGNightThreat
{
	/** 종이가 지나가는 문 아래 자리. X는 문 가운데에서 조금 비켜 있다. */
	static FVector GetPaperDoorBottom()
	{
		return FVector(
			AIGPrologueWorldScene::HomeDoorX + AIGPrologueWorldScene::WideDoorLeafWidth * 0.5f + PaperOffsetX,
			AIGPrologueWorldScene::HomeDoorY + DoorHalfThickness,
			AIGPrologueWorldScene::FourthFloorZ);
	}
}

void AIGNightThreatDirector::BeginPaperUnderDoor()
{
	bPaperUnderDoorPlayed = true;
	UWorld* World = GetWorld();
	if (!PaperUnderDoor || !World)
	{
		return;
	}
	using namespace IGNightThreat;
	const FVector DoorBottom = GetPaperDoorBottom();
	// 현관 바닥을 직접 잰다. 문턱이나 바닥 타일이 바뀌어도 종이가 뜨거나 묻히지 않는다.
	PaperUnderDoorFloorZ = DoorBottom.Z;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(IGGuestPaperFloor), false, PlayerPawn.Get());
	if (Guest)
	{
		Params.AddIgnoredActor(Guest);
	}
	const FVector Probe(
		DoorBottom.X,
		DoorBottom.Y + PaperShoveReach[UE_ARRAY_COUNT(PaperShoveReach) - 1] - PaperLengthCm * 0.5f,
		DoorBottom.Z + 40.0f);
	FHitResult Floor;
	if (World->LineTraceSingleByChannel(Floor, Probe, Probe - FVector(0.0f, 0.0f, 80.0f), ECC_Visibility, Params))
	{
		PaperUnderDoorFloorZ = Floor.ImpactPoint.Z;
	}
	PaperUnderDoorElapsed = 0.0f;
	PaperUnderDoorShoves = 0;
	// 전단 메시는 인쇄면이 -Y, 글자 위쪽이 +Z다. 옆으로 90도 눕혀 인쇄면을 위로 하고,
	// 반 바퀴 돌려 글자 위쪽이 문을 향하게 한다. 방 안에서 내려다보면 바로 읽힌다.
	PaperUnderDoor->SetWorldRotation(bPaperUnderDoorIsCube
		? FRotator(0.0f, PaperYawDegrees, 0.0f)
		: FRotator(0.0f, 180.0f + PaperYawDegrees, 90.0f));
	PaperUnderDoor->SetVisibility(true);
	UpdatePaperUnderDoor(0.0f);
	AIGHorrorHUD::PushAudioCaptionAt(
		this,
		NSLOCTEXT("IGMissingFloor", "CaptionGuestPaper", "[문 밑으로 종이를 밀어 넣는 소리]"),
		2.2f,
		DoorBottom + FVector(0.0f, 0.0f, 10.0f));
}

void AIGNightThreatDirector::UpdatePaperUnderDoor(const float DeltaSeconds)
{
	if (!PaperUnderDoor || PaperUnderDoorElapsed < 0.0f)
	{
		return;
	}
	using namespace IGNightThreat;
	PaperUnderDoorElapsed += DeltaSeconds;
	const FVector DoorBottom = GetPaperDoorBottom();
	// 한 번 밀 때마다 0.2초 들어오고 멎는다. 손가락으로 밀어 넣는 박자다.
	float Reach = PaperStartReach;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(PaperShoveTimes); ++Index)
	{
		const float Since = PaperUnderDoorElapsed - PaperShoveTimes[Index];
		if (Since < 0.0f)
		{
			break;
		}
		if (Index >= PaperUnderDoorShoves)
		{
			PaperUnderDoorShoves = Index + 1;
			// 미는 손마다 종이가 문턱에 쓸린다.
			IGAudio::SpawnOneShotAt(
				this,
				IGAudio::SampleVariantOr(
					TEXT("Paper_Turn"), 2, static_cast<uint32>(GuestNight * 31 + Index),
					[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreatePickupRustle(this); }),
				DoorBottom + FVector(0.0f, 0.0f, 4.0f),
				0.5f,
				FMath::FRandRange(0.9f, 1.08f),
				80.0f,
				800.0f,
				EIGAudioBus::World);
		}
		const float From = Index == 0 ? PaperStartReach : PaperShoveReach[Index - 1];
		Reach = FMath::Lerp(From, PaperShoveReach[Index], FMath::Clamp(Since / PaperShoveSeconds, 0.0f, 1.0f));
	}
	// 종이 가운데는 앞 가장자리에서 길이의 절반 뒤다. 바닥에서 두께의 절반보다 조금 띄운다.
	PaperUnderDoor->SetWorldLocation(FVector(
		DoorBottom.X,
		DoorBottom.Y + Reach - PaperLengthCm * 0.5f,
		PaperUnderDoorFloorZ + (bPaperUnderDoorIsCube ? 0.12f : 0.06f)));
	const int32 LastShove = static_cast<int32>(UE_ARRAY_COUNT(PaperShoveTimes)) - 1;
	if (PaperUnderDoorElapsed >= PaperShoveTimes[LastShove] + PaperShoveSeconds)
	{
		PaperUnderDoorElapsed = -1.0f;
	}
}

void AIGNightThreatDirector::DropGuestPaper(const FVector& BodyLocation)
{
	UWorld* World = GetWorld();
	if (!World || !PaperUnderDoor || FallenPaperCount >= IGNightThreat::MaxFallenPapers)
	{
		return;
	}
	UStaticMeshComponent* Sheet = FallenPapers.IsValidIndex(FallenPaperCount)
		? FallenPapers[FallenPaperCount].Get()
		: nullptr;
	if (!Sheet)
	{
		// 문 밑으로 밀어 넣은 것과 같은 종이를 쓴다.
		Sheet = NewObject<UStaticMeshComponent>(
			this, *FString::Printf(TEXT("GuestFallenPaper_%d"), FallenPaperCount));
		Sheet->SetMobility(EComponentMobility::Movable);
		Sheet->SetStaticMesh(PaperUnderDoor->GetStaticMesh());
		if (bPaperUnderDoorIsCube)
		{
			Sheet->SetMaterial(0, PaperUnderDoor->GetMaterial(0));
			Sheet->SetRelativeScale3D(PaperUnderDoor->GetRelativeScale3D());
		}
		Sheet->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Sheet->SetGenerateOverlapEvents(false);
		Sheet->SetCanEverAffectNavigation(false);
		Sheet->SetCastShadow(false);
		Sheet->RegisterComponent();
		if (FallenPapers.IsValidIndex(FallenPaperCount))
		{
			FallenPapers[FallenPaperCount] = Sheet;
		}
		else
		{
			FallenPapers.Add(Sheet);
		}
	}
	++FallenPaperCount;
	// 몸 언저리에 아무렇게나 떨어진다. 침대나 상 위에 걸리면 거기 얹힌다.
	const FVector Around = BodyLocation + FVector(
		FMath::FRandRange(-IGNightThreat::FallenPaperSpread, IGNightThreat::FallenPaperSpread),
		FMath::FRandRange(-IGNightThreat::FallenPaperSpread, IGNightThreat::FallenPaperSpread),
		0.0f);
	float RestZ = BodyLocation.Z;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(IGGuestFallenPaper), false, PlayerPawn.Get());
	if (Guest)
	{
		Params.AddIgnoredActor(Guest);
	}
	FHitResult Rest;
	const FVector Top = Around + FVector(0.0f, 0.0f, 90.0f);
	if (World->LineTraceSingleByChannel(Rest, Top, Top - FVector(0.0f, 0.0f, 140.0f), ECC_Visibility, Params))
	{
		RestZ = Rest.ImpactPoint.Z;
	}
	const float Yaw = FMath::FRandRange(0.0f, 360.0f);
	Sheet->SetWorldLocationAndRotation(
		FVector(Around.X, Around.Y, RestZ + (bPaperUnderDoorIsCube ? 0.12f : 0.06f)),
		bPaperUnderDoorIsCube ? FRotator(0.0f, Yaw, 0.0f) : FRotator(0.0f, Yaw, 90.0f));
	Sheet->SetVisibility(true);
}

void AIGNightThreatDirector::HideGuestPapers()
{
	PaperUnderDoorElapsed = -1.0f;
	if (PaperUnderDoor && PaperUnderDoor->IsVisible())
	{
		PaperUnderDoor->SetVisibility(false);
	}
	if (FallenPaperCount > 0)
	{
		for (UStaticMeshComponent* Sheet : FallenPapers)
		{
			if (Sheet)
			{
				Sheet->SetVisibility(false);
			}
		}
		FallenPaperCount = 0;
	}
}

void AIGNightThreatDirector::RegisterPlayerDoorKnock(const AActor* KnockedActor)
{
	const UWorld* World = GetWorld();
	if (!World || GuestStage != EIGGuestStage::Knocking || !KnockedActor || KnockedActor != GetGuestDoorActor())
	{
		return;
	}
	// 오빠의 노크: 둘(0.18~0.65초 간격), 쉬고(0.68~1.8초), 하나. 위층 사람이 알아듣는
	// 박자와 같다.
	const double Now = World->GetTimeSeconds();
	PlayerDoorKnockTimes.Add(Now);
	while (PlayerDoorKnockTimes.Num() > 3)
	{
		PlayerDoorKnockTimes.RemoveAt(0);
	}
	if (PlayerDoorKnockTimes.Num() < 3)
	{
		return;
	}
	const double Pair = PlayerDoorKnockTimes[1] - PlayerDoorKnockTimes[0];
	const double Rest = PlayerDoorKnockTimes[2] - PlayerDoorKnockTimes[1];
	if (Pair >= AIGListenerEntity::AnswerPairMinSeconds && Pair <= AIGListenerEntity::AnswerPairMaxSeconds
		&& Rest >= AIGListenerEntity::AnswerRestMinSeconds && Rest <= AIGListenerEntity::AnswerRestMaxSeconds)
	{
		bGuestAnswered = true;
	}
}

void AIGNightThreatDirector::OpenDoorForGuest()
{
	AIGSwingDoor* Door = GetGuestDoorActor();
	AIGPlayerCharacter* Player = PlayerPawn.Get();
	if (!Door || !Guest || !Player)
	{
		EndGuest(false);
		return;
	}
	// 소리 없이 연다. 문 소리가 버스에 나가면 위층 사람이 그리로 온다. 몸은 문짝이 쓸고 가지 않는
	// 자리에서 집 안을 보고 섰다가, 문이 다 열린 뒤에 들어온다(UpdateGuest). 두 문 모두 안쪽이 +Y다.
	Door->BeginScriptedSwingWithLoudness(true, 0.0f, 1.3f);
	const FVector Wait = GetGuestDoorWait();
	Guest->Manifest(Wait, (GetGuestRoomCenter() - Wait).Rotation().Yaw, IGNightThreat::GuestGrowth);
	GuestStage = EIGGuestStage::Inside;
	GuestElapsed = 0.0f;
	bPlayerHiddenWhenOpened = Player->IsConcealedInHidingSpot();
	bGuestPlayerWasConcealed = bPlayerHiddenWhenOpened;
	bGuestSawHide = false;
	GuestLastVisiblePlayer = Player->GetActorLocation();
	if (UIGStressComponent* Stress = Player->GetStress())
	{
		Stress->ApplyScare(0.6f);
	}
}

void AIGNightThreatDirector::BeginGuestCapture()
{
	AIGPlayerCharacter* Player = PlayerPawn.Get();
	const UWorld* World = GetWorld();
	if (bGuestCapturing || !Player || !World)
	{
		return;
	}
	bGuestCapturing = true;
	GuestCaptureSeconds = World->GetTimeSeconds();
	if (!IsCaptureAllowed())
	{
		// 추격 없음. 코앞까지 와서 1.4초 서 있다가 흩어진다. 침대로 가지 않는다.
		if (UIGStressComponent* Stress = Player->GetStress())
		{
			Stress->ApplyScare(0.6f);
		}
		Player->PlayScareKick(1.3f);
		return;
	}
	AIGNightLoopDirector* Loop = NightLoop.Get();
	if (!Loop)
	{
		return;
	}
	if (Guest && Guest->IsManifested())
	{
		Player->SetCaptureLookTarget(
			Guest, Guest->GetChestLocation() - Guest->GetActorLocation() + FVector(0.0f, 0.0f, 30.0f));
	}
	// 열린 문으로 바람이 든다. 몸에서 떨어져 나온 종이가 현관 안으로 날린다.
	const FVector Doorway = GetDoorThreshold() + FVector(0.0f, 0.0f, 60.0f);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		IGAudio::SpawnOneShotAt(
			this,
			IGAudio::SampleVariantOr(
				TEXT("Paper_Turn"), 2, static_cast<uint32>(GuestNight * 13 + Index),
				[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreatePickupRustle(this); }),
			Doorway + FVector(0.0f, 30.0f * Index, 20.0f * Index),
			0.55f,
			FMath::FRandRange(0.92f, 1.1f),
			100.0f,
			900.0f,
			EIGAudioBus::World);
	}
	AIGHorrorHUD::PushAudioCaptionAt(
		this,
		NSLOCTEXT("IGMissingFloor", "CaptionGuestPapersBlown", "종이 여러 장이 날리는 소리"),
		1.6f,
		Doorway);
	GetWorldTimerManager().SetTimer(
		GuestSlamTimer, this, &AIGNightThreatDirector::SlamGuestDoor, IGNightThreat::GuestCaptureCutSeconds, false);
	const FTransform Wake = GetGuestWakeTransform();
	Loop->RequestExternalCapture(Player, EIGCaptureKind::Guest, &Wake);
}

void AIGNightThreatDirector::SpeakGuestBehind()
{
	AIGPlayerCharacter* Player = PlayerPawn.Get();
	if (!Player)
	{
		return;
	}
	// 현관 바닥에서 정신이 들 때, 문을 보고 있는 유담의 등 뒤, 집 안에서 그 밤의
	// 목소리가 말을 맺는다. 문밖에 있던 목소리다.
	FText Line;
	switch (GuestNight)
	{
	case 2:
		Line = NSLOCTEXT("IGMissingFloor", "GuestN2Behind", "언니, 지갑 여기 둘게요.");
		break;
	case 3:
		Line = NSLOCTEXT("IGMissingFloor", "GuestN3Behind", "서명 받았습니다.");
		break;
	default:
		Line = NSLOCTEXT("IGMissingFloor", "GuestN4Behind", "유담아. 나 왔어.");
		break;
	}
	const FText Speaker = GuestDoor == EIGGuestDoor::Annex
		? NSLOCTEXT("IGMissingFloor", "GuestSpeakerRoom", "방 안")
		: NSLOCTEXT("IGMissingFloor", "GuestSpeakerHome", "집 안");
	// 녹음이 있으면 그 목소리가 유담의 등 뒤에서 난다. 줄이 화면에 오를 때 유담이 보는 쪽의 뒤다.
	// 넷째 밤의 오빠 목소리는 녹음하지 않는다. 죽은 사람의 말은 노크로만 온다(설정집 §3).
	const bool bMayVoice = GuestNight < 4;
	const bool bVoiced = bMayVoice && IGVoice::Find(IGVoice::LineIdOf(Line)) != nullptr;
	if (bMayVoice)
	{
		const TWeakObjectPtr<AIGPlayerCharacter> WeakPlayer(Player);
		IGVoice::Say(
			this,
			Speaker,
			Line,
			FIGDialogueScope(),
			[WeakPlayer]() -> FVector
			{
				const AIGPlayerCharacter* Listener = WeakPlayer.Get();
				return Listener
					? Listener->GetPawnViewLocation() - Listener->GetControlRotation().Vector().GetSafeNormal2D() * 160.0f
					: FVector::ZeroVector;
			},
			IGVoice::ESource::Person,
			EIGDialogueChannel::Conversation,
			2.6f);
	}
	else
	{
		AIGHorrorHUD::PushDialogue(this, Speaker, Line, EIGDialogueChannel::Conversation, 2.6f, EIGDialoguePriority::Story);
	}
	if (bVoiced)
	{
		return;
	}
	const FVector Behind = Player->GetPawnViewLocation()
		- Player->GetControlRotation().Vector().GetSafeNormal2D() * 160.0f;
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateDoorMurmur(this),
		Behind,
		0.5f,
		IGNightThreat::MurmurPitchByNight[FMath::Clamp(GuestNight, 0, 4)],
		120.0f,
		900.0f,
		EIGAudioBus::World);
}

void AIGNightThreatDirector::SlamGuestDoor()
{
	AIGSwingDoor* Door = GetGuestDoorActor();
	if (!Door)
	{
		return;
	}
	if (Guest && Guest->IsManifested())
	{
		Guest->Vanish();
	}
	if (Door->IsOpen())
	{
		// 끊기는 순간 문이 쾅 닫힌다. 유담은 이미 안쪽이다.
		Door->BeginScriptedSwingWithLoudness(false, 0.42f, 0.22f, false);
	}
	AIGHorrorHUD::PushAudioCaptionAt(
		this,
		GuestDoor == EIGGuestDoor::Annex
			? NSLOCTEXT("IGMissingFloor", "CaptionGuestAnnexSlam", "철문이 쾅 닫히는 소리")
			: NSLOCTEXT("IGMissingFloor", "CaptionGuestHomeSlam", "현관문이 쾅 닫히는 소리"),
		2.0f,
		GetDoorOutside());
}

FTransform AIGNightThreatDirector::GetGuestWakeTransform() const
{
	if (const AIGSwingDoor* Gate = AnnexDoor.Get(); Gate && GuestDoor == EIGGuestDoor::Annex)
	{
		// 철문에서 80cm 안쪽, 문을 보고. 문 액터의 +X가 옥상(바깥) 쪽이다.
		return FTransform(
			FRotator(0.0f, Gate->GetActorRotation().Yaw, 0.0f),
			IGNightThreat::AnnexDoorPoint(*Gate, -80.0f, 100.0f));
	}
	return AIGNightLoopDirector::GetHomeEntryWake();
}

AIGDoorLatch* AIGNightThreatDirector::FindLatchFor(const AIGSwingDoor* Door) const
{
	if (!Door)
	{
		return nullptr;
	}
	for (TActorIterator<AIGDoorLatch> It(GetWorld()); It; ++It)
	{
		if (It->GetDoor() == Door)
		{
			return *It;
		}
	}
	return nullptr;
}

void AIGNightThreatDirector::HandleCaptureSettled(const EIGCaptureKind Kind, const FVector& CaptureSpot)
{
	if (Kind == EIGCaptureKind::Eoduksini)
	{
		// 화면이 덮였다. 유담은 다른 자리로 옮겨졌으니 소리 없이 거둔다.
		DismissEoduksini(true);
		return;
	}
	if (Kind != EIGCaptureKind::Guest || !bGuestCapturing)
	{
		return;
	}
	AIGSwingDoor* Door = GetGuestDoorActor();
	const bool bAnnex = GuestDoor == EIGGuestDoor::Annex;
	// 걸쇠가 뜯겨 나갔다. 새벽까지 걸리지 않는다. 다음에 열쇠나 도어락이 풀리면 문은
	// 한 뼘에서 서지 않고 다 열린다.
	if (AIGDoorLatch* Latch = FindLatchFor(Door))
	{
		Latch->SetBroken(true);
	}
	// 현관 바닥에 종이가 흩어져 있다. 날려 들어온 것이다.
	const FVector Entry = GetGuestWakeTransform().GetLocation();
	for (int32 Index = 0; Index < IGNightThreat::MaxFallenPapers; ++Index)
	{
		DropGuestPaper(FVector(Entry.X, Entry.Y, Entry.Z - 90.0f));
	}
	// 들어와 본 집이다. 그 밤 안에 한 번 더 온다. 그렇게 다시 와서 또 잡았으면 그 밤에는 더
	// 오지 않는다.
	if (const AIGNightPhaseDirector* Phase = NightPhase.Get(); Phase && !bGuestReturnVisit)
	{
		bGuestReturnOwed = true;
		GuestReturnNight = GuestNight;
		GuestReturnAtHourSeconds = Phase->GetHourElapsedSeconds() + IGNightThreat::GuestReturnDelaySeconds;
	}
	EndGuest(false);
	// 몸을 일으키는 사이에 들린다. 잡히는 동안에는 자막이 멈춰 있어서 그때 말하면 깬
	// 뒤에야 글이 떴다.
	GetWorldTimerManager().SetTimer(
		GuestBehindTimer, this, &AIGNightThreatDirector::SpeakGuestBehind, 1.1f, false);
	const FText Thought = bAnnex
		? NSLOCTEXT("IGMissingFloor", "YudamGuestBoltBent", "빗장이 휘었네. 이제 안 걸려.")
		: NSLOCTEXT("IGMissingFloor", "YudamGuestLatchTorn", "걸쇠가 뜯겨 나갔네. 또 오면 욕실 문이라도 잠그자.");
	// 새벽이 먼저 와서 걸쇠를 고쳐 놓았으면 뜯겼다는 말은 틀린다. 그 밤 안에서만 말한다.
	TFunction<bool()> SameScene = AIGHorrorHUD::MakeSceneGuard(this);
	GetWorldTimerManager().SetTimer(
		GuestWakeThoughtTimer,
		FTimerDelegate::CreateWeakLambda(this, [this, Thought, SameScene]()
		{
			if (SameScene())
			{
				AIGHorrorHUD::PushThought(this, Thought, 3.0f);
			}
		}),
		4.2f,
		false);
}

void AIGNightThreatDirector::HandleHourActiveChanged(const bool bActive)
{
	// 시간이 끝날 때도, 새로 열릴 때도 그 밤의 손님 사정과 망가진 걸쇠를 되돌린다. 결말 C에서
	// 다시 하는 밤은 꺼진다는 방송 없이 곧바로 다시 켜지고(RestartTheHour), Update도 꺼진
	// 시간을 못 본다. 꺼질 때만 되돌리면 다시 하는 밤에는 망치질 사이의 부름이 오지 않았다.
	bGuestReturnOwed = false;
	bGuestReturnVisit = false;
	bGuestStartDeferred = false;
	bHammerCallUsed = false;
	bQuietAutosavePending = false;
	for (AIGSwingDoor* Door : {HomeDoor.Get(), AnnexDoor.Get()})
	{
		if (AIGDoorLatch* Latch = FindLatchFor(Door))
		{
			Latch->SetBroken(false);
		}
	}
}

void AIGNightThreatDirector::EndGuest(const bool bCloseDoor)
{
	if (Guest && Guest->IsManifested())
	{
		Guest->Vanish();
	}
	if (AIGSwingDoor* Door = GetGuestDoorActor(); bCloseDoor && Door && Door->IsOpen())
	{
		Door->BeginScriptedSwingWithLoudness(false, 0.0f, 1.3f);
	}
	GuestStage = EIGGuestStage::Spent;
	bGuestCapturing = false;
	GuestCaptureSeconds = -1.0;
	bHammerCall = false;
	SetPeepholeOffered(false);
}

void AIGNightThreatDirector::UpdateCanvass(AIGPlayerCharacter& Player)
{
	using namespace IGNightThreat;
	AIGSwingDoor* Door = HomeDoor.Get();
	AIGShadowFigure* Body = Guest.Get();
	if (!Door || !Body)
	{
		EndGuest(false);
		return;
	}
	if (bCanvassLured)
	{
		const FVector Threshold = GetDoorThreshold();
		const FVector BodyLocation = Body->GetActorLocation();
		// 닫기 시작했으면 막힌 것이다. 끝까지 닫히기를 기다리면 도는 문짝을 지나 들어왔다.
		if (!Door->IsOpen())
		{
			// 오는 사이 문을 닫았다. 몸은 문 너머로 사라지고, 이제 이 문을 두드린다.
			Body->Vanish();
			bCanvassLured = false;
			GuestStage = EIGGuestStage::Knocking;
			GuestElapsed = 0.0f;
			GuestStep = 0;
			return;
		}
		if (FVector::Dist2D(BodyLocation, Threshold) <= LureArriveDistance)
		{
			// 열린 문 앞에 왔다. 들어와서 찾는다.
			bCanvassLured = false;
			GuestStage = EIGGuestStage::Inside;
			GuestElapsed = 0.0f;
			GuestStep = 9;
			bPlayerHiddenWhenOpened = Player.IsConcealedInHidingSpot();
			bGuestPlayerWasConcealed = bPlayerHiddenWhenOpened;
			bGuestSawHide = false;
			GuestLastVisiblePlayer = Player.GetActorLocation();
			if (UIGStressComponent* Stress = Player.GetStress())
			{
				Stress->ApplyScare(0.6f);
			}
			return;
		}
		const UWorld* World = GetWorld();
		if (World && World->GetTimeSeconds() - CanvassLureStartSeconds < LureTurnSeconds)
		{
			Body->SetTargetYaw((Threshold - BodyLocation).Rotation().Yaw);
			return;
		}
		Body->SetTargetLocation(Threshold, PursueSpeed);
		return;
	}
	if (Door->IsOpen())
	{
		// 옆집을 두드리는 사이 문을 열었다. 그 문 앞에 서 있던 몸이 이쪽으로 돌아선다. 문면에서 50 cm 남짓
		// 떨어져 선다. 28 cm에 세웠을 때는 403호 쪽을 보는 몸의 늘어진 오른팔이 문짝 속에 들었다.
		bCanvassLured = true;
		CanvassLureStartSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
		const FVector From = GetNeighborDoorOutside(CanvassStop);
		Body->Manifest(FVector(From.X, From.Y - 40.0f, AIGPrologueWorldScene::FourthFloorZ), 0.0f, GuestGrowth);
		IGAudio::SpawnOneShotAt(
			this,
			IGAudio::SampleOr(TEXT("Stinger_CloseCall"),
				[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreateCloseCallStinger(this); }),
			Body->GetChestLocation(),
			0.8f,
			1.0f,
			200.0f,
			2000.0f,
			EIGAudioBus::Entity);
		if (UIGStressComponent* Stress = Player.GetStress())
		{
			Stress->ApplyScare(0.5f);
		}
		Player.PlayScareKick(1.2f);
		return;
	}
	if (GuestStep == 0)
	{
		++GuestStep;
		CanvassStop = 0;
		GuestKnock(3, 0.55f);
	}
	else if (GuestStep == 1 && GuestElapsed >= CanvassLineAt)
	{
		++GuestStep;
		GuestSpeakAtNeighbor();
	}
	else if (GuestStep == 2 && GuestElapsed >= CanvassThoughtAt)
	{
		++GuestStep;
		ThinkOnce(
			TEXT("Threat.Guest.Neighbor.N3"),
			NSLOCTEXT("IGMissingFloor", "YudamGuestNeighbor", "403호라니. 난 여기 있는데."));
	}
	else if (GuestStep == 3 && GuestElapsed >= CanvassNextDoorAt)
	{
		// 402호는 빈집이다. 두드리기만 하고 말은 없다.
		++GuestStep;
		CanvassStop = 1;
		GuestKnock(3, 0.5f);
	}
	else if (GuestStep == 4 && GuestElapsed >= CanvassArriveAt)
	{
		// 이제 403호다.
		GuestStage = EIGGuestStage::Knocking;
		GuestElapsed = 0.0f;
		GuestStep = 0;
	}
}

void AIGNightThreatDirector::UpdateAtOpenDoor(AIGPlayerCharacter& Player)
{
	using namespace IGNightThreat;
	AIGSwingDoor* Door = GetGuestDoorActor();
	AIGShadowFigure* Body = Guest.Get();
	if (!Door || !Body)
	{
		EndGuest(false);
		return;
	}
	if (Door->IsFullyClosed())
	{
		// 유담이 문을 닫았다. 문 너머에서 다시 두드리고, 열쇠를 꺼낸다.
		Body->Vanish();
		GuestStage = EIGGuestStage::Knocking;
		GuestStep = 2;
		GuestElapsed = KnockTwoAt - 1.2f;
		return;
	}
	const FVector BodyLocation = Body->GetActorLocation();
	const FVector PlayerFloor(Player.GetActorLocation().X, Player.GetActorLocation().Y, BodyLocation.Z);
	Body->SetTargetYaw((PlayerFloor - BodyLocation).Rotation().Yaw);
	if (FVector::Dist2D(PlayerFloor, BodyLocation) <= OpenDoorReach)
	{
		BeginGuestCapture();
		return;
	}
	if (GuestStep == 0)
	{
		++GuestStep;
		GuestKnock(2, 0.45f);
	}
	else if (GuestStep == 1 && GuestElapsed >= OpenDoorLineAt)
	{
		++GuestStep;
		GuestSpeak(0);
		// 오빠 목소리를 낼 때만 박자로 알아챈다. 둘째 밤 문간에 선 것은 나린의 목소리다.
		if (GuestNight == 4)
		{
			ThinkOnce(
				TEXT("Threat.Guest.Tell.N4"),
				NSLOCTEXT("IGMissingFloor", "YudamGuestTellBrother", "…오빠는 늘 둘, 하나로 두드렸는데."),
				1.0f);
		}
	}
	else if (GuestStep == 2 && GuestElapsed >= OpenDoorStepInAt)
	{
		// 닫지 않았다. 문간을 넘어 들어온다.
		GuestStage = EIGGuestStage::Inside;
		GuestElapsed = 0.0f;
		GuestStep = 9;
		bPlayerHiddenWhenOpened = Player.IsConcealedInHidingSpot();
		bGuestPlayerWasConcealed = bPlayerHiddenWhenOpened;
		bGuestSawHide = false;
		GuestLastVisiblePlayer = Player.GetActorLocation();
		if (UIGStressComponent* Stress = Player.GetStress())
		{
			Stress->ApplyScare(0.6f);
		}
	}
}

void AIGNightThreatDirector::UpdateGuest(const float DeltaSeconds)
{
	AIGPlayerCharacter* Player = PlayerPawn.Get();
	const UWorld* World = GetWorld();
	if (!Player || !HomeDoor.IsValid() || !World)
	{
		return;
	}
	HomeDwellSeconds = IsPlayerInHome() ? HomeDwellSeconds + DeltaSeconds : 0.0f;
	// 걸쇠는 손님보다 먼저 눈에 들어와야 한다. 문을 닫고 집 안에 있는 첫 밤에 한 번 알아챈다.
	// 손님은 문이 닫힌 채 25초를 머물러야 오니, 이 말은 늘 그보다 먼저다.
	if (HomeDwellSeconds >= IGNightThreat::LatchHintDwellSeconds)
	{
		const AIGSwingDoor* Door = HomeDoor.Get();
		const AIGDoorLatch* Latch = FindLatchFor(HomeDoor.Get());
		if (Door && Latch && !Latch->IsBroken() && Door->IsFullyClosed() && !Door->IsLatched())
		{
			ThinkOnce(
				TEXT("Home.LatchHint"),
				NSLOCTEXT("IGMissingFloor", "YudamLatchHint", "현관에 걸쇠도 있네. 걸어 두면 밖에서는 못 열겠지."));
		}
	}
	// 5층에 있는 시간은 철문이 열려 있어도 잰다. 열려 있으면 문간에 선다.
	AnnexDwellSeconds = IsPlayerInAnnex() ? AnnexDwellSeconds + DeltaSeconds : 0.0f;

	if (GuestStage == EIGGuestStage::Idle || GuestStage == EIGGuestStage::Spent)
	{
		// 밤이 바뀌면 다시 올 수 있다. 한 밤에 한 번은 서사 기록이 막는다. 잡혀서 한 번 더 오기로
		// 했거나 미룬 방문이 있으면 같은 밤에도 다시 본다. 예전에는 Spent가 밤이 바뀔 때만 풀려서
		// 잡힌 뒤 다시 오는 방문이 한 번도 오지 않았다.
		if (GuestStage == EIGGuestStage::Spent)
		{
			const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
			const int32 Night = Narrative ? Narrative->GetNightIndex() : GuestNight;
			if (Night != GuestNight)
			{
				bGuestStartDeferred = false;
				GuestStage = EIGGuestStage::Idle;
			}
			else if ((bGuestReturnOwed && GuestReturnNight == Night) || bGuestStartDeferred)
			{
				GuestStage = EIGGuestStage::Idle;
			}
		}
		EIGGuestDoor VisitDoor = EIGGuestDoor::Home;
		if (GuestStage == EIGGuestStage::Idle && CanStartGuest(VisitDoor))
		{
			StartGuest(VisitDoor);
		}
		return;
	}
	AIGSwingDoor* Door = GetGuestDoorActor();
	if (!Door)
	{
		EndGuest(false);
		return;
	}

	if (bGuestCapturing)
	{
		// 잡는 중이면 문은 끊길 때 닫히고(SlamGuestDoor) 정리는 깨어날 때 한다
		// (HandleCaptureSettled). 잡지 않는 난이도는 1.4초 서 있다가 물러간다. 6초는
		// 알림이 끊겼을 때의 그물이다.
		const double Since = World->GetTimeSeconds() - GuestCaptureSeconds;
		if ((!IsCaptureAllowed() && Since > 1.4) || Since > 6.0)
		{
			EndGuest(true);
		}
		return;
	}
	// 위층 사람이 끼어들었거나 유담이 잡혔다. 물러간다. 망치질 사이의 부름은 그 장면의 기준을 쓴다.
	if (bHammerCall ? !CanRunHammerCall() : !IsQuietWindow())
	{
		EndGuest(true);
		return;
	}

	GuestElapsed += DeltaSeconds;
	// 대답하지 않으면 두 번째 말 뒤에 403호 문 밑으로 종이가 들어온다.
	if (GuestDoor == EIGGuestDoor::Home && GuestStage == EIGGuestStage::Knocking && !bGuestAnswered
		&& !bPaperUnderDoorPlayed && GuestElapsed >= IGNightThreat::PaperSlideAt)
	{
		BeginPaperUnderDoor();
	}
	using namespace IGNightThreat;
	switch (GuestStage)
	{
	case EIGGuestStage::Canvassing:
		UpdateCanvass(*Player);
		break;

	case EIGGuestStage::AtOpenDoor:
		UpdateAtOpenDoor(*Player);
		break;

	case EIGGuestStage::Knocking:
	case EIGGuestStage::Keypad:
	{
		// 두드리는 동안 문을 열면 바로 거기 서 있다. 두드리기 시작한 바로 그때 열린 문은
		// 마침 열고 있던 문이라 아직 오지 않은 것으로 친다.
		if (Door->IsOpen() && Guest)
		{
			if (GuestStage == EIGGuestStage::Knocking && GuestElapsed < GuestDoorOpenGraceSeconds)
			{
				bGuestStartDeferred = true;
				EndGuest(false);
				return;
			}
			// 403호 문은 유담이 미는 대로 복도 쪽으로 돈다. 몸은 문짝이 쓸고 가지 않는 자리에서 유담을 본다.
			const FVector Wait = GetGuestDoorWait();
			const FVector PlayerAt = Player->GetActorLocation();
			Guest->Manifest(Wait, (FVector(PlayerAt.X, PlayerAt.Y, Wait.Z) - Wait).Rotation().Yaw, GuestGrowth);
			IGAudio::SpawnOneShotAt(
				this,
				IGAudio::SampleOr(TEXT("Stinger_CloseCall"),
					[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreateCloseCallStinger(this); }),
				GetDoorOutside(),
				0.9f,
				1.0f,
				200.0f,
				2000.0f,
				EIGAudioBus::Entity);
			BeginGuestCapture();
			return;
		}
		if (GuestStage == EIGGuestStage::Knocking && bGuestAnswered)
		{
			// 오빠의 노크로 대답했다. 두 번만 따라 치고 조용해진다. 마지막 하나는 모른다.
			GuestKnock(2, 0.7f);
			ThinkOnce(
				*FString::Printf(TEXT("Threat.Guest.Answered.N%d"), GuestNight),
				NSLOCTEXT("IGMissingFloor", "YudamGuestAnswered", "두 번만 두드리고… 조용해졌어."),
				2.4f);
			EndGuest(false);
			return;
		}
		if (GuestStep == 0 && GuestElapsed >= KnockOneAt)
		{
			++GuestStep;
			GuestKnock(3, 0.6f);
		}
		else if (GuestStep == 1 && GuestElapsed >= LineOneAt)
		{
			++GuestStep;
			GuestSpeak(0);
			// 진짜 사람은 아니라는 표시. 밤4에는 오빠의 노크로, 그 밖에는 문 밑의 빛으로 안다.
			// 밤에는 계단 쪽 등 하나만 살아 있고 그 빛이 403호 문 앞까지 닿는다. 사람이 서
			// 있으면 그 빛이 발에 끊긴다.
			if (GuestNight == 4)
			{
				ThinkOnce(
					TEXT("Threat.Guest.Tell.N4"),
					NSLOCTEXT("IGMissingFloor", "YudamGuestTellBrother", "…오빠는 늘 둘, 하나로 두드렸는데."),
					1.0f);
			}
			else if (GuestDoor == EIGGuestDoor::Home
				&& FVector::Dist2D(Player->GetActorLocation(), GetDoorOutside()) < 260.0f)
			{
				AIGHorrorHUD::PushThought(
					this,
					NSLOCTEXT("IGMissingFloor", "YudamGuestTellFeet", "문 밑으로 새는 불빛에 발 그림자가 없어."),
					3.2f);
			}
		}
		else if (GuestStep == 2 && GuestElapsed >= KnockTwoAt)
		{
			++GuestStep;
			GuestKnock(3, 0.85f);
		}
		else if (GuestStep == 3 && GuestElapsed >= LineTwoAt)
		{
			++GuestStep;
			GuestSpeak(1);
		}
		else if (GuestStep == 4 && GuestElapsed >= KeypadAt)
		{
			++GuestStep;
			GuestStage = EIGGuestStage::Keypad;
			PlayGuestLockStep(0);
			if (UIGStressComponent* Stress = Player->GetStress())
			{
				Stress->ApplyScare(0.4f);
			}
		}
		else if (GuestStep == 5 && GuestElapsed >= WrongCodeAt)
		{
			++GuestStep;
			PlayGuestLockStep(1);
		}
		else if (GuestStep == 6 && GuestElapsed >= KeypadAgainAt)
		{
			++GuestStep;
			PlayGuestLockStep(2);
		}
		else if (GuestStep == 7 && GuestElapsed >= UnlockedAt)
		{
			++GuestStep;
			PlayGuestLockStep(3);
		}
		else if (GuestStep == 8 && GuestElapsed >= DoorAt)
		{
			++GuestStep;
			if (Door->IsLatched())
			{
				// 걸쇠가 문을 한 뼘에서 잡는다. 두 번 덜컥거린다.
				GuestStage = EIGGuestStage::CaughtOnLatch;
				GuestElapsed = 0.0f;
				for (int32 Rattle = 0; Rattle < 2; ++Rattle)
				{
					FTimerHandle RattleTimer;
					GetWorldTimerManager().SetTimer(
						RattleTimer,
						FTimerDelegate::CreateWeakLambda(this, [this]()
						{
							IGAudio::SpawnOneShotAt(
								this,
								IGAudio::SampleOr(TEXT("Lock_Rattle"),
									[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreateLockedRattle(this); }),
								GetDoorOutside(),
								0.9f,
								FMath::FRandRange(0.94f, 1.04f),
								160.0f,
								1400.0f,
								EIGAudioBus::World);
						}),
						0.05f + 0.55f * Rattle,
						false);
				}
				AIGHorrorHUD::PushAudioCaptionAt(
					this,
					GuestDoor == EIGGuestDoor::Annex
						? NSLOCTEXT("IGMissingFloor", "CaptionGuestBolt", "[빗장에 걸려 문이 덜컹거린다]")
						: NSLOCTEXT("IGMissingFloor", "CaptionGuestLatch", "[걸쇠에 문이 걸려 덜컥거린다]"),
					2.2f,
					GetDoorOutside());
				if (UIGStressComponent* Stress = Player->GetStress())
				{
					Stress->ApplyScare(0.45f);
				}
				Player->PlayScareKick(1.6f);
			}
			else
			{
				OpenDoorForGuest();
			}
		}
		break;
	}

	case EIGGuestStage::CaughtOnLatch:
		if (GuestStep == 9 && GuestElapsed >= LatchLineDelay)
		{
			++GuestStep;
			GuestSpeak(2);
		}
		else if (GuestStep == 10 && GuestElapsed >= LatchLeaveDelay)
		{
			ThinkOnce(
				*FString::Printf(TEXT("Threat.Guest.Left.N%d"), GuestNight),
				NSLOCTEXT("IGMissingFloor", "YudamGuestNoSteps", "…가는 발소리가 없었어."),
				1.4f);
			EndGuest(false);
		}
		break;

	case EIGGuestStage::Inside:
	{
		AIGShadowFigure* Body = Guest.Get();
		if (!Body)
		{
			EndGuest(true);
			return;
		}
		const FVector BodyLocation = Body->GetActorLocation();
		// 움직이는 동안 몸의 종이가 스친다. 발소리는 없다.
		GuestRustleSeconds += DeltaSeconds;
		if (GuestRustleSeconds >= RustleSeconds
			&& FVector::DistSquared2D(BodyLocation, LastGuestLocation) > FMath::Square(4.0f))
		{
			GuestRustleSeconds = 0.0f;
			IGAudio::SpawnOneShotAt(
				this,
				IGAudio::SampleVariantOr(
					TEXT("Paper_Turn"), 2, static_cast<uint32>(GuestElapsed * 977.0f),
					[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreatePickupRustle(this); }),
				BodyLocation + FVector(0.0f, 0.0f, 110.0f),
				0.35f,
				FMath::FRandRange(0.82f, 0.96f),
				120.0f,
				900.0f,
				EIGAudioBus::World);
			// 세 번 스칠 때마다 한 장이 떨어진다. 지나간 길에 종이가 남는다.
			if (++GuestRustleCount % IGNightThreat::RustlesPerFallenPaper == 0)
			{
				DropGuestPaper(BodyLocation);
			}
		}
		LastGuestLocation = BodyLocation;
		// 계단으로 달아나 다른 층에 있으면 거기까지 오지 않는다. 몸이 바닥을 뚫고
		// 따라오거나 위층에서 손을 뻗지 않게 한다.
		if (FMath::Abs(GetPlayerFeetZ() - BodyLocation.Z) > SameFloorTolerance)
		{
			EndGuest(true);
			return;
		}
		const FVector PlayerFloor(Player->GetActorLocation().X, Player->GetActorLocation().Y, BodyLocation.Z);
		const float Distance = FVector::Dist2D(PlayerFloor, BodyLocation);
		Body->SetTargetYaw((PlayerFloor - BodyLocation).Rotation().Yaw);
		const bool bPlayerConcealed = Player->IsConcealedInHidingSpot();
		// 숨는 것을 봤으면 그 자리로 간다. 못 봤으면 소리로만 찾는다. 봤는지는 숨는 순간에 한
		// 번 정한다. 가깝고, 숨기 직전 그 자리가 막힘 없이 보였어야 한다. 예전에는 4 m 안이면
		// 틱마다 다시 봐서 들어온 뒤에 숨으면 403호 어디서든 들켰다.
		if (bPlayerConcealed && !bGuestPlayerWasConcealed)
		{
			bGuestSawHide = FVector::Dist2D(GuestLastVisiblePlayer, BodyLocation) < GuestSeeHideDistance
				&& HasGuestLineOfSight(BodyLocation, GuestLastVisiblePlayer);
		}
		else if (!bPlayerConcealed)
		{
			bGuestSawHide = false;
			GuestLastVisiblePlayer = Player->GetActorLocation();
		}
		bGuestPlayerWasConcealed = bPlayerConcealed;
		const bool bSawHide = bPlayerConcealed && bGuestSawHide;
		// 문짝이 아직 열리고 있으면 쓸고 가는 반경 밖에서 기다린다. 찾는 시간은 다 열린 뒤부터 잰다.
		const bool bDoorOpening = Door->IsOpen() && Door->IsSwinging();
		if (bDoorOpening)
		{
			GuestElapsed = 0.0f;
		}
		// 욕실(§4). 유담이 욕실 안이면 문을 거쳐서만 간다. 잠그지 않은 문은 열고 들어가고,
		// 잠갔으면 손잡이만 덜컥거려 보고 돌아간다. 숨은 걸 못 봤고 소리도 못 들었으면
		// 욕실까지 오지 않는다.
		if (const AIGBathroomRefuge* Room = AIGBathroomRefuge::FindRoomAt(GetWorld(), Player->GetActorLocation());
			Room && !bDoorOpening)
		{
			if (!Room->IsInside(BodyLocation)
				&& (!bPlayerConcealed || bSawHide || bGuestHeardPlayer)
				&& UpdateGuestAtRoomDoor(*Room, *Body, BodyLocation))
			{
				break;
			}
		}
		if (!bPlayerConcealed || bSawHide || bGuestHeardPlayer)
		{
			if (!bDoorOpening)
			{
				Body->SetTargetLocation(RouteGuestTo(BodyLocation, PlayerFloor), PursueSpeed);
			}
			if (Distance <= GuestReach)
			{
				BeginGuestCapture();
				return;
			}
			if (!bPlayerConcealed && Distance > GiveUpDistance)
			{
				EndGuest(true);
			}
			break;
		}
		if (bDoorOpening)
		{
			break;
		}
		// 숨은 사람을 못 봤다. 방 가운데로 천천히 들어와 서서 듣다가 돌아간다. 걷는 시간은 문이 열리는
		// 동안 서 있던 자리에서 문간을 지나 방 가운데까지의 길로 잰다.
		const FVector Center = GetGuestRoomCenter();
		const FVector Threshold = GetDoorThreshold();
		const FVector RoomCenter(Center.X, Center.Y, BodyLocation.Z);
		const FVector Doorway(Threshold.X, Threshold.Y, BodyLocation.Z);
		const float WalkIn = GetGuestRouteLength(GetGuestDoorWait(), RoomCenter) / SearchSpeed;
		if (GuestElapsed < WalkIn)
		{
			Body->SetTargetLocation(RouteGuestTo(BodyLocation, RoomCenter), SearchSpeed);
		}
		else if (GuestElapsed < WalkIn + SearchHoldSeconds)
		{
			if (GuestStep == 9)
			{
				++GuestStep;
				GuestSpeak(3);
			}
		}
		else if (GuestElapsed < WalkIn * 2.0f + SearchHoldSeconds)
		{
			Body->SetTargetLocation(RouteGuestTo(BodyLocation, Doorway), SearchSpeed);
		}
		else
		{
			ThinkOnce(
				*FString::Printf(TEXT("Threat.Guest.Searched.N%d"), GuestNight),
				NSLOCTEXT("IGMissingFloor", "YudamGuestGone", "현관문 닫히는 소리… 나갔나?"),
				1.0f);
			EndGuest(true);
		}
		break;
	}

	default:
		break;
	}
}

void AIGNightThreatDirector::HandleNoise(const FIGNoiseEvent& Event)
{
	// 들어와 찾는 동안, 숨은 자리 근처의 소리는 들린다.
	if (GuestStage != EIGGuestStage::Inside || !Guest || Event.Instigator.Get() != PlayerPawn.Get())
	{
		return;
	}
	// 소리가 실제로 닿는 거리 안에서만 듣는다. 숨은 자리 안의 소리는 이미 줄어든
	// 반경으로 온다. 다른 층의 소리는 바닥에 막힌다(소리는 대개 바닥 90 cm 위에서 난다).
	const FVector GuestAt = Guest->GetActorLocation();
	const bool bSameFloor = FMath::Abs(Event.Location.Z - 90.0f - GuestAt.Z) <= IGNightThreat::SameFloorTolerance;
	if (bSameFloor
		&& FVector::Dist2D(Event.Location, GuestAt) <= FMath::Min(IGNightThreat::GuestHearing, Event.Radius))
	{
		bGuestHeardPlayer = true;
	}
}
