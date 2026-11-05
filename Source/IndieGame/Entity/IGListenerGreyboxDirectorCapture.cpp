#include "Entity/IGListenerGreyboxDirector.h"
#include "Sequence/IGListenerPursuitProbe.h"
#include "Sequence/IGBathroomProbe.h"
#include "Sequence/IGDayScenesProbe.h"
#include "Sequence/IGStoreCounterProbe.h"
#include "Sequence/IGEpiloguePreviewProbe.h"
#include "Sequence/IGNeighbor303Probe.h"
#include "Sequence/IGManagerKeyHuntProbe.h"
#include "Sequence/IGSeoRecorderProbe.h"
#include "Sequence/IGHorrorRegressionProbe.h"
#include "Sequence/IGLiningProbe.h"
#include "Sequence/IGLeftoverProbe.h"
#include "Sequence/IGPlacementProbe.h"
#include "Sequence/IGAimReachProbe.h"
#include "Sequence/IGNightFlowProbe.h"
#include "Sequence/IGSiteCheckProbe.h"
#include "Sequence/IGNightFourHammerProbe.h"
#include "Entity/IGSiteCheckVisit.h"
#include "Entity/IGStairNeighbor.h"
#include "Sequence/IGCaptureVarietyProbe.h"
#include "Sequence/IGGuestDoorsProbe.h"
#include "Sequence/IGFireDoorProbe.h"
#include "Sequence/IGStairSensorProbe.h"
#include "Sequence/IGFullPlaythroughProbe.h"

#include "AssetCompilingManager.h"
#include "Containers/Ticker.h"
#include "IndieGame.h"
#include "Audio/IGAmbienceSoundWave.h"
#include "Audio/IGAudioHelpers.h"
#include "Audio/IGMissingFloorAudioSubsystem.h"
#include "Audio/IGToneSequenceSoundWave.h"
#include "Audio/IGVoice.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IGPrologueWorldScene.h"
#include "Core/IGGameInstance.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "ImageUtils.h"
#include "HAL/FileManager.h"
#include "Interaction/IGReadableNote.h"
#include "Interaction/IGSwingDoor.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/App.h"
#include "Player/IGHorrorHUD.h"
#include "Kismet/GameplayStatics.h"
#include "Player/IGPlayerController.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/IGStressComponent.h"
#include "ShaderCompiler.h"
#include "Sound/SoundWave.h"
#include "UnrealClient.h"
#include "Entity/IGListenerEntity.h"
#include "Entity/IGNightLoopDirector.h"
#include "Entity/IGMissingFloorEpilogueDirector.h"
#include "Entity/IGMissingFloorEvidence.h"
#include "Entity/IGMissingFloorFifthDawnDirector.h"
#include "Entity/IGMissingFloorNightFourDirector.h"
#include "Entity/IGManagerPatrol.h"
#include "Entity/IGMissingFloorLeftoverDirector.h"
#include "Entity/IGNightThreatDirector.h"
#include "Entity/IGMissingFloorMercyDirector.h"
#include "Entity/IGMissingFloorNightThreeDirector.h"
#include "Entity/IGMissingFloorNightTwoBeatDirector.h"
#include "Entity/IGMissingFloorPuzzleOneDirector.h"
#include "Entity/IGMissingFloorPuzzleTwoDirector.h"
#include "Entity/IGNightOneBeatDirector.h"
#include "Interaction/IGZoneTrigger.h"
#include "Entity/IGNightPhaseDirector.h"
#include "Entity/IGNoiseSubsystem.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Environment/IGCctvChannelFive.h"
#include "Environment/IGDustSubsystem.h"
#include "Environment/IGNeighborhoodLifeDirector.h"
#include "Environment/IGSettledDustComponent.h"
#include "Environment/IGStoreClerk.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Player/IGBeamDustComponent.h"
#include "Player/IGFlashlightComponent.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Narrative/IGMissingFloorNarrativeSubsystem.h"
#include "Narrative/IGStoryStateSubsystem.h"
#include "Narrative/IGRecordingSubsystem.h"
#include "Player/IGPlayerCharacter.h"
#include "Player/IGInteractionComponent.h"
#include "InputKeyEventArgs.h"
#include "Save/IGSaveSubsystem.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "Entity/IGListenerGreyboxDirectorShared.h"

// 입주 캡처, 예고편, 읽기 검수, README 밤 캡처, 야간 히스토그램. 출시 게임 진행은 여기를 지나지 않는다.

void AIGListenerGreyboxDirector::StartArrivalCapture()
{
	if (!bProductionMode || !Player.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("MISSINGFLOOR_ARRIVAL_CAPTURE FAIL: production stage missing"));
		RequestExit(true);
		return;
	}
	Player->SetCameraMotionEnabled(false);
	if (GEngine)
	{
		GEngine->Exec(GetWorld(), TEXT("DisableAllScreenMessages"));
	}
	ArrivalCaptureStep = 0;
	if (FParse::Param(FCommandLine::Get(), TEXT("IGTrailerCapture")))
	{
		// 트레일러는 프레임마다 카메라를 옮기고 한 장씩 찍는다. -UseFixedTimeStep과 함께 돌린다.
		// 프레임은 촬영 스크립트가 실행마다 만들어 주는 폴더(-IGTrailerOut)에만 쓴다. 예전에는 폴더를
		// 안 주면 Saved/Trailer 한 곳에 덮어쓰며 쌓여서 어느 촬영의 프레임인지 알 수 없었고 자동 정리도
		// 그 폴더를 맡지 못했다.
		if (!FParse::Value(FCommandLine::Get(), TEXT("IGTrailerOut="), TrailerOutputRoot) || TrailerOutputRoot.IsEmpty())
		{
			UE_LOG(LogTemp, Error, TEXT("TRAILER_CAPTURE FAIL reason=no_output_directory"));
			RequestExit(true);
			return;
		}
		TrailerOutputRoot.TrimQuotesInline();
		TrailerOutputRoot = FPaths::ConvertRelativePathToFull(TrailerOutputRoot);
		TWeakObjectPtr<AIGListenerGreyboxDirector> WeakThis(this);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakThis](float)
		{
			return WeakThis.IsValid() && WeakThis->AdvanceTrailerCapture();
		}));
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("IGScreenNoiseReview")))
	{
		// 화면 잡티 원인 촬영도 프레임마다 한 걸음씩 간다. -UseFixedTimeStep과 함께 돌린다.
		if (!FParse::Value(FCommandLine::Get(), TEXT("IGScreenNoiseOut="), ScreenNoiseOutputRoot)
			|| ScreenNoiseOutputRoot.IsEmpty())
		{
			ScreenNoiseOutputRoot = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("ScreenNoise"));
		}
		ScreenNoiseOutputRoot = FPaths::ConvertRelativePathToFull(ScreenNoiseOutputRoot);
		TWeakObjectPtr<AIGListenerGreyboxDirector> WeakThis(this);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakThis](float)
		{
			return WeakThis.IsValid() && WeakThis->AdvanceScreenNoiseReview();
		}));
		return;
	}
	// 근접 사진은 입주 자막과 시작 위치 보정이 끝난 뒤 찍는다.
	const bool bDetailScreens = (FParse::Param(FCommandLine::Get(), TEXT("IGReadingReview")) ||
		FParse::Param(FCommandLine::Get(), TEXT("IGReadmeCapture")) ||
		FParse::Param(FCommandLine::Get(), TEXT("IGApartmentPlacementReview"))) && !bCaptureMetricsOnly;
	if (!bDetailScreens) AdvanceArrivalCapture();
	GetWorldTimerManager().SetTimer(
		ArrivalCaptureTimer,
		this,
		&AIGListenerGreyboxDirector::AdvanceArrivalCapture,
		1.4f,
		true,
		bDetailScreens ? 8.4f : -1.f);
}

bool AIGListenerGreyboxDirector::AdvanceTrailerCapture()
{
	// 장면 표. Night가 0이면 입주 날 저녁, 그 밖에는 그 밤의 04:30이다. bCamera가
	// 거짓이면 플레이어 시점이라 손전등이 같이 찍힌다. Entity는 0이면 잠들고, 1이면
	// A에 세워 두고, 2면 A에서 B로 기어 오고, 3이면 계단참에 세우고, 4면 위층 사람은 잠들고
	// 어둑시니가 A에 선다.
	// 카메라는 흔들지 않는다(2026-10-08). 손떨림 흉내, 걸음 흔들림, 숨 흔들림을 모두
	// 뺐다. 흔드는 화면은 무섭지 않고 어지럽다. 붙잡히는 장면만 포획 시점이 움직인다.
	struct FTrailerShot
	{
		const TCHAR* Name;
		int32 Night;
		bool bCamera;
		FVector From;
		FVector To;
		FRotator RotFrom;
		FRotator RotTo;
		float Fov;
		float Seconds;
		bool bTorch;
		int32 EntityMode;
		FVector EntityA;
		FVector EntityB;
		float EntityYaw;
	};
	// 예고편은 짧게 끊지 않고 한 사람의 시선으로 길게 간다(2026-09-29 재편집, 2026-10-08 다시 찍음).
	static const FTrailerShot Shots[] = {
		{TEXT("alley"), 0, false, {705,-505,98}, {795,-508,98}, {1,-2,0}, {2,1,0}, 90, 5.0f, false, 0, {}, {}, 0},
		// 엘리베이터 앞에서 서쪽으로 걸으며 왼쪽 현관문들을 흘끗 본다.
		{TEXT("corridor-day"), 0, false, {430,-310,998}, {170,-300,998}, {-4,180,0}, {-5,171,0}, 90, 7.0f, false, 0, {}, {}, 0},
		// 402호 문. 스티커에서 메모를 지나 떼지 않은 전단까지 훑어 내려간다.
		{TEXT("door-402"), 0, false, {-38,-302,998}, {-36,-297,998}, {-10,93,0}, {-40,89,0}, 90, 4.5f, false, 0, {}, {}, 0},
		{TEXT("bedroom-night"), 2, false, {80,-100,998}, {84,-104,998}, {-14,130,0}, {26,138,0}, 90, 6.0f, false, 0, {}, {}, 0},
		// 새벽의 403호 현관. 손전등으로 닫힌 철문을 비춘 채 아주 천천히 다가간다. 노크와
		// 문밖의 목소리는 소리와 글자로 얹는다.
		{TEXT("door-403-night"), 2, false, {10,-70,998}, {22,-86,998}, {-7,-56,0}, {-6,-57,0}, 90, 7.0f, true, 0, {}, {}, 0},
		{TEXT("corridor-night"), 2, false, {380,-305,998}, {200,-305,998}, {-6,180,0}, {-4,176,0}, 90, 7.0f, true, 0, {}, {}, 0},
		// 등을 끈 복도 서쪽 끝, 한 등만 남은 빛을 등지고 어둑시니가 서 있다. 손전등은 꺼져
		// 있다. 쳐다보는 동안 커지며 다가온다.
		{TEXT("eoduksini-corridor"), 2, false, {420,-305,998}, {416,-305,998}, {1,180,0}, {5,180,0}, 90, 6.5f, false, 4, {-210,-305,900}, {}, 0},
		// 복도 끝에서 기어 와 발밑에서 붙잡고, 손전등 빛 속에 얼굴을 들이민 채 듣다가 바닥
		// 노크에 끊기기까지 한 번에 찍힌다. 따로 찍던 붙잡힘 장면은 이 장면이 대신한다.
		{TEXT("listener-approach"), 2, false, {430,-305,998}, {450,-305,998}, {-9,180,0}, {-11,180,0}, 90, 7.0f, true, 2, {-280,-305,960}, {120,-305,960}, 0},
		// 순찰 끝이 플레이어에 닿아 실제로 잡힌다. 다가오는 몸과 포획, 끊기는 순간까지 한 번에 찍힌다.
		// 순찰이 짧아야 기다림 없이 닿는다. 순찰 끝(400)이 플레이어(430) 바로 앞이다.
		// 4층 참 난간에서 3.5층 참을 내려다본다. 위층 사람은 북쪽 벽에 귀를 대고 있다.
		{TEXT("stair-landing"), 2, false, {-522,-272,997}, {-522,-268,997}, {-38,90,0}, {-34,92,0}, 90, 4.0f, true, 3, {}, {}, 90},
		{TEXT("booth-cctv"), 2, false, {165,-190,98}, {165,-178,96}, {-35,90,0}, {-31,90,0}, 90, 4.0f, true, 0, {}, {}, 0},
	};
	constexpr float FrameRate = 30.0f;

	UWorld* World = GetWorld();
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	AIGPlayerCharacter* PlayerCharacter = Player.Get();
	if (!Controller || !PlayerCharacter)
	{
		FailProbe(TEXT("트레일러 촬영 초기화 실패"));
		return false;
	}
	// -IGTrailerShot=a,b 처럼 이름을 주면 그 장면만 다시 찍는다.
	FString Only;
	FParse::Value(FCommandLine::Get(), TEXT("IGTrailerShot="), Only, false);
	TArray<FString> OnlyNames;
	Only.ParseIntoArray(OnlyNames, TEXT(","));
	// 표에 없는 이름은 아무것도 찍지 않고 통과로 끝났다. 이름을 잘못 쓴 촬영은 실패로 남긴다.
	for (const FString& Name : OnlyNames)
	{
		bool bKnown = false;
		for (const FTrailerShot& Candidate : Shots)
		{
			bKnown |= Name.Equals(Candidate.Name);
		}
		if (!bKnown)
		{
			UE_LOG(LogTemp, Error, TEXT("TRAILER_CAPTURE FAIL reason=unknown_shot name=%s"), *Name);
			RequestExit(true);
			return false;
		}
	}
	while (TrailerShotIndex < UE_ARRAY_COUNT(Shots)
		&& OnlyNames.Num() > 0 && !OnlyNames.Contains(Shots[TrailerShotIndex].Name))
	{
		++TrailerShotIndex;
	}
	if (TrailerShotIndex >= UE_ARRAY_COUNT(Shots))
	{
		UE_LOG(LogTemp, Display, TEXT("TRAILER_CAPTURE PASS dropped=%d"), TrailerDroppedFrames);
		RequestExit(TrailerDroppedFrames > 0);
		return false;
	}
	const FTrailerShot& Shot = Shots[TrailerShotIndex];
	const int32 RecordFrames = FMath::RoundToInt(Shot.Seconds * FrameRate);
	// 첫 장면과 밤이 바뀐 장면은 입주 자막과 밤 제목 카드가 걷힐 때까지 8초 기다린다.
	const bool bLongWarmup = TrailerShotIndex == 0 || !Only.IsEmpty()
		|| Shots[TrailerShotIndex - 1].Night != Shot.Night;
	const int32 WarmupFrames = bLongWarmup ? 240 : 75;

	if (TrailerShotFrame == 0)
	{
		if (AHUD* Hud = Controller->GetHUD())
		{
			Hud->bShowHUD = false;
		}
		if (Shot.Night != TrailerNight && Shot.Night > 0 && NightPhase)
		{
			NightPhase->BeginTheHour(Shot.Night);
			NightPhase->SetHourPaused(true);
			TrailerNight = Shot.Night;
		}
		if (PuzzleTwo && PuzzleTwo->GetBoothDoor())
		{
			PuzzleTwo->GetBoothDoor()->ForceOpenState(true);
		}
		// 지난 장면의 어둑시니와 꺼 둔 복도 등을 돌려놓는다.
		if (NightThreats)
		{
			NightThreats->HideEoduksiniForMedia();
		}
		if (AIGPrologueWorldScene* SceneForLights = WorldScene.Get())
		{
			for (int32 Index = 0; Index < SceneForLights->GetCorridorFixtureCount(); ++Index)
			{
				// 어둑시니 장면은 서쪽 끝 등 하나만 남겨 몸을 그 빛에 세운다.
				SceneForLights->SetFixtureLive(Index, Shot.EntityMode != 4 || Index == 0, true);
			}
		}
		if (Entity)
		{
			Entity->SetDormant(Shot.EntityMode == 0 || Shot.EntityMode == 4);
			if (Shot.EntityMode == 1 || Shot.EntityMode == 2)
			{
				CaptureParkEntity(Shot.EntityA, Shot.EntityYaw);
			}
			if (Shot.EntityMode == 2)
			{
				Entity->SetPatrolPoints({Shot.EntityA, Shot.EntityB});
			}
			if (Shot.EntityMode == 3)
			{
				Entity->TeleportTo(AIGNightOneBeatDirector::GetSightingStagePoint(),
					FRotator(0.0f, Shot.EntityYaw, 0.0f), false, true);
				Entity->SetPatrolPoints({AIGNightOneBeatDirector::GetSightingStagePoint(),
					AIGNightOneBeatDirector::GetSightingShufflePoint()});
			}
			// 기어 오는 장면은 녹화가 시작될 때 움직이기 시작한다. 준비 시간 동안 순찰을 돌면
			// 준비가 긴 단독 촬영에서는 이미 발밑에 와 있었다.
			Entity->SetActorTickEnabled(Shot.EntityMode == 1 || Shot.EntityMode == 3);
		}
		// 플레이어 시점의 걸음·숨 흔들림을 끈다. 붙잡히면 포획 시점이 다시 켠다.
		PlayerCharacter->SetCameraMotionEnabled(false);
		// 손전등을 챙긴 기록부터 남긴다. 그래야 신발장 위의 손전등이 사라져, 손에 든
		// 손전등과 한 화면에 같이 찍히지 않는다.
		if (UIGStoryStateSubsystem* Story = GetGameInstance()
			? GetGameInstance()->GetSubsystem<UIGStoryStateSubsystem>()
			: nullptr)
		{
			Story->AddState(UIGFlashlightComponent::GetOwnershipTag());
		}
		if (UIGFlashlightComponent* Torch = PlayerCharacter->GetFlashlight())
		{
			Torch->SetAvailable(true);
			Torch->SetOn(Shot.bTorch);
		}
		if (ACameraActor* OldCamera = TrailerCamera.Get())
		{
			OldCamera->Destroy();
		}
		TrailerCamera = nullptr;
		if (Shot.bCamera)
		{
			// 플레이어는 문 닫힌 방에 두어 위층 사람의 귀에 걸리지 않게 한다.
			CaptureTeleportPlayer(FVector(40, -70, 998), -90, 0);
			ACameraActor* Camera = World->SpawnActor<ACameraActor>(Shot.From, Shot.RotFrom);
			if (!Camera)
			{
				FailProbe(TEXT("트레일러 카메라 없음"));
				return false;
			}
			Camera->GetCameraComponent()->SetFieldOfView(Shot.Fov);
			Controller->SetViewTarget(Camera);
			TrailerCamera = Camera;
		}
		else
		{
			Controller->SetViewTarget(PlayerCharacter);
			CaptureTeleportPlayer(Shot.From, Shot.RotFrom.Yaw, Shot.RotFrom.Pitch);
		}
		FAssetCompilingManager::Get().FinishAllCompilation();
		if (GShaderCompilingManager)
		{
			GShaderCompilingManager->FinishAllCompilation();
		}
		UE_LOG(LogTemp, Display, TEXT("TRAILER_SHOT %s frames=%d"), Shot.Name, RecordFrames);
	}

	// 준비 프레임 동안에는 시작 자세로 두고 빛과 노출이 가라앉기를 기다린다.
	const int32 RecordIndex = TrailerShotFrame - WarmupFrames;
	// 위층 사람은 소리를 들어야 움직인다. 노크와 듣기 사이에 멈춰 있는 동안 촬영이 지나가면
	// 장면마다 결과가 달라지므로, 녹화를 시작하는 순간 플레이어 자리에서 작은 소리를
	// 낸다. 살피러 와서 발밑의 유담에게 닿는다.
	if (RecordIndex == 0 && NoiseSubsystem && Shot.EntityMode == 2)
	{
		if (Entity)
		{
			Entity->SetActorTickEnabled(true);
		}
		NoiseSubsystem->ReportNoiseUnmasked(PlayerCharacter->GetActorLocation(), 0.55f, PlayerCharacter);
	}
	// 어둑시니는 녹화 1초 전에 세운다. 서고 나서 숨을 한 번 들이쉬는 사이가 화면에 들어온다.
	if (RecordIndex == -30 && Shot.EntityMode == 4 && NightThreats)
	{
		NightThreats->ShowEoduksiniForMedia(Shot.EntityA);
		UE_LOG(LogTemp, Display, TEXT("TRAILER_EODUKSINI room_darkness=%.2f manifested=%d"),
			PlayerCharacter->GetRoomDarkness(), NightThreats->IsEoduksiniManifested() ? 1 : 0);
	}
	const float Alpha = RecordIndex <= 0 ? 0.0f
		: FMath::Clamp(RecordIndex / FMath::Max(1.0f, RecordFrames - 1.0f), 0.0f, 1.0f);
	const float Eased = FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f);
	const FVector Location = FMath::Lerp(Shot.From, Shot.To, Eased);
	const FRotator Rotation = FMath::Lerp(Shot.RotFrom, Shot.RotTo, Eased);
	if (ACameraActor* Camera = TrailerCamera.Get())
	{
		Camera->SetActorLocationAndRotation(Location, Rotation);
	}
	else if (!NightLoop || !NightLoop->IsCaptureResetInFlight())
	{
		// 붙잡힌 뒤로는 포획 시점이 몸과 고개를 쥔다. 장면표가 덮어쓰면 끌려 내려가는
		// 높이와 돌아가는 고개가 지워진다.
		PlayerCharacter->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
		Controller->SetControlRotation(Rotation);
	}

	if (RecordIndex >= 0 && RecordIndex < RecordFrames)
	{
		if (FScreenshotRequest::IsScreenshotRequested())
		{
			++TrailerDroppedFrames;
			UE_LOG(LogTemp, Warning, TEXT("TRAILER_DROP %s frame=%d"), Shot.Name, RecordIndex);
		}
		const FString Path = FPaths::Combine(
			TrailerOutputRoot, Shot.Name, FString::Printf(TEXT("frame_%04d.png"), RecordIndex));
		FScreenshotRequest::RequestScreenshot(Path, false, false);
	}
	++TrailerShotFrame;
	if (RecordIndex >= RecordFrames)
	{
		++TrailerShotIndex;
		TrailerShotFrame = 0;
	}
	return true;
}

