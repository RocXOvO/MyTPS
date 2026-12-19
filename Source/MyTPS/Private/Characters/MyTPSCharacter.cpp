// Copyright Epic Games, Inc. All Rights Reserved.

#include "Characters/MyTPSCharacter.h"

#include "AbilitySystemComponent.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "MyTPS.h"
#include "AbilitySystem/MyTPSAttributeSet.h"
#include "AbilitySystem/MyTPSGamePlayTags.h"
#include "Components/LagCompensationComponent.h"
#include "GameFramework/GameModeBase.h"
#include "Net/UnrealNetwork.h"
#include "Player/MyTPSPlayerState.h"
#include "Weapons/MyTPSWeapon.h"

void AMyTPSCharacter::BeginPlay()
{
	Super::BeginPlay();
	SpawnDefaultWeapon();
}

void AMyTPSCharacter::PossessedBy(AController* NewController)
{
	UE_LOG(LogTemp, Warning, TEXT("[GAS] Enter PossessedBy"));
	Super::PossessedBy(NewController);
	AMyTPSPlayerState* TPSPlayerState = GetPlayerState<AMyTPSPlayerState>();
	if (TPSPlayerState == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("[GAS] MyTPSPlayerState not found"))
		return;
	}
	UAbilitySystemComponent* ASC = TPSPlayerState->GetAbilitySystemComponent();
	if (ASC == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("[GAS] ASC is null"));
		return;
	}
	ASC->InitAbilityActorInfo(TPSPlayerState,this);
	UE_LOG(LogTemp,Display,TEXT("[GAS] Server ASC Initialized"))
	const float CurrentMaxHealth = ASC->GetNumericAttribute(UMyTPSAttributeSet::GetMaxHealthAttribute());
	ASC->SetNumericAttributeBase(UMyTPSAttributeSet::GethealthAttribute(),CurrentMaxHealth);
	const float CurrentHealth = ASC->GetNumericAttribute(UMyTPSAttributeSet::GethealthAttribute());
	UE_LOG(LogTemp,Display,TEXT("[GAS] Server: CHealth:%f,CMaxHealth:%f"),CurrentHealth,CurrentMaxHealth);
	
	if (FireAbilityClass == nullptr)
	{
		UE_LOG(LogTemp,Error,TEXT("Forget Adding GAS Fire Ability In UE"));
	}
	else if (ASC->FindAbilitySpecFromClass(FireAbilityClass) == nullptr)
	{
		FGameplayAbilitySpec FireSpec(FireAbilityClass,1);
		FGameplayAbilitySpecHandle GrantedHandle = ASC->GiveAbility(FireSpec);
		UE_LOG(LogTemp,Warning,TEXT("[GAS] Fire Granted %d"),GrantedHandle.IsValid());
	}
	if (AimAbilityClass == nullptr)
	{
		UE_LOG(LogTemp,Error,TEXT("Forget Adding GAS Aim Ability In UE"));

	}
	else if (ASC->FindAbilitySpecFromClass(AimAbilityClass) == nullptr)
	{
		FGameplayAbilitySpec AimSpec(AimAbilityClass,1);
		FGameplayAbilitySpecHandle GrantedHandle = ASC->GiveAbility(AimSpec);
		UE_LOG(LogTemp,Warning,TEXT("[GAS] Aim Granted %d"),GrantedHandle.IsValid());
	}
}

void AMyTPSCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	AMyTPSPlayerState* TPSPlayerState = GetPlayerState<AMyTPSPlayerState>();
	if (TPSPlayerState == nullptr)
	{
		return;
	}
	UAbilitySystemComponent* ASC = TPSPlayerState->GetAbilitySystemComponent();
	if (ASC == nullptr)
	{
		
		return;
	}
	ASC->InitAbilityActorInfo(TPSPlayerState,this);
	
	UE_LOG(LogTemp,Display,TEXT("[GAS] Client ASC Initialized"))
	const float CurrentHealth = ASC->GetNumericAttribute(UMyTPSAttributeSet::GethealthAttribute());
	const float CurrentMaxHealth = ASC->GetNumericAttribute(UMyTPSAttributeSet::GetMaxHealthAttribute());
	UE_LOG(LogTemp,Display,TEXT("[GAS] Client: CHealth:%f,CMaxHealth:%f"),CurrentHealth,CurrentMaxHealth);
}

