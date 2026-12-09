// Fill out your copyright notice in the Description page of Project Settings.


#include "Features/Props/THNScannerPickup.h"

#include "Features/Characters/THNPlayerCharacter.h"
#include "Services/THNGameManagerSubsystem.h"
#include "Utility/THNInteractionBoxComponent.h"

// Sets default values
ATHNScannerPickup::ATHNScannerPickup()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>("Root");
	RootComponent = Root;
	
	SkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>("SkeletalMesh");
	SkeletalMesh->SetupAttachment(RootComponent);
	
	InteractBox = CreateDefaultSubobject<UTHNInteractionBoxComponent>("InteractBox");
	InteractBox->OnBoxInteract.AddDynamic(this, &ATHNScannerPickup::Pickup);
	InteractBox->SetupAttachment(RootComponent);
}

// Called when the game starts or when spawned
void ATHNScannerPickup::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ATHNScannerPickup::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ATHNScannerPickup::Pickup(AActor* InitiatorActor)
{
	if (ATHNPlayerCharacter* Player = Cast<ATHNPlayerCharacter>(InitiatorActor))
	{
		if (UTHNGameManagerSubsystem* GameManager = GetGameInstance()->GetSubsystem<UTHNGameManagerSubsystem>())
		{
			GameManager->GrantPlayerScanner();
			SkeletalMesh->SetVisibility(false);
		}
	}
}

