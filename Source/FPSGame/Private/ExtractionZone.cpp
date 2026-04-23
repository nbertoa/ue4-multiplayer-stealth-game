// Fill out your copyright notice in the Description page of Project Settings.


#include "ExtractionZone.h"

#include "Components/BoxComponent.h"
#include "Components/DecalComponent.h"
#include "FPSCharacter.h"
#include "FPSGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

// Sets default values
AExtractionZone::AExtractionZone()
{
	BoxCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxCollision"));
	BoxCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BoxCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	BoxCollision->SetCollisionResponseToChannel(ECC_Pawn,
												ECollisionResponse::ECR_Overlap);
	BoxCollision->SetBoxExtent(FVector(200.0f));
	BoxCollision->OnComponentBeginOverlap.AddDynamic(this,
													 &AExtractionZone::HandleOverlap);
	RootComponent = BoxCollision;

	Decal = CreateDefaultSubobject<UDecalComponent>(TEXT("Decal"));
	Decal->DecalSize = FVector(200.0f);
	Decal->SetupAttachment(RootComponent);

	ObjectiveMissingSound = CreateDefaultSubobject<USoundBase>(TEXT("ObjectiveMissingSound"));

}

void AExtractionZone::HandleOverlap(UPrimitiveComponent* OverlappedComponent, 
									AActor* OtherActor, 
									UPrimitiveComponent* OtherComp, 
									int32 OtherBodyIndex, 
									bool bFromSweep, 
									const FHitResult& SweepResult) {
	AFPSCharacter* character = Cast<AFPSCharacter>(OtherActor);
	if (character == nullptr) {
		return;
	}

	if (character->bIsCarryingObjective == false) {
		UGameplayStatics::PlaySound2D(this,
									  ObjectiveMissingSound);
	} else {
        AFPSGameMode* gameMode = Cast<AFPSGameMode>(GetWorld()->GetAuthGameMode());
        if (gameMode != nullptr) {
            gameMode->CompleteMission(character,
									  true);
        }
	}
}

