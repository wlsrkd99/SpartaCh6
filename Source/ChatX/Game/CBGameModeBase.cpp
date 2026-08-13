// Fill out your copyright notice in the Description page of Project Settings.


#include "CBGameModeBase.h"

#include "CBGameStateBase.h"
#include "CBPlayerState.h"
#include "Player/CBPlayerController.h"
#include "TimerManager.h"

ACBGameModeBase::ACBGameModeBase()
{
	GameStateClass = ACBGameStateBase::StaticClass();
	PlayerControllerClass = ACBPlayerController::StaticClass();
	PlayerStateClass = ACBPlayerState::StaticClass();
}

void ACBGameModeBase::OnPostLogin(AController* NewPlayer)
{
	Super::OnPostLogin(NewPlayer);

	ACBPlayerController* CBPlayerController = Cast<ACBPlayerController>(NewPlayer);
	if (IsValid(CBPlayerController))
	{
		AllPlayerControllers.Add(CBPlayerController);

		ACBPlayerState* CBPS = CBPlayerController->GetPlayerState<ACBPlayerState>();
		if (!IsValid(CBPS))
		{
			UE_LOG(LogTemp, Warning, TEXT("OnPostLogin failed: %s does not have a CBPlayerState."), *GetNameSafe(CBPlayerController));
			return;
		}

		CBPS->PlayerNameString = TEXT("Player") + FString::FromInt(AllPlayerControllers.Num());
		UpdatePlayerInfoNotification(CBPlayerController);

		if (!IsValid(CBGameState))
		{
			CBGameState = GetGameState<ACBGameStateBase>();
		}

		if (IsValid(CBGameState))
		{
			CBGameState->MulticastRPCBroadcastLoginMessage(CBPS->PlayerNameString);
		}

		if (AllPlayerControllers.Num() == 1 && !SecretNumberString.IsEmpty())
		{
			CurrentTurnPlayerIndex = 0;
			StartNextTurn();
		}
	}
}

void ACBGameModeBase::BeginPlay()
{
	Super::BeginPlay();
	
	SecretNumberString = GenerateSecretNumber();
	if (HasAuthority())
	{
		UE_LOG(LogTemp, Log, TEXT("SecretNumberString: %s"), *SecretNumberString);
	}
	CBGameState = GetGameState<ACBGameStateBase>();

	if (IsValid(CBGameState))
	{
		CBGameState->SetGameStatus(ECBGameStatus::Playing);
	}

	if (AllPlayerControllers.Num() > 0)
	{
		if (!AllPlayerControllers.IsValidIndex(CurrentTurnPlayerIndex))
		{
			CurrentTurnPlayerIndex = 0;
		}

		StartNextTurn();
	}
}

FString ACBGameModeBase::GenerateSecretNumber()
{
	TArray<int32> Numbers;
	for (int32 i = 1; i <= 9; ++i)
	{
		Numbers.Add(i);
	}

	FMath::RandInit(FDateTime::Now().GetTicks());
	Numbers = Numbers.FilterByPredicate([](int32 Num) { return Num > 0; });
	
	FString Result;
	for (int32 i = 0; i < 3; ++i)
	{
		int32 Index = FMath::RandRange(0, Numbers.Num() - 1);
		Result.Append(FString::FromInt(Numbers[Index]));
		Numbers.RemoveAt(Index);
	}

	return Result;
}

#pragma region Valid

bool ACBGameModeBase::IsLengthValid(const FString& InGuessNumberString) const
{
	return InGuessNumberString.Len() == 3;
}

bool ACBGameModeBase::HasInvalidCharacter(const FString& InGuessNumberString) const
{
	for (TCHAR C : InGuessNumberString)
	{
		if (!FChar::IsDigit(C) || C == '0')
		{
			return true;
		}
	}

	return false;
}

bool ACBGameModeBase::HasDuplicateNumber(const FString& InGuessNumberString) const
{
	TSet<TCHAR> UniqueDigits;
	for (TCHAR C : InGuessNumberString)
	{
		if (UniqueDigits.Contains(C))
		{
			return true;
		}

		UniqueDigits.Add(C);
	}

	return false;
}

