// Fill out your copyright notice in the Description page of Project Settings.


#include "Animations/MyAnimLayers.h"
#include "Animations/MyAnimInstance.h"
#include "Animations/Libraries/MyAnimFunctionLibrary.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSequenceBase.h"
#include "AnimationStateMachineLibrary.h"
#include "BlendSpacePlayerLibrary.h"
#include "SequenceEvaluatorLibrary.h"
#include "SequencePlayerLibrary.h"
#include "AnimExecutionContextLibrary.h"
#include "AnimCharacterMovementLibrary.h"
#include "AnimDistanceMatchingLibrary.h"
#include "Animation/AnimCurveCompressionCodec_UniformIndexable.h"

static FName DistanceCurveName(TEXT("MoveData_Distance"));
static FName JumpDistanceCurveName(TEXT("JumpData_Distance"));

// 시퀀스 플레이어에 시퀀스를 지정하고 처음부터 재생하게 한다
static void ResetSequencePlayer(const FAnimNodeReference& Node, UAnimSequence* Sequence)
{
	if (!Sequence)
	{
		return;
	}

	FSequencePlayerReference SequencePlayer;
	bool bSuccessed = false;
	USequencePlayerLibrary::ConvertToSequencePlayerPure(Node, SequencePlayer, bSuccessed);
	if (!bSuccessed)
	{
		return;
	}

	USequencePlayerLibrary::SetSequence(SequencePlayer, Sequence);
	USequencePlayerLibrary::SetAccumulatedTime(SequencePlayer, 0.0f);
}

void UMyAnimLayers::NativeInitializeAnimation()
{
	MainAnimInstance = Cast<UMyAnimInstance>(GetOwningComponent()->GetAnimInstance());
}

void UMyAnimLayers::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	if (!MainAnimInstance) // 에디터 크래시 방지
	{
		return;
	}

	MainAnimInstance->bShouldRepivot = 
		MainAnimInstance->LocomotionStateLastUpdate == ELocomotionState::Pivot &&
		MainAnimInstance->bAccelDotReversed &&
		(PivotStartingAcceleration | MainAnimInstance->WorldAcceleration.GetSafeNormal2D()) < -0.5f;
}

void UMyAnimLayers::UpdateCycleBlendSpaceAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	FBlendSpacePlayerReference BlendSpacePlayer;
	bool bSuccessed = false;
	UBlendSpacePlayerLibrary::ConvertToBlendSpacePlayerPure(Node, BlendSpacePlayer, bSuccessed);
	if (!bSuccessed)
	{
		return;
	}

	float Direction = 0.0f;
	if (MainAnimInstance->TargetLockContext.bIsTargetLocked)
	{
		if (MainAnimInstance->LocalVelocity.IsNearlyZero())
		{
			return;
		}
		Direction = FMath::RadiansToDegrees(FMath::Atan2(MainAnimInstance->LocalVelocity.Y, MainAnimInstance->LocalVelocity.X));
	}

	const FVector BlendPosition(Direction, 0.0f, 0.0f);
	UMyAnimFunctionLibrary::SetBlendSpacePosition(BlendSpacePlayer, BlendPosition);
}

void UMyAnimLayers::SetupTargetLockTurnInPlaceAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	const float TargetLockYawError = FMath::FindDeltaAngleDegrees(
		MainAnimInstance->WorldRotation.Yaw,
		MainAnimInstance->TargetLockContext.CharacterTargetRotation.Yaw);
	const float TargetLockTurnAngle = FMath::Clamp(TargetLockYawError, -TargetLockTurnInPlaceMaxAngle, TargetLockTurnInPlaceMaxAngle);
	UAnimSequence* Sequence = GetDesiredTargetLockTurnInPlaceSequence(TargetLockTurnAngle);
	if (!Sequence)
	{
		return;
	}

	FSequencePlayerReference SequencePlayer;
	bool bSuccessed = false;
	USequencePlayerLibrary::ConvertToSequencePlayerPure(Node, SequencePlayer, bSuccessed);
	if (!bSuccessed)
	{
		return;
	}

	USequencePlayerLibrary::SetSequence(SequencePlayer, Sequence);
	USequencePlayerLibrary::SetAccumulatedTime(SequencePlayer, 0.0f);

	TargetLockTurnInPlaceTarget = MainAnimInstance->TargetLockContext.LockedTarget;
	MainAnimInstance->SetupTargetLockTurnInPlaceValues(TargetLockTurnAngle);
}

