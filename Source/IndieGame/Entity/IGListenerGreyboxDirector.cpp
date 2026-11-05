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

AIGListenerGreyboxDirector::AIGListenerGreyboxDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.bTickEvenWhenPaused = true;
}

void AIGListenerGreyboxDirector::BeginPlay()
{
	Super::BeginPlay();
	bProductionMode = GetWorld()
		&& (GetWorld()->URL.HasOption(TEXT("IGMissingFloor"))
			|| FParse::Param(FCommandLine::Get(), TEXT("IGMissingFloor")));

	bProbeRequested =
		FParse::Param(FCommandLine::Get(), TEXT("IGListenerGreyboxProbe"));
	bEndingCheckpointWrite = FParse::Param(FCommandLine::Get(), TEXT("IGEndingCheckpointWrite"));
	bEndingProfileProbe = FParse::Param(FCommandLine::Get(), TEXT("IGEndingProfileRead"));
	FParse::Value(FCommandLine::Get(), TEXT("IGEndingResume="), EndingProbeChoice);
	if (bEndingCheckpointWrite || bEndingProfileProbe || !EndingProbeChoice.IsEmpty())
	{
		EndingProbeStartedAt = FPlatformTime::Seconds();
		SetActorTickEnabled(true);
		if ((bEndingCheckpointWrite && !bProbeRequested)
			|| (!bEndingCheckpointWrite && (bProbeRequested
				|| (EndingProbeChoice != TEXT("A") && EndingProbeChoice != TEXT("B"))
				|| FParse::Param(FCommandLine::Get(), TEXT("IGSkipFrontend"))
				|| FParse::Param(FCommandLine::Get(), TEXT("IGFreshOnboarding")))))
		{
			FinishEndingLifecycleProbe(false, TEXT("엔딩 검사의 실행 인자가 잘못됨"));
			return;
		}
		if (bEndingProfileProbe) { return; }
	}
	bArrivalProbeRequested =
		FParse::Param(FCommandLine::Get(), TEXT("IGArrivalProbe"));
	bArrivalCaptureRequested =
		FParse::Param(FCommandLine::Get(), TEXT("IGArrivalCapture"));
	bNightCaptureRequested =
		FParse::Param(FCommandLine::Get(), TEXT("IGNightCapture"));
	bCaptureMetricsOnly = FParse::Param(FCommandLine::Get(), TEXT("IGCaptureMetricsOnly"));
	bMercyNoteProbeRequested =
		FParse::Param(FCommandLine::Get(), TEXT("IGM65MercyNoteProbe"));
	bHistogramRequested =
		FParse::Param(FCommandLine::Get(), TEXT("IGNightHistogram"));
	bHistogramReportOnly =
		FParse::Param(FCommandLine::Get(), TEXT("IGNightHistogramReport"));
	bCctvFeedProbeRequested =
		FParse::Param(FCommandLine::Get(), TEXT("IGCctvFeedProbe"));
	// 저장 검사는 새 프로세스에서 실제 불러오기와 맵 이동을 거친다.
	// 입주 장면을 먼저 만들면 초기 자동 저장이 검사할 파일을 덮을 수 있다.
	// -IGHintResume은 302호 힌트 검사가 남긴 밤 저장을 이어 한다(Run-LeftoverProbe.ps1 -Variant hints).
	// -IGFullPlaythroughResume은 완주 검사가 앞서 남긴 자동 저장에서 이어 한다(메뉴의 이어 하기와 같다).
	if ((FParse::Param(FCommandLine::Get(), TEXT("IGArrivalSaveRead"))
			|| FParse::Param(FCommandLine::Get(), TEXT("IGHintResume"))
			|| FParse::Param(FCommandLine::Get(), TEXT("IGFullPlaythroughResume"))
			|| !EndingProbeChoice.IsEmpty())
		&& !GetWorld()->URL.HasOption(TEXT("IGResumeSave")))
	{
		UIGSaveSubsystem* Save = GetGameInstance()->GetSubsystem<UIGSaveSubsystem>();
		if (!Save || !Save->RequestLoadLatestAutosave())
		{
			if (!EndingProbeChoice.IsEmpty())
			{
				FinishEndingLifecycleProbe(false, TEXT("선택 직전 저장을 불러오지 못함"));
			}
			else { FailProbe(TEXT("다시 실행한 게임에서 자동 저장을 불러오지 못함")); }
		}
		return;
	}

	// 새 게임은 검은 화면으로 연다(§8 0-1). 빌라가 지어지는 첫 프레임을 가리고,
	// 무대가 서면 콜드 오픈이 걷는다. 무대가 서기 전에 검게 하지 않으면 걷히는
	// 페이드가 이미 보이던 방을 한 번 깜빡인다.
	if (bProductionMode && !IsScriptedRun())
	{
		const UIGMissingFloorNarrativeSubsystem* OpeningNarrative = GetNarrative();
		APlayerController* OpeningController = GetWorld()->GetFirstPlayerController();
		if (OpeningNarrative && OpeningNarrative->GetNightIndex() == 0
			&& !OpeningNarrative->HasBeatPlayed(FName(TEXT("Arrival.Started")))
			&& OpeningController && OpeningController->PlayerCameraManager)
		{
			OpeningController->PlayerCameraManager->SetManualCameraFade(
				1.0f, FLinearColor::Black, /*bInFadeAudio=*/false);
			bArrivalOpeningHeldBlack = true;
		}
	}

	// 절차적 빌라와 플레이어 폰은 처음 몇 프레임에 걸쳐 나타난다.
	// 생성 순서를 가정하지 말고 잠깐 폴링한다.
	GetWorldTimerManager().SetTimer(
		SetupTimer,
		this,
		&AIGListenerGreyboxDirector::TrySetupStage,
		IGListenerGreybox::SetupRetryIntervalSeconds,
		true);
}

void AIGListenerGreyboxDirector::TrySetupStage()
{
	SetupRetrySeconds += IGListenerGreybox::SetupRetryIntervalSeconds;
	if (SetupStage())
	{
		GetWorldTimerManager().ClearTimer(SetupTimer);
		bStageReady = true;
		// 입주가 아닌 길로 무대가 섰다면 검은 화면을 여기서 걷는다.
		ReleaseArrivalOpeningBlack();
		if (!EndingProbeChoice.IsEmpty()) { return; }
		if (FParse::Param(FCommandLine::Get(), TEXT("IGArrivalSaveRead")))
		{
			const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
			bool bRestored = bProductionMode && Narrative && WorldScene.IsValid()
				&& Narrative->GetNightIndex() == 0 && !Narrative->IsHourSealed()
				&& !WorldScene->IsTheHourSealed() && Entity && Entity->IsDormant()
				&& SleepTarget && SleepTarget->IsInteractionEnabled()
				&& ArrivalContract && ArrivalContract->IsInteractionEnabled()
				&& AreArrivalBoxesOpened();
			for (const TCHAR* Beat : {TEXT("Arrival.Started"), TEXT("Arrival.Contract"),
				TEXT("Arrival.Store"), TEXT("Arrival.Unit401"), TEXT("Arrival.Unit402"),
				TEXT("Arrival.RoofDoor"), TEXT("Arrival.Complete"), TEXT("Neighborhood.Delivery")})
			{
				bRestored = bRestored && Narrative->HasBeatPlayed(FName(Beat));
			}
			if (!bRestored)
			{
				FailProbe(TEXT("다시 실행한 게임에서 입주 조사와 취침 상태가 복구되지 않음"));
				return;
			}
			// 입주 저녁에 골목에서 오토바이와 스친 뒤 저장했다면 그 일도 이어져야 한다. 같은 일이 다시
			// 일어나지 않고, 정우의 오토바이는 공동현관 옆 연석에 서 있다(연석은 2초마다 다시 맞춘다).
			// 예전 판 저장에는 이 기록이 없을 수 있다. -IGArrivalExpectNearMiss는 기록이 꼭 있어야 하는 실행이다.
			if (!Narrative->HasBeatPlayed(FName(TEXT("Neighborhood.ScooterNearMiss"))))
			{
				if (FParse::Param(FCommandLine::Get(), TEXT("IGArrivalExpectNearMiss")))
				{
					FailProbe(TEXT("입주 저녁 골목 오토바이 기록이 저장에서 돌아오지 않음"));
					return;
				}
				RequestExit(false);
				return;
			}
			const double WaitStartedAt = GetWorld()->GetTimeSeconds();
			GetWorldTimerManager().SetTimer(SetupTimer, FTimerDelegate::CreateWeakLambda(this, [this, WaitStartedAt]()
			{
				const AIGNeighborhoodLifeDirector* Neighborhood =
					WorldScene.IsValid() ? WorldScene->GetNeighborhoodLifeDirector() : nullptr;
				const bool bParked = Neighborhood && Neighborhood->HasParkedScooterForTesting();
				if (!bParked && GetWorld()->GetTimeSeconds() - WaitStartedAt < 6.0)
				{
					return;
				}
				const bool bRemembered = Neighborhood && Neighborhood->HasNearMissPlayedForTesting();
				UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_ARRIVAL_RESUME near_miss=1 remembered=%d parked=%d"),
					bRemembered ? 1 : 0, bParked ? 1 : 0);
				if (bRemembered && bParked)
				{
					RequestExit(false);
				}
				else
				{
					FailProbe(TEXT("입주 저녁 골목 오토바이 일이 이어 하기에서 이어지지 않음"));
				}
				// 자기 타이머를 지우는 순간 이 람다와 캡처가 해제된다. 지우기는 맨 끝에 둔다.
				GetWorldTimerManager().ClearTimer(SetupTimer);
			}), 0.2f, true);
			return;
		}
		// 위층 사람이 층을 오가며 쫓고 뒤지는지 재는 검사. 다른 괴이와 관리인은 세워
		// 두어 위층 사람의 걸음만 남긴다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGListenerPursuitProbe")))
		{
			if (NightThreats) { NightThreats->SetActorTickEnabled(false); }
			if (ManagerPatrol) { ManagerPatrol->SetActorTickEnabled(false); }
			if (AIGListenerPursuitProbe* Pursuit = GetWorld()->SpawnActor<AIGListenerPursuitProbe>())
			{
				Pursuit->Configure(Entity, Player.Get(), NoiseSubsystem);
			}
			return;
		}
		// 결말 에필로그를 밤4 없이 바로 흘려 장면마다 찍는다. 밤의 괴이와 관리인은 세워 둔다.
		FString EpiloguePreview;
		if (FParse::Value(FCommandLine::Get(), TEXT("IGEpiloguePreview="), EpiloguePreview))
		{
			if (NightThreats) { NightThreats->SetActorTickEnabled(false); }
			if (ManagerPatrol) { ManagerPatrol->SetActorTickEnabled(false); }
			if (Entity) { Entity->SetDormant(true); }
			if (AIGEpiloguePreviewProbe* Preview = GetWorld()->SpawnActor<AIGEpiloguePreviewProbe>())
			{
				Preview->Configure(
					Player.Get(),
					EpiloguePreview == TEXT("B") ? FName(TEXT("Ending.B")) : FName(TEXT("Ending.A")));
			}
			return;
		}
		// 편의점 계산대 장면을 실제 입력으로 겪는 검사(나린의 단말기·영수증, 나갔다 다시 들어오기).
		if (FParse::Param(FCommandLine::Get(), TEXT("IGStoreCounterProbe")) || FCString::Strifind(FCommandLine::Get(), TEXT("-IGStoreCounterProbe=")))
		{
			if (ManagerPatrol) { ManagerPatrol->SetActorTickEnabled(false); }
			if (AIGStoreCounterProbe* StoreProbe = GetWorld()->SpawnActor<AIGStoreCounterProbe>())
			{
				StoreProbe->Configure(Player.Get(), this);
			}
			return;
		}
		// 새 이웃과 낮 장면을 겪는 검사. 관리인은 세워 둔다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGDayScenesProbe")))
		{
			if (ManagerPatrol) { ManagerPatrol->SetActorTickEnabled(false); }
			if (AIGDayScenesProbe* DayProbe = GetWorld()->SpawnActor<AIGDayScenesProbe>())
			{
				DayProbe->Configure(WorldScene.Get(), Player.Get(), Entity);
			}
			return;
		}
		// 밤4 망치질 사이(정전, 철문 밖의 부름, 벽 안의 대답)를 겪는 검사. 관리인은 세워 둔다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGNightFourHammerProbe")))
		{
			if (ManagerPatrol) { ManagerPatrol->SetActorTickEnabled(false); }
			if (AIGNightFourHammerProbe* HammerProbe = GetWorld()->SpawnActor<AIGNightFourHammerProbe>())
			{
				HammerProbe->Configure(WorldScene.Get(), Player.Get(), Entity);
			}
			return;
		}
		// 셋째 낮 계단의 303호를 겪는 검사. 관리인은 세워 둔다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGNeighbor303Probe")))
		{
			if (ManagerPatrol) { ManagerPatrol->SetActorTickEnabled(false); }
			if (AIGNeighbor303Probe* NeighborProbe = GetWorld()->SpawnActor<AIGNeighbor303Probe>())
			{
				NeighborProbe->Configure(WorldScene.Get(), Player.Get(), Entity, this);
			}
			return;
		}
		// 셋째 밤 관리인이 열쇠 꾸러미를 찾으러 도는 길을 겪는 검사. 관리인은 그대로 돈다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGManagerKeyHuntProbe")))
		{
			if (AIGManagerKeyHuntProbe* HuntProbe = GetWorld()->SpawnActor<AIGManagerKeyHuntProbe>())
			{
				HuntProbe->Configure(WorldScene.Get(), Player.Get());
			}
			return;
		}
		// 낮과 밤1·3·4의 첫 상태에서 월드 전체 소품의 지지면·관통·광원을 실제 메시로 재는 검사. 관리인은 세워 둔다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGPlacementProbe")))
		{
			if (ManagerPatrol) { ManagerPatrol->SetActorTickEnabled(false); }
			if (AIGPlacementProbe* PlacementProbe = GetWorld()->SpawnActor<AIGPlacementProbe>())
			{
				PlacementProbe->Configure(WorldScene.Get(), Player.Get());
			}
			return;
		}
		// 「302호에 남은 짐」 전체(낮1 짐, 밤2 안쪽 방과 손수레, 밤3 302호, 덮개 조립, 5층, 저장)를
		// 실제 감독으로 겪는 검사. 관리인은 그대로 둔다(밤2 심부름이 검사 대상이다).
		if (FParse::Param(FCommandLine::Get(), TEXT("IGLeftoverProbe")) || FCString::Strifind(FCommandLine::Get(), TEXT("-IGLeftoverProbe=")))
		{
			if (AIGLeftoverProbe* ExpansionProbe = GetWorld()->SpawnActor<AIGLeftoverProbe>())
			{
				ExpansionProbe->Configure(WorldScene.Get(), Player.Get());
			}
			return;
		}
		// 밤과 낮을 차례로 열고 켜진 상호작용 물체마다 사람이 설 자리에서 시선이 닿는지 보는 검사.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGAimReachProbe")))
		{
			if (ManagerPatrol) { ManagerPatrol->SetActorTickEnabled(false); }
			if (AIGAimReachProbe* AimProbe = GetWorld()->SpawnActor<AIGAimReachProbe>())
			{
				AimProbe->Configure(Player.Get());
			}
			return;
		}
		// 밤의 일을 마친 것과 새벽을 나눈 흐름(침대의 아침까지 쉬기, 읽는 동안 서는 시계)을 겪는 검사.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGNightFlowProbe")))
		{
			if (ManagerPatrol) { ManagerPatrol->SetActorTickEnabled(false); }
			if (AIGNightFlowProbe* FlowProbe = GetWorld()->SpawnActor<AIGNightFlowProbe>())
			{
				FlowProbe->Configure(Player.Get());
			}
			return;
		}
		// 덧댄 것의 틈 고르기·누르기·덮개 걸림을 302호 벽을 빌려 겪는 검사. 관리인은 세워 둔다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGLiningProbe")))
		{
			if (ManagerPatrol) { ManagerPatrol->SetActorTickEnabled(false); }
			if (AIGLiningProbe* LiningProbe = GetWorld()->SpawnActor<AIGLiningProbe>())
			{
				LiningProbe->Configure(WorldScene.Get(), Player.Get());
			}
			return;
		}
		// 2026-10-13에 고친 겹침과 구멍을 한 실행에서 다시 겪는 검사. 관리인은 세워 둔다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGHorrorRegressionProbe")))
		{
			if (ManagerPatrol) { ManagerPatrol->SetActorTickEnabled(false); }
			if (AIGHorrorRegressionProbe* RegressionProbe = GetWorld()->SpawnActor<AIGHorrorRegressionProbe>())
			{
				RegressionProbe->Configure(WorldScene.Get(), Player.Get(), Entity);
			}
			return;
		}
		// 서일영의 녹음기와 골목 약봉투를 겪는 검사. 밤의 관리인은 세워 둔다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGSeoRecorderProbe")))
		{
			if (ManagerPatrol) { ManagerPatrol->SetActorTickEnabled(false); }
			if (AIGSeoRecorderProbe* RecorderProbe = GetWorld()->SpawnActor<AIGSeoRecorderProbe>())
			{
				RecorderProbe->Configure(Player.Get(), this);
			}
			return;
		}
		// 셋째 아침 5층에 오는 경찰과 관리인을 겪는 검사. 밤의 관리인은 세워 둔다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGSiteCheckProbe")))
		{
			if (ManagerPatrol) { ManagerPatrol->SetActorTickEnabled(false); }
			if (AIGSiteCheckProbe* SiteCheckProbe = GetWorld()->SpawnActor<AIGSiteCheckProbe>())
			{
				SiteCheckProbe->Configure(WorldScene.Get(), Player.Get(), Entity, this);
			}
			return;
		}
		// 손님이 401·402호와 5층 철문에도 오는지 보는 검사. 관리인은 세워 둔다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGGuestDoorsProbe")))
		{
			if (ManagerPatrol) { ManagerPatrol->SetActorTickEnabled(false); }
			if (AIGGuestDoorsProbe* GuestDoorsProbe = GetWorld()->SpawnActor<AIGGuestDoorsProbe>())
			{
				GuestDoorsProbe->Configure(WorldScene.Get(), Player.Get(), Entity);
			}
			return;
		}
		// 괴이 넷에게 차례로 잡혀 보고, 잡힌 뒤가 저마다 다른지 보는 검사. 관리인은 검사가
		// 직접 불러 세운다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGCaptureVarietyProbe")))
		{
			if (AIGCaptureVarietyProbe* CaptureProbe = GetWorld()->SpawnActor<AIGCaptureVarietyProbe>())
			{
				CaptureProbe->Configure(WorldScene.Get(), Player.Get(), Entity);
			}
			return;
		}
		// 403호 욕실에 숨어 보는 검사. 셋째 밤으로 바꿔 손님까지 겪는다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGBathroomProbe")))
		{
			if (AIGBathroomProbe* BathroomProbe = GetWorld()->SpawnActor<AIGBathroomProbe>())
			{
				BathroomProbe->Configure(WorldScene.Get(), Player.Get(), Entity, NoiseSubsystem);
			}
			return;
		}
		// 방화문과 고임목을 겪는 검사. 관리인은 셋째 밤으로 바꿀 때까지 당번이 아니다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGFireDoorProbe")))
		{
			if (AIGFireDoorProbe* FireDoorProbe = GetWorld()->SpawnActor<AIGFireDoorProbe>())
			{
				FireDoorProbe->Configure(WorldScene.Get(), Player.Get(), Entity, ManagerPatrol, NoiseSubsystem);
			}
			return;
		}
		// 계단 센서등과 첫째 밤 3층 참의 어둑시니를 겪는 검사. 관리인은 세워 둔다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGStairSensorProbe")))
		{
			if (ManagerPatrol) { ManagerPatrol->SetActorTickEnabled(false); }
			if (AIGStairSensorProbe* SensorProbe = GetWorld()->SpawnActor<AIGStairSensorProbe>())
			{
				SensorProbe->Configure(WorldScene.Get(), Player.Get(), NightThreats, NightPhase, Entity);
			}
			return;
		}
		// 새 게임을 처음부터 실제 입력으로만 해 보는 검사. 입주 장면은 위에서 그대로 섰고, 검사는 그 위에서
		// 키와 마우스만 넣는다.
		if (FParse::Param(FCommandLine::Get(), TEXT("IGFullPlaythrough")))
		{
			if (AIGFullPlaythroughProbe* Playthrough = GetWorld()->SpawnActor<AIGFullPlaythroughProbe>())
			{
				Playthrough->Configure(Player.Get(), this);
			}
			return;
		}
		// 캡처 투어, V5 훑기, 프로브는 같은 무대를 쓰는 서로 배타적인 구동 방식이다.
		// 실제 픽셀이 필요한 둘이 이긴다.
		if (bNightCaptureRequested)
		{
			float WarmupSeconds = 0.0f;
			FParse::Value(FCommandLine::Get(), TEXT("IGPerformanceWarmupSeconds="), WarmupSeconds);
			WarmupSeconds = FMath::IsFinite(WarmupSeconds)
				? FMath::Clamp(WarmupSeconds, 0.0f, 600.0f) : 0.0f;
			if (WarmupSeconds <= 0.0f)
			{
				StartNightCapture();
			}
			else
			{
				// 성능 검수의 준비 시간은 게임 배속이나 고정 프레임 수로 세지 않는다.
				// 무대를 그대로 그리다가 지정한 실제 시간이 지나면 같은 경로를 시작한다.
				const double StartedAt = FPlatformTime::Seconds();
				const bool bHourWasPaused = NightPhase && NightPhase->IsHourPaused();
				const bool bEntityTickWasEnabled = Entity && Entity->IsActorTickEnabled();
				if (NightPhase) { NightPhase->SetHourPaused(true); }
				if (Entity) { Entity->SetActorTickEnabled(false); }
				UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_PERFORMANCE_WARMUP START seconds=%.2f"), WarmupSeconds);
				GetWorldTimerManager().SetTimer(NightCaptureWarmupTimer,
					FTimerDelegate::CreateWeakLambda(this, [this, StartedAt, WarmupSeconds, bHourWasPaused, bEntityTickWasEnabled]()
					{
						const double Elapsed = FPlatformTime::Seconds() - StartedAt;
						if (Elapsed < WarmupSeconds) { return; }
						// 자기 타이머를 지우는 순간 이 람다와 캡처가 해제된다. 할 일을 먼저 하고 지우기는 맨 끝에 둔다.
						if (NightPhase) { NightPhase->SetHourPaused(bHourWasPaused); }
						if (Entity) { Entity->SetActorTickEnabled(bEntityTickWasEnabled); }
						UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_PERFORMANCE_WARMUP DONE seconds=%.2f"), Elapsed);
						StartNightCapture();
						GetWorldTimerManager().ClearTimer(NightCaptureWarmupTimer);
					}), 0.1f, true);
			}
		}
		else if (bHistogramRequested)
		{
			StartHistogramSweep();
		}
		else if (bArrivalCaptureRequested)
		{
			StartArrivalCapture();
		}
		else if (bArrivalProbeRequested)
		{
			RunArrivalProbe();
		}
		else if (bProbeRequested)
		{
			StartProbe();
		}
		return;
	}
	if (SetupRetrySeconds >= IGListenerGreybox::SetupGiveUpSeconds)
	{
		GetWorldTimerManager().ClearTimer(SetupTimer);
		ReleaseArrivalOpeningBlack();
		if (bArrivalCaptureRequested || bArrivalProbeRequested)
		{
			UE_LOG(
				LogTemp,
				Error,
				TEXT("MISSINGFLOOR_ARRIVAL FAIL: stage setup timed out capture=%d"),
				bArrivalCaptureRequested ? 1 : 0);
			RequestExit(true);
		}
		else if (bProbeRequested)
		{
			FailProbe(TEXT("stage setup timed out (world scene or player missing)"));
		}
	}
}

void AIGListenerGreyboxDirector::SpawnNightAmbienceBeds()
{
	UWorld* World = GetWorld();
	AIGPrologueWorldScene* Scene = WorldScene.Get();
	if (!World || !Scene || NightAmbienceBeds.Num() > 0)
	{
		return;
	}
	UIGMissingFloorAudioSubsystem* AudioDirector =
		World->GetSubsystem<UIGMissingFloorAudioSubsystem>();

	// 복도 베드는 조명 기구들의 한가운데. 계단실은 반층 참, 5층은 별관 한가운데,
	// 옥상은 계단탑 문과 별관 문 사이, 로비는 켜 둔 우편함 등 아래.
	FVector CorridorCenter = FVector::ZeroVector;
	const int32 FixtureCount = Scene->GetCorridorFixtureCount();
	for (int32 Index = 0; Index < FixtureCount; ++Index)
	{
		CorridorCenter += Scene->GetCorridorFixtureLocation(Index);
	}
	if (FixtureCount > 0)
	{
		CorridorCenter /= static_cast<float>(FixtureCount);
	}
	else
	{
		CorridorCenter = FVector(200.0f, -305.0f, IGListenerGreybox::FourthFloorZ + 120.0f);
	}
	struct FBedSpec
	{
		const TCHAR* Name;
		EIGAmbienceMode Mode;
		FVector Location;
		float Volume;
		float InnerRadius;
		float Falloff;
		uint32 Seed;
		const TCHAR* SampleName;
		float SampleVolume;
	};
	const FBedSpec Specs[] = {
		{TEXT("NightBedCorridor"), EIGAmbienceMode::CorridorNight,
			FVector(CorridorCenter.X, CorridorCenter.Y, IGListenerGreybox::FourthFloorZ + 140.0f),
			0.55f, 700.0f, 1900.0f, 0x7A11C0DEu, TEXT("Bed_Corridor"), 0.12f},
		{TEXT("NightBedStairwell"), EIGAmbienceMode::Stairwell,
			FVector(-465.0f, 35.0f, IGListenerGreybox::FourthFloorZ - 30.0f),
			0.60f, 260.0f, 1100.0f, 0x51A1B2C3u, TEXT("Wind_Gap"), 0.055f},
		// 5층과 옥상은 녹음을 쓰지 않는다. 가진 녹음이 복도 공기와 문틈 바람뿐이라
		// 그걸 깔면 어느 층에 올라가도 공기가 같다. 5층은 덜 지은 증축층의 먼지
		// 바람과 목재, 옥상은 박자 없이 부풀다 죽는 바깥바람이다. 둘 다 반경을
		// 좁게 둬서 슬래브 아래 4층과 403호에는 먹먹하게만 샌다.
		{TEXT("NightBedUpperFloor"), EIGAmbienceMode::UpperFloor,
			FVector(0.0f, 700.0f, IGListenerGreybox::FourthFloorZ + 420.0f),
			0.40f, 380.0f, 700.0f, 0x9C0FFEE1u, nullptr, 0.0f},
		{TEXT("NightBedRooftop"), EIGAmbienceMode::StreetWind,
			FVector(-60.0f, 300.0f, IGListenerGreybox::FourthFloorZ + 430.0f),
			0.55f, 380.0f, 700.0f, 0x2F0F1A3Du, nullptr, 0.0f},
		// 밤2의 로비와 관리실. 같은 건물의 공용 공간이라 복도와 같은 공기를 낮게
		// 깐다. 막힌 유리문 너머 도로는 도로 베드가 따로 준다. 기계 험은 두지
		// 않는다 — 「기계 옆은 들키지 않는다」는 험 존 셋만의 규칙이다. 관리실에는
		// 문 너머로 희미하게만 든다. 안쪽 방의 험은 귀를 대야 들린다.
		{TEXT("NightBedLobby"), EIGAmbienceMode::CorridorNight,
			FVector(560.0f, -265.0f, 150.0f),
			0.40f, 260.0f, 700.0f, 0x6A3B7C11u, TEXT("Bed_Corridor"), 0.09f},
	};
	for (const FBedSpec& Spec : Specs)
	{
		USoundBase* Wave = Spec.SampleName ? IGAudio::Sample(Spec.SampleName) : nullptr;
		const bool bRecorded = Wave != nullptr;
		if (!Wave)
		{
			UIGAmbienceSoundWave* Fallback = NewObject<UIGAmbienceSoundWave>(this);
			Fallback->Configure(Spec.Mode, Spec.Seed);
			Wave = Fallback;
		}
		UAudioComponent* Bed = NewObject<UAudioComponent>(this, Spec.Name);
		Bed->RegisterComponent();
		Bed->SetWorldLocation(Spec.Location);
		Bed->SetSound(Wave);
		// 녹음은 합성 베드보다 원음이 크다. 노크의 빈자리를 덮지 않게 섞는다.
		Bed->SetVolumeMultiplier(bRecorded ? Spec.SampleVolume : Spec.Volume);
		Bed->bAutoActivate = false;
		Bed->AttenuationSettings = IGAudio::MakeAttenuation(
			this, Spec.InnerRadius, Spec.Falloff, EIGAudioBus::World);
		Bed->bAllowSpatialization = true;
		if (AudioDirector)
		{
			AudioDirector->PrepareSound(Wave, EIGAudioBus::World);
			AudioDirector->RegisterPersistentBed(Bed, EIGAudioBus::World);
		}
		// 같은 녹음을 층마다 같은 위치에서 재생하면 위아래 소리가 달라붙는다.
		const USoundWave* RecordedWave = Cast<USoundWave>(Wave);
		const float ClipSeconds = RecordedWave ? RecordedWave->Duration : 0.0f;
		const float StartOffset = bRecorded
			? FMath::Fmod(static_cast<float>(Spec.Seed % 1100u) * 0.01f,
				FMath::Max(0.1f, ClipSeconds)) : 0.0f;
		// 낮에 깔린다. 볼륨 배수는 그대로 두고 페이더만 낮춰 두면, 밤이 열릴 때
		// HandleHourActiveChanged가 검은 화면 아래서 올린다.
		Bed->FadeIn(0.05f, IGListenerGreybox::NightBedDayScale, StartOffset);
		UE_LOG(LogIndieGame, Display, TEXT("NIGHT_BED %s recorded=%d sound=%s volume=%.3f"),
			Spec.Name, bRecorded, *Wave->GetName(), Bed->VolumeMultiplier);
		NightAmbienceBeds.Add(Bed);
	}
}

void AIGListenerGreyboxDirector::ScheduleNextSettle()
{
	// 규칙적이면 시계가 되고 시계는 무섭지 않다. 간격은 끝까지 무작위다. 밤이
	// 거듭될수록 건물이 잦아진다 — 밤1은 60~120초, 밤4는 35~80초. 한 밤 안에서도
	// 05:12를 넘기면 조여 와서 05:27쯤엔 어느 밤이든 20~50초다. 05:30을 향해
	// 좁혀 오는 것이 귀로 온다. 시간이 멈춘 막간과 낮에는 그 밤의 기본 간격이다.
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const float NightTension = FMath::Clamp(
		static_cast<float>((Narrative ? Narrative->GetNightIndex() : 1) - 1) / 3.0f,
		0.0f,
		1.0f);
	float Tight = 0.0f;
	if (NightPhase && NightPhase->IsHourActive())
	{
		Tight = FMath::SmoothStep(840.0f, 1140.0f, NightPhase->GetHourElapsedSeconds());
	}
	const float Delay = FMath::FRandRange(
		FMath::Lerp(FMath::Lerp(60.0f, 35.0f, NightTension), 20.0f, Tight),
		FMath::Lerp(FMath::Lerp(120.0f, 80.0f, NightTension), 50.0f, Tight));
	GetWorldTimerManager().SetTimer(
		SettleTimerHandle, this, &AIGListenerGreyboxDirector::PlaySettleEvent, Delay, false);
}

void AIGListenerGreyboxDirector::PlaySettleEvent()
{
	UWorld* World = GetWorld();
	AIGPlayerCharacter* PlayerCharacter = Player.Get();
	UIGMissingFloorAudioSubsystem* AudioDirector =
		World ? World->GetSubsystem<UIGMissingFloorAudioSubsystem>() : nullptr;
	// 위층 사람이 귀를 세우고 있거나 대답에 멈춰 있거나 붙잡은 동안은 3초씩 미룬다. 그 창에
	// 건물이 울면 위층 사람이 들을 소리와 섞여 규칙이 흐려지고, 붙잡힌 순간의 노크 둘이 묻힌다.
	if (Entity && !Entity->IsDormant())
	{
		const EIGListenerState ListenerState = Entity->GetListenerState();
		if (ListenerState == EIGListenerState::Listening
			|| ListenerState == EIGListenerState::Holding
			|| ListenerState == EIGListenerState::Waiting
			|| ListenerState == EIGListenerState::CaptureHold
			|| (AudioDirector
				&& AudioDirector->GetThreatState() == EIGAudioThreatState::Captured))
		{
			GetWorldTimerManager().SetTimer(
				SettleTimerHandle, this, &AIGListenerGreyboxDirector::PlaySettleEvent, 3.0f, false);
			return;
		}
	}
	ScheduleNextSettle();
	// 밤에만. 낮에 위층 사람은 자고 건물도 잔다.
	if (!World || !PlayerCharacter || !Entity || Entity->IsDormant())
	{
		return;
	}
	if (AudioDirector && AudioDirector->IsAuthoredSilence())
	{
		return;
	}

	// 순번이 아니라 제비뽑기다. 바로 앞에 난 것은 다시 뽑지 않고, 밤이 깊을수록
	// 석고 알갱이보다 배관과 먼 문이 잦다.
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const float NightTension = FMath::Clamp(
		static_cast<float>((Narrative ? Narrative->GetNightIndex() : 1) - 1) / 3.0f,
		0.0f,
		1.0f);
	float KindWeights[4] = {
		FMath::Lerp(1.0f, 1.3f, NightTension),
		1.0f,
		FMath::Lerp(1.3f, 0.7f, NightTension),
		FMath::Lerp(0.5f, 1.0f, NightTension)};
	if (LastSettleKind >= 0 && LastSettleKind < 4)
	{
		KindWeights[LastSettleKind] = 0.0f;
	}
	float Pick = FMath::FRandRange(
		0.0f, KindWeights[0] + KindWeights[1] + KindWeights[2] + KindWeights[3]);
	int32 Kind = 0;
	for (int32 KindIndex = 0; KindIndex < 4; ++KindIndex)
	{
		if (KindWeights[KindIndex] <= 0.0f)
		{
			continue;
		}
		Kind = KindIndex;
		if (Pick < KindWeights[KindIndex])
		{
			break;
		}
		Pick -= KindWeights[KindIndex];
	}
	LastSettleKind = Kind;
	++SettleCounter;
	const bool bFarDoor = Kind == 3;

	// 위에서 난다. 훅이 「위에서 나는 소리」다(§10.5). 방위는 매번 다르게, 밤이
	// 깊을수록 머리 가까이 내려온다. 옥상이나 5층에 서 있으면 건물은 슬래브
	// 아래에 있으니 소리도 발밑에서 온다. 먼 문은 이름대로 멀다.
	const FVector PlayerLocation = PlayerCharacter->GetActorLocation();
	const bool bAboveBuilding =
		(AudioDirector && AudioDirector->GetAcousticSpace() == EIGAcousticSpace::Open)
		|| PlayerLocation.Z > IGListenerGreybox::FourthFloorZ + 250.0f;
	const float BearingYaw = FMath::FRandRange(0.0f, 2.0f * UE_PI);
	const FVector Bearing(FMath::Cos(BearingYaw), FMath::Sin(BearingYaw), 0.0f);
	float Reach = 0.0f;
	float Rise = 0.0f;
	if (bAboveBuilding)
	{
		Reach = bFarDoor ? FMath::FRandRange(600.0f, 900.0f) : FMath::FRandRange(350.0f, 600.0f);
		Rise = bFarDoor ? -300.0f : -280.0f;
	}
	else if (bFarDoor)
	{
		Reach = FMath::FRandRange(450.0f, 700.0f);
		Rise = FMath::FRandRange(360.0f, 460.0f);
	}
	else
	{
		Reach = FMath::FRandRange(
			FMath::Lerp(120.0f, 0.0f, NightTension),
			FMath::Lerp(320.0f, 200.0f, NightTension));
		Rise = FMath::FRandRange(
			FMath::Lerp(260.0f, 225.0f, NightTension),
			FMath::Lerp(330.0f, 270.0f, NightTension));
	}
	const FVector Location = PlayerLocation + Bearing * Reach + FVector(0.0f, 0.0f, Rise);

	// 방위는 자막 앞에 [위]·[아래]로 붙는다. 문장에 또 적으면 두 번 읽힌다.
	USoundBase* Wave = nullptr;
	FText Caption;
	switch (Kind)
	{
	case 0:
		Wave = UIGToneSequenceSoundWave::CreateSettlePipeKnock(this);
		Caption = NSLOCTEXT("IGNight", "SettlePipe", "배관에서 딱 하는 소리");
		break;
	case 1:
		Wave = IGAudio::SampleVariantOr(
			TEXT("Settle_Creak"), 2, static_cast<uint32>(SettleCounter) * 2654435761u,
			[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreateSettleTimberCreak(this); });
		Caption = NSLOCTEXT("IGNight", "SettleCreak", "나무 삐걱거리는 소리");
		break;
	case 2:
		Wave = UIGToneSequenceSoundWave::CreateSettlePlasterTick(this);
		Caption = NSLOCTEXT("IGNight", "SettleTick", "벽에 금 가는 소리");
		break;
	default:
		Wave = UIGToneSequenceSoundWave::CreateSettleFarDoorSlam(this);
		Caption = NSLOCTEXT("IGNight", "SettleSlam", "멀리서 문 닫히는 소리");
		break;
	}
	// 같은 파형도 매번 높이와 세기가 조금씩 다르다. 밤이 깊을수록 조금 크고 조금
	// 낮아서 무겁게 들린다.
	const float Weight = FMath::Lerp(1.0f, 1.2f, NightTension);
	const float Depth = FMath::Lerp(1.0f, 0.92f, NightTension);
	if (bFarDoor)
	{
		IGAudio::SpawnOneShotAt(
			this, Wave, Location, 0.72f * Weight, FMath::FRandRange(0.92f, 1.02f) * Depth,
			260.0f, 2200.0f, EIGAudioBus::World);
	}
	else
	{
		IGAudio::SpawnOneShotAt(
			this, Wave, Location, FMath::FRandRange(0.50f, 0.64f) * Weight,
			FMath::FRandRange(0.93f, 1.07f) * Depth, 180.0f, 1700.0f, EIGAudioBus::World);
	}
	// 건물이 저절로 내는 소리다. 진행에 쓰이지 않으므로 「중요한 소리」에서는 띄우지 않고
	// 「모든 소리」를 고른 사람에게만 띄운다. 위층 사람의 소리와 헷갈리게 하는 장치라도 그 판단은 소리로 한다.
	AIGHorrorHUD::PushBackgroundAudioCaptionAt(this, Caption, 2.0f, Location);
}

