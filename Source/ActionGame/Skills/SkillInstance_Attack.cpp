// Fill out your copyright notice in the Description page of Project Settings.


#include "Skills/SkillInstance_Attack.h"
#include "Skills/SkillData_Attack.h"
#include "Characters/MyCharacter.h"
#include "Combat/MyCombatComponent.h"
#include "Items/MyWeapon.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "Combat/HitReceiver.h"
#include "MotionWarpingComponent.h"

bool USkillInstance_Attack::Initialize(UMySkillData* InSkillData, AActor* InAvatarActor, AActor* InSourceItem)
{
	const USkillData_Attack* AttackData = Cast<USkillData_Attack>(InSkillData);
	if (!AttackData || !Cast<AMyWeapon>(InSourceItem)
		|| AttackData->SkillMontages.IsEmpty()
		|| !AttackData->LungeAttackMontage
		|| AttackData->AttackRangeOffset < 0.0f || AttackData->AttackWarpTargetName.IsNone())
	{
		return false;
	}

	for (const TObjectPtr<UAnimMontage>& SkillMontage : AttackData->SkillMontages)
	{
		if (!SkillMontage)
		{
			return false;
		}
	}

	ResetComboState();
	return Super::Initialize(InSkillData, InAvatarActor, InSourceItem);
}

void USkillInstance_Attack::Deinitialize()
{
	ClearAttackWarpTarget();

	ResetComboState();
	Super::Deinitialize();
}

bool USkillInstance_Attack::ExecuteSkill(const FInputActionInstance& Instance, const FVector2D& MovementVector, AActor* LockedTarget)
{
	ACharacter* AvatarCharacter = CastChecked<ACharacter>(AvatarActor.Get());

	ResetComboState();
	ClearAttackWarpTarget();

	const USkillData_Attack* AttackData = CastChecked<USkillData_Attack>(SkillData);
	float CurrentTargetDistance = 0.0f;
	float CapsuleContactDistance = 0.0f;
	const bool bHasCapsuleAttackDistances =
		IsValid(LockedTarget) &&
		CalculateCapsuleAttackDistances(AvatarCharacter, LockedTarget, CurrentTargetDistance, CapsuleContactDistance);
	const float NormalAttackMaxDistance = CapsuleContactDistance + AttackData->AttackRangeOffset;
	const bool bShouldLunge = bHasCapsuleAttackDistances && CurrentTargetDistance > NormalAttackMaxDistance;
	UAnimMontage* AttackMontage = bShouldLunge
		? AttackData->LungeAttackMontage
		: AttackData->SkillMontages[0];

	if (!ApplyAttackFacing(AvatarCharacter, MovementVector, LockedTarget))
	{
		return false;
	}

	return PlayAttackMove(AttackMontage, 0, LockedTarget, -1.0f, 0.0f);
}

void USkillInstance_Attack::HandleSkillPressedWhileActive(const FInputActionInstance& Instance, const FVector2D& MovementVector, AActor* LockedTarget)
{
	const AMyCharacter* AvatarCharacter = Cast<AMyCharacter>(AvatarActor.Get());
	if (AvatarCharacter && !SkillData->CheckAvatarTags(*AvatarCharacter))
	{
		return;
	}

	const USkillData_Attack* AttackData = CastChecked<USkillData_Attack>(SkillData);

	if (ComboInputBuffer.bInputOpen)
	{
		if (!ComboInputBuffer.bBranchPassed)
		{
			ComboInputBuffer.bBuffered = true;
			ComboInputBuffer.LockedTarget = LockedTarget;
			ComboInputBuffer.MovementVector = MovementVector;
			return;
		}

		AdvanceCombo(CurrentMontageIndex + 1, MovementVector, LockedTarget, AttackData->ComboLateBlendInTime, 0.0f);
		return;
	}

	if (bCancelWindowOpen)
	{
		AdvanceCombo(0, MovementVector, LockedTarget, AttackData->ComboLateBlendInTime, 0.0f);
	}
}

void USkillInstance_Attack::SetComboInputOpen(bool bOpen)
{
	if (!bOpen)
	{
		ComboInputBuffer.Reset();
		return;
	}

	ComboInputBuffer.bInputOpen = true;
}

