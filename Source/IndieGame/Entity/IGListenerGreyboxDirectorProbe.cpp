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

// 감독의 구간 검사(-IGListenerGreybox 검사 경로). 출시 게임 진행은 여기를 지나지 않는다.

void AIGListenerGreyboxDirector::MeasureCctvFeed(
	const AIGCctvChannelFive* Channel)
{
	// 모니터를 찍은 스크린샷이 아니라 채널의 렌더 타깃을 직접 읽는다.
	// 실제로 틀어질 수 있는 부분을 확인한다: 씬 캡처가 별관을 렌더했는지.
	// 프로브 카메라가 어디를 향하든 상관없고, 한 번만 재생되는 비트에서 쓸 수 있는
	// 유일한 측정이다.
	UTextureRenderTarget2D* Target = Channel
		? Channel->GetFeedForTesting()
		: nullptr;
	if (!Target)
	{
		return;
	}
	TArray<FColor> Samples;
	if (!UKismetRenderingLibrary::ReadRenderTarget(this, Target, Samples, false)
		|| Samples.Num() == 0)
	{
		return;
	}

	// Rec. 709 휘도로 재고, 「켜진」 픽셀은 20분의 1을 넘는 것 전부다.
	// 별관에는 전구가 하나뿐이라 프레임 대부분이 정상적으로 어둡고,
	// 평균을 쓰면 새까만 캡처가 제대로 어두운 캡처 뒤에 숨는다.
	int32 LitPixels = 0;
	float Brightest = 0.0f;
	for (const FColor& Sample : Samples)
	{
		const float Luma =
			(0.2126f * Sample.R + 0.7152f * Sample.G + 0.0722f * Sample.B)
			/ 255.0f;
		Brightest = FMath::Max(Brightest, Luma);
		LitPixels += Luma > 0.05f ? 1 : 0;
	}
	CctvFeedBrightestLuma = Brightest;
	CctvFeedLitFraction =
		static_cast<float>(LitPixels) / static_cast<float>(Samples.Num());
	bCctvFeedMeasured = true;

	// 숫자는 프레임이 검지 않다는 것만 알려 줄 뿐 샷이 읽히는지는 알려 주지 못한다.
	// 프레임을 파일로 내보내서, 한 번만 재생되는 비트 때문에 엔진을 다시 돌리지 않고도
	// 나중에 눈으로 구도를 판단할 수 있게 한다.
	UKismetRenderingLibrary::ExportRenderTarget(
		this,
		Target,
		FPaths::ProjectDir() / TEXT("Docs/Media"),
		TEXT("cctv5-feed.png"));
}

void AIGListenerGreyboxDirector::StartProbe()
{
	ProbeStep = EProbeStep::AudioVisualContract;
	StepDeadlineSeconds = 0.0f;
	GetWorldTimerManager().SetTimer(
		ProbeTimer,
		this,
		&AIGListenerGreyboxDirector::AdvanceProbe,
		IGListenerGreybox::ProbePollSeconds,
		true);
}

