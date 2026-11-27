#include "UI/BlacklineMinimapWidget.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Cargo/CargoSimulationComponent.h"
#include "Contracts/BlacklineContractSubsystem.h"
#include "Engine/GameInstance.h"
#include "Vehicle/BlacklineVanPawn.h"
#include "UI/BlacklineIntroSubsystem.h"
#include "UI/BlacklineMinigameSubsystem.h"
#include "Contracts/BlacklineDecisionSubsystem.h"
#include "Misc/ConfigCacheIni.h"
#include "Data/BlacklineVehicleProfile.h"
#include "World/ChileRouteActor.h"
#include "World/RoadsidePOI.h"

void UBlacklineMinimapWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ForceVolatile(true); // se repinta cada cuadro: sigue al furgon
}

int32 UBlacklineMinimapWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	int32 Layer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

	// Apertura en video: pantalla completa, por encima de todo.
	if (const UGameInstance* IntroGI = GetGameInstance())
	{
		if (UBlacklineIntroSubsystem* Intro = IntroGI->GetSubsystem<UBlacklineIntroSubsystem>())
		{
			Intro->CheckTimeout();
			if (Intro->IsPlaying())
			{
				const FVector2f Screen = AllottedGeometry.GetLocalSize();
				const FSlateBrush* Black = FCoreStyle::Get().GetBrush("GenericWhiteBox");
				FSlateDrawElement::MakeBox(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(Screen, FSlateLayoutTransform(FVector2f::ZeroVector)), Black, ESlateDrawEffect::None, FLinearColor::Black);
				float W = Screen.X, H = W * 9.f / 16.f;
				if (H > Screen.Y) { H = Screen.Y; W = H * 16.f / 9.f; }
				++Layer;
				FSlateDrawElement::MakeBox(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(FVector2f((Screen.X - W) * 0.5f, (Screen.Y - H) * 0.5f))),
					Intro->GetBrush(), ESlateDrawEffect::None, FLinearColor::White);
				++Layer;
				FSlateDrawElement::MakeText(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(FVector2f(300.f, 24.f), FSlateLayoutTransform(FVector2f(Screen.X - 250.f, Screen.Y - 34.f))),
					FString(TEXT("ENTER: saltar")), FCoreStyle::GetDefaultFontStyle("Bold", 12), ESlateDrawEffect::None, FLinearColor(0.8f, 0.8f, 0.8f, 0.8f));
				return Layer + 1;
			}
			if (Intro->IsMenuOpen())
			{
				const FVector2f Screen = AllottedGeometry.GetLocalSize();
				const FSlateBrush* White = FCoreStyle::Get().GetBrush("GenericWhiteBox");
				auto Rect = [&](const FVector2f& Pos, const FVector2f& Size, const FSlateBrush* B, const FLinearColor& C)
				{
					FSlateDrawElement::MakeBox(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(Pos)), B, ESlateDrawEffect::None, C);
				};
				auto Centered = [&](const FString& Str, float Y, int32 Size, const FLinearColor& C, const TCHAR* Style)
				{
					const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(Style, Size);
					const TSharedRef<FSlateFontMeasure> Meas = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
					const FVector2f TS = FVector2f(Meas->Measure(Str, Font));
					FSlateDrawElement::MakeText(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(TS + FVector2f(20.f, 10.f), FSlateLayoutTransform(FVector2f((Screen.X - TS.X) * 0.5f, Y))),
						Str, Font, ESlateDrawEffect::None, C);
				};

				Rect(FVector2f::ZeroVector, Screen, White, FLinearColor::Black);
				if (const FSlateBrush* Back = Intro->GetBackdropBrush())
				{
					// Imagen de fondo a pantalla completa (recortada, sin deformar).
					const FVector2f Img = FVector2f(Back->ImageSize);
					const float Sc = FMath::Max(Screen.X / Img.X, Screen.Y / Img.Y);
					const FVector2f Sz = Img * Sc;
					Rect((Screen - Sz) * 0.5f, Sz, Back, FLinearColor(0.55f, 0.55f, 0.6f, 1.f));
				}
				++Layer;
				Rect(FVector2f::ZeroVector, Screen, White, FLinearColor(0.f, 0.f, 0.f, 0.55f));
				++Layer;

				Centered(TEXT("BLACKLINE"), Screen.Y * 0.14f, 86, FLinearColor(0.96f, 0.91f, 0.78f, 1.f), TEXT("Bold"));
				Centered(TEXT("N I G H T   H A U L"), Screen.Y * 0.14f + 100.f, 28, FLinearColor(0.89f, 0.63f, 0.24f, 1.f), TEXT("Bold"));

				if (Intro->IsControlsOpen())
				{
					const FLinearColor Dim(0.88f, 0.88f, 0.92f, 0.95f);
					const float Y0 = Screen.Y * 0.46f;
					Centered(TEXT("CONTROLES"), Y0 - 44.f, 22, FLinearColor(0.89f, 0.63f, 0.24f, 1.f), TEXT("Bold"));
					Centered(TEXT("W / S  acelerar y frenar      A / D  girar      Espacio  freno de mano      V  camara"), Y0, 17, Dim, TEXT("Regular"));
					Centered(TEXT("L  luces      I  motor      J  inhibidor      E  interactuar      R  volver a la carretera"), Y0 + 28.f, 17, Dim, TEXT("Regular"));
					Centered(TEXT("T  radio      H  ocultar ayuda      P  avisar a la policia      Esc  pausa"), Y0 + 56.f, 17, Dim, TEXT("Regular"));
					Centered(TEXT("Mando: R2 / L2 acelerar y frenar   stick girar   Cuadrado freno   Triangulo camara"), Y0 + 96.f, 17, Dim, TEXT("Regular"));
					Centered(TEXT("ENTER o Esc: volver"), Y0 + 150.f, 15, FLinearColor(0.7f, 0.7f, 0.75f, 0.9f), TEXT("Regular"));
				}
				else
				{
					static const TCHAR* Items[4] = { TEXT("NUEVA PARTIDA"), TEXT("VER APERTURA"), TEXT("CONTROLES"), TEXT("SALIR") };
					for (int32 i = 0; i < 4; ++i)
					{
						const bool bSel = (i == Intro->GetMenuIndex());
						const FString Label = bSel ? FString::Printf(TEXT(">  %s  <"), Items[i]) : FString(Items[i]);
						Centered(Label, Screen.Y * 0.50f + i * 52.f, bSel ? 30 : 24,
							bSel ? FLinearColor(1.f, 0.93f, 0.7f, 1.f) : FLinearColor(0.7f, 0.72f, 0.78f, 0.9f), TEXT("Bold"));
					}
					Centered(TEXT("Flechas arriba / abajo: elegir      ENTER: aceptar"), Screen.Y - 70.f, 14, FLinearColor(0.7f, 0.7f, 0.75f, 0.9f), TEXT("Regular"));
				}
				FString Ver;
				GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Ver, GGameIni);
				FSlateDrawElement::MakeText(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(FVector2f(300.f, 20.f), FSlateLayoutTransform(FVector2f(14.f, Screen.Y - 28.f))),
					FString::Printf(TEXT("v%s  -  obra de ficcion"), *Ver), FCoreStyle::GetDefaultFontStyle("Regular", 11), ESlateDrawEffect::None, FLinearColor(0.6f, 0.6f, 0.65f, 0.8f));
				return Layer + 1;
			}
		}
	}

	// Minijuego de los pestillos: barra centrada sobre el juego.
	if (const UGameInstance* MGI = GetGameInstance())
	{
		if (UBlacklineMinigameSubsystem* MG = MGI->GetSubsystem<UBlacklineMinigameSubsystem>())
		{
			MG->UpdateInput(GetOwningPlayer());
			MG->CheckTimeout();
			if (MG->IsActive() && MG->GetMode() == EMinigameMode::Tune)
			{
				const FVector2f Screen = AllottedGeometry.GetLocalSize();
				const FSlateBrush* WhiteB = FCoreStyle::Get().GetBrush("GenericWhiteBox");
				const float BarW = FMath::Min(720.f, Screen.X * 0.7f), BarH = 46.f;
				const FVector2f P0((Screen.X - BarW) * 0.5f, Screen.Y * 0.62f);
				auto R2 = [&](const FVector2f& Pos, const FVector2f& Size, const FLinearColor& C)
				{
					FSlateDrawElement::MakeBox(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(Pos)), WhiteB, ESlateDrawEffect::None, C);
				};
				const float Interf = MG->GetInterference01();
				R2(P0 - FVector2f(14.f, 70.f), FVector2f(BarW + 28.f, BarH + 130.f), FLinearColor(0.f, 0.f, 0.f, 0.6f));
				++Layer;
				R2(P0, FVector2f(BarW, BarH), FLinearColor(0.12f, 0.13f, 0.16f, 1.f));
				++Layer;
				const float TW = BarW * MG->GetTuneTolerance01() * 2.f;
				R2(P0 + FVector2f(BarW * MG->GetTarget01() - TW * 0.5f, 0.f), FVector2f(TW, BarH), FLinearColor(0.2f, 0.85f, 0.35f, 0.55f));
				++Layer;
				R2(P0 + FVector2f(BarW * MG->GetDial01() - 3.f, -8.f), FVector2f(6.f, BarH + 16.f), MG->WasLastMiss() ? FLinearColor(1.f, 0.2f, 0.2f, 1.f) : FLinearColor(1.f, 0.93f, 0.6f, 1.f));
				++Layer;
				R2(P0 + FVector2f(0.f, BarH + 12.f), FVector2f(BarW * Interf, 10.f), FLinearColor(0.9f, 0.2f + 0.3f * (1.f - Interf), 0.15f, 1.f)); // interferencia
				++Layer;
				FSlateDrawElement::MakeText(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(FVector2f(BarW, 30.f), FSlateLayoutTransform(P0 - FVector2f(0.f, 56.f))),
					FString::Printf(TEXT("SINTONIA Y CORTE        %.1f s"), MG->GetSecondsLeft()), FCoreStyle::GetDefaultFontStyle("Bold", 22), ESlateDrawEffect::None, FLinearColor(1.f, 0.93f, 0.7f, 1.f));
				FSlateDrawElement::MakeText(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(FVector2f(BarW, 24.f), FSlateLayoutTransform(P0 + FVector2f(0.f, BarH + 32.f))),
					FString(TEXT("A / D o flechas: mover el dial      ENTER / Espacio / A: cortar")), FCoreStyle::GetDefaultFontStyle("Regular", 14), ESlateDrawEffect::None, FLinearColor(0.8f, 0.8f, 0.85f, 0.9f));
				++Layer;
			}
			else if (MG->IsActive() && MG->GetMode() == EMinigameMode::Struggle)
			{
				const FVector2f Screen = AllottedGeometry.GetLocalSize();
				const FSlateBrush* WhiteB = FCoreStyle::Get().GetBrush("GenericWhiteBox");
				const float BarW = FMath::Min(720.f, Screen.X * 0.7f), BarH = 46.f;
				const FVector2f P0((Screen.X - BarW) * 0.5f, Screen.Y * 0.62f);
				auto R2 = [&](const FVector2f& Pos, const FVector2f& Size, const FLinearColor& C)
				{
					FSlateDrawElement::MakeBox(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(Pos)), WhiteB, ESlateDrawEffect::None, C);
				};
				R2(P0 - FVector2f(14.f, 70.f), FVector2f(BarW + 28.f, BarH + 130.f), FLinearColor(0.f, 0.f, 0.f, 0.6f));
				++Layer;
				R2(P0, FVector2f(BarW, BarH), FLinearColor(0.15f, 0.12f, 0.12f, 1.f));
				++Layer;
				const float BandW = BarW * MG->GetStrainBandHalf01() * 2.f;
				R2(P0 + FVector2f((BarW - BandW) * 0.5f, 0.f), FVector2f(BandW, BarH), MG->IsStrikePhase() ? FLinearColor(1.f, 0.85f, 0.2f, 0.9f) : FLinearColor(0.2f, 0.85f, 0.35f, 0.5f));
				++Layer;
				R2(P0 + FVector2f(BarW * MG->GetStrainPos01() - 5.f, -8.f), FVector2f(10.f, BarH + 16.f), MG->WasLastMiss() ? FLinearColor(1.f, 0.2f, 0.2f, 1.f) : FLinearColor(1.f, 0.95f, 0.85f, 1.f));
				++Layer;
				R2(P0 + FVector2f(0.f, BarH + 12.f), FVector2f(BarW * MG->GetStrainProgress01(), 10.f), FLinearColor(0.95f, 0.7f, 0.15f, 1.f));
				++Layer;
				const FString Head = MG->IsStrikePhase() ? FString::Printf(TEXT("GOLPE DE REMATE: ENTER!        %.1f s"), MG->GetSecondsLeft()) : FString::Printf(TEXT("TIRON Y CONTRAPESO        %.1f s"), MG->GetSecondsLeft());
				FSlateDrawElement::MakeText(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(FVector2f(BarW, 30.f), FSlateLayoutTransform(P0 - FVector2f(0.f, 56.f))),
					Head, FCoreStyle::GetDefaultFontStyle("Bold", 22), ESlateDrawEffect::None, MG->IsStrikePhase() ? FLinearColor(1.f, 0.85f, 0.2f, 1.f) : FLinearColor(1.f, 0.93f, 0.7f, 1.f));
				FSlateDrawElement::MakeText(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(FVector2f(BarW, 24.f), FSlateLayoutTransform(P0 + FVector2f(0.f, BarH + 32.f))),
					FString(TEXT("A / D o flechas: contrarrestar      ENTER / Espacio / A: remate")), FCoreStyle::GetDefaultFontStyle("Regular", 14), ESlateDrawEffect::None, FLinearColor(0.8f, 0.8f, 0.85f, 0.9f));
				++Layer;
			}
			else if (MG->IsActive())
			{
				const FVector2f Screen = AllottedGeometry.GetLocalSize();
				const FSlateBrush* WhiteB = FCoreStyle::Get().GetBrush("GenericWhiteBox");
				const float BarW = FMath::Min(720.f, Screen.X * 0.7f), BarH = 46.f;
				const FVector2f P0((Screen.X - BarW) * 0.5f, Screen.Y * 0.62f);
				auto R2 = [&](const FVector2f& Pos, const FVector2f& Size, const FLinearColor& C)
				{
					FSlateDrawElement::MakeBox(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(Pos)), WhiteB, ESlateDrawEffect::None, C);
				};
				R2(P0 - FVector2f(14.f, 70.f), FVector2f(BarW + 28.f, BarH + 110.f), FLinearColor(0.f, 0.f, 0.f, 0.6f));
				++Layer;
				R2(P0, FVector2f(BarW, BarH), FLinearColor(0.15f, 0.15f, 0.17f, 1.f));
				++Layer;
				const float ZW = BarW * MG->GetZoneHalfWidth01() * 2.f;
				R2(P0 + FVector2f(BarW * MG->GetZoneCenter01() - ZW * 0.5f, 0.f), FVector2f(ZW, BarH), FLinearColor(0.2f, 0.85f, 0.35f, 1.f));
				++Layer;
				R2(P0 + FVector2f(BarW * MG->GetMarker01() - 4.f, -8.f), FVector2f(8.f, BarH + 16.f), MG->WasLastMiss() ? FLinearColor(1.f, 0.2f, 0.2f, 1.f) : FLinearColor(1.f, 0.95f, 0.8f, 1.f));
				++Layer;
				const FString Title = FString::Printf(TEXT("PESTILLO %d / 3        %.1f s"), MG->GetLatchesOpen() + 1, MG->GetSecondsLeft());
				FSlateDrawElement::MakeText(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(FVector2f(BarW, 30.f), FSlateLayoutTransform(P0 - FVector2f(0.f, 56.f))),
					Title, FCoreStyle::GetDefaultFontStyle("Bold", 22), ESlateDrawEffect::None, FLinearColor(1.f, 0.93f, 0.7f, 1.f));
				FSlateDrawElement::MakeText(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(FVector2f(BarW, 24.f), FSlateLayoutTransform(P0 + FVector2f(0.f, BarH + 14.f))),
					FString(TEXT("ENTER / Espacio / A: detener")), FCoreStyle::GetDefaultFontStyle("Regular", 14), ESlateDrawEffect::None, FLinearColor(0.8f, 0.8f, 0.85f, 0.9f));
				++Layer;
			}
		}
	}

	// Viñeta ilustrada del final (dibujada con formas; se reemplaza por laminas cuando existan).
	if (const UGameInstance* VGI = GetGameInstance())
	{
		const UBlacklineDecisionSubsystem* Dec = VGI->GetSubsystem<UBlacklineDecisionSubsystem>();
		if (Dec && Dec->IsVignetteActive())
		{
			const FVector2f Screen = AllottedGeometry.GetLocalSize();
			const FSlateBrush* WhiteB = FCoreStyle::Get().GetBrush("GenericWhiteBox");
			const float W = FMath::Min(640.f, Screen.X * 0.55f), H = W * 9.f / 16.f, U = W / 100.f;
			const FVector2f O((Screen.X - W) * 0.5f, Screen.Y * 0.06f);
			auto V = [&](float X, float Y, float Wd, float Ht, const FLinearColor& C)
			{
				FSlateDrawElement::MakeBox(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(FVector2f(Wd * U, Ht * U), FSlateLayoutTransform(O + FVector2f(X * U, Y * U))), WhiteB, ESlateDrawEffect::None, C);
			};
			const EBlacklineEnding E = Dec->GetActiveEnding();
			V(-2.f, -2.f, 104.f, 60.f, FLinearColor::Black); ++Layer; // marco
			const FLinearColor Sky = E == EBlacklineEnding::RutaLibre ? FLinearColor(0.95f, 0.62f, 0.32f) : E == EBlacklineEnding::LoboSolitario ? FLinearColor(0.16f, 0.2f, 0.3f)
				: E == EBlacklineEnding::PactoAmargo ? FLinearColor(0.32f, 0.07f, 0.07f) : FLinearColor(0.03f, 0.04f, 0.07f);
			V(0.f, 0.f, 100.f, 56.25f, Sky); ++Layer;
			V(0.f, 38.f, 100.f, 18.25f, FLinearColor(0.07f, 0.07f, 0.08f)); // calzada
			V(0.f, 46.f, 100.f, 0.8f, FLinearColor(0.8f, 0.75f, 0.4f, 0.8f)); // linea central
			++Layer;
			const FLinearColor VanC(0.28f, 0.33f, 0.4f);
			auto Van2 = [&](float X, float Y, float S)
			{
				V(X, Y, 22.f * S, 8.f * S, VanC); V(X + 14.f * S, Y - 4.f * S, 8.f * S, 4.f * S, VanC * 0.8f);
				V(X + 15.5f * S, Y - 3.f * S, 5.f * S, 2.5f * S, FLinearColor(0.55f, 0.7f, 0.8f)); // parabrisas
				V(X + 2.f * S, Y + 7.f * S, 4.f * S, 3.f * S, FLinearColor::Black); V(X + 15.f * S, Y + 7.f * S, 4.f * S, 3.f * S, FLinearColor::Black);
			};
			auto Person = [&](float X, float Y, float S, const FLinearColor& C)
			{
				V(X, Y, 2.2f * S, 5.f * S, C); V(X + 0.2f * S, Y - 2.f * S, 1.8f * S, 1.8f * S, FLinearColor(0.8f, 0.65f, 0.5f));
			};
			auto Dog = [&](float X, float Y, float S)
			{
				const FLinearColor Canela(0.78f, 0.47f, 0.17f);
				V(X, Y, 4.f * S, 2.2f * S, Canela); V(X + 3.4f * S, Y - 1.4f * S, 1.8f * S, 1.8f * S, Canela); V(X + 3.6f * S, Y - 2.2f * S, 0.7f * S, 1.0f * S, Canela * 0.7f);
			};
			if (E == EBlacklineEnding::RutaLibre)
			{
				V(70.f, 14.f, 12.f, 12.f, FLinearColor(1.f, 0.85f, 0.45f)); // sol
				Van2(38.f, 40.f, 1.f); Dog(50.f, 35.5f, 1.f);
				for (const float X : {12.f, 22.f, 75.f, 86.f})
				{
					Person(X, 32.f, 1.4f, FLinearColor(0.25f, 0.2f, 0.18f)); V(X + 2.6f, 33.f, 1.4f, 1.4f, FLinearColor(1.f, 0.9f, 0.4f)); // faroles
				}
			}
			else if (E == EBlacklineEnding::LoboSolitario)
			{
				for (int32 i = 0; i < 28; ++i) { V(static_cast<float>((i * 37) % 100), static_cast<float>((i * 53) % 40), 0.2f, 2.6f, FLinearColor(0.6f, 0.7f, 0.85f, 0.5f)); } // lluvia
				Van2(40.f, 40.f, 1.f); Dog(52.f, 35.5f, 1.f);
				Person(30.f, 36.f, 1.3f, FLinearColor(0.1f, 0.1f, 0.12f)); // el solo, de pie junto al furgon
				V(88.f, 36.f, 1.5f, 1.5f, FLinearColor(1.f, 0.4f, 0.3f)); // luz lejana
			}
			else if (E == EBlacklineEnding::PactoAmargo)
			{
				V(2.f, 40.f, 26.f, 9.f, FLinearColor(0.02f, 0.02f, 0.03f)); V(72.f, 40.f, 26.f, 9.f, FLinearColor(0.02f, 0.02f, 0.03f)); // autos negros
				V(24.f, 43.f, 2.f, 2.f, FLinearColor(1.f, 0.2f, 0.2f)); V(72.f, 43.f, 2.f, 2.f, FLinearColor(1.f, 0.2f, 0.2f));
				Van2(38.f, 40.f, 1.f);
				Person(30.f, 33.f, 1.5f, FLinearColor(0.02f, 0.02f, 0.02f)); // el emisario, de negro
				Dog(54.f, 35.5f, 1.f);
				for (int32 i = 0; i < 5; ++i) { V(52.f + i * 1.6f, 30.f, 0.3f, 8.f, FLinearColor(0.7f, 0.7f, 0.72f)); } // barrotes
			}
			else
			{
				Van2(8.f, 40.f, 0.8f);
				V(58.f, 28.f, 18.f, 14.f, FLinearColor(0.18f, 0.18f, 0.2f)); V(60.f, 30.f, 14.f, 10.f, Sky); // jaula vacia
				for (int32 i = 0; i < 4; ++i) { V(61.f + i * 3.5f, 30.f, 0.3f, 10.f, FLinearColor(0.4f, 0.4f, 0.42f)); }
				for (int32 i = 0; i < 18; ++i) // estatica de radio
				{
					const int32 K = static_cast<int32>(FPlatformTime::Seconds() * 6.0) + i * 7;
					V(static_cast<float>((K * 31) % 90), 4.f + static_cast<float>((K * 17) % 20), 6.f, 0.4f, FLinearColor(0.7f, 0.7f, 0.75f, 0.35f));
				}
			}
			++Layer;
		}
	}

	const ABlacklineVanPawn* Van = Cast<ABlacklineVanPawn>(GetOwningPlayerPawn());
	const AChileRouteActor* R = Route.Get();
	if (!Van || !R)
	{
		return Layer;
	}

	const FVector2f ScreenSize = AllottedGeometry.GetLocalSize();
	const FVector2f MapPos(ScreenSize.X - MapSizePx - MarginPx, MarginPx);
	const FVector2f Center = MapPos + FVector2f(MapSizePx * 0.5f, MapSizePx * 0.5f);
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("GenericWhiteBox");

	auto Box = [&](const FVector2f& Pos, const FVector2f& Size, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(Pos)), White, ESlateDrawEffect::None, Color);
	};
	auto Text = [&](const FString& Str, const FVector2f& Pos, int32 Size, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeText(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(FVector2f(600.f, 40.f), FSlateLayoutTransform(Pos)),
			Str, FCoreStyle::GetDefaultFontStyle("Bold", Size), ESlateDrawEffect::None, Color);
	};

	// --- Fondo del minimapa
	Box(MapPos, FVector2f(MapSizePx, MapSizePx), FLinearColor(0.02f, 0.03f, 0.05f, 0.78f));
	++Layer;

	// --- Mundo -> minimapa (frente del furgon hacia arriba)
	const FVector VanPos = Van->GetActorLocation();
	const float Yaw = FMath::DegreesToRadians(static_cast<float>(Van->GetActorRotation().Yaw));
	const FVector2D Fwd(FMath::Cos(Yaw), FMath::Sin(Yaw));
	const FVector2D Rgt(-FMath::Sin(Yaw), FMath::Cos(Yaw));
	const float Scale = (MapSizePx * 0.5f) / RadiusCm;
	auto ToMap = [&](const FVector& P, bool& bInside) -> FVector2f
	{
		const FVector2D Rel(P.X - VanPos.X, P.Y - VanPos.Y);
		bInside = Rel.SizeSquared() < static_cast<double>(RadiusCm) * RadiusCm;
		return Center + FVector2f(static_cast<float>(FVector2D::DotProduct(Rel, Rgt)) * Scale, -static_cast<float>(FVector2D::DotProduct(Rel, Fwd)) * Scale);
	};

	// --- Ruta (tramos continuos dentro del radio)
	TArray<FVector2f> Run;
	auto Flush = [&]()
	{
		if (Run.Num() > 1)
		{
			FSlateDrawElement::MakeLines(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(), Run, ESlateDrawEffect::None, FLinearColor(0.75f, 0.78f, 0.85f, 1.f), true, 3.f);
		}
		Run.Reset();
	};
	for (const FVector& P : R->GetMapPoints())
	{
		bool bIn = false;
		const FVector2f S = ToMap(P, bIn);
		if (bIn)
		{
			Run.Add(S);
		}
		else
		{
			Flush();
		}
	}
	Flush();
	++Layer;

	// --- Lugares y autos en contra
	for (const ARoadsidePOI* POI : R->GetPOIs())
	{
		bool bIn = false;
		if (POI)
		{
			const FVector2f S = ToMap(POI->GetActorLocation(), bIn);
			if (bIn)
			{
				Box(S - FVector2f(5.f, 5.f), FVector2f(10.f, 10.f), POI->GetMapColor());
			}
		}
	}
	TArray<FVector> Cars;
	R->GetTrafficLocations(Cars);
	for (const FVector& C : Cars)
	{
		bool bIn = false;
		const FVector2f S = ToMap(C, bIn);
		if (bIn)
		{
			Box(S - FVector2f(2.5f, 2.5f), FVector2f(5.f, 5.f), FLinearColor(1.f, 0.15f, 0.15f, 1.f));
		}
	}
	++Layer;

	// --- Furgon (flecha al centro)
	const TArray<FVector2f> Arrow = {
		Center + FVector2f(0.f, -10.f), Center + FVector2f(7.f, 8.f), Center + FVector2f(0.f, 3.f), Center + FVector2f(-7.f, 8.f), Center + FVector2f(0.f, -10.f)};
	FSlateDrawElement::MakeLines(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(), Arrow, ESlateDrawEffect::None, FLinearColor(1.f, 0.55f, 0.1f, 1.f), true, 3.f);
	++Layer;

	// --- Velocidad, combustible, zona y avance
	const float BelowY = MapPos.Y + MapSizePx + 8.f;
	Text(FString::Printf(TEXT("%.0f km/h"), Van->GetSpeedKmh()), FVector2f(MapPos.X, BelowY), 26, FLinearColor::White);

	const float Fuel = Van->GetFuel01();
	const FLinearColor FuelColor = Fuel < 0.2f ? FLinearColor(1.f, 0.2f, 0.15f) : FLinearColor(0.95f, 0.8f, 0.15f);
	Box(FVector2f(MapPos.X, BelowY + 36.f), FVector2f(MapSizePx, 10.f), FLinearColor(0.f, 0.f, 0.f, 0.6f));
	Box(FVector2f(MapPos.X, BelowY + 36.f), FVector2f(MapSizePx * Fuel, 10.f), FuelColor);
	Text(TEXT("COMBUSTIBLE"), FVector2f(MapPos.X, BelowY + 48.f), 12, FLinearColor(0.85f, 0.85f, 0.85f, 1.f));
	Text(FString::Printf(TEXT("%s  %.0f%%"), *R->GetZoneName().ToString(), R->GetProgress01(VanPos) * 100.f), FVector2f(MapPos.X, BelowY + 66.f), 12, FLinearColor(0.7f, 0.85f, 1.f, 1.f));
	if (const UGameInstance* RGI = GetGameInstance())
	{
		if (const UBlacklineContractSubsystem* RC = RGI->GetSubsystem<UBlacklineContractSubsystem>())
		{
			const FString Station = RC->GetStationLabel();
			Text(Station.IsEmpty() ? TEXT("RADIO apagada  [T]") : FString::Printf(TEXT("RADIO  %s  [T]"), *Station),
				FVector2f(MapPos.X, BelowY + 84.f), 12, FLinearColor(0.95f, 0.8f, 0.45f, 1.f));
		}
	}
	++Layer;

	// --- Encargo de La Cofradia y Pancito (arriba a la izquierda)
	if (const UGameInstance* GI = GetGameInstance())
	{
		if (const UBlacklineContractSubsystem* Contracts = GI->GetSubsystem<UBlacklineContractSubsystem>())
		{
			const FVector2f P(MarginPx, MarginPx);
			Box(P - FVector2f(8.f, 6.f), FVector2f(380.f, 170.f), FLinearColor(0.f, 0.f, 0.f, 0.58f));
			++Layer;
			FBlacklineContractRow Row;
			if (Contracts->HasActiveContract() && Contracts->GetContract(Contracts->GetActiveContractId(), Row))
			{
				Text(FString::Printf(TEXT("ENCARGO: %s"), *Row.Title.ToString()), P, 16, FLinearColor(1.f, 0.85f, 0.4f, 1.f));
				Text(FString::Printf(TEXT("%s  -  %.0f kg"), *Row.CargoDisplayName.ToString(), Row.CargoWeightKg), P + FVector2f(0.f, 24.f), 12, FLinearColor::White);
				const float Integrity = Van->Cargo ? Van->Cargo->GetCargoIntegrity01() : 1.f;
				Text(FString::Printf(TEXT("Carga: %.0f%%"), Integrity * 100.f), P + FVector2f(0.f, 42.f), 12,
					Integrity < 0.5f ? FLinearColor(1.f, 0.4f, 0.3f, 1.f) : FLinearColor(0.7f, 1.f, 0.7f, 1.f));

				if (Contracts->HasDeadline())
				{
					const float Left = Contracts->GetDeadlineRemainingSeconds();
					const int32 Abs = FMath::Abs(FMath::RoundToInt(Left));
					const bool bLate = Left < 0.f;
					Text(FString::Printf(TEXT("%s %02d:%02d"), bLate ? TEXT("ATRASADO") : TEXT("Plazo"), Abs / 60, Abs % 60), P + FVector2f(150.f, 42.f), 12,
						(bLate || Left < 60.f) ? FLinearColor(1.f, 0.35f, 0.25f, 1.f) : FLinearColor(0.85f, 0.85f, 0.85f, 1.f));
				}
			}
			else
			{
				Text(TEXT("Sin encargo activo"), P, 14, FLinearColor(0.8f, 0.8f, 0.8f, 1.f));
			}

			// Estado del furgon (daño de los choques) y paciencia de La Cofradia (lo que esta en juego).
			const float Body = 1.f - Van->GetDamage01();
			const FLinearColor BodyColor = Body < 0.3f ? FLinearColor(1.f, 0.25f, 0.2f, 1.f) : (Body < 0.6f ? FLinearColor(1.f, 0.7f, 0.2f, 1.f) : FLinearColor(0.6f, 0.85f, 1.f, 1.f));
			Text(FString::Printf(TEXT("%s  %.0f%%"), (Van->Profile ? *Van->Profile->DisplayName.ToString().ToUpper() : TEXT("FURGON")), Body * 100.f), P + FVector2f(0.f, 62.f), 13, BodyColor);
			Box(P + FVector2f(0.f, 82.f), FVector2f(360.f, 8.f), FLinearColor(0.f, 0.f, 0.f, 0.6f));
			Box(P + FVector2f(0.f, 82.f), FVector2f(360.f * Body, 8.f), BodyColor);

			const float Patience = Contracts->GetDogWellbeing01();
			const FLinearColor PatColor = Patience < 0.3f ? FLinearColor(1.f, 0.25f, 0.2f, 1.f) : (Patience < 0.6f ? FLinearColor(1.f, 0.7f, 0.2f, 1.f) : FLinearColor(0.45f, 0.95f, 0.5f, 1.f));
			Text(FString::Printf(TEXT("LA COFRADIA - paciencia  %.0f%%"), Patience * 100.f), P + FVector2f(0.f, 96.f), 13, PatColor);
			Box(P + FVector2f(0.f, 116.f), FVector2f(360.f, 8.f), FLinearColor(0.f, 0.f, 0.f, 0.6f));
			Box(P + FVector2f(0.f, 116.f), FVector2f(360.f * Patience, 8.f), PatColor);
			Text(FString::Printf(TEXT("Viaticos: %d cr"), Contracts->GetCredits()), P + FVector2f(0.f, 132.f), 12, FLinearColor(0.7f, 0.85f, 1.f, 1.f));
		}
	}
	++Layer;

	// --- Campaña: los 5 contratos, el actual resaltado (F5/F6 para elegir)
	if (const UGameInstance* CampGI = GetGameInstance())
	{
		if (const UBlacklineContractSubsystem* Camp = CampGI->GetSubsystem<UBlacklineContractSubsystem>())
		{
			FString Line = TEXT("CAMPAÑA:  ");
			for (int32 i = 0; i < Camp->CampaignOrder.Num(); ++i)
			{
				const bool bNow = (i == Camp->GetCampaignIndex());
				Line += FString::Printf(TEXT("%s%s%s%s"), bNow ? TEXT("[") : TEXT(""), *Camp->CampaignOrder[i].ToString(), bNow ? TEXT("]") : TEXT(""),
					i + 1 < Camp->CampaignOrder.Num() ? TEXT("  >  ") : TEXT(""));
			}
			Text(Line, FVector2f(MarginPx, ScreenSize.Y - 118.f), 12, FLinearColor(0.85f, 0.7f, 0.25f, 0.95f));
		}
	}
	++Layer;

	// --- Flecha hacia la entrega, aviso de giro en U y subtitulo de radio (arriba al centro)
	if (const UGameInstance* DirGI = GetGameInstance())
	{
		if (UBlacklineContractSubsystem* Dir = DirGI->GetSubsystem<UBlacklineContractSubsystem>())
		{
			const UBlacklineContractSettings* Settings = GetDefault<UBlacklineContractSettings>();
			FVector Target;
			if (Settings->bEnableDirectionArrow && Dir->HasActiveContract() && R->GetDeliveryLocation(Target))
			{
				const FVector2D Rel(Target.X - VanPos.X, Target.Y - VanPos.Y);
				const float DistM = static_cast<float>(Rel.Size()) * 0.01f;
				// Angulo del destino respecto al frente del furgon: 0 = adelante, +90 = derecha, 180 = atras.
				const float AngleRad = FMath::Atan2(static_cast<float>(FVector2D::DotProduct(Rel, Rgt)), static_cast<float>(FVector2D::DotProduct(Rel, Fwd)));
				const float AngleDeg = FMath::RadiansToDegrees(AngleRad);
				const bool bUTurn = FMath::Abs(AngleDeg) > 120.f && DistM > 60.f;

				const FVector2f ArrowC(ScreenSize.X * 0.5f, MarginPx + 44.f);
				const float Sa = FMath::Sin(AngleRad), Ca = FMath::Cos(AngleRad);
				auto Rot = [&](float X, float Y) { return ArrowC + FVector2f(X * Ca - Y * Sa, X * Sa + Y * Ca); };
				const TArray<FVector2f> Head = { Rot(0.f, -26.f), Rot(16.f, 14.f), Rot(0.f, 6.f), Rot(-16.f, 14.f), Rot(0.f, -26.f) };
				FSlateDrawElement::MakeLines(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(), Head, ESlateDrawEffect::None,
					bUTurn ? FLinearColor(1.f, 0.25f, 0.2f, 1.f) : FLinearColor(0.35f, 1.f, 0.5f, 1.f), true, 4.f);
				Text(DistM >= 1000.f ? FString::Printf(TEXT("%.1f km"), DistM / 1000.f) : FString::Printf(TEXT("%.0f m"), DistM),
					ArrowC + FVector2f(26.f, -8.f), 14, FLinearColor::White);
				if (bUTurn)
				{
					Text(TEXT("GIRO EN U"), ArrowC + FVector2f(-52.f, 22.f), 20, FLinearColor(1.f, 0.35f, 0.25f, 1.f));
					Dir->SayRadio(EBlacklineRadioEvent::UTurn);
				}
			}
			const FText Radio = Dir->GetRadioSubtitle();
			if (!Radio.IsEmpty())
			{
				const FSlateFontInfo RFont = FCoreStyle::GetDefaultFontStyle("Italic", 15);
				const TSharedRef<FSlateFontMeasure> RMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
				const FVector2f RSize = FVector2f(RMeasure->Measure(Radio.ToString(), RFont));
				const FVector2f RPos((ScreenSize.X - RSize.X) * 0.5f, MarginPx + 90.f);
				Box(RPos - FVector2f(10.f, 4.f), RSize + FVector2f(20.f, 8.f), FLinearColor(0.f, 0.f, 0.f, 0.6f));
				++Layer;
				FSlateDrawElement::MakeText(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(RSize + FVector2f(20.f, 10.f), FSlateLayoutTransform(RPos)),
					Radio.ToString(), RFont, ESlateDrawEffect::None, FLinearColor(0.9f, 0.85f, 0.6f, 1.f));
			}
		}
	}
	++Layer;

	// --- Controles (abajo a la izquierda); H los oculta
	if (bShowHelp)
	{
		const FLinearColor Dim(0.85f, 0.85f, 0.9f, 0.85f);
		const float Y0 = ScreenSize.Y - 96.f;
		Text(TEXT("W/S acelerar-frenar   A/D girar   Espacio freno   V camara   F 4x4"), FVector2f(MarginPx, Y0), 11, Dim);
		Text(TEXT("T radio   L luces   I motor   J inhibidor   E interactuar   R volver a la carretera   F5/F6 contrato anterior/siguiente   H ocultar ayuda   Esc pausa"), FVector2f(MarginPx, Y0 + 16.f), 11, Dim);
		Text(TEXT("Mando: R2/L2 acelerar-frenar  stick girar  Cuadrado freno  Triangulo camara  L1 4x4  Cruceta: luces/motor/inhibidor"), FVector2f(MarginPx, Y0 + 32.f), 11, Dim);
	}
	++Layer;

	// --- Mensaje del juego (centrado abajo)
	const FText Message = Van->GetHudMessage();
	if (!Message.IsEmpty())
	{
		const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", 22);
		const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		const FVector2f TextSize = FVector2f(Measure->Measure(Message.ToString(), Font));
		const FVector2f Pos((ScreenSize.X - TextSize.X) * 0.5f, ScreenSize.Y - 110.f);
		Box(Pos - FVector2f(14.f, 8.f), TextSize + FVector2f(28.f, 16.f), FLinearColor(0.f, 0.f, 0.f, 0.65f));
		++Layer;
		FSlateDrawElement::MakeText(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(TextSize + FVector2f(20.f, 10.f), FSlateLayoutTransform(Pos)),
			Message.ToString(), Font, ESlateDrawEffect::None, FLinearColor(1.f, 0.95f, 0.8f, 1.f));
	}
	return Layer + 1;
}