void AIGListenerGreyboxDirector::AdvanceReadingReview()
{
	APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	AIGHorrorHUD* Hud = Controller ? Cast<AIGHorrorHUD>(Controller->GetHUD()) : nullptr;
	if (!Hud || !NightThree) { FailProbe(TEXT("문서 검사 초기화 실패")); return; }
	float TextScale = 1;
	FParse::Value(FCommandLine::Get(),TEXT("IGCaptionScale="),TextScale);
	const bool LargeText = TextScale > 1.15f;
	// 한국어는 인쇄된 원본 그림이 첫 장이고 큰 글씨면 본문부터 연다. 다른 언어는
	// 번역된 본문이 첫 장이고 원본 그림이 마지막 장이다.
	const int32 LabelFirstPage = AIGHorrorHUD::IsKoreanCulture() && LargeText ? 1 : 0;
	auto Check = [this](bool Ok, const TCHAR* Name)
	{
		ImmersionReviewFailures += !Ok;
		UE_LOG(LogTemp,Display,TEXT("READING_CHECK %s %s"),Name,Ok?TEXT("PASS"):TEXT("FAIL"));
	};
	auto Key = [Controller](FKey Value)
	{
		for (EInputEvent Event : {IE_Pressed,IE_Released})
		{
			const FInputKeyEventArgs Input(nullptr,FInputDeviceId::CreateFromInternalId(0),Value,
				Event,Event==IE_Pressed?1.f:0.f,false,FPlatformTime::Cycles64());
			Controller->InputKey(Input);
		}
	};
	auto Open = [this](AIGReadableNote* Note)
	{
		if (AIGReadableNote* Previous = AIGReadableNote::GetOpenNote()) Previous->Close();
		FIGInteractionContext Context; Context.Interactor = Player.Get();
		Note->CompleteInteraction_Implementation(Context);
	};
	switch (ArrivalCaptureStep++)
	{
	case 0:
		CaptureTeleportPlayer(FVector(40,-70,998),-85,0);
		Open(NightThree->GetLabelsNote());
		break;
	case 1:
		Check(NightThree->GetLabelsNote()->GetReadingArtwork()!=nullptr,TEXT("label_uses_installed_artwork"));
		Check(Hud->GetNotePageIndex()==LabelFirstPage,TEXT("first_page_respects_text_size"));
		Check(Hud->IsNoteTextWithinPaper(),TEXT("label_text_inside_paper"));
		CaptureShot(TEXT("reading-label"));
		break;
	case 2:
		Key(LabelFirstPage==1?EKeys::Left:EKeys::Right);
		break;
	case 3:
		Check(Hud->GetNotePageIndex()==1-LabelFirstPage,TEXT("keyboard_turns_page"));
		Check(Hud->IsNoteTextWithinPaper(),TEXT("label_second_page_inside_paper"));
		CaptureShot(TEXT("reading-label-alternate"));
		break;
	case 4:
		Open(NightThree->GetJournalNote());
		break;
	case 5:
		Check(Hud->GetNotePageIndex()==0,TEXT("another_document_starts_at_first_page"));
		Check(!LargeText || Hud->GetNotePageCount()>1,TEXT("large_type_paginates_long_clue"));
		Check(Hud->IsNoteTextWithinPaper(),TEXT("journal_first_page_inside_paper"));
		CaptureShot(TEXT("reading-journal"));
		break;
	case 6:
		Key(EKeys::Gamepad_DPad_Right);
		break;
	case 7:
		Check(Hud->GetNotePageIndex()==FMath::Min(1,Hud->GetNotePageCount()-1),TEXT("gamepad_turns_page"));
		Check(Hud->IsNoteTextWithinPaper(),TEXT("journal_page_inside_paper"));
		CaptureShot(*FString::Printf(TEXT("reading-journal-%d"),Hud->GetNotePageIndex()+1));
		break;
	case 8:
		if (Hud->GetNotePageIndex()+1<Hud->GetNotePageCount())
		{
			Key(EKeys::MouseScrollDown);
		}
		else ArrivalCaptureStep = 10;
		break;
	case 9:
		Check(Hud->IsNoteTextWithinPaper(),TEXT("wheel_page_inside_paper"));
		CaptureShot(*FString::Printf(TEXT("reading-journal-%d"),Hud->GetNotePageIndex()+1));
		ArrivalCaptureStep=8;
		break;
	case 10:
		Key(EKeys::Right);
		break;
	case 11:
		Check(Hud->GetNotePageIndex()==Hud->GetNotePageCount()-1,TEXT("last_page_does_not_skip_or_wrap"));
		Open(NightThree->GetJournalNote());
		break;
	case 12:
		Check(Hud->GetNotePageIndex()==0,TEXT("reopening_resets_page"));
		Open(NightThree->GetTunerNotebook());
		break;
	case 13:
		Check(Hud->IsNoteTextWithinPaper(),TEXT("tuning_clue_inside_paper"));
		CaptureShot(TEXT("reading-tuning"));
		break;
	case 14:
		// 탁자 위 휴대폰. 중고 거래 글이 폰 화면 폭 안에서 줄을 바꾸는지 본다.
		Check(UsedListingNote != nullptr,TEXT("phone_listing_exists"));
		if (UsedListingNote) Open(UsedListingNote.Get());
		else ArrivalCaptureStep = 16;
		break;
	case 15:
		Check(AIGReadableNote::GetOpenNote()==UsedListingNote.Get(),TEXT("phone_listing_opens"));
		CaptureShot(TEXT("reading-phone"));
		break;
	case 16:
		if (AIGReadableNote* Note=AIGReadableNote::GetOpenNote()) Note->Close();
		GetWorldTimerManager().ClearTimer(ArrivalCaptureTimer);
		UE_LOG(LogTemp,Display,TEXT("READING_REVIEW %s failures=%d"),
			ImmersionReviewFailures?TEXT("FAIL"):TEXT("PASS"),ImmersionReviewFailures);
		RequestExit(ImmersionReviewFailures!=0);
		break;
	}
}