void UMyAnimLayers::UpdateTargetLockTurnInPlaceState(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	FAnimationStateResultReference StateResult;
	bool bSucceeded = false;
	UAnimationStateMachineLibrary::ConvertToAnimationStateResultPure(Node, StateResult, bSucceeded);
	if (!bSucceeded)
	{
		return;
	}

	if (UAnimationStateMachineLibrary::IsStateBlendingOut(Context, StateResult))
	{
		// 블렌드 아웃 커브가 액터 회전을 시작 각도로 되돌리지 않게 한다.
		MainAnimInstance->TargetLockTurnInPlaceStateWeight = 0.0f;
		return;
	}
	MainAnimInstance->TargetLockTurnInPlaceStateWeight = UAnimExecutionContextLibrary::GetCurrentWeight(Context);;
}

void UMyAnimLayers::SetupTargetLockTurnInPlaceRecoveryState(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	MainAnimInstance->TargetLockTurnInPlaceStateWeight = 0.0f;
}

void UMyAnimLayers::SetupTargetLockTurnInPlaceRecoveryAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	if (!IdleSequence)
	{
		return;
	}

	FSequencePlayerReference SequencePlayer;
	bool bSuccessed = false;
	USequencePlayerLibrary::ConvertToSequencePlayerPure(Node, SequencePlayer, bSuccessed);
	if (!bSuccessed)
	{
		return;
	}

	USequencePlayerLibrary::SetSequence(SequencePlayer, IdleSequence);
	USequencePlayerLibrary::SetAccumulatedTime(SequencePlayer, 0.0f);
}

void UMyAnimLayers::SetupStartAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	const bool bRun = MainAnimInstance->LocomotionState == ELocomotionState::Run;
	const float StartAngle = MainAnimInstance->StartAngle;

	// 각도 구간은 (Min, Max]이다
	UAnimSequence* Sequence = nullptr;
	if (StartAngle <= -135.0f)
	{
		Sequence = bRun ? RunStart_Left180 : WalkStart_Left180;
	}
	else if (StartAngle <= -45.0f)
	{
		Sequence = bRun ? RunStart_Left90 : WalkStart_Left90;
	}
	else if (StartAngle <= 45.0f)
	{
		Sequence = bRun ? RunStart_Fwd : WalkStart_Fwd;
	}
	else if (StartAngle <= 135.0f)
	{
		Sequence = bRun ? RunStart_Right90 : WalkStart_Right90;
	}
	else
	{
		Sequence = bRun ? RunStart_Right180 : WalkStart_Right180;
	}

	ResetSequencePlayer(Node, Sequence);
}

void UMyAnimLayers::SetupStopAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	const bool bRun = MainAnimInstance->LocomotionStateLastUpdate == ELocomotionState::Run;
	ResetSequencePlayer(Node, bRun ? RunStop : WalkStop);
}

void UMyAnimLayers::SetupStartAnim_TargetLock(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	const bool bRun = MainAnimInstance->LocomotionState == ELocomotionState::Run;

	// 출발 직후에는 속도가 거의 0이라 월드 입력 방향을 캐릭터 기준 각도로 바꿔 쓴다
	// 오른쪽이 양수로 BS_Walk_Locked 축과 같은 규약이다
	const FVector& InputVector = MainAnimInstance->InputVector;
	const float Direction = InputVector.IsNearlyZero() ? 0.0f :
		FMath::FindDeltaAngleDegrees(MainAnimInstance->WorldRotation.Yaw, InputVector.Rotation().Yaw);

	// 시계 방향 순서다
	UAnimSequence* const WalkSequences[8] = {
		WalkStart_TargetLock_Fwd, WalkStart_TargetLock_FwdRight45, WalkStart_TargetLock_Right90, WalkStart_TargetLock_BwdRight45,
		WalkStart_TargetLock_Bwd, WalkStart_TargetLock_BwdLeft45, WalkStart_TargetLock_Left90, WalkStart_TargetLock_FwdLeft45 };
	UAnimSequence* const RunSequences[8] = {
		RunStart_TargetLock_Fwd, RunStart_TargetLock_FwdRight45, RunStart_TargetLock_Right90, RunStart_TargetLock_BwdRight45,
		RunStart_TargetLock_Bwd, RunStart_TargetLock_BwdLeft45, RunStart_TargetLock_Left90, RunStart_TargetLock_FwdLeft45 };

	// 45도 구간 중심에 가장 가까운 방향을 고른다. -4..4를 0..7로 옮기며 ±180은 Bwd로 모인다
	const int32 SectorIndex = (FMath::RoundToInt(FRotator::NormalizeAxis(Direction) / 45.0f) + 8) % 8;
	ResetSequencePlayer(Node, bRun ? RunSequences[SectorIndex] : WalkSequences[SectorIndex]);
}

