#include "Sequence/IGListenerPursuitProbe.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IGPrologueWorldScene.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Entity/IGListenerEntity.h"
#include "Entity/IGNoiseSubsystem.h"
#include "Engine/PointLight.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ShaderCompiler.h"
#include "UnrealClient.h"
#include "EngineUtils.h"
#include "IndieGame.h"
#include "Interaction/IGSwingDoor.h"
#include "Narrative/IGMissingFloorNarrativeSubsystem.h"
#include "Player/IGPlayerCharacter.h"

namespace IGPursuitProbe
{
	/** 밤2 관리실의 무너진 자재 자리. 관리실 바닥 위 몸 높이다. */
	const FVector CollapseAt(200.0f, -170.0f, 96.0f);
	/** 유담은 옥상 통로에 둔다. 위층 사람이 오를 수 없는 자리라 손이 닿지 않는다. */
	const FVector PlayerParked(-60.0f, 220.0f, 1298.0f);
	/** 한 틱에 이보다 많이 옮겨졌으면 걸음이 아니라 순간이동이다. */
	constexpr float TeleportStep = 60.0f;
	/** 계단 위에서 몸 밑 바닥과의 틈 상한. 디딤판 가운데를 잇는 선이라 반 단까지는 흔들린다. */
	constexpr float StairFloorGapLimit = 22.0f;

	/**
	 * 촬영 카메라. 4층 참에서 동쪽 계단을 내려다보는 것, 3·4층 사이 서쪽 계단 위에서 반 층 참 쪽을 보는 것,
	 * 3층 복도 출입구에서 참을 보는 것, 1층 연결통로 서쪽에서 관리실 문 쪽을 보는 것, 3층 참 남서쪽 구석 위에서
	 * 출입구 쪽을 내려다보는 것(되돌아서기), 1층 로비 남동쪽 구석 위에서 로비를 내려다보는 것, 1층 필로티 동쪽 위에서
	 * 손수레 자리를 보는 것, 연결통로 남동쪽 위에서 관리실 문간을 보는 것.
	 */
	struct FShotCamera
	{
		FVector Location;
		FRotator Rotation;
		FVector Lamp;
	};
	const FShotCamera ShotCameras[] = {
		{FVector(-407.5f, -330.0f, 1040.0f), FRotator(-30.0f, 90.0f, 0.0f), FVector(-407.5f, -200.0f, 980.0f)},
		{FVector(-522.5f, -140.0f, 880.0f), FRotator(-28.0f, 90.0f, 0.0f), FVector(-500.0f, -20.0f, 860.0f)},
		{FVector(-300.0f, -300.0f, 760.0f), FRotator(-25.0f, 180.0f, 0.0f), FVector(-420.0f, -300.0f, 760.0f)},
		{FVector(-70.0f, -345.0f, 165.0f), FRotator(-10.0f, 14.0f, 0.0f), FVector(120.0f, -300.0f, 200.0f)},
		{FVector(-565.0f, -365.0f, 790.0f), FRotator(-45.0f, 22.0f, 0.0f), FVector(-450.0f, -300.0f, 780.0f)},
		{FVector(690.0f, -365.0f, 190.0f), FRotator(-48.0f, 144.0f, 0.0f), FVector(600.0f, -280.0f, 180.0f)},
		{FVector(-95.0f, -335.0f, 175.0f), FRotator(-49.0f, 159.0f, 0.0f), FVector(-180.0f, -300.0f, 190.0f)},
		{FVector(265.0f, -355.0f, 180.0f), FRotator(-51.0f, 132.0f, 0.0f), FVector(200.0f, -300.0f, 190.0f)},
		{FVector(280.0f, -360.0f, 1065.0f), FRotator(-25.0f, 156.0f, 0.0f), FVector(135.0f, -320.0f, 1100.0f)},
	};
	constexpr int32 BoothCamera = 3;
	constexpr int32 LandingTurnCamera = 4;
	constexpr int32 LobbyCamera = 5;
	constexpr int32 CartCamera = 6;
	constexpr int32 BoothDoorwayCamera = 7;
	constexpr int32 HomeDoorCamera = 8;
}

AIGListenerPursuitProbe::AIGListenerPursuitProbe()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AIGListenerPursuitProbe::Configure(
	AIGListenerEntity* InEntity,
	AIGPlayerCharacter* InPlayer,
	UIGNoiseSubsystem* InNoise)
{
	Entity = InEntity;
	Player = InPlayer;
	Noise = InNoise;
	if (USkeletalMeshComponent* Mesh = InEntity ? InEntity->FindComponentByClass<USkeletalMeshComponent>() : nullptr)
	{
		// 렌더링을 끈 60fps 검사에서도 실제 동작의 뼈와 문짝을 비교한다.
		Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	}
	bClipShots = FParse::Param(FCommandLine::Get(), TEXT("IGListenerPursuitClipShots"));
	bShots = bClipShots || FParse::Param(FCommandLine::Get(), TEXT("IGListenerPursuitShots"));
}

void AIGListenerPursuitProbe::Check(const bool bCondition, const TCHAR* Name)
{
	Failures += bCondition ? 0 : 1;
	UE_LOG(LogIndieGame, Display, TEXT("PURSUIT_CHECK %s %s"), Name, bCondition ? TEXT("PASS") : TEXT("FAIL"));
}

void AIGListenerPursuitProbe::Report(const FVector& Location, const float Loudness)
{
	if (UIGNoiseSubsystem* Subsystem = Noise.Get())
	{
		Subsystem->ReportNoiseUnmasked(Location, Loudness, Player.Get());
	}
}

float AIGListenerPursuitProbe::FeetZ() const
{
	const AIGListenerEntity* Listener = Entity.Get();
	return Listener ? Listener->GetActorLocation().Z - 60.0f : 0.0f;
}

