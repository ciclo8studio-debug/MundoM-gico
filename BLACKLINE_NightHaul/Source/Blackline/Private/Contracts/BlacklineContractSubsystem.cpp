#include "Contracts/BlacklineContractSubsystem.h"
#include "Blackline.h"
#include "Cargo/CargoSimulationComponent.h"
#include "Checkpoint/CheckpointController.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Vehicle/BlacklineVanPawn.h"
#include "Data/BlacklineVehicleProfile.h"

UBlacklineContractSettings::UBlacklineContractSettings()
{
	CategoryName = TEXT("Game");
	ContractTable = TSoftObjectPtr<UDataTable>(FSoftObjectPath(TEXT("/Game/Data/DT_BlacklineContracts.DT_BlacklineContracts")));
	RadioStations = { TEXT("Radio Cooperativa"), TEXT("Radio Bio-Bio"), TEXT("ADN Radio"), TEXT("Radio Pudahuel"),
		TEXT("Radio Futuro"), TEXT("Radio Corazon"), TEXT("Radio Agricultura"), TEXT("Radio Carolina"), TEXT("FM Dos") };
	ContractMinigames.Add(FName(TEXT("C09")), FName(TEXT("sintonia")));  // cortar la radio de la casa del encargo
	ContractMinigames.Add(FName(TEXT("C15")), FName(TEXT("forcejeo")));  // zafarse del guardia en la casa
	ContractMinigames.Add(FName(TEXT("C18")), FName(TEXT("pestillos"))); // abrir el porton
	ContractVehicles.Add(FName(TEXT("C06")), FName(TEXT("moto")));
	ContractVehicles.Add(FName(TEXT("C07")), FName(TEXT("moto")));
	ContractVehicles.Add(FName(TEXT("C11")), FName(TEXT("camion")));
	ContractVehicles.Add(FName(TEXT("C12")), FName(TEXT("camion")));
	ContractVehicles.Add(FName(TEXT("C16")), FName(TEXT("camioneta")));
	ContractVehicles.Add(FName(TEXT("C17")), FName(TEXT("camioneta")));
}

void UBlacklineContractSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	CachedTable = ResolveTable();
	DogWellbeing01 = StartDogWellbeing01;
	if (CampaignOrder.IsEmpty() && GetDefault<UBlacklineContractSettings>()->bEnableFullCampaign && CachedTable)
	{
		TArray<FName> Names = CachedTable->GetRowNames();
		Names.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
		CampaignOrder = Names;
	}
	if (CampaignOrder.IsEmpty())
	{
		CampaignOrder = {FName(TEXT("C01")), FName(TEXT("C09")), FName(TEXT("C15")), FName(TEXT("C18")), FName(TEXT("C21"))};
	}
	UE_LOG(LogBlackline, Log, TEXT("ContractSubsystem: tabla %s (%d contratos)"),
		CachedTable ? *CachedTable->GetName() : TEXT("NO ENCONTRADA"),
		CachedTable ? CachedTable->GetRowMap().Num() : 0);
}

UDataTable* UBlacklineContractSubsystem::ResolveTable() const
{
	const UBlacklineContractSettings* Settings = GetDefault<UBlacklineContractSettings>();
	return Settings ? Settings->ContractTable.LoadSynchronous() : nullptr;
}

TArray<FBlacklineContractRow> UBlacklineContractSubsystem::GetAllContracts() const
{
	TArray<FBlacklineContractRow> Out;
	if (CachedTable)
	{
		CachedTable->ForeachRow<FBlacklineContractRow>(TEXT("GetAllContracts"),
			[&Out](const FName&, const FBlacklineContractRow& Row) { Out.Add(Row); });
		Out.Sort([](const FBlacklineContractRow& A, const FBlacklineContractRow& B)
		{
			return A.ContractID.LexicalLess(B.ContractID);
		});
	}
	return Out;
}

