#include "World/ChileRouteActor.h"
#include "Blackline.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SplineComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "PhysicsEngine/BodySetup.h"
#include "Cargo/CargoSimulationComponent.h"
#include "Checkpoint/CheckpointController.h"
#include "Contracts/BlacklineContractSubsystem.h"
#include "Contracts/BlacklineDecisionSubsystem.h"
#include "EngineUtils.h"
#include "Pursuit/BlacklinePatrolCar.h"
#include "Pursuit/PursuitDirectorSubsystem.h"
#include "Data/CargoItemDataAsset.h"
#include "Data/ManifestDataAsset.h"
#include "Contracts/DeliveryZone.h"
#include "Contracts/WeatherDirector.h"
#include "World/BlacklineGuardPost.h"
#include "Core/BlacklineShapes.h"
#include "Engine/GameInstance.h"
#include "Blueprint/UserWidget.h"
#include "UI/BlacklineMinimapWidget.h"
#include "World/RoadsidePOI.h"
#include "World/TrafficCar.h"
#include "Vehicle/BlacklineVanPawn.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Engine/PostProcessVolume.h"
#include "Misc/CommandLine.h"
#include "UI/BlacklineIntroSubsystem.h"
#include "UI/BlacklineMinigameSubsystem.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#include "TimerManager.h"

namespace ChileRoutePrivate
{
	constexpr double MetersPerDegree = 111320.0;
	constexpr float HashCellCm = 10000.f;

	float SmoothStep01(float T)
	{
		T = FMath::Clamp(T, 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	/** Franja de la calzada: desde A hasta B (cm, lateral derecho positivo). */
	struct FStrip
	{
		float A;
		float B;
		FLinearColor Color;
		float ZOffset;
	};
}

namespace ChileRoutePrivate
{
	/** Colision explicita y completa: terreno y calzada son estaticos y bloquean todo. */
	void ApplySolidCollision(UProceduralMeshComponent* C)
	{
		C->bUseComplexAsSimpleCollision = true;
		C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		C->SetCollisionObjectType(ECC_WorldStatic);
		C->SetCollisionResponseToAllChannels(ECR_Block);
		C->SetMobility(EComponentMobility::Static); // movible+sin simular = cuerpo cinematico: la malla no frena al furgon
	}
}

AChileRouteActor::AChileRouteActor()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	SetRootComponent(Root);

	Route = CreateDefaultSubobject<USplineComponent>(TEXT("Route"));
	Route->SetupAttachment(Root);
	Route->SetMobility(EComponentMobility::Static);

	RoadMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("RoadMesh"));
	RoadMesh->SetupAttachment(Root);
	RoadMesh->bUseAsyncCooking = false; // el furgon no debe caer a traves de una malla aun sin cocinar
	RoadMesh->SetCollisionProfileName(TEXT("BlockAll"));
	ChileRoutePrivate::ApplySolidCollision(RoadMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		CollisionCube = CubeFinder.Object;
	}

	WaypointTable = TSoftObjectPtr<UDataTable>(FSoftObjectPath(TEXT("/Game/Data/DT_ChileWaypoints.DT_ChileWaypoints")));
	RouteMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Blackline/Materials/M_VertexColor.M_VertexColor")));

	ZoneCompression.Add(1, 100.f);
	ZoneCompression.Add(2, 100.f);
	ZoneCompression.Add(3, 100.f);
	ZoneCompression.Add(4, 25.f);
	ZoneCompression.Add(6, 1000.f); // Chile completo a 1:1000

	ZoneContracts.Add(1, FName(TEXT("C15")));
	ZoneContracts.Add(2, FName(TEXT("C01")));
	ZoneContracts.Add(3, FName(TEXT("C18")));
	ZoneContracts.Add(4, FName(TEXT("C21")));
	ZoneContracts.Add(5, FName(TEXT("C01"))); // circuito rectangular (modalidad Crazy Taxi)
	ZoneContracts.Add(6, FName(TEXT("C01"))); // Chile completo 1:1000

	DefaultBiomeStyles();
}

void AChileRouteActor::DefaultBiomeStyles()
{
	auto Make = [](float R, float G, float B, float Amp, float Ramp)
	{
		FChileBiomeStyle S;
		S.Color = FLinearColor(R, G, B, 1.f);
		S.HillAmplitudeCm = Amp;
		S.RampSlope = Ramp;
		return S;
	};
	BiomeStyles.Reset();
	BiomeStyles.Add(Make(0.34f, 0.25f, 0.15f, 6000.f, 0.05f));  // DesertCoast
	BiomeStyles.Add(Make(0.42f, 0.30f, 0.17f, 9000.f, 0.08f));  // DesertInterior
	BiomeStyles.Add(Make(0.25f, 0.22f, 0.12f, 7000.f, 0.06f));  // Semiarid
	BiomeStyles.Add(Make(0.10f, 0.17f, 0.06f, 3000.f, 0.03f));  // CentralValley
	BiomeStyles.Add(Make(0.04f, 0.12f, 0.05f, 5000.f, 0.04f));  // HumidSouth
	BiomeStyles.Add(Make(0.30f, 0.28f, 0.26f, 20000.f, 0.35f)); // Cordillera
}

void AChileRouteActor::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	// Se genera ANTES de que el GameMode haga aparecer al jugador: el PlayerStart ya estara en el inicio de la ruta
	// y el furgon nace ahi, sin teletransportes (que dejaban al vehiculo cayendo a traves del suelo).
	UWorld* World = GetWorld();
	if (bBuildOnBeginPlay && World && World->IsGameWorld())
	{
		// Zona: -zone=N la fuerza (pruebas); si no, la da el contrato actual de la campaña.
		int32 CmdZone = 0;
		FString CmdContract;
		const bool bForcedZone = FParse::Value(FCommandLine::Get(), TEXT("zone="), CmdZone);
		const bool bForcedContract = FParse::Value(FCommandLine::Get(), TEXT("contract="), CmdContract);
		bCampaignMode = !bForcedZone && !bForcedContract;
		if (bForcedZone)
		{
			ZoneId = CmdZone;
		}
		else if (UGameInstance* GI = GetGameInstance())
		{
			if (UBlacklineContractSubsystem* Contracts = GI->GetSubsystem<UBlacklineContractSubsystem>())
			{
				FBlacklineContractRow Row;
				const FName Id = bForcedContract ? FName(*CmdContract) : Contracts->GetCampaignContract();
				if (!Id.IsNone() && Contracts->GetContract(Id, Row))
				{
					ZoneId = UBlacklineContractSubsystem::ZoneForArc(Row.Arc);
					RoadWetness01 = GetDefault<AWeatherDirector>()->GetPreset(Row.WeatherType).Wetness01;
				}
			}
		}
		BuildZone();
		bBuiltInInit = bBuilt;
	}
}