void AIGListenerGreyboxDirector::AdvanceArrivalCapture()
{
	if (FParse::Param(FCommandLine::Get(), TEXT("IGApartmentPlacementReview")))
	{
		// 실제 방 등을 켜고 앞·옆에서 본다. 자막에 가린 소품이나 어둠 속 접점을 놓치지 않는다.
		struct FApartmentView { const TCHAR* Name; FVector Position; float Yaw; float Pitch; };
		const FApartmentView Views[] = {
			{TEXT("apartment-wide"), {65,20,998}, -145,-24},
			{TEXT("bedside-front"), {-85,35,998}, -137,-40},
			{TEXT("bedside-side"), {-105,-65,998}, 151,-56},
			{TEXT("desk-front"), {-70,-75,998}, -107,-40},
			{TEXT("desk-side"), {0,-115,998}, -147,-35},
			{TEXT("kitchen"), {55,145,998}, -5,-35},
		};
		const int32 Step = ArrivalCaptureStep++;
		if (Step == 0)
		{
			if (!WorldScene.IsValid() || !WorldScene->AuditApartmentPlacement())
			{
				UE_LOG(LogTemp, Error, TEXT("APARTMENT_PLACEMENT_REVIEW FAIL geometry=0"));
				GetWorldTimerManager().ClearTimer(ArrivalCaptureTimer);
				RequestExit(true);
				return;
			}
			if (UIGStoryStateSubsystem* Story = GetGameInstance()->GetSubsystem<UIGStoryStateSubsystem>())
			{
				Story->AddState(FGameplayTag::RequestGameplayTag(TEXT("State.MissingFloor.HomeLightOn")));
			}
			if (Entity) Entity->SetDormant(true);
			if (UIGFlashlightComponent* Torch = Player->GetFlashlight()) Torch->SetOn(false);
		}
		const int32 Index = Step / 6;
		if (Index >= UE_ARRAY_COUNT(Views))
		{
			GetWorldTimerManager().ClearTimer(ArrivalCaptureTimer);
			UE_LOG(LogTemp, Display, TEXT("APARTMENT_PLACEMENT_REVIEW PASS shots=6 geometry=1"));
			RequestExit(false);
			return;
		}
		const FApartmentView& View = Views[Index];
		if (Step % 6 == 0)
		{
			CaptureTeleportPlayer(View.Position, View.Yaw, View.Pitch);
		}
		if (Step % 6 == 5)
		{
			FAssetCompilingManager::Get().FinishAllCompilation();
			if (GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
			const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("ApartmentPlacementReview"));
			IFileManager::Get().MakeDirectory(*Directory, true);
			const FString Path = FPaths::ConvertRelativePathToFull(
				FPaths::Combine(Directory, FString(View.Name) + TEXT(".png")));
			FScreenshotRequest::RequestScreenshot(Path, false, false);
			FVector Eye;
			FRotator Rotation;
			GetWorld()->GetFirstPlayerController()->GetPlayerViewPoint(Eye, Rotation);
			UE_LOG(LogTemp, Display, TEXT("APARTMENT_PLACEMENT_VIEW %s eye=%s rotation=%s"),
				View.Name, *Eye.ToString(), *Rotation.ToString());
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("IGReadmeCapture")))
	{
		// 배포 소개에 쓰는 장면은 실제 입주 경로와 야간 조명으로 다시 찍는다.
		struct FReadmeView { const TCHAR* Name; FVector Position; float Yaw; float Pitch; };
		const FReadmeView Views[] = {
			{TEXT("game-bedroom"), {80,-100,998}, 132,-20},
			{TEXT("game-corridor-day"), {190,-305,998}, 180,-4},
			{TEXT("game-alley"), {700,-520,98}, 0,0},
			{TEXT("game-store"), {2760,-285,98}, 138,-4},
			{TEXT("game-corridor-night"), {190,-305,998}, 180,-4},
			{TEXT("game-booth"), {165,-190,98}, 90,-35},
			{TEXT("game-bedroom-dawn"), {80,-100,998}, 132,-20},
			{TEXT("game-alley-dawn"), {700,-520,98}, 0,0},
		};
		const int32 Step = ArrivalCaptureStep++;
		const int32 Index = Step / 6;
		if (Index < UE_ARRAY_COUNT(Views))
		{
			if (Step % 6 == 0)
			{
				if (Index == 4)
				{
					NightPhase->BeginTheHour(2);
					if (Entity) Entity->SetDormant(true);
				}
				if (Index == 5 && PuzzleTwo && PuzzleTwo->GetBoothDoor())
				{
					PuzzleTwo->GetBoothDoor()->ForceOpenState(true);
				}
				if (Index == 6)
				{
					// 실제 밤 종료 경로로 아침을 촬영한다. 하늘만 바꾸면 검증이 안 된다.
					NightPhase->SuppressNextMorningPresentation();
					NightPhase->CompleteNightGoal();
					NightPhase->ConcludeNight();
				}
				const FReadmeView& View = Views[Index];
				CaptureTeleportPlayer(View.Position, View.Yaw, View.Pitch);
				if (UIGFlashlightComponent* Torch = Player->GetFlashlight())
				{
					Torch->SetAvailable(true);
					Torch->SetOn(Index == 4 || Index == 5);
				}
			}
			if (Step % 6 == 5) CaptureShot(Views[Index].Name);
		}
		else
		{
			GetWorldTimerManager().ClearTimer(ArrivalCaptureTimer);
			UE_LOG(LogTemp, Display, TEXT("README_CAPTURE PASS shots=8 production=1"));
			RequestExit(false);
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("IGReadingReview")))
	{
		AdvanceReadingReview();
		return;
	}
	// 같은 인쇄면을 문 안팎과 열린 상태에서 본다. 정면 사진만으로 놓쳤던
	// 부착 방향·두께·문짝 추종을 실제 컴포넌트에서도 확인한다.
	if (FParse::Param(FCommandLine::Get(), TEXT("IGDoorPrintAudit")))
	{
		AIGSwingDoor* EntryDoor = nullptr;
		UStaticMeshComponent* Magnet = nullptr;
		for (TActorIterator<AIGSwingDoor> It(GetWorld()); It; ++It)
		{
			TArray<UStaticMeshComponent*> Parts;
			It->GetComponents(Parts);
			for (UStaticMeshComponent* Part : Parts)
			{
				if (Part->ComponentHasTag(TEXT("Visual.DeliveryMagnet")))
				{
					EntryDoor = *It;
					Magnet = Part;
				}
			}
		}
		if (!EntryDoor || !Magnet || !Magnet->GetStaticMesh())
		{
			UE_LOG(LogTemp, Error, TEXT("DOOR_PRINT_CAPTURE FAIL missing_magnet"));
			RequestExit(true);
			return;
		}
		switch (ArrivalCaptureStep++ - 8)
		{
		case 2:
		{
			EntryDoor->ForceOpenState(false);
			Magnet->UpdateComponentToWorld();
			const FVector Size = Magnet->GetStaticMesh()->GetBoundingBox().GetSize();
			const FVector PrintNormal = Magnet->GetComponentTransform().TransformVectorNoScale(FVector(0, -1, 0));
			const bool bGeometryOK = FMath::IsNearlyEqual(Size.X, 9.f, .02f)
				&& FMath::IsNearlyEqual(Size.Y, .06f, .01f) && FMath::IsNearlyEqual(Size.Z, 6.5f, .02f);
			if (!bGeometryOK || PrintNormal.Y > -.99f || Magnet->GetRelativeLocation().X <= 2.5f
				|| Magnet->GetAttachParent() != EntryDoor->GetDoorPivot()
				|| Magnet->GetCollisionEnabled() != ECollisionEnabled::NoCollision || Magnet->CastShadow)
			{
				UE_LOG(LogTemp, Error, TEXT("DOOR_PRINT_CAPTURE FAIL size=%s normal=%s"), *Size.ToString(), *PrintNormal.ToString());
				RequestExit(true);
				return;
			}
			UE_LOG(LogTemp, Display, TEXT("DOOR_PRINT_GEOMETRY PASS size_cm=%s outward=1 attached=1 collision=0 shadow=0"), *Size.ToString());
			CaptureTeleportPlayer(FVector(108, -301, 998), 90, -21);
			break;
		}
		case 5: CaptureShot(TEXT("door-print-outside")); break;
		case 6: CaptureTeleportPlayer(FVector(70, -100, 998), -64, -14); break;
		case 9: CaptureShot(TEXT("door-print-inside")); break;
		case 10:
			EntryDoor->ForceOpenState(true);
			CaptureTeleportPlayer(FVector(-15, -289, 998), 21, -18);
			break;
		case 13:
			Magnet->UpdateComponentToWorld();
			if (!FMath::IsNearlyEqual(EntryDoor->GetDoorPivot()->GetRelativeRotation().Yaw, -95.0f, .1f)
				|| !Magnet->GetComponentLocation().Equals(EntryDoor->GetDoorPivot()->GetComponentTransform().TransformPosition(Magnet->GetRelativeLocation()), .01f))
			{
				UE_LOG(LogTemp, Error, TEXT("DOOR_PRINT_CAPTURE FAIL open_door yaw=%.2f"), EntryDoor->GetDoorPivot()->GetRelativeRotation().Yaw);
				RequestExit(true);
				return;
			}
			UE_LOG(LogTemp, Display, TEXT("DOOR_PRINT_SWING PASS yaw=%.2f magnet=%s"), EntryDoor->GetDoorPivot()->GetRelativeRotation().Yaw, *Magnet->GetComponentLocation().ToString());
			CaptureShot(TEXT("door-print-open"));
			break;
		case 14:
			EntryDoor->ForceOpenState(false);
			CaptureTeleportPlayer(FVector(145, -310, 998), 90, -65);
			break;
		case 17: CaptureShot(TEXT("door-print-floor")); break;
		case 18: CaptureTeleportPlayer(FVector(236, -280, 998), -90, -12); break;
		case 21: CaptureShot(TEXT("door-print-fire-corridor")); break;
		case 22: CaptureTeleportPlayer(FVector(254, -330, 98), 90, -12); break;
		case 25: CaptureShot(TEXT("door-print-fire-pilotis")); break;
		case 26:
		{
			// 이전 에셋을 별도 검수 위치에만 놓는다. 본편에는 새 발신기 세트만 있다.
			AActor* Sample = GetWorld()->SpawnActor<AActor>();
			UStaticMeshComponent* Legacy = NewObject<UStaticMeshComponent>(Sample);
			Sample->SetRootComponent(Legacy);
			Sample->AddInstanceComponent(Legacy);
			Legacy->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Meshes/SM_FireExtinguisherBox.SM_FireExtinguisherBox")));
			Legacy->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Legacy->RegisterComponent();
			Sample->SetActorLocationAndRotation(FVector(440, -371, 1005), FRotator(0, 180, 0));
			CaptureTeleportPlayer(FVector(440, -278, 998), -90, -20);
			break;
		}
		case 29: CaptureShot(TEXT("door-print-legacy-fire")); break;
		case 30: CaptureTeleportPlayer(FVector(-140, -115, 998), -90, -4); break;
		case 33: CaptureShot(TEXT("door-print-calendar")); break;
		case 34:
		{
			int32 AttachedNotices = 0;
			TArray<UStaticMeshComponent*> Parts;
			WorldScene->GetComponents(Parts);
			for (UStaticMeshComponent* Part : Parts)
			{
				if (!Part->ComponentHasTag(TEXT("Visual.RentalNotice"))) { continue; }
				const FVector At = Part->GetComponentLocation();
				FHitResult Wall;
				// 실제 벽 충돌을 짧게 쏜다. 빈 틈에 뜬 게시물은 여기서 걸린다.
				if (!GetWorld()->LineTraceSingleByChannel(Wall, At + FVector(0, -.10f, 0), At + FVector(0, .20f, 0), ECC_Visibility))
				{
					UE_LOG(LogTemp, Error, TEXT("DOOR_PRINT_CAPTURE FAIL unsupported_notice=%s"), *At.ToString());
					RequestExit(true);
					return;
				}
				++AttachedNotices;
			}
			if (AttachedNotices != 2)
			{
				UE_LOG(LogTemp, Error, TEXT("DOOR_PRINT_CAPTURE FAIL notice_count=%d"), AttachedNotices);
				RequestExit(true);
				return;
			}
			UE_LOG(LogTemp, Display, TEXT("DOOR_PRINT_SUPPORT PASS wall_contacts=2"));
			CaptureTeleportPlayer(FVector(703, -480, 98), 90, 5);
			break;
		}
		case 37: CaptureShot(TEXT("door-print-rental-front")); break;
		case 38: CaptureTeleportPlayer(FVector(748, -431, 98), 141, 5); break;
		case 41: CaptureShot(TEXT("door-print-rental-side")); break;
		case 42:
		{
			// 글이 보이는 표면과 읽기 판정이 같은 물체에 붙어 있는지도 확인한다.
			FHitResult NoteHit;
			const bool bHit = GetWorld()->LineTraceSingleByChannel(NoteHit,
				FVector(-30, -290, 1018), FVector(-30, -236, 1018), ECC_Visibility);
			if (!bHit || NoteHit.GetActor() != ArrivalUnit402Note)
			{
				UE_LOG(LogTemp, Error, TEXT("DOOR_PRINT_CAPTURE FAIL unreadable_neighbor_note"));
				RequestExit(true);
				return;
			}
			UE_LOG(LogTemp, Display, TEXT("DOOR_PRINT_NOTE PASS visibility_trace=1"));
			CaptureTeleportPlayer(FVector(-30, -310, 998), 90, -30);
			break;
		}
		case 45: CaptureShot(TEXT("door-print-neighbor-note")); break;
		case 46:
			GetWorldTimerManager().ClearTimer(ArrivalCaptureTimer);
			UE_LOG(LogTemp, Display, TEXT("DOOR_PRINT_CAPTURE PASS shots=11 production=1"));
			RequestExit(false);
			break;
		default: break;
		}
		return;
	}
	// 소방 설비·작은 병마개·타일 경계는 가까운 거리와 비스듬한 시점에서도 본다.
	if (FParse::Param(FCommandLine::Get(), TEXT("IGPropFinishAudit")))
	{
		switch (ArrivalCaptureStep++ - 8)
		{
		case 2: CaptureTeleportPlayer(FVector(236, -280, 998), -90, -12); break;
		case 5: CaptureShot(TEXT("finish-fire-panel")); break;
		case 6:
			Player->Crouch();
			CaptureTeleportPlayer(FVector(232, -280, 998), -90, -45);
			break;
		case 9: CaptureShot(TEXT("finish-extinguisher")); break;
		case 10:
			Player->UnCrouch();
			CaptureTeleportPlayer(FVector(3006, -470, 104), 0, 6);
			break;
		case 13: CaptureShot(TEXT("finish-bottle-near")); break;
		case 14: CaptureTeleportPlayer(FVector(2880, -470, 104), 0, 1); break;
		case 17: CaptureShot(TEXT("finish-bottle-far")); break;
		case 18: CaptureTeleportPlayer(FVector(2710, -790, 104), 270, -68); break;
		case 21: CaptureShot(TEXT("finish-store-grout")); break;
		case 22: CaptureTeleportPlayer(FVector(180, -290, 998), 180, -55); break;
		case 25: CaptureShot(TEXT("finish-corridor-grout")); break;
		case 26: CaptureTeleportPlayer(FVector(1950, -1300, 98), 180, -4); break;
		case 29: CaptureShot(TEXT("finish-alley-brick")); break;
		case 30: CaptureTeleportPlayer(FVector(-277.5f, 190, 1297), 270, -65); break;
		case 33: CaptureShot(TEXT("finish-stair-surface")); break;
		case 34:
			GetWorldTimerManager().ClearTimer(ArrivalCaptureTimer);
			UE_LOG(LogTemp, Display, TEXT("PROP_FINISH_CAPTURE PASS shots=8 production=1"));
			RequestExit(false);
			break;
		default: break;
		}
		return;
	}
	// 이전 순회에서 빠졌던 창문과 설비를 플레이어 눈높이에서 확인한다.
	if (FParse::Param(FCommandLine::Get(), TEXT("IGInteriorAudit")))
	{
		switch (ArrivalCaptureStep++ - 8)
		{
		case 0: break;
		case 4: CaptureTeleportPlayer(FVector(-100, 50, 998), 90, -4); break;
		case 5: CaptureShot(TEXT("interior-window-front")); break;
		case 6: CaptureTeleportPlayer(FVector(-175, 100, 998), 55, -18); break;
		case 9: CaptureShot(TEXT("interior-window-side")); break;
		case 10: CaptureTeleportPlayer(FVector(-100, 145, 998), 90, -30); break;
		case 13: CaptureShot(TEXT("interior-window-latch")); break;
		case 14: CaptureTeleportPlayer(FVector(45, 145, 998), -8, -40); break;
		case 17: CaptureShot(TEXT("interior-kitchen-sink")); break;
		case 18:
			PuzzleTwo->GetBoothDoor()->ForceOpenState(true);
			CaptureTeleportPlayer(FVector(185, -170, 98), 180, -15);
			break;
		case 21: CaptureShot(TEXT("interior-pump-panel")); break;
		case 22: CaptureTeleportPlayer(FVector(170, -228, 98), 150, -23); break;
		case 25: CaptureShot(TEXT("interior-pump-side")); break;
		case 26:
		{
			GetNarrative()->SetNightIndex(4);
			NightFour->SetHourActive(true);
			FIGInteractionContext Context;
			Context.Interactor = Player.Get(); Context.HoldProgress = 1.f;
			Context.TargetActor = NightFour->GetTransferPump();
			IIGInteractable::Execute_CompleteInteraction(NightFour->GetTransferPump(), Context);
			CaptureTeleportPlayer(FVector(185,-170,98),180,-15);
			if (NightFour->GetPumpLampMask() != 5) { FailProbe(TEXT("펌프 고장등이 켜지지 않음")); return; }
			break;
		}
		case 28: CaptureShot(TEXT("interior-pump-fault")); break;
		case 35:
		{
			if (NightFour->GetPumpLampMask() != 1) { FailProbe(TEXT("인터록 해제 뒤 고장등이 남음")); return; }
			FIGInteractionContext Context;
			Context.Interactor = Player.Get(); Context.HoldProgress = 1.f;
			for (AIGMissingFloorEvidence* Control : {NightFour->GetCleaningDrain(), NightFour->GetFloatBypass(), NightFour->GetTransferPump()})
			{
				Context.TargetActor = Control;
				IIGInteractable::Execute_CompleteInteraction(Control, Context);
			}
			if (NightFour->GetPumpLampMask() != 3 || !NightFour->IsWaterMaskPlaying()) { FailProbe(TEXT("펌프 운전 표시와 실제 소리가 다름")); return; }
			break;
		}
		case 38: CaptureShot(TEXT("interior-pump-running")); break;
		case 39:
			NightFour->SetHourActive(false);
			if (NightFour->GetPumpLampMask() != 1) { FailProbe(TEXT("시간 종료 뒤 운전등이 남음")); return; }
			CaptureTeleportPlayer(FVector(105, 182, 998), 0, -59);
			break;
		case 43: CaptureShot(TEXT("interior-sink-drain")); break;
		case 44:
			GetWorldTimerManager().ClearTimer(ArrivalCaptureTimer);
			UE_LOG(LogTemp, Display, TEXT("INTERIOR_CAPTURE PASS shots=9 production=1 pump_idle_fault_recovery_run_stop=1"));
			RequestExit(false);
			break;
		default: break;
		}
		return;
	}
	// 새 설비의 앞·옆면을 실제 플레이 화면에서 확인한다.
	if (FParse::Param(FCommandLine::Get(), TEXT("IGFixtureAudit")))
	{
		switch (ArrivalCaptureStep++)
		{
		case 0:
			PuzzleOne->SetHourActive(true);
			PuzzleTwo->SetHourActive(true);
			PuzzleTwo->GetBoothDoor()->ForceOpenState(true);
			CaptureTeleportPlayer(FVector(505, -285, 98), -90, -8);
			break;
		case 5: CaptureTeleportPlayer(FVector(75, -223, 98), 90, -70); break;
		case 7: CaptureShot(TEXT("utility-booth-valve")); break;
		case 8: CaptureTeleportPlayer(FVector(505, -285, 98), -90, -8); break;
		case 9: CaptureShot(TEXT("utility-meter-wide")); break;
		case 10: CaptureTeleportPlayer(FVector(542, -300, 98), -90, -8); break;
		case 13: CaptureShot(TEXT("utility-meter-close")); break;
		case 14: CaptureTeleportPlayer(FVector(150, -189, 98), 90, -34); break;
		case 17: CaptureShot(TEXT("utility-booth-front")); break;
		case 18: CaptureTeleportPlayer(FVector(190, -182, 98), 118, -35); break;
		case 21: CaptureShot(TEXT("utility-booth-side")); break;
		case 22: CaptureTeleportPlayer(FVector(5, 305, 1298), -90, -12); break;
		case 25: CaptureShot(TEXT("utility-tank-steel")); break;
		case 26: CaptureTeleportPlayer(FVector(52, 57, 997), 7, -34); break;
		case 29: CaptureShot(TEXT("utility-countertop")); break;
		case 30:
			CaptureTeleportPlayer(FVector(220, -222, 98), 160, -32);
			break;
		case 33: CaptureShot(TEXT("utility-booth-pump")); break;
		case 34:
			if (FParse::Param(FCommandLine::Get(), TEXT("IGBakeCctv"))) break;
			GetWorldTimerManager().ClearTimer(ArrivalCaptureTimer);
			UE_LOG(LogTemp, Display, TEXT("FIXTURE_CAPTURE PASS shots=8 production=1"));
			RequestExit(false);
			break;
		case 35:
			// 저작용 카메라 위치다. 중력으로 바닥에 떨어지지 않게 이 검사에서만 고정한다.
			Player->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
			Player->GetCharacterMovement()->StopMovementImmediately();
			Player->SetActorEnableCollision(false);
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
			{ if (AHUD* HUD = PC->GetHUD()) HUD->bShowHUD = false; }
			CaptureTeleportPlayer(FVector(490, -255, 165), -30, -25);
			break;
		case 38: CaptureShot(TEXT("cctv-source-entrance"), false); break;
		case 39: CaptureTeleportPlayer(FVector(2000, -460, 166), 180, -12); break;
		case 42: CaptureShot(TEXT("cctv-source-parking"), false); break;
		case 43: CaptureTeleportPlayer(FVector(30, -325, 1036), 180, -18); break;
		case 46: CaptureShot(TEXT("cctv-source-stair"), false); break;
		case 47: CaptureTeleportPlayer(FVector(680, -325, 1040), 180, -13); break;
		case 50: CaptureShot(TEXT("cctv-source-corridor"), false); break;
		case 51:
			GetWorldTimerManager().ClearTimer(ArrivalCaptureTimer);
			UE_LOG(LogTemp, Display, TEXT("FIXTURE_CAPTURE PASS shots=12 production=1 atlas_sources=4"));
			RequestExit(false);
			break;
		default: break;
		}
		return;
	}
	switch (ArrivalCaptureStep++)
	{
	case 0:
		CaptureTeleportPlayer(FVector(-120.0f, -5.0f, 997.0f), 34.0f, -24.0f);
		break;
	case 1:
	case 2:
	case 3:
	case 4:
	case 5:
	case 6:
	case 7:
		// PSO와 셰이더 준비를 마치고 4.6초짜리 챕터 카드가 완전히 사라질 때까지 기다린다.
		break;
	case 8:
		CaptureShot(TEXT("readme/arrival-moving-boxes"));
		break;
	case 9:
		CaptureTeleportPlayer(FVector(-82.0f, -92.0f, 997.0f), -90.0f, -32.0f);
		break;
	case 10:
	case 11:
		break;
	case 12:
		CaptureShot(TEXT("readme/arrival-contract"));
		break;
	case 13:
	case 14:
		break;
	case 15:
	{
		GetWorldTimerManager().ClearTimer(ArrivalCaptureTimer);
		const FString BoxPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(
			FPaths::ProjectDir(), TEXT("Docs/Media/readme/arrival-moving-boxes.png")));
		const FString ContractPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(
			FPaths::ProjectDir(), TEXT("Docs/Media/readme/arrival-contract.png")));
		if (!IFileManager::Get().FileExists(*BoxPath)
			|| !IFileManager::Get().FileExists(*ContractPath))
		{
			UE_LOG(LogTemp, Error, TEXT("MISSINGFLOOR_ARRIVAL_CAPTURE FAIL: screenshot write incomplete"));
			RequestExit(true);
			return;
		}
		UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_ARRIVAL_CAPTURE PASS shots=2 d3d12=1"));
		RequestExit(false);
		break;
	}
	default:
		break;
	}
}

