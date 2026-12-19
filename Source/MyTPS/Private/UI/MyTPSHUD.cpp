// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/MyTPSHUD.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystem/MyTPSAttributeSet.h"
#include "Characters/MyTPSCharacter.h"
#include "Engine/Canvas.h"
#include "Weapons/MyTPSWeapon.h"

void AMyTPSHUD::DrawHUD()
{
	Super::DrawHUD();
	
	if (Canvas == nullptr)
	{
		return;
	}
	APawn* OwningPawn = GetOwningPawn();
	AMyTPSCharacter* CurrentCharacter = Cast<AMyTPSCharacter>(OwningPawn);
	const float CenterX = Canvas->SizeX * 0.5f;
	const float CenterY = Canvas->SizeY * 0.5f;
	if (CurrentCharacter == nullptr)
	{
		return;
	}
	if (UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(CurrentCharacter))
	{
		const float CurrentHealth = ASC->GetNumericAttribute(UMyTPSAttributeSet::GethealthAttribute());
		const float MaxHealth = ASC->GetNumericAttribute(UMyTPSAttributeSet::GetMaxHealthAttribute());
		const float HealthPercent = (MaxHealth > 0.0f) ? FMath::Clamp(CurrentHealth / MaxHealth, 0.0f, 1.0f) : 0.0f;

		const float BarWidth = 200.0f;
		const float BarHeight = 20.0f;
		const float BarX = 40.0f;
		const float BarY = Canvas->SizeY - 60.0f;

		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.5f), BarX, BarY, BarWidth, BarHeight);
		DrawRect(FLinearColor::Green, BarX, BarY, BarWidth * HealthPercent, BarHeight);

		const FString HealthText = FString::Printf(TEXT("HP: %.0f / %.0f"), CurrentHealth, MaxHealth);
		DrawText(HealthText, FLinearColor::White, BarX, BarY - 24.0f, nullptr, 1.5f);
	}
	if (AMyTPSWeapon* HudWeapon = CurrentCharacter->GetCurrentWeapon())
	{
		if (HudWeapon->GetIsReloading())
		{
			DrawText(TEXT("Reloading..."),FLinearColor::Yellow,Canvas->SizeX-180.0f,Canvas->SizeY-60.f,nullptr,1.5f);
		}
		else
		{
			const FString AmmoText = FString::Printf(TEXT("%d/%d"),HudWeapon->GetCurrentAmmo(),HudWeapon->GetCurrentReservedAmmo());
			const FLinearColor AmmoColor = HudWeapon->HasAmmo()? FLinearColor::White: FLinearColor::Red;
			DrawText(AmmoText,AmmoColor,Canvas->SizeX-180.0f,Canvas->SizeY-60.f,nullptr,1.5f);
		}

	}
	if (!CurrentCharacter->GetIsAiming())
	{
		return;
	}
	
	DrawLine(CenterX-6.0f,CenterY,CenterX + 6.0f, CenterY,FLinearColor::Yellow,2.0f);
	DrawLine(CenterX,CenterY - 6.0f,CenterX, CenterY + 6.0f,FLinearColor::Yellow,2.0f);
	AMyTPSWeapon* CurrentWeapon = CurrentCharacter->GetCurrentWeapon();
	APlayerController* OwningPC = GetOwningPlayerController();
	if (CurrentWeapon == nullptr || OwningPC == nullptr)
	{
		return;
	}

	FVector CameraLocation;
	FRotator CameraRotator;
	OwningPC->GetPlayerViewPoint(CameraLocation, CameraRotator);

	const FVector AimPoint = CurrentWeapon->GetAimPoint(CameraLocation, CameraRotator);
	FHitResult BulletHit;
	const bool bBulletHit = CurrentWeapon->BulletTrace(AimPoint, BulletHit);

	if (bBulletHit && FVector::Dist(BulletHit.ImpactPoint, AimPoint) > 10.0f)
	{
		const FVector ScreenPos = Project(BulletHit.ImpactPoint);
		if (ScreenPos.Z > 0.0f)
		{
			DrawLine(ScreenPos.X - 6.0f, ScreenPos.Y - 6.0f, ScreenPos.X + 6.0f, ScreenPos.Y + 6.0f, FLinearColor::Red, 2.0f);
			DrawLine(ScreenPos.X - 6.0f, ScreenPos.Y + 6.0f, ScreenPos.X + 6.0f, ScreenPos.Y - 6.0f, FLinearColor::Red, 2.0f);
		}
	}
}
