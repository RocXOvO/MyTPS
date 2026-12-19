// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapons/MyTPSWeapon.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "EngineUtils.h"
#include "GameplayEffect.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "AbilitySystem/MyTPSGamePlayTags.h"
#include "Characters/MyTPSCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/LagCompensationComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerState.h"
#include "GameplayEffectComponents/AbilitiesGameplayEffectComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

struct OriginCharacterTransform
{
	AMyTPSCharacter* Character;
	FVector Location;
	FRotator Rotation;
};
// Sets default values
AMyTPSWeapon::AMyTPSWeapon()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	WeaponRoot = CreateDefaultSubobject<USceneComponent>(TEXT("WeaponRoot"));
	SetRootComponent(WeaponRoot);

	Weapon = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponSkeletonMesh"));
	Weapon->SetupAttachment(WeaponRoot);
	Weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Barrel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BarrelMesh"));
	Barrel->SetupAttachment(Weapon,TEXT("Barrel"));
	Barrel->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Muzzle = CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));
	Muzzle->SetupAttachment(Barrel,TEXT("Muzzle"));
	
	LeftHandGrip = CreateDefaultSubobject<USceneComponent>(TEXT("LeftHandGrip"));
	LeftHandGrip->SetupAttachment(Weapon);
}

FVector AMyTPSWeapon::GetMuzzleLocation() const
{
	return Muzzle->GetComponentLocation();
}

float AMyTPSWeapon::GetWeaponRange() const
{
	return WeaponRange;
}

FVector AMyTPSWeapon::GetAimPoint(const FVector& CameraLocation, const FRotator& CameraRotator) const
{
	const FVector MuzzleLocation = GetMuzzleLocation();
	const FVector CameraDiretion = CameraRotator.Vector();
	const double MuzzleDepth = FVector::DotProduct(MuzzleLocation - CameraLocation,CameraDiretion);
	const FVector AimTraceStart = CameraLocation + CameraDiretion * MuzzleDepth;
	const FVector AimTraceEnd = AimTraceStart + CameraDiretion * WeaponRange;
	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(GetOwner());
	const bool bAimResult = GetWorld()->LineTraceSingleByChannel(HitResult,AimTraceStart,AimTraceEnd,WeaponTraceChannel,QueryParams);
	FVector AimPoint = AimTraceEnd;
	if (bAimResult)
	{
		AimPoint = HitResult.ImpactPoint;
	}
	return AimPoint;
}

bool AMyTPSWeapon::BulletTrace(const FVector& AimPoint, FHitResult& OutHitResult) const
{
	const APawn* FirePawn = GetInstigator();
	if (FirePawn == nullptr)
	{
		return false;
	}
	const FVector MuzzleLocation = GetMuzzleLocation();
	const FVector AimDiretion = (AimPoint - MuzzleLocation).GetSafeNormal();
	const FVector AimTraceEnd=  MuzzleLocation + AimDiretion * WeaponRange;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(GetOwner());
	QueryParams.AddIgnoredActor(this);
	const FVector PawnView = FirePawn->GetPawnViewLocation();
	const bool MuzzleBlocked = GetWorld()->LineTraceSingleByChannel(OutHitResult,PawnView,MuzzleLocation,WeaponTraceChannel,QueryParams);
	if (MuzzleBlocked)
	{
		return true;
	}
	return GetWorld()->LineTraceSingleByChannel(OutHitResult,MuzzleLocation,AimTraceEnd,WeaponTraceChannel,QueryParams);
}

void AMyTPSWeapon::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMyTPSWeapon,CurrentAmmo);
	DOREPLIFETIME(AMyTPSWeapon,bIsReloading);
	DOREPLIFETIME(AMyTPSWeapon,CurrentReservedAmmo);
}

void AMyTPSWeapon::ServerStartReloading_Implementation()
{
	if (bIsReloading || CurrentAmmo >= MaxAmmo || CurrentReservedAmmo <= 0)
	{
		return;
	}
	bIsReloading = true;
	MulticastPlayReloadingSound();
	UE_LOG(LogTemp,Display,TEXT("[Server] Start reloading (%.1fs)"),ReloadingTime);
	GetWorldTimerManager().SetTimer(ReloadingTimerHandle,this,&AMyTPSWeapon::WeaponReloading,ReloadingTime,false);
}

