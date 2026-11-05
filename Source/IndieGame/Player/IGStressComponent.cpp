#include "Player/IGStressComponent.h"

#include "Accessibility/IGAccessibilitySubsystem.h"
#include "Audio/IGAudioHelpers.h"
#include "Audio/IGToneSequenceSoundWave.h"
#include "Audio/IGMissingFloorAudioSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Entity/IGNoiseSubsystem.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Narrative/IGMissingFloorNarrativeSubsystem.h"
#include "Player/IGPlayerCharacter.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

namespace IGStress
{
	/**
	 * §4.3-5는 들리는 맥박을 2미터에 둔다. 이 소리는 소음 보고보다 조금 더 멀리 간다. 플레이어가 자기 심장 소리가
	 * 누군가에게 닿기 전에 새어 나가는 걸 먼저 듣게 하는 것이다. 경고는 대가보다 먼저 와야 한다.
	 */
	constexpr float AudibleHeartbeatCarry = 420.0f;
	constexpr float AudibleHeartbeatLoudness = 0.07f;
	// §18.3 멀미 완화 비네트의 최대 세기. 공포의 바닥값 0.28보다 살짝 위에
	// 두어 「끝까지 올렸는데 아무 차이가 없다」가 되지 않게 한다.
	constexpr float ComfortVignetteCeiling = 0.34f;
	// §18.6. 표의 「스트레스 0.85+」를 여기 한 번만 적는다.
	constexpr float HeartbeatHapticStressThreshold = 0.85f;
	// §19.8 심박 경고. 같은 임계에서 비네트가 이만큼까지 부풀었다 돌아온다.
	constexpr float HeartbeatWarningVignetteScale = 1.4f;
	// §5.2 숨 참기 반동. 놓으면 이만큼 동안 심박이 1.5배로 뛴다.
	constexpr float BreathReboundSeconds = 4.0f;
	constexpr float BreathReboundScale = 1.5f;
	// 맥동은 심박 속도를 따라간다. 경고가 제 박자로 뛰지 않으면 그건
	// 심박이 아니라 그냥 화면이 흔들리는 것이다.

	// 숨. 스트레스 0.32까지는 안 들리고 1.0에서 0.55다 — 심박이 0.18에서
	// 시작하니 숨이 먼저 들리면 안 된다. 심장이 뛰는 걸 먼저 알고, 그 다음에
	// 자기 숨을 듣는다.
	constexpr float BreathFearFloor = 0.32f;
	constexpr float BreathFearCeiling = 0.55f;
	// 달려서 찬 숨. 발소리를 키우는 §18.2의 같은 값이 숨소리도 키운다.
	constexpr float BreathExertionScale = 0.42f;
	// 참았던 숨을 놓은 반동. 심박 1.5배와 같은 4초 동안 숨이 얹힌다.
	constexpr float BreathReboundBoost = 0.30f;
	constexpr float BreathLevelCeiling = 0.75f;
	constexpr float BreathFadeSeconds = 0.45f;
	// 숨을 참는 순간은 빠르다. 0.45초 뒤에 조용해지는 건 참는 게 아니다.
	constexpr float BreathHoldFadeSeconds = 0.12f;
	// 멈춰 선 뒤 숨이 고르기까지. 6초.
	constexpr float ExertionDecayPerSecond = 1.0f / 6.0f;
	constexpr float GaspCooldownSeconds = 7.0f;
	// 녹음 gasp1은 5초에 숨을 세 번 들이켠다. 첫 번째만 쓴다.
	constexpr float GaspCutSeconds = 0.80f;
	constexpr float GaspVolume = 0.55f;
	constexpr float ReliefCooldownSeconds = 10.0f;
	constexpr float ReliefVolume = 0.50f;
	// 이보다 낮은 스트레스에서 내쉬는 숨은 안도가 아니라 그냥 숨이다.
	constexpr float ReliefStressFloor = 0.18f;
}

