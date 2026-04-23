// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AIGuard.generated.h"

class UPawnSensingComponent;

/**
 * @enum EAIState
 *
 * The three behavioral states of the AI guard.
 * Replicated via ReplicatedUsing=OnRep_AIState so the Blueprint event
 * OnAIStateChanged() fires on all clients when the server changes state.
 */
UENUM(BlueprintType)
enum class EAIState : uint8
{
	Idle,       // Guard is at rest or patrolling — no player detected.
	Suspicious, // Guard heard a noise and is rotating toward the source.
	Alerted     // Guard saw the player — mission failed.
};

/**
 * @class AAIGuard
 *
 * An AI guard character that patrols between two waypoints and reacts to
 * player sight and sound using UPawnSensingComponent.
 *
 * Networking:
 *   AAIGuard runs entirely on the server (AI controllers are server-only).
 *   AIState is replicated via DOREPLIFETIME with a RepNotify (OnRep_AIState)
 *   so the Blueprint animation/material response fires correctly on all clients
 *   without the server needing to call RPCs for each state transition.
 *
 * Patrol:
 *   If bCanPatrol is true, the guard moves between FirstPatrolPoint and LastPatrolPoint
 *   using UAIBlueprintHelperLibrary::SimpleMoveToActor(). On reaching each point
 *   it switches to the other. Tick() checks proximity (< 50 cm) to trigger the swap.
 *
 * Sight:
 *   OnSeePawn() sets state to Alerted and calls AFPSGameMode::CompleteMission()
 *   with missionSucceeded=false. The guard stops moving.
 *
 * Hearing:
 *   OnHearNoise() sets state to Suspicious, rotates toward the noise source,
 *   and starts a 3-second timer. On timer expiry ResetRotation() returns the guard
 *   to Idle and resumes patrol (if configured).
 */
UCLASS()
class FPSGAME_API AAIGuard : public ACharacter
{
	GENERATED_BODY()

public:
	AAIGuard();

	// ~ AActor interface
	virtual void Tick(float DeltaTime) override;
	// ~ End AActor interface

protected:
	// ~ AActor interface
	virtual void BeginPlay() override;
	// ~ End AActor interface

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Detects pawns in the guard's sight cone and hearing range. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPawnSensingComponent> PawnSensing;

	/** Called by PawnSensing when a pawn enters the sight cone. Triggers mission failure. */
	UFUNCTION()
	void OnSeePawn(APawn* Pawn);

	/**
	 * Called by PawnSensing when a noise is heard within range.
	 * Rotates the guard toward the noise and starts the reset timer.
	 */
	UFUNCTION()
	void OnHearNoise(APawn* InstigatorPawn, const FVector& Location, float Volume);

	/**
	 * Timer callback: resets rotation to InitialRotation and transitions back to Idle.
	 * Only fires if the guard has not been Alerted in the meantime.
	 */
	void ResetRotation();

	/**
	 * Updates AIState on the server and calls OnRep_AIState() locally
	 * (RepNotify callbacks only fire on clients, not on the server that sets the value).
	 *
	 * @param NewState  The state to transition to. No-ops if already in that state.
	 */
	void SetAIState(EAIState NewState);

	/**
	 * RepNotify callback — fires on clients when AIState replicates.
	 * Also called manually on the server by SetAIState() to keep parity.
	 * Dispatches to the Blueprint event OnAIStateChanged().
	 */
	UFUNCTION()
	void OnRep_AIState();

	/**
	 * Blueprint event fired on all machines when the AI state changes.
	 * Used to update guard material color or play animations per state.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "AI")
	void OnAIStateChanged(EAIState NewState);

	/** Advances CurrentPatrolPoint to the other waypoint and issues a move order. */
	void MoveToNextPatrolPoint();

	/** Timer handle for the suspicious-to-idle rotation reset. */
	FTimerHandle ResetRotationTimer;

	/** World rotation captured in BeginPlay — the guard returns to this when resetting. */
	FRotator InitialRotation;

	/**
	 * Current behavioral state. Replicated with RepNotify so all clients receive
	 * the OnAIStateChanged Blueprint event without additional RPCs.
	 */
	UPROPERTY(ReplicatedUsing = OnRep_AIState)
	EAIState AIState{ EAIState::Idle };

	/** If true, the guard patrols between FirstPatrolPoint and LastPatrolPoint. */
	UPROPERTY(EditInstanceOnly, Category = "AI")
	bool bCanPatrol{ false };

	/** First waypoint. EditCondition hides it in Details when bCanPatrol is false. */
	UPROPERTY(EditInstanceOnly, Category = "AI", meta = (EditCondition = "bCanPatrol"))
	TObjectPtr<AActor> FirstPatrolPoint;

	/** Last waypoint. The guard alternates between First and Last. */
	UPROPERTY(EditInstanceOnly, Category = "AI", meta = (EditCondition = "bCanPatrol"))
	TObjectPtr<AActor> LastPatrolPoint;

	/** The waypoint currently being approached. Null until BeginPlay initiates patrol. */
	TObjectPtr<AActor> CurrentPatrolPoint;
};
