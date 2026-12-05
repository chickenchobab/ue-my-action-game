#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "BlendSpacePlayerLibrary.h"
#include "SequenceEvaluatorLibrary.h"
#include "MyAnimFunctionLibrary.generated.h"

class UAnimSequenceBase;

UCLASS()
class ACTIONGAME_API UMyAnimFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "Animation|Blend Space Player", meta = (BlueprintThreadSafe))
	static FBlendSpacePlayerReference SetBlendSpacePosition(
		const FBlendSpacePlayerReference& BlendSpacePlayer,
		const FVector& BlendPosition);

	UFUNCTION(BlueprintCallable, Category = "Animation|Sequence Evaluator", meta = (BlueprintThreadSafe))
	static FSequenceEvaluatorReference SetSequenceEvaluatorLooping(
		const FSequenceEvaluatorReference& SequenceEvaluator,
		bool bShouldLoop);

	UFUNCTION(BlueprintCallable, Category = "Animation|Inertialization", meta = (BlueprintThreadSafe))
	static bool RequestInertialization(
		const FAnimUpdateContext& Context,
		float Duration);
};
