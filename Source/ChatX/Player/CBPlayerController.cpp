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
		// ServerRPCPrintChatMessageString(InChatMessageString);

		ACBPlayerState* CBPS = GetPlayerState<ACBPlayerState>();
		if (IsValid(CBPS) == true)
		{
			//FString CombinedMessageString = CBPS->PlayerNameString + TEXT(": ") + InChatMessageString;
			FString CombinedMessageString = CBPS->GetPlayerInfoString() + TEXT(": ") + InChatMessageString;
			
			ServerRPCPrintChatMessageString(CombinedMessageString);
		}
	}
}

void ACBPlayerController::PrintChatMessageString(const FString& InChatMessageString)
{
	//FString NetModeString = ChatXFunctionLibrary::GetNetModeString(this);
	//FString CombinedMessageString = FString::Printf(TEXT("%s: %s"), *NetModeString, *InChatMessageString);
	//ChatXFunctionLibrary::MyPrintString(this, CombinedMessageString, 10.f);

	ChatXFunctionLibrary::MyPrintString(this, InChatMessageString, 10.f);
}

void ACBPlayerController::ServerRPCPrintChatMessageString_Implementation(const FString& InChatMessageString)
{
	// for (TActorIterator<ACBPlayerController> It(GetWorld()); It; ++It)
	// {
	// 	ACBPlayerController* CBPlayerController = *It;
	// 	if (IsValid(CBPlayerController) == true)
	// 	{
	// 		CBPlayerController->ClientRPCPrintChatMessageString(InChatMessageString);
	// 	}
	// }
	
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
