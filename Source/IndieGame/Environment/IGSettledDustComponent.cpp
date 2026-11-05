#include "Environment/IGSettledDustComponent.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Environment/IGDustSubsystem.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace IGSettledDust
{
	/** 필드가 서브시스템을 다시 읽는 주기, 초 단위. */
	constexpr float RebuildIntervalSeconds = 0.25f;
	// 발자국은 발밑, 끌림은 바닥에서 약 40cm 위로 보고된다. 층간 흔적은 제외한다.
	constexpr float FloorReportToleranceCentimeters = 80.0f;

	/**
	 * 5층 벽이 쓰는 잔여물 마스크와 같은 것을 쓴다. 먼지에 찍힌 발자국이 옆 벽의 얼룩과 같은 재질로 보이게 한다.
	 * 회백색에 거칠고 비금속이라 빛이 닿는 곳에서만 읽힌다.
	 */
	const TCHAR* FootfallMaterialPath =
		TEXT("/Game/Prototype/Materials/M_MissingFloorHandprints."
			"M_MissingFloorHandprints");
	const TCHAR* DragMaterialPath =
		TEXT("/Game/Prototype/Materials/M_MissingFloorDragTrails."
			"M_MissingFloorDragTrails");

	/**
	 * 엔진 Plane은 XY로 100 cm 정사각형이고 두께가 없다. 자국의 스케일은 cm 크기를 100으로 나눈 값이다.
	 */
	constexpr float PlaneUnitCentimeters = 100.0f;
}

UIGSettledDustComponent::UIGSettledDustComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickInterval = IGSettledDust::RebuildIntervalSeconds;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(
		TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FootfallMaterialFinder(
		IGSettledDust::FootfallMaterialPath);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DragMaterialFinder(
		IGSettledDust::DragMaterialPath);
	MarkPlaneMesh = PlaneFinder.Object;
	FootfallMaterial = FootfallMaterialFinder.Object;
	DragMaterial = DragMaterialFinder.Object;
}

UInstancedStaticMeshComponent* UIGSettledDustComponent::CreateMarkLayer(
	const TCHAR* Name,
	UMaterialInterface* Material)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return nullptr;
	}

	// 이 컴포넌트의 클래스 생성자는 CDO를 만들 때도 돈다. 거기서 NewObject로 컴포넌트를 또 만들면
	// UE의 typed-element 레지스트리가 아직 없는 시점에 오브젝트 표현을 요청하게 된다.
	// 그래서 자국 레이어는 런타임 인스턴스 컴포넌트로 만든다. 액터가 BeginPlay 뒤에 소유하고 등록하니
	// 그때는 월드와 레지스트리가 다 있다.
	UInstancedStaticMeshComponent* Layer =
		NewObject<UInstancedStaticMeshComponent>(Owner, Name);
	if (!Layer)
	{
		return nullptr;
	}
	Layer->SetupAttachment(this);
	Layer->SetMobility(EComponentMobility::Movable);
	// 자국은 이 컴포넌트가 아니라 바닥에 속한다. 절대 좌표를 쓰면 컴포넌트 공간이 월드 공간과 같아져서
	// 인스턴스가 눌린 자리에 그대로 남는다.
	Layer->SetUsingAbsoluteLocation(true);
	Layer->SetUsingAbsoluteRotation(true);
	Layer->SetUsingAbsoluteScale(true);
	// §11 V2: 그림자도 콜리전도 데칼도 없다. 월드가 이미 아래 바닥의 빛과 접촉 그림자를 계산한다.
	// 자국이 제 그림자를 드리우면 방에 스며들지 않고 방 위에 얹혀 보인다.
	Layer->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Layer->SetGenerateOverlapEvents(false);
	Layer->SetCanEverAffectNavigation(false);
	Layer->SetCastShadow(false);
	Layer->bAffectDynamicIndirectLighting = false;
	Layer->bAffectDistanceFieldLighting = false;
	Layer->SetReceivesDecals(false);
	Layer->ComponentTags.AddUnique(FName(TEXT("MissingFloor.SettledDust")));

	if (MarkPlaneMesh)
	{
		Layer->SetStaticMesh(MarkPlaneMesh);
	}
	if (Material)
	{
		Layer->SetMaterial(0, Material);
	}
	Layer->SetVisibility(false);
	Owner->AddInstanceComponent(Layer);
	Layer->RegisterComponent();
	return Layer;
}

void UIGSettledDustComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!Footfalls)
	{
		Footfalls = CreateMarkLayer(
			TEXT("SettledDustFootfalls"),
			FootfallMaterial);
	}
	if (!Drags)
	{
		Drags = CreateMarkLayer(
			TEXT("SettledDustDrags"),
			DragMaterial);
	}
	if (Footfalls)
	{
		Footfalls->SetWorldTransform(FTransform::Identity);
		Footfalls->SetVisibility(bFieldConfigured);
	}
	if (Drags)
	{
		Drags->SetWorldTransform(FTransform::Identity);
		Drags->SetVisibility(bFieldConfigured);
	}
	SetComponentTickEnabled(bFieldConfigured && Footfalls && Drags);
	if (const UWorld* World = GetWorld())
	{
		DustSubsystem = World->GetSubsystem<UIGDustSubsystem>();
	}
}