// -- README/밤 캡처 투어 ---------------------------------------------
//
// README에서 설명하는 시스템을 실제로 찍는 18개 연출 구간이다.
// 기존 데모 캡처와 똑같이 정지 화면은 Docs/Media/<name>.png에,
// 연속 프레임은 Saved/NightCapture/<dir>/frame_%05d.png에 남겨
// ffmpeg GIF 조립 경로를 하나로 유지한다.

void AIGListenerGreyboxDirector::StartNightCapture()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (APlayerController* PlayerController = World->GetFirstPlayerController())
	{
		PlayerController->ConsoleCommand(TEXT("DisableAllScreenMessages"), true);
	}
	// 셰이더가 아직 컴파일 중인 재질은 엔진이 격자로 그린다. 프롤로그 캡처는
	// 이것을 이미 막고 있었지만 밤 캡처는 막지 않아서, 같은 커밋에서도 실행에
	// 따라 격자가 찍힌 프레임과 안 찍힌 프레임이 나왔다.
	FAssetCompilingManager::Get().FinishAllCompilation();
	if (GShaderCompilingManager)
	{
		GShaderCompilingManager->FinishAllCompilation();
	}
	// 죽어 가는 서쪽 조명이 계단 정지 화면에서 깜빡이면 안 된다.
	if (AIGPrologueWorldScene* SceneNow =
		const_cast<AIGPrologueWorldScene*>(WorldScene.Get()))
	{
		SceneNow->SuspendCorridorFlicker(true);
	}
	// 손전등은 신발장 위에서 챙겨야 쓸 수 있다. 밤 촬영은 그 저녁을 건너뛰고 들어오므로
	// 챙긴 채 밤을 맞은 것으로 둔다. 안 그러면 밤 시작이 켜 주는 손전등이 없어서 계량기함처럼
	// 손전등 빛으로 보는 컷이 검게 찍히고, 성능 경로도 실제 밤과 다른 조명으로 잰다.
	if (UIGStoryStateSubsystem* Story = GetGameInstance()
		? GetGameInstance()->GetSubsystem<UIGStoryStateSubsystem>()
		: nullptr)
	{
		Story->AddState(UIGFlashlightComponent::GetOwnershipTag());
	}
	if (AIGPlayerCharacter* PlayerCharacter = Player.Get())
	{
		if (UIGFlashlightComponent* Torch = PlayerCharacter->GetFlashlight())
		{
			Torch->RefreshOwnership();
			Torch->SetOn(true);
		}
	}

	int32 StartStep = 0;
	FParse::Value(
		FCommandLine::Get(),
		TEXT("IGNightCaptureStartStep="),
		StartStep);
	EnterCaptureStep(FMath::Clamp(StartStep, 0, 19));
	if (StartStep > 0)
	{
		// 아트 검수용으로 바로 들어가도 일반 밤 카드가 페이드되는 중에 시작한다.
		// 시간이 걸린 동작은 그 카드 뒤로 미뤄서 카드를 찍지 않게 한다.
		CaptureStepSeconds = StartStep == 18 ? -8.0f : -4.0f;
		if (APlayerController* PlayerController =
			World->GetFirstPlayerController())
		{
			if (AHUD* Hud = PlayerController->GetHUD())
			{
				// 포획 검수는 실제 HUD가 연출 중 스스로 숨는지까지 확인한다.
				// 트레일러 촬영(-IGTrailerNoHud)은 화면 글자 없이 찍는다.
				Hud->bShowHUD = StartStep == 18
					&& !FParse::Param(FCommandLine::Get(), TEXT("IGTrailerNoHud"));
			}
		}
	}
	GetWorldTimerManager().SetTimer(
		CaptureTimer,
		this,
		&AIGListenerGreyboxDirector::AdvanceNightCapture,
		0.04f,
		true);
}

namespace IGNightHistogram
{
	/** 프레임을 재기 전에 지점을 어떻게 세팅할지. */
	enum class ESetup : uint8
	{
		/** 손전등 끔, 존재는 멀리 세워 둔다. 만든 그대로의 복도. */
		DarkCorridor,
		/** 손전등 켬, 빔을 따라 내려다본다. V1의 먼지 입자가 여기 산다. */
		BeamDust,
		/** 손전등 끔, 존재가 가까이 있고 림 라이트만 받는다. */
		EntityRim,
		/** 손전등 켬, 5층 공동 벽을 마주 본다. */
		CavityWall,
		/** 손전등 켬, 5층의 쌓인 분진과 끌린 흔적 위. */
		ResidueFifthFloor,
		/** 손전등 켬, 복도 러너와 계량기함 녹 위. */
		ResidueCorridor,
		/** 추격 후처리를 최대 압력으로. */
		ChasePost,
		/** 큰 소음 보고가 있어서 파문 링이 화면에 있다. */
		RippleRing,
		/**
		 * 손전등 켬, 그 외에는 아무것도 없다. 분진 흔적 세팅은 공기에도 먼지 교란을 넣는데,
		 * 지점이 먼지를 보여 주려고 있을 때는 맞지만 바닥 머티리얼을 읽으려고 있을 때는 틀리다.
		 * 렌즈와 판정할 표면 사이에 입자가 끼기 때문이다.
		 */
		SurfaceReading
	};

	struct FPoint
	{
		const TCHAR* Name = TEXT("");
		ESetup Setup = ESetup::DarkCorridor;
		FVector PlayerLocation = FVector::ZeroVector;
		float PlayerYaw = 0.0f;
		float PlayerPitch = 0.0f;
		/** 휘도 5% 미만 픽셀의 비율. */
		float ShadowMinimum = 0.0f;
		float ShadowMaximum = 1.0f;
		/** 휘도 98% 초과 픽셀의 비율. */
		float HighlightMaximum = 1.0f;
		/**
		 * HUD는 한 지점만 빼고 모두 끈다. §11 V4는 소음 파문을 화면 가장자리 호로 그리므로
		 * 설계상 HUD 요소이고, HUD를 숨기고 재면 빈 복도를 재는 셈이다.
		 * 다른 곳에서는 프레임에 걸린 자막이 제 픽셀을 양쪽 꼬리에 세어 넣으므로 꺼 둔다.
		 */
		bool bShowHud = false;
	};

