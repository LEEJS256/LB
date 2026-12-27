// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/LB_MainMenuGameMode.h"

#include "Controller/LB_MainMenuPlayerController.h"

ALB_MainMenuGameMode::ALB_MainMenuGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = ALB_MainMenuPlayerController::StaticClass();
}