TArray<FBlacklineContractRow> UBlacklineContractSubsystem::GetContractsByArc(int32 Arc) const
{
	return GetAllContracts().FilterByPredicate([Arc](const FBlacklineContractRow& R) { return R.Arc == Arc; });
}

bool UBlacklineContractSubsystem::GetContract(FName ContractID, FBlacklineContractRow& OutRow) const
{
	if (!CachedTable)
	{
		return false;
	}
	if (const FBlacklineContractRow* Row = CachedTable->FindRow<FBlacklineContractRow>(ContractID, TEXT("GetContract")))
	{
		OutRow = *Row;
		return true;
	}
	return false;
}

bool UBlacklineContractSubsystem::StartContract(FName ContractID)
{
	FBlacklineContractRow Row;
	if (!GetContract(ContractID, Row))
	{
		UE_LOG(LogBlackline, Warning, TEXT("StartContract: contrato %s no existe."), *ContractID.ToString());
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	// Descarta el anterior sin pagar y SIN castigo: al recargar el mapa (reinicio, reintento, viaje) el contrato viejo
	// sigue activo en el subsistema y antes se contaba como fallido (-25% de paciencia en cada recarga).
	if (HasActiveContract())
	{
		if (UCargoSimulationComponent* OldCargo = BoundCargo.Get())
		{
			OldCargo->OnCargoDestroyed.RemoveDynamic(this, &UBlacklineContractSubsystem::HandleCargoDestroyed);
		}
		if (UGameInstance* GI = GetGameInstance())
		{
			GI->GetTimerManager().ClearTimer(DeadlineTimer);
		}
		bHasDeadline = false;
		ActiveContractId = NAME_None;
		ActivePayout = 0;
		BoundCargo.Reset();
	}

	// Carga en el furgon del jugador.
	ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(World, 0));
	if (!Van || !Van->Cargo)
	{
		UE_LOG(LogBlackline, Warning, TEXT("StartContract: no hay furgon con componente de carga."));
		return false;
	}
	if (!Van->Cargo->LoadContract(Row))
	{
		return false;
	}
	Van->Cargo->OnCargoDestroyed.AddUniqueDynamic(this, &UBlacklineContractSubsystem::HandleCargoDestroyed);
	BoundCargo = Van->Cargo;

	// Vehiculo del encargo (modalidad circuito). Sin entrada: no se toca; si antes hubo un perfil, vuelve el furgon.
	const UBlacklineContractSettings* Settings = GetDefault<UBlacklineContractSettings>();
	if (Settings->bEnableContractVehicle)
	{
		const FName* Wanted = Settings->ContractVehicles.Find(ContractID);
		const FName VehicleName = Wanted ? *Wanted : (Van->Profile ? FName(TEXT("furgon")) : NAME_None);
		if (!VehicleName.IsNone())
		{
			if (UBlacklineVehicleProfile* NewProfile = UBlacklineVehicleProfile::CreateByName(Van, VehicleName))
			{
				Van->ApplyVehicleProfile(NewProfile);
			}
		}
	}

	// Exigencia documental en todos los retenes.
	for (TActorIterator<ACheckpointController> It(World); It; ++It)
	{
		It->ApplyContract(Row);
	}

	ActiveContractId = ContractID;
	ActivePayout = Row.Payout;
	OnContractStarted.Broadcast(ContractID);
	SayRadio(EBlacklineRadioEvent::ContractStart);
	return true;
}