void AChileRouteActor::BeginPlay()
{
	Super::BeginPlay();
	if (bBuildOnBeginPlay && !bBuiltInInit)
	{
		FParse::Value(FCommandLine::Get(), TEXT("zone="), ZoneId);
		BuildZone();
	}
	if (bBuilt && GetWorld() && GetWorld()->IsGameWorld())
	{
		static bool bNoticeShown = false;
		if (!bNoticeShown && bCampaignMode)
		{
			bNoticeShown = true;
			GetWorldTimerManager().SetTimer(NoticeTimer, this, &AChileRouteActor::ShowContentNotice, 13.f, false);
		}
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			EnableInput(PC);
			if (InputComponent)
			{
				GetWorldTimerManager().SetTimer(FallTimer, this, &AChileRouteActor::CheckFellOutOfWorld, 1.f, true, 3.f);
				if (FParse::Param(FCommandLine::Get(), TEXT("teleporttest")))
				{
					// Prueba automatica: a los 8 s manda el furgon al 30% de la ruta y el log muestra si llego.
					GetWorldTimerManager().SetTimer(TestTimer, FTimerDelegate::CreateLambda([this]()
					{
						FVector P;
						FRotator R;
						GetPointAtDistance(RouteLengthCm * 0.3f, LaneWidthCm * 0.5f, P, R);
						P.Z += 150.f;
						TeleportVan(Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0)), P, R);
					}), 8.f, false);
				}
				if (FParse::Param(FCommandLine::Get(), TEXT("autotest")))
				{
					// Prueba automatica completa: al 45% de la ruta y conduce solo (retén, persecución, entrega, final).
					GetWorldTimerManager().SetTimer(TestTimer, FTimerDelegate::CreateLambda([this]()
					{
						FVector P;
						FRotator R;
						GetPointAtDistance(RouteLengthCm * 0.45f, LaneWidthCm * 0.5f, P, R);
						P.Z += 150.f;
						TeleportVan(Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0)), P, R);
						GetWorldTimerManager().SetTimer(AutoPilotTimer, this, &AChileRouteActor::AutoPilotTick, 0.1f, true);
					}), 8.f, false);
				}
				{
					int32 VigN = -1;
					if (FParse::Value(FCommandLine::Get(), TEXT("-vignette="), VigN) && VigN >= 0 && VigN <= 3)
					{
						// Solo para ver una viñeta de final (0 Ruta Libre, 1 Lobo Solitario, 2 Pacto Amargo, 3 Linea Cortada).
						GetWorldTimerManager().SetTimer(TestTimer, FTimerDelegate::CreateLambda([this, VigN]()
						{
							if (UBlacklineDecisionSubsystem* Dec = GetGameInstance()->GetSubsystem<UBlacklineDecisionSubsystem>())
							{
								Dec->ShowEndingVignette(static_cast<EBlacklineEnding>(VigN));
							}
						}), 5.f, false);
					}
				}
				if (FParse::Param(FCommandLine::Get(), TEXT("showmg")))
				{
					// Solo para ver los 3 minijuegos en pantalla, sin bot: pestillos a los 5 s, sintonia a los 14 s, forcejeo a los 23 s.
					GetWorldTimerManager().SetTimer(TestTimer, FTimerDelegate::CreateLambda([this]()
					{
						if (UBlacklineMinigameSubsystem* MG = GetGameInstance()->GetSubsystem<UBlacklineMinigameSubsystem>()) { MG->Begin(); }
					}), 5.f, false);
					GetWorldTimerManager().SetTimer(TravelTimer, FTimerDelegate::CreateLambda([this]()
					{
						if (UBlacklineMinigameSubsystem* MG = GetGameInstance()->GetSubsystem<UBlacklineMinigameSubsystem>()) { MG->BeginTune(); }
					}), 14.f, false);
					GetWorldTimerManager().SetTimer(AutoPilotTimer, FTimerDelegate::CreateLambda([this]()
					{
						if (UBlacklineMinigameSubsystem* MG = GetGameInstance()->GetSubsystem<UBlacklineMinigameSubsystem>()) { MG->BeginStruggle(); }
					}), 23.f, false);
				}
				if (FParse::Param(FCommandLine::Get(), TEXT("minigametest")))
				{
					// Prueba del cableado de Sintonia y Corte (punto del informante) y Tiron y Contrapeso (arresto), con un bot que gana.
					GetWorldTimerManager().SetTimer(TestTimer, FTimerDelegate::CreateLambda([this]()
					{
						ABlacklineVanPawn* V = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
						for (ARoadsidePOI* P : POIs)
						{
							if (P && P->GetKind() == EPoiKind::Help && V)
							{
								P->TryInteract(V); // empieza Sintonia y Corte solo si es el punto del informante
								if (UBlacklineMinigameSubsystem* MG = GetGameInstance()->GetSubsystem<UBlacklineMinigameSubsystem>())
								{
									if (MG->IsActive()) { break; }
								}
							}
						}
						GetWorldTimerManager().SetTimer(AutoPilotTimer, FTimerDelegate::CreateLambda([this]()
						{
							if (UBlacklineMinigameSubsystem* MG = GetGameInstance()->GetSubsystem<UBlacklineMinigameSubsystem>())
							{
								if (MG->IsActive()) { MG->DebugAimForSuccess(); MG->Press(); }
							}
						}), 0.2f, true);
					}), 5.f, false);
					GetWorldTimerManager().SetTimer(TravelTimer, FTimerDelegate::CreateLambda([this]()
					{
						HandleArrest(); // empieza Tiron y Contrapeso
					}), 10.f, false);
					FTimerHandle Check;
					GetWorldTimerManager().SetTimer(Check, FTimerDelegate::CreateLambda([this]()
					{
						UE_LOG(LogBlackline, Log, TEXT("MINIGAMETEST: dilacion=%.2f arrestos=%d"), UGameplayStatics::GetGlobalTimeDilation(this), ArrestCount);
					}), 16.f, false);
				}
				if (FParse::Param(FCommandLine::Get(), TEXT("finaltest")))
				{
					// Prueba del final sin conducir: ayuda a los 4, llega al final, juega los 3 pestillos solo y registra el final elegido.
					GetWorldTimerManager().SetTimer(TestTimer, FTimerDelegate::CreateLambda([this]()
					{
						if (UGameInstance* GI = GetGameInstance())
						{
							if (UBlacklineDecisionSubsystem* Dec = GI->GetSubsystem<UBlacklineDecisionSubsystem>())
							{
								for (const TCHAR* Id : {TEXT("AYUDA_MECANICO"), TEXT("AYUDA_VENDEDORA"), TEXT("AYUDA_CAMIONERO"), TEXT("AYUDA_INFORMANTE")})
								{
									Dec->ApplyChoice(FName(Id));
								}
							}
						}
						BeginFinalDecision(0.8f);
						GetWorldTimerManager().SetTimer(TravelTimer, FTimerDelegate::CreateLambda([this]() { ResolveFinal(false); }), 2.f, false);
						GetWorldTimerManager().SetTimer(AutoPilotTimer, FTimerDelegate::CreateLambda([this]()
						{
							if (const UGameInstance* G2 = GetGameInstance())
							{
								if (UBlacklineMinigameSubsystem* MG = G2->GetSubsystem<UBlacklineMinigameSubsystem>())
								{
									if (MG->IsActive()) { MG->Press(); }
								}
							}
						}), 0.1f, true);
					}), 5.f, false);
				}
				InputComponent->BindKey(EKeys::H, IE_Pressed, this, &AChileRouteActor::ToggleHelp);
				InputComponent->BindKey(EKeys::T, IE_Pressed, this, &AChileRouteActor::CycleRadioStation);
				// Pantalla de inicio: solo actuan con el menu abierto, y no le quitan la tecla al furgon.
				for (const FKey& K : { EKeys::Up, EKeys::Gamepad_DPad_Up })
				{
					FInputKeyBinding& B = InputComponent->BindKey(K, IE_Pressed, this, &AChileRouteActor::MenuUp);
					B.bExecuteWhenPaused = true;
					B.bConsumeInput = false;
				}
				for (const FKey& K : { EKeys::Down, EKeys::Gamepad_DPad_Down })
				{
					FInputKeyBinding& B = InputComponent->BindKey(K, IE_Pressed, this, &AChileRouteActor::MenuDown);
					B.bExecuteWhenPaused = true;
					B.bConsumeInput = false;
				}
				InputComponent->BindKey(EKeys::Gamepad_DPad_Right, IE_Pressed, this, &AChileRouteActor::CycleRadioStation);
				// Pausa: Esc (o Options del mando); sigue funcionando con el juego en pausa.
				InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AChileRouteActor::TogglePause).bExecuteWhenPaused = true;
				InputComponent->BindKey(EKeys::Gamepad_Special_Left, IE_Pressed, this, &AChileRouteActor::TogglePause).bExecuteWhenPaused = true;
				InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &AChileRouteActor::RestartNow).bExecuteWhenPaused = true;
				InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AChileRouteActor::RestartNow).bExecuteWhenPaused = true;
				InputComponent->BindKey(EKeys::Gamepad_Special_Right, IE_Pressed, this, &AChileRouteActor::RestartNow).bExecuteWhenPaused = true;
				InputComponent->BindKey(EKeys::Gamepad_FaceButton_Bottom, IE_Pressed, this, &AChileRouteActor::RestartNow).bExecuteWhenPaused = true;
				InputComponent->BindKey(EKeys::P, IE_Pressed, this, &AChileRouteActor::ChooseCallPolice);
				InputComponent->BindKey(EKeys::Gamepad_FaceButton_Right, IE_Pressed, this, &AChileRouteActor::ChooseCallPolice);
				if (bCampaignMode)
				{
					InputComponent->BindKey(EKeys::F5, IE_Pressed, this, &AChileRouteActor::SelectPrevContract);
					InputComponent->BindKey(EKeys::F6, IE_Pressed, this, &AChileRouteActor::SelectNextContract);
				}
			}
		}
		if (bSpawnDecor)
		{
			SpawnDecor();
		}
		if (bSpawnRoadsidePlaces)
		{
			SpawnRoadsidePlaces();
		}
		if (bSpawnOncomingTraffic)
		{
			SpawnTraffic();
		}
		if (bCreateMinimap)
		{
			CreateMinimap();
		}
		SpawnCinematicLook();
		// Apertura: solo en campana nueva (o forzada con -intro); -zone / -contract la omiten para las pruebas.
		if (UGameInstance* IntroGI = GetGameInstance())
		{
			UBlacklineIntroSubsystem* Intro = IntroGI->GetSubsystem<UBlacklineIntroSubsystem>();
			const UBlacklineContractSubsystem* Camp = IntroGI->GetSubsystem<UBlacklineContractSubsystem>();
			const bool bForceIntro = FParse::Param(FCommandLine::Get(), TEXT("intro"));
			if (Intro && (bForceIntro || (bCampaignMode && Camp && Camp->GetCampaignIndex() == 0)))
			{
				Intro->TryStart(UGameplayStatics::GetPlayerController(this, 0), bForceIntro);
			}
		}
		if (bSpawnCheckpoint)
		{
			SpawnCheckpoint();
		}
		if (ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			Van->OnVanFlipped.AddUniqueDynamic(this, &AChileRouteActor::HandleVanFlipped);
		}
		if (bAutoStartContract)
		{
			StartZoneContract();
		}
		if (bEnableArrest)
		{
			GetWorldTimerManager().SetTimer(ArrestTimer, this, &AChileRouteActor::ArrestTick, 0.5f, true);
		}
	}
}

FText AChileRouteActor::GetZoneName() const
{
	switch (ZoneId)
	{
	case 1: return NSLOCTEXT("Blackline", "Zone1", "Norte: Arica - Copiapo");
	case 2: return NSLOCTEXT("Blackline", "Zone2", "Centro: Vallenar - Rancagua");
	case 3: return NSLOCTEXT("Blackline", "Zone3", "Sur: Talca - Puerto Montt");
	case 4: return NSLOCTEXT("Blackline", "Zone4", "Cordillera: Santiago - Paso");
	case 5: return NSLOCTEXT("Blackline", "Zone5", "Circuito Black Line");
	case 6: return NSLOCTEXT("Blackline", "Zone6", "Chile 1:1000: Arica - P. Montt");
	default: return FText::Format(NSLOCTEXT("Blackline", "ZoneN", "Zona {0}"), FText::AsNumber(ZoneId));
	}
}

void AChileRouteActor::GetPointAtDistance(float DistanceCm, float LateralCm, FVector& OutPos, FRotator& OutRot) const
{
	const float D = FMath::Clamp(DistanceCm, 0.f, RouteLengthCm);
	FVector Pos = Route->GetLocationAtDistanceAlongSpline(D, ESplineCoordinateSpace::World);
	FVector Dir = Route->GetDirectionAtDistanceAlongSpline(D, ESplineCoordinateSpace::World);
	Dir.Z = 0.f;
	Dir = Dir.GetSafeNormal();
	if (Dir.IsNearlyZero())
	{
		Dir = FVector::ForwardVector;
	}
	const FVector Right(-Dir.Y, Dir.X, 0.f);
	OutPos = Pos + Right * LateralCm;
	OutRot = Dir.Rotation();
}

float AChileRouteActor::GetProgress01(const FVector& WorldPos) const
{
	if (!Route || RouteLengthCm <= 1.f)
	{
		return 0.f;
	}
	const float Key = Route->FindInputKeyClosestToWorldLocation(WorldPos);
	return FMath::Clamp(Route->GetDistanceAlongSplineAtSplineInputKey(Key) / RouteLengthCm, 0.f, 1.f);
}

void AChileRouteActor::GetTrafficLocations(TArray<FVector>& Out) const
{
	Out.Reset();
	for (const ATrafficCar* Car : TrafficCars)
	{
		if (Car)
		{
			Out.Add(Car->GetActorLocation());
		}
	}
}

void AChileRouteActor::SpawnDecor()
{
	using namespace BlacklineShapes;
	if (!Route || RouteLengthCm < 20000.f)
	{
		return;
	}
	const FTransform Inv = GetActorTransform().Inverse();
	const float Side = LaneWidthCm + ShoulderWidthCm + 180.f;
	const float Step = DecorSpacingM * 100.f;
	int32 Index = 0;
	int32 Posters = 0;
	int32 Shrines = 0;
	for (float D = 3000.f; D < RouteLengthCm - 3000.f; D += Step, ++Index)
	{
		const bool bRight = (Index % 2 == 0);
		FVector Pos;
		FRotator Rot;
		GetPointAtDistance(D, bRight ? Side : -Side, Pos, Rot);
		const FVector L = Inv.TransformPosition(Pos);
		const FRotator R = (Inv.GetRotation() * Rot.Quaternion()).Rotator();
		USceneComponent* Root = GetRootComponent();

		if (Index % 3 == 2)
		{
			// Animita: casita blanca con techo azul y velas.
			Add(this, Root, EShape::Cube, L + FVector(0, 0, 28.f), R, FVector(0.7f, 0.7f, 0.56f), FLinearColor(0.85f, 0.85f, 0.82f));
			Add(this, Root, EShape::Cone, L + FVector(0, 0, 86.f), R, FVector(0.95f, 0.95f, 0.4f), FLinearColor(0.1f, 0.2f, 0.55f));
			Add(this, Root, EShape::Cylinder, L + R.RotateVector(FVector(36.f, -14.f, 12.f)), R, FVector(0.05f, 0.05f, 0.12f), FLinearColor(0.95f, 0.35f, 0.1f));
			Add(this, Root, EShape::Cylinder, L + R.RotateVector(FVector(36.f, 0.f, 12.f)), R, FVector(0.05f, 0.05f, 0.14f), FLinearColor(0.95f, 0.8f, 0.2f));
			Add(this, Root, EShape::Cylinder, L + R.RotateVector(FVector(36.f, 14.f, 12.f)), R, FVector(0.05f, 0.05f, 0.12f), FLinearColor(0.95f, 0.35f, 0.1f));
			++Shrines;
		}
		else
		{
			// Poste con el afiche «SE BUSCA: quiltro canela» (panel claro, mas gastado a medida que avanza la ruta).
			const float Age = FMath::Clamp(D / RouteLengthCm, 0.f, 1.f);
			const FLinearColor Paper = FMath::Lerp(FLinearColor(0.9f, 0.88f, 0.75f), FLinearColor(0.5f, 0.45f, 0.35f), Age);
			Add(this, Root, EShape::Cylinder, L + FVector(0, 0, 110.f), R, FVector(0.07f, 0.07f, 2.2f), FLinearColor(0.12f, 0.1f, 0.08f));
			Add(this, Root, EShape::Cube, L + R.RotateVector(FVector(-8.f, 0.f, 190.f)), R, FVector(0.02f, 0.7f, 0.95f), Paper);
			Add(this, Root, EShape::Sphere, L + R.RotateVector(FVector(-10.f, 0.f, 200.f)), R, FVector(0.02f, 0.22f, 0.22f), FLinearColor(0.75f, 0.45f, 0.15f)); // el quiltro canela, como mancha
			++Posters;
		}
	}
	UE_LOG(LogBlackline, Log, TEXT("ChileRoute: decoracion chilena: %d afiches y %d animitas."), Posters, Shrines);
}

