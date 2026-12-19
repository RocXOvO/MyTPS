// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "MyTPSAttributeSet.generated.h"

/**
 * 
 */
UCLASS()
class MYTPS_API UMyTPSAttributeSet : public UAttributeSet
{
	GENERATED_BODY()
public:
	UMyTPSAttributeSet();
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data) override;
	UPROPERTY(BlueprintReadOnly,ReplicatedUsing = OnRep_Health,Category = "Attributes")
	FGameplayAttributeData health;
	ATTRIBUTE_ACCESSORS_BASIC(UMyTPSAttributeSet,health);
	UPROPERTY(BlueprintReadOnly,ReplicatedUsing = OnRep_MaxHealth,Category = "Attributes")
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS_BASIC(UMyTPSAttributeSet,MaxHealth);
protected:
	UFUNCTION()
	void OnRep_Health(const FGameplayAttributeData& OldHealth);
	UFUNCTION()
	void OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth);

};