bool ACBGameModeBase::ValidateGuessNumberString(const FString& InGuessNumberString, FString& OutGuideMessageString) const
{
	if (!IsLengthValid(InGuessNumberString))
	{
		OutGuideMessageString = TEXT("세 자리 숫자를 입력해주세요.");
		return false;
	}

	if (HasInvalidCharacter(InGuessNumberString))
	{
		OutGuideMessageString = TEXT("1부터 9까지의 숫자만 입력해주세요.");
		return false;
	}

	if (HasDuplicateNumber(InGuessNumberString))
	{
		OutGuideMessageString = TEXT("중복되지 않는 숫자를 입력해주세요.");
		return false;
	}

	OutGuideMessageString = TEXT("유효한 숫자입니다.");
	return true;
}

#pragma endregion

FString ACBGameModeBase::JudgeResult(const FString& InSecretNumberString, const FString& InGuessNumberString)
{
	int32 StrikeCount = 0, BallCount = 0;

	for (int32 i = 0; i < 3; ++i)
	{
		if (InSecretNumberString[i] == InGuessNumberString[i])
		{
			StrikeCount++;
		}
		else 
		{
			FString PlayerGuessChar = FString::Printf(TEXT("%c"), InGuessNumberString[i]);
			if (InSecretNumberString.Contains(PlayerGuessChar))
			{
				BallCount++;				
			}
		}
	}

	if (StrikeCount == 0 && BallCount == 0)
	{
		return TEXT("OUT");
	}

	return FString::Printf(TEXT("%dS%dB"), StrikeCount, BallCount);
}

void ACBGameModeBase::PrintChatMessageString(ACBPlayerController* InChattingPlayerController, const FString& InChatMessageString)
{
	if (!IsCurrentTurnPlayer(InChattingPlayerController))
	{
		if (IsValid(InChattingPlayerController))
		{
			InChattingPlayerController->ClientRPCPrintChatMessageString(TEXT("현재 턴이 아닙니다."));
		}
		return;
	}

	if (IsTurnTimeExpired())
	{
		if (IsValid(CBGameState))
		{
			CBGameState->BroadcastChatResultMessage(InChatMessageString, TEXT("시간이 종료되어 더 이상 입력할 수 없습니다."));
		}
		return;
	}

	FString GuessNumberString = InChatMessageString;
	int32 SeparatorIndex = INDEX_NONE;
	if (InChatMessageString.FindChar(TEXT(':'), SeparatorIndex))
	{
		GuessNumberString = InChatMessageString.Mid(SeparatorIndex + 1).TrimStartAndEnd();
	}
	
	FString GuideMessageString;
	if (ValidateGuessNumberString(GuessNumberString, GuideMessageString))
	{
		FString JudgeResultString = JudgeResult(SecretNumberString, GuessNumberString);

		ACBPlayerState* CBPS = InChattingPlayerController->GetPlayerState<ACBPlayerState>();
		if (IsValid(CBPS))
		{
			bCurrentTurnHasGuess = true;
			CBPS->IncreaseGuessCount();
			UpdatePlayerInfoNotification(InChattingPlayerController);
		}
		
		if (IsValid(CBGameState))
		{
			CBGameState->BroadcastChatResultMessage(InChatMessageString, JudgeResultString);
		}

		int32 StrikeCount = FCString::Atoi(*JudgeResultString.Left(1));
		JudgeGame(InChattingPlayerController, StrikeCount);

		if (StrikeCount != 3 && !IsDrawGame())
		{
			AdvanceTurn();
		}
	}
	else
	{
		if (IsValid(CBGameState))
		{
			CBGameState->BroadcastChatResultMessage(InChatMessageString, GuideMessageString);
		}
	}
}