void AIGListenerGreyboxDirector::AdvanceProbe()
{
	if (!Entity || !NightLoop || !NoiseSubsystem)
	{
		FailProbe(TEXT("stage actors disappeared mid-probe"));
		return;
	}
	StepDeadlineSeconds += IGListenerGreybox::ProbePollSeconds;

	switch (ProbeStep)
	{
	case EProbeStep::AudioVisualContract:
	{
		UIGMissingFloorAudioSubsystem* AudioDirector =
			GetWorld()->GetSubsystem<UIGMissingFloorAudioSubsystem>();
		FString Failure;
		if (!AudioDirector || !AudioDirector->ValidateContract(Failure))
		{
			FailProbe(FString::Printf(
				TEXT("M6 audio graph invalid: %s"),
				AudioDirector ? *Failure : TEXT("subsystem missing")));
			return;
		}
		const bool bVoiceCapsMatch =
			AudioDirector->GetVoiceCap(EIGAudioBus::Entity) == 4
			&& AudioDirector->GetVoiceCap(EIGAudioBus::Player) == 6
			&& AudioDirector->GetVoiceCap(EIGAudioBus::Puzzle) == 6
			&& AudioDirector->GetVoiceCap(EIGAudioBus::World) == 12;
		const bool bTitleWindowMatches =
			UIGMissingFloorAudioSubsystem::IsTitleReplyTime(
				FDateTime(2026, 8, 11, 4, 30))
			&& UIGMissingFloorAudioSubsystem::IsTitleReplyTime(
				FDateTime(2026, 8, 11, 5, 30))
			&& !UIGMissingFloorAudioSubsystem::IsTitleReplyTime(
				FDateTime(2026, 8, 11, 5, 31));
		if (!bVoiceCapsMatch || !bTitleWindowMatches)
		{
			FailProbe(TEXT("M6 voice caps or title reply window drifted"));
			return;
		}
		AudioDirector->SetAuthoredSilence(true);
		const bool bSilenceMixMatches = FMath::IsNearlyEqual(
			AudioDirector->GetEffectiveBusDecibels(EIGAudioBus::Score),
			-96.0f,
			0.01f)
			&& FMath::IsNearlyEqual(
				AudioDirector->GetEffectiveBusDecibels(EIGAudioBus::World),
				-24.0f,
				0.01f);
		AudioDirector->SetAuthoredSilence(false);
		AudioDirector->SetPlayerListening(true);
		const bool bListeningDuckMatches = FMath::IsNearlyEqual(
			AudioDirector->GetEffectiveBusDecibels(EIGAudioBus::World),
			-14.0f,
			0.01f);
		AudioDirector->SetPlayerListening(false);
		AudioDirector->SetEntityDistance(500.0f);
		const bool bNearDuckMatches = FMath::IsNearlyEqual(
			AudioDirector->GetEffectiveBusDecibels(EIGAudioBus::Player),
			-7.0f,
			0.01f);
		AudioDirector->SetEntityDistance(MAX_flt);
		if (!bSilenceMixMatches || !bListeningDuckMatches || !bNearDuckMatches)
		{
			FailProbe(TEXT("M6 silence or dynamic ducking values drifted"));
			return;
		}
		ProbeStep = EProbeStep::DifficultyContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::DifficultyContract:
	{
		// §20.2는 직접 정한 숫자 표라서, 해석해서 비교하는 것만이 정직한 테스트다.
		// 정적 텍스트 단언은 리터럴을 읽을 수는 있어도
		// 세 축이 맞는 순서로 곱해지는지는 증명하지 못한다.
		const float ExpectedSensitivity[] = {1.0f, 1100.0f / 900.0f, 1100.0f / 900.0f, 1300.0f / 900.0f};
		const float ExpectedListen[] = {8.0f, 8.0f, 7.0f, 6.0f};
		const int32 ExpectedNodes[] = {6, 11, 14, 18};
		const float ExpectedChase[] = {330.0f, 462.0f, 462.0f, 506.0f};
		const float ExpectedHold[] = {6.0f, 6.0f, 5.0f, 5.0f};
		const float ExpectedHeat[] = {0.0f, 0.3f, 0.5f, 0.7f};
		const bool ExpectedAmbush[] = {false, false, true, true};
		for (int32 Night = 1; Night <= 4; ++Night)
		{
			const FIGListenerTuning Base = IGListenerTuning::Resolve(
				Night,
				EIGNightDifficulty::Standard,
				0);
			const int32 Index = Night - 1;
			const bool bRowMatches =
				FMath::IsNearlyEqual(Base.HearingSensitivity, ExpectedSensitivity[Index], 0.001f)
				&& FMath::IsNearlyEqual(Base.ListenWindowSeconds, ExpectedListen[Index], 0.001f)
				&& Base.PatrolNodeCount == ExpectedNodes[Index]
				&& FMath::IsNearlyEqual(Base.ChaseSpeed, ExpectedChase[Index], 0.01f)
				&& FMath::IsNearlyEqual(Base.InvestigateHoldSeconds, ExpectedHold[Index], 0.001f)
				&& FMath::IsNearlyEqual(Base.HeatmapWeight, ExpectedHeat[Index], 0.001f)
				&& Base.bTierThreeAmbushAllowed == ExpectedAmbush[Index]
				&& Base.bCaptureEnabled
				&& Base.bChaseEnabled;
			if (!bRowMatches)
			{
				FailProbe(FString::Printf(
					TEXT("§20.2 tuning row for night %d drifted"),
					Night));
				return;
			}
		}

		// 단계는 밤 값을 대체하지 않고 곱해지는 별도 축이다.
		// 3단계 밤3은 4가 아니라 7 × 0.5다.
		const FIGListenerTuning Night3Tier3 = IGListenerTuning::Resolve(
			3,
			EIGNightDifficulty::Standard,
			3);
		if (!FMath::IsNearlyEqual(Night3Tier3.ListenWindowSeconds, 3.5f, 0.001f))
		{
			FailProbe(FString::Printf(
				TEXT("tier axis is not multiplying the night value: %.2fs"),
				Night3Tier3.ListenWindowSeconds));
			return;
		}

		const FIGListenerTuning Quiet = IGListenerTuning::Resolve(
			4,
			EIGNightDifficulty::Quiet,
			0);
		const FIGListenerTuning Hasty = IGListenerTuning::Resolve(
			2,
			EIGNightDifficulty::Hasty,
			0);
		const FIGListenerTuning ListenOnly = IGListenerTuning::Resolve(
			4,
			EIGNightDifficulty::ListenOnly,
			3);
		const bool bQuietMatches =
			FMath::IsNearlyEqual(Quiet.HearingSensitivity, (1300.0f / 900.0f) * 0.75f, 0.001f)
			&& FMath::IsNearlyEqual(Quiet.ChaseSpeed, 506.0f * 0.8f, 0.01f)
			&& FMath::IsNearlyEqual(Quiet.WaitScale, 1.5f, 0.001f);
		const bool bHastyMatches =
			FMath::IsNearlyEqual(Hasty.ListenWindowSeconds, 7.0f, 0.001f)
			&& FMath::IsNearlyEqual(Hasty.HeatmapWeight, 0.5f, 0.001f);
		const bool bListenOnlyMatches =
			!ListenOnly.bChaseEnabled
			&& !ListenOnly.bCaptureEnabled
			&& !ListenOnly.bTierThreeAmbushAllowed;
		if (!bQuietMatches || !bHastyMatches || !bListenOnlyMatches)
		{
			FailProbe(TEXT("§20.4 difficulty modifiers drifted"));
			return;
		}

		// §5.6은 순수한 통계라서 재현 가능해야 한다. 같은 보고를 넣으면 같은 가장 뜨거운 구역이 나오고,
		// 밤이 지나면 절반이 되고, 리셋하면 사라진다.
		UIGNoiseSubsystem* Noise = NoiseSubsystem;
		if (!Noise)
		{
			FailProbe(TEXT("noise subsystem missing for the heatmap contract"));
			return;
		}
		Noise->ResetHeatmap();
		const float PreviousMasking = Noise->GetGlobalMasking();
		Noise->SetGlobalMasking(0.0f);
		const FVector ColdSpot = ProbeNoiseLocation + FVector(4000.0f, 0.0f, 0.0f);
		const FVector WarmSpot = ProbeNoiseLocation;
		const FVector HotSpot =
			ProbeNoiseLocation + FVector(UIGNoiseSubsystem::HeatZoneSize * 3.0f, 0.0f, 0.0f);
		Noise->ReportNoise(WarmSpot, 0.30f, nullptr);
		// 일부러 포화 지점을 넘긴다. 플레이어가 쉰 번 시끄러웠던 구역이
		// 열다섯 번 시끄러웠던 구역보다 무겁게 쳐지면 안 된다.
		// 안 그러면 매복이 습관이 아니라 이상치를 쫓는다.
		const int32 SaturatingReports = FMath::CeilToInt(
			UIGNoiseSubsystem::HeatSaturation / 0.5f) + 2;
		for (int32 Repeat = 0; Repeat < SaturatingReports; ++Repeat)
		{
			Noise->ReportNoise(HotSpot, 0.50f, nullptr);
		}
		const float WarmHeat = Noise->GetHeatAt(WarmSpot);
		const float HotHeat = Noise->GetHeatAt(HotSpot);
		const float ColdHeat = Noise->GetHeatAt(ColdSpot);
		FVector HottestCenter = FVector::ZeroVector;
		float HottestHeat = 0.0f;
		const bool bFoundHottest =
			Noise->GetHottestZone(HottestCenter, HottestHeat);
		// 가장 뜨거운 구역은 처음 건드린 곳이 아니라 망치질이 쏟아진 곳이어야 한다.
		// 안 그러면 매복이 플레이어가 한 번 걸어간 자리에 앉는다.
		const bool bHottestIsHot = bFoundHottest
			&& FVector::Dist2D(HottestCenter, HotSpot)
				< UIGNoiseSubsystem::HeatZoneSize;
		const bool bSaturates = HotHeat >= 0.99f;
		const int32 ZonesBeforeDecay = Noise->GetHeatZoneCount();
		Noise->DecayHeatmapForNewNight();
		const float DecayedHot = Noise->GetHeatAt(HotSpot);
		Noise->ResetHeatmap();
		const int32 ZonesAfterReset = Noise->GetHeatZoneCount();
		Noise->SetGlobalMasking(PreviousMasking);
		if (ColdHeat > 0.0f || WarmHeat <= 0.0f || HotHeat <= WarmHeat
			|| !bHottestIsHot || !bSaturates
			|| ZonesBeforeDecay != 2 || ZonesAfterReset != 0
			|| !FMath::IsNearlyEqual(DecayedHot, HotHeat * 0.5f, 0.01f))
		{
			FailProbe(FString::Printf(
				TEXT("§5.6 heatmap drifted: cold=%.2f warm=%.2f hot=%.2f "
					"decayed=%.2f zones=%d reset=%d hottest=%d"),
				ColdHeat,
				WarmHeat,
				HotHeat,
				DecayedHot,
				ZonesBeforeDecay,
				ZonesAfterReset,
				bHottestIsHot ? 1 : 0));
			return;
		}

		// 존재도 표만이 아니라 받은 모드를 따른다.
		AIGListenerEntity* EntityActor = Entity.Get();
		if (!EntityActor)
		{
			FailProbe(TEXT("entity missing for the difficulty contract"));
			return;
		}
		const EIGNightDifficulty RestoreDifficulty =
			EntityActor->GetDifficulty();
		const int32 BeforeTier = EntityActor->GetAggressionTier();
		const float BeforeWindow = EntityActor->GetTuning().ListenWindowSeconds;
		EntityActor->SetDifficulty(EIGNightDifficulty::Hasty);
		EntityActor->SetDifficulty(RestoreDifficulty);
		if (EntityActor->GetAggressionTier() != BeforeTier
			|| !FMath::IsNearlyEqual(EntityActor->GetTuning().ListenWindowSeconds, BeforeWindow))
		{
			FailProbe(TEXT("난이도를 바꿨다가 되돌리면 적의 반응 단계가 달라짐"));
			return;
		}
		EntityActor->SetDifficultyForTesting(EIGNightDifficulty::ListenOnly);
		const bool bEntityListenOnly =
			!EntityActor->GetTuning().bCaptureEnabled
			&& !EntityActor->GetTuning().bChaseEnabled;
		EntityActor->SetDifficultyForTesting(RestoreDifficulty);
		const bool bEntityRestored =
			EntityActor->GetTuning().bCaptureEnabled
			&& EntityActor->GetDifficulty() == RestoreDifficulty;
		if (!bEntityListenOnly || !bEntityRestored)
		{
			FailProbe(TEXT("the entity does not follow §20.4 at runtime"));
			return;
		}

		UE_LOG(
			LogTemp,
			Display,
			TEXT("MISSINGFLOOR_DIFFICULTY PASS: §20.2 four nights, "
				"tier axis multiplies (night3 tier3 = %.2fs), "
				"quiet/hasty/listen-only honoured, heatmap saturates and halves"),
			Night3Tier3.ListenWindowSeconds);

		ProbeStep = EProbeStep::PerceptionContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::PerceptionContract:
	{
		UIGMissingFloorAudioSubsystem* AudioDirector =
			GetWorld()->GetSubsystem<UIGMissingFloorAudioSubsystem>();
		UIGDustSubsystem* Dust = GetWorld()->GetSubsystem<UIGDustSubsystem>();
		AIGPlayerCharacter* PlayerCharacter = Player.Get();
		UIGFlashlightComponent* Torch = PlayerCharacter
			? PlayerCharacter->GetFlashlight()
			: nullptr;
		if (!AudioDirector || !Dust || !Torch)
		{
			FailProbe(TEXT("perception subsystems or the torch are missing"));
			return;
		}

		// §10.4: 계단 디딤판만 계단실이고, 옥상 슬래브만 바깥이며,
		// 건물 안의 나머지는 전부 복도다.
		const bool bSpaceMapMatches =
			UIGMissingFloorAudioSubsystem::ClassifyAcousticSpace(
				EIGFootstepSurface::MetalStair) == EIGAcousticSpace::Stairwell
			&& UIGMissingFloorAudioSubsystem::ClassifyAcousticSpace(
				EIGFootstepSurface::Rooftop) == EIGAcousticSpace::Open
			&& UIGMissingFloorAudioSubsystem::ClassifyAcousticSpace(
				EIGFootstepSurface::Concrete) == EIGAcousticSpace::Corridor
			&& UIGMissingFloorAudioSubsystem::ClassifyAcousticSpace(
				EIGFootstepSurface::Vinyl) == EIGAcousticSpace::Corridor
			&& UIGMissingFloorAudioSubsystem::ClassifyAcousticSpace(
				EIGFootstepSurface::GypsumDebris) == EIGAcousticSpace::Corridor;
		AudioDirector->SetAcousticSpace(EIGAcousticSpace::Stairwell);
		const bool bStairwellApplied =
			AudioDirector->GetAcousticSpace() == EIGAcousticSpace::Stairwell;
		AudioDirector->SetAcousticSpace(EIGAcousticSpace::Open);
		const bool bOpenIsDry =
			AudioDirector->GetAcousticSpace() == EIGAcousticSpace::Open
			&& AudioDirector->GetAcousticPreset(EIGAcousticSpace::Open) == nullptr;
		AudioDirector->SetAcousticSpace(EIGAcousticSpace::Corridor);
		const bool bPresetsBuilt =
			AudioDirector->GetAcousticPreset(EIGAcousticSpace::Corridor) != nullptr
			&& AudioDirector->GetAcousticPreset(EIGAcousticSpace::Stairwell)
				!= nullptr;
		if (!bSpaceMapMatches || !bStairwellApplied || !bOpenIsDry
			|| !bPresetsBuilt)
		{
			FailProbe(TEXT("§10.4 acoustic space routing drifted"));
			return;
		}

		// §11 V1: 한 번 휘저으면 일어난 자리의 공기가 두 배가 되고,
		// 방 하나 너머는 변하지 않으며, 천천히 기는 길에서도 쌓이지 않고 합쳐진다.
		Dust->ClearDisturbances();
		const FVector Stir = ProbeNoiseLocation;
		const bool bStartsClean = Dust->GetLiveDisturbanceCount() == 0
			&& FMath::IsNearlyEqual(
				Dust->GetDensityMultiplierAt(Stir), 1.0f, 0.001f);
		Dust->ReportDisturbance(Stir, 1.0f);
		const bool bDoublesAtStir = FMath::IsNearlyEqual(
			Dust->GetDensityMultiplierAt(Stir),
			UIGDustSubsystem::MaxDensityMultiplier,
			0.02f);
		const bool bOrdinaryAwayFromStir = FMath::IsNearlyEqual(
			Dust->GetDensityMultiplierAt(
				Stir + FVector(UIGDustSubsystem::DisturbanceRadius * 2.0f, 0, 0)),
			1.0f,
			0.001f);
		Dust->ReportDisturbance(
			Stir + FVector(UIGDustSubsystem::MergeDistance * 0.5f, 0.0f, 0.0f),
			1.0f);
		const bool bMergesNearby = Dust->GetLiveDisturbanceCount() == 1;
		Dust->ReportDisturbance(Stir + FVector(320.0f, 0.0f, 0.0f), 1.0f);
		const bool bKeepsSeparateLane = Dust->GetLiveDisturbanceCount() == 2;
		Dust->ClearDisturbances();
		const bool bResetForgets = Dust->GetLiveDisturbanceCount() == 0;
		if (!bStartsClean || !bDoublesAtStir || !bOrdinaryAwayFromStir
			|| !bMergesNearby || !bKeepsSeparateLane || !bResetForgets)
		{
			FailProbe(TEXT("§11 V1 airborne dust model drifted"));
			return;
		}

		// §7 P3은 귀에 들리는 사실 하나로 정해진다: 속이 찬 벽은 짧게 죽고, 빈 벽은
		// 길게 운다. 두 대답을 렌더해서 각각 마지막 3분의 1에 남은 에너지를 비교한다.
		// 두 벽이 같은 소리인데 생각 말풍선이 차이를 말하면
		// 퍼즐이 조용히 실패하는 건데, 정적 단언으로는 못 잡고 샘플만 잡는다.
		// 두 대답은 같은 절대 구간으로 잰다. 귀가 닿은 뒤 0.5초부터 1초까지다.
		// 둘의 비율은 여기서 의미가 없다. 속이 찬 벽은 그때쯤이면 샘플이 이미 없어서
		// 분모가 0이고 어떤 비율도 가짜 숫자가 된다. 중요한 건 두 갈래의 사실이다.
		// 0.5초에 공동은 또렷하게 들려야 하고, 속이 찬 벽은 이미 사라져 있어야 한다.
		constexpr int32 SampleRateHz = 48000;
		constexpr int32 WindowStartSample = SampleRateHz / 2;
		constexpr int32 WindowEndSample = SampleRateHz;
		// 약 -44 dBFS. 조용하지만 바닥 소음이 아니라 분명한 음이다.
		constexpr float AudibleFloor = 200.0f;
		float HollowLevel = 0.0f;
		float SolidLevel = 0.0f;
		float HollowLength = 0.0f;
		float SolidLength = 0.0f;
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			const bool bHollow = Pass == 0;
			UIGToneSequenceSoundWave* Response =
				UIGToneSequenceSoundWave::CreateWallCavityResponse(this, bHollow);
			if (!Response)
			{
				FailProbe(TEXT("wall cavity response failed to synthesize"));
				return;
			}
			const float Length = Response->GetConfiguredDurationSeconds();
			TArray<uint8> Pcm;
			Response->OnGeneratePCMAudio(Pcm, WindowEndSample);
			const int32 SampleCount =
				Pcm.Num() / static_cast<int32>(sizeof(int16));
			const int16* Samples =
				reinterpret_cast<const int16*>(Pcm.GetData());
			double WindowSum = 0.0;
			int32 WindowSamples = 0;
			for (int32 Index = WindowStartSample; Index < SampleCount; ++Index)
			{
				WindowSum += FMath::Abs(static_cast<double>(Samples[Index]));
				++WindowSamples;
			}
			// 구간 전에 끝난 웨이브는 샘플을 기여하지 않는다. 그게 곧 답이다. 거기서는 조용하다.
			const float Level = WindowSamples > 0
				? static_cast<float>(WindowSum / WindowSamples)
				: 0.0f;
			if (bHollow)
			{
				HollowLevel = Level;
				HollowLength = Length;
			}
			else
			{
				SolidLevel = Level;
				SolidLength = Length;
			}
		}
		if (HollowLevel < AudibleFloor)
		{
			FailProbe(FString::Printf(
				TEXT("cavity is not still ringing at half a second: level=%.1f"),
				HollowLevel));
			return;
		}
		if (SolidLevel >= AudibleFloor)
		{
			FailProbe(FString::Printf(
				TEXT("solid wall has not died by half a second: level=%.1f"),
				SolidLevel));
			return;
		}
		if (SolidLength > 0.40f || HollowLength < 1.40f)
		{
			FailProbe(FString::Printf(
				TEXT("wall ring lengths drifted: hollow=%.2fs solid=%.2fs"),
				HollowLength,
				SolidLength));
			return;
		}
		ProbeHollowRingLevel = HollowLevel;
		ProbeHollowRingSeconds = HollowLength;
		ProbeSolidRingSeconds = SolidLength;

		// 새 길 위에 빔을 걸어 두고 단언하기 전에 한 틱 돌린다.
		const UCameraComponent* Camera = PlayerCharacter->GetFirstPersonCamera();
		const FVector CameraLocation = Camera
			? Camera->GetComponentLocation()
			: PlayerCharacter->GetActorLocation();
		const FVector CameraForward = Camera
			? Camera->GetForwardVector()
			: PlayerCharacter->GetActorForwardVector();
		ProbeDustTrailLocation = CameraLocation + CameraForward * 260.0f;
		Dust->ReportDisturbance(ProbeDustTrailLocation, 1.0f);
		// 밤 시작부터 켜져 있을 수 있다. 새 빔 검사 전에 이전 앵커를 비운다.
		Torch->SetOn(false);
		Torch->SetAvailable(true);
		Torch->SetOn(true);
		ProbeStep = EProbeStep::BeamDustContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::BeamDustContract:
	{
		AIGPlayerCharacter* PlayerCharacter = Player.Get();
		UIGFlashlightComponent* Torch = PlayerCharacter
			? PlayerCharacter->GetFlashlight()
			: nullptr;
		UIGBeamDustComponent* BeamDust = Torch ? Torch->GetBeamDust() : nullptr;
		UIGDustSubsystem* Dust = GetWorld()->GetSubsystem<UIGDustSubsystem>();
		if (!Torch || !BeamDust || !Dust)
		{
			FailProbe(TEXT("beam dust component is missing from the torch"));
			return;
		}
		if (!Torch->IsOn())
		{
			FailProbe(TEXT("the torch would not stay lit for the dust contract"));
			return;
		}

		// 보통 공기에도 이미 입자 구름이 있다. 위층 사람의 길에는 두 배가 있고,
		// 늘어난 입자는 흩뿌려진 게 아니라 길에 붙어 있다.
		const int32 LitMotes = BeamDust->GetActiveMoteCount();
		const float LaneDensity = BeamDust->GetBeamDensityMultiplier();
		if (LitMotes < UIGBeamDustComponent::BaseMoteCount)
		{
			FailProbe(FString::Printf(
				TEXT("lit beam carries only %d motes"),
				LitMotes));
			return;
		}
		if (LaneDensity < 1.5f
			|| LitMotes < UIGBeamDustComponent::BaseMoteCount
				+ UIGBeamDustComponent::TrailMoteCount / 2)
		{
			FailProbe(FString::Printf(
				TEXT("his lane did not thicken the beam: x%.2f, %d motes"),
				LaneDensity,
				LitMotes));
			return;
		}

		Torch->SetOn(false);
		if (BeamDust->GetActiveMoteCount() != 0)
		{
			FailProbe(TEXT("motes survived the torch going out"));
			return;
		}
		// §11 V2. 개수뿐 아니라 실제 인스턴스의 위치·회전과 층별 필터를 검사한다.
		const AIGPrologueWorldScene* SceneActor = WorldScene.Get();
		UIGSettledDustComponent* DustField = SceneActor
			? SceneActor->FindComponentByClass<UIGSettledDustComponent>()
			: nullptr;
		if (!DustField || !DustField->IsFieldReady())
		{
			FailProbe(TEXT("the fifth-floor settled dust field is missing"));
			return;
		}
		Dust->ClearSettledPrints();
		const FVector InsideField(0.0f, 700.0f, 1200.0f);
		const FVector OutsideField(190.0f, -305.0f, 900.0f);
		Dust->ReportSettledPrint(InsideField, 0.0f, EIGDustPrintKind::Footfall);
		Dust->ReportSettledPrint(
			InsideField + FVector(120.0f, 0.0f, 0.0f),
			90.0f,
			EIGDustPrintKind::Drag);
		Dust->ReportSettledPrint(OutsideField, 0.0f, EIGDustPrintKind::Footfall);
		Dust->ReportSettledPrint(
			InsideField - FVector(0, 0, 300), 0.0f, EIGDustPrintKind::Footfall);
		DustField->TickComponent(0.25f, LEVELTICK_All, nullptr);
		if (DustField->GetDrawnFootfallCount() != 1 || DustField->GetDrawnDragCount() != 1)
		{
			FailProbe(TEXT("먼지 영역 밖이나 다른 층의 흔적이 5층에 표시됨"));
			return;
		}
		// 같은 자국을 옮겨도 개수는 그대로다. 화면의 위치와 방향은 갱신돼야 한다.
		const FVector MovedPrint = InsideField
			+ FVector(UIGDustSubsystem::PrintMergeDistance * 0.4f, 0, 0);
		Dust->ReportSettledPrint(
			MovedPrint,
			12.0f,
			EIGDustPrintKind::Footfall);
		DustField->TickComponent(0.25f, LEVELTICK_All, nullptr);
		TArray<UInstancedStaticMeshComponent*> DustLayers;
		SceneActor->GetComponents(DustLayers);
		bool bMovedPrintDrawn = false;
		for (UInstancedStaticMeshComponent* Layer : DustLayers)
		{
			if (Layer->GetFName() != FName(TEXT("SettledDustFootfalls")))
			{
				continue;
			}
			FTransform RenderedPrint;
			bMovedPrintDrawn = Layer->GetInstanceCount() == 1
				&& Layer->GetInstanceTransform(0, RenderedPrint, true)
				&& RenderedPrint.GetLocation().Equals(
					MovedPrint + FVector(0, 0, UIGSettledDustComponent::SurfaceOffset), 0.01f)
				&& FMath::IsNearlyEqual(RenderedPrint.Rotator().Yaw, 12.0f, 0.01f);
			break;
		}
		const int32 ReportedPrints = Dust->GetSettledPrintCount();
		if (ReportedPrints != 4 || !bMovedPrintDrawn)
		{
			FailProbe(TEXT("같은 개수에서 바뀐 발자국의 위치나 방향이 화면에 반영되지 않음"));
			return;
		}
		// 배열이 꽉 찬 뒤 오래된 자국을 교체해도 새 발자국을 그려야 한다.
		for (int32 PrintIndex = 0; PrintIndex < UIGDustSubsystem::MaxSettledPrints; ++PrintIndex)
		{
			Dust->ReportSettledPrint(
				FVector(2000.0f + 40.0f * PrintIndex, -305.0f, 1200.0f),
				0.0f, EIGDustPrintKind::Footfall);
		}
		DustField->TickComponent(0.25f, LEVELTICK_All, nullptr);
		const bool bEvictedMarksGone = DustField->GetDrawnFootfallCount() == 0
			&& DustField->GetDrawnDragCount() == 0;
		Dust->ReportSettledPrint(InsideField, 0.0f, EIGDustPrintKind::Footfall);
		DustField->TickComponent(0.25f, LEVELTICK_All, nullptr);
		const bool bFullPoolUpdated = Dust->GetSettledPrintCount() == UIGDustSubsystem::MaxSettledPrints
			&& DustField->GetDrawnFootfallCount() == 1;
		Dust->ClearSettledPrints();
		DustField->TickComponent(0.25f, LEVELTICK_All, nullptr);
		const int32 PrintsAfterReset = Dust->GetSettledPrintCount();
		if (!bEvictedMarksGone || !bFullPoolUpdated || PrintsAfterReset != 0
			|| DustField->GetDrawnFootfallCount() != 0 || DustField->GetDrawnDragCount() != 0)
		{
			FailProbe(TEXT("가득 찬 흔적 배열의 교체 또는 초기화가 화면에 반영되지 않음"));
			return;
		}
		UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_DUST PASS movement rotation floor_filter capacity reset"));

		// §11 V2 403호 3단계 노화: cumulative, and clean in the prologue.
		AIGPrologueWorldScene* MutableScene = WorldScene.Get();
		if (!MutableScene)
		{
			FailProbe(TEXT("world scene missing for the aging contract"));
			return;
		}
		const int32 RestoreAgeStage = MutableScene->GetUnit403AgeStage();
		MutableScene->SetUnit403AgeStage(0);
		const int32 CleanPlanes = MutableScene->GetUnit403AgingPlaneCount();
		MutableScene->SetUnit403AgeStage(1);
		const int32 StageOnePlanes = MutableScene->GetUnit403AgingPlaneCount();
		MutableScene->SetUnit403AgeStage(2);
		const int32 StageTwoPlanes = MutableScene->GetUnit403AgingPlaneCount();
		MutableScene->SetUnit403AgeStage(RestoreAgeStage);
		if (CleanPlanes != 0 || StageOnePlanes <= 0
			|| StageTwoPlanes <= StageOnePlanes)
		{
			FailProbe(FString::Printf(
				TEXT("403 aging is not cumulative: %d/%d/%d planes"),
				CleanPlanes,
				StageOnePlanes,
				StageTwoPlanes));
			return;
		}

		Torch->SetAvailable(false);
		Dust->ClearDisturbances();

		UE_LOG(
			LogTemp,
			Display,
			TEXT("MISSINGFLOOR_PERCEPTION PASS: corridor/stairwell reverb, "
				"cavity still ringing at 0.5s (level=%.0f, %.2fs vs solid %.2fs), "
				"settled dust bounded and 403 aging cumulative, "
				"dust x%.2f over his lane, %d/%d motes lit, dry when dark"),
			ProbeHollowRingLevel,
			ProbeHollowRingSeconds,
			ProbeSolidRingSeconds,
			LaneDensity,
			LitMotes,
			UIGBeamDustComponent::MaxMoteCount);

		ProbeStep = EProbeStep::PuzzleOneContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::PuzzleOneContract:
	{
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		if (!PuzzleOne || !Narrative)
		{
			FailProbe(TEXT("P1 director or narrative subsystem is missing"));
			return;
		}
		if (!PuzzleOne->ValidateFixtures())
		{
			FailProbe(TEXT("P1 fixtures were not all placed"));
			return;
		}
		// 회로가 꺼졌을 때 멈추고, 켜졌을 때 수평 원판만 도는지 확인한다.
		const FVector MeterProbeSavedLocation = Player->GetActorLocation();
		Player->SetActorLocation(FVector(505, -300, 98));
		UStaticMeshComponent* Rotor = WorldScene->GetFifthMeterDisc();
		const FRotator RotorBefore = Rotor->GetRelativeRotation();
		WorldScene->AdvanceUtilityMeters(12.f, false, true);
		const bool bOffStopped = RotorBefore.Equals(Rotor->GetRelativeRotation(), .01f);
		WorldScene->AdvanceUtilityMeters(12.f, true, true);
		const FRotator RotorAfter = Rotor->GetRelativeRotation();
		const bool bNearRate = FMath::IsNearlyEqual(WorldScene->GetUtilityMeterUpdateInterval(), 1.f/60.f);
		Player->SetActorLocation(FVector(505, -300, 1098));
		WorldScene->AdvanceUtilityMeters(12.f, true, true);
		const bool bFarStopped = RotorAfter.Equals(Rotor->GetRelativeRotation(), .01f);
		const bool bFarRate = FMath::IsNearlyEqual(WorldScene->GetUtilityMeterUpdateInterval(), .25f);
		Player->SetActorLocation(FVector(505, -300, 98));
		WorldScene->AdvanceUtilityMeters(0.f, false, true);
		const bool bFarPhaseKept = Rotor->GetRelativeRotation().Equals(RotorAfter + FRotator(0,12.f*1.44f,0), .01f);
		Player->SetActorLocation(MeterProbeSavedLocation);
		if (!bOffStopped || !bFarStopped || !bNearRate || !bFarRate || !bFarPhaseKept || RotorBefore.Equals(RotorAfter, .01f)
			|| FMath::Abs(Rotor->GetUpVector().Z) < .99f
			|| PuzzleOne->GetMeterAction()->GetInteractionHoldDuration_Implementation(Player.Get()) < 1.f)
		{
			FailProbe(TEXT("P1 rotor power, horizontal axis, distance or observation hold failed")); return;
		}
		UE_LOG(LogTemp, Display, TEXT("UTILITY_METER PASS stopped_off=1 rotates_on=1 horizontal=1 distance_cull=1 observation_hold=1"));
		// 공용 회로를 분리하고 전원 전후를 비교해야 계량기를 증거로 남긴다.
		const FIGMissingFloorNarrativeSnapshot BeforeExperiment = Narrative->GetSnapshot();
		const FTransform CommonSwitchBefore = WorldScene->GetCommonBreakerToggle()->GetRelativeTransform();
		const FTransform UnnamedSwitchBefore = WorldScene->GetUnnamedBreakerToggle()->GetRelativeTransform();
		FIGInteractionContext Experiment;
		Experiment.Interactor = Player.Get();
		PuzzleOne->SetHourActive(false);
		PuzzleOne->GetCommonLightAction()->CompleteInteraction_Implementation(Experiment);
		WorldScene->SetFixtureLive(0, true, true);
		if (!WorldScene->AreCommonInspectionLightsOff()) { FailProbe(TEXT("낮의 공용 전원 차단 또는 발광 상태 불일치")); return; }
		PuzzleOne->GetCommonLightAction()->CompleteInteraction_Implementation(Experiment);
		if (WorldScene->AreCommonInspectionLightsOff()) { FailProbe(TEXT("낮의 공용 전원 복구 실패")); return; }
		UE_LOG(LogTemp, Display, TEXT("CIRCUIT_POWER PASS daylight=1 emissive=1 override_guard=1 near60=1 far4=1 phase_kept=1"));
		PuzzleOne->SetHourActive(true);
		PuzzleOne->GetMeterAction()->CompleteInteraction_Implementation(Experiment);
		if (Narrative->HasSource(EIGMissingFloorTruth::LivedUpstairs, EIGMissingFloorSource::MeterFifthDial))
		{
			FailProbe(TEXT("P1 filed meter evidence without separating the common circuit")); return;
		}
		PuzzleOne->GetCommonLightAction()->CompleteInteraction_Implementation(Experiment);
		PuzzleOne->GetMeterAction()->CompleteInteraction_Implementation(Experiment);
		PuzzleOne->GetBreakerAction()->CompleteInteraction_Implementation(Experiment);
		if (!WorldScene->GetCommonBreakerToggle()->GetRelativeLocation().Equals(CommonSwitchBefore.GetLocation(), .01f)
			|| !WorldScene->GetUnnamedBreakerToggle()->GetRelativeLocation().Equals(UnnamedSwitchBefore.GetLocation(), .01f)
			|| WorldScene->GetCommonBreakerToggle()->GetRelativeRotation().Equals(CommonSwitchBefore.Rotator(), .1f)
			|| WorldScene->GetUnnamedBreakerToggle()->GetRelativeRotation().Equals(UnnamedSwitchBefore.Rotator(), .1f)
			|| WorldScene->GetFifthMeterDisc()->Mobility != EComponentMobility::Movable)
		{
			FailProbe(TEXT("P1 switch or meter presentation cannot move")); return;
		}
		if (Narrative->HasSource(EIGMissingFloorTruth::LivedUpstairs, EIGMissingFloorSource::MeterFifthDial))
		{
			FailProbe(TEXT("P1 switch alone completed the experiment")); return;
		}
		PuzzleOne->GetMeterAction()->CompleteInteraction_Implementation(Experiment);
		if (!Narrative->HasSource(EIGMissingFloorTruth::LivedUpstairs, EIGMissingFloorSource::MeterFifthDial)
			|| Narrative->HasTruth(EIGMissingFloorTruth::LivedUpstairs))
		{
			FailProbe(TEXT("P1 requires both observations and an independent reading sheet")); return;
		}
		PuzzleOne->GetBreakerAction()->CompleteInteraction_Implementation(Experiment);
		PuzzleOne->GetCommonLightAction()->CompleteInteraction_Implementation(Experiment);
		PuzzleOne->SetHourActive(false);
		Narrative->RestoreSnapshot(BeforeExperiment);
		UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_P1_EXPERIMENT PASS isolation=1 off_on=1 reversible=1"));
		// 기록 하나만으로는 결론을 내릴 수 없다.
		Narrative->RegisterTruthSource(
			EIGMissingFloorTruth::LivedUpstairs,
			EIGMissingFloorSource::MeterFifthDial);
		if (Narrative->HasTruth(EIGMissingFloorTruth::LivedUpstairs))
		{
			FailProbe(TEXT("T1 confirmed from a single evidence record"));
			return;
		}
		Narrative->RegisterTruthSource(
			EIGMissingFloorTruth::LivedUpstairs,
			EIGMissingFloorSource::MeterReadingSheet);
		if (!Narrative->HasTruth(EIGMissingFloorTruth::LivedUpstairs))
		{
			FailProbe(TEXT("T1 did not confirm after crossing both records"));
			return;
		}
		// 마지막 선택이 관계없는 진실로 열리면 안 된다.
		if (Narrative->IsFinalChoiceUnlocked())
		{
			FailProbe(TEXT("final choice unlocked without T6/T7/T9"));
			return;
		}
		// 확인은 래치하지 않고 매번 파생한다. 기록을 지우면 진실도 함께 사라져야 한다.
		FIGMissingFloorNarrativeSnapshot Stripped = Narrative->GetSnapshot();
		for (FIGMissingFloorTruthRecord& Record : Stripped.Truths)
		{
			Record.SourceIds.Reset();
		}
		Narrative->RestoreSnapshot(Stripped);
		if (Narrative->HasTruth(EIGMissingFloorTruth::LivedUpstairs))
		{
			FailProbe(TEXT("T1 survived a snapshot with no evidence records"));
			return;
		}
		ProbeStep = EProbeStep::SealContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::SealContract:
	{
		const AIGPrologueWorldScene* SealedScene = WorldScene.Get();
		if (!SealedScene || !NightPhase)
		{
			FailProbe(TEXT("night phase did not arm with the stage"));
			return;
		}
		// 시간이 유지되고 있어야 하고, 셔터가 있어야 하고, 해제 태그가 실제로 등록되어 있어야 한다.
		// 등록되지 않은 태그는 봉쇄한 입구가 조용히 열리게 둔다.
		if (!NightPhase->IsHourActive() || !SealedScene->IsTheHourSealed())
		{
			FailProbe(TEXT("the hour did not seal the building"));
			return;
		}
		if (!SealedScene->HasNightSealGeometry())
		{
			FailProbe(TEXT("connector night gate geometry is missing"));
			return;
		}
		if (!FGameplayTag::RequestGameplayTag(
			FName(TEXT("State.MissingFloor.Night.MorningCame")), false).IsValid())
		{
			FailProbe(TEXT("night release tag is not registered in DefaultGameplayTags"));
			return;
		}
		// 아침은 어떤 길로 오든 같은 출구여야 한다.
		NightPhase->CompleteNightGoal();
		NightPhase->ConcludeNight();
		if (NightPhase->IsHourActive() || SealedScene->IsTheHourSealed())
		{
			FailProbe(TEXT("completing the night goal did not release the seal"));
			return;
		}
		// 사냥 단계를 위해 다시 봉쇄한다. 이 프로브의 나머지가 재는 건 존재의 규칙이다.
		NightPhase->BeginTheHour(1);
		if (!SealedScene->IsTheHourSealed())
		{
			FailProbe(TEXT("the hour could not be re-armed after dawn"));
			return;
		}
		ProbeStep = EProbeStep::MaskingContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::MaskingContract:
	{
		// 동기 계약: 전역 마스킹은 작은 소리를 통째로 삼키고, 냉장고 포켓은 주변을 가리고,
		// 가려지지 않은 보고는 음량을 반경으로 옮긴다.
		NoiseSubsystem->SetGlobalMasking(0.4f);
		const FIGNoiseEvent Masked = NoiseSubsystem->ReportNoise(
			Entity->GetActorLocation() + FVector(120.0f, 0.0f, 0.0f), 0.3f);
		NoiseSubsystem->SetGlobalMasking(0.0f);
		if (Masked.Loudness > 0.0f)
		{
			FailProbe(TEXT("global masking failed to swallow a 0.3 sound"));
			return;
		}
		// 험의 중심이 아니라 냉장고에 서서 잰다. 플레이어는 좌표를
		// 보고 숨지 않는다 — 기계를 보고 숨는다. 둘이 갈라지면
		// 여기서 걸린다.
		if (!WorldScene.IsValid()
			|| NoiseSubsystem->GetMaskingAt(
				WorldScene->GetFridgeLocation()) <= 0.0f)
		{
			FailProbe(TEXT("fridge hum pocket does not cover the fridge"));
			return;
		}

		// 첫 미끼: 존재에서 조금 기어가면 닿는 거리의 적당한 소리 하나.
		ProbeNoiseLocation =
			Entity->GetActorLocation() + FVector(0.0f, -40.0f, 0.0f)
			+ FVector(260.0f, 0.0f, 0.0f);
		EmitProbeNoise();
		ProbeStep = EProbeStep::InvestigateOnFirstSound;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::InvestigateOnFirstSound:
		if (Entity->GetListenerState() == EIGListenerState::Investigating
			|| Entity->GetListenerState() == EIGListenerState::Holding)
		{
			const UIGMissingFloorAudioSubsystem* AudioDirector =
				GetWorld()->GetSubsystem<UIGMissingFloorAudioSubsystem>();
			if (!AudioDirector
				|| AudioDirector->GetThreatState()
					!= EIGAudioThreatState::Investigating)
			{
				FailProbe(TEXT("M6 score did not follow investigation state"));
				return;
			}
			EmitProbeNoise();
			ProbeStep = EProbeStep::ChaseOnSecondSound;
			StepDeadlineSeconds = 0.0f;
			break;
		}
		if (StepDeadlineSeconds > 3.0f)
		{
			FailProbe(TEXT("first sound did not trigger Investigating"));
		}
		break;

	case EProbeStep::ChaseOnSecondSound:
		if (Entity->GetListenerState() == EIGListenerState::Chasing)
		{
			const UIGMissingFloorAudioSubsystem* AudioDirector =
				GetWorld()->GetSubsystem<UIGMissingFloorAudioSubsystem>();
			if (!AudioDirector
				|| AudioDirector->GetThreatState()
					!= EIGAudioThreatState::Chasing)
			{
				FailProbe(TEXT("M6 score did not follow chase state"));
				return;
			}
			// 접촉: 플레이어를 추격자에게 넘긴다.
			if (AIGPlayerCharacter* PlayerCharacter = Player.Get())
			{
				PlayerCharacter->TeleportTo(
					Entity->GetActorLocation()
						+ Entity->GetActorForwardVector() * 70.0f,
					PlayerCharacter->GetActorRotation(),
					false,
					true);
			}
			ProbeStep = EProbeStep::CaptureOnTouch;
			StepDeadlineSeconds = 0.0f;
			break;
		}
		if (StepDeadlineSeconds > 3.0f)
		{
			FailProbe(TEXT("second sound did not escalate to Chasing"));
		}
		break;

	case EProbeStep::CaptureOnTouch:
		if (NightLoop->GetCaptureCount() >= 1)
		{
			ProbeStep = EProbeStep::ResetAfterCapture;
			StepDeadlineSeconds = 0.0f;
			break;
		}
		if (StepDeadlineSeconds > 5.0f)
		{
			FailProbe(TEXT("touch did not capture the player"));
		}
		break;

	case EProbeStep::ResetAfterCapture:
	{
		AIGPlayerCharacter* PlayerCharacter = Player.Get();
		// 침대로 돌려보내지 않는다. 지나온 길에서, 그런 자리가 없으면 잡힌 자리에서
		// 깬다(§5.4). 감독이 고른 그 자리에 서 있어야 한다.
		const bool bPlayerAtWake =
			PlayerCharacter
			&& FVector::Dist2D(
				PlayerCharacter->GetActorLocation(),
				NightLoop->GetLastWakeLocation()) <= 40.0f;
		const bool bTierRaised = Entity->GetAggressionTier() == 1;
		const bool bCaptureHandprintLeft =
			NightLoop->GetCaptureHandprintCount() >= 1;
		const bool bWakeRecoveryFinished =
			!NightLoop->IsCaptureResetInFlight();
		const bool bInputRestored =
			PlayerCharacter && PlayerCharacter->InputEnabled();
		const bool bMercyNoteReady =
			!bMercyNoteProbeRequested
			|| (NightLoop->IsMercyNoteVisible()
				&& !NightLoop->IsMercyNoteSliding()
				&& FVector::Dist(
					NightLoop->GetMercyNoteLocation(),
					AIGNightLoopDirector::GetMercyNoteRestLocation()) <= 1.0f);
		if (bPlayerAtWake
			&& bTierRaised
			&& bCaptureHandprintLeft
			&& bWakeRecoveryFinished
			&& bInputRestored
			&& bMercyNoteReady)
		{
			if (bMercyNoteProbeRequested)
			{
				UE_LOG(
					LogTemp,
					Display,
					TEXT("MISSINGFLOOR_M65_MERCY_NOTE PASS: "
						"capture=5 slide=1 world_note=1 ui=0"));
			}
			ProbeStep = EProbeStep::MercyNetContract;
			StepDeadlineSeconds = 0.0f;
			break;
		}
		if (StepDeadlineSeconds > 6.0f)
		{
			if (bMercyNoteProbeRequested)
			{
				FailProbe(FString::Printf(
					TEXT("reset incomplete (atWake=%d tier=%d handprints=%d recovery=%d input=%d mercy=%d)"),
					bPlayerAtWake ? 1 : 0,
					Entity->GetAggressionTier(),
					NightLoop->GetCaptureHandprintCount(),
					bWakeRecoveryFinished ? 1 : 0,
					bInputRestored ? 1 : 0,
					bMercyNoteReady ? 1 : 0));
			}
			else
			{
				FailProbe(FString::Printf(
					TEXT("reset incomplete (atWake=%d tier=%d handprints=%d recovery=%d input=%d)"),
					bPlayerAtWake ? 1 : 0,
					Entity->GetAggressionTier(),
					NightLoop->GetCaptureHandprintCount(),
					bWakeRecoveryFinished ? 1 : 0,
					bInputRestored ? 1 : 0));
			}
		}
		break;
	}

	case EProbeStep::MercyNetContract:
	{
		// §20.3의 자동 안전망 둘. 증명해야 할 성질은 이것들이 소음이 아니라 자비가 되게 하는 것들이다.
		// 걷기가 아니라 배움에 반응하고, 뭔가를 배우는 순간 물러나고,
		// 같은 넛지를 연속으로 두 번 하지 않으며, 답을 말해 주지 않는다.
		AIGMissingFloorMercyDirector* MercyActor = Mercy.Get();
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		if (!MercyActor || !Narrative)
		{
			FailProbe(TEXT("mercy director or narrative missing"));
			return;
		}
		if (!FMath::IsNearlyEqual(
				AIGMissingFloorMercyDirector::StuckResponseSeconds,
				90.0f,
				0.01f)
			|| AIGMissingFloorMercyDirector::ResetsForEnvironmentHint != 2)
		{
			FailProbe(TEXT("§20.3 thresholds drifted from 90 s and 2 resets"));
			return;
		}

		// 종이가 문 밑에서 나오는 데 1초쯤 걸리니, 분리 판정은 다 자리 잡은 뒤에야 물을 수 있다.
		// 미끄러지는 중에 재면 둘 다 아직 문턱에 있는 두 쪽지를 비교하는 셈이다.
		if (bMercyNetsFired)
		{
			if (MercyActor->IsNoteSliding())
			{
				if (StepDeadlineSeconds > 6.0f)
				{
					FailProbe(TEXT("the note never finished sliding"));
				}
				break;
			}
			// 두 쪽지 모두 멈춘 상태다. 다섯 번 포획 쪽지가 정해진 자리에 놓이는 걸 M6.5 계약이 고정하니
			// 그것과 비교한다.
			const float SettledSeparation = FVector::Dist2D(
				MercyActor->GetNoteLocation(),
				AIGNightLoopDirector::GetMercyNoteRestLocation());
			if (SettledSeparation < 20.0f)
			{
				FailProbe(FString::Printf(
					TEXT("the two notes rest %.1f cm apart and overlap"),
					SettledSeparation));
				return;
			}
			UE_LOG(
				LogTemp,
				Display,
				TEXT("MISSINGFLOOR_MERCY PASS: 90s clock, 2-reset hint, "
					"responses=%d never repeating, note rests %.1f cm clear of "
					"the five-capture note, stands down on a new source"),
				MercyActor->GetResponseCount(),
				SettledSeparation);
			if (AIGPlayerCharacter* PlayerCharacter = Player.Get())
			{
				PlayerCharacter->TeleportTo(
					AIGNightOneBeatDirector::GetSightingZoneCenter(),
					PlayerCharacter->GetActorRotation(),
					false,
					true);
			}
			ProbeStep = EProbeStep::RecordingRuleContract;
			StepDeadlineSeconds = 0.0f;
			break;
		}

		// 여기까지 오게 한 리셋이 첫 번째였다. §20.3-1은 그 사이 배운 게 없는 연속 두 번을 요구하니
		// 딱 한 번 더 일어나야 작동한다.
		const int32 HintsBefore = MercyActor->GetResetHintCount();
		MercyActor->NotifyCaptureReset();
		const int32 HintsAfter = MercyActor->GetResetHintCount();
		if (HintsAfter != HintsBefore + 1)
		{
			FailProbe(FString::Printf(
				TEXT("two consecutive resets did not add observation material "
					"(%d -> %d)"),
				HintsBefore,
				HintsAfter));
			return;
		}

		// 번갈아 나오기: 같은 넛지가 연달아 두 번 나오면 플레이어가 무시하는 법을 배운다.
		// 세 번 연속 요청해도 반복이 나오면 안 되고, 일부 반응만 가능한 밤에는
		// 순환이 멈추지 않고 넘어가야 한다.
		// 이 검사는 밤1에서 돈다. 벽에 귀를 대는 위층 사람은 밤3의 5층 벽이라 나오면 틀렸고,
		// 메모를 쓴 밤1에는 배관만 남으므로 그때의 되풀이만 허용한다.
		EIGMercyResponse PreviousKind = MercyActor->GetLastResponse();
		for (int32 Attempt = 0; Attempt < 3; ++Attempt)
		{
			const int32 ResponsesBefore = MercyActor->GetResponseCount();
			if (!MercyActor->ForceWorldResponseForTesting()
				|| MercyActor->GetResponseCount() != ResponsesBefore + 1
				|| MercyActor->GetLastResponse() == EIGMercyResponse::None)
			{
				FailProbe(FString::Printf(
					TEXT("the world would not respond on attempt %d"),
					Attempt));
				return;
			}
			const EIGMercyResponse Kind = MercyActor->GetLastResponse();
			if (Kind == EIGMercyResponse::EarToWall
				|| PreviousKind == EIGMercyResponse::EarToWall)
			{
				FailProbe(TEXT("ear-to-wall fired on a night without the fifth-floor wall"));
				return;
			}
			const bool bOnlyPipesLeft =
				Kind == EIGMercyResponse::PipeCry && MercyActor->IsNoteDelivered();
			if (Kind == PreviousKind && !bOnlyPipesLeft)
			{
				FailProbe(TEXT("the same nudge fired twice running"));
				return;
			}
			PreviousKind = Kind;
		}

		// 쪽지는 밤에 한 번이다. 다시 요청해도 두 번째 용지가 나오면 안 된다.
		if (!MercyActor->IsNoteDelivered())
		{
			FailProbe(TEXT("the note never came under the door"));
			return;
		}

		// 그리고 핵심 성질: 하나라도 배우면 두 안전망이 모두 물러난다.
		// 이게 없으면 진전을 내고 있는 플레이어도 넛지를 받아서
		// 게임이 자기를 지켜보지 않는 것처럼 느껴진다.
		Narrative->RegisterTruthSource(
			EIGMissingFloorTruth::LivedUpstairs,
			EIGMissingFloorSource::MeterReadingSheet);
		MercyActor->NotifyCaptureReset();
		const bool bStandsDownOnProgress =
			MercyActor->GetResetHintCount() == HintsAfter;
		if (!bStandsDownOnProgress)
		{
			FailProbe(TEXT("a new source did not stand the reset net down"));
			return;
		}

		// 동기 검사는 전부 증명됐다. 종이는 아직 움직이고 있으니,
		// 이 단계는 멈출 때까지 다시 들어와서 그다음에 분리를 잰다.
		bMercyNetsFired = true;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::RecordingRuleContract:
	{
		// §5.5. 이 규칙은 임무 하나와 예외 하나뿐이고, 둘 다 참이어야 절정 전체가 의미를 잃지 않는다:
		// 유담이 낸 소리는 남고, 위층 사람의 소리는 남지 않으며, 빈 구간은 지운 소리와 정확히 같은 길이다.
		UIGRecordingSubsystem* Recording =
			GetWorld()->GetSubsystem<UIGRecordingSubsystem>();
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		if (!Recording || !Narrative)
		{
			FailProbe(TEXT("recording subsystem or narrative missing"));
			return;
		}
		if (Narrative->IsNightFourWallOpened())
		{
			FailProbe(TEXT("the wall is already open before night four"));
			return;
		}

		// 유담의 소리 둘이 위층 사람의 소리 하나를 사이에 둔다.
		Recording->ClearTake();
		Recording->RecordForTesting(0.5f, 0.15f, /*bFromEntity=*/false);
		Recording->RecordForTesting(2.0f, 1.00f, /*bFromEntity=*/true);
		Recording->RecordForTesting(4.0f, 0.15f, /*bFromEntity=*/false);
		const bool bHerSoundsKept = Recording->GetSurvivingCount() == 2;
		const bool bHisSoundRefused = Recording->GetSuppressedCount() == 1;
		// 정확히 그 길이만큼의 무음: 최대 음량의 노크는 표가 허용하는 가장 긴 공백을 남기고,
		// 테이프는 그 1초까지 전부 설명할 수 있어야 한다.
		const float Gap = Recording->GetSuppressedSeconds();
		const bool bGapIsExact = FMath::IsNearlyEqual(Gap, 2.10f, 0.01f);
		const bool bPlaysBack =
			Recording->PlayBack(FVector(0.0f, 0.0f, 1000.0f));
		if (!bHerSoundsKept || !bHisSoundRefused || !bGapIsExact || !bPlaysBack)
		{
			FailProbe(FString::Printf(
				TEXT("§5.5 rule drifted: kept=%d refused=%d gap=%.2fs played=%d"),
				Recording->GetSurvivingCount(),
				Recording->GetSuppressedCount(),
				Gap,
				bPlaysBack ? 1 : 0));
			return;
		}

		// 유일한 예외. 밤4에 벽을 열면 규칙이 풀리고,
		// 기계가 남기는 첫 소리가 엔딩 A가 보고하는 소리가 된다.
		Narrative->SetNightIndex(4);
		Narrative->SetNightFourWallOpened(true);
		if (!Recording->IsRuleLifted())
		{
			FailProbe(TEXT("the wall opened and the rule did not lift"));
			return;
		}
		Recording->ClearTake();
		Recording->RecordForTesting(0.5f, 1.00f, /*bFromEntity=*/true);
		const bool bLiftedKeepsHim =
			Recording->GetSuppressedCount() == 0
			&& Recording->GetSurvivingCount() == 1;
		// 프로브가 발견한 상태 그대로 밤을 되돌려 놓는다. 뒤 단계가 그 밤을 이어받는다.
		Narrative->ResetNightFourForRetry();
		Narrative->SetNightIndex(1);
		Recording->ClearTake();
		if (!bLiftedKeepsHim)
		{
			FailProbe(TEXT("the lifted rule still refused his sound"));
			return;
		}
		if (Recording->IsRuleLifted())
		{
			FailProbe(TEXT("the rule stayed lifted after the night was reset"));
			return;
		}

		UE_LOG(
			LogTemp,
			Display,
			TEXT("MISSINGFLOOR_RECORDING PASS: her sounds kept, his refused, "
				"%.2fs of exact silence, lifted once by the night-four wall"),
			Gap);

		ProbeStep = EProbeStep::Night1SightingStage;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::Night1SightingStage:
	{
		const bool bStaged = NightOneBeats && NightOneBeats->IsSightingStaged();
		const bool bOnLanding =
			FVector::Dist(
				Entity->GetActorLocation(),
				AIGNightOneBeatDirector::GetSightingStagePoint()) <= 250.0f;
		if (bStaged && bOnLanding)
		{
			// 위층 사람을 지나 서쪽 계단으로 내려선다.
			if (AIGPlayerCharacter* PlayerCharacter = Player.Get())
			{
				PlayerCharacter->TeleportTo(
					AIGNightOneBeatDirector::GetSightingPassPoint(),
					PlayerCharacter->GetActorRotation(),
					false,
					true);
			}
			ProbeStep = EProbeStep::Night1SightingRestore;
			StepDeadlineSeconds = 0.0f;
			break;
		}
		if (StepDeadlineSeconds > 4.0f)
		{
			FailProbe(FString::Printf(
				TEXT("sighting did not stage (staged=%d onLanding=%d)"),
				bStaged ? 1 : 0,
				bOnLanding ? 1 : 0));
		}
		break;
	}

	case EProbeStep::Night1SightingRestore:
	{
		const bool bCompleted =
			NightOneBeats && NightOneBeats->HasSightingCompleted();
		const bool bBackOnRoute =
			FVector::Dist(
				Entity->GetActorLocation(),
				FVector(-180.0f, -305.0f, 960.0f)) <= 320.0f;
		if (bCompleted && !bBackOnRoute && Player.IsValid()
			&& FVector::DistSquared(Player->GetActorLocation(), AIGNightOneBeatDirector::GetSightingPassPoint()) < FMath::Square(90.0f))
		{
			// 두 단 아래에서 계속 서 있으면 위층 사람이 순찰로 돌아가는 대신 검사자의 숨소리를 따라온다.
			// 지나간 것을 확인한 뒤 3층 복도로 내려간다. 위층 사람이 계단을 기어 올라가는 동안에는 건드리지 않는다.
			Player->GetCharacterMovement()->StopMovementImmediately();
			const float HalfHeight = Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			const FVector Below = AIGPrologueWorldScene::GetStairDoorwayFeet(2) + FVector(150.0f, 0.0f, HalfHeight + 2.0f);
			CaptureTeleportPlayer(Below, 0.0f, 0.0f);
			Player->GetCharacterMovement()->StopMovementImmediately();
		}
		if (bCompleted && bBackOnRoute)
		{
			// 402호를 먼저 지나도 노크는 소화기 이후 방문을 기다린다.
			CaptureTeleportPlayer(FVector(-30, -300, 998), 0, 0);
			for (TActorIterator<AIGZoneTrigger> It(GetWorld()); It; ++It)
			{
				if (It->RequiredNarrativeBeat == FName(TEXT("Night1.Extinguisher")) && It->WasTriggered())
				{
					FailProbe(TEXT("402호 노크가 선행 사건 전에 소모됨"));
					return;
				}
			}
			// 강제 튜토리얼: 소화기함 앞에 선다.
			if (AIGPlayerCharacter* PlayerCharacter = Player.Get())
			{
				PlayerCharacter->TeleportTo(
					FVector(232.0f, -290.0f, 1010.0f),
					PlayerCharacter->GetActorRotation(),
					false,
					true);
			}
			ProbeStep = EProbeStep::Night1Extinguisher;
			StepDeadlineSeconds = 0.0f;
			break;
		}
		// 유담이 지나간 순간 위층 사람이 참에서 막 듣기 시작했을 수 있다. 두드림(2.1초)과 듣기
		// (티어 1에서 6초)를 다 마치고 계단을 기어 오르는 시간까지 기다린다.
		if (StepDeadlineSeconds > 16.0f)
		{
			const FVector At = Entity->GetActorLocation();
			FailProbe(FString::Printf(
				TEXT("sighting cameo did not end (completed=%d back=%d state=%d at=(%.0f,%.0f,%.0f) grace=%d)"),
				bCompleted ? 1 : 0,
				bBackOnRoute ? 1 : 0,
				static_cast<int32>(Entity->GetListenerState()),
				At.X, At.Y, At.Z,
				Entity->IsInCaptureGrace() ? 1 : 0));
		}
		break;
	}

	case EProbeStep::Night1Extinguisher:
	{
		const AIGPrologueWorldScene* SceneNow = WorldScene.Get();
		const bool bDropped =
			SceneNow && SceneNow->IsCorridorExtinguisherDropped();
		const bool bBeatFired =
			NightOneBeats && NightOneBeats->HasExtinguisherBeatFired();
		// CaptureHold도 덜컹거림을 들었다는 증거다. 소음 옆에 서 있다가 잡히는 것도
		// 튜토리얼이 인정하는 또 하나의 결과다.
		const EIGListenerState State = Entity->GetListenerState();
		const bool bReacted =
			State == EIGListenerState::Investigating
			|| State == EIGListenerState::Holding
			|| State == EIGListenerState::Chasing
			|| State == EIGListenerState::CaptureHold;
		if (bDropped && bBeatFired && bReacted)
		{
			CaptureTeleportPlayer(FVector(-30, -300, 998), 0, 0);
			if (!GetNarrative()->HasBeatPlayed(FName(TEXT("Night1.Unit402Knock"))))
			{
				FailProbe(TEXT("소화기 이후 재방문에서 402호 노크 누락"));
				return;
			}
			UE_LOG(LogTemp, Display, TEXT("NIGHT1_SEQUENCE PASS early_visit_retained=1 return_knock=1"));
			if (!NightPhase)
			{
				FailProbe(TEXT("night phase missing for the cycle contract"));
				return;
			}
			// 목표 출구로 밤1을 끝내고 낮을 확인한다.
			NightPhase->CompleteNightGoal();
			NightPhase->ConcludeNight();
			ProbeStep = EProbeStep::DayNightCycle;
			StepDeadlineSeconds = 0.0f;
			break;
		}
		if (StepDeadlineSeconds > 6.0f)
		{
			FailProbe(FString::Printf(
				TEXT("extinguisher beat incomplete (dropped=%d fired=%d state=%d)"),
				bDropped ? 1 : 0,
				bBeatFired ? 1 : 0,
				static_cast<int32>(State)));
		}
		break;
	}

	case EProbeStep::DayNightCycle:
	{
		const AIGPrologueWorldScene* SceneNow = WorldScene.Get();
		const bool bDay = NightPhase && !NightPhase->IsHourActive();
		const bool bUnsealed = SceneNow && !SceneNow->IsTheHourSealed();
		const bool bEntityAsleep = Entity->IsDormant();
		if (bDay && bUnsealed && bEntityAsleep)
		{
			// 낮은 유지된다. 잠자리에 들고, 밤2가 추격자가 다시 깨어난 채 시작하는지 확인한다.
			if (!SleepTarget || !Unit401Door)
			{
				FailProbe(TEXT("sleep target missing"));
				return;
			}
			FIGInteractionContext SleepContext;
			SleepContext.Interactor = Player.Get();
			SleepContext.HoldProgress = 1.0f;
			const FText BeforeConversation = NightPhase->GetObjectiveText();
			SleepContext.TargetActor = Unit401Door;
			IIGInteractable::Execute_CompleteInteraction(Unit401Door, SleepContext);
			if (!GetNarrative()->HasBeatPlayed(AIGNightPhaseDirector::DayConversationBeatId(1))
				|| NightPhase->GetObjectiveText().EqualTo(BeforeConversation)
				|| !NightPhase->GetObjectiveText().EqualTo(
					NSLOCTEXT("IGMissingFloor", "ArrivalObjectiveSleep", "403호로 돌아가서 자기")))
			{
				FailProbe(TEXT("401호 대화를 마쳐도 낮 목표가 취침으로 바뀌지 않음"));
				return;
			}
			UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_DAYOBJECTIVE PASS: 401호 대화 뒤 취침 안내"));
			SleepContext.TargetActor = SleepTarget;
			IIGInteractable::Execute_CompleteInteraction(
				SleepTarget, SleepContext);

			UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
			const bool bNightTwo =
				NightPhase->IsHourActive()
				&& Narrative
				&& Narrative->GetNightIndex() == 2
				&& !Entity->IsDormant();
			if (!bNightTwo)
			{
				FailProbe(TEXT("sleeping did not begin night 2"));
				return;
			}
			ProbeStep = EProbeStep::NightTwoDoorBeatContract;
			StepDeadlineSeconds = 0.0f;
			break;
		}
		if (StepDeadlineSeconds > 4.0f)
		{
			FailProbe(FString::Printf(
				TEXT("dawn incomplete (day=%d unsealed=%d asleep=%d)"),
				bDay ? 1 : 0,
				bUnsealed ? 1 : 0,
				bEntityAsleep ? 1 : 0));
		}
		break;
	}

	case EProbeStep::NightTwoDoorBeatContract:
	{
		// §8 비트 2-1. 이 비트는 밤2에 요청 없이 스스로 걸어 두고, 403호 밖에 형체를 세우고,
		// 노크 세 번을 테이프에 남겨야 한다. §5.5의 아침 재생이 그 거부를 근거로 만들어졌다.
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		UIGRecordingSubsystem* Recording =
			GetWorld()->GetSubsystem<UIGRecordingSubsystem>();
		AIGMissingFloorEvidence* Peephole =
			NightTwoBeats ? NightTwoBeats->GetPeephole() : nullptr;
		if (!NightTwoBeats || !Narrative || !Recording || !Peephole)
		{
			FailProbe(TEXT("§8 비트 2-1 director or its peephole is missing"));
			return;
		}
		if (NightTwoBeats->HasPlayed())
		{
			FailProbe(TEXT("the door beat played before night two armed it"));
			return;
		}

		// 폰은 플레이어의 동사라서 프로브가 플레이어 역을 한다:
		// 녹음을 걸어 두고, 비트가 인내심을 기다리지 않고 돌게 한다.
		Recording->ClearTake();
		Recording->StartRecording();
		NightTwoBeats->AdvanceForTesting();

		if (!NightTwoBeats->HasPlayed()
			|| NightTwoBeats->GetStage() != EIGNightTwoBeatStage::Spent)
		{
			FailProbe(FString::Printf(
				TEXT("§8 비트 2-1 did not finish: stage=%d knocks=%d"),
				static_cast<int32>(NightTwoBeats->GetStage()),
				NightTwoBeats->GetKnockCount()));
			return;
		}
		// 노크 한 번으로 유담을 문까지 불러오고, 문 너머로 세 번, 그다음 끌리는 소리.
		if (NightTwoBeats->GetKnockCount() != 3)
		{
			FailProbe(FString::Printf(
				TEXT("§8 비트 2-1 played %d of its 3 cues"),
				NightTwoBeats->GetKnockCount()));
			return;
		}
		if (!NightTwoBeats->WasRecordingDuringAnswer())
		{
			FailProbe(TEXT("the armed phone was not running for the answer"));
			return;
		}
		// 형체는 빌려 온 것이다. 복도 경로로 돌아와 있어야 한다.
		// 안 그러면 밤2 순찰이 한 시간 내내 문 하나 밖에서 두 점을 왕복한다.
		if (NightTwoBeats->IsFigureAtDoor())
		{
			FailProbe(TEXT("the figure stayed at the door after the beat"));
			return;
		}
		// §5.5의 보상: 위층 사람의 노크가 기록에 있고 하나도 빠짐없이 거부된다.
		// 최대 음량의 3연타는 음량 표에서 2.10초이고, 아침의 공백이 정확히 그만큼이다.
		const int32 Suppressed = Recording->GetSuppressedCount();
		const float SuppressedSeconds = Recording->GetSuppressedSeconds();
		if (Suppressed < 2 || Suppressed != Recording->GetRecordedCount())
		{
			FailProbe(FString::Printf(
				TEXT("the door beat left %d of %d events on the tape"),
				Recording->GetRecordedCount() - Suppressed,
				Recording->GetRecordedCount()));
			return;
		}
		if (SuppressedSeconds < 2.10f)
		{
			FailProbe(FString::Printf(
				TEXT("the triple knock left only %.2fs of silence"),
				SuppressedSeconds));
			return;
		}
		// 한 회차에 한 번. 캡처 리셋이 이걸 점프 스케어로 다시 틀면 안 된다.
		if (!Narrative->HasBeatPlayed(FName(TEXT("Night2.DoorKnock"))))
		{
			FailProbe(TEXT("the door beat did not book itself"));
			return;
		}
		Recording->StopRecording();
		Recording->ClearTake();

		UE_LOG(
			LogTemp,
			Display,
			TEXT("MISSINGFLOOR_N2DOOR PASS: knock at 403, figure staged and "
				"released, 3 cues, %d refused events, %.2fs of silence"),
			Suppressed,
			SuppressedSeconds);

		// 시간대가 문을 열어 둔 관리실 안으로.
		if (AIGPlayerCharacter* PlayerCharacter = Player.Get())
		{
			PlayerCharacter->TeleportTo(
				FVector(170.0f, -150.0f, 92.0f),
				PlayerCharacter->GetActorRotation(),
				false,
				true);
		}
		ProbeStep = EProbeStep::PuzzleTwoContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::PuzzleTwoContract:
	{
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		if (!PuzzleTwo || !Narrative || !PuzzleTwo->ValidateFixtures())
		{
			FailProbe(TEXT("P2 fixtures were not all placed"));
			return;
		}

		AIGMissingFloorEvidence* Carbon = PuzzleTwo->GetCarbonLedger();
		AIGReadableNote* AgentNote = PuzzleTwo->GetAgentMessageNote();
		AIGMissingFloorEvidence* Cctv = PuzzleTwo->GetCctvSelector();
		if (!Carbon || !AgentNote || !Cctv)
		{
			FailProbe(TEXT("P2 interactables unresolved"));
			return;
		}

		FIGInteractionContext Context;
		Context.Interactor = Player.Get();
		Context.HoldProgress = 1.0f;

		// 관리실 자체 밸브: 라이저에 물이 흐르면 책상 소리가 가려진다.
		// 밤3과 밤4가 이 동사 위에 쌓인다. 신중한 플레이어처럼 먼저 열고,
		// 유담이 앉은 자리에서 문지르는 소리가 삼켜지는 걸 증명한다.
		AIGMissingFloorEvidence* BoothValve = PuzzleTwo->GetBoothRiserValve();
		if (!BoothValve || !BoothValve->IsInteractionEnabled())
		{
			FailProbe(TEXT("the booth riser valve was not available on night 2"));
			return;
		}
		Context.TargetActor = BoothValve;
		IIGInteractable::Execute_CompleteInteraction(BoothValve, Context);
		if (!PuzzleTwo->IsBoothValveOpen()
			|| NoiseSubsystem->GetMaskingAt(Carbon->GetActorLocation()) < 0.29f)
		{
			FailProbe(TEXT("the booth valve did not put water over the desk"));
			return;
		}

		// 중간에 손을 떼도 칠한 흔적과 남은 작업 시간이 보존된다.
		Context.TargetActor = Carbon;
		const float FullRubDuration = Carbon->GetInteractionHoldDuration_Implementation(Player.Get());
		Carbon->BeginInteraction_Implementation(Context);
		Context.HoldProgress = .5f;
		Carbon->UpdateInteraction_Implementation(Context);
		Carbon->EndInteraction_Implementation(Context, EIGInteractionEndReason::Cancelled);
		if (!FMath::IsNearlyEqual(Carbon->GetRevealFraction(), 1.f / 6.f, .002f)
			|| !FMath::IsNearlyEqual(Carbon->GetInteractionHoldDuration_Implementation(Player.Get()), FullRubDuration * .5f, .002f)
			|| Carbon->GetCompletedStageCount() != 0 || Carbon->HasBeenExamined())
		{
			FailProbe(TEXT("접수철 중단 후 진행 보존 실패")); return;
		}
		Carbon->BeginInteraction_Implementation(Context);
		Carbon->UpdateInteraction_Implementation(Context);
		Carbon->EndInteraction_Implementation(Context, EIGInteractionEndReason::Cancelled);
		if (!FMath::IsNearlyEqual(Carbon->GetRevealFraction(), .25f, .002f))
		{
			FailProbe(TEXT("접수철 남은 작업 재개 실패")); return;
		}
		Context.HoldProgress = 1.f;
		// 두 줄만 복원했을 때는 증거를 확정하지 않는다.
		IIGInteractable::Execute_CompleteInteraction(Carbon, Context);
		IIGInteractable::Execute_CompleteInteraction(Carbon, Context);
		if (Narrative->HasSource(
			EIGMissingFloorTruth::WasStillAlive,
			EIGMissingFloorSource::CarbonLedgerOriginal))
		{
			FailProbe(TEXT("carbon original filed before the final pass"));
			return;
		}
		// ...그리고 세 번째가 원본을 철한다.
		IIGInteractable::Execute_CompleteInteraction(Carbon, Context);
		if (!FMath::IsNearlyEqual(Carbon->GetRevealFraction(), 1.f)
			|| Carbon->GetInteractionHoldDuration_Implementation(Player.Get()) != 0.f)
		{
			FailProbe(TEXT("복원한 접수철의 읽기 전환 실패")); return;
		}
		// 이미 읽은 증거로 액터를 다시 만들면 복원된 종이와 즉시 읽기가 돌아온다.
		AIGMissingFloorEvidence* RestoredPad = GetWorld()->SpawnActor<AIGMissingFloorEvidence>();
		if (!RestoredPad) { FailProbe(TEXT("접수철 복구 검사 액터 생성 실패")); return; }
		RestoredPad->Configure(Carbon->GetPresentationMesh()->GetStaticMesh(), Carbon->GetPresentationMesh()->GetMaterial(0), FVector::ZeroVector,
			FText::GetEmpty(), FText::GetEmpty(), EIGMissingFloorTruth::WasStillAlive,
			EIGMissingFloorSource::CarbonLedgerOriginal, FullRubDuration, .25f);
		RestoredPad->SetProgressiveStages({FText::GetEmpty(), FText::GetEmpty()});
		const bool bRestored = RestoredPad->ConfigureProgressReveal(
			LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Prototype/Materials/M_ComplaintImpression.M_ComplaintImpression")),
			FVector::ZeroVector, FVector2D(19.8f,27.7f), FText::GetEmpty())
			&& RestoredPad->HasBeenExamined() && FMath::IsNearlyEqual(RestoredPad->GetRevealFraction(), 1.f)
			&& RestoredPad->GetInteractionHoldDuration_Implementation(Player.Get()) == 0.f;
		RestoredPad->Destroy();
		if (!bRestored) { FailProbe(TEXT("저장된 접수철 복원 상태 재구성 실패")); return; }
		UE_LOG(LogTemp, Display, TEXT("BOOTH_RUB_PROGRESS PASS interrupted=1 resumed=1 revealed=1 instant_reread=1 restored=1"));
		if (!Narrative->HasSource(
			EIGMissingFloorTruth::WasStillAlive,
			EIGMissingFloorSource::CarbonLedgerOriginal))
		{
			FailProbe(TEXT("three frottage passes did not restore the original"));
			return;
		}
		if (Narrative->HasTruth(EIGMissingFloorTruth::WasStillAlive))
		{
			FailProbe(TEXT("T7 confirmed from the carbon record alone"));
			return;
		}

		if (Narrative->IsPuzzleSolved(FName(TEXT("P2"))))
		{
			FailProbe(TEXT("P2 completed before comparing the move-out date"));
			return;
		}
		if (AgentNote->IsHidden() || !AgentNote->IsInteractionEnabled())
		{
			FailProbe(TEXT("the printed message must already be on the desk"));
			return;
		}
		Context.TargetActor = AgentNote;
		IIGInteractable::Execute_CompleteInteraction(AgentNote, Context);
		if (!Narrative->HasTruth(EIGMissingFloorTruth::WasStillAlive)
			|| !Narrative->IsPuzzleSolved(FName(TEXT("P2"))))
		{
			FailProbe(TEXT("P2 date comparison did not complete")); return;
		}
		IIGInteractable::Execute_CompleteInteraction(AgentNote, Context);
		// 0.10.0: 장부가 맞춰지면 안쪽 방에서 관리인이 깬다. 이 계약은 그 장면을 접고 예전 2-5를
		// 본다. 깨어나는 장면과 손수레 심부름은 -IGLeftoverProbe가 실제 시간으로 따라간다.
		if (Leftover && !Leftover->SkipNightTwoInnerRoomForTesting())
		{
			FailProbe(TEXT("solving P2 did not wake the inner room"));
			return;
		}
		// §8 밤2는 여기서가 아니라 403호 문에서 끝난다. 복원한 원본이 비트 2-5를 걸어 두는데
		// 시간이 아직 돌고 있어야 한다. 안 그러면 돌아가는 추격이 일어나지 않는다.
		if (!NightPhase->IsHourActive())
		{
			FailProbe(TEXT("restoring the original released her to dawn from the booth"));
			return;
		}
		if (!NightTwoBeats
			|| NightTwoBeats->GetReturnStage()
				!= EIGNightTwoReturnStage::AwaitingExit)
		{
			FailProbe(FString::Printf(
				TEXT("§8 비트 2-5 did not arm on the restored original: stage=%d"),
				NightTwoBeats
					? static_cast<int32>(NightTwoBeats->GetReturnStage())
					: -1));
			return;
		}

		// §14 상시 렌더 금지. 누르기 전에는 채널이 프레임에 아무 비용도 주지 않아야 한다:
		// 렌더 타깃도, 캡처도, 화면도 없다. 유담이 아직 책상에 있을 때 누른다. 모니터가 거기 있기 때문이다.
		AIGCctvChannelFive* Channel = PuzzleTwo->GetCctvChannelFive();
		if (!Channel)
		{
			FailProbe(TEXT("§14 channel five was never built with the booth"));
			return;
		}
		if (Channel->GetState() != EIGCctvChannelState::Idle
			|| Channel->HasFeed()
			|| Channel->IsOnScreen()
			|| Channel->GetCaptureCount() != 0)
		{
			FailProbe(FString::Printf(
				TEXT("§14 상시 렌더 금지 broken before the press: "
					"state=%d feed=%d onscreen=%d captures=%d"),
				static_cast<int32>(Channel->GetState()),
				Channel->HasFeed() ? 1 : 0,
				Channel->IsOnScreen() ? 1 : 0,
				Channel->GetCaptureCount()));
			return;
		}

		// 한 번만 나오는 CCTV 비트는 정확히 한 번만 예약된다.
		Context.TargetActor = Cctv;
		IIGInteractable::Execute_CompleteInteraction(Cctv, Context);
		if (!Narrative->HasBeatPlayed(FName(TEXT("Night2.CCTV"))))
		{
			FailProbe(TEXT("CCTV channel-five beat did not book"));
			return;
		}
		if (!Channel->HasFeed() || !Channel->IsOnScreen())
		{
			FailProbe(TEXT("the fifth button did not put a picture on the monitor"));
			return;
		}
		// CIF, 또는 진단 배율을 곱한 CIF. 배율이 없는 실행에서는 정확히 352×288.
		const FIntPoint Resolution = Channel->GetFeedResolution();
		const FIntPoint ExpectedResolution = Channel->GetExpectedFeedResolution();
		if (Resolution != ExpectedResolution
			|| ExpectedResolution.X % 352 != 0
			|| ExpectedResolution.Y % 288 != 0)
		{
			FailProbe(FString::Printf(
				TEXT("channel five is not a CIF channel: %dx%d expected %dx%d"),
				Resolution.X,
				Resolution.Y,
				ExpectedResolution.X,
				ExpectedResolution.Y));
			return;
		}

		CctvCapturesAtLive = 0;
		CctvCapturesAtDeath = 0;
		bCctvLiveSoundHeard = false;
		bCctvFeedMeasured = false;
		CctvFeedBrightestLuma = 0.0f;
		CctvFeedLitFraction = 0.0f;
		ProbeStep = EProbeStep::CctvChannelContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::NightTwoReturnChaseContract:
	{
		// §8 비트 2-5. 관리실을 나서면 스택이 내려가야 하고, 건물이 소리를 두 번 들어야 한다.
		// 그래야 진짜 AI가 CHASE로 들어선다. 그리고 403호 안에 도착해야만 밤이 끝날 수 있다.
		if (!NightTwoBeats || !NightPhase)
		{
			FailProbe(TEXT("§8 비트 2-5 director disappeared"));
			return;
		}
		if (!NightTwoBeats->HasReturnChaseFired())
		{
			if (StepDeadlineSeconds > 4.0f)
			{
				FailProbe(TEXT("leaving the booth did not drop the material"));
				return;
			}
			break;
		}
		if (NightTwoBeats->GetReturnStage() == EIGNightTwoReturnStage::Chased
			&& !NightPhase->IsHourActive())
		{
			FailProbe(TEXT("night 2 ended while she was still out of 403"));
			return;
		}
		// 추격은 진짜 AI가 소리 둘에 반응한 것이다. 확정할 시간을 잠깐 주고
		// 순찰 중이 아니라 사냥 중인지 확인한다.
		if (StepDeadlineSeconds < 1.5f)
		{
			break;
		}
		const bool bHunting = !Entity->IsDormant()
			&& Entity->GetListenerState() != EIGListenerState::Patrolling;
		if (!bHunting)
		{
			FailProbe(FString::Printf(
				TEXT("the collapse did not move the building: state=%d"),
				static_cast<int32>(Entity->GetListenerState())));
			return;
		}

		// 집. 캡처 리셋으로 여기 텔레포트된 건 인정하지 않는다.
		// 그 경로는 밤에게 나갔다 돌아오는 길을 다시 빚지고 있다.
		if (AIGPlayerCharacter* PlayerCharacter = Player.Get())
		{
			PlayerCharacter->TeleportTo(
				FVector(60.0f, -120.0f, 992.0f),
				PlayerCharacter->GetActorRotation(),
				false,
				true);
		}
		ProbeStep = EProbeStep::NightTwoHomeContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::NightTwoHomeContract:
	{
		if (!NightTwoBeats || !NightPhase)
		{
			FailProbe(TEXT("§8 비트 2-5 director disappeared before dawn"));
			return;
		}
		const bool bHome =
			NightTwoBeats->GetReturnStage() == EIGNightTwoReturnStage::Home;
		if (!bHome || NightPhase->IsHourActive() || !Entity->IsDormant())
		{
			if (StepDeadlineSeconds > 6.0f)
			{
				FailProbe(FString::Printf(
					TEXT("§8 비트 2-5 did not close: home=%d hour=%d dormant=%d"),
					bHome ? 1 : 0,
					NightPhase->IsHourActive() ? 1 : 0,
					Entity->IsDormant() ? 1 : 0));
				return;
			}
			break;
		}

		UE_LOG(
			LogTemp,
			Display,
			TEXT("MISSINGFLOOR_N2CHASE PASS: T7 armed the return, the booth exit "
				"dropped the stack, two sounds moved the building, and 403 "
				"ended the night"));

		ProbeStep = EProbeStep::DayTwoContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::CctvChannelContract:
	{
		AIGCctvChannelFive* Channel =
			PuzzleTwo ? PuzzleTwo->GetCctvChannelFive() : nullptr;
		if (!Channel)
		{
			FailProbe(TEXT("channel five disappeared mid-beat"));
			return;
		}

		// 화면이 살아 있는 동안 복도가 한 번 운다 — 래치한다.
		// 폴링이 발화한 그 프레임에 맞아떨어져야 할 필요가 없게.
		bCctvLiveSoundHeard = bCctvLiveSoundHeard || Channel->HasLiveSoundPlayed();
		if (Channel->GetState() == EIGCctvChannelState::Live)
		{
			CctvCapturesAtLive = Channel->GetCaptureCount();
			// 그림이 아직 남아 있을 때 타깃을 읽는다. 한 번이면 충분하고,
			// 비트는 반복되지 않으니 두 번째 기회는 없다.
			// 누른 뒤 2.80초는 라이브 구간의 0.44 지점이다. 전구가 안정됐고
			// 첫 끊김도 지나서, 측정과 내보낸 프레임이 플레이어가 보는 복도 그대로다.
			if (bCctvFeedProbeRequested && !bCctvFeedMeasured
				&& StepDeadlineSeconds >= 2.80f)
			{
				MeasureCctvFeed(Channel);
			}
		}
		if (Channel->GetState() == EIGCctvChannelState::Collapsing
			&& CctvCapturesAtDeath == 0)
		{
			CctvCapturesAtDeath = Channel->GetCaptureCount();
		}
		if (!Channel->IsSpent())
		{
			// 신호 잡기 0.32 + 라이브 5.60 + 붕괴 0.86 = 채널 6.78초.
			if (StepDeadlineSeconds > 12.0f)
			{
				FailProbe(FString::Printf(
					TEXT("channel five never died: state=%d after %.1fs"),
					static_cast<int32>(Channel->GetState()),
					StepDeadlineSeconds));
				return;
			}
			break;
		}

		// 소진됐다. 비트가 할당한 건 모두 사라져야 한다(§14).
		if (Channel->HasFeed() || Channel->IsOnScreen())
		{
			FailProbe(FString::Printf(
				TEXT("§14 the dead channel is still allocated: "
					"feed=%d onscreen=%d"),
				Channel->HasFeed() ? 1 : 0,
				Channel->IsOnScreen() ? 1 : 0));
			return;
		}
		if (!bCctvLiveSoundHeard)
		{
			FailProbe(TEXT("the corridor never sounded while the picture was up"));
			return;
		}
		// 12 fps로 그림이 떠 있는 5.92초 동안이면 렌더가 71번쯤이다. 범위는 프레임 페이싱을
		// 받아 줄 만큼 넓고, 중요한 두 가지 실패를 잡을 만큼 좁다.
		// 캡처가 꺼져 있거나 매 프레임 돌고 있는 경우다.
		const int32 Captures = Channel->GetCaptureCount();
		if (Captures < 40 || Captures > 110)
		{
			FailProbe(FString::Printf(
				TEXT("channel five captured %d frames; expected about 71 "
					"(12 fps for 5.92 s)"),
				Captures));
			return;
		}
		if (CctvCapturesAtDeath != 0 && Captures != CctvCapturesAtDeath)
		{
			FailProbe(FString::Printf(
				TEXT("the capture kept rendering through the collapse: %d -> %d"),
				CctvCapturesAtDeath,
				Captures));
			return;
		}
		// 1회 한정, 반복 재생 불가 — enforced by the actor, not only by the beat.
		if (Channel->Play())
		{
			FailProbe(TEXT("channel five played a second time"));
			return;
		}

		UE_LOG(
			LogTemp,
			Display,
			TEXT("MISSINGFLOOR_CCTV5 PASS: 352x288 allocated on the press, "
				"%d captures, the corridor sounded once, released on death, "
				"second press refused"),
			Captures);

		if (bCctvFeedProbeRequested)
		{
			// 그림 자체. 실제 RHI가 필요해서 따로 보고하고, 읽은 결과가 검정이면
			// 조용히 넘어가지 않고 FAIL로 보고한다. 전부 검은 캡처는 위의 구조 검사를 전부 만족시킨다.
			const bool bNullRhi =
				FParse::Param(FCommandLine::Get(), TEXT("nullrhi"));
			if (bNullRhi)
			{
				UE_LOG(
					LogTemp,
					Warning,
					TEXT("MISSINGFLOOR_CCTV5_FEED SKIP: -nullrhi renders no "
						"scene capture. Re-run with -RenderOffScreen and no "
						"-nullrhi to measure the picture."));
			}
			else if (!bCctvFeedMeasured)
			{
				UE_LOG(
					LogTemp,
					Error,
					TEXT("MISSINGFLOOR_CCTV5_FEED FAIL: the render target could "
						"not be read while the channel was live"));
			}
			else if (CctvFeedBrightestLuma < 0.08f || CctvFeedLitFraction < 0.02f)
			{
				UE_LOG(
					LogTemp,
					Error,
					TEXT("MISSINGFLOOR_CCTV5_FEED FAIL: the channel rendered "
						"black. brightest=%.4f lit=%.4f"),
					CctvFeedBrightestLuma,
					CctvFeedLitFraction);
			}
			else
			{
				UE_LOG(
					LogTemp,
					Display,
					TEXT("MISSINGFLOOR_CCTV5_FEED PASS: brightest=%.4f "
						"lit=%.4f of the frame"),
					CctvFeedBrightestLuma,
					CctvFeedLitFraction);
			}
		}

		// 관리실에서 연결통로로 나선다. §8 비트 2-5의 붕괴는 플레이어 자신의 위치로 발화하니,
		// 이건 비트를 찔러 보는 게 아니라 집으로 가는 걸음의 시작이다.
		if (AIGPlayerCharacter* PlayerCharacter = Player.Get())
		{
			PlayerCharacter->TeleportTo(
				FVector(190.0f, -300.0f, 92.0f),
				PlayerCharacter->GetActorRotation(),
				false,
				true);
		}
		ProbeStep = EProbeStep::NightTwoReturnChaseContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::DayTwoContract:
	{
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		if (!NightThree || !Narrative || !NightThree->ValidateFixtures())
		{
			FailProbe(TEXT("night-3 fixtures were not all placed"));
			return;
		}

		FIGInteractionContext Context;
		Context.Interactor = Player.Get();
		Context.HoldProgress = 1.0f;

		// 낮 문서가 진실 보드를 채운다. 라벨만으로는 아무도 지목되지 않는다(T2는 수첩이 필요).
		// 출력물은 소음 전쟁과 그 마지막 아침을 둘 다 담고, 일지는 T7과 낮이 있어야 얻는다.
		AIGReadableNote* Labels = NightThree->GetLabelsNote();
		AIGReadableNote* Forum = NightThree->GetForumNote();
		AIGReadableNote* Journal = NightThree->GetJournalNote();
		if (!Labels || !Forum || !Journal)
		{
			FailProbe(TEXT("day papers unresolved"));
			return;
		}
		// 날짜 대조를 마친 다음 낮에는 황순금의 기록을 받을 수 있다.
		if (Journal->IsHidden() == Narrative->HasTruth(EIGMissingFloorTruth::WasStillAlive))
		{
			FailProbe(TEXT("day journal visibility did not follow the date evidence"));
			return;
		}

		Context.TargetActor = Labels;
		IIGInteractable::Execute_CompleteInteraction(Labels, Context);
		IIGInteractable::Execute_CompleteInteraction(Labels, Context);
		Context.TargetActor = Forum;
		IIGInteractable::Execute_CompleteInteraction(Forum, Context);
		IIGInteractable::Execute_CompleteInteraction(Forum, Context);

		if (Narrative->HasTruth(EIGMissingFloorTruth::TenantIdentity))
		{
			FailProbe(TEXT("T2 confirmed from the labels alone"));
			return;
		}

		// 잠자리로: 밤3이 시작된다.
		if (SleepTarget)
		{
			Context.TargetActor = SleepTarget;
			IIGInteractable::Execute_CompleteInteraction(SleepTarget, Context);
		}
		if (!NightPhase || !NightPhase->IsHourActive()
			|| Narrative->GetNightIndex() != 3)
		{
			FailProbe(TEXT("sleeping did not begin night 3"));
			return;
		}
		ProbeStep = EProbeStep::AnswerReachContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::NightThreeContract:
	{
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		if (!NightThree || !Narrative)
		{
			FailProbe(TEXT("night-3 stage lost mid-contract"));
			return;
		}

		FIGInteractionContext Context;
		Context.Interactor = Player.Get();
		Context.HoldProgress = 1.0f;

		// 열린 관리실의 열쇠 꾸러미가 저장되는 사실로서 문을 연다.
		AIGMissingFloorEvidence* Key = NightThree->GetKeyring();
		AIGSwingDoor* Gate = NightThree->GetStairGate();
		AIGSwingDoor* AnnexGate = NightThree->GetAnnexGate();
		if (!Key || !Gate || !AnnexGate)
		{
			FailProbe(TEXT("keyring or either physical gate unresolved"));
			return;
		}
		if (!Gate->IsLocked() || !AnnexGate->IsLocked())
		{
			FailProbe(TEXT("a rooftop gate stood open before the keyring"));
			return;
		}
		// 실제 조준에 쓰는 단순 충돌로도 열쇠에 닿아야 집을 수 있다.
		const FVector KeyCenter = Key->GetComponentsBoundingBox().GetCenter();
		FHitResult KeyHit;
		FCollisionQueryParams KeyQuery(SCENE_QUERY_STAT(KeyPickupProbe), false, Player.Get());
		if (!GetWorld()->LineTraceSingleByChannel(KeyHit,
			KeyCenter + FVector(0, -70, 70), KeyCenter - FVector(0, 0, 1), ECC_Visibility, KeyQuery)
			|| KeyHit.GetActor() != Key)
		{
			FailProbe(TEXT("keyring cannot be targeted through the gameplay visibility trace")); return;
		}
		Context.TargetActor = Key;
		IIGInteractable::Execute_CompleteInteraction(Key, Context);
		if (Gate->IsLocked() || AnnexGate->IsLocked() || !Key->IsHidden()
			|| Key->IsInteractionEnabled() || Key->GetActorEnableCollision())
		{
			FailProbe(TEXT("key pickup did not release the gates and remove the keyring"));
			return;
		}
		UE_LOG(LogTemp, Display, TEXT("UTILITY_KEYRING PASS visibility_trace=1 picked_up=1 hidden=1 collision_off=1 gates_unlocked=2"));
		// 부동산 메시지가 열쇠 꾸러미 옆에서 기다린다. 읽기는 두 번: 열고 닫는다.
		AIGReadableNote* AgentNote =
			PuzzleTwo ? PuzzleTwo->GetAgentMessageNote() : nullptr;
		if (!AgentNote || AgentNote->IsHidden()
			|| !AgentNote->IsInteractionEnabled())
		{
			FailProbe(TEXT("the realtor's message did not appear on night 3"));
			return;
		}
		Context.TargetActor = AgentNote;
		IIGInteractable::Execute_CompleteInteraction(AgentNote, Context);
		IIGInteractable::Execute_CompleteInteraction(AgentNote, Context);
		if (!Narrative->HasTruth(EIGMissingFloorTruth::WasStillAlive))
		{
			FailProbe(TEXT("T7 did not confirm after crossing both records"));
			return;
		}

		// 위의 위상 계약이 전체 걸음을 맡는다. 프로브는 두 문짝과 640 cm 콜리전 영수증을 증명한 뒤에만
		// 점프하므로, 콘텐츠 상호작용은 헤드리스 CI에서도 결정적이고 빠르다.
		if (AIGPlayerCharacter* PlayerCharacter = Player.Get())
		{
			PlayerCharacter->TeleportTo(
				FVector(-280.0f, 700.0f, 1292.0f),
				PlayerCharacter->GetActorRotation(),
				false,
				true);
		}
		AIGReadableNote* Notebook = NightThree->GetTunerNotebook();
		Context.TargetActor = Notebook;
		IIGInteractable::Execute_CompleteInteraction(Notebook, Context);
		IIGInteractable::Execute_CompleteInteraction(Notebook, Context);
		if (!Narrative->HasTruth(EIGMissingFloorTruth::TenantIdentity)
			|| !Narrative->HasTruth(EIGMissingFloorTruth::NoiseWasHomecoming))
		{
			FailProbe(TEXT("notebook did not cross T2/T3 with the day papers"));
			return;
		}
		AIGMissingFloorEvidence* Mark = NightThree->GetImpactMark();
		Context.TargetActor = Mark;
		IIGInteractable::Execute_CompleteInteraction(Mark, Context);
		if (!Narrative->HasTruth(EIGMissingFloorTruth::LandingStruggle))
		{
			FailProbe(TEXT("impact mark did not cross T4 with the final post"));
			return;
		}

		// P3, 참을성 있는 경로: 먼저 침묵, 그다음 한 칸 뒤의 물소리.
		AIGMissingFloorEvidence* CavityListen = NightThree->GetWallListen(1);
		if (!NightThree->TryPlayerListen(CavityListen, Player.Get()))
		{
			FailProbe(TEXT("dedicated listen verb rejected the cavity wall"));
			return;
		}
		if (Narrative->HasSource(
			EIGMissingFloorTruth::SomeoneInTheWall,
			EIGMissingFloorSource::PipeWaterComparison))
		{
			FailProbe(TEXT("a dry wall filed the water comparison"));
			return;
		}
		AIGMissingFloorEvidence* Valve = NightThree->GetRiserValve();
		Context.TargetActor = Valve;
		IIGInteractable::Execute_CompleteInteraction(Valve, Context);
		if (!NightThree->IsValveOpen())
		{
			FailProbe(TEXT("valve did not open"));
			return;
		}
		// P3는 견주는 퍼즐이다. 한 칸만 들어서는 「이 벽만」이 서지 않는다.
		// 찬 벽 하나를 먼저 듣고 공동 칸으로 돌아온다.
		if (!NightThree->TryPlayerListen(NightThree->GetWallListen(0), Player.Get()))
		{
			FailProbe(TEXT("dedicated listen verb rejected a solid wall"));
			return;
		}
		if (Narrative->HasSource(
			EIGMissingFloorTruth::SomeoneInTheWall,
			EIGMissingFloorSource::PipeWaterComparison))
		{
			FailProbe(TEXT("one wall filed the water comparison without a second"));
			return;
		}
		if (!NightThree->TryPlayerListen(CavityListen, Player.Get()))
		{
			FailProbe(TEXT("dedicated listen verb dropped after valve open"));
			return;
		}
		if (!Narrative->HasTruth(EIGMissingFloorTruth::SomeoneInTheWall))
		{
			FailProbe(TEXT("criterion plus water did not confirm T6"));
			return;
		}

		// 대답 표면은 이제야 걸어 둔다.
		AIGMissingFloorEvidence* Answer = NightThree->GetAnswerTarget();
		if (!Answer || Answer->IsHidden() || !Answer->IsInteractionEnabled())
		{
			FailProbe(TEXT("answer target did not arm after T6"));
			return;
		}
		if (!NightThree->TryPlayerKnock(Answer, Player.Get()))
		{
			FailProbe(TEXT("dedicated knock verb rejected the armed answer wall"));
			return;
		}
		ProbeStep = EProbeStep::AnswerPairTap;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::AnswerReachContract:
	{
		// §8 비트 3-7. P4는 정해 둔 벽에서 둘-쉬고-하나를 가르치고, 복도는 커서 아래 아무것도 없이
		// 유담에게 그걸 쓰라고 한다. 이게 생기기 전에는 존재의 Waiting 상태와 NotifyAnswerKnock을
		// 부르는 곳이 아예 없어서 대답이 P4의 표면 밖으로 나갈 수 없었다.
		AIGPlayerCharacter* PlayerCharacter = Player.Get();
		if (!PlayerCharacter)
		{
			FailProbe(TEXT("no pawn to answer with"));
			return;
		}
		// 두드림이 노크 귀에 닿을 거리가 되게 위층 사람을 유담 곁에 세우고,
		// 먼저 깨어서 순찰만 하는 상태인지 확인한다. 휴면이었는지는 가정하지 않고 기억해 둔다.
		// 이 검사는 밤3을 시작하는 잠 직후에 돌아서 「아직 낮이다」가 여기서 참이 아니다.
		bAnswerReachWasDormant = Entity->IsDormant();
		Entity->SetDormant(false);
		if (Entity->GetListenerState() == EIGListenerState::Waiting)
		{
			FailProbe(TEXT("he was already waiting before she answered"));
			return;
		}
		// 바로 앞 단계가 밤2 귀환 추격이라 긴장이 0.85를 넘은 채 온다. 그 심박은
		// 3m 안의 위층 사람에게 소리로 들려 두 번이면 추격이 된다(규칙 5). 이 검사는
		// 박자의 뜻만 보므로 탭이 끝날 때까지 심장을 재운다.
		if (UIGStressComponent* Stress = PlayerCharacter->GetStress())
		{
			Stress->SuppressHeartbeat(6.0f, false);
		}
		// 텔레포트만 하면 잠에서 깬 직후 들은 소리에 대한 반응이 남는다. 무언가를
		// 쫓는 중이면 P4 전의 박자는 귀를 세우지 못하고 그냥 소리가 된다.
		Entity->ParkForBeat(
			PlayerCharacter->GetActorLocation() + FVector(180.0f, 0.0f, 0.0f),
			Entity->GetActorRotation().Yaw);

		// 들리는 범위 밖이면 리듬은 아무 일도 하지 않아야 한다.
		// 두 층 위가 이 가드가 있는 이유가 되는 경우다.
		const FVector FarAway =
			PlayerCharacter->GetActorLocation() + FVector(0.0f, 0.0f, 1800.0f);
		if (PlayerCharacter->OfferAnswerKnock(FarAway))
		{
			FailProbe(TEXT("an answer from two floors up reached him"));
			return;
		}

		// 둘 — 쉬고 — 하나, 정해 둔 구간에서. 두드림은 노크 동사가 쓰는 것과 같은 진입점으로 넣는다.
		const FVector Here = PlayerCharacter->GetActorLocation();
		const bool bFirst = PlayerCharacter->OfferAnswerKnock(Here);
		AnswerReachTapTwoAt =
			GetWorld()->GetTimeSeconds() + AIGListenerEntity::AnswerPairMinSeconds;
		if (!bFirst)
		{
			FailProbe(TEXT("the first tap of the answer was not taken"));
			return;
		}
		ProbeStep = EProbeStep::AnswerReachCadence;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::AnswerReachCadence:
	{
		AIGPlayerCharacter* PlayerCharacter = Player.Get();
		if (!PlayerCharacter)
		{
			FailProbe(TEXT("no pawn to finish the answer with"));
			return;
		}
		const double Now = GetWorld()->GetTimeSeconds();
		if (Now < AnswerReachTapTwoAt)
		{
			break;
		}
		const FVector Here = PlayerCharacter->GetActorLocation();
		if (AnswerReachTapsSent == 0)
		{
			PlayerCharacter->OfferAnswerKnock(Here);
			AnswerReachTapsSent = 1;
			// 쉼: 쌍보다 길고 정해 둔 구간 안이다.
			AnswerReachTapTwoAt = Now + AIGListenerEntity::AnswerRestMinSeconds
				+ 0.10;
			break;
		}
		PlayerCharacter->OfferAnswerKnock(Here);
		// 밤3 잠자리 직후라 P4 전(T9 전)이다. 이때 박자가 위층 사람을 얼리면 밤1 복도에서
		// P4의 해금과 3-7의 반전이 먼저 새어 나간다. 귀를 세우는 데서 그쳐야 한다.
		// 박자가 위층 사람을 세운다는 쪽은 T9 뒤의 NightThreePassContract가 본다.
		if (Entity->GetListenerState() == EIGListenerState::Waiting)
		{
			FailProbe(FString::Printf(
				TEXT("둘-쉬고-하나 froze him before P4: state=%d"),
				static_cast<int32>(Entity->GetListenerState())));
			return;
		}
		if (Entity->GetListenerState() != EIGListenerState::Listening)
		{
			FailProbe(FString::Printf(
				TEXT("둘-쉬고-하나 did not raise his ears before P4: state=%d"),
				static_cast<int32>(Entity->GetListenerState())));
			return;
		}

		UE_LOG(
			LogTemp,
			Display,
			TEXT("MISSINGFLOOR_ANSWERREACH PASS: before P4 the cadence at nothing "
				"raised his ears without freezing him, and the same cadence from "
				"two floors up did not reach him"));

		// 낮을 원래대로 돌려 놓는다. P4의 두드림 시퀀스는 나중에 돌고 쌍 간격은 길어야 0.65초라서
		// 이 검사의 어떤 흔적도 위층 사람의 첫 노크와 둘째 노크 사이에 남아 있으면 안 된다.
		Entity->ResetToPatrolStart(/*bRaiseAggression=*/false);
		Entity->SetDormant(bAnswerReachWasDormant);
		AnswerReachTapsSent = 0;
		ProbeStep = EProbeStep::NightThreeContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::AnswerPairTap:
	{
		// 두 번째 박은 0.42초에: 허용되는 0.18..0.65 쌍 안이다.
		if (StepDeadlineSeconds < 0.42f)
		{
			break;
		}
		AIGMissingFloorEvidence* Answer = NightThree
			? NightThree->GetAnswerTarget()
			: nullptr;
		if (!Answer || !Answer->IsInteractionEnabled())
		{
			FailProbe(TEXT("answer surface dropped before the second tap"));
			return;
		}
		if (!NightThree->TryPlayerKnock(Answer, Player.Get()))
		{
			FailProbe(TEXT("dedicated knock verb rejected the second tap"));
			return;
		}
		ProbeStep = EProbeStep::AnswerFinalTap;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::AnswerFinalTap:
	{
		// 0.82초 쉼은 일부러 허용 최솟값이 아니다. 타이머 지터가 우연히
		// 가족의 리듬을 무너뜨리지 않게 한다.
		if (StepDeadlineSeconds < 0.82f)
		{
			break;
		}
		AIGMissingFloorEvidence* Answer = NightThree
			? NightThree->GetAnswerTarget()
			: nullptr;
		if (!Answer || !Answer->IsInteractionEnabled())
		{
			FailProbe(TEXT("answer surface dropped before the final tap"));
			return;
		}
		if (!NightThree->TryPlayerKnock(Answer, Player.Get()))
		{
			FailProbe(TEXT("dedicated knock verb rejected the final tap"));
			return;
		}
		ProbeStep = EProbeStep::AnswerContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::AnswerContract:
	{
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		if (!Narrative || !NightPhase)
		{
			FailProbe(TEXT("stage lost while waiting on the wall"));
			return;
		}
		// 8초의 아무것 없음, 그다음 대답, T9, 새벽. 그 뒤 마지막 선택이 열려 있어야 한다.
		// T6, T7, T9가 모두 들어 있다.
		const bool bAnswered =
			Narrative->HasTruth(EIGMissingFloorTruth::WaitingForAnAnswer);
		if (bAnswered)
		{
			// §8 밤3도 벽에서 끝나지 않는다. T9가 비트 3-7을 걸어 두고
			// 시간은 아직 돌고 있어야 하며, 위층 사람은 복도에 서 있다.
			if (!NightPhase->IsHourActive())
			{
				FailProbe(TEXT("the answer released her to dawn from the annex"));
				return;
			}
			if (!NightThree
				|| NightThree->GetReturnStage()
					!= EIGNightThreeReturnStage::Passing
				|| !NightThree->IsFigureInCorridor())
			{
				FailProbe(FString::Printf(
					TEXT("§8 비트 3-7 did not arm on T9: stage=%d corridor=%d"),
					NightThree
						? static_cast<int32>(NightThree->GetReturnStage())
						: -1,
					NightThree && NightThree->IsFigureInCorridor() ? 1 : 0));
				return;
			}
			if (!Narrative->IsFinalChoiceUnlocked())
			{
				FailProbe(TEXT("T6+T7+T9 did not unlock the final choice"));
				return;
			}
			if (!Narrative->IsPuzzleSolved(FName(TEXT("P3"))))
			{
				FailProbe(TEXT("P3 was not booked after the wall was identified"));
				return;
			}
			// 유담을 위층 사람의 서쪽으로 걸어가게 하고 넘긴다. 패스 자체는 다음 단계다.
			// 멈추게 하려면 실시간으로 세 번 두드려야 하기 때문이다.
			if (AIGPlayerCharacter* PlayerCharacter = Player.Get())
			{
				const FVector His = NightThree->GetReturnPassPoint();
				PlayerCharacter->TeleportTo(
					His - FVector(150.0f, 0.0f, 0.0f) + FVector(0.0f, 0.0f, 92.0f),
					PlayerCharacter->GetActorRotation(),
					false,
					true);
			}
			AnswerReachTapsSent = 0;
			AnswerReachTapTwoAt = 0.0;
			ProbeStep = EProbeStep::NightThreePassContract;
			StepDeadlineSeconds = 0.0f;
			break;
		}
		if (StepDeadlineSeconds > 12.0f)
		{
			FailProbe(TEXT("the wall never answered"));
			return;
		}
		break;
	}

	case EProbeStep::NightThreePassContract:
	{
		// §8 비트 3-7. 「위층 사람이 멈춰 기다리는 옆을 걸어 지나가는」 — 유담이
		// 몇 분 전에 배운 대답을 길을 막은 것에게 쓰고 그 옆을 지나간다.
		// 아무것도 이걸 강제하지 않는다. 들키지 않고 스쳐 지나가는 건 언제나 허용됐다.
		// 그저 그건 이 비트가 아니다.
		AIGPlayerCharacter* PlayerCharacter = Player.Get();
		if (!PlayerCharacter || !NightThree || !NightPhase)
		{
			FailProbe(TEXT("stage lost during the corridor pass"));
			return;
		}
		const double Now = GetWorld()->GetTimeSeconds();
		if (Now < AnswerReachTapTwoAt)
		{
			break;
		}
		const FVector Here = PlayerCharacter->GetActorLocation();
		if (AnswerReachTapsSent < 3)
		{
			const bool bTaken = PlayerCharacter->OfferAnswerKnock(Here);
			UE_LOG(
				LogTemp,
				Display,
				TEXT("MISSINGFLOOR_N3PASS_TAP tap=%d taken=%d dist=%.0f state=%d"),
				AnswerReachTapsSent + 1,
				bTaken ? 1 : 0,
				FVector::Dist(Here, Entity->GetActorLocation()),
				static_cast<int32>(Entity->GetListenerState()));
			++AnswerReachTapsSent;
			// 둘 — 쉬고 — 하나, at the authored windows.
			AnswerReachTapTwoAt = Now
				+ (AnswerReachTapsSent == 1
					? AIGListenerEntity::AnswerPairMinSeconds
					: AIGListenerEntity::AnswerRestMinSeconds + 0.10);
			break;
		}
		if (Entity->GetListenerState() != EIGListenerState::Waiting)
		{
			FailProbe(FString::Printf(
				TEXT("the answer did not stop him in the corridor: state=%d"),
				static_cast<int32>(Entity->GetListenerState())));
			return;
		}

		// 위층 사람을 지나쳤고, 위층 사람은 아직 다음 노크를 기다리며 듣는다.
		const FVector His = NightThree->GetReturnPassPoint();
		PlayerCharacter->TeleportTo(
			His + FVector(150.0f, 0.0f, 92.0f),
			PlayerCharacter->GetActorRotation(),
			false,
			true);
		ProbeStep = EProbeStep::NightThreeHomeContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::NightThreeHomeContract:
	{
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		AIGPlayerCharacter* PlayerCharacter = Player.Get();
		if (!Narrative || !PlayerCharacter || !NightThree || !NightPhase)
		{
			FailProbe(TEXT("stage lost on the way home from the annex"));
			return;
		}
		if (!NightThree->HasPassedWhileWaiting())
		{
			if (StepDeadlineSeconds > 4.0f)
			{
				FailProbe(TEXT("walking past him while he waited did not book 3-7"));
				return;
			}
			break;
		}
		if (!Narrative->HasBeatPlayed(FName(TEXT("Night3.PassBy"))))
		{
			FailProbe(TEXT("비트 3-7 was not booked once"));
			return;
		}
		// 유담 자기 층만 밤을 끝낸다.
		if (NightThree->GetReturnStage() != EIGNightThreeReturnStage::Home)
		{
			if (!NightPhase->IsHourActive())
			{
				FailProbe(TEXT("night 3 ended while she was still in the corridor"));
				return;
			}
			PlayerCharacter->TeleportTo(
				FVector(60.0f, -120.0f, 992.0f),
				PlayerCharacter->GetActorRotation(),
				false,
				true);
			if (StepDeadlineSeconds > 6.0f)
			{
				FailProbe(TEXT("403 did not close night 3"));
				return;
			}
			break;
		}
		if (NightPhase->IsHourActive() || NightThree->IsFigureInCorridor())
		{
			if (StepDeadlineSeconds > 6.0f)
			{
				FailProbe(FString::Printf(
					TEXT("§8 비트 3-7 did not close: hour=%d corridor=%d"),
					NightPhase->IsHourActive() ? 1 : 0,
					NightThree->IsFigureInCorridor() ? 1 : 0));
				return;
			}
			break;
		}
		if (!Narrative->WasFirstReportMade())
		{
			FailProbe(TEXT("night 3 ended without the 05:30 first report"));
			return;
		}

		UE_LOG(
			LogTemp,
			Display,
			TEXT("MISSINGFLOOR_N3PASS PASS: T9 armed the walk home, the learned "
				"answer stopped him in the corridor, she passed him while he "
				"waited, and 403 ended the night"));

		if (!NightFour || !NightFour->ValidateFixtures())
		{
			FailProbe(TEXT("night-4 fixtures were not all placed"));
			return;
		}

		// Day three: T7 closed last night, so 황순금 hands the journal over now.
		AIGReadableNote* Journal = NightThree->GetJournalNote();
		if (!Journal || Journal->IsHidden())
		{
			FailProbe(TEXT("journal stayed hidden after T7 by day"));
			return;
		}
		FIGInteractionContext DayContext;
		DayContext.Interactor = Player.Get();
		DayContext.HoldProgress = 1.0f;
		DayContext.TargetActor = Journal;
		IIGInteractable::Execute_CompleteInteraction(Journal, DayContext);
		IIGInteractable::Execute_CompleteInteraction(Journal, DayContext);
		if (!Narrative->HasSource(
			EIGMissingFloorTruth::FiveNightsOfThirst,
			EIGMissingFloorSource::KnockTallyJournal))
		{
			FailProbe(TEXT("journal read did not file the tally record"));
			return;
		}

		// 요구서와 후속 신고를 빠뜨린 채 잠들 수 없어야 한다. 실제 침대의
		// 상호작용을 사용해 자동 문자가 없는 상태도 취침 허가가 아님을 확인한다.
		AIGMissingFloorEvidence* Eviction = NightFour->GetEvictionNotice();
		if (!Eviction || Eviction->IsHidden()
			|| !Eviction->IsInteractionEnabled() || !SleepTarget)
		{
			FailProbe(TEXT("the day-four eviction notice was not available"));
			return;
		}
		FIGInteractionContext Context;
		Context.Interactor = Player.Get();
		Context.HoldProgress = 1.0f;
		const auto IsSleepBlocked = [this, Narrative, &Context]()
		{
			Context.TargetActor = SleepTarget;
			IIGInteractable::Execute_CompleteInteraction(SleepTarget, Context);
			return !NightPhase->IsHourActive() && Narrative->GetNightIndex() == 3
				&& !GetWorldTimerManager().IsTimerActive(NightStartTimer)
				&& !Narrative->WasFifthDawnInterludeCompleted();
		};
		if (Narrative->HasSource(EIGMissingFloorTruth::StillCoveringIt,
			EIGMissingFloorSource::EvictionWarning)
			|| !NightPhase->GetObjectiveText().EqualTo(
				NSLOCTEXT("IGMissingFloor", "DayObjectiveNotice", "엘리베이터 옆 안내문 읽기"))
			|| IGListenerGreybox::NextFirstReportText(*Narrative, NightFour.Get())
				!= IGListenerGreybox::EFirstReportText::None
			|| !IsSleepBlocked())
		{
			FailProbe(TEXT("요구서를 읽지 않았는데 밤4 취침이 허용됨"));
			return;
		}
		Context.TargetActor = Eviction;
		IIGInteractable::Execute_CompleteInteraction(Eviction, Context);
		if (Narrative->HasTruth(EIGMissingFloorTruth::StillCoveringIt))
		{
			FailProbe(TEXT("eviction notice alone confirmed T10"));
			return;
		}
		if (!Narrative->HasSource(EIGMissingFloorTruth::StillCoveringIt,
			EIGMissingFloorSource::EvictionWarning)
			|| !NightPhase->GetObjectiveText().EqualTo(
				NSLOCTEXT("IGMissingFloor", "DayObjectiveReport", "신고 문자 확인하기"))
			|| Narrative->HasBeatPlayed(IGListenerGreybox::EvictionPhotoBeat)
			|| !IsSleepBlocked())
		{
			FailProbe(TEXT("요구서 사진을 보내기 전에 밤4 취침이 허용됨"));
			return;
		}
		// 대기 시간만 건너뛰고 실제 문자 처리로 사진과 마지막 독백을 보낸다.
		const auto AdvanceReportWithoutWaiting = [this]()
		{
			ReportLaneWaitSeconds = IGListenerGreybox::ReportLaneMaxWaitSeconds;
			ReportPendingGapSeconds = 0.0f;
			AdvanceFirstReportTexts();
			GetWorldTimerManager().ClearTimer(ReportTimer);
		};
		AdvanceReportWithoutWaiting();
		if (!Narrative->HasBeatPlayed(IGListenerGreybox::EvictionPhotoBeat)
			|| Narrative->HasBeatPlayed(IGListenerGreybox::EvictionDeadlineBeat)
			|| !IsSleepBlocked())
		{
			FailProbe(TEXT("공사 시한 독백 전에 밤4 취침이 허용됨"));
			return;
		}
		AdvanceReportWithoutWaiting();
		if (!IGListenerGreybox::HasCompletedFirstReportDay(*Narrative))
		{
			FailProbe(TEXT("요구서와 후속 신고를 마쳐도 밤4 취침 조건이 충족되지 않음"));
			return;
		}
		Context.TargetActor = SleepTarget;
		IIGInteractable::Execute_CompleteInteraction(SleepTarget, Context);
		if (!NightPhase->IsHourActive() || Narrative->GetNightIndex() != 4)
		{
			FailProbe(TEXT("sleeping did not begin night 4"));
			return;
		}
		UE_LOG(LogTemp, Display,
			TEXT("MISSINGFLOOR_N4SLEEP PASS: 요구서, 사진 전송, 공사 시한 독백을 마친 뒤 밤4 진입"));
		ProbeStep = EProbeStep::SealedHourUiContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::SealedHourUiContract:
	{
		// §24 즉시 차단 19. 봉쇄된 한 시간 동안 F9 즉시 로드도, 증거 기록
		// 화면도 열리지 않는다. 둘 다 구현돼 있었지만 아무것도 그것을 잠그지
		// 않았고, 잠금 없는 규칙은 다음 사람이 지우면 그만이다.
		//
		// 거부했다는 사실만 보지 않는다. 「아무 일도 일어나지 않았다」는 것은
		// 입력이 끊어졌을 때의 모습이기도 해서, 어떤 거부를 했는지까지 읽는다.
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		AIGPlayerCharacter* PlayerCharacter = Player.Get();
		AIGPlayerController* PlayerController = PlayerCharacter
			? Cast<AIGPlayerController>(PlayerCharacter->GetController())
			: nullptr;
		AIGHorrorHUD* HorrorHUD = PlayerController
			? Cast<AIGHorrorHUD>(PlayerController->GetHUD())
			: nullptr;
		if (!Narrative || !PlayerCharacter || !PlayerController || !HorrorHUD)
		{
			FailProbe(TEXT("sealed-hour UI probe is missing an actor"));
			return;
		}
		if (!Narrative->IsHourSealed())
		{
			FailProbe(TEXT("the hour is not sealed; the gate proves nothing"));
			return;
		}

		// §24 즉시 차단 17도 같은 한 시간에 걸린다. 목표 텍스트는 밤 표시가
		// 켜져 있는 동안 그려지지 않으며, 그 밤 표시는 봉쇄 상태가 그대로
		// 밀어 넣는다. 봉쇄인데 밤 표시가 꺼져 있으면 목표 줄이 다시 나온다.
		const bool bNightPresented = HorrorHUD->IsNightPresentation();

		PlayerController->OpenMissingFloorJournalForTesting();
		const bool bJournalStayedShut = !HorrorHUD->IsMissingFloorJournalVisible();
		// 열렸다면 SetPause(true)가 함께 걸린다. 화면과 시간 두 쪽을 본다.
		const bool bTimeKeptRunning = !UGameplayStatics::IsGamePaused(this);

		// 큐를 본다. 이 거부는 앞선 대사를 밀어내지 않고 뒤에 서므로, 화면에
		// 떠 있는 줄만 읽으면 방금 말한 것이 아니라 아까 말한 것을 읽는다.
		PlayerCharacter->LoadLatestAutosaveForTesting();
		const bool bRestoreRefused = HorrorHUD->HasDialogueLineForTesting(
			TEXT("지금은 되돌릴 수 없어."));
		const FString Refusal =
			HorrorHUD->GetActiveDialogueLineForTesting().ToString();

		UE_LOG(
			LogTemp,
			Display,
			TEXT("MISSINGFLOOR_SEALEDUI journal_shut=%d running=%d ")
			TEXT("restore_refused=%d night_presented=%d line=%s"),
			bJournalStayedShut ? 1 : 0,
			bTimeKeptRunning ? 1 : 0,
			bRestoreRefused ? 1 : 0,
			bNightPresented ? 1 : 0,
			*Refusal);
		if (!bJournalStayedShut || !bTimeKeptRunning || !bRestoreRefused
			|| !bNightPresented)
		{
			FailProbe(TEXT("MISSINGFLOOR_SEALEDUI FAIL"));
			return;
		}
		UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_SEALEDUI PASS"));
		ProbeStep = EProbeStep::NightFourContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::NightFourContract:
	{
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		if (!Narrative || !NightFour || !NoiseSubsystem)
		{
			FailProbe(TEXT("stage lost entering night 4"));
			return;
		}

		FIGInteractionContext Context;
		Context.Interactor = Player.Get();
		Context.HoldProgress = 1.0f;
		// 기계적으로 안전한 순서는 끊김 없는 0.40 마스크를 내야 하고
		// 압력 경보 분기는 없어야 한다. 조절부마다 따로 저장되는 첫 활성화로 남고
		// 세 단계 스크립트 스위치 하나가 되지 않는다.
		// 결말 C 재도전으로 돌아온 두 번째 통과는 P5를 이미 풀었다. 조작부를 다시 돌리지
		// 않고, 남아 있던 결과로 물길 소리가 다시 도는지만 본다.
		for (AIGMissingFloorEvidence* Control : {
			NightFour->GetCleaningDrain(),
			NightFour->GetFloatBypass(),
			NightFour->GetTransferPump(),
		})
		{
			if (bNightFourFailureRetryVerified)
			{
				break;
			}
			if (!Control || !Control->IsInteractionEnabled())
			{
				FailProbe(TEXT("a P5 cleaning-circuit control was unavailable"));
				return;
			}
			Context.TargetActor = Control;
			IIGInteractable::Execute_CompleteInteraction(Control, Context);
		}
		if (!Narrative->IsNightFourMaskRunning()
			|| !Narrative->IsPuzzleSolved(FName(TEXT("P5")))
			|| Narrative->GetNightFourControlOrder().Num() != 3)
		{
			FailProbe(TEXT("P5 controls did not settle into the running mask"));
			return;
		}
		if (NightFour->WasHydraulicAlarmTriggered())
		{
			FailProbe(TEXT("the safe P5 order triggered the pressure alarm"));
			return;
		}
		if (NightFour->GetPumpLampMask() != 3 || !NightFour->IsWaterMaskPlaying()
			|| NoiseSubsystem->GetMaskingAt(
				AIGMissingFloorNightFourDirector::GetWallBreakLocation())
				< 0.39f)
		{
			FailProbe(TEXT("P5 did not create its audible 0.40 wall mask"));
			return;
		}
		AIGMissingFloorEvidence* Wall = NightFour->GetWallBreakTarget();
		if (!Wall || Wall->IsHidden() || !Wall->IsInteractionEnabled())
		{
			FailProbe(TEXT("P5 completion did not arm the cavity wall"));
			return;
		}
		if (!bNightFourFailureRetryVerified)
		{
			// 엔딩 C는 일반 포획이나 새벽 완료가 아니라 밤 4 한정 재시도다.
			// 성공 공동 경로보다 먼저 한 번 실행하고, 다음 프로브 구간에서
			// 남겨 둔 P5로 물길 소리가 다시 도는지 본다.
			FailureRetryCaptureCountBefore = Narrative->GetCaptureCount();
			Narrative->SetAggressionTier(3);
			Entity->SetAggressionTier(3);
			if (!NightFour->ResolveFailureEnding()
				|| !NightFour->IsFailureEndingActive()
				|| Narrative->GetEndingChoice() != FName(TEXT("Ending.C"))
				|| !NightPhase || !NightPhase->IsHourActive()
				|| !NightPhase->IsFailureEndingSuspended()
				|| NightFour->IsWaterMaskPlaying()
				|| NoiseSubsystem->GetMaskingAt(
					AIGMissingFloorNightFourDirector::GetWallBreakLocation())
					> 0.01f)
			{
				FailProbe(TEXT("ending C did not suspend the hour and remove its mask"));
				return;
			}
			ProbeStep = EProbeStep::NightFourFailureRetryContract;
			StepDeadlineSeconds = 0.0f;
			return;
		}
		// 0.10.0 벽: 살펴보기, 이음매, 남쪽 덧판으로 두 단계를 친다. 망치는 두 번이다.
		for (int32 Guard = 0; Guard < 4 && Narrative->GetNightFourWallProgress() < 2; ++Guard)
		{
			AIGMissingFloorEvidence* Next = NightFour->GetNextWallActionForTesting();
			if (!Next)
			{
				break;
			}
			Context.TargetActor = Next;
			IIGInteractable::Execute_CompleteInteraction(Next, Context);
		}
		if (Narrative->GetNightFourWallStrikeCount() != 2
			|| Narrative->GetNightFourWallProgress() != 2
			|| Narrative->HasTruth(EIGMissingFloorTruth::StillCoveringIt))
		{
			const AIGMissingFloorEvidence* Survey = NightFour->GetWallTarget(
				AIGMissingFloorNightFourDirector::EWallTarget::Survey);
			FailProbe(FString::Printf(
				TEXT("T10 crossed before the third wall stage: strikes=%d progress=%d t10=%d expansion=%d survey=%d"),
				Narrative->GetNightFourWallStrikeCount(),
				Narrative->GetNightFourWallProgress(),
				Narrative->HasTruth(EIGMissingFloorTruth::StillCoveringIt) ? 1 : 0,
				NightFour->IsExpansionWall() ? 1 : 0,
				Survey ? (Survey->IsInteractionEnabled() ? 1 : 0) : -1));
			return;
		}
		ProbeStep = EProbeStep::NightFourWallContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::NightFourFailureRetryContract:
	{
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		AIGPrologueWorldScene* Scene = WorldScene.Get();
		if (!Narrative || !NightFour || !NightPhase || !Scene
			|| !NightFour->CompleteFailurePresentationForProbe()
			|| !NightFour->IsFailureRetryEnabled()
			|| !NightFour->RequestFailureRetry())
		{
			FailProbe(TEXT("ending C retry affordance did not complete"));
			return;
		}
		const bool bScopedRollbackPassed =
			!NightFour->IsFailureEndingActive()
			&& !NightFour->IsFailureRetryEnabled()
			&& NightPhase->IsHourActive()
			&& !NightPhase->IsFailureEndingSuspended()
			&& Narrative->GetNightIndex() == 4
			&& Narrative->GetAggressionTier() == 1
			&& Narrative->GetCaptureCount() == FailureRetryCaptureCountBefore + 1
			&& Narrative->GetEndingChoice().IsNone()
			&& Narrative->GetNightFourControlOrder().Num() == 3
			&& Narrative->GetNightFourWallStrikeCount() == 0
			&& !Narrative->IsNightFourWallOpened()
			&& Narrative->IsPuzzleSolved(FName(TEXT("P5")))
			&& Narrative->WasFirstReportMade()
			&& Narrative->HasTruth(EIGMissingFloorTruth::WaitingForAnAnswer)
			&& !Scene->IsMissingFloorCavityOpen();
		if (!bScopedRollbackPassed)
		{
			FailProbe(TEXT("ending C retry erased durable truth or kept night-four state"));
			return;
		}
		bNightFourFailureRetryVerified = true;
		ProbeStep = EProbeStep::NightFourContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::NightFourWallContract:
	{
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		AIGMissingFloorEvidence* Wall = NightFour
			? NightFour->GetWallBreakTarget()
			: nullptr;
		if (!Narrative || !Wall)
		{
			FailProbe(TEXT("night-4 wall stage lost"));
			return;
		}
		FIGInteractionContext Context;
		Context.Interactor = Player.Get();
		Context.TargetActor = Wall;
		Context.HoldProgress = 1.0f;
		// 셋째 단계: 철골 틀로 무릎을 걸고 드러난 덧판 나사를 친다. 벽이 열린 뒤 다시 들어오면 할 일이 없다.
		const auto UseNext = [this, &Context, Narrative](const int32 UntilProgress)
		{
			for (int32 Guard = 0; Guard < 6 && !Narrative->IsNightFourWallOpened()
				&& Narrative->GetNightFourWallProgress() < UntilProgress; ++Guard)
			{
				AIGMissingFloorEvidence* Next = NightFour->GetNextWallActionForTesting();
				if (!Next)
				{
					break;
				}
				Context.TargetActor = Next;
				IIGInteractable::Execute_CompleteInteraction(Next, Context);
			}
		};
		UseNext(3);
		if (!Narrative->HasTruth(EIGMissingFloorTruth::StillCoveringIt)
			|| !Narrative->HasBeatPlayed(FName(TEXT("Night4.PowerCut"))))
		{
			FailProbe(TEXT("third wall stage did not cross T10 and cut power"));
			return;
		}
		UseNext(5);
		AIGPrologueWorldScene* Scene = WorldScene.Get();
		if (!Narrative->IsNightFourWallOpened()
			|| !Scene || !Scene->IsMissingFloorCavityOpen())
		{
			FailProbe(TEXT("five wall stages did not remove the real cavity panel"));
			return;
		}
		// 마지막 선택은 일부러 6초 손전등 읽기, 침묵, 목한수의 말, 해롭지 않은 존재의 지나감 뒤에 둔다.
		// 여기서 기다리면 카메라 자동화 없이 정해 둔 시퀀스가 끝날 수 있다는 게 증명된다.
		// 상한은 시선 폴백 셋과 침묵, 대사, 존재 지나감, 암전 꼬리까지 다 덮는다. 28초였는데 2026-10-12부터
		// 목한수가 「내가 민 거 아니야」(31자, 3.85초)를 더 하고 존재는 그 줄이 끝난 뒤에
		// 들어오므로 32초로 늘렸다(그때 30.0초). 2026-10-13에 「숨은 붙어 있었어…」(최소 3초)가
		// 더해져 36초로 늘렸다. 걸린 시간을 남겨 다음에 줄을 더할 때 여유를 본다.
		if (!NightFour->IsFinalConfrontationComplete())
		{
			if (StepDeadlineSeconds > 36.0f)
			{
				FailProbe(TEXT("night-4 reveal/confrontation sequence stalled"));
			}
			return;
		}
		UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_N4REVEAL seconds=%.1f ceiling=36.0"), StepDeadlineSeconds);
		if (!NightFour->GetEndingATarget()
			|| NightFour->GetEndingATarget()->IsHidden()
			|| !NightFour->GetEndingATarget()->IsInteractionEnabled()
			|| !NightFour->GetEndingBTarget()
			|| NightFour->GetEndingBTarget()->IsHidden()
			|| !NightFour->GetEndingBTarget()->IsInteractionEnabled())
		{
			FailProbe(TEXT("wall discovery did not expose both mourning choices"));
			return;
		}
		if (bEndingCheckpointWrite)
		{
			WriteEndingCheckpointForProbe();
			return;
		}
		Context.TargetActor = NightFour->GetEndingATarget();
		IIGInteractable::Execute_CompleteInteraction(
			NightFour->GetEndingATarget(), Context);
		ProbeStep = EProbeStep::NightFourEndingContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::NightFourEndingContract:
	{
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		if (!Narrative || Narrative->GetEndingChoice() != FName(TEXT("Ending.A")))
		{
			FailProbe(TEXT("ending A spatial target did not persist its choice"));
			return;
		}
		if (!Narrative->WasFirstReportMade()
			|| !Narrative->WasSecondReportMade()
			|| !Narrative->HasBeatPlayed(FName(TEXT("Night4.SecondReport"))))
		{
			FailProbe(TEXT("ending divergence changed the common report facts"));
			return;
		}
		if (NightPhase && NightPhase->IsHourActive())
		{
			FailProbe(TEXT("ending resolution did not release the building at dawn"));
			return;
		}
		// 메모리에서 v1 -> v2 정규화 경계를 정확히 돌린다. 새 밤4 필드와, 복원 때
		// P4 음성메일/수첩/일지 출처를 버리던 예전 상한 버그를 둘 다 잡는다.
		FIGMissingFloorNarrativeSnapshot RestoreReceipt = Narrative->GetSnapshot();
		RestoreReceipt.SchemaVersion = 1;
		Narrative->RestoreSnapshot(RestoreReceipt);
		const bool bVoicemailRestored = Narrative->HasSource(
			EIGMissingFloorTruth::WaitingForAnAnswer,
			EIGMissingFloorSource::AnswerRhythmVoicemail);
		const bool bNotebookRestored = Narrative->HasSource(
			EIGMissingFloorTruth::WaitingForAnAnswer,
			EIGMissingFloorSource::AnswerRhythmNotebook);
		const bool bRestoreContractPassed =
			Narrative->GetSnapshot().SchemaVersion
				== UIGMissingFloorNarrativeSubsystem::SnapshotSchemaVersion
			&& Narrative->GetNightFourControlOrder().Num() == 3
			&& Narrative->GetNightFourWallStrikeCount() == 5
			&& Narrative->IsNightFourWallOpened()
			&& Narrative->GetEndingChoice() == FName(TEXT("Ending.A"))
			&& Narrative->WasFirstReportMade()
			&& Narrative->WasSecondReportMade()
			&& bVoicemailRestored
			&& bNotebookRestored;
		if (!bRestoreContractPassed)
		{
			FailProbe(FString::Printf(
				TEXT("v2 restore mismatch: schema=%d controls=%d strikes=%d wall=%d ending=%s reports=%d/%d p4=%d/%d"),
				Narrative->GetSnapshot().SchemaVersion,
				Narrative->GetNightFourControlOrder().Num(),
				Narrative->GetNightFourWallStrikeCount(),
				Narrative->IsNightFourWallOpened() ? 1 : 0,
				*Narrative->GetEndingChoice().ToString(),
				Narrative->WasFirstReportMade() ? 1 : 0,
				Narrative->WasSecondReportMade() ? 1 : 0,
				bVoicemailRestored ? 1 : 0,
				bNotebookRestored ? 1 : 0));
			return;
		}
		// 시작 여부는 IsActive가 아니라 엔딩 이름으로 본다. 앞 단계들이
		// 느리게 흐르면 99초가 이미 지나 스스로 끝나 있을 수도 있고, 그건
		// 결함이 아니라 정상 종료다.
		if (!Epilogue || Epilogue->GetEndingId() != FName(TEXT("Ending.A")))
		{
			FailProbe(TEXT("epilogue did not start with the ending choice"));
			return;
		}
		ProbeStep = EProbeStep::EpilogueContract;
		StepDeadlineSeconds = 0.0f;
		break;
	}

	case EProbeStep::EpilogueContract:
	{
		UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
		if (!Narrative || !Epilogue)
		{
			FailProbe(TEXT("epilogue contract lost its fixtures"));
			return;
		}
		// 99초를 기다리지 않고 남은 큐를 전부 흘린다. 끝나면 액터가 스스로
		// 비활성이 되고 HUD의 마지막 카드도 걷혀 있어야 한다.
		if (Epilogue->IsActive() && !Epilogue->CompleteImmediatelyForProbe())
		{
			FailProbe(TEXT("epilogue did not finish when its cues were flushed"));
			return;
		}
		if (Epilogue->IsActive())
		{
			FailProbe(TEXT("epilogue stayed active after its last cue"));
			return;
		}
		// 몽타주 · 공방 · 가을 · 보도 · 403호 문 · 마지막 카드.
		if (Epilogue->GetPlayedSceneCount() != 6)
		{
			FailProbe(FString::Printf(
				TEXT("epilogue played %d scenes, expected 6"),
				Epilogue->GetPlayedSceneCount()));
			return;
		}
		if (APlayerController* Controller = GetWorld()->GetFirstPlayerController())
		{
			if (AIGHorrorHUD* Hud = Cast<AIGHorrorHUD>(Controller->GetHUD()))
			{
				if (Hud->IsMissingFloorEpilogueVisible())
				{
					FailProbe(TEXT("epilogue left its last card on screen"));
					return;
				}
			}
		}

		// §22.3: 목격은 서로 독립이고, 어떤 교차에도 들어가지 않는다.
		const int32 TruthsBefore = Narrative->GetConfirmedTruthCount();
		const EIGMissingFloorWitness Witnesses[] = {
			EIGMissingFloorWitness::SeoSleepingPills,
			EIGMissingFloorWitness::HwangWaterBowl,
			EIGMissingFloorWitness::BoothSoundproofing,
			EIGMissingFloorWitness::RooftopCigarettePack,
			EIGMissingFloorWitness::BoothWallCalendar,
			EIGMissingFloorWitness::RecorderEmptyBay,
			EIGMissingFloorWitness::AnnexWorkGlove,
			EIGMissingFloorWitness::StoreNightRoster,
			EIGMissingFloorWitness::Unit401DoorRadio,
			EIGMissingFloorWitness::Unit402Silence,
			EIGMissingFloorWitness::RoofDoorWind,
			EIGMissingFloorWitness::BoothInnerRoomHum,
			EIGMissingFloorWitness::SeoVoiceRecorder,
		};
		for (const EIGMissingFloorWitness Witness : Witnesses)
		{
			Narrative->RecordWitness(Witness);
			if (!Narrative->HasWitness(Witness))
			{
				FailProbe(TEXT("an optional sighting did not persist"));
				return;
			}
		}
		if (Narrative->GetWitnessCount() != UE_ARRAY_COUNT(Witnesses))
		{
			FailProbe(FString::Printf(
				TEXT("witness count %d, expected %d"),
				Narrative->GetWitnessCount(),
				static_cast<int32>(UE_ARRAY_COUNT(Witnesses))));
			return;
		}
		// 같은 것을 두 번 본다고 두 번 적히지 않는다.
		if (Narrative->RecordWitness(EIGMissingFloorWitness::HwangWaterBowl))
		{
			FailProbe(TEXT("a sighting was recorded twice"));
			return;
		}
		if (Narrative->GetConfirmedTruthCount() != TruthsBefore)
		{
			FailProbe(TEXT("optional sightings changed the confirmed truths"));
			return;
		}
		// 저장을 한 바퀴 돌려도 살아남고, 모르는 이름은 복원에서 버려진다.
		FIGMissingFloorNarrativeSnapshot WitnessReceipt = Narrative->GetSnapshot();
		WitnessReceipt.Night.Witnesses.Add(FName(TEXT("Seen.NotAThingThisBuildKnows")));
		Narrative->RestoreSnapshot(WitnessReceipt);
		if (Narrative->GetWitnessCount() != UE_ARRAY_COUNT(Witnesses)
			|| !Narrative->HasWitness(EIGMissingFloorWitness::BoothSoundproofing))
		{
			FailProbe(TEXT("witness restore dropped or kept the wrong names"));
			return;
		}
		PassProbe();
		break;
	}

	default:
		break;
	}
}

void AIGListenerGreyboxDirector::EmitProbeNoise()
{
	// 0.5로 하면 미끼가 존재 자신의 노크 마스킹 구간에 떨어져도 여전히 닿는다(0.2 -> 약 5 m).
	// 프로브가 노크 주기의 위상에 의존하면 안 된다.
	NoiseSubsystem->ReportNoise(ProbeNoiseLocation, 0.5f, Player.Get());
}

void AIGListenerGreyboxDirector::FailProbe(const FString& Reason)
{
	GetWorldTimerManager().ClearTimer(ProbeTimer);
	ProbeStep = EProbeStep::Done;
	UE_LOG(LogTemp, Error, TEXT("MISSINGFLOOR_GREYBOX FAIL: %s"), *Reason);
	// Shipping은 일반 로그를 남기지 않는다. 실패 이유와 당시 위치를 검사 결과 옆에 보존한다.
	FString ResultPath;
	if (FParse::Value(FCommandLine::Get(), TEXT("IGMissingFloorResultPath="), ResultPath))
	{
		ResultPath.TrimQuotesInline();
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(ResultPath), true);
		const AIGNeighborhoodLifeDirector* Neighborhood =
			WorldScene.IsValid() ? WorldScene->GetNeighborhoodLifeDirector() : nullptr;
		const FString Details = FString::Printf(TEXT("%s\nplayer=%s world_seconds=%.3f\nneighborhood=%s\n"),
			*Reason, Player.IsValid() ? *Player->GetActorLocation().ToString() : TEXT("none"),
			GetWorld()->GetTimeSeconds(), Neighborhood ? *Neighborhood->DescribeOutdoorSequenceForTesting() : TEXT("none"));
		FFileHelper::SaveStringToFile(Details, *FPaths::ChangeExtension(ResultPath, TEXT("failure.txt")));
	}
	RequestExit(true);
}

void AIGListenerGreyboxDirector::PassProbe()
{
	GetWorldTimerManager().ClearTimer(ProbeTimer);
	ProbeStep = EProbeStep::Done;
	UE_LOG(
		LogTemp,
		Display,
		TEXT("MISSINGFLOOR_M6_AUDIO PASS: six buses, score states, title window"));
	UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_GREYBOX PASS"));
	RequestExit(false);
}

void AIGListenerGreyboxDirector::RequestExit(const bool bFailed)
{
	FString ResultPath;
	if (FParse::Value(FCommandLine::Get(), TEXT("IGMissingFloorResultPath="), ResultPath))
	{
		ResultPath.TrimQuotesInline();
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(ResultPath), true);
		const FString Result = FString::Printf(TEXT("MISSINGFLOOR_GREYBOX %s step=%d\n"),
			bFailed ? TEXT("FAIL") : TEXT("PASS"), static_cast<int32>(ProbeStep));
		if (!FFileHelper::SaveStringToFile(Result, *ResultPath))
		{
			FPlatformMisc::RequestExitWithStatus(false, 2);
			return;
		}
	}
	// 종료 코드를 분명히 남기고 메인 루프를 정상으로 빠져나가야 로그가 끝까지 적힌다.
	FPlatformMisc::RequestExitWithStatus(false, bFailed ? 1 : 0);
}

void AIGListenerGreyboxDirector::RunArrivalProbe()
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	AIGPrologueWorldScene* Scene = WorldScene.Get();
	if (!Scene || !PuzzleTwo || !Scene->AuditPlayerClearance(Player.Get(), PuzzleTwo->GetBoothDoor()))
	{
		UE_LOG(LogTemp, Error, TEXT("MISSINGFLOOR_ARRIVAL FAIL spatial_clearance"));
		RequestExit(true);
		return;
	}
	const UStaticMeshComponent* BoxComponent = ArrivalParcelBox
		? ArrivalParcelBox->GetPresentationMesh()
		: nullptr;
	if (!ArrivalContract) { FailProbe(TEXT("입주 계약서 없음")); return; }
	const UStaticMeshComponent* ContractMesh = ArrivalContract->GetPresentationMesh();
	const FVector ContractCenter = ContractMesh->Bounds.Origin;
	FHitResult ContractSupport;
	FCollisionQueryParams SupportQuery;
	SupportQuery.AddIgnoredActor(ArrivalContract);
	GetWorld()->LineTraceSingleByChannel(ContractSupport, ContractCenter + FVector(0,0,3),
		ContractCenter - FVector(0,0,12), ECC_Visibility, SupportQuery);
	const float PaperGap = ContractCenter.Z - ContractMesh->Bounds.BoxExtent.Z - ContractSupport.ImpactPoint.Z;
	FHitResult ContractRead;
	GetWorld()->LineTraceSingleByChannel(ContractRead, FVector(-85,-135,1040), ContractCenter, ECC_Visibility);
	if (!ContractSupport.bBlockingHit || PaperGap < -.05f || PaperGap > .15f || ContractRead.GetActor() != ArrivalContract)
	{
		UE_LOG(LogTemp, Error, TEXT("ENTRY_PLACEMENT FAIL paper_gap=%.3f support=%s read=%s"),
			PaperGap, *GetNameSafe(ContractSupport.GetComponent()), *GetNameSafe(ContractRead.GetActor()));
		RequestExit(true); return;
	}
	UE_LOG(LogTemp, Display, TEXT("ENTRY_PLACEMENT PASS paper_gap=%.3f readable=1"), PaperGap);
	AIGReadableNote* Labels = NightThree ? NightThree->GetLabelsNote() : nullptr;
	const UStaticMeshComponent* LabelsMesh = Labels ? Cast<UStaticMeshComponent>(Labels->GetRootComponent()) : nullptr;
	FHitResult LabelsRead;
	if (LabelsMesh)
	{
		GetWorld()->LineTraceSingleByChannel(LabelsRead, LabelsMesh->Bounds.Origin + FVector(0,0,30),
			LabelsMesh->Bounds.Origin - FVector(0,0,1), ECC_Visibility);
	}
	if (!LabelsMesh || LabelsRead.GetActor() != Labels
		|| LabelsMesh->Bounds.GetBox().ExpandBy(.5f).Intersect(ContractMesh->Bounds.GetBox()))
	{ FailProbe(TEXT("배송 라벨이 계약서를 덮거나 읽기 판정이 막힘")); return; }
	UE_LOG(LogTemp, Display, TEXT("ENTRY_LABELS PASS separated=1 readable=1"));
	FHitResult ArrivalNoteHit;
	GetWorld()->LineTraceSingleByChannel(ArrivalNoteHit, FVector(-30, -290, 1018), FVector(-30, -236, 1018), ECC_Visibility);
	FHitResult ArrivalListenHit;
	GetWorld()->LineTraceSingleByChannel(ArrivalListenHit, FVector(-30, -290, 1052), FVector(-30, -236, 1052), ECC_Visibility);
	if (!ArrivalUnit402Note || !Unit402Listen
		|| ArrivalNoteHit.GetActor() != ArrivalUnit402Note || ArrivalListenHit.GetActor() != Unit402Listen)
	{
		UE_LOG(LogTemp, Error, TEXT("MISSINGFLOOR_ARRIVAL FAIL note_trace actor=%s component=%s at=%s listen=%s"),
			*GetNameSafe(ArrivalNoteHit.GetActor()), *GetNameSafe(ArrivalNoteHit.GetComponent()),
			*ArrivalNoteHit.ImpactPoint.ToString(), *GetNameSafe(ArrivalListenHit.GetActor()));
		RequestExit(true);
		return;
	}
	UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_ARRIVAL note_trace=1 listen_trace=1"));
	// 401호 앞은 판정 둘이 한 문에 있다. 아래 호출들은 노크 함수를 직접
	// 부르므로 여기서 실제 눈높이로 겨눠 본다. 서서 정면은 라디오, 서서
	// 손잡이 쪽(피치 약 -31도)과 앉아서 정면은 노크여야 한다.
	{
		FCollisionQueryParams DoorQuery(SCENE_QUERY_STAT(IGArrivalUnit401Aim), false);
		DoorQuery.AddIgnoredActor(Player.Get());
		const FVector StandingEye(-150.0f, -330.0f, 1060.0f);
		const FVector CrouchedEye(-150.0f, -330.0f, 1012.0f);
		FHitResult EarHit;
		FHitResult HandleHit;
		FHitResult CrouchHit;
		GetWorld()->LineTraceSingleByChannel(EarHit, StandingEye,
			FVector(-150.0f, -220.0f, 1060.0f), ECC_Visibility, DoorQuery);
		GetWorld()->LineTraceSingleByChannel(HandleHit, StandingEye,
			FVector(-150.0f, -236.0f, 1004.0f), ECC_Visibility, DoorQuery);
		GetWorld()->LineTraceSingleByChannel(CrouchHit, CrouchedEye,
			FVector(-150.0f, -220.0f, 1012.0f), ECC_Visibility, DoorQuery);
		if (!Unit401Door || !Unit401Radio
			|| EarHit.GetActor() != Unit401Radio
			|| HandleHit.GetActor() != Unit401Door
			|| CrouchHit.GetActor() != Unit401Door)
		{
			UE_LOG(LogTemp, Error, TEXT("MISSINGFLOOR_ARRIVAL FAIL unit401_aim ear=%s handle=%s crouch=%s"),
				*GetNameSafe(EarHit.GetActor()), *GetNameSafe(HandleHit.GetActor()),
				*GetNameSafe(CrouchHit.GetActor()));
			RequestExit(true);
			return;
		}
	}
	UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_ARRIVAL unit401_aim knock=1 listen=1"));
	const UMaterialInterface* BoxMaterial = ArrivalParcelBox
		&& BoxComponent
		? BoxComponent->GetMaterial(0)
		: nullptr;
	const bool bCardboardPbr = BoxMaterial
		&& BoxMaterial->GetPathName().Contains(TEXT("M_MovingBoxCardboardUV"));
	const bool bInitialInteractionGate = ArrivalContract
		&& ArrivalContract->IsInteractionEnabled()
		&& ArrivalParcelBox && ArrivalParcelBox->IsInteractionEnabled()
		&& ArrivalNotebookBox && ArrivalNotebookBox->IsInteractionEnabled()
		&& ArrivalVoicemailBox && ArrivalVoicemailBox->IsInteractionEnabled()
		&& ArrivalStoreBell && ArrivalStoreBell->IsInteractionEnabled()
		&& Unit401Door && Unit401Door->IsInteractionEnabled()
		&& ArrivalUnit402Note && ArrivalUnit402Note->IsInteractionEnabled()
		&& ArrivalRoofLock && ArrivalRoofLock->IsInteractionEnabled()
		&& SleepTarget && !SleepTarget->IsInteractionEnabled();
	const bool bSafeEvening = bProductionMode
		&& Narrative
		&& Narrative->GetNightIndex() == 0
		&& Narrative->HasBeatPlayed(FName(TEXT("Arrival.Started")))
		&& !Narrative->IsHourSealed()
		&& NightPhase && !NightPhase->IsHourActive()
		&& Scene && !Scene->IsTheHourSealed()
		&& Entity && Entity->IsDormant();
	// 이사 날 먼저 복도를 둘러봐도 밤1의 세 구간은 다음 방문을 기다려야 한다.
	const FVector BeforeVisit = Player->GetActorLocation();
	const FRotator BeforeLook = Player->GetControlRotation();
	for (const FVector& Point : { FVector(-30, -300, 998), FVector(232, -300, 998), FVector(-300, -305, 998) })
	{
		CaptureTeleportPlayer(Point, 0, 0);
	}
	CaptureTeleportPlayer(BeforeVisit, BeforeLook.Yaw, BeforeLook.Pitch);
	int32 ArmedNightOneZones = 0;
	for (TActorIterator<AIGZoneTrigger> It(GetWorld()); It; ++It)
	{
		if (It->RequiredNightIndex == 1 && !It->WasTriggered())
		{
			++ArmedNightOneZones;
		}
	}
	const bool bNightOneStillArmed = ArmedNightOneZones == 3
		&& !Scene->IsCorridorExtinguisherDropped()
		&& !Narrative->HasBeatPlayed(FName(TEXT("Night1.Sighting")))
		&& !Narrative->HasBeatPlayed(FName(TEXT("Night1.Extinguisher")))
		&& !Narrative->HasBeatPlayed(FName(TEXT("Night1.Unit402Knock")));
	if (!bNightOneStillArmed)
	{
		UE_LOG(LogTemp, Error, TEXT("MISSINGFLOOR_ARRIVAL FAIL early_night_beat armed=%d"), ArmedNightOneZones);
		RequestExit(true);
		return;
	}
	UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_ARRIVAL night_beats_armed=3 early_beats=0"));
	const bool bBoxPlacement = BoxComponent
		&& BoxComponent->Bounds.Origin.Equals(FVector(20.0f, 70.0f, 924.0f), 2.0f)
		&& BoxComponent->Bounds.BoxExtent.Equals(FVector(24.0f, 19.0f, 24.0f), 2.0f);
	if (!bSafeEvening || !bInitialInteractionGate || !bCardboardPbr || !bBoxPlacement)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("MISSINGFLOOR_ARRIVAL FAIL: safe=%d gate=%d cardboard_pbr=%d placement=%d"),
			bSafeEvening ? 1 : 0,
			bInitialInteractionGate ? 1 : 0,
			bCardboardPbr ? 1 : 0,
			bBoxPlacement ? 1 : 0);
		RequestExit(true);
		return;
	}
	UE_LOG(
		LogTemp,
		Display,
		TEXT("MISSINGFLOOR_ARRIVAL box mesh=%s actor=%s bounds_origin=%s bounds_extent=%s scale=%s visible=%d registered=%d nanite_disabled=%d"),
		BoxComponent && BoxComponent->GetStaticMesh()
			? *BoxComponent->GetStaticMesh()->GetPathName()
			: TEXT("none"),
		ArrivalParcelBox ? *ArrivalParcelBox->GetActorLocation().ToCompactString() : TEXT("none"),
		BoxComponent ? *BoxComponent->Bounds.Origin.ToCompactString() : TEXT("none"),
		BoxComponent ? *BoxComponent->Bounds.BoxExtent.ToCompactString() : TEXT("none"),
		BoxComponent ? *BoxComponent->GetComponentScale().ToCompactString() : TEXT("none"),
		BoxComponent && BoxComponent->IsVisible() ? 1 : 0,
		BoxComponent && BoxComponent->IsRegistered() ? 1 : 0,
		BoxComponent && BoxComponent->bDisallowNanite ? 1 : 0);

	HandleArrivalEvidence(ArrivalRoofLock);
	const bool bRoofFirstSafe = !Narrative->HasBeatPlayed(FName(TEXT("Arrival.Complete"))) && !SleepTarget->IsInteractionEnabled();
	HandleArrivalEvidence(ArrivalStoreBell);
	HandleUnit401Knocked(Unit401Door);
	HandleArrivalEvidence(ArrivalUnit402Note);
	HandleArrivalEvidence(ArrivalVoicemailBox);
	// 먼저 읽은 단서를 다시 확인해도 취침이나 밤 진행이 열리지 않는다.
	FIGInteractionContext Recheck; Recheck.Interactor = Player.Get();
	ArrivalVoicemailBox->CompleteInteraction_Implementation(Recheck);
	if (!ArrivalVoicemailBox->IsInteractionEnabled() || SleepTarget->IsInteractionEnabled()
		|| Narrative->HasBeatPlayed(FName(TEXT("Arrival.Complete"))))
	{ FailProbe(TEXT("입주 단서 재확인 후 진행 단계가 바뀜")); return; }
	HandleArrivalEvidence(ArrivalNotebookBox);
	HandleArrivalEvidence(ArrivalParcelBox);
	const bool bLastClueRequired = !SleepTarget->IsInteractionEnabled();
	HandleArrivalEvidence(ArrivalContract);
	const bool bRereadable = ArrivalContract->IsInteractionEnabled() && ArrivalParcelBox->IsInteractionEnabled()
		&& ArrivalNotebookBox->IsInteractionEnabled() && ArrivalVoicemailBox->IsInteractionEnabled()
		&& ArrivalUnit402Note->IsInteractionEnabled();
	if (!bRereadable) { FailProbe(TEXT("입주 단서를 다시 읽을 수 없음")); return; }
	UE_LOG(LogTemp, Display, TEXT("ENTRY_NARRATIVE PASS legacy_dressing=0 rereadable=5 repeat_progress=0"));
	HandleNeighborhoodDeliveryRead(NeighborhoodDeliveryNote, true);
	const bool bDeliverySaved = Narrative->HasBeatPlayed(FName(TEXT("Neighborhood.Delivery")))
		&& GetNarinCounterLine().EqualTo(NSLOCTEXT("IGMissingFloor", "NarinDeliveryAnswer",
			"작년 여름에 몇 번 맡아 드렸어요. 마지막 건 건물주 아저씨가 찾아가셨고요. 오빠분이 부탁했다고 하던데요."));
	if (!bRoofFirstSafe || !bLastClueRequired || !SleepTarget->IsInteractionEnabled() || !bDeliverySaved)
	{
		UE_LOG(LogTemp, Error, TEXT("MISSINGFLOOR_ARRIVAL FAIL free_order=%d last_clue=%d sleep=%d delivery=%d"),
			bRoofFirstSafe, bLastClueRequired, SleepTarget->IsInteractionEnabled(), bDeliverySaved);
		RequestExit(true);
		return;
	}

	UE_LOG(
		LogTemp,
		Display,
		TEXT("MISSINGFLOOR_ARRIVAL PASS props=7 night=0 hour_sealed=0 cardboard_pbr=1 free_order=1 delivery_branch=1"));
	if (FParse::Param(FCommandLine::Get(), TEXT("IGArrivalSaveWrite")))
	{
		// 저장하기 전에 첫 외출을 한다. 공동현관을 나서 골목 동쪽으로 걸어가면 샛길에서 오토바이가
		// 튀어나온다. 동네 연출이 실제로 띄운 일이 밤 번호 0에서 기록되고 입주 자동 저장에 들어가야
		// 한다. 다시 실행한 게임(-IGArrivalSaveRead)이 그 기록과 연석의 오토바이를 본다.
		AIGNeighborhoodLifeDirector* Neighborhood =
			WorldScene.IsValid() ? WorldScene->GetNeighborhoodLifeDirector() : nullptr;
		if (!Neighborhood || !Player.IsValid())
		{
			UE_LOG(LogTemp, Error, TEXT("MISSINGFLOOR_ARRIVAL FAIL near_miss_setup"));
			FailProbe(TEXT("첫 외출을 볼 동네 연출이나 플레이어가 없음"));
			return;
		}
		// 앞의 단서 확인이 플레이어를 편의점까지 옮기면서 첫 외출이 이미 걸렸다가 「샛길을 지났다」로
		// 접혔다. 실제로는 현관에서 동쪽으로 걸어가는 길이라 그 사이에 오토바이가 나온다. 다시 건다.
		// 공동현관(X 643)에서 동쪽으로 몇 걸음, 골목 가운데다. 오토바이는 X 820~1500에서 띄운다.
		// CharacterMovement에도 순간 이동을 알려 이전 자리의 바닥과 속도를 이어 쓰지 않게 한다.
		// 위치만 바꾸면 프레임 순서에 따라 검사 캐릭터가 골목 밖으로 튕겨 나갔다.
		Player->GetCharacterMovement()->StopMovementImmediately();
		if (!Player->TeleportTo(FVector(1000.0f, -540.0f, 100.0f), Player->GetActorRotation()))
		{
			FailProbe(TEXT("첫 외출 검사 시작 위치에 설 수 없음"));
			return;
		}
		Player->GetCharacterMovement()->StopMovementImmediately();
		Neighborhood->RearmOutdoorSequenceForTesting();
		UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_ARRIVAL near_miss_setup at=%s"), *Player->GetActorLocation().ToCompactString());
		// 마지막 단서까지 비동기 저장이 끝난 뒤 프로세스를 종료한다.
		const double StartedAt = FPlatformTime::Seconds();
		const TSharedRef<bool> bNearMissSaveRequested = MakeShared<bool>(false);
		GetWorldTimerManager().SetTimer(SetupTimer, FTimerDelegate::CreateWeakLambda(this, [this, StartedAt, bNearMissSaveRequested]()
		{
			UIGSaveSubsystem* Save = GetGameInstance()->GetSubsystem<UIGSaveSubsystem>();
			const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
			// 자기 타이머를 지우는 순간 이 람다와 캡처가 해제된다. 지우기는 갈래마다 맨 끝에 둔다.
			if (!Save || !Narrative || FPlatformTime::Seconds() - StartedAt > 30.0)
			{
				UE_LOG(LogTemp, Error, TEXT("MISSINGFLOOR_ARRIVAL FAIL near_miss=%d at=%s"), *bNearMissSaveRequested ? 1 : 0,
					Player.IsValid() ? *Player->GetActorLocation().ToCompactString() : TEXT("none"));
				FailProbe(*bNearMissSaveRequested ? TEXT("입주 조사 결과의 자동 저장이 끝나지 않음")
					: TEXT("첫 외출에서 오토바이가 나오지 않음"));
				GetWorldTimerManager().ClearTimer(SetupTimer);
			}
			else if (!*bNearMissSaveRequested)
			{
				if (Narrative->HasBeatPlayed(FName(TEXT("Neighborhood.ScooterNearMiss"))))
				{
					UE_LOG(LogTemp, Display, TEXT("MISSINGFLOOR_ARRIVAL near_miss=1 night=%d"), Narrative->GetNightIndex());
					*bNearMissSaveRequested = true;
					RequestArrivalAutosave();
				}
			}
			else if (!Save->IsBusy())
			{
				RequestExit(!Save->HasCompatibleAutosave());
				GetWorldTimerManager().ClearTimer(SetupTimer);
			}
		}), 0.1f, true);
		return;
	}
	RequestExit(false);
}
