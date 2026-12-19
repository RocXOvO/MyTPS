// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Containers/Deque.h"
#include "LagCompensationComponent.generated.h"

struct FLagCompensationFrame
{
	double Time = 0.0;
	FVector Location = FVector::ZeroVector;
	FRotator Rotation = FRotator::ZeroRotator;
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class MYTPS_API ULagCompensationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	ULagCompensationComponent();
	bool GetFrameAtTime(double TargetTime,FLagCompensationFrame& OutFrame); 

protected:
	UPROPERTY(EditDefaultsOnly,Category= "LagCompensation")
	float MaxRecordTime = 1.0f;
	TDeque<FLagCompensationFrame> FramesHistory;
	// Called when the game starts
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;
};
