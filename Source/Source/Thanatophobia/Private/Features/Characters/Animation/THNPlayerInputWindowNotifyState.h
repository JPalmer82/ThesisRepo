// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "THNPlayerInputWindowNotifyState.generated.h"

/**
 * 
 */
UCLASS()
class UTHNPlayerInputWindowNotifyState : public UAnimNotifyState
{
	GENERATED_BODY()
	
public:
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Next Section Name")
	FName NextSectionName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Next Section Name")
	FName EnemyNextSectionName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player Input Detection")
	bool bResetInputOnBegin = false;

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;
};
