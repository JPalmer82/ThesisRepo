#include "Features/Characters/THNPlayerCharacter.h"

#include "Kismet/KismetMathLibrary.h"

#include "Features/NPCs/THNDroneCharacter.h"
#include "Features/NPCs/THNPossessableActorComponent.h"

#include "Blueprint/UserWidget.h"
#include "Features/UI/THNPauseMenuWidget.h"

#include "Core/THNAIManagerSubsystem.h"

#include "Features/AI/THNAIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "THNPlayerController.h"
#include "Animation/THNAnimInstance.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Core/THNCameraManagerSubsystem.h"
#include "Core/THNGameInstance.h"
#include "Services/Interfaces/THNInteractableInterface.h"
#include "Features/NPCs/THNPossessableCharacter.h"
#include "Features/Props/THNRevolver.h"
#include "Features/Puzzles/THNDataPoisoningPuzzle.h"
#include "Features/Puzzles/THNExperimentationPuzzle.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Features/Puzzles/THNNeuronPuzzleManager.h"
#include "Features/Puzzles/THNPuzzleInfoComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Source/Thanatophobia/Thanatophobia.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISense_Hearing.h"
#include "Services/THNGameManagerSubsystem.h"

// Sets default values
ATHNPlayerCharacter::ATHNPlayerCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	GetMesh()->SetupAttachment(GetRootComponent());
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;

	WorldSpaceSkeletalMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WorldSpaceSkeletalMeshComponent"));
	WorldSpaceSkeletalMeshComponent->SetupAttachment(GetMesh());
	WorldSpaceSkeletalMeshComponent->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;
	
	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
	CameraComponent->bUsePawnControlRotation = true;
	CameraComponent->SetupAttachment(WorldSpaceSkeletalMeshComponent, TEXT("CameraSocket"));

	ReloadLookPosition = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ReloadCameraLookPosition")); //No longer needed
	ReloadLookPosition->SetupAttachment(GetRootComponent());
	
	RevolverReloadPosition = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RevolverReloadPosition")); //No longer needed
	RevolverReloadPosition->SetupAttachment(GetRootComponent());

	RevolverBasePosition = CreateDefaultSubobject<USceneComponent>(TEXT("RevolverBasePosition")); //No longer needed
	RevolverBasePosition->SetupAttachment(CameraComponent);
	
	Revolver = CreateDefaultSubobject<UChildActorComponent>(TEXT("Revolver"));
	Revolver->SetupAttachment(WorldSpaceSkeletalMeshComponent);
	//Revolver->SetupAttachment(WorldSpaceSkeletalMeshComponent, TEXT("HandSocket_R"));
	Revolver->SetChildActorClass(RevolverBaseClass);

	Probe = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Probe"));
	Probe->SetupAttachment(GetRootComponent());
	
	ProbeCaptureComponent = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("CaptureComponent"));
	ProbeCaptureComponent->SetupAttachment(Probe);
	
	ProbePoint = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProbePoint"));
	ProbePoint->SetupAttachment(CameraComponent);

	RestScannerPosition = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RestProbePosition"));
	RestScannerPosition->SetupAttachment(WorldSpaceSkeletalMeshComponent);

	StimuliSource = CreateDefaultSubobject<UAIPerceptionStimuliSourceComponent>(TEXT("StimuliSource"));
	StimuliSource->RegisterForSense(UAISense_Sight::StaticClass());
	StimuliSource->RegisterForSense(UAISense_Hearing::StaticClass());
	StimuliSource->RegisterWithPerceptionSystem();

	IsScannerEquipped = false;
	
	bUseControllerRotationYaw = true;
	
	//TODO: Remove this after implementing crouching with animation
	GetMovementComponent()->GetNavAgentPropertiesRef().bCanCrouch = true;
}

void ATHNPlayerCharacter::SwitchToMappingContext(UInputMappingContext* NewInputMappingContext)
{
	APlayerController* PlayerController = GetController<APlayerController>();

	if (IsValid(PlayerController))
	{
		EnhancedInputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer());

		if (EnhancedInputSubsystem)
		{
			EnhancedInputSubsystem->ClearAllMappings();
			EnhancedInputSubsystem->AddMappingContext(NewInputMappingContext, 0);
			UE_LOG(LogTemp, Warning, TEXT("THN: Switching to %s"), *NewInputMappingContext->GetName());
		}
	}
}

void ATHNPlayerCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	
	SwitchToMappingContext(MovementInputMappingContext);
}

void ATHNPlayerCharacter::StopAllMontages()
{
	WorldSpaceAnimInstance->StopAllMontages(.2f);
	BaseMeshAnimInstance->StopAllMontages(.2f);
}

void ATHNPlayerCharacter::PlayGrabbedAnimation(FName EnemyType)
{
	if (bHasBeenGrabbed)
	{
		return;
	}

	UTHNCameraManagerSubsystem* CameraSubsystem = GetGameInstance()->GetSubsystem<UTHNCameraManagerSubsystem>();
	CameraSubsystem->ReturnToDefaultCamera(Cast<ATHNPlayerController>(UGameplayStatics::GetPlayerController(this, 0)));

	GameManagerSubsystem->TrySwitchGameState(EGameState::Paused);
	SwitchToMappingContext(ReloadInputMappingContext);

	SetActorTickEnabled(true);
	if (IsValid(GrabbedMontage))
	{
		BaseMeshAnimInstance->Montage_Play(GrabbedMontage);
		WorldSpaceAnimInstance->Montage_Play(GrabbedMontage);
		bBreakoutInputPressed = false;
		BaseMeshAnimInstance->Montage_JumpToSection(EnemyType, GrabbedMontage);
		BaseMeshAnimInstance->OnMontageEnded.AddUniqueDynamic(this, &ATHNPlayerCharacter::OnMontageFinished);
		WorldSpaceAnimInstance->Montage_JumpToSection(EnemyType, GrabbedMontage);
		WorldSpaceAnimInstance->OnMontageEnded.AddUniqueDynamic(this, &ATHNPlayerCharacter::OnMontageFinished);
	}
}