void UMyAnimLayers::SetupStopAnim_TargetLock(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	const bool bRun = MainAnimInstance->LocomotionStateLastUpdate == ELocomotionState::Run;

	// 정지 직전의 이동 방향을 쓴다. UpdateCycleBlendSpaceAnim의 방향 계산과 같다
	const FVector& LocalVelocity = MainAnimInstance->LocalVelocity;
	const float Direction = LocalVelocity.IsNearlyZero() ? 0.0f :
		FMath::RadiansToDegrees(FMath::Atan2(LocalVelocity.Y, LocalVelocity.X));

	// 시계 방향 순서다
	UAnimSequence* const WalkSequences[8] = {
		WalkStop_TargetLock_Fwd, WalkStop_TargetLock_FwdRight45, WalkStop_TargetLock_Right90, WalkStop_TargetLock_BwdRight45,
		WalkStop_TargetLock_Bwd, WalkStop_TargetLock_BwdLeft45, WalkStop_TargetLock_Left90, WalkStop_TargetLock_FwdLeft45 };
	UAnimSequence* const RunSequences[8] = {
		RunStop_TargetLock_Fwd, RunStop_TargetLock_FwdRight45, RunStop_TargetLock_Right90, RunStop_TargetLock_BwdRight45,
		RunStop_TargetLock_Bwd, RunStop_TargetLock_BwdLeft45, RunStop_TargetLock_Left90, RunStop_TargetLock_FwdLeft45 };

	// 45도 구간 중심에 가장 가까운 방향을 고른다. -4..4를 0..7로 옮기며 ±180은 Bwd로 모인다
	const int32 SectorIndex = (FMath::RoundToInt(FRotator::NormalizeAxis(Direction) / 45.0f) + 8) % 8;
	ResetSequencePlayer(Node, bRun ? RunSequences[SectorIndex] : WalkSequences[SectorIndex]);
}

void UMyAnimLayers::SetupHangMoveAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	FSequenceEvaluatorReference SequenceEvaluator;
	bool bSuccessed;
	USequenceEvaluatorLibrary::ConvertToSequenceEvaluatorPure(Node, SequenceEvaluator, bSuccessed);
	if (!bSuccessed)
	{
		return;
	}

	UAnimSequence* Sequence = GetDesiredHangMoveSequence();
	USequenceEvaluatorLibrary::SetSequence(SequenceEvaluator, Sequence);
}

void UMyAnimLayers::UpdateHangMoveAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	FSequenceEvaluatorReference SequenceEvaluator;
	bool bSuccessed;
	USequenceEvaluatorLibrary::ConvertToSequenceEvaluatorPure(Node, SequenceEvaluator, bSuccessed);
	if (!bSuccessed)
	{
		return;
	}

	UAnimSequence* Sequence = GetDesiredHangMoveSequence();
	USequenceEvaluatorLibrary::SetSequenceWithInertialBlending(Context, SequenceEvaluator, Sequence, 0.2f);
	
	MainAnimInstance->PlayRate = MainAnimInstance->ComputeCycleAnimPlayRate(FMath::Abs(MainAnimInstance->LocalVelocity.Y));
	USequenceEvaluatorLibrary::AdvanceTime(Context, SequenceEvaluator, MainAnimInstance->PlayRate);
}

