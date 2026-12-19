// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MyTPSHUD.generated.h"

/**
 * 
 */
UCLASS()
class MYTPS_API AMyTPSHUD : public AHUD
{
	GENERATED_BODY()
	public:
	virtual void DrawHUD() override;
};