void ATHNPlayerCharacter::OnMontageFinished(UAnimMontage* Montage, bool bInterrupted)
{
	if (bInterrupted)
	{
		return;
	}
	SetActorTickEnabled(false);

	if (bHasBeenGrabbed == true)
	{
		UTHNGameManagerSubsystem* GameManager = GetGameInstance()->GetSubsystem<UTHNGameManagerSubsystem>();
		GameManager->ResetGame();
	}
	else
	{
		GameManagerSubsystem->TrySwitchGameState(EGameState::Default);
		bMoveToMontageBreakout = false;
		if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0))
		{
			float TargetYaw = GetActorRotation().Yaw;
			FRotator ControllerRotation = PlayerController->GetControlRotation();
			ControllerRotation.Yaw = TargetYaw;
			PlayerController->SetControlRotation(ControllerRotation);
			bUseControllerRotationYaw = true;
		}
	}
}

void ATHNPlayerCharacter::OnGameStateChanged(EGameState PreviousGameState, EGameState NewGameState)
{
	UE_LOG(LogTemp, Warning, TEXT("THN: New State: %s\n Old State: %s"), *UEnum::GetValueAsString(NewGameState), *UEnum::GetValueAsString(PreviousGameState));
	if (NewGameState == EGameState::Puzzle)
	{
		SwitchToMappingContext(PuzzleInputMappingContext);
	}
	else if (NewGameState == EGameState::Default)
	{
		SwitchToMappingContext(MovementInputMappingContext);
	}
}

void ATHNPlayerCharacter::OnGameFlagsChanged(FGameFlags GameFlags)
{
	if (GameFlags.ScannerAcquired)
	{
		HasPlayerFoundScanner = true;
	}

	if (GameFlags.IncubatorPuzzleComplete)
	{
		UTHNAIManagerSubsystem* AIManager = GameInstance->GetSubsystem<UTHNAIManagerSubsystem>();
		if (IsValid(AIManager))
		{
			AIManager->SpawnEnemiesInPlaces();
		}
	}
}

void ATHNPlayerCharacter::EquipRevolver()
{
	FAttachmentTransformRules AttachRules = FAttachmentTransformRules(
		EAttachmentRule::SnapToTarget,
		EAttachmentRule::KeepRelative,
		EAttachmentRule::KeepWorld,
		false);
	Revolver->AttachToComponent(WorldSpaceSkeletalMeshComponent, AttachRules, TEXT("HandSocket_R"));
}

void ATHNPlayerCharacter::UnequipRevolver()
{
	FAttachmentTransformRules AttachRules = FAttachmentTransformRules(
		EAttachmentRule::SnapToTarget,
		EAttachmentRule::KeepRelative,
		EAttachmentRule::KeepWorld,
		false);
	Revolver->AttachToComponent(RootComponent, AttachRules);
}

void ATHNPlayerCharacter::EquipScanner()
{
	FAttachmentTransformRules AttachRules = FAttachmentTransformRules(
		EAttachmentRule::SnapToTarget,
		EAttachmentRule::KeepRelative,
		EAttachmentRule::KeepWorld,
		false);
	Probe->AttachToComponent(WorldSpaceSkeletalMeshComponent, AttachRules, TEXT("HandSocket_R"));
}

void ATHNPlayerCharacter::UnequipScanner()
{
	FAttachmentTransformRules AttachRules = FAttachmentTransformRules(
		EAttachmentRule::SnapToTarget,
		EAttachmentRule::KeepRelative,
		EAttachmentRule::KeepWorld,
		false);
	Probe->AttachToComponent(RootComponent, AttachRules);
}

// Called when the game starts or when spawned
void ATHNPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (UTHNGameInstance* THNGameInstance = Cast<UTHNGameInstance>(GetGameInstance()))
	{
		GameInstance = THNGameInstance;
		if (UTHNGameManagerSubsystem* GameManager = GameInstance->GetSubsystem<UTHNGameManagerSubsystem>())
		{
			GameManagerSubsystem = GameManager;
			GameManagerSubsystem->OnGameStateChanged.AddUniqueDynamic(this, &ATHNPlayerCharacter::OnGameStateChanged);
			GameManagerSubsystem->OnGameFlagsChanged.AddUniqueDynamic(this, &ATHNPlayerCharacter::OnGameFlagsChanged);
			GameManagerSubsystem->RegisterPlayerCharacter(this);
			GameManagerSubsystem->TrySwitchGameState(EGameState::Default);
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to get GameInstance!"))
	}
	
	WorldSpaceAnimInstance = Cast<UTHNAnimInstance>(WorldSpaceSkeletalMeshComponent->GetAnimInstance());
	BaseMeshAnimInstance = Cast<UTHNAnimInstance>(GetMesh()->GetAnimInstance());
	RevolverAnimInstance = Cast<UTHNAnimInstance>(Cast<ATHNRevolver>(Revolver->GetChildActor())->RevolverMesh->GetAnimInstance());
	
	UTHNCameraManagerSubsystem* CameraSubsystem = GetGameInstance()->GetSubsystem<UTHNCameraManagerSubsystem>();
	UCameraComponent* CamComponent = Cast<UCameraComponent>(GetComponentByClass(UCameraComponent::StaticClass()));
	CameraSubsystem->OnPlayerInitialized.Execute(CamComponent);
	CameraSubsystem->ReturnToDefaultCamera(Cast<ATHNPlayerController>(UGameplayStatics::GetPlayerController(this, 0)));
	
	CurrentInteractComponent = nullptr;

	bool bIsPaused = UGameplayStatics::IsGamePaused(GetWorld());
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!IsValid(PauseMenuWidget))
	{
		PauseMenuWidget = CreateWidget<UTHNPauseMenuWidget>(PlayerController, PauseMenuWidgetClass);
	}

	if (IsValid(PauseMenuWidget) && !PauseMenuWidget->IsInViewport())
	{
		PauseMenuWidget->AddToViewport();
	}

	if (IsValid(PauseMenuWidget) && PauseMenuWidget->IsInViewport())
	{
		//Unpauses game
		UGameplayStatics::SetGamePaused(GetWorld(), false);

		//resets input
		FInputModeGameOnly InputMode;
		PlayerController->SetInputMode(InputMode);
		PlayerController->bShowMouseCursor = false;

		//removes pause menu widget from screen
		PauseMenuWidget->RemoveFromParent();
	}

	UTHNAIManagerSubsystem* AIManager = GetGameInstance()->GetSubsystem<UTHNAIManagerSubsystem>();
	if (IsValid(AIManager))
	{
		AIManager->PlayerCharacter = this;
		UE_LOG(LogTemp, Warning, TEXT("Added %s to the AI Manager"), *this->GetName())
	}
	
	GetCharacterMovement()->MaxWalkSpeed = MaxWalkSpeed;
	
	EquipRevolver();
	//EquipScanner();
}

void ATHNPlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	UTHNAIManagerSubsystem* AIManager = GetGameInstance()->GetSubsystem<UTHNAIManagerSubsystem>();
	if (IsValid(AIManager))
	{
		AIManager->PlayerCharacter = nullptr;
		UE_LOG(LogTemp, Log, TEXT("Removed %s from the AI Manager List"), *this->GetName())
	}
}

// Called every frame, using this for the moment to make the player rotate to look at the enemies for the grabbing animations be oriented correct.
void ATHNPlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsValid(EnemyGrabbing))
	{
		FVector PlayerLocation = GetActorLocation();
		FVector EnemyLocation = EnemyGrabbing->GetActorLocation();
		FRotator TargetRotation = UKismetMathLibrary::FindLookAtRotation(PlayerLocation, EnemyLocation);
		FRotator NewRotation = FMath::RInterpTo(GetActorRotation(), TargetRotation, GetWorld()->GetDeltaSeconds(), 15.0);
		bUseControllerRotationYaw = false;
		SetActorRotation(NewRotation);

		FVector GrabbedPosition = FMath::VInterpTo(PlayerLocation, EnemyGrabbing->GrabbedPlayerPosition->GetComponentLocation(), DeltaTime, 15.0);
		SetActorLocation(GrabbedPosition);
	}
}

// Called to bind functionality to input
void ATHNPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (EnhancedInputComponent)
	{
		//Base Context
		EnhancedInputComponent->BindAction(MoveInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleMoveInput);
		EnhancedInputComponent->BindAction(LookInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleLookInput);
		EnhancedInputComponent->BindAction(CrouchInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleCrouchInput);
		EnhancedInputComponent->BindAction(SprintInputAction, ETriggerEvent::Started, this, &ATHNPlayerCharacter::HandleSprintInputStart);
		EnhancedInputComponent->BindAction(SprintInputAction, ETriggerEvent::Completed, this, &ATHNPlayerCharacter::HandleSprintInputEnd);
		EnhancedInputComponent->BindAction(SprintInputAction, ETriggerEvent::Canceled, this, &ATHNPlayerCharacter::HandleSprintInputEnd);
		EnhancedInputComponent->BindAction(InteractInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleInteractInput);
		
		EnhancedInputComponent->BindAction(AimInputAction, ETriggerEvent::Started, this, &ATHNPlayerCharacter::HandleAimStartInput);
		EnhancedInputComponent->BindAction(AimInputAction, ETriggerEvent::Completed, this, &ATHNPlayerCharacter::HandleAimEndInput);
		EnhancedInputComponent->BindAction(AimInputAction, ETriggerEvent::Canceled, this, &ATHNPlayerCharacter::HandleAimEndInput);
		
		EnhancedInputComponent->BindAction(ShootInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleShootInput);
		
		EnhancedInputComponent->BindAction(EquipTerminalInputAction, ETriggerEvent::Started, this, &ATHNPlayerCharacter::HandleProbeInputStart);
		EnhancedInputComponent->BindAction(EquipTerminalInputAction, ETriggerEvent::Completed, this, &ATHNPlayerCharacter::HandleProbeInputEnd);
		EnhancedInputComponent->BindAction(EquipTerminalInputAction, ETriggerEvent::Canceled, this, &ATHNPlayerCharacter::HandleProbeInputEnd);

		//Pause Context
		EnhancedInputComponent->BindAction(PauseInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::TogglePause);

		//Breakout of Grab Context
		EnhancedInputComponent->BindAction(BreakoutInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::OnHandleBreakoutInput);

		//Reload Context
		EnhancedInputComponent->BindAction(StartReloadInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleReloadStartInput);
		EnhancedInputComponent->BindAction(StopReloadInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleReloadEndInput);
		EnhancedInputComponent->BindAction(LoadBulletInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleLoadBulletInput);
		EnhancedInputComponent->BindAction(CycleCylinderLeftInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleCycleCylinderLeftInput);
		EnhancedInputComponent->BindAction(CycleCylinderRightInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleCycleCylinderRightInput);

		//Incubator Puzzle
		EnhancedInputComponent->BindAction(ChangeColorRedInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleChangeColorRedInput);
		EnhancedInputComponent->BindAction(ChangeColorGreenInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleChangeColorGreenInput);
		EnhancedInputComponent->BindAction(ChangeColorBlueInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleChangeColorBlueInput);

		EnhancedInputComponent->BindAction(RotateHorizontalInputAction, ETriggerEvent::Started, this, &ATHNPlayerCharacter::HandlePuzzleRotateHorizontalStartInput);
		EnhancedInputComponent->BindAction(RotateHorizontalInputAction, ETriggerEvent::Completed, this, &ATHNPlayerCharacter::HandlePuzzleRotateHorizontalStartInput);
		EnhancedInputComponent->BindAction(RotateHorizontalInputAction, ETriggerEvent::Canceled, this, &ATHNPlayerCharacter::HandlePuzzleRotateHorizontalEndInput);

		EnhancedInputComponent->BindAction(RotateVerticalInputAction, ETriggerEvent::Started, this, &ATHNPlayerCharacter::HandlePuzzleRotateVerticalStartInput);
		EnhancedInputComponent->BindAction(RotateVerticalInputAction, ETriggerEvent::Completed, this, &ATHNPlayerCharacter::HandlePuzzleRotateVerticalStartInput);
		EnhancedInputComponent->BindAction(RotateVerticalInputAction, ETriggerEvent::Canceled, this, &ATHNPlayerCharacter::HandlePuzzleRotateVerticalEndInput);
		
		//Office Puzzle
		EnhancedInputComponent->BindAction(OfficeClickInputAction, ETriggerEvent::Started, this, &ATHNPlayerCharacter::HandleOfficePuzzleClickInput);
		
		//Experimentation Puzzle
		EnhancedInputComponent->BindAction(ClickStartInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleExperimentationClickStartInput);
		EnhancedInputComponent->BindAction(ClickEndInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleExperimentationClickEndInput);
		EnhancedInputComponent->BindAction(RightClickStartInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleFreqAdjustmentStartInput);
		EnhancedInputComponent->BindAction(RightClickEndInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleFreqAdjustmentEndInput);
		EnhancedInputComponent->BindAction(PhaseAmpAdjustmentInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleWaveAdjustmentInput);
		EnhancedInputComponent->BindAction(FreqAdjustmentInputAction, ETriggerEvent::Triggered, this, &ATHNPlayerCharacter::HandleFreqAdjustmentInput);
	}
}

