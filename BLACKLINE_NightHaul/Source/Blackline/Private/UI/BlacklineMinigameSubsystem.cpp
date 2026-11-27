#include "UI/BlacklineMinigameSubsystem.h"
#include "Blackline.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"

void UBlacklineMinigameSubsystem::Deinitialize()
{
	if (bActive)
	{
		bActive = false;
		if (const UGameInstance* GI = GetGameInstance())
		{
			if (UWorld* W = GI->GetWorld())
			{
				UGameplayStatics::SetGlobalTimeDilation(W, 1.f);
			}
		}
	}
	Super::Deinitialize();
}

void UBlacklineMinigameSubsystem::Begin()
{
	if (bActive) { return; }
	bActive = true;
	LatchesOpen = 0;
	Lost = 0.f;
	StartTime = FPlatformTime::Seconds();
	NewZone();
	if (const UGameInstance* GI = GetGameInstance())
	{
		if (UWorld* W = GI->GetWorld())
		{
			UGameplayStatics::SetGlobalTimeDilation(W, TimeDilation);
		}
	}
}

void UBlacklineMinigameSubsystem::NewZone()
{
	ZoneHalf01 = FMath::Max(0.05f, 0.11f - 0.02f * LatchesOpen); // cada pestillo, zona mas chica
	ZoneCenter01 = FMath::FRandRange(0.15f, 0.85f);
	CycleStart = FPlatformTime::Seconds();
}

float UBlacklineMinigameSubsystem::GetMarker01() const
{
	const double Period = 1.3 - 0.2 * LatchesOpen; // s por ida y vuelta
	const double T = FMath::Fmod(FPlatformTime::Seconds() - CycleStart, Period) / Period;
	return static_cast<float>(T < 0.5 ? T * 2.0 : (1.0 - T) * 2.0);
}

float UBlacklineMinigameSubsystem::GetSecondsLeft() const
{
	return FMath::Max(0.f, DurationSeconds - Lost - static_cast<float>(FPlatformTime::Seconds() - StartTime));
}

void UBlacklineMinigameSubsystem::Press()
{
	if (!bActive) { return; }
	if (FMath::Abs(GetMarker01() - ZoneCenter01) <= ZoneHalf01)
	{
		if (++LatchesOpen >= 3)
		{
			Finish(true);
			return;
		}
		NewZone();
	}
	else
	{
		Lost += MissPenaltySeconds;
		LastMissTime = FPlatformTime::Seconds();
		CheckTimeout();
	}
}

void UBlacklineMinigameSubsystem::CheckTimeout()
{
	if (bActive && GetSecondsLeft() <= 0.f)
	{
		Finish(false);
	}
}

void UBlacklineMinigameSubsystem::Finish(bool bSuccess)
{
	bActive = false;
	if (const UGameInstance* GI = GetGameInstance())
	{
		if (UWorld* W = GI->GetWorld())
		{
			UGameplayStatics::SetGlobalTimeDilation(W, 1.f);
		}
	}
	UE_LOG(LogBlackline, Log, TEXT("Minijuego pestillos: %s (%d/3)"), bSuccess ? TEXT("exito") : TEXT("fallo"), LatchesOpen);
	OnFinished.Broadcast(bSuccess);
}
