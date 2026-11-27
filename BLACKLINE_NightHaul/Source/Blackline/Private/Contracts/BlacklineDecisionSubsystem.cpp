#include "Contracts/BlacklineDecisionSubsystem.h"
#include "Blackline.h"
#include "Contracts/BlacklineContractSubsystem.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

static const TCHAR* GDecisionSlot = TEXT("BlacklineDecisions");

FBlacklineDecisionRow UBlacklineDecisionSubsystem::FactoryRow(FName Id, bool& bFound)
{
	// Decisiones de fabrica (sin assets). Se pueden sobreescribir con filas de DT_Decisions en el futuro.
	FBlacklineDecisionRow R;
	bFound = true;
	const FString S = Id.ToString();
	if (S == TEXT("AYUDA_MECANICO"))       { R.DeltaSolidaridad = 1; R.DeltaRebeldia = 1; R.GrantsAlly = TEXT("Mecanico");   R.TimeCostSeconds = 12.f; }
	else if (S == TEXT("AYUDA_VENDEDORA")) { R.DeltaSolidaridad = 1; R.GrantsAlly = TEXT("Vendedora");  R.TimeCostSeconds = 10.f; }
	else if (S == TEXT("AYUDA_CAMIONERO")) { R.DeltaSolidaridad = 1; R.DeltaRebeldia = 1; R.GrantsAlly = TEXT("Camionero"); R.TimeCostSeconds = 15.f; }
	else if (S == TEXT("AYUDA_INFORMANTE")){ R.DeltaSolidaridad = 1; R.DeltaSospecha = 1; R.GrantsAlly = TEXT("Informante"); R.TimeCostSeconds = 10.f; }
	else if (S == TEXT("SABOTEAR_RADIO_OK"))    { R.DeltaRebeldia = 1; R.DeltaSospecha = -1; }
	else if (S == TEXT("SABOTEAR_RADIO_FALLO")) { R.DeltaSospecha = 2; }
	else if (S == TEXT("FORCEJEO_OK"))          { R.DeltaRebeldia = 1; R.DeltaSospecha = 1; }
	else if (S == TEXT("FORCEJEO_FALLO"))       { R.DeltaSospecha = 1; }
	else if (S == TEXT("PORTON_OK"))            { R.DeltaRebeldia = 1; }
	else if (S == TEXT("PORTON_FALLO"))         { R.DeltaSospecha = 1; }
	else if (S == TEXT("OBEDECER_RAPIDO")) { R.DeltaSospecha = -1; }
	else if (S == TEXT("SABOTEAR_ENCARGO")){ R.DeltaRebeldia = 2; R.DeltaSospecha = 2; }
	else { bFound = false; }
	return R;
}

bool UBlacklineDecisionSubsystem::ApplyChoice(FName DecisionId)
{
	if (DecisionId.IsNone() || Taken.Contains(DecisionId))
	{
		return false;
	}
	bool bFound = false;
	const FBlacklineDecisionRow Row = FactoryRow(DecisionId, bFound);
	if (!bFound)
	{
		UE_LOG(LogBlackline, Warning, TEXT("Decisiones: no conozco '%s'."), *DecisionId.ToString());
		return false;
	}
	Taken.Add(DecisionId);
	SolidaridadRuta += Row.DeltaSolidaridad;
	RebeldiaCofradia += Row.DeltaRebeldia;
	SospechaCofradia = FMath::Max(0, SospechaCofradia + Row.DeltaSospecha);
	const FString Ally = Row.GrantsAlly.ToString();
	if (Ally == TEXT("Mecanico")) { Aliado_Mecanico = true; }
	else if (Ally == TEXT("Vendedora")) { Aliado_Vendedora = true; }
	else if (Ally == TEXT("Camionero")) { Aliado_Camionero = true; }
	else if (Ally == TEXT("Informante")) { Aliado_Informante = true; }

	if (Row.TimeCostSeconds > 0.f)
	{
		if (UGameInstance* GI = GetGameInstance())
		{
			if (UBlacklineContractSubsystem* C = GI->GetSubsystem<UBlacklineContractSubsystem>())
			{
				C->SubtractDeadlineSeconds(Row.TimeCostSeconds);
			}
		}
	}
	UE_LOG(LogBlackline, Log, TEXT("Decision %s: Solid=%d Rebel=%d Sosp=%d Aliados=%d"), *DecisionId.ToString(), SolidaridadRuta, RebeldiaCofradia, SospechaCofradia, AllyCount());
	SaveToSlot();
	OnDecisionTaken.Broadcast(DecisionId);
	return true;
}

