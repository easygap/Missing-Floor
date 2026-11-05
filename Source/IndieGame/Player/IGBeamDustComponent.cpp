#include "Player/IGBeamDustComponent.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Environment/IGDustSubsystem.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace IGBeamDust
{
	/** 결정론적 구름이다. 같은 복도는 실행할 때마다 같게 흔들린다. */
	constexpr int32 RandomSeed = 0x0D057;

	/**
	 * 입자 크기는 월드가 아니라 화면에서 거의 일정하게 둔다. 그렇게 작은 실제 먼지는 2미터만 넘어도
	 * 서브픽셀이고, TSR에서 서브픽셀 흰 점은 먼지가 아니라 센서 노이즈로 읽힌다.
	 * 거리와 상관없이 2.5 px 안팎인 점이어야 입자로 남고 반짝이지 않는다.
	 */
	// 0.09는 이 목표를 절반도 못 채우고 있었다. 시야각 78도, 1920px에서
	// 1px은 0.0406도인데 0.09cm/1m는 0.0516도, 크기 편차까지 넣으면 화면에서
	// 0.7~2.0px이다. 주석이 피하려던 「센서 노이즈」 구간에 그대로 들어앉아
	// 있었고, 그래서 손전등을 돌릴 때마다 실 같은 잔상이 남았다.
	constexpr float ScreenSizeAtOneMeter = 0.165f;
	constexpr float MinMoteCentimeters = 0.22f;
	// 빔은 5.4m에서 끝난다. 상한이 1.05면 먼 쪽 큰 알갱이만 잘려 각크기가
	// 다시 줄어드는데, 1.30이면 원뿔 전 구간이 같은 굵기로 읽힌다.
	constexpr float MaxMoteCentimeters = 1.30f;

	/** 재배치한 알갱이가 제 크기까지 자라는 시간(초). */
	constexpr float FadeInSeconds = 0.22f;

	/** 느리고 목적 없는 공기 흐름이다. 먼지가 빠르면 비나 불꽃처럼 보인다. */
	constexpr float DriftSpeed = 4.2f;
	/** 석고 가루는 무거워서 떠오르지 않고 가라앉는다. */
	constexpr float SettleSpeed = 1.4f;

	/** 원뿔 여백이다. 입자가 감쇠가 보이는 가장자리에 걸리지 않게 한다. */
	constexpr float ConeInsetDegrees = 3.0f;

	/** 기어간 길의 앵커를 다시 조회하는 주기, 초 단위. */
	constexpr float TrailRefreshSeconds = 0.35f;

	/** 흔적 입자는 제 샘플에서 이 반경 안에 내려앉는다. */
	constexpr float TrailScatterRadius = 78.0f;

	/** 이 아래로 떨어지면 빔이 약해서 아무것도 드러나지 않는다. */
	constexpr float MinRevealingBeamStrength = 0.35f;

	/**
	 * 밝은 무광 석고다. 새로 만들지 않고 재사용한다. 입자에 필요한 거칠고 흰색에 가까운 비금속이 이것이고,
	 * 이미 구워져 있고, 입자는 너무 작아서 알베도가 어느 표면에서 왔는지 드러나지도 않는다.
	 */
	const TCHAR* MoteMaterialPath =
		TEXT("/Game/Prototype/Materials/M_FridgeInterior.M_FridgeInterior");
}

UIGBeamDustComponent::UIGBeamDustComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	Motes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(
		TEXT("BeamDustMotes"));
	Motes->SetupAttachment(this);
	Motes->SetMobility(EComponentMobility::Movable);
	// 구름은 손전등 끝이 아니라 건물에 걸려 있다. 절대 트랜스폼을 쓰면 컴포넌트 공간이 월드 공간과 같아져서
	// 빔이 입자 사이를 휘저어도 인스턴스는 제자리에 있고, 바운드도 구름 자체에 딱 맞게 유지된다.
	Motes->SetUsingAbsoluteLocation(true);
	Motes->SetUsingAbsoluteRotation(true);
	Motes->SetUsingAbsoluteScale(true);
	Motes->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Motes->SetGenerateOverlapEvents(false);
	Motes->SetCanEverAffectNavigation(false);
	Motes->SetCastShadow(false);
	Motes->bAffectDynamicIndirectLighting = false;
	Motes->bAffectDistanceFieldLighting = false;
	Motes->SetReceivesDecals(false);
	Motes->SetVisibility(false);
	Motes->ComponentTags.AddUnique(FName(TEXT("MissingFloor.BeamDust")));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MoteMeshFinder(
		TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MoteMaterialFinder(
		IGBeamDust::MoteMaterialPath);
	if (MoteMeshFinder.Succeeded())
	{
		Motes->SetStaticMesh(MoteMeshFinder.Object);
	}
	if (MoteMaterialFinder.Succeeded())
	{
		Motes->SetMaterial(0, MoteMaterialFinder.Object);
	}
}

