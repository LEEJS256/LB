#include "Data/LB_DA_VFXInfo.h"

#include "NiagaraComponent.h"

void ULB_DA_VFXInfo::ApplyParams(UNiagaraComponent* Comp) const
{
	if (!Comp)
	{
		return;
	}

	for (const TPair<FName, float>& P : FloatParams)
	{
		Comp->SetVariableFloat(P.Key, P.Value);
	}
	for (const TPair<FName, FVector>& P : VectorParams)
	{
		Comp->SetVariableVec3(P.Key, P.Value);
	}
	for (const TPair<FName, FLinearColor>& P : ColorParams)
	{
		Comp->SetVariableLinearColor(P.Key, P.Value);
	}
}