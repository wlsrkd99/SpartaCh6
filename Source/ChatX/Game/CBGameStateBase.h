// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "CBGameStateBase.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRemainingTurnTimeChanged, int32, InRemainingTurnTime);

UENUM(BlueprintType)
enum class ECBGameStatus : uint8
{
	Waiting,
	Playing,
	Finished,
	Resetting,
};

UCLASS()
class CHATX_API ACBGameStateBase : public AGameStateBase
{
	GENERATED_BODY()

public:
	ACBGameStateBase();

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
	UFUNCTION(NetMulticast, Reliable)
	void MulticastRPCBroadcastLoginMessage(const FString& InNameString);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastRPCBroadcastChatMessage(const FString& InChatMessageString);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastRPCBroadcastResultMessage(const FString& InResultMessageString);

	void BroadcastChatResultMessage(const FString& InChatMessageString, const FString& InResultString);
	void FinishGame(const FString& InResultMessageString, const FString& InWinnerNameString, bool bInIsDraw);
	void ResetGameState();

	void SetGameStatus(ECBGameStatus InGameStatus);
	void SetResultMessageString(const FString& InResultMessageString);
	void SetWinnerNameString(const FString& InWinnerNameString);
	void SetIsDraw(bool bInIsDraw);
	void SetRemainingTurnTime(int32 InRemainingTurnTime);
	int32 GetRemainingTurnTime() const;

public:
	UPROPERTY(BlueprintAssignable)
	FOnRemainingTurnTimeChanged OnRemainingTurnTimeChanged;
	
private:
	UFUNCTION()
	void OnRep_RemainingTurnTime();

	UPROPERTY(Replicated)
	ECBGameStatus State = ECBGameStatus::Waiting;

	UPROPERTY(Replicated)
	FString WinPlayerName;

	UPROPERTY(Replicated)
	FString ResultMessageString;

	UPROPERTY(Replicated)
	bool bIsDraw;

	UPROPERTY(Replicated)
	int32 CurrentRound;

	UPROPERTY(ReplicatedUsing = OnRep_RemainingTurnTime)
	int32 RemainingTurnTime;
};
