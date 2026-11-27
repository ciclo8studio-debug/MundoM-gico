// Blackline: Night Haul - subsistema de contratos (tablet de la cabina).
// Carga DT_BlacklineContracts, guarda el contrato activo y lo propaga al furgon y a los retenes.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/DeveloperSettings.h"
#include "Core/BlacklineContractTypes.h"
#include "Core/BlacklineRadioTypes.h"
#include "BlacklineContractSubsystem.generated.h"

class UDataTable;

/** Ajustes de proyecto (Project Settings > Game > Blackline Contracts). */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Blackline Contracts"))
class BLACKLINE_API UBlacklineContractSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UBlacklineContractSettings();

	/** DataTable con filas FBlacklineContractRow. */
	UPROPERTY(Config, EditAnywhere, Category = "Contracts", meta = (AllowedClasses = "/Script/Engine.DataTable"))
	TSoftObjectPtr<UDataTable> ContractTable;

	// ---- Interruptores de las reglas dinamicas (modalidad circuito) ----
	/** Bajo la velocidad minima del encargo el plazo corre mas rapido. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	bool bEnableMinSpeedRule = true;

	/** Cada choque fuerte resta segundos al plazo. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	bool bEnableCollisionTimePenalty = true;

	/** El encargo puede fijar su propia velocidad de parada al entregar. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	bool bEnableContractStopRule = true;

	/** Radio de La Cofradia: subtitulo corto en el HUD. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	bool bEnableRadio = true;

	/** Flecha hacia la entrega y aviso de giro en U en el HUD. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	bool bEnableDirectionArrow = true;

	/** Cada encargo puede pedir su vehiculo (furgon, buggy, moto, camion, camioneta). Los demas conservan el que se lleva. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	bool bEnableContractVehicle = true;

	/** Encargo -> vehiculo. Por defecto: motos en C06-C07, camiones en C11-C12 y camionetas en C16-C17 (los 5 de la campana siguen en furgon). */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	TMap<FName, FName> ContractVehicles;

	/** Ambiente cinematografico: tono frio azul-verdoso, vineta, grano y brillo suave (un volumen de postproceso, barato). -nolook lo apaga para comparar. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	bool bEnableCinematicLook = true;

	/** Fuerza del ambiente [0,1]: 0 = sin cambios, 1 = el del video de apertura. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules", meta = (ClampMin = "0", ClampMax = "1"))
	float LookStrength = 0.8f;

	/** Pantalla de inicio (NUEVA PARTIDA / CONTROLES / SALIR) despues de la apertura. -nomenu la omite. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	bool bEnableStartScreen = true;

	/** Cinematica de apertura (Content/Movies/apertura.mp4) al iniciar una campana nueva. ENTER la salta. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	bool bEnableIntro = true;

	/** Dial de emisoras chilenas (tecla T). Solo nombres como etiqueta: no se emite ni imita programacion real. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	bool bEnableRadioDial = true;

	/** Decisiones morales y los 4 finales (Ruta Libre, Lobo Solitario, Pacto Amargo, Linea Cortada). Apagado = finales anteriores. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	bool bEnableDecisions = true;

	/** Minijuego de los 3 pestillos (jaula de Pancito) antes del final de entregar la carga. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	bool bEnableMinigames = true;

	/** Minijuego en el circulo de entrega de ciertos encargos (la casa de la mision): "pestillos", "sintonia" o "forcejeo". Se juega al entregar. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	TMap<FName, FName> ContractMinigames;

	/** Forcejeo al ser arrestado. Apagado: los minijuegos solo salen en gasolineras y circulos de mision. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	bool bArrestStruggle = false;

	/** Campaña completa: los 25 encargos en orden (C01..C25). Apagado = campaña corta de 5 (un encargo por arco), la de la demo. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	bool bEnableFullCampaign = false;

	UPROPERTY(Config, EditAnywhere, Category = "Rules")
	TArray<FString> RadioStations;

	/** Tabla opcional de textos de radio (FBlacklineRadioRow). Vacia = textos por defecto. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules", meta = (AllowedClasses = "/Script/Engine.DataTable"))
	TSoftObjectPtr<UDataTable> RadioTable;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnContractStarted, FName, ContractID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnContractFinished, FName, ContractID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDogWellbeingChanged, float, Wellbeing01);

UCLASS()
class BLACKLINE_API UBlacklineContractSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Todos los contratos (ordenados por ContractID). */
	UFUNCTION(BlueprintCallable, Category = "Contracts")
	TArray<FBlacklineContractRow> GetAllContracts() const;

	/** Contratos de un arco (1-5), para la pantalla del broker. */
	UFUNCTION(BlueprintCallable, Category = "Contracts")
	TArray<FBlacklineContractRow> GetContractsByArc(int32 Arc) const;

	UFUNCTION(BlueprintCallable, Category = "Contracts")
	bool GetContract(FName ContractID, FBlacklineContractRow& OutRow) const;

	/** Activa el contrato: carga la carga del furgon y exige el documento en todos los retenes del mundo. */
	UFUNCTION(BlueprintCallable, Category = "Contracts")
	bool StartContract(FName ContractID);

	/** Cierra el contrato activo; bSuccess=false si la carga fue destruida o fallo la entrega. */
	UFUNCTION(BlueprintCallable, Category = "Contracts")
	void FinishContract(bool bSuccess);

	UFUNCTION(BlueprintPure, Category = "Contracts")
	bool HasActiveContract() const { return !ActiveContractId.IsNone(); }

	UFUNCTION(BlueprintPure, Category = "Contracts")
	FName GetActiveContractId() const { return ActiveContractId; }

	/** Creditos acumulados por contratos completados. */
	UFUNCTION(BlueprintPure, Category = "Contracts")
	int32 GetCredits() const { return Credits; }

	// ---- Campaña lineal del slice: un contrato por arco, en orden ----
	/** Orden de los contratos de la campaña. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Contracts|Campaign")
	TArray<FName> CampaignOrder;

	/** Contrato actual de la campaña (NAME_None si ya termino). */
	UFUNCTION(BlueprintPure, Category = "Contracts|Campaign")
	FName GetCampaignContract() const;

	UFUNCTION(BlueprintPure, Category = "Contracts|Campaign")
	int32 GetCampaignIndex() const { return CampaignIndex; }

	/** True si el contrato actual es el ultimo de la campaña (ahi va el final). */
	UFUNCTION(BlueprintPure, Category = "Contracts|Campaign")
	bool IsLastCampaignContract() const { return CampaignIndex + 1 >= CampaignOrder.Num(); }

	/** Pasa al contrato siguiente. Devuelve false si no queda ninguno. */
	UFUNCTION(BlueprintCallable, Category = "Contracts|Campaign")
	bool AdvanceCampaign();

	/** Nueva partida: vuelve al primer contrato, sin viaticos y con la paciencia inicial. */
	UFUNCTION(BlueprintCallable, Category = "Contracts|Campaign")
	void ResetCampaign();

	/** Mueve el contrato de la campaña (-1 anterior, +1 siguiente). Devuelve false si no hay a donde ir. */
	UFUNCTION(BlueprintCallable, Category = "Contracts|Campaign")
	bool ShiftCampaign(int32 Delta);

	/** Zona del mapa de cada arco: 1 y 2 Centro, 3 Norte, 4 Sur, 5 Cordillera. */
	UFUNCTION(BlueprintPure, Category = "Contracts|Campaign")
	static int32 ZoneForArc(int32 Arc);

	/** Suma o resta viaticos (no baja de 0). */
	UFUNCTION(BlueprintCallable, Category = "Contracts")
	void AddCredits(int32 Delta);

	// ---- Pancito (el perro de Enzo): lo que esta en juego ----
	/** Bienestar de Pancito [0,1]. Sube con entregas a tiempo; baja con atrasos y cargas perdidas. A 0 es el final malo. */
	UFUNCTION(BlueprintPure, Category = "Contracts|Cofradia")
	float GetDogWellbeing01() const { return DogWellbeing01; }

	UFUNCTION(BlueprintCallable, Category = "Contracts|Cofradia")
	void AddDogWellbeing(float Delta01);

	/** Plazo del encargo activo (segundos). Al vencer, Pancito pierde LatePenalty. */
	UFUNCTION(BlueprintCallable, Category = "Contracts|Cofradia")
	void StartDeadline(float Seconds);

	/** Segundos que quedan (negativo si va atrasado; 0 si no hay plazo). */
	UFUNCTION(BlueprintPure, Category = "Contracts|Cofradia")
	float GetDeadlineRemainingSeconds() const;

	UFUNCTION(BlueprintPure, Category = "Contracts|Cofradia")
	bool HasDeadline() const { return bHasDeadline; }

	UFUNCTION(BlueprintPure, Category = "Contracts|Cofradia")
	bool IsContractLate() const { return bHasDeadline && GetDeadlineRemainingSeconds() < 0.f; }

	/** Resta segundos al plazo (regla de choque / velocidad minima). */
	UFUNCTION(BlueprintCallable, Category = "Contracts|Rules")
	void SubtractDeadlineSeconds(float Seconds);

	/** Choque fuerte: resta CollisionTimePenaltySec del encargo activo. Devuelve los segundos restados (0 si no aplica o en enfriamiento). */
	UFUNCTION(BlueprintCallable, Category = "Contracts|Rules")
	float ApplyCollisionPenalty();

	/** La zona de entrega avisa si el furgon esta dentro (ahi no corre la regla de velocidad minima). */
	UFUNCTION(BlueprintCallable, Category = "Contracts|Rules")
	void SetInDeliveryZone(bool bInZone) { bInDeliveryZone = bInZone; }

	// ---- Radio de La Cofradia (subtitulo de 1 linea; sin Tick) ----
	/** Voz del encargo activo segun su arco. */
	UFUNCTION(BlueprintPure, Category = "Contracts|Radio")
	EBlacklineRadioVoice GetActiveVoice() const;

	/** Dice una linea de la voz activa. Devuelve false si esta apagada, en enfriamiento o no hay texto. */
	UFUNCTION(BlueprintCallable, Category = "Contracts|Radio")
	bool SayRadio(EBlacklineRadioEvent Event);

	/** Sintoniza la emisora siguiente; tras la ultima, apaga el dial. Devuelve la etiqueta resultante. */
	UFUNCTION(BlueprintCallable, Category = "Contracts|Radio")
	FString CycleStation();

	/** Etiqueta del dial: nombre de la emisora o vacio si esta apagado. */
	UFUNCTION(BlueprintPure, Category = "Contracts|Radio")
	FString GetStationLabel() const;

	/** Subtitulo vigente (vacio si ya expiro). */
	UFUNCTION(BlueprintPure, Category = "Contracts|Radio")
	FText GetRadioSubtitle() const;

	/** Fila del encargo activo (false si no hay). */
	UFUNCTION(BlueprintCallable, Category = "Contracts|Rules")
	bool GetActiveRow(FBlacklineContractRow& OutRow) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Contracts|Cofradia", meta = (ClampMin = "0", ClampMax = "1"))
	float StartDogWellbeing01 = 0.8f;

	/** Bienestar que gana una entrega a tiempo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Contracts|Cofradia", meta = (ClampMin = "0", ClampMax = "1"))
	float OnTimeDeliveryBonus = 0.10f;

	/** Bienestar que pierde un contrato fallido (carga destruida). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Contracts|Cofradia", meta = (ClampMin = "0", ClampMax = "1"))
	float FailurePenalty = 0.25f;

	/** Bienestar que se pierde al vencer el plazo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Contracts|Cofradia", meta = (ClampMin = "0", ClampMax = "1"))
	float LatePenalty = 0.15f;

	UPROPERTY(BlueprintAssignable, Category = "Contracts|Cofradia")
	FOnDogWellbeingChanged OnDogWellbeingChanged;

	UPROPERTY(BlueprintAssignable, Category = "Contracts")
	FOnContractStarted OnContractStarted;

	UPROPERTY(BlueprintAssignable, Category = "Contracts")
	FOnContractFinished OnContractFinished;

private:
	UDataTable* ResolveTable() const;

	void HandleDeadlineExpired();
	void CheckMinSpeedRule();

	int32 StationIndex = -1; // -1 = dial apagado
	FText RadioText;
	double RadioExpire = 0.0;
	double RadioLastSay[6] = {-100.0, -100.0, -100.0, -100.0, -100.0, -100.0};
	int32 RadioPick = 0;

	bool bInDeliveryZone = false;
	double LastCollisionPenaltyTime = -100.0;
	FTimerHandle RulesTimer;

	float DogWellbeing01 = 0.8f;
	int32 CampaignIndex = 0;
	double DeadlineEndTime = 0.0;
	bool bHasDeadline = false;
	FTimerHandle DeadlineTimer;

	/** Handler: la carga se destruyo -> el contrato falla. */
	UFUNCTION()
	void HandleCargoDestroyed();

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> CachedTable;

	UPROPERTY(Transient)
	FName ActiveContractId;

	UPROPERTY(Transient)
	int32 ActivePayout = 0;

	UPROPERTY(Transient)
	int32 Credits = 0;

	UPROPERTY(Transient)
	TWeakObjectPtr<class UCargoSimulationComponent> BoundCargo;
};
