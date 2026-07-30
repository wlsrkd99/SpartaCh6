// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CBPlayerController.generated.h"

class UUserWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnResultMessageChanged, const FText&, InResultMessage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNotificationMessageChanged, const FText&, InNotificationMessage);

/**
 * 
 */
UCLASS()
class CHATX_API ACBPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:
	ACBPlayerController();
	
	virtual void BeginPlay() override;

	void SetChatMessageString(const FString& InChatMessageString);
	void PrintChatMessageString(const FString& InChatMessageString);
	const FText& GetNotificationMessage() const;
	
	UFUNCTION(Client, Reliable)
	void ClientRPCPrintChatMessageString(const FString& InChatMessageString);

	UFUNCTION(Client, Reliable)
	void ClientRPCShowResultMessage(const FText& InResultMessage);

	UFUNCTION(Client, Reliable)
	void ClientRPCShowNotificationMessage(const FText& InNotificationMessage);

	UFUNCTION(Server, Reliable)
	void ServerRPCPrintChatMessageString(const FString& InChatMessageString);
	
public:
	UPROPERTY(BlueprintAssignable)
	FOnResultMessageChanged OnResultMessageChanged;

	UPROPERTY(BlueprintAssignable)
	FOnNotificationMessageChanged OnNotificationMessageChanged;

protected:
	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UUserWidget> HUDWidgetClass;
	
	UPROPERTY()
	TObjectPtr<UUserWidget> HUDWidgetInstance;

	FString ChatMessageString;
	FText NotificationMessage;
};