void UIGSettledDustComponent::ConfigureField(
	const FBox& WorldBoundsXY,
	const float FloorZ)
{
	FieldBounds = WorldBoundsXY;
	FieldFloorZ = FloorZ;
	bFieldConfigured = WorldBoundsXY.IsValid != 0;
	bPrintsDirty = true;
	SetComponentTickEnabled(bFieldConfigured);
	if (Footfalls)
	{
		Footfalls->SetVisibility(bFieldConfigured);
	}
	if (Drags)
	{
		Drags->SetVisibility(bFieldConfigured);
	}
}

bool UIGSettledDustComponent::IsFieldReady() const
{
	return bFieldConfigured && Footfalls != nullptr && Drags != nullptr;
}

void UIGSettledDustComponent::TickComponent(
	const float DeltaSeconds,
	const ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaSeconds, TickType, ThisTickFunction);
	if (!IsFieldReady())
	{
		return;
	}
	RebuildMarks();
}

void UIGSettledDustComponent::RebuildMarks()
{
	if (!DustSubsystem)
	{
		if (const UWorld* World = GetWorld())
		{
			DustSubsystem = World->GetSubsystem<UIGDustSubsystem>();
		}
		if (!DustSubsystem)
		{
			return;
		}
	}

	// 개수만 보면 96개가 찬 뒤의 교체와 같은 자리에서 방향을 튼 흔적을 놓친다.
	// 바뀌지 않은 동안은 배열 복사와 인스턴스 버퍼 갱신도 생략한다.
	const uint64 PrintRevision = DustSubsystem->GetSettledPrintRevision();
	if (!bPrintsDirty && PrintRevision == LastPrintRevision)
	{
		return;
	}
	LastPrintRevision = PrintRevision;
	bPrintsDirty = false;
	TArray<FIGDustPrint> Prints;
	DustSubsystem->CollectSettledPrints(Prints);

	TArray<FTransform> FootfallTransforms;
	TArray<FTransform> DragTransforms;
	FootfallTransforms.Reserve(Prints.Num());
	DragTransforms.Reserve(Prints.Num());
	for (const FIGDustPrint& Print : Prints)
	{
		// 필드의 범위는 필드가 정한다. 맨 타일에 찍힌 발자국도 보고할 가치는 있었다. 다만 그걸 붙잡아 줄 먼지가 없을 뿐이다.
		if (Print.Location.X < FieldBounds.Min.X
			|| Print.Location.X > FieldBounds.Max.X
			|| Print.Location.Y < FieldBounds.Min.Y
			|| Print.Location.Y > FieldBounds.Max.Y
			|| FMath::Abs(Print.Location.Z - FieldFloorZ)
				> IGSettledDust::FloorReportToleranceCentimeters)
		{
			continue;
		}
		const bool bFootfall = Print.Kind == EIGDustPrintKind::Footfall;
		const FVector Scale = bFootfall
			? FVector(
				FootfallLengthCentimeters / IGSettledDust::PlaneUnitCentimeters,
				FootfallWidthCentimeters / IGSettledDust::PlaneUnitCentimeters,
				1.0f)
			: FVector(
				DragLengthCentimeters / IGSettledDust::PlaneUnitCentimeters,
				DragWidthCentimeters / IGSettledDust::PlaneUnitCentimeters,
				1.0f);
		const FTransform MarkTransform(
			FRotator(0.0f, Print.YawDegrees, 0.0f).Quaternion(),
			FVector(
				Print.Location.X,
				Print.Location.Y,
				FieldFloorZ + SurfaceOffset),
			Scale);
		if (bFootfall)
		{
			FootfallTransforms.Add(MarkTransform);
		}
		else
		{
			DragTransforms.Add(MarkTransform);
		}
	}

	DrawnFootfalls = FootfallTransforms.Num();
	DrawnDrags = DragTransforms.Num();
	// 개수가 유지되는 갱신에서는 기존 버퍼를 재사용한다.
	const auto UpdateLayer = [](UInstancedStaticMeshComponent* Layer,
		const TArray<FTransform>& Transforms)
	{
		if (Layer->GetInstanceCount() == Transforms.Num())
		{
			if (!Transforms.IsEmpty())
			{
				Layer->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
			}
			return;
		}
		Layer->ClearInstances();
		if (!Transforms.IsEmpty())
		{
			Layer->AddInstances(Transforms, false, true);
		}
	};
	UpdateLayer(Footfalls, FootfallTransforms);
	UpdateLayer(Drags, DragTransforms);
}