	// 9월 11일부터 복도 서쪽 등 하나만 남는다. 구형 기준은 꺼진 등 아래의
	// 존재와 빛이 없는 동쪽 벽을 측정했다. 남아 있는 등·손전등·출입구가 실제로
	// 보이는 시점을 쓰고, 화면과 측정값을 CIRCUIT_REVIEW_20260917에 함께 남긴다.
	// 9월 29일에 밤 비네트를 0.46에서 0.28로 줄였다. 0.46으로 되돌려 재면 11지점이
	// 9월 28일 값으로 돌아와서, 조명은 그대로이고 화면 가장자리만 밝아졌다는 것을
	// 확인했다(2026-09-30). 벗어난 지점은 그 차이만큼 밴드를 폭 그대로 내렸다.
	// 10월 19일에 4층 복도 창 넷으로 드는 골목 빛을 더하고(§11 V1 ⑥) 복도 벽 도장을 시안 색
	// #D5CEBE 쪽으로 올렸다. 손전등을 끈 복도가 98% 검은 화면이던 것을 일부러 바꾼 것이라, 복도
	// 여섯 지점은 그날 실측으로 밴드를 옮겼다. 노출 잠금·비네트·손전등은 그대로이고 4층 밖
	// 다섯 지점은 값이 같다.
	// 10월 27일에 필름 토를 0.53에서 0.425로 낮추고 국소 노출 디테일·대비를 기본값으로 돌렸다(어두운 복도에서 인물과
	// 문틀이 한 덩어리가 되지 않게). 토만 0.53으로 되돌려 재면 실내 아홉 지점 가운데 여섯이 밴드 안으로 돌아오고 셋도
	// 1~2%p만 벗어나, 실내 변화는 대부분 토 때문이었다. 10월 28일에는 흐린 하늘 돔의 구름을 밝혀 옥상 두 지점이 더
	// 밝아졌다. 밝아진 암부를 출시 화면으로 삼아 열 지점을 그날 실측으로 폭 그대로 옮겼다(철계단은 밴드 안).
	const FPoint Points[] =
	{
		{
			// 2026-09-30 실측 0.9825(비네트 0.46일 때 0.9893). 창빛과 벽 도장을 바꾼 뒤 2026-10-19
			// 실측 0.3577. 가까운 문과 창 사이 벽, 복도 끝이 갈려 보이고 화면의 3분의 1 남짓만 5% 아래다.
			// 필름 토를 낮춘 뒤 2026-10-28 실측 0.2176.
			TEXT("corridor_dark"), ESetup::DarkCorridor,
			FVector(-245.0f, -305.0f, 997.0f), 0.0f, -10.0f,
			0.209f, 0.227f, 0.010f
		},
		{
			// 2026-09-28 실측 0.8209. 9월 17일 기준(0.72) 때 복도 창은 남색 단색이었다.
			// 이제 건너편 빌라가 비치고, 04:30에는 그 집 창이 거의 다 꺼져 있다.
			// 비네트를 줄인 뒤 2026-09-30 실측 0.7705. 창빛을 더한 뒤 2026-10-19 실측 0.2723, 벽 도장을
			// 올린 뒤 0.2439.
			// 필름 토를 낮춘 뒤 2026-10-28 실측 0.1571.
			TEXT("beam_dust"), ESetup::BeamDust,
			FVector(-60.0f, -305.0f, 997.0f), 0.0f, -6.0f,
			0.112f, 0.202f, 0.010f
		},
		{
			TEXT("entity_rim"), ESetup::EntityRim,
			// 남아 있는 서쪽 등 X=-180 아래에 존재를 둔다. 검수용 보조광은 없다.
			// 2026-09-30 실측 0.9504(비네트 0.46일 때 0.9579). 2026-10-19부터는 창으로 드는
			// 골목 빛이 옆에서 비춰 림만이 아니라 몸의 자세가 읽힌다. 벽 도장을 올린 뒤 실측 0.4559.
			// 필름 토를 낮춘 뒤 2026-10-28 실측 0.2474.
			FVector(80.0f, -305.0f, 997.0f), 180.0f, -18.0f,
			0.230f, 0.264f, 0.010f
		},
		{
			// 2026-09-28 실측 0.4207. 9월 17일 기준(0.38)보다 손전등 둘레가 조금
			// 어둡다. 그 사이 창밖 풍경·가로등·옥상 원경을 바꿨고, 층별 조명 구역을
			// 끄고 재도 같은 값이다. 비네트를 줄인 뒤 2026-09-30 실측 0.3562.
			// 필름 토를 낮춘 뒤 2026-10-28 실측 0.1969.
			TEXT("cavity_wall"), ESetup::CavityWall,
			FVector(120.0f, 700.0f, 1297.0f), 0.0f, -2.0f,
			0.157f, 0.237f, 0.010f
		},
		{
			// 첫 자세는 (60, 760)에서 +X/−Y를 보고 있어서 바닥 흔적 둘이 카메라 뒤에 있었다.
			// 프레임은 칸 벽과 슬래브 자체의 결이어서, 끌린 흔적 머티리얼을 올려도
			// 0.04/255밖에 안 움직였고, 밴드는 흔적과 상관없는 픽셀이 채웠다.
			// 담지 않은 것 이름을 단 지점은 검정이 채우는 밝기 하한과 똑같은 결함이다.
			// 여기서는 카메라가 슬래브 위 161 cm(폰 중심 + 64)에 있고 렌즈는 78°다. 이 구도는
			// 두 흔적 마스크를 이 트랜스폼으로 투영해서 확인한 뒤 확정했다.
			// 끌린 흔적의 100%와 분진 이음매의 99.9%가 프레임에 들어오고,
			// 흔적은 중심 오른쪽에 주제로, 이음매는 그 뒤 북쪽 벽 선을 따라 지난다.
			// X를 215가 아니라 208로 둔 건 지름 34 cm 캡슐이 247의 칸 스터드 면에서 떨어지게 하기 위해서다.
			// 텔레포트는 bNoCheck라서, 관통을 풀어야 하는 폰은 샷 전에 움직이고
			// 조명과 상관없는 이유로 이 프레임을 재현할 수 없게 된다.
			// 밴드는 별관 바닥이 제대로 매핑된 뒤에 다시 쟀다. 이전 0.30..0.52는
			// M_ConcreteDark_X가 수평 슬래브에서 텍스처를 한 줄로 늘려 밝은
			// 띠를 만들던 시절의 값이고, 바닥이 실제 콘크리트 분포를 되찾자
			// 0.6387로 올라갔다. 프레임이 바닥으로 가득 찬 시점이라 암부 비율이
			// 높은 것이 정상이다.
			// 필름 토를 낮춘 뒤 2026-10-28 실측 0.4634.
			TEXT("residue_fifth_floor"), ESetup::ResidueFifthFloor,
			FVector(208.0f, 600.0f, 1297.0f), 125.0f, -38.0f,
			0.353f, 0.573f, 0.010f
		},
		{
			// 2026-09-28 실측 0.4215. 9월 17일(0.37) 뒤로 복도 창이 남색 단색에서
			// 불 꺼진 건너편 빌라로 바뀌었다. 04:30에는 401호 문 아래 빛줄이
			// 프레임 왼쪽에 들어온다. 비네트를 줄인 뒤 2026-09-30 실측 0.3714.
			// 창빛을 더한 뒤 2026-10-19 실측 0.2100, 벽 도장을 올린 뒤 0.2032.
			// 필름 토를 낮춘 뒤 2026-10-28 실측 0.1057.
			TEXT("residue_corridor"), ESetup::ResidueCorridor,
			FVector(80.0f, -300.0f, 997.0f), 190.0f, -34.0f,
			0.066f, 0.146f, 0.010f
		},
		{
			// 창빛을 더한 뒤 2026-10-19 실측 0.3925, 벽 도장을 올린 뒤 0.3820. 예전 밴드(0.90..0.98)와
			// 같은 폭으로 둔다.
			// 필름 토를 낮춘 뒤 2026-10-28 실측 0.2661.
			TEXT("chase_post"), ESetup::ChasePost,
			FVector(200.0f, -305.0f, 997.0f), 180.0f, -3.0f,
			0.226f, 0.306f, 0.010f
		},
		{
			// 복도를 가로질러서가 아니라 따라 내려다본다. yaw 90에서는 플레이어가 북쪽 벽에서 70 cm 떨어져
			// 프레임이 석고 클로즈업이 되고, 91%가 검정으로 측정되어 파문에 대해 아무것도 알려 주지 못했다.
			// 2026-09-29: 겨눈 것이 없으면 화면 가운데 괄호를 그리지 않게 되면서
			// 밝은 픽셀이 조금 줄었다(0.9981). 링 자체는 그대로라 위쪽만 넓힌다.
			// 창빛과 벽 도장을 바꾼 뒤 2026-10-19 실측 0.3095. 같은 폭으로 가운데에 둔다.
			// 필름 토를 낮춘 뒤 2026-10-28 실측 0.1884.
			TEXT("ripple_ring"), ESetup::RippleRing,
			FVector(-40.0f, -305.0f, 997.0f), 0.0f, -3.0f,
			0.174f, 0.203f, 0.010f, /*bShowHud=*/true
		},
		{
			// §11 규칙 2는 「어느 바닥을 고르느냐」를 선택으로 만든다. 그
			// 선택은 표면이 눈으로 구분될 때에만 존재하므로, 소리가 갈리는
			// 두 바닥에도 프레임이 있어야 한다. 계단은 X=-277.5 수직통로를
			// +Y로 오르고, 카메라는 상단 착지에서 -Y로 내려다본다 — 디딤판
			// 윗면이 프레임을 채우는 유일한 각도다.
			// -42°는 계단통 전체를 담았지만 디딤판 하나가 화면에서 8px이라
			// 트레드 무늬를 판정할 수 없었다. -65°는 바로 아래 서너 단을
			// 크게 잡는다 — 밟기 전에 실제로 내려다보는 각도이기도 하다.
			// 실측 0.1130 / 0.1136. 계단통은 좁고 벽이 빛을 되돌려 주어서 밝은
			// 편이다. 0.00~1.00은 저작 전 자리표시였고 그 상태로는 아무것도
			// 걸러내지 못한다. 필름 토를 낮춘 뒤 2026-10-28 실측 0.1021로 밴드 안이다.
			TEXT("steel_stair"), ESetup::SurfaceReading,
			FVector(-277.5f, 190.0f, 1297.0f), 270.0f, -65.0f,
			0.02f, 0.21f, 0.010f
		},
		{
			// 옥상 route 슬래브의 상단면은 Z=1200이고 서쪽 구간이 가장 넓다.
			// 계단통과 달리 여기에는 빛을 되돌려 줄 벽이 없다. -38°에서는
			// 프레임의 87%가 5% 미만이었고 빔은 우하단 모서리에만 걸렸다 —
			// 밝기 문제가 아니라 시선과 빔이 만나지 않는 구도의 문제다.
			// 발 앞으로 내리면 빔 안쪽에서 도막을 읽을 수 있다.
			TEXT("rooftop_deck"), ESetup::SurfaceReading,
			// (0,-40)은 360cm 물탱크 받침대 내부라 기존 프레임에는 검은 안쪽 면과
			// 잘린 손전등 모서리만 보였다. 폭 160cm 서쪽 보행 슬래브에서 정비 통로를
			// 따라 바라보도록 옮긴다.
			// 옥상은 빛을 되돌려 줄 벽이 없어서 손전등이 닿는 자리 말고는 전부
			// 떨어진다. 암부 비율이 높은 것이 정상이다. 9월 17일에는 0.5935였는데,
			// 그때 오른쪽을 채우던 남색 판이 불 꺼진 동네 원경으로 바뀌어
			// 2026-09-28 실측 0.7573이다. 비네트를 줄인 뒤 2026-09-30 실측 0.6919.
			// 필름 토를 낮추고 흐린 하늘 돔의 구름을 밝힌 뒤 2026-10-28 실측 0.3099. 하늘 돔은 스카이라이트가
			// 하늘로 잡는 면이라 구름을 밝히면 옥상 주변광도 오른다.
			FVector(-410.0f, -40.0f, 1297.0f), 90.0f, -34.0f,
			0.210f, 0.410f, 0.010f
		},
		{
			// 옥상에서 동쪽을 본다. 아파트 단지 윤곽이 지평선의 도시 불빛과 해 뜨기
			// 전의 푸른 기를 등지고 검게 서 있어야 한다. 2026-09-28 실측으로 하늘빛
			// 띠가 없을 때 0.998, 띠 세기 0.15에서 0.963, 지금의 0.2에서 0.885였다.
			// 띠가 꺼지거나 원경이 사라지면 위로, 원경이 밝게 깔리면 아래로 벗어난다.
			// 비네트를 줄인 뒤 2026-09-30 실측 0.8576.
			// 흐린 하늘 돔(10-27)과 밝힌 구름(10-28) 뒤 실측 0.6272. 아파트 윤곽 뒤로 구름이 밝게 깔려 암부가
			// 줄었다. 필름 토를 0.53으로 되돌려도 0.6334라 이 지점은 하늘 때문이다.
			TEXT("rooftop_skyline"), ESetup::DarkCorridor,
			FVector(150.0f, -200.0f, 1297.0f), 0.0f, 2.0f,
			0.582f, 0.672f, 0.010f
		}
	};

	constexpr int32 PointCount = UE_ARRAY_COUNT(Points);

	/** §11 V5 luminance thresholds. */
	constexpr float ShadowThreshold = 0.05f;
	constexpr float HighlightThreshold = 0.98f;

	/**
	 * 루멘과 TSR은 둘 다 수렴할 프레임이 필요하다. 시간 히스토리가 자리 잡기 전에는
	 * 만든 프레임보다 어둡게 읽힌다. 일찍 재면 모든 그림자 하한이
	 * 엉뚱한 이유로 조용히 통과한다.
	 */
	constexpr float SettleSeconds = 4.0f;
	constexpr float TickSeconds = 0.04f;

	/**
	 * 요청한 프레임이 도착하는 데 허용하는 시간. 이게 없으면 아예 렌더할 수 없는 실행
	 * (예를 들어 -nullrhi)이 이유를 말하지 않고 멈춘다. 멈춤은 실패보다 나쁜 답이다.
	 */
	constexpr float ShotTimeoutSeconds = 20.0f;
}

void AIGListenerGreyboxDirector::StartHistogramSweep()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	// 광량을 재는 동안 구역 연출이 등을 끄거나 포획이 시점을 방으로 돌리지 않게 한다.
	for (TActorIterator<AIGZoneTrigger> It(World); It; ++It) It->SetActorEnableCollision(false);
	if (NightOneBeats) GetWorldTimerManager().ClearAllTimersForObject(NightOneBeats.Get());

	if (APlayerController* PlayerController = World->GetFirstPlayerController())
	{
		PlayerController->ConsoleCommand(TEXT("DisableAllScreenMessages"), true);
		if (AHUD* Hud = PlayerController->GetHUD())
		{
			// HUD는 조명 주장에 포함되지 않는다. 프레임에 걸린 자막은
			// 제 픽셀을 양쪽 꼬리에 세어 넣는다.
			Hud->bShowHUD = false;
		}
	}
	// 깜빡이는 조명은 어느 프레임에 걸렸느냐에 따라 모든 측정을 동전 던지기로 만든다.
	if (AIGPrologueWorldScene* SceneNow =
		const_cast<AIGPrologueWorldScene*>(WorldScene.Get()))
	{
		SceneNow->SuspendCorridorFlicker(true);
	}

	HistogramFailures = 0;
	HistogramMeasured = 0;
	bHistogramShotPending = false;
	// 스크린샷 파이프라인은 실제로 캡처한 프레임을 넘겨 준다.
	// 스왑 체인이 없을 때 존재하는 프레임은 그것뿐이다.
	HistogramScreenshotHandle =
		UGameViewportClient::OnScreenshotCaptured().AddUObject(
			this,
			&AIGListenerGreyboxDirector::HandleHistogramScreenshot);
	EnterHistogramPoint(0);
	GetWorldTimerManager().SetTimer(
		HistogramTimer,
		this,
		&AIGListenerGreyboxDirector::AdvanceHistogramSweep,
		IGNightHistogram::TickSeconds,
		true);
}

