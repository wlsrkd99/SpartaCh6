// Fill out your copyright notice in the Description page of Project Settings.


#include "CBNotificationText.h"

#include "Components/TextBlock.h"
#include "Player/CBPlayerController.h"

void UCBNotificationText::NativeConstruct()
{
	Super::NativeConstruct();

	ACBPlayerController* CBPlayerController = GetOwningPlayer<ACBPlayerController>();
	if (IsValid(CBPlayerController))
	{
		CBPlayerController->OnNotificationMessageChanged.AddDynamic(this, &ThisClass::HandleNotificationMessageChanged);
		HandleNotificationMessageChanged(CBPlayerController->GetNotificationMessage());
	}
}

void UCBNotificationText::NativeDestruct()
{
	ACBPlayerController* CBPlayerController = GetOwningPlayer<ACBPlayerController>();
	if (IsValid(CBPlayerController))
	{
		CBPlayerController->OnNotificationMessageChanged.RemoveDynamic(this, &ThisClass::HandleNotificationMessageChanged);
	}

	Super::NativeDestruct();
}

void UCBNotificationText::HandleNotificationMessageChanged(const FText& InNotificationMessage)
{
	if (IsValid(TextBlock_Notification))
	{
		TextBlock_Notification->SetText(InNotificationMessage);
	}
}