void AIGListenerGreyboxDirector::DestroyPartialStage()
{
	// 세우는 순서의 역순일 필요는 없다. 서로를 붙들고 있지 않고, 각자
	// EndPlay에서 자기 것만 정리한다.
	AActor* const Built[] = {
		Entity.Get(), NightLoop.Get(), NightPhase.Get(), PuzzleOne.Get(),
		NightOneBeats.Get(), NightTwoBeats.Get(), PuzzleTwo.Get(),
		NightThree.Get(), Mercy.Get(), FifthDawn.Get(), Epilogue.Get(),
		NightFour.Get(), NightThreats.Get(), ManagerPatrol.Get(), Leftover.Get(), SleepTarget.Get(), Unit401Door.Get(),
		UsedListingNote.Get(), NeighborhoodDeliveryNote.Get(), StoreParcelReceipt.Get(), NightOneCeilingListen.Get(),
		// SpawnOptionalWitnesses가 세우는 다섯. 지금은 마지막 실패 경로보다
		// 뒤에 있어 새어 나갈 수 없지만, 그 사이에 실패가 하나 생기면 이름이
		// 살아남아 재시도를 막는다.
		WaterBowl.Get(), SleepingPills.Get(), CigarettePack.Get(),
		StoreRoster.Get(), Unit401Radio.Get(),
		// SpawnArrivalInteractables가 세우는 일곱. 그 안의 람다도 이름을
		// 붙여 스폰하므로 남으면 재시도가 같은 이름에 막힌다.
		ArrivalContract.Get(), ArrivalParcelBox.Get(), ArrivalNotebookBox.Get(),
		ArrivalVoicemailBox.Get(), ArrivalStoreBell.Get(),
		ArrivalUnit402Note.Get(), ArrivalRoofLock.Get()};
	for (AActor* Actor : Built)
	{
		if (IsValid(Actor))
		{
			Actor->Destroy();
		}
	}
	Entity = nullptr;
	NightLoop = nullptr;
	NightPhase = nullptr;
	PuzzleOne = nullptr;
	NightOneBeats = nullptr;
	NightTwoBeats = nullptr;
	PuzzleTwo = nullptr;
	NightThree = nullptr;
	Mercy = nullptr;
	FifthDawn = nullptr;
	Epilogue = nullptr;
	NightFour = nullptr;
	NightThreats = nullptr;
	ManagerPatrol = nullptr;
	Leftover = nullptr;
	SleepTarget = nullptr;
	Unit401Door = nullptr;
	UsedListingNote = nullptr;
	NeighborhoodDeliveryNote = nullptr;
	StoreParcelReceipt = nullptr;
	GetWorldTimerManager().ClearTimer(StoreReceiptTimer);
	StoreReceiptStep = 0;
	NightOneCeilingListen = nullptr;
	GetWorldTimerManager().ClearTimer(NeighborhoodSoundTimer);
	GetWorldTimerManager().ClearTimer(ArrivalHandSoundTimer);
	GetWorldTimerManager().ClearTimer(ArrivalPhoneBuzzTimer);
	for (FTimerHandle* ArrivalTimer : {
		&ArrivalColdOpenSoundTimer, &ArrivalTitleCardTimer, &ArrivalRoofClinkTimer,
		&Unit402VacancyTimer, &Unit401KnockTimer, &Unit401PrayerReturnTimer})
	{
		GetWorldTimerManager().ClearTimer(*ArrivalTimer);
	}
	StopArrivalBaseline();
	WaterBowl = nullptr;
	SleepingPills = nullptr;
	CigarettePack = nullptr;
	StoreRoster = nullptr;
	Unit401Radio = nullptr;
	ArrivalContract = nullptr;
	ArrivalParcelBox = nullptr;
	ArrivalNotebookBox = nullptr;
	ArrivalVoicemailBox = nullptr;
	ArrivalStoreBell = nullptr;
	ArrivalUnit402Note = nullptr;
	ArrivalRoofLock = nullptr;
	for (AIGReadableNote* Note : Door403Notes)
	{
		if (IsValid(Note))
		{
			Note->Destroy();
		}
	}
	Door403Notes.Reset();
	GetWorldTimerManager().ClearTimer(Door403NoteTimer);
	GetWorldTimerManager().ClearTimer(Door403NoteStepTimer);
	if (IsValid(JeongwooTalk))
	{
		JeongwooTalk->Destroy();
	}
	JeongwooTalk = nullptr;
	GetWorldTimerManager().ClearTimer(JeongwooPollTimer);
	if (IsValid(StairNeighbor))
	{
		StairNeighbor->Destroy();
	}
	StairNeighbor = nullptr;
	GetWorldTimerManager().ClearTimer(StairNeighborTimer);
	StairNeighborDueAt = -1.0;
	StairNeighborThoughtAt = -1.0;
	if (IsValid(SiteCheckVisit))
	{
		SiteCheckVisit->Destroy();
	}
	SiteCheckVisit = nullptr;
	GetWorldTimerManager().ClearTimer(SiteCheckTimer);
	SiteCheckDueAt = -1.0;
	bSiteCheckPending = false;

	// 험은 액터가 아니라 구독이다. 지우지 않으면 시도마다 하나씩 쌓인다.
	if (UWorld* World = GetWorld())
	{
		if (UIGNoiseSubsystem* Noise = World->GetSubsystem<UIGNoiseSubsystem>())
		{
			for (int32* Handle : {&FridgeHumHandle, &BoilerHumHandle})
			{
				if (*Handle != INDEX_NONE)
				{
					Noise->UnregisterHumSource(*Handle);
				}
			}
		}
	}
	FridgeHumHandle = INDEX_NONE;
	BoilerHumHandle = INDEX_NONE;

	// 밤 베드와 건물 소리 시계. 이름 붙인 컴포넌트라 남기면 재시도의 NewObject가
	// 같은 이름에 막힌다.
	GetWorldTimerManager().ClearTimer(SettleTimerHandle);
	LastSettleKind = INDEX_NONE;
	GetWorldTimerManager().ClearTimer(NightWakeTorchTimer);
	GetWorldTimerManager().ClearTimer(NightOneDragTimer);
	GetWorldTimerManager().ClearTimer(NightOneDragFadeTimer);
	GetWorldTimerManager().ClearTimer(Unit401RadioFadeTimer);
	for (FTimerHandle* NightOneTimer : {
		&NightOneCeilingKnockTimer, &NightOneHoldTimer, &NightOneTorchTimer,
		&NightOneThoughtTimer, &NightOneBallastTimer, &NightOneRealizationTimer,
		&NightOneAboveTimer})
	{
		GetWorldTimerManager().ClearTimer(*NightOneTimer);
	}
	// 밤2~4를 여는 소리, 공동현관 뒤의 폰, 황순금의 기척과 신고 뒤의 대화.
	for (FTimerHandle* OpeningTimer : {
		&NightSettleTimer, &NightTwoDoorHoldTimer, &NightOpeningFollowTimer,
		&NightOpeningThoughtTimer, &NoSignalTimer, &HwangPeekTimer,
		&HwangPeekSceneTimer, &HwangPermissionTimer})
	{
		GetWorldTimerManager().ClearTimer(*OpeningTimer);
	}
	NightOpeningStep = 0;
	bHwangPeekLineShown = false;
	bResumingSealedHour = false;
	GetWorldTimerManager().ClearTimer(NightFourWallCoverTimer);
	for (UAudioComponent* Bed : NightAmbienceBeds)
	{
		if (IsValid(Bed))
		{
			Bed->Stop();
			Bed->DestroyComponent();
		}
	}
	NightAmbienceBeds.Reset();
	// 소리도 같이 걷는다. 남겨 두면 다음 시도에서 같은 자리에 하나 더 얹혀
	// 마스킹은 그대로인데 소리만 두 배가 된다. 401호 라디오도 이름 붙인 루프다.
	for (TObjectPtr<UAudioComponent>* Loop : {&FridgeHumLoop, &BoilerHumLoop, &Unit401PrayerLoop})
	{
		if (*Loop)
		{
			(*Loop)->Stop();
			(*Loop)->DestroyComponent();
			*Loop = nullptr;
		}
	}
}

bool AIGListenerGreyboxDirector::SetupStage()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	// 이 함수는 중간 어디서든 false로 빠진다. 빠진 자리까지 세운 것을
	// 남겨 두면 다음 시도가 같은 이름으로 스폰하다 실패한다.
	DestroyPartialStage();

	if (!WorldScene.IsValid())
	{
		for (TActorIterator<AIGPrologueWorldScene> It(World); It; ++It)
		{
			WorldScene = *It;
			break;
		}
	}
	if (!Player.IsValid())
	{
		for (TActorIterator<AIGPlayerCharacter> It(World); It; ++It)
		{
			Player = *It;
			break;
		}
	}
	const AIGPrologueWorldScene* Scene = WorldScene.Get();
	AIGPlayerCharacter* PlayerCharacter = Player.Get();
	if (!Scene || !PlayerCharacter
		|| Scene->GetCorridorFixtureCount() < 2)
	{
		return false;
	}

	NoiseSubsystem = World->GetSubsystem<UIGNoiseSubsystem>();
	if (!NoiseSubsystem)
	{
		return false;
	}

	// 순찰 정지 지점은 복도 조명 기구를 따라 서쪽에서 동쪽으로 간다.
	// 만들어 둔 복도가 곧 경로이고, 좌표를 여기서 중복해서 적지 않는다.
	const float WalkZ =
		IGListenerGreybox::FourthFloorZ + IGListenerGreybox::EntityHalfHeight + 2.0f;
	TArray<FVector> PatrolPoints;
	for (int32 Index = 0; Index < Scene->GetCorridorFixtureCount(); ++Index)
	{
		const FVector Fixture = Scene->GetCorridorFixtureLocation(Index);
		PatrolPoints.Add(FVector(Fixture.X, Fixture.Y, WalkZ));
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParameters.Name = TEXT("ListenerEntityGreybox");
	Entity = World->SpawnActor<AIGListenerEntity>(
		AIGListenerEntity::StaticClass(),
		FTransform(FRotator::ZeroRotator, PatrolPoints[0]),
		SpawnParameters);
	if (!Entity)
	{
		return false;
	}
	Entity->SetPatrolPoints(PatrolPoints);
	// §4.5 닫힌 403호 앞에서 두드리고, 기다렸다가, 떠난다. 집 안의 Y 하한은 문면
	// 안쪽이라 문 바로 앞 복도에 선 유담은 집 안으로 치지 않는다. 동쪽은 현관 옆
	// 욕실(X 410까지)을 품는다.
	Entity->SetHomeDoor(
		Scene->GetHomeDoor(),
		FBox(
			FVector(-190.0f, AIGPrologueWorldScene::HomeDoorY + 10.0f,
				AIGPrologueWorldScene::FourthFloorZ - 20.0f),
			FVector(410.0f, 235.0f, AIGPrologueWorldScene::FourthFloorZ + 230.0f)));
	// 5층으로 오르는 계단 입구 바로 앞 복도. 위층 사람은 층을 오르지 못해 위층 소리에는
	// 여기까지 와서 위를 향해 두드린다(§8 3-3, 3-4).
	Entity->SetStairFoot(FVector(-277.5f, -290.0f, WalkZ));

	FActorSpawnParameters LoopParameters;
	LoopParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	LoopParameters.Name = TEXT("NightLoopDirectorGreybox");
	NightLoop = World->SpawnActor<AIGNightLoopDirector>(
		AIGNightLoopDirector::StaticClass(),
		FTransform::Identity,
		LoopParameters);
	if (!NightLoop)
	{
		return false;
	}
	NightLoop->RegisterEntity(Entity);
	// 4시 반의 침대는 플레이어가 실제로 깨어난 자리다.
	NightLoop->SetWakeTransform(PlayerCharacter->GetActorTransform());
	if (bMercyNoteProbeRequested)
	{
		NightLoop->PrimeMercyNoteCaptureProbe();
	}

	// 자리를 먼저 잡아 두고 마스킹과 소리가 같은 값을 읽는다. 각자 계산하면
	// 한쪽만 옮겨도 조용히 어긋난다.
	const FVector FridgeHumLocation =
		Scene->GetFridgeLocation()
			+ FVector(0.0f, 0.0f, IGListenerGreybox::FridgeHumHeightOffset);
	FridgeHumHandle = NoiseSubsystem->RegisterHumSource(
		FridgeHumLocation,
		IGListenerGreybox::FridgeHumRadius,
		IGListenerGreybox::FridgeHumMasking);
	FridgeHumLoop = IGAudio::SpawnHumLoopAt(
		this,
		TEXT("GreyboxFridgeHum"),
		FridgeHumLocation,
		IGListenerGreybox::FridgeHumRadius);

	const FVector BoilerHumLocation =
		AIGPrologueWorldScene::GetBoilerCupboardLocation();
	BoilerHumHandle = NoiseSubsystem->RegisterHumSource(
		BoilerHumLocation,
		IGListenerGreybox::BoilerHumRadius,
		IGListenerGreybox::BoilerHumMasking);
	BoilerHumLoop = IGAudio::SpawnHumLoopAt(
		this,
		TEXT("GreyboxBoilerHum"),
		BoilerHumLocation,
		IGListenerGreybox::BoilerHumRadius);

	// 험 반경 2m 밖의 복도는 통째로 무음이었다. 복도·계단실·5층에 베드를 깔고
	// 건물이 밤 사이 한 번씩 소리를 내게 한다.
	SpawnNightAmbienceBeds();
	ScheduleNextSettle();

	// 이어 하는 세션은 추격자를 그동안 쌓은 초조함 그대로 돌려준다.
	if (const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative())
	{
		Entity->SetAggressionTier(Narrative->GetAggressionTier());
	}

	// 그 한 시간. 캡처와 데모 투어는 끝이 있는 걸음이어야 해서
	// 봉쇄하지 않는다. SpawnReturnBoundary가 CH01 복귀 경계에 이미 두는 예외와 같다.
	const bool bCaptureTour =
		FParse::Param(FCommandLine::Get(), TEXT("IGCapture"))
		|| FParse::Param(FCommandLine::Get(), TEXT("IGDemo"))
		|| FParse::Param(FCommandLine::Get(), TEXT("IGDemoFrames"));
	if (!bCaptureTour)
	{
		FActorSpawnParameters PhaseParameters;
		PhaseParameters.SpawnCollisionHandlingOverride =
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		PhaseParameters.Name = TEXT("NightPhaseDirectorGreybox");
		NightPhase = World->SpawnActor<AIGNightPhaseDirector>(
			AIGNightPhaseDirector::StaticClass(),
			FTransform::Identity,
			PhaseParameters);
		if (!NightPhase)
		{
			return false;
		}
		NightPhase->Configure(const_cast<AIGPrologueWorldScene*>(Scene), PlayerCharacter);
		// 시간 경계는 첫 봉쇄 전에 바인딩한다.
		// 그래야 첫 브로드캐스트가 이 디렉터가 연결한 모든 리스너에 닿는다.
		NightPhase->OnHourActiveChanged.AddUObject(
			this, &AIGListenerGreyboxDirector::HandleHourActiveChanged);
		NightPhase->OnNightGoalRecorded.AddUObject(
			this, &AIGListenerGreyboxDirector::HandleNightGoalRecorded);
		// 그 시간의 공동현관을 밀면 폰이 신호를 못 잡는다(§1 규칙 1). 문은 씬의
		// 것이라 셋업을 다시 돌 때마다 묶음이 쌓이지 않게 먼저 푼다.
		if (AIGSwingDoor* Entrance = Scene->GetBuildingDoor())
		{
			Entrance->OnLockedAttempt.RemoveAll(this);
			Entrance->OnLockedAttempt.AddUObject(
				this, &AIGListenerGreyboxDirector::HandleSealedEntranceTried);
		}
	}

	// P1은 로비에 있고, 씬이 지금쯤 그 로비를 다 만들어 놨다.
	FActorSpawnParameters PuzzleParameters;
	PuzzleParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	PuzzleParameters.Name = TEXT("MissingFloorPuzzleOneDirector");
	PuzzleOne = World->SpawnActor<AIGMissingFloorPuzzleOneDirector>(
		AIGMissingFloorPuzzleOneDirector::StaticClass(),
		FTransform::Identity,
		PuzzleParameters);
	if (!PuzzleOne
		|| !PuzzleOne->Configure(const_cast<AIGPrologueWorldScene*>(Scene)))
	{
		return false;
	}

	// 밤1 정해 둔 비트: 계단참 목격과 소화기 튜토리얼.
	// 카메오가 밤 무대가 돌리는 경로 위 그 자리로 존재를 되돌려 놓을 수 있게
	// 복도 경로를 넘겨 준다.
	FActorSpawnParameters BeatParameters;
	BeatParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	BeatParameters.Name = TEXT("NightOneBeatDirector");
	NightOneBeats = World->SpawnActor<AIGNightOneBeatDirector>(
		AIGNightOneBeatDirector::StaticClass(),
		FTransform::Identity,
		BeatParameters);
	if (!NightOneBeats
		|| !NightOneBeats->Configure(
			const_cast<AIGPrologueWorldScene*>(Scene),
			Entity,
			PlayerCharacter,
			PatrolPoints))
	{
		return false;
	}

	// 밤2 비트 2-1: 403호 현관문의 노크. 같은 복도 경로를 넘겨 준다.
	// 도어스코프 너머의 형체는 빌려 온 진짜 존재라서
	// 비트가 놓아주면 순찰로 돌아가야 한다.
	FActorSpawnParameters NightTwoBeatParameters;
	NightTwoBeatParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	NightTwoBeatParameters.Name = TEXT("MissingFloorNightTwoBeatDirector");
	NightTwoBeats = World->SpawnActor<AIGMissingFloorNightTwoBeatDirector>(
		AIGMissingFloorNightTwoBeatDirector::StaticClass(),
		FTransform::Identity,
		NightTwoBeatParameters);
	if (!NightTwoBeats
		|| !NightTwoBeats->Configure(
			const_cast<AIGPrologueWorldScene*>(Scene),
			Entity,
			PlayerCharacter,
			PatrolPoints))
	{
		return false;
	}

	// 밤2: 관리실과 P2. 밤마다 스폰해서 자유 탐험이 막히지 않게 한다.
	// 증거가 어느 밤에 중요한지는 벽이 아니라 이야기가 정한다.
	FActorSpawnParameters PuzzleTwoParameters;
	PuzzleTwoParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	PuzzleTwoParameters.Name = TEXT("MissingFloorPuzzleTwoDirector");
	PuzzleTwo = World->SpawnActor<AIGMissingFloorPuzzleTwoDirector>(
		AIGMissingFloorPuzzleTwoDirector::StaticClass(),
		FTransform::Identity,
		PuzzleTwoParameters);
	if (!PuzzleTwo
		|| !PuzzleTwo->Configure(const_cast<AIGPrologueWorldScene*>(Scene)))
	{
		return false;
	}

	// 밤3: the gate, the annex, and the two puzzles that end in an answer.
	FActorSpawnParameters NightThreeParameters;
	NightThreeParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	NightThreeParameters.Name = TEXT("MissingFloorNightThreeDirector");
	NightThree = World->SpawnActor<AIGMissingFloorNightThreeDirector>(
		AIGMissingFloorNightThreeDirector::StaticClass(),
		FTransform::Identity,
		NightThreeParameters);
	if (!NightThree
		|| !NightThree->Configure(
			const_cast<AIGPrologueWorldScene*>(Scene),
			Entity,
			PlayerCharacter,
			PatrolPoints))
	{
		return false;
	}

	// §20.3의 자동 안전망 둘. 밤3 뒤에 스폰해서, 존재가 귀를 대고 있는 모습이 보이는
	// 핵심 벽 퍼즐 하나를 넘겨 줄 수 있게 한다.
	FActorSpawnParameters MercyParameters;
	MercyParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	MercyParameters.Name = TEXT("MissingFloorMercyDirector");
	Mercy = World->SpawnActor<AIGMissingFloorMercyDirector>(
		AIGMissingFloorMercyDirector::StaticClass(),
		FTransform::Identity,
		MercyParameters);
	if (!Mercy)
	{
		return false;
	}
	Mercy->Configure(Entity, NightThree);

	FActorSpawnParameters FifthDawnParameters;
	FifthDawnParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	FifthDawnParameters.Name = TEXT("MissingFloorFifthDawnDirector");
	FifthDawn = World->SpawnActor<AIGMissingFloorFifthDawnDirector>(
		AIGMissingFloorFifthDawnDirector::StaticClass(),
		FTransform::Identity,
		FifthDawnParameters);
	if (!FifthDawn || !FifthDawn->ValidateTimeline())
	{
		return false;
	}

	FActorSpawnParameters EpilogueParameters;
	EpilogueParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	EpilogueParameters.Name = TEXT("MissingFloorEpilogueDirector");
	Epilogue = World->SpawnActor<AIGMissingFloorEpilogueDirector>(
		AIGMissingFloorEpilogueDirector::StaticClass(),
		FTransform::Identity,
		EpilogueParameters);
	if (!Epilogue || !AIGMissingFloorEpilogueDirector::ValidateTimelines())
	{
		return false;
	}
	Epilogue->OnCompleted.AddUObject(
		this, &AIGListenerGreyboxDirector::HandleEpilogueCompleted);

	// 밤4: 저장되는 세 가지 조절 청소 회로, 물리적인 벽 타격 다섯 번,
	// 공간으로 고르는 두 가지 애도 선택.
	FActorSpawnParameters NightFourParameters;
	NightFourParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	NightFourParameters.Name = TEXT("MissingFloorNightFourDirector");
	NightFour = World->SpawnActor<AIGMissingFloorNightFourDirector>(
		AIGMissingFloorNightFourDirector::StaticClass(),
		FTransform::Identity,
		NightFourParameters);
	if (!NightFour
		|| !NightFour->Configure(const_cast<AIGPrologueWorldScene*>(Scene)))
	{
		return false;
	}

	// 어둑시니와 문 밖의 손님. 어느 것도 진행을 잠그지 않으므로 생성에 실패해도
	// 스테이지는 유효하다. 시간이 흐르지 않는 둘러보기(캡처 투어)에서는 깨지 않는다.
	FActorSpawnParameters ThreatParameters;
	ThreatParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ThreatParameters.Name = TEXT("MissingFloorNightThreatDirector");
	NightThreats = World->SpawnActor<AIGNightThreatDirector>(
		AIGNightThreatDirector::StaticClass(),
		FTransform::Identity,
		ThreatParameters);
	if (NightThreats)
	{
		NightThreats->Configure(
			const_cast<AIGPrologueWorldScene*>(Scene),
			PlayerCharacter,
			Entity,
			NightLoop,
			NightPhase);
		// 밤4 손님은 5층 철문으로도 온다.
		NightThreats->SetAnnexDoor(NightThree ? NightThree->GetAnnexGate() : nullptr);
	}
	if (NightFour)
	{
		NightFour->SetAnnexGate(NightThree ? NightThree->GetAnnexGate() : nullptr);
	}

	// 밤3에 계단을 도는 관리인. 진행을 잠그지 않으므로 실패해도 스테이지는 유효하다.
	FActorSpawnParameters ManagerParameters;
	ManagerParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ManagerParameters.Name = TEXT("MissingFloorManagerPatrol");
	ManagerPatrol = World->SpawnActor<AIGManagerPatrol>(
		AIGManagerPatrol::StaticClass(),
		FTransform::Identity,
		ManagerParameters);
	if (ManagerPatrol)
	{
		ManagerPatrol->Configure(
			const_cast<AIGPrologueWorldScene*>(Scene),
			PlayerCharacter,
			Entity,
			NightLoop);
	}

	// 「302호에 남은 짐」. 진행을 잠그지 않는다(공지·장면·물건이 없어도 이야기는 이어진다).
	FActorSpawnParameters LeftoverParameters;
	LeftoverParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	LeftoverParameters.Name = TEXT("MissingFloorLeftoverDirector");
	Leftover = World->SpawnActor<AIGMissingFloorLeftoverDirector>(
		AIGMissingFloorLeftoverDirector::StaticClass(),
		FTransform::Identity,
		LeftoverParameters);
	if (Leftover
		&& !Leftover->Configure(
			const_cast<AIGPrologueWorldScene*>(Scene),
			PlayerCharacter,
			Entity,
			NightLoop,
			NightPhase,
			NightTwoBeats,
			ManagerPatrol))
	{
		Leftover->Destroy();
		Leftover = nullptr;
	}

	// 밤 목표: 퍼즐마다 한 번씩 알린다. 그게 밤을 끝내는지는 시간대가 정한다.
	PuzzleOne->OnSolved.AddUObject(
		this, &AIGListenerGreyboxDirector::HandleNightOneSolved);
	PuzzleTwo->OnSolved.AddUObject(
		this, &AIGListenerGreyboxDirector::HandleNightTwoSolved);
	NightTwoBeats->OnReturnedHome.AddUObject(
		this, &AIGListenerGreyboxDirector::HandleNightTwoReturnedHome);
	NightThree->OnSolved.AddUObject(
		this, &AIGListenerGreyboxDirector::HandleNightThreeSolved);
	NightThree->OnReturnedHome.AddUObject(
		this, &AIGListenerGreyboxDirector::HandleNightThreeReturnedHome);
	NightThree->OnDistantSeoDropped.AddUObject(
		this, &AIGListenerGreyboxDirector::HandleDistantSeoDropped);
	FifthDawn->OnCompleted.AddUObject(
		this, &AIGListenerGreyboxDirector::HandleFifthDawnCompleted);
	NightFour->SetFifthDawn(FifthDawn);
	NightFour->OnResolved.AddUObject(
		this, &AIGListenerGreyboxDirector::HandleNightFourResolved);
	if (AIGMissingFloorEvidence* Eviction = NightFour->GetEvictionNotice())
	{
		// 요구서를 읽으면 신고 문자 줄기가 이어진다(사진 문자와 마지막 한 줄).
		Eviction->OnExamined.AddUObject(
			this, &AIGListenerGreyboxDirector::HandleEvictionNoticeRead);
	}

	// 낮 동사. 침대가 주기를 넘기고, 401호 문이 거기에 답한다.
	UStaticMesh* CubeMesh =
		LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh)
	{
		FActorSpawnParameters DayParameters;
		DayParameters.SpawnCollisionHandlingOverride =
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		DayParameters.Name = TEXT("MissingFloorSleepTarget");
		SleepTarget = World->SpawnActor<AIGMissingFloorEvidence>(
			AIGMissingFloorEvidence::StaticClass(),
			FTransform(
				FRotator::ZeroRotator,
				FVector(-140.0f, 98.0f, 956.0f)),
			DayParameters);
		if (SleepTarget)
		{
			SleepTarget->Tags.Add(FName(TEXT("MissingFloor.Verb.Sleep")));
			SleepTarget->Configure(
				CubeMesh,
				nullptr,
				FVector(88.0f, 180.0f, 18.0f),
				NSLOCTEXT("IGMissingFloor", "SleepPrompt", "눕기"),
				FText::GetEmpty(),
				EIGMissingFloorTruth::None,
				EIGMissingFloorSource::None,
				1.2f,
				0.05f,
			/*bPresentationVisible=*/false);
			SleepTarget->OnExamined.AddUObject(
				this, &AIGListenerGreyboxDirector::HandleSleepRequested);
		}

		// 밤1 P1 뒤. 위에서 켜진 안정기는 4층 복도 천장 이 자리에서 가장 크게 운다. 귀를 대는
		// 판정만 세우고 그림은 두지 않는다. 밤1에 P1을 푼 뒤에만 켠다.
		DayParameters.Name = TEXT("MissingFloorNightOneCeilingListen");
		NightOneCeilingListen = World->SpawnActor<AIGMissingFloorEvidence>(
			AIGMissingFloorEvidence::StaticClass(),
			FTransform(FRotator::ZeroRotator, FVector(300.0f, -305.0f, 1125.0f)),
			DayParameters);
		if (NightOneCeilingListen)
		{
			NightOneCeilingListen->Configure(
				CubeMesh,
				nullptr,
				FVector(70.0f, 55.0f, 8.0f),
				NSLOCTEXT("IGMissingFloor", "NightOneCeilingListenPrompt", "귀 기울이기"),
				FText::GetEmpty(),
				EIGMissingFloorTruth::None,
				EIGMissingFloorSource::None,
				1.0f,
				0.03f,
				/*bPresentationVisible=*/false);
			NightOneCeilingListen->Tags.AddUnique(FName(TEXT("MissingFloor.Verb.Listen")));
			NightOneCeilingListen->OnExamined.AddUObject(
				this, &AIGListenerGreyboxDirector::HandleNightOneCeilingListened);
			NightOneCeilingListen->SetInteractionEnabled(false);
		}

		// 노크 판정은 손잡이에서 가슴 높이까지(Z 975..1035)만 받는다. 그 위
		// 귀 높이는 라디오 엿듣기 판정이 같은 면에 따로 있다. 둘이 같은 두께에
		// 높이만 나뉘어 있어서 어느 쪽도 다른 쪽을 가리지 못한다. 가로는 문짝
		// 가운데에서 손잡이(X -118) 쪽으로 넓힌다(X -162..-112). 왼쪽
		// X -182..-162는 나중에 문에 걸리는 황순금 일지 자리라 비워 둔다.
		DayParameters.Name = TEXT("MissingFloorUnit401Door");
		Unit401Door = World->SpawnActor<AIGMissingFloorEvidence>(
			AIGMissingFloorEvidence::StaticClass(),
			FTransform(
				FRotator::ZeroRotator,
				FVector(-137.0f, -237.0f, 1005.0f)),
			DayParameters);
		if (Unit401Door)
		{
			Unit401Door->Configure(
				CubeMesh,
				nullptr,
				FVector(50.0f, 3.0f, 60.0f),
				NSLOCTEXT("IGMissingFloor", "Unit401Prompt", "두드리기"),
				FText::GetEmpty(),
				EIGMissingFloorTruth::None,
				EIGMissingFloorSource::None,
				0.0f,
				0.15f,
				/*bPresentationVisible=*/false);
			Unit401Door->OnExamined.AddUObject(
				this, &AIGListenerGreyboxDirector::HandleUnit401Knocked);
		}

		SpawnOptionalWitnesses(CubeMesh);

	// §13 13행. 낮에 폰으로 보는 글이라 종이가 아니라 폰 화면으로 띄운다.
	// 진실 표에 들어가지 않는다 — 이건 출처가 아니라 심기다.
	{
		FActorSpawnParameters ListingParameters;
		ListingParameters.SpawnCollisionHandlingOverride =
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ListingParameters.Name = TEXT("MissingFloorUsedListingNote");
		UsedListingNote = World->SpawnActor<AIGReadableNote>(
			AIGReadableNote::StaticClass(),
			FTransform(
				FRotator(0.0f, -12.0f, 0.0f),
				FVector(-64.0f, -180.0f, WorldScene->GetDeskSurfaceWorldZ() + 0.8f)),
			ListingParameters);
		if (UsedListingNote)
		{
			UMaterialInterface* PhoneMaterial = LoadObject<UMaterialInterface>(
				nullptr,
				TEXT("/Game/Prototype/Materials/M_PlasticDark.M_PlasticDark"));
			UsedListingNote->ConfigurePrototypeVisuals(
				CubeMesh, PhoneMaterial, FVector(7.0f, 14.0f, 1.6f));
			UsedListingNote->SetPhoneNotificationPresentation();
			UsedListingNote->SetInteractionPrompt(
				NSLOCTEXT("IGMissingFloor", "UsedListingPrompt", "보기"));
			UsedListingNote->SetNoteText(
				NSLOCTEXT("IGMissingFloor", "UsedListingTitle", "달빛  ·  동네 중고 거래"),
				{
					NSLOCTEXT("IGMissingFloor", "UsedListing1", "피아노 조율 공구 일괄 (튜닝해머 외 11점)"),
					NSLOCTEXT("IGMissingFloor", "UsedListing2", "무영동  ·  직거래만  ·  30,000원"),
					FText::GetEmpty(),
					NSLOCTEXT("IGMissingFloor", "UsedListing3", "세입자가 두고 간 짐 정리합니다. 상태 좋아요."),
					FText::GetEmpty(),
					NSLOCTEXT("IGMissingFloor", "UsedListing4", "작년 8월 12일  ·  거래 완료"),
				});
			UsedListingNote->OnReadStateChanged.AddDynamic(
				this, &AIGListenerGreyboxDirector::HandleUsedListingRead);
			// 유담의 폰은 한 대다. 밤2에 녹음하러 현관 바닥에 내려놓았거나 아침에
			// 들고 재생하는 동안은 탁자에 없다. 다 들으면 탁자로 돌아온다. 그 시간
			// 동안은 시간 경계(HandleHourActiveChanged)가 다시 본다.
			if (PuzzleTwo)
			{
				PuzzleTwo->OnPhoneInUseChanged.AddUObject(
					this, &AIGListenerGreyboxDirector::RefreshTablePhone);
			}
			RefreshTablePhone();
		}
	}

	if (bProductionMode)
		{
			SpawnArrivalInteractables(CubeMesh);
		}
		SpawnDoor403Notes();
		SpawnJeongwooTalk(CubeMesh);
	}

	// 처음 시간대 상태는 이 액터들이 생기기 전에 발화했으니, 이제 생겼으니 적용한다.
	// 밤 단계가 없으면(캡처 투어) 모든 게 기본값 그대로 두고 아무것도 재우지 않는다.
	if (NightPhase)
	{
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		if (bProductionMode && Narrative)
		{
			if (Narrative->GetNightIndex() <= 0)
			{
				HandleHourActiveChanged(false);
				InitializeArrivalSequence();
			}
			else if (Narrative->IsHourSealed())
			{
				bResumingSealedHour = true;
				NightPhase->ResumeTheHour(
					Narrative->GetNightIndex(),
					Narrative->GetNightElapsedSeconds());
				bResumingSealedHour = false;
				RefreshSleepTarget();
			}
			else
			{
				// 불러온 낮. 건물은 입주 저녁 모습으로 지어지고 아침은 새벽을 지날 때만 선다. 낮 저장을 이어
				// 하면 방이 저녁처럼 어두워 공포가 올라 심장 소리까지 났다. 새벽과 같은 길로 아침을 세운다.
				if (AIGPrologueWorldScene* Building = WorldScene.Get())
				{
					Building->SetTheHourSealed(false);
				}
				HandleHourActiveChanged(false);
				if (APlayerController* Controller = World->GetFirstPlayerController())
				{
					if (AIGHorrorHUD* Hud = Cast<AIGHorrorHUD>(Controller->GetHUD()))
					{
						Hud->SetNightPresentation(false);
						Hud->SetObjectiveProvider(NightPhase);
					}
				}
			}
		}
		else
		{
			NightPhase->BeginTheHour(/*NightIndex=*/1);
		}
	}

	UE_LOG(LogTemp, Display,
		TEXT("MISSINGFLOOR_GREYBOX stage ready: %d patrol stops, entity at %s, "
			"hour_sealed=%d"),
		PatrolPoints.Num(),
		*PatrolPoints[0].ToCompactString(),
		Scene->IsTheHourSealed() ? 1 : 0);
	return true;
}