void UMyAnimLayers::SetupPivotAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	FSequenceEvaluatorReference SequenceEvaluator;
	bool bSuccessed;
	USequenceEvaluatorLibrary::ConvertToSequenceEvaluatorPure(Node, SequenceEvaluator, bSuccessed);

	MainAnimInstance->SetupPivotValues();
	PivotStartingAcceleration = MainAnimInstance->WorldAcceleration.GetSafeNormal2D();

	UAnimSequence* Sequence = GetDesiredPivotSequence();
	USequenceEvaluatorLibrary::SetSequence(SequenceEvaluator, Sequence);

	USequenceEvaluatorLibrary::SetExplicitTime(SequenceEvaluator, 0.0f);

	MainAnimInstance->bShouldRepivot = false;
}

void UMyAnimLayers::UpdatePivotAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	// Inertial transition이라 pivot state 하나만 업데이트된다
	MainAnimInstance->CurrentPivotStateWeight = UAnimExecutionContextLibrary::GetCurrentWeight(Context);

	FSequenceEvaluatorReference SequenceEvaluator;
	bool bSuccessed;
	USequenceEvaluatorLibrary::ConvertToSequenceEvaluatorPure(Node, SequenceEvaluator, bSuccessed);

	const FVector PredictedPivotLocation = UAnimCharacterMovementLibrary::PredictGroundMovementPivotLocation(
		MainAnimInstance->WorldAcceleration, MainAnimInstance->WorldVelocity, MainAnimInstance->GroundFriction);

	if (!PredictedPivotLocation.IsZero())
	{
		const float PivotDistance = PredictedPivotLocation.Size2D();
		UAnimDistanceMatchingLibrary::DistanceMatchToTarget(SequenceEvaluator, PivotDistance, DistanceCurveName);
	}
	else
	{
		const float Displacement = MainAnimInstance->DisplacementSinceLastUpdate;
		UAnimDistanceMatchingLibrary::AdvanceTimeByDistanceMatching(Context, SequenceEvaluator, Displacement, DistanceCurveName);
	}
}

void UMyAnimLayers::SetupJumpAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	FSequenceEvaluatorReference SequenceEvaluator;
	bool bSuccessed;
	USequenceEvaluatorLibrary::ConvertToSequenceEvaluatorPure(Node, SequenceEvaluator, bSuccessed);

	UAnimSequence* Sequence = GetDesiredJumpSequence();
	USequenceEvaluatorLibrary::SetSequence(SequenceEvaluator, Sequence);

	const float StartTime = Sequence ? FMath::Min(JumpStartTimeOffset, Sequence->GetPlayLength()) : 0.0f;
	USequenceEvaluatorLibrary::SetExplicitTime(SequenceEvaluator, StartTime);

	CachedFallLoopSequence = nullptr;
	CachedFallLoopAccumulatedTime = 0.0f;
}

void UMyAnimLayers::UpdateJumpAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	FSequenceEvaluatorReference SequenceEvaluator;
	bool bSuccessed;
	USequenceEvaluatorLibrary::ConvertToSequenceEvaluatorPure(Node, SequenceEvaluator, bSuccessed);

	USequenceEvaluatorLibrary::AdvanceTime(Context, SequenceEvaluator, 1.0f);

	const UAnimSequenceBase* Sequence = USequenceEvaluatorLibrary::GetSequence(SequenceEvaluator);
	if (Sequence && USequenceEvaluatorLibrary::GetAccumulatedTime(SequenceEvaluator) >= Sequence->GetPlayLength() - UE_KINDA_SMALL_NUMBER)
	{
		MainAnimInstance->NotifyJumpStartEnd();
	}
}

void UMyAnimLayers::UpdateFallLoopAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	FSequencePlayerReference SequencePlayer;
	bool bSuccessed;
	USequencePlayerLibrary::ConvertToSequencePlayerPure(Node, SequencePlayer, bSuccessed);

	CachedFallLoopSequence = USequencePlayerLibrary::GetSequencePure(SequencePlayer);
	CachedFallLoopAccumulatedTime = USequencePlayerLibrary::GetAccumulatedTime(SequencePlayer);
}