int32 UBlacklineDecisionSubsystem::AllyCount() const
{
	return (Aliado_Mecanico ? 1 : 0) + (Aliado_Vendedora ? 1 : 0) + (Aliado_Camionero ? 1 : 0) + (Aliado_Informante ? 1 : 0);
}

EBlacklineEnding UBlacklineDecisionSubsystem::EvaluateEnding(float DogWellbeing01, bool bDeliveredToCofradia) const
{
	if (DogWellbeing01 <= 0.05f)
	{
		return EBlacklineEnding::LineaCortada;
	}
	if (bDeliveredToCofradia && SolidaridadRuta < 2)
	{
		return DogWellbeing01 < 0.3f ? EBlacklineEnding::LineaCortada : EBlacklineEnding::PactoAmargo;
	}
	if (SolidaridadRuta >= 2 && AllyCount() >= 2 && DogWellbeing01 >= 0.5f)
	{
		return EBlacklineEnding::RutaLibre;
	}
	return DogWellbeing01 >= 0.3f ? EBlacklineEnding::LoboSolitario : EBlacklineEnding::LineaCortada;
}

FText UBlacklineDecisionSubsystem::EndingText(EBlacklineEnding Ending)
{
	switch (Ending)
	{
	case EBlacklineEnding::RutaLibre:
		return NSLOCTEXT("Blackline", "EndRutaLibre", "RUTA LIBRE: los que ayudaste en el camino abren el paso. Pancito sube a la cabina y la ruta, por una noche, es de todos. FIN.");
	case EBlacklineEnding::LoboSolitario:
		return NSLOCTEXT("Blackline", "EndLobo", "LOBO SOLITARIO: rescatas a Pancito solo, y pagas caro. Nadie te debe nada, y tu a nadie. FIN.");
	case EBlacklineEnding::PactoAmargo:
		return NSLOCTEXT("Blackline", "EndPacto", "PACTO AMARGO: entregas la carga y La Cofradia cumple su trato. Pancito vuelve, pero ahora trabajas para ellos. FIN.");
	default:
		return NSLOCTEXT("Blackline", "EndLinea", "LINEA CORTADA: llegas tarde. El escondite esta vacio y la radio ya no responde. FIN.");
	}
}

void UBlacklineDecisionSubsystem::ResetDecisions()
{
	SolidaridadRuta = RebeldiaCofradia = SospechaCofradia = 0;
	Aliado_Mecanico = Aliado_Vendedora = Aliado_Camionero = Aliado_Informante = false;
	Taken.Reset();
	bVignette = false;
}

void UBlacklineDecisionSubsystem::SaveToSlot() const
{
	UBlacklineDecisionSave* S = Cast<UBlacklineDecisionSave>(UGameplayStatics::CreateSaveGameObject(UBlacklineDecisionSave::StaticClass()));
	if (!S) { return; }
	S->SolidaridadRuta = SolidaridadRuta; S->RebeldiaCofradia = RebeldiaCofradia; S->SospechaCofradia = SospechaCofradia;
	S->Aliado_Mecanico = Aliado_Mecanico; S->Aliado_Vendedora = Aliado_Vendedora;
	S->Aliado_Camionero = Aliado_Camionero; S->Aliado_Informante = Aliado_Informante;
	S->Taken = Taken;
	UGameplayStatics::SaveGameToSlot(S, GDecisionSlot, 0);
}

void UBlacklineDecisionSubsystem::LoadFromSlot()
{
	if (UBlacklineDecisionSave* S = Cast<UBlacklineDecisionSave>(UGameplayStatics::LoadGameFromSlot(GDecisionSlot, 0)))
	{
		SolidaridadRuta = S->SolidaridadRuta; RebeldiaCofradia = S->RebeldiaCofradia; SospechaCofradia = S->SospechaCofradia;
		Aliado_Mecanico = S->Aliado_Mecanico; Aliado_Vendedora = S->Aliado_Vendedora;
		Aliado_Camionero = S->Aliado_Camionero; Aliado_Informante = S->Aliado_Informante;
		Taken = S->Taken;
	}
}