void AIGListenerGreyboxDirector::SpawnOptionalWitnesses(UStaticMesh* CubeMesh)
{
	UWorld* World = GetWorld();
	if (!World || !CubeMesh)
	{
		return;
	}

	UStaticMesh* BowlMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Meshes/SM_WitnessWaterBowl.SM_WitnessWaterBowl"));
	UStaticMesh* EnvelopeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Meshes/SM_WitnessPrescriptionEnvelope.SM_WitnessPrescriptionEnvelope"));
	UStaticMesh* ButtsMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Meshes/SM_WitnessCigaretteButts.SM_WitnessCigaretteButts"));
	UStaticMesh* RosterMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Meshes/SM_WitnessStoreRoster.SM_WitnessStoreRoster"));

	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// 뒤편 통로에서도 입주 조사를 시작할 수 있다. 안내문은 본 줄거리의 필수 조건이 아니다.
	Parameters.Name = TEXT("NeighborhoodDeliveryNote");
	NeighborhoodDeliveryNote = World->SpawnActor<AIGReadableNote>(AIGReadableNote::StaticClass(),
		FTransform(FRotator::ZeroRotator, FVector(2045, -1468.5f, 151)), Parameters);
	if (NeighborhoodDeliveryNote)
	{
		NeighborhoodDeliveryNote->ConfigurePrototypeVisuals(CubeMesh,
			LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Prototype/Materials/M_NeighborhoodDelivery.M_NeighborhoodDelivery")),
			FVector(36, 0.5, 48));
		NeighborhoodDeliveryNote->SetInteractionPrompt(NSLOCTEXT("IGMissingFloor", "DeliveryPrompt", "읽기"));
		// 읽기 화면은 벽의 인쇄물(T_NeighborhoodDelivery_D, Create-RetailGraphics.ps1)과 같은 줄을 옮긴다.
		NeighborhoodDeliveryNote->SetNoteText(NSLOCTEXT("IGMissingFloor", "DeliveryTitle", "택배 배송 안내"), {
			NSLOCTEXT("IGMissingFloor", "Delivery1", "달빛빌라 옥탑"),
			NSLOCTEXT("IGMissingFloor", "Delivery2", "부재 시 앞쪽 편의점에 맡겨 주세요."),
			NSLOCTEXT("IGMissingFloor", "Delivery3", "새벽24 무영로점"),
			NSLOCTEXT("IGMissingFloor", "DeliveryStorage", "장기 보관은 어렵습니다."),
			NSLOCTEXT("IGMissingFloor", "Delivery4", "달빛빌라 관리실  목한수") });
		NeighborhoodDeliveryNote->OnReadStateChanged.AddDynamic(this, &AIGListenerGreyboxDirector::HandleNeighborhoodDeliveryRead);
	}

	// 계산대 위 감열 프린터 바로 앞, 손님 쪽 상판. 나린이 포스에서 뽑아 뜯어 놓은 감열지 한 장이다
	// (뽑기 전에는 없다). 자리는 나린이 종이를 내려놓는 몸짓과 같은 값을 쓴다.
	Parameters.Name = TEXT("StoreParcelReceipt");
	StoreParcelReceipt = World->SpawnActor<AIGReadableNote>(AIGReadableNote::StaticClass(),
		AIGStoreClerk::GetReceiptRestTransform(), Parameters);
	if (StoreParcelReceipt)
	{
		StoreParcelReceipt->ConfigurePrototypeVisuals(CubeMesh,
			LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Prototype/Materials/M_PaperClean.M_PaperClean")),
			FVector(8.0f, 19.0f, 0.12f));
		StoreParcelReceipt->SetInteractionPrompt(NSLOCTEXT("IGMissingFloor", "StoreReceiptPrompt", "보기"));
		StoreParcelReceipt->SetNoteText(NSLOCTEXT("IGMissingFloor", "StoreReceiptTitle", "새벽24  ·  택배 보관 조회"), {
			NSLOCTEXT("IGMissingFloor", "StoreReceipt1", "받는 분: 달빛빌라 옥탑 백도하"),
			NSLOCTEXT("IGMissingFloor", "StoreReceipt2", "보관 접수  2024.07.29  소형 1"),
			NSLOCTEXT("IGMissingFloor", "StoreReceipt3", "수령  2024.08.02 14:12  대리 수령"),
			NSLOCTEXT("IGMissingFloor", "StoreReceipt4", "수령인 서명: 목한수 (관리실)"),
			NSLOCTEXT("IGMissingFloor", "StoreReceipt5", "메모: 본인 부탁 받았다고 함") });
		StoreParcelReceipt->OnReadStateChanged.AddDynamic(this, &AIGListenerGreyboxDirector::HandleStoreReceiptRead);
		StoreParcelReceipt->SetActorHiddenInGame(true);
		StoreParcelReceipt->SetActorEnableCollision(false);
		StoreParcelReceipt->SetInteractionEnabled(false);
	}

	// 401호 문선과 계단 사이의 빈 바닥. 종이까지 포함한 실제 메시 크기로 놓는다.
	Parameters.Name = TEXT("MissingFloorWitnessWaterBowl");
	WaterBowl = World->SpawnActor<AIGMissingFloorEvidence>(
		AIGMissingFloorEvidence::StaticClass(),
		FTransform(FRotator::ZeroRotator, FVector(-208.0f, -255.0f, 902.32f)),
		Parameters);
	if (WaterBowl)
	{
		WaterBowl->Configure(
			BowlMesh,
			LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Prototype/Materials/MI_WitnessWaterBowl.MI_WitnessWaterBowl")),
			FVector::ZeroVector,
			NSLOCTEXT("IGMissingFloor", "WitnessBowlPrompt", "살펴보기"),
			NSLOCTEXT(
				"IGMissingFloor",
				"WitnessBowlThought",
				"고양이 물그릇인가? 물은 깨끗하네."),
			EIGMissingFloorTruth::None,
			EIGMissingFloorSource::None,
			0.9f,
			0.04f);
		WaterBowl->OnExamined.AddUObject(
			this, &AIGListenerGreyboxDirector::HandleWaterBowlExamined);
	}

	// 셋째 낮 골목 건너 샛길 입구에 서 있던 서일영이 떨어뜨린 납작한 약봉투(§3.4).
	// 서일영이 섰던 자리(1240, -700) 바로 앞 아스팔트다. 서일영이 한 번 나타났다 간 뒤에만 있다.
	// 인쇄된 이름까지만 목격 근거가 된다. 지나가는 차의 차체(Y -677)보다 바깥이다.
	Parameters.Name = TEXT("MissingFloorWitnessSleepingPills");
	SleepingPills = World->SpawnActor<AIGMissingFloorEvidence>(
		AIGMissingFloorEvidence::StaticClass(),
		FTransform(FRotator(0.0f, -24.0f, 0.0f), FVector(1234.0f, -690.0f, .20f)),
		Parameters);
	if (SleepingPills)
	{
		SleepingPills->Configure(
			EnvelopeMesh,
			LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Prototype/Materials/MI_WitnessPrescriptionEnvelope.MI_WitnessPrescriptionEnvelope")),
			FVector::ZeroVector,
			NSLOCTEXT("IGMissingFloor", "WitnessPillsPrompt", "살펴보기"),
			// 독백은 주울 때 고른다. 녹음기를 들었는지에 따라 같은 이름이 다르게 읽힌다.
			FText::GetEmpty(),
			EIGMissingFloorTruth::None,
			EIGMissingFloorSource::None,
			0.9f,
			0.05f);
		SleepingPills->OnExamined.AddUObject(
			this, &AIGListenerGreyboxDirector::HandleSleepingPillsExamined);
		RefreshSleepingPills();
	}

	// 옥상 물탱크 받침 위. 받침은 (0,60) 중심 170×170×20이라 윗면이 Z=1220이고
	// X -85..85, Y -25..145다. 탱크 몸통(반지름 65)과 그 충돌 원기둥의 바운드(Y -5부터)를 비켜난
	// 남동쪽 귀퉁이에 눕힌다.
	// 받침 턱에 걸터앉아 끄던 자리다. 예전 1 m 기단(윗면 Z 1300)이 없어진 뒤에도
	// 그 높이에 남아 허공에 떠 있었다.
	Parameters.Name = TEXT("MissingFloorWitnessCigarettePack");
	CigarettePack = World->SpawnActor<AIGMissingFloorEvidence>(
		AIGMissingFloorEvidence::StaticClass(),
		FTransform(FRotator(0.0f, -34.0f, 0.0f), FVector(70.0f, -14.0f, 1220.42f)),
		Parameters);
	if (CigarettePack)
	{
		CigarettePack->Configure(
			ButtsMesh,
			LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Prototype/Materials/MI_WitnessCigaretteButts.MI_WitnessCigaretteButts")),
			FVector::ZeroVector,
			NSLOCTEXT("IGMissingFloor", "WitnessPackPrompt", "살펴보기"),
			// 대치의 「우리 오빠 여기 살았잖아요. 아저씨도 알았잖아요.」와 에필로그의
			// 「오빠가 쉬던 자리」가 이 한 줄에 기댄다.
			NSLOCTEXT(
				"IGMissingFloor",
				"WitnessPackThought",
				"꽁초 끝을 다 납작하게 눌러 놨네. 오빠도 이렇게 껐는데."),
			EIGMissingFloorTruth::None,
			EIGMissingFloorSource::None,
			0.9f,
			0.04f);
		CigarettePack->OnExamined.AddUObject(
			this, &AIGListenerGreyboxDirector::HandleCigarettePackExamined);
	}

	// 편의점 계산대 상판. 몸통(Z 6..96) 위에 강판 상판이 Z 96..99로 얹혀
	// 있다. 금전등록기(X 2596..2644)와 서쪽 소품(X 2494..2506) 사이의 빈
	// 자리에 클립보드를 눕힌다.
	Parameters.Name = TEXT("MissingFloorWitnessStoreRoster");
	StoreRoster = World->SpawnActor<AIGMissingFloorEvidence>(
		AIGMissingFloorEvidence::StaticClass(),
		FTransform(FRotator(0.0f, -9.0f, 0.0f), FVector(2556.0f, -193.0f, 99.68f)),
		Parameters);
	if (StoreRoster)
	{
		StoreRoster->Configure(
			RosterMesh,
			LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Prototype/Materials/MI_WitnessStoreRoster.MI_WitnessStoreRoster")),
			FVector::ZeroVector,
			NSLOCTEXT("IGMissingFloor", "WitnessRosterPrompt", "읽기"),
			NSLOCTEXT(
				"IGMissingFloor",
				"WitnessRosterThought",
				"평일 밤엔 나린이라는 사람이 일하나 봐."),
			EIGMissingFloorTruth::None,
			EIGMissingFloorSource::None,
			0.9f,
			0.04f);
		StoreRoster->OnExamined.AddUObject(
			this, &AIGListenerGreyboxDirector::HandleStoreRosterExamined);
	}

	// 작은 단서는 가까이서 읽는다. 먼 층까지 거리장·간접광 갱신에 넣지 않는다.
	// 얇은 봉투와 근무표는 받침 면의 그림자를 쓰고, 그릇·꽁초의 그림자는 남긴다.
	for (AIGMissingFloorEvidence* Evidence : {WaterBowl.Get(), SleepingPills.Get(), CigarettePack.Get(), StoreRoster.Get()})
	{
		if (!Evidence) continue;
		if (UStaticMeshComponent* Visual = Cast<UStaticMeshComponent>(Evidence->GetRootComponent()))
		{
			Visual->SetCullDistance(1600.0f);
			Visual->SetAffectDistanceFieldLighting(false);
			Visual->SetAffectDynamicIndirectLighting(false);
			if (Evidence == SleepingPills || Evidence == StoreRoster) Visual->SetCastShadow(false);
		}
	}

	// 401호 문 너머. 부피만 세우고 그림은 두지 않는다 — 여기 있는 것은
	// 물건이 아니라 소리다. 노크 판정 위, 귀를 댈 높이에만 문과 같은 면에
	// 둔다(Z 1041..1063, 402호 듣기 판정과 같은 높이). 예전처럼 문 앞 복도
	// 쪽에 크게 세우면 서서 문을 어디로 겨눠도 이 판정이 먼저 맞아서 노크를
	// 할 수 없었다. 위를 더 올리지 않는다 — 캡처 9가 호수판을 보려고 위로
	// 11도 드는데, 그 시선이 훑는 구체에 걸려 엿듣기 프롬프트가 찍힌다.
	Parameters.Name = TEXT("MissingFloorWitnessUnit401Radio");
	Unit401Radio = World->SpawnActor<AIGMissingFloorEvidence>(
		AIGMissingFloorEvidence::StaticClass(),
		FTransform(FRotator::ZeroRotator, FVector(-150.0f, -237.0f, 1052.0f)),
		Parameters);
	if (Unit401Radio)
	{
		Unit401Radio->Configure(
			CubeMesh,
			nullptr,
			FVector(30.0f, 3.0f, 22.0f),
			NSLOCTEXT(
				"IGMissingFloor", "WitnessRadioPrompt", "귀 대기"),
			FText::GetEmpty(),
			EIGMissingFloorTruth::None,
			EIGMissingFloorSource::None,
			1.0f,
			0.03f,
			/*bPresentationVisible=*/false);
		Unit401Radio->Tags.AddUnique(FName(TEXT("MissingFloor.Verb.Listen")));
		Unit401Radio->OnExamined.AddUObject(
			this, &AIGListenerGreyboxDirector::HandleUnit401RadioExamined);
	}

	// 그 문 너머의 소리(§8 0-4). 귀를 대는 판정은 위의 부피가 받고 여기서는
	// 소리만 세운다. 문 앞을 지나면 낮게 들리고, 밤에는 꺼져 있다가 새벽에
	// 돌아온다 — HandleHourActiveChanged가 켜고 끈다. 막간의 예불과 같은
	// 파형이라, 벽 속의 새벽에 들리는 소리를 이 문 앞에서 먼저 듣는다.
	Unit401PrayerLoop = NewObject<UAudioComponent>(this, TEXT("Unit401PrayerLoop"));
	if (Unit401PrayerLoop)
	{
		Unit401PrayerLoop->bAutoActivate = false;
		Unit401PrayerLoop->bAutoDestroy = false;
		Unit401PrayerLoop->RegisterComponent();
		Unit401PrayerLoop->SetWorldLocation(IGListenerGreybox::Unit401PrayerLocation);
		Unit401PrayerLoop->SetSound(UIGToneSequenceSoundWave::CreateMuffledPrayerRadio(this));
		// 배수는 0이 아닌 값에 두고 페이더로만 움직인다. 배수가 0이면
		// AdjustVolume으로는 영영 들리지 않는다.
		Unit401PrayerLoop->SetVolumeMultiplier(IGListenerGreybox::Unit401PrayerVolume);
		Unit401PrayerLoop->AttenuationSettings = IGAudio::MakeAttenuation(
			this, 40.0f, 200.0f, EIGAudioBus::World);
		Unit401PrayerLoop->bAllowSpatialization = true;
		// 복도에 선 사람과 소리 사이에는 벽이 없어 차폐가 걸리지 않는다.
		// 철문은 필터로 씌운다.
		Unit401PrayerLoop->SetLowPassFilterEnabled(true);
		Unit401PrayerLoop->SetLowPassFilterFrequency(
			IGListenerGreybox::Unit401PrayerDoorLowPassHz);
		if (UIGMissingFloorAudioSubsystem* AudioDirector =
			World->GetSubsystem<UIGMissingFloorAudioSubsystem>())
		{
			AudioDirector->RegisterPersistentBed(Unit401PrayerLoop, EIGAudioBus::World);
		}
	}

	// 메모보다 위쪽, 귀를 댈 높이에만 듣기 판정을 둔다. 문 앞을 크게 막으면
	// 보이는 종이를 겨눠도 보이지 않는 듣기 영역이 먼저 잡힌다.
	Unit402Listen = SpawnListeningVolume(
		CubeMesh,
		TEXT("MissingFloorWitnessUnit402Listen"),
		FVector(-30.0f, -237.15f, 1052.0f),
		FVector(38.0f, 0.2f, 30.0f),
		NSLOCTEXT(
			"IGMissingFloor", "WitnessUnit402Prompt", "귀 대기"));
	if (Unit402Listen)
	{
		Unit402Listen->OnExamined.AddUObject(
			this, &AIGListenerGreyboxDirector::HandleUnit402ListenExamined);
	}

	// 옥상 철문 안쪽. 계단탑 문(힌지 -320, 220)을 지나 옥상으로 나선 자리다.
	RoofDoorListen = SpawnListeningVolume(
		CubeMesh,
		TEXT("MissingFloorWitnessRoofDoorListen"),
		FVector(-300.0f, 250.0f, 1290.0f),
		FVector(40.0f, 40.0f, 60.0f),
		NSLOCTEXT(
			"IGMissingFloor", "WitnessRoofWindPrompt", "귀 대기"));
	if (RoofDoorListen)
	{
		RoofDoorListen->OnExamined.AddUObject(
			this, &AIGListenerGreyboxDirector::HandleRoofDoorListenExamined);
	}
}

AIGMissingFloorEvidence* AIGListenerGreyboxDirector::SpawnListeningVolume(
	UStaticMesh* CubeMesh,
	const TCHAR* ActorName,
	const FVector& Location,
	const FVector& Extent,
	const FText& Prompt)
{
	UWorld* World = GetWorld();
	if (!World || !CubeMesh)
	{
		return nullptr;
	}
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parameters.Name = ActorName;
	AIGMissingFloorEvidence* Volume = World->SpawnActor<AIGMissingFloorEvidence>(
		AIGMissingFloorEvidence::StaticClass(),
		FTransform(FRotator::ZeroRotator, Location),
		Parameters);
	if (!Volume)
	{
		return nullptr;
	}
	// 소음 0.03은 귀를 대는 값이다(§5.1의 엿듣기). 그림은 두지 않는다 —
	// 여기 있는 것은 물건이 아니라 소리다.
	Volume->Configure(
		CubeMesh,
		nullptr,
		Extent,
		Prompt,
		FText::GetEmpty(),
		EIGMissingFloorTruth::None,
		EIGMissingFloorSource::None,
		1.0f,
		0.03f,
		/*bPresentationVisible=*/false);
	Volume->Tags.AddUnique(FName(TEXT("MissingFloor.Verb.Listen")));
	return Volume;
}

FText AIGListenerGreyboxDirector::NarinSpeakerName() const
{
	// 나린은 제 이름을 대지 않고 명찰도 없다. 계산대 근무표의 「나린」을 본 뒤에야 이름으로 부른다.
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	return Narrative && Narrative->HasWitness(EIGMissingFloorWitness::StoreNightRoster)
		? NSLOCTEXT("IGMissingFloor", "NarinSpeaker", "나린")
		: NSLOCTEXT("IGMissingFloor", "NarinSpeakerUnknown", "편의점 직원");
}

void AIGListenerGreyboxDirector::HandleStoreRosterExamined(
	AIGMissingFloorEvidence* Evidence)
{
	if (UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative())
	{
		Narrative->RecordWitness(EIGMissingFloorWitness::StoreNightRoster);
	}
}

void AIGListenerGreyboxDirector::HandleUnit402ListenExamined(
	AIGMissingFloorEvidence* Evidence)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative)
	{
		return;
	}
	const bool bFirstHeard =
		Narrative->RecordWitness(EIGMissingFloorWitness::Unit402Silence);
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateVacantUnitTone(this),
		Evidence ? Evidence->GetActorLocation() : GetActorLocation(),
		0.58f,
		1.0f,
		90.0f,
		380.0f,
		EIGAudioBus::World);
	AIGHorrorHUD::PushAudioCaption(
		this,
		NSLOCTEXT(
			"IGMissingFloor",
			"WitnessUnit402Caption",
			"[안에서 아무 소리도 안 난다]"),
		2.8f);
	if (!bFirstHeard)
	{
		return;
	}
	// 험이 없다는 것은 헤드폰이 아니면 알아채기 어렵다. 처음 들었을 때 한 줄로
	// 짚는다. 메모를 읽었으면 메모와 한데 묶고, 메모 쪽이 먼저 되받았으면 소리만
	// 짚는다. 둘 다 아니면 메모를 읽을 때로 미룬다. 추론은 말하지 않는다 —
	// 밤1 이 문 안의 노크와 에필로그의 냉장고 문장이 나머지를 한다.
	FText Line;
	if (Narrative->HasBeatPlayed(FName(TEXT("Arrival.Unit402")))
		&& Narrative->MarkBeatPlayed(FName(TEXT("Witness.Unit402Vacancy"))))
	{
		Line = IGListenerGreybox::Unit402VacancyHeardThought();
	}
	else if (Narrative->HasBeatPlayed(FName(TEXT("Witness.Unit402Vacancy"))))
	{
		Line = NSLOCTEXT(
			"IGMissingFloor",
			"WitnessUnit402Thought",
			"냉장고 소리도 안 나네.");
	}
	if (Line.IsEmpty())
	{
		return;
	}
	if (IsScriptedRun())
	{
		AIGHorrorHUD::PushThought(this, Line, 3.4f);
		return;
	}
	// 톤(3.2초)이 거의 다 흐른 뒤에 말한다. 듣는 동안 글이 먼저 답하지 않게. 그 사이 붙잡혔으면 말하지 않는다.
	TFunction<bool()> SameScene = AIGHorrorHUD::MakeSceneGuard(this);
	GetWorldTimerManager().SetTimer(
		Unit402VacancyTimer,
		FTimerDelegate::CreateWeakLambda(this, [this, Line, SameScene]()
		{
			if (SameScene())
			{
				AIGHorrorHUD::PushThought(this, Line, 3.4f);
			}
		}),
		2.9f,
		false);
}

void AIGListenerGreyboxDirector::HandleRoofDoorListenExamined(
	AIGMissingFloorEvidence* Evidence)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative)
	{
		return;
	}
	Narrative->RecordWitness(EIGMissingFloorWitness::RoofDoorWind);
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateRoofDoorGust(this),
		Evidence ? Evidence->GetActorLocation() : GetActorLocation(),
		0.66f,
		1.0f,
		150.0f,
		900.0f,
		EIGAudioBus::World);
	AIGHorrorHUD::PushAudioCaption(
		this,
		NSLOCTEXT(
			"IGMissingFloor",
			"WitnessRoofWindCaption",
			"[바깥] 바람이 세졌다 약해지는 소리"),
		3.0f);
	// 짚는 것은 박자다. 밤4 대치의 「바람이 둘, 쉬고, 하나로 불어요?」가 이
	// 한 줄을 되받는다. 천장에서 두드리는 소리를 아직 못 들은 저녁에는 앞
	// 문장만 한다.
	AIGHorrorHUD::PushThought(
		this,
		Narrative->GetNightIndex() >= 1
			? NSLOCTEXT(
				"IGMissingFloor",
				"WitnessRoofWindThought",
				"바람 소리야. 천장에서 들은 건 분명히 두드리는 소리였는데.")
			: NSLOCTEXT(
				"IGMissingFloor",
				"WitnessRoofWindThoughtFirstEvening",
				"그냥 바람 소리네."),
		4.6f);
}

void AIGListenerGreyboxDirector::HandleUnit401RadioExamined(
	AIGMissingFloorEvidence* Evidence)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative)
	{
		return;
	}
	Narrative->RecordWitness(EIGMissingFloorWitness::Unit401DoorRadio);

	// 문 너머의 소리는 이미 §10.3에 있다. 말은 끝까지 알아들을 수 없고 가락만
	// 염불처럼 오르내린다. 문 앞의 라디오가 귀를 댄 동안 커졌다가 제 크기로
	// 돌아간다. 밤이면 그 시간의 새벽 예불이고, 귀를 떼면 다시 들리지 않는다.
	// 새로 틀지 않으니 여러 번 귀를 대도 루프가 쌓이지 않는다.
	GetWorldTimerManager().ClearTimer(Unit401PrayerReturnTimer);
	FadeUnit401Prayer(1.0f, 0.6f);
	GetWorldTimerManager().SetTimer(
		Unit401RadioFadeTimer,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			FadeUnit401Prayer(GetUnit401PrayerRestLevel(), 2.5f);
		}),
		5.2f,
		false);
	AIGHorrorHUD::PushThought(
		this,
		NSLOCTEXT(
			"IGMissingFloor",
			"WitnessRadioThought",
			"안에서 라디오 소리가 나네. 불경 방송인가?"),
		4.2f);
}

void AIGListenerGreyboxDirector::HandleWaterBowlExamined(
	AIGMissingFloorEvidence* Evidence)
{
	if (UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative())
	{
		Narrative->RecordWitness(EIGMissingFloorWitness::HwangWaterBowl);
	}
}

void AIGListenerGreyboxDirector::HandleSleepingPillsExamined(
	AIGMissingFloorEvidence* Evidence)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative)
	{
		return;
	}
	Narrative->RecordWitness(EIGMissingFloorWitness::SeoSleepingPills);
	// 5층 녹음기에서 서일영이 직접 이름을 대는 걸 들었으면 바로 알아본다. 아니면 봉투가
	// 떨어진 자리로 짐작할 뿐이다.
	AIGHorrorHUD::PushThought(
		this,
		Narrative->HasWitness(EIGMissingFloorWitness::SeoVoiceRecorder)
			? NSLOCTEXT(
				"IGMissingFloor",
				"WitnessPillsThoughtRecorder",
				"서일영… 녹음기에서 이름 대던 그 사람이네.")
			: NSLOCTEXT(
				"IGMissingFloor",
				"WitnessPillsThoughtAlley",
				"‘서일영 님’이라고 적혀 있네. 골목에 서 있던 그 사람 건가?"),
		4.2f);
}

void AIGListenerGreyboxDirector::HandleDistantSeoDropped()
{
	bSeoPillsDropped = true;
	RefreshSleepingPills();
}

void AIGListenerGreyboxDirector::RefreshSleepingPills()
{
	if (!SleepingPills)
	{
		return;
	}
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const bool bDropped = bSeoPillsDropped
		|| (Narrative && Narrative->HasBeatPlayed(FName(TEXT("Day3.DistantSeo"))));
	SleepingPills->SetActorHiddenInGame(!bDropped);
	SleepingPills->SetActorEnableCollision(bDropped);
	SleepingPills->SetInteractionEnabled(bDropped);
}

void AIGListenerGreyboxDirector::HandleCigarettePackExamined(
	AIGMissingFloorEvidence* Evidence)
{
	if (UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative())
	{
		Narrative->RecordWitness(EIGMissingFloorWitness::RooftopCigarettePack);
	}
}

void AIGListenerGreyboxDirector::SpawnArrivalInteractables(UStaticMesh* CubeMesh)
{
	UWorld* World = GetWorld();
	if (!World || !CubeMesh)
	{
		return;
	}

	UMaterialInterface* Paper = LoadObject<UMaterialInterface>(
		nullptr,
		TEXT("/Game/Prototype/Materials/M_PaperClean.M_PaperClean"));
	UMaterialInterface* Contract = LoadObject<UMaterialInterface>(
		nullptr,
		TEXT("/Game/Prototype/Materials/M_ArrivalContract.M_ArrivalContract"));
	UMaterialInterface* Cardboard = LoadObject<UMaterialInterface>(
		nullptr,
		TEXT("/Game/Prototype/Materials/M_MovingBoxCardboardUV.M_MovingBoxCardboardUV"));
	UMaterialInterface* Metal = LoadObject<UMaterialInterface>(
		nullptr,
		TEXT("/Game/Prototype/Materials/M_StainlessUV.M_StainlessUV"));
	UStaticMesh* MovingBoxMesh = LoadObject<UStaticMesh>(
		nullptr,
		TEXT("/Game/Photo/Props/cardboard_box_01/cardboard_box_01_1k/StaticMeshes/cardboard_box_01_1k.cardboard_box_01_1k"),
		nullptr,
		LOAD_NoWarn);

	auto SpawnEvidence = [this, World, CubeMesh](
		const TCHAR* Name,
		const FVector& Location,
		const FVector& Size,
		UStaticMesh* PresentationMesh,
		UMaterialInterface* Material,
		const FText& Prompt,
		const FText& Thought,
		const float HoldSeconds,
		const float Loudness)
	{
		FActorSpawnParameters Parameters;
		Parameters.Name = FName(Name);
		Parameters.SpawnCollisionHandlingOverride =
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AIGMissingFloorEvidence* Evidence =
			World->SpawnActor<AIGMissingFloorEvidence>(
				AIGMissingFloorEvidence::StaticClass(),
				FTransform(FRotator::ZeroRotator, Location),
				Parameters);
		if (Evidence)
		{
			Evidence->Configure(
				PresentationMesh ? PresentationMesh : CubeMesh,
				Material,
				Size,
				Prompt,
				Thought,
				EIGMissingFloorTruth::None,
				EIGMissingFloorSource::None,
				HoldSeconds,
				Loudness);
			Evidence->OnExamined.AddUObject(
				this,
				&AIGListenerGreyboxDirector::HandleArrivalEvidence);
		}
		return Evidence;
	};

	ArrivalContract = SpawnEvidence(
		TEXT("MissingFloorArrivalContract"),
		FVector(-85.0f, -178.0f, WorldScene->GetDeskSurfaceWorldZ() + 0.18f),
		FVector(21.0f, 29.7f, 0.12f),
		CubeMesh,
		Contract ? Contract : Paper,
		NSLOCTEXT("IGMissingFloor", "ArrivalContractPrompt", "읽기"),
		NSLOCTEXT(
			"IGMissingFloor",
			"ArrivalContractThought",
			"403호. 옥상은 같이 쓰는 거라고 돼 있네."),
		0.7f,
		0.02f);
	if (ArrivalContract)
	{
		// 얇은 종이는 두꺼운 물체처럼 그림자가 뜨지 않게 한다.
		ArrivalContract->GetPresentationMesh()->SetCastShadow(false);
		ArrivalContract->GetPresentationMesh()->SetAffectDistanceFieldLighting(false);
	}
	ArrivalParcelBox = SpawnEvidence(
		TEXT("MissingFloorArrivalParcelBox"),
		FVector(20.0f, 70.0f, 924.0f),
		FVector(48.0f, 38.0f, 48.0f),
		MovingBoxMesh,
		Cardboard,
		NSLOCTEXT("IGMissingFloor", "ArrivalParcelPrompt", "열기"),
		NSLOCTEXT(
			"IGMissingFloor",
			"ArrivalParcelThought",
			"백도하, 달빛빌라 501호… 주소를 못 찾았다고 돌아온 택배야."),
		0.9f,
		0.12f);
	ArrivalNotebookBox = SpawnEvidence(
		TEXT("MissingFloorArrivalNotebookBox"),
		FVector(82.0f, 145.0f, 918.0f),
		FVector(56.0f, 42.0f, 36.0f),
		MovingBoxMesh,
		Cardboard,
		NSLOCTEXT("IGMissingFloor", "ArrivalNotebookPrompt", "열기"),
		NSLOCTEXT(
			"IGMissingFloor",
			"ArrivalNotebookThought",
			"공방에 남아 있던 오빠 공구다. 늘 쓰던 튜닝 해머만 없네."),
		1.0f,
		0.13f);
	// 싱크대 하부장 앞 바닥. X 125에서는 상자가 하부장 문을 7 cm, X 116에서도 걸레받이 쪽을 3 cm 파고들었고
	// X 111에서는 드럼 세탁기 문 테두리에 1 cm 닿았다.
	ArrivalVoicemailBox = SpawnEvidence(
		TEXT("MissingFloorArrivalVoicemailBox"),
		FVector(108.0f, 62.0f, 913.0f),
		FVector(42.0f, 34.0f, 26.0f),
		MovingBoxMesh,
		Cardboard,
		NSLOCTEXT("IGMissingFloor", "ArrivalVoicemailPrompt", "열기"),
		NSLOCTEXT(
			"IGMissingFloor",
			"ArrivalVoicemailThought",
			"“유담아, 나 이사했어. 집이 좀 이상하긴 한데… 와 보면 알아. 문 두드리면 알지? 둘, 하나.”"),
		0.8f,
		0.09f);
	ArrivalStoreBell = SpawnEvidence(
		TEXT("MissingFloorArrivalStoreBell"),
		FVector(2690.0f, -216.0f, 101.55f),
		FVector(8.6f, 8.6f, 5.1f),
		LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Meshes/SM_ServiceBell.SM_ServiceBell")),
		nullptr,
		NSLOCTEXT("IGMissingFloor", "ArrivalStoreBellPrompt", "누르기"),
		FText::GetEmpty(),
		0.0f,
		0.10f);
	ArrivalUnit402Note = SpawnEvidence(
		TEXT("MissingFloorArrivalUnit402Note"),
		FVector(-30.0f, -237.04f, 1018.0f),
		FVector::ZeroVector,
		LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Meshes/SM_NeighborMemo402.SM_NeighborMemo402")),
		nullptr,
		NSLOCTEXT("IGMissingFloor", "Arrival402Prompt", "읽기"),
		NSLOCTEXT(
			"IGMissingFloor",
			"Arrival402Thought",
			"새벽마다 위에서 뭘 끄는 소리가 납니다. 혹시 같은 소리 들으시면 관리실에 말씀해 주세요. 402호"),
		0.5f,
		0.01f);
	if (ArrivalUnit402Note)
	{
		UStaticMeshComponent* NoteSurface = ArrivalUnit402Note->GetPresentationMesh();
		NoteSurface->SetCastShadow(false);
		NoteSurface->SetAffectDistanceFieldLighting(false);
		NoteSurface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		// 얇은 종이의 볼록 충돌은 가져오는 과정에서 납작해질 수 있다.
		// 읽기는 같은 크기의 별도 상자 판정으로 받고, 플레이어 이동은 막지 않는다.
		UBoxComponent* ReadArea = NewObject<UBoxComponent>(ArrivalUnit402Note, TEXT("ReadArea"));
		ArrivalUnit402Note->AddInstanceComponent(ReadArea);
		ReadArea->SetupAttachment(NoteSurface);
		ReadArea->SetMobility(EComponentMobility::Static);
		ReadArea->SetBoxExtent(FVector(7.4f, 0.1f, 5.25f));
		ReadArea->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		ReadArea->SetCollisionResponseToAllChannels(ECR_Ignore);
		ReadArea->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		ReadArea->SetGenerateOverlapEvents(false);
		ReadArea->SetCanEverAffectNavigation(false);
		ReadArea->RegisterComponent();
	}
	// 옥상 철문 계단 쪽 손잡이판의 열쇠 구멍. 문짝(SM_RooftopDoorLeaf)에 손잡이판과 열쇠 구멍이
	// 있으니 판정 상자만 그 자리에 둔다.
	ArrivalRoofLock = SpawnEvidence(
		TEXT("MissingFloorArrivalRoofLock"),
		FVector(-242.5f, 215.5f, 1290.0f),
		FVector(8.0f, 4.0f, 18.0f),
		CubeMesh,
		Metal,
		NSLOCTEXT("IGMissingFloor", "ArrivalRoofLockPrompt", "살펴보기"),
		NSLOCTEXT(
			"IGMissingFloor",
			"ArrivalRoofLockThought",
			"자물쇠가 채워져 있네. 옥상은 같이 쓴다더니."),
		0.8f,
		0.08f);
	if (ArrivalRoofLock)
	{
		ArrivalRoofLock->GetPresentationMesh()->SetVisibility(false);
	}
}

void AIGListenerGreyboxDirector::SpawnDoor403Notes()
{
	UWorld* World = GetWorld();
	AIGPrologueWorldScene* Scene = WorldScene.Get();
	AIGSwingDoor* Door = Scene ? Scene->GetHomeDoor() : nullptr;
	if (!World || !Door || Door403Notes.Num() > 0)
	{
		return;
	}
	struct FNoteSpec
	{
		const TCHAR* Mesh;
		FText Title;
		TArray<FText> Lines;
		/** 메시 좌표(문짝 바깥면 가운데 바닥 원점)의 종이 자리와 반 크기. build_notes303.py와 같다. */
		FVector ReadCenter;
		FVector ReadExtent;
	};
	// 읽기 화면은 종이에 적힌 줄 그대로다.
	const FText Signed = NSLOCTEXT("IGMissingFloor", "Note303Signed", "303호");
	const FNoteSpec Specs[] = {
		{TEXT("SM_Note303First"),
			NSLOCTEXT("IGMissingFloor", "Note303FirstTitle", "새로 오신 분,"),
			{NSLOCTEXT("IGMissingFloor", "Note303FirstLine1", "밤에는 발소리"),
				NSLOCTEXT("IGMissingFloor", "Note303FirstLine2", "조금만 조심해 주세요."),
				Signed},
			FVector(-9.0f, 0.0f, 152.0f), FVector(5.0f, 0.2f, 7.5f)},
		{TEXT("SM_Note303Second"),
			NSLOCTEXT("IGMissingFloor", "Note303SecondTitle", "새벽 4시 반에"),
			{NSLOCTEXT("IGMissingFloor", "Note303SecondLine1", "왜 걸어 다니세요?"),
				NSLOCTEXT("IGMissingFloor", "Note303SecondLine2", "다 울려요."),
				Signed},
			FVector(10.0f, 0.0f, 144.0f), FVector(5.0f, 0.2f, 7.5f)},
		{TEXT("SM_Note303Third"),
			NSLOCTEXT("IGMissingFloor", "Note303ThirdTitle", "참는 데도"),
			{NSLOCTEXT("IGMissingFloor", "Note303ThirdLine1", "한계가 있습니다."),
				Signed},
			FVector(-28.0f, 0.0f, 158.0f), FVector(10.5f, 0.2f, 14.85f)},
	};
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Specs); ++Index)
	{
		const FNoteSpec& Spec = Specs[Index];
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(
			nullptr, *FString::Printf(TEXT("/Game/Meshes/%s.%s"), Spec.Mesh, Spec.Mesh), nullptr, LOAD_NoWarn);
		Parameters.Name = FName(*FString::Printf(TEXT("MissingFloorDoor403Note%d"), Index + 1));
		AIGReadableNote* Note = Mesh
			? World->SpawnActor<AIGReadableNote>(AIGReadableNote::StaticClass(), FTransform::Identity, Parameters)
			: nullptr;
		Door403Notes.Add(Note);
		if (!Note)
		{
			continue;
		}
		Note->ConfigurePrototypeVisuals(Mesh, Mesh->GetMaterial(0), FVector(100.0f, 100.0f, 100.0f));
		Note->SetInteractionPrompt(NSLOCTEXT("IGMissingFloor", "Door403NotePrompt", "읽기"));
		Note->SetNoteText(Spec.Title, Spec.Lines);
		if (UStaticMeshComponent* Surface = Cast<UStaticMeshComponent>(Note->GetRootComponent()))
		{
			// 문짝에 붙어 같이 돈다. 정적 컴포넌트는 움직이는 피벗에 붙지 못한다.
			Surface->SetMobility(EComponentMobility::Movable);
			Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Surface->SetCastShadow(false);
			Surface->bAffectDistanceFieldLighting = false;
			UBoxComponent* ReadArea = NewObject<UBoxComponent>(Note, TEXT("ReadArea"));
			Note->AddInstanceComponent(ReadArea);
			ReadArea->SetupAttachment(Surface);
			ReadArea->SetMobility(EComponentMobility::Movable);
			ReadArea->SetRelativeLocation(Spec.ReadCenter);
			ReadArea->SetBoxExtent(Spec.ReadExtent);
			ReadArea->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			ReadArea->SetCollisionResponseToAllChannels(ECR_Ignore);
			ReadArea->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			ReadArea->SetGenerateOverlapEvents(false);
			ReadArea->SetCanEverAffectNavigation(false);
			ReadArea->RegisterComponent();
		}
		// 피벗의 +X가 복도 쪽 바깥면(문짝 두께 5 cm의 절반)이고 +Y가 경첩에서 손잡이 쪽이다. 배달
		// 자석과 같은 면에, 쪽지 메시의 앞(-Y)이 복도를 보게 돌려 단다.
		Note->AttachToComponent(Door->GetDoorPivot(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		Note->SetActorRelativeLocation(FVector(2.52f, AIGPrologueWorldScene::WideDoorLeafWidth * 0.5f, 0.0f));
		Note->SetActorRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	}
	RefreshDoor403Notes();
}

void AIGListenerGreyboxDirector::RefreshDoor403Notes()
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const int32 Night = Narrative ? Narrative->GetNightIndex() : 0;
	// 밤이 아닌데 밤 번호가 N이면 N째 낮이다. 기록이 없던 옛 저장으로 낮에 들어와도 그날까지
	// 붙었을 쪽지는 붙어 있다.
	const bool bDay = Narrative && !Narrative->IsHourSealed();
	for (int32 Index = 0; Index < Door403Notes.Num(); ++Index)
	{
		AIGReadableNote* Note = Door403Notes[Index];
		if (!Note)
		{
			continue;
		}
		bool bShown = Index == 0;
		if (Index == 1)
		{
			bShown = Narrative && (Narrative->HasBeatPlayed(IGListenerGreybox::Note303SecondBeat)
				|| Night >= 2 || (Night == 1 && bDay));
		}
		else if (Index == 2)
		{
			bShown = Narrative && (Narrative->HasBeatPlayed(IGListenerGreybox::Note303ThirdBeat)
				|| Night >= 3 || (Night == 2 && bDay));
		}
		Note->SetActorHiddenInGame(!bShown);
		Note->SetActorEnableCollision(bShown);
		Note->SetInteractionEnabled(bShown);
	}
}

