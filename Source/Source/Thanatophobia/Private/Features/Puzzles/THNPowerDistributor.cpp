// Fill out your copyright notice in the Description page of Project Settings.


#include "Features/Puzzles/THNPowerDistributor.h"

#include "Services/THNPowerManagerSubsystem.h"
#include "Utility/THNInteractionBoxComponent.h"

// Sets default values
ATHNPowerDistributor::ATHNPowerDistributor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	RootComponent = MeshComponent;
	
	// for (int i = 0; i < EPoweredRooms::RoomCount; i++)
	// {
	// 	TEnumAsByte<EPoweredRooms> RoomEnum = EPoweredRooms(i);
	// 	FText EnumName = UEnum::GetDisplayValueAsText(RoomEnum);
	// 	FString Name = FString(TEXT("{0}_InteractBox"));
	// 	Name = FString::Format(*Name, {EnumName.ToString()});
	// 	UTHNInteractionBoxComponent* NewInteractBox = CreateDefaultSubobject<UTHNInteractionBoxComponent>(FName(Name));
	// 	NewInteractBox->SetupAttachment(RootComponent);
	// 	InteractionBoxes.Add(NewInteractBox);
	// }

	OfficeInteractBox = CreateDefaultSubobject<UTHNInteractionBoxComponent>(FName("OfficeInteractBox"));
	OfficeInteractBox->SetupAttachment(RootComponent);
	
	ExperimentationInteractBox = CreateDefaultSubobject<UTHNInteractionBoxComponent>(FName("ExperimentationInteractBox"));
	ExperimentationInteractBox->SetupAttachment(RootComponent);
	
	RnDInteractBox = CreateDefaultSubobject<UTHNInteractionBoxComponent>(FName("RnDInteractBox"));
	RnDInteractBox->SetupAttachment(RootComponent);
	
	SecurityInteractBox = CreateDefaultSubobject<UTHNInteractionBoxComponent>(FName("SecurityInteractBox"));
	SecurityInteractBox->SetupAttachment(RootComponent);
	
	OfficeInteractBox->OnBoxInteract.AddUniqueDynamic(this, &ATHNPowerDistributor::OnOfficeInteract);
	ExperimentationInteractBox->OnBoxInteract.AddUniqueDynamic(this, &ATHNPowerDistributor::OnExperimentationInteract);
	RnDInteractBox->OnBoxInteract.AddUniqueDynamic(this, &ATHNPowerDistributor::OnRnDInteract);
	SecurityInteractBox->OnBoxInteract.AddUniqueDynamic(this, &ATHNPowerDistributor::OnSecurityInteract);
}

// Called when the game starts or when spawned
void ATHNPowerDistributor::BeginPlay()
{
	Super::BeginPlay();
	
	if (UTHNPowerManagerSubsystem* PowerManagerSubsystemReference = GetGameInstance()->GetSubsystem<UTHNPowerManagerSubsystem>())
	{
		PowerManagerSubsystem = PowerManagerSubsystemReference;
		PowerManagerSubsystem->RegisterPowerManager(this);
	}
	else
	{
		UE_LOG(LogTemp, Fatal, TEXT("THN: Unable to register power distributor"))
	}
}

// Called every frame
void ATHNPowerDistributor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ATHNPowerDistributor::OnOfficeInteract(AActor* InitiatorActor)
{
	PowerManagerSubsystem->HandlePowerSlotUpdated(this, EPoweredRooms::Office);
}

void ATHNPowerDistributor::OnExperimentationInteract(AActor* InitiatorActor)
{
	PowerManagerSubsystem->HandlePowerSlotUpdated(this, EPoweredRooms::Experimentation);
}

void ATHNPowerDistributor::OnRnDInteract(AActor* InitiatorActor)
{
	PowerManagerSubsystem->HandlePowerSlotUpdated(this, EPoweredRooms::ResearchAndDevelopment);
}

void ATHNPowerDistributor::OnSecurityInteract(AActor* InitiatorActor)
{
	PowerManagerSubsystem->HandlePowerSlotUpdated(this, EPoweredRooms::Security);
}