void ATHNPlayerCharacter::HandleMoveInput(const FInputActionValue& InputActionValue)
{
	FVector2D MoveInput = InputActionValue.Get<FVector2D>();

	FVector RightVector = CameraComponent->GetRightVector();
	FVector ForwardVector = FVector::CrossProduct(RightVector, FVector::UpVector);

	AddMovementInput(RightVector * MoveInput.X + ForwardVector * MoveInput.Y);
}

void ATHNPlayerCharacter::HandleLookInput(const FInputActionValue& InputActionValue)
{
	if (IsLookFrozen)
		return;
	
	//TODO: Add IsCameraControllable bool in the Camera Service to check here
	FVector2D LookInput = InputActionValue.Get<FVector2D>();
	
	if (GameManagerSubsystem->GetCurrentGameState() == EGameState::Default)
	{
		AddControllerYawInput(LookInput.X);
		AddControllerPitchInput(LookInput.Y);	
	}
	
	UTHNCameraManagerSubsystem* CameraSubsystem = GetGameInstance()->GetSubsystem<UTHNCameraManagerSubsystem>();
	CameraSubsystem->UpdateCamera(LookInput);
}

void ATHNPlayerCharacter::HandleCrouchInput(const FInputActionValue& InputActionValue)
{
	if (IsCrouched())
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void ATHNPlayerCharacter::HandleSprintInputStart(const FInputActionValue& InputActionValue)
{
	GetCharacterMovement()->MaxWalkSpeed = MaxSprintSpeed;
}

void ATHNPlayerCharacter::HandleSprintInputEnd(const FInputActionValue& InputActionValue)
{
	GetCharacterMovement()->MaxWalkSpeed = MaxWalkSpeed;
}

void ATHNPlayerCharacter::HandleAimStartInput(const FInputActionValue& InputActionValue)
{
	//GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("Aiming down sights"));
	if (!IsScannerEquipped)
	{
		//CameraComponent->FieldOfView = 60.0f;
		BaseMeshAnimInstance->IsAiming = true;
		WorldSpaceAnimInstance->IsAiming = true;
	}
}

void ATHNPlayerCharacter::HandleAimEndInput(const FInputActionValue& InputActionValue)
{
	//GEngine->AddOnScreenDebugMessage(-2, 5.f, FColor::Red, TEXT("Stopping aiming down sights"));
	//CameraComponent->FieldOfView = 90.0f;
	BaseMeshAnimInstance->IsAiming = false;
	WorldSpaceAnimInstance->IsAiming = false;
}

void ATHNPlayerCharacter::HandleShootInput(const FInputActionValue& InputActionValue)
{
	if (BaseMeshAnimInstance->IsFiring || WorldSpaceAnimInstance->IsFiring)
		return;

	if (IsScannerEquipped == true)
	{
		return;
	}
	
	if (CameraComponent && BulletChambers[CurrentBulletIndex] == true)
	{
		//UE_LOG(LogTemp, Error, TEXT("Firing, IsFiring is: %s"), BaseMeshAnimInstance->IsFiring ? TEXT("TRUE") : TEXT("FALSE"));
		BaseMeshAnimInstance->IsFiring = true;
		WorldSpaceAnimInstance->IsFiring = true;
		RevolverAnimInstance->IsFiring = true;
		
		//GEngine->AddOnScreenDebugMessage(-3, 2.0f, FColor::Red, TEXT("Shooting"));
		FVector LineTraceStartPoint = CameraComponent->GetComponentLocation();
		FVector LineTraceEndPoint = LineTraceStartPoint + CameraComponent->GetForwardVector() * LineTraceDistance;

		FHitResult Hit;
		FCollisionQueryParams TraceParams;
		TraceParams.AddIgnoredActor(this);

		bool bIsHit = GetWorld()->LineTraceSingleByChannel(Hit, LineTraceStartPoint, LineTraceEndPoint, ECC_Drone, TraceParams);

		//Handle Drone hit
		if (bIsHit)
		{
			AActor* HitActor = Hit.GetActor();

			if (IsValid(HitActor))
			{
				//UE_LOG(LogTemp, Warning, TEXT("Hit: %s"), *Hit.GetActor()->GetName());
				//GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Yellow, FString::Printf(TEXT("Hit: %s"), *Hit.GetActor()->GetName()));

				ATHNDroneCharacter* Drone = Cast<ATHNDroneCharacter>(Hit.GetActor());

				if (IsValid(Drone))
				{
					ATHNPossessableCharacter* DroneParent = Cast<ATHNPossessableCharacter>(Drone->GetAttachParentActor());
					if (IsValid(DroneParent))
					{
						UTHNAnimInstance* HitNPCAnimInstance = DroneParent->GetNPCAnimInstance();
						UTHNAnimInstance* HitProbeAnimInstance = DroneParent->GetProbeAnimInstance();
						HitNPCAnimInstance->IsDead = true;
						HitProbeAnimInstance->IsDead = true;
						DroneParent->GetMovementComponent()->StopActiveMovement();
					}
					Drone->DeactivateParent();
					GetWorld()->GetTimerManager().SetTimer(KilledEnemyTimerHandle, this, &ATHNPlayerCharacter::StopAllMontages, KilledActivationWaitTime);
					//bIsHit = GetWorld()->LineTraceSingleByChannel(Hit, LineTraceStartPoint, LineTraceEndPoint, ECC_Pawn, TraceParams);
					//if (bIsHit)
					//{
					//		Move this code to the Drone
					//		Hold a reference to the Drone's owner on the Drone
					//		Set anim value on the Drone
					//}
				}
			}
		}

		UAISense_Hearing::ReportNoiseEvent(GetWorld(), GetActorLocation(), 1.0f, this, 2000.0f);
		//DrawDebugLine(GetWorld(), LineTraceStartPoint, LineTraceEndPoint, FColor::Red, false, 2.0f);
	}
	else
	{
		RotateCylinderClockwise();
	}

	BulletChambers[CurrentBulletIndex] = false;
	CurrentBulletIndex = (CurrentBulletIndex + 1) % 6;
	OnRevolverFired.Broadcast(BulletChambers);
	// if (CurrentBulletIndex < 0)
	// {
	// 	CurrentBulletIndex = 5;
	// }
	// else if (CurrentBulletIndex > 5)
	// {
	// 	CurrentBulletIndex = 0;
	// }	
	UE_LOG(LogTemp, Warning, TEXT("CurrentCylinder = %d"), CurrentBulletIndex)
}

void ATHNPlayerCharacter::HandleProbeInputStart(const FInputActionValue& InputActionValue)
{
	if (!HasPlayerFoundScanner)
		return;
	
	IsScannerEquipped = true;
	if (Probe) 
	{
		//Probe->SetWorldLocation(ProbePoint->GetComponentLocation());
		//FAttachmentTransformRules AttachRules = FAttachmentTransformRules(EAttachmentRule::SnapToTarget, false);
		//Probe->AttachToComponent(ProbePoint, AttachRules);

		UnequipRevolver();
		EquipScanner();
		BaseMeshAnimInstance->Montage_Play(ScannerMontage);
		WorldSpaceAnimInstance->Montage_Play(ScannerMontage);
	}
}

void ATHNPlayerCharacter::SwitchToRevolver()
{
	UnequipScanner();
	EquipRevolver();
}

void ATHNPlayerCharacter::HandleProbeInputEnd(const FInputActionValue& InputActionValue)
{
	if (!HasPlayerFoundScanner)
		return;
	
	IsScannerEquipped = false;
	if (Probe)
	{
		BaseMeshAnimInstance->Montage_JumpToSection("Unequip", ScannerMontage);
		WorldSpaceAnimInstance->Montage_JumpToSection("Unequip", ScannerMontage);
	}
}

void ATHNPlayerCharacter::HandleReloadStartInput(const FInputActionValue& InputActionValue)
{
	DeltaFlip = -1;
	SwitchToMappingContext(ReloadInputMappingContext);

	BaseMeshAnimInstance->IsReloading = true;
	WorldSpaceAnimInstance->IsReloading = true;
	BaseMeshAnimInstance->Montage_Play(ReloadMontage);
	WorldSpaceAnimInstance->Montage_Play(ReloadMontage);
	RevolverAnimInstance->Montage_Play(RevolverReloadMontage);
	RevolverAnimInstance->ShouldResetCylinderPosition = true;
	
	//TODO: Remove this once animations are sorted
	CurrentBulletIndex = 0;
	
	for (bool& i : BulletChambers)
	{
		if (i == true)
		{
			BulletCount++;
		}

		i = false;
	}
	
	UE_LOG(LogTemp, Warning, TEXT("BulletCount = %d"), BulletCount);
	OnRevolverFired.Broadcast(BulletChambers);
}

void ATHNPlayerCharacter::HandleInteractInput(const FInputActionValue& InputActionValue)
{
	if (UTHNGameManagerSubsystem* GameManager = GetGameInstance()->GetSubsystem<UTHNGameManagerSubsystem>())
	{
		if (GameManager->GetCurrentGameState() == EGameState::Puzzle && CurrentInteractComponent != nullptr)
		{
			Cast<ITHNInteractableInterface>(CurrentInteractComponent)->OnInteractEnd(this);
			IsInteracting = false;
			CurrentInteractComponent = nullptr;
			return;	
		}

		FVector LineTraceStartPoint = CameraComponent->GetComponentLocation();
		FVector LineTraceEndPoint = LineTraceStartPoint + CameraComponent->GetForwardVector() * LineTraceDistance;

		FHitResult Hit;
		FCollisionQueryParams TraceParams;
		TraceParams.AddIgnoredActor(this);
	
		bool bIsHit = GetWorld()->LineTraceSingleByChannel(Hit, LineTraceStartPoint, LineTraceEndPoint, ECC_Interactable, TraceParams);
		//DrawDebugLine(GetWorld(), LineTraceStartPoint, LineTraceEndPoint, FColor::Red, false, 2.0f);
	
		if (bIsHit && Hit.GetActor())
		{
			UE_LOG(LogTemp, Warning, TEXT("Hit Actor: %s"), *Hit.GetComponent()->GetName());
		
			if (Cast<ITHNInteractableInterface>(Hit.GetComponent()))
			{
				//TODO: OnInteract should return a bool so we can check for additional interaction requirements
				if (Cast<ITHNInteractableInterface>(Hit.GetComponent())->OnInteract(this))
				{
					CurrentInteractComponent = Hit.GetComponent();
					IsInteracting = true;
				
					if (AActor* HitActor = Hit.GetActor())
					{
						if (UTHNPuzzleInfoComponent* PuzzleInfoComponent = HitActor->GetComponentByClass<UTHNPuzzleInfoComponent>())
						{
							if (IsValid(PuzzleInfoComponent->PuzzleInfo.InputContext))
								SwitchToMappingContext(PuzzleInfoComponent->PuzzleInfo.InputContext);
						}
					}
				}
			}
		}
	}
}

void ATHNPlayerCharacter::TogglePause(const FInputActionValue& InputActionValue)
{
	if (!PauseMenuWidgetClass)
		return;

	//Check if game is paused
	bool bIsPaused = UGameplayStatics::IsGamePaused(GetWorld());
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);

	UE_LOG(LogTemp, Warning, TEXT("Player controller is %s"), *PlayerController->GetName())

	if (!bIsPaused)
	{
		//makes the pause menu widget if it does not already exist
		UGameplayStatics::SetGamePaused(GetWorld(), true);
		if (!IsValid(PauseMenuWidget))
		{
			PauseMenuWidget = CreateWidget<UTHNPauseMenuWidget>(PlayerController, PauseMenuWidgetClass);
		}
		
		//Adds Pause Menu Widget to viewport
		if (IsValid(PauseMenuWidget) && !PauseMenuWidget->IsInViewport())
		{
			PauseMenuWidget->AddToViewport();
		}

		//Allows player to select pause menu buttons
		FInputModeGameAndUI InputMode;
		InputMode.SetWidgetToFocus(PauseMenuWidget->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

		if (PlayerController)
		{
			PlayerController->SetInputMode(InputMode);
			PlayerController->bShowMouseCursor = true;
		}
	}
	//else
	//{
	//	if (IsValid(PauseMenuWidget) && PauseMenuWidget->IsInViewport())
	//	{
	//		//Unpauses game
	//		UGameplayStatics::SetGamePaused(GetWorld(), false);

	//		//resets input
	//		FInputModeGameOnly InputMode;
	//		PlayerController->SetInputMode(InputMode);
	//		PlayerController->bShowMouseCursor = false;

	//		//removes pause menu widget from screen
	//		PauseMenuWidget->RemoveFromParent();
	//	}
	//}
}

void ATHNPlayerCharacter::OnHandleBreakoutInput(const FInputActionValue& InputActionValue)
{
	if (!BaseMeshAnimInstance->Montage_IsPlaying(GrabbedMontage))
	{
		UE_LOG(LogTemp, Error, TEXT("montage is not playing"))
		return;
	}

	if (!bWindowOpen)
	{
		UE_LOG(LogTemp, Error, TEXT("window is not open"))
			return;
	}

	if (bBreakoutInputPressed)
	{
		UE_LOG(LogTemp, Error, TEXT("bBreakoutInputPressed"))
		return;
	}

	for (int i = 0; i < BulletChambers.Num(); i++)
	{
		if (BulletChambers[CurrentBulletIndex])
		{
			bMoveToMontageBreakout = true;
			bBreakoutInputPressed = true;
			BulletChambers[CurrentBulletIndex] = false;
			CurrentBulletIndex = (CurrentBulletIndex + 1) % 6;
			OnRevolverFired.Broadcast(BulletChambers);
			UE_LOG(LogTemp, Error, TEXT("Found Bullet! %d"), CurrentBulletIndex)
			break;
		}

		CurrentBulletIndex = (CurrentBulletIndex + 1) % 6;
		UE_LOG(LogTemp, Error, TEXT("CurrentCylinder = %d"), CurrentBulletIndex)
	}

	//UE_LOG(LogTemp, Error, TEXT("All Chambers are Empty! CurrentCylinder = %d"), CurrentBulletIndex)
}

void ATHNPlayerCharacter::HandleReloadEndInput(const FInputActionValue& InputActionValue)
{
	DeltaFlip = -1;
	SwitchToMappingContext(MovementInputMappingContext);

	BaseMeshAnimInstance->IsReloading = false;
	WorldSpaceAnimInstance->IsReloading = false;
	

	BaseMeshAnimInstance->Montage_Play(ReloadMontage);
	WorldSpaceAnimInstance->Montage_Play(ReloadMontage);
	BaseMeshAnimInstance->Montage_JumpToSection("Close", ReloadMontage);
	WorldSpaceAnimInstance->Montage_JumpToSection("Close", ReloadMontage);
	RevolverAnimInstance->Montage_JumpToSection("Close", RevolverReloadMontage);
}

void ATHNPlayerCharacter::HandleLoadBulletInput(const FInputActionValue& InputActionValue)
{
	if (BulletChambers[CurrentBulletIndex] == false && BulletCount > 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Loading bullet"))
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("Loading bullet"));
		BulletChambers[CurrentBulletIndex] = true;
		if (CurrentBulletIndex < 0)
		{
			CurrentBulletIndex = 5;
		}
		else if (CurrentBulletIndex > 5)
		{
			CurrentBulletIndex = 0;
		}

		BulletCount--;

		UE_LOG(LogTemp, Warning, TEXT("CurrentCylinder = %d"), CurrentBulletIndex)
		
		BaseMeshAnimInstance->Montage_JumpToSection("Load", ReloadMontage);
		WorldSpaceAnimInstance->Montage_JumpToSection("Load", ReloadMontage);
		//RevolverAnimInstance->Montage_JumpToSection("Load", RevolverReloadMontage);
	}
	else if (BulletChambers[CurrentBulletIndex] == true)
	{
		UE_LOG(LogTemp, Warning, TEXT("Bullet Already In the Chamber!"))
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("Bullet Already In the Chamber!"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("No bullets left!"))
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("No bullets left!"));
	}
	
	OnRevolverFired.Broadcast(BulletChambers);
}