void AChileRouteActor::SpawnRoadsidePlaces()
{
	UWorld* World = GetWorld();
	const float Lateral = 2000.f; // centro de la explanada: borde interior a 7 m del eje (pasada la berma)
	const TArray<TPair<float, EPoiKind>> Places = {{GasStationAt01, EPoiKind::GasStation}, {RestaurantAt01, EPoiKind::Restaurant}};
	for (const TPair<float, EPoiKind>& P : Places)
	{
		FVector Pos;
		FRotator Rot;
		GetPointAtDistance(RouteLengthCm * P.Key, Lateral, Pos, Rot);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ARoadsidePOI* POI = World->SpawnActor<ARoadsidePOI>(ARoadsidePOI::StaticClass(), Pos - FVector(0, 0, RoadBedDropCm), FRotator(0.f, Rot.Yaw, 0.f), Params);
		if (POI)
		{
			POI->BuildFor(P.Value);
			POIs.Add(POI);
		}
	}
	// Puntos de ayuda (decisiones morales): auto varado al borde, a la izquierda del eje para no tapar bencinera ni restaurante.
	if (GetDefault<UBlacklineContractSettings>()->bEnableDecisions)
	{
		static const TCHAR* Ids[] = {TEXT("AYUDA_MECANICO"), TEXT("AYUDA_VENDEDORA"), TEXT("AYUDA_CAMIONERO"), TEXT("AYUDA_INFORMANTE")};
		static const TCHAR* Labels[] = {TEXT("Mecanico varado"), TEXT("Vendedora sin transporte"), TEXT("Camionero con la carga suelta"), TEXT("Hombre pide ayuda")};
		for (int32 i = 0; i < HelpPointsAt01.Num() && i < 4; ++i)
		{
			FVector Pos;
			FRotator Rot;
			GetPointAtDistance(RouteLengthCm * HelpPointsAt01[i], Lateral, Pos, Rot);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (ARoadsidePOI* Help = World->SpawnActor<ARoadsidePOI>(ARoadsidePOI::StaticClass(), Pos - FVector(0, 0, RoadBedDropCm), FRotator(0.f, Rot.Yaw, 0.f), Params))
			{
				Help->BuildHelp(FName(Ids[i]), Labels[i]);
				POIs.Add(Help);
			}
		}
	}
	UE_LOG(LogBlackline, Log, TEXT("ChileRoute: %d lugares junto a la ruta."), POIs.Num());
}

void AChileRouteActor::SpawnTraffic()
{
	UWorld* World = GetWorld();
	static const FLinearColor Colors[] = {
		FLinearColor(0.7f, 0.05f, 0.05f), FLinearColor(0.1f, 0.2f, 0.6f), FLinearColor(0.75f, 0.75f, 0.78f),
		FLinearColor(0.08f, 0.08f, 0.09f), FLinearColor(0.85f, 0.7f, 0.1f), FLinearColor(0.1f, 0.4f, 0.15f)};

	for (int32 i = 0; i < TrafficCount; ++i)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ATrafficCar* Car = World->SpawnActor<ATrafficCar>(ATrafficCar::StaticClass(), GetActorLocation(), FRotator::ZeroRotator, Params);
		if (!Car)
		{
			continue;
		}
		Car->SetBodyColor(Colors[FMath::RandRange(0, UE_ARRAY_COUNT(Colors) - 1)]);
		RespawnCarAhead(Car);
		TrafficCars.Add(Car);
	}
	World->GetTimerManager().SetTimer(TrafficTimer, this, &AChileRouteActor::UpdateTraffic, 0.05f, true);
	UE_LOG(LogBlackline, Log, TEXT("ChileRoute: %d autos en sentido contrario."), TrafficCars.Num());
}

void AChileRouteActor::RespawnCarAhead(ATrafficCar* Car)
{
	const float Max = FMath::Max(TrafficSpawnAheadMinCm + 1.f, TrafficSpawnAheadMaxCm);
	float D = VanDistanceCm + FMath::FRandRange(TrafficSpawnAheadMinCm, Max);
	D = FMath::Min(D, FMath::Max(0.f, RouteLengthCm - 1500.f));
	Car->RouteDistanceCm = D;
	Car->SpeedCmPerSec = FMath::FRandRange(TrafficMinSpeedKmh, FMath::Max(TrafficMinSpeedKmh, TrafficMaxSpeedKmh)) * 27.78f;
}

void AChileRouteActor::UpdateTraffic()
{
	const float Dt = 0.05f;
	if (++TrafficTick % 5 == 0)
	{
		if (const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			const float Key = Route->FindInputKeyClosestToWorldLocation(Pawn->GetActorLocation());
			VanDistanceCm = Route->GetDistanceAlongSplineAtSplineInputKey(Key);
		}
	}

	for (ATrafficCar* Car : TrafficCars)
	{
		if (!Car)
		{
			continue;
		}
		Car->RouteDistanceCm -= Car->SpeedCmPerSec * Dt;
		if (Car->RouteDistanceCm < 500.f || Car->RouteDistanceCm < VanDistanceCm - TrafficDespawnBehindCm)
		{
			RespawnCarAhead(Car);
		}
		FVector Pos;
		FRotator Rot;
		GetPointAtDistance(Car->RouteDistanceCm, -LaneWidthCm * 0.5f, Pos, Rot);
		Rot.Yaw += 180.f; // viene hacia el jugador
		Car->SetActorLocationAndRotation(Pos + FVector(0, 0, 60.f), Rot, false, nullptr, ETeleportType::None);

		// Choque: cerca en planta y a la misma altura. Frena al furgon, dana la carga y la banda pierde paciencia.
		if (TrafficHitCooldown <= 0.f && !bEndingShown)
		{
			ABlacklineVanPawn* HitVan = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
			// En el marco del auto: choque real solo si se solapan las cajas (largo ~460, ancho ~200), no al cruzarse en carriles vecinos.
			const FVector Local = HitVan ? Car->GetActorTransform().InverseTransformPosition(HitVan->GetActorLocation()) : FVector(1e6f);
			if (HitVan && FMath::Abs(Local.X) < 460.f && FMath::Abs(Local.Y) < 200.f && FMath::Abs(Local.Z) < 250.f)
			{
				TrafficHitCooldown = 4.f;
				if (UPrimitiveComponent* VanBody = Cast<UPrimitiveComponent>(HitVan->GetRootComponent()))
				{
					VanBody->SetPhysicsLinearVelocity(VanBody->GetPhysicsLinearVelocity() * 0.25f);
					VanBody->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
				}
				if (UGameInstance* HitGI = GetGameInstance())
				{
					if (UBlacklineContractSubsystem* HitContracts = HitGI->GetSubsystem<UBlacklineContractSubsystem>())
					{
						HitContracts->AddDogWellbeing(-0.05f);
					}
				}
				HitVan->ShowHudMessage(NSLOCTEXT("Blackline", "TrafficHit", "CHOQUE con un auto. Frenaste en seco y La Cofradia se enoja."), 4.f);
				RespawnCarAhead(Car);
			}
		}
	}
	TrafficHitCooldown = FMath::Max(0.f, TrafficHitCooldown - Dt);
}

void AChileRouteActor::StartZoneContract()
{
	UGameInstance* GI = GetGameInstance();
	UBlacklineContractSubsystem* Contracts = GI ? GI->GetSubsystem<UBlacklineContractSubsystem>() : nullptr;
	FName Id = ZoneContracts.FindRef(ZoneId);
	FString Cmd;
	if (FParse::Value(FCommandLine::Get(), TEXT("contract="), Cmd) && !Cmd.IsEmpty())
	{
		Id = FName(*Cmd);
	}
	else if (bCampaignMode && Contracts && !Contracts->GetCampaignContract().IsNone())
	{
		Id = Contracts->GetCampaignContract(); // campaña: el contrato que toca
	}
	if (Id.IsNone() || !Contracts)
	{
		return;
	}

	CreditsAtContractStart = Contracts->GetCredits();
	bEndingShown = false;
	if (Contracts->StartContract(Id))
	{
		Contracts->OnContractFinished.AddUniqueDynamic(this, &AChileRouteActor::HandleContractFinished);
		Contracts->OnDogWellbeingChanged.AddUniqueDynamic(this, &AChileRouteActor::HandleDogWellbeingChanged);

		// Plazo: el largo de la ruta a velocidad media, con margen.
		const float Seconds = (RouteLengthCm / 100.f) / (DeadlineAverageSpeedKmh / 3.6f) * DeadlineMargin;
		Contracts->StartDeadline(Seconds);

		FBlacklineContractRow Row;
		if (Contracts->GetContract(Id, Row))
		{
			ActiveArc = Row.Arc;
			if (ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
			{
				Van->ShowHudMessage(FText::Format(NSLOCTEXT("Blackline", "ContractStarted", "{0}: {1}"), Row.BrokerName, Row.Briefing), 12.f);
			}
		}
	}
}

void AChileRouteActor::HandleDogWellbeingChanged(float Wellbeing01)
{
	ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Van || bEndingShown)
	{
		return;
	}
	if (Wellbeing01 <= 0.f)
	{
		bEndingShown = true;
		Van->ShowHudMessage(NSLOCTEXT("Blackline", "EndBad", "FIN: La Cofradia perdio la paciencia y corto la comunicacion. Pancito ya no volvera a la cabina.  [ENTER: nueva partida]"), 38.f);
			ScheduleNewRun();
	}
	else if (Wellbeing01 < 0.3f)
	{
		Van->ShowHudMessage(NSLOCTEXT("Blackline", "DogLow", "La paciencia de La Cofradia se agota. Si no entregas a tiempo, Pancito paga."), 6.f);
	}
}

void AChileRouteActor::HandleDeliveryMinigameResult(bool bSuccess)
{
	UGameInstance* GI = GetGameInstance();
	UBlacklineMinigameSubsystem* MG = GI ? GI->GetSubsystem<UBlacklineMinigameSubsystem>() : nullptr;
	if (!MG || PendingMinigameContract.IsNone() || bAwaitingDecision)
	{
		return;
	}
	MG->OnFinished.RemoveDynamic(this, &AChileRouteActor::HandleDeliveryMinigameResult);
	const FName Contract = PendingMinigameContract;
	PendingMinigameContract = NAME_None;
	if (UBlacklineDecisionSubsystem* Dec = GI->GetSubsystem<UBlacklineDecisionSubsystem>())
	{
		switch (MG->GetMode())
		{
		case EMinigameMode::Tune:      Dec->ApplyChoice(FName(bSuccess ? TEXT("SABOTEAR_RADIO_OK") : TEXT("SABOTEAR_RADIO_FALLO"))); break;
		case EMinigameMode::Struggle:  Dec->ApplyChoice(FName(bSuccess ? TEXT("FORCEJEO_OK") : TEXT("FORCEJEO_FALLO"))); break;
		default:                       Dec->ApplyChoice(FName(bSuccess ? TEXT("PORTON_OK") : TEXT("PORTON_FALLO"))); break;
		}
	}
	if (ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Van->ShowHudMessage(bSuccess ? NSLOCTEXT("Blackline", "HouseOk", "Lo logras. La Cofradia no se da cuenta.") : NSLOCTEXT("Blackline", "HouseFail", "Falla. Dejas rastro y La Cofradia sospecha."), 4.f);
	}
	HandleContractFinished(Contract); // sigue la entrega normal (prueba de vida y siguiente encargo)
}

