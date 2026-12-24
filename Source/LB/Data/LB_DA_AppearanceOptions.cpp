// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/LB_DA_AppearanceOptions.h"

namespace
{
	// 네트워크/세이브에서 온 값이라 NaN도 기본값으로 막는다
	float ClampOrDefault(float Value, const FVector2D& Range, float Default)
	{
		if (!FMath::IsFinite(Value))
			return Default;

		return FMath::Clamp(Value, static_cast<float>(Range.X), static_cast<float>(Range.Y));
	}

	float ColorChannel(float Value)
	{
		return FMath::IsFinite(Value) ? FMath::Clamp(Value, 0.f, 1.f) : 0.f;
	}

	FLinearColor ValidColor(const FLinearColor& Color)
	{
		return FLinearColor(ColorChannel(Color.R), ColorChannel(Color.G), ColorChannel(Color.B), 1.f);
	}

	FLB_MorphWeight MakeMorph(const TCHAR* MorphName, float MaxWeight)
	{
		FLB_MorphWeight Morph;
		Morph.MorphName = MorphName;
		Morph.MaxWeight = MaxWeight;
		return Morph;
	}

	FLB_FaceSliderOption MakeSlider(const TCHAR* SliderId, const TCHAR* DisplayName, ELB_SliderCategory SliderCategory,
		const TArray<FLB_MorphWeight>& PositiveMorphs, const TArray<FLB_MorphWeight>& NegativeMorphs = TArray<FLB_MorphWeight>())
	{
		FLB_FaceSliderOption Slider;
		Slider.SliderId = SliderId;
		Slider.DisplayName = FText::FromString(DisplayName);
		Slider.SliderCategory = SliderCategory;
		Slider.PositiveMorphs = PositiveMorphs;
		Slider.NegativeMorphs = NegativeMorphs;
		return Slider;
	}
}

ULB_DA_AppearanceOptions::ULB_DA_AppearanceOptions()
{
	// IdaFaber 에셋 기준 기본값 (SK_MMO_ArcherAdvanced_F_01 / M_HAIR)
	BodyHairSlots.Add(TEXT("MAT_HAIR"));

	const TPair<const TCHAR*, float> Defaults[] = {
		{ TEXT("RootColor"), 0.5f },
		{ TEXT("MidColor"), 1.f },
		{ TEXT("TipColor"), 1.2f }
	};
	for (const TPair<const TCHAR*, float>& Default : Defaults)
	{
		FLB_HairColorParam Param;
		Param.ParamName = Default.Key;
		Param.Brightness = Default.Value;
		HairColorParams.Add(Param);
	}

	// M_SKIN 기준 기본값
	SkinSlots.Add(TEXT("MAT_BODY"));
	SkinSlots.Add(TEXT("MAT_HEAD"));
	SkinColorParam = TEXT("[1] To Texture Color");

	// 메시에 원래 들어 있는 모프로 만든 슬라이더.
	// 표정용 모프는 1까지 쓰면 표정처럼 보여서 최대값을 낮게 잡았다. DA에서 보면서 조절한다
	constexpr ELB_SliderCategory Face = ELB_SliderCategory::Face;
	constexpr ELB_SliderCategory Body = ELB_SliderCategory::Body;

	FaceSliders.Add(MakeSlider(TEXT("BrowHeight"), TEXT("눈썹 위치"), Face,
		{ MakeMorph(TEXT("browOuterUpLeft"), 0.7f), MakeMorph(TEXT("browOuterUpRight"), 0.7f) },
		{ MakeMorph(TEXT("browDownLeft"), 0.7f), MakeMorph(TEXT("browDownRight"), 0.7f) }));
	FaceSliders.Add(MakeSlider(TEXT("UpperLid"), TEXT("눈 윗살"), Face,
		{ MakeMorph(TEXT("eyeLookDownLeft"), 0.5f), MakeMorph(TEXT("eyeLookDownRight"), 0.5f) }));
	FaceSliders.Add(MakeSlider(TEXT("LowerLid"), TEXT("눈 밑살"), Face,
		{ MakeMorph(TEXT("eyeSquintLeft"), 0.7f), MakeMorph(TEXT("eyeSquintRight"), 0.7f) }));
	// 낮추는 모프가 따로 없어서 같은 모프를 음수로 써서 반대로 움직인다
	FaceSliders.Add(MakeSlider(TEXT("NoseHeight"), TEXT("코 높낮이"), Face,
		{ MakeMorph(TEXT("noseSneerLeft"), 0.6f), MakeMorph(TEXT("noseSneerRight"), 0.6f) },
		{ MakeMorph(TEXT("noseSneerLeft"), -0.6f), MakeMorph(TEXT("noseSneerRight"), -0.6f) }));
	FaceSliders.Add(MakeSlider(TEXT("CheekPuff"), TEXT("볼살"), Face,
		{ MakeMorph(TEXT("cheekPuff"), 0.6f) }));
	FaceSliders.Add(MakeSlider(TEXT("JawForward"), TEXT("턱 돌출"), Face,
		{ MakeMorph(TEXT("jawForward"), 0.7f) }));
	FaceSliders.Add(MakeSlider(TEXT("ElfEars"), TEXT("엘프 귀"), Face,
		{ MakeMorph(TEXT("elfEars"), 1.f) }));

	FaceSliders.Add(MakeSlider(TEXT("Breast"), TEXT("가슴"), Body,
		{ MakeMorph(TEXT("breast_bigger"), 1.f) },
		{ MakeMorph(TEXT("breast_smaller"), 1.f) }));
	FaceSliders.Add(MakeSlider(TEXT("Butt"), TEXT("엉덩이"), Body,
		{ MakeMorph(TEXT("butt_bigger"), 1.f) }));
	FaceSliders.Add(MakeSlider(TEXT("Thighs"), TEXT("허벅지"), Body,
		{ MakeMorph(TEXT("thighs"), 1.f) }));
}

const FLB_HairOption* ULB_DA_AppearanceOptions::FindHair(FName HairId) const
{
	if (HairId.IsNone())
		return nullptr;

	return Hairs.FindByPredicate([HairId](const FLB_HairOption& Option)
	{
		return Option.HairId == HairId;
	});
}

FLB_AppearanceData ULB_DA_AppearanceOptions::MakeValid(const FLB_AppearanceData& In) const
{
	FLB_AppearanceData Out = In;

	if (!FindHair(Out.HairId))
		Out.HairId = DefaultHairId;

	Out.HairLength = ClampOrDefault(In.HairLength, HairLengthRange, 1.f);
	Out.HeightScale = ClampOrDefault(In.HeightScale, HeightRange, 1.f);
	Out.ArmThickness = ClampOrDefault(In.ArmThickness, ArmThicknessRange, 1.f);
	Out.HairColor = ValidColor(In.HairColor);
	Out.SkinColor = ValidColor(In.SkinColor);

	// 등록된 슬라이더만 남긴다
	Out.FaceSliders.Reset();
	for (const FLB_FaceSliderOption& Slider : FaceSliders)
	{
		const float Value = ClampOrDefault(In.GetFaceSlider(Slider.SliderId), FVector2D(Slider.GetMinValue(), 1.f), 0.f);
		if (!FMath::IsNearlyZero(Value))
			Out.SetFaceSlider(Slider.SliderId, Value);
	}

	return Out;
}
