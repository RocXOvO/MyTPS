// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/MyTPSPlayerState.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystem/MyTPSAttributeSet.h"

AMyTPSPlayerState::AMyTPSPlayerState()
{
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
	MyTPSAttributeSet = CreateDefaultSubobject<UMyTPSAttributeSet>(TEXT("Attributes"));
	SetNetUpdateFrequency(100.0f);
}

UAbilitySystemComponent* AMyTPSPlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}