UIGStressComponent::UIGStressComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// 평온한 게임플레이에는 적분할 공포 연출이 없다. 어둠, 위협, 놀람, 저작된 정적이 시작될 때 입력 세터가
	// 컴포넌트를 깨운다.
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UIGStressComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	// 플레이어에 올려 두는 경계 없는 포스트 프로세스 볼륨이다. 월드 볼륨보다 우선순위가 높아서 공포 램프가 항상 이긴다.
	FearPostProcess = NewObject<UPostProcessComponent>(Owner, TEXT("StressPostProcess"));
	FearPostProcess->SetupAttachment(Owner->GetRootComponent());
	FearPostProcess->bUnbound = true;
	FearPostProcess->Priority = 5.0f;
	FearPostProcess->BlendWeight = 0.0f;
	FearPostProcess->RegisterComponent();

	UpdatePostProcess();
	RefreshTickState();
}

void UIGStressComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(HeartbeatComponent))
	{
		HeartbeatComponent->Stop();
	}
	HeartbeatComponent = nullptr;
	if (IsValid(BreathComponent))
	{
		BreathComponent->Stop();
	}
	BreathComponent = nullptr;
	if (IsValid(BreathOneShotComponent))
	{
		BreathOneShotComponent->Stop();
	}
	BreathOneShotComponent = nullptr;
	Super::EndPlay(EndPlayReason);
}

void UIGStressComponent::ApplyScare(const float Amount)
{
	ScareCharge = FMath::Clamp(ScareCharge + FMath::Max(0.0f, Amount), 0.0f, 1.0f);
	// 0.4 위의 놀람은 숨을 들이켠다. 1.0은 포획이고 포획은 제 숨(끊긴 숨과
	// 마찰)을 따로 가지므로 여기서 겹치지 않는다. 등 뒤의 등이 죽는 0.30,
	// 소화기의 0.35는 몸이 움찔하는 것으로 끝난다 — 전부 헐떡이면 아무것도
	// 헐떡이지 않는 것과 같다.
	if (Amount >= 0.4f && Amount < 0.99f)
	{
		PlayGasp();
	}
	RefreshTickState();
}

void UIGStressComponent::ApplyRelief(const float Ceiling, const float Seconds)
{
	ScareCharge = 0.0f;
	ThreatPressure = 0.0f;
	ReliefCeiling = FMath::Clamp(Ceiling, 0.0f, 1.0f);
	if (Stress > ReliefCeiling)
	{
		ReliefRemaining = FMath::Max(0.1f, Seconds);
		ReliefRate = (Stress - ReliefCeiling) / ReliefRemaining;
	}
	RefreshTickState();
}

void UIGStressComponent::SetExertion(const float Exertion01)
{
	const float Clamped = FMath::Clamp(Exertion01, 0.0f, 1.0f);
	if (FMath::IsNearlyEqual(ExertionReported, Clamped, 0.005f))
	{
		return;
	}
	ExertionReported = Clamped;
	Exertion = FMath::Max(Exertion, ExertionReported);
	RefreshTickState();
}

void UIGStressComponent::SetThreatPressure(const float Pressure)
{
	ThreatPressure = FMath::Clamp(Pressure, 0.0f, 1.0f);
	RefreshTickState();
}

void UIGStressComponent::SetDarkness(const float InDarkness)
{
	Darkness = FMath::Clamp(InDarkness, 0.0f, 1.0f);
	RefreshTickState();
}

void UIGStressComponent::BeginBreathHold(const float MaximumSeconds)
{
	bBreathHeld = true;
	HeartbeatReboundRemaining = 0.0f;
	// 한도보다 조금 길게 걸어 둔다. 놓는 쪽이 끊는다.
	SuppressHeartbeat(FMath::Max(MaximumSeconds, 0.5f) + 1.0f, false);
	UpdateBreathLayer(0.0f);
}

void UIGStressComponent::EndBreathHold(const bool bRebound)
{
	if (!bBreathHeld)
	{
		return;
	}
	bBreathHeld = false;
	HeartbeatSuppressionRemaining = 0.0f;
	bPlayHeartbeatOnSuppressionRelease = false;
	BeatPhase = 0.0f;
	if (bRebound)
	{
		HeartbeatReboundRemaining = IGStress::BreathReboundSeconds;
		// 참았던 만큼 들이켠다. 쿨다운을 무시하는 건 이게 놀람이 아니라
		// 몸의 당연한 순서라서다.
		PlayGasp(/*bIgnoreCooldown=*/true);
	}
	RefreshTickState();
}

