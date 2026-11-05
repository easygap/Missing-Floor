#include "Environment/IGCctvChannelFive.h"

#include "Audio/IGAudioHelpers.h"
#include "Audio/IGToneSequenceSoundWave.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IGPrologueWorldScene.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Player/IGHorrorHUD.h"
#include "Player/IGPlayerCharacter.h"
#include "Player/IGStressComponent.h"

namespace IGCctvFive
{
	/**
	 * CIF 352×288이다. 더 나은 값을 못 써서 이걸 쓴 게 아니다. 이 모니터가 만들어진 아날로그 채널이
	 * 실제로 싣는 해상도이고, 그래서 낮은 형체가 형체로만 남는다. 이 기능 전체가 §14 렌더 예산 안에
	 * 들어오는 이유도 된다. 1080p 캡처의 10분의 1 정도 픽셀이다.
	 */
	constexpr int32 FeedWidth = 352;
	constexpr int32 FeedHeight = 288;

	/**
	 * 초당 12번 캡처한다. 아날로그 멀티플렉서는 채널당 4~12 fps로 돌았으니 이게 실제 박자이기도 하고,
	 * 매 프레임 캡처하는 비용의 5분의 1이다. 이보다 빠르게 해 봐야 288줄짜리 눈보라 속에서는
	 * 플레이어가 느낄 게 없다.
	 */
	constexpr float CaptureIntervalSeconds = 1.0f / 12.0f;

	/** 브라운관이 동기를 잡는 동안과 영영 잃는 동안 눈보라가 낀다. */
	constexpr float AcquireSeconds = 0.32f;
	constexpr float CollapseSeconds = 0.86f;
	/** 붕괴가 완전한 눈보라가 되기까지 걸리는 시간이다. 서서히 사라지는 게 아니라 찢어진다. */
	constexpr float CollapseTearSeconds = 0.30f;

	/** 화면이 떠 있는 동안의 눈보라 바닥값이다. 직결된 아날로그 신호는 깨끗할 수 없다. */
	constexpr float LiveStaticFloor = 0.06f;
	constexpr float AcquireStaticFloor = 0.18f;

	/**
	 * 화면이 살아 있는 동안 신호가 끊기는 곳이 둘이고 1.45초와 3.90초에 있다. 랜덤이 아니라 직접 정했다.
	 * 낮은 형체가 지나가는 순간을 가리면 안 되고, 모든 플레이어에게 같은 비트가 나와야 한다.
	 */
	constexpr float GlitchTimes[] = {1.45f, 3.90f};
	constexpr float GlitchSeconds = 0.11f;
	constexpr float GlitchStatic = 0.62f;

	/** 브라운관 밝기다. 이미시브라서 책상을 비추는 정도이기도 하다. */
	constexpr float ScreenGain = 1.15f;

	/**
	 * 캡처용 적응 목표를 고정하는 값이다. 상한과 하한이 같은 값을 잡으니 작을수록 밝다.
	 * Docs/Media/cctv5-feed.png로 측정했다. 처음 눈대중으로 잡은 0.62는 밝기 하한 검사를 다 통과했는데도
	 * 화면에 전구밖에 안 보였다.
	 */
	constexpr float PinnedExposure = 0.045f;
	constexpr float ExposureBias = 0.85f;

	/** 녹화기 위 모니터의 액정 개구부. 씬과 같은 중심 높이를 쓴다. */
	const FVector ScreenCenter(123.0f, -105.45f, AIGPrologueWorldScene::CctvScreenCenterZ);
	// 화면을 세운 것은 씬이다. 렌더 면은 그 치수를 받아 쓴다.
	constexpr float ScreenWidth = AIGPrologueWorldScene::CctvScreenWidth;
	constexpr float ScreenHeight = AIGPrologueWorldScene::CctvScreenHeight;

