// Fill out your copyright notice in the Description page of Project Settings.

#include "BlackHole.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
ABlackHole::ABlackHole()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RootComponent = Mesh;

    InnerSphereCollision = CreateDefaultSubobject<USphereComponent>(TEXT("InnerSphereCollision"));
    InnerSphereCollision->SetSphereRadius(100);
    InnerSphereCollision->SetupAttachment(Mesh);
    InnerSphereCollision->OnComponentBeginOverlap.AddDynamic(this,
                                                             &ABlackHole::OnInnerSphereBeginOverlap);

    OuterSphereCollision = CreateDefaultSubobject<USphereComponent>(TEXT("OuterSphereCollision"));
    OuterSphereCollision->SetSphereRadius(3000);
    OuterSphereCollision->SetupAttachment(Mesh);
}

// Called when the game starts or when spawned
void ABlackHole::BeginPlay()
{
	Super::BeginPlay();
	
}

void ABlackHole::OnInnerSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, 
                                           AActor* OtherActor, 
                                           UPrimitiveComponent* OtherComp, 
                                           int32 OtherBodyIndex, 
                                           bool bFromSweep, 
                                           const FHitResult& SweepResult) {
    if (OtherActor != nullptr) {
        OtherActor->Destroy();
    }
}

// Called every frame
void ABlackHole::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

    TArray<UPrimitiveComponent*> overlappingComponents;
    OuterSphereCollision->GetOverlappingComponents(overlappingComponents);

    const float outerSphereRadius = OuterSphereCollision->GetScaledSphereRadius();
    const float forceStrenght = -2000;

    for (UPrimitiveComponent* component : overlappingComponents) {
        if (component != nullptr && component->IsSimulatingPhysics()) {
            component->AddRadialForce(GetActorLocation(),
                                      outerSphereRadius,
                                      forceStrenght,
                                      ERadialImpulseFalloff::RIF_Constant,
                                      true);
        }
    }

}