void UIGStressComponent::SuppressHeartbeat(
	const float DurationSeconds,
	const bool bPlayOneBeatOnRelease)
{
	const float SafeDuration = FMath::Max(0.0f, DurationSeconds);
	if (SafeDuration <= KINDA_SMALL_NUMBER)
	{
		return;
	}
	HeartbeatSuppressionRemaining = FMath::Max(
		HeartbeatSuppressionRemaining,
		SafeDuration);
	bPlayHeartbeatOnSuppressionRelease =
		bPlayHeartbeatOnSuppressionRelease || bPlayOneBeatOnRelease;
	BeatPhase = 0.0f;
	if (IsValid(HeartbeatComponent))
	{
		HeartbeatComponent->Stop();
	}
	HeartbeatComponent = nullptr;
	RefreshTickState();
}

float UIGStressComponent::GetBreathsPerMinute() const
{
	// 평상시 13, 과호흡 34다. 숨이 심장보다 조금 앞선다.
	// 맥박이 따라오기 전에 플레이어가 먼저 자기 숨이 가빠지는 걸 듣는다.
	const float Eased = FMath::Pow(Stress, 0.8f);
	return FMath::Lerp(13.0f, 34.0f, Eased);
}

void UIGStressComponent::TickComponent(
	const float DeltaSeconds,
	const ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaSeconds, TickType, ThisTickFunction);

	UpdateStress(DeltaSeconds);
	UpdateHeartbeat(DeltaSeconds);
	UpdateBreathLayer(DeltaSeconds);
	UpdatePostProcess();
	RefreshTickState();
}

void UIGStressComponent::RefreshTickState()
{
	const bool bNeedsTick =
		Stress > KINDA_SMALL_NUMBER
		|| Darkness > KINDA_SMALL_NUMBER
		|| ThreatPressure > KINDA_SMALL_NUMBER
		|| ScareCharge > KINDA_SMALL_NUMBER
		|| HeartbeatSuppressionRemaining > KINDA_SMALL_NUMBER
		|| ReliefRemaining > KINDA_SMALL_NUMBER
		|| HeartbeatReboundRemaining > KINDA_SMALL_NUMBER
		|| Exertion > KINDA_SMALL_NUMBER
		|| BreathLevelTarget > KINDA_SMALL_NUMBER;
	if (IsComponentTickEnabled() != bNeedsTick)
	{
		SetComponentTickEnabled(bNeedsTick);
	}
}

void UIGStressComponent::UpdateStress(const float DeltaSeconds)
{
	const float Previous = Stress;

	// 놀람은 고원이 아니라 스파이크다. 충전된 값이 빠르게 스트레스로 쏟아지고 비워지며,
	// 이후 수준은 지속되는 원인이 정당화하는 값으로 가라앉는다.
	const float ScareTransfer = FMath::Min(ScareCharge, DeltaSeconds * 4.0f);
	Stress += ScareTransfer;
	ScareCharge -= ScareTransfer;

	Stress += Darkness * DarknessRate * DeltaSeconds;
	Stress += ThreatPressure * ThreatRate * DeltaSeconds;

	// 회복은 아무것도 압박하지 않을 때만 일어난다. 쫓는 게 없다고 어둠 속에 서 있는 것만으로 진정되지는 않는다.
	const float Pressure = FMath::Max(Darkness * 0.5f, ThreatPressure);
	if (Pressure < 0.05f && ScareCharge <= 0.0f)
	{
		Stress -= RecoveryRate * DeltaSeconds;
	}

	// ApplyRelief가 건 하강. 어둠이 올리는 몫까지 되돌려야 정한 시간에 닿는다.
	if (ReliefRemaining > 0.0f)
	{
		ReliefRemaining = FMath::Max(0.0f, ReliefRemaining - DeltaSeconds);
		if (Stress > ReliefCeiling)
		{
			Stress = FMath::Max(
				ReliefCeiling,
				Stress - (ReliefRate + Darkness * DarknessRate) * DeltaSeconds);
		}
	}

	Stress = FMath::Clamp(Stress, 0.0f, 1.0f);

	// 위협 압박은 쫓는 쪽이 매 프레임 다시 걸어 줘야 한다. 아니면 사라진 추격자가 플레이어를 영영 붙잡게 된다.
	ThreatPressure = FMath::Max(0.0f, ThreatPressure - DeltaSeconds * 2.0f);

	if (!FMath::IsNearlyEqual(Previous, Stress, 0.002f))
	{
		OnStressChanged.Broadcast(Stress);
	}
}