	/**
	 * §5.5의 라벨이다. 모니터 윗면 케이스의 뒤쪽 3분의 1, 입력 패널 위에 테이프로 붙인다. 실제 관리실에서도
	 * 거기 붙는다. 벽에 밀어 붙인 모니터 뒷면은 아무도 읽을 수 없는 자리이고, 유담이 책상 위로
	 * 몸을 숙이면 앞에서 읽힌다.
	 */
	const FVector LabelCenter(123.0f, -97.6f, 121.5f);
	const FVector LabelSize(12.8f, 4.8f, 0.5f);

	/**
	 * 화면에는 아무것도 지나가지 않는다. 대신 화면이 살아 있는 동안 건물이
	 * 소리를 낸다 — 위에서, 기는 걸음 하나. 빈 복도를 보면서 그 복도가 비어
	 * 있지 않다는 것을 귀로 안다. 형체 세 상자를 지우고 나서야 이 컷이 §4.6
	 * (위층 사람을 보여 주지 않는다)과 §5.5(그 시간은 기계에 담기지 않는다)와 같은
	 * 말을 하게 됐다. 밤3에 같은 화각에 직접 서는 회수는 복도와 전구로 남는다.
	 */
	constexpr float LiveSoundProgress = 0.46f;
	/** 부속동 복도, 카메라가 보는 그 자리. */
	const FVector LiveSoundLocation(-190.0f, 680.0f, 1213.0f);
	constexpr float LiveSoundInnerRadius = 500.0f;
	constexpr float LiveSoundFalloff = 4200.0f;
	/**
	 * 걸음 하나로는 14미터와 슬래브를 못 넘었다. CRT 베드와 60Hz 험 옆에서
	 * 0.3초짜리 합성 한 걸음은 스피커로 사실상 안 들렸다. 밤1과 위층 사람의 실제
	 * 걸음과 같은 녹음으로 세 걸음을 친다. 셋째 걸음이 두 번째 끊김(3.90초)
	 * 안에 떨어져 지나가는 순간 화면이 찢긴다. 4.6초짜리 _2는 쓰지 않는다.
	 */
	constexpr int32 LiveStepCount = 3;
	constexpr float LiveStepSpacingSeconds = 0.67f;
	const TCHAR* const LiveStepSamples[LiveStepCount] = {
		TEXT("Entity_CrawlStep_0"), TEXT("Entity_CrawlStep_1"), TEXT("Entity_CrawlStep_0")};
	constexpr float LiveStepVolumes[LiveStepCount] = {0.80f, 0.85f, 0.75f};
	constexpr float LiveStepPitches[LiveStepCount] = {0.97f, 1.02f, 0.93f};
	/** 복도를 따라 옮겨 가는 자리. Y와 높이는 그대로다. */
	constexpr float LiveStepX[LiveStepCount] = {-190.0f, -120.0f, -50.0f};
	/**
	 * 【S】0.65(§8 2-2). 둘째 걸음에 건다 — 0.4를 넘어 들숨이 따라오고, 첫
	 * 걸음은 숨에 가리지 않고 들린다.
	 */
	constexpr int32 LiveScareStep = 1;
	constexpr float LiveScareAmount = 0.65f;

	/** 모니터가 유담의 팔꿈치 옆에 있으니 WORLD 버스에서 가깝고 조용하다. */
	constexpr float MonitorInnerRadius = 90.0f;
	constexpr float MonitorFalloff = 720.0f;
	constexpr float SwitchVolume = 0.52f;
	constexpr float BedVolume = 0.34f;
}

AIGCctvChannelFive::AIGCctvChannelFive()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	USceneComponent* Root =
		CreateDefaultSubobject<USceneComponent>(TEXT("CctvChannelFiveRoot"));
	SetRootComponent(Root);
}