void AIGListenerGreyboxDirector::EnterHistogramPoint(const int32 PointIndex)
{
	HistogramPointIndex = PointIndex;
	HistogramPointSeconds = 0.0f;
	if (!IGNightHistogram::Points || PointIndex < 0
		|| PointIndex >= IGNightHistogram::PointCount)
	{
		return;
	}

	const IGNightHistogram::FPoint& Point = IGNightHistogram::Points[PointIndex];
	AIGPlayerCharacter* PlayerCharacter = Player.Get();
	AIGListenerEntity* EntityActor = Entity.Get();
	UIGFlashlightComponent* Torch = PlayerCharacter
		? PlayerCharacter->GetFlashlight()
		: nullptr;
	UWorld* World = GetWorld();

	CaptureTeleportPlayer(Point.PlayerLocation, Point.PlayerYaw, Point.PlayerPitch);

	if (APlayerController* PlayerController = World
		? World->GetFirstPlayerController()
		: nullptr)
	{
		if (AHUD* Hud = PlayerController->GetHUD())
		{
			Hud->bShowHUD = Point.bShowHud;
		}
	}

	// 존재는 기본으로 프레임 밖에 세워 둔다. 보이게 하려는 지점은 둘뿐이다.
	if (EntityActor)
	{
		EntityActor->SetDormant(true);
		EntityActor->SetActorHiddenInGame(true);
		CaptureParkEntity(FVector(640.0f, -305.0f, 960.0f), 180.0f);
	}
	if (Torch)
	{
		Torch->SetAvailable(true);
		Torch->SetOn(false);
	}
	if (UIGMissingFloorAudioSubsystem* AudioDirector = World
		? World->GetSubsystem<UIGMissingFloorAudioSubsystem>()
		: nullptr)
	{
		AudioDirector->SetThreatState(EIGAudioThreatState::Calm);
	}
	if (UIGStressComponent* Stress = PlayerCharacter
		? PlayerCharacter->GetStress()
		: nullptr)
	{
		Stress->SetThreatPressure(0.0f);
	}

	switch (Point.Setup)
	{
	case IGNightHistogram::ESetup::DarkCorridor:
		break;

	case IGNightHistogram::ESetup::SurfaceReading:
		if (Torch)
		{
			Torch->SetOn(true);
		}
		break;

	case IGNightHistogram::ESetup::BeamDust:
	case IGNightHistogram::ESetup::CavityWall:
	case IGNightHistogram::ESetup::ResidueFifthFloor:
	case IGNightHistogram::ESetup::ResidueCorridor:
		if (Torch)
		{
			Torch->SetOn(true);
		}
		// 흔적과 빔 지점에는 위층 사람의 길이 공중에 있어야 한다.
		// 안 그러면 두 분진 시스템이 보여 주려는 대상 없이 측정된다.
		if (UIGDustSubsystem* Dust = World
			? World->GetSubsystem<UIGDustSubsystem>()
			: nullptr)
		{
			const FVector Ahead = Point.PlayerLocation
				+ FRotator(0.0f, Point.PlayerYaw, 0.0f).Vector() * 220.0f;
			Dust->ReportDisturbance(Ahead, 1.0f);
			// 실제 발자국은 플레이어 중심에서 88cm 아래에 찍힌다(IGPlayerCharacter).
			// 끌림은 존재의 캡슐 중심 58cm에서 18cm 아래다(IGListenerEntity).
			// 촬영 좌표는 높이 96cm인 플레이어 중심이므로 같은 바닥 높이로 맞춘다.
			constexpr float FootprintDrop = 88.0f;
			constexpr float DragDrop = 96.0f - (58.0f - 18.0f);
			Dust->ReportSettledPrint(
				Ahead - FVector(0.0f, 0.0f, DragDrop),
				Point.PlayerYaw,
				EIGDustPrintKind::Drag);
			Dust->ReportSettledPrint(
				Point.PlayerLocation
					+ FRotator(0.0f, Point.PlayerYaw, 0.0f).Vector() * 120.0f
					- FVector(0.0f, 0.0f, FootprintDrop),
				Point.PlayerYaw,
				EIGDustPrintKind::Footfall);
		}
		break;

	case IGNightHistogram::ESetup::EntityRim:
		// 프레임을 채울 만큼 가깝되 포획 반경을 건드리지 않을 만큼 멀게.
		CaptureParkEntity(
			Point.PlayerLocation
				+ FRotator(0.0f, Point.PlayerYaw, 0.0f).Vector() * 260.0f
				- FVector(0.0f, 0.0f, 39.0f),
			Point.PlayerYaw + 180.0f);
		if (EntityActor) EntityActor->SetActorHiddenInGame(false);
		break;

	case IGNightHistogram::ESetup::ChasePost:
		if (UIGStressComponent* Stress = PlayerCharacter
			? PlayerCharacter->GetStress()
			: nullptr)
		{
			Stress->SetThreatPressure(0.95f);
		}
		if (UIGMissingFloorAudioSubsystem* AudioDirector = World
			? World->GetSubsystem<UIGMissingFloorAudioSubsystem>()
			: nullptr)
		{
			AudioDirector->SetThreatState(EIGAudioThreatState::Chasing);
		}
		break;

	case IGNightHistogram::ESetup::RippleRing:
		// 파문은 짧게 사라진다. 노출이 안정된 뒤 촬영 직전에 소리를 낸다.
		break;

	default:
		break;
	}
}

void AIGListenerGreyboxDirector::AdvanceHistogramSweep()
{
	// 샷이 날아가는 동안에는 델리게이트가 훑기을 쥔다.
	// 다른 샷을 또 요청하면 한 지점을 다른 지점의 프레임으로 재게 된다.
	if (bHistogramShotPending)
	{
		HistogramShotWaitSeconds += IGNightHistogram::TickSeconds;
		if (HistogramShotWaitSeconds < IGNightHistogram::ShotTimeoutSeconds)
		{
			return;
		}
		// 아무것도 렌더되지 않으니 잴 수도 없다. 무한정 기다리지 말고 그렇다고 말한다.
		// 멈춘 훑기은 느린 기계처럼 보이고, 실패한 훑기은 실제로 있는 문제인 없는 RHI처럼 보인다.
		UE_LOG(
			LogTemp,
			Error,
			TEXT("MISSINGFLOOR_V5 FAIL: no frame arrived for point %s within "
				"%.0f s. The sweep needs a real RHI — run it with "
				"-RenderOffScreen -d3d12 and never with -nullrhi."),
			IGNightHistogram::Points[
				FMath::Clamp(HistogramPointIndex, 0, IGNightHistogram::PointCount - 1)].Name,
			IGNightHistogram::ShotTimeoutSeconds);
		GetWorldTimerManager().ClearTimer(HistogramTimer);
		UGameViewportClient::OnScreenshotCaptured().Remove(
			HistogramScreenshotHandle);
		FPlatformMisc::RequestExit(false);
		return;
	}
	const float PreviousSeconds = HistogramPointSeconds;
	HistogramPointSeconds += IGNightHistogram::TickSeconds;
	const float RippleStartSeconds = IGNightHistogram::SettleSeconds - 0.2f;
	if (HistogramPointIndex >= 0 && HistogramPointIndex < IGNightHistogram::PointCount
		&& PreviousSeconds < RippleStartSeconds && HistogramPointSeconds >= RippleStartSeconds
		&& IGNightHistogram::Points[HistogramPointIndex].Setup == IGNightHistogram::ESetup::RippleRing
		&& NoiseSubsystem)
	{
		// 파문이 나타나는 0.1초를 기다리고, 사라지기 전에 찍는다.
		const IGNightHistogram::FPoint& Point = IGNightHistogram::Points[HistogramPointIndex];
		NoiseSubsystem->SetGlobalMasking(0.0f);
		NoiseSubsystem->ReportNoise(Point.PlayerLocation + FRotator(0.f, Point.PlayerYaw, 0.f).Vector()*90.f, 1.f, Player.Get());
	}
	if (HistogramPointSeconds < IGNightHistogram::SettleSeconds)
	{
		return;
	}
	if (HistogramPointIndex < 0
		|| HistogramPointIndex >= IGNightHistogram::PointCount)
	{
		GetWorldTimerManager().ClearTimer(HistogramTimer);
		UGameViewportClient::OnScreenshotCaptured().Remove(
			HistogramScreenshotHandle);
		return;
	}

	// 지점마다 프레임을 남겨서, 나중에 아트 검수를 할 때 엔진을 다시 돌리지 않고도 볼 수 있게 한다.
	// 잰 프레임이 곧 캡처한 프레임이라 숫자와 그림이 늘 맞는다.
	//
	// 요청에는 일부러 파일 이름을 안 넣는다. UGameViewportClient는 OnScreenshotCaptured에
	// 바인딩된 게 **없을 때만** PNG를 쓴다. 엔진 주석도 「델리게이트가 걸려 있으면
	// 파일을 디스크에 쓰는 대신 그걸 터진다」고 한다. 이 훑기은 픽셀을 재려고 바인딩해야 하니
	// 파일은 우리가 쓴다. WriteHistogramFrame이 숫자가 나온 그 비트맵으로 그걸 한다.
	// 여기서 경로를 넘기면 아무 일도 조용히 일어나지 않는다.
	bHistogramShotPending = true;
	HistogramShotWaitSeconds = 0.0f;
	// bShowUI는 true로 둔다. 정해 둔 밴드는 UI를 합성한 프레임으로 쟀고,
	// ripple_ring은 정확히 HUD 요소를 캡처하려고 있다.
	FScreenshotRequest::RequestScreenshot(/*bInShowUI=*/true);
}

void AIGListenerGreyboxDirector::WriteHistogramFrame(
	const TCHAR* PointName,
	const int32 Width,
	const int32 Height,
	const TArray<FColor>& Colors) const
{
	const FString Path = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(
			FPaths::ProjectDir(),
			FString::Printf(TEXT("Docs/Media/v5-%s.png"), PointName)));
	// 비트맵은 sRGB의 BGRA8로 오고, 알파는 뷰포트 클라이언트가 브로드캐스트 전에 이미 255로 강제했다.
	const FImageView Frame(Colors.GetData(), Width, Height);
	if (!FImageUtils::SaveImageByExtension(*Path, Frame))
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("MISSINGFLOOR_V5 FAIL: point %s measured but its frame could "
				"not be written: %s"),
			PointName,
			*Path);
		return;
	}
	UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_V5 frame: %s"), *Path);
}

void AIGListenerGreyboxDirector::HandleHistogramScreenshot(
	const int32 Width,
	const int32 Height,
	const TArray<FColor>& Colors)
{
	if (!bHistogramShotPending
		|| HistogramPointIndex < 0
		|| HistogramPointIndex >= IGNightHistogram::PointCount)
	{
		return;
	}
	bHistogramShotPending = false;
	HistogramShotWaitSeconds = 0.0f;

	const IGNightHistogram::FPoint& Point =
		IGNightHistogram::Points[HistogramPointIndex];
	FVector CapturedEye;
	FRotator CapturedView;
	GetWorld()->GetFirstPlayerController()->GetPlayerViewPoint(CapturedEye, CapturedView);
	if (FVector::Dist(CapturedEye, Point.PlayerLocation + FVector(0,0,64)) > 25.f
		|| FMath::Abs(FMath::FindDeltaAngleDegrees(CapturedView.Yaw, Point.PlayerYaw)) > 5.f
		|| FMath::Abs(FMath::FindDeltaAngleDegrees(CapturedView.Pitch, Point.PlayerPitch)) > 5.f)
	{
		UE_LOG(LogTemp, Error, TEXT("MISSINGFLOOR_V5 FAIL point=%s 시점 이탈 eye=%s"), Point.Name, *CapturedEye.ToString());
		++HistogramFailures;
	}
	const int32 PixelCount = Colors.Num();
	if (PixelCount <= 0 || Width <= 0 || Height <= 0)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("MISSINGFLOOR_V5 FAIL: point %s captured no pixels; the sweep "
				"needs a real RHI (-RenderOffScreen -d3d12, never -nullrhi)"),
			Point.Name);
		GetWorldTimerManager().ClearTimer(HistogramTimer);
		UGameViewportClient::OnScreenshotCaptured().Remove(
			HistogramScreenshotHandle);
		HistogramFailures = IGNightHistogram::PointCount;
		return;
	}

	// 판정 전에 쓴다. 밴드에서 떨어진 지점이 정확히 누군가 보고 싶어 할 지점이다.
	WriteHistogramFrame(Point.Name, Width, Height, Colors);

	int32 ShadowPixels = 0;
	int32 HighlightPixels = 0;
	for (const FColor& Pixel : Colors)
	{
		// 톤매핑된 sRGB 값에 Rec. 709 휘도를 쓴다. 계약은 플레이어 모니터에서 지각되는 밝기에 관한 것이고
		// 필름 커브 이전의 장면 복사량도, 채널 하나도 아니다.
		const float Luma =
			(0.2126f * Pixel.R + 0.7152f * Pixel.G + 0.0722f * Pixel.B) / 255.0f;
		if (Luma < IGNightHistogram::ShadowThreshold)
		{
			++ShadowPixels;
		}
		else if (Luma > IGNightHistogram::HighlightThreshold)
		{
			++HighlightPixels;
		}
	}
	const float Shadow = static_cast<float>(ShadowPixels) / PixelCount;
	const float Highlight = static_cast<float>(HighlightPixels) / PixelCount;

	// 프레임이 전부 검은 건 어두운 프레임이 아니라 잘못 읽은 것이다.
	// 그러면 표의 모든 그림자 하한이 엉뚱한 이유로 만족된다.
	// 이걸 거부하는 게 이 훑기이 가짜 통과를 보고하지 않게 막았다.
	if (Shadow >= 0.9995f)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("MISSINGFLOOR_V5 FAIL point=%s frame is entirely black "
				"(%d pixels); nothing rendered, so nothing was measured"),
			Point.Name,
			PixelCount);
		++HistogramFailures;
	}
	else
	{
		const bool bShadowInBand =
			Shadow >= Point.ShadowMinimum && Shadow <= Point.ShadowMaximum;
		const bool bHighlightInBand = Highlight <= Point.HighlightMaximum;
		++HistogramMeasured;
		if (bShadowInBand && bHighlightInBand)
		{
			UE_LOG(
				LogTemp,
				Display,
				TEXT("MISSINGFLOOR_V5 point=%s shadow=%.4f (%.2f..%.2f) "
					"highlight=%.4f (max %.3f) pixels=%d OK"),
				Point.Name,
				Shadow,
				Point.ShadowMinimum,
				Point.ShadowMaximum,
				Highlight,
				Point.HighlightMaximum,
				PixelCount);
		}
		else if (bHistogramReportOnly)
		{
			// 저작 패스: 무엇인지 말하고 판정하지 않는다.
			UE_LOG(
				LogTemp,
				Display,
				TEXT("MISSINGFLOOR_V5 point=%s shadow=%.4f (%.2f..%.2f) "
					"highlight=%.4f (max %.3f) pixels=%d OUT_OF_BAND"),
				Point.Name,
				Shadow,
				Point.ShadowMinimum,
				Point.ShadowMaximum,
				Highlight,
				Point.HighlightMaximum,
				PixelCount);
		}
		else
		{
			++HistogramFailures;
			UE_LOG(
				LogTemp,
				Error,
				TEXT("MISSINGFLOOR_V5 FAIL point=%s shadow=%.4f (%.2f..%.2f) "
					"highlight=%.4f (max %.3f) pixels=%d"),
				Point.Name,
				Shadow,
				Point.ShadowMinimum,
				Point.ShadowMaximum,
				Highlight,
				Point.HighlightMaximum,
				PixelCount);
		}
	}

	const int32 NextIndex = HistogramPointIndex + 1;
	if (NextIndex < IGNightHistogram::PointCount)
	{
		EnterHistogramPoint(NextIndex);
		return;
	}

	GetWorldTimerManager().ClearTimer(HistogramTimer);
	UGameViewportClient::OnScreenshotCaptured().Remove(HistogramScreenshotHandle);
	if (bHistogramReportOnly)
	{
		// 저작 패스는 아무것도 판정하지 않으니 통과했다고도 하면 안 된다.
		UE_LOG(
			LogTemp,
			Display,
			TEXT("MISSINGFLOOR_V5 REPORT points=%d — bands are authored from "
				"these numbers, never the other way round"),
			HistogramMeasured);
	}
	else if (HistogramFailures == 0)
	{
		UE_LOG(
			LogTemp,
			Display,
			TEXT("MISSINGFLOOR_V5 PASS points=%d shadow_threshold=%.2f "
				"highlight_threshold=%.2f"),
			HistogramMeasured,
			IGNightHistogram::ShadowThreshold,
			IGNightHistogram::HighlightThreshold);
	}
	else
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("MISSINGFLOOR_V5 FAIL points=%d failures=%d"),
			HistogramMeasured,
			HistogramFailures);
	}
	FPlatformMisc::RequestExit(false);
}

