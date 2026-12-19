// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/MyTPSAimAbility.h"

#include "AbilitySystem/MyTPSGamePlayTags.h"
#include "Characters/MyTPSCharacter.h"

UMyTPSAimAbility::UMyTPSAimAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	FGameplayTagContainer Tags;
	Tags.AddTag(MyTPSGamePlayTags::Ability_Weapon_Aim);
	ActivationOwnedTags.AddTag(MyTPSGamePlayTags::State_Aiming);
	SetAssetTags(Tags);
}

void UMyTPSAimAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	AMyTPSCharacter* AimCharacter = Cast<AMyTPSCharacter>(ActorInfo->AvatarActor);
	if (AimCharacter == nullptr|| AimCharacter->GetIsDead())
	{
		EndAbility(Handle,ActorInfo,ActivationInfo,true,true);
		return;
	}
	AimCharacter->SetAimingState(true);
}

void UMyTPSAimAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	AMyTPSCharacter* AimCharacter = Cast<AMyTPSCharacter>(ActorInfo->AvatarActor);
	if (AimCharacter != nullptr)
	{
		AimCharacter->SetAimingState(false);
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