void AChileRouteActor::HandleContractFinished(FName ContractID)
{
	UGameInstance* GI = GetGameInstance();
	const UBlacklineContractSubsystem* Contracts = GI ? GI->GetSubsystem<UBlacklineContractSubsystem>() : nullptr;
	ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Contracts || !Van || bEndingShown)
	{
		return;
	}

	const int32 Earned = Contracts->GetCredits() - CreditsAtContractStart;
	const float Dog = Contracts->GetDogWellbeing01();
	if (Earned <= 0)
	{
		Van->ShowHudMessage(NSLOCTEXT("Blackline", "ContractFailed", "ENCARGO FALLIDO: la carga se perdio. La Cofradia no perdona. Reintento en 10 s."), 10.f);
		if (bCampaignMode)
		{
			GetWorldTimerManager().SetTimer(TravelTimer, this, &AChileRouteActor::RetryContract, 10.f, false);
		}
		return;
	}

	// Minijuego en la casa de la mision (circulo de entrega), solo en los encargos que lo piden.
	if (GetDefault<UBlacklineContractSettings>()->bEnableMinigames && !MinigamesPlayed.Contains(ContractID))
	{
		const FName* Kind = GetDefault<UBlacklineContractSettings>()->ContractMinigames.Find(ContractID);
		UBlacklineMinigameSubsystem* MG = GI ? GI->GetSubsystem<UBlacklineMinigameSubsystem>() : nullptr;
		if (Kind && MG && !MG->IsActive())
		{
			MinigamesPlayed.Add(ContractID);
			PendingMinigameContract = ContractID;
			MG->OnFinished.RemoveDynamic(this, &AChileRouteActor::HandleDeliveryMinigameResult);
			MG->OnFinished.AddDynamic(this, &AChileRouteActor::HandleDeliveryMinigameResult);
			const FString K = Kind->ToString();
			if (K == TEXT("sintonia"))
			{
				Van->ShowHudMessage(NSLOCTEXT("Blackline", "HouseTune", "LA CASA: corta la radio de La Cofradia. Alinea el dial (A / D o flechas) y corta con ENTER."), 6.f);
				MG->BeginTune();
			}
			else if (K == TEXT("forcejeo"))
			{
				Van->ShowHudMessage(NSLOCTEXT("Blackline", "HouseStruggle", "LA CASA: un guardia te agarra. Contrarresta el tiron con A / D y da el remate con ENTER."), 6.f);
				MG->BeginStruggle();
			}
			else
			{
				Van->ShowHudMessage(NSLOCTEXT("Blackline", "HouseLatch", "LA CASA: el porton tiene 3 pestillos. Detén el marcador en la zona verde con ENTER."), 6.f);
				MG->Begin();
			}
			return;
		}
	}

	FText Proof;
	switch (ActiveArc)
	{
	case 1: Proof = NSLOCTEXT("Blackline", "Proof1", "PRUEBA DE VIDA: ladridos por la radio. Es Pancito. El Ingeniero corta la llamada."); break;
	case 2: Proof = NSLOCTEXT("Blackline", "Proof2", "PRUEBA DE VIDA: una foto de Pancito, la oreja caida, mirando a camara. La Anticuaria sonrie en el mensaje."); break;
	case 3: Proof = NSLOCTEXT("Blackline", "Proof3", "PRUEBA DE VIDA: Pancito duerme sobre una manta. Detras se oye viento de desierto: es una pista."); break;
	case 4: Proof = NSLOCTEXT("Blackline", "Proof4", "PRUEBA DE VIDA: un aullido lejano y lluvia en un techo. El Capataz: \"Falta poco, Salinas\"."); break;
	default:
		if (Contracts->IsLastCampaignContract())
		{
			BeginFinalDecision(Dog);
			return;
		}
		Proof = NSLOCTEXT("Blackline", "Proof5", "PRUEBA DE VIDA: la voz de Pancito, floja, por una radio a pilas. El Comandante: \"Ya casi, Salinas. No te desvies\".");
		break;
	}
	Van->ShowHudMessage(FText::Format(NSLOCTEXT("Blackline", "DeliveredStory", "{0}  (+{1} viaticos, paciencia de La Cofradia {2}%)"),
		Proof, FText::AsNumber(Earned), FText::AsNumber(FMath::RoundToInt(Dog * 100.f))), 12.f);

	// Campaña: tras la prueba de vida, la banda manda el siguiente encargo (cambia de zona si hace falta).
	if (bCampaignMode)
	{
		GetWorldTimerManager().SetTimer(TravelTimer, this, &AChileRouteActor::TravelToNextContract, 12.f, false);
	}
}

void AChileRouteActor::AutoPilotTick()
{
	ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
	UChaosWheeledVehicleMovementComponent* Move = Van ? Cast<UChaosWheeledVehicleMovementComponent>(Van->GetVehicleMovementComponent()) : nullptr;
	if (!Move || !Route)
	{
		return;
	}
	const float Key = Route->FindInputKeyClosestToWorldLocation(Van->GetActorLocation());
	const float D = Route->GetDistanceAlongSplineAtSplineInputKey(Key);
	FVector Target;
	FRotator Unused;
	GetPointAtDistance(D + 2500.f, LaneWidthCm * 0.5f, Target, Unused);
	const FVector ToTarget = (Target - Van->GetActorLocation()).GetSafeNormal2D();
	const float Yaw = FMath::FindDeltaAngleDegrees(static_cast<float>(Van->GetActorRotation().Yaw), static_cast<float>(ToTarget.Rotation().Yaw));
	const float Speed = Van->GetSpeedKmh();
	Move->SetSteeringInput(FMath::Clamp(Yaw / 25.f, -1.f, 1.f));
	Move->SetThrottleInput(Speed < 55.f ? 1.f : 0.f);
	Move->SetBrakeInput(Speed > 65.f ? 0.5f : 0.f);
	if (++AutoPilotCount % 20 == 0)
	{
		UE_LOG(LogBlackline, Log, TEXT("AutoTest: progreso %.1f%% v=%.0f km/h yaw=%.0f"), D / FMath::Max(1.f, RouteLengthCm) * 100.f, Speed, Yaw);
	}
}

void AChileRouteActor::TeleportVan(ABlacklineVanPawn* Van, const FVector& Pos, const FRotator& Rot)
{
	if (!Van)
	{
		return;
	}
	UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Van->GetRootComponent());
	if (Body)
	{
		Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
		Body->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	}
	// Un cuerpo simulado ignora el teletransporte del actor: hay que mover tambien el cuerpo fisico.
	Van->SetActorLocationAndRotation(Pos, Rot, false, nullptr, ETeleportType::TeleportPhysics);
	if (Body)
	{
		Body->SetAllPhysicsPosition(Pos);
		Body->SetAllPhysicsRotation(Rot);
		Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
		Body->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		Body->WakeAllRigidBodies();
	}
	UE_LOG(LogBlackline, Log, TEXT("ChileRoute: furgon movido a %s (ahora en %s)"), *Pos.ToString(), *Van->GetActorLocation().ToString());
}

void AChileRouteActor::CheckFellOutOfWorld()
{
	ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Van || !Route)
	{
		return;
	}
	float MinZ = TNumericLimits<float>::Max();
	for (int32 i = 0; i < Route->GetNumberOfSplinePoints(); ++i)
	{
		MinZ = FMath::Min(MinZ, static_cast<float>(Route->GetLocationAtSplinePoint(i, ESplineCoordinateSpace::World).Z));
	}
	if (Van->GetActorLocation().Z < MinZ - 3000.f)
	{
		UE_LOG(LogBlackline, Log, TEXT("ChileRoute: el furgon cayo bajo el mundo (z=%.0f, ruta desde z=%.0f)."), Van->GetActorLocation().Z, MinZ);
		HandleVanFlipped();
	}
}

void AChileRouteActor::HandleVanFlipped()
{
	ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Van)
	{
		return;
	}

	FVector Pos;
	FRotator Rot;
	if (bRespawnAtRouteStart)
	{
		const FTransform Start = GetStartTransform();
		Pos = Start.GetLocation();
		Rot = Start.Rotator();
	}
	else
	{
		const float Key = Route->FindInputKeyClosestToWorldLocation(Van->GetActorLocation());
		GetPointAtDistance(Route->GetDistanceAlongSplineAtSplineInputKey(Key), LaneWidthCm * 0.5f, Pos, Rot);
		Pos.Z += 150.f;
	}
	Rot.Pitch = 0.f;
	Rot.Roll = 0.f;

	TeleportVan(Van, Pos, Rot);
	Van->ShowHudMessage(bRespawnAtRouteStart
		? NSLOCTEXT("Blackline", "FlipStart", "Volcaste. Vuelves al inicio de la ruta; el plazo sigue corriendo.")
		: NSLOCTEXT("Blackline", "FlipHere", "Volcaste. Te devuelven a la carretera; el plazo sigue corriendo."), 6.f);
	UE_LOG(LogBlackline, Log, TEXT("ChileRoute: furgon volcado, repuesto en %s"), *Pos.ToString());
}

void AChileRouteActor::SpawnCheckpoint()
{
	UWorld* World = GetWorld();
	FVector Pos;
	FRotator Rot;
	GetPointAtDistance(RouteLengthCm * CheckpointAt01, 0.f, Pos, Rot);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Checkpoint = World->SpawnActor<ACheckpointController>(ACheckpointController::StaticClass(), Pos + FVector(0, 0, 100.f), FRotator(0.f, Rot.Yaw, 0.f), Params);
	if (Checkpoint)
	{
		Checkpoint->OnCheckpointStateChanged.AddUniqueDynamic(this, &AChileRouteActor::HandleCheckpointState);
		Checkpoint->OnInspectionVerdict.AddUniqueDynamic(this, &AChileRouteActor::HandleCheckpointVerdict);
		GuardPost = World->SpawnActor<ABlacklineGuardPost>(ABlacklineGuardPost::StaticClass(), Pos, FRotator(0.f, Rot.Yaw, 0.f), Params);
		UE_LOG(LogBlackline, Log, TEXT("ChileRoute: reten en %.0f%% de la ruta."), CheckpointAt01 * 100.f);
	}
}

void AChileRouteActor::HandleCheckpointState(ECheckpointState OldState, ECheckpointState NewState)
{
	if (NewState == ECheckpointState::Inspecting)
	{
		if (ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			Van->ShowHudMessage(NSLOCTEXT("Blackline", "CheckpointStop", "RETEN: el guardia pide los papeles. Mantente quieto."), 4.f);
		}
		// El conductor entrega el manifiesto tras un momento de tension.
		GetWorldTimerManager().SetTimer(ManifestTimer, this, &AChileRouteActor::PresentContractManifest, 1.5f, false);
	}
}

void AChileRouteActor::PresentContractManifest()
{
	UGameInstance* GI = GetGameInstance();
	const UBlacklineContractSubsystem* Contracts = GI ? GI->GetSubsystem<UBlacklineContractSubsystem>() : nullptr;
	const ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
	FBlacklineContractRow Row;
	if (!Checkpoint || !Contracts || !Van || !Contracts->HasActiveContract() || !Contracts->GetContract(Contracts->GetActiveContractId(), Row))
	{
		return;
	}

	// Manifiesto falsificado: declara casi la masa real y oculta parte de la firma EM. Calidad segun el nivel exigido.
	const float RealMass = Van->Cargo ? Van->Cargo->GetTotalCargoMassKg() : Row.CargoWeightKg;
	UCargoItemDataAsset* Declared = NewObject<UCargoItemDataAsset>(GetTransientPackage());
	Declared->ItemId = Row.ContractID;
	Declared->DisplayName = Row.CargoDisplayName;
	Declared->MassKg = RealMass * FMath::FRandRange(0.92f, 1.0f);
	Declared->ContrabandSignature01 = Row.EMSignature * 0.5f;
	KeepAlive.Add(Declared);

	UManifestDataAsset* Manifest = NewObject<UManifestDataAsset>(GetTransientPackage());
	Manifest->ManifestId = Row.ContractID;
	Manifest->CompanyName = Row.BrokerName;
	Manifest->Notes = Row.CoverStoryManifest;
	Manifest->ForgeryQuality01 = FMath::Clamp(static_cast<float>(Row.RequiredManifestLevel) / 3.f + FMath::FRandRange(-0.2f, 0.15f), 0.15f, 1.f);
	FManifestLine Line;
	Line.Item = TSoftObjectPtr<UCargoItemDataAsset>(Declared);
	Line.Quantity = 1;
	Manifest->DeclaredCargo.Add(Line);
	KeepAlive.Add(Manifest);

	Checkpoint->PresentManifest(Manifest);
}