void ATHNPlayerCharacter::HandleCycleCylinderLeftInput(const FInputActionValue& InputActionValue)
{
	//The scrolling will probably need to be adjusted/changed in the future
	//It's too easy to over and underscroll
	//UE_LOG(LogTemp, Warning, TEXT("Cycling cylinder left"))
		//GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Blue, TEXT("Cycling cylinder left"));
	if (IsCycling)
		return;
	
	CurrentBulletIndex++;
	if (CurrentBulletIndex == 6)
	{
		CurrentBulletIndex = 0;
	}
	UE_LOG(LogTemp, Warning, TEXT("CurrentCylinder = %d"), CurrentBulletIndex)
	//RotateCylinderCounterClockwise();
	
	DeltaFlip = -1;
	IsCycling = true;
	
	BaseMeshAnimInstance->Montage_JumpToSection("Cycle_L", ReloadMontage);
	WorldSpaceAnimInstance->Montage_JumpToSection("Cycle_L", ReloadMontage);
	RevolverAnimInstance->Montage_JumpToSection("Cycle_L", RevolverReloadMontage);
}

void ATHNPlayerCharacter::HandleCycleCylinderRightInput(const FInputActionValue& InputActionValue)
{
	//The scrolling will probably need to be adjusted/changed in the future
	//It's too easy to over and underscroll
	//UE_LOG(LogTemp, Warning, TEXT("Cycling cylinder right"))
		//GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Blue, TEXT("Cycling cylinder right"));
	if (IsCycling)
		return;
	
	CurrentBulletIndex--;
	if (CurrentBulletIndex == -1)
	{
		CurrentBulletIndex = 5;
	}
	UE_LOG(LogTemp, Warning, TEXT("CurrentCylinder = %d"), CurrentBulletIndex)
	//RotateCylinderClockwise();
	
	IsCycling = true;
	DeltaFlip = 1;
	
	BaseMeshAnimInstance->Montage_JumpToSection("Cycle_R", ReloadMontage);
	WorldSpaceAnimInstance->Montage_JumpToSection("Cycle_R", ReloadMontage);
	RevolverAnimInstance->Montage_JumpToSection("Cycle_R", RevolverReloadMontage);
}

