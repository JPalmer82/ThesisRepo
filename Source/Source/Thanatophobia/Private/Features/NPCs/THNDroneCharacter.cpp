// Fill out your copyright notice in the Description page of Project Settings.

#include "Features/NPCs/THNDroneCharacter.h"
#include "Features/AI/THNAIController.h"

#include "BehaviorTree/BlackboardComponent.h"

#include "Features/NPCs/THNPossessableActorComponent.h"
#include "Services/THNGameManagerSubsystem.h"

// Sets default values
ATHNDroneCharacter::ATHNDroneCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void ATHNDroneCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ATHNDroneCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

// Called to bind functionality to input
void ATHNDroneCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

void ATHNDroneCharacter::DeactivateParent()
{
	ATHNAIController* HitController = PossessedOwner->GetController<ATHNAIController>();
	if (IsValid(HitController))
	{
		HitController->GetBlackboardComponent()->SetValueAsBool("bIsPossessed", false);

	}

	PossessedOwner->GetComponentByClass<UTHNPossessableActorComponent>()->ClearPossessionPositions();
	
	if (UTHNGameManagerSubsystem* GM = GetGameInstance()->GetSubsystem<UTHNGameManagerSubsystem>())
	{
		if (!GM->GetGameFlags().RnDEncounterCompleted)
		{
			FGameFlags NewFlags = GM->GetGameFlags();
			NewFlags.RnDEncounterCompleted = true;
			GM->Debug_ChangeGameFlags(NewFlags);
		}
	}
}
