#include "Entity/IGNoiseSubsystem.h"

#include "Engine/World.h"

FIGNoiseEvent UIGNoiseSubsystem::ReportNoise(
	const FVector& Location,
	const float Loudness,
	AActor* Instigator)
{
	FIGNoiseEvent Event;
	Event.Location = Location;
	Event.Instigator = Instigator;

	const UWorld* World = GetWorld();
	// 게임 시간이다. 실시간으로 찍으면 일시정지 메뉴를 8초 열었다 닫는 것만으로
	// 추격이 끝나고 10초 반응 기억이 지워졌다 — 위층 사람의 Tick은 멈춰 있는데 시계만 흘렀다.
	Event.TimeSeconds = World ? World->GetTimeSeconds() : 0.0;

	// 숨은 자리 안에서 낸 소리는 문짝과 이불에 먹혀 덜 나간다.
	const float Effective =
		FMath::Clamp(Loudness * GetInstigatorMuffle(Instigator), 0.0f, 1.0f)
		- GetMaskingAt(Location);
	if (Effective <= 0.0f)
	{
		// 험이나 위층 사람 자신의 노크에 묻혔다. 건물 입장에서는 아무 소리도 나지 않았다.
		return Event;
	}

	Event.Loudness = Effective;
	Event.Radius = Effective * CarryPerLoudness;
	// §5.6: 새어 나온 소리만 위층 사람이 기억한다. 험에 묻힌 소리는 없던 일이니 구역도 데우지 않는다.
	// 그래서 냉장고 옆에 숨는 게 한 번만이 아니라 밤 내내 안전하다.
	AccumulateHeat(Location, Effective);
	OnNoiseReported.Broadcast(Event);
	return Event;
}

void UIGNoiseSubsystem::SetInstigatorMuffle(const AActor* Instigator, const float Scale)
{
	if (!Instigator || Scale >= 1.0f)
	{
		if (!Instigator || MuffledInstigator.Get() == Instigator)
		{
			MuffledInstigator.Reset();
			InstigatorMuffleScale = 1.0f;
		}
		return;
	}
	MuffledInstigator = Instigator;
	InstigatorMuffleScale = FMath::Clamp(Scale, 0.0f, 1.0f);
}

float UIGNoiseSubsystem::GetInstigatorMuffle(const AActor* Instigator) const
{
	return Instigator && MuffledInstigator.Get() == Instigator
		? InstigatorMuffleScale
		: 1.0f;
}

FIGNoiseEvent UIGNoiseSubsystem::ReportNoiseUnmasked(
	const FVector& Location,
	const float Loudness,
	AActor* Instigator)
{
	FIGNoiseEvent Event;
	Event.Location = Location;
	Event.Instigator = Instigator;
	const UWorld* World = GetWorld();
	Event.TimeSeconds = World ? World->GetTimeSeconds() : 0.0;

	const float Clamped = FMath::Clamp(Loudness, 0.0f, 1.0f);
	if (Clamped <= 0.0f)
	{
		return Event;
	}
	Event.Loudness = Clamped;
	Event.Radius = Clamped * CarryPerLoudness;
	// 열지도는 건드리지 않는다. 건물이 무너뜨린 것은 유담이 자주 소리 내는
	// 자리가 아니다.
	OnNoiseReported.Broadcast(Event);
	return Event;
}

void UIGNoiseSubsystem::BroadcastPresentationCue(
	const FVector& Location,
	const float Loudness,
	AActor* Instigator)
{
	const float Clamped = FMath::Clamp(Loudness, 0.0f, 1.0f);
	if (Clamped <= 0.0f)
	{
		return;
	}
	// 소음 버스와 같은 모양이라 파문과 진동이 받는 쪽 코드를 그대로 쓴다. 다만
	// 위층 사람의 귀, 녹음, 히트맵으로 가는 길은 없다.
	FIGNoiseEvent Event;
	Event.Location = Location;
	Event.Loudness = Clamped;
	Event.Radius = Clamped * CarryPerLoudness;
	Event.Instigator = Instigator;
	const UWorld* World = GetWorld();
	Event.TimeSeconds = World ? World->GetTimeSeconds() : 0.0;
	OnPresentationCue.Broadcast(Event);
}

FIntVector UIGNoiseSubsystem::ToHeatZoneKey(const FVector& Location)
{
	return FIntVector(
		FMath::FloorToInt(Location.X / HeatZoneSize),
		FMath::FloorToInt(Location.Y / HeatZoneSize),
		FMath::FloorToInt(Location.Z / HeatZoneSize));
}

