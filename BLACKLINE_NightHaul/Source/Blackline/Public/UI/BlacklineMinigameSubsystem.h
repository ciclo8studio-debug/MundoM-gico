// Blackline: Night Haul - minijuego corto "Tres Pestillos al Limite" (abrir la jaula de Pancito).
// Sin Tick: el marcador se calcula con el reloj real al pintar (lo dibuja BlacklineMinimapWidget).
// Mientras dura, el mundo va a camara lenta (Time Dilation) para mantener la urgencia.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BlacklineMinigameSubsystem.generated.h"

UENUM(BlueprintType)
enum class EMinigameMode : uint8 { Latches, Tune };

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMinigameFinished, bool, bSuccess);

UCLASS()
class BLACKLINE_API UBlacklineMinigameSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	/** Empieza los 3 pestillos. Un pestillo = detener el marcador dentro de la zona verde. */
	UFUNCTION(BlueprintCallable, Category = "Minigame")
	void Begin();

	/** "Sintonia y Corte": alinea el dial con la emisora (flechas / A D / cruceta) y corta con ENTER antes de que suba la interferencia. */
	UFUNCTION(BlueprintCallable, Category = "Minigame")
	void BeginTune();

	/** Mueve el dial segun las teclas (lo llama el widget al pintar, con el reloj real). */
	void UpdateInput(const class APlayerController* PC);

	EMinigameMode GetMode() const { return Mode; }
	float GetDial01() const { return Dial01; }
	float GetTarget01() const { return Target01; }
	float GetTuneTolerance01() const { return TuneTol01; }
	float GetInterference01() const { return 1.f - GetSecondsLeft() / FMath::Max(0.1f, DurationSeconds); }

	/** Boton de accion (ENTER / Espacio / A). */
	UFUNCTION(BlueprintCallable, Category = "Minigame")
	void Press();

	UFUNCTION(BlueprintPure, Category = "Minigame")
	bool IsActive() const { return bActive; }

	/** Cierra por tiempo si ya se acabo (se llama al pintar). */
	void CheckTimeout();

	/** Posicion del marcador [0,1] ahora mismo (ida y vuelta, mas rapido en cada pestillo). */
	float GetMarker01() const;
	float GetZoneCenter01() const { return ZoneCenter01; }
	float GetZoneHalfWidth01() const { return ZoneHalf01; }
	int32 GetLatchesOpen() const { return LatchesOpen; }
	float GetSecondsLeft() const;
	bool WasLastMiss() const { return FPlatformTime::Seconds() - LastMissTime < 0.4; }

	/** Duracion total (s, reloj real) y camara lenta. Ajustables. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minigame", meta = (ClampMin = "2"))
	float DurationSeconds = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minigame", meta = (ClampMin = "0.05", ClampMax = "1"))
	float TimeDilation = 0.3f;

	/** Cada fallo resta estos segundos. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minigame", meta = (ClampMin = "0"))
	float MissPenaltySeconds = 1.f;

	UPROPERTY(BlueprintAssignable, Category = "Minigame")
	FOnMinigameFinished OnFinished;

private:
	void NewZone();
	void StartCommon();
	void Finish(bool bSuccess);

	bool bActive = false;
	EMinigameMode Mode = EMinigameMode::Latches;
	float Dial01 = 0.5f;
	float Target01 = 0.5f;
	float TuneTol01 = 0.05f;
	double LastInputTime = 0.0;
	int32 LatchesOpen = 0;
	double StartTime = 0.0;
	double CycleStart = 0.0;
	double LastMissTime = -100.0;
	float Lost = 0.f;
	float ZoneCenter01 = 0.5f;
	float ZoneHalf01 = 0.1f;
};