void UBlacklineContractSubsystem::FinishContract(bool bSuccess)
{
	if (!HasActiveContract())
	{
		return;
	}
	if (bSuccess)
	{
		SayRadio(EBlacklineRadioEvent::DeliveryOk);
	}
	if (UCargoSimulationComponent* Cargo = BoundCargo.Get())
	{
		Cargo->OnCargoDestroyed.RemoveDynamic(this, &UBlacklineContractSubsystem::HandleCargoDestroyed);
		if (bSuccess)
		{
			// Pago proporcional a la integridad entregada.
			Credits += FMath::RoundToInt(static_cast<float>(ActivePayout) * Cargo->GetCargoIntegrity01());
		}
	}
	else if (bSuccess)
	{
		Credits += ActivePayout;
	}

	// Lo que esta en juego: Pancito. A tiempo gana; atrasado no gana; fallido pierde.
	const bool bLate = IsContractLate();
	if (bSuccess)
	{
		AddDogWellbeing(bLate ? 0.f : OnTimeDeliveryBonus);
	}
	else
	{
		AddDogWellbeing(-FailurePenalty);
	}
	if (UGameInstance* GI = GetGameInstance())
	{
		GI->GetTimerManager().ClearTimer(DeadlineTimer);
	}
	bHasDeadline = false;

	const FName Finished = ActiveContractId;
	ActiveContractId = NAME_None;
	ActivePayout = 0;
	BoundCargo.Reset();
	OnContractFinished.Broadcast(Finished);
}

void UBlacklineContractSubsystem::HandleCargoDestroyed()
{
	UE_LOG(LogBlackline, Log, TEXT("Contrato %s fallido: carga destruida."), *ActiveContractId.ToString());
	FinishContract(false);
}

void UBlacklineContractSubsystem::AddDogWellbeing(float Delta01)
{
	const float Old = DogWellbeing01;
	DogWellbeing01 = FMath::Clamp(DogWellbeing01 + Delta01, 0.f, 1.f);
	if (!FMath::IsNearlyEqual(Old, DogWellbeing01))
	{
		UE_LOG(LogBlackline, Log, TEXT("Pancito: bienestar %.0f%% -> %.0f%%"), Old * 100.f, DogWellbeing01 * 100.f);
		OnDogWellbeingChanged.Broadcast(DogWellbeing01);
	}
}

void UBlacklineContractSubsystem::StartDeadline(float Seconds)
{
	UGameInstance* GI = GetGameInstance();
	UWorld* World = GetWorld();
	if (!GI || !World)
	{
		return;
	}
	GI->GetTimerManager().ClearTimer(DeadlineTimer);
	GI->GetTimerManager().SetTimer(RulesTimer, this, &UBlacklineContractSubsystem::CheckMinSpeedRule, 0.5f, true);
	bHasDeadline = true;
	DeadlineEndTime = World->GetTimeSeconds() + FMath::Max(10.f, Seconds);
	GI->GetTimerManager().SetTimer(DeadlineTimer, this, &UBlacklineContractSubsystem::HandleDeadlineExpired, FMath::Max(10.f, Seconds), false);
}

