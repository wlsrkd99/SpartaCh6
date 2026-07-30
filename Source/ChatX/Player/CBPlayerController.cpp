// Fill out your copyright notice in the Description page of Project Settings.


#include "CBPlayerController.h"

#include "ChatX.h"
#include "Game/CBGameModeBase.h"
#include "Game/CBPlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "UI/CBChatInput.h"

ACBPlayerController::ACBPlayerController()
{
	bReplicates = true;
}

void ACBPlayerController::BeginPlay()
{
	Super::BeginPlay();
	
	if (IsLocalController() == false)
	{
		return;
	}
	
	FInputModeUIOnly InputModeUIOnly;
	SetInputMode(InputModeUIOnly);

	if (IsValid(ChatInputWidgetClass) == true)
	{
		ChatInputWidgetInstance = CreateWidget<UCBChatInput>(this, ChatInputWidgetClass);
		if (IsValid(ChatInputWidgetInstance) == true)
		{
			ChatInputWidgetInstance->AddToViewport();
		}
	}
	
	if (IsValid(NotificationTextWidgetClass) == true)
	{
		NotificationTextWidgetInstance = CreateWidget<UUserWidget>(this, NotificationTextWidgetClass);
		if (IsValid(NotificationTextWidgetInstance) == true)
		{
			NotificationTextWidgetInstance->AddToViewport();
		}
	}
}

void ACBPlayerController::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, NotificationText);
}

void ACBPlayerController::SetChatMessageString(const FString& InChatMessageString)
{
	ChatMessageString = InChatMessageString;
	
	if (IsLocalController() == true)
	{
		ACBPlayerState* CBPS = GetPlayerState<ACBPlayerState>();
		if (IsValid(CBPS) == true)
		{
			if (CBPS->IsGuessNumber() == true)
			{
				FString CombinedMessageString = CBPS->GetPlayerInfoString() + TEXT(": ") + InChatMessageString;
				ServerRPCPrintChatMessageString(CombinedMessageString);
			}
			else
			{
				PrintChatMessageString(TEXT("더이상 입력이 불가능합니다"));
			}
		}
		
	}
}

void ACBPlayerController::PrintChatMessageString(const FString& InChatMessageString)
{
	ChatXFunctionLibrary::MyPrintString(this, InChatMessageString, 10.f);
}

void ACBPlayerController::ServerRPCPrintChatMessageString_Implementation(const FString& InChatMessageString)
{
	AGameModeBase* GM = UGameplayStatics::GetGameMode(this);
	if (IsValid(GM) == true)
	{
		ACBGameModeBase* CBGM = Cast<ACBGameModeBase>(GM);
		if (IsValid(CBGM) == true)
		{
			CBGM->PrintChatMessageString(this, InChatMessageString);
		}
	}
}

void ACBPlayerController::ClientRPCPrintChatMessageString_Implementation(const FString& InChatMessageString)
{
	PrintChatMessageString(InChatMessageString);
}