UAbilitySystemComponent* AMyTPSCharacter::GetAbilitySystemComponent() const
{
	AMyTPSPlayerState* MyTPSPlayerState = GetPlayerState<AMyTPSPlayerState>();
	if (MyTPSPlayerState == nullptr)
	{
		return nullptr;
	}
	return MyTPSPlayerState->GetAbilitySystemComponent();
}

void AMyTPSCharacter::SpawnDefaultWeapon()
{
	if (!HasAuthority())
	{
		return;
	}
	if (DefaultWeaponClass == nullptr)
	{
		UE_LOG(LogTemp,Error,TEXT("[Weapon] DefaultWeaponClass is not set on %s"),*GetNameSafe(this));
		return;
	}
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Instigator = this;
	SpawnParameters.Owner = this;
	AMyTPSWeapon* NewWeapon = GetWorld()->SpawnActor<AMyTPSWeapon>(DefaultWeaponClass,GetActorTransform(),SpawnParameters);
	UE_LOG(LogTemp,Display,TEXT("[Weapon] %s spawned %s (%s)"),*GetNameSafe(this),
	       *GetNameSafe(NewWeapon),
	       HasAuthority()?TEXT("Server"):TEXT("Client"));
	if (NewWeapon == nullptr)
	{
		return;
	}
	NewWeapon->AttachToComponent(GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,WeaponAttachSocket);
	CurrentWeapon = NewWeapon;
}


void AMyTPSCharacter::OnRep_CurrentWeapon()
{
	UE_LOG(LogTemp,Display,TEXT("[Weapon] Owner : %s: %s has %s (%s)"),*GetNameSafe(CurrentWeapon?CurrentWeapon->GetOwner():nullptr),*GetNameSafe(this),*GetNameSafe(CurrentWeapon),HasAuthority()?TEXT("Server"):TEXT("Client"));
}

void AMyTPSCharacter::ApplyDeathEffect()
{
	StopFiring();
	UE_LOG(LogTemp,Display,TEXT("[Health] %s died (%s)"),*GetNameSafe(this),HasAuthority()?TEXT("Server"):TEXT("Client"));
	IsAiming = false;
	TargetFov = 90.0f;
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);
}

void AMyTPSCharacter::OnRep_IsDead()
{
	if (bIsDead)
	{
		return ApplyDeathEffect();
	}
}


void AMyTPSCharacter::FinishRespawn()
{
	if (!HasAuthority())
	{
		return;
	}
	if (CurrentWeapon!=nullptr)
	{
		CurrentWeapon->Destroy();
		CurrentWeapon = nullptr;
	}
	AController* SavedController = GetController();
	if (SavedController)
	{
		SavedController->UnPossess();
	}
	if (AGameModeBase* GameModeBase = GetWorld()->GetAuthGameMode())
	{
		if (SavedController !=nullptr)
		{
			GameModeBase->RestartPlayer(SavedController);
		}
	}
	Destroy();
}

bool AMyTPSCharacter::GetIsReloading() const
{
	if (CurrentWeapon != nullptr)
	{
		return CurrentWeapon->GetIsReloading();
	}
	return false;
}

void AMyTPSCharacter::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMyTPSCharacter,CurrentWeapon);
	DOREPLIFETIME(AMyTPSCharacter,bIsDead);
}

void AMyTPSCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	float CurrentFOV = FollowCamera->FieldOfView;
	float NewFOV = FMath::FInterpTo(CurrentFOV,TargetFov,DeltaSeconds,12.0f);
	FollowCamera->SetFieldOfView(NewFOV);
}

float AMyTPSCharacter::GetAimPitch() const
{
	const float RawPitch = GetBaseAimRotation().Pitch;
	const float NormalizePitch = FRotator::NormalizeAxis(RawPitch);
	return FMath::Clamp(NormalizePitch / 90.0f,-1.0f,1.0f);
}

FTransform AMyTPSCharacter::GetLeftHandGripIKTransform() const
{
	if (CurrentWeapon == nullptr || GetMesh() == nullptr)
	{
		return FTransform::Identity;
	}
	const FTransform LeftHandGrip = CurrentWeapon->GetLeftHandTransform();
	FVector OutPosition = FVector::ZeroVector;
	FRotator OutRotator = FRotator::ZeroRotator;
	GetMesh()->TransformToBoneSpace(TEXT("hand_r"),LeftHandGrip.GetLocation(),LeftHandGrip.Rotator(),OutPosition,OutRotator);
	return FTransform(OutRotator,OutPosition);
}

