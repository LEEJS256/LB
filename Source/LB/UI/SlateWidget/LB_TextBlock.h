// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/TextBlock.h"
#include "LB_TextBlock.generated.h"

/**
 * 기본 폰트가 CookieRun Black인 텍스트. 디자이너 팔레트의 LB 분류에 나온다.
 * UTextBlock 자식이라 BindWidget UTextBlock 자리에 그대로 쓸 수 있다.
 */
UCLASS()
class LB_API ULB_TextBlock : public UTextBlock
{
	GENERATED_BODY()

public:
	ULB_TextBlock(const FObjectInitializer& ObjectInitializer);

	/** LB 위젯 공용 기본 폰트. 생성자에서만 부른다. 폰트를 바꾸려면 이 함수의 경로만 고친다 */
	static FSlateFontInfo MakeDefaultFont(int32 Size);

#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
};
