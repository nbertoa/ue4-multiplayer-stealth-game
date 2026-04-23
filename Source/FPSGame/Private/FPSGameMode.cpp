// Copyright 1998-2017 Epic Games, Inc. All Rights Reserved.

#include "FPSGameMode.h"

#include "FPSCharacter.h"
#include "FPSGame.h"
#include "FPSHUD.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "StealthGameState.h"
#include "UObject/ConstructorHelpers.h"

AFPSGameMode::AFPSGameMode()
{
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnClassFinder(TEXT("/Game/Blueprints/BP_Player"));
	DefaultPawnClass = PlayerPawnClassFinder.Class;

	HUDClass       = AFPSHUD::StaticClass();
	GameStateClass = AStealthGameState::StaticClass();
}

void AFPSGameMode::CompleteMission(APawn* InstigatorPawn, const bool bMissionSucceeded)
{
	// Switch all player controllers to the spectating viewpoint so the end-of-mission
	// screen has a cinematic camera rather than the player's first-person view.
	AActor* SpectatingViewpoint = GetSpectatingViewpointActor();
	if (IsValid(SpectatingViewpoint))
	{
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PlayerController = It->Get();
			if (IsValid(PlayerController))
			{
				PlayerController->SetViewTargetWithBlend(SpectatingViewpoint,
				                                         1.0f,
				                                         EViewTargetBlendFunction::VTBlend_Cubic);
			}
		}
	}
	else
	{
		UE_LOG(LogStealthGame, Warning,
		       TEXT("AFPSGameMode::CompleteMission — no SpectatingViewpointClass actor found in level."));
	}

	// Broadcast the result to all clients via the game state multicast RPC.
	AStealthGameState* GameState = GetGameState<AStealthGameState>();
	if (IsValid(GameState))
	{
		GameState->MulticastOnMissionCompleted(InstigatorPawn, bMissionSucceeded);
	}

	// Fire the server-side Blueprint event for any additional server logic.
	OnMissionCompleted(InstigatorPawn, bMissionSucceeded);

	UE_LOG(LogStealthGame, Log,
	       TEXT("AFPSGameMode::CompleteMission — instigator: %s, success: %s."),
	       IsValid(InstigatorPawn) ? *InstigatorPawn->GetName() : TEXT("null"),
	       bMissionSucceeded ? TEXT("true") : TEXT("false"));
}

AActor* AFPSGameMode::GetSpectatingViewpointActor() const
{
	if (!IsValid(SpectatingViewpointClass))
	{
		return nullptr;
	}

	TArray<AActor*> Actors;
	UGameplayStatics::GetAllActorsOfClass(this, SpectatingViewpointClass, Actors);

	return Actors.Num() > 0 ? Actors[0] : nullptr;
}
