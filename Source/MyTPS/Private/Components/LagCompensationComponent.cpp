// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/LagCompensationComponent.h"



// Sets default values for this component's properties
ULagCompensationComponent::ULagCompensationComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}

bool ULagCompensationComponent::GetFrameAtTime(double TargetTime, FLagCompensationFrame& OutFrame)
{
	if (FramesHistory.IsEmpty())
	{
		return false;
	}
	
	if (FramesHistory.Last().Time <= TargetTime)
	{
		OutFrame = FramesHistory.Last();
		return true;
	}
	if (FramesHistory.First().Time >= TargetTime)
	{
		OutFrame = FramesHistory.First();
		return true;
	}
	for (int i = FramesHistory.Num() - 2; i >= 0; i--)
	{
		if (FramesHistory[i].Time <= TargetTime)
		{
			FLagCompensationFrame Older = FramesHistory[i];
			FLagCompensationFrame Newer = FramesHistory[i + 1];
			double TimeInterval =  Newer.Time - Older.Time;
			if (TimeInterval <= KINDA_SMALL_NUMBER)
			{
				OutFrame = Older;
				return true;
			}
			else
			{
				double Alpha = FMath::Clamp((TargetTime - Older.Time) / TimeInterval,0.0,1.0);
				OutFrame.Time = TargetTime;
				OutFrame.Location =  FMath::Lerp(Older.Location,Newer.Location,Alpha);
				OutFrame.Rotation = FQuat::Slerp(Older.Rotation.Quaternion(),Newer.Rotation.Quaternion(),Alpha).Rotator();
			}
			break;
		}
	}
	return true;
	
}


// Called when the game starts
void ULagCompensationComponent::BeginPlay()
{
	Super::BeginPlay();
	AActor* Owner = GetOwner();
	if (Owner == nullptr || !Owner->HasAuthority())
	{
		SetComponentTickEnabled(false);
	}
	// ...
	
}


// Called every frame
void ULagCompensationComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                              FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	AActor* Owner = GetOwner();
	if (Owner != nullptr && GetWorld() != nullptr && Owner->HasAuthority())
	{
		const double now = GetWorld()->GetTimeSeconds();
		FLagCompensationFrame Frame;
		Frame.Time = now;
		Frame.Location = Owner->GetActorLocation();
		Frame.Rotation = Owner->GetActorRotation();
		FramesHistory.PushLast(Frame);
		while (!FramesHistory.IsEmpty() && now - FramesHistory.First().Time > MaxRecordTime)
		{
			FramesHistory.PopFirst();
		}
	}
	// ...
}