void UIGStressComponent::UpdateHeartbeat(const float DeltaSeconds)
{
	if (HeartbeatSuppressionRemaining > 0.0f)
	{
		HeartbeatSuppressionRemaining = FMath::Max(
			0.0f,
			HeartbeatSuppressionRemaining - DeltaSeconds);
		BeatPhase = 0.0f;
		if (HeartbeatSuppressionRemaining > 0.0f)
		{
			return;
		}

		const bool bPlayReleaseBeat = bPlayHeartbeatOnSuppressionRelease;
		bPlayHeartbeatOnSuppressionRelease = false;
		if (bPlayReleaseBeat)
		{
			PlayHeartbeat(FMath::Max(Stress, 0.38f));
			return;
		}
	}

	// 숨을 놓은 반동. 참았던 만큼 심장이 몰아친다 — 그동안은 낮은 스트레스에서도
	// 들리고, 0.85 위에서는 반동이 그대로 소음으로 샌다.
	float ReboundAlpha = 0.0f;
	if (HeartbeatReboundRemaining > 0.0f)
	{
		HeartbeatReboundRemaining = FMath::Max(0.0f, HeartbeatReboundRemaining - DeltaSeconds);
		ReboundAlpha = HeartbeatReboundRemaining / IGStress::BreathReboundSeconds;
	}

	// 일정 수준 아래에서는 자기 맥박이 들리지 않는다.
	if (Stress < 0.18f && ReboundAlpha <= 0.0f)
	{
		BeatPhase = 0.0f;
		return;
	}

	const float PulseStress = FMath::Max(Stress, 0.18f + 0.22f * ReboundAlpha);
	const float BeatsPerMinute = FMath::Lerp(RestingBPM, PanicBPM, FMath::Pow(PulseStress, 0.85f))
		* (1.0f + 0.22f * ReboundAlpha);
	// 박동 진행도를 0~1로 유지해 심박수가 바뀌어도 박자가 이어지게 한다.
	BeatPhase += DeltaSeconds * FMath::Max(BeatsPerMinute, 1.0f) / 60.0f;
	if (BeatPhase < 1.0f)
	{
		return;
	}
	BeatPhase = FMath::Fmod(BeatPhase, 1.0f);
	HeartbeatReboundScaleNow = 1.0f + (IGStress::BreathReboundScale - 1.0f) * ReboundAlpha;
	PlayHeartbeat(PulseStress);
	HeartbeatReboundScaleNow = 1.0f;
}

