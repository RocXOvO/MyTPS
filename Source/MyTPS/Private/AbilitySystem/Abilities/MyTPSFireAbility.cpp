// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/MyTPSFireAbility.h"


#include "AbilitySystem/MyTPSGamePlayTags.h"
#include "Characters/MyTPSCharacter.h"
#include "Weapons/MyTPSWeapon.h"
UMyTPSFireAbility::UMyTPSFireAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	FGameplayTagContainer Tags;
	Tags.AddTag(MyTPSGamePlayTags::Ability_Weapon_Fire);
	SetAssetTags(Tags);
}

void UMyTPSFireAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                        const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                        const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	UE_LOG(LogTemp,Warning,TEXT("[GAS] Activated Ability"));
	APlayerController* FireController = ActorInfo->PlayerController.Get();
	if (FireController != nullptr && FireController->IsLocalController())
	{
		FVector CameraLocation;
		FRotator CameraRotator;
		FireController->GetPlayerViewPoint(CameraLocation,CameraRotator);
		UE_LOG(LogTemp,Display,TEXT("CameraLocation:[%s],CameraRotator:[%s]"),*CameraLocation.ToString(),*CameraRotator.ToString());
		UWorld* TraceWorld = FireController->GetWorld();	

		AMyTPSCharacter* FireCharacter = Cast<AMyTPSCharacter>(ActorInfo->AvatarActor);
		AMyTPSWeapon* FireWeapon = FireCharacter? FireCharacter->GetCurrentWeapon(): nullptr;
		if (FireWeapon == nullptr)
		{
			UE_LOG(LogTemp,Warning,TEXT("[Muzzle] No weapon"));
		}
		else if (FireWeapon->GetIsReloading())
		{
			UE_LOG(LogTemp,Warning,TEXT("[Weapon] Reloading"));

		}
		else if (!FireWeapon->HasAmmo()){
			UE_LOG(LogTemp,Warning,TEXT("[Weapon] Out of ammo"));
		}
		else
		{
			const FVector MuzzleLocation = FireWeapon->GetMuzzleLocation();
			const float WeaponRange = FireWeapon->GetWeaponRange();
			UE_LOG(LogTemp,Display,TEXT("[Muzzle] MuzzleLocation: %s,Range:%.0f"),*MuzzleLocation.ToString(),WeaponRange);
			const FVector AimPoint = FireWeapon->GetAimPoint(CameraLocation,CameraRotator);
			DrawDebugSphere(TraceWorld,MuzzleLocation,8.f,12,FColor::Yellow,false,2.f);
			FHitResult HitResult; 
			bool bMuzzleHit = FireWeapon->BulletTrace(AimPoint,HitResult);
			FVector MuzzleHitPoint = HitResult.TraceEnd;
			if (bMuzzleHit)
			{
				MuzzleHitPoint = HitResult.ImpactPoint;
			}
			UE_LOG(LogTemp,Display,TEXT("[Muzzle] Hit: %d,Actor:%s,point:%s"),bMuzzleHit,*GetNameSafe(HitResult.GetActor()),*MuzzleHitPoint.ToString());
			DrawDebugLine(TraceWorld,MuzzleLocation,MuzzleHitPoint,FColor::Red,false,2.f);
			FireWeapon->ConfirmServerHit(CameraLocation,CameraRotator);
		}
		
		
	}
	EndAbility(Handle,ActorInfo,ActivationInfo,true,false);
}