void UIGBeamDustComponent::BeginPlay()
{
	Super::BeginPlay();

	Random.Initialize(IGBeamDust::RandomSeed);
	Pool.SetNum(MaxMoteCount);
	InstanceTransforms.SetNum(MaxMoteCount);
	SetBeamCone(OuterConeDegrees);

	if (Motes)
	{
		Motes->SetWorldTransform(FTransform::Identity);
		// 컴포넌트 수명 내내 입자마다 인스턴스 하나다. 대기 중인 입자는 지우지 않고 스케일을 0으로 만든다.
		// 그래야 복도 한가운데서 구름이 인스턴스 버퍼를 다시 할당하지 않는다.
		if (Motes->GetInstanceCount() != MaxMoteCount)
		{
			Motes->ClearInstances();
			for (int32 Index = 0; Index < MaxMoteCount; ++Index)
			{
				Motes->AddInstance(FTransform(FVector::ZeroVector), true);
			}
		}
	}
	ClearBeam();
}

void UIGBeamDustComponent::SetBeamCone(const float InOuterConeDegrees)
{
	OuterConeDegrees = FMath::Clamp(InOuterConeDegrees, 4.0f, 80.0f);
	const float InsetDegrees = FMath::Max(
		2.0f,
		OuterConeDegrees - IGBeamDust::ConeInsetDegrees);
	CosOuterCone = FMath::Cos(FMath::DegreesToRadians(InsetDegrees));
}

void UIGBeamDustComponent::ClearBeam()
{
	bBeamLit = false;
	ActiveMoteCount = 0;
	BeamDensityMultiplier = 1.0f;
	TrailAnchors.Reset();
	for (FIGMote& Mote : Pool)
	{
		Mote.bSeeded = false;
	}
	if (Motes)
	{
		Motes->SetVisibility(false);
	}
	SetComponentTickEnabled(false);
}

void UIGBeamDustComponent::UpdateBeam(
	const FVector& Origin,
	const FVector& Direction,
	const float BeamStrength)
{
	if (BeamStrength < IGBeamDust::MinRevealingBeamStrength
		|| !Direction.IsNormalized())
	{
		if (bBeamLit)
		{
			ClearBeam();
		}
		return;
	}

	BeamOrigin = Origin;
	BeamDirection = Direction;
	if (!bBeamLit)
	{
		bBeamLit = true;
		// 새로 켜면 다시 시드를 뿌린다. 빛이 처음 나오는 프레임부터 구름이 가득 차 있고, 다음 1초 동안 채워지지 않는다.
		TrailRefreshAccumulator = IGBeamDust::TrailRefreshSeconds;
		if (Motes)
		{
			Motes->SetVisibility(true);
		}
		SetComponentTickEnabled(true);
	}
}