FTransform AMyTPSWeapon::GetLeftHandTransform() const
{
	if (LeftHandGrip == nullptr)
	{
		return FTransform::Identity;
	}
	return LeftHandGrip->GetComponentTransform();
}

void AMyTPSWeapon::MulticastPlayFireEffect_Implementation(bool bHit,FVector HitNormal, FVector HitLocation, bool bCharacter)
{
	if (FireSoundBase != nullptr)
	{
		UGameplayStatics::PlaySoundAtLocation(this,FireSoundBase,GetMuzzleLocation());
	}
	ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (OwnerCharacter !=nullptr && FireAnim != nullptr)
	{
		OwnerCharacter->PlayAnimMontage(FireAnim);
	}
	if (MuzzleVFX != nullptr && Muzzle != nullptr)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this,MuzzleVFX,Muzzle->GetComponentLocation(),Muzzle->GetComponentRotation());
	}
	if (bHit)
	{
		UNiagaraSystem* ChosenNiagaraEffect = nullptr;
		if (bCharacter)
		{
			 ChosenNiagaraEffect = ImpactCharacterVFX;
		}
		else
		{
			ChosenNiagaraEffect = ImpactWallVFX;
		}
		if (ChosenNiagaraEffect != nullptr)
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this,ChosenNiagaraEffect,HitLocation,HitNormal.Rotation());
		
	}
}

void AMyTPSWeapon::MulticastPlayReloadingSound_Implementation()
{
	if (ReloadingSoundBase != nullptr)
	{
		UGameplayStatics::PlaySoundAtLocation(this,ReloadingSoundBase,GetMuzzleLocation());
	}
	ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (ReloadingAnim != nullptr && OwnerCharacter != nullptr)
	{
		OwnerCharacter->PlayAnimMontage(ReloadingAnim);
	}
}

void AMyTPSWeapon::WeaponReloading()
{
	if (CurrentReservedAmmo > MaxAmmo - CurrentAmmo)
	{
		CurrentReservedAmmo -= MaxAmmo - CurrentAmmo;
		CurrentAmmo = MaxAmmo;
	}
	else
	{
		CurrentAmmo += CurrentReservedAmmo;
		CurrentReservedAmmo = 0;
	}
	bIsReloading = false;
	UE_LOG(LogTemp,Display,TEXT("[Server] Finish reloading (%d/%d)"),CurrentAmmo,GetCurrentReservedAmmo());

}

void AMyTPSWeapon::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		CurrentAmmo = MaxAmmo;
		CurrentReservedAmmo = MaxReservedAmmo;
	}
		
}

