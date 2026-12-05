// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Animation/AnimInstance.h"
#include "MyAnimLayers.generated.h"

class UMyAnimInstance;
class AActor;
struct FAnimNodeReference;
struct FAnimUpdateContext;
class UAnimSequence;
class UAnimSequenceBase;
class UBlendSpace;

UCLASS()
class ACTIONGAME_API UMyAnimLayers : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;
	
	UFUNCTION(BlueprintPure, meta = (BlueprintThreadSafe))
	UMyAnimInstance* GetMainAnimInstance() const { return MainAnimInstance; }

protected:

	UMyAnimInstance* MainAnimInstance;

	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void UpdateCycleBlendSpaceAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);

	UFUNCTION(BlueprintPure, meta = (BlueprintThreadSafe))
	bool ShouldEnterTargetLockTurnInPlace() const;
	UFUNCTION(BlueprintPure, meta = (BlueprintThreadSafe))
	bool HasTargetLockTurnInPlaceTargetChanged() const;
	UFUNCTION(BlueprintPure, meta = (BlueprintThreadSafe))
	bool ShouldReenterTargetLockTurnInPlace() const;
	UFUNCTION(BlueprintPure, meta = (BlueprintThreadSafe))
	bool ShouldExitTargetLockTurnInPlaceRecovery() const;
	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void UpdateTargetLockTurnInPlaceState(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void SetupTargetLockTurnInPlaceAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void SetupTargetLockTurnInPlaceRecoveryState(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void SetupTargetLockTurnInPlaceRecoveryAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);


	// Start / Stop

	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void SetupStartAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void SetupStopAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void SetupStartAnim_TargetLock(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void SetupStopAnim_TargetLock(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);

	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void SetupHangMoveAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void UpdateHangMoveAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);

	// Pivot

	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void SetupPivotAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void UpdatePivotAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);

	// Jump

	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void SetupJumpAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void UpdateJumpAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);

	// Fall

	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void UpdateFallLoopAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void SetupFallLandAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, meta = (BlueprintThreadSafe))
	void UpdateFallLandAnim(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);

private:

	UAnimSequence* GetDesiredTargetLockTurnInPlaceSequence(float SignedTurnAngle) const;
	FORCEINLINE UAnimSequence* GetDesiredHangMoveSequence();
	FORCEINLINE UAnimSequence* GetDesiredPivotSequence();
	UAnimSequence* GetDesiredJumpSequence() const;

	// FallLoop 시퀀스 플레이어의 재생 상태 캐시다
	// FallLand evaluator가 이 값을 이어받아 발 위상이 끊기지 않게 한다
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> CachedFallLoopSequence;

	float CachedFallLoopAccumulatedTime = 0.0f;

	bool bUseFallLandDistanceMatching = false;
	bool bFallLandDistanceCurveValid = false;
	float FallLandStartDistance = 0.0f;
	bool bGroundSnapDone = false;

	bool CacheFallLandDistanceCurveData();

	TWeakObjectPtr<AActor> TargetLockTurnInPlaceTarget;