void UIGBeamDustComponent::TickComponent(
	const float DeltaSeconds,
	const ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaSeconds, TickType, ThisTickFunction);

	if (!bBeamLit || !Motes || Pool.Num() != MaxMoteCount)
	{
		return;
	}

	const FVector Direction = BeamDirection;
	const FVector Origin = BeamOrigin;
	FVector Right = FVector::CrossProduct(Direction, FVector::UpVector);
	if (!Right.Normalize())
	{
		Right = FVector::CrossProduct(Direction, FVector::ForwardVector);
		Right.Normalize();
	}
	const FVector Up = FVector::CrossProduct(Right, Direction).GetSafeNormal();

	TrailRefreshAccumulator += DeltaSeconds;
	if (TrailRefreshAccumulator >= IGBeamDust::TrailRefreshSeconds)
	{
		TrailRefreshAccumulator = 0.0f;
		RefreshTrailAnchors(Origin, Direction);
	}

	// 추가 입자는 길이 번 것이지 그냥 나눠 주는 게 아니다. 빔 안에 기어간 흔적이 없으면 구름은 평소 개수로 남는다.
	const float TrailWeight = FMath::Clamp(
		(BeamDensityMultiplier - 1.0f)
			/ (UIGDustSubsystem::MaxDensityMultiplier - 1.0f),
		0.0f,
		1.0f);
	ActiveMoteCount = BaseMoteCount
		+ FMath::RoundToInt(TrailMoteCount * TrailWeight);
	ActiveMoteCount = FMath::Clamp(ActiveMoteCount, 0, MaxMoteCount);

	for (int32 Index = 0; Index < MaxMoteCount; ++Index)
	{
		FIGMote& Mote = Pool[Index];
		if (Index >= ActiveMoteCount)
		{
			Mote.bSeeded = false;
			InstanceTransforms[Index] = FTransform(
				FQuat::Identity,
				FVector::ZeroVector,
				FVector::ZeroVector);
			continue;
		}

		// 기본 개수를 넘는 입자는 길에 속한다. 실제 흔적 샘플에 앵커를 걸어야 두 배가 된 밀도가 어딘가를 가리킨다.
		const FVector* Anchor = nullptr;
		if (Index >= BaseMoteCount && TrailAnchors.Num() > 0)
		{
			Anchor = &TrailAnchors[Index % TrailAnchors.Num()];
		}

		if (Mote.bSeeded)
		{
			Mote.Location += Mote.Drift * DeltaSeconds;
			Mote.Location.Z -= IGBeamDust::SettleSpeed * DeltaSeconds;
		}
		else
		{
			RespawnMote(Mote, Origin, Direction, Right, Up, Anchor);
		}

		float Depth = 0.0f;
		if (!IsInsideBeam(Mote.Location, Origin, Direction, Depth))
		{
			// 원뿔을 벗어났다. 흘러서 나갔거나 빔이 돌아간 경우다.
			RespawnMote(Mote, Origin, Direction, Right, Up, Anchor);
			IsInsideBeam(Mote.Location, Origin, Direction, Depth);
		}

		// 원뿔을 벗어난 알갱이는 매 프레임 새 자리로 순간이동한다. 손전등을
		// 한 번 휘두르면 수백 개가 한꺼번에 옮겨 가는데, 밝은 점이 제자리에서
		// 사라지고 다른 자리에서 튀어나오면 TSR 히스토리가 그 사이를 이어
		// 그린다 — 그것이 공중에 뜬 실이다. 새로 놓인 알갱이를 0에서 키우면
		// 이을 밝은 점이 애초에 없다.
		Mote.FadeInSeconds = FMath::Min(
			Mote.FadeInSeconds + DeltaSeconds,
			IGBeamDust::FadeInSeconds);
		const float Emergence = IGBeamDust::FadeInSeconds > 0.0f
			? FMath::SmoothStep(
				0.0f, 1.0f, Mote.FadeInSeconds / IGBeamDust::FadeInSeconds)
			: 1.0f;

		const float Meters = FMath::Max(0.35f, Depth * 0.01f);
		const float Size = FMath::Clamp(
			IGBeamDust::ScreenSizeAtOneMeter * Meters * Mote.SizeScale,
			IGBeamDust::MinMoteCentimeters,
			IGBeamDust::MaxMoteCentimeters) * Emergence;
		// 엔진 기본 도형의 지름은 100cm다. 센티미터로 계산한 크기를 그대로 스케일에
		// 넣으면 0.22~1.30cm 분진이 22~130cm 큐브가 된다. 이 큰 인스턴스가 복도를
		// 채우고 손전등으로 확인해야 할 바닥과 벽을 가리고 있었다. 구체 메시로 각진
		// 실루엣을 없애고 100으로 나눠 의도한 실제 지름을 복원한다.
		constexpr float BasicShapeDiameterCentimeters = 100.0f;
		InstanceTransforms[Index] = FTransform(
			FQuat::Identity,
			Mote.Location,
			FVector(Size / BasicShapeDiameterCentimeters));
	}

	// 지금은 둘이 같지만 컴포넌트 공간이 아니라 월드 공간으로 넣는다. 나중에 이 컴포넌트가 움직이면
	// 월드 공간은 그대로 맞고, 로컬 공간은 구름 전체를 조용히 끌고 가 버린다. UE 5.8은 건드린 인스턴스를
	// PrimitiveInstanceDataManager에 표시하고 델타만 올린다. 콜리전, 내비게이션, 그림자가 다 꺼져 있어서
	// 갱신이 따라갈 다른 일이 없다. 인스턴스별 모션 벡터는 일부러 만들지 않았다. 초당 4 cm면 입자는 프레임당
	// 1픽셀도 못 움직이고, 리스폰 직후 한 프레임이 2 px짜리 점이 될 뿐이다.
	Motes->BatchUpdateInstancesTransforms(
		0,
		InstanceTransforms,
		true,
		true,
		true);
}