AMyTPSCharacter::AMyTPSCharacter()
{
	//允许这个人物tick更新
	PrimaryActorTick.bCanEverTick = true;
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 300.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 65.0f, 60.f);
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
	
	// Create a UActorComponent : LagComponentComponent
	LagCompensationComponent =  CreateDefaultSubobject<ULagCompensationComponent>(TEXT("LagCompensationComponent"));
}

bool AMyTPSCharacter::GetIsAiming() const
{
	return IsAiming;
}

void AMyTPSCharacter::HandleDeath()
{
	if (!HasAuthority()||bIsDead)
	{
		return;
	}
	bIsDead = true;
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (ASC != nullptr)
	{
		ASC->CancelAbilities();
	}
	ApplyDeathEffect();
	GetWorldTimerManager().SetTimer(TimerHandle,this,&AMyTPSCharacter::FinishRespawn,RespawnTime,false);
}

void AMyTPSCharacter::SetAimingState(bool bNewAiming)
{
	IsAiming = bNewAiming;
	if (bNewAiming == true)
	{
		TargetFov = 65.0f;
		if (GetCharacterMovement() != nullptr)
		GetCharacterMovement()->MaxWalkSpeed = MaxAimSpeed;
	}
	else
	{
		if (GetCharacterMovement() != nullptr)
		GetCharacterMovement()->MaxWalkSpeed = 500.f;
		TargetFov = 90.f;
	}
}



void AMyTPSCharacter::RequestReloading()
{
	if (bIsDead || CurrentWeapon == nullptr)
	{
		return;
	}
	StopFiring();
	CurrentWeapon->ServerStartReloading();
}

void AMyTPSCharacter::RequestFiring()
{
	if (bIsDead)
	{
		StopFiring();
		return;
	}
	LastFiretime = GetWorld()->GetTimeSeconds();
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (ASC == nullptr)
	{
		UE_LOG(LogTemp,Warning,TEXT("ASC is NULL"));
		return;
	}
	FGameplayTagContainer FireTags;
	FireTags.AddTag(MyTPSGamePlayTags::Ability_Weapon_Fire);
	ASC->TryActivateAbilitiesByTag(FireTags);
	UE_LOG(LogTemp,Display,TEXT("[GAS] Successfully activate Fire ability"))
}

void AMyTPSCharacter::StartFiring()
{
	if (bIsDead || CurrentWeapon == nullptr)
	{
		return;
	}
	const float FireInterval = CurrentWeapon->GetFireInterval();
	const float TimeSinceLastFire = GetWorld()->GetTimeSeconds() - LastFiretime;
	if (TimeSinceLastFire >=FireInterval)
	{
		RequestFiring();
		GetWorldTimerManager().SetTimer(FireTimerHandle,this,&AMyTPSCharacter::RequestFiring,FireInterval,true);
	}
	else
	{
		const float TimeDelay = FireInterval - TimeSinceLastFire;
		GetWorldTimerManager().SetTimer(FireTimerHandle,this,&AMyTPSCharacter::RequestFiring,FireInterval,true,TimeDelay);
	}
	
}

void AMyTPSCharacter::StopFiring()
{
	GetWorldTimerManager().ClearTimer(FireTimerHandle);
}

void AMyTPSCharacter::StartAiming()
{
	if (bIsDead)
	{
		return;
	}
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if ( ASC != nullptr)
	{
		FGameplayTagContainer AimTags;
		AimTags.AddTag(MyTPSGamePlayTags::Ability_Weapon_Aim);
		ASC->TryActivateAbilitiesByTag(AimTags);
	}
}

void AMyTPSCharacter::StopingAiming()
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if ( ASC != nullptr)
	{
		FGameplayTagContainer AimTags;
		AimTags.AddTag(MyTPSGamePlayTags::Ability_Weapon_Aim);
		ASC->CancelAbilities(&AimTags);
	}
}

void AMyTPSCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMyTPSCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AMyTPSCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMyTPSCharacter::Look);
		
		// Aiming
		if (AimAction !=nullptr)
		{
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Started,this,&AMyTPSCharacter::StartAiming);
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Completed,this,&AMyTPSCharacter::StopingAiming);
			
		}
		
		if (FireAction != nullptr)
		{
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started,this,&AMyTPSCharacter::StartFiring);
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Completed,this,&AMyTPSCharacter::StopFiring);
			
		}
		//Reloading
		if (ReloadAction !=nullptr)
		{
			EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started,this,&AMyTPSCharacter::RequestReloading);
			
		}
	}
	else
	{
		UE_LOG(LogMyTPS, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AMyTPSCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void AMyTPSCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AMyTPSCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AMyTPSCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AMyTPSCharacter::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void AMyTPSCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}
