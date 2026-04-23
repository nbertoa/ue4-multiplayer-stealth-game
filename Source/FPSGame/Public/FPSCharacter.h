// Copyright 1998-2017 Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FPSCharacter.generated.h"

class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class AFPSProjectile;
class USoundBase;
class UAnimSequence;
class UPawnNoiseEmitterComponent;

/**
 * @class AFPSCharacter
 *
 * The player character for the multiplayer stealth game.
 *
 * Networking architecture:
 *   - Fire() runs on the local client for immediate audio/animation feedback.
 *   - ServerFire() is an RPC (Server, Reliable, WithValidation) that runs on the server
 *     to spawn the projectile authoritatively. The projectile has SetReplicates(true)
 *     so the server spawns it and it replicates to all clients automatically.
 *   - bIsCarryingObjective is a replicated bool (DOREPLIFETIME) so all clients
 *     know when the objective has been picked up — needed for ExtractionZone to
 *     correctly evaluate the mission completion condition on the server.
 *
 * Remote view pitch:
 *   UE4 compresses the camera pitch of remote pawns into a uint8 (RemoteViewPitch).
 *   For a first-person game the camera pitch matters visually, so Tick() decompresses
 *   it on non-locally-controlled instances to keep the camera representation accurate
 *   for other clients viewing this character.
 */
UCLASS()
class AFPSCharacter : public ACharacter
{
	GENERATED_BODY()

protected:
	/** First-person arms mesh — visible only to the owning client. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<USkeletalMeshComponent> Mesh1PComponent;

	/** Gun mesh attached to the arms mesh. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<USkeletalMeshComponent> GunMeshComponent;

	/** First-person camera. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> CameraComponent;

	/**
	 * Emits noise events when the player fires, picked up by AAIGuard's UPawnSensingComponent.
	 * Required for the AI hearing system to function correctly.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UPawnNoiseEmitterComponent> PawnNoiseEmitter;

public:
	AFPSCharacter();

	/** Projectile class to spawn on ServerFire. Must be set in Blueprint defaults. */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile")
	TSubclassOf<AFPSProjectile> ProjectileClass;

	/** Sound played locally on the firing client when Fire() is called. */
	UPROPERTY(EditDefaultsOnly, Category = "Gameplay")
	TObjectPtr<USoundBase> FireSound;

	/** Animation played locally on the firing client when Fire() is called. */
	UPROPERTY(EditDefaultsOnly, Category = "Gameplay")
	TObjectPtr<UAnimSequence> FireAnimation;

	/**
	 * True when this character is carrying the objective (suitcase).
	 * Replicated to all clients so ExtractionZone can check it server-side,
	 * and so any client-side HUD or UI can reflect the carrying state.
	 */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Gameplay")
	bool bIsCarryingObjective{ false };

protected:
	/**
	 * Plays local fire feedback (sound + animation) then calls ServerFire().
	 * Runs on the owning client only — never on the server directly.
	 */
	void Fire();

	/**
	 * Server-authoritative fire RPC. Spawns the projectile on the server;
	 * replication propagates it to all clients.
	 * WithValidation: ServerFire_Validate() must return true for the RPC to execute.
	 */
	UFUNCTION(Server, Reliable, WithValidation)
	void ServerFire();

	void MoveForward(float Val);
	void MoveRight(float Val);

	// ~ APawn interface
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;
	// ~ End APawn interface

	// ~ AActor interface
	virtual void Tick(float DeltaSeconds) override;
	// ~ End AActor interface

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:
	TObjectPtr<USkeletalMeshComponent> GetMesh1P() const { return Mesh1PComponent; }
	TObjectPtr<UCameraComponent> GetFirstPersonCameraComponent() const { return CameraComponent; }
};
