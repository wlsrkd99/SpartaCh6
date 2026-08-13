// Fill out your copyright notice in the Description page of Project Settings.


#include "CBGameStateBase.h"

#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Player/CBPlayerController.h"


ACBGameStateBase::ACBGameStateBase()
{
	State = ECBGameStatus::Waiting;
	bIsDraw = false;
	CurrentRound = 1;
	RemainingTurnTime = 0;
}

void ACBGameStateBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, State);
	DOREPLIFETIME(ThisClass, WinPlayerName);
	DOREPLIFETIME(ThisClass, ResultMessageString);
	DOREPLIFETIME(ThisClass, bIsDraw);
	DOREPLIFETIME(ThisClass, CurrentRound);
	DOREPLIFETIME(ThisClass, RemainingTurnTime);
}

void ACBGameStateBase::OnRep_RemainingTurnTime()
{
	OnRemainingTurnTimeChanged.Broadcast(RemainingTurnTime);
}

void ACBGameStateBase::MulticastRPCBroadcastLoginMessage_Implementation(const FString& InNameString)
{
	if (!HasAuthority())
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
		if (IsValid(PC))
		{
			ACBPlayerController* CBPC = Cast<ACBPlayerController>(PC);
			if (IsValid(CBPC))
			{
				FString NotificationString = InNameString + TEXT(" has joined the game.");
				CBPC->PrintChatMessageString(NotificationString);
			}
		}
	}
}

void ACBGameStateBase::MulticastRPCBroadcastChatMessage_Implementation(const FString& InChatMessageString)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (IsValid(PC))
	{
		ACBPlayerController* CBPC = Cast<ACBPlayerController>(PC);
		if (IsValid(CBPC))
		{
			CBPC->PrintChatMessageString(InChatMessageString);
		}
	}
}

void ACBGameStateBase::MulticastRPCBroadcastResultMessage_Implementation(const FString& InResultMessageString)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (IsValid(PC))
	{
		ACBPlayerController* CBPC = Cast<ACBPlayerController>(PC);
		if (IsValid(CBPC))
		{
			CBPC->ClientRPCShowNotificationMessage(FText::FromString(InResultMessageString));
		}
	}
}

void ACBGameStateBase::BroadcastChatResultMessage(const FString& InChatMessageString, const FString& InResultString)
{
	FString CombinedMessageString = InChatMessageString + TEXT(" -> ") + InResultString;
	MulticastRPCBroadcastChatMessage(CombinedMessageString);
}

void ACBGameStateBase::FinishGame(const FString& InResultMessageString, const FString& InWinnerNameString, bool bInIsDraw)
{
	SetGameStatus(ECBGameStatus::Finished);
	SetResultMessageString(InResultMessageString);
	SetWinnerNameString(InWinnerNameString);
	SetIsDraw(bInIsDraw);
}

void ACBGameStateBase::ResetGameState()
{
	SetGameStatus(ECBGameStatus::Playing);
	SetResultMessageString(TEXT(""));
	SetWinnerNameString(TEXT(""));
	SetIsDraw(false);
}

void ACBGameStateBase::SetGameStatus(ECBGameStatus InGameStatus)
{
	State = InGameStatus;
}

void ACBGameStateBase::SetResultMessageString(const FString& InResultMessageString)
{
	ResultMessageString = InResultMessageString;
}

void ACBGameStateBase::SetWinnerNameString(const FString& InWinnerNameString)
{
	WinPlayerName = InWinnerNameString;
}

void ACBGameStateBase::SetIsDraw(bool bInIsDraw)
{
	bIsDraw = bInIsDraw;
}

void ACBGameStateBase::SetRemainingTurnTime(int32 InRemainingTurnTime)
{
	RemainingTurnTime = FMath::Max(0, InRemainingTurnTime);
	OnRemainingTurnTimeChanged.Broadcast(RemainingTurnTime);
}

int32 ACBGameStateBase::GetRemainingTurnTime() const
{
	return RemainingTurnTime;
}