namespace BlacklineRadioPrivate
{
	// Textos por defecto (si no hay DT_BlacklineRadio). Una linea corta por voz y evento; se rotan.
	TArray<FText> DefaultLines(EBlacklineRadioVoice Voice, EBlacklineRadioEvent Event)
	{
		auto L = [](const TCHAR* S) { return FText::FromString(S); };
		switch (Voice)
		{
		case EBlacklineRadioVoice::Protocolo:
			switch (Event)
			{
			case EBlacklineRadioEvent::ContractStart: return { L(TEXT("Protocolo: cumpla el encargo en el plazo indicado.")), L(TEXT("Protocolo: Pancito esta bien. Siga la ruta.")) };
			case EBlacklineRadioEvent::DeliveryOk:    return { L(TEXT("Entrega registrada. Siguiente instruccion en breve.")) };
			case EBlacklineRadioEvent::LowSpeed:      return { L(TEXT("Velocidad bajo el minimo. Se descuenta tiempo.")) };
			case EBlacklineRadioEvent::Collision:     return { L(TEXT("Impacto registrado. Se descuenta tiempo.")) };
			case EBlacklineRadioEvent::TimeCritical:  return { L(TEXT("Quedan menos de 30 segundos.")) };
			case EBlacklineRadioEvent::UTurn:         return { L(TEXT("El destino quedo atras. Retome en sentido contrario.")) };
			}
			break;
		case EBlacklineRadioVoice::Caprichoso:
			switch (Event)
			{
			case EBlacklineRadioEvent::ContractStart: return { L(TEXT("Hoy se entrega con las luces bajas. Es un ritual.")), L(TEXT("Sonria, Salinas: el perro lo escucha.")) };
			case EBlacklineRadioEvent::DeliveryOk:    return { L(TEXT("Impecable. Casi decepcionante.")) };
			case EBlacklineRadioEvent::LowSpeed:      return { L(TEXT("Tan lento? Pancito se aburre.")) };
			case EBlacklineRadioEvent::Collision:     return { L(TEXT("Ese golpe se escucho hasta aca. Pague con tiempo.")) };
			case EBlacklineRadioEvent::TimeCritical:  return { L(TEXT("Tic, tac. El perro cuenta con usted.")) };
			case EBlacklineRadioEvent::UTurn:         return { L(TEXT("Se paso. Doble en U, con estilo.")) };
			}
			break;
		case EBlacklineRadioVoice::Capataz:
			switch (Event)
			{
			case EBlacklineRadioEvent::ContractStart: return { L(TEXT("Capataz: la carga pesa, frene con tiempo. Y no se atrase.")) };
			case EBlacklineRadioEvent::DeliveryOk:    return { L(TEXT("Recibido. Asi se trabaja.")) };
			case EBlacklineRadioEvent::LowSpeed:      return { L(TEXT("Mas fierro, hombre. Que se pasa el plazo.")) };
			case EBlacklineRadioEvent::Collision:     return { L(TEXT("Cuidado con la carga! Eso se cobra en tiempo.")) };
			case EBlacklineRadioEvent::TimeCritical:  return { L(TEXT("Treinta segundos. Apure.")) };
			case EBlacklineRadioEvent::UTurn:         return { L(TEXT("Vuelta en U ya. Se le paso el desvio.")) };
			}
			break;
		case EBlacklineRadioVoice::Comandante:
			switch (Event)
			{
			case EBlacklineRadioEvent::ContractStart: return { L(TEXT("Comandante: el cerco se cierra. No se detenga.")) };
			case EBlacklineRadioEvent::DeliveryOk:    return { L(TEXT("Ya casi. Un paso mas, Salinas.")) };
			case EBlacklineRadioEvent::LowSpeed:      return { L(TEXT("Acelere! Nos estan alcanzando.")) };
			case EBlacklineRadioEvent::Collision:     return { L(TEXT("Lo van a oir! Siga, siga.")) };
			case EBlacklineRadioEvent::TimeCritical:  return { L(TEXT("Se acaba el tiempo! Ahora o nunca.")) };
			case EBlacklineRadioEvent::UTurn:         return { L(TEXT("Vuelta! Por el otro lado, rapido.")) };
			}
			break;
		}
		return {};
	}
}

EBlacklineRadioVoice UBlacklineContractSubsystem::GetActiveVoice() const
{
	FBlacklineContractRow Row;
	const int32 Arc = GetActiveRow(Row) ? Row.Arc : 1;
	switch (Arc)
	{
	case 2:  return EBlacklineRadioVoice::Caprichoso;
	case 3:
	case 4:  return EBlacklineRadioVoice::Capataz;
	case 5:  return EBlacklineRadioVoice::Comandante;
	default: return EBlacklineRadioVoice::Protocolo;
	}
}

