// Fill out your copyright notice in the Description page of Project Settings.


#include "CBTimer.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Game/CBGameStateBase.h"

void UCBTimer::NativeConstruct()
{
	Super::NativeConstruct();

	if (!IsValid(TextBlock_Timer) && IsValid(WidgetTree))
	{
		UCanvasPanel* RootCanvasPanel = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("TimerRoot"));
		TextBlock_Timer = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TextBlock_Timer"));

		WidgetTree->RootWidget = RootCanvasPanel;
		UCanvasPanelSlot* TimerCanvasSlot = RootCanvasPanel->AddChildToCanvas(TextBlock_Timer);
		if (IsValid(TimerCanvasSlot))
		{
			TimerCanvasSlot->SetAnchors(FAnchors(0.5f, 0.0f));
			TimerCanvasSlot->SetAlignment(FVector2D(0.5f, 0.0f));
			TimerCanvasSlot->SetPosition(FVector2D(0.0f, 24.0f));
			TimerCanvasSlot->SetAutoSize(true);
		}
	}

	ACBGameStateBase* CBGameState = GetWorld() != nullptr ? GetWorld()->GetGameState<ACBGameStateBase>() : nullptr;
	if (IsValid(CBGameState))
	{
		CBGameState->OnRemainingTurnTimeChanged.AddDynamic(this, &ThisClass::HandleRemainingTurnTimeChanged);
		HandleRemainingTurnTimeChanged(CBGameState->GetRemainingTurnTime());
	}
}

void UCBTimer::NativeDestruct()
{
	ACBGameStateBase* CBGameState = GetWorld() != nullptr ? GetWorld()->GetGameState<ACBGameStateBase>() : nullptr;
	if (IsValid(CBGameState))
	{
		CBGameState->OnRemainingTurnTimeChanged.RemoveDynamic(this, &ThisClass::HandleRemainingTurnTimeChanged);
	}

	Super::NativeDestruct();
}

void UCBTimer::HandleRemainingTurnTimeChanged(int32 InRemainingTurnTime)
{
	if (IsValid(TextBlock_Timer))
	{
		TextBlock_Timer->SetText(FText::AsNumber(InRemainingTurnTime));
	}
}
