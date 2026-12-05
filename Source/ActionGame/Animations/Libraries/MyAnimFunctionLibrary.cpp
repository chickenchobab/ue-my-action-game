#include "Animations/Libraries/MyAnimFunctionLibrary.h"
#include "Animation/AnimSequenceBase.h"
#include "AnimNodes/AnimNode_BlendSpacePlayer.h"
#include "AnimNodes/AnimNode_SequenceEvaluator.h"
#include "Animation/AnimInertializationRequest.h"
#include "Animation/AnimNode_Inertialization.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimTrace.h"

FBlendSpacePlayerReference UMyAnimFunctionLibrary::SetBlendSpacePosition(
	const FBlendSpacePlayerReference& BlendSpacePlayer,
	const FVector& BlendPosition)
{
	BlendSpacePlayer.CallAnimNodeFunction<FAnimNode_BlendSpacePlayer>(
		TEXT("SetBlendSpacePosition"),
		[BlendPosition](FAnimNode_BlendSpacePlayer& InBlendSpacePlayer)
		{
			InBlendSpacePlayer.SetPosition(BlendPosition);
		});

	return BlendSpacePlayer;
}

FSequenceEvaluatorReference UMyAnimFunctionLibrary::SetSequenceEvaluatorLooping(
	const FSequenceEvaluatorReference& SequenceEvaluator,
	bool bShouldLoop)
{
	SequenceEvaluator.CallAnimNodeFunction<FAnimNode_SequenceEvaluator>(
		TEXT("SetSequenceEvaluatorLooping"),
		[bShouldLoop](FAnimNode_SequenceEvaluator& InSequenceEvaluator)
		{
			if (!InSequenceEvaluator.SetShouldLoop(bShouldLoop))
			{
				UE_LOG(LogTemp, Warning,
					TEXT("Could not set looping on sequence evaluator, value is not dynamic. Set it as Always Dynamic."));
			}
		});

	return SequenceEvaluator;
}

bool UMyAnimFunctionLibrary::RequestInertialization(
	const FAnimUpdateContext& Context,
	float Duration)
{
	if (Duration <= 0.0f)
	{
		return false;
	}

	const FAnimationUpdateContext* AnimationUpdateContext = Context.GetContext();
	if (!AnimationUpdateContext)
	{
		return false;
	}

	UE::Anim::IInertializationRequester* InertializationRequester =
		AnimationUpdateContext->GetMessage<UE::Anim::IInertializationRequester>();
	if (!InertializationRequester)
	{
		return false;
	}

	FInertializationRequest Request;
	Request.Duration = Duration;
#if ANIM_TRACE_ENABLED
	Request.NodeId = AnimationUpdateContext->GetCurrentNodeId();
	Request.AnimInstance = AnimationUpdateContext->AnimInstanceProxy->GetAnimInstanceObject();
#endif

	InertializationRequester->RequestInertialization(Request);
	return true;
}