void AIGListenerGreyboxDirector::CaptureTeleportPlayer(
	const FVector& Location,
	const float Yaw,
	const float Pitch)
{
	AIGPlayerCharacter* PlayerCharacter = Player.Get();
	if (!PlayerCharacter)
	{
		return;
	}
	PlayerCharacter->TeleportTo(
		Location, FRotator(0.0f, Yaw, 0.0f), false, true);
	if (APlayerController* Controller =
		Cast<APlayerController>(PlayerCharacter->GetController()))
	{
		Controller->SetControlRotation(FRotator(Pitch, Yaw, 0.0f));
	}
}

void AIGListenerGreyboxDirector::CaptureParkEntity(
	const FVector& Location,
	const float Yaw)
{
	if (!Entity)
	{
		return;
	}
	Entity->SetPatrolPoints({Location});
	Entity->ParkForBeat(Location, Yaw);
}

void AIGListenerGreyboxDirector::CaptureShot(const TCHAR* BaseName, bool bShowUI) const
{
	if (bCaptureMetricsOnly)
	{
		UE_LOG(LogIndieGame, Display, TEXT("NIGHT_PERF_POINT %s"), BaseName);
		return;
	}
	// 첫 프레임들이 렌더된 뒤에 재질·PSO 작업이 다시 쌓인다. 스틸마다 그
	// 두 번째 물결을 비우고 찍는다.
	FAssetCompilingManager::Get().FinishAllCompilation();
	if (GShaderCompilingManager)
	{
		GShaderCompilingManager->FinishAllCompilation();
	}
	const FString ScreenshotPath = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(
			FPaths::ProjectDir(),
			FString::Printf(TEXT("Docs/Media/%s.png"), BaseName)));
	if (FParse::Param(FCommandLine::Get(), TEXT("IGFixtureAudit")))
	{
		FVector Eye; FRotator View;
		GetWorld()->GetFirstPlayerController()->GetPlayerViewPoint(Eye, View);
		UE_LOG(LogTemp, Display, TEXT("FIXTURE_VIEW %s eye=%s rotation=%s"), BaseName, *Eye.ToString(), *View.ToString());
	}
	FScreenshotRequest::RequestScreenshot(ScreenshotPath, bShowUI, false);
	UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_CAPTURE shot: %s"), *ScreenshotPath);
}

void AIGListenerGreyboxDirector::CaptureBeginBurst(
	const TCHAR* DirectoryName,
	const float Seconds)
{
	// 성능 검사에서는 같은 동선을 돌되 PNG 읽기·압축·저장 비용을 제외한다.
	if (bCaptureMetricsOnly) { return; }
	CaptureBurstDirectory = FPaths::ConvertRelativePathToFull(FPaths::Combine(
		FPaths::ProjectDir(), TEXT("Saved/NightCapture"), DirectoryName));
	UE_LOG(LogIndieGame, Display, TEXT("NIGHT_CAPTURE_BURST %s"), *CaptureBurstDirectory);
	IFileManager::Get().MakeDirectory(*CaptureBurstDirectory, true);
	CaptureBurstFrame = 0;
	CaptureBurstAccumulator = 0.0f;
	CaptureBurstEndsAt = CaptureStepSeconds + Seconds;
	bCaptureBurstActive = true;
}

void AIGListenerGreyboxDirector::EnterCaptureStep(const int32 StepIndex)
{
	// 한 장면만 다시 찍을 때는 다음 단계로 넘어가는 순간 끝낸다.
	int32 StopAfter = -1;
	if (FParse::Value(FCommandLine::Get(), TEXT("IGNightCaptureStopAfter="), StopAfter)
		&& StopAfter >= 0 && StepIndex > StopAfter)
	{
		UE_LOG(LogTemp, Display, TEXT("NIGHT_CAPTURE_STOP after=%d"), StopAfter);
		RequestExit(false);
		return;
	}
	CaptureStepIndex = StepIndex;
	if (UIGGameInstance* GameInstance = GetGameInstance<UIGGameInstance>())
	{
		GameInstance->SetRuntimeProfileStage(StepIndex);
	}
	CaptureStepSeconds = 0.0f;
	bCaptureActionADone = false;
	bCaptureActionBDone = false;
	bCaptureActionCDone = false;
	bCaptureBurstActive = false;

	switch (StepIndex)
	{
	case 0:
		// 403호 침실 위의 밤 카드, 시간이 시작한 지 몇 초 뒤.
		CaptureParkEntity(FVector(540.0f, -305.0f, 960.0f), 180.0f);
		CaptureTeleportPlayer(AIGPrologueWorldScene::GetPlayerStartLocation(), -128.0f, -6.0f);
		break;
	case 1:
		// 위층 사람이 노크 중이고 복도 정면 끝에 있다. 플레이어는 소화기함 비트 구역
		// (X > 292)의 동쪽에 선다. 그 안에 서 있었더니 사진 찍는 도중에 튜토리얼 전체가 발화했고
		// 캡처 리셋이 다음 정지 화면 둘을 침실에서 찍었다.
		// 낮게 기는 몸과 얼굴이 평소 카메라 높이에서 함께 보이는 거리.
		CaptureParkEntity(FVector(150.0f, -305.0f, 960.0f), 0.0f);
		CaptureTeleportPlayer(FVector(420.0f, -305.0f, 997.0f), 180.0f, -24.0f);
		break;
	case 2:
		// 계단 목을 내려다보며 반 층 참의 카메오를 본다.
		if (Entity)
		{
			Entity->TeleportTo(
				AIGNightOneBeatDirector::GetSightingStagePoint(),
				FRotator(0.0f, 90.0f, 0.0f),
				false,
				true);
			Entity->SetPatrolPoints({AIGNightOneBeatDirector::GetSightingStagePoint()});
			Entity->SetGatherHoldForBeat(true);
		}
		// 4층 참 서쪽 난간에서 내려다본 3.5층 참. 위층 사람은 북쪽 벽에 이마를 댄 채 웅크려
		// 1.5 m 아래, 3 m 앞에 있다.
		CaptureTeleportPlayer(FVector(-522.0f, -272.0f, 997.0f), 90.0f, -38.0f);
		break;
	case 3:
		// 일부러 낸 소리 직후의 소음 파문.
		if (Entity)
		{
			Entity->SetGatherHoldForBeat(false);
		}
		CaptureTeleportPlayer(FVector(60.0f, -305.0f, 997.0f), 0.0f, -4.0f);
		break;
	case 4:
		// 봉쇄된 공동현관과 거부 안내.
		CaptureParkEntity(FVector(540.0f, -305.0f, 960.0f), 180.0f);
		CaptureTeleportPlayer(FVector(630.0f, -295.0f, 92.0f), -90.0f, -6.0f);
		break;
	case 5:
		// P1: 다섯 번째, 이름 없는 다이얼이 있는 계량기함.
		CaptureTeleportPlayer(FVector(505.0f, -300.0f, 92.0f), -62.0f, -10.0f);
		break;
	case 6:
		// P2: 관리실 책상: 대장, 먹지, 모니터.
		//
		// 이 컷의 주어는 「두 기록이 다르다」이므로 서류 두 장이 주인공이어야
		// 한다. 예전 자리는 책상에서 1.1m 떨어져 -25도라 모니터가 화면을
		// 차지하고 정서본과 먹지는 아래로 잘렸다. 책상 앞턱(Y=-137.5)에
		// 닿지 않는 선까지 다가가 두 장의 가운데(X=113)를 내려다본다.
		// 모니터는 위쪽에 남아 관리실이라는 것을 계속 말해 준다.
		CaptureTeleportPlayer(FVector(113.0f, -180.0f, 92.0f), 90.0f, -45.0f);
		break;
	case 7:
		// 버스트: 소화기 낙하. 존재는 쉬게 해서 물리 비트에 사진이 끼어들지 않게 한다.
		if (Entity)
		{
			Entity->SetDormant(true);
		}
		CaptureTeleportPlayer(FVector(20.0f, -300.0f, 997.0f), -17.0f, -30.0f);
		break;
	case 8:
		// 버스트: 듣고-조사하고-추격하고-포획하고-리셋, 1인칭.
		if (Entity)
		{
			Entity->SetDormant(false);
			Entity->TeleportTo(
				// 앞 버스트에서 이미 보여 준 소화기의 서쪽에서 시작한다.
				// 캡처는 그 가라앉은 물리 소품에 낀 캡슐을 찍는 게 아니라 추격을 보여 줘야 한다.
				FVector(150.0f, -305.0f, 960.0f),
				FRotator(0.0f, 180.0f, 0.0f),
				false,
				true);
			Entity->SetPatrolPoints({FVector(150.0f, -305.0f, 960.0f)});
		}
		CaptureTeleportPlayer(FVector(-250.0f, -305.0f, 997.0f), 0.0f, -4.0f);
		break;
	case 9:
		// 새벽, 그리고 황순금이 문 너머로 대답한다.
		//
		// 401호 문 앞 47 cm에서 찍고 있었다. 화각이 78도이므로 그 거리에서
		// 보이는 폭은 76 cm인데 문짝만 84 cm다 — 문틀도, 상인방도, 호수판도
		// 프레임 밖이라 화면에는 무늬 없는 회색 판과 문구멍 하나만 남았다.
		// 「401호 문 너머로 대화하는 장면」이라고 걸어 둔 컷이 문으로 읽히지
		// 않았다. 91 cm까지 물러나면 폭 147 cm·높이 83 cm가 들어와 문틀 양쪽
		// (X -200..-192, -104..-96)과 상인방(Z 1100~1108)이 잡히고, 위로
		// 11도 들면 호수판(Z 1110~1118)까지 프레임에 들어온다. 복도가 130 cm
		// 깊이라 문 전체(208 cm)를 정면으로 담을 방법은 없으므로, 문이라는
		// 것과 401호라는 것을 말해 주는 위쪽을 택한다.
		if (NightPhase)
		{
			NightPhase->CompleteNightGoal();
			NightPhase->ConcludeNight();
		}
		CaptureTeleportPlayer(FVector(-150.0f, -328.0f, 997.0f), 90.0f, 11.0f);
		break;
	case 10:
		// 밤 3의 조명과 HUD로 옥상과 설비실을 검수한다.
		if (NightPhase) { NightPhase->BeginTheHour(3); NightPhase->SetHourPaused(true); }
		if (Entity)
		{
			Entity->SetDormant(true);
		}
		if (NightThree)
		{
			if (AIGSwingDoor* RoofGate = NightThree->GetStairGate())
			{
				RoofGate->ForceOpenState(true);
			}
			if (AIGSwingDoor* AnnexGate = NightThree->GetAnnexGate())
			{
				AnnexGate->ForceOpenState(true);
			}
		}
		CaptureTeleportPlayer(FVector(-277.5f, -175.0f, 1068.0f), 90.0f, 8.0f);
		break;
	case 11:
		// 첫 4.075 m 구간, 탱크 밑동과 난간 사이로 좁다. 계단 옆벽 너머에서 시작해서
		// 문 뒤의 벽이 프레임 절반을 채우지 않고 걸어갈 수 있는 길을 보여 준다.
		CaptureTeleportPlayer(FVector(-150.0f, 220.0f, 1297.0f), 0.0f, -7.0f);
		break;
	case 12:
		// 90도 꺾이는 곳과 별관으로 들어가는 두 번째 실물 방화문.
		CaptureTeleportPlayer(FVector(130.0f, 350.0f, 1297.0f), 90.0f, -6.0f);
		break;
	case 13:
		// 밤 4의 전원 상태에서 물탱크 밸브와 최종 장면을 확인한다.
		if (NightPhase) { NightPhase->RestartTheHour(4); NightPhase->SetHourPaused(true); }
		CaptureTeleportPlayer(FVector(5.0f, 350.0f, 1297.0f), -90.0f, -4.0f);
		break;
	case 14:
		// 1층 관리실 안의 모터, 볼류트, 배관, 선택기.
		CaptureTeleportPlayer(FVector(225.0f, -220.0f, 96.0f), 158.0f, -35.0f);
		break;
	case 15:
		// 다섯 번 때려 콜리전이 사라지기 전의 진짜 가운데 석고보드 면.
		if (NightFour)
		{
			NightFour->SetFinaleCapturePreview(false, false);
		}
		CaptureTeleportPlayer(FVector(50.0f, 700.0f, 1297.0f), 0.0f, -22.0f);
		break;
	case 16:
		// 보드 그립과 지친 작업복이 실제 3D로 읽힐 만큼 가깝게,
		// 플레이어 카메라는 보통 1인칭 조작 아래에 두고.
		if (NightFour)
		{
			NightFour->SetFinaleCapturePreview(true, true);
		}
		CaptureTeleportPlayer(FVector(130.0f, 710.0f, 1297.0f), -90.0f, -4.0f);
		break;
	case 17:
		// M6.5 좌절 안전망은 5회 포획 메모를 실물로 보여 준다.
		// 평소 1인칭 시점에서 바닥을 보면 읽히지만 HUD는 절대 열지 않는다.
		CaptureParkEntity(FVector(540.0f, -305.0f, 960.0f), 180.0f);
		CaptureTeleportPlayer(FVector(-150.0f, -322.0f, 997.0f), 90.0f, -68.0f);
		if (AIGPlayerCharacter* PlayerCharacter = Player.Get())
		{
			// 실제 접근성 설정 범위의 낮은 FOV를 써서 게임플레이 카메라를
			// 바꾸지 않고도 검수 스틸에서 글자가 충분히 읽히게 한다.
			if (UCameraComponent* Camera = PlayerCharacter->GetFirstPersonCamera())
			{
				Camera->SetFieldOfView(68.0f);
			}
		}
		break;
	case 18:
		if (NightPhase) { NightPhase->RestartTheHour(1); NightPhase->SetHourPaused(true); }
		if (Entity) { Entity->SetDormant(true); }
		CaptureTeleportPlayer(FVector(190.f, -305.f, 997.f), 180.f, -12.f);
		CaptureParkEntity(FVector(20.f, -305.f, 960.f), 0.f);
		break;
	case 19:
		// 밤2 403호 문 앞(§8 2-1). 위층 사람은 문 옆 북벽에 옆머리를 대고 엎드려 주먹이 문짝 경첩 쪽 아래에 닿는다.
		// 복도 동쪽에서 위층 사람을 보고, 403호 안에서 문을 밀어 머리에 걸려 서는 것을 본다.
		if (NightPhase) { NightPhase->RestartTheHour(2); NightPhase->SetHourPaused(true); }
		if (Entity) { Entity->SetDormant(false); }
		if (NightTwoBeats) { NightTwoBeats->StageFigureForCapture(); }
		CaptureTeleportPlayer(FVector(250.f, -312.f, 997.f), 180.f, -14.f);
		break;
	default:
		break;
	}
}