void UIGStressComponent::PlayHeartbeat(const float EffectiveStress)
{
	const float ReboundScale = HeartbeatReboundScaleNow;
	// 한 박은 쿵-쿵 둘이다. 두 번째는 5분의 1박쯤 늦고 조금 작다. 저역은 살짝
	// 포화된 사인이고, 그 위에 가슴이 울리는 짧은 둔탁음을 얹는다. 저역이 안 나오는
	// 노트북 스피커와 이어폰에서는 둔탁음과 포화 배음이 심박을 전한다. 잡음이라
	// 음정이 없고 클릭도 없어서 노크(176·196Hz 몸통, 1.1k·3.6k 클릭)로 들리지 않는다.
	// 대역 잡음은 같은 진폭에서 사인보다 훨씬 작게 나오므로 진폭을 크게 잡는다.
	TArray<FIGToneNote> Beat;
	const float SafeStress = FMath::Clamp(EffectiveStress, 0.18f, 1.0f);
	const float Loudness = FMath::GetMappedRangeValueClamped(
		FVector2D(0.18f, 1.0f), FVector2D(0.06f, 0.30f), SafeStress)
		* FMath::Clamp(ReboundScale, 1.0f, IGStress::BreathReboundScale);
	Beat.Add({0.0f, 0.16f, 44.0f, Loudness, 0.04f, 2.6f, EIGToneWaveform::Sub});
	Beat.Add({0.0f, 0.10f, 88.0f, Loudness * 0.35f, 0.05f, 3.0f, EIGToneWaveform::Sine});
	Beat.Add({0.0f, 0.07f, 140.0f, Loudness * 0.90f, 0.06f, 2.4f, EIGToneWaveform::BandNoise, 0.0f});
	Beat.Add({0.20f, 0.13f, 38.0f, Loudness * 0.72f, 0.05f, 2.8f, EIGToneWaveform::Sub});
	Beat.Add({0.20f, 0.06f, 120.0f, Loudness * 0.60f, 0.06f, 2.6f, EIGToneWaveform::BandNoise, 0.0f});

	// §18.6 심박 진동. 소리를 만드는 자리에서 함께 낸다 — 따로 두면 둘이
	// 어긋나도 아무도 모른다.
	if (SafeStress >= IGStress::HeartbeatHapticStressThreshold)
	{
		if (const AIGPlayerCharacter* PlayerCharacter =
			Cast<AIGPlayerCharacter>(GetOwner()))
		{
			PlayerCharacter->PlayHeartbeatHaptic();
		}
	}

	UIGToneSequenceSoundWave* Heartbeat = NewObject<UIGToneSequenceSoundWave>(this);
	Heartbeat->ConfigureNotes(MoveTemp(Beat), false);
	// 2D다. 플레이어 자신의 맥박은 방 안이 아니라 머릿속에서 난다.
	if (IsValid(HeartbeatComponent))
	{
		HeartbeatComponent->Stop();
	}
	HeartbeatComponent = nullptr;
	if (UIGMissingFloorAudioSubsystem* AudioDirector = GetWorld()
		? GetWorld()->GetSubsystem<UIGMissingFloorAudioSubsystem>()
		: nullptr)
	{
		AudioDirector->PrepareSound(Heartbeat, EIGAudioBus::Player);
	}
	HeartbeatComponent = UGameplayStatics::CreateSound2D(
		this,
		Heartbeat,
		1.0f,
		1.0f);
	if (HeartbeatComponent)
	{
		HeartbeatComponent->SetUISound(false);
		if (UIGMissingFloorAudioSubsystem* AudioDirector = GetWorld()
			? GetWorld()->GetSubsystem<UIGMissingFloorAudioSubsystem>()
			: nullptr)
		{
			AudioDirector->RegisterComponent(
				HeartbeatComponent,
				EIGAudioBus::Player);
		}
		HeartbeatComponent->Play();
	}

	// 겁에 질리면(0.85 이상) 심장 소리가 새어 나간다. 평소 2 m쯤, 위층 사람이 귀를 세운 동안에는 4 m쯤 간다. 예전 0.115는
	// 웅크린 걸음의 두 배가 넘어, 7 m 떨어져 가만히 서 있어도 들켰다. 기계 소리 곁에서는 묻힌다.
	if (EffectiveStress >= 0.85f)
	{
		if (AActor* Owner = GetOwner())
		{
			if (UWorld* World = GetWorld())
			{
				if (UIGNoiseSubsystem* Noise =
					World->GetSubsystem<UIGNoiseSubsystem>())
				{
					// 반동 중에는 새는 소음도 그만큼 크다. 숨을 참은 값을 치른다.
					const FIGNoiseEvent Reported = Noise->ReportNoise(
						Owner->GetActorLocation(),
						ReboundScale > 1.0f
							? IGStress::AudibleHeartbeatLoudness * FMath::Clamp(ReboundScale, 1.0f, IGStress::BreathReboundScale)
							: IGStress::AudibleHeartbeatLoudness,
						Owner);
					// §21.3 심박 소음화. 보고가 마스킹을 통과해 실제로 남았을 때만 한다. 냉장고 옆에서는 맥박이 묻히는데
					// 그래도 새어 나오면 엄폐가 소용없다고 가르치게 된다. 믹스는 사실을 말하거나 거짓을 가르치거나 둘 중 하나다.
					if (Reported.Loudness > 0.0f)
					{
						IGAudio::SpawnOneShotAt(
							this,
							UIGToneSequenceSoundWave::CreateAudibleHeartbeat(
								this,
								Loudness),
							Owner->GetActorLocation(),
							1.0f,
							1.0f,
							60.0f,
							IGStress::AudibleHeartbeatCarry,
							EIGAudioBus::Player);
					}
				}
			}
		}
	}
}

bool UIGStressComponent::IsBreathPresentationSuppressed() const
{
	const UWorld* World = GetWorld();
	const UIGMissingFloorAudioSubsystem* AudioDirector = World
		? World->GetSubsystem<UIGMissingFloorAudioSubsystem>() : nullptr;
	return bBreathHeld || (AudioDirector
		&& (AudioDirector->IsAuthoredSilence() || AudioDirector->IsTitleModeActive()
			|| AudioDirector->GetThreatState() == EIGAudioThreatState::Captured));
}

