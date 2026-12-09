// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Features/Puzzles/THNNeuronPuzzleManager.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "Perception/AISense_Sight.h"
#include "THNPlayerCharacter.generated.h"

struct FGameFlags;
class ATHNRevolver;
class UTHNRevolverComponent;
class UTHNGameManagerSubsystem;
enum class EGameState;
class UTHNGameInstance;
class UInputAction;
class UCameraComponent;
class UEnhancedInputLocalPlayerSubsystem;
class UInputMappingContext;
class USpringArmComponent;
class UTHNAnimInstance;
struct FInputActionValue;
class UTHNPauseMenuWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRevolverFiredDelegate, TArray<bool>&, BulletState);

UCLASS()
class THANATOPHOBIA_API ATHNPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ATHNPlayerCharacter();
	virtual void PawnClientRestart() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
	UCameraComponent* CameraComponent;

	// These 3 UFUNCTIONS are empty functions that get called but are utilized for blueprint connections on Mika
	UFUNCTION(BlueprintImplementableEvent)
	void PopOutCylinder();

	UFUNCTION(BlueprintImplementableEvent)
	void RotateCylinderClockwise();

	UFUNCTION(BlueprintImplementableEvent)
	void RotateCylinderCounterClockwise();
	
	UTHNAnimInstance* GetWorldSpaceAnimInstance() const {return WorldSpaceAnimInstance;}
	UTHNAnimInstance* GetBaseAnimInstance() const {return BaseMeshAnimInstance;}

	void StopAllMontages();
	
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category="Rendering")
	USkeletalMeshComponent* WorldSpaceSkeletalMeshComponent;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int DeltaFlip = 1;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	bool IsCycling = false;
	
	UPROPERTY(EditAnywhere)
	FOnRevolverFiredDelegate OnRevolverFired;

	UFUNCTION()
	void PlayGrabbedAnimation(FName EnemyType);

	UFUNCTION()
	void OnMontageFinished(UAnimMontage* Montage, bool bInterrupted);
	
	//void GrantPlayerScanner() {HasPlayerFoundScanner = true;}
	
private:
	UFUNCTION()
	void OnGameStateChanged(EGameState PreviousGameState, EGameState NewGameState);
	
	UFUNCTION()
	void OnGameFlagsChanged(FGameFlags GameFlags);
	
	UPROPERTY()
	UTHNGameInstance* GameInstance;
	
	UPROPERTY()
	UTHNGameManagerSubsystem* GameManagerSubsystem;

	UPROPERTY(EditDefaultsOnly, Category="THN Movement", meta=(AllowPrivateAccess=true))
	float MaxSprintSpeed = 800;
	
	UPROPERTY(EditDefaultsOnly, Category="THN Movement", meta=(AllowPrivateAccess=true))
	float MaxWalkSpeed = 600;

	UPROPERTY(EditDefaultsOnly, Category="Animation")
	UAnimMontage* CrouchMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	UAnimMontage* GrabbedMontage;


	UPROPERTY()
	UTHNAnimInstance* WorldSpaceAnimInstance;

	UPROPERTY()
	UTHNAnimInstance* BaseMeshAnimInstance;
	
	UPROPERTY()
	TObjectPtr<UTHNAnimInstance> RevolverAnimInstance;

	UPROPERTY(EditDefaultsOnly)
	UAIPerceptionStimuliSourceComponent* StimuliSource;
	
	void EquipRevolver();
	void UnequipRevolver();
	void EquipScanner();
	void UnequipScanner();
	
	UFUNCTION(BlueprintCallable)
	void SwitchToRevolver();
	
	/*****************************************************/
	/*                      Input                        */
	/*****************************************************/
	
	UPROPERTY()
	UEnhancedInputLocalPlayerSubsystem* EnhancedInputSubsystem;
	
	//Mapping Contexts
	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputMappingContext* MovementInputMappingContext;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputMappingContext* ReloadInputMappingContext;
	
	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputMappingContext* PuzzleInputMappingContext;

	//Base Context Actions
	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* MoveInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* LookInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* CrouchInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* SprintInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* AimInputAction;
	
	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* ShootInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* EquipTerminalInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* StartReloadInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* InteractInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* PauseInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* BreakoutInputAction;
	
	//Experimentation Puzzle
	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* ClickStartInputAction;
	
	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* ClickEndInputAction;
	
	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* RightClickStartInputAction;
	
	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* RightClickEndInputAction;

	//Reload Actions
	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* StopReloadInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* LoadBulletInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* CycleCylinderLeftInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* CycleCylinderRightInputAction;

	//Incubator Puzzle
	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* ChangeColorRedInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* ChangeColorGreenInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* ChangeColorBlueInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* RotateHorizontalInputAction;

	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* RotateVerticalInputAction;
	
	//Office Puzzle
	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* OfficeClickInputAction;
	
	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* PhaseAmpAdjustmentInputAction;
		
	UPROPERTY(EditAnywhere, Category = "Controls")
	UInputAction* FreqAdjustmentInputAction;
	
	//Revolver
	UPROPERTY(EditAnywhere, Category="Reload")
	UStaticMeshComponent* RevolverReloadPosition;
	
	UPROPERTY(EditAnywhere, Category = "Reload")
	UStaticMeshComponent* ReloadLookPosition;

	UPROPERTY(EditAnywhere, Category = "Reload")
	FRotator CachedReloadPosition;

	UPROPERTY(EditAnywhere, Category = "Probe")
	UStaticMeshComponent* ProbePoint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Probe", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* Probe;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Probe", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneCaptureComponent2D> ProbeCaptureComponent;

	UPROPERTY(EditAnywhere, Category = "Probe")
	UStaticMeshComponent* RestScannerPosition;

	UPROPERTY(EditDefaultsOnly, meta = (AllowPrivateAccess = "true"))
	TSubclassOf<AActor> RevolverBaseClass;
	
	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<UChildActorComponent> Revolver;
	

	UPROPERTY(EditAnywhere, Category="Revolver")
	USceneComponent* RevolverBasePosition;
	
	UPROPERTY(EditAnywhere, Category = "Probe")
	bool IsScannerEquipped;
	
	bool HasPlayerFoundScanner = false;
	
	UPROPERTY(EditAnywhere, Category = "Animation")
	UAnimMontage* ReloadMontage;

	UPROPERTY(EditAnywhere, Category = "Animation")
	UAnimMontage* ScannerMontage;
	
	UPROPERTY(EditAnywhere, Category = "Animation")
	UAnimMontage* RevolverReloadMontage;

	/*****************************************************/
	/*                      Shooting                     */
	/*****************************************************/

	UPROPERTY(EditAnywhere, Category = "Shooting")
	float LineTraceDistance = 5000.0f;

	UPROPERTY(EditAnywhere, Category = "Shooting")
	int CurrentBulletIndex = 0;
	
	UPROPERTY()
	TArray<bool> BulletChambers = { true, true, true, true, true, true };

