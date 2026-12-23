// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/LB_DA_ClassInfo.h"

ULB_DA_ClassInfo* ULB_DA_ClassRegistry::FindClass(FGameplayTag ClassTag) const
{
	if (!ClassTag.IsValid())
		return nullptr;

	for (ULB_DA_ClassInfo* Info : Classes)
	{
		if (Info && Info->ClassTag == ClassTag)
			return Info;
	}
	return nullptr;
}

ULB_DA_ClassInfo* ULB_DA_ClassRegistry::FindClassOrDefault(FGameplayTag ClassTag) const
{
	if (ULB_DA_ClassInfo* Found = FindClass(ClassTag))
		return Found;

	if (ULB_DA_ClassInfo* Default = FindClass(DefaultClassTag))
		return Default;

	for (ULB_DA_ClassInfo* Info : Classes)
	{
		if (Info)
			return Info;
	}
	return nullptr;
}
