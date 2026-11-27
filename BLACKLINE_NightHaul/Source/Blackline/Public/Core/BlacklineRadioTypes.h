// Blackline: Night Haul - voces de radio de La Cofradia (tabla de textos). Fila de DT_BlacklineRadio (opcional):
// si la tabla no existe, el subsistema usa los textos por defecto de BlacklineContractSubsystem.cpp.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "BlacklineRadioTypes.generated.h"

/** Los 4 roles de radio. */
UENUM(BlueprintType)
enum class EBlacklineRadioVoice : uint8
{
	Protocolo,   // frio, reglamentario (arco 1)
	Caprichoso,  // cinico, reglas absurdas (arco 2)
	Capataz,     // brusco, peso, frenada, plazos (arcos 3 y 4)
	Comandante   // urgente, rescate y fuga (arco 5)
};

/** Cuando suena la linea. */
UENUM(BlueprintType)
enum class EBlacklineRadioEvent : uint8
{
	ContractStart,
	DeliveryOk,
	LowSpeed,
	Collision,
	TimeCritical,
	UTurn
};

USTRUCT(BlueprintType)
struct BLACKLINE_API FBlacklineRadioRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radio")
	EBlacklineRadioVoice Voice = EBlacklineRadioVoice::Protocolo;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radio")
	EBlacklineRadioEvent Event = EBlacklineRadioEvent::ContractStart;

	/** Una linea corta (subtitulo de 1 renglon). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radio")
	FText Line;
};
