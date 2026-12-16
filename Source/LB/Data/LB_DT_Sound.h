// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "LB_DT_Sound.generated.h"

class USoundBase;
class USoundAttenuation;
class USoundConcurrency;

/**
 * 사운드 DT 행. 행 이름 = 사운드 태그 이름 (예: Sound.Hit.Slash, Sound.Swing.Sword, Sound.BGM.Boss)
 * 정확히 일치하는 행이 없으면 부모 태그 순으로 찾는다 (Sound.Hit.Slash → Sound.Hit)
 * 맵 BGM은 태그 없이 행 이름만 맞추면 된다: Sound.BGM.Map.<맵 이름> (예: Sound.BGM.Map.L_Town)
 */
USTRUCT(BlueprintType)
struct FLB_DT_Sound : public FTableRowBase
{
	GENERATED_BODY()

	// 재생할 사운드. 여러 개면 매번 랜덤으로 하나 (타격음 Hit_01~03 등). 처음 재생할 때 로드한다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TArray<TSoftObjectPtr<USoundBase>> Sounds;

	// 기본 볼륨. 최종 볼륨 = VolumeMultiplier x 호출자 배율 x 옵션(Master x 카테고리)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound", meta = (ClampMin = "0"))
	float VolumeMultiplier = 1.f;

	// 피치 랜덤 범위. 같은 소리가 반복될 때 덜 단조롭게 (BGM은 무시)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound", meta = (ClampMin = "0.1", ClampMax = "4"))
	float PitchMin = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound", meta = (ClampMin = "0.1", ClampMax = "4"))
	float PitchMax = 1.f;

	// 같은 태그를 이 시간(초) 안에 다시 요청하면 무시 (다단히트/노티파이 중복 방지)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound", meta = (ClampMin = "0"))
	float MinInterval = 0.f;

	// 3D 효과음 거리 감쇠. None이면 사운드 에셋 설정을 따른다 (UI/BGM은 무시)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<USoundAttenuation> Attenuation;

	// 동시 재생 수 제한. None이면 사운드 에셋 설정을 따른다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<USoundConcurrency> Concurrency;

	// BGM 전용: 이 BGM으로 바뀔 때 크로스페이드 시간(초)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BGM", meta = (ClampMin = "0"))
	float FadeTime = 1.f;
};
