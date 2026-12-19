// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyTPSWeapon.generated.h"

class UGameplayEffect;
class USceneComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class USoundBase;
class UAnimMontage;
class UNiagaraSystem;
constexpr ECollisionChannel WeaponTraceChannel =ECC_GameTraceChannel1;
UCLASS()
class MYTPS_API AMyTPSWeapon : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AMyTPSWeapon();
	FVector GetMuzzleLocation() const;
	float GetWeaponRange() const;
	FVector GetAimPoint(const FVector& CameraLocation,const FRotator& CameraRotator) const;
	bool BulletTrace(const FVector& MuzzleLocation,FHitResult& OutHitResult) const;
	UFUNCTION(Server,Reliable)
	void ConfirmServerHit(FVector CameraLocation,FRotator CameraRotator);
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	int32 GetCurrentAmmo(){return CurrentAmmo;}
	int32 GetMaxAmmo(){return MaxAmmo;}
	bool HasAmmo(){return CurrentAmmo > 0;}
	float GetFireInterval(){return FireInterval;}
	UFUNCTION(Server,Reliable)
	void ServerStartReloading();
	bool GetIsReloading() const {return bIsReloading;}
	FTransform GetLeftHandTransform()const;
	int32 GetCurrentReservedAmmo() const {return CurrentReservedAmmo;}
protected:
	UPROPERTY(EditDefaultsOnly,Category = "LagCompensation")
	float  MaxRewindTime = 0.5f; // 单位是秒
	UPROPERTY(EditDefaultsOnly,Category = "LagCompensation")
	bool bEnableLagCompensation = true;
	UPROPERTY(EditDefaultsOnly,Category = "LagCompensation")
	bool bDrawLagCompensationDebug = true;
	UPROPERTY(EditDefaultsOnly,Category = "Weapon")
	int32 MaxReservedAmmo = 180;
	UPROPERTY(Replicated,BlueprintReadOnly,Category = "Weapon")
	int32 CurrentReservedAmmo = 0;
	UPROPERTY(EditDefaultsOnly,Category = "FX")
	USoundBase* FireSoundBase = nullptr;
	UPROPERTY(EditDefaultsOnly,Category = "FX")
	UAnimMontage* FireAnim = nullptr;
	UPROPERTY(EditDefaultsOnly,Category = "FX")
	UNiagaraSystem* MuzzleVFX = nullptr;
	UPROPERTY(EditDefaultsOnly,Category = "FX")
	UNiagaraSystem* ImpactWallVFX = nullptr;
	UPROPERTY(EditDefaultsOnly,Category = "FX")
	UNiagaraSystem* ImpactCharacterVFX = nullptr;
	UPROPERTY(EditDefaultsOnly,Category = "FX")
	USoundBase* ReloadingSoundBase = nullptr;
	UPROPERTY(EditDefaultsOnly,Category = "FX")
	UAnimMontage* ReloadingAnim = nullptr;
	UFUNCTION(NetMulticast,Unreliable)
	void MulticastPlayReloadingSound();
	UFUNCTION(NetMulticast,Unreliable)
	void MulticastPlayFireEffect(bool bHit,FVector HitNormal, FVector HitLocation, bool bCharacter);
	UPROPERTY(VisibleAnywhere,Category= "Weapon")
	USceneComponent* LeftHandGrip = nullptr;
	UPROPERTY(Replicated,BlueprintReadOnly,Category = "Weapon")
	bool bIsReloading = false;
	UPROPERTY(EditDefaultsOnly,Category = "Weapon")
	float ReloadingTime = 1.5f;
	FTimerHandle ReloadingTimerHandle;
	void WeaponReloading();
	UPROPERTY(EditDefaultsOnly,Category = "Weapon")
	float FireInterval = 0.12f;
	virtual void BeginPlay() override;
	UPROPERTY(Replicated,EditDefaultsOnly,Category= "Weapon")
	int32 CurrentAmmo = 0;
	UPROPERTY(EditDefaultsOnly,Category = "Weapon")
	int32 MaxAmmo = 30;
	UPROPERTY(EditDefaultsOnly,Category="Weapon")
	float WeaponDamage = 25.0f;
	UPROPERTY(EditDefaultsOnly,Category="GAS")
	TSubclassOf<UGameplayEffect> DamageEffect;
	UPROPERTY(VisibleAnywhere,Category="Weapon")	
	USceneComponent* WeaponRoot = nullptr;
	UPROPERTY(VisibleAnywhere,Category="Weapon")
	USkeletalMeshComponent* Weapon = nullptr;
	UPROPERTY(VisibleAnywhere,Category="Weapon")
	UStaticMeshComponent* Barrel = nullptr;
	UPROPERTY(VisibleAnywhere,Category="Weapon")
	USceneComponent* Muzzle = nullptr;
	UPROPERTY(EditDefaultsOnly,Category="Weapon")
	float WeaponRange = 20000.f;


public:

};
