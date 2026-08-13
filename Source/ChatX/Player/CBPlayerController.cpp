// Fill out your copyright notice in the Description page of Project Settings.


#include "CBPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "ChatX.h"
#include "Game/CBGameModeBase.h"
#include "Game/CBGameStateBase.h"
#include "Game/CBPlayerState.h"
#include "Kismet/GameplayStatics.h"

ACBPlayerController::ACBPlayerController()
{
	bReplicates = true;
}

void ACBPlayerController::BeginPlay()
{
	Super::BeginPlay();
	
	if (!IsLocalController())
	{
		return;
	}
	
	FInputModeUIOnly InputModeUIOnly;
	SetInputMode(InputModeUIOnly);

	if (IsValid(HUDWidgetClass))
	{
		HUDWidgetInstance = CreateWidget<UUserWidget>(this, HUDWidgetClass);
		if (IsValid(HUDWidgetInstance))
		{
			HUDWidgetInstance->AddToViewport();
		}
	}
}

void ACBPlayerController::SetChatMessageString(const FString& InChatMessageString)
{
	ChatMessageString = InChatMessageString;
	
	if (IsLocalController())
	{
		ACBGameStateBase* CBGameState = GetWorld() != nullptr ? GetWorld()->GetGameState<ACBGameStateBase>() : nullptr;
		if (IsValid(CBGameState) && CBGameState->GetRemainingTurnTime() <= 0)
		{
			PrintChatMessageString(TEXT("더 이상 입력할 수 없습니다."));
			return;
		}

		ACBPlayerState* CBPS = GetPlayerState<ACBPlayerState>();
		if (IsValid(CBPS))
		{
			if (CBPS->CanGuess())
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

const FText& ACBPlayerController::GetNotificationMessage() const
{
	return NotificationMessage;
}

void ACBPlayerController::ServerRPCPrintChatMessageString_Implementation(const FString& InChatMessageString)
{
	AGameModeBase* GM = UGameplayStatics::GetGameMode(this);
	if (IsValid(GM))
	{
		ACBGameModeBase* CBGM = Cast<ACBGameModeBase>(GM);
		if (IsValid(CBGM))
		{
			CBGM->PrintChatMessageString(this, InChatMessageString);
		}
	}
}

void ACBPlayerController::ClientRPCPrintChatMessageString_Implementation(const FString& InChatMessageString)
{
	PrintChatMessageString(InChatMessageString);
}

void ACBPlayerController::ClientRPCShowResultMessage_Implementation(const FText& InResultMessage)
{
	OnResultMessageChanged.Broadcast(InResultMessage);
}

void ACBPlayerController::ClientRPCShowNotificationMessage_Implementation(const FText& InNotificationMessage)
{
	NotificationMessage = InNotificationMessage;
	OnNotificationMessageChanged.Broadcast(InNotificationMessage);
}