bool AIGCctvChannelFive::Configure(AIGPrologueWorldScene* InScene)
{
	UWorld* World = GetWorld();
	if (!World || !InScene)
	{
		return false;
	}
	Scene = InScene;

	PlaneMesh = LoadObject<UStaticMesh>(
		nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	CubeMesh = LoadObject<UStaticMesh>(
		nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!PlaneMesh || !CubeMesh)
	{
		return false;
	}

	// 밤이 시작할 때 여기서 불러오고, 버튼을 누를 때는 절대 불러오지 않는다. 딱 한 번 재생되는 비트 도중에
	// 동기 로드를 하면 걸리는 순간이 생기는데, 다시 재생해서 확인할 수도 없다.
	ScreenMaterial = LoadObject<UMaterialInterface>(
		nullptr,
		TEXT("/Game/Prototype/Materials/M_CctvChannelFive.M_CctvChannelFive"));
	if (!ScreenMaterial)
	{
		return false;
	}

	// 채널 5 화면이다. 누르기 전까지는 4분할 화면 밑에 숨어 있다.
	// Roll 90이면 텍스처 V가 세로가 되고 평면 법선이 -Y에 남아 책상 앞에 선 사람을 향한다.
	// 위층 사람의 카드와 같은 방향이고 이유도 같다.
	ScreenFace = NewObject<UStaticMeshComponent>(this, TEXT("CctvScreenFace"));
	if (!ScreenFace)
	{
		return false;
	}
	ScreenFace->SetupAttachment(GetRootComponent());
	ScreenFace->RegisterComponent();
	ScreenFace->SetStaticMesh(PlaneMesh);
	ScreenFace->SetAbsolute(true, true, true);
	ScreenFace->SetWorldLocationAndRotation(
		IGCctvFive::ScreenCenter,
		FRotator(0.0f, 180.0f, 90.0f));
	// 화면의 앞면이 책상 앞을 향해야 단면 재질도 보인다.
	if (FVector::DotProduct(ScreenFace->GetUpVector(), FVector(0, -1, 0)) < 0.99f)
	{
		UE_LOG(LogTemp, Error, TEXT("CCTV screen faces away from the desk"));
		return false;
	}
	ScreenFace->SetWorldScale3D(
		FVector(
			IGCctvFive::ScreenWidth / 100.0f,
			IGCctvFive::ScreenHeight / 100.0f,
			1.0f));
	ScreenFace->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ScreenFace->SetCanEverAffectNavigation(false);
	ScreenFace->SetCastShadow(false);
	ScreenFace->SetHiddenInGame(true);

	ScreenInstance =
		UMaterialInstanceDynamic::Create(ScreenMaterial, this);
	if (!ScreenInstance)
	{
		return false;
	}
	ScreenFace->SetMaterial(0, ScreenInstance);
	StaticMix = 1.0f;
	ApplyMaterialParameters();

	// §5.5 물리적 확인. 라벨은 영구적이다. 누르기 전에도 읽혀야 하니, 라벨을 먼저 찾은 플레이어는
	// 화면을 보기도 전에 채널 5가 뭔지 이해하고, 누른 뒤에도 읽혀야 하니 남은 증거가 이것뿐일 때 쓸 수 있다.
	if (UMaterialInterface* LabelMaterial = LoadObject<UMaterialInterface>(
			nullptr,
			TEXT("/Game/Prototype/Materials/M_SignAux5MonitorOnly."
				 "M_SignAux5MonitorOnly")))
	{
		if (UStaticMeshComponent* Label =
			NewObject<UStaticMeshComponent>(this, TEXT("CctvAuxLabel")))
		{
			Label->SetupAttachment(GetRootComponent());
			Label->RegisterComponent();
			Label->SetStaticMesh(CubeMesh);
			Label->SetMaterial(0, LabelMaterial);
			Label->SetAbsolute(true, true, true);
			// 라벨은 모니터 위에 눕는다. 회전을 주지 않으면 윗면의 글자가
			// 평면 안에서 180도 돌아 앉아, 앞에 선 사람에게 「AUX 5 MONITOR
			// ONLY」가 거꾸로 읽힌다.
			Label->SetWorldLocationAndRotation(
				IGCctvFive::LabelCenter,
				FRotator(0.0f, 180.0f, 0.0f));
			Label->SetWorldScale3D(IGCctvFive::LabelSize / 100.0f);
			Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Label->SetCanEverAffectNavigation(false);
			Label->SetCastShadow(false);
		}
	}

	return true;
}

bool AIGCctvChannelFive::IsOnScreen() const
{
	return State == EIGCctvChannelState::Acquiring
		|| State == EIGCctvChannelState::Live
		|| State == EIGCctvChannelState::Collapsing;
}

FIntPoint AIGCctvChannelFive::GetExpectedFeedResolution() const
{
	// 저작용 배율. 출하 값은 CIF 그대로이고, 진단 실행에서만 같은 화각을 크게
	// 내보내 프레임 안의 무엇이 무엇인지 눈으로 가린다 — 352×288 썸네일을 보고
	// 「어느 밝은 모양이 무엇인가」를 추측하는 것은 이미 두 번 틀렸다. 할당과
	// 계약 검사가 같은 함수를 읽으므로 둘이 어긋날 수 없다.
	int32 FeedScale = 1;
	FParse::Value(FCommandLine::Get(), TEXT("IGCctvFeedScale="), FeedScale);
	FeedScale = FMath::Clamp(FeedScale, 1, 6);
	return FIntPoint(
		IGCctvFive::FeedWidth * FeedScale,
		IGCctvFive::FeedHeight * FeedScale);
}

FIntPoint AIGCctvChannelFive::GetFeedResolution() const
{
	return Feed ? FIntPoint(Feed->SizeX, Feed->SizeY) : FIntPoint::ZeroValue;
}

bool AIGCctvChannelFive::Play()
{
	UWorld* World = GetWorld();
	AIGPrologueWorldScene* SceneActor = Scene.Get();
	if (!World || !SceneActor || !ScreenFace || !ScreenInstance)
	{
		return false;
	}
	// 1회 한정. 내러티브 비트 플래그가 막는 것과 별개로 여기서도 막는다. 나중에 누가 부르더라도
	// 플레이어가 두 번째로 볼 수는 없게 한다.
	if (bUsed)
	{
		return false;
	}
	bUsed = true;
	bLiveSoundPlayed = false;
	LiveStepsPlayed = 0;

	// §14 상시 렌더 금지. 채널이 쓰는 비용은 전부 이 줄에서 할당하고, 채널이 끝나면 다시 해제한다.
	Feed = NewObject<UTextureRenderTarget2D>(this, TEXT("CctvChannelFiveFeed"));
	if (!Feed)
	{
		return false;
	}
	// RTF_RGBA8_SRGB는 머티리얼의 Color 샘플러와 짝이다. SCS_FinalColorLDR는 감마 인코딩된 픽셀을 쓰는데,
	// 화면은 인코딩이 아니라 선형 값에 비례해서 빛을 내야 한다.
	Feed->RenderTargetFormat = RTF_RGBA8_SRGB;
	Feed->ClearColor = FLinearColor::Black;
	Feed->bAutoGenerateMips = false;
	Feed->AddressX = TA_Clamp;
	Feed->AddressY = TA_Clamp;
	const FIntPoint FeedSize = GetExpectedFeedResolution();
	Feed->InitAutoFormat(FeedSize.X, FeedSize.Y);

	Capture = NewObject<USceneCaptureComponent2D>(
		this, TEXT("CctvChannelFiveCapture"));
	if (!Capture)
	{
		ReleaseChannel();
		return false;
	}
	Capture->SetupAttachment(GetRootComponent());
	Capture->RegisterComponent();
	// 관리실은 1층이라 층별 조명 구역이 5층 등을 꺼 두었다. 화면이 사는 동안 켠다.
	SceneActor->SetRemoteViewActive(true);
	bHoldsRemoteView = true;
	Capture->SetAbsolute(true, true, true);
	Capture->SetWorldLocationAndRotation(
		SceneActor->GetMissingFloorCctvCameraLocation(),
		SceneActor->GetMissingFloorCctvCameraRotation());
	Capture->FOVAngle = SceneActor->GetMissingFloorCctvFieldOfView();
	Capture->TextureTarget = Feed;
	Capture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	// 매 프레임 캡처하지 않고 CaptureScene()으로 주기에 맞춰 돌린다. 렌더링 상태를 유지해서
	// 나타났다 사라지는 뷰에서 가상 섀도 맵 캐시가 계속 무효화되지 않게 한다. 템포럴 AA는 꺼져 있어 잔상 비용은 없다.
	Capture->bCaptureEveryFrame = false;
	Capture->bCaptureOnMovement = false;
	Capture->bAlwaysPersistRenderingState = true;
	Capture->ShowFlags.SetTemporalAA(false);
	Capture->ShowFlags.SetMotionBlur(false);
	Capture->ShowFlags.SetBloom(false);
	// 별관에는 맨 전구 하나와 카메라 자체의 조명뿐이다. 노출을 한 값으로 고정하면 복도 끝이 눈 적응으로
	// 읽을 수 있는 회색으로 떠오르지 않고 계속 까맣게 남는다. 그 방 끝의 어둠이 형체를 무섭게 만든다.
	//
	// Min과 Max 둘 다 적응 목표를 묶으니 값이 작을수록 화면이 밝다. 이 값은 머릿속으로 정한 게 아니라
	// 내보낸 프레임으로 측정했다. -IGCctvExposure=로 다시 빌드하지 않고 값을 훑어볼 수 있다.
	float Exposure = IGCctvFive::PinnedExposure;
	FParse::Value(FCommandLine::Get(), TEXT("IGCctvExposure="), Exposure);
	FPostProcessSettings& Post = Capture->PostProcessSettings;
	Post.bOverride_AutoExposureMinBrightness = true;
	Post.AutoExposureMinBrightness = Exposure;
	Post.bOverride_AutoExposureMaxBrightness = true;
	Post.AutoExposureMaxBrightness = Exposure;
	// 싼 센서는 어두운 방에서 게인을 올리고, 그때 따라붙는 노이즈가 모니터 머티리얼의 눈보라다.
	Post.bOverride_AutoExposureBias = true;
	Post.AutoExposureBias = IGCctvFive::ExposureBias;
	Post.bOverride_BloomIntensity = true;
	Post.BloomIntensity = 0.0f;
	Post.bOverride_MotionBlurAmount = true;
	Post.MotionBlurAmount = 0.0f;
	Post.bOverride_SceneFringeIntensity = true;
	Post.SceneFringeIntensity = 0.0f;
	// 이 둘은 모니터 머티리얼이 맡는다. 여기서도 하면 화면이 아니라 필터 위에 필터가 있는 것처럼 보인다.
	Post.bOverride_VignetteIntensity = true;
	Post.VignetteIntensity = 0.0f;
	Post.bOverride_FilmGrainIntensity = true;
	Post.FilmGrainIntensity = 0.0f;
	// 형체는 없다. 복도, 자재, 비닐, 전구 하나 — 카메라가 보는 것은 그게 다다.
	// 지나가는 것은 소리로만 온다(UpdateLiveSound).

	ScreenFace->SetHiddenInGame(false);
	// 베드 소리는 화면과 찢어지는 구간을 다 덮는다. 브라운관이 꺼져 가는 끝이 무음이 아니라 그걸 죽이는 노이즈 아래에 놓인다.
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateCrtChannelBed(
			this,
			IGCctvFive::AcquireSeconds + LiveSeconds + IGCctvFive::CollapseSeconds),
		IGCctvFive::ScreenCenter,
		IGCctvFive::BedVolume,
		1.0f,
		IGCctvFive::MonitorInnerRadius,
		IGCctvFive::MonitorFalloff);
	IGAudio::SpawnOneShotAt(
		this,
		UIGToneSequenceSoundWave::CreateCrtChannelSwitch(this, false),
		IGCctvFive::ScreenCenter,
		IGCctvFive::SwitchVolume,
		1.0f,
		IGCctvFive::MonitorInnerRadius,
		IGCctvFive::MonitorFalloff);

	EnterState(EIGCctvChannelState::Acquiring);
	SetActorTickEnabled(true);
	return true;
}

