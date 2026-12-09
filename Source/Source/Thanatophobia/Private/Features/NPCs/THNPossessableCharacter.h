// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Runtime/Engine/Classes/Engine/TargetPoint.h"

#include "THNGrabSphereComponent.h"

#include "THNPossessableCharacter.generated.h"

class UTHNAnimInstance;

UCLASS()
class ATHNPossessableCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ATHNPossessableCharacter();

public:	

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	FORCEINLINE UTHNAnimInstance* GetNPCAnimInstance() { return NPCAnimInstance; }
	FORCEINLINE UTHNAnimInstance* GetProbeAnimInstance() { return ProbeNPCAnimInstance; }

	// Called to bind functionality to input
	//virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UFUNCTION()
	void PlayEnemyGrabAnimation();


private:
	UPROPERTY(EditDefaultsOnly)
	USkeletalMeshComponent* ProbeViewMesh;

	UPROPERTY()
	UTHNAnimInstance* NPCAnimInstance;

	UPROPERTY()
	UTHNAnimInstance* ProbeNPCAnimInstance;

	UPROPERTY(EditDefaultsOnly)
	class UAIPerceptionStimuliSourceComponent* PerceptionStimulusComponent;

	void SetPerceptionStimuliEnabled(bool bStimuliEnabled);

public:

	UPROPERTY(EditDefaultsOnly)
	bool bIsGrabbing = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Sphere")
	UTHNGrabSphereComponent* GrabSphere;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	UAnimMontage* GrabAnimationMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite,  Category = "Enemy Type")
	FName EnemyType;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Grabbed Player Position")
	USceneComponent* GrabbedPlayerPosition;

	UPROPERTY(EditAnywhere, Category = "Spawn Point")
	ATargetPoint* SpawnPoint;
};