void AIGListenerGreyboxDirector::PlayDoor403NotePosted()
{
	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	const AIGPrologueWorldScene* Scene = WorldScene.Get();
	AIGSwingDoor* Door = Scene ? Scene->GetHomeDoor() : nullptr;
	// 403호 안에서 문이 닫혀 있을 때만 들려준다. 다른 데서 이 자막이 뜨면 거짓말이다.
	if (!Pawn || !Door || !Door->IsFullyClosed()
		|| !IGListenerGreybox::Unit403Earshot.IsInsideOrOn(Pawn->GetActorLocation()))
	{
		return;
	}
	const FVector At = Door->GetDoorPivot()->GetComponentTransform().TransformPosition(
		FVector(8.0f, AIGPrologueWorldScene::WideDoorLeafWidth * 0.5f, 150.0f));
	IGAudio::SpawnOneShotAt(
		this, UIGToneSequenceSoundWave::CreatePickupRustle(this), At, 0.5f, 1.0f, 120.0f, 1100.0f, EIGAudioBus::World);
	AIGHorrorHUD::PushAudioCaptionAt(
		this, NSLOCTEXT("IGMissingFloor", "Note303PostedCaption", "현관문에 종이 붙이는 소리"), 2.0f, At);
	UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_DAY note303_posted_sound"));
	// 붙인 사람은 3층으로 내려간다. 4층 계단 목까지 복도를 걸어가는 발소리 다섯.
	Door403NoteStep = 0;
	GetWorldTimerManager().SetTimer(
		Door403NoteStepTimer,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			const int32 Step = Door403NoteStep++;
			if (Step >= 5)
			{
				GetWorldTimerManager().ClearTimer(Door403NoteStepTimer);
				return;
			}
			const FVector StepAt(100.0f - 85.0f * Step, -300.0f, IGListenerGreybox::FourthFloorZ + 5.0f);
			IGAudio::SpawnOneShotAt(
				this,
				IGAudio::SampleVariantOr(
					TEXT("Foot_Concrete"), 5, 303u + static_cast<uint32>(Step),
					[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreateFootstep(this, 0.9f, 0.5f); }),
				StepAt,
				0.32f - 0.04f * Step,
				FMath::FRandRange(0.97f, 1.03f),
				150.0f,
				1400.0f,
				EIGAudioBus::World);
			if (Step == 0)
			{
				AIGHorrorHUD::PushAudioCaptionAt(
					this, NSLOCTEXT("IGMissingFloor", "Note303StepsCaption", "계단 쪽으로 가는 발소리"), 2.2f, StepAt);
			}
		}),
		0.48f,
		true,
		1.4f);
}

void AIGListenerGreyboxDirector::InitializeArrivalSequence()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative)
	{
		return;
	}
	const bool bFirstEntry = Narrative->MarkBeatPlayed(FName(TEXT("Arrival.Started")));
	if (AIGPlayerCharacter* PlayerCharacter = Player.Get())
	{
		PlayerCharacter->SetCameraMotionEnabled(true);
	}
	if (APlayerController* Controller = GetWorld()->GetFirstPlayerController())
	{
		if (AIGHorrorHUD* Hud = Cast<AIGHorrorHUD>(Controller->GetHUD()))
		{
			Hud->SetNightPresentation(false);
			Hud->SetObjectiveProvider(this);
		}
	}
	if (bFirstEntry)
	{
		// 콜드 오픈(§8 0-1, §26.2). 검은 화면이 걷히면 계약서가 놓인 방이고, 위에서
		// 공구 카트 바퀴 하나가 구르다 멎는다. 제목은 그 뒤에 선다 — 카드가 먼저
		// 덮으면 소리가 카드 밑에 묻힌다. 밤3 5층에서 그 카트를 밀면 같은 바퀴가
		// 구른다. 지금은 아직 윗집 생활 소음으로 들린다.
		const FVector Above = Player.IsValid()
			? Player->GetActorLocation() + FVector(40.0f, 60.0f, 310.0f)
			: FVector(-40.0f, 60.0f, 1280.0f);
		auto PlayCasterRoll = [this, Above]()
		{
			IGAudio::SpawnOneShotAt(
				this,
				UIGToneSequenceSoundWave::CreateToolCartRoll(this),
				Above,
				0.58f,
				1.0f,
				90.0f,
				900.0f,
				EIGAudioBus::World);
			AIGHorrorHUD::PushAudioCaptionAt(
				this,
				NSLOCTEXT("IGMissingFloor", "ArrivalCasterCaption", "바퀴 구르다 멈추는 소리"),
				2.6f,
				Above);
		};
		auto ShowTitleCard = [this]()
		{
			AIGHorrorHUD::ShowChapterCard(
				this,
				NSLOCTEXT("IGMissingFloor", "ArrivalEyebrow", "입주 첫날 · 20:47"),
				NSLOCTEXT("IGMissingFloor", "ArrivalTitle", "Missing Floor"),
				NSLOCTEXT("IGMissingFloor", "ArrivalSubtitle", "오빠의 마지막 주소, 달빛빌라 501호"),
				4.6f);
		};
		if (IsScriptedRun())
		{
			// 캡처와 프로브는 예전처럼 같은 프레임에 카드를 세운다. 근접 사진이
			// 8.4초 뒤에 시작하므로 카드가 늦으면 그 사진을 덮는다.
			ShowTitleCard();
			PlayCasterRoll();
		}
		else
		{
			if (bArrivalOpeningHeldBlack)
			{
				if (APlayerController* Controller = GetWorld()->GetFirstPlayerController())
				{
					if (Controller->PlayerCameraManager)
					{
						Controller->PlayerCameraManager->StartCameraFade(
							1.0f,
							0.0f,
							IGListenerGreybox::ArrivalOpeningFadeSeconds,
							FLinearColor::Black,
							/*bShouldFadeAudio=*/false,
							/*bHoldWhenFinished=*/false);
					}
				}
				bArrivalOpeningHeldBlack = false;
			}
			GetWorldTimerManager().SetTimer(
				ArrivalColdOpenSoundTimer,
				FTimerDelegate::CreateWeakLambda(this, [PlayCasterRoll]() { PlayCasterRoll(); }),
				IGListenerGreybox::ArrivalCasterRollSeconds,
				false);
			GetWorldTimerManager().SetTimer(
				ArrivalTitleCardTimer,
				FTimerDelegate::CreateWeakLambda(this, [ShowTitleCard]() { ShowTitleCard(); }),
				IGListenerGreybox::ArrivalTitleCardSeconds,
				false);
		}
		RequestArrivalAutosave();
	}
	ReleaseArrivalOpeningBlack();
	// 첫 저녁의 생활음은 제목과 카드가 다 지나간 뒤에 시작한다.
	if (!IsScriptedRun() && !Narrative->HasBeatPlayed(FName(TEXT("Arrival.Slept"))))
	{
		ScheduleArrivalBaseline(25.0f, 35.0f);
	}
	UpdateArrivalSequence();
}

bool AIGListenerGreyboxDirector::AreArrivalBoxesOpened() const
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	return Narrative
		&& Narrative->HasBeatPlayed(FName(TEXT("Arrival.Box.Parcel")))
		&& Narrative->HasBeatPlayed(FName(TEXT("Arrival.Box.Notebook")))
		&& Narrative->HasBeatPlayed(FName(TEXT("Arrival.Box.Voicemail")));
}

void AIGListenerGreyboxDirector::UpdateArrivalSequence()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || Narrative->GetNightIndex() != 0)
	{
		return;
	}
	const bool bContract = Narrative->HasBeatPlayed(FName(TEXT("Arrival.Contract")));
	const bool bBoxes = AreArrivalBoxesOpened();
	const bool bStore = Narrative->HasBeatPlayed(FName(TEXT("Arrival.Store")));
	const bool bUnit401 = Narrative->HasBeatPlayed(FName(TEXT("Arrival.Unit401")));
	const bool bUnit402 = Narrative->HasBeatPlayed(FName(TEXT("Arrival.Unit402")));
	const bool bRoof = Narrative->HasBeatPlayed(FName(TEXT("Arrival.RoofDoor")));
	if (ArrivalContract)
	{
		ArrivalContract->SetInteractionEnabled(true);
		if (bContract) ArrivalContract->SetInteractionPrompt(NSLOCTEXT("IGMissingFloor", "ArrivalContractAgain", "다시 읽기"));
	}
	if (ArrivalParcelBox)
	{
		ArrivalParcelBox->SetInteractionEnabled(true);
		if (Narrative->HasBeatPlayed(FName(TEXT("Arrival.Box.Parcel"))))
			ArrivalParcelBox->SetInteractionPrompt(NSLOCTEXT("IGMissingFloor", "ArrivalParcelAgain", "다시 보기"));
	}
	if (ArrivalNotebookBox)
	{
		ArrivalNotebookBox->SetInteractionEnabled(true);
		if (Narrative->HasBeatPlayed(FName(TEXT("Arrival.Box.Notebook"))))
			ArrivalNotebookBox->SetInteractionPrompt(NSLOCTEXT("IGMissingFloor", "ArrivalNotebookAgain", "다시 보기"));
	}
	if (ArrivalVoicemailBox)
	{
		ArrivalVoicemailBox->SetInteractionEnabled(true);
		if (Narrative->HasBeatPlayed(FName(TEXT("Arrival.Box.Voicemail"))))
			ArrivalVoicemailBox->SetInteractionPrompt(NSLOCTEXT("IGMissingFloor", "ArrivalVoicemailAgain", "다시 듣기"));
	}
	if (ArrivalStoreBell)
	{
		ArrivalStoreBell->SetInteractionEnabled(true);
	}
	if (Unit401Door)
	{
		Unit401Door->SetInteractionEnabled(!bUnit401);
	}
	if (ArrivalUnit402Note)
	{
		ArrivalUnit402Note->SetInteractionEnabled(true);
		if (bUnit402) ArrivalUnit402Note->SetInteractionPrompt(NSLOCTEXT("IGMissingFloor", "Arrival402Again", "다시 읽기"));
	}
	if (ArrivalRoofLock)
	{
		ArrivalRoofLock->SetInteractionEnabled(!bRoof);
	}

	if (bContract && bBoxes && bStore && bUnit401 && bUnit402 && bRoof
		&& Narrative->MarkBeatPlayed(FName(TEXT("Arrival.Complete"))))
	{
		// 밤마다 우는 04:30 알람의 이유는 여기서 한 번만 말한다. 에필로그의
		// 「네 시 반 알람은 지웠다.」가 이 줄을 되받는다.
		AIGHorrorHUD::PushThought(
			this,
			NSLOCTEXT(
				"IGMissingFloor",
				"ArrivalReadyForBed",
				"오빠는 늘 네 시 반쯤 돌아왔지. 그때 한번 올라가 보자."),
			5.0f);
		RequestArrivalAutosave();
	}
	if (SleepTarget)
	{
		SleepTarget->SetInteractionEnabled(
			Narrative->HasBeatPlayed(FName(TEXT("Arrival.Complete"))));
	}
}

bool AIGListenerGreyboxDirector::TalkAtStoreCounter()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative)
	{
		return false;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - LastCounterTalkAt < 7.0)
	{
		return false;
	}
	// 나린이 앞의 말을 하는 중이면 벨을 눌러도 다음 질문을 하지 않는다. 질문이 줄에 쌓이면 대답이 오래
	// 밀려 버려지고, 영수증은 말 없이 계산대에 놓였다. 화면이 그려지지 않는 실행은 줄이 줄지 않으니 보지 않는다.
	if (AIGHorrorHUD::IsPresentingDialogue(this)
		&& (AIGHorrorHUD::HasDialogueInContext(this, IGListenerGreybox::StoreCounterTalkContext)
			|| AIGHorrorHUD::HasDialogueInContext(this, IGListenerGreybox::StoreReceiptContext)))
	{
		return false;
	}
	// 나린이 단말기를 누르거나 영수증을 뽑는 중이다. 벨만 울리고 다음 질문은 하지 않는다. 묻고 답하는 줄이
	// 일하는 몸짓과 겹치면 날짜를 말하는 줄이 뒤로 밀렸다.
	if (StoreReceiptStep >= 1 && StoreReceiptStep <= 3)
	{
		return false;
	}
	LastCounterTalkAt = Now;
	// 말하던 중에 가게를 나갔다가 다시 벨을 누르면 끊긴 데부터 잇는다.
	if (AIGHorrorHUD::ResumeInterruptedTalk(this, IGListenerGreybox::StoreCounterTalkContext))
	{
		return true;
	}
	const bool bDeliveryQuestion = IGListenerGreybox::IsNarinDeliveryTalkDue(*Narrative);
	const bool bReceiptQuestion = !bDeliveryQuestion
		&& IGListenerGreybox::IsNarinReceiptTalkDue(*Narrative);
	const bool bRoofQuestion = !bDeliveryQuestion && !bReceiptQuestion
		&& IGListenerGreybox::IsNarinRoofTalkDue(*Narrative);
	const bool bMilkTalk = !bDeliveryQuestion && !bReceiptQuestion && !bRoofQuestion
		&& IGListenerGreybox::IsNarinMilkTalkDue(*Narrative);
	TWeakObjectPtr<AIGListenerGreyboxDirector> WeakThis(this);
	const auto CounterScope = [this, bReceiptQuestion, WeakThis]()
	{
		FIGDialogueScope Scope;
		Scope.Owner = this;
		if (bReceiptQuestion)
		{
			// 영수증 장면은 묻는 말부터 그 장면의 것이다. 가게를 나가면 함께 거둔다.
			Scope.Context = IGListenerGreybox::StoreReceiptContext;
			Scope.StillValid = [WeakThis]() { return WeakThis.IsValid() && WeakThis->IsPlayerNearStoreCounter(); };
			return Scope;
		}
		Scope.Context = IGListenerGreybox::StoreCounterTalkContext;
		Scope.SpeakerLocation = IGListenerGreybox::StoreCounterCenter;
		// 가게 안에서만 들린다. 나가면 끊기고, 다시 들어와 벨을 누르면 끊긴 데부터 잇는다.
		Scope.InEarshot = [WeakThis]() { return WeakThis.IsValid() && WeakThis->IsPlayerNearStoreCounter(); };
		Scope.bReplayIfInterrupted = true;
		return Scope;
	};
	IGVoice::Say(this,
		NSLOCTEXT("IGMissingFloor", "YudamCounterSpeaker", "백유담"),
		bDeliveryQuestion
			? NSLOCTEXT("IGMissingFloor", "NarinDeliveryQuestion", "택배 맡아 주신다는 안내문 보고 왔는데요. 백도하 이름으로 온 것도 있었어요?")
			: bReceiptQuestion
			? NSLOCTEXT("IGMissingFloor", "NarinReceiptQuestion", "그 마지막 택배, 누가 찾아갔는지 알 수 있을까요?")
			: bRoofQuestion
			? NSLOCTEXT("IGMissingFloor", "NarinRoofQuestion", "저희 빌라 옥상 문이요, 원래 잠가 둬요? 자물쇠가 채워져 있던데.")
			: (Narrative->GetNightIndex() == 0
				? (Narrative->HasBeatPlayed(FName(TEXT("Arrival.Store")))
					? NSLOCTEXT("IGMissingFloor", "NarinRepeatQuestion", "혹시 생각나는 게 더 있으세요?")
					: NSLOCTEXT("IGMissingFloor", "NarinFirstQuestion", "달빛빌라 403호에 이사 왔어요. 백도하라는 사람 아세요? 제 오빠예요."))
				: NSLOCTEXT("IGMissingFloor", "NarinLaterQuestion", "또 왔어요. 혹시 그 뒤로 들으신 거 없어요?")),
		CounterScope(), nullptr, IGVoice::ESource::Self);
	const auto NarinAt = []() { return IGListenerGreybox::NarinVoiceLocation; };
	if (!bReceiptQuestion)
	{
		FIGDialogueScope AnswerScope = CounterScope();
		if (bMilkTalk)
		{
			// 나린의 말을 끝까지 듣고 나서 떠올린다. 말하는 도중에 가게를 나갔으면 떠올릴 것도 없다.
			AnswerScope.OnEnded = [WeakThis](const EIGDialogueEndReason Reason)
			{
				if (Reason == EIGDialogueEndReason::Completed && WeakThis.IsValid())
				{
					AIGHorrorHUD::PushThought(
						WeakThis.Get(),
						NSLOCTEXT("IGMissingFloor", "YudamNarinMilkThought", "하나는 나 주던 거네. 올 때마다 들고 왔는데."),
						3.4f);
				}
			};
		}
		IGVoice::Say(this,
			NarinSpeakerName(),
			GetNarinCounterLine(), MoveTemp(AnswerScope), NarinAt);
	}
	if (bDeliveryQuestion)
	{
		Narrative->MarkBeatPlayed(FName(TEXT("Neighborhood.DeliveryDiscussed")));
		RequestArrivalAutosave();
	}
	if (bReceiptQuestion)
	{
		// 나린이 포스를 뒤져 수령 기록을 찾고 한 장 뽑아 준다. 「찾아볼게요」를 다 말하면 단말기를 누르고,
		// 찾은 날짜를 말한 뒤 「뽑아 드릴게요」가 끝나면 출력 소리와 함께 영수증이 놓인다. 유담이 대화 중에
		// 가게를 나가면 나린의 남은 말은 거두고, 영수증은 혼자 뽑아 계산대에 둔다.
		Narrative->MarkBeatPlayed(IGListenerGreybox::NarinReceiptBeat);
		RequestArrivalAutosave();
		StoreReceiptStep = 1;
		FIGDialogueScope Scope;
		Scope.Context = IGListenerGreybox::StoreReceiptContext;
		Scope.Owner = this;
		Scope.StillValid = [WeakThis]() { return WeakThis.IsValid() && WeakThis->IsPlayerNearStoreCounter(); };
		Scope.OnEnded = [WeakThis](const EIGDialogueEndReason Reason)
		{
			if (AIGListenerGreyboxDirector* Self = WeakThis.Get())
			{
				Self->ContinueStoreReceipt(Reason == EIGDialogueEndReason::Completed);
			}
		};
		IGVoice::Say(this, NarinSpeakerName(),
			NSLOCTEXT("IGMissingFloor", "NarinReceiptAnswer", "포스에 남아 있을 거예요. 잠깐만요, 찾아볼게요."),
			MoveTemp(Scope), NarinAt);
		// 끝 알림이 오지 않을 때를 위한 대비.
		GetWorldTimerManager().SetTimer(StoreReceiptTimer, this, &AIGListenerGreyboxDirector::HandleStoreReceiptFallback,
			IGListenerGreybox::StoreReceiptFallbackSeconds, false);
	}
	// 대답이 조건을 먼저 읽은 뒤에 찍는다. 옥상 얘기는 한 번이면 된다.
	if (bRoofQuestion)
	{
		Narrative->MarkBeatPlayed(IGListenerGreybox::NarinRoofBeat);
	}
	if (bMilkTalk)
	{
		Narrative->MarkBeatPlayed(IGListenerGreybox::NarinMilkBeat);
	}
	return true;
}

void AIGListenerGreyboxDirector::HandleArrivalEvidence(
	AIGMissingFloorEvidence* Evidence)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !Evidence)
	{
		return;
	}
	if (Evidence == ArrivalStoreBell)
	{
		// 벨은 누를 때마다 운다. 7초 간격은 나린과 나누는 말에만 건다.
		IGAudio::SpawnOneShotAt(
			this,
			UIGToneSequenceSoundWave::CreateServiceBellDing(this),
			Evidence->GetActorLocation(),
			0.45f,
			1.0f,
			60.0f,
			900.0f,
			EIGAudioBus::World);
		if (!TalkAtStoreCounter())
		{
			return;
		}
	}
	// 손 소리는 다음 날 다시 볼 때도 난다. 그래서 밤 번호로 돌려보내기 전에,
	// 비트를 찍기 전에 처음 여는지부터 본다.
	if (Evidence == ArrivalContract || Evidence == ArrivalParcelBox
		|| Evidence == ArrivalNotebookBox || Evidence == ArrivalVoicemailBox)
	{
		const TCHAR* OpenedBeat = Evidence == ArrivalParcelBox ? TEXT("Arrival.Box.Parcel")
			: Evidence == ArrivalNotebookBox ? TEXT("Arrival.Box.Notebook")
			: Evidence == ArrivalVoicemailBox ? TEXT("Arrival.Box.Voicemail")
			: TEXT("Arrival.Contract");
		// 계약서의 전제(지상 4층, 옥상 창고 금지)는 한국어로 인쇄된 종이에만 있다.
		// 다른 언어로 켠 사람에게는 처음 읽을 때 그 줄을 속말로 한 번 읽어 준다.
		if (Evidence == ArrivalContract
			&& !Narrative->HasBeatPlayed(FName(OpenedBeat))
			&& !AIGHorrorHUD::IsKoreanCulture())
		{
			AIGHorrorHUD::PushThought(
				this,
				NSLOCTEXT(
					"IGMissingFloor",
					"ArrivalContractPrintedRead",
					"지상 4층. 옥상은 같이 쓰되, 창고랑 기계실은 들어가지 말라고 돼 있네."),
				3.6f);
		}
		PlayArrivalHandSound(Evidence, !Narrative->HasBeatPlayed(FName(OpenedBeat)));
	}
	// 공구 상자를 처음 열면 같이 짐을 들던 버릇 하나를 떠올린다(설정집 §3.1). 사건 단서와는
	// 상관없는 기억이다. 증거가 상자 문장을 먼저 띄우므로 그다음 줄로 선다.
	if (Evidence == ArrivalNotebookBox
		&& Narrative->MarkBeatPlayed(FName(TEXT("Memory.ToolBoxHandle"))))
	{
		AIGHorrorHUD::PushThought(
			this,
			NSLOCTEXT(
				"IGMissingFloor",
				"ArrivalToolBoxMemory",
				"이거 들 때마다 오빠가 밑을 받치라고 했는데. 손잡이 끊어진다고."),
			3.6f);
	}
	// 402호 메모. 빈집이라는 말을 나린에게 들었거나 문 안의 정적을 들었다면 한
	// 번 되받는다. 밤 번호로 돌려보내기 전에 본다 — 다음 날 다시 읽어도 된다.
	// 증거가 메모 문장을 먼저 띄우고 이 방송을 보내므로 그다음 줄로 선다.
	if (Evidence == ArrivalUnit402Note
		&& !Narrative->HasBeatPlayed(FName(TEXT("Witness.Unit402Vacancy"))))
	{
		const bool bHeardSilence =
			Narrative->HasWitness(EIGMissingFloorWitness::Unit402Silence);
		if ((bHeardSilence || Narrative->HasBeatPlayed(FName(TEXT("Arrival.Store"))))
			&& Narrative->MarkBeatPlayed(FName(TEXT("Witness.Unit402Vacancy"))))
		{
			AIGHorrorHUD::PushThought(
				this,
				bHeardSilence
					? IGListenerGreybox::Unit402VacancyHeardThought()
					: NSLOCTEXT(
						"IGMissingFloor",
						"Arrival402VacantThought",
						"빈집이라더니. 메모만 붙어 있네."),
				3.4f);
		}
	}
	if (Narrative->GetNightIndex() != 0)
	{
		return;
	}
	FName Beat;
	if (Evidence == ArrivalContract)
	{
		Beat = FName(TEXT("Arrival.Contract"));
	}
	else if (Evidence == ArrivalParcelBox)
	{
		Beat = FName(TEXT("Arrival.Box.Parcel"));
	}
	else if (Evidence == ArrivalNotebookBox)
	{
		Beat = FName(TEXT("Arrival.Box.Notebook"));
	}
	else if (Evidence == ArrivalVoicemailBox)
	{
		Beat = FName(TEXT("Arrival.Box.Voicemail"));
	}
	else if (Evidence == ArrivalStoreBell)
	{
		Beat = FName(TEXT("Arrival.Store"));
	}
	else if (Evidence == ArrivalUnit402Note)
	{
		Beat = FName(TEXT("Arrival.Unit402"));
	}
	else if (Evidence == ArrivalRoofLock)
	{
		Beat = FName(TEXT("Arrival.RoofDoor"));
		// 잠긴 자물쇠를 흔드는 자기 손 소리가 먼저다. 그 뒤 철문 너머에서 쇠붙이
		// 하나가 콘크리트에 내려앉는다(§8 0-4). 밤3 5층에서 집는 조율 렌치와 같은
		// 쇠라, 그날 렌치를 들면 이 소리가 손에서 되돌아온다. 창고 물건으로 넘기는
		// 독백은 자물쇠 독백 다음 줄로 선다 — 계약서 3조가 옥상 창고를 말한다.
		IGAudio::SpawnOneShotAt(
			this,
			IGAudio::SampleOr(TEXT("Lock_Rattle"), [this]() -> USoundBase*
			{
				return UIGToneSequenceSoundWave::CreateLockedRattle(this);
			}),
			Evidence->GetActorLocation(),
			0.5f,
			0.95f,
			60.0f,
			700.0f,
			EIGAudioBus::Player);
		if (!Narrative->HasBeatPlayed(Beat))
		{
			// 옥상 쪽 바닥에서 한 뼘 위. 철문이 사이에 있어 차폐가 780Hz 밑만 남긴다.
			const FVector Behind =
				Evidence->GetActorLocation() + FVector(0.0f, 260.0f, -60.0f);
			auto PlayRoofClink = [this, Behind]()
			{
				IGAudio::SpawnOneShotAt(
					this,
					UIGToneSequenceSoundWave::CreateTuningWrenchClink(this),
					Behind,
					0.55f,
					1.0f,
					80.0f,
					1000.0f,
					EIGAudioBus::World);
				AIGHorrorHUD::PushAudioCaptionAt(
					this,
					NSLOCTEXT(
						"IGMissingFloor",
						"ArrivalRoofClinkCaption",
						"쇠붙이가 바닥에 닿는 소리"),
					2.6f,
					Behind);
			};
			if (IsScriptedRun())
			{
				PlayRoofClink();
			}
			else
			{
				GetWorldTimerManager().SetTimer(
					ArrivalRoofClinkTimer,
					FTimerDelegate::CreateWeakLambda(this, [PlayRoofClink]() { PlayRoofClink(); }),
					IGListenerGreybox::ArrivalRoofClinkSeconds,
					false);
			}
			AIGHorrorHUD::PushThought(
				this,
				NSLOCTEXT(
					"IGMissingFloor",
					"ArrivalRoofRationalize",
					"창고에서 짐 정리하나 보네."),
				3.0f);
		}
	}
	if (!Beat.IsNone() && Narrative->MarkBeatPlayed(Beat))
	{
		RequestArrivalAutosave();
	}
	UpdateArrivalSequence();
}

void AIGListenerGreyboxDirector::PlayArrivalHandSound(
	AIGMissingFloorEvidence* Evidence,
	const bool bFirstOpen)
{
	if (!Evidence)
	{
		return;
	}
	// §26.2가 튜토리얼 팝업 대신 약속한 「서로 다른 물리 반응」이다. 처음 여는
	// 상자는 테이프부터 뜯고, 다시 볼 때는 손만 넣는다. 안에서 나는 소리는
	// 상자마다 다르다 — 송장 종이, 공구 쇠붙이, 전화기 진동. 전부 자기 손이
	// 내는 소리라 PLAYER 버스다. 상자 끄는 소리는 첫 컷에서 위층의 것이라 쓰지 않는다.
	const FVector At = Evidence->GetActorLocation();
	if (Evidence == ArrivalContract)
	{
		IGAudio::SpawnOneShotAt(
			this,
			IGAudio::SampleOr(TEXT("Paper_Turn_0"), [this]() -> USoundBase*
			{
				return UIGToneSequenceSoundWave::CreateJournalPageTurn(this);
			}),
			At, 0.36f, 1.0f, 60.0f, 600.0f, EIGAudioBus::Player);
		return;
	}
	const bool bParcel = Evidence == ArrivalParcelBox;
	const bool bTools = Evidence == ArrivalNotebookBox;
	const bool bPhone = Evidence == ArrivalVoicemailBox;
	if (!bParcel && !bTools && !bPhone)
	{
		return;
	}
	if (bFirstOpen)
	{
		IGAudio::SpawnOneShotAt(
			this, UIGToneSequenceSoundWave::CreatePackingTapeRip(this),
			At, 0.50f, 1.0f, 60.0f, 600.0f, EIGAudioBus::Player);
	}
	else if (bTools)
	{
		// 공구 두루마리의 천을 젖힌다.
		IGAudio::SpawnOneShotAt(
			this, UIGToneSequenceSoundWave::CreateClothSettle(this),
			At, 0.40f, 1.0f, 60.0f, 600.0f, EIGAudioBus::Player);
	}
	else
	{
		IGAudio::SpawnOneShotAt(
			this, UIGToneSequenceSoundWave::CreatePickupRustle(this),
			At, bParcel ? 0.45f : 0.30f, 1.0f, 60.0f, 600.0f, EIGAudioBus::Player);
	}

	// 안의 소리는 손이 닿은 뒤에 난다. 테이프를 뜯었다면 그만큼 늦게.
	const float ContentsDelay = bFirstOpen ? 0.36f : 0.20f;
	if (bParcel)
	{
		GetWorldTimerManager().SetTimer(
			ArrivalHandSoundTimer,
			FTimerDelegate::CreateWeakLambda(this, [this, At]()
			{
				// 송장을 편다. 계약서 종이보다 두껍고 낮게.
				IGAudio::SpawnOneShotAt(
					this,
					IGAudio::SampleOr(TEXT("Paper_Turn_1"), [this]() -> USoundBase*
					{
						return UIGToneSequenceSoundWave::CreateJournalPageTurn(this);
					}),
					At, 0.30f, 0.80f, 60.0f, 600.0f, EIGAudioBus::Player);
			}),
			ContentsDelay,
			false);
	}
	else if (bTools)
	{
		GetWorldTimerManager().SetTimer(
			ArrivalHandSoundTimer,
			FTimerDelegate::CreateWeakLambda(this, [this, At]()
			{
				IGAudio::SpawnOneShotAt(
					this, UIGToneSequenceSoundWave::CreateToolRollClink(this),
					At, 0.40f, 1.0f, 60.0f, 600.0f, EIGAudioBus::Player);
			}),
			ContentsDelay,
			false);
	}
	else if (bFirstOpen)
	{
		// 처음 꺼낸 전화기를 켜면 한 번 떨리고 만다. 녹음은 12초 내내 울리므로
		// 0.4초에 시작하는 첫 떨림만 쓰고 끊는다.
		GetWorldTimerManager().SetTimer(
			ArrivalHandSoundTimer,
			FTimerDelegate::CreateWeakLambda(this, [this, At]()
			{
				if (UAudioComponent* Previous = ArrivalPhoneBuzz.Get())
				{
					Previous->Stop();
				}
				ArrivalPhoneBuzz = IGAudio::SpawnOneShotAt(
					this, IGAudio::Sample(TEXT("Phone_Vibrate")),
					At, 0.22f, 1.0f, 60.0f, 600.0f, EIGAudioBus::Player);
				if (!ArrivalPhoneBuzz.IsValid())
				{
					return;
				}
				GetWorldTimerManager().SetTimer(
					ArrivalPhoneBuzzTimer,
					FTimerDelegate::CreateWeakLambda(this, [this]()
					{
						if (UAudioComponent* Buzz = ArrivalPhoneBuzz.Get())
						{
							Buzz->FadeOut(0.08f, 0.0f);
						}
						ArrivalPhoneBuzz.Reset();
					}),
					0.68f,
					false);
			}),
			0.20f,
			false);
	}
}

void AIGListenerGreyboxDirector::HandleUsedListingRead(
	AIGReadableNote* Note,
	const bool bOpened)
{
	if (!bOpened)
	{
		return;
	}
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative
		|| !Narrative->MarkBeatPlayed(FName(TEXT("Day.UsedListing"))))
	{
		return;
	}
	// 진실을 열지 않는다. 열두 점이 팔렸다는 사실은 5층에 하나만 남은
	// 렌치를 만났을 때 비로소 뜻이 생긴다(§13 13행). 짚는 것은 판 사람의
	// 이름이 이 건물 이름이라는 것까지다. 날짜는 화면에 있고, 관리실 책상의
	// 현금 메모(밤2)가 나머지를 잇는다. 메모를 먼저 본 회차에는 거꾸로 잇는다.
	const bool bMemoSeen = Narrative->HasBeatPlayed(FName(TEXT("Night2.CashMemo")));
	AIGHorrorHUD::PushThought(
		this,
		bMemoSeen
			? NSLOCTEXT(
				"IGMissingFloor",
				"UsedListingMemoThought",
				"관리실 책상 메모에 있던 그 거래네. 8월 12일, 3만 원.")
			: NSLOCTEXT(
				"IGMissingFloor",
				"UsedListingThought",
				"오빠 공구랑 똑같다. 판 사람이… ‘달빛’?"),
		4.4f);
}

void AIGListenerGreyboxDirector::HandleNeighborhoodDeliveryRead(AIGReadableNote* Note, bool bOpened)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative) { return; }
	if (bOpened)
	{
		if (Narrative->MarkBeatPlayed(FName(TEXT("Neighborhood.Delivery")))) { RequestArrivalAutosave(); }
		return;
	}
	if (!Narrative->MarkBeatPlayed(FName(TEXT("Neighborhood.RearDoor")))) { return; }
	RequestArrivalAutosave();
	GetWorldTimerManager().SetTimer(NeighborhoodSoundTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		const FVector Door(1510, -1475, 108);
		if (!Player.IsValid() || FVector::DistSquared(Player->GetActorLocation(), Door) > FMath::Square(1200.f)) { return; }
		USoundBase* Sound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/S_Door_Steel_Close.S_Door_Steel_Close"));
		IGAudio::SpawnOneShotAt(this, Sound, Door, 0.36f, 0.87f, 100.f, 1700.f, EIGAudioBus::World);
		AIGHorrorHUD::PushAudioCaptionAt(this,
			NSLOCTEXT("IGMissingFloor", "RearDoorCaption", "철문 닫히는 소리"), 2.5f, Door);
	}), 1.4f, false);
}

void AIGListenerGreyboxDirector::HandleStoreReceiptRead(AIGReadableNote* Note, const bool bOpened)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative)
	{
		return;
	}
	if (bOpened)
	{
		if (Narrative->MarkBeatPlayed(IGListenerGreybox::NarinReceiptTakenBeat))
		{
			RequestArrivalAutosave();
		}
		return;
	}
	// 다 읽고 접으면 유담이 챙긴 것이다. 계산대에서 치운다.
	AIGHorrorHUD::PushThought(this, NSLOCTEXT("IGMissingFloor", "StoreReceiptThought", "8월 2일이면 오빠가 없어진 뒤잖아."), 2.8f);
	RefreshStoreReceipt();
}

bool AIGListenerGreyboxDirector::IsPlayerNearStoreCounter() const
{
	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pawn)
	{
		return false;
	}
	// 가게 안(벽과 유리 안쪽)이다. 예전에는 계산대에서 650 cm 원이라 자동문 밖 골목까지 들어가서,
	// 가게를 나간 뒤에도 나린이 말을 잇고 단말기 소리 자막이 떴다(실제 입력 검사로 잡음).
	const FVector At = Pawn->GetActorLocation();
	return IGListenerGreybox::StoreInterior.IsInsideXY(At)
		&& FMath::Abs(At.Z - IGListenerGreybox::StoreCounterCenter.Z) < 300.0f;
}

AIGStoreClerk* AIGListenerGreyboxDirector::FindStoreClerk()
{
	if (!StoreClerk.IsValid())
	{
		for (TActorIterator<AIGStoreClerk> It(GetWorld()); It; ++It)
		{
			StoreClerk = *It;
			break;
		}
	}
	return StoreClerk.Get();
}

void AIGListenerGreyboxDirector::ContinueStoreReceipt(const bool bTalkCompleted)
{
	if (StoreReceiptStep != 1)
	{
		return;
	}
	StoreReceiptStep = 2;
	GetWorldTimerManager().ClearTimer(StoreReceiptTimer);
	AIGStoreClerk* Clerk = FindStoreClerk();
	if (!bTalkCompleted || !IsPlayerNearStoreCounter() || !Clerk)
	{
		// 유담이 가게를 나갔다. 나린은 혼자 찾아 뽑아 두고, 돌아오면 계산대에 영수증이 있다.
		PlaceStoreReceiptQuietly();
		return;
	}
	// 나린이 포스 화면을 들여다보며 메뉴를 고르고 날짜를 넣는다. 누를 때마다 몸이 숙여지고 그때 삑 소리가 난다.
	TWeakObjectPtr<AIGListenerGreyboxDirector> WeakThis(this);
	const float Seconds = Clerk->StartTask(EIGClerkTask::SearchRecord, [WeakThis](const EIGClerkCue Cue)
	{
		AIGListenerGreyboxDirector* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}
		if (Cue == EIGClerkCue::FirstTap)
		{
			// 가게 일하는 소리다. 보통 화면에서는 나린의 몸짓과 소리로만 알리고, 「모든 소리」를 고른
			// 사람에게만 글로 띄운다.
			AIGHorrorHUD::PushAudioCaptionWhileAudible(Self,
				NSLOCTEXT("IGMissingFloor", "StoreTerminalCaption", "[계산대 단말기를 누를 때 나는 삑삑 소리]"), 2.4f,
				AIGStoreClerk::GetPosScreen(), IGListenerGreybox::StoreReceiptContext,
				[WeakThis]() { return WeakThis.IsValid() && WeakThis->IsPlayerNearStoreCounter(); },
				EIGSoundCaptionWeight::Background);
		}
		else if (Cue == EIGClerkCue::Finished)
		{
			Self->SayStoreReceiptFound();
		}
	});
	// 끝 알림이 오지 않는 실행을 위한 대비.
	GetWorldTimerManager().SetTimer(StoreReceiptTimer, this, &AIGListenerGreyboxDirector::HandleStoreReceiptFallback,
		Seconds + IGListenerGreybox::StoreReceiptFoundFallbackSeconds, false);
}

