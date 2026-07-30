// Fill out your copyright notice in the Description page of Project Settings.


#include "CBReultPopup.h"

#include "Components/TextBlock.h"
#include "Player/CBPlayerController.h"

void UCBReultPopup::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::Collapsed);

	ACBPlayerController* CBPlayerController = GetOwningPlayer<ACBPlayerController>();
	if (IsValid(CBPlayerController))
	{
		CBPlayerController->OnResultMessageChanged.AddDynamic(this, &ThisClass::HandleResultMessageChanged);
	}
}

void UCBReultPopup::NativeDestruct()
{
	ACBPlayerController* CBPlayerController = GetOwningPlayer<ACBPlayerController>();
	if (IsValid(CBPlayerController))
	{
		CBPlayerController->OnResultMessageChanged.RemoveDynamic(this, &ThisClass::HandleResultMessageChanged);
	}

	Super::NativeDestruct();
}

void UCBReultPopup::HandleResultMessageChanged(const FText& InResultMessage)
{
	if (InResultMessage.IsEmpty())
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	SetVisibility(ESlateVisibility::Visible);

	if (IsValid(TextBlock_Result))
	{
		TextBlock_Result->SetText(InResultMessage);
	}
}
