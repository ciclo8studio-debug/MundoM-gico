// Blackline: Night Haul - tipos del sistema de decisiones y finales.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "BlacklineDecisionTypes.generated.h"

/** Los 4 finales ilustrados. */
UENUM(BlueprintType)
enum class EBlacklineEnding : uint8
{
	RutaLibre,     // rescate limpio con aliados
	LoboSolitario, // rescate solitario con alto costo
	PactoAmargo,   // trato con La Cofradia
	LineaCortada   // llegar tarde / fracaso
};

/** Fila de DT_Decisions. El nombre de fila es el DecisionId (p. ej. AYUDA_MECANICO). Todo opcional. */
USTRUCT(BlueprintType)
struct BLACKLINE_API FBlacklineDecisionRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision")
	FText Prompt;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision")
	int32 DeltaSolidaridad = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision")
	int32 DeltaRebeldia = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision")
	int32 DeltaSospecha = 0;

	/** Aliado que se gana: Mecanico, Vendedora, Camionero o Informante. Vacio = ninguno. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision")
	FName GrantsAlly;

	/** Segundos que cuesta la decision al plazo del encargo activo (ayudar = perder tiempo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0"))
	float TimeCostSeconds = 0.f;
};