void UIGStressComponent::UpdateBreathLayer(const float DeltaSeconds)
{
	// 폰이 넣는 값은 바닥이고, 거기서 위로는 스스로 가라앉는다.
	Exertion = FMath::Max(
		ExertionReported,
		Exertion - DeltaSeconds * IGStress::ExertionDecayPerSecond);

	const float ReboundAlpha = HeartbeatReboundRemaining > 0.0f
		? HeartbeatReboundRemaining / IGStress::BreathReboundSeconds
		: 0.0f;
	const float Fear = FMath::GetMappedRangeValueClamped(
		FVector2D(IGStress::BreathFearFloor, 1.0f),
		FVector2D(0.0f, IGStress::BreathFearCeiling),
		Stress);
	float Level = FMath::Max(Fear, Exertion * IGStress::BreathExertionScale)
		+ IGStress::BreathReboundBoost * ReboundAlpha;
	const bool bSuppressBreath = IsBreathPresentationSuppressed();
	if (bSuppressBreath)
	{
		Level = 0.0f;
		if (IsValid(BreathOneShotComponent) && BreathOneShotComponent->IsPlaying())
		{
			BreathOneShotComponent->FadeOut(0.08f, 0.0f);
			BreathOneShotComponent = nullptr;
		}
	}
	else if (IsValid(BreathOneShotComponent) && BreathOneShotComponent->IsPlaying())
	{
		// 한 번 들이켜는 숨 아래로 평소 호흡을 낮춰 두 입이 겹치지 않게 한다.
		Level *= 0.28f;
	}
	Level = FMath::Clamp(Level, 0.0f, IGStress::BreathLevelCeiling);
	// 겁먹을수록, 숨이 찰수록 빠르고 높다. 루프 속도를 못 바꾸니 피치로 — 위층 사람의
	// 숨이 추격에서 쓰는 것과 같은 수다.
	const float Pitch = 1.0f + 0.10f * FMath::Max(Stress, Exertion);

	UWorld* World = GetWorld();
	if (!BreathComponent && Level > 0.02f && World)
	{
		USoundBase* Loop = IGAudio::SampleOr(
			TEXT("Player_Breath_Scared"),
			[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreatePlayerBreathLoop(this); });
		UIGMissingFloorAudioSubsystem* AudioDirector =
			World->GetSubsystem<UIGMissingFloorAudioSubsystem>();
		if (AudioDirector)
		{
			AudioDirector->PrepareSound(Loop, EIGAudioBus::Player);
		}
		// 2D: 심박과 같은 이유로 내 안에서 난다. 배수는 1, 볼륨은 페이더다.
		BreathComponent = UGameplayStatics::CreateSound2D(
			this, Loop, 1.0f, 1.0f, 0.0f, nullptr, false, false);
		if (BreathComponent)
		{
			BreathComponent->SetUISound(false);
			if (AudioDirector)
			{
				AudioDirector->RegisterPersistentBed(
					BreathComponent, EIGAudioBus::Player);
			}
		}
	}
	if (!BreathComponent)
	{
		return;
	}

	const float FadeSeconds = bSuppressBreath
		? IGStress::BreathHoldFadeSeconds
		: IGStress::BreathFadeSeconds;
	const bool bLevelChanged =
		!FMath::IsNearlyEqual(Level, BreathLevelTarget, 0.02f);
	if (Level <= 0.02f)
	{
		if (bLevelChanged && BreathComponent->IsPlaying())
		{
			// 0으로 가는 페이드는 엔진이 정지로 처리한다. 그래서 되살릴 때는 FadeIn.
			BreathComponent->FadeOut(FadeSeconds, 0.0f);
		}
		BreathLevelTarget = 0.0f;
		return;
	}
	if (!BreathComponent->IsPlaying())
	{
		BreathComponent->FadeIn(FadeSeconds, Level);
		BreathLevelTarget = Level;
	}
	else if (bLevelChanged)
	{
		BreathComponent->AdjustVolume(FadeSeconds, Level);
		BreathLevelTarget = Level;
	}
	if (!FMath::IsNearlyEqual(Pitch, BreathPitchTarget, 0.01f))
	{
		BreathPitchTarget = Pitch;
		BreathComponent->SetPitchMultiplier(Pitch);
	}
}