void ATHNPlayerCharacter::HandleChangeColorRedInput(const FInputActionValue& InputActionValue)
{
	UE_LOG(LogTemp, Warning, TEXT("RED %s"), *this->GetName());
	CurrentIncubatorColor = EIncubatorPuzzleColor::Red;
}

void ATHNPlayerCharacter::HandleChangeColorGreenInput(const FInputActionValue& InputActionValue)
{
	UE_LOG(LogTemp, Warning, TEXT("GREEN"));
	CurrentIncubatorColor = EIncubatorPuzzleColor::Green;
}

void ATHNPlayerCharacter::HandleChangeColorBlueInput(const FInputActionValue& InputActionValue)
{
	UE_LOG(LogTemp, Warning, TEXT("BLUE"));
	CurrentIncubatorColor = EIncubatorPuzzleColor::Blue;
}

void ATHNPlayerCharacter::HandlePuzzleRotateHorizontalStartInput(const FInputActionValue& InputActionValue)
{
	IsRotatingPuzzle = true;
	RotateInputVector = FVector2D(InputActionValue.Get<FVector2D>().X, RotateInputVector.Y);
	UE_LOG(LogTemp, Warning, TEXT("Horizontal: %f, %f"), RotateInputVector.X, RotateInputVector.Y);
}