void AIGCctvChannelFive::EnterState(const EIGCctvChannelState NextState)
{
	State = NextState;
	StateSeconds = 0.0f;
	switch (State)
	{
	case EIGCctvChannelState::Acquiring:
		StaticMix = 1.0f;
		// 바로 한 번 캡처한다. 눈보라가 걷히며 처음 보이는 프레임이 까만 타깃이 아니라 복도여야 한다.
		SinceCaptureSeconds = IGCctvFive::CaptureIntervalSeconds;
		break;

	case EIGCctvChannelState::Live:
		StaticMix = IGCctvFive::LiveStaticFloor;
		break;

	case EIGCctvChannelState::Collapsing:
		IGAudio::SpawnOneShotAt(
			this,
			UIGToneSequenceSoundWave::CreateCrtChannelSwitch(this, true),
			IGCctvFive::ScreenCenter,
			IGCctvFive::SwitchVolume,
			1.0f,
			IGCctvFive::MonitorInnerRadius,
			IGCctvFive::MonitorFalloff);
		// 찢어지기 시작하는 순간 화면은 사라진다. 이 상태에서 Tick은 캡처를 요청하지 않으므로 아무도 안 볼 프레임은 렌더하지 않는다.
		break;

	case EIGCctvChannelState::Spent:
		StaticMix = 1.0f;
		if (ScreenFace)
		{
			ScreenFace->SetHiddenInGame(true);
		}
		ReleaseChannel();
		SetActorTickEnabled(false);
		break;

	default:
		break;
	}
	ApplyMaterialParameters();
}