void AChileRouteActor::HandleCheckpointVerdict(EInspectionVerdict Verdict, float Suspicion01)
{
	ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Van)
	{
		return;
	}
	const FText Pct = FText::AsNumber(FMath::RoundToInt(Suspicion01 * 100.f));
	if (GuardPost)
	{
		GuardPost->SetBarrierOpen(Verdict == EInspectionVerdict::CleanPass);
	}
	switch (Verdict)
	{
	case EInspectionVerdict::CleanPass:
		Van->ShowHudMessage(FText::Format(NSLOCTEXT("Blackline", "VerdictClean", "RETEN: papeles en regla. Puedes pasar. (sospecha {0}%)"), Pct), 6.f);
		break;
	case EInspectionVerdict::SecondaryInspection:
		Van->ShowHudMessage(FText::Format(NSLOCTEXT("Blackline", "VerdictSecond", "RETEN: inspeccion secundaria. No te muevas. (sospecha {0}%)"), Pct), 6.f);
		break;
	case EInspectionVerdict::PursuitAlert:
		Van->ShowHudMessage(FText::Format(NSLOCTEXT("Blackline", "VerdictPursuit", "¡TE DESCUBRIERON! Huye y apaga motor y luces para enfriar el rastro. Si te atrapan, Pancito paga. (sospecha {0}%)"), Pct), 9.f);
		if (UGameInstance* GI = GetGameInstance())
		{
			if (UBlacklineContractSubsystem* Contracts = GI->GetSubsystem<UBlacklineContractSubsystem>())
			{
				Contracts->AddDogWellbeing(-0.10f);
			}
		}
		break;
	}
}

void AChileRouteActor::ArrestTick()
{
	const UPursuitDirectorSubsystem* Pursuit = UPursuitDirectorSubsystem::Get(this);
	ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Pursuit || !Van || Pursuit->GetState() != EPursuitState::Hunting || GetWorld()->GetTimeSeconds() < ArrestGraceUntil)
	{
		ArrestSeconds = 0.f;
		return;
	}
	if (const UGameInstance* MGI = GetGameInstance())
	{
		if (const UBlacklineMinigameSubsystem* MG = MGI->GetSubsystem<UBlacklineMinigameSubsystem>())
		{
			if (MG->IsActive()) { return; }
		}
	}

	int32 Near = 0;
	for (TActorIterator<ABlacklinePatrolCar> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist(It->GetActorLocation(), Van->GetActorLocation()) < ArrestRadiusCm)
		{
			++Near;
		}
	}

	if (Van->GetSpeedKmh() < ArrestSpeedKmh && Near >= ArrestMinPatrols)
	{
		ArrestSeconds += 0.5f;
		if (ArrestSeconds >= ArrestHoldSeconds)
		{
			ArrestSeconds = 0.f;
			HandleArrest();
		}
		else
		{
			Van->ShowHudMessage(FText::Format(NSLOCTEXT("Blackline", "Surrounded", "TE RODEAN - arresto en {0} s. ¡Acelera!"),
				FText::AsNumber(FMath::Max(1, FMath::CeilToInt(ArrestHoldSeconds - ArrestSeconds)))), 0.8f);
		}
	}
	else
	{
		ArrestSeconds = FMath::Max(0.f, ArrestSeconds - 0.5f);
	}
}

void AChileRouteActor::HandleStruggleResult(bool bSuccess)
{
	UGameInstance* GI = GetGameInstance();
	UBlacklineMinigameSubsystem* MG = GI ? GI->GetSubsystem<UBlacklineMinigameSubsystem>() : nullptr;
	if (!MG || MG->GetMode() != EMinigameMode::Struggle)
	{
		return;
	}
	MG->OnFinished.RemoveDynamic(this, &AChileRouteActor::HandleStruggleResult);
	if (bSuccess)
	{
		if (UPursuitDirectorSubsystem* Pursuit = UPursuitDirectorSubsystem::Get(this))
		{
			Pursuit->StopPursuit();
		}
		if (Checkpoint)
		{
			Checkpoint->ResetCheckpoint();
		}
		ArrestSeconds = 0.f;
		ArrestGraceUntil = GetWorld()->GetTimeSeconds() + 10.0;
		if (UBlacklineDecisionSubsystem* Dec = GI->GetSubsystem<UBlacklineDecisionSubsystem>())
		{
			Dec->ApplyChoice(FName(TEXT("FORCEJEO_OK")));
		}
		if (ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			Van->ShowHudMessage(NSLOCTEXT("Blackline", "StruggleOk", "TE ZAFAS: das un tiron, sales de entre los policias y arrancas. La Cofradia se entera."), 6.f);
		}
	}
	else
	{
		bSkipStruggle = true;
		HandleArrest();
	}
}

void AChileRouteActor::HandleArrest()
{
	ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
	UGameInstance* GI = GetGameInstance();
	UBlacklineContractSubsystem* Contracts = GI ? GI->GetSubsystem<UBlacklineContractSubsystem>() : nullptr;
	if (!Van || !Contracts)
	{
		return;
	}
	if (!bSkipStruggle && GetDefault<UBlacklineContractSettings>()->bEnableMinigames && GetDefault<UBlacklineContractSettings>()->bArrestStruggle)
	{
		if (UBlacklineMinigameSubsystem* MG = GI->GetSubsystem<UBlacklineMinigameSubsystem>())
		{
			if (!MG->IsActive())
			{
				// Forcejeo: contrarresta el tiron y da el golpe de remate para zafarte.
				MG->OnFinished.RemoveDynamic(this, &AChileRouteActor::HandleStruggleResult);
				MG->OnFinished.AddDynamic(this, &AChileRouteActor::HandleStruggleResult);
				Van->ShowHudMessage(NSLOCTEXT("Blackline", "StruggleHint", "TE AGARRAN: contrarresta el tiron con A / D para mantener la barra en la banda; cuando se llene, golpe de remate con ENTER."), 6.f);
				MG->BeginStruggle();
			}
			return;
		}
	}
	bSkipStruggle = false;
	++ArrestCount;

	if (UPursuitDirectorSubsystem* Pursuit = UPursuitDirectorSubsystem::Get(this))
	{
		Pursuit->StopPursuit();
	}
	if (Checkpoint)
	{
		Checkpoint->ResetCheckpoint();
	}

	// La policia confisca la carga (el contrato falla), se lleva parte de los viaticos y la banda pierde paciencia.
	Contracts->FinishContract(false);
	Contracts->AddCredits(-FMath::RoundToInt(static_cast<float>(Contracts->GetCredits()) * ArrestCreditsFraction));
	if (ArrestCount >= MaxArrests)
	{
		Contracts->AddDogWellbeing(-1.f); // demasiados antecedentes: la banda corta la comunicacion
	}

	// De vuelta al inicio de la ruta, parado y derecho.
	const FTransform Start = GetStartTransform();
	TeleportVan(Van, Start.GetLocation(), Start.Rotator());
	Van->ShowHudMessage(FText::Format(NSLOCTEXT("Blackline", "Arrested", "ARRESTADO: la policia confisca la carga y parte de tus viaticos. La Cofradia no esta contenta. (antecedente {0} de {1})"),
		FText::AsNumber(ArrestCount), FText::AsNumber(MaxArrests)), 10.f);
	UE_LOG(LogBlackline, Log, TEXT("ChileRoute: arresto %d/%d"), ArrestCount, MaxArrests);

	// Si aun hay paciencia, la banda te da otra carga y sigues.
	if (ArrestCount < MaxArrests)
	{
		FTimerHandle Restart;
		GetWorldTimerManager().SetTimer(Restart, this, &AChileRouteActor::StartZoneContract, 3.f, false);
	}
}

void AChileRouteActor::TravelToNextContract()
{
	UGameInstance* GI = GetGameInstance();
	UBlacklineContractSubsystem* Contracts = GI ? GI->GetSubsystem<UBlacklineContractSubsystem>() : nullptr;
	if (!Contracts || bEndingShown || !Contracts->AdvanceCampaign())
	{
		return;
	}
	FBlacklineContractRow Next;
	if (Contracts->GetContract(Contracts->GetCampaignContract(), Next))
	{
		if (ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			Van->ShowHudMessage(FText::Format(NSLOCTEXT("Blackline", "NextOrder", "NUEVO ENCARGO de {0}: {1}"), Next.BrokerName, Next.Title), 5.f);
		}
	}
	UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Blackline/Maps/L_ChileRoute")));
}

void AChileRouteActor::BeginFinalDecision(float Patience01)
{
	ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Van || bAwaitingDecision)
	{
		return;
	}
	bAwaitingDecision = true;
	bLatchGameDone = false;
	bLatchWon = true;
	DecisionPatience01 = Patience01;
	Van->ShowHudMessage(NSLOCTEXT("Blackline", "FinalDecision",
		"LLEGASTE. El Arriero espera con Pancito. DECIDE (15 s):  [P / Circulo] avisar a la policia   |   no hagas nada: entregar la carga a La Cofradia."), 15.f);
	GetWorldTimerManager().SetTimer(DecisionTimer, this, &AChileRouteActor::ResolveDeliver, 15.f, false);
}

void AChileRouteActor::HandleLatchResult(bool bSuccess)
{
	if (const UGameInstance* GI = GetGameInstance())
	{
		const UBlacklineMinigameSubsystem* MG = GI->GetSubsystem<UBlacklineMinigameSubsystem>();
		if (MG && MG->GetMode() != EMinigameMode::Latches) { return; }
	}
	if (!bAwaitingDecision) { return; }
	bLatchWon = bSuccess;
	ResolveFinal(false);
}

void AChileRouteActor::ChooseCallPolice()
{
	if (const UGameInstance* GI = GetGameInstance())
	{
		if (const UBlacklineMinigameSubsystem* MG = GI->GetSubsystem<UBlacklineMinigameSubsystem>())
		{
			if (MG->IsActive()) { return; }
		}
	}
	if (bAwaitingDecision)
	{
		ResolveFinal(true);
	}
}

void AChileRouteActor::ResolveFinal(bool bCallPolice)
{
	if (!bAwaitingDecision)
	{
		return;
	}
	if (!bCallPolice && !bLatchGameDone && GetDefault<UBlacklineContractSettings>()->bEnableMinigames && GetGameInstance())
	{
		if (UBlacklineMinigameSubsystem* MG = GetGameInstance()->GetSubsystem<UBlacklineMinigameSubsystem>())
		{
			// Antes del final: abrir la jaula de Pancito (3 pestillos, camara lenta).
			bLatchGameDone = true;
			GetWorldTimerManager().ClearTimer(DecisionTimer);
			MG->OnFinished.RemoveDynamic(this, &AChileRouteActor::HandleLatchResult);
			MG->OnFinished.AddDynamic(this, &AChileRouteActor::HandleLatchResult);
			if (ABlacklineVanPawn* V = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
			{
				V->ShowHudMessage(NSLOCTEXT("Blackline", "LatchHint", "LA JAULA DE PANCITO: detén el marcador en la zona verde (ENTER / Espacio / A). 3 pestillos, 6 segundos."), 6.f);
			}
			MG->Begin();
			return;
		}
	}
	bAwaitingDecision = false;
	bEndingShown = true;
	GetWorldTimerManager().ClearTimer(DecisionTimer);
	ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Van)
	{
		return;
	}

	FText Message;
	if (bCallPolice)
	{
		Message = (DecisionPatience01 >= 0.3f)
			? NSLOCTEXT("Blackline", "EndLawGood", "FINAL DE LA LEY: avisas a la policia. Llegan al escondite antes de que La Cofradia se mueva y Pancito sale a salvo. Tu declaras por el transporte y quedas con una causa abierta. FIN.")
			: NSLOCTEXT("Blackline", "EndLawLate", "FINAL DE LA LEY: avisas tarde. La Cofradia ya se fue, pero la policia sigue el rastro y encuentra a Pancito sano en una parcela. Tu quedas detenido por el transporte. FIN.");
	}
	else if (GetDefault<UBlacklineContractSettings>()->bEnableDecisions && GetGameInstance() && GetGameInstance()->GetSubsystem<UBlacklineDecisionSubsystem>())
	{
		// Los 4 finales segun decisiones tomadas en la ruta (Solidaridad, aliados) y el bienestar de Pancito.
		UGameInstance* GI = GetGameInstance();
		UBlacklineContractSubsystem* C = GI->GetSubsystem<UBlacklineContractSubsystem>();
		const float Dog = C ? FMath::Min(C->GetDogWellbeing01(), DecisionPatience01 >= 0.5f ? 1.f : 0.45f) : DecisionPatience01;
		const float DogAfter = bLatchWon ? Dog : Dog - 0.25f; // jaula mal abierta: Pancito sufre
		UBlacklineDecisionSubsystem* DecSub = GI->GetSubsystem<UBlacklineDecisionSubsystem>();
		const EBlacklineEnding Ending = DecSub->EvaluateEnding(DogAfter, true);
		DecSub->ShowEndingVignette(Ending);
		Message = UBlacklineDecisionSubsystem::EndingText(Ending);
	}
	else
	{
		Message = (DecisionPatience01 >= 0.5f)
			? NSLOCTEXT("Blackline", "EndGood", "RESCATE: el Arriero abre una puerta. Pancito corre a la cabina y se sube al asiento del copiloto. FIN.")
			: NSLOCTEXT("Blackline", "EndCost", "Llegas tarde: Pancito esta debil, pero vivo, y vuelve contigo. Final con costo. FIN.");
	}
	UE_LOG(LogBlackline, Log, TEXT("FINAL: %s"), *Message.ToString());
	Van->ShowHudMessage(FText::Format(NSLOCTEXT("Blackline", "EndWithRestart", "{0}  [ENTER: nueva partida]"), Message), 38.f);
	ScheduleNewRun();
}