void USkillInstance_Attack::OnComboBranch(float StartPosition)
{
	ComboInputBuffer.bBranchPassed = true;
	if (!ComboInputBuffer.bBuffered)
	{
		return;
	}

	const FVector2D MovementVector = ComboInputBuffer.MovementVector;
	AActor* LockedTarget = ComboInputBuffer.LockedTarget.Get();
	ComboInputBuffer.Reset();
	AdvanceCombo(CurrentMontageIndex + 1, MovementVector, LockedTarget, 0.0f, StartPosition);
}

bool USkillInstance_Attack::ApplyAttackFacing(ACharacter* AvatarCharacter, const FVector2D& MovementVector, AActor* LockedTarget) const
{
	if (IsValid(LockedTarget))
	{
		FVector DesiredLookAtVector = LockedTarget->GetActorLocation() - AvatarCharacter->GetActorLocation();
		DesiredLookAtVector.Z = 0.0f;
		if (!DesiredLookAtVector.IsNearlyZero())
		{
			const FRotator DesiredRotation = FRotationMatrix::MakeFromXZ(DesiredLookAtVector, AvatarCharacter->GetActorUpVector()).Rotator();
			AvatarCharacter->SetActorRotation(DesiredRotation);
		}
		return true;
	}

	if (!MovementVector.IsNearlyZero())
	{
		AController* AvatarController = AvatarCharacter->GetController();
		if (!AvatarController)
		{
			return false;
		}

		const FRotator ControlRotation = AvatarController->GetControlRotation();
		const FRotator YawRotation(0, ControlRotation.Yaw, 0);
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		const FVector DesiredLookAtVector = ForwardDirection * MovementVector.Y + RightDirection * MovementVector.X;
		const FRotator DesiredRotation = FRotationMatrix::MakeFromXZ(DesiredLookAtVector, AvatarCharacter->GetActorUpVector()).Rotator();
		AvatarCharacter->SetActorRotation(DesiredRotation);
	}

	return true;
}

bool USkillInstance_Attack::PlayAttackMove(UAnimMontage* AttackMontage, int32 MoveIndex, AActor* LockedTarget, float BlendInTimeOverride, float StartPosition)
{
	ACharacter* AvatarCharacter = CastChecked<ACharacter>(AvatarActor.Get());
	AMyWeapon* SourceWeapon = Cast<AMyWeapon>(SourceItem.Get());
	if (!SourceWeapon)
	{
		return false;
	}

	if (!PlaySkillMontage(AttackMontage, BlendInTimeOverride, StartPosition))
	{
		return false;
	}

	CurrentMontageIndex = MoveIndex;
	ComboInputBuffer.Reset();

	float CurrentTargetDistance = 0.0f;
	float CapsuleContactDistance = 0.0f;
	if (IsValid(LockedTarget) && CalculateCapsuleAttackDistances(AvatarCharacter, LockedTarget, CurrentTargetDistance, CapsuleContactDistance))
	{
		const float WarpStopDistance = FMath::Min(CurrentTargetDistance, CapsuleContactDistance);
		if (!SetupAttackWarpTarget(AvatarCharacter, LockedTarget, WarpStopDistance))
		{
			StopActiveMontage();
			return false;
		}
	}
	else
	{
		ClearAttackWarpTarget();
	}

	SourceWeapon->InitWeaponForAttack(this, AttackMontage);
	return true;
}

bool USkillInstance_Attack::AdvanceCombo(int32 NextMoveIndex, const FVector2D& MovementVector, AActor* LockedTarget, float BlendInTime, float StartPosition)
{
	ACharacter* AvatarCharacter = CastChecked<ACharacter>(AvatarActor.Get());
	const USkillData_Attack* AttackData = CastChecked<USkillData_Attack>(SkillData);
	if (!AttackData->SkillMontages.IsValidIndex(NextMoveIndex)
		|| !ApplyAttackFacing(AvatarCharacter, MovementVector, LockedTarget))
	{
		return false;
	}

	++ActiveCount;
	if (!PlayAttackMove(AttackData->SkillMontages[NextMoveIndex], NextMoveIndex, LockedTarget, BlendInTime, StartPosition))
	{
		--ActiveCount;
		return false;
	}

	return true;
}

void USkillInstance_Attack::OnSkillEnd(bool bCanceled)
{
	if (bCanceled)
	{
		ClearAttackWarpTarget();
	}

	Super::OnSkillEnd(bCanceled);

	if (!IsSkillActive())
	{
		ResetComboState();
	}
}