void AIGCctvChannelFive::ReleaseChannel()
{
	if (bHoldsRemoteView)
	{
		bHoldsRemoteView = false;
		if (AIGPrologueWorldScene* SceneActor = Scene.Get())
		{
			SceneActor->SetRemoteViewActive(false);
		}
	}
	if (Capture)
	{
		Capture->TextureTarget = nullptr;
		Capture->DestroyComponent();
		Capture = nullptr;
	}
	if (Feed)
	{
		// 머티리얼이 해제된 리소스를 샘플링하기 전에 타깃을 돌려준다. 파라미터는 그래프의 엔진 기본 검정으로 돌아간다.
		if (ScreenInstance)
		{
			ScreenInstance->SetTextureParameterValue(TEXT("Feed"), nullptr);
		}
		Feed->ReleaseResource();
		Feed = nullptr;
	}
}

void AIGCctvChannelFive::ApplyMaterialParameters()
{
	if (!ScreenInstance)
	{
		return;
	}
	ScreenInstance->SetScalarParameterValue(TEXT("Static"), StaticMix);
	ScreenInstance->SetScalarParameterValue(
		TEXT("Gain"), IGCctvFive::ScreenGain);
	ScreenInstance->SetTextureParameterValue(TEXT("Feed"), Feed);
}