void AChileRouteActor::ShowContentNotice()
{
	if (ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Van->ShowHudMessage(NSLOCTEXT("Blackline", "ContentNotice",
			"Obra de ficcion: personajes, empresas y policia son inventados. Contiene crimen, extorsion, un animal en peligro (sin daño mostrado) y luces intermitentes."), 10.f);
	}
}

void AChileRouteActor::SpawnCinematicLook()
{
	const UBlacklineContractSettings* Settings = GetDefault<UBlacklineContractSettings>();
	UWorld* World = GetWorld();
	if (!World || !Settings->bEnableCinematicLook || FParse::Param(FCommandLine::Get(), TEXT("nolook")))
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	APostProcessVolume* Volume = World->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FTransform::Identity, Params);
	if (!Volume)
	{
		return;
	}
	Volume->bUnbound = true;
	Volume->BlendWeight = 1.f;
	Volume->Priority = 100.f;

	const float K = FMath::Clamp(Settings->LookStrength, 0.f, 1.f);
	FPostProcessSettings& PP = Volume->Settings;

	// Tono frio de noche: menos rojo, mas azul; algo menos de color y mas contraste.
	PP.bOverride_ColorGain = true;
	PP.ColorGain = FMath::Lerp(FVector4(1.f, 1.f, 1.f, 1.f), FVector4(0.92f, 1.0f, 1.10f, 1.f), K);
	PP.bOverride_ColorSaturation = true;
	PP.ColorSaturation = FMath::Lerp(FVector4(1.f, 1.f, 1.f, 1.f), FVector4(0.92f, 0.92f, 0.92f, 1.f), K);
	PP.bOverride_ColorContrast = true;
	PP.ColorContrast = FMath::Lerp(FVector4(1.f, 1.f, 1.f, 1.f), FVector4(1.06f, 1.06f, 1.06f, 1.f), K);
	// Bordes oscuros, grano fino y brillo suave en las luces.
	PP.bOverride_VignetteIntensity = true;
	PP.VignetteIntensity = FMath::Lerp(0.4f, 0.8f, K);
	PP.bOverride_FilmGrainIntensity = true;
	PP.FilmGrainIntensity = FMath::Lerp(0.f, 0.3f, K);
	PP.bOverride_BloomIntensity = true;
	PP.BloomIntensity = FMath::Lerp(0.675f, 1.0f, K);
	UE_LOG(LogBlackline, Log, TEXT("Ambiente cinematografico activo (fuerza %.2f). -nolook lo apaga."), K);
}

void AChileRouteActor::MenuUp()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UBlacklineIntroSubsystem* Intro = GI->GetSubsystem<UBlacklineIntroSubsystem>())
		{
			Intro->MenuMove(-1);
		}
	}
}

void AChileRouteActor::MenuDown()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UBlacklineIntroSubsystem* Intro = GI->GetSubsystem<UBlacklineIntroSubsystem>())
		{
			Intro->MenuMove(1);
		}
	}
}

void AChileRouteActor::CycleRadioStation()
{
	UGameInstance* GI = GetGameInstance();
	UBlacklineContractSubsystem* Contracts = GI ? GI->GetSubsystem<UBlacklineContractSubsystem>() : nullptr;
	ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Contracts || !Van)
	{
		return;
	}
	const FString Label = Contracts->CycleStation();
	Van->ShowHudMessage(Label.IsEmpty() ? NSLOCTEXT("Blackline", "RadioOff", "Radio apagada")
		: FText::FromString(FString::Printf(TEXT("Radio: %s"), *Label)), 2.f);
}

void AChileRouteActor::ToggleHelp()
{
	UBlacklineMinimapWidget::bShowHelp = !UBlacklineMinimapWidget::bShowHelp;
}

void AChileRouteActor::TogglePause()
{
	if (UGameInstance* IntroGI = GetGameInstance())
	{
		if (UBlacklineIntroSubsystem* Intro = IntroGI->GetSubsystem<UBlacklineIntroSubsystem>())
		{
			if (Intro->IsPlaying())
			{
				Intro->Skip();
				return;
			}
			if (Intro->IsMenuOpen())
			{
				Intro->MenuBack(); // en la pantalla de inicio, Esc solo cierra CONTROLES
				return;
			}
		}
	}
	if (bEndingShown)
	{
		return;
	}
	const bool bPause = !UGameplayStatics::IsGamePaused(this);
	UGameplayStatics::SetGamePaused(this, bPause);
	if (ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Van->ShowHudMessage(bPause ? NSLOCTEXT("Blackline", "Paused", "PAUSA  -  ESC para continuar") : FText::GetEmpty(), bPause ? 3600.f : 0.1f);
	}
}

void AChileRouteActor::ScheduleNewRun()
{
	if (ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Van->FreezeForEnding();
	}
	if (UPursuitDirectorSubsystem* Pursuit = UPursuitDirectorSubsystem::Get(this))
	{
		Pursuit->StopPursuit(); // sin sirena ni patrullas durante el final
	}
	if (bCampaignMode)
	{
		GetWorldTimerManager().SetTimer(TravelTimer, this, &AChileRouteActor::RestartCampaign, 35.f, false);
	}
}

void AChileRouteActor::RestartCampaign()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UBlacklineContractSubsystem* Contracts = GI->GetSubsystem<UBlacklineContractSubsystem>())
		{
			Contracts->ResetCampaign();
		}
		if (UBlacklineDecisionSubsystem* Dec = GI->GetSubsystem<UBlacklineDecisionSubsystem>())
		{
			Dec->ResetDecisions();
		}
	}
	UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Blackline/Maps/L_ChileRoute")));
}

void AChileRouteActor::RestartNow()
{
	if (UGameInstance* IntroGI = GetGameInstance())
	{
		if (UBlacklineIntroSubsystem* Intro = IntroGI->GetSubsystem<UBlacklineIntroSubsystem>())
		{
			if (Intro->IsPlaying())
			{
				Intro->Skip();
				return;
			}
			if (Intro->IsMenuOpen())
			{
				Intro->MenuSelect();
				return;
			}
		}
	}
	if (UGameInstance* MGI = GetGameInstance())
	{
		if (UBlacklineMinigameSubsystem* MG = MGI->GetSubsystem<UBlacklineMinigameSubsystem>())
		{
			if (MG->IsActive())
			{
				MG->Press();
				return;
			}
		}
	}
	if (bEndingShown && bCampaignMode)
	{
		RestartCampaign();
	}
}

void AChileRouteActor::RetryContract()
{
	if (!bEndingShown)
	{
		UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Blackline/Maps/L_ChileRoute")));
	}
}

void AChileRouteActor::SelectPrevContract() { SelectContract(-1); }
void AChileRouteActor::SelectNextContract() { SelectContract(+1); }

void AChileRouteActor::SelectContract(int32 Delta)
{
	UGameInstance* GI = GetGameInstance();
	UBlacklineContractSubsystem* Contracts = GI ? GI->GetSubsystem<UBlacklineContractSubsystem>() : nullptr;
	if (!bCampaignMode || !Contracts || !Contracts->ShiftCampaign(Delta))
	{
		return;
	}
	UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Blackline/Maps/L_ChileRoute")));
}

void AChileRouteActor::CreateMinimap()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		return;
	}
	if (UBlacklineMinimapWidget* W = CreateWidget<UBlacklineMinimapWidget>(PC))
	{
		W->SetRoute(this);
		W->AddToViewport(50);
	}
}

void AChileRouteActor::MovePlayerStartToStart()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const FTransform Start = GetStartTransform();
	APlayerStart* Target = nullptr;
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		Target = *It;
		break;
	}
	if (!Target)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Target = World->SpawnActor<APlayerStart>(Start.GetLocation(), Start.Rotator(), Params);
	}
	else
	{
		Target->SetActorLocationAndRotation(Start.GetLocation(), Start.Rotator());
	}
	UE_LOG(LogBlackline, Log, TEXT("ChileRoute: PlayerStart movido al inicio de la zona %d (%s)."), ZoneId, *Start.GetLocation().ToString());
}

float AChileRouteActor::Fbm(float X, float Y) const
{
	float Sum = 0.f;
	float Amp = 1.f;
	float Freq = 1.f / 60000.f;
	float Norm = 0.f;
	const float Off = static_cast<float>(NoiseSeed) * 7.919f;
	for (int32 Octave = 0; Octave < 4; ++Octave)
	{
		Sum += Amp * FMath::PerlinNoise2D(FVector2D(X * Freq + Off, Y * Freq - Off));
		Norm += Amp;
		Amp *= 0.5f;
		Freq *= 2.f;
	}
	return Norm > 0.f ? Sum / Norm : 0.f;
}

void AChileRouteActor::ClearZone()
{
	for (UProceduralMeshComponent* C : TerrainChunks)
	{
		if (C)
		{
			C->DestroyComponent();
		}
	}
	TerrainChunks.Reset();
	if (RoadMesh)
	{
		RoadMesh->ClearAllMeshSections();
	}
	if (Route)
	{
		Route->ClearSplinePoints(true);
	}
	if (UWorld* W = GetWorld())
	{
		W->GetTimerManager().ClearTimer(TrafficTimer);
	}
	for (ATrafficCar* Car : TrafficCars)
	{
		if (Car)
		{
			Car->Destroy();
		}
	}
	TrafficCars.Reset();
	if (Checkpoint)
	{
		Checkpoint->Destroy();
		Checkpoint = nullptr;
		if (GuardPost)
		{
			GuardPost->Destroy();
			GuardPost = nullptr;
		}
	}
	for (ARoadsidePOI* P : POIs)
	{
		if (P)
		{
			P->Destroy();
		}
	}
	POIs.Reset();
	MapPoints.Reset();
	if (RoadCollisionISM)
	{
		RoadCollisionISM->DestroyComponent();
		RoadCollisionISM = nullptr;
	}
	if (SpawnedDelivery)
	{
		SpawnedDelivery->Destroy();
		SpawnedDelivery = nullptr;
	}
	bBuilt = false;
}

FTransform AChileRouteActor::GetStartTransform() const
{
	return StartLocal * GetActorTransform();
}

FTransform AChileRouteActor::GetEndTransform() const
{
	return EndLocal * GetActorTransform();
}

