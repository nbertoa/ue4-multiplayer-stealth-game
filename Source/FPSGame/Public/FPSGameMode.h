// Copyright 1998-2017 Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FPSGameMode.generated.h"

class APawn;

/**
 * @class AFPSGameMode
 *
 * Server-only game mode that coordinates mission completion.
 *
 * When CompleteMission() is called (by AAIGuard on sight, or AExtractionZone on successful extraction):
 *   1. All player controllers switch their view target to the spectating viewpoint actor.
 *   2. AStealthGameState::MulticastOnMissionCompleted() broadcasts the result to all clients.
 *   3. OnMissionCompleted() BlueprintImplementableEvent fires for any server-side Blueprint logic.
 *
 * The spectating viewpoint is found at runtime by class search (GetAllActorsOfClass)
 * rather than stored as a direct reference, so level designers can place or replace
 * the viewpoint actor without touching the game mode Blueprint.
 */
UCLASS()
class AFPSGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AFPSGameMode();

	/**
	 * Called when the mission ends — either successfully (player extracted with objective)
	 * or unsuccessfully (AI guard saw the player).
	 * Only valid to call on the server (game mode is server-only).
	 *
	 * @param InstigatorPawn    The pawn that triggered mission completion.
	 * @param bMissionSucceeded True if the player won; false if the guard caught them.
	 */
	void CompleteMission(APawn* InstigatorPawn, bool bMissionSucceeded);

	/**
	 * Finds and returns the first actor of SpectatingViewpointClass in the world.
	 * Returns nullptr if the class is not set or no actor is found.
	 */
	AActor* GetSpectatingViewpointActor() const;

	/**
	 * BlueprintImplementableEvent for any server-side Blueprint response to mission completion
	 * (e.g. stopping music, triggering server-side effects).
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "GameMode")
	void OnMissionCompleted(APawn* InstigatorPawn, bool bMissionSucceeded);

protected:
	/**
	 * The actor class used as the spectating viewpoint after mission completion.
	 * Searched at runtime via GetAllActorsOfClass() — place one instance in the level.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Spectating")
	TSubclassOf<AActor> SpectatingViewpointClass;
};
