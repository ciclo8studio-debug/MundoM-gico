// Blackline: Night Haul - cinematica de apertura (video mp4 en Content/Movies/apertura.mp4).
// Se reproduce al iniciar una campaña nueva; ENTER / Esc / Espacio la saltan. Si el archivo no existe o el
// reproductor falla (p. ej. iGPU sin decodificador H.264), se salta sola y el juego sigue. Sin Tick.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Styling/SlateBrush.h"
#include "BlacklineIntroSubsystem.generated.h"

class UMediaPlayer;
class UFileMediaSource;
class UMediaTexture;
class UMediaSoundComponent;
class APlayerController;

UCLASS()
class BLACKLINE_API UBlacklineIntroSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Empieza la apertura (video) y, despues, la pantalla de inicio. bForce fuerza el video aunque ya se haya visto.
	 *  Devuelve true si quedo algo en pantalla (video o menu). */
	bool TryStart(APlayerController* PC, bool bForce);

	bool IsPlaying() const { return bPlaying; }

	/** Termina el video (saltar); si hay pantalla de inicio, pasa a ella. */
	void Skip();

	// ---- Pantalla de inicio ----
	bool IsMenuOpen() const { return MenuState != 0; }
	bool IsControlsOpen() const { return MenuState == 2; }
	int32 GetMenuIndex() const { return MenuIndex; }
	void MenuMove(int32 Delta);
	void MenuSelect();
	void MenuBack();
	/** Imagen de fondo de la pantalla de inicio (nullptr si no se pudo cargar). */
	const FSlateBrush* GetBackdropBrush() const { return Backdrop ? &BackdropBrush : nullptr; }

	/** Seguro: si lleva demasiado tiempo sin terminar, la corta. */
	void CheckTimeout();

	const FSlateBrush* GetBrush() const { return &Brush; }

	/** Nueva partida: la apertura vuelve a poder verse si el ajuste lo pide. */
	void ResetSeen() { bSeen = false; }

private:
	UFUNCTION()
	void HandleEnd();

	UFUNCTION()
	void HandleFailed(FString FailedUrl);

	bool StartVideo(APlayerController* PC);
	void CleanupVideo();
	void Finish();
	void OpenMenu(APlayerController* PC);
	void CloseMenu();

	UPROPERTY(Transient)
	TObjectPtr<UMediaPlayer> Player;

	UPROPERTY(Transient)
	TObjectPtr<UFileMediaSource> Source;

	UPROPERTY(Transient)
	TObjectPtr<UMediaTexture> Texture;

	UPROPERTY(Transient)
	TObjectPtr<UMediaSoundComponent> Sound;

	UPROPERTY(Transient)
	TObjectPtr<class UTexture2D> Backdrop;

	FSlateBrush BackdropBrush;
	int32 MenuState = 0; // 0 = cerrado, 1 = principal, 2 = controles
	int32 MenuIndex = 0;
	bool bMenuAfterVideo = false;

	TWeakObjectPtr<APlayerController> Controller;
	FSlateBrush Brush;
	bool bPlaying = false;
	bool bSeen = false;
	double StartTime = 0.0;
};
