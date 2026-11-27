#include "UI/BlacklineMinigameSubsystem.h"
#include "Blackline.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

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

void UBlacklineMinigameSubsystem::StartCommon()
{
	bActive = true;
	LatchesOpen = 0;
	Lost = 0.f;
	StartTime = FPlatformTime::Seconds();
	LastInputTime = StartTime;
	if (const UGameInstance* GI = GetGameInstance())
	{
		if (UWorld* W = GI->GetWorld())
		{
			UGameplayStatics::SetGlobalTimeDilation(W, TimeDilation);
		}
	}
}

void UBlacklineMinigameSubsystem::Begin()
{
	if (bActive) { return; }
	Mode = EMinigameMode::Latches;
	StartCommon();
	NewZone();
}

void UBlacklineMinigameSubsystem::BeginTune()
{
	if (bActive) { return; }
	Mode = EMinigameMode::Tune;
	StartCommon();
	Target01 = FMath::FRandRange(0.15f, 0.85f);
	do { Dial01 = FMath::FRandRange(0.05f, 0.95f); } while (FMath::Abs(Dial01 - Target01) < 0.3f); // arranca lejos de la emisora
}

void UBlacklineMinigameSubsystem::BeginStruggle()
{
	if (bActive) { return; }
	Mode = EMinigameMode::Struggle;
	StartCommon();
	StrainPos01 = 0.5f;
	StrainProgress01 = 0.f;
	bStrike = false;
	StrainPhaseA = FMath::FRandRange(0.f, 6.28f);
	StrainPhaseB = FMath::FRandRange(0.f, 6.28f);
}

void UBlacklineMinigameSubsystem::UpdateInput(const APlayerController* PC)
{
	const double Now = FPlatformTime::Seconds();
	const float Dt = static_cast<float>(FMath::Min(Now - LastInputTime, 0.1));
	LastInputTime = Now;
	if (!bActive || Mode == EMinigameMode::Latches || !PC) { return; }
	if (Mode == EMinigameMode::Struggle)
	{
		const float T = static_cast<float>(Now - StartTime);
		float Pull = 0.55f * FMath::Sin(T * 2.3f + StrainPhaseA) + 0.4f * FMath::Sin(T * 4.1f + StrainPhaseB); // el tiron
		float Counter = 0.f;
		if (PC->IsInputKeyDown(EKeys::Left) || PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Gamepad_DPad_Left)) { Counter -= 1.f; }
		if (PC->IsInputKeyDown(EKeys::Right) || PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Gamepad_DPad_Right)) { Counter += 1.f; }
		Counter += PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
		StrainPos01 = FMath::Clamp(StrainPos01 + (Pull * 0.5f + FMath::Clamp(Counter, -1.f, 1.f) * 0.6f) * Dt, 0.f, 1.f);
		if (!bStrike)
		{
			const bool bIn = FMath::Abs(StrainPos01 - 0.5f) <= GetStrainBandHalf01();
			StrainProgress01 = FMath::Clamp(StrainProgress01 + (bIn ? 1.f : -0.6f) * Dt / 2.2f, 0.f, 1.f);
			if (StrainProgress01 >= 1.f)
			{
				bStrike = true; // golpe de remate
				StrikeEnd = Now + 1.4;
			}
		}
		else if (Now > StrikeEnd)
		{
			bStrike = false; // se paso la ventana: vuelve a forcejear
			StrainProgress01 = 0.5f;
		}
		return;
	}
	if (Mode != EMinigameMode::Tune) { return; }
	float Dir = 0.f;
	if (PC->IsInputKeyDown(EKeys::Left) || PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Gamepad_DPad_Left)) { Dir -= 1.f; }
	if (PC->IsInputKeyDown(EKeys::Right) || PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Gamepad_DPad_Right)) { Dir += 1.f; }
	Dir += PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
	Dial01 = FMath::Clamp(Dial01 + FMath::Clamp(Dir, -1.f, 1.f) * 0.45f * Dt, 0.f, 1.f); // cruza el dial en ~2,2 s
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
	if (Mode == EMinigameMode::Struggle)
	{
		if (bStrike)
		{
			Finish(true);
		}
		else
		{
			Lost += MissPenaltySeconds;
			LastMissTime = FPlatformTime::Seconds();
			CheckTimeout();
		}
		return;
	}
	if (Mode == EMinigameMode::Tune)
	{
		if (FMath::Abs(Dial01 - Target01) <= TuneTol01)
		{
			Finish(true);
		}
		else
		{
			Lost += MissPenaltySeconds;
			LastMissTime = FPlatformTime::Seconds();
			CheckTimeout();
		}
		return;
	}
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
	UE_LOG(LogBlackline, Log, TEXT("Minijuego %s: %s"), Mode == EMinigameMode::Tune ? TEXT("sintonia") : Mode == EMinigameMode::Struggle ? TEXT("forcejeo") : TEXT("pestillos"), bSuccess ? TEXT("exito") : TEXT("fallo"));
	OnFinished.Broadcast(bSuccess);
}