void AIGListenerPursuitProbe::Shoot(const TCHAR* Name)
{
	if (GShaderCompilingManager)
	{
		GShaderCompilingManager->FinishAllCompilation();
	}
	const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("PursuitReview")));
	IFileManager::Get().MakeDirectory(*Directory, true);
	const FString Path = FPaths::Combine(Directory, FString::Printf(TEXT("%s.png"), Name));
	FScreenshotRequest::RequestScreenshot(Path, false, false);
	LastShotSeconds = TotalSeconds;
	ShotsTaken.Add(FName(Name));
	if (const AIGListenerEntity* Listener = Entity.Get())
	{
		UE_LOG(LogIndieGame, Display, TEXT("PURSUIT_SHOT %s at=%s"), *Path, *Listener->GetActorLocation().ToCompactString());
	}
}

bool AIGListenerPursuitProbe::ViewFromShotCamera(const int32 Index)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	if (ShotCameras.IsEmpty())
	{
		for (const IGPursuitProbe::FShotCamera& Spec : IGPursuitProbe::ShotCameras)
		{
			ACameraActor* Camera = World->SpawnActor<ACameraActor>(Spec.Location, Spec.Rotation);
			if (Camera)
			{
				Camera->GetCameraComponent()->SetFieldOfView(80.0f);
			}
			ShotCameras.Add(Camera);
			if (APointLight* Lamp = World->SpawnActor<APointLight>(Spec.Lamp, FRotator::ZeroRotator))
			{
				Lamp->PointLightComponent->SetMobility(EComponentMobility::Movable);
				Lamp->PointLightComponent->SetIntensity(2400.0f);
				Lamp->PointLightComponent->SetAttenuationRadius(700.0f);
				Lamp->PointLightComponent->SetCastShadows(true);
			}
		}
	}
	if (Index == ActiveShotCamera || !ShotCameras.IsValidIndex(Index) || !ShotCameras[Index].IsValid())
	{
		return false;
	}
	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		PC->SetViewTargetWithBlend(ShotCameras[Index].Get(), 0.0f);
		// 밤 제목과 안내 글자가 화면을 덮지 않게 한다.
		if (AHUD* Hud = PC->GetHUD())
		{
			Hud->bShowHUD = false;
		}
	}
	ActiveShotCamera = Index;
	// 카메라를 바꾼 프레임은 아직 예전 화면이다.
	LastShotSeconds = TotalSeconds;
	return true;
}