void ACBGameModeBase::ResetGame()
{
	SecretNumberString = GenerateSecretNumber();
	if (HasAuthority())
	{
		UE_LOG(LogTemp, Log, TEXT("SecretNumberString: %s"), *SecretNumberString);
	}

	for (const auto& CBPlayerController : AllPlayerControllers)
	{
		ACBPlayerState* CBPS = CBPlayerController->GetPlayerState<ACBPlayerState>();
		if (IsValid(CBPS))
		{
			CBPS->ResetGuessCount();
			UpdatePlayerInfoNotification(CBPlayerController);
			CBPlayerController->ClientRPCShowResultMessage(FText::GetEmpty());
		}
	}

	CurrentTurnPlayerIndex = 0;
	bCurrentTurnHasGuess = false;

	if (IsValid(CBGameState))
	{
		CBGameState->ResetGameState();
	}

	StartNextTurn();
}

void ACBGameModeBase::JudgeGame(ACBPlayerController* InChattingPlayerController, int InStrikeCount)
{
	if (3 == InStrikeCount)
	{
		ACBPlayerState* CBPS = InChattingPlayerController->GetPlayerState<ACBPlayerState>();
		if (IsValid(CBPS))
		{
			FString ResultMessageString = CBPS->PlayerNameString + TEXT("이/가 승리했습니다.");

			if (IsValid(CBGameState))
			{
				CBGameState->FinishGame(ResultMessageString, CBPS->PlayerNameString, false);
			}

			BroadcastResultToPlayers(InChattingPlayerController, false);
			StartResetTimer();
		}
	}
	else
	{
		bool bIsDraw = true;
		for (const auto& CBPlayerController : AllPlayerControllers)
		{
			ACBPlayerState* CBPS = CBPlayerController->GetPlayerState<ACBPlayerState>();
			if (IsValid(CBPS))
			{
				if (CBPS->CanGuess())
				{
					bIsDraw = false;
					break;
				}
			}
		}

		if (bIsDraw)
		{
			FString ResultMessageString = TEXT("무승부");

			if (IsValid(CBGameState))
			{
				CBGameState->FinishGame(ResultMessageString, TEXT(""), true);
			}

			BroadcastResultToPlayers(nullptr, true);
			StartResetTimer();
		}
	}
}

ACBPlayerController* ACBGameModeBase::GetCurrentTurnPlayerController() const
{
	return AllPlayerControllers.IsValidIndex(CurrentTurnPlayerIndex) ? AllPlayerControllers[CurrentTurnPlayerIndex] : nullptr;
}

bool ACBGameModeBase::IsCurrentTurnPlayer(ACBPlayerController* InPlayerController) const
{
	return IsValid(InPlayerController) && InPlayerController == GetCurrentTurnPlayerController();
}

bool ACBGameModeBase::IsDrawGame() const
{
	for (const auto& CBPlayerController : AllPlayerControllers)
	{
		ACBPlayerState* CBPS = IsValid(CBPlayerController) ? CBPlayerController->GetPlayerState<ACBPlayerState>() : nullptr;
		if (IsValid(CBPS) && CBPS->CanGuess())
		{
			return false;
		}
	}

	return AllPlayerControllers.Num() > 0;
}

void ACBGameModeBase::FinishDrawGame()
{
	FString ResultMessageString = TEXT("臾댁듅遺");

	if (IsValid(CBGameState))
	{
		CBGameState->FinishGame(ResultMessageString, TEXT(""), true);
	}

	BroadcastResultToPlayers(nullptr, true);
	StartResetTimer();
}

void ACBGameModeBase::StartNextTurn()
{
	StopTurnTimer();
	bCurrentTurnHasGuess = false;

	if (AllPlayerControllers.Num() <= 0)
	{
		if (IsValid(CBGameState))
		{
			CBGameState->SetRemainingTurnTime(0);
		}
		return;
	}

	for (int32 TryCount = 0; TryCount < AllPlayerControllers.Num(); ++TryCount)
	{
		if (!AllPlayerControllers.IsValidIndex(CurrentTurnPlayerIndex))
		{
			CurrentTurnPlayerIndex = 0;
		}

		ACBPlayerController* CurrentTurnPlayerController = AllPlayerControllers[CurrentTurnPlayerIndex];
		ACBPlayerState* CBPS = IsValid(CurrentTurnPlayerController) ? CurrentTurnPlayerController->GetPlayerState<ACBPlayerState>() : nullptr;
		if (IsValid(CBPS) && CBPS->CanGuess())
		{
			StartTurnTimer();
			return;
		}

		CurrentTurnPlayerIndex = (CurrentTurnPlayerIndex + 1) % AllPlayerControllers.Num();
	}

	FinishDrawGame();
}

