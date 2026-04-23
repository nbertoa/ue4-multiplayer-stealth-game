// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LaunchPad.generated.h"

class UBoxComponent;
class UParticleSystem;
class UStaticMeshComponent;

UCLASS()
class FPSGAME_API ALaunchPad : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ALaunchPad();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UBoxComponent* BoxCollision = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* Mesh = nullptr;

	UFUNCTION()
	void OnBoxOverlap(UPrimitiveComponent* OverlappedComponent, 
					  AActor* OtherActor, 
					  UPrimitiveComponent* OtherComp, 
					  int32 OtherBodyIndex, 
					  bool bFromSweep, 
					  const FHitResult& SweepResult);

	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	float LaunchStrengh = 1500.0f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	float LaunchPitchAngle =  35.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	UParticleSystem* ActivateLaunchPadEffect = nullptr;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