FVector UIGNoiseSubsystem::FromHeatZoneKey(const FIntVector& Key)
{
	return FVector(
		(static_cast<float>(Key.X) + 0.5f) * HeatZoneSize,
		(static_cast<float>(Key.Y) + 0.5f) * HeatZoneSize,
		(static_cast<float>(Key.Z) + 0.5f) * HeatZoneSize);
}

void UIGNoiseSubsystem::AccumulateHeat(
	const FVector& Location,
	const float Loudness)
{
	if (Loudness <= 0.0f)
	{
		return;
	}
	const FIntVector Key = ToHeatZoneKey(Location);
	for (FIGHeatZone& Zone : HeatZones)
	{
		if (Zone.Key == Key)
		{
			Zone.Heat = FMath::Min(Zone.Heat + Loudness, HeatSaturation);
			return;
		}
	}
	FIGHeatZone& Added = HeatZones.AddDefaulted_GetRef();
	Added.Key = Key;
	Added.Heat = FMath::Min(Loudness, HeatSaturation);
	Added.Serial = NextHeatSerial++;
}

float UIGNoiseSubsystem::GetHeatAt(const FVector& Location) const
{
	const FIntVector Key = ToHeatZoneKey(Location);
	for (const FIGHeatZone& Zone : HeatZones)
	{
		if (Zone.Key == Key)
		{
			return FMath::Clamp(Zone.Heat / HeatSaturation, 0.0f, 1.0f);
		}
	}
	return 0.0f;
}

bool UIGNoiseSubsystem::GetHottestZone(
	FVector& OutCenter,
	float& OutHeat) const
{
	const FIGHeatZone* Best = nullptr;
	for (const FIGHeatZone& Zone : HeatZones)
	{
		if (Zone.Heat <= 0.0f)
		{
			continue;
		}
		// 초과일 때만 바꾼다. 같으면 먼저 달아오른 구역이 남는다. 같은 플레이를 두 번 하면 매복도 같아야 한다.
		if (!Best || Zone.Heat > Best->Heat)
		{
			Best = &Zone;
		}
	}
	if (!Best)
	{
		return false;
	}
	OutCenter = FromHeatZoneKey(Best->Key);
	OutHeat = FMath::Clamp(Best->Heat / HeatSaturation, 0.0f, 1.0f);
	return true;
}

void UIGNoiseSubsystem::DecayHeatmapForNewNight()
{
	for (FIGHeatZone& Zone : HeatZones)
	{
		Zone.Heat *= HeatNightDecay;
	}
	// 걸음 한 번의 10분의 1도 안 되는 값은 습관이 아니라 통계의 잡음이다. 버리지 않으면 4일 밤 동안 배열이 계속 커진다.
	HeatZones.RemoveAll([](const FIGHeatZone& Zone)
	{
		return Zone.Heat < 0.015f;
	});
}

void UIGNoiseSubsystem::ResetHeatmap()
{
	HeatZones.Reset();
	NextHeatSerial = 1;
}

int32 UIGNoiseSubsystem::RegisterHumSource(
	const FVector& Location,
	const float Radius,
	const float Masking)
{
	FIGHumSource Source;
	Source.Handle = NextHumHandle++;
	Source.Location = Location;
	Source.Radius = FMath::Max(Radius, 0.0f);
	Source.Masking = FMath::Clamp(Masking, 0.0f, 1.0f);
	HumSources.Add(Source);
	return Source.Handle;
}

void UIGNoiseSubsystem::UnregisterHumSource(const int32 Handle)
{
	HumSources.RemoveAll([Handle](const FIGHumSource& Source)
	{
		return Source.Handle == Handle;
	});
}

void UIGNoiseSubsystem::SetGlobalMasking(const float Masking)
{
	GlobalMasking = FMath::Clamp(Masking, 0.0f, 1.0f);
}

float UIGNoiseSubsystem::GetMaskingAt(const FVector& Location) const
{
	// 험은 겹치지 않는다. 기계 두 대 사이에 서 있어도 센 쪽 하나만 있을 때와 똑같이 가려진다.
	// 전역 구간은 그 위에 겹친다. 냉장고 옆에서 위층 사람의 박자에 맞춰 움직이는 게 실제로 가장 안전하다.
	float BestHum = 0.0f;
	for (const FIGHumSource& Source : HumSources)
	{
		if (Source.Radius <= 0.0f)
		{
			continue;
		}
		const float Distance = FVector::Dist(Location, Source.Location);
		if (Distance >= Source.Radius)
		{
			continue;
		}
		// 기계 바로 옆에서는 완전히 가려지고, 가장자리에서 0이 될 때까지 선형으로 줄어든다.
		const float Falloff = 1.0f - Distance / Source.Radius;
		BestHum = FMath::Max(BestHum, Source.Masking * Falloff);
	}
	return FMath::Clamp(BestHum + GlobalMasking, 0.0f, 1.0f);
}