void AIGListenerGreyboxDirector::SayStoreReceiptFound()
{
	if (StoreReceiptStep != 2)
	{
		return;
	}
	TWeakObjectPtr<AIGListenerGreyboxDirector> WeakThis(this);
	FIGDialogueScope Scope;
	Scope.Context = IGListenerGreybox::StoreReceiptContext;
	Scope.Owner = this;
	Scope.StillValid = [WeakThis]() { return WeakThis.IsValid() && WeakThis->IsPlayerNearStoreCounter(); };
	Scope.OnEnded = [WeakThis](EIGDialogueEndReason)
	{
		if (AIGListenerGreyboxDirector* Self = WeakThis.Get())
		{
			Self->PrintStoreReceipt();
		}
	};
	IGVoice::Say(this, NarinSpeakerName(),
		NSLOCTEXT("IGMissingFloor", "NarinReceiptFound", "작년 8월 2일이네요. 건물주 아저씨가 대신 받아 가셨어요. 한 장 뽑아 드릴게요."),
		MoveTemp(Scope), []() { return IGListenerGreybox::NarinVoiceLocation; });
}

void AIGListenerGreyboxDirector::HandleStoreReceiptFallback()
{
	AIGStoreClerk* Clerk = FindStoreClerk();
	if ((AIGHorrorHUD::IsPresentingDialogue(this)
			&& AIGHorrorHUD::HasDialogueInContext(this, IGListenerGreybox::StoreReceiptContext))
		|| (Clerk && Clerk->IsBusy()))
	{
		GetWorldTimerManager().SetTimer(StoreReceiptTimer, this, &AIGListenerGreyboxDirector::HandleStoreReceiptFallback,
			IGListenerGreybox::StoreReceiptFallbackRetrySeconds, false);
		return;
	}
	if (StoreReceiptStep == 1)
	{
		ContinueStoreReceipt(true);
	}
	else if (StoreReceiptStep == 2)
	{
		PrintStoreReceipt();
	}
	else if (StoreReceiptStep == 3)
	{
		// 뽑던 중에 신호가 끊겼다(나린이 사라졌다). 영수증은 놓여 있어야 한다.
		PlaceStoreReceiptQuietly();
	}
}

void AIGListenerGreyboxDirector::PlaceStoreReceiptQuietly()
{
	if (StoreReceiptStep >= 4)
	{
		return;
	}
	StoreReceiptStep = 4;
	GetWorldTimerManager().ClearTimer(StoreReceiptTimer);
	RefreshStoreReceipt();
}

void AIGListenerGreyboxDirector::PrintStoreReceipt()
{
	if (StoreReceiptStep != 2)
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(StoreReceiptTimer);
	AIGStoreClerk* Clerk = FindStoreClerk();
	if (!IsPlayerNearStoreCounter() || !Clerk)
	{
		PlaceStoreReceiptQuietly();
		return;
	}
	StoreReceiptStep = 3;
	// 출력을 누르고 프린터 쪽으로 돌아선다. 종이가 밀려 나오는 동안 소리가 나고, 커터가 자른 종이를
	// 뜯어 손님 앞 상판에 놓는다. 영수증은 놓는 순간 계산대에 선다.
	TWeakObjectPtr<AIGListenerGreyboxDirector> WeakThis(this);
	const float Seconds = Clerk->StartTask(EIGClerkTask::PrintReceipt, [WeakThis](const EIGClerkCue Cue)
	{
		AIGListenerGreyboxDirector* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}
		if (Cue == EIGClerkCue::PrintStarted)
		{
			AIGHorrorHUD::PushAudioCaptionWhileAudible(Self,
				NSLOCTEXT("IGMissingFloor", "StorePrinterCaption", "[영수증이 뽑혀 나오다 딸깍 잘리는 소리]"), 2.4f,
				AIGStoreClerk::GetPrinterExit(), IGListenerGreybox::StoreReceiptContext,
				[WeakThis]() { return WeakThis.IsValid() && WeakThis->IsPlayerNearStoreCounter(); },
				EIGSoundCaptionWeight::Background);
		}
		else if (Cue == EIGClerkCue::ReceiptPlaced)
		{
			Self->PlaceStoreReceiptQuietly();
		}
		else if (Cue == EIGClerkCue::Finished && Self->IsPlayerNearStoreCounter())
		{
			FIGDialogueScope Scope;
			Scope.Context = IGListenerGreybox::StoreReceiptContext;
			Scope.Owner = Self;
			Scope.Lifetime = EIGDialogueLifetime::Reaction;
			Scope.StillValid = [WeakThis]() { return WeakThis.IsValid() && WeakThis->IsPlayerNearStoreCounter(); };
			IGVoice::Say(Self, Self->NarinSpeakerName(),
				NSLOCTEXT("IGMissingFloor", "NarinReceiptHere", "여기 있어요."),
				MoveTemp(Scope), []() { return IGListenerGreybox::NarinVoiceLocation; });
		}
	});
	GetWorldTimerManager().SetTimer(StoreReceiptTimer, this, &AIGListenerGreyboxDirector::HandleStoreReceiptFallback,
		Seconds + IGListenerGreybox::StoreReceiptFallbackRetrySeconds, false);
}

void AIGListenerGreyboxDirector::RefreshStoreReceipt()
{
	if (!StoreParcelReceipt)
	{
		return;
	}
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	// 나린이 찾고 뽑는 동안(1~3)에는 아직 없다. 불러온 판(0)은 이미 놓인 것으로 본다.
	const bool bOnCounter = Narrative
		&& (StoreReceiptStep == 0 || StoreReceiptStep >= 4)
		&& Narrative->HasBeatPlayed(IGListenerGreybox::NarinReceiptBeat)
		&& (!Narrative->HasBeatPlayed(IGListenerGreybox::NarinReceiptTakenBeat) || StoreParcelReceipt->IsOpen())
		&& !Narrative->IsHourSealed();
	StoreParcelReceipt->SetActorHiddenInGame(!bOnCounter);
	StoreParcelReceipt->SetActorEnableCollision(bOnCounter);
	StoreParcelReceipt->SetInteractionEnabled(bOnCounter);
}

FText AIGListenerGreyboxDirector::GetNarinCounterLine() const
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const int32 NightIndex = Narrative ? Narrative->GetNightIndex() : 0;
	if (Narrative && IGListenerGreybox::IsNarinDeliveryTalkDue(*Narrative))
	{
		return NSLOCTEXT("IGMissingFloor", "NarinDeliveryAnswer",
			"작년 여름에 몇 번 맡아 드렸어요. 마지막 건 건물주 아저씨가 찾아가셨고요. 오빠분이 부탁했다고 하던데요.");
	}
	if (Narrative && IGListenerGreybox::IsNarinReceiptTalkDue(*Narrative))
	{
		return NSLOCTEXT("IGMissingFloor", "NarinReceiptAnswer", "포스에 남아 있을 거예요. 잠깐만요, 찾아볼게요.");
	}


	// 마지막 방문의 대화는 이후 나린이 진술하게 되는 계기다.
	if (NightIndex >= 3
		|| (Narrative && Narrative->HasTruth(EIGMissingFloorTruth::StillCoveringIt)))
	{
		// 같이 찾은 수령 내역을 유담이 챙겼으면 나린도 그 종이 얘기를 한다.
		if (Narrative && Narrative->HasBeatPlayed(IGListenerGreybox::NarinReceiptTakenBeat))
		{
			return NSLOCTEXT(
				"IGMissingFloor",
				"NarinLineLastDayReceipt",
				"그 영수증 잘 챙겨 두세요. 필요하면 저도 본 대로 말할게요. 무슨 일 있으면 바로 이쪽으로 오세요.");
		}
		return NSLOCTEXT(
			"IGMissingFloor",
			"NarinLineLastDay",
			"아직은요. 저 오늘도 밤새 있으니까, 무슨 일 있으면 바로 이쪽으로 오세요.");
	}
	// 입주 날 「옥상은 같이 쓴다더니」 하고 돌아선 그 문이다. 자물쇠를 바꾼
	// 때가 오빠가 사라진 여름이라는 것은 말하는 사람도 모른다.
	if (Narrative && IGListenerGreybox::IsNarinRoofTalkDue(*Narrative))
	{
		return NSLOCTEXT(
			"IGMissingFloor",
			"NarinLineRoof",
			"옥상요? 작년 여름에 건물주 아저씨가 자물쇠를 싹 바꿨대요. 열쇠는 관리실에나 있을걸요.");
	}
	if (Narrative && IGListenerGreybox::IsNarinMilkTalkDue(*Narrative))
	{
		return NSLOCTEXT(
			"IGMissingFloor",
			"NarinLineMilk",
			"아직 소식 없으세요? 아, 오빠분 오실 때마다 바나나우유를 두 개씩 사 가셨어요. 하나는 꼭 가방 앞주머니에 넣고요.");
	}
	if (NightIndex >= 1)
	{
		return NSLOCTEXT(
			"IGMissingFloor",
			"NarinLineMidWeek",
			"아직 소식 없으세요? 저도 단골들한테 물어봤는데, 최근에 봤다는 사람은 없더라고요.");
	}
	if (Narrative && Narrative->HasBeatPlayed(FName(TEXT("Arrival.Store"))))
	{
		return NSLOCTEXT("IGMissingFloor", "NarinRepeatAnswer", "지금은 그 정도예요. 다른 손님들한테도 한번 물어볼게요.");
	}
	// 이전 세입자들도 오래 살지 못했다는 사실만 먼저 알린다. 옆집 402호가 비어
	// 있다는 것도 여기서 듣는다 — 402호 문의 메모는 떠난 사람이 붙인 것이고,
	// 밤1에 그 문 안에서 나는 노크는 빈집에서 난다.
	return NSLOCTEXT(
		"IGMissingFloor",
		"ArrivalNarinLine",
		"큰 가방 메고 다니시던 분이죠? 작년 여름부터 못 봤어요. 근데 403호에 오셨구나. 1년 새 세 번째예요, 그 집. 옆집은 봄부터 비어 있고요.");
}

void AIGListenerGreyboxDirector::RequestArrivalAutosave()
{
	UGameInstance* GameInstance = GetGameInstance();
	UWorld* World = GetWorld();
	UIGSaveSubsystem* SaveSubsystem = GameInstance
		? GameInstance->GetSubsystem<UIGSaveSubsystem>()
		: nullptr;
	if (SaveSubsystem && World)
	{
		SaveSubsystem->RequestAutosave(
			FGameplayTag::RequestGameplayTag(FName(TEXT("Chapter.MissingFloor")), false),
			World->GetOutermost()->GetFName(),
			FGameplayTag::RequestGameplayTag(
				FName(TEXT("Checkpoint.MissingFloor.Arrival")),
				false));
	}
}

FText AIGListenerGreyboxDirector::GetObjectiveText() const
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!bProductionMode || !Narrative || Narrative->GetNightIndex() != 0)
	{
		return FText::GetEmpty();
	}
	// 콜드 오픈 동안은 목표를 띄우지 않는다. 제목이 선 뒤에 처음 뜬다.
	if (GetWorld() && GetWorld()->GetTimerManager().IsTimerActive(ArrivalTitleCardTimer))
	{
		return FText::GetEmpty();
	}
	if (GetObjectiveProgress() < 0.5f)
	{
		return NSLOCTEXT("IGMissingFloor", "ArrivalObjectiveExplore", "짐 풀고 빌라와 편의점 둘러보기");
	}
	if (!Narrative->HasBeatPlayed(FName(TEXT("Arrival.Contract"))))
	{
		return NSLOCTEXT("IGMissingFloor", "ArrivalObjectiveContract", "책상 위 임대차계약서 보기");
	}
	if (!AreArrivalBoxesOpened())
	{
		return NSLOCTEXT("IGMissingFloor", "ArrivalObjectiveBoxes", "오빠가 남긴 짐 살펴보기");
	}
	if (!Narrative->HasBeatPlayed(FName(TEXT("Arrival.Store"))))
	{
		return NSLOCTEXT("IGMissingFloor", "ArrivalObjectiveStore", "편의점 직원에게 오빠 소식 묻기");
	}
	if (!Narrative->HasBeatPlayed(FName(TEXT("Arrival.Unit401")))
		|| !Narrative->HasBeatPlayed(FName(TEXT("Arrival.Unit402"))))
	{
		return NSLOCTEXT("IGMissingFloor", "ArrivalObjectiveNeighbors", "401호, 402호 앞 살펴보기");
	}
	if (!Narrative->HasBeatPlayed(FName(TEXT("Arrival.RoofDoor"))))
	{
		return NSLOCTEXT("IGMissingFloor", "ArrivalObjectiveRoof", "계약서에 적힌 옥상 문 확인하기");
	}
	return NSLOCTEXT("IGMissingFloor", "ArrivalObjectiveSleep", "403호로 돌아가서 자기");
}

float AIGListenerGreyboxDirector::GetObjectiveProgress() const
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!bProductionMode || !Narrative || Narrative->GetNightIndex() != 0)
	{
		return 0.0f;
	}
	int32 Completed = 0;
	for (const TCHAR* Beat : {
		TEXT("Arrival.Contract"), TEXT("Arrival.Box.Parcel"),
		TEXT("Arrival.Box.Notebook"), TEXT("Arrival.Box.Voicemail"),
		TEXT("Arrival.Store"), TEXT("Arrival.Unit401"),
		TEXT("Arrival.Unit402"), TEXT("Arrival.RoofDoor")})
	{
		Completed += Narrative->HasBeatPlayed(FName(Beat)) ? 1 : 0;
	}
	return static_cast<float>(Completed) / 8.0f;
}

UIGMissingFloorNarrativeSubsystem* AIGListenerGreyboxDirector::GetNarrative() const
{
	const UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance
		? GameInstance->GetSubsystem<UIGMissingFloorNarrativeSubsystem>()
		: nullptr;
}

bool AIGListenerGreyboxDirector::IsScriptedRun() const
{
	return bProbeRequested || bArrivalProbeRequested || bArrivalCaptureRequested
		|| bNightCaptureRequested || bHistogramRequested || bCctvFeedProbeRequested
		|| bMercyNoteProbeRequested;
}

void AIGListenerGreyboxDirector::ReleaseArrivalOpeningBlack()
{
	if (!bArrivalOpeningHeldBlack)
	{
		return;
	}
	bArrivalOpeningHeldBlack = false;
	APlayerController* Controller =
		GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (Controller && Controller->PlayerCameraManager)
	{
		Controller->PlayerCameraManager->StartCameraFade(
			1.0f,
			0.0f,
			0.4f,
			FLinearColor::Black,
			/*bShouldFadeAudio=*/false,
			/*bHoldWhenFinished=*/false);
	}
}

float AIGListenerGreyboxDirector::GetUnit401PrayerRestLevel() const
{
	return NightPhase && NightPhase->IsHourActive()
		? 0.0f
		: IGListenerGreybox::Unit401PrayerDayLevel;
}

void AIGListenerGreyboxDirector::FadeUnit401Prayer(const float Level, const float Seconds)
{
	UAudioComponent* Radio = Unit401PrayerLoop.Get();
	if (!IsValid(Radio))
	{
		return;
	}
	// 0으로 가는 페이드는 엔진에서 정지다. 멈춘 루프는 FadeIn으로만 다시 산다.
	if (Level <= KINDA_SMALL_NUMBER)
	{
		if (Radio->IsPlaying())
		{
			Radio->FadeOut(Seconds, 0.0f);
		}
		return;
	}
	if (Radio->IsPlaying())
	{
		Radio->AdjustVolume(Seconds, Level);
	}
	else
	{
		Radio->FadeIn(Seconds, Level);
	}
}

void AIGListenerGreyboxDirector::ScheduleArrivalBaseline(
	const float MinDelaySeconds,
	const float MaxDelaySeconds)
{
	GetWorldTimerManager().SetTimer(
		ArrivalBaselineTimer,
		this,
		&AIGListenerGreyboxDirector::PlayArrivalBaselineEvent,
		FMath::FRandRange(MinDelaySeconds, MaxDelaySeconds),
		false);
}

void AIGListenerGreyboxDirector::StopArrivalBaseline()
{
	GetWorldTimerManager().ClearTimer(ArrivalBaselineTimer);
	GetWorldTimerManager().ClearTimer(ArrivalBaselineStepTimer);
	for (TWeakObjectPtr<UAudioComponent>& Pipe : ArrivalBaselinePipes)
	{
		// 물소리는 루프 파형이다. 원샷으로 틀었어도 끄지 않으면 영영 돈다.
		if (UAudioComponent* Flow = Pipe.Get())
		{
			Flow->FadeOut(0.3f, 0.0f);
		}
		Pipe.Reset();
	}
}

void AIGListenerGreyboxDirector::PlayArrivalBaselineEvent()
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || Narrative->GetNightIndex() != 0
		|| Narrative->HasBeatPlayed(FName(TEXT("Arrival.Slept")))
		|| !Entity || !Entity->IsDormant()
		|| (NightPhase && NightPhase->IsHourActive()))
	{
		StopArrivalBaseline();
		return;
	}
	// 4층에 있을 때만 난다. 편의점·골목·계단에서는 이 건물 소리가 제자리에서
	// 들리지 않고, 계단 위에서는 보이지 않는 사람이 옆을 지나가게 된다.
	const AIGPlayerCharacter* PlayerCharacter = Player.Get();
	const FVector PlayerAt = PlayerCharacter
		? PlayerCharacter->GetActorLocation()
		: FVector::ZeroVector;
	if (!PlayerCharacter || PlayerAt.Z < IGListenerGreybox::FourthFloorZ + 20.0f)
	{
		ScheduleArrivalBaseline(10.0f, 15.0f);
		return;
	}
	const FVector Stairwell(-465.0f, -150.0f, IGListenerGreybox::FourthFloorZ);
	const bool bNearStairwell = FVector::Dist2D(PlayerAt, Stairwell) < 400.0f;
	// 같은 소리가 두 번 잇따르면 시계가 된다. 계단참 곁에서는 발소리를 고르지 않는다.
	int32 Kind = FMath::RandRange(0, 2);
	for (int32 Attempt = 0; Attempt < 3
		&& (Kind == LastArrivalBaselineKind || (Kind == 0 && bNearStairwell)); ++Attempt)
	{
		Kind = (Kind + 1) % 3;
	}
	LastArrivalBaselineKind = Kind;
	ArrivalBaselineSeed = static_cast<uint32>(GetWorld()->GetTimeSeconds() * 977.0f);
	ArrivalBaselineStep = 0;
	GetWorldTimerManager().ClearTimer(ArrivalBaselineStepTimer);
	switch (Kind)
	{
	case 0:
	{
		// 누가 3층에서 계단을 내려간다. 다섯 걸음, 한참 뒤 1층 공동현관.
		// 3층 참에서 동쪽 계단을 따라 북쪽으로 내려가는 디딤판 위다.
		auto StepAt = [](const int32 Step)
		{
			return FVector(-407.5f, -215.0f + 40.0f * static_cast<float>(Step),
				IGListenerGreybox::FourthFloorZ - 300.0f - 30.0f * static_cast<float>(Step));
		};
		auto AdvanceStairs = [this, StepAt]()
		{
			const int32 Step = ArrivalBaselineStep++;
			if (Step < 5)
			{
				IGAudio::SpawnOneShotAt(
					this,
					IGAudio::SampleVariantOr(
						TEXT("Foot_Concrete"), 5, ArrivalBaselineSeed + static_cast<uint32>(Step),
						[this]() -> USoundBase*
						{
							return UIGToneSequenceSoundWave::CreateFootstep(this, 0.9f, 0.5f);
						}),
					StepAt(Step),
					FMath::FRandRange(0.26f, 0.32f),
					FMath::FRandRange(0.95f, 1.02f),
					150.0f,
					1400.0f,
					EIGAudioBus::World);
				return;
			}
			if (Step < 8)
			{
				return;
			}
			IGAudio::SpawnOneShotAt(
				this,
				IGAudio::SampleOr(TEXT("Door_Steel_Close"), [this]() -> USoundBase*
				{
					return UIGToneSequenceSoundWave::CreateDoorThud(this);
				}),
				FVector(604.0f, -385.0f, 110.0f),
				0.22f,
				0.9f,
				200.0f,
				1700.0f,
				EIGAudioBus::World);
			// 이 람다는 그 타이머가 들고 있어서, 타이머를 지우면 잡아 둔 this도 같이 사라진다. 그래서 맨 끝에 지운다.
			// 지운 뒤에 철문 소리를 내던 때는 해제된 자리를 읽어 입주 저녁에 가끔 게임이 죽었다.
			GetWorldTimerManager().ClearTimer(ArrivalBaselineStepTimer);
		};
		AdvanceStairs();
		AIGHorrorHUD::PushBackgroundAudioCaptionAt(
			this,
			NSLOCTEXT("IGMissingFloor", "BaselineStairsCaption", "계단을 내려가는 발소리"),
			2.4f,
			StepAt(0));
		GetWorldTimerManager().SetTimer(
			ArrivalBaselineStepTimer,
			FTimerDelegate::CreateWeakLambda(this, [AdvanceStairs]() { AdvanceStairs(); }),
			0.46f,
			true);
		break;
	}
	case 1:
	{
		// 어느 집이 물을 내렸다. 벽 속 관을 타고 4층 바닥 높이에서 3층으로
		// 내려간다. 위로 가는 물은 없다.
		const FVector Cupboard = AIGPrologueWorldScene::GetBoilerCupboardLocation();
		const FVector Upper(Cupboard.X, Cupboard.Y, IGListenerGreybox::FourthFloorZ + 40.0f);
		const FVector Lower(Cupboard.X, Cupboard.Y, IGListenerGreybox::FourthFloorZ - 260.0f);
		ArrivalBaselinePipes[0] = IGAudio::SpawnOneShotAt(
			this,
			UIGToneSequenceSoundWave::CreatePipeWaterFlow(this, 2),
			Upper,
			0.45f,
			1.0f,
			120.0f,
			1100.0f,
			EIGAudioBus::World);
		AIGHorrorHUD::PushBackgroundAudioCaptionAt(
			this,
			NSLOCTEXT("IGMissingFloor", "BaselinePipeCaption", "벽 속 배관으로 물 내려가는 소리"),
			2.2f,
			Upper);
		GetWorldTimerManager().SetTimer(
			ArrivalBaselineStepTimer,
			FTimerDelegate::CreateWeakLambda(this, [this, Lower]()
			{
				ArrivalBaselinePipes[1] = IGAudio::SpawnOneShotAt(
					this,
					UIGToneSequenceSoundWave::CreatePipeWaterFlow(this, 2),
					Lower,
					0.32f,
					1.0f,
					120.0f,
					1100.0f,
					EIGAudioBus::World);
				GetWorldTimerManager().SetTimer(
					ArrivalBaselineStepTimer,
					FTimerDelegate::CreateWeakLambda(this, [this]()
					{
						for (TWeakObjectPtr<UAudioComponent>& Pipe : ArrivalBaselinePipes)
						{
							if (UAudioComponent* Flow = Pipe.Get())
							{
								Flow->FadeOut(1.6f, 0.0f);
							}
							Pipe.Reset();
						}
					}),
					3.7f,
					false);
			}),
			0.8f,
			false);
		break;
	}
	default:
	{
		// 3층 어느 집 현관문이 닫힌다. 이 건물의 문은 전부 철문이다.
		const FVector ThirdFloorDoor(-300.0f, -305.0f, IGListenerGreybox::FourthFloorZ - 230.0f);
		IGAudio::SpawnOneShotAt(
			this,
			IGAudio::SampleOr(TEXT("Door_Steel_Close"), [this]() -> USoundBase*
			{
				return UIGToneSequenceSoundWave::CreateDoorThud(this);
			}),
			ThirdFloorDoor,
			0.2f,
			1.06f,
			150.0f,
			1400.0f,
			EIGAudioBus::World);
		AIGHorrorHUD::PushBackgroundAudioCaptionAt(
			this,
			NSLOCTEXT("IGMissingFloor", "BaselineDoorCaption", "현관문 닫히는 소리"),
			2.0f,
			ThirdFloorDoor);
		break;
	}
	}
	ScheduleArrivalBaseline(40.0f, 75.0f);
}

void AIGListenerGreyboxDirector::HandleHourActiveChanged(const bool bActive)
{
	GetWorldTimerManager().ClearTimer(HwangPeekTimer);
	GetWorldTimerManager().ClearTimer(HwangPermissionTimer);
	GetWorldTimerManager().ClearTimer(NightFourWallCoverTimer);
	if (!bActive)
	{
		// 대답을 들은 밤3이면 어떻게 끝났든 05:30에 신고한다. 불러온 낮이면
		// 덜 온 신고 문자를 이어 받는다.
		MakeNightThreeFirstReport();
		// 303호는 새벽에 일을 마치고 들어오며 403호 문에 쪽지를 붙인다. 첫째 낮과 둘째 낮에 한
		// 장씩. 붙은 것은 저장에 남는다. 캡처 둘러보기는 장면을 바꾸지 않는다.
		if (UIGMissingFloorNarrativeSubsystem* NoteNarrative = GetNarrative();
			NoteNarrative && !bNightCaptureRequested && !bArrivalCaptureRequested)
		{
			const int32 Night = NoteNarrative->GetNightIndex();
			bool bPosted = false;
			if (Night >= 1)
			{
				bPosted |= NoteNarrative->MarkBeatPlayed(IGListenerGreybox::Note303SecondBeat);
			}
			if (Night >= 2)
			{
				bPosted |= NoteNarrative->MarkBeatPlayed(IGListenerGreybox::Note303ThirdBeat);
			}
			if (bPosted)
			{
				GetWorldTimerManager().SetTimer(
					Door403NoteTimer,
					this,
					&AIGListenerGreyboxDirector::PlayDoor403NotePosted,
					IGListenerGreybox::Note303PostedSoundSeconds,
					false);
			}
		}
		// 1-7. 밤1을 채운 낮, 401호 앞을 지나가면 황순금이 문틈으로 내다본다.
		const UIGMissingFloorNarrativeSubsystem* PeekNarrative = GetNarrative();
		if (!bProbeRequested && !bNightCaptureRequested && !bArrivalCaptureRequested
			&& PeekNarrative
			&& PeekNarrative->GetNightIndex() == 1
			&& PeekNarrative->HasBeatPlayed(AIGNightPhaseDirector::GoalBeatId(1))
			&& !PeekNarrative->HasBeatPlayed(IGListenerGreybox::HwangPeekBeat))
		{
			GetWorldTimerManager().SetTimer(
				HwangPeekTimer,
				this,
				&AIGListenerGreyboxDirector::PollHwangPeek,
				IGListenerGreybox::HwangPeekPollSeconds,
				true);
		}
	}
	// 밤의 베드는 밤에만 온전하다. 눈을 감는 검은 화면 아래서 2초에 걸쳐
	// 차오르고, 새벽에는 문이 열리는 소리와 함께 3초에 걸쳐 가라앉는다.
	for (UAudioComponent* Bed : NightAmbienceBeds)
	{
		if (!IsValid(Bed))
		{
			continue;
		}
		const float Level = bActive ? 1.0f : IGListenerGreybox::NightBedDayScale;
		if (!Bed->IsPlaying())
		{
			Bed->FadeIn(bActive ? 2.0f : 0.05f, Level);
			continue;
		}
		Bed->AdjustVolume(bActive ? 2.0f : 3.0f, Level);
	}
	// 401호 라디오는 낮의 소리다. 밤이 열리는 검은 화면 아래서 멎고, 새벽이면
	// 돌아온다. 그 시간의 예불은 문에 귀를 댄 사람만 듣는다.
	GetWorldTimerManager().ClearTimer(Unit401PrayerReturnTimer);
	GetWorldTimerManager().ClearTimer(Unit401RadioFadeTimer);
	FadeUnit401Prayer(
		bActive ? 0.0f : IGListenerGreybox::Unit401PrayerDayLevel,
		bActive ? 1.5f : 3.0f);
	// 경계 하나에 모든 결과를 한곳에 모은다: 낮에는 존재가 자고,
	// 낮에는 관리실이 잠기고, 밤에는 낮 동사가 사라진다.
	if (Entity)
	{
		Entity->SetDormant(!bActive);
	}
	if (NightOneBeats)
	{
		NightOneBeats->FinishSightingAtHourBoundary();
	}
	if (PuzzleOne)
	{
		PuzzleOne->SetHourActive(bActive);
	}
	if (NightTwoBeats)
	{
		NightTwoBeats->SetHourActive(bActive);
	}
	if (PuzzleTwo)
	{
		PuzzleTwo->SetHourActive(bActive);
	}
	if (NightThree)
	{
		NightThree->SetHourActive(bActive);
	}
	if (NightFour)
	{
		NightFour->SetHourActive(bActive);
	}
	if (Mercy)
	{
		Mercy->SetHourActive(bActive);
	}
	if (Leftover)
	{
		Leftover->SetHourActive(bActive);
	}
	RefreshSleepTarget();
	RefreshNightOneCeilingListen();
	if (Unit401Door)
	{
		Unit401Door->SetInteractionEnabled(!bActive);
	}
	if (ArrivalStoreBell)
	{
		// 프롤로그가 끝난 뒤에도 편의점은 낮마다 열려 있다. 입주 시퀀스가
		// 밤 0에서만 돌기 때문에 그 뒤로는 아무도 이 문을 다시 켜 주지
		// 않았고, 나린은 첫날 한 마디만 하고 사라진 사람이 되어 있었다.
		const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		if (Narrative && Narrative->GetNightIndex() >= 1)
		{
			ArrivalStoreBell->SetInteractionEnabled(!bActive);
		}
	}
	RefreshStoreReceipt();
	// 폰은 한 대다. 그 시간에는 머리맡에서 알람으로 울고 그 뒤로는 손에 있다.
	RefreshTablePhone();
	RefreshDoor403Notes();
	RefreshJeongwoo();
	RefreshStairNeighbor();

	// 밤4, 벽이 닫힌 채 시작하는 그 시간. 잠에서 깬 밤도, 잠을 거치지 않는
	// 엔딩 C의 재시도도, 불러온 밤도 여기를 지난다. 캡처 화면과 프로브에는
	// 띄우지 않는다.
	const UIGMissingFloorNarrativeSubsystem* WallNarrative = GetNarrative();
	if (bActive && !bProbeRequested && !bNightCaptureRequested
		&& WallNarrative
		&& WallNarrative->GetNightIndex() == 4
		&& !WallNarrative->IsNightFourWallOpened())
	{
		// 물이 돌기 전의 벽은 두드릴 수 없다. 물보다 벽을 먼저 찾아간 사람이
		// 고장으로 읽지 않게 벽 앞에서 한 번 이유를 떠올린다. 물이 돌거나 벽이
		// 열리면 스스로 멎는다.
		if (!WallNarrative->IsNightFourMaskRunning())
		{
			GetWorldTimerManager().SetTimer(
				NightFourWallCoverTimer,
				this,
				&AIGListenerGreyboxDirector::PollNightFourWallCover,
				0.5f,
				true);
		}
		// 04:30, 목한수가 먼저 벽을 덮는다. 재시도도 04:30으로 돌아가니 드릴이
		// 다시 난다. 저장에서 이어 붙인 밤은 되풀이가 아니다. 다른 밤의 여는
		// 소리처럼 다시 내지 않는다.
		if (!bResumingSealedHour)
		{
			GetWorldTimerManager().SetTimer(
				NightSettleTimer,
				this,
				&AIGListenerGreyboxDirector::PlayNightOpeningSettle,
				IGListenerGreybox::NightOpeningSettleSeconds,
				false);
		}
	}
}

void AIGListenerGreyboxDirector::HandleNightOneSolved()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!NightPhase || !Narrative || Narrative->GetNightIndex() != 1
		|| !NightPhase->IsHourActive())
	{
		return;
	}
	// 프로브는 같은 프레임에 새벽이 서 있어야 한다.
	if (bProbeRequested)
	{
		NightPhase->CompleteNightGoal();
		NightPhase->ConcludeNight();
		return;
	}
	// 목표는 지금 적는다. 풀었다고 날이 새지 않는다 — 위에서 켜진 것을 확인하고, 쫓기면
	// 피하고, 403호 침대에서 스스로 밤을 끝낸다. 05:30이 먼저 와도 채운 밤이다.
	NightPhase->CompleteNightGoal();
	AIGNightThreatDirector::HoldQuietAfterDiscovery(this, 60.0f);
	// 로비에서는 4층 천장 위의 험이 닿지 않는다. 조율음이 멎은 뒤 불이 들어오는
	// 순간만 계단실을 타고 내려온다(§8 1-6, §7 「천장 너머에서 안정기가 운다」).
	GetWorldTimerManager().SetTimer(
		NightOneBallastTimer,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (PuzzleOne && NightPhase && NightPhase->IsHourActive())
			{
				PuzzleOne->PlayBallastFromAbove();
			}
		}),
		IGListenerGreybox::NightOneBallastCueSeconds,
		false);
	TFunction<bool()> SameScene = AIGHorrorHUD::MakeSceneGuard(this);
	GetWorldTimerManager().SetTimer(
		NightOneRealizationTimer,
		FTimerDelegate::CreateWeakLambda(this, [this, SameScene]()
		{
			// 푼 직후 붙잡혔거나 밤이 끝났으면 깬 뒤에 이 말을 하지 않는다.
			if (!NightPhase || !NightPhase->IsHourActive() || !SameScene())
			{
				return;
			}
			AIGHorrorHUD::PushThought(
				this,
				NSLOCTEXT("IGMissingFloor", "NightOneSolvedThought", "…위에 뭐가 있어."),
				3.2f);
		}),
		IGListenerGreybox::NightOneRealizationSeconds,
		false);
}

void AIGListenerGreyboxDirector::HandleNightTwoSolved()
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!NightPhase || !Narrative || Narrative->GetNightIndex() != 2)
	{
		return;
	}
	// 0.10.0: 장부가 맞춰지면 안쪽 방에서 관리인이 깬다. 손수레를 가지러 나간 사이 안쪽
	// 방을 보고, 관리실을 나서는 순간 귀환 추격이 시작된다(짐 줄기 감독이 건다).
	if (Leftover && Leftover->BeginNightTwoInnerRoom())
	{
		return;
	}
	// §8 밤2는 종이가 스스로 모순되는 데서 끝나지 않는다. 403호 문에서 끝난다.
	// T7은 유담을 관리실 안에서 새벽으로 풀어 주는 대신 비트 2-5를 걸어 두고,
	// 집으로 걸어가는 길이 그 밤을 정한다.
	if (NightTwoBeats)
	{
		NightTwoBeats->ArmReturnChase();
		return;
	}
	// 비트 감독이 없다. 출구 없는 밤에 가두지 않도록 일을 마친 것으로 적는다(침대로 끝낸다).
	NightPhase->CompleteNightGoal();
}

void AIGListenerGreyboxDirector::HandleNightTwoReturnedHome()
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (NightPhase && Narrative && Narrative->GetNightIndex() == 2)
	{
		NightPhase->CompleteNightGoal();
		if (bProbeRequested)
		{
			NightPhase->ConcludeNight();
		}
	}
}

void AIGListenerGreyboxDirector::HandleNightThreeSolved()
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!NightPhase || !Narrative || Narrative->GetNightIndex() != 3)
	{
		return;
	}
	// §8 밤3은 벽에서 끝나지 않는다. T9가 비트 3-7을 걸어 두면 위층 사람은
	// 계단실과 유담의 문 사이 복도에 서 있고, 곁을 지나쳐 가는 길이
	// 그 밤의 나머지다.
	if (NightThree)
	{
		NightThree->ArmReturnPass();
		return;
	}
	// 감독이 없다. 출구 없는 층에 가두지 않도록 일을 마친 것으로 적는다(침대로 끝낸다).
	NightPhase->CompleteNightGoal();
}

void AIGListenerGreyboxDirector::HandleNightThreeReturnedHome()
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (NightPhase && Narrative && Narrative->GetNightIndex() == 3)
	{
		NightPhase->CompleteNightGoal();
		if (bProbeRequested)
		{
			NightPhase->ConcludeNight();
		}
	}
}

void AIGListenerGreyboxDirector::HandleNightGoalRecorded(const int32 NightIndex)
{
	RefreshSleepTarget();
	RefreshNightOneCeilingListen();
}

void AIGListenerGreyboxDirector::RefreshNightOneCeilingListen()
{
	if (!NightOneCeilingListen)
	{
		return;
	}
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const bool bOn = Narrative && NightPhase && NightPhase->IsHourActive() && Narrative->GetNightIndex() == 1
		&& Narrative->HasBeatPlayed(AIGNightPhaseDirector::GoalBeatId(1))
		&& !Narrative->HasBeatPlayed(FName(TEXT("Night1.AboveConfirmed")));
	NightOneCeilingListen->SetInteractionEnabled(bOn);
}