void AIGListenerPursuitProbe::UpdateShots()
{
	const AIGListenerEntity* Listener = Entity.Get();
	if (!bShots || !Listener)
	{
		return;
	}
	const FVector At = Listener->GetActorLocation();
	const float Feet = FeetZ();
	if (bClipShots)
	{
		UpdateClipShots(At, Feet);
		return;
	}
	if (Phase == 10)
	{
		if (ViewFromShotCamera(0) || TotalSeconds - LastShotSeconds < 0.12)
		{
			return;
		}
		// 같은 시점에서 뒤로 기는 몸과 디딤판, 양쪽 벽을 함께 본다.
		for (int32 Shot = 0; Shot < 3; ++Shot)
		{
			const FString Name = FString::Printf(TEXT("stair-reverse-%d"), Shot + 1);
			if (PhaseSeconds > 0.3f + Shot * 0.4f && !ShotsTaken.Contains(FName(*Name)))
			{
				Shoot(*Name);
				break;
			}
		}
		return;
	}
	if (Phase == 11)
	{
		if (!ViewFromShotCamera(IGPursuitProbe::BoothDoorwayCamera)
			&& TotalSeconds - LastShotSeconds > 0.12 && PhaseSeconds > 2.0f
			&& !ShotsTaken.Contains(FName(TEXT("desk-noise-search"))))
		{
			Shoot(TEXT("desk-noise-search"));
		}
		return;
	}
	if (Phase >= 12 && Phase <= 15)
	{
		const TCHAR* Name = Phase == 15 ? TEXT("home-door-wall-backout") : Phase == 14 ? TEXT("home-door-backout")
			: (Phase == 12 ? TEXT("home-door-wait") : TEXT("home-door-pass"));
		if (!ViewFromShotCamera(IGPursuitProbe::HomeDoorCamera) && TotalSeconds - LastShotSeconds > 0.12
			&& (Phase == 13 ? At.X > 145.0f : PhaseSeconds > 1.8f) && !ShotsTaken.Contains(FName(Name)))
		{
			Shoot(Name);
		}
		return;
	}
	// 1층 로비에서 크게 돌아서는 것은 돌기 시작한 때부터 0.3초마다 찍는다. 유담이 계단을 오르는 발소리(6단계)를 듣고
	// 돌아서는 일이 많다.
	const bool bInLobby = Phase >= 3 && Phase <= 6 && Feet < 60.0f && At.X > 455.0f;
	// 내려오는 길(3단계)과 1층에 내려와 뒤지는 동안(4·5단계), 로비에서 돌아서는 때, 3층 참에서 되돌아서는 동안(8단계)만
	// 찍는다.
	if (Phase < 3 || (Phase > 5 && Phase != 8 && !bInLobby))
	{
		return;
	}
	if (bInLobby && LobbyTurnStartedAt < 0.0f && Listener->IsTurningAround())
	{
		LobbyTurnStartedAt = TotalSeconds;
	}
	const float InLobby = LobbyTurnStartedAt < 0.0f ? -1.0f : TotalSeconds - LobbyTurnStartedAt;
	const float InTurn = Phase == 8 ? PhaseSeconds : -1.0f;
	// 동쪽 계단과 반 층 참 동쪽은 4층 참에서, 반 층 참 서쪽과 서쪽 계단은 서쪽 계단 위에서, 3층 참은 출입구에서
	// 본다. 서쪽 계단 위 카메라에서는 두 계단 사이 벽이 반 층 참 동쪽을 가린다. 1층은 관리실 문 쪽을 보고, 로비에서
	// 돌아설 때는 로비 구석에서, 3층 참 되돌이는 참 남서쪽 구석에서 본다.
	const int32 Want = Phase == 8 ? IGPursuitProbe::LandingTurnCamera
		: bInLobby ? IGPursuitProbe::LobbyCamera
		: Phase >= 4 ? IGPursuitProbe::BoothCamera : (Feet < 615.0f ? 2 : (At.X > -440.0f ? 0 : 1));
	if (ViewFromShotCamera(Want) || TotalSeconds - LastShotSeconds < 0.12)
	{
		return;
	}
	struct FMoment
	{
		const TCHAR* Name;
		bool bNow;
	};
	const FMoment Moments[] = {
		{TEXT("pursuit-east-flight"), Feet > 790.0f && Feet < 840.0f && At.X > -460.0f},
		{TEXT("pursuit-half-turn-east"), FMath::Abs(Feet - 750.0f) < 4.0f && At.X > -440.0f && At.Y > 10.0f},
		{TEXT("pursuit-half-turn-north"), FMath::Abs(Feet - 750.0f) < 4.0f && FMath::Abs(At.X + 465.0f) < 12.0f},
		{TEXT("pursuit-half-turn-west"), FMath::Abs(Feet - 750.0f) < 4.0f && At.X < -485.0f && At.Y > -10.0f},
		{TEXT("pursuit-west-flight"), Feet > 712.0f && Feet < 742.0f && At.X < -470.0f},
		{TEXT("pursuit-landing-west"), FMath::Abs(Feet - 600.0f) < 4.0f && At.X < -490.0f && At.Y < -265.0f},
		{TEXT("pursuit-landing-south"), FMath::Abs(Feet - 600.0f) < 4.0f && FMath::Abs(At.X + 465.0f) < 12.0f && At.Y < -275.0f},
		{TEXT("pursuit-landing-east"), FMath::Abs(Feet - 600.0f) < 4.0f && At.X > -440.0f && At.Y < -255.0f},
		{TEXT("booth-open-pass"), Phase >= 4 && At.X > 30.0f && At.X < 110.0f && At.Y < -265.0f},
		{TEXT("booth-open-enter"), Phase >= 4 && At.X > 130.0f && At.X < 200.0f && At.Y > -270.0f},
		{TEXT("lobby-turn-1"), bInLobby && InLobby > 0.1f},
		{TEXT("lobby-turn-2"), bInLobby && InLobby > 0.4f},
		{TEXT("lobby-turn-3"), bInLobby && InLobby > 0.7f},
		{TEXT("lobby-turn-4"), bInLobby && InLobby > 1.0f},
		{TEXT("lobby-turn-5"), bInLobby && InLobby > 1.3f},
		{TEXT("lobby-turn-6"), bInLobby && InLobby > 1.7f},
		{TEXT("uturn-door-junction-1"), UTurnCase == 0 && InTurn > 0.3f},
		{TEXT("uturn-door-junction-2"), UTurnCase == 0 && InTurn > 0.8f},
		{TEXT("uturn-door-junction-3"), UTurnCase == 0 && InTurn > 1.3f},
		{TEXT("uturn-door-east-1"), UTurnCase == 1 && InTurn > 0.3f},
		{TEXT("uturn-door-east-2"), UTurnCase == 1 && InTurn > 0.7f},
		{TEXT("uturn-junction-door-1"), UTurnCase == 2 && InTurn > 0.3f},
		{TEXT("uturn-junction-door-2"), UTurnCase == 2 && InTurn > 0.7f},
		{TEXT("uturn-junction-door-3"), UTurnCase == 2 && InTurn > 1.1f},
		{TEXT("uturn-junction-east-1"), UTurnCase == 3 && InTurn > 0.3f},
		{TEXT("uturn-junction-east-2"), UTurnCase == 3 && InTurn > 0.6f},
	};
	for (const FMoment& Moment : Moments)
	{
		if (Moment.bNow && !ShotsTaken.Contains(FName(Moment.Name)))
		{
			Shoot(Moment.Name);
			return;
		}
	}
}

void AIGListenerPursuitProbe::UpdateClipShots(const FVector& At, const float Feet)
{
	// -IGListenerPursuitClipShots. 관통을 고치며 보는 컷만 찍는다. 필로티에서 손수레를 지나는 몸(뒤질 때 동쪽으로, 쫓을 때
	// 서쪽으로)과 관리실 문간으로 꺾어 들고 나오는 몸이다. 그 자리에 다가오면 미리 카메라를 돌려 두고, 그 자리에 들면
	// 찍는다. 손수레 자리는 -IGClipAuditTrace에서 가장 깊이 묻혔던 프레임, 관리실은 문간에 들고 나는 때다.
	struct FSpot
	{
		const TCHAR* Name;
		bool bNear;
		bool bNow;
		int32 Camera;
	};
	const bool bGround = Feet < 60.0f;
	const bool bCartLane = bGround && FMath::Abs(At.Y + 302.0f) < 12.0f;
	// 관리실 책상 앞까지 들어갔다 나온 뒤면 나가는 길이다.
	if (bGround && At.X > 100.0f && At.X < 230.0f && At.Y > -222.0f)
	{
		bBoothVisited = true;
	}
	const bool bBoothDoorway = bGround && At.X > 120.0f && At.X < 215.0f;
	const FSpot Spots[] = {
		{TEXT("clip-cart-search"), bCartLane && Phase >= 4 && Phase <= 5 && At.X > -330.0f && At.X < -215.0f,
			bCartLane && Phase >= 4 && Phase <= 5 && At.X > -245.0f && At.X < -215.0f, IGPursuitProbe::CartCamera},
		{TEXT("clip-cart-chase"), bCartLane && Phase == 6 && At.X > -165.0f && At.X < -60.0f,
			bCartLane && Phase == 6 && At.X > -200.0f && At.X < -165.0f, IGPursuitProbe::CartCamera},
		{TEXT("clip-booth-turn-in"), bGround && Phase >= 4 && !bBoothVisited && At.X > 40.0f && At.X < 300.0f && At.Y < -240.0f,
			bBoothDoorway && Phase >= 4 && !bBoothVisited && At.Y > -270.0f && At.Y < -240.0f, IGPursuitProbe::BoothDoorwayCamera},
		{TEXT("clip-booth-turn-out"), bBoothDoorway && Phase >= 4 && bBoothVisited && At.Y > -260.0f,
			bBoothDoorway && Phase >= 4 && bBoothVisited && At.Y > -300.0f && At.Y < -270.0f, IGPursuitProbe::BoothDoorwayCamera},
	};
	for (const FSpot& Spot : Spots)
	{
		if ((Spot.bNear || Spot.bNow) && !ShotsTaken.Contains(FName(Spot.Name)))
		{
			if (!ViewFromShotCamera(Spot.Camera) && Spot.bNow && TotalSeconds - LastShotSeconds >= 0.12)
			{
				Shoot(Spot.Name);
			}
			return;
		}
	}
}