void UIGBeamDustComponent::RespawnMote(
	FIGMote& Mote,
	const FVector& Origin,
	const FVector& Direction,
	const FVector& Right,
	const FVector& Up,
	const FVector* Anchor)
{
	// 앵커는 약간 넓힌 원뿔 안에 있다. 그 주위로 78 cm 흩뿌리면 엄격한 원뿔 밖에 떨어질 수 있다.
	// 확인 없이 두면 그 입자는 매 프레임 거부되고 다시 놓여서, 보이지도 않는 입자가 리스폰을 계속 태운다.
	// 그러니 그런 경우에는 일반 원뿔 배치로 넘어간다.
	bool bAnchored = false;
	if (Anchor)
	{
		const FVector Candidate = *Anchor + Random.GetUnitVector()
			* (IGBeamDust::TrailScatterRadius * Random.GetFraction());
		float CandidateDepth = 0.0f;
		if (IsInsideBeam(Candidate, Origin, Direction, CandidateDepth))
		{
			Mote.Location = Candidate;
			bAnchored = true;
		}
	}

	if (!bAnchored)
	{
		// 깊이에 제곱근 편향을 주면 입자가 던지는 거리의 가운데에 더 많이 몰린다. 거기가 원뿔이 읽힐 만큼 넓고 빛도 아직 센 곳이다.
		const float DepthAlpha = FMath::Sqrt(Random.GetFraction());
		const float Depth = FMath::Lerp(NearDistance, FarDistance, DepthAlpha);
		const float ConeRadius =
			Depth * FMath::Tan(FMath::DegreesToRadians(
				FMath::Max(2.0f, OuterConeDegrees - IGBeamDust::ConeInsetDegrees)));
		const float Angle = Random.GetFraction() * 2.0f * PI;
		const float Radial = ConeRadius * FMath::Sqrt(Random.GetFraction());
		Mote.Location = Origin
			+ Direction * Depth
			+ Right * (FMath::Cos(Angle) * Radial)
			+ Up * (FMath::Sin(Angle) * Radial);
	}

	Mote.Drift = Random.GetUnitVector() * (IGBeamDust::DriftSpeed
		* FMath::Lerp(0.35f, 1.0f, Random.GetFraction()));
	// 편차를 좁힌다. 0.55는 위 계수를 올려도 여전히 1px대라 혼자 반짝인다.
	Mote.SizeScale = FMath::Lerp(0.85f, 1.35f, Random.GetFraction());
	Mote.FadeInSeconds = 0.0f;
	Mote.bSeeded = true;
}

bool UIGBeamDustComponent::IsInsideBeam(
	const FVector& Point,
	const FVector& Origin,
	const FVector& Direction,
	float& OutDepth) const
{
	const FVector ToPoint = Point - Origin;
	OutDepth = static_cast<float>(FVector::DotProduct(ToPoint, Direction));
	if (OutDepth < NearDistance || OutDepth > FarDistance)
	{
		return false;
	}
	return FVector::DotProduct(ToPoint.GetSafeNormal(), Direction)
		>= CosOuterCone;
}

void UIGBeamDustComponent::RefreshTrailAnchors(
	const FVector& Origin,
	const FVector& Direction)
{
	TrailAnchors.Reset();
	BeamDensityMultiplier = 1.0f;

	UIGDustSubsystem* Subsystem = ResolveDustSubsystem();
	if (!Subsystem)
	{
		return;
	}

	// 던지는 거리의 가운데를 기준으로 조회해서 구 하나가 플레이어가 실제로 볼 수 있는 원뿔 전체를 덮게 한다.
	const float MidDepth = (NearDistance + FarDistance) * 0.5f;
	const FVector Center = Origin + Direction * MidDepth;
	TArray<FIGDustDisturbance> Samples;
	Subsystem->CollectDisturbances(
		Center,
		FarDistance * 0.75f + UIGDustSubsystem::DisturbanceRadius,
		Samples);

	float Strongest = 0.0f;
	for (const FIGDustDisturbance& Sample : Samples)
	{
		const FVector ToSample = Sample.Location - Origin;
		const float Depth = FVector::DotProduct(ToSample, Direction);
		if (Depth < NearDistance - UIGDustSubsystem::DisturbanceRadius
			|| Depth > FarDistance + UIGDustSubsystem::DisturbanceRadius)
		{
			continue;
		}
		if (FVector::DotProduct(ToSample.GetSafeNormal(), Direction)
			< CosOuterCone * 0.82f)
		{
			// 원뿔 바로 바깥도 센다. 휘저어 올린 먼지가 샘플 지점에서 딱 끊기지 않고, 경계가 딱딱하면 튀어 보인다.
			continue;
		}
		TrailAnchors.Add(Sample.Location);
		Strongest = FMath::Max(Strongest, Sample.Strength);
	}

	if (TrailAnchors.Num() > 0)
	{
		BeamDensityMultiplier = 1.0f
			+ (UIGDustSubsystem::MaxDensityMultiplier - 1.0f)
				* FMath::Clamp(Strongest, 0.0f, 1.0f);
	}
}

UIGDustSubsystem* UIGBeamDustComponent::ResolveDustSubsystem()
{
	if (DustSubsystem)
	{
		return DustSubsystem;
	}
	if (const UWorld* World = GetWorld())
	{
		DustSubsystem = World->GetSubsystem<UIGDustSubsystem>();
	}
	return DustSubsystem;
}
