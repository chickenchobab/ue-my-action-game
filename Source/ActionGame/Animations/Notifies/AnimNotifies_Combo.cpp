// Fill out your copyright notice in the Description page of Project Settings.


#include "Animations/Notifies/AnimNotifies_Combo.h"
#include "Characters/MyCharacter.h"
#include "Combat/MyCombatComponent.h"
#include "Skills/MySkillInstance.h"
#include "Skills/SkillInstance_Attack.h"
#include "Animation/ActiveMontageInstanceScope.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"

namespace MyAnimNotifyHelpers
{
	int32 GetMontageInstanceID(const FAnimNotifyEventReference& EventReference)
	{
		const UE::Anim::FAnimNotifyMontageInstanceContext* MontageContext =
			EventReference.GetContextData<UE::Anim::FAnimNotifyMontageInstanceContext>();
		return MontageContext ? MontageContext->MontageInstanceID : INDEX_NONE;
	}

	UMySkillInstance* FindSkillInstanceForNotify(const USkeletalMeshComponent* MeshComp, const FAnimNotifyEventReference& EventReference)
	{
		const AMyCharacter* OwnerCharacter = Cast<AMyCharacter>(MeshComp->GetOwner());
		if (!OwnerCharacter)
		{
			return nullptr;
		}

		return OwnerCharacter->GetCombatComponent()->FindSkillInstanceByMontageInstanceID(GetMontageInstanceID(EventReference));
	}
}

void UAnimNotifyState_ComboInput::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (USkillInstance_Attack* AttackSkill = Cast<USkillInstance_Attack>(MyAnimNotifyHelpers::FindSkillInstanceForNotify(MeshComp, EventReference)))
	{
		AttackSkill->SetComboInputOpen(true);
	}
}

void UAnimNotifyState_ComboInput::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (USkillInstance_Attack* AttackSkill = Cast<USkillInstance_Attack>(MyAnimNotifyHelpers::FindSkillInstanceForNotify(MeshComp, EventReference)))
	{
		AttackSkill->SetComboInputOpen(false);
	}
}

void UAnimNotify_ComboBranch::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	USkillInstance_Attack* AttackSkill = Cast<USkillInstance_Attack>(MyAnimNotifyHelpers::FindSkillInstanceForNotify(MeshComp, EventReference));
	if (!AttackSkill)
	{
		return;
	}

	float Overshoot = 0.0f;
	if (const UAnimMontage* Montage = Cast<UAnimMontage>(Animation))
	{
		Overshoot = MeshComp->GetAnimInstance()->Montage_GetPosition(Montage) - EventReference.GetNotify()->GetTriggerTime();
	}
	AttackSkill->OnComboBranch(FMath::Max(0.0f, Overshoot));
}

void UAnimNotifyState_SkillCancelWindow::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (UMySkillInstance* SkillInstance = MyAnimNotifyHelpers::FindSkillInstanceForNotify(MeshComp, EventReference))
	{
		SkillInstance->SetCancelWindowOpen(true);
	}
}

void UAnimNotifyState_SkillCancelWindow::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (UMySkillInstance* SkillInstance = MyAnimNotifyHelpers::FindSkillInstanceForNotify(MeshComp, EventReference))
	{
		SkillInstance->SetCancelWindowOpen(false);
	}
}
