// Fill out your copyright notice in the Description page of Project Settings.

#include "StealthGameState.h"

#include "FPSGame.h"
#include "StealthPlayerController.h"

void AStealthGameState::MulticastOnMissionCompleted_Implementation(APawn* InstigatorPawn,
                                                                    bool bMissionCompleted)
{
	// This RPC runs on every machine (server + all clients).
	// Only locally-controlled controllers should show the UI and disable input —
	// non-local controllers on this machine represent remote players and should not be touched.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AStealthPlayerController* PlayerController = Cast<AStealthPlayerController>(It->Get());
		if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
		{
			continue;
		}

		// Fire the Blueprint event that shows the mission result screen.
		PlayerController->OnMissionCompleted(InstigatorPawn, bMissionCompleted);

		// Disable further input so the player can't keep moving after the mission ends.
		APawn* ControlledPawn = PlayerController->GetPawn();
		if (IsValid(ControlledPawn))
		{
			ControlledPawn->DisableInput(PlayerController);
		}

		UE_LOG(LogStealthGame, Log,
		       TEXT("AStealthGameState: Mission completed on local controller '%s' — success: %s."),
		       *PlayerController->GetName(),
		       bMissionCompleted ? TEXT("true") : TEXT("false"));
	}
}