void AChileRouteActor::BuildZone()
{
	using namespace ChileRoutePrivate;
	const double T0 = FPlatformTime::Seconds();
	ClearZone();

	const bool bLoop = bEnableLoopZone && ZoneId == LoopZoneId;
	UDataTable* Table = WaypointTable.LoadSynchronous();
	if (ZoneId == FullChileZoneId && (bUseOsmWaypoints || FParse::Param(FCommandLine::Get(), TEXT("osm"))))
	{
		if (UDataTable* Osm = OsmWaypointTable.LoadSynchronous())
		{
			Table = Osm;
			UE_LOG(LogBlackline, Log, TEXT("ChileRoute: zona %d con waypoints OSM (%d filas)."), ZoneId, Osm->GetRowMap().Num());
		}
	}
	if (!Table && !bLoop)
	{
		UE_LOG(LogBlackline, Warning, TEXT("ChileRoute: no encuentro la tabla de waypoints."));
		return;
	}

	// --- Waypoints de la zona, ordenados por nombre de fila (Z2_01, Z2_02, ...).
	TArray<TPair<FName, FChileWaypointRow>> Points;
	if (Table && !bLoop)
	{
		Table->ForeachRow<FChileWaypointRow>(TEXT("ChileRoute"), [&](const FName& Key, const FChileWaypointRow& Row)
		{
			const bool bFullChile = bEnableFullChileZone && ZoneId == FullChileZoneId && Row.ZoneId >= 1 && Row.ZoneId <= 3;
			if (Row.ZoneId == ZoneId || bFullChile)
			{
				Points.Emplace(Key, Row);
			}
		});
	}

	// Circuito rectangular: puntos cada ~200 m sobre un rectangulo de esquinas redondeadas (sentido horario, parte a mitad del borde sur).
	TArray<FVector> LoopLocal;
	if (bLoop)
	{
		const float A = LoopLengthM * 50.f;  // semilargo (cm)
		const float B = LoopWidthM * 50.f;   // semiancho (cm)
		const float Rad = FMath::Clamp(LoopCornerRadiusM * 100.f, 3000.f, FMath::Min(A, B) - 100.f);
		const float Straight1 = A - Rad, SideLen = 2.f * (B - Rad), TopLen = 2.f * (A - Rad), Arc = PI * Rad * 0.5f;
		const float Seg[9] = { Straight1, Arc, SideLen, Arc, TopLen, Arc, SideLen, Arc, Straight1 };
		float Total = 0.f;
		for (float L : Seg) { Total += L; }
		const int32 N = FMath::Max(16, FMath::RoundToInt(Total / 20000.f));
		auto PointAt = [&](float Sd) -> FVector
		{
			int32 k = 0;
			while (k < 8 && Sd > Seg[k]) { Sd -= Seg[k]; ++k; }
			const float T = Seg[k] > 0.f ? Sd / Seg[k] : 0.f;
			const float Ang = T * HALF_PI;
			switch (k)
			{
			case 0: return FVector(Sd, -B, 0.f);
			case 1: return FVector(A - Rad + FMath::Sin(Ang) * Rad, -B + Rad - FMath::Cos(Ang) * Rad, 0.f);
			case 2: return FVector(A, -B + Rad + Sd, 0.f);
			case 3: return FVector(A - Rad + FMath::Cos(Ang) * Rad, B - Rad + FMath::Sin(Ang) * Rad, 0.f);
			case 4: return FVector(A - Rad - Sd, B, 0.f);
			case 5: return FVector(-A + Rad - FMath::Sin(Ang) * Rad, B - Rad + FMath::Cos(Ang) * Rad, 0.f);
			case 6: return FVector(-A, B - Rad - Sd, 0.f);
			case 7: return FVector(-A + Rad - FMath::Cos(Ang) * Rad, -B + Rad - FMath::Sin(Ang) * Rad, 0.f);
			default: return FVector(-A + Rad + Sd, -B, 0.f);
			}
		};
		for (int32 i = 0; i < N; ++i)
		{
			LoopLocal.Add(PointAt(Total * static_cast<float>(i) / static_cast<float>(N)));
			FChileWaypointRow Row;
			Row.ZoneId = ZoneId;
			Row.Biome = EChileBiome::CentralValley;
			Points.Emplace(FName(*FString::Printf(TEXT("L_%03d"), i)), Row);
		}
	}
	Points.Sort([](const TPair<FName, FChileWaypointRow>& A, const TPair<FName, FChileWaypointRow>& B)
	{
		return A.Key.LexicalLess(B.Key);
	});
	if (Points.Num() < 2)
	{
		UE_LOG(LogBlackline, Warning, TEXT("ChileRoute: la zona %d tiene %d waypoints (minimo 2)."), ZoneId, Points.Num());
		return;
	}

	// --- Proyeccion equirectangular comprimida. X = hacia el sur, Y = hacia el este, Z = altura * escala vertical.
	const float Compression = FMath::Max(1.f, ZoneCompression.FindRef(ZoneId) > 0.f ? ZoneCompression.FindRef(ZoneId) : 100.f);
	const double Lat0 = Points[0].Value.LatDeg;
	const double Lon0 = Points[0].Value.LonDeg;
	TArray<FVector> Local;
	for (const TPair<FName, FChileWaypointRow>& P : Points)
	{
		if (bLoop)
		{
			break;
		}
		const FChileWaypointRow& R = P.Value;
		const double X = (Lat0 - R.LatDeg) * MetersPerDegree * 100.0 / Compression;
		const double Y = (R.LonDeg - Lon0) * MetersPerDegree * FMath::Cos(FMath::DegreesToRadians((Lat0 + R.LatDeg) * 0.5)) * 100.0 / Compression;
		// A mayor compresion horizontal (1:1000) la altura se aplana igual, o las pendientes quedan 10 veces mas empinadas.
		const double ElevFactor = FMath::Min(1.0, 100.0 / Compression);
		Local.Add(FVector(X, Y, R.ElevationM * 100.0 * ElevationScale * ElevFactor));
	}

	if (bLoop)
	{
		Local = LoopLocal;
	}

	// --- Spline suave por los waypoints.
	Route->ClearSplinePoints(false);
	for (int32 i = 0; i < Local.Num(); ++i)
	{
		Route->AddSplinePoint(Local[i], ESplineCoordinateSpace::Local, false);
		Route->SetSplinePointType(i, ESplinePointType::Curve, false);
	}
	if (bLoop)
	{
		Route->SetClosedLoop(true, false);
	}
	Route->UpdateSpline();
	RouteLengthCm = Route->GetSplineLength();

	// --- Muestras a lo largo de la ruta con atributos de bioma interpolados.
	TArray<FRouteSample> Samples;
	const int32 Count = FMath::Max(2, FMath::CeilToInt(RouteLengthCm / RoadSampleSpacingCm) + 1);
	for (int32 i = 0; i < Count; ++i)
	{
		const float Dist = FMath::Min(RouteLengthCm, static_cast<float>(i) * RoadSampleSpacingCm);
		FRouteSample S;
		S.Pos = Route->GetLocationAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::Local);
		FVector Dir = Route->GetDirectionAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::Local);
		Dir.Z = 0.f;
		S.Dir = Dir.GetSafeNormal();
		if (S.Dir.IsNearlyZero())
		{
			S.Dir = FVector::ForwardVector;
		}

		const float Key = Route->GetInputKeyValueAtDistanceAlongSpline(Dist);
		const int32 Idx = FMath::Clamp(FMath::FloorToInt(Key), 0, Points.Num() - 2);
		const float Alpha = FMath::Clamp(Key - static_cast<float>(Idx), 0.f, 1.f);
		const FChileBiomeStyle& A = BiomeStyles[FMath::Clamp(static_cast<int32>(Points[Idx].Value.Biome), 0, BiomeStyles.Num() - 1)];
		const FChileBiomeStyle& B = BiomeStyles[FMath::Clamp(static_cast<int32>(Points[Idx + 1].Value.Biome), 0, BiomeStyles.Num() - 1)];
		S.Color = FMath::Lerp(A.Color, B.Color, Alpha);
		S.Amplitude = FMath::Lerp(A.HillAmplitudeCm, B.HillAmplitudeCm, Alpha);
		S.Ramp = FMath::Lerp(A.RampSlope, B.RampSlope, Alpha);
		Samples.Add(S);
	}

	MapPoints.Reset();
	for (int32 i = 0; i < Samples.Num(); i += 4)
	{
		MapPoints.Add(GetActorTransform().TransformPosition(Samples[i].Pos));
	}
	MapPoints.Add(GetActorTransform().TransformPosition(Samples.Last().Pos));

	const FVector Right0(-Samples[0].Dir.Y, Samples[0].Dir.X, 0.f);
	StartLocal = FTransform(Samples[0].Dir.Rotation(), Samples[0].Pos + Right0 * (LaneWidthCm * 0.5f) + FVector(0, 0, 150.f));
	// En el circuito el circulo de entrega va a LoopDeliveryAt01 de la vuelta (el final seria el mismo inicio).
	const FRouteSample& Last = bLoop ? Samples[FMath::Clamp(FMath::RoundToInt(LoopDeliveryAt01 * (Samples.Num() - 1)), 1, Samples.Num() - 2)] : Samples.Last();
	const FVector RightN(-Last.Dir.Y, Last.Dir.X, 0.f);
	EndLocal = FTransform(Last.Dir.Rotation(), Last.Pos + RightN * (LaneWidthCm * 0.5f));

	BuildRoadMesh(Samples);
	BuildRoadCollisionSlabs(Samples);
	BuildTerrain(Samples);
	bBuilt = true;

	UE_LOG(LogBlackline, Log, TEXT("ChileRoute: zona %d (%d waypoints, 1:%.0f): %.1f km de ruta, %d chunks de terreno, %.0f ms."),
		ZoneId, Points.Num(), Compression, RouteLengthCm / 100000.f, TerrainChunks.Num(), (FPlatformTime::Seconds() - T0) * 1000.0);

	if (bSpawnDeliveryZoneAtEnd && GetWorld() && GetWorld()->IsGameWorld())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FTransform End = GetEndTransform();
		SpawnedDelivery = GetWorld()->SpawnActor<ADeliveryZone>(ADeliveryZone::StaticClass(), End.GetLocation() + FVector(0, 0, 150.f), End.Rotator(), Params);
	}

	if (GetWorld() && GetWorld()->IsGameWorld())
	{
		MovePlayerStartToStart();
	}

	if (bTeleportPlayerToStart && GetWorld() && GetWorld()->IsGameWorld())
	{
		TeleportTries = 0;
		TeleportPlayerToStart();
	}
}

void AChileRouteActor::TeleportPlayerToStart()
{
	APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pawn)
	{
		if (++TeleportTries < 20)
		{
			GetWorldTimerManager().SetTimer(TeleportTimer, this, &AChileRouteActor::TeleportPlayerToStart, 0.25f, false);
		}
		return;
	}
	const FTransform Start = GetStartTransform();

	// Diagnostico: ¿hay colision bajo el inicio? (traza hacia abajo + mallas de colision cocinadas)
	{
		FHitResult Hit;
		const FVector From = Start.GetLocation() + FVector(0, 0, 500.f);
		const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, From, From - FVector(0, 0, 20000.f), ECC_WorldStatic);
		const UBodySetup* RoadBody = RoadMesh ? RoadMesh->GetBodySetup() : nullptr;
		UE_LOG(LogBlackline, Log, TEXT("ChileRoute diag: traza=%d en %s (%s) | calzada trimesh=%d fisica=%d | chunks=%d"),
			bHit ? 1 : 0, bHit ? *Hit.ImpactPoint.ToString() : TEXT("-"),
			bHit && Hit.GetComponent() ? *Hit.GetComponent()->GetName() : TEXT("-"),
			RoadBody ? RoadBody->TriMeshGeometries.Num() : -1,
			RoadMesh && RoadMesh->IsPhysicsStateCreated() ? 1 : 0, TerrainChunks.Num());
	}

	Pawn->TeleportTo(Start.GetLocation(), Start.Rotator(), false, true);
	if (UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Pawn->GetRootComponent()))
	{
		if (Body->IsSimulatingPhysics())
		{
			Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
			Body->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		}
	}
	UE_LOG(LogBlackline, Log, TEXT("ChileRoute: jugador en el inicio de la zona %d (%s)."), ZoneId, *Start.GetLocation().ToString());
}

