// Fill out your copyright notice in the Description page of Project Settings.


#include "CBGameModeBase.h"

#include "CBGameStateBase.h"
#include "CBPlayerState.h"
#include "EngineUtils.h"
#include "Player/CBPlayerController.h"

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
	if (IsValid(CBPlayerController) == true)
	{
		CBPlayerController->NotificationText = FText::FromString(TEXT("Connected to the game server."));
		AllPlayerControllers.Add(CBPlayerController);

		ACBPlayerState* CBPS = CBPlayerController->GetPlayerState<ACBPlayerState>();
		if (IsValid(CBPS) == false)
		{
			UE_LOG(LogTemp, Warning, TEXT("OnPostLogin failed: %s does not have a CBPlayerState."), *GetNameSafe(CBPlayerController));
			return;
		}

		CBPS->PlayerNameString = TEXT("Player") + FString::FromInt(AllPlayerControllers.Num());

		ACBGameStateBase* CBGameStateBase =  GetGameState<ACBGameStateBase>();
		if (IsValid(CBGameStateBase) == true)
		{
			CBGameStateBase->MulticastRPCBroadcastLoginMessage(CBPS->PlayerNameString);
		}
	}
}

void ACBGameModeBase::BeginPlay()
{
	Super::BeginPlay();
	
	SecretNumberString = GenerateSecretNumber();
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
		if (FChar::IsDigit(C) == false || C == '0')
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
		if (UniqueDigits.Contains(C) == true)
		{
			return true;
		}

		UniqueDigits.Add(C);
	}

	return false;
}

bool ACBGameModeBase::ValidateGuessNumberString(const FString& InGuessNumberString, FString& OutGuideMessageString) const
{
	if (IsLengthValid(InGuessNumberString) == false)
	{
		OutGuideMessageString = TEXT("세 자리 숫자를 입력해주세요.");
		return false;
	}

	if (HasInvalidCharacter(InGuessNumberString) == true)
	{
		OutGuideMessageString = TEXT("1부터 9까지의 숫자만 입력해주세요.");
		return false;
	}

	if (HasDuplicateNumber(InGuessNumberString) == true)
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
	FString GuessNumberString = InChatMessageString;
	int32 SeparatorIndex = INDEX_NONE;
	if (InChatMessageString.FindChar(TEXT(':'), SeparatorIndex) == true)
	{
		GuessNumberString = InChatMessageString.Mid(SeparatorIndex + 1).TrimStartAndEnd();
	}
	
	FString GuideMessageString;
	if (ValidateGuessNumberString(GuessNumberString, GuideMessageString))
	{
		FString JudgeResultString = JudgeResult(SecretNumberString, GuessNumberString);
		
		IncreaseGuessCount(InChattingPlayerController);
		
		for (TActorIterator<ACBPlayerController> It(GetWorld()); It; ++It)
		{
			ACBPlayerController* CBPlayerController = *It;
			if (IsValid(CBPlayerController) == true)
			{
				FString CombinedMessageString = InChatMessageString + TEXT(" -> ") + JudgeResultString;
				CBPlayerController->ClientRPCPrintChatMessageString(CombinedMessageString);
				
				int32 StrikeCount = FCString::Atoi(*JudgeResultString.Left(1));
				JudgeGame(InChattingPlayerController, StrikeCount);
			}
		}
	}
	else
	{
		for (TActorIterator<ACBPlayerController> It(GetWorld()); It; ++It)
		{
			ACBPlayerController* CBPlayerController = *It;
			if (IsValid(CBPlayerController) == true)
			{
				FString CombinedMessageString = InChatMessageString + TEXT(" -> ") + GuideMessageString;
				CBPlayerController->ClientRPCPrintChatMessageString(CombinedMessageString);
			}
		}
	}
}

void ACBGameModeBase::IncreaseGuessCount(ACBPlayerController* InChattingPlayerController)
{
	ACBPlayerState* CBPS = InChattingPlayerController->GetPlayerState<ACBPlayerState>();
	if (IsValid(CBPS) == true)
	{
		CBPS->CurrentGuessCount++;
	}
}

void ACBGameModeBase::ResetGame()
{
	SecretNumberString = GenerateSecretNumber();

	for (const auto& CBPlayerController : AllPlayerControllers)
	{
		ACBPlayerState* CBPS = CBPlayerController->GetPlayerState<ACBPlayerState>();
		if (IsValid(CBPS) == true)
		{
			CBPS->CurrentGuessCount = 0;
		}
	}
}

void ACBGameModeBase::JudgeGame(ACBPlayerController* InChattingPlayerController, int InStrikeCount)
{
	if (3 == InStrikeCount)
	{
		ACBPlayerState* CBPS = InChattingPlayerController->GetPlayerState<ACBPlayerState>();
		for (const auto& CBPlayerController : AllPlayerControllers)
		{
			if (IsValid(CBPS) == true)
			{
				FString CombinedMessageString = CBPS->PlayerNameString + TEXT(" has won the game.");
				CBPlayerController->NotificationText = FText::FromString(CombinedMessageString);

				ResetGame();
			}
		}
	}
	else
	{
		bool bIsDraw = true;
		for (const auto& CBPlayerController : AllPlayerControllers)
		{
			ACBPlayerState* CBPS = CBPlayerController->GetPlayerState<ACBPlayerState>();
			if (IsValid(CBPS) == true)
			{
				if (CBPS->CurrentGuessCount < CBPS->MaxGuessCount)
				{
					bIsDraw = false;
					break;
				}
			}
		}

		if (true == bIsDraw)
		{
			for (const auto& CBPlayerController : AllPlayerControllers)
			{
				CBPlayerController->NotificationText = FText::FromString(TEXT("Draw..."));

				ResetGame();
			}
		}
	}
}
