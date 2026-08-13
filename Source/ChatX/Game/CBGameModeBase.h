// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CBGameModeBase.generated.h"

class ACBPlayerController;
class ACBGameStateBase;

UCLASS()
class CHATX_API ACBGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACBGameModeBase();

	virtual void OnPostLogin(AController* NewPlayer) override;
	virtual void BeginPlay() override;
	
	FString GenerateSecretNumber();

#pragma region Valid
	
	bool IsLengthValid(const FString& InGuessNumberString) const;
	bool HasInvalidCharacter(const FString& InGuessNumberString) const;
	bool HasDuplicateNumber(const FString& InGuessNumberString) const;
	bool ValidateGuessNumberString(const FString& InGuessNumberString, FString& OutGuideMessageString) const;
	
#pragma endregion 

	FString JudgeResult(const FString& InSecretNumberString, const FString& InGuessNumberString);
	
	void PrintChatMessageString(ACBPlayerController* InChattingPlayerController, const FString& InChatMessageString);
	
	void ResetGame();

	void JudgeGame(ACBPlayerController* InChattingPlayerController, int InStrikeCount);
	
protected:
	void StartResetTimer();
	void BroadcastResultToPlayers(ACBPlayerController* InWinnerPlayerController, bool bInIsDraw);
	void UpdatePlayerInfoNotification(ACBPlayerController* InPlayerController);
	ACBPlayerController* GetCurrentTurnPlayerController() const;
	bool IsCurrentTurnPlayer(ACBPlayerController* InPlayerController) const;
	bool IsDrawGame() const;
	void FinishDrawGame();
	void StartNextTurn();
	void AdvanceTurn();

	FString SecretNumberString;

	UPROPERTY(Transient)
	TObjectPtr<ACBGameStateBase> CBGameState;

	UPROPERTY(EditDefaultsOnly)
	float ResetDelaySeconds = 3.0f;

	FTimerHandle ResetTimerHandle;

	TArray<TObjectPtr<ACBPlayerController>> AllPlayerControllers;
	int32 CurrentTurnPlayerIndex = 0;
	bool bCurrentTurnHasGuess = false;
	
#pragma region Timer

	void StartTurnTimer();
	void StopTurnTimer();
	void TickTurnTimer();
	bool IsTurnTimeExpired() const;

	UPROPERTY(EditDefaultsOnly)
	int32 TurnTimeLimitSeconds = 10;

	FTimerHandle TurnTimerHandle;
	
#pragma endregion 
	
};