void AChileRouteActor::BuildRoadMesh(const TArray<FRouteSample>& Samples)
{
	using namespace ChileRoutePrivate;

	const float L = LaneWidthCm;
	const float S = LaneWidthCm + ShoulderWidthCm;
	// Calzada mojada: mas oscura y fria; la berma tambien se oscurece.
	const FLinearColor Asphalt = FMath::Lerp(FLinearColor(0.025f, 0.025f, 0.03f, 1.f), FLinearColor(0.007f, 0.009f, 0.017f, 1.f), RoadWetness01);
	const FLinearColor Shoulder = FMath::Lerp(FLinearColor(0.16f, 0.14f, 0.11f, 1.f), FLinearColor(0.09f, 0.085f, 0.08f, 1.f), RoadWetness01);
	const FLinearColor Yellow(0.9f, 0.65f, 0.0f, 1.f);
	const FLinearColor White(0.85f, 0.85f, 0.85f, 1.f);
	const TArray<FStrip> Strips = {
		{-S, -L, Shoulder, 0.f},
		{L, S, Shoulder, 0.f},
		{-L, L, Asphalt, 1.f},
		{-18.f, -6.f, Yellow, 3.f},
		{6.f, 18.f, Yellow, 3.f},
		{-L + 10.f, -L + 22.f, White, 3.f},
		{L - 22.f, L - 10.f, White, 3.f},
	};

	TArray<FVector> V;
	TArray<int32> Tri;
	TArray<FVector> N;
	TArray<FVector2D> UV;
	TArray<FLinearColor> C;
	TArray<FProcMeshTangent> Tan;

	for (int32 i = 0; i + 1 < Samples.Num(); ++i)
	{
		const FRouteSample& P0 = Samples[i];
		const FRouteSample& P1 = Samples[i + 1];
		const FVector R0(-P0.Dir.Y, P0.Dir.X, 0.f);
		const FVector R1(-P1.Dir.Y, P1.Dir.X, 0.f);
		for (const FStrip& Strip : Strips)
		{
			const int32 Base = V.Num();
			V.Add(P0.Pos + R0 * Strip.A + FVector(0, 0, Strip.ZOffset));
			V.Add(P0.Pos + R0 * Strip.B + FVector(0, 0, Strip.ZOffset));
			V.Add(P1.Pos + R1 * Strip.B + FVector(0, 0, Strip.ZOffset));
			V.Add(P1.Pos + R1 * Strip.A + FVector(0, 0, Strip.ZOffset));
			for (int32 k = 0; k < 4; ++k)
			{
				N.Add(FVector::UpVector);
				UV.Add(FVector2D(0, 0));
				C.Add(Strip.Color);
			}
			Tri.Append({Base, Base + 3, Base + 2, Base, Base + 2, Base + 1});
		}
	}

	ChileRoutePrivate::ApplySolidCollision(RoadMesh);
	RoadMesh->CreateMeshSection_LinearColor(0, V, Tri, N, UV, C, Tan, true);
	if (UMaterialInterface* Mat = RouteMaterial.LoadSynchronous())
	{
		RoadMesh->SetMaterial(0, Mat);
	}
}

void AChileRouteActor::BuildRoadCollisionSlabs(const TArray<FRouteSample>& Samples)
{
	if (!CollisionCube || Samples.Num() < 2)
	{
		UE_LOG(LogBlackline, Warning, TEXT("ChileRoute: sin cubo de colision; la ruta depende solo de la colision procedural."));
		return;
	}

	RoadCollisionISM = NewObject<UInstancedStaticMeshComponent>(this);
	RoadCollisionISM->SetStaticMesh(CollisionCube);
	RoadCollisionISM->SetMobility(EComponentMobility::Static);
	RoadCollisionISM->SetupAttachment(GetRootComponent());
	RoadCollisionISM->SetCollisionProfileName(TEXT("BlockAll"));
	RoadCollisionISM->SetCastShadow(false);
	RoadCollisionISM->SetHiddenInGame(true);
	RoadCollisionISM->RegisterComponent();

	const float RoadWidth = 2.f * (LaneWidthCm + ShoulderWidthCm);
	const float WideWidth = 2.f * FlatRadiusCm;
	const float Thick = 100.f;
	TArray<FTransform> Instances;
	for (int32 i = 0; i + 1 < Samples.Num(); ++i)
	{
		const FVector& A = Samples[i].Pos;
		const FVector& B = Samples[i + 1].Pos;
		const FVector Delta = B - A;
		const float Len = static_cast<float>(Delta.Size()) + 40.f; // solape entre losas
		const FQuat Rot = Delta.GetSafeNormal().ToOrientationQuat();
		const FVector Mid = (A + B) * 0.5;
		// Losa de la calzada y bermas: la cara superior queda a la altura de la calzada.
		Instances.Add(FTransform(Rot, Mid - Rot.GetUpVector() * (Thick * 0.5f), FVector(Len / 100.f, RoadWidth / 100.f, Thick / 100.f)));
		// Losa ancha a la altura del terreno plano (RoadBedDrop mas abajo).
		Instances.Add(FTransform(Rot, Mid - Rot.GetUpVector() * (Thick * 0.5f + RoadBedDropCm), FVector(Len / 100.f, WideWidth / 100.f, Thick / 100.f)));
	}
	RoadCollisionISM->AddInstances(Instances, false, false);
	UE_LOG(LogBlackline, Log, TEXT("ChileRoute: %d losas de colision bajo la calzada."), Instances.Num());
}

void AChileRouteActor::BuildTerrain(const TArray<FRouteSample>& Samples)
{
	using namespace ChileRoutePrivate;

	// --- Indice espacial de muestras para hallar el camino mas cercano.
	TMap<FIntPoint, TArray<int32>> Hash;
	FVector2D Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
	FVector2D Max(-TNumericLimits<double>::Max(), -TNumericLimits<double>::Max());
	for (int32 i = 0; i < Samples.Num(); ++i)
	{
		const FVector& P = Samples[i].Pos;
		Hash.FindOrAdd(FIntPoint(FMath::FloorToInt(P.X / HashCellCm), FMath::FloorToInt(P.Y / HashCellCm))).Add(i);
		Min.X = FMath::Min(Min.X, P.X);
		Min.Y = FMath::Min(Min.Y, P.Y);
		Max.X = FMath::Max(Max.X, P.X);
		Max.Y = FMath::Max(Max.Y, P.Y);
	}
	const int32 MaxRing = FMath::CeilToInt(TerrainHalfWidthCm / HashCellCm) + 1;

	auto FindNearest = [&](double X, double Y, int32& OutIdx, float& OutDist) -> bool
	{
		const int32 CX = FMath::FloorToInt(X / HashCellCm);
		const int32 CY = FMath::FloorToInt(Y / HashCellCm);
		float Best = TNumericLimits<float>::Max();
		int32 BestIdx = INDEX_NONE;
		for (int32 R = 0; R <= MaxRing; ++R)
		{
			for (int32 DX = -R; DX <= R; ++DX)
			{
				for (int32 DY = -R; DY <= R; ++DY)
				{
					if (FMath::Max(FMath::Abs(DX), FMath::Abs(DY)) != R)
					{
						continue;
					}
					if (const TArray<int32>* Cell = Hash.Find(FIntPoint(CX + DX, CY + DY)))
					{
						for (int32 Idx : *Cell)
						{
							const float D = static_cast<float>(FVector2D::Distance(FVector2D(X, Y), FVector2D(Samples[Idx].Pos.X, Samples[Idx].Pos.Y)));
							if (D < Best)
							{
								Best = D;
								BestIdx = Idx;
							}
						}
					}
				}
			}
			if (BestIdx != INDEX_NONE && Best <= static_cast<float>(R) * HashCellCm)
			{
				break;
			}
		}
		OutIdx = BestIdx;
		OutDist = Best;
		return BestIdx != INDEX_NONE && Best <= TerrainHalfWidthCm;
	};

	// --- Rejilla global de alturas.
	const float Cell = TerrainCellCm;
	const double OriginX = FMath::FloorToDouble((Min.X - TerrainHalfWidthCm) / Cell) * Cell;
	const double OriginY = FMath::FloorToDouble((Min.Y - TerrainHalfWidthCm) / Cell) * Cell;
	const int32 NX = FMath::CeilToInt((Max.X + TerrainHalfWidthCm - OriginX) / Cell) + 1;
	const int32 NY = FMath::CeilToInt((Max.Y + TerrainHalfWidthCm - OriginY) / Cell) + 1;

	TArray<float> H;
	TArray<uint8> Valid;
	TArray<FLinearColor> Col;
	H.Init(0.f, NX * NY);
	Valid.Init(0, NX * NY);
	Col.Init(FLinearColor::Black, NX * NY);

	for (int32 j = 0; j < NY; ++j)
	{
		for (int32 i = 0; i < NX; ++i)
		{
			const double X = OriginX + i * Cell;
			const double Y = OriginY + j * Cell;
			int32 Idx;
			float D;
			const int32 K = j * NX + i;
			if (!FindNearest(X, Y, Idx, D))
			{
				continue;
			}
			const FRouteSample& S = Samples[Idx];
			const float T = SmoothStep01((D - FlatRadiusCm) / FMath::Max(1.f, RampRadiusCm - FlatRadiusCm));
			const float Noise = Fbm(static_cast<float>(X), static_cast<float>(Y));
			const float Hill = Noise * S.Amplitude + S.Ramp * FMath::Max(0.f, D - FlatRadiusCm);
			H[K] = static_cast<float>(S.Pos.Z) - RoadBedDropCm + T * Hill;
			Valid[K] = 1;
			const float Tint = 0.85f + 0.15f * Fbm(static_cast<float>(X) * 3.f, static_cast<float>(Y) * 3.f);
			Col[K] = FLinearColor(S.Color.R * Tint, S.Color.G * Tint, S.Color.B * Tint, 1.f);
		}
	}

	// --- Chunks de 64x64 celdas con colision.
	constexpr int32 ChunkCells = 64;
	UMaterialInterface* Mat = RouteMaterial.LoadSynchronous();
	for (int32 CY0 = 0; CY0 < NY - 1; CY0 += ChunkCells)
	{
		for (int32 CX0 = 0; CX0 < NX - 1; CX0 += ChunkCells)
		{
			const int32 I1 = FMath::Min(CX0 + ChunkCells, NX - 1);
			const int32 J1 = FMath::Min(CY0 + ChunkCells, NY - 1);
			const int32 WI = I1 - CX0 + 1;
			const int32 WJ = J1 - CY0 + 1;

			TArray<FVector> V;
			TArray<FVector> N;
			TArray<FVector2D> UV;
			TArray<FLinearColor> C;
			TArray<int32> Tri;
			V.Reserve(WI * WJ);

			for (int32 j = CY0; j <= J1; ++j)
			{
				for (int32 i = CX0; i <= I1; ++i)
				{
					const int32 K = j * NX + i;
					V.Add(FVector(OriginX + i * Cell, OriginY + j * Cell, H[K]));
					const float Hx0 = H[j * NX + FMath::Max(i - 1, 0)];
					const float Hx1 = H[j * NX + FMath::Min(i + 1, NX - 1)];
					const float Hy0 = H[FMath::Max(j - 1, 0) * NX + i];
					const float Hy1 = H[FMath::Min(j + 1, NY - 1) * NX + i];
					N.Add(FVector(-(Hx1 - Hx0) / (2.f * Cell), -(Hy1 - Hy0) / (2.f * Cell), 1.f).GetSafeNormal());
					UV.Add(FVector2D(0, 0));
					C.Add(Col[K]);
				}
			}

			for (int32 j = 0; j < WJ - 1; ++j)
			{
				for (int32 i = 0; i < WI - 1; ++i)
				{
					const int32 GI = CX0 + i;
					const int32 GJ = CY0 + j;
					if (!(Valid[GJ * NX + GI] && Valid[GJ * NX + GI + 1] && Valid[(GJ + 1) * NX + GI] && Valid[(GJ + 1) * NX + GI + 1]))
					{
						continue;
					}
					const int32 A = j * WI + i;
					const int32 B = A + 1;
					const int32 Cc = A + WI;
					const int32 D = Cc + 1;
					Tri.Append({A, Cc, D, A, D, B});
				}
			}
			if (Tri.Num() == 0)
			{
				continue;
			}

			UProceduralMeshComponent* Chunk = NewObject<UProceduralMeshComponent>(this);
			Chunk->bUseAsyncCooking = false;
			Chunk->SetMobility(EComponentMobility::Static);
			Chunk->SetupAttachment(GetRootComponent());
			Chunk->RegisterComponent();
			Chunk->SetCollisionProfileName(TEXT("BlockAll"));
			ChileRoutePrivate::ApplySolidCollision(Chunk);
			TArray<FProcMeshTangent> Tan;
			Chunk->CreateMeshSection_LinearColor(0, V, Tri, N, UV, C, Tan, true);
			if (Mat)
			{
				Chunk->SetMaterial(0, Mat);
			}
			TerrainChunks.Add(Chunk);
		}
	}
}