void UIGStressComponent::PlayGasp(const bool bIgnoreCooldown)
{
	UWorld* World = GetWorld();
	if (!World || IsBreathPresentationSuppressed())
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	if (!bIgnoreCooldown && Now - LastGaspSeconds < IGStress::GaspCooldownSeconds)
	{
		return;
	}
	LastGaspSeconds = Now;
	PlayBreathOneShot(
		IGAudio::SampleOr(
			TEXT("Player_Gasp"),
			[this]() -> USoundBase* { return UIGToneSequenceSoundWave::CreatePlayerGasp(this); }),
		IGStress::GaspVolume,
		IGStress::GaspCutSeconds);
}

void UIGStressComponent::PlayReliefExhale()
{
	UWorld* World = GetWorld();
	if (!World || IsBreathPresentationSuppressed() || Stress < IGStress::ReliefStressFloor)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	if (Now - LastReliefSeconds < IGStress::ReliefCooldownSeconds)
	{
		return;
	}
	LastReliefSeconds = Now;
	PlayBreathOneShot(
		UIGToneSequenceSoundWave::CreatePlayerExhale(this),
		IGStress::ReliefVolume,
		0.0f);
}

void UIGStressComponent::PlayBreathOneShot(
	USoundBase* Sound,
	const float Volume,
	const float CutSeconds)
{
	UWorld* World = GetWorld();
	if (!World || !Sound || IsBreathPresentationSuppressed())
	{
		return;
	}
	UIGMissingFloorAudioSubsystem* AudioDirector =
		World->GetSubsystem<UIGMissingFloorAudioSubsystem>();
	if (AudioDirector)
	{
		AudioDirector->PrepareSound(Sound, EIGAudioBus::Player);
	}
	if (IsValid(BreathOneShotComponent) && BreathOneShotComponent->IsPlaying())
	{
		BreathOneShotComponent->FadeOut(0.08f, 0.0f);
	}
	// UI 소리 여부와 버스를 정한 뒤 재생해야 일시정지 첫 프레임에도 맞게 멎는다.
	UAudioComponent* Voice = UGameplayStatics::CreateSound2D(this, Sound, Volume);
	if (!Voice)
	{
		return;
	}
	Voice->SetUISound(false);
	if (AudioDirector)
	{
		AudioDirector->RegisterComponent(Voice, EIGAudioBus::Player);
	}
	BreathOneShotComponent = Voice;
	Voice->Play();
	if (CutSeconds > 0.0f)
	{
		FTimerHandle CutHandle;
		TWeakObjectPtr<UAudioComponent> WeakVoice(Voice);
		World->GetTimerManager().SetTimer(
			CutHandle,
			FTimerDelegate::CreateWeakLambda(this, [WeakVoice]()
			{
				if (UAudioComponent* Cut = WeakVoice.Get())
				{
					Cut->FadeOut(0.25f, 0.0f);
				}
			}),
			CutSeconds,
			false);
	}
}

float UIGStressComponent::GetHeartbeatWarningScale() const
{
	// 심박 경고를 켰고 긴장도가 높을 때만 화면 가장자리를 어둡게 한다.
	const AActor* Owner = GetOwner();
	const UWorld* World = Owner ? Owner->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UIGAccessibilitySubsystem* Accessibility = GameInstance
		? GameInstance->GetSubsystem<UIGAccessibilitySubsystem>()
		: nullptr;
	if (!Accessibility
		|| !Accessibility->UsesHeartbeatWarning()
		|| Stress < IGStress::HeartbeatHapticStressThreshold
		|| HeartbeatSuppressionRemaining > 0.0f
		|| bBreathHeld
		|| !World)
	{
		return 1.0f;
	}
	// 소리와 같은 박자를 쓴다. 숨을 참거나 연출로 소리를 끊으면 함께 멎는다.
	const float Pulse = 0.5f - 0.5f * FMath::Cos(BeatPhase * 2.0f * UE_PI);
	return FMath::Lerp(1.0f, IGStress::HeartbeatWarningVignetteScale, Pulse);
}