protected:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Idle"))
	TObjectPtr<UAnimSequence> IdleSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TurnInPlace"))
	TObjectPtr<UAnimSequence> TurnInPlace_TargetLock_Left90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TurnInPlace"))
	TObjectPtr<UAnimSequence> TurnInPlace_TargetLock_Right90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TurnInPlace"))
	TObjectPtr<UAnimSequence> TurnInPlace_TargetLock_Left180;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TurnInPlace"))
	TObjectPtr<UAnimSequence> TurnInPlace_TargetLock_Right180;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "TurnInPlace", ClampMin = "0.0", ClampMax = "180.0"))
	float TargetLockTurnInPlaceStartAngle = 30.0f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "TurnInPlace", ClampMin = "90.0", ClampMax = "180.0"))
	float TargetLockTurnInPlace180Threshold = 135.0f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "TurnInPlace", ClampMin = "0.0", ClampMax = "180.0"))
	float TargetLockTurnInPlaceMaxAngle = 180.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|WalkStart"))
	TObjectPtr<UAnimSequence> WalkStart_Left180;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|WalkStart"))
	TObjectPtr<UAnimSequence> WalkStart_Left90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|WalkStart"))
	TObjectPtr<UAnimSequence> WalkStart_Fwd;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|WalkStart"))
	TObjectPtr<UAnimSequence> WalkStart_Right90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|WalkStart"))
	TObjectPtr<UAnimSequence> WalkStart_Right180;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|RunStart"))
	TObjectPtr<UAnimSequence> RunStart_Left180;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|RunStart"))
	TObjectPtr<UAnimSequence> RunStart_Left90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|RunStart"))
	TObjectPtr<UAnimSequence> RunStart_Fwd;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|RunStart"))
	TObjectPtr<UAnimSequence> RunStart_Right90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|RunStart"))
	TObjectPtr<UAnimSequence> RunStart_Right180;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStart"))
	TObjectPtr<UAnimSequence> WalkStart_TargetLock_Fwd;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStart"))
	TObjectPtr<UAnimSequence> WalkStart_TargetLock_FwdLeft45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStart"))
	TObjectPtr<UAnimSequence> WalkStart_TargetLock_FwdRight45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStart"))
	TObjectPtr<UAnimSequence> WalkStart_TargetLock_Left90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStart"))
	TObjectPtr<UAnimSequence> WalkStart_TargetLock_Right90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStart"))
	TObjectPtr<UAnimSequence> WalkStart_TargetLock_BwdLeft45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStart"))
	TObjectPtr<UAnimSequence> WalkStart_TargetLock_BwdRight45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStart"))
	TObjectPtr<UAnimSequence> WalkStart_TargetLock_Bwd;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStart"))
	TObjectPtr<UAnimSequence> RunStart_TargetLock_Fwd;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStart"))
	TObjectPtr<UAnimSequence> RunStart_TargetLock_FwdLeft45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStart"))
	TObjectPtr<UAnimSequence> RunStart_TargetLock_FwdRight45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStart"))
	TObjectPtr<UAnimSequence> RunStart_TargetLock_Left90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStart"))
	TObjectPtr<UAnimSequence> RunStart_TargetLock_Right90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStart"))
	TObjectPtr<UAnimSequence> RunStart_TargetLock_BwdLeft45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStart"))
	TObjectPtr<UAnimSequence> RunStart_TargetLock_BwdRight45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStart"))
	TObjectPtr<UAnimSequence> RunStart_TargetLock_Bwd;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Cycle"))
	TObjectPtr<UAnimSequence> Walk_Fwd;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Cycle"))
	TObjectPtr<UAnimSequence> Run_Fwd;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Cycle"))
	TObjectPtr<UBlendSpace> Walk_TargetLock;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Cycle"))
	TObjectPtr<UBlendSpace> Run_TargetLock;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Stop"))
	TObjectPtr<UAnimSequence> WalkStop;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Stop"))
	TObjectPtr<UAnimSequence> RunStop;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStop"))
	TObjectPtr<UAnimSequence> WalkStop_TargetLock_Fwd;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStop"))
	TObjectPtr<UAnimSequence> WalkStop_TargetLock_FwdLeft45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStop"))
	TObjectPtr<UAnimSequence> WalkStop_TargetLock_FwdRight45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStop"))
	TObjectPtr<UAnimSequence> WalkStop_TargetLock_Left90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStop"))
	TObjectPtr<UAnimSequence> WalkStop_TargetLock_Right90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStop"))
	TObjectPtr<UAnimSequence> WalkStop_TargetLock_BwdLeft45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStop"))
	TObjectPtr<UAnimSequence> WalkStop_TargetLock_BwdRight45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockWalkStop"))
	TObjectPtr<UAnimSequence> WalkStop_TargetLock_Bwd;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStop"))
	TObjectPtr<UAnimSequence> RunStop_TargetLock_Fwd;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStop"))
	TObjectPtr<UAnimSequence> RunStop_TargetLock_FwdLeft45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStop"))
	TObjectPtr<UAnimSequence> RunStop_TargetLock_FwdRight45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStop"))
	TObjectPtr<UAnimSequence> RunStop_TargetLock_Left90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStop"))
	TObjectPtr<UAnimSequence> RunStop_TargetLock_Right90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStop"))
	TObjectPtr<UAnimSequence> RunStop_TargetLock_BwdLeft45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStop"))
	TObjectPtr<UAnimSequence> RunStop_TargetLock_BwdRight45;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockRunStop"))
	TObjectPtr<UAnimSequence> RunStop_TargetLock_Bwd;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Jump"))
	TObjectPtr<UAnimSequence> Jump_FromMove;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Jump"))
	TObjectPtr<UAnimSequence> Jump_FromIdle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockJump"))
	TObjectPtr<UAnimSequence> Jump_TargetLock_Fwd;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockJump"))
	TObjectPtr<UAnimSequence> Jump_TargetLock_Right;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockJump"))
	TObjectPtr<UAnimSequence> Jump_TargetLock_Bwd;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|TargetLockJump"))
	TObjectPtr<UAnimSequence> Jump_TargetLock_Left;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "Jump", ClampMin = "0.0"))
	float JumpStartTimeOffset = 8.0f / 60.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Fall"))
	TObjectPtr<UAnimSequence> Fall_Loop;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Fall"))
	TObjectPtr<UAnimSequence> Fall_Land;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Hang"))
	TObjectPtr<UAnimSequence> HangIdle;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Hang"))
	TObjectPtr<UAnimSequence> HangMoveUp;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Hang"))
	TObjectPtr<UAnimSequence> HangMoveDown;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Hang"))
	TObjectPtr<UAnimSequence> HangMoveLeft;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Category = "AnimSet|Hang"))
	TObjectPtr<UAnimSequence> HangMoveRight;

	UPROPERTY(EditDefaultsOnly, meta = (Category = "AnimSet|Pivot"))
	TObjectPtr<UAnimSequence> WalkPivot_TurnRight;
	UPROPERTY(EditDefaultsOnly, meta = (Category = "AnimSet|Pivot"))
	TObjectPtr<UAnimSequence> WalkPivot_TurnLeft;
	UPROPERTY(EditDefaultsOnly, meta = (Category = "AnimSet|Pivot"))
	TObjectPtr<UAnimSequence> RunPivot_TurnRight;
	UPROPERTY(EditDefaultsOnly, meta = (Category = "AnimSet|Pivot"))
	TObjectPtr<UAnimSequence> RunPivot_TurnLeft;

	FVector PivotStartingAcceleration;
};