void USkillInstance_Attack::OnSkillMontageEnded(UAnimMontage* Montage, bool bInterrupted, int32 MontageInstanceID)
{
	if (MontageInstanceID == ActiveMontageInstanceID)
	{
		ClearAttackWarpTarget();
	}

	OnSkillEnd(false);
}

void USkillInstance_Attack::OnSkillMontageBlendingOutStarted(UAnimMontage* Montage, bool bInterrupted)
{
}

bool USkillInstance_Attack::CalculateCapsuleAttackDistances(const ACharacter* AvatarCharacter, const AActor* TargetActor,
	float& OutCurrentDistance, float& OutCapsuleContactDistance) const
{
	const ACharacter* TargetCharacter = Cast<ACharacter>(TargetActor);
	if (!AvatarCharacter || !TargetCharacter || !AvatarCharacter->GetCapsuleComponent() || !TargetCharacter->GetCapsuleComponent())
	{
		return false;
	}

	const UCapsuleComponent* AvatarCapsule = AvatarCharacter->GetCapsuleComponent();
	const UCapsuleComponent* TargetCapsule = TargetCharacter->GetCapsuleComponent();
	OutCurrentDistance = FVector::Dist2D(AvatarCapsule->GetComponentLocation(), TargetCapsule->GetComponentLocation());
	OutCapsuleContactDistance = AvatarCapsule->GetScaledCapsuleRadius() + TargetCapsule->GetScaledCapsuleRadius();
	return true;
}

bool USkillInstance_Attack::SetupAttackWarpTarget(ACharacter* AvatarCharacter, AActor* TargetActor, float WarpStopDistance)
{
	const USkillData_Attack* AttackData = Cast<USkillData_Attack>(SkillData);
	AMyCharacter* MyCharacter = Cast<AMyCharacter>(AvatarCharacter);
	UMotionWarpingComponent* WarpingComponent = MyCharacter ? MyCharacter->GetMotionWarpingComponent() : nullptr;
	if (!AttackData || !IsValid(TargetActor) || !WarpingComponent)
	{
		return false;
	}

	const FVector AvatarLocation = AvatarCharacter->GetActorLocation();
	const FVector TargetLocation = TargetActor->GetActorLocation();
	FVector DirectionToTarget = TargetLocation - AvatarLocation;
	DirectionToTarget.Z = 0.0f;

	FRotator WarpRotation = AvatarCharacter->GetActorRotation();
	if (DirectionToTarget.Normalize())
	{
		WarpRotation = DirectionToTarget.Rotation();
	}

	const FVector WarpLocation = TargetLocation - DirectionToTarget * FMath::Max(0.0f, WarpStopDistance);
	WarpingComponent->AddOrUpdateWarpTargetFromLocationAndRotation(
		AttackData->AttackWarpTargetName,
		WarpLocation,
		WarpRotation
	);
	return true;
}

void USkillInstance_Attack::ClearAttackWarpTarget()
{
	const USkillData_Attack* AttackData = Cast<USkillData_Attack>(SkillData);
	AMyCharacter* MyCharacter = Cast<AMyCharacter>(AvatarActor.Get());
	UMotionWarpingComponent* WarpingComponent = MyCharacter ? MyCharacter->GetMotionWarpingComponent() : nullptr;
	if (WarpingComponent && AttackData)
	{
		WarpingComponent->RemoveWarpTarget(AttackData->AttackWarpTargetName);
	}
}

void USkillInstance_Attack::ResetComboState()
{
	CurrentMontageIndex = 0;
	ComboInputBuffer.Reset();
}

void USkillInstance_Attack::OnAttackHit(AActor* Instigator, AActor* TargetActor, const FVector& ImpactPoint)
{
	if (!IsValid(Instigator) || !IsValid(TargetActor))
	{
		return;
	}

	IHitReceiver* HitReceiver = Cast<IHitReceiver>(TargetActor);
	if (!HitReceiver)
	{
		return;
	}

	FVector ImpactDirection = (ImpactPoint - Instigator->GetActorLocation()).GetSafeNormal();
	if (ImpactDirection.IsNearlyZero())
	{
		ImpactDirection = (TargetActor->GetActorLocation() - Instigator->GetActorLocation()).GetSafeNormal();
	}

	FHitReceiveContext HitContext;
	HitContext.Instigator = Instigator;
	HitContext.DamageCauser = Cast<AActor>(SourceItem.Get());
	HitContext.ImpactPoint = ImpactPoint;
	HitContext.ImpactDirection = ImpactDirection;

	HitReceiver->ReceiveHit(HitContext);
}