void AIGListenerGreyboxDirector::HandleNightOneCeilingListened(AIGMissingFloorEvidence* Evidence)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !NightPhase || !NightPhase->IsHourActive() || Narrative->GetNightIndex() != 1
		|| !Narrative->MarkBeatPlayed(FName(TEXT("Night1.AboveConfirmed"))))
	{
		return;
	}
	RefreshNightOneCeilingListen();
	AIGHorrorHUD::PushThought(
		this,
		NSLOCTEXT("IGMissingFloor", "NightOneAboveThought", "형광등 소리야. 이 위에 불 켜진 데가 있나 봐."),
		3.4f);
	GetWorldTimerManager().SetTimer(
		NightOneAboveTimer, this, &AIGListenerGreyboxDirector::PlayNightOneAboveAnswer, 2.6f, false);
}

void AIGListenerGreyboxDirector::PlayNightOneAboveAnswer()
{
	if (!NightPhase || !NightPhase->IsHourActive()
		|| (NightLoop && NightLoop->IsCaptureResetInFlight()))
	{
		return;
	}
	// 유담이 귀를 댄 바로 위에서 한 번. 위층 사람은 그 소리가 난 4층 복도로 내려온다. 같은 규칙이다 —
	// 소리를 낸 자리로 온다. 숨거나, 움직이지 않고 지나가게 두면 된다.
	const FVector Above(300.0f, -305.0f, 1185.0f);
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateKickedPropKnock(this, true),
		Above,
		0.75f,
		0.85f,
		200.0f,
		1500.0f,
		EIGAudioBus::Entity);
	AIGHorrorHUD::PushAudioCaptionAt(
		this,
		NSLOCTEXT("IGMissingFloor", "NightOneAboveKnockCaption", "천장에서 한 번 두드리는 소리"),
		2.4f,
		Above);
	AIGHorrorHUD::PushFearDirection(this, Above);
	if (UIGNoiseSubsystem* Noise = GetWorld()->GetSubsystem<UIGNoiseSubsystem>())
	{
		Noise->ReportNoiseUnmasked(FVector(300.0f, -305.0f, 960.0f), 0.6f, this);
	}
}

void AIGListenerGreyboxDirector::RefreshSleepTarget()
{
	if (!SleepTarget)
	{
		return;
	}
	const bool bNight = NightPhase && NightPhase->IsHourActive();
	const bool bRest = bNight && NightPhase->IsGoalComplete();
	SleepTarget->SetInteractionPrompt(bRest
		? NSLOCTEXT("IGMissingFloor", "NightRestPrompt", "아침까지 쉬기")
		: NSLOCTEXT("IGMissingFloor", "SleepPrompt", "눕기"));
	SleepTarget->SetInteractionEnabled(!bNight || bRest);
}

void AIGListenerGreyboxDirector::HandleNightRestRequested()
{
	if (!NightPhase || !NightPhase->IsHourActive() || !NightPhase->IsGoalComplete()
		|| NightPhase->IsDawnTransitionInProgress()
		|| (NightLoop && NightLoop->IsCaptureResetInFlight()))
	{
		return;
	}
	// 문밖에서 쫓거나 두드리는 중, 손님이 와 있는 동안은 눕지 못한다. 조용해진 뒤에 쉰다.
	bool bBusy = NightThreats && NightThreats->IsBusyForNightRest();
	if (Entity && !Entity->IsDormant())
	{
		const EIGListenerState State = Entity->GetListenerState();
		bBusy |= State == EIGListenerState::Chasing || State == EIGListenerState::CaptureHold
			|| Entity->IsAtHomeDoor();
	}
	if (bBusy)
	{
		AIGHorrorHUD::PushThought(
			this,
			NSLOCTEXT("IGMissingFloor", "NightRestBlocked", "아직 밖에 뭐가 있어. 지금은 못 누워."),
			2.6f);
		return;
	}
	if (AIGMissingFloorLeftoverDirector::IsAnySceneActive(GetWorld()))
	{
		return;
	}
	NightPhase->ConcludeNight();
}

void AIGListenerGreyboxDirector::MakeNightThreeFirstReport()
{
	// 신고는 신호가 돌아오는 05:30의 일이라 귀가에 묶지 않고 새벽에 묶는다.
	// 대답을 들었으면 위층 사람을 지나쳐 돌아왔든 시간이 다 됐든 신고한다. 대답을
	// 못 들은 밤3에는 신고할 것이 없다. 그 밤은 다음 저녁에 되풀이되고,
	// 대답을 들은 새벽이 신고를 맡는다. 밤4는 현장 보존 고지를 어길 수는
	// 있어도 주인공이 신고를 잊어서 생기는 밤이어서는 안 된다.
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative
		|| Narrative->GetNightIndex() != 3
		|| !Narrative->HasTruth(EIGMissingFloorTruth::WaitingForAnAnswer))
	{
		return;
	}
	if (Narrative->WasFirstReportMade())
	{
		// 이미 한 신고다. 문자가 덜 왔으면(새벽 자동 저장 직후에 끈 게임,
		// 대답 없이 신고가 소진된 예전 저장) 빠진 데부터 이어 받는다.
		if (!bProbeRequested)
		{
			ScheduleFirstReportTexts(IGListenerGreybox::ReportDawnLeadSeconds);
		}
		return;
	}
	Narrative->SetFirstReportMade(true);
	Narrative->MarkBeatPlayed(FName(TEXT("Night3.FirstReport")));
	if (bProbeRequested)
	{
		// 프로브는 새벽 프레임에 낮을 끝까지 밟는다. 문자는 띄우지 않고 기록만
		// 남긴 채 요구서를 바로 붙인다. 뒤의 낮 단계가 곧바로 요구서를 읽는다.
		Narrative->MarkBeatPlayed(IGListenerGreybox::ReportSentBeat);
		Narrative->MarkBeatPlayed(IGListenerGreybox::ReportReceiptBeat);
		Narrative->MarkBeatPlayed(IGListenerGreybox::SiteCheckBeat);
		if (NightFour)
		{
			NightFour->PostEvictionNotice(/*bAnnounce=*/false);
		}
		return;
	}
	// 신고는 불리언이 아니다. 새벽 독백이 지나가면 보낸 문자와 접수 문자가
	// 화면에 남는다. 밤4의 두 번째 신고와 엔딩 A의 근거가 이 줄기다.
	ScheduleFirstReportTexts(IGListenerGreybox::ReportDawnLeadSeconds);
}

void AIGListenerGreyboxDirector::ScheduleFirstReportTexts(const float DelaySeconds)
{
	ReportLaneWaitSeconds = 0.0f;
	ReportPendingGapSeconds = IGListenerGreybox::ReportLeadGapSeconds;
	GetWorldTimerManager().SetTimer(
		ReportTimer,
		this,
		&AIGListenerGreyboxDirector::AdvanceFirstReportTexts,
		FMath::Max(DelaySeconds, 0.05f),
		false);
}

void AIGListenerGreyboxDirector::AdvanceFirstReportTexts()
{
	using IGListenerGreybox::EFirstReportText;
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const EFirstReportText Next = Narrative && NightPhase && !NightPhase->IsHourActive()
		? IGListenerGreybox::NextFirstReportText(*Narrative, NightFour.Get())
		: EFirstReportText::None;
	if (Next == EFirstReportText::None)
	{
		bFirstReportRushed = false;
		return;
	}
	const auto Rearm = [this](const float Seconds)
	{
		GetWorldTimerManager().SetTimer(
			ReportTimer,
			this,
			&AIGListenerGreyboxDirector::AdvanceFirstReportTexts,
			Seconds,
			false);
	};
	// 다른 말이 떠 있으면 끝나기를 기다린다. 줄 뒤에 세우면 진동이 먼저 울리고
	// 글은 몇 초 뒤에 뜨거나, 오래 밀리면 아예 버려진다.
	if (IGListenerGreybox::IsDialogueLaneBusy(GetWorld())
		&& ReportLaneWaitSeconds < IGListenerGreybox::ReportLaneMaxWaitSeconds)
	{
		ReportLaneWaitSeconds += IGListenerGreybox::ReportLanePollSeconds;
		Rearm(IGListenerGreybox::ReportLanePollSeconds);
		return;
	}
	ReportLaneWaitSeconds = 0.0f;
	if (ReportPendingGapSeconds > 0.0f)
	{
		const float Gap = bFirstReportRushed
			? FMath::Min(ReportPendingGapSeconds, IGListenerGreybox::ReportRushedGapSeconds)
			: ReportPendingGapSeconds;
		ReportPendingGapSeconds = 0.0f;
		Rearm(Gap);
		return;
	}
	switch (Next)
	{
	case EFirstReportText::Sent:
		PlayFirstReportSent();
		ReportPendingGapSeconds = IGListenerGreybox::ReportReceiptGapSeconds;
		break;
	case EFirstReportText::Receipt:
		PlayFirstReportReceipt();
		ReportPendingGapSeconds = IGListenerGreybox::SiteCheckGapSeconds;
		break;
	case EFirstReportText::SiteCheck:
		// 경찰이 직접 와서 5층 벽을 본다. 확인이 끝나면 HandleSiteCheckChecked가 줄기를
		// 다시 민다. 두 사람을 못 세우는 빌드는 예전처럼 결과 문자만 받는다.
		if (BeginSiteCheckVisit())
		{
			return;
		}
		PlayFirstReportSiteCheck();
		ReportPendingGapSeconds = IGListenerGreybox::EvictionPostGapSeconds;
		break;
	case EFirstReportText::EvictionPosted:
		// 요구서는 유담이 403호 안에 있을 때 붙는다. 문 너머로 종이 소리를 듣고
		// 나가 보게 된다. 밖에 나가 있으면 돌아올 때까지 기다린다. 모르는 새
		// 붙어 있으면 그대로 지나치기 쉽다.
		if (Player.IsValid()
			&& !AIGMissingFloorNightFourDirector::CanHearEvictionPosting(
				Player->GetActorLocation()))
		{
			Rearm(IGListenerGreybox::EvictionPostPollSeconds);
			return;
		}
		NightFour->PostEvictionNotice(/*bAnnounce=*/true);
		// 관리실 문 옆의 「바람 소리」 쪽지는 요구서를 붙인 날 떼어 낸다.
		if (PuzzleTwo)
		{
			PuzzleTwo->RefreshBoothNotice();
		}
		break;
	case EFirstReportText::EvictionPhoto:
		// 신고한 사람은 기다리되 손을 놓고 있지 않는다(§1). 종이를 찍어 담당
		// 수사관에게 보낸다. 누수 보수에 석고보드를 올린 것까지.
		Narrative->MarkBeatPlayed(IGListenerGreybox::EvictionPhotoBeat);
		AIGHorrorHUD::PushDialogue(
			this,
			NSLOCTEXT("IGMissingFloor", "ReportSentSpeaker", "보낸 문자"),
			NSLOCTEXT(
				"IGMissingFloor",
				"EvictionPhotoSent",
				"[사진] 관리인이 4층 엘리베이터 옆에 붙인 종이입니다. 내일 오전 7시에 옥상 누수 공사를 한답니다. 그 전에 5층 벽을 꼭 확인해 주세요."),
			EIGDialogueChannel::Device,
			0.0f,
			EIGDialoguePriority::Story);
		ReportPendingGapSeconds = IGListenerGreybox::EvictionDeadlineGapSeconds;
		break;
	case EFirstReportText::EvictionDeadline:
		// 밤4에 벽을 여는 이유는 이 한 줄이다. 신고는 했고, 증거 인멸이 먼저 온다.
		Narrative->MarkBeatPlayed(IGListenerGreybox::EvictionDeadlineBeat);
		AIGHorrorHUD::PushThought(
			this,
			NSLOCTEXT("IGMissingFloor", "EvictionDeadlineThought", "일곱 시에 벽을 덮으면… 그 전에 와 줄 수 있을까."),
			3.2f);
		// 그 몇 초 뒤, 출근하는 303호가 계단을 올라온다.
		ScheduleStairNeighbor(IGListenerGreybox::StairNeighborDelaySeconds);
		break;
	default:
		break;
	}
	// 방금 민 줄이 끝나기를 기다렸다가 다음 차례를 본다.
	Rearm(IGListenerGreybox::ReportLanePollSeconds);
}

void AIGListenerGreyboxDirector::PlayFirstReportSent()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !Narrative->MarkBeatPlayed(IGListenerGreybox::ReportSentBeat))
	{
		return;
	}
	// 밤새 죽어 있던 폰이다(공동현관 독백). 초자연을 납득시키려 하지 않고
	// 주소와 사람과 들은 것만 적는다(§1).
	AIGHorrorHUD::PushThought(
		this,
		NSLOCTEXT("IGMissingFloor", "FirstReportSignalThought", "신호 잡힌다. 112에 문자부터 보내자."),
		2.6f);
	// 0.10.0. 덮개를 가진 회차는 본 만큼 한 구절을 더 적는다. 5층 구석에 대 본 회차는 그 자리를, 조각만
	// 맞춘 회차는 막힌 통기 구멍까지만 쓴다. 떼어 간 뒤 막았다는 말은 넷째 밤 관리인 앞에서 처음 한다(§37.5).
	const FIGLeftoverState& LeftoverState = Narrative->GetLeftover();
	const bool bHasCover = Narrative->HasLeftover(EIGLeftoverList::Taken, FName(TEXT("Cover")));
	const bool bCoverMatched = bHasCover && LeftoverState.bSiteMatched;
	const bool bCoverAssembled = bHasCover && !bCoverMatched && LeftoverState.AssemblyStage >= 2;
	AIGHorrorHUD::PushDialogue(
		this,
		NSLOCTEXT("IGMissingFloor", "ReportSentSpeaker", "보낸 문자"),
		bCoverMatched
			? NSLOCTEXT(
				"IGMissingFloor",
				"FirstReportSentCover",
				"무영로 27-3 달빛빌라 옥상 벽 안에서 두드리는 소리가 나요. 작년 7월에 실종된 오빠 백도하가 살던 방입니다. 벽 옆 덧판 자리에 맞는 덮개도 갖고 있어요. 안에 사람이 있는 것 같아요. 와 주세요.")
			: bCoverAssembled
			? NSLOCTEXT(
				"IGMissingFloor",
				"FirstReportSentAssembled",
				"무영로 27-3 달빛빌라 옥상 벽 안에서 두드리는 소리가 나요. 작년 7월에 실종된 오빠 백도하가 살던 방입니다. 여기서 찾은 덮개에 통풍구를 막은 흔적이 있어요. 제가 갖고 있어요. 안에 사람이 있는 것 같아요. 와 주세요.")
			: NSLOCTEXT(
				"IGMissingFloor",
				"FirstReportSent",
				"무영로 27-3 달빛빌라 옥상 벽 안에서 두드리는 소리가 나요. 작년 7월에 실종된 오빠 백도하가 살던 방입니다. 안에 사람이 있는 것 같아요. 와 주세요."),
		EIGDialogueChannel::Device,
		0.0f,
		EIGDialoguePriority::Story);
}

void AIGListenerGreyboxDirector::PlayFirstReportReceipt()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !Narrative->MarkBeatPlayed(IGListenerGreybox::ReportReceiptBeat))
	{
		return;
	}
	PlayPhoneTextBuzz();
	AIGHorrorHUD::PushDialogue(
		this,
		NSLOCTEXT("IGMissingFloor", "ReportSpeaker", "112"),
		NSLOCTEXT(
			"IGMissingFloor",
			"FirstReportReceipt",
			"[112 문자신고] 신고가 접수됐습니다. 담당 경찰관이 확인 후 연락드리겠습니다."),
		EIGDialogueChannel::Device,
		0.0f,
		EIGDialoguePriority::Story);
}

void AIGListenerGreyboxDirector::PlayFirstReportSiteCheck()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !Narrative->MarkBeatPlayed(IGListenerGreybox::SiteCheckBeat))
	{
		return;
	}
	// §1: 날이 밝은 5층에는 응답도 체온도 없다. 1년 전 실종에 닫힌 벽이라
	// 긴급 개방 근거가 서지 않고, 절차는 영장으로 넘어간다. 경찰을 무능하게
	// 그리지 않는다. 밤의 확신과 낮에 내밀 수 있는 물증 사이의 간격이다.
	PlayPhoneTextBuzz();
	AIGHorrorHUD::PushDialogue(
		this,
		NSLOCTEXT("IGMissingFloor", "SiteCheckSpeaker", "무영경찰서 실종수사팀"),
		NSLOCTEXT(
			"IGMissingFloor",
			"FirstReportSiteCheck",
			"옥탑은 확인했습니다. 지금은 안에서 소리나 움직임이 없어요. 보내 주신 자료로 추가 확인 중입니다. 다시 소리가 나면 바로 연락 주시고, 벽에는 손대지 마세요."),
		EIGDialogueChannel::Device,
		0.0f,
		EIGDialoguePriority::Story);
}

bool AIGListenerGreyboxDirector::SpawnSiteCheckVisit()
{
	if (SiteCheckVisit)
	{
		return true;
	}
	UWorld* World = GetWorld();
	if (!World || bSiteCheckUnavailable)
	{
		return false;
	}
	FActorSpawnParameters Parameters;
	Parameters.Name = TEXT("MissingFloorSiteCheckVisit");
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AIGSiteCheckVisit* Visit = World->SpawnActor<AIGSiteCheckVisit>(
		AIGSiteCheckVisit::StaticClass(), FTransform::Identity, Parameters);
	if (!Visit || !Visit->LoadBodies())
	{
		if (Visit)
		{
			Visit->Destroy();
		}
		bSiteCheckUnavailable = true;
		return false;
	}
	Visit->SetGates(
		NightThree ? NightThree->GetStairGate() : nullptr,
		NightThree ? NightThree->GetAnnexGate() : nullptr);
	Visit->OnChecked.AddUObject(this, &AIGListenerGreyboxDirector::HandleSiteCheckChecked);
	SiteCheckVisit = Visit;
	return true;
}

bool AIGListenerGreyboxDirector::BeginSiteCheckVisit()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	UWorld* World = GetWorld();
	if (!Narrative || !World || Narrative->HasBeatPlayed(IGListenerGreybox::SiteCheckBeat))
	{
		return false;
	}
	if (bSiteCheckPending)
	{
		// 이미 오는 중이다.
		return true;
	}
	if (!SpawnSiteCheckVisit() || SiteCheckVisit->GetStage() != AIGSiteCheckVisit::EStage::Hidden)
	{
		return false;
	}
	bSiteCheckPending = true;
	const double Now = World->GetTimeSeconds();
	// 출동 문자. 접수만 하고 끝나는 신고가 아니다. 순찰 경찰관이 실제로 온다.
	const bool bFirstDispatch = Narrative->MarkBeatPlayed(IGListenerGreybox::SiteCheckDispatchBeat);
	if (bFirstDispatch)
	{
		PlayPhoneTextBuzz();
		AIGHorrorHUD::PushDialogue(
			this,
			NSLOCTEXT("IGMissingFloor", "SiteCheckSpeaker", "무영경찰서 실종수사팀"),
			NSLOCTEXT(
				"IGMissingFloor",
				"FirstReportDispatch",
				"순찰 경찰관이 지금 그쪽으로 가고 있습니다. 옥상은 관리인분이 열어 주기로 했어요."),
			EIGDialogueChannel::Device,
			0.0f,
			EIGDialoguePriority::Story);
		AIGHorrorHUD::PushThought(
			this,
			NSLOCTEXT("IGMissingFloor", "SiteCheckGoUpThought", "옥상에 먼저 올라가 있자."),
			2.6f);
	}
	SiteCheckDueAt = Now + (bFirstDispatch
		? IGListenerGreybox::SiteCheckArriveSeconds
		: IGListenerGreybox::SiteCheckResumeSeconds);
	GetWorldTimerManager().SetTimer(
		SiteCheckTimer,
		this,
		&AIGListenerGreyboxDirector::RefreshSiteCheckVisit,
		IGListenerGreybox::SiteCheckPollSeconds,
		true);
	UE_LOG(LogTemp, Display, TEXT("SITECHECK dispatched first=%d due=%.1f"), bFirstDispatch ? 1 : 0, SiteCheckDueAt - Now);
	return true;
}

void AIGListenerGreyboxDirector::StartSiteCheckVisitForTesting()
{
	if (BeginSiteCheckVisit())
	{
		SiteCheckDueAt = GetWorld()->GetTimeSeconds();
		RefreshSiteCheckVisit();
	}
}

void AIGListenerGreyboxDirector::RefreshSiteCheckVisit()
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const UWorld* World = GetWorld();
	const bool bDayThree = Narrative && World && Narrative->GetNightIndex() == 3 && !Narrative->IsHourSealed()
		&& !(NightPhase && NightPhase->IsHourActive());
	if (!bDayThree)
	{
		// 밤이 왔거나 다른 날이다. 나와 있으면 그 자리에서 없앤다.
		if (SiteCheckVisit)
		{
			SiteCheckVisit->Vanish();
		}
		SiteCheckDueAt = -1.0;
		bSiteCheckPending = false;
		GetWorldTimerManager().ClearTimer(SiteCheckTimer);
		return;
	}
	AIGSiteCheckVisit* Visit = SiteCheckVisit.Get();
	if (!Visit)
	{
		GetWorldTimerManager().ClearTimer(SiteCheckTimer);
		return;
	}
	// 4층 복도 끝이 보이는 자리에 서 있으면 거기서 사람이 솟는다. 볼 수 없을 때 나온다.
	if (SiteCheckDueAt >= 0.0 && World->GetTimeSeconds() >= SiteCheckDueAt
		&& Visit->GetStage() == AIGSiteCheckVisit::EStage::Hidden && Visit->TryBegin())
	{
		SiteCheckDueAt = -1.0;
	}
	if (Visit->GetStage() == AIGSiteCheckVisit::EStage::Gone && !bSiteCheckPending)
	{
		GetWorldTimerManager().ClearTimer(SiteCheckTimer);
	}
}

void AIGListenerGreyboxDirector::HandleSiteCheckChecked(AIGSiteCheckVisit* Visit, const bool bWitnessed)
{
	bSiteCheckPending = false;
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative)
	{
		return;
	}
	// 곁에서 봤으면 경찰관이 그 자리에서 말한다. 못 봤으면 결과가 문자로 온다.
	if (bWitnessed)
	{
		Narrative->MarkBeatPlayed(IGListenerGreybox::SiteCheckBeat);
	}
	else
	{
		PlayFirstReportSiteCheck();
	}
	UE_LOG(LogTemp, Display, TEXT("SITECHECK beat witnessed=%d"), bWitnessed ? 1 : 0);
	// 요구서는 관리인이 옥상에서 내려와 4층 엘리베이터 공지 옆에 붙인다. 유담이 방에 있을 때다.
	if (!bProbeRequested)
	{
		ScheduleFirstReportTexts(IGListenerGreybox::SiteCheckAfterSeconds);
	}
}

void AIGListenerGreyboxDirector::PlayPhoneTextBuzz()
{
	AIGPlayerCharacter* PlayerCharacter = Player.Get();
	if (!PlayerCharacter)
	{
		return;
	}
	UAudioComponent* Buzz = IGAudio::SpawnOneShotAt(
		this,
		IGAudio::SampleOr(
			TEXT("Phone_Vibrate"),
			[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreatePhoneVibrationUnfinished(this); }),
		PlayerCharacter->GetActorLocation(),
		0.5f,
		1.0f,
		60.0f,
		400.0f,
		EIGAudioBus::Player);
	if (!Buzz)
	{
		return;
	}
	// 주머니 속 폰이다. 걸어가도 몸에 붙어 운다. 그 자리에 두면 복도에 폰이
	// 남아 우는 것처럼 들린다.
	Buzz->AttachToComponent(
		PlayerCharacter->GetRootComponent(),
		FAttachmentTransformRules::KeepWorldTransform);
	// 녹음은 전화가 올 때처럼 1.2초씩 여섯 번, 12초를 운다. 문자는 한 번이면
	// 된다. 첫 떨림(0.45초부터)만 남기고 걷는다. 아침에 바닥의 폰이 떠는
	// 길이와 같다.
	IGAudio::FadeOutAfter(Buzz, 0.9f, 0.25f);
}

void AIGListenerGreyboxDirector::HandleEvictionNoticeRead(
	AIGMissingFloorEvidence* Evidence)
{
	// 종이의 독백(사유와 기한)이 먼저 뜨고, 사진 문자와 마지막 한 줄이 뒤를 잇는다.
	if (!bProbeRequested)
	{
		ScheduleFirstReportTexts(0.3f);
	}
}

void AIGListenerGreyboxDirector::HandleNightFourResolved()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!NightPhase || !Narrative || Narrative->GetNightIndex() != 4)
	{
		return;
	}
	// 성공 엔딩 A/B는 같은 세계의 발견 사실로 돌아온다. C는 신고하거나
	// 새벽에 건물을 여는 대신 시간을 멈추고 밤 4 재시도를 제공하므로
	// 이 완료 경로에서 의도적으로 제외한다.
	Narrative->SetSecondReportMade(true);
	Narrative->MarkBeatPlayed(FName(TEXT("Night4.SecondReport")));
	NightPhase->SuppressNextMorningPresentation();

	if (bProbeRequested)
	{
		// 프로브는 선택한 프레임에 새벽이 와 있는지 본다.
		NightPhase->CompleteNightGoal();
		NightPhase->ConcludeNight();
		StartEpilogueAfterGesture();
		return;
	}
	// 건물은 에필로그가 화면을 덮은 뒤에 푼다. 그 전에 풀면 렌치를 놓는
	// 동안 5층 등이 켜지고 낮 목표 줄이 뜬다. 여기서는 시계만 세운다 —
	// 존재는 대치 끝에서 이미 잠들었다.
	NightPhase->SetHourPaused(true);
	// A는 렌치가 제자리에 놓이는 0.85초와 그 독백 한 줄을, B는 연결음과 전화를
	// 받는 딸깍을 카메라가 살아 있을 때 겪어야 한다. 같은 프레임에 에필로그가
	// 화면을 검게 칠하면 선택은 했는데 한 것을 못 본다.
	GetWorldTimerManager().SetTimer(
		EpilogueStartTimer,
		this,
		&AIGListenerGreyboxDirector::StartEpilogueAfterGesture,
		3.4f,
		false);
}

void AIGListenerGreyboxDirector::StartEpilogueAfterGesture()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (Narrative)
	{
		// 다섯째 밤 줄은 이 기록을 본다. 결말 뒤에는 자동 저장을 남기지 않으므로
		// 세이브에서 결말을 읽을 수 없다.
		IGOnboardingMemory::MarkEndingSeen(Narrative->GetEndingChoice());
	}
	if (Epilogue && Narrative)
	{
		Epilogue->StartEpilogue(Player.Get(), Narrative->GetEndingChoice());
	}
	// 새벽은 에필로그의 검은 화면 아래서 온다. 에필로그가 못 열렸어도 밤은
	// 끝내야 한다 — 세워 둔 시계를 풀 사람이 여기밖에 없다. 프로브는 이미
	// 풀고 들어오므로 건너뛴다.
	if (NightPhase && NightPhase->IsHourActive())
	{
		// 결말은 이야기가 밤을 닫는 자리다. 일을 적고 곧바로 아침으로 넘긴다.
		NightPhase->CompleteNightGoal();
		NightPhase->ConcludeNight();
	}
}

void AIGListenerGreyboxDirector::HandleEpilogueCompleted()
{
	AIGPlayerCharacter* PlayerCharacter = Player.Get();
	APlayerController* Controller = PlayerCharacter
		? Cast<APlayerController>(PlayerCharacter->GetController())
		: nullptr;
	if (!Controller)
	{
		if (UWorld* World = GetWorld())
		{
			Controller = World->GetFirstPlayerController();
		}
	}
	if (AIGPlayerController* IGController = Cast<AIGPlayerController>(Controller))
	{
		// 타이틀이 자기 배경을 그리므로 암전은 여기서 걷는다. 이동 잠금은
		// 남겨 둔다 — 뒤에서 걸어 다니는 사람이 있으면 타이틀이 아니다.
		if (IGController->PlayerCameraManager)
		{
			IGController->PlayerCameraManager->StopCameraFade();
		}
		// 엔딩 카드 다음은 크레딧이다. 크레딧이 끝나면 HUD가 타이틀을 부른다.
		// 무인 검사와 프로브는 곧장 타이틀로 간다.
		AIGHorrorHUD* HorrorHUD = Cast<AIGHorrorHUD>(IGController->GetHUD());
		if (HorrorHUD && !bProbeRequested && !FApp::IsUnattended())
		{
			HorrorHUD->StartEndCredits();
		}
		else
		{
			IGController->ShowTitleAfterEnding();
		}
	}
}

void AIGListenerGreyboxDirector::HandleFifthDawnCompleted()
{
	// 막간은 밤4의 벽 안에서 돈다(§8 막간, 2026-09-10). 여기서는 밤4에
	// 넘겨줄 뿐이다 — 밤3의 잠자리는 보통 밤처럼 밤4로 간다.
	// 화면이 아직 검을 때 자재 위의 렌치를 치운다. 선택이 열리면 렌치는 벽
	// 앞의 한 자루뿐이다.
	if (NightThree)
	{
		NightThree->RefreshTuningHammerAvailability();
	}
	if (NightFour)
	{
		NightFour->HandleInterludeCompleted();
	}
}

void AIGListenerGreyboxDirector::HandleSleepRequested(
	AIGMissingFloorEvidence* Evidence)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (NightPhase && NightPhase->IsHourActive())
	{
		// 밤의 침대는 다음 밤이 아니라 아침으로 간다. 그 밤 일을 마쳤을 때만 켜진다.
		HandleNightRestRequested();
		return;
	}
	if (!NightPhase || !Narrative
		|| GetWorldTimerManager().IsTimerActive(NightStartTimer))
	{
		return;
	}
	if (bProductionMode && Narrative->GetNightIndex() == 0)
	{
		if (!Narrative->HasBeatPlayed(FName(TEXT("Arrival.Complete"))))
		{
			AIGHorrorHUD::PushThought(
				this,
				NSLOCTEXT("IGMissingFloor", "ArrivalSleepBlocked", "아직 볼 게 남았어."),
				2.6f);
			return;
		}
		// 첫 저녁의 생활음은 여기서 끝난다. 밤에 그 자리는 위층이 갖는다.
		StopArrivalBaseline();
		Narrative->MarkBeatPlayed(FName(TEXT("Arrival.Slept")));
		BeginNightAfterSleep(1);
		return;
	}
	// 자동 문자가 없는 것과 낮에 할 일을 마친 것은 다르다. 요구서를 아직
	// 읽지 않았을 때도 문자 줄기는 잠시 멎으므로 취침 조건을 따로 확인한다.
	if (Narrative->GetNightIndex() == 3
		&& Narrative->HasTruth(EIGMissingFloorTruth::WaitingForAnAnswer))
	{
		if (!IGListenerGreybox::HasCompletedFirstReportDay(*Narrative))
		{
			if (!Narrative->WasFirstReportMade())
			{
				MakeNightThreeFirstReport();
			}
			const IGListenerGreybox::EFirstReportText Next =
				IGListenerGreybox::NextFirstReportText(*Narrative, NightFour.Get());
			if (bSiteCheckPending)
			{
				// 경찰이 오는 중이다. 안 올라가도 두 사람은 2분쯤 기다리다 저희끼리 확인한다.
				AIGHorrorHUD::PushThought(
					this,
					NSLOCTEXT("IGMissingFloor", "SiteCheckSleepBlocked", "경찰이 온다고 했잖아. 옥상에 가 봐야지."),
					2.6f);
			}
			else if (Next == IGListenerGreybox::EFirstReportText::None)
			{
				AIGHorrorHUD::PushThought(
					this,
					NSLOCTEXT("IGMissingFloor", "EvictionNoticeSleepBlocked", "엘리베이터 옆에 붙은 종이부터 보자."),
					2.6f);
			}
			else if (!bProbeRequested && (!bFirstReportRushed
				|| !GetWorldTimerManager().IsTimerActive(ReportTimer)))
			{
				bFirstReportRushed = true;
				ScheduleFirstReportTexts(0.05f);
			}
			return;
		}
		// 마지막 독백의 비트는 화면에 띄울 때 기록된다. 그 문장이 끝나기 전에
		// 침대 암전으로 덮지 않는다. 프로브는 대사의 재생 시간만 생략한다.
		if (!bProbeRequested && IGListenerGreybox::IsDialogueLaneBusy(GetWorld()))
		{
			return;
		}
	}
	if (Narrative->GetNightIndex() == 3
		&& !Narrative->WasFifthDawnInterludeCompleted()
		&& bProbeRequested)
	{
		// 계약 연습. 막간 자체는 밤4의 벽 안에서 돈다(§8 막간). 프로브는
		// 여기서 한 번 돌려 시각표·입력·즉시 종료를 확인하고 완료 표시를
		// 남긴다 — 그래서 밤4의 리빌은 프로브에서 막간을 건너뛴다.
		if (!FifthDawn
			|| !FifthDawn->ValidateTimeline()
			|| !FifthDawn->StartInterlude(Player.Get())
			|| !FifthDawn->RegisterPlayerKnock()
			|| !FifthDawn->SetPlayerListening(true)
			|| !FifthDawn->SetPlayerListening(false)
			|| !FifthDawn->CompleteImmediatelyForProbe())
		{
			FailProbe(TEXT("fifth-dawn start/input/finish contract failed"));
			return;
		}
	}
	const int32 CurrentNight = Narrative->GetNightIndex();
	int32 NextNight = FMath::Clamp(CurrentNight + 1, 1, 4);
	const bool bGoalMet = CurrentNight < 1
		|| Narrative->HasBeatPlayed(AIGNightPhaseDirector::GoalBeatId(CurrentNight));
	if (!bGoalMet)
	{
		// 못 채운 밤은 다음 저녁에 같은 밤이 온다. 그 밤에 한 일은 그대로 남고 위층 사람도 더
		// 급해지지 않는다. 벌로 밤을 통째로 다시 시키는 것이 아니라, 못 끝낸 일을
		// 이어서 하게 하는 것이다(§5.4). 밤4의 05:30은 여기 오지 않는다. 벽이 닫힌
		// 새벽은 엔딩 C가 갖는다.
		NextNight = CurrentNight;
	}
	BeginNightAfterSleep(NextNight);
}

void AIGListenerGreyboxDirector::BeginNightAfterSleep(const int32 NightIndex)
{
	PendingNightIndex = NightIndex;
	if (bProbeRequested)
	{
		// 프로브는 잠든 프레임에 밤이 서 있어야 한다.
		WakeIntoNight();
		return;
	}
	// 눕는 순간 눈을 감긴다. 눕고 나서도 서 있던 자리에 그대로 서서 카드를
	// 보는 것은 잠이 아니라 로딩이었다. 눈을 뜨면 침대이고 알람이 울린다.
	AIGPlayerCharacter* PlayerCharacter = Player.Get();
	APlayerController* Controller = PlayerCharacter
		? Cast<APlayerController>(PlayerCharacter->GetController())
		: nullptr;
	if (Controller && Controller->PlayerCameraManager)
	{
		Controller->PlayerCameraManager->StartCameraFade(
			0.0f,
			1.0f,
			0.6f,
			FLinearColor::Black,
			/*bShouldFadeAudio=*/false,
			/*bHoldWhenFinished=*/true);
	}
	// 눕는 소리 하나. 잡혔다가 바닥에서 몸을 일으킬 때도 같은 천 소리를 쓴다.
	if (PlayerCharacter)
	{
		IGAudio::SpawnOneShotAt(
			this,
			UIGToneSequenceSoundWave::CreateClothSettle(this),
			PlayerCharacter->GetActorLocation(),
			0.5f,
			0.94f,
			75.0f,
			480.0f);
	}
	GetWorldTimerManager().SetTimer(
		NightStartTimer,
		this,
		&AIGListenerGreyboxDirector::WakeIntoNight,
		0.75f,
		false);
}

