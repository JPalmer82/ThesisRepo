// Fill out your copyright notice in the Description page of Project Settings.


#include "Features/Characters/Animation/THNPlayerInputWindowNotifyState.h"

#include "Features/Characters/THNPlayerCharacter.h"
#include "Features/NPCs/THNPossessableCharacter.h"
#include "Features/Characters/Animation/THNAnimInstance.h"

void UTHNPlayerInputWindowNotifyState::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (!MeshComp)
	{
		return;
	}

	if (ATHNPlayerCharacter* PlayerCharacter = Cast<ATHNPlayerCharacter>(MeshComp->GetOwner()))
	{
		PlayerCharacter->bMoveToMontageBreakout = false;
		PlayerCharacter->bWindowOpen = true;
	}
}

void UTHNPlayerInputWindowNotifyState::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	if (!MeshComp || !MeshComp->GetWorld() || !MeshComp->GetWorld()->IsGameWorld())
	{
		return;
	}

	if (!MeshComp || NextSectionName.IsNone())
	{
		return;
	}

	ATHNPlayerCharacter* PlayerCharacter = Cast<ATHNPlayerCharacter>(MeshComp->GetOwner());
	UTHNAnimInstance* PlayerBaseAnimInstance = PlayerCharacter->GetBaseAnimInstance();
	UTHNAnimInstance* PlayerWorldAnimInstance = PlayerCharacter->GetWorldSpaceAnimInstance();
	UAnimMontage* CurrentMontage = Cast<UAnimMontage>(Animation);

	if (PlayerCharacter && PlayerBaseAnimInstance && PlayerWorldAnimInstance && CurrentMontage)
	{
		if (PlayerCharacter->bMoveToMontageBreakout)
		{
			PlayerCharacter->bMoveToMontageBreakout = false;
			FName CurrentSection = PlayerBaseAnimInstance->Montage_GetCurrentSection(CurrentMontage);
			PlayerBaseAnimInstance->Montage_SetNextSection(CurrentSection, NextSectionName, CurrentMontage);
			PlayerWorldAnimInstance->Montage_SetNextSection(CurrentSection, NextSectionName, CurrentMontage);
			PlayerCharacter->bHasBeenGrabbed = false;

			if (PlayerCharacter->EnemyGrabbing && PlayerCharacter->EnemyGrabbing->GetMesh())
			{
				UTHNAnimInstance* EnemyAnimInstance = PlayerCharacter->EnemyGrabbing->GetNPCAnimInstance();

				if (EnemyAnimInstance)
				{
					UAnimMontage* EnemyMontage = EnemyAnimInstance->GetCurrentActiveMontage();

					if (EnemyMontage)
					{
						FName EnemyCurrentSection = EnemyAnimInstance->Montage_GetCurrentSection(EnemyMontage);
						FName TargetEnemySection = EnemyNextSectionName.IsNone() ? NextSectionName : EnemyNextSectionName;
						EnemyAnimInstance->Montage_SetNextSection(EnemyCurrentSection, TargetEnemySection, EnemyMontage);
						PlayerCharacter->EnemyGrabbing->bIsGrabbing = false;
					}
				}
			}
		}
	}
}

void UTHNPlayerInputWindowNotifyState::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (!MeshComp)
	{
		return;
	}

	if (ATHNPlayerCharacter* PlayerCharacter = Cast<ATHNPlayerCharacter>(MeshComp->GetOwner()))
	{
		PlayerCharacter->bWindowOpen = false;
	}
}

FString UTHNPlayerInputWindowNotifyState::GetNotifyName_Implementation() const
{
	if (!NextSectionName.IsNone())
	{
		return FString::Printf(TEXT("Jump to: %s"), *NextSectionName.ToString());
	}
	return TEXT("Player Input Notify State");
}
