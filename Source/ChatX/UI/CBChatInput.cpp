// Fill out your copyright notice in the Description page of Project Settings.


#include "CBChatInput.h"

#include "Components/EditableText.h"
#include "Player/CBPlayerController.h"

void UCBChatInput::NativeConstruct()
{
	Super::NativeConstruct();

	if (EditableText_ChatInput->OnTextCommitted.IsAlreadyBound(this, &ThisClass::OnChatInputTextCommitted) == false)
	{
		EditableText_ChatInput->OnTextCommitted.AddDynamic(this, &ThisClass::OnChatInputTextCommitted);		
	}	
}

void UCBChatInput::NativeDestruct()
{
	Super::NativeDestruct();

	if (EditableText_ChatInput->OnTextCommitted.IsAlreadyBound(this, &ThisClass::OnChatInputTextCommitted) == true)
	{
		EditableText_ChatInput->OnTextCommitted.RemoveDynamic(this, &ThisClass::OnChatInputTextCommitted);
	}
}

void UCBChatInput::OnChatInputTextCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter)
	{
		APlayerController* OwningPlayerController = GetOwningPlayer();
		if (IsValid(OwningPlayerController) == true)
		{
			ACBPlayerController* OwningCBPlayerController = Cast<ACBPlayerController>(OwningPlayerController);
			if (IsValid(OwningCBPlayerController) == true)
			{
				OwningCBPlayerController->SetChatMessageString(Text.ToString());

				EditableText_ChatInput->SetText(FText());
			}
		}
	}
}