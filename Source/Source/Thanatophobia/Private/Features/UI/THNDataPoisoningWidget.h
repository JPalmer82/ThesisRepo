// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "THNWordTileView.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/Overlay.h"
#include "Components/WidgetSwitcher.h"
#include "THNDataPoisoningWidget.generated.h"

class UTHNGameManagerSubsystem;
class UImage;
class ATHNDataPoisoningPuzzle;
class UTHNPuzzleManagerSubsystem;
class UTHNDataPoisoningWord;
class UTileView;
/**
 * 
 */

UCLASS()
class UTHNDataPoisoningWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UTHNWordTileView> WordTileViewBase;
	
	//UPROPERTY(meta=(BindWidget), BlueprintReadWrite, Category="UI")
	UPROPERTY()
	TArray<TObjectPtr<UTHNWordTileView>> WordTileViews;
	
	UPROPERTY(meta=(BindWidget), BlueprintReadWrite, Category="UI")
	TObjectPtr<UWidgetSwitcher> PageSwitcher;
	
	UPROPERTY(meta=(BindWidget), BlueprintReadWrite, Category="UI")
	TObjectPtr<UButton> SelectWordsButton;
	
	UPROPERTY(meta=(BindWidget), BlueprintReadWrite, Category="UI")
	TObjectPtr<UImage> CursorImage;
	
	UPROPERTY(meta=(BindWidget), BlueprintReadWrite, Category="UI")
	TObjectPtr<UOverlay> CursorPanelSlot;
	
	void SetCursorPosition(FVector2D CursorPosition);
	
	//bool Initialize(int WordsPerPage, int NumPages);
	//virtual void NativeOnInitialized() override;
	
protected:
	virtual void NativeConstruct() override;
	void ResetPuzzle();

private:
	UPROPERTY()
	TArray<UTHNDataPoisoningWord*> Words;
	
	UPROPERTY()
	TSoftObjectPtr<UTHNGameManagerSubsystem> GameManager;
	
	UPROPERTY()
	TSoftObjectPtr<ATHNDataPoisoningPuzzle> DataPoisoningPuzzle;

	UFUNCTION()
	void SelectWordsButtonClicked();
};
