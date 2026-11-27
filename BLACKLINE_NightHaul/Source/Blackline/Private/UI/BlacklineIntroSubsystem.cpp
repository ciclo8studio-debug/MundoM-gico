#include "UI/BlacklineIntroSubsystem.h"
#include "Blackline.h"
#include "Contracts/BlacklineContractSubsystem.h"
#include "FileMediaSource.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "MediaPlayer.h"
#include "MediaSoundComponent.h"
#include "MediaTexture.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

bool UBlacklineIntroSubsystem::TryStart(APlayerController* PC, bool bForce)
{
	if (bPlaying || MenuState != 0)
	{
		return true;
	}
	const UBlacklineContractSettings* Settings = GetDefault<UBlacklineContractSettings>();
	if (!PC || (!bForce && bSeen))
	{
		return false;
	}
	const bool bVideoOn = bForce || (Settings->bEnableIntro && !FParse::Param(FCommandLine::Get(), TEXT("nointro")));
	const bool bMenuOn = Settings->bEnableStartScreen && !FParse::Param(FCommandLine::Get(), TEXT("nomenu"));
	bMenuAfterVideo = bMenuOn;
	Controller = PC;

	if (bVideoOn && StartVideo(PC))
	{
		bSeen = true;
		return true;
	}
	if (bMenuOn)
	{
		bSeen = true;
		OpenMenu(PC);
		return true;
	}
	return false;
}

bool UBlacklineIntroSubsystem::StartVideo(APlayerController* PC)
{
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Movies/apertura.mp4"));
	if (!IFileManager::Get().FileExists(*Path))
	{
		UE_LOG(LogBlackline, Warning, TEXT("Apertura: no existe %s; se omite."), *Path);
		return false;
	}

	Player = NewObject<UMediaPlayer>(this);
	Player->SetLooping(false);
	Source = NewObject<UFileMediaSource>(this);
	Source->SetFilePath(Path);
	Texture = NewObject<UMediaTexture>(this);
	Texture->AutoClear = true;
	Texture->SetMediaPlayer(Player);
	Texture->UpdateResource();

	Sound = NewObject<UMediaSoundComponent>(PC);
	Sound->bIsUISound = true; // sigue sonando con el juego en pausa
	Sound->SetTickableWhenPaused(true); // toma las muestras de audio del video en su Tick: en pausa no corria y el video quedaba mudo
	Sound->SetMediaPlayer(Player);
	Sound->RegisterComponent();
	Sound->Activate(true);

	Player->OnEndReached.AddDynamic(this, &UBlacklineIntroSubsystem::HandleEnd);
	Player->OnMediaOpenFailed.AddDynamic(this, &UBlacklineIntroSubsystem::HandleFailed);

	Brush = FSlateBrush();
	Brush.SetResourceObject(Texture);
	Brush.ImageSize = FVector2D(1280.0, 720.0);

	if (!Player->OpenSource(Source))
	{
		UE_LOG(LogBlackline, Warning, TEXT("Apertura: no se pudo abrir %s; se omite."), *Path);
		CleanupVideo();
		return false;
	}

	bPlaying = true;
	StartTime = FPlatformTime::Seconds();
	UGameplayStatics::SetGamePaused(PC, true); // el plazo y el trafico no corren detras del video
	UE_LOG(LogBlackline, Log, TEXT("Apertura: reproduciendo %s"), *Path);
	return true;
}

void UBlacklineIntroSubsystem::Skip()
{
	if (bPlaying)
	{
		UE_LOG(LogBlackline, Log, TEXT("Apertura: saltada."));
		Finish();
	}
}

void UBlacklineIntroSubsystem::CheckTimeout()
{
	// El video dura ~17 s: si pasan 45 s algo fallo (decodificador, archivo corrupto).
	if (bPlaying && FPlatformTime::Seconds() - StartTime > 45.0)
	{
		UE_LOG(LogBlackline, Warning, TEXT("Apertura: tiempo agotado; se omite."));
		Finish();
	}
}

void UBlacklineIntroSubsystem::HandleEnd()
{
	Finish();
}

void UBlacklineIntroSubsystem::HandleFailed(FString FailedUrl)
{
	UE_LOG(LogBlackline, Warning, TEXT("Apertura: fallo el reproductor (%s); se omite."), *FailedUrl);
	Finish();
}

void UBlacklineIntroSubsystem::CleanupVideo()
{
	if (Player)
	{
		Player->OnEndReached.RemoveDynamic(this, &UBlacklineIntroSubsystem::HandleEnd);
		Player->OnMediaOpenFailed.RemoveDynamic(this, &UBlacklineIntroSubsystem::HandleFailed);
		Player->Close();
	}
	if (Sound)
	{
		Sound->Deactivate();
		Sound->DestroyComponent();
		Sound = nullptr;
	}
}

void UBlacklineIntroSubsystem::Finish()
{
	const bool bWasPlaying = bPlaying;
	bPlaying = false;
	CleanupVideo();
	if (!bWasPlaying)
	{
		return;
	}
	APlayerController* PC = Controller.Get();
	if (bMenuAfterVideo && PC)
	{
		OpenMenu(PC); // el juego sigue en pausa hasta elegir NUEVA PARTIDA
	}
	else if (PC)
	{
		UGameplayStatics::SetGamePaused(PC, false);
	}
}

void UBlacklineIntroSubsystem::OpenMenu(APlayerController* PC)
{
	MenuState = 1;
	MenuIndex = 0;
	UGameplayStatics::SetGamePaused(PC, true);
	if (!Backdrop)
	{
		const FString Img = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Movies/fondo_inicio.png"));
		if (IFileManager::Get().FileExists(*Img))
		{
			Backdrop = FImageUtils::ImportFileAsTexture2D(Img);
			if (Backdrop)
			{
				BackdropBrush = FSlateBrush();
				BackdropBrush.SetResourceObject(Backdrop);
				BackdropBrush.ImageSize = FVector2D(Backdrop->GetSizeX(), Backdrop->GetSizeY());
			}
		}
	}
	UE_LOG(LogBlackline, Log, TEXT("Pantalla de inicio abierta."));
}

void UBlacklineIntroSubsystem::CloseMenu()
{
	MenuState = 0;
	if (APlayerController* PC = Controller.Get())
	{
		UGameplayStatics::SetGamePaused(PC, false);
	}
}

void UBlacklineIntroSubsystem::MenuMove(int32 Delta)
{
	if (MenuState == 1)
	{
		MenuIndex = (MenuIndex + Delta + 4) % 4;
	}
}

void UBlacklineIntroSubsystem::MenuSelect()
{
	if (MenuState == 2)
	{
		MenuState = 1;
		return;
	}
	if (MenuState != 1)
	{
		return;
	}
	switch (MenuIndex)
	{
	case 0: CloseMenu(); break;
	case 1: // VER APERTURA: reproduce el video y vuelve a la pantalla de inicio
	{
		APlayerController* PC = Controller.Get();
		MenuState = 0;
		bMenuAfterVideo = true;
		if (!PC || !StartVideo(PC))
		{
			MenuState = 1; // sin video disponible: se queda en el menu
		}
		break;
	}
	case 2: MenuState = 2; break;
	default:
		UKismetSystemLibrary::QuitGame(this, Controller.Get(), EQuitPreference::Quit, false);
		break;
	}
}

void UBlacklineIntroSubsystem::MenuBack()
{
	if (MenuState == 2)
	{
		MenuState = 1;
	}
}
