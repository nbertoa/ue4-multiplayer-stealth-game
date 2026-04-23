// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "StealthGameState.generated.h"

/**
 * @class AStealthGameState
 *
 * Custom game state responsible for propagating the mission completion event
 * from the server to all connected clients.
 *
 * Networking flow for mission completion:
 *
 *   1. A trigger condition occurs on the server (AIGuard sees the player, or
 *      the player reaches the extraction zone with the objective).
 *   2. AFPSGameMode::CompleteMission() is called server-side.
 *   3. CompleteMission() calls AStealthGameState::MulticastOnMissionCompleted().
 *   4. The NetMulticast RPC executes on the server AND all connected clients.
 *   5. Each client iterates its local player controllers, finds locally-controlled ones,
 *      and calls AStealthPlayerController::OnMissionCompleted() — a BlueprintImplementableEvent
 *      that shows the win/lose screen and disables player input.
 *
 * Why use GameState for this instead of a direct multicast from GameMode?
 *   AGameModeBase only exists on the server. A multicast RPC on the game mode would
 *   never reach clients because they have no game mode instance. AGameStateBase
 *   replicates to all clients, making it the correct home for server-to-all-clients
 *   communication that originates from gameplay logic.
 */
UCLASS()
class FPSGAME_API AStealthGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	/**
	 * Notifies all clients that the mission has ended.
	 * Executes on the server AND all clients (NetMulticast).
	 * Each client filters to locally-controlled player controllers only.
	 *
	 * @param InstigatorPawn    The pawn that triggered mission completion (player or null).
	 * @param bMissionCompleted True if the mission was completed successfully; false if failed.
	 */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastOnMissionCompleted(APawn* InstigatorPawn, bool bMissionCompleted);
};