void ATHNPlayerCharacter::HandlePuzzleRotateHorizontalEndInput(const FInputActionValue& InputActionValue)
{
	IsRotatingPuzzle = false;
	RotateInputVector = FVector2D(0, RotateInputVector.Y);
	UE_LOG(LogTemp, Warning, TEXT("Horizontal: %f, %f"), RotateInputVector.X, RotateInputVector.Y);
}

void ATHNPlayerCharacter::HandlePuzzleRotateVerticalStartInput(const FInputActionValue& InputActionValue)
{
	IsRotatingPuzzle = true;
	RotateInputVector = FVector2D(RotateInputVector.X, InputActionValue.Get<FVector2D>().X);
	UE_LOG(LogTemp, Warning, TEXT("Vertical: %f, %f"), RotateInputVector.X, RotateInputVector.Y);
}

void ATHNPlayerCharacter::HandlePuzzleRotateVerticalEndInput(const FInputActionValue& InputActionValue)
{
	IsRotatingPuzzle = false;
	RotateInputVector = FVector2D(RotateInputVector.X, 0);
	UE_LOG(LogTemp, Warning, TEXT("Vertical: %f, %f"), RotateInputVector.X, RotateInputVector.Y);
}

void ATHNPlayerCharacter::HandleOfficePuzzleClickInput(const FInputActionValue& InputActionValue)
{
	//TODO: Store a reference to the puzzles in the game instance to retrieve easier
	TArray<AActor*> DataPoisoningPuzzles;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATHNDataPoisoningPuzzle::StaticClass(), DataPoisoningPuzzles);
	Cast<ATHNDataPoisoningPuzzle>(DataPoisoningPuzzles[0])->OnClickDelegate.Broadcast();
}

