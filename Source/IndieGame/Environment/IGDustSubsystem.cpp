#include "Environment/IGDustSubsystem.h"

#include "Engine/World.h"

void UIGDustSubsystem::ReportDisturbance(
	const FVector& Location,
	const float Strength)
{
	const float Clamped = FMath::Clamp(Strength, 0.0f, 1.0f);
	if (Clamped <= 0.0f)
	{
		return;
	}

	PruneExpired();
	const double Now = GetNow();

	// 기어갈 때는 몇 cm마다 보고가 온다. 가장 새 샘플을 갱신하면 흔적이 하나로 뭉치지 않고 따로 흩어진 자국의 줄로
	// 남는다. 그래야 빛줄기 안에서 가는 방향이 읽힌다.
	if (Disturbances.Num() > 0)
	{
		FIGDustDisturbance& Newest = Disturbances.Last();
		if (FVector::DistSquared(Newest.Location, Location)
			<= MergeDistance * MergeDistance)
		{
			Newest.Location = Location;
			Newest.Strength = FMath::Max(Newest.Strength, Clamped);
			Newest.TimeSeconds = Now;
			return;
		}
	}

	if (Disturbances.Num() >= MaxDisturbances)
	{
		// 오래된 것부터 지운다. 흔적 끝쪽이 가까운 쪽보다 먼저 사라진다.
		Disturbances.RemoveAt(0, 1, EAllowShrinking::No);
	}
	Disturbances.Add({Location, Clamped, Now});
}

float UIGDustSubsystem::GetDensityMultiplierAt(const FVector& Location) const
{
	PruneExpired();
	if (Disturbances.Num() == 0)
	{
		return 1.0f;
	}

	const double Now = GetNow();
	float Strongest = 0.0f;
	for (const FIGDustDisturbance& Sample : Disturbances)
	{
		const float DistanceSquared =
			static_cast<float>(FVector::DistSquared(Sample.Location, Location));
		if (DistanceSquared >= DisturbanceRadius * DisturbanceRadius)
		{
			continue;
		}
		const float AgeSeconds = static_cast<float>(Now - Sample.TimeSeconds);
		const float AgeFade = 1.0f
			- FMath::Clamp(AgeSeconds / DisturbanceLifetimeSeconds, 0.0f, 1.0f);
		// 반경 방향으로 부드럽게 줄인다. 가장자리가 딱딱하면 빛줄기 안에 구가 보이고, 플레이어가 읽어야 하는 건 구가 아니라 길이다.
		const float Radial = 1.0f
			- FMath::Sqrt(DistanceSquared) / DisturbanceRadius;
		Strongest = FMath::Max(Strongest, Sample.Strength * AgeFade * Radial);
		if (Strongest >= 1.0f)
		{
			break;
		}
	}

	return 1.0f
		+ (MaxDensityMultiplier - 1.0f) * FMath::Clamp(Strongest, 0.0f, 1.0f);
}

void UIGDustSubsystem::CollectDisturbances(
	const FVector& Center,
	const float Radius,
	TArray<FIGDustDisturbance>& OutSamples) const
{
	OutSamples.Reset();
	PruneExpired();
	if (Disturbances.Num() == 0)
	{
		return;
	}

	const double Now = GetNow();
	const float RadiusSquared = FMath::Square(FMath::Max(0.0f, Radius));
	for (int32 Index = Disturbances.Num() - 1; Index >= 0; --Index)
	{
		const FIGDustDisturbance& Sample = Disturbances[Index];
		if (FVector::DistSquared(Sample.Location, Center) > RadiusSquared)
		{
			continue;
		}
		const float AgeSeconds = static_cast<float>(Now - Sample.TimeSeconds);
		const float AgeFade = 1.0f
			- FMath::Clamp(AgeSeconds / DisturbanceLifetimeSeconds, 0.0f, 1.0f);
		const float Decayed = Sample.Strength * AgeFade;
		if (Decayed <= 0.0f)
		{
			continue;
		}
		OutSamples.Add({Sample.Location, Decayed, Sample.TimeSeconds});
	}
}

void UIGDustSubsystem::ClearDisturbances()
{
	Disturbances.Reset();
}

void UIGDustSubsystem::ReportSettledPrint(
	const FVector& Location,
	const float YawDegrees,
	const EIGDustPrintKind Kind)
{
	// 가만히 서 있으면 한 자리에 발자국이 백 개 쌓이고, 플레이어가 읽으려는 흔적이 밀려나 버린다.
	for (FIGDustPrint& Existing : SettledPrints)
	{
		if (Existing.Kind == Kind
			&& FVector::DistSquared(Existing.Location, Location)
				<= PrintMergeDistance * PrintMergeDistance)
		{
			if (!Existing.Location.Equals(Location, 0.01f)
				|| !FMath::IsNearlyEqual(Existing.YawDegrees, YawDegrees, 0.01f))
			{
				Existing.Location = Location;
				Existing.YawDegrees = YawDegrees;
				++SettledPrintRevision;
			}
			return;
		}
	}

	if (SettledPrints.Num() >= MaxSettledPrints)
	{
		// 오래된 것부터 지운다. 수색의 먼 쪽 끝이 지금 서 있는 자리보다 먼저 사라진다.
		SettledPrints.RemoveAt(0, 1, EAllowShrinking::No);
	}
	SettledPrints.Add({Location, YawDegrees, Kind});
	++SettledPrintRevision;
}

void UIGDustSubsystem::CollectSettledPrints(
	TArray<FIGDustPrint>& OutPrints) const
{
	OutPrints = SettledPrints;
}

void UIGDustSubsystem::ClearSettledPrints()
{
	if (!SettledPrints.IsEmpty())
	{
		SettledPrints.Reset();
		++SettledPrintRevision;
	}
}

int32 UIGDustSubsystem::GetLiveDisturbanceCount() const
{
	PruneExpired();
	return Disturbances.Num();
}

void UIGDustSubsystem::PruneExpired() const
{
	if (Disturbances.Num() == 0)
	{
		return;
	}
	const double Now = GetNow();
	Disturbances.RemoveAll([Now](const FIGDustDisturbance& Sample)
	{
		return Now - Sample.TimeSeconds >= DisturbanceLifetimeSeconds
			|| Sample.Strength <= 0.0f;
	});
}

double UIGDustSubsystem::GetNow() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}