bool UBlacklineContractSubsystem::SayRadio(EBlacklineRadioEvent Event)
{
	const UWorld* World = GetWorld();
	const UBlacklineContractSettings* Settings = GetDefault<UBlacklineContractSettings>();
	if (!World || !Settings->bEnableRadio || !HasActiveContract())
	{
		return false;
	}
	const int32 EventIdx = static_cast<int32>(Event);
	const double Now = World->GetTimeSeconds();
	// Enfriamiento por evento (10 s) y no pisar un subtitulo que sigue en pantalla, salvo el inicio y la entrega.
	const bool bPriority = (Event == EBlacklineRadioEvent::ContractStart || Event == EBlacklineRadioEvent::DeliveryOk);
	if (EventIdx < 0 || EventIdx >= 6 || Now - RadioLastSay[EventIdx] < 10.0 || (!bPriority && Now < RadioExpire))
	{
		return false;
	}

	const EBlacklineRadioVoice Voice = GetActiveVoice();
	TArray<FText> Options;
	if (UDataTable* Table = Settings->RadioTable.LoadSynchronous())
	{
		Table->ForeachRow<FBlacklineRadioRow>(TEXT("Radio"), [&](const FName&, const FBlacklineRadioRow& R)
		{
			if (R.Voice == Voice && R.Event == Event)
			{
				Options.Add(R.Line);
			}
		});
	}
	if (Options.IsEmpty())
	{
		Options = BlacklineRadioPrivate::DefaultLines(Voice, Event);
	}
	if (Options.IsEmpty())
	{
		return false;
	}

	RadioText = Options[RadioPick++ % Options.Num()];
	RadioExpire = Now + 4.0;
	RadioLastSay[EventIdx] = Now;
	return true;
}

FString UBlacklineContractSubsystem::CycleStation()
{
	const UBlacklineContractSettings* Settings = GetDefault<UBlacklineContractSettings>();
	if (!Settings->bEnableRadioDial || Settings->RadioStations.IsEmpty())
	{
		StationIndex = -1;
		return FString();
	}
	++StationIndex;
	if (StationIndex >= Settings->RadioStations.Num())
	{
		StationIndex = -1;
	}
	return GetStationLabel();
}

FString UBlacklineContractSubsystem::GetStationLabel() const
{
	const UBlacklineContractSettings* Settings = GetDefault<UBlacklineContractSettings>();
	return (Settings->bEnableRadioDial && Settings->RadioStations.IsValidIndex(StationIndex)) ? Settings->RadioStations[StationIndex] : FString();
}

FText UBlacklineContractSubsystem::GetRadioSubtitle() const
{
	const UWorld* World = GetWorld();
	return (World && World->GetTimeSeconds() < RadioExpire) ? RadioText : FText::GetEmpty();
}

bool UBlacklineContractSubsystem::GetActiveRow(FBlacklineContractRow& OutRow) const
{
	return HasActiveContract() && GetContract(ActiveContractId, OutRow);
}

void UBlacklineContractSubsystem::SubtractDeadlineSeconds(float Seconds)
{
	UGameInstance* GI = GetGameInstance();
	const UWorld* World = GetWorld();
	if (!bHasDeadline || Seconds <= 0.f || !GI || !World)
	{
		return;
	}
	const bool bWasRunning = GetDeadlineRemainingSeconds() > 0.f;
	DeadlineEndTime -= Seconds;
	if (bWasRunning)
	{
		GI->GetTimerManager().ClearTimer(DeadlineTimer);
		const float Remaining = GetDeadlineRemainingSeconds();
		if (Remaining <= 0.f)
		{
			HandleDeadlineExpired();
		}
		else
		{
			GI->GetTimerManager().SetTimer(DeadlineTimer, this, &UBlacklineContractSubsystem::HandleDeadlineExpired, Remaining, false);
		}
	}
}

float UBlacklineContractSubsystem::ApplyCollisionPenalty()
{
	const UWorld* World = GetWorld();
	FBlacklineContractRow Row;
	if (!World || !GetDefault<UBlacklineContractSettings>()->bEnableCollisionTimePenalty
		|| !GetActiveRow(Row) || Row.CollisionTimePenaltySec <= 0.f)
	{
		return 0.f;
	}
	// Enfriamiento: un choque arrastrado genera muchos golpes seguidos.
	if (World->GetTimeSeconds() - LastCollisionPenaltyTime < 2.0)
	{
		return 0.f;
	}
	LastCollisionPenaltyTime = World->GetTimeSeconds();
	SubtractDeadlineSeconds(Row.CollisionTimePenaltySec);
	SayRadio(EBlacklineRadioEvent::Collision);
	return Row.CollisionTimePenaltySec;
}