void ATHNPlayerCharacter::HandleExperimentationClickStartInput(const FInputActionValue& InputActionValue)
{
	UE_LOG(LogTemp, Warning, TEXT("CLICK START"));
	IsLookFrozen = true;
	IsAdjustingPhaseAmp = true;
	
	UCameraComponent* Cam = GetGameInstance()->GetSubsystem<UTHNCameraManagerSubsystem>()->GetCurrentCamera();
	FVector LineTraceStartPoint = Cam->GetComponentLocation();
	FVector LineTraceEndPoint = LineTraceStartPoint + Cam->GetForwardVector() * LineTraceDistance;

	FHitResult Hit;
	FCollisionQueryParams TraceParams;
	TraceParams.AddIgnoredActor(this);
	
	bool bIsHit = GetWorld()->LineTraceSingleByChannel(Hit, LineTraceStartPoint, LineTraceEndPoint, ECC_Interactable, TraceParams);
	//DrawDebugLine(GetWorld(), LineTraceStartPoint, LineTraceEndPoint, FColor::Red, false, 2.0f);
	
	if (bIsHit && Hit.GetComponent())
	{
		UE_LOG(LogTemp, Warning, TEXT("THN: HIT COMPONENT: %s"), *Hit.GetComponent()->GetName());
		if (Hit.GetComponent()->GetName() == "WaveBLInteractionBox")
		{
			ATHNExperimentationPuzzle* Puzzle = GetGameInstance()->GetSubsystem<UTHNGameManagerSubsystem>()->GetExperimentationPuzzle();
			if (Puzzle)
			{
				Puzzle->SetBLWaveActive(true);
				Puzzle->SetBRWaveActive(false);
			}
		}
		else if (Hit.GetComponent()->GetName() == "WaveBRInteractionBox")
		{
			ATHNExperimentationPuzzle* Puzzle = GetGameInstance()->GetSubsystem<UTHNGameManagerSubsystem>()->GetExperimentationPuzzle();
			if (Puzzle)
			{
				Puzzle->SetBLWaveActive(false);
				Puzzle->SetBRWaveActive(true);
			}
		}
	}
}


void ATHNPlayerCharacter::HandleFreqAdjustmentStartInput(const FInputActionValue& InputActionValue)
{
	IsLookFrozen = true;
	IsAdjustingFrequency = true;
	
	UCameraComponent* Cam = GetGameInstance()->GetSubsystem<UTHNCameraManagerSubsystem>()->GetCurrentCamera();
	FVector LineTraceStartPoint = Cam->GetComponentLocation();
	FVector LineTraceEndPoint = LineTraceStartPoint + Cam->GetForwardVector() * LineTraceDistance;

	FHitResult Hit;
	FCollisionQueryParams TraceParams;
	TraceParams.AddIgnoredActor(this);
	
	bool bIsHit = GetWorld()->LineTraceSingleByChannel(Hit, LineTraceStartPoint, LineTraceEndPoint, ECC_Interactable, TraceParams);
	DrawDebugLine(GetWorld(), LineTraceStartPoint, LineTraceEndPoint, FColor::Red, false, 2.0f);
	
	if (bIsHit && Hit.GetComponent())
	{
		UE_LOG(LogTemp, Warning, TEXT("THN: HIT COMPONENT: %s"), *Hit.GetComponent()->GetName());
		if (Hit.GetComponent()->GetName() == "WaveBLInteractionBox")
		{
			ATHNExperimentationPuzzle* Puzzle = GetGameInstance()->GetSubsystem<UTHNGameManagerSubsystem>()->GetExperimentationPuzzle();
			if (Puzzle)
			{
				Puzzle->SetBLWaveActive(true);
				Puzzle->SetBRWaveActive(false);
			}
		}
		else if (Hit.GetComponent()->GetName() == "WaveBRInteractionBox")
		{
			ATHNExperimentationPuzzle* Puzzle = GetGameInstance()->GetSubsystem<UTHNGameManagerSubsystem>()->GetExperimentationPuzzle();
			if (Puzzle)
			{
				Puzzle->SetBLWaveActive(false);
				Puzzle->SetBRWaveActive(true);
			}
		}
	}
}

void ATHNPlayerCharacter::HandleExperimentationClickEndInput(const FInputActionValue& InputActionValue)
{
	UE_LOG(LogTemp, Warning, TEXT("CLICK END"));
	IsLookFrozen = false;
	IsAdjustingPhaseAmp = false;
	ATHNExperimentationPuzzle* Puzzle = GetGameInstance()->GetSubsystem<UTHNGameManagerSubsystem>()->GetExperimentationPuzzle();
	if (Puzzle)
	{
		Puzzle->SetBLWaveActive(false);
		Puzzle->SetBRWaveActive(false);
	}
}

void ATHNPlayerCharacter::HandleWaveAdjustmentInput(const FInputActionValue& InputActionValue)
{
	if (!IsLookFrozen)
		return;
	
	if (IsAdjustingPhaseAmp)
	{
		ATHNExperimentationPuzzle* Puzzle = GetGameInstance()->GetSubsystem<UTHNGameManagerSubsystem>()->GetExperimentationPuzzle();
		if (Puzzle)
			Puzzle->AdjustPhaseAmp(InputActionValue.Get<FVector2D>().X, InputActionValue.Get<FVector2D>().Y);
	}
	else if (IsAdjustingFrequency)
	{
		ATHNExperimentationPuzzle* Puzzle = GetGameInstance()->GetSubsystem<UTHNGameManagerSubsystem>()->GetExperimentationPuzzle();
		if (Puzzle)
			Puzzle->AdjustFrequency(InputActionValue.Get<FVector2D>().X);
	}
}

void ATHNPlayerCharacter::HandleFreqAdjustmentInput(const FInputActionValue& InputActionValue)
{
	if (!IsLookFrozen)
		return;
}


void ATHNPlayerCharacter::HandleFreqAdjustmentEndInput(const FInputActionValue& InputActionValue)
{
	IsLookFrozen = false;
	IsAdjustingFrequency = false;
	ATHNExperimentationPuzzle* Puzzle = GetGameInstance()->GetSubsystem<UTHNGameManagerSubsystem>()->GetExperimentationPuzzle();
	if (Puzzle)
	{
		Puzzle->SetBLWaveActive(false);
		Puzzle->SetBRWaveActive(false);
	}
}