void AIGListenerGreyboxDirector::WakeIntoNight()
{
	if (!NightPhase)
	{
		return;
	}
	AIGPlayerCharacter* PlayerCharacter = Player.Get();
	APlayerController* Controller = PlayerCharacter
		? Cast<APlayerController>(PlayerCharacter->GetController())
		: nullptr;
	// 하룻밤 잤는데 전날의 공포가 그대로 남으면 눈을 뜨자마자 심박 소음으로 들킨다.
	// 실제로 자고 일어나는 경로에서만 가라앉힌다. 저장 복원과 붙잡힌 뒤의 긴장은 유지한다.
	if (PlayerCharacter)
	{
		if (UIGStressComponent* Stress = PlayerCharacter->GetStress())
		{
			Stress->ApplyRelief(0.0f, 0.1f);
		}
	}
	if (!bProbeRequested && PlayerCharacter && NightLoop
		&& NightLoop->HasWakeTransform())
	{
		// 밤은 언제나 침대에서 시작한다. 잡혔을 때는 여기로 오지 않는다(§5.4).
		const FTransform& Wake = NightLoop->GetWakeTransform();
		PlayerCharacter->TeleportTo(
			Wake.GetLocation(), Wake.Rotator(), false, true);
		if (UCharacterMovementComponent* Movement =
			PlayerCharacter->GetCharacterMovement())
		{
			Movement->StopMovementImmediately();
		}
		if (Controller)
		{
			Controller->SetControlRotation(Wake.Rotator());
		}
	}
	NightPhase->BeginTheHour(PendingNightIndex);
	const FVector At = PlayerCharacter
		? PlayerCharacter->GetActorLocation()
		: GetActorLocation();
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateAlarmFirstNote(this),
		At,
		0.58f,
		0.94f,
		80.0f,
		650.0f,
		EIGAudioBus::Player);
	// 알람은 머리맡의 폰이 운다. 밤마다 같은 자막이다 — 밤1의 노크는 알람과
	// 같이 나지 않고, 카드가 걷힌 뒤 천장에서 제 자막을 따로 단다.
	AIGHorrorHUD::PushAudioCaption(
		this,
		NSLOCTEXT("IGMissingFloor", "NightAlarmCaption", "[04:30 알람]"),
		2.7f);
	if (bProbeRequested)
	{
		return;
	}
	if (Controller && Controller->PlayerCameraManager)
	{
		Controller->PlayerCameraManager->StartCameraFade(
			1.0f,
			0.0f,
			1.4f,
			FLinearColor::Black,
			/*bShouldFadeAudio=*/false,
			/*bHoldWhenFinished=*/false);
	}
	if (PendingNightIndex == 4)
	{
		// 망치는 낮에 샀다(§8 밤4 낮). 벽 앞의 「망치로 두드리기」가 처음 보는
		// 물건을 쥐여 주지 않게, 눈을 뜨는 자리에서 한 번 챙긴다.
		UIGMissingFloorNarrativeSubsystem* HammerNarrative = GetNarrative();
		if (HammerNarrative
			&& HammerNarrative->MarkBeatPlayed(FName(TEXT("Night4.HammerPacked"))))
		{
			AIGHorrorHUD::PushThought(
				this,
				NSLOCTEXT(
					"IGMissingFloor",
					"NightFourHammerThought",
					"낮에 사 온 망치로 해 보자."),
				4.0f);
		}
		// 벽 앞의 한 줄과 여는 드릴은 HandleHourActiveChanged가 건다. 잠을
		// 거치지 않는 엔딩 C의 재시도도 그 자리를 지난다.
	}
	// 밤은 방향으로 시작하고, 여는 자리가 밤마다 5층 벽 쪽으로 한 칸씩 다가간다.
	// 밤1 침대 위 천장, 밤2 현관문, 밤3 옥상 철문, 밤4 5층 벽(PlayNightOpeningSettle).
	if (PendingNightIndex == 1)
	{
		// 첫 밤은 프롤로그 0-5 그대로다: 카드가 걷히고 나서 천장에서 쿵, 쿵, 쿵.
		// 드르륵. 그리고 「…4층이 꼭대기인데.」 위층 사람은 깨는 순간 복도 첫 칸에 서지만
		// 거기서는 두드리지 않는다 — 첫 노크는 천장이 낸다. 천장이 끌리기
		// 시작할 때까지는 첫 칸에 붙들어 두어서, 복도의 노크가 천장 소리와
		// 겹치지 않고 그 뒤에 온다.
		if (Entity)
		{
			Entity->SilenceNextStopKnock();
			Entity->SetBeatHold(true);
		}
		GetWorldTimerManager().SetTimer(
			NightOneHoldTimer,
			FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				if (Entity)
				{
					Entity->SetBeatHold(false);
				}
			}),
			IGListenerGreybox::NightOneCeilingKnockSeconds
				+ IGListenerGreybox::NightOneDragDelaySeconds,
			false);
		GetWorldTimerManager().SetTimer(
			NightOneCeilingKnockTimer,
			this,
			&AIGListenerGreyboxDirector::PlayNightOneCeilingKnock,
			IGListenerGreybox::NightOneCeilingKnockSeconds,
			false);
		// 손전등은 이삿짐에서 꺼내 머리맡에 둔 채다. 이 게임에서 손전등이 있다는
		// 것을 배우는 자리는 여기 하나라, 한 판에 한 번 어둠 속에서 노크를 듣고
		// 나서야 손이 간다. 되풀이된 밤은 켜진 채로 깬다.
		const UIGMissingFloorNarrativeSubsystem* OpeningNarrative = GetNarrative();
		if (PlayerCharacter && OpeningNarrative
			&& !OpeningNarrative->HasBeatPlayed(FName(TEXT("Night1.TopFloorThought"))))
		{
			if (UIGFlashlightComponent* Torch = PlayerCharacter->GetFlashlight())
			{
				Torch->SetOn(false);
			}
			GetWorldTimerManager().SetTimer(
				NightOneTorchTimer,
				this,
				&AIGListenerGreyboxDirector::ReachForNightOneTorch,
				IGListenerGreybox::NightOneCeilingKnockSeconds
					+ IGListenerGreybox::NightOneTorchReachSeconds,
				false);
		}
		// 밤1, 위에서 누가 일한다. 옥상 탱크 매니폴드에서 전동 드릴이 다섯 번
		// 돌다 멈춘다 — 목한수의 첫 흔적. 밤4의 한 마디를 두 밤의 노동으로 번다.
		GetWorldTimerManager().SetTimer(
			RoofDriverTimer,
			this,
			&AIGListenerGreyboxDirector::PlayRoofDriverBeat,
			42.0f,
			false);
	}
	else if (PendingNightIndex == 2 && NightTwoBeats
		&& NightTwoBeats->GetStage() == EIGNightTwoBeatStage::Opening)
	{
		// 밤2는 여섯 초 뒤 현관문이 연다(NightTwoBeats). 같은 순간 천장이 뒤틀리면
		// 「이번엔 문이다」가 흐려지고, 깨자마자 복도 첫 칸의 3연이 나면 알람과 문
		// 사이의 여섯 초가 비지 않는다. 첫 칸의 노크를 삼키고 붙들어 둔다. 문 앞에
		// 세워지면 NightTwoBeats가 붙들고 놓는다. 무슨 이유로든 안 세워졌으면 푼다.
		if (Entity)
		{
			Entity->SilenceNextStopKnock();
			Entity->SetBeatHold(true);
		}
		GetWorldTimerManager().SetTimer(
			NightTwoDoorHoldTimer,
			FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				if (Entity && !(NightTwoBeats && NightTwoBeats->IsFigureAtDoor()))
				{
					Entity->SetBeatHold(false);
				}
			}),
			IGListenerGreybox::NightTwoDoorHoldSeconds,
			false);
	}
	else if (PendingNightIndex != 4)
	{
		// 밤3, 그리고 문 비트를 다 쓴 되풀이 밤2. 여는 소리는 밤마다 다르다.
		// 밤4의 드릴은 이미 BeginTheHour의 시간 경계에서 걸렸다.
		GetWorldTimerManager().SetTimer(
			NightSettleTimer,
			this,
			&AIGListenerGreyboxDirector::PlayNightOpeningSettle,
			IGListenerGreybox::NightOpeningSettleSeconds,
			false);
	}
	// 눈을 뜨면 손이 먼저 손전등을 찾는다. BeginTheHour가 불을 켜 두지만 그건 잠든
	// 사이의 일이라, 한 번 내려놓았다가 검은 화면이 걷히기 시작할 즈음 딸깍과 함께
	// 켠다. 알람 첫 음이 끝난 뒤다. 첫 밤의 첫 회차는 위에서 노크를 듣고서야 손이
	// 가므로(ReachForNightOneTorch) 이미 꺼져 있고, 여기서는 아무것도 하지 않는다.
	UIGFlashlightComponent* WakeTorch = PlayerCharacter ? PlayerCharacter->GetFlashlight() : nullptr;
	if (WakeTorch && WakeTorch->IsAvailable() && WakeTorch->IsOn())
	{
		WakeTorch->SetOn(false);
		GetWorldTimerManager().SetTimer(
			NightWakeTorchTimer,
			FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				AIGPlayerCharacter* Holder = Player.Get();
				UIGFlashlightComponent* Light = Holder ? Holder->GetFlashlight() : nullptr;
				if (!NightPhase || !NightPhase->IsHourActive()
					|| !Light || !Light->IsAvailable() || Light->IsOn())
				{
					return;
				}
				Light->SetOn(true);
				IGAudio::SpawnOneShotAt(
					this,
					UIGToneSequenceSoundWave::CreateSwitchClick(this, true),
					Holder->GetActorLocation(),
					0.30f,
					1.0f,
					60.0f,
					320.0f,
					EIGAudioBus::Player);
			}),
			0.35f,
			false);
	}
}

FVector AIGListenerGreyboxDirector::GetNightOneCeilingPoint() const
{
	// 침대 위 천장. 걸어가 볼 수 있는 자리라야 소리가 장소가 된다.
	const FVector Bed = NightLoop && NightLoop->HasWakeTransform()
		? NightLoop->GetWakeTransform().GetLocation()
		: (Player.IsValid() ? Player->GetActorLocation() : GetActorLocation());
	return Bed + FVector(30.0f, 40.0f, 300.0f);
}

void AIGListenerGreyboxDirector::PlayNightOneCeilingKnock()
{
	if (!NightPhase || !NightPhase->IsHourActive()
		|| (NightLoop && NightLoop->IsCaptureResetInFlight()))
	{
		return;
	}
	const FVector Above = GetNightOneCeilingPoint();
	// 벽 너머로 듣는 그 노크다. 슬래브 한 장이 고음을 먹고, 소리는 정수리
	// 위에서 온다(§8 1-1 「첫 노크는 벽 너머 로우패스」).
	IGAudio::SpawnOneShotAt(
		this,
		IGAudio::SampleOr(
			TEXT("Entity_KnockTriple_Muffled"),
			[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreateWallKnockTriple(this, 0.78f); }),
		Above,
		0.9f,
		1.0f,
		200.0f,
		1500.0f,
		EIGAudioBus::Entity);
	AIGHorrorHUD::PushAudioCaptionAt(
		this,
		NSLOCTEXT("IGMissingFloor", "NightOneCeilingKnockCaption", "천장에서 세 번 두드리는 소리"),
		2.6f,
		Above);
	AIGHorrorHUD::PushFearDirection(this, Above);
	// 몸이 먼저 굳는다. 숨을 들이켜는 것은 끌림 쪽이다.
	if (AIGPlayerCharacter* PlayerCharacter = Player.Get())
	{
		if (UIGStressComponent* Stress = PlayerCharacter->GetStress())
		{
			Stress->ApplyScare(0.2f);
		}
	}
	GetWorldTimerManager().SetTimer(
		NightOneDragTimer,
		this,
		&AIGListenerGreyboxDirector::PlayNightOneOpeningDrag,
		IGListenerGreybox::NightOneDragDelaySeconds,
		false);
}

void AIGListenerGreyboxDirector::ReachForNightOneTorch()
{
	AIGPlayerCharacter* PlayerCharacter = Player.Get();
	UIGFlashlightComponent* Torch = PlayerCharacter
		? PlayerCharacter->GetFlashlight()
		: nullptr;
	// 먼저 켰으면 배울 것이 없다.
	if (!NightPhase || !NightPhase->IsHourActive()
		|| !Torch || !Torch->IsAvailable() || Torch->IsOn())
	{
		return;
	}
	AIGHorrorHUD::PushThought(
		this,
		NSLOCTEXT(
			"IGMissingFloor",
			"NightTorchThought",
			"손전등… 머리맡에 뒀지."),
		2.4f);
	// 손이 닿는 만큼 늦게 딸깍. 스위치 소리는 F로 켤 때와 같다.
	GetWorldTimerManager().SetTimer(
		NightOneTorchTimer,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			AIGPlayerCharacter* Holder = Player.Get();
			UIGFlashlightComponent* Light = Holder ? Holder->GetFlashlight() : nullptr;
			if (!NightPhase || !NightPhase->IsHourActive()
				|| !Light || !Light->IsAvailable() || Light->IsOn())
			{
				return;
			}
			Light->SetOn(true);
			IGAudio::SpawnOneShotAt(
				this,
				UIGToneSequenceSoundWave::CreateSwitchClick(this, true),
				Holder->GetActorLocation(),
				0.34f,
				1.0f,
				60.0f,
				320.0f,
				EIGAudioBus::Player);
		}),
		IGListenerGreybox::NightOneTorchClickSeconds,
		false);
}

void AIGListenerGreyboxDirector::PlayNightOneOpeningDrag()
{
	if (!NightPhase || !NightPhase->IsHourActive()
		|| (NightLoop && NightLoop->IsCaptureResetInFlight()))
	{
		return;
	}
	const FVector Above = GetNightOneCeilingPoint();
	// 끌림은 루프 파형이다. 한 번 긁고 멎게 잘라 낸다 — 놓아두면 밤새 천장에서 긁는다.
	UAudioComponent* Drag = IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateEntityDragLoop(this, /*bVinyl=*/false),
		Above,
		0.58f,
		0.92f,
		200.0f,
		1500.0f,
		EIGAudioBus::Entity);
	if (Drag)
	{
		TWeakObjectPtr<UAudioComponent> WeakDrag(Drag);
		GetWorldTimerManager().SetTimer(
			NightOneDragFadeTimer,
			FTimerDelegate::CreateWeakLambda(this, [WeakDrag]()
			{
				if (UAudioComponent* Loop = WeakDrag.Get())
				{
					Loop->FadeOut(0.45f, 0.0f);
				}
			}),
			IGListenerGreybox::NightOneDragSeconds,
			false);
	}
	AIGHorrorHUD::PushAudioCaptionAt(
		this,
		NSLOCTEXT("IGMissingFloor", "NightOneOpeningDragCaption", "천장에서 뭔가 끄는 소리"),
		2.4f,
		Above);
	AIGHorrorHUD::PushFearDirection(this, Above);
	// 유담이 천장을 본다.
	if (AIGPlayerCharacter* PlayerCharacter = Player.Get())
	{
		if (UIGStressComponent* Stress = PlayerCharacter->GetStress())
		{
			Stress->ApplyScare(0.22f);
		}
		PlayerCharacter->PlayScareKick(0.6f);
	}
	// 끌림이 멎을 즈음 한 줄. 계약서의 「지상 4층」과 옥상 문을 본 저녁이
	// 여기서 묶인다. 한 판에 한 번이라 되풀이된 밤에는 소리만 남는다.
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (Narrative && !Narrative->HasBeatPlayed(FName(TEXT("Night1.TopFloorThought"))))
	{
		GetWorldTimerManager().SetTimer(
			NightOneThoughtTimer,
			FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				UIGMissingFloorNarrativeSubsystem* Story = GetNarrative();
				if (!NightPhase || !NightPhase->IsHourActive() || !Story
					|| (NightLoop && NightLoop->IsCaptureResetInFlight())
					|| !Story->MarkBeatPlayed(FName(TEXT("Night1.TopFloorThought"))))
				{
					return;
				}
				AIGHorrorHUD::PushThought(
					this,
					NSLOCTEXT("IGMissingFloor", "NightOneTopFloorThought", "…4층이 꼭대기인데."),
					3.2f);
			}),
			IGListenerGreybox::NightOneTopFloorThoughtSeconds,
			false);
	}
}

void AIGListenerGreyboxDirector::PlayRoofDriverBeat()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!NightPhase || !NightPhase->IsHourActive() || !Narrative
		|| !Narrative->MarkBeatPlayed(FName(TEXT("Night1.RoofDriver"))))
	{
		return;
	}
	// 옥상 매니폴드(5, 140, 1300) 위. 4층 복도에서 3미터 위다.
	const FVector RoofManifold(5.0f, 140.0f, 1330.0f);
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateCordlessDriverRun(this),
		RoofManifold,
		0.7f,
		1.0f,
		400.0f,
		4200.0f,
		EIGAudioBus::World);
	AIGHorrorHUD::PushAudioCaptionAt(
		this,
		NSLOCTEXT("IGMissingFloor", "RoofDriverCaption", "전동 드릴이 다섯 번 돌다 멈추는 소리"),
		3.0f,
		RoofManifold);
}

void AIGListenerGreyboxDirector::PlayNightOpeningSettle()
{
	// 밤1의 천장 노크처럼, 포획 암전이 화면을 쥔 동안에는 밤을 열지 않는다.
	if (!NightPhase || !NightPhase->IsHourActive()
		|| (NightLoop && NightLoop->IsCaptureResetInFlight()))
	{
		return;
	}
	// 밤3은 옥상 철문이, 밤4는 5층 벽의 드릴이 연다. 대답을 받은 뒤의 되풀이
	// 밤3은 복도에 선 위층 사람이 열고, 벽이 열린 밤4는 공동 앞의 침묵이 연다.
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const int32 NightIndex = Narrative ? Narrative->GetNightIndex() : 0;
	if (NightIndex == 3)
	{
		if (!Narrative->HasTruth(EIGMissingFloorTruth::WaitingForAnAnswer))
		{
			PlayNightThreeRoofGate();
		}
		return;
	}
	if (NightIndex == 4)
	{
		if (!Narrative->IsNightFourWallOpened())
		{
			PlayNightFourMokDrill();
		}
		return;
	}
	// 플레이어 기준이 아니라 403호 천장의 정해진 자리다. 걸어가 볼 수 있는
	// 소리라야 장소가 된다.
	const FVector Bed = NightLoop && NightLoop->HasWakeTransform()
		? NightLoop->GetWakeTransform().GetLocation()
		: (Player.IsValid() ? Player->GetActorLocation() : GetActorLocation());
	const FVector Above = Bed + FVector(40.0f, 0.0f, 300.0f);
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateSettleTimberCreak(this),
		Above,
		0.62f,
		1.0f,
		160.0f,
		1400.0f,
		EIGAudioBus::World);
	AIGHorrorHUD::PushBackgroundAudioCaptionAt(
		this,
		NSLOCTEXT("IGMissingFloor", "NightOpeningCreak", "나무 삐걱거리는 소리"),
		2.2f,
		Above);
}

void AIGListenerGreyboxDirector::PlayNightThreeRoofGate()
{
	// 밤3의 목적지를 소리가 먼저 가리킨다. 계단 끝의 옥상 철문. 바람이 부풀고
	// 문짝이 틀 안에서 덜컹인다. 위층 사람의 소리가 아니라 바람이라 박자가 없다 —
	// P4를 앞둔 귀가 노크로 세지 않는다. 겁주는 자리가 아니라 몸은 건드리지 않는다.
	const FVector Gate = IGListenerGreybox::NightThreeRoofGate;
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateRoofDoorGust(this),
		Gate,
		0.7f,
		1.0f,
		300.0f,
		2000.0f,
		EIGAudioBus::World);
	GetWorldTimerManager().SetTimer(
		NightOpeningFollowTimer,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			// 그새 붙잡혔으면 덜컹을 버린다. 포획의 노크 둘 위로 쇳소리가 얹힌다.
			if (!NightPhase || !NightPhase->IsHourActive()
				|| (NightLoop && NightLoop->IsCaptureResetInFlight()))
			{
				return;
			}
			const FVector RattleAt = IGListenerGreybox::NightThreeRoofGate;
			// 열려 있는 문은 덜컹이지 않는다. 바람만 계단으로 내려온다.
			const AIGSwingDoor* StairGate = NightThree ? NightThree->GetStairGate() : nullptr;
			if (StairGate && StairGate->IsOpen())
			{
				AIGHorrorHUD::PushAudioCaptionAt(
					this,
					NSLOCTEXT("IGMissingFloor", "NightThreeRoofWindCaption", "옥상 문틈으로 바람 드는 소리"),
					2.4f,
					RattleAt);
				return;
			}
			IGAudio::SpawnOneShotAt(
				this,
				UIGToneSequenceSoundWave::CreateLockedRattle(this),
				RattleAt,
				0.55f,
				0.92f,
				300.0f,
				2000.0f,
				EIGAudioBus::World);
			AIGHorrorHUD::PushAudioCaptionAt(
				this,
				NSLOCTEXT("IGMissingFloor", "NightThreeRoofGateCaption", "바람에 옥상 철문 덜컹거리는 소리"),
				2.4f,
				RattleAt);
		}),
		IGListenerGreybox::NightThreeRoofRattleSeconds,
		false);
}

void AIGListenerGreyboxDirector::PlayNightFourMokDrill()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!NightPhase || !NightPhase->IsHourActive() || !Narrative
		|| Narrative->GetNightIndex() != 4 || Narrative->IsNightFourWallOpened())
	{
		return;
	}
	// 04:30, 건물이 잠기자마자 목한수가 먼저 벽을 덮는다(§1). 밤1 옥상에서 다섯 번
	// 돌다 멈추던 그 드릴이 이번엔 5층 벽에서 돈다. 자막도 밤1과 글자까지 같아서
	// 같은 소리라는 걸 귀와 눈이 함께 알아본다. 위층 사람을 5층으로 끌어올리면 안 되니
	// 소음으로는 알리지 않는다. 밤1 드릴과 같다.
	const FVector Wall = AIGMissingFloorNightFourDirector::GetWallBreakLocation();
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateCordlessDriverRun(this),
		Wall,
		0.85f,
		0.97f,
		500.0f,
		4200.0f,
		EIGAudioBus::World);
	AIGHorrorHUD::PushAudioCaptionAt(
		this,
		NSLOCTEXT("IGMissingFloor", "NightFourDriverCaption", "전동 드릴이 다섯 번 돌다 멈추는 소리"),
		3.0f,
		Wall);
	// 드릴이 멎으면 사람이 벽 앞을 떠난다. 곧장 5층으로 올라간 플레이어가 빈
	// 별채를 보고 헛것을 들었다고 여기지 않게, 떠나는 소리까지 낸다.
	NightOpeningStep = 0;
	GetWorldTimerManager().SetTimer(
		NightOpeningFollowTimer,
		this,
		&AIGListenerGreyboxDirector::PlayNightFourMokLeaving,
		IGListenerGreybox::MokStepSpacingSeconds,
		true,
		IGListenerGreybox::MokLeavesAfterDrillSeconds);
	// 한 판에 한 번. 되풀이된 밤4에는 소리만 남는다. 「일곱 시」는 요구서를 본
	// 회차만 안다. 안 읽고 잠든 회차에도 소리만 남는다.
	if (!Narrative->HasBeatPlayed(IGListenerGreybox::NightFourDrillBeat)
		&& IGListenerGreybox::KnowsEvictionDeadline(*Narrative))
	{
		GetWorldTimerManager().SetTimer(
			NightOpeningThoughtTimer,
			FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				// 포획 암전이 덮었으면 버린다. 정신이 들자마자 드릴 이야기를 하게
				// 된다. 비트를 찍지 않으니 다음에 밤4가 열릴 때 다시 온다.
				UIGMissingFloorNarrativeSubsystem* Story = GetNarrative();
				if (!NightPhase || !NightPhase->IsHourActive() || !Story
					|| (NightLoop && NightLoop->IsCaptureResetInFlight())
					|| !IGListenerGreybox::KnowsEvictionDeadline(*Story)
					|| !Story->MarkBeatPlayed(IGListenerGreybox::NightFourDrillBeat))
				{
					return;
				}
				// 요구서의 「내일 07:00」과 지금 시각만 말한다. 누가 무엇을 하는지는
				// 방금 들은 소리가 말했다.
				AIGHorrorHUD::PushThought(
					this,
					NSLOCTEXT(
						"IGMissingFloor",
						"NightFourDrillThought",
						"일곱 시라더니, 지금 네 시 반인데."),
					3.4f);
			}),
			IGListenerGreybox::NightFourDrillThoughtSeconds,
			false);
	}
}

void AIGListenerGreyboxDirector::PlayNightFourMokLeaving()
{
	// 새벽이 왔거나 포획 암전이 덮었으면 남은 걸음과 철문을 버린다. 붙잡힌 순간의
	// 노크 둘 위로 발소리가 얹히면 누구의 소리인지 흐려진다.
	if (!NightPhase || !NightPhase->IsHourActive()
		|| (NightLoop && NightLoop->IsCaptureResetInFlight()))
	{
		GetWorldTimerManager().ClearTimer(NightOpeningFollowTimer);
		return;
	}
	const int32 Step = NightOpeningStep++;
	if (Step < IGListenerGreybox::MokStepCount)
	{
		// 구두가 석고 부스러기를 밟으며 철문 쪽으로 간다. 걸음마다 작아진다.
		const FVector StepAt = FMath::Lerp(
			IGListenerGreybox::MokStepsFrom,
			IGListenerGreybox::MokStepsTo,
			(Step + 1) / static_cast<float>(IGListenerGreybox::MokStepCount));
		IGAudio::SpawnOneShotAt(
			this,
			UIGToneSequenceSoundWave::CreateSurfaceFootstep(
				this,
				EIGFootstepSurface::GypsumDebris,
				0.92f,
				0.6f - 0.1f * Step),
			StepAt,
			0.55f - 0.08f * Step,
			1.0f,
			200.0f,
			1800.0f,
			EIGAudioBus::World);
		if (Step == 0)
		{
			AIGHorrorHUD::PushAudioCaptionAt(
				this,
				NSLOCTEXT("IGMissingFloor", "NightFourMokStepsCaption", "멀어지는 발소리"),
				2.2f,
				StepAt);
		}
		return;
	}
	GetWorldTimerManager().ClearTimer(NightOpeningFollowTimer);
	// 5층 철문이 닫힌다. 열어 둔 문이면 닫히는 소리를 내지 않는다.
	const AIGSwingDoor* AnnexGate = NightThree ? NightThree->GetAnnexGate() : nullptr;
	if (AnnexGate && AnnexGate->IsOpen())
	{
		return;
	}
	IGAudio::SpawnOneShotAt(
		this,
		IGAudio::SampleOr(
			TEXT("Door_Steel_Close"),
			[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreateDoorThud(this); }),
		IGListenerGreybox::MokAnnexDoor,
		0.45f,
		0.9f,
		200.0f,
		2000.0f,
		EIGAudioBus::World);
	AIGHorrorHUD::PushAudioCaptionAt(
		this,
		NSLOCTEXT("IGMissingFloor", "NightFourAnnexDoorCaption", "5층 철문 닫히는 소리"),
		1.8f,
		IGListenerGreybox::MokAnnexDoor);
}

void AIGListenerGreyboxDirector::HandleSealedEntranceTried(AIGSwingDoor* Door)
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!NightPhase || !NightPhase->IsHourActive() || !Narrative
		|| Narrative->HasBeatPlayed(IGListenerGreybox::NoSignalBeat)
		|| GetWorldTimerManager().IsTimerActive(NoSignalTimer))
	{
		return;
	}
	// 밤2에는 폰이 403호 현관 바닥에서 녹음 중이다. 손에 없는 폰은 걸 수 없다.
	if (PuzzleTwo && PuzzleTwo->IsPhoneInUse())
	{
		return;
	}
	// 밀리다 서는 문 앞에서 폰을 꺼낸다(§1 규칙 1, §8 1-2). 한 판에 한 번.
	// 독백을 읽을 틈을 두고 통화 실패음이 먼저, 「폰도 안 터진다.」가 뒤에 온다.
	if (bProbeRequested)
	{
		PlayNoSignal();
		return;
	}
	GetWorldTimerManager().SetTimer(
		NoSignalTimer,
		this,
		&AIGListenerGreyboxDirector::PlayNoSignal,
		IGListenerGreybox::NoSignalDelaySeconds,
		false);
}

void AIGListenerGreyboxDirector::PlayNoSignal()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const AIGPlayerCharacter* PlayerCharacter = Player.Get();
	if (!NightPhase || !NightPhase->IsHourActive() || !Narrative || !PlayerCharacter
		|| !Narrative->MarkBeatPlayed(IGListenerGreybox::NoSignalBeat))
	{
		return;
	}
	// 손에 든 폰의 소리다. 문을 흔들 때 이미 소음으로 알렸으니 더 알리지 않는다.
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateCallFailTone(this),
		PlayerCharacter->GetActorLocation(),
		0.5f,
		1.0f,
		60.0f,
		400.0f,
		EIGAudioBus::Player);
	AIGHorrorHUD::PushAudioCaption(
		this,
		NSLOCTEXT("IGMissingFloor", "NoSignalCaption", "[휴대폰 통화 실패음]"),
		2.2f);
	AIGHorrorHUD::PushThought(
		this,
		NSLOCTEXT("IGMissingFloor", "NoSignalThought", "폰도 안 터지네."),
		2.6f);
}

void AIGListenerGreyboxDirector::PollHwangPeek()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || (NightPhase && NightPhase->IsHourActive())
		|| Narrative->HasBeatPlayed(IGListenerGreybox::HwangPeekBeat))
	{
		GetWorldTimerManager().ClearTimer(HwangPeekTimer);
		return;
	}
	const AIGPlayerCharacter* PlayerCharacter = Player.Get();
	const APlayerController* Controller = PlayerCharacter
		? Cast<APlayerController>(PlayerCharacter->GetController())
		: nullptr;
	if (!Controller || AIGReadableNote::GetOpenNote() != nullptr)
	{
		return;
	}
	// 4층 복도에서 문을 지나쳐 등진 채일 때만. 보고 있으면 문짝이 안 움직이는 게
	// 보인다.
	const FVector At = PlayerCharacter->GetActorLocation();
	const FVector Door = IGListenerGreybox::HwangPeekDoor;
	if (At.Z < IGListenerGreybox::FourthFloorZ + 50.0f
		|| At.Z > IGListenerGreybox::FourthFloorZ + 200.0f
		|| At.Y > Door.Y - 10.0f)
	{
		return;
	}
	const float Distance = FVector::Dist2D(At, Door);
	if (Distance < IGListenerGreybox::HwangPeekMinDistance
		|| Distance > IGListenerGreybox::HwangPeekMaxDistance
		|| IsFacingHwangDoor())
	{
		return;
	}
	// 다른 말이 떠 있으면 기다린다. 겹치면 누가 한 말인지 흐려진다.
	const AIGHorrorHUD* Hud = Cast<AIGHorrorHUD>(Controller->GetHUD());
	if (Hud && !Hud->IsDialogueLaneIdle())
	{
		return;
	}
	if (!Narrative->MarkBeatPlayed(IGListenerGreybox::HwangPeekBeat))
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(HwangPeekTimer);
	PlayHwangPeek();
}

void AIGListenerGreyboxDirector::PlayHwangPeek()
{
	// 걸쇠가 돌고 철문이 한 뼘 열린다. 밤새 복도에서 난 소리를 다 들은 사람이
	// 있다는 첫 기척이다. 놀래는 자리가 아니라 스트레스는 건드리지 않는다.
	const FVector Door = IGListenerGreybox::HwangPeekDoor;
	IGAudio::SpawnOneShotAt(
		this,
		IGAudio::SampleOr(
			TEXT("Lock_Open"),
			[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreateSwitchClick(this, false); }),
		Door,
		0.3f,
		1.05f,
		90.0f,
		1100.0f,
		EIGAudioBus::World);
	IGAudio::SpawnOneShotAt(
		this,
		IGAudio::SampleOr(
			TEXT("Door_Steel_Open"),
			[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreateDoorCreak(this, false); }),
		Door,
		0.32f,
		0.92f,
		90.0f,
		1100.0f,
		EIGAudioBus::World);
	AIGHorrorHUD::PushAudioCaptionAt(
		this,
		NSLOCTEXT("IGMissingFloor", "Hwang401PeekCaption", "401호 문 살짝 열리는 소리"),
		2.2f,
		Door);
	// 소리와 자막을 들으면 돌아보는 게 보통이다. 문짝은 씬에 박힌 채라 그 뒤는
	// 시선을 보며 잇는다(TickHwangPeekScene).
	const UWorld* World = GetWorld();
	HwangPeekStartedAt = World ? World->GetTimeSeconds() : 0.0;
	bHwangPeekLineShown = false;
	GetWorldTimerManager().SetTimer(
		HwangPeekSceneTimer,
		this,
		&AIGListenerGreyboxDirector::TickHwangPeekScene,
		IGListenerGreybox::HwangPeekScenePollSeconds,
		true);
}

void AIGListenerGreyboxDirector::TickHwangPeekScene()
{
	const UWorld* World = GetWorld();
	if (!World || (NightPhase && NightPhase->IsHourActive()))
	{
		GetWorldTimerManager().ClearTimer(HwangPeekSceneTimer);
		return;
	}
	const double Elapsed = World->GetTimeSeconds() - HwangPeekStartedAt;
	// 문 쪽으로 고개가 돌았다. 문틈의 사람이 그걸 보고 문을 당긴다. 할 말은
	// 닫으면서 한다 — 밤새 누가 듣고 있었다는 것은 남아야 한다. 열리는 소리가
	// 다 나기 전에는 닫지 않는다. 겹치면 연 소리인지 닫은 소리인지 흐려진다.
	const bool bTurnedToDoor = Elapsed >= IGListenerGreybox::HwangPeekMinOpenSeconds
		&& IsFacingHwangDoor();
	if (!bHwangPeekLineShown
		&& (bTurnedToDoor || Elapsed >= IGListenerGreybox::HwangPeekLineSeconds))
	{
		bHwangPeekLineShown = true;
		// 한 뼘 열린 문틈으로 하는 말이라 문짝이 가리지 않는다.
		IGVoice::Say(
			this,
			NSLOCTEXT("IGMissingFloor", "HwangSpeaker", "황순금"),
			NSLOCTEXT("IGMissingFloor", "Hwang401Peek", "새벽에 나와 있었죠? 들어가서 눈 좀 붙여요."),
			FIGDialogueScope(),
			[]() { return IGListenerGreybox::Hwang401VoiceLocation; });
	}
	if (!bTurnedToDoor && Elapsed < IGListenerGreybox::HwangPeekCloseSeconds)
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(HwangPeekSceneTimer);
	IGAudio::SpawnOneShotAt(
		this,
		IGAudio::SampleOr(
			TEXT("Door_Steel_Close"),
			[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreateDoorThud(this); }),
		IGListenerGreybox::HwangPeekDoor,
		0.26f,
		0.95f,
		90.0f,
		1100.0f,
		EIGAudioBus::World);
}

bool AIGListenerGreyboxDirector::IsFacingHwangDoor() const
{
	const AIGPlayerCharacter* PlayerCharacter = Player.Get();
	const APlayerController* Controller = PlayerCharacter
		? Cast<APlayerController>(PlayerCharacter->GetController())
		: nullptr;
	if (!Controller)
	{
		return false;
	}
	FVector ViewLocation = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector ToDoor = (IGListenerGreybox::HwangPeekDoor - ViewLocation).GetSafeNormal2D();
	return FVector::DotProduct(ViewRotation.Vector().GetSafeNormal2D(), ToDoor)
		>= IGListenerGreybox::HwangPeekFacingDot;
}

FText AIGListenerGreyboxDirector::GetHwangDoorLine() const
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative)
	{
		return NSLOCTEXT(
			"IGMissingFloor",
			"Hwang401Greeting",
			"403호 새로 온 아가씨죠? 밤엔 문 좀 살살 닫아 줘요. 여기 소리가 잘 울려서.");
	}
	// §7 난이도 보정의 낮 1단계. 퍼즐마다 한 줄씩, 답이 아니라 어디를 볼지만.
	// 가장 앞선 상태부터 본다 — 뒤의 밤에 앞의 밤 힌트를 되풀이하지 않도록.
	const int32 NightIndex = Narrative->GetNightIndex();
	const bool bAlive = Narrative->HasTruth(EIGMissingFloorTruth::WasStillAlive);
	const bool bInWall = Narrative->HasTruth(EIGMissingFloorTruth::SomeoneInTheWall);
	const bool bAnswered = Narrative->HasTruth(EIGMissingFloorTruth::WaitingForAnAnswer);
	// T7은 P2를 푸는 순간 같이 서고(PuzzleTwo::HandleTruthConfirmed), 밤3은 P2
	// 없이 오지 않는다. 그래서 대답(T9)을 들었는데 T7이 없는 낮은 없다.
	if (bAnswered && !Narrative->IsNightFourWallOpened())
	{
		// 절차는 모른다. 30년 산 사람이 몸으로 아는 것만 말한다.
		return NSLOCTEXT(
			"IGMissingFloor",
			"Hwang401HintP5",
			"물탱크 청소할 때는 배관이 꽤 시끄러워요. 그때처럼 물을 틀어 놔 봐요. 누가 뭐라 하면 내가 얘기할게요.");
	}
	if (bInWall && !bAnswered)
	{
		// 7월 29일, 유담이 벽에 대답한 날(§2). 일지의 같은 날과 같은 이야기다.
		return NSLOCTEXT(
			"IGMissingFloor",
			"Hwang401HintP4",
			"벽이 하도 울길래 나도 똑같이 두드려 줬어요. 그랬더니 그날 밤은 조용하더라고요.");
	}
	if (!bInWall && NightIndex >= 2
		&& Narrative->IsPuzzleSolved(FName(TEXT("P2"))))
	{
		return NSLOCTEXT(
			"IGMissingFloor",
			"Hwang401HintP3",
			"옥상 열쇠는 관리인이 늘 책상 위에 두던데. 못 들어가게 하면 나한테 말해요.");
	}
	if (bAlive)
	{
		// 위의 갈래가 T7 뒤의 낮을 다 가져간다. 여기는 벽이 열린 뒤에만 닿는다.
		return NSLOCTEXT(
			"IGMissingFloor",
			"Hwang401AfterT7",
			"그날도 들었어요. 사람이 없다는데, 난 분명히 들었다니까요.");
	}
	// 밤1을 채운 다음 낮(NightIndex 1)부터 관리실 대장을 가리킨다. P3·P5 힌트가
	// 다음 밤을 앞서 가리키는데 P2만 한 칸 늦어서, 밤2를 한 번 실패한 뒤에야
	// 관리실로 갈 이유가 생겼다. 관리실은 낮에 잠겨 있으니 밤의 일이 된다.
	// 위층에 누가 살았다는 것(T1)만 알고 밤을 못 채워 밤1이 되풀이되는 낮에는 아직 계량기함을 가리킨다.
	const bool bNightOneDone = Narrative->HasBeatPlayed(AIGNightPhaseDirector::GoalBeatId(1));
	if (NightIndex >= 2 || (NightIndex == 1 && bNightOneDone))
	{
		return NSLOCTEXT(
			"IGMissingFloor",
			"Hwang401HintP2",
			"몇 번을 전화했는데 맨날 배관 소리래요. 장부에 적기는 했나 좀 봐 줘요.");
	}
	if (NightIndex == 1 && !bNightOneDone)
	{
		return NSLOCTEXT(
			"IGMissingFloor",
			"Hwang401HintP1",
			"전기 나갔으면 1층 계량기함 봐요. 검침표도 거기 붙어 있어요.");
	}
	return NSLOCTEXT(
		"IGMissingFloor",
		"Hwang401Greeting",
		"403호 새로 온 아가씨죠? 밤엔 문 좀 살살 닫아 줘요. 여기 소리가 잘 울려서.");
}

