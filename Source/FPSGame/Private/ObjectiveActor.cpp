// Fill out your copyright notice in the Description page of Project Settings.

#include "ObjectiveActor.h"

#include "FPSCharacter.h"
#include "FPSGame.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

AObjectiveActor::AObjectiveActor()
{
	PrimaryActorTick.bCanEverTick = true;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RootComponent = Mesh;

	SphereCollision = CreateDefaultSubobject<USphereComponent>(TEXT("SphereCollision"));
	SphereCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SphereCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	SphereCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	SphereCollision->SetupAttachment(Mesh);

	// Must replicate so clients see the objective and its destruction when picked up.
	SetReplicates(true);
}

void AObjectiveActor::BeginPlay()
{
	Super::BeginPlay();
}

void AObjectiveActor::PlayEffects()
{
	if (IsValid(PickFX))
	{
		UGameplayStatics::SpawnEmitterAtLocation(this, PickFX, GetActorLocation());
	}
}

void AObjectiveActor::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	// Cosmetic effect runs on all machines immediately for responsive feedback.
	PlayEffects();

	// Authoritative pickup logic runs only on the server.
	// bIsCarryingObjective replication and actor destruction propagate to clients automatically.
	if (HasAuthority())
	{
		AFPSCharacter* Character = Cast<AFPSCharacter>(OtherActor);
		if (IsValid(Character))
		{
			Character->bIsCarryingObjective = true;
			Destroy();

			UE_LOG(LogStealthGame, Log,
			       TEXT("AObjectiveActor: Objective picked up by '%s'."), *Character->GetName());
		}
	}
}