void AIGListenerGreyboxDirector::AdvanceNightCapture()
{
	constexpr float TickSeconds = 0.04f;
	CaptureStepSeconds += TickSeconds;

	// 버스트 프레임은 같은 타이머에 얹힌다. 1080p PNG를 쓸 때마다 다음 요청이 멈추니
	// 주기를 고정하면 프레임이 떨어져서 번호에 구멍이 나고,
	// ffmpeg의 이미지 시퀀스 리더는 첫 구멍에서 멈춘다.
	// 앞의 샷이 소비된 뒤에만 요청하면 디스크가 버티는 속도가 얼마든
	// 시퀀스가 끊기지 않는다.
	if (bCaptureBurstActive)
	{
		if (!FScreenshotRequest::IsScreenshotRequested())
		{
			const FString FramePath = FPaths::Combine(
				CaptureBurstDirectory,
				FString::Printf(TEXT("frame_%05d.png"), CaptureBurstFrame++));
			FScreenshotRequest::RequestScreenshot(FramePath, true, false);
			if (FParse::Param(FCommandLine::Get(), TEXT("IGImmersionCapture")))
			{
				UE_LOG(LogTemp, Display, TEXT("IMMERSION_FRAME frame=%d time=%.4f"),
					CaptureBurstFrame - 1, GetWorld()->GetTimeSeconds());
			}
		}
		if (CaptureStepSeconds >= CaptureBurstEndsAt)
		{
			bCaptureBurstActive = false;
		}
	}

	const auto ActionA = [this](const float AtSeconds) -> bool
	{
		if (!bCaptureActionADone && CaptureStepSeconds >= AtSeconds)
		{
			bCaptureActionADone = true;
			return true;
		}
		return false;
	};
	const auto ActionB = [this](const float AtSeconds) -> bool
	{
		if (!bCaptureActionBDone && CaptureStepSeconds >= AtSeconds)
		{
			bCaptureActionBDone = true;
			return true;
		}
		return false;
	};
	const auto ActionC = [this](const float AtSeconds) -> bool
	{
		if (!bCaptureActionCDone && CaptureStepSeconds >= AtSeconds)
		{
			bCaptureActionCDone = true;
			return true;
		}
		return false;
	};
	const auto StepDone = [this](const float AfterSeconds)
	{
		return CaptureStepSeconds >= AfterSeconds;
	};

	AIGPrologueWorldScene* SceneNow =
		const_cast<AIGPrologueWorldScene*>(WorldScene.Get());
	switch (CaptureStepIndex)
	{
	case 0:
		if (ActionA(1.0f))
		{
			CaptureShot(TEXT("night1-card"));
		}
		// 카드 스크림(4.2초)과 기상 복원 내면의 소리가 둘 다 빠질 때까지 여기서 기다려서
		// 이후의 모든 정지 화면이 깨끗한 HUD를 얻게 한다.
		if (StepDone(8.5f))
		{
			EnterCaptureStep(1);
		}
		break;
	case 1:
		if (ActionA(0.9f))
		{
			CaptureShot(TEXT("night1-listener-corridor"));
		}
		if (StepDone(1.4f))
		{
			EnterCaptureStep(2);
		}
		break;
	case 2:
		if (ActionA(0.9f))
		{
			CaptureShot(TEXT("night1-stair-sighting"));
		}
		if (StepDone(1.4f))
		{
			EnterCaptureStep(3);
		}
		break;
	case 3:
		if (ActionA(0.5f) && NoiseSubsystem)
		{
			if (AIGPlayerCharacter* PlayerCharacter = Player.Get())
			{
				NoiseSubsystem->ReportNoise(
					PlayerCharacter->GetActorLocation()
						+ FVector(30.0f, 0.0f, 0.0f),
					0.5f,
					PlayerCharacter);
			}
		}
		if (ActionB(0.75f))
		{
			CaptureShot(TEXT("hud-noise-ripple"));
		}
		if (StepDone(1.3f))
		{
			EnterCaptureStep(4);
		}
		break;
	case 4:
		if (ActionA(0.9f))
		{
			CaptureShot(TEXT("night-sealed-entrance"));
		}
		if (StepDone(1.4f))
		{
			EnterCaptureStep(5);
		}
		break;
	case 5:
		if (ActionA(0.9f))
		{
			CaptureShot(TEXT("p1-meter-cabinet"));
		}
		if (StepDone(1.4f))
		{
			EnterCaptureStep(6);
		}
		break;
	case 6:
		if (ActionA(0.9f))
		{
			CaptureShot(TEXT("p2-booth-desk"));
		}
		if (StepDone(1.4f))
		{
			EnterCaptureStep(7);
		}
		break;
	case 7:
		if (ActionA(0.2f))
		{
			CaptureBeginBurst(TEXT("extinguisher"), 3.2f);
		}
		if (ActionB(0.4f) && SceneNow)
		{
			SceneNow->DropCorridorExtinguisher();
		}
		if (StepDone(3.8f))
		{
			EnterCaptureStep(8);
		}
		break;
	case 8:
		if (ActionA(0.3f))
		{
			CaptureBeginBurst(TEXT("chase"), 7.4f);
		}
		// 1초 간격의 소리 둘: 첫 번째는 고개를 돌리게 하고, 두 번째는
		// 이 GIF가 존재하는 이유인 추격을 시작한다. 캡처와 침대에서의 기상은
		// 일부러 프레임 구간 안에 둘 다 들어간다.
		if (ActionB(0.5f) && NoiseSubsystem)
		{
			NoiseSubsystem->ReportNoise(
				FVector(100.0f, -305.0f, 960.0f), 0.45f, Player.Get());
		}
		if (ActionC(1.6f) && NoiseSubsystem)
		{
			NoiseSubsystem->ReportNoise(
				FVector(-220.0f, -305.0f, 960.0f), 0.45f, Player.Get());
		}
		if (StepDone(8.2f))
		{
			EnterCaptureStep(9);
		}
		break;
	case 9:
		if (ActionA(0.8f) && Unit401Door)
		{
			FIGInteractionContext KnockContext;
			KnockContext.Interactor = Player.Get();
			KnockContext.TargetActor = Unit401Door;
			KnockContext.HoldProgress = 1.0f;
			IIGInteractable::Execute_CompleteInteraction(
				Unit401Door, KnockContext);
		}
		if (ActionB(4.8f))
		{
			CaptureShot(TEXT("day-corridor-hwang"));
		}
		if (StepDone(5.6f))
		{
			EnterCaptureStep(10);
		}
		break;
	case 10:
		if (ActionA(4.8f))
		{
			CaptureShot(TEXT("night3-roof-stair"));
		}
		if (StepDone(5.4f))
		{
			EnterCaptureStep(11);
		}
		break;
	case 11:
		if (ActionA(0.9f))
		{
			CaptureShot(TEXT("night3-roof-passage"));
		}
		if (StepDone(1.5f))
		{
			EnterCaptureStep(12);
		}
		break;
	case 12:
		if (ActionA(0.9f))
		{
			CaptureShot(TEXT("night3-annex-doorway"));
		}
		if (StepDone(1.5f))
		{
			EnterCaptureStep(13);
		}
		break;
	case 13:
		if (ActionA(4.8f))
		{
			CaptureShot(TEXT("night4-p5-roof-controls"));
		}
		if (StepDone(5.4f))
		{
			EnterCaptureStep(14);
		}
		break;
	case 14:
		if (ActionA(0.9f))
		{
			CaptureShot(TEXT("night4-p5-transfer-pump"));
		}
		if (StepDone(1.5f))
		{
			EnterCaptureStep(15);
		}
		break;
	case 15:
		if (ActionA(0.9f))
		{
			CaptureShot(TEXT("night4-cavity-wall"));
		}
		if (ActionB(1.25f) && SceneNow)
		{
			SceneNow->OpenMissingFloorCavity();
			if (NightFour)
			{
				NightFour->SetFinaleCapturePreview(true, false);
			}
		}
		if (ActionC(1.75f))
		{
			CaptureShot(TEXT("night4-cavity-open"));
		}
		if (StepDone(2.35f))
		{
			EnterCaptureStep(16);
		}
		break;
	case 16:
		if (ActionA(0.9f))
		{
			CaptureShot(TEXT("night4-mok-confrontation"));
		}
		if (StepDone(1.5f))
		{
			EnterCaptureStep(18);
		}
		break;
	case 17:
		if (ActionA(0.2f))
		{
			CaptureBeginBurst(TEXT("mercy-note"), 2.35f);
			if (NightLoop)
			{
				NightLoop->PlayMercyNoteCapturePreview();
			}
		}
		// 고정 검수 카메라에서 종이가 어두운 타일을 지나면 TSR 히스토리가
		// 실제보다 길게 남는다. 연속 캡처 후의 문서용 스틸만 FXAA로
		// 바꾸어 멈춘 메모를 잔상 없이 남긴다. 게임 렌더러와 GIF는 기본 설정을 유지한다.
		if (!bCaptureMetricsOnly && ActionC(2.65f))
		{
			if (APlayerController* PlayerController =
				GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
			{
				PlayerController->ConsoleCommand(
					TEXT("r.AntiAliasingMethod 1"), true);
			}
		}
		if (ActionB(3.1f))
		{
			CaptureShot(TEXT("m65-capture-mercy-note"));
		}
		if (StepDone(3.8f))
		{
			GetWorldTimerManager().ClearTimer(CaptureTimer);
			UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_CAPTURE DONE"));
			RequestExit(false);
		}
		break;
	case 18:
		if (ActionA(.8f) && Entity && Player.IsValid())
		{
			Entity->SetDifficultyForTesting(EIGNightDifficulty::Standard);
			Entity->SetDormant(false);
			CaptureTeleportPlayer(FVector(190.f, -305.f, 997.f), 180.f, -12.f);
			CaptureParkEntity(FVector(20.f, -305.f, 960.f), 0.f);
			CaptureBeginBurst(TEXT("physical-capture"), 8.6f);
		}
		if (ActionB(1.4f) && Entity)
		{
			CaptureParkEntity(FVector(100.f, -305.f, 960.f), 0.f);
			Entity->SetActorTickEnabled(true);
		}
		if (ActionC(2.2f) && Entity && Player.IsValid())
		{
			bool bTexturesReady = true;
			for (const TCHAR* TextureRole : {TEXT("D"), TEXT("N"), TEXT("ORM")})
			{
				if (UTexture2D* Texture = LoadObject<UTexture2D>(nullptr,
					*FString::Printf(TEXT("/Game/Prototype/Textures/T_ListenerCrawler_%s.T_ListenerCrawler_%s"), TextureRole, TextureRole)))
				{
					const auto& Streaming = Texture->GetStreamableResourceState();
					bTexturesReady &= Texture->IsFullyStreamedIn();
					UE_LOG(LogTemp, Display, TEXT("PHYSICAL_CAPTURE_TEXTURE %s resident=%d requested=%d max=%d forced=%d"),
						TextureRole, Streaming.NumResidentLODs, Streaming.NumRequestedLODs, Streaming.MaxNumLODs,
						Texture->ShouldMipLevelsBeForcedResident());
				}
				else
				{
					bTexturesReady = false;
					UE_LOG(LogTemp, Error, TEXT("PHYSICAL_CAPTURE_TEXTURE missing=%s"), TextureRole);
				}
			}
			UE_LOG(LogTemp, Display, TEXT("PHYSICAL_CAPTURE_CONTACT state=%d dormant=%d physical=%d player=%s face=%s eye=%s"),
				static_cast<int32>(Entity->GetListenerState()), Entity->IsDormant(), Player->HasPhysicalCaptureView(),
				*Player->GetActorLocation().ToString(), *Entity->GetCaptureFaceLocation().ToString(),
				*Player->GetPawnViewLocation().ToString());
			if (Entity->GetListenerState() != EIGListenerState::CaptureHold || !Player->HasPhysicalCaptureView() || !bTexturesReady)
			{
				// 접촉 실패와 스트리밍 실패를 구분해 남긴다. 가구나 연출 상태가 손을
				// 막았는데 텍스처 문제로 오인하면 화질만 낮추고 원인은 놓치게 된다.
				FHitResult ReachHit;
				FCollisionQueryParams ReachParams(SCENE_QUERY_STAT(IGCaptureProbeReach), false, Entity);
				ReachParams.AddIgnoredActor(Player.Get());
				const bool bBlocked = GetWorld()->LineTraceSingleByChannel(ReachHit,
					Entity->GetActorLocation(), Player->GetActorLocation(), ECC_Visibility, ReachParams);
				UE_LOG(LogTemp, Error, TEXT("PHYSICAL_CAPTURE FAIL textures=%d enabled=%d entity=%s blocked=%d actor=%s component=%s sighting=%d completed=%d"),
					bTexturesReady, Entity->GetTuning().bCaptureEnabled, *Entity->GetActorLocation().ToString(),
					bBlocked, *GetNameSafe(ReachHit.GetActor()), *GetNameSafe(ReachHit.GetComponent()),
					NightOneBeats && NightOneBeats->IsSightingStaged(), NightOneBeats && NightOneBeats->HasSightingCompleted());
				RequestExit(true);
			}
		}
		if (StepDone(9.7f))
		{
			GetWorldTimerManager().ClearTimer(CaptureTimer);
			const bool bCaptured = NightLoop && NightLoop->GetCaptureCount() > 0 &&
				!NightLoop->IsCaptureResetInFlight() && Player.IsValid() && Player->InputEnabled();
			UE_LOG(LogTemp, Display, TEXT("PHYSICAL_CAPTURE %s"), bCaptured ? TEXT("PASS") : TEXT("FAIL"));
			UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_CAPTURE DONE"));
			RequestExit(!bCaptured);
		}
		break;
	case 19:
	{
		AIGSwingDoor* Door = WorldScene.IsValid() ? WorldScene->GetHomeDoor() : nullptr;
		if (ActionA(2.6f))
		{
			UE_LOG(LogTemp, Display, TEXT("N2_DOOR_FIGURE wall_pose=%d at=%s"),
				Entity && Entity->IsInWallPose() ? 1 : 0, Entity ? *Entity->GetActorLocation().ToCompactString() : TEXT("none"));
			CaptureShot(TEXT("night2-door-figure"));
		}
		if (ActionB(3.2f) && Door)
		{
			// 403호 안에서 문을 민 것처럼 연다. 바깥으로 여는 문짝이 위층 사람의 머리에 걸려 서야 한다. 복도에서
			// 경첩 쪽을 내려다본다(안에서 열면 그 소리에 위층 사람이 깨어 틈으로 붙잡는다).
			CaptureTeleportPlayer(FVector(190.f, -330.f, 997.f), 160.f, -38.f);
			Door->BeginScriptedSwing(true);
		}
		if (ActionC(4.1f))
		{
			const float Yaw = Door ? Door->GetDoorPivot()->GetRelativeRotation().Yaw : 0.0f;
			UE_LOG(LogTemp, Display, TEXT("N2_DOOR_BLOCKED yaw=%.1f open=%d"), Yaw, Door && Door->IsOpen() ? 1 : 0);
			CaptureShot(TEXT("night2-door-blocked"));
		}
		if (StepDone(4.8f))
		{
			if (NightTwoBeats) { NightTwoBeats->ReleaseFigureForCapture(); }
			GetWorldTimerManager().ClearTimer(CaptureTimer);
			UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_CAPTURE DONE"));
			RequestExit(false);
		}
		break;
	}
	default:
		break;
	}
}
