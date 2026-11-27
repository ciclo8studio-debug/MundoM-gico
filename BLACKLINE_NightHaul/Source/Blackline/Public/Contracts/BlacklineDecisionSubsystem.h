// Blackline: Night Haul - decisiones morales con consecuencias diferidas y evaluador de los 4 finales.
// Sin Tick. El estado vive en el GameInstance y se guarda en un USaveGame (slot "BlacklineDecisions").
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameFramework/SaveGame.h"
#include "Core/BlacklineDecisionTypes.h"
#include "BlacklineDecisionSubsystem.generated.h"

UCLASS()
class BLACKLINE_API UBlacklineDecisionSave : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() int32 SolidaridadRuta = 0;
	UPROPERTY() int32 RebeldiaCofradia = 0;
	UPROPERTY() int32 SospechaCofradia = 0;
	UPROPERTY() bool Aliado_Mecanico = false;
	UPROPERTY() bool Aliado_Vendedora = false;
	UPROPERTY() bool Aliado_Camionero = false;
	UPROPERTY() bool Aliado_Informante = false;
	UPROPERTY() TArray<FName> Taken;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDecisionTaken, FName, DecisionId);

UCLASS()
class BLACKLINE_API UBlacklineDecisionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Aplica una decision (una sola vez por partida). Lee DT_Decisions; si no hay fila usa las de fabrica. */
	UFUNCTION(BlueprintCallable, Category = "Decisions")
	bool ApplyChoice(FName DecisionId);

	UFUNCTION(BlueprintPure, Category = "Decisions")
	bool HasTaken(FName DecisionId) const { return Taken.Contains(DecisionId); }

	/** Cuantos aliados hay en la ruta (0-4). */
	UFUNCTION(BlueprintPure, Category = "Decisions")
	int32 AllyCount() const;

	/** Decide el final. DogWellbeing01 [0,1] y si se entrego la carga a La Cofradia (sin llamar a la policia). */
	UFUNCTION(BlueprintPure, Category = "Decisions")
	EBlacklineEnding EvaluateEnding(float DogWellbeing01, bool bDeliveredToCofradia) const;

	UFUNCTION(BlueprintPure, Category = "Decisions")
	static FText EndingText(EBlacklineEnding Ending);

	UFUNCTION(BlueprintCallable, Category = "Decisions")
	void ResetDecisions();

	/** Viñeta del final: la dibuja el widget del minimapa mientras este activa. */
	void ShowEndingVignette(EBlacklineEnding E) { ActiveEnding = E; bVignette = true; }
	bool IsVignetteActive() const { return bVignette; }
	EBlacklineEnding GetActiveEnding() const { return ActiveEnding; }

	UFUNCTION(BlueprintCallable, Category = "Decisions")
	void SaveToSlot() const;

	UFUNCTION(BlueprintCallable, Category = "Decisions")
	void LoadFromSlot();

	UPROPERTY(BlueprintAssignable, Category = "Decisions")
	FOnDecisionTaken OnDecisionTaken;

	UPROPERTY(BlueprintReadOnly, Category = "Decisions") int32 SolidaridadRuta = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Decisions") int32 RebeldiaCofradia = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Decisions") int32 SospechaCofradia = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Decisions") bool Aliado_Mecanico = false;
	UPROPERTY(BlueprintReadOnly, Category = "Decisions") bool Aliado_Vendedora = false;
	UPROPERTY(BlueprintReadOnly, Category = "Decisions") bool Aliado_Camionero = false;
	UPROPERTY(BlueprintReadOnly, Category = "Decisions") bool Aliado_Informante = false;

private:
	EBlacklineEnding ActiveEnding = EBlacklineEnding::LineaCortada;
	bool bVignette = false;

	static FBlacklineDecisionRow FactoryRow(FName Id, bool& bFound);

	UPROPERTY(Transient)
	TArray<FName> Taken;
};
