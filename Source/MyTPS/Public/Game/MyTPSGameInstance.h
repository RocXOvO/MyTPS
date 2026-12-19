// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "MyTPSGameInstance.generated.h"

/**
 * 
 */
UCLASS()
class MYTPS_API UMyTPSGameInstance : public UGameInstance
{
	GENERATED_BODY()
public:
	UFUNCTION(Exec,BlueprintCallable,Category = "Network")
	void HostGame();
	UFUNCTION(Exec,BlueprintCallable,Category = "Network")
	void JoinGame(const FString& Address);
protected:
	UPROPERTY(EditDefaultsOnly,Category = "Network")
	FName GameMapName = TEXT("/Game/ThirdPerson/Lvl_ThirdPerson");
};