void AIGCctvChannelFive::UpdateLiveSound(const float LiveProgress01)
{
	if (LiveStepsPlayed >= IGCctvFive::LiveStepCount
		|| LiveProgress01 < IGCctvFive::LiveSoundProgress)
	{
		return;
	}
	const float LiveSecondsNow = LiveProgress01 * LiveSeconds;
	const float FirstStepSeconds = IGCctvFive::LiveSoundProgress * LiveSeconds;
	while (LiveStepsPlayed < IGCctvFive::LiveStepCount
		&& LiveSecondsNow >= FirstStepSeconds
			+ IGCctvFive::LiveStepSpacingSeconds * LiveStepsPlayed)
	{
		const int32 Step = LiveStepsPlayed++;
		// 화면은 비어 있고 소리는 그 복도에서 난다. 관리실은 1층이라 거리가
		// 멀고, 멀어서 맞다 — 슬래브의 먹먹함이 「위에서」를 말한다.
		const FVector StepLocation(
			IGCctvFive::LiveStepX[Step],
			IGCctvFive::LiveSoundLocation.Y,
			IGCctvFive::LiveSoundLocation.Z);
		IGAudio::SpawnOneShotAt(
			this,
			IGAudio::SampleOr(
				IGCctvFive::LiveStepSamples[Step],
				[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreateEntityCrawlStep(this, false); }),
			StepLocation,
			IGCctvFive::LiveStepVolumes[Step],
			IGCctvFive::LiveStepPitches[Step],
			IGCctvFive::LiveSoundInnerRadius,
			IGCctvFive::LiveSoundFalloff,
			EIGAudioBus::Entity);
		if (Step == 0)
		{
			bLiveSoundPlayed = true;
			// 자막은 한 번. 방위를 붙인다 — 위.
			AIGHorrorHUD::PushAudioCaptionAt(
				this,
				NSLOCTEXT("IGMissingFloor", "CctvLiveSoundCaption", "무언가 기어가는 소리"),
				2.4f,
				StepLocation);
		}
		else if (Step == IGCctvFive::LiveScareStep)
		{
			// 빈 화면과 들리는 소리가 어긋나는 것이 이 컷의 공포다. 몸이 먼저
			// 알아듣는다.
			if (const AIGPlayerCharacter* Character = Cast<AIGPlayerCharacter>(
				UGameplayStatics::GetPlayerPawn(this, 0)))
			{
				if (UIGStressComponent* Stress = Character->GetStress())
				{
					Stress->ApplyScare(IGCctvFive::LiveScareAmount);
				}
			}
		}
	}
}

