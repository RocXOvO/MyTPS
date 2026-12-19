// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "MyTPSFireAbility.generated.h"

/**
 * 
 */
UCLASS()
class MYTPS_API UMyTPSFireAbility : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UMyTPSFireAbility();
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};