void AIGListenerPursuitProbe::Track(const float DeltaSeconds)
{
	AIGListenerEntity* Listener = Entity.Get();
	if (!Listener)
	{
		return;
	}
	const FVector Location = Listener->GetActorLocation();
	LastTickDistance = bHasLast ? FVector::Dist(Location, LastLocation) : 0.0f;
	if (bHasLast)
	{
		MaxStepPerTick = FMath::Max(MaxStepPerTick, LastTickDistance);
	}
	LastLocation = Location;
	bHasLast = true;
	const float Feet = FeetZ();
	LowestFeetZ = FMath::Min(LowestFeetZ, Feet);
	HighestFeetZ = FMath::Max(HighestFeetZ, Feet);

	if (AIGPrologueWorldScene::IsOnStairFlight(Location))
	{
		++StairSamples;
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(IGPursuitFloorGap), false, Listener);
		if (AIGPlayerCharacter* Character = Player.Get())
		{
			Params.AddIgnoredActor(Character);
		}
		if (GetWorld()->LineTraceSingleByChannel(
				Hit, Location, Location - FVector(0.0f, 0.0f, 250.0f), ECC_Visibility, Params))
		{
			MaxFloorGapOnStairs = FMath::Max(MaxFloorGapOnStairs, FMath::Abs(Feet - Hit.ImpactPoint.Z));
		}
		if (const USkeletalMeshComponent* Mesh = Listener->FindComponentByClass<USkeletalMeshComponent>())
		{
			MaxBodyPitch = FMath::Max(MaxBodyPitch, FMath::Abs(Mesh->GetRelativeRotation().Pitch));
		}
	}

	TrackLogSeconds += DeltaSeconds;
	if (TrackLogSeconds >= 0.5f)
	{
		TrackLogSeconds = 0.0f;
		const USkeletalMeshComponent* Mesh = Listener->FindComponentByClass<USkeletalMeshComponent>();
		UE_LOG(LogIndieGame, Display, TEXT("PURSUIT_TRACK t=%.1f phase=%d state=%d at=%s pitch=%.1f"),
			TotalSeconds, Phase, static_cast<int32>(Listener->GetListenerState()),
			*Location.ToCompactString(), Mesh ? Mesh->GetRelativeRotation().Pitch : 0.0f);
	}
}

