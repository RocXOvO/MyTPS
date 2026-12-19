// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "MyTPSCharacter.generated.h"

class ULagCompensationComponent;
class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UGameplayAbility;
class AMyTPSWeapon;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class AMyTPSCharacter : public ACharacter,public IAbilitySystemInterface
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;
	
protected:
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UPROPERTY(VisibleAnywhere,Category= "LagCompensation")
	ULagCompensationComponent* LagCompensationComponent = nullptr;
	UPROPERTY(EditDefaultsOnly,Category= "Gas")
	TSubclassOf<UGameplayAbility> FireAbilityClass;
	UPROPERTY(EditDefaultsOnly,Category= "Weapon")
	TSubclassOf<AMyTPSWeapon> DefaultWeaponClass;
	UPROPERTY(EditDefaultsOnly,Category= "Weapon")
	FName WeaponAttachSocket = TEXT("HandGrip_R");
	void SpawnDefaultWeapon();
	
	UPROPERTY(ReplicatedUsing = OnRep_CurrentWeapon,VisibleInstanceOnly,Transient,Category= "Weapon")
	AMyTPSWeapon* CurrentWeapon = nullptr;
	UFUNCTION()
	void OnRep_CurrentWeapon();
	
	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;
	UPROPERTY(ReplicatedUsing = OnRep_IsDead,BlueprintReadOnly,Category="Health")
	bool bIsDead;
	UFUNCTION()
	void ApplyDeathEffect();
	UFUNCTION()
	void OnRep_IsDead();
	UPROPERTY(EditDefaultsOnly,Category = "Health")
	float RespawnTime = 3.0f;
	FTimerHandle TimerHandle;
	void FinishRespawn();
public:
	UFUNCTION(BlueprintPure,Category = "LagComponent")
	ULagCompensationComponent* GetLagCompensationComponent() const{return LagCompensationComponent;}
	UFUNCTION(BlueprintPure,Category = "Weapon")
	bool GetIsReloading() const;
	UFUNCTION(BlueprintPure,Category="Weapon")
	AMyTPSWeapon* GetCurrentWeapon() const {return CurrentWeapon;}
	virtual void  GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;
	UFUNCTION(BlueprintPure,Category= "Aim")
	float GetAimPitch() const;
	UFUNCTION(BlueprintPure,Category = "Weapon")
	FTransform GetLeftHandGripIKTransform() const;
	/** Constructor */
	AMyTPSCharacter();	
	
	bool GetIsAiming() const;
	void HandleDeath();
	bool GetIsDead() const {return bIsDead;}
	void SetAimingState(bool bNewAiming);
protected:
	UPROPERTY(EditDefaultsOnly,Category = "Input")
	UInputAction* AimAction = nullptr;
	
	UPROPERTY(EditDefaultsOnly,Category = "Fire")
	UInputAction* FireAction = nullptr;
	
	UPROPERTY(EditDefaultsOnly,Category = "Reload")
	UInputAction* ReloadAction = nullptr;
	
	UPROPERTY(EditDefaultsOnly,Category = "GAS")
	TSubclassOf<UGameplayAbility> AimAbilityClass;

	void RequestReloading();
	void RequestFiring();
	void StartFiring();
	void StopFiring();
	FTimerHandle FireTimerHandle;
	float LastFiretime = -10.0f;
	
	float TargetFov = 90.0f;
	void StartAiming();
	void StopingAiming();
	UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category = "A	im")
	bool IsAiming = false;
	UPROPERTY(EditDefaultsOnly,Category = "Movement")
	float MaxAimSpeed = 250.0f;
	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
};