public:

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	bool bHasBeenGrabbed = false;

	UPROPERTY()
	int BulletCount = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Killing")
	float KilledActivationWaitTime = 10.0f;

	FTimerHandle KilledEnemyTimerHandle;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy Grabbing Player")
	class ATHNPossessableCharacter* EnemyGrabbing = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	bool bMoveToMontageBreakout = false;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	bool bBreakoutInputPressed = false;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	bool bWindowOpen = false;

	/*****************************************************/
	/*                    Pause Menu                     */
	/*****************************************************/

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UTHNPauseMenuWidget> PauseMenuWidgetClass;

	UPROPERTY(BlueprintReadOnly, Category = "UI")
	UTHNPauseMenuWidget* PauseMenuWidget;

private:
	//Base Context
	void HandleMoveInput(const FInputActionValue& InputActionValue);
	void HandleLookInput(const FInputActionValue& InputActionValue);
	void HandleCrouchInput(const FInputActionValue& InputActionValue);
	void HandleSprintInputStart(const FInputActionValue& InputActionValue);
	void HandleSprintInputEnd(const FInputActionValue& InputActionValue);
	void HandleAimStartInput(const FInputActionValue& InputActionValue);
	void HandleAimEndInput(const FInputActionValue& InputActionValue);
	void HandleShootInput(const FInputActionValue& InputActionValue);
	void HandleProbeInputStart(const FInputActionValue& InputActionValue);
	void HandleProbeInputEnd(const FInputActionValue& InputActionValue);
	void HandleReloadStartInput(const FInputActionValue& InputActionValue);
	void HandleInteractInput(const FInputActionValue& InputActionValue);

	void TogglePause(const FInputActionValue& InputActionValue);
	void OnHandleBreakoutInput(const FInputActionValue& InputActionValue);

	//Reload Context
	void HandleReloadEndInput(const FInputActionValue& InputActionValue);
	void HandleLoadBulletInput(const FInputActionValue& InputActionValue);
	void HandleCycleCylinderLeftInput(const FInputActionValue& InputActionValue);
	void HandleCycleCylinderRightInput(const FInputActionValue& InputActionValue);

	//Incubator Puzzle
	void HandleChangeColorRedInput(const FInputActionValue& InputActionValue);
	void HandleChangeColorGreenInput(const FInputActionValue& InputActionValue);
	void HandleChangeColorBlueInput(const FInputActionValue& InputActionValue);
	void HandlePuzzleRotateHorizontalStartInput(const FInputActionValue& InputActionValue);
	void HandlePuzzleRotateHorizontalEndInput(const FInputActionValue& InputActionValue);
	void HandlePuzzleRotateVerticalStartInput(const FInputActionValue& InputActionValue);
	void HandlePuzzleRotateVerticalEndInput(const FInputActionValue& InputActionValue);
	
	//Office Puzzle
	void HandleOfficePuzzleClickInput(const FInputActionValue& InputActionValue);
	
	//Experimentation Puzzle
	void HandleExperimentationClickStartInput(const FInputActionValue& InputActionValue);
	void HandleExperimentationClickEndInput(const FInputActionValue& InputActionValue);
	void HandleWaveAdjustmentInput(const FInputActionValue& InputActionValue);
	void HandleFreqAdjustmentInput(const FInputActionValue& InputActionValue);
	void HandleFreqAdjustmentStartInput(const FInputActionValue& InputActionValue);
	void HandleFreqAdjustmentEndInput(const FInputActionValue& InputActionValue);
	
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(BlueprintReadWrite)
	UPrimitiveComponent* CurrentInteractComponent;
	bool IsInteracting = false;
	bool IsLookFrozen = false;
	bool IsAdjustingFrequency = false;
	bool IsAdjustingPhaseAmp = false;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UCameraComponent* GetCameraComponent() const { return CameraComponent; };
	void SwitchToMappingContext(UInputMappingContext* NewInputMappingContext);

	UPROPERTY(BlueprintReadWrite)
	EIncubatorPuzzleColor CurrentIncubatorColor = EIncubatorPuzzleColor::None;

	UPROPERTY(BlueprintReadWrite)
	bool IsRotatingPuzzle = false;

	UPROPERTY(BlueprintReadWrite)
	FVector2D RotateInputVector;
};