void AIGListenerGreyboxDirector::HandleUnit401Knocked(
	AIGMissingFloorEvidence* Evidence)
{
	// 401호 철문을 손등으로 가볍게 두 번. 유담은 문 너머로 답한다 — 퍼즐이
	// 기대는 낮의 힌트 창구다(§7 난이도 보정). 석고벽의 「대답 둘」(0.42초)은
	// 벽 속의 서명음이라 여기서 쓰지 않는다. 문에서 먼저 배우면 닳는다.
	const FVector DoorAt = Evidence ? Evidence->GetActorLocation() : GetActorLocation();
	const uint32 KnockSeed = static_cast<uint32>(GetWorld()->GetTimeSeconds() * 977.0f);
	auto KnockOnce = [this, DoorAt](const uint32 Seed, const float Volume, const float Pitch)
	{
		IGAudio::SpawnOneShotAt(
			this,
			IGAudio::SampleVariantOr(TEXT("Knock_Steel"), 3, Seed, [this]() -> USoundBase*
			{
				return UIGToneSequenceSoundWave::CreateWallKnockSingle(this, 0.0f);
			}),
			DoorAt,
			Volume,
			Pitch,
			120.0f,
			1000.0f,
			EIGAudioBus::Player);
	};
	KnockOnce(KnockSeed, 0.55f, 1.0f);
	if (!IsScriptedRun())
	{
		GetWorldTimerManager().SetTimer(
			Unit401KnockTimer,
			FTimerDelegate::CreateWeakLambda(this, [KnockOnce, KnockSeed]()
			{
				KnockOnce(KnockSeed + 1u, 0.5f, 0.97f);
			}),
			0.24f,
			false);
	}
	// 문 안의 라디오가 멎고, 대답이 다 끝나면 다시 켜진다.
	if (Unit401PrayerLoop && Unit401PrayerLoop->IsPlaying())
	{
		GetWorldTimerManager().ClearTimer(Unit401RadioFadeTimer);
		FadeUnit401Prayer(0.0f, 0.8f);
		AIGHorrorHUD::PushAudioCaptionAt(
			this,
			NSLOCTEXT("IGMissingFloor", "Arrival401PrayerStops", "안에서 들리던 불경 소리가 멈춘다"),
			2.2f,
			IGListenerGreybox::Unit401PrayerLocation);
		GetWorldTimerManager().SetTimer(
			Unit401PrayerReturnTimer,
			FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				const APlayerController* Controller =
					GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
				const AIGHorrorHUD* Hud =
					Controller ? Cast<AIGHorrorHUD>(Controller->GetHUD()) : nullptr;
				// 신고 뒤의 대화가 줄이 비기를 기다리는 중이면 그 대화가 먼저다.
				if ((Hud && !Hud->IsDialogueLaneIdle())
					|| GetWorldTimerManager().IsTimerActive(HwangPermissionTimer))
				{
					return;
				}
				// 자기 타이머를 지우는 순간 이 람다가 해제된다. 지우기를 맨 끝에 둔다.
				FadeUnit401Prayer(GetUnit401PrayerRestLevel(), 3.0f);
				GetWorldTimerManager().ClearTimer(Unit401PrayerReturnTimer);
			}),
			0.5f,
			true,
			2.5f);
	}

	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const FText Speaker =
		NSLOCTEXT("IGMissingFloor", "HwangSpeaker", "황순금");
	// 힌트 창구이기 전에 7월 29일에 벽에 대답한 사람이다(§3.5). 한 번씩만 오는
	// 대화 둘을 평소 줄 앞에 세운다. 대사 큐는 차례로 띄우지만 자막 배율이 크면
	// 네 번째 줄은 줄을 서다 버려진다. 한 번에 세 줄을 넘기지 않는다.
	const bool bAnswered = Narrative
		&& Narrative->HasTruth(EIGMissingFloorTruth::WaitingForAnAnswer);
	if (bAnswered
		&& !Narrative->IsNightFourWallOpened()
		&& Narrative->WasFirstReportMade()
		&& !Narrative->HasBeatPlayed(IGListenerGreybox::HwangPermissionBeat))
	{
		// §8 밤4 낮. 신고를 마친 유담이 벽의 대답을 전한다(TryPlayHwangPermission).
		// 새벽 독백이나 신고 문자가 떠 있으면 문 앞에서 줄이 비기를 기다린다.
		// 그동안 라디오는 멎은 채다.
		if (!TryPlayHwangPermission())
		{
			const double AskedAt = GetWorld()->GetTimeSeconds();
			GetWorldTimerManager().SetTimer(
				HwangPermissionTimer,
				FTimerDelegate::CreateWeakLambda(this, [this, DoorAt, AskedAt]()
				{
					const UWorld* World = GetWorld();
					const UIGMissingFloorNarrativeSubsystem* Story = GetNarrative();
					const AIGPlayerCharacter* Knocker = Player.Get();
					// 밤이 됐거나, 문 앞을 떠났거나, 너무 오래 걸리면 접는다. 비트를
					// 찍지 않았으니 다음 노크가 다시 받는다.
					if (!World || !Story || !Knocker
						|| (NightPhase && NightPhase->IsHourActive())
						|| Story->HasBeatPlayed(IGListenerGreybox::HwangPermissionBeat)
						|| World->GetTimeSeconds() - AskedAt
							> IGListenerGreybox::HwangPermissionMaxWaitSeconds
						|| FVector::Dist2D(Knocker->GetActorLocation(), DoorAt)
							> IGListenerGreybox::HwangPermissionReach
						|| FMath::Abs(Knocker->GetActorLocation().Z - DoorAt.Z) > 150.0f)
					{
						GetWorldTimerManager().ClearTimer(HwangPermissionTimer);
						return;
					}
					TryPlayHwangPermission();
				}),
				IGListenerGreybox::HwangPermissionPollSeconds,
				true);
		}
	}
	else
	{
		// 일지가 문에 걸린 뒤 처음 두드리면 자기가 적은 것부터 말한다.
		const AIGReadableNote* Journal = NightThree ? NightThree->GetJournalNote() : nullptr;
		bool bJournalLine = false;
		if (Narrative && !bAnswered
			&& Narrative->HasTruth(EIGMissingFloorTruth::WasStillAlive)
			&& Journal && !Journal->IsHidden()
			&& Narrative->MarkBeatPlayed(FName(TEXT("Day.Hwang.Journal"))))
		{
			bJournalLine = true;
			IGListenerGreybox::SayThroughUnit401Door(
				this,
				Speaker,
				NSLOCTEXT(
					"IGMissingFloor",
					"Hwang401JournalGiven",
					"문에 걸어 둔 거 읽어 봐요. 사람이 없다는데, 난 분명히 들었다니까요."));
		}
		// 둘째 낮에 처음 두드리면 이삿날 이야기부터 한다(§2.3 둘째 낮). 일지 이야기가 먼저 나온
		// 노크에서는 미룬다 — 세 줄을 넘기면 마지막 줄이 버려진다.
		if (!bJournalLine && Narrative && Narrative->GetNightIndex() == 2
			&& Narrative->MarkBeatPlayed(IGListenerGreybox::HwangSonDayBeat))
		{
			IGListenerGreybox::SayThroughUnit401Door(
				this,
				Speaker,
				NSLOCTEXT("IGMissingFloor", "Hwang401SonDay", "이삿짐 들어오던 날, 그날이 손 있는 날이었어요."));
			IGListenerGreybox::SayThroughUnit401Door(
				this,
				Speaker,
				NSLOCTEXT("IGMissingFloor", "Hwang401DontOpen", "문 두드린다고 다 열어 주는 거 아니에요."));
		}
		IGListenerGreybox::SayThroughUnit401Door(this, Speaker, GetHwangDoorLine());
		// 첫째 밤 옥상 드릴의 까닭(§3.3). 403호에 새 사람이 들면 관리인은 첫 새벽에 올라가
		// 이음매를 한 번 더 조인다. 30년 산 401호는 그걸 안다. 둘째 낮, 드릴을 들은 판에 한 번.
		if (Narrative && Narrative->GetNightIndex() == 1
			&& Narrative->HasBeatPlayed(FName(TEXT("Night1.RoofDriver")))
			&& Narrative->MarkBeatPlayed(IGListenerGreybox::HwangDrillBeat))
		{
			IGListenerGreybox::SayThroughUnit401Door(
				this,
				Speaker,
				NSLOCTEXT(
					"IGMissingFloor",
					"Hwang401Drill",
					"새벽에 옥상에서 드릴 소리 났죠? 403호에 새 사람 들 때마다 그 양반이 그래요. 첫날 새벽엔 꼭 올라가요."));
			// 두 줄이 읽힐 무렵 떠올린다. 그 사이 잠들어 밤이 왔으면 떠올리지 않는다.
			TFunction<bool()> SameScene = AIGHorrorHUD::MakeSceneGuard(this);
			FTimerHandle DrillThoughtTimer;
			GetWorldTimerManager().SetTimer(
				DrillThoughtTimer,
				FTimerDelegate::CreateWeakLambda(this, [this, SameScene]()
				{
					if (!SameScene())
					{
						return;
					}
					AIGHorrorHUD::PushThought(
						this,
						NSLOCTEXT("IGMissingFloor", "YudamHwangDrillThought", "새 사람이 들 때마다? 뭘 막으러 올라가나?"),
						3.2f);
				}),
				9.0f,
				false);
		}
		// 입주 저녁의 인사 뒤에 한 번. 첫째 밤 계단 센서등이 꺼질 때 이 말이 떠오른다.
		if (Narrative && Narrative->GetNightIndex() <= 0
			&& Narrative->MarkBeatPlayed(IGListenerGreybox::HwangWarningBeat))
		{
			IGListenerGreybox::SayThroughUnit401Door(
				this,
				Speaker,
				NSLOCTEXT("IGMissingFloor", "Hwang401DarkWarning", "새벽에 깜깜한 데서 뭐가 보이거든 쳐다보지 말아요."));
		}
		if (Narrative && Narrative->GetNightIndex() >= 1
			&& Narrative->GetNightIndex() <= 3)
		{
			Narrative->MarkBeatPlayed(AIGNightPhaseDirector::DayConversationBeatId(
				Narrative->GetNightIndex()));
		}
	}

	if (bProductionMode && Narrative && Narrative->GetNightIndex() == 0
		&& Narrative->MarkBeatPlayed(FName(TEXT("Arrival.Unit401"))))
	{
		RequestArrivalAutosave();
		UpdateArrivalSequence();
	}
}

bool AIGListenerGreyboxDirector::TryPlayHwangPermission()
{
	// 112 문자가 먼저 나가고 나서다. 신고를 마친 유담이 전하는 말이라 새벽에
	// 곧장 두드려도 신고 문자보다 앞서지 않는다. 다른 말이 떠 있으면 세 줄을
	// 그 뒤에 세우지 않는다 — 셋째 줄이 기다리다 버려지면 비트만 남는다.
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative
		|| !Narrative->HasBeatPlayed(IGListenerGreybox::ReportSentBeat)
		|| IGListenerGreybox::IsDialogueLaneBusy(GetWorld())
		|| !Narrative->MarkBeatPlayed(IGListenerGreybox::HwangPermissionBeat))
	{
		return false;
	}
	GetWorldTimerManager().ClearTimer(HwangPermissionTimer);
	Narrative->MarkBeatPlayed(AIGNightPhaseDirector::DayConversationBeatId(
		Narrative->GetNightIndex()));
	const FText Speaker =
		NSLOCTEXT("IGMissingFloor", "HwangSpeaker", "황순금");
	// 오빠라는 말을 처음 들었을 때는 그 일에만 답한다.
	// 물탱크를 쓰자는 제안과 허락은 다음 노크의 P5 힌트에서 한다.
	IGVoice::Say(
		this,
		NSLOCTEXT("IGMissingFloor", "YudamCounterSpeaker", "백유담"),
		NSLOCTEXT(
			"IGMissingFloor",
			"YudamToHwangAnswer",
			"벽 안에서 대답이 왔어요. 둘, 쉬고, 하나. 오빠가 문 두드리던 박자예요."),
		FIGDialogueScope(),
		nullptr,
		IGVoice::ESource::Self);
	IGListenerGreybox::SayThroughUnit401Door(
		this,
		Speaker,
		NSLOCTEXT("IGMissingFloor", "Hwang401IsItYourBrother", "아이고… 그 사람이 오빠였어요?"));
	IGListenerGreybox::SayThroughUnit401Door(
		this,
		Speaker,
		NSLOCTEXT("IGMissingFloor", "Hwang401Permission", "꺼내 줘요. 거기 혼자 두지 말고."));
	return true;
}

void AIGListenerGreyboxDirector::RefreshTablePhone()
{
	AIGReadableNote* Listing = UsedListingNote.Get();
	if (!Listing)
	{
		return;
	}
	// 유담의 폰은 한 대다. 밤2의 현관 바닥이나 재생하는 손에 있을 때, 그 시간
	// 내내(머리맡의 알람, 공동현관에서 꺼내 드는 폰), 밤4 벽 앞에서 녹음을 켜
	// 둔 동안에는 탁자에 없다. 녹음은 그 시간 안에서만 켜지고 꺼지므로 시간
	// 경계에서 다시 보면 된다.
	const UWorld* World = GetWorld();
	const UIGRecordingSubsystem* Recording = World
		? World->GetSubsystem<UIGRecordingSubsystem>()
		: nullptr;
	const bool bAway = (PuzzleTwo && PuzzleTwo->IsPhoneInUse())
		|| (NightPhase && NightPhase->IsHourActive())
		|| (Recording && Recording->IsRecording());
	Listing->SetActorHiddenInGame(bAway);
	Listing->SetActorEnableCollision(!bAway);
	Listing->SetInteractionEnabled(!bAway);
	RefreshPhonePosts();
}

void AIGListenerGreyboxDirector::PollNightFourWallCover()
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !NightPhase || !NightPhase->IsHourActive()
		|| Narrative->GetNightIndex() != 4
		|| Narrative->IsNightFourMaskRunning()
		|| Narrative->IsNightFourWallOpened())
	{
		GetWorldTimerManager().ClearTimer(NightFourWallCoverTimer);
		return;
	}
	const AIGPlayerCharacter* PlayerCharacter = Player.Get();
	if (!PlayerCharacter)
	{
		return;
	}
	// 5층 벽 칸 앞. 아래층에서 같은 X·Y를 지나가도 걸리지 않게 높이도 본다.
	const FVector FromWall = PlayerCharacter->GetActorLocation()
		- AIGMissingFloorNightFourDirector::GetWallBreakLocation();
	if (FromWall.Size2D() >= 230.0f || FMath::Abs(FromWall.Z) >= 150.0f)
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(NightFourWallCoverTimer);
	AIGHorrorHUD::PushThought(
		this,
		NSLOCTEXT(
			"IGMissingFloor",
			"NightFourWallNeedsCover",
			"지금 치면 금방 들키겠어."),
		3.5f);
}

void AIGListenerGreyboxDirector::SpawnJeongwooTalk(UStaticMesh* CubeMesh)
{
	UWorld* World = GetWorld();
	if (!World || !CubeMesh || JeongwooTalk)
	{
		return;
	}
	FActorSpawnParameters Parameters;
	Parameters.Name = TEXT("MissingFloorJeongwooTalk");
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	JeongwooTalk = World->SpawnActor<AIGMissingFloorEvidence>(
		AIGMissingFloorEvidence::StaticClass(), FTransform::Identity, Parameters);
	if (!JeongwooTalk)
	{
		return;
	}
	// 앉은 기사의 몸통만 한 보이지 않는 상자. 그림은 오토바이 메시가 맡는다.
	JeongwooTalk->Configure(
		CubeMesh,
		nullptr,
		FVector(46.0f, 46.0f, 70.0f),
		NSLOCTEXT("IGMissingFloor", "RiderTalkPrompt", "말 걸기"),
		FText::GetEmpty(),
		EIGMissingFloorTruth::None,
		EIGMissingFloorSource::None,
		0.0f,
		0.06f,
		/*bPresentationVisible=*/false);
	// Configure가 루트를 Static으로 굳히는데, 이 상자는 낮마다 오토바이 자리로 옮긴다.
	// Static이면 옮기기가 거부돼 상자가 원점에 남고 오토바이 앞에서는 말을 걸 수 없다.
	JeongwooTalk->GetRootComponent()->SetMobility(EComponentMobility::Movable);
	JeongwooTalk->OnExamined.AddUObject(this, &AIGListenerGreyboxDirector::HandleJeongwooTalk);
	JeongwooTalk->SetActorEnableCollision(false);
	JeongwooTalk->SetInteractionEnabled(false);
}

void AIGListenerGreyboxDirector::RefreshJeongwoo()
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const AIGPrologueWorldScene* Scene = WorldScene.Get();
	AIGNeighborhoodLifeDirector* Neighborhood = Scene ? Scene->GetNeighborhoodLifeDirector() : nullptr;
	const int32 Night = Narrative ? Narrative->GetNightIndex() : 0;
	// 첫째·둘째 낮. 새벽 배달을 하는 정우가 이날은 낮 콜을 기다리며 오토바이에 앉아 있다.
	const bool bWaiting = Narrative && (Night == 1 || Night == 2) && !Narrative->IsHourSealed()
		&& !(NightPhase && NightPhase->IsHourActive());
	if (Neighborhood)
	{
		Neighborhood->SetParkedRiderPresent(bWaiting);
	}
	FVector ScooterAt = FVector::ZeroVector;
	const bool bSeated = bWaiting && Neighborhood && Neighborhood->GetSeatedRiderLocation(ScooterAt);
	if (AIGMissingFloorEvidence* Talk = JeongwooTalk.Get())
	{
		if (bSeated)
		{
			Talk->SetActorLocation(ScooterAt + FVector(0.0f, 0.0f, IGListenerGreybox::JeongwooChestHeight));
			Talk->SetInteractionPrompt(Narrative->HasBeatPlayed(IGListenerGreybox::JeongwooIntroBeat)
				? NSLOCTEXT("IGMissingFloor", "JeongwooTalkPrompt", "말 걸기")
				: NSLOCTEXT("IGMissingFloor", "RiderTalkPrompt", "말 걸기"));
		}
		Talk->SetActorEnableCollision(bSeated);
		Talk->SetInteractionEnabled(bSeated);
	}
	// 낮 동안에는 오토바이가 유담이 안 볼 때 바뀌므로 자주 다시 본다.
	if (!bWaiting)
	{
		GetWorldTimerManager().ClearTimer(JeongwooPollTimer);
	}
	else if (!GetWorldTimerManager().IsTimerActive(JeongwooPollTimer))
	{
		GetWorldTimerManager().SetTimer(
			JeongwooPollTimer,
			this,
			&AIGListenerGreyboxDirector::RefreshJeongwoo,
			IGListenerGreybox::JeongwooPollSeconds,
			true);
	}
}

void AIGListenerGreyboxDirector::HandleJeongwooTalk(AIGMissingFloorEvidence* Evidence)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const UWorld* World = GetWorld();
	if (!Narrative || !World || World->GetTimeSeconds() < JeongwooTalkReadyAt)
	{
		return;
	}
	JeongwooTalkReadyAt = World->GetTimeSeconds() + IGListenerGreybox::JeongwooTalkCooldownSeconds;
	const int32 Night = Narrative->GetNightIndex();
	// 말하던 중에 자리를 떴다가 다시 말을 걸면 끊긴 데부터 듣는다.
	if (AIGHorrorHUD::ResumeInterruptedTalk(this, IGListenerGreybox::JeongwooTalkContext))
	{
		RefreshJeongwoo();
		return;
	}
	const bool bKnown = Narrative->HasBeatPlayed(IGListenerGreybox::JeongwooIntroBeat);
	const FText Rider = bKnown
		? NSLOCTEXT("IGMissingFloor", "JeongwooSpeaker", "정우")
		: NSLOCTEXT("IGMissingFloor", "ScooterRiderSpeaker", "배달 기사");
	TWeakObjectPtr<const AActor> TalkSpot(Evidence);
	const auto Say = [this, TalkSpot](const FText& Speaker, const FText& Line)
	{
		FIGDialogueScope Scope;
		Scope.Context = IGListenerGreybox::JeongwooTalkContext;
		Scope.Owner = this;
		Scope.SpeakerActor = TalkSpot;
		Scope.EarshotRadius = IGListenerGreybox::TalkEarshotRadius;
		Scope.bReplayIfInterrupted = true;
		// 유담의 말은 머리에서, 오토바이에 앉은 정우의 말은 입에서 난다.
		IGVoice::Say(this, Speaker, Line, MoveTemp(Scope),
			[TalkSpot]() -> FVector
			{
				return TalkSpot.IsValid()
					? TalkSpot->GetActorLocation() + FVector(
						0.0f, 0.0f, IGListenerGreybox::JeongwooMouthHeight - IGListenerGreybox::JeongwooChestHeight)
					: FVector::ZeroVector;
			},
			IGVoice::IsYudam(Speaker) ? IGVoice::ESource::Self : IGVoice::ESource::Person);
	};
	// 한 번에 세 줄까지다. 자막 배율이 크면 넷째 줄은 줄을 서다 버려진다.
	if (Night == 1 && !bKnown)
	{
		Narrative->MarkBeatPlayed(IGListenerGreybox::JeongwooIntroBeat);
		// 사과는 입주 저녁 골목에서 오토바이가 스친 회차에만 한다. 그 일이 없었으면 처음 보는 이웃끼리의 인사다.
		if (Narrative->HasBeatPlayed(FName(TEXT("Neighborhood.ScooterNearMiss"))))
		{
			Say(Rider, NSLOCTEXT("IGMissingFloor", "JeongwooSorry", "어, 어제 골목에서… 진짜 죄송했어요. 많이 놀라셨죠."));
			Say(NSLOCTEXT("IGMissingFloor", "YudamCounterSpeaker", "백유담"),
				NSLOCTEXT("IGMissingFloor", "YudamToJeongwoo", "괜찮아요. 저도 앞을 잘 안 봤어요."));
		}
		else
		{
			Say(Rider, NSLOCTEXT("IGMissingFloor", "JeongwooHello", "아, 403호 새로 오신 분이죠?"));
			Say(NSLOCTEXT("IGMissingFloor", "YudamCounterSpeaker", "백유담"),
				NSLOCTEXT("IGMissingFloor", "YudamHelloJeongwoo", "네, 어제 왔어요."));
		}
		Say(Rider, NSLOCTEXT(
			"IGMissingFloor", "JeongwooIntro", "저 202호 사는 정우예요. 새벽에 오토바이 소리 나면 저예요. 죄송해요."));
	}
	else if (Night == 2 && Narrative->MarkBeatPlayed(IGListenerGreybox::JeongwooGuestBeat))
	{
		// 같은 건물 사람이라 403호인 줄은 안다. 이름은 첫째 낮에 못 들었으면 아직 모른다.
		// 처음 마주친 회차는 몇 호에 사는지부터 말하고 시작한다.
		Say(Rider, bKnown
			? NSLOCTEXT(
				"IGMissingFloor",
				"JeongwooGuest1",
				"새벽에 콜 받고 나가려는데, 누가 문을 두드리면서 제 이름을 부르더라고요. 엄마 목소리로요.")
			: NSLOCTEXT(
				"IGMissingFloor",
				"JeongwooGuest1Stranger",
				"저 202호 사는데요. 새벽에 콜 받고 나가려는데, 누가 문을 두드리면서 제 이름을 부르더라고요. 엄마 목소리로요."));
		Say(Rider, NSLOCTEXT("IGMissingFloor", "JeongwooGuest2", "저희 엄마 대구 계시거든요. 안 열었어요."));
		Say(Rider, NSLOCTEXT("IGMissingFloor", "JeongwooGuest3", "동네장터에도 올렸어요. 문에 걸쇠 꼭 걸어 두세요."));
	}
	else if (Night == 2 && Leftover
		&& Leftover->TryJeongwooTalk(bKnown, Narrative->HasBeatPlayed(IGListenerGreybox::JeongwooGuestBeat), Say))
	{
		// 밤에 안쪽 방에서 찾은 장갑 주머니와 302호에 남은 짐 이야기(짐 줄기 감독).
	}
	else
	{
		Say(Rider, Night >= 2
			? NSLOCTEXT("IGMissingFloor", "JeongwooLatchAgain", "걸쇠요. 꼭이요.")
			: NSLOCTEXT("IGMissingFloor", "JeongwooTakeCare", "조심히 다니세요. 골목 모퉁이는 특히요."));
	}
	RefreshJeongwoo();
}

bool AIGListenerGreyboxDirector::SpawnStairNeighbor()
{
	if (StairNeighbor)
	{
		return true;
	}
	UWorld* World = GetWorld();
	if (!World || bStairNeighborUnavailable)
	{
		return false;
	}
	FActorSpawnParameters Parameters;
	Parameters.Name = TEXT("MissingFloorNeighbor303");
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AIGStairNeighbor* Neighbor = World->SpawnActor<AIGStairNeighbor>(
		AIGStairNeighbor::StaticClass(), FTransform::Identity, Parameters);
	if (!Neighbor || !Neighbor->LoadBody())
	{
		if (Neighbor)
		{
			Neighbor->Destroy();
		}
		bStairNeighborUnavailable = true;
		return false;
	}
	Neighbor->OnMet.AddUObject(this, &AIGListenerGreyboxDirector::HandleStairNeighborMet);
	StairNeighbor = Neighbor;
	return true;
}

void AIGListenerGreyboxDirector::ScheduleStairNeighbor(const float DelaySeconds)
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || Narrative->HasBeatPlayed(IGListenerGreybox::StairNeighborBeat)
		|| (StairNeighbor && StairNeighbor->GetStage() != AIGStairNeighbor::EStage::Hidden))
	{
		return;
	}
	StairNeighborDueAt = GetWorld()->GetTimeSeconds() + DelaySeconds;
	if (!GetWorldTimerManager().IsTimerActive(StairNeighborTimer))
	{
		GetWorldTimerManager().SetTimer(
			StairNeighborTimer,
			this,
			&AIGListenerGreyboxDirector::RefreshStairNeighbor,
			IGListenerGreybox::StairNeighborPollSeconds,
			true);
	}
}

void AIGListenerGreyboxDirector::StartStairNeighborForTesting()
{
	ScheduleStairNeighbor(0.0f);
	RefreshStairNeighbor();
}

void AIGListenerGreyboxDirector::RefreshStairNeighbor()
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const UWorld* World = GetWorld();
	const bool bDayThree = Narrative && World && Narrative->GetNightIndex() == 3 && !Narrative->IsHourSealed()
		&& !(NightPhase && NightPhase->IsHourActive());
	if (!bDayThree)
	{
		// 밤이 왔거나 다른 날이다. 나와 있으면 그 자리에서 없앤다.
		if (StairNeighbor)
		{
			StairNeighbor->Vanish();
		}
		StairNeighborDueAt = -1.0;
		StairNeighborThoughtAt = -1.0;
		GetWorldTimerManager().ClearTimer(StairNeighborTimer);
		return;
	}
	const double Now = World->GetTimeSeconds();
	// 셋째 낮 한가운데서 불러온 게임. 신고 문자는 다 지났으니 조금 뒤에 나온다.
	if (StairNeighborDueAt < 0.0 && !StairNeighbor
		&& Narrative->HasBeatPlayed(IGListenerGreybox::EvictionDeadlineBeat)
		&& !Narrative->HasBeatPlayed(IGListenerGreybox::StairNeighborBeat))
	{
		ScheduleStairNeighbor(IGListenerGreybox::StairNeighborDelaySeconds);
		return;
	}
	if (StairNeighborDueAt >= 0.0 && Now >= StairNeighborDueAt && SpawnStairNeighbor()
		&& StairNeighbor->GetStage() == AIGStairNeighbor::EStage::Hidden)
	{
		// 3층 참이나 복도에 서 있으면 303호 문 앞이 보인다. 거기를 떠날 때까지 기다린다.
		FVector PlayerFeet = FVector::ZeroVector;
		if (const AIGPlayerCharacter* Character = Player.Get())
		{
			PlayerFeet = Character->GetActorLocation()
				- FVector(0.0f, 0.0f, Character->GetSimpleCollisionHalfHeight());
		}
		if (!AIGStairNeighbor::CanWatchThirdFloorDoor(PlayerFeet))
		{
			StairNeighborDueAt = -1.0;
			StairNeighbor->BeginArrival();
		}
	}
	if (AIGStairNeighbor* Neighbor = StairNeighbor.Get())
	{
		// 세 줄을 다 보일 만큼은 서 있다가, 말이 끝나면 내려간다.
		if (Neighbor->GetStage() == AIGStairNeighbor::EStage::Talking)
		{
			const double Talked = Now - Neighbor->GetMetAt();
			if ((Talked >= IGListenerGreybox::StairNeighborMinTalkSeconds && !IGListenerGreybox::IsDialogueLaneBusy(World))
				|| Talked >= IGListenerGreybox::StairNeighborMaxTalkSeconds)
			{
				Neighbor->Leave();
				StairNeighborThoughtAt = Now + IGListenerGreybox::StairNeighborThoughtDelaySeconds;
			}
		}
	}
	if (StairNeighborThoughtAt >= 0.0 && Now >= StairNeighborThoughtAt)
	{
		StairNeighborThoughtAt = -1.0;
		// 유담의 마지막 말을 듣지 못하고 자리를 떴으면 되뇔 말도 없다.
		if (Narrative->HasBeatPlayed(IGListenerGreybox::StairNeighborHeardBeat))
		{
			AIGHorrorHUD::PushThought(
				this, NSLOCTEXT("IGMissingFloor", "Neighbor303AfterThought", "작년 여름이면… 오빠가 없어진 때잖아."), 3.0f);
		}
	}
	// 다 나갔거나 끝내 안 나올 거면 더 볼 일이 없다.
	const bool bDone = !StairNeighbor
		? StairNeighborDueAt < 0.0
		: StairNeighbor->GetStage() == AIGStairNeighbor::EStage::Gone && StairNeighborThoughtAt < 0.0;
	if (bDone)
	{
		GetWorldTimerManager().ClearTimer(StairNeighborTimer);
	}
}

void AIGListenerGreyboxDirector::HandleStairNeighborMet(AIGStairNeighbor* Neighbor)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !Neighbor)
	{
		return;
	}
	if (!Narrative->MarkBeatPlayed(IGListenerGreybox::StairNeighborBeat))
	{
		Neighbor->Leave();
		return;
	}
	TWeakObjectPtr<const AActor> WeakNeighbor(Neighbor);
	TWeakObjectPtr<AIGListenerGreyboxDirector> WeakThis(this);
	const auto Say = [this, WeakNeighbor](const FText& Speaker, const FText& Line, TFunction<void(EIGDialogueEndReason)> OnEnded)
	{
		// 유담은 말을 마치면 내려간다. 멀어진 사이 끊긴 말을 다시 들을 수는 없다.
		FIGDialogueScope Scope;
		Scope.Context = IGListenerGreybox::StairNeighborTalkContext;
		Scope.Owner = this;
		Scope.SpeakerActor = WeakNeighbor;
		Scope.EarshotRadius = IGListenerGreybox::TalkEarshotRadius;
		Scope.OnEnded = MoveTemp(OnEnded);
		// 유담의 말은 머리에서, 303호의 말은 계단에 선 유담의 입에서 난다.
		IGVoice::Say(this, Speaker, Line, MoveTemp(Scope),
			[WeakNeighbor]() -> FVector
			{
				return WeakNeighbor.IsValid()
					? WeakNeighbor->GetActorLocation() + FVector(0.0f, 0.0f, IGListenerGreybox::StairNeighborMouthHeight)
					: FVector::ZeroVector;
			},
			IGVoice::IsYudam(Speaker) ? IGVoice::ESource::Self : IGVoice::ESource::Person);
	};
	// 고함은 치지 않는다. 유담도 들었고, 대답하지 않은 사람이다(EXPANSION_PLAN §2.3). 한 번에 세 줄까지다.
	const FText Speaker = NSLOCTEXT("IGMissingFloor", "Neighbor303Speaker", "303호");
	Say(Speaker, NSLOCTEXT("IGMissingFloor", "Neighbor303Hello", "403호 맞죠? 저 303호예요."), nullptr);
	Say(NSLOCTEXT("IGMissingFloor", "YudamCounterSpeaker", "백유담"),
		NSLOCTEXT("IGMissingFloor", "YudamToNeighbor303", "새벽에 걷는 건 저 맞아요. 근데 쿵쿵거리는 건 제가 아니에요."), nullptr);
	Say(Speaker, NSLOCTEXT(
		"IGMissingFloor",
		"Neighbor303Earplugs",
		"그 소리, 작년 여름에도 났어요. 저 귀마개 끼고 자요. 그래도 발소리는 좀 조심해 주세요."),
		[WeakThis](const EIGDialogueEndReason Reason)
		{
			UIGMissingFloorNarrativeSubsystem* Heard = WeakThis.IsValid() ? WeakThis->GetNarrative() : nullptr;
			if (Reason == EIGDialogueEndReason::Completed && Heard)
			{
				Heard->MarkBeatPlayed(IGListenerGreybox::StairNeighborHeardBeat);
			}
		});
	if (!GetWorldTimerManager().IsTimerActive(StairNeighborTimer))
	{
		GetWorldTimerManager().SetTimer(
			StairNeighborTimer,
			this,
			&AIGListenerGreyboxDirector::RefreshStairNeighbor,
			IGListenerGreybox::StairNeighborPollSeconds,
			true);
	}
}

void AIGListenerGreyboxDirector::RefreshPhonePosts()
{
	AIGReadableNote* Phone = UsedListingNote.Get();
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Phone || !Narrative)
	{
		return;
	}
	// 동네장터의 「동네 이야기」. 첫째 낮부터 계단 센서등 글과 작년 글이, 둘째 낮부터 정우의
	// 글이 맨 위에 보인다. 이사 온 저녁에는 중고 글 한 장뿐이다.
	const int32 Night = Narrative->GetNightIndex();
	const int32 Wanted = Night >= 2 ? 3 : Night >= 1 ? 2 : 0;
	if (Phone->GetExtraPhonePages().Num() == Wanted)
	{
		return;
	}
	const FText Board = NSLOCTEXT("IGHUD", "PhoneBoardSubtitle", "동네 이야기");
	TArray<FIGPhonePage> Pages;
	if (Wanted >= 3)
	{
		Pages.Add({Board,
			NSLOCTEXT("IGMissingFloor", "PostGuestTitle", "새벽에 엄마 목소리로 문 두드리면 열지 마세요"),
			{NSLOCTEXT("IGMissingFloor", "PostGuestBody",
				"콜 받고 나가려는데 누가 문 두드리면서 제 이름 불렀어요. 엄마 목소리로. 저희 엄마 대구 계심. 안 열었어요."),
				FText::GetEmpty(),
				NSLOCTEXT("IGMissingFloor", "PostGuestComment1", "ㄴ 장산범 아님?"),
				NSLOCTEXT("IGMissingFloor", "PostGuestComment2", "ㄴ 창귀네"),
				NSLOCTEXT("IGMissingFloor", "PostGuestComment3", "ㄴ 도어락 누르는 소리까지 났으면 그건 사람이에요. 신고하세요"),
				NSLOCTEXT("IGMissingFloor", "PostGuestComment4", "ㄴ 안전고리 꼭 거세요"),
				FText::GetEmpty(),
				NSLOCTEXT("IGMissingFloor", "PostGuestMeta", "새벽라이더 · 댓글 4")}});
	}
	if (Wanted >= 2)
	{
		Pages.Add({Board,
			NSLOCTEXT("IGMissingFloor", "PostSensorTitle", "무영로 빌라 사시는 분? 새벽에 계단 센서등이 혼자 켜졌다 꺼졌다 해요"),
			{NSLOCTEXT("IGMissingFloor", "PostSensorBody", "아무도 없는데 3층 계단참 등만 그래요. 다른 빌라도 그런가요?"),
				FText::GetEmpty(),
				NSLOCTEXT("IGMissingFloor", "PostSensorComment1", "ㄴ 빌라 센서등 원래 그래요 고장임"),
				NSLOCTEXT("IGMissingFloor", "PostSensorComment2", "ㄴ 꺼졌을 때 계단 아래 쳐다보지 마세요. 진짜로"),
				NSLOCTEXT("IGMissingFloor", "PostSensorComment3", "ㄴ 왜요"),
				NSLOCTEXT("IGMissingFloor", "PostSensorComment4", "ㄴ 저도 거기서 뭔가 봤어요"),
				NSLOCTEXT("IGMissingFloor", "PostSensorComment5", "ㄴ ㅋㅋㅋ 무슨 소리"),
				FText::GetEmpty(),
				NSLOCTEXT("IGMissingFloor", "PostSensorMeta", "무영동 주민 · 댓글 5")}});
		// 작년 7월, 403호에 살던 서일영의 글이다. 계정 이름이 그 호수다. 마지막 문장은 둘째 낮에
		// 303호가 붙이는 셋째 쪽지와 같다(EXPANSION_PLAN §2.3). 그때 위층 소리는 살아 있던 도하가
		// 카트를 끌고 들어오는 소리라 녹음에 다 담겼다(설정집 §2). 관리실이 그 녹음을 물탱크
		// 소리로 넘겼다는 글이다. 예전 글은 노크만 안 찍힌다고 해서 그 설정과 어긋났다.
		Pages.Add({Board,
			NSLOCTEXT("IGMissingFloor", "PostRecordingTitle", "새벽마다 위에서 뭘 끄는데 관리실은 위층이 없대요"),
			{NSLOCTEXT("IGMissingFloor", "PostRecordingBody",
				"녹음한 걸 들려줬더니 물탱크에 바람 드는 소리래요. 바퀴 굴러가는 소리까지 들리는데요. 증거를 더 가져오라네요. 참는 데도 한계가 있습니다."),
				FText::GetEmpty(),
				NSLOCTEXT("IGMissingFloor", "PostRecordingComment1", "ㄴ 참지 마세요"),
				NSLOCTEXT("IGMissingFloor", "PostRecordingComment2", "ㄴ 올라가 보세요"),
				NSLOCTEXT("IGMissingFloor", "PostRecordingComment3", "ㄴ 참지 마세요22"),
				NSLOCTEXT("IGMissingFloor", "PostRecordingComment4", "ㄴ 저 같으면 올라갑니다"),
				FText::GetEmpty(),
				NSLOCTEXT("IGMissingFloor", "PostRecordingMeta", "403호 · 작년 7월 · 댓글 9")}});
	}
	Phone->SetExtraPhonePages(MoveTemp(Pages));
}
