// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/MyTPSAttributeSet.h"

#include "GameplayEffectExtension.h"
#include "Characters/MyTPSCharacter.h"
#include "Net/UnrealNetwork.h"

UMyTPSAttributeSet::UMyTPSAttributeSet()
{
	Inithealth(100.f);
	InitMaxHealth(100.f);
}

void UMyTPSAttributeSet::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION_NOTIFY(UMyTPSAttributeSet,health,COND_None,REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UMyTPSAttributeSet,MaxHealth,COND_None,REPNOTIFY_Always);
	
}

void UMyTPSAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	if (Attribute == GethealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue,0.0f,GetMaxHealth());
	}
}

void UMyTPSAttributeSet::PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);
	if (Data.EvaluatedData.Attribute == GethealthAttribute())
	{
		Sethealth(FMath::Clamp(Gethealth(),0.0f,GetMaxHealth()));
		UE_LOG(LogTemp,Display,TEXT("[Server] Health: %.0f / %.0f(Owner:%s)"),Gethealth(),GetMaxHealth(),*GetNameSafe(GetOwningActor()));
		if (Gethealth()<= 0.0f)
		{
			if (AMyTPSCharacter* TargetCharacter = Cast<AMyTPSCharacter>(Data.Target.GetAvatarActor()))
			{
				TargetCharacter->HandleDeath();
			}
		}
	}
}

void UMyTPSAttributeSet::OnRep_Health(const FGameplayAttributeData& OldHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UMyTPSAttributeSet,health,OldHealth);
	UE_LOG(LogTemp,Display,TEXT("[Client] Health: %.0f -> %.0f(Owner:%s)"),OldHealth.GetCurrentValue(),Gethealth(),*GetNameSafe(GetOwningActor()));
	
}

void UMyTPSAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UMyTPSAttributeSet,MaxHealth,OldMaxHealth);
	
}
