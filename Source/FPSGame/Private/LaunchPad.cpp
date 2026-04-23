// Fill out your copyright notice in the Description page of Project Settings.


#include "LaunchPad.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"

// Sets default values
ALaunchPad::ALaunchPad()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	BoxCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxCollision"));
	BoxCollision->SetBoxExtent(FVector(75.0f, 75.0f, 50.0f));
	BoxCollision->OnComponentBeginOverlap.AddDynamic(this,
													 &ALaunchPad::OnBoxOverlap);
	RootComponent = BoxCollision;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);

}

// Called when the game starts or when spawned
void ALaunchPad::BeginPlay()
{
	Super::BeginPlay();
	
}

void ALaunchPad::OnBoxOverlap(UPrimitiveComponent* OverlappedComponent, 
							  AActor* OtherActor, 
							  UPrimitiveComponent* OtherComp, 
							  int32 OtherBodyIndex, 
							  bool bFromSweep, 
							  const FHitResult& SweepResult) {
    FRotator launchDirection = GetActorRotation();
    launchDirection.Pitch = LaunchPitchAngle;
    FVector launchVelocity = launchDirection.Vector() * LaunchStrengh;

	ACharacter* character = Cast<ACharacter>(OtherActor);
	if (character != nullptr) {
        character->LaunchCharacter(launchVelocity,
                                   true,
                                   true);

		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(),
												 ActivateLaunchPadEffect,
												 GetActorLocation());
	} else if (OtherComp != nullptr && OtherComp->IsSimulatingPhysics()) {
		OtherComp->AddImpulse(launchVelocity,
							  NAME_None,
							  true);
        UGameplayStatics::SpawnEmitterAtLocation(GetWorld(),
                                                 ActivateLaunchPadEffect,
                                                 GetActorLocation());
	}
}

// Called every frame
void ALaunchPad::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