void AIGListenerPursuitProbe::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	PhaseSeconds += DeltaSeconds;
	TotalSeconds += DeltaSeconds;
	AIGListenerEntity* Listener = Entity.Get();
	AIGPlayerCharacter* Character = Player.Get();
	if (!Listener || !Character || !Noise.IsValid())
	{
		Check(false, TEXT("stage_actors"));
		Finish();
		return;
	}
	if (Phase >= 1)
	{
		Track(DeltaSeconds);
		UpdateShots();
	}
	const EIGListenerState State = Listener->GetListenerState();
	if (State == EIGListenerState::CaptureHold && Phase != 9)
	{
		Check(false, TEXT("no_capture_during_probe"));
		Finish();
		return;
	}

	switch (Phase)
	{
	case 0:
		// 촬영할 때는 문을 열기 전에 닫힌 관리실 문부터 찍는다. 셰이더와 텍스처가 다 올라오도록 몇 초 둔다.
		if (bShots && PhaseSeconds < 4.0f)
		{
			ViewFromShotCamera(IGPursuitProbe::BoothCamera);
			if (PhaseSeconds >= 3.5f && !ShotsTaken.Contains(FName(TEXT("booth-closed"))))
			{
				Shoot(TEXT("booth-closed"));
			}
			return;
		}
		if (PhaseSeconds < 0.5f)
		{
			return;
		}
		// 밤2의 속도와 귀로 잰다. 관리실 붕괴가 밤2의 일이다.
		if (UGameInstance* GameInstance = GetGameInstance())
		{
			if (UIGMissingFloorNarrativeSubsystem* Narrative =
					GameInstance->GetSubsystem<UIGMissingFloorNarrativeSubsystem>())
			{
				Narrative->SetNightIndex(2);
			}
		}
		Listener->RefreshNightTuning();
		Character->GetCharacterMovement()->StopMovementImmediately();
		Character->SetActorLocation(IGPursuitProbe::PlayerParked, false, nullptr, ETeleportType::TeleportPhysics);
		Listener->ParkForBeat(FVector(60.0f, -305.0f, AIGPrologueWorldScene::FourthFloorZ), 180.0f);
		// 밤2에 유담은 관리실 문을 열고 들어가 있다. 열어 둔 문으로 위층 사람이 들어와 책상
		// 밑을 뒤지는지 본다.
		for (TActorIterator<AIGSwingDoor> It(GetWorld()); It; ++It)
		{
			if (It->GetName().Contains(TEXT("BoothDoor")))
			{
				It->ForceOpenState(true);
			}
		}
		Phase = 1;
		PhaseSeconds = 0.0f;
		break;

	case 1:
		if (PhaseSeconds >= 1.0f && PhaseSeconds - DeltaSeconds < 1.0f)
		{
			Report(IGPursuitProbe::CollapseAt, 0.95f);
		}
		if (PhaseSeconds >= 1.55f)
		{
			Report(IGPursuitProbe::CollapseAt + FVector(30.0f, 20.0f, 0.0f), 0.95f);
			SilenceStartedAt = TotalSeconds;
			Phase = 2;
			PhaseSeconds = 0.0f;
		}
		break;

	case 2:
		if (State == EIGListenerState::Chasing)
		{
			Check(true, TEXT("collapse_starts_chase"));
			Phase = 3;
			PhaseSeconds = 0.0f;
		}
		else if (PhaseSeconds > 2.0f)
		{
			Check(false, TEXT("collapse_starts_chase"));
			Finish();
		}
		break;

	case 3:
		if (FeetZ() < 60.0f)
		{
			UE_LOG(LogIndieGame, Display, TEXT("PURSUIT_DESCENT seconds=%.2f"), PhaseSeconds);
			Check(true, TEXT("descends_stairs_to_first_floor"));
			// 4층 복도에서 1층까지 길은 30 m 남짓이다. 벽 끝이나 문틀에 걸려 서지 않았다면
			// 추격 빠르기로 열 몇 초 안이다.
			Check(PhaseSeconds <= 16.0f, TEXT("descends_without_getting_stuck"));
			Phase = 4;
			PhaseSeconds = 0.0f;
		}
		else if (PhaseSeconds > 30.0f)
		{
			Check(false, TEXT("descends_stairs_to_first_floor"));
			Finish();
		}
		break;

	case 4:
		// 소리가 끊긴 뒤. 곧바로 순찰로 돌아가면 실패다. 둘레를 뒤져야 한다.
		if (State == EIGListenerState::Patrolling)
		{
			bReturnedToPatrolEarly = true;
		}
		if (State == EIGListenerState::Searching)
		{
			Check(!bReturnedToPatrolEarly, TEXT("no_patrol_before_search"));
			Phase = 5;
			PhaseSeconds = 0.0f;
		}
		else if (PhaseSeconds > 25.0f)
		{
			Check(false, TEXT("enters_search_after_losing_sound"));
			Finish();
		}
		break;

	case 5:
	{
		// 수색. 여러 자리에서 멈춰 귀를 대는지 본다.
		const float Speed = DeltaSeconds > 0.0f ? LastTickDistance / DeltaSeconds : 0.0f;
		if (State == EIGListenerState::Searching)
		{
			SearchingSeconds += DeltaSeconds;
		}
		StillSeconds = Speed < 5.0f ? StillSeconds + DeltaSeconds : 0.0f;
		if (StillSeconds >= 1.2f)
		{
			bool bNew = true;
			for (const FVector& Spot : PauseSpots)
			{
				if (FVector::Dist2D(Spot, Listener->GetActorLocation()) < 150.0f)
				{
					bNew = false;
				}
			}
			if (bNew)
			{
				PauseSpots.Add(Listener->GetActorLocation());
				UE_LOG(LogIndieGame, Display, TEXT("PURSUIT_SEARCH_PAUSE at=%s"),
					*Listener->GetActorLocation().ToCompactString());
			}
		}
		if (State == EIGListenerState::Patrolling && SearchingSeconds < 12.0f)
		{
			Check(false, TEXT("search_lasts_long_enough"));
			Finish();
			break;
		}
		if (PauseSpots.Num() >= 2 && SearchingSeconds >= 12.0f)
		{
			Check(true, TEXT("search_lasts_long_enough"));
			Check(PauseSpots.Num() >= 2, TEXT("search_listens_at_several_spots"));
			// 이제 유담이 1층에서 계단을 뛰어 올라간다.
			ClimbNoises.Reset();
			for (int32 Floor = 0; Floor < 3; ++Floor)
			{
				TArray<FVector> Feet;
				AIGPrologueWorldScene::GetStairClimbFeet(Floor, Feet);
				for (int32 Index = Floor == 0 ? 0 : 1; Index < Feet.Num(); ++Index)
				{
					ClimbNoises.Add(Feet[Index] + FVector(0.0f, 0.0f, 96.0f));
				}
			}
			ClimbNoises.Add(FVector(-180.0f, -305.0f, AIGPrologueWorldScene::FourthFloorZ + 96.0f));
			ClimbNoises.Add(FVector(60.0f, -305.0f, AIGPrologueWorldScene::FourthFloorZ + 96.0f));
			ClimbNoiseIndex = 0;
			ClimbNoiseSeconds = 0.0f;
			Phase = 6;
			PhaseSeconds = 0.0f;
		}
		else if (PhaseSeconds > 60.0f)
		{
			Check(false, TEXT("search_listens_at_several_spots"));
			Finish();
		}
		break;
	}

	case 6:
		ClimbNoiseSeconds += DeltaSeconds;
		if (ClimbNoises.IsValidIndex(ClimbNoiseIndex) && ClimbNoiseSeconds >= 0.45f)
		{
			ClimbNoiseSeconds = 0.0f;
			// 철판 계단을 뛰는 발소리(0.62).
			Report(ClimbNoises[ClimbNoiseIndex], 0.62f);
			++ClimbNoiseIndex;
			SilenceStartedAt = TotalSeconds;
		}
		if (FeetZ() > AIGPrologueWorldScene::FourthFloorZ - 50.0f && !ClimbNoises.IsValidIndex(ClimbNoiseIndex))
		{
			UE_LOG(LogIndieGame, Display, TEXT("PURSUIT_ASCENT seconds=%.2f"), PhaseSeconds);
			Check(true, TEXT("follows_footsteps_up_to_fourth_floor"));
			Phase = 7;
			PhaseSeconds = 0.0f;
			bReturnedToPatrolEarly = false;
		}
		else if (PhaseSeconds > 45.0f)
		{
			Check(false, TEXT("follows_footsteps_up_to_fourth_floor"));
			Finish();
		}
		break;

	case 7:
		// 마지막 발소리 뒤 12초. 쫓던 쪽으로 더 가 보거나 뒤지고 있어야 한다.
		if (State == EIGListenerState::Patrolling)
		{
			bReturnedToPatrolEarly = true;
		}
		if (TotalSeconds - SilenceStartedAt >= 12.0f)
		{
			Check(!bReturnedToPatrolEarly, TEXT("does_not_give_up_on_silence"));
			Phase = 8;
			PhaseSeconds = 0.0f;
			UTurnCase = 0;
			bUTurnParked = false;
		}
		break;

	case 8:
	{
		// 3층 층 참에서 되돌아서기. 출입구에서 복도를 보던 몸과 갈림 자리에서 계단 쪽을 보던 몸을 세워 두고 반대쪽에서
		// 소리를 낸다. 쫓는 길과 소리가 엇갈릴 때만 생겨서 위의 추격에서는 나왔다 안 나왔다 했다.
		const float FloorZ = AIGPrologueWorldScene::GetStoreyFloorZ(2);
		TArray<FVector> Up;
		TArray<FVector> Down;
		AIGPrologueWorldScene::GetStairClimbFeet(2, Up);
		AIGPrologueWorldScene::GetStairClimbFeet(1, Down);
		const FVector Door = AIGPrologueWorldScene::GetStairDoorwayFeet(2);
		const FVector Junction(-400.0f, -305.0f, FloorZ);
		const FVector Corridor(-150.0f, -305.0f, FloorZ);
		struct FUTurnCase
		{
			const TCHAR* Name;
			FVector Park;
			float Yaw;
			FVector Noise;
		};
		const FUTurnCase Cases[] = {
			{TEXT("landing_uturn_door_to_junction"), Door, 0.0f, Up[3]},
			{TEXT("landing_uturn_door_to_east_flight"), Door, 0.0f, Down[5]},
			{TEXT("landing_uturn_junction_to_door"), Junction, 180.0f, Corridor},
			{TEXT("landing_uturn_junction_to_east_flight"), Junction, 180.0f, Down[5]},
		};
		if (UTurnCase >= static_cast<int32>(UE_ARRAY_COUNT(Cases)))
		{
			// 3.5층에서 4층으로 오르는 계단 한가운데. 아래를 보던 몸 뒤에서 소리를 낸다.
			Listener->ParkForBeat(FVector(-407.5f, -135.0f, 825.0f), 90.0f);
			bHasLast = false;
			Phase = 10;
			PhaseSeconds = 0.0f;
			ClimbNoiseSeconds = 1.0f;
			break;
		}
		const FUTurnCase& Case = Cases[UTurnCase];
		if (!bUTurnParked)
		{
			Listener->ParkForBeat(Case.Park, Case.Yaw);
			bHasLast = false;
			bUTurnParked = true;
			PhaseSeconds = 0.0f;
			ClimbNoiseSeconds = 1.0f;
		}
		ClimbNoiseSeconds += DeltaSeconds;
		if (ClimbNoiseSeconds >= 0.45f)
		{
			ClimbNoiseSeconds = 0.0f;
			Report(Case.Noise + FVector(0.0f, 0.0f, 96.0f), 0.95f);
		}
		const FVector At = Listener->GetActorLocation();
		const bool bArrived = Case.Noise.Z > FloorZ + 50.0f ? FeetZ() > FloorZ + 40.0f
			: Case.Noise.Z < FloorZ - 50.0f ? FeetZ() < FloorZ - 40.0f
			: At.X > -290.0f;
		if (bArrived || PhaseSeconds > 8.0f)
		{
			UE_LOG(LogIndieGame, Display, TEXT("PURSUIT_UTURN %s seconds=%.2f at=%s"), Case.Name, PhaseSeconds,
				*At.ToCompactString());
			Check(bArrived, Case.Name);
			++UTurnCase;
			bUTurnParked = false;
			// 다음 경우의 첫 컷이 이번 경우가 끝난 자리를 찍지 않게 한다.
			PhaseSeconds = 0.0f;
		}
		break;
	}

	case 10:
	{
		ClimbNoiseSeconds += DeltaSeconds;
		if (ClimbNoiseSeconds >= 0.45f)
		{
			ClimbNoiseSeconds = 0.0f;
			Report(AIGPrologueWorldScene::GetStairDoorwayFeet(3) + FVector(0.0f, 0.0f, 96.0f), 0.95f);
		}
		const FVector At = Listener->GetActorLocation();
		if (AIGPrologueWorldScene::IsOnStairFlight(At))
		{
			StairReversalMaxYaw = FMath::Max(StairReversalMaxYaw,
				FMath::Abs(FMath::FindDeltaAngleDegrees(90.0f, Listener->GetActorRotation().Yaw)));
			bStairBacktrackSeen |= At.Y < -145.0f && StairReversalMaxYaw < 25.0f;
		}
		const bool bOnLanding = At.X > -315.0f && At.Y < -270.0f && FeetZ() > 895.0f;
		if (bOnLanding || PhaseSeconds > 8.0f)
		{
			Check(bStairBacktrackSeen, TEXT("stair_reversal_backs_toward_landing"));
			Check(StairReversalMaxYaw < 25.0f, TEXT("stair_reversal_does_not_pivot_on_flight"));
			Check(bOnLanding, TEXT("stair_reversal_reaches_landing"));
			UE_LOG(LogIndieGame, Display, TEXT("PURSUIT_STAIR_REVERSE seconds=%.2f max_yaw=%.1f at=%s"),
				PhaseSeconds, StairReversalMaxYaw, *At.ToCompactString());
			// 포획은 다음 검사를 방해하는 복구 타이머를 켜므로 맨 마지막에 본다.
			Listener->ParkForBeat(FVector(160.0f, -215.0f, 0.0f), 90.0f);
			bHasLast = false;
			Phase = 11;
			PhaseSeconds = 0.0f;
			ClimbNoiseSeconds = 1.0f;
		}
		break;
	}

	case 9:
	{
		ClimbNoiseSeconds += DeltaSeconds;
		if (ClimbNoiseSeconds >= 0.45f)
		{
			ClimbNoiseSeconds = 0.0f;
			Report(Character->GetActorLocation(), 0.95f);
		}
		bCloseTurnSeen |= Listener->IsTurningAround();
		bCloseTurnFaced |= FMath::Abs(FMath::FindDeltaAngleDegrees(0.0f, Listener->GetActorRotation().Yaw)) > 120.0f;
		if (State == EIGListenerState::CaptureHold || PhaseSeconds > 8.0f)
		{
			Check(bCloseTurnSeen, TEXT("close_chase_needs_turn"));
			Check(bCloseTurnFaced, TEXT("close_chase_finishes_turn"));
			Check(State == EIGListenerState::CaptureHold, TEXT("close_chase_reaches_player"));
			UE_LOG(LogIndieGame, Display, TEXT("PURSUIT_CLOSE_TURN seconds=%.2f yaw=%.0f distance=%.1f"),
				PhaseSeconds, Listener->GetActorRotation().Yaw,
				FVector::Dist(Listener->GetActorLocation(), Character->GetActorLocation()));
			Finish();
		}
		break;
	}
	case 11:
	{
		// 책상 밑에 숨은 몸의 소리. 아래로 그은 선이 상판을 바닥으로 잡아도 올라가면 안 된다.
		ClimbNoiseSeconds += DeltaSeconds;
		if (ClimbNoiseSeconds >= 0.45f)
		{
			ClimbNoiseSeconds = 0.0f;
			Report(FVector(133.0f, -113.5f, 48.0f), 0.95f);
		}
		FurnitureMaxFeetZ = FMath::Max(FurnitureMaxFeetZ, FeetZ());
		bFurnitureNoiseHeard |= State == EIGListenerState::Investigating || State == EIGListenerState::Chasing;
		if (PhaseSeconds > 6.0f)
		{
			Check(bFurnitureNoiseHeard, TEXT("desk_noise_is_investigated"));
			Check(FurnitureMaxFeetZ < 10.0f, TEXT("desk_noise_does_not_become_stair"));
			UE_LOG(LogIndieGame, Display, TEXT("PURSUIT_DESK max_feet_z=%.1f at=%s"),
				FurnitureMaxFeetZ, *Listener->GetActorLocation().ToCompactString());
			for (TActorIterator<AIGSwingDoor> It(GetWorld()); It; ++It)
			{
				if (FVector::Dist(It->GetActorLocation(), FVector(AIGPrologueWorldScene::HomeDoorX,
					AIGPrologueWorldScene::HomeDoorY, AIGPrologueWorldScene::FourthFloorZ)) < 5.0f)
				{
					ProbedHomeDoor = *It;
					break;
				}
			}
			Check(ProbedHomeDoor.IsValid(), TEXT("home_door_fixture_exists"));
			if (!ProbedHomeDoor.IsValid())
			{
				Finish();
				break;
			}
			// 문이 도는 자리에 사람이 있으면 문을 닫거나 문짝을 뚫고 지나가지 않는다.
			ProbedHomeDoor->ForceOpenState(true);
			Character->GetCharacterMovement()->StopMovementImmediately();
			Character->TeleportTo(FVector(140.0f, -270.0f, AIGPrologueWorldScene::FourthFloorZ + 98.0f),
				Character->GetActorRotation(), false, true);
			// 표준 난이도에서 문짝이 열린 뒤 등에 걸린 자리와 방향이다. 중심은 문 서쪽에 있지만 몸통은 철문을 지난다.
			Listener->ParkForBeat(FVector(46.0f, -305.0f, AIGPrologueWorldScene::FourthFloorZ), -15.0f);
			bHasLast = false;
			Phase = 14;
			PhaseSeconds = 0.0f;
			ClimbNoiseSeconds = 1.0f;
		}
		break;
	}
	case 14:
	case 15:
	{
		ClimbNoiseSeconds += DeltaSeconds;
		if (ClimbNoiseSeconds >= 0.45f)
		{
			ClimbNoiseSeconds = 0.0f;
			Report(Character->GetActorLocation(), 0.95f);
		}
		// 이동 판정에 쓰는 상자와 별개로, 그려진 뼈가 실제 문면 뒤에 얼마나 들어갔는지 잰다.
		if (PhaseSeconds > 1.5f)
		{
			if (const USkeletalMeshComponent* Mesh = Listener->FindComponentByClass<USkeletalMeshComponent>())
			{
				FCollisionQueryParams Query(SCENE_QUERY_STAT(PursuitDoorBones), false, Listener);
				Query.AddIgnoredActor(Character);
				for (int32 Bone = 0; Bone < Mesh->GetNumBones(); ++Bone)
				{
					const FVector End = Mesh->GetBoneLocation(Mesh->GetBoneName(Bone));
					const FVector From(Listener->GetActorLocation().X, Listener->GetActorLocation().Y, End.Z);
					FHitResult Hit;
					if (GetWorld()->LineTraceSingleByChannel(Hit, From, End, ECC_Visibility, Query)
						&& Hit.GetComponent() == ProbedHomeDoor->GetLeafMesh())
					{
						DoorBoneDepth = FMath::Max(DoorBoneDepth, static_cast<float>(FMath::Abs(
							FVector::DotProduct(End - Hit.ImpactPoint, Hit.ImpactNormal))));
					}
					++DoorBoneSamples;
				}
			}
		}
		if (PhaseSeconds > 2.4f)
		{
			const bool bAtWall = Phase == 15;
			Check(Listener->GetActorLocation().X < 0.0f, bAtWall ? TEXT("body_backs_out_along_wall") : TEXT("body_backs_out_of_open_leaf"));
			Check(DoorBoneSamples > 0 && DoorBoneDepth <= 5.0f, bAtWall ? TEXT("bones_clear_at_wall") : TEXT("bones_clear_of_open_leaf_while_waiting"));
			Check(ProbedHomeDoor->IsOpen(), TEXT("backout_leaves_door_open_for_player"));
			UE_LOG(LogIndieGame, Display, TEXT("PURSUIT_DOOR_BACKOUT wall=%d bones=%d depth=%.1f at=%s"),
				bAtWall, DoorBoneSamples, DoorBoneDepth, *Listener->GetActorLocation().ToCompactString());
			if (!bAtWall)
			{
				// 문 끝에서 비스듬히 물러나는 쪽에 복도 벽이 닿은 실제 위치다.
				Listener->ParkForBeat(FVector(45.0f, -341.0f, AIGPrologueWorldScene::FourthFloorZ), 22.0f);
			}
			else { Listener->ParkForBeat(FVector(-140.0f, -305.0f, AIGPrologueWorldScene::FourthFloorZ), 0.0f); }
			bHasLast = false;
			Phase = bAtWall ? 12 : 15;
			DoorBoneDepth = 0.0f;
			DoorBoneSamples = 0;
			PhaseSeconds = 0.0f;
			ClimbNoiseSeconds = 1.0f;
		}
		break;
	}
	case 12:
	case 13:
	{
		ClimbNoiseSeconds += DeltaSeconds;
		if (ClimbNoiseSeconds >= 0.45f)
		{
			ClimbNoiseSeconds = 0.0f;
			Report(FVector(350.0f, -305.0f, AIGPrologueWorldScene::FourthFloorZ + 96.0f), 0.95f);
		}
		if (Phase == 12 && PhaseSeconds > 2.2f)
		{
			Check(Listener->GetActorLocation().X < 35.0f, TEXT("open_home_door_waits_for_player"));
			Check(ProbedHomeDoor->IsOpen() && !ProbedHomeDoor->IsSwinging(), TEXT("home_door_does_not_close_on_player"));
			// 방 안으로 물러서면 문을 닫을 수 있다. 예전 170 cm 반경 안이지만 문짝 궤적 밖인 자리다.
			Character->SetActorLocation(FVector(131.0f, -150.0f, AIGPrologueWorldScene::FourthFloorZ + 98.0f),
				false, nullptr, ETeleportType::TeleportPhysics);
			Phase = 13;
			PhaseSeconds = 0.0f;
		}
		else if (Phase == 13 && (Listener->GetActorLocation().X > 230.0f || PhaseSeconds > 8.0f))
		{
			Check(ProbedHomeDoor->IsFullyClosed(), TEXT("home_door_closes_when_swing_is_clear"));
			Check(Listener->GetActorLocation().X > 230.0f, TEXT("home_door_passage_resumes"));
			// 복도에서 바로 뒤의 사람을 쫓는다. 돌아서기와 덮치기가 서로를 취소하던 자리다.
			Character->GetCharacterMovement()->StopMovementImmediately();
			Character->SetActorLocation(FVector(95.0f, -305.0f, AIGPrologueWorldScene::FourthFloorZ + 98.0f),
				false, nullptr, ETeleportType::TeleportPhysics);
			Listener->ParkForBeat(FVector(276.0f, -305.0f, AIGPrologueWorldScene::FourthFloorZ), 0.0f);
			bHasLast = false;
			Phase = 9;
			PhaseSeconds = 0.0f;
			ClimbNoiseSeconds = 1.0f;
		}
		break;
	}

	default:
		break;
	}
}