void UMyAnimLayers::SetupFallLandAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	bGroundSnapDone = false;

	FSequenceEvaluatorReference SequenceEvaluator;
	bool bSuccessed;
	USequenceEvaluatorLibrary::ConvertToSequenceEvaluatorPure(Node, SequenceEvaluator, bSuccessed);

	CacheFallLandDistanceCurveData();

	// 이미 Land 클립의 거리 범위 안이면 곧바로 착지 클립으로 시작한다
	if (bFallLandDistanceCurveValid && MainAnimInstance->GroundDistance <= FallLandStartDistance)
	{
		bUseFallLandDistanceMatching = true;
		UMyAnimFunctionLibrary::SetSequenceEvaluatorLooping(SequenceEvaluator, false);

		USequenceEvaluatorLibrary::SetSequence(SequenceEvaluator, Fall_Land);
		USequenceEvaluatorLibrary::SetExplicitTime(SequenceEvaluator, 0.0f);
		return;
	}

	// 아직 범위 밖이면 FallLoop을 이어서 반복 재생한다
	bUseFallLandDistanceMatching = false;
	UMyAnimFunctionLibrary::SetSequenceEvaluatorLooping(SequenceEvaluator, true);
	if (CachedFallLoopSequence)
	{
		USequenceEvaluatorLibrary::SetSequence(SequenceEvaluator, CachedFallLoopSequence);
		USequenceEvaluatorLibrary::SetExplicitTime(SequenceEvaluator, CachedFallLoopAccumulatedTime);
	}
	else
	{
		USequenceEvaluatorLibrary::SetSequence(SequenceEvaluator, Fall_Loop);
		USequenceEvaluatorLibrary::SetExplicitTime(SequenceEvaluator, 0.0f);
	}
}

void UMyAnimLayers::UpdateFallLandAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	FSequenceEvaluatorReference SequenceEvaluator;
	bool bSuccessed;
	USequenceEvaluatorLibrary::ConvertToSequenceEvaluatorPure(Node, SequenceEvaluator, bSuccessed);

	if (MainAnimInstance->bIsOnGround)
	{
		if (!bGroundSnapDone)
		{
			UAnimDistanceMatchingLibrary::DistanceMatchToTarget(SequenceEvaluator, 0.0f, JumpDistanceCurveName);
			bGroundSnapDone = true;
		}
		else
		{
			USequenceEvaluatorLibrary::AdvanceTime(Context, SequenceEvaluator, 1.0f);
		}
		return;
	}

	// Land 클립의 거리 범위로 처음 진입한 경우
	if (!bUseFallLandDistanceMatching &&
		bFallLandDistanceCurveValid &&
		MainAnimInstance->GroundDistance <= FallLandStartDistance)
	{
		bUseFallLandDistanceMatching = true;
		USequenceEvaluatorLibrary::SetSequenceWithInertialBlending(Context, SequenceEvaluator, Fall_Land, 0.2f);
	}

	if (bUseFallLandDistanceMatching)
	{
		UMyAnimFunctionLibrary::SetSequenceEvaluatorLooping(SequenceEvaluator, false);

		const float DistanceToMatch = FMath::Clamp(
			MainAnimInstance->GroundDistance, 0.0f, FallLandStartDistance);
		UAnimDistanceMatchingLibrary::DistanceMatchToTarget(
			SequenceEvaluator, DistanceToMatch, JumpDistanceCurveName);
		return;
	}

	// 아직 커브 범위 밖이라 FallLoop을 계속 반복 재생한다
	UMyAnimFunctionLibrary::SetSequenceEvaluatorLooping(SequenceEvaluator, true);
	USequenceEvaluatorLibrary::AdvanceTime(Context, SequenceEvaluator, 1.0f);
}

bool UMyAnimLayers::ShouldEnterTargetLockTurnInPlace() const
{
	if (!MainAnimInstance->CanUseTargetLockTurnInPlace())
	{
		return false;
	}

	const float TargetLockYawError = FMath::FindDeltaAngleDegrees(
		MainAnimInstance->WorldRotation.Yaw,
		MainAnimInstance->TargetLockContext.CharacterTargetRotation.Yaw);
	return FMath::Abs(TargetLockYawError) >= TargetLockTurnInPlaceStartAngle;
}

bool UMyAnimLayers::HasTargetLockTurnInPlaceTargetChanged() const
{
	return TargetLockTurnInPlaceTarget != MainAnimInstance->TargetLockContext.LockedTarget;
}