void UBlacklineContractSubsystem::CheckMinSpeedRule()
{
	constexpr float Interval = 0.5f;
	FBlacklineContractRow Row;
	if (!GetActiveRow(Row) || !bHasDeadline)
	{
		if (UGameInstance* GI = GetGameInstance())
		{
			GI->GetTimerManager().ClearTimer(RulesTimer);
		}
		return;
	}
	const float Left = GetDeadlineRemainingSeconds();
	if (Left > 0.f && Left < 30.f)
	{
		SayRadio(EBlacklineRadioEvent::TimeCritical);
	}
	if (!GetDefault<UBlacklineContractSettings>()->bEnableMinSpeedRule || Row.MinSpeedKmh <= 0.f
		|| bInDeliveryZone || Left <= 0.f)
	{
		return;
	}
	const ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (Van && Van->GetSpeedKmh() < Row.MinSpeedKmh)
	{
		SayRadio(EBlacklineRadioEvent::LowSpeed);
		SubtractDeadlineSeconds(Interval * (FMath::Max(1.f, Row.LowSpeedDrainScale) - 1.f));
	}
}

float UBlacklineContractSubsystem::GetDeadlineRemainingSeconds() const
{
	const UWorld* World = GetWorld();
	if (!bHasDeadline || !World)
	{
		return 0.f;
	}
	return static_cast<float>(DeadlineEndTime - World->GetTimeSeconds());
}

void UBlacklineContractSubsystem::HandleDeadlineExpired()
{
	if (HasActiveContract())
	{
		UE_LOG(LogBlackline, Log, TEXT("Contrato %s: plazo vencido."), *ActiveContractId.ToString());
		AddDogWellbeing(-LatePenalty);
	}
}

void UBlacklineContractSubsystem::AddCredits(int32 Delta)
{
	Credits = FMath::Max(0, Credits + Delta);
}

FName UBlacklineContractSubsystem::GetCampaignContract() const
{
	return CampaignOrder.IsValidIndex(CampaignIndex) ? CampaignOrder[CampaignIndex] : NAME_None;
}

bool UBlacklineContractSubsystem::AdvanceCampaign()
{
	if (CampaignIndex + 1 < CampaignOrder.Num())
	{
		++CampaignIndex;
		UE_LOG(LogBlackline, Log, TEXT("Campaña: siguiente contrato %s (%d de %d)"), *GetCampaignContract().ToString(), CampaignIndex + 1, CampaignOrder.Num());
		return true;
	}
	return false;
}

void UBlacklineContractSubsystem::ResetCampaign()
{
	CampaignIndex = 0;
	Credits = 0;
	DogWellbeing01 = StartDogWellbeing01;
}

bool UBlacklineContractSubsystem::ShiftCampaign(int32 Delta)
{
	const int32 Target = CampaignIndex + Delta;
	if (!CampaignOrder.IsValidIndex(Target))
	{
		return false;
	}
	CampaignIndex = Target;
	UE_LOG(LogBlackline, Log, TEXT("Campaña: contrato elegido %s (%d de %d)"), *GetCampaignContract().ToString(), CampaignIndex + 1, CampaignOrder.Num());
	return true;
}

int32 UBlacklineContractSubsystem::ZoneForArc(int32 Arc)
{
	switch (Arc)
	{
	case 3: return 1; // Patrimonio: desierto del Norte
	case 4: return 3; // Industria y puertos: Sur
	case 5: return 4; // Pasos: Cordillera
	default: return 2; // Arcos 1 y 2: Centro
	}
}
