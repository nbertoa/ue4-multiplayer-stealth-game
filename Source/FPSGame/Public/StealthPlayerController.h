// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "StealthPlayerController.generated.h"

/**
 * @class AStealthPlayerController
 *
 * Custom player controller for the stealth game.
 *
 * Its sole responsibility is to receive the mission completion event from
 * AStealthGameState::MulticastOnMissionCompleted() and display the appropriate
 * UI via the BlueprintImplementableEvent OnMissionCompleted().
 *
 * This class intentionally contains no C++ logic — it exists to:
 *   1. Give Blueprint a place to implement the win/lose screen.
 *   2. Provide a typed cast target in AStealthGameState so we can call
 *      OnMissionCompleted() only on controllers of this specific type.
 */
UCLASS()
class FPSGAME_API AStealthPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/**
	 * Called by AStealthGameState::MulticastOnMissionCompleted() on locally-controlled
	 * instances only. Implemented in Blueprint to show the win/lose screen UI.
	 *
	 * @param InstigatorPawn    The pawn that triggered mission completion.
	 * @param bMissionCompleted True for mission success; false for mission failure.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "PlayerController")
	void OnMissionCompleted(APawn* InstigatorPawn, bool bMissionCompleted);
};