void AMyTPSWeapon::ConfirmServerHit_Implementation(FVector CameraLocation, FRotator CameraRotator)
{
	const APawn* FirePawn = GetInstigator();
	if (FirePawn == nullptr)
	{
		return;
	}
	const float MaxCameraDistance = 600.0f;
	float Distance = FVector::Dist(CameraLocation,FirePawn->GetActorLocation());
	if (Distance > MaxCameraDistance)
	{
		UE_LOG(LogTemp,Error,TEXT("[Server] Rejected shot: too far from origin camera (%.0fcm)"),Distance);
		return;
	}
	if (bIsReloading || CurrentAmmo <= 0)
	{
		UE_LOG(LogTemp,Warning,TEXT("[Server] Rejected shot: Out of ammo"));
		return;
	}
	CurrentAmmo--;
	UE_LOG(LogTemp,Display,TEXT("[Server] Active shot: %d/%d"),CurrentAmmo,MaxAmmo);
	TArray<OriginCharacterTransform> SavedCharacterTransforms;
	if (bEnableLagCompensation)
	{
		const APlayerState* ShootPlayerState = FirePawn->GetPlayerState();
		if (ShootPlayerState != nullptr)
		{
			double RewindDuration = FMath::Clamp(ShootPlayerState->GetPingInMilliseconds() * 0.001f,0.0f,MaxRewindTime); 
			const double RewindTime = GetWorld()->GetTimeSeconds() - RewindDuration;
			if (RewindDuration > 0.0f)
			{
				for (TActorIterator<AMyTPSCharacter> It(GetWorld());It;++It)
				{
					AMyTPSCharacter* CurrentCharacter = *It;
					if (CurrentCharacter != nullptr && CurrentCharacter != FirePawn && !CurrentCharacter->GetIsDead())
					{
						ULagCompensationComponent* CurrentCharLagCompensationComponent = CurrentCharacter->GetLagCompensationComponent();
						FLagCompensationFrame HistoricalFrame;
						if (CurrentCharLagCompensationComponent != nullptr && CurrentCharLagCompensationComponent->GetFrameAtTime(RewindTime,HistoricalFrame))
						{
							SavedCharacterTransforms.Push({CurrentCharacter,CurrentCharacter->GetActorLocation(),CurrentCharacter->GetActorRotation()});
							UCapsuleComponent* TargetCharCapsule = CurrentCharacter->GetCapsuleComponent() ;
							if (bDrawLagCompensationDebug &&  TargetCharCapsule)
							{
								DrawDebugCapsule(GetWorld(),CurrentCharacter->GetActorLocation(),
									TargetCharCapsule->GetScaledCapsuleHalfHeight(),
									TargetCharCapsule->GetScaledCapsuleRadius(),
									CurrentCharacter->GetActorRotation().Quaternion(),
									FColor::Blue,false,2.0f);
								DrawDebugCapsule(GetWorld(),HistoricalFrame.Location,
									TargetCharCapsule->GetScaledCapsuleHalfHeight(),
									TargetCharCapsule->GetScaledCapsuleRadius(),
									HistoricalFrame.Rotation.Quaternion(),
									FColor::Yellow,false,2.0f);
							}
							CurrentCharacter->SetActorLocationAndRotation(HistoricalFrame.Location,
								HistoricalFrame.Rotation,false,nullptr,
								ETeleportType::TeleportPhysics);
							
							UE_LOG(LogTemp,Display,TEXT("[Network] Ping:%.0fms,Rewind: %.3fs"),ShootPlayerState->GetPingInMilliseconds(),RewindDuration);
						}
					}
				}
			}
		}
	}
	FVector AimPoint = GetAimPoint(CameraLocation,CameraRotator);
	FHitResult ServerHit;
	const bool bServerHit = BulletTrace(AimPoint,ServerHit);
	bool bCharacter = bServerHit && Cast<ACharacter>(ServerHit.GetActor()) != nullptr;
	for (const auto& CharacterTransform : SavedCharacterTransforms)
	{
		CharacterTransform.Character->SetActorLocationAndRotation(CharacterTransform.Location,CharacterTransform.Rotation,false,nullptr,ETeleportType::TeleportPhysics);
	}
	if (bServerHit)
	{
		MulticastPlayFireEffect(bServerHit,ServerHit.ImpactNormal,ServerHit.Location,bCharacter);
	}
	else
	{
		MulticastPlayFireEffect(bServerHit,FVector::ZeroVector,FVector::ZeroVector,bCharacter);
	}
	FVector ServerHitPoint = ServerHit.TraceEnd;
	if (bServerHit)
	{
		ServerHitPoint = ServerHit.ImpactPoint;
	}
	UE_LOG(LogTemp,Display,TEXT("[Server] Hit: %d,Actor:%s,HitPoint: %s"),bServerHit,*GetNameSafe(ServerHit.GetActor()),*ServerHitPoint.ToString());
	if (bServerHit && DamageEffect != nullptr)
	{
		UAbilitySystemComponent* SourceASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner());
		UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(ServerHit.GetActor());
		if (SourceASC != nullptr && TargetASC != nullptr)
		{
			FGameplayEffectContextHandle EffectContext = SourceASC->MakeEffectContext();
			EffectContext.AddSourceObject(SourceASC);
			EffectContext.AddHitResult(ServerHit);
			const FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(DamageEffect,1.0f,EffectContext);
			if (SpecHandle.IsValid())
			{
				SpecHandle.Data->SetSetByCallerMagnitude(MyTPSGamePlayTags::SetByCaller_Damage,-WeaponDamage);
				SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(),TargetASC);
			}
		}
		
		
	}
}

// Called when the game starts or when spawned