void AIGListenerPursuitProbe::Finish()
{
	if (Phase < 0)
	{
		return;
	}
	Check(MaxStepPerTick < IGPursuitProbe::TeleportStep, TEXT("no_teleport"));
	Check(StairSamples > 30, TEXT("walked_on_stair_flights"));
	Check(MaxFloorGapOnStairs < IGPursuitProbe::StairFloorGapLimit, TEXT("body_stays_on_treads"));
	Check(MaxBodyPitch > 18.0f, TEXT("body_tilts_with_the_slope"));
	UE_LOG(LogIndieGame, Display,
		TEXT("PURSUIT_METRICS max_step=%.1f stair_samples=%d max_gap=%.1f max_pitch=%.1f feet_z=[%.0f,%.0f] pauses=%d"),
		MaxStepPerTick, StairSamples, MaxFloorGapOnStairs, MaxBodyPitch, LowestFeetZ, HighestFeetZ, PauseSpots.Num());
	UE_LOG(LogIndieGame, Display, TEXT("PURSUIT_PROBE %s failures=%d"),
		Failures == 0 ? TEXT("PASS") : TEXT("FAIL"), Failures);
	Phase = -1;
	SetActorTickEnabled(false);
	FPlatformMisc::RequestExitWithStatus(false, Failures == 0 ? 0 : 1);
}
