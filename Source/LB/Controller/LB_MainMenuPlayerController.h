// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "LB_MainMenuPlayerController.generated.h"

class ULB_MainMenuWidget;

/**
 * 메인 화면 전용 PlayerController.
 * - 로컬 플레이어일 때 메인 메뉴 위젯을 띄우고 UI 전용 입력 모드로 바꾼다.
 * - 위젯 클래스는 BP 자식(BP_MainMenuPlayerController)의 Class Defaults에서 지정.
 */
UCLASS()
class LB_API ALB_MainMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ALB_MainMenuPlayerController();

	UFUNCTION(BlueprintPure, Category = "LB|MainMenu")
	ULB_MainMenuWidget* GetMainMenuWidget() const { return MainMenuWidget; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditDefaultsOnly, Category = "LB|MainMenu")
	TSubclassOf<ULB_MainMenuWidget> MainMenuWidgetClass;

private:
	UPROPERTY()
	TObjectPtr<ULB_MainMenuWidget> MainMenuWidget;
};