void AIGCctvChannelFive::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	StateSeconds += DeltaSeconds;

	switch (State)
	{
	case EIGCctvChannelState::Acquiring:
	{
		const float Progress = FMath::Clamp(
			StateSeconds / IGCctvFive::AcquireSeconds, 0.0f, 1.0f);
		StaticMix = FMath::Lerp(1.0f, IGCctvFive::AcquireStaticFloor, Progress);
		if (StateSeconds >= IGCctvFive::AcquireSeconds)
		{
			EnterState(EIGCctvChannelState::Live);
			return;
		}
		break;
	}

	case EIGCctvChannelState::Live:
	{
		StaticMix = IGCctvFive::LiveStaticFloor;
		for (const float GlitchTime : IGCctvFive::GlitchTimes)
		{
			if (StateSeconds >= GlitchTime
				&& StateSeconds < GlitchTime + IGCctvFive::GlitchSeconds)
			{
				StaticMix = IGCctvFive::GlitchStatic;
			}
		}
		UpdateLiveSound(FMath::Clamp(StateSeconds / LiveSeconds, 0.0f, 1.0f));
		if (StateSeconds >= LiveSeconds)
		{
			EnterState(EIGCctvChannelState::Collapsing);
			return;
		}
		break;
	}

	case EIGCctvChannelState::Collapsing:
	{
		const float Tear = FMath::Clamp(
			StateSeconds / IGCctvFive::CollapseTearSeconds, 0.0f, 1.0f);
		StaticMix = FMath::Lerp(IGCctvFive::AcquireStaticFloor, 1.0f, Tear);
		if (StateSeconds >= IGCctvFive::CollapseSeconds)
		{
			EnterState(EIGCctvChannelState::Spent);
			return;
		}
		break;
	}

	default:
		SetActorTickEnabled(false);
		return;
	}

	// 찍을 화면이 있을 때만 캡처가 돈다.
	if (Capture && State != EIGCctvChannelState::Collapsing)
	{
		SinceCaptureSeconds += DeltaSeconds;
		if (SinceCaptureSeconds >= IGCctvFive::CaptureIntervalSeconds)
		{
			SinceCaptureSeconds = 0.0f;
			Capture->CaptureScene();
			++CaptureCount;
		}
	}
	ApplyMaterialParameters();
}

void AIGCctvChannelFive::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ReleaseChannel();
	Super::EndPlay(EndPlayReason);
}
