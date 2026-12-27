// Fill out your copyright notice in the Description page of Project Settings.


#include "Controller/LB_MainMenuPlayerController.h"

#include "UI/Menu/LB_MainMenuWidget.h"

ALB_MainMenuPlayerController::ALB_MainMenuPlayerController()
{
	bShowMouseCursor = true;
}

void ALB_MainMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
		return;

	if (!MainMenuWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[MainMenu] MainMenuWidgetClass가 비어 있음 - BP_MainMenuPlayerController Class Defaults 확인"));
		return;
	}

	MainMenuWidget = CreateWidget<ULB_MainMenuWidget>(this, MainMenuWidgetClass);
	if (!MainMenuWidget)
		return;

	MainMenuWidget->AddToViewport();

	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(MainMenuWidget->TakeWidget());
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
	bShowMouseCursor = true;
}

void ALB_MainMenuPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (MainMenuWidget)
	{
		MainMenuWidget->RemoveFromParent();
		MainMenuWidget = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}
