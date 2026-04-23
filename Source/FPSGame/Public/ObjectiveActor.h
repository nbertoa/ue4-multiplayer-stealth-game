// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ObjectiveActor.generated.h"

class UParticleSystem;
class USphereComponent;
class UStaticMeshComponent;

/**
 * @class AObjectiveActor
 *
 * The collectible objective (suitcase) that the player must carry to the extraction zone.
 *
 * Networking:
 *   SetReplicates(true) ensures the actor exists on all clients. The actual pickup logic
 *   (setting bIsCarryingObjective and destroying self) runs only on the server
 *   (HasAuthority() guard in NotifyActorBeginOverlap). This is correct because:
 *     - bIsCarryingObjective is a replicated property on AFPSCharacter, so the server
 *       setting it propagates to all clients automatically.
 *     - Destroying the actor on the server replicates the destruction to all clients.
 *
 *   The particle effect (PlayEffects) runs on all machines immediately on overlap
 *   for responsive visual feedback, before the server has confirmed the pickup.
 *   This is an intentional trade-off: visual responsiveness over strict server authority
 *   for a cosmetic effect.
 */
UCLASS()
class FPSGAME_API AObjectiveActor : public AActor
{
	GENERATED_BODY()

public:
	AObjectiveActor();

protected:
	// ~ AActor interface
	virtual void BeginPlay() override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	// ~ End AActor interface

	/** Visual mesh. Collision disabled — SphereCollision handles overlap detection. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/**
	 * QueryOnly sphere around the mesh. Responds only to Pawns (ECC_Pawn/ECR_Overlap).
	 * Sized to be slightly larger than the mesh for forgiving pickup detection.
	 */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> SphereCollision;

	/** Particle effect spawned on all machines when the objective is picked up. */
	UPROPERTY(EditDefaultsOnly, Category = "Effects")
	TObjectPtr<UParticleSystem> PickFX;

	/** Spawns PickFX at the actor's current location. Runs on all machines. */
	void PlayEffects();
};
