// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Skills/MySkillInstance.h"
#include "SkillInstance_Attack.generated.h"

struct FInputActionInstance;
class ACharacter;

struct FAttackComboInputBuffer
{
	bool bInputOpen = false;
	bool bBranchPassed = false;
	bool bBuffered = false;
	TWeakObjectPtr<AActor> LockedTarget;
	FVector2D MovementVector = FVector2D::ZeroVector;

	void Reset()
	{
		bInputOpen = false;
		bBranchPassed = false;
		bBuffered = false;
		LockedTarget.Reset();
		MovementVector = FVector2D::ZeroVector;
	}
};

/**
 *
 */
UCLASS()
class ACTIONGAME_API USkillInstance_Attack : public UMySkillInstance
{
	GENERATED_BODY()

public:
	virtual bool Initialize(UMySkillData* InSkillData, AActor* InAvatarActor, AActor* InSourceItem) override;
	virtual void Deinitialize() override;
	virtual bool ExecuteSkill(const FInputActionInstance& Instance, const FVector2D& MovementVector, AActor* LockedTarget) override;
	virtual void HandleSkillPressedWhileActive(const FInputActionInstance& Instance, const FVector2D& MovementVector, AActor* LockedTarget) override;
	virtual void OnSkillEnd(bool bCanceled) override;

	virtual void OnSkillMontageEnded(UAnimMontage* Montage, bool bInterrupted, int32 MontageInstanceID) override;
	virtual void OnSkillMontageBlendingOutStarted(UAnimMontage* Montage, bool bInterrupted) override;

	void SetComboInputOpen(bool bOpen);
	void OnComboBranch(float StartPosition);
	virtual void OnAttackHit(AActor* Instigator, AActor* TargetActor, const FVector& ImpactPoint);

protected:
	bool ApplyAttackFacing(ACharacter* AvatarCharacter, const FVector2D& MovementVector, AActor* LockedTarget) const;
	bool PlayAttackMove(UAnimMontage* AttackMontage, int32 MoveIndex, AActor* LockedTarget, float BlendInTimeOverride, float StartPosition);
	bool AdvanceCombo(int32 NextMoveIndex, const FVector2D& MovementVector, AActor* LockedTarget, float BlendInTime, float StartPosition);

	bool CalculateCapsuleAttackDistances(const ACharacter* AvatarCharacter, const AActor* TargetActor,
		float& OutCurrentDistance, float& OutCapsuleContactDistance) const;
	bool SetupAttackWarpTarget(ACharacter* AvatarCharacter, AActor* TargetActor, float WarpStopDistance);
	void ClearAttackWarpTarget();
	void ResetComboState();

	FAttackComboInputBuffer ComboInputBuffer;
};
