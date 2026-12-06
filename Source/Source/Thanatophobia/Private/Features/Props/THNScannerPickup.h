// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "THNScannerPickup.generated.h"

class UTHNInteractionBoxComponent;

UCLASS()
class ATHNScannerPickup : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ATHNScannerPickup();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UPROPERTY()
	TObjectPtr<UTHNInteractionBoxComponent> InteractBox;

	UFUNCTION()
	void Pickup(AActor* InitiatorActor);
	
	UPROPERTY()
	USceneComponent* Root;
	
	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<USkeletalMeshComponent> SkeletalMesh;
};
