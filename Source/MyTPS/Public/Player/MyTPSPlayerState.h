// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/PlayerState.h"
#include "MyTPSPlayerState.generated.h"
class UMyTPSAttributeSet;
/**
 * 
 */
UCLASS()
class MYTPS_API AMyTPSPlayerState : public APlayerState,public IAbilitySystemInterface
{
	GENERATED_BODY()
public:
	AMyTPSPlayerState();
	
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
protected:
	UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category = "GAS")
	UAbilitySystemComponent* AbilitySystemComponent;
	UPROPERTY()
	UMyTPSAttributeSet* MyTPSAttributeSet;
};