float UIGStressComponent::GetComfortVignetteStrength() const
{
	const AActor* Owner = GetOwner();
	const UWorld* World = Owner ? Owner->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UIGAccessibilitySubsystem* Accessibility = GameInstance
		? GameInstance->GetSubsystem<UIGAccessibilitySubsystem>()
		: nullptr;
	return Accessibility ? Accessibility->GetComfortVignetteStrength() : 0.0f;
}

void UIGStressComponent::UpdatePostProcess()
{
	if (!FearPostProcess)
	{
		return;
	}

	// 스트레스가 정말 높아질 때까지 램프를 보류한다. 차분하게 걷는데 비네트가 계속 걸려 있으면 카메라가 고장 난 것처럼 보인다.
	const float Ramp = FMath::GetMappedRangeValueClamped(
		FVector2D(0.25f, 1.0f), FVector2D(0.0f, 1.0f), Stress);
	// §18.3 멀미 완화 비네트는 공포와 무관하게 늘 서 있다. 같은 후처리를
	// 쓰되 둘이 만나면 큰 쪽을 남긴다 — 편하라고 넣은 것이 공포의 터널
	// 시야를 지워서는 안 된다.
	const float Comfort = GetComfortVignetteStrength();
	const float Weight = FMath::Max(Ramp, Comfort);
	FearPostProcess->BlendWeight = Weight;
	if (Weight <= 0.0f)
	{
		return;
	}

	FPostProcessSettings& Settings = FearPostProcess->Settings;

	// 이 볼륨은 월드 룩 위에 Weight만큼 섞인다. 목표를 월드 값보다 낮게 잡으면
	// 겁이 날수록 룩이 오히려 풀린다(현재 월드의 비네트와 색수차 아래로). 그래서
	// 목표는 지금 룩에서 출발해 공포 몫만큼만 정점으로 민다. 공포가 없으면 몫이
	// 0이라 편의 비네트를 켜도 밤의 채도와 색수차는 그대로다. 출발 값은
	// IGPrologueWorldScene::ApplyNightAtmosphere와 같이 움직여야 한다.
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UIGMissingFloorNarrativeSubsystem* Narrative = GameInstance
		? GameInstance->GetSubsystem<UIGMissingFloorNarrativeSubsystem>()
		: nullptr;
	const bool bSealed = Narrative && Narrative->IsHourSealed();
	const float FearShare = Ramp / Weight;
	const auto Toward = [FearShare](const float Base, const float Peak)
	{
		return FMath::Lerp(Base, Peak, FearShare);
	};

	Settings.bOverride_VignetteIntensity = true;
	Settings.VignetteIntensity = FMath::Max(
		FMath::Lerp(0.28f, 0.72f, Ramp),
		FMath::Max(
			Toward(bSealed ? 0.28f : 0.12f, 0.72f),
			Comfort * IGStress::ComfortVignetteCeiling))
		* GetHeartbeatWarningScale();

	// 공포가 커질수록 색이 회색으로 빠진다. 터널 시야는 색 구별을 잃는 것이기도 해서 화면에서 바로 읽힌다.
	Settings.bOverride_ColorSaturation = true;
	Settings.ColorSaturation = FVector4(
		Toward(bSealed ? 0.80f : 0.93f, 0.66f),
		Toward(bSealed ? 0.86f : 0.95f, 0.66f),
		Toward(1.0f, 0.70f),
		1.0f);

	// 공황 직전 가장자리에 차가운 색조를 얹는다.
	Settings.bOverride_ColorGain = true;
	Settings.ColorGain = FVector4(
		Toward(1.0f, 0.94f),
		Toward(1.0f, 0.97f),
		Toward(1.0f, 1.06f),
		1.0f);

	Settings.bOverride_SceneFringeIntensity = true;
	Settings.SceneFringeIntensity = Toward(0.0f, 0.35f);

	Settings.bOverride_FilmGrainIntensity = true;
	// 추격 중에도 문틈과 바닥 흔적은 선명하게 남긴다.
	Settings.FilmGrainIntensity = 0.0f;

	// 불안이 높아져도 가까운 기록은 읽을 수 있어야 한다. 초점을 7~24m에
	// 고정하면 손에 든 단서까지 흐려진다. 압박은 주변 시야·색·심박으로 전한다.
	Settings.bOverride_DepthOfFieldFocalDistance = false;
	Settings.bOverride_DepthOfFieldFstop = false;
}
