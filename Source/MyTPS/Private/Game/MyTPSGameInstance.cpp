// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/MyTPSGameInstance.h"

#include "Kismet/GameplayStatics.h"

void UMyTPSGameInstance::HostGame()
{
	UE_LOG(LogTemp,Display,TEXT("[Network] Server hosting game"));
	UGameplayStatics::OpenLevel(this,GameMapName,true,TEXT("listen"));
}

void UMyTPSGameInstance::JoinGame(const FString& Address)
{
	if (Address.IsEmpty())
	{
		return;
	}
	APlayerController* PC = GetFirstLocalPlayerController();
	if ( PC != nullptr)
	{
		UE_LOG(LogTemp,Display,TEXT("[Network] Connecting.... %s"),*Address);
		PC->ClientTravel(Address,TRAVEL_Absolute);
	}
}
