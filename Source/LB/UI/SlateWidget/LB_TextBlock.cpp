// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/SlateWidget/LB_TextBlock.h"

#include "Engine/Font.h"
#include "Styling/CoreStyle.h"
#include "UObject/ConstructorHelpers.h"

ULB_TextBlock::ULB_TextBlock(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetFont(MakeDefaultFont(24));
}

FSlateFontInfo ULB_TextBlock::MakeDefaultFont(int32 Size)
{
	static ConstructorHelpers::FObjectFinder<UFont> Finder(
		TEXT("/Game/ThirdParty/Font/CookieRun_Black_Font.CookieRun_Black_Font"));

	return Finder.Succeeded()
		? FSlateFontInfo(Finder.Object, Size)
		: FCoreStyle::GetDefaultFontStyle("Bold", Size);
}

#if WITH_EDITOR
const FText ULB_TextBlock::GetPaletteCategory()
{
	return FText::FromString(TEXT("LB"));
}
#endif