bool UMyAnimLayers::ShouldReenterTargetLockTurnInPlace() const
{
	if (!MainAnimInstance->CanUseTargetLockTurnInPlace())
	{
		return false;
	}

	const float TargetLockYawError = FMath::FindDeltaAngleDegrees(
		MainAnimInstance->WorldRotation.Yaw,
		MainAnimInstance->TargetLockContext.CharacterTargetRotation.Yaw);
	return FMath::Abs(TargetLockYawError) >= TargetLockTurnInPlaceStartAngle;
}

bool UMyAnimLayers::ShouldExitTargetLockTurnInPlaceRecovery() const
{
	if (!MainAnimInstance->CanUseTargetLockTurnInPlace())
	{
		return true;
	}

	const float TargetLockYawError = FMath::FindDeltaAngleDegrees(
		MainAnimInstance->WorldRotation.Yaw,
		MainAnimInstance->TargetLockContext.CharacterTargetRotation.Yaw);
	return FMath::Abs(TargetLockYawError) < TargetLockTurnInPlaceStartAngle;
}

UAnimSequence* UMyAnimLayers::GetDesiredTargetLockTurnInPlaceSequence(float SignedTurnAngle) const
{
	const bool bTurnRight = SignedTurnAngle > 0.0f;
	const bool bUse180 = FMath::Abs(SignedTurnAngle) >= TargetLockTurnInPlace180Threshold;

	if (bUse180)
	{
		UAnimSequence* Turn180Sequence = bTurnRight ? TurnInPlace_TargetLock_Right180 : TurnInPlace_TargetLock_Left180;
		if (Turn180Sequence)
		{
			return Turn180Sequence;
		}
	}

	return bTurnRight ? TurnInPlace_TargetLock_Right90 : TurnInPlace_TargetLock_Left90;
}

UAnimSequence* UMyAnimLayers::GetDesiredHangMoveSequence()
{
	return MainAnimInstance->LocalVelocity.Y >= 0.0f ? HangMoveRight : HangMoveLeft;
}

UAnimSequence* UMyAnimLayers::GetDesiredPivotSequence()
{
	const bool bTurnRight = MainAnimInstance->PivotAngle > 0.f;

	if (!MainAnimInstance->bIsRunning)
	{
		return bTurnRight ? WalkPivot_TurnRight : WalkPivot_TurnLeft;
	}
	else
	{
		return bTurnRight ? RunPivot_TurnRight : RunPivot_TurnLeft;
	}
}

UAnimSequence* UMyAnimLayers::GetDesiredJumpSequence() const
{
	if (!MainAnimInstance->bJumpStartedFromMove)
	{
		return Jump_FromIdle;
	}

	if (!MainAnimInstance->TargetLockContext.bIsTargetLocked)
	{
		return Jump_FromMove;
	}

	const FVector& LocalVelocity = MainAnimInstance->LocalVelocity;
	const float Direction = LocalVelocity.IsNearlyZero() ? 0.0f :
		FMath::RadiansToDegrees(FMath::Atan2(LocalVelocity.Y, LocalVelocity.X));

	UAnimSequence* Sequences[4] = {Jump_TargetLock_Fwd, Jump_TargetLock_Right, Jump_TargetLock_Bwd, Jump_TargetLock_Left };

	const int32 SectorIndex = (FMath::RoundToInt(FRotator::NormalizeAxis(Direction) / 90.0f) + 4) % 4;
	return Sequences[SectorIndex] ? Sequences[SectorIndex] : Jump_FromMove.Get();
}

bool UMyAnimLayers::CacheFallLandDistanceCurveData()
{
	bFallLandDistanceCurveValid = false;
	FallLandStartDistance = 0.0f;

	// FAnimCurveBufferAccess 생성자가 시퀀스를 널 체크 없이 역참조한다
	if (!Fall_Land)
	{
		return false;
	}

	FAnimCurveBufferAccess BufferAccess(Fall_Land, JumpDistanceCurveName);
	if (!BufferAccess.IsValid())
	{
		return false;
	}

	const int32 NumSamples = BufferAccess.GetNumSamples();
	if (NumSamples < 2)
	{
		return false;
	}

	FallLandStartDistance = -BufferAccess.GetValue(0);
	bFallLandDistanceCurveValid = true;
	return true;
}
