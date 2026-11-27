// Blackline: Night Haul - perfil de vehiculo (data asset). Separa la fisica y la camara del pawn
// para sumar buggy, moto, camion y camioneta sin tocar el loop de encargos. Los valores por defecto
// son los del furgon actual: sin perfil asignado el juego se comporta igual que antes.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BlacklineVehicleProfile.generated.h"

UCLASS(BlueprintType)
class BLACKLINE_API UBlacklineVehicleProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Nombre para el HUD y los logs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile")
	FText DisplayName;

	// ---- Masa y motor ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Engine", meta = (ClampMin = "50", Units = "kg"))
	float MassKg = 2200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Engine", meta = (ClampMin = "1"))
	float MaxTorque = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Engine", meta = (ClampMin = "1000"))
	float MaxRPM = 4800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Engine")
	float IdleRPM = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Engine", meta = (ClampMin = "0", ClampMax = "1"))
	float EngineBrakeEffect = 0.08f;

	// ---- Caja ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Transmission")
	float ChangeUpRPM = 4200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Transmission")
	float ChangeDownRPM = 1600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Transmission")
	float FinalRatio = 3.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Transmission")
	TArray<float> ForwardGearRatios = { 3.6f, 2.2f, 1.45f, 1.0f, 0.78f };

	// ---- Camara ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	FVector CockpitCameraOffset = FVector(10.f, -35.f, 125.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "100"))
	float ChaseArmLength = 650.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	FVector ChaseSocketOffset = FVector(0.f, 0.f, 120.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0"))
	float ChaseCameraLagSpeed = 6.f;

	// ---- Manejo (1 = igual que el furgon) ----
	/** Escala del giro del volante (<= 1; Chaos limita la entrada a [-1,1], asi que no sirve para girar mas). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Handling", meta = (ClampMin = "0.2", ClampMax = "1"))
	float SteerInputScale = 1.f;

	/** Agarre del eje trasero (< 1 = la cola se suelta, derrape). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Handling", meta = (ClampMin = "0.1", ClampMax = "2"))
	float RearGripScale = 1.f;

	/** Agarre trasero mientras se mantiene el freno de mano (giro en U y derrape controlado). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Handling", meta = (ClampMin = "0.05", ClampMax = "2"))
	float HandbrakeRearGripScale = 1.f;

	/** Perfil de ejemplo: buggy de jaula, liviano, rapido de revoluciones y con cola suelta. Sin asset (-vehicle=buggy). */
	static UBlacklineVehicleProfile* CreateBuggyDefaults(UObject* Outer);

	/** Perfil por nombre: furgon, buggy, moto, camion, camioneta (sin asset). Nombre desconocido = nullptr. */
	static UBlacklineVehicleProfile* CreateByName(UObject* Outer, FName Name);

	// ---- Reglas de juego por vehiculo (las usa el loop de encargos) ----
	/** Multiplicador del tiempo de frenada que se exige al entregar (camion > 1, moto < 1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gameplay", meta = (ClampMin = "0.1"))
	float DeliveryBrakeToleranceScale = 1.f;
};

inline UBlacklineVehicleProfile* UBlacklineVehicleProfile::CreateBuggyDefaults(UObject* Outer)
{
	UBlacklineVehicleProfile* P = NewObject<UBlacklineVehicleProfile>(Outer);
	P->DisplayName = FText::FromString(TEXT("Buggy"));
	P->MassKg = 950.f;
	P->MaxTorque = 520.f;
	P->MaxRPM = 6500.f;
	P->IdleRPM = 1000.f;
	P->EngineBrakeEffect = 0.12f;
	P->ChangeUpRPM = 5800.f;
	P->ChangeDownRPM = 2400.f;
	P->FinalRatio = 3.9f;
	P->ForwardGearRatios = { 3.2f, 2.0f, 1.4f, 1.05f, 0.85f };
	P->CockpitCameraOffset = FVector(0.f, -25.f, 95.f);
	P->ChaseArmLength = 520.f;
	P->ChaseSocketOffset = FVector(0.f, 0.f, 90.f);
	P->ChaseCameraLagSpeed = 8.f;
	P->RearGripScale = 0.85f;
	P->HandbrakeRearGripScale = 0.45f;
	P->DeliveryBrakeToleranceScale = 1.f;
	return P;
}

inline UBlacklineVehicleProfile* UBlacklineVehicleProfile::CreateByName(UObject* Outer, FName Name)
{
	const FString N = Name.ToString().ToLower();
	if (N == TEXT("furgon"))
	{
		UBlacklineVehicleProfile* P = NewObject<UBlacklineVehicleProfile>(Outer); // valores por defecto = furgon
		P->DisplayName = FText::FromString(TEXT("Furgon"));
		return P;
	}
	if (N == TEXT("buggy"))
	{
		return CreateBuggyDefaults(Outer);
	}
	if (N == TEXT("moto"))
	{
		UBlacklineVehicleProfile* P = NewObject<UBlacklineVehicleProfile>(Outer);
		P->DisplayName = FText::FromString(TEXT("Moto"));
		P->MassKg = 450.f;
		P->MaxTorque = 300.f;
		P->MaxRPM = 9000.f;
		P->IdleRPM = 1200.f;
		P->EngineBrakeEffect = 0.15f;
		P->ChangeUpRPM = 8200.f;
		P->ChangeDownRPM = 3200.f;
		P->FinalRatio = 4.2f;
		P->ForwardGearRatios = { 3.0f, 1.9f, 1.4f, 1.1f, 0.9f };
		P->CockpitCameraOffset = FVector(0.f, 0.f, 90.f);
		P->ChaseArmLength = 420.f;
		P->ChaseSocketOffset = FVector(0.f, 0.f, 80.f);
		P->ChaseCameraLagSpeed = 10.f;
		P->RearGripScale = 0.9f;
		P->HandbrakeRearGripScale = 0.5f;
		P->DeliveryBrakeToleranceScale = 0.7f;
		return P;
	}
	if (N == TEXT("camion"))
	{
		UBlacklineVehicleProfile* P = NewObject<UBlacklineVehicleProfile>(Outer);
		P->DisplayName = FText::FromString(TEXT("Camion"));
		P->MassKg = 7500.f;
		P->MaxTorque = 1800.f;
		P->MaxRPM = 3200.f;
		P->IdleRPM = 650.f;
		P->EngineBrakeEffect = 0.2f;
		P->ChangeUpRPM = 2800.f;
		P->ChangeDownRPM = 1200.f;
		P->FinalRatio = 4.8f;
		P->ForwardGearRatios = { 4.2f, 2.8f, 1.9f, 1.35f, 1.0f, 0.78f };
		P->CockpitCameraOffset = FVector(40.f, -45.f, 190.f);
		P->ChaseArmLength = 950.f;
		P->ChaseSocketOffset = FVector(0.f, 0.f, 220.f);
		P->ChaseCameraLagSpeed = 4.f;
		P->SteerInputScale = 0.7f;
		P->RearGripScale = 1.1f;
		P->DeliveryBrakeToleranceScale = 1.6f;
		return P;
	}
	if (N == TEXT("camioneta"))
	{
		UBlacklineVehicleProfile* P = NewObject<UBlacklineVehicleProfile>(Outer);
		P->DisplayName = FText::FromString(TEXT("Camioneta"));
		P->MassKg = 2800.f;
		P->MaxTorque = 900.f;
		P->MaxRPM = 5000.f;
		P->IdleRPM = 800.f;
		P->ChangeUpRPM = 4400.f;
		P->ChangeDownRPM = 1700.f;
		P->FinalRatio = 3.6f;
		P->CockpitCameraOffset = FVector(10.f, -35.f, 135.f);
		P->ChaseArmLength = 720.f;
		P->ChaseSocketOffset = FVector(0.f, 0.f, 140.f);
		P->SteerInputScale = 0.9f;
		P->DeliveryBrakeToleranceScale = 1.2f;
		return P;
	}
	return nullptr;
}