void ACBGameModeBase::AdvanceTurn()
{
	StopTurnTimer();

	if (AllPlayerControllers.Num() <= 0)
	{
		return;
	}

	CurrentTurnPlayerIndex = (CurrentTurnPlayerIndex + 1) % AllPlayerControllers.Num();
	StartNextTurn();
}

void ACBGameModeBase::StartResetTimer()
{
	StopTurnTimer();
	GetWorldTimerManager().ClearTimer(ResetTimerHandle);
	GetWorldTimerManager().SetTimer(ResetTimerHandle, this, &ThisClass::ResetGame, ResetDelaySeconds, false);
}

#pragma region Timer

void ACBGameModeBase::StartTurnTimer()
{
	GetWorldTimerManager().ClearTimer(TurnTimerHandle);

	if (IsValid(CBGameState))
	{
		CBGameState->SetRemainingTurnTime(TurnTimeLimitSeconds);
	}

	GetWorldTimerManager().SetTimer(TurnTimerHandle, this, &ThisClass::TickTurnTimer, 1.0f, true);
}

void ACBGameModeBase::StopTurnTimer()
{
	GetWorldTimerManager().ClearTimer(TurnTimerHandle);
}

void ACBGameModeBase::TickTurnTimer()
{
	if (!IsValid(CBGameState))
	{
		StopTurnTimer();
		return;
	}

	const int32 NextRemainingTurnTime = CBGameState->GetRemainingTurnTime() - 1;
	CBGameState->SetRemainingTurnTime(NextRemainingTurnTime);

	if (NextRemainingTurnTime <= 0)
	{
		StopTurnTimer();

		ACBPlayerController* CurrentTurnPlayerController = GetCurrentTurnPlayerController();
		ACBPlayerState* CBPS = IsValid(CurrentTurnPlayerController) ? CurrentTurnPlayerController->GetPlayerState<ACBPlayerState>() : nullptr;
		if (IsValid(CBPS) && !bCurrentTurnHasGuess)
		{
			CBPS->IncreaseGuessCount();
			UpdatePlayerInfoNotification(CurrentTurnPlayerController);
		}

		if (IsValid(CBGameState))
		{
			CBGameState->BroadcastChatResultMessage(TEXT("System"), TEXT("시간이 종료되어 기회가 1회 차감되었습니다."));
		}

		if (IsDrawGame())
		{
			FinishDrawGame();
			return;
		}

		AdvanceTurn();
	}
}

bool ACBGameModeBase::IsTurnTimeExpired() const
{
	return IsValid(CBGameState) && CBGameState->GetRemainingTurnTime() <= 0;
}

#pragma endregion

void ACBGameModeBase::BroadcastResultToPlayers(ACBPlayerController* InWinnerPlayerController, bool bInIsDraw)
{
	for (const auto& CBPlayerController : AllPlayerControllers)
	{
		if (!IsValid(CBPlayerController))
		{
			continue;
		}

		FText ResultMessage = FText::FromString(TEXT("무승부"));
		if (!bInIsDraw)
		{
			ResultMessage = CBPlayerController == InWinnerPlayerController
				? FText::FromString(TEXT("승리"))
				: FText::FromString(TEXT("패배"));
		}

		CBPlayerController->ClientRPCShowResultMessage(ResultMessage);
	}
}

void ACBGameModeBase::UpdatePlayerInfoNotification(ACBPlayerController* InPlayerController)
{
	if (!IsValid(InPlayerController))
	{
		return;
	}

	ACBPlayerState* CBPS = InPlayerController->GetPlayerState<ACBPlayerState>();
	if (IsValid(CBPS))
	{
		InPlayerController->ClientRPCShowNotificationMessage(FText::FromString(CBPS->GetPlayerInfoString()));
	}
}
