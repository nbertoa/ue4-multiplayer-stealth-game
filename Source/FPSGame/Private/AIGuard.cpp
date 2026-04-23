// Fill out your copyright notice in the Description page of Project Settings.

#include "AIGuard.h"

#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "FPSGame.h"
#include "FPSGameMode.h"
#include "Net/UnrealNetwork.h"
#include "Perception/PawnSensingComponent.h"

AAIGuard::AAIGuard()
{
	PrimaryActorTick.bCanEverTick = true;

	PawnSensing = CreateDefaultSubobject<UPawnSensingComponent>(TEXT("PawnSensing"));
	PawnSensing->OnSeePawn.AddDynamic(this,  &AAIGuard::OnSeePawn);
	PawnSensing->OnHearNoise.AddDynamic(this, &AAIGuard::OnHearNoise);
}

void AAIGuard::BeginPlay()
{
	Super::BeginPlay();

	InitialRotation = GetActorRotation();

	if (bCanPatrol)
	{
		MoveToNextPatrolPoint();
	}
}

void AAIGuard::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// Replicate AIState to all clients with a RepNotify so they fire the BP event locally.
	DOREPLIFETIME(AAIGuard, AIState);
}

// ─── Sensing ──────────────────────────────────────────────────────────────────

void AAIGuard::OnSeePawn(APawn* Pawn)
{
	if (!IsValid(Pawn))
	{
		return;
	}

	UE_LOG(LogStealthGame, Log,
	       TEXT("AAIGuard [%s]: Saw pawn '%s' — triggering mission failure."),
	       *GetName(), *Pawn->GetName());

	// Notify the game mode server-side — GetAuthGameMode() is only valid on the server,
	// which is correct since AI sensing runs server-only.
	AFPSGameMode* GameMode = Cast<AFPSGameMode>(GetWorld()->GetAuthGameMode());
	if (IsValid(GameMode))
	{
		GameMode->CompleteMission(Pawn, /*missionSucceeded=*/false);
	}

	SetAIState(EAIState::Alerted);

	AController* Controller = GetController();
	if (IsValid(Controller))
	{
		Controller->StopMovement();
	}
}

void AAIGuard::OnHearNoise(APawn* InstigatorPawn,
                            const FVector& Location,
                            float Volume)
{
	// Once alerted by sight, hearing cannot downgrade the state.
	if (AIState == EAIState::Alerted)
	{
		return;
	}

	// Rotate the guard's yaw toward the noise source — pitch and roll stay zeroed
	// to keep the character upright on the ground.
	FVector Direction = (Location - GetActorLocation()).GetSafeNormal();
	FRotator LookAtRotator = FRotationMatrix::MakeFromX(Direction).Rotator();
	LookAtRotator.Pitch = 0.0f;
	LookAtRotator.Roll  = 0.0f;
	SetActorRotation(LookAtRotator);

	// Reset the timer on each new noise event — the guard stays suspicious as long
	// as noises keep occurring within the 3-second window.
	GetWorldTimerManager().ClearTimer(ResetRotationTimer);
	GetWorldTimerManager().SetTimer(ResetRotationTimer, this, &AAIGuard::ResetRotation, 3.0f);

	SetAIState(EAIState::Suspicious);

	AController* Controller = GetController();
	if (IsValid(Controller))
	{
		Controller->StopMovement();
	}

	UE_LOG(LogStealthGame, Log,
	       TEXT("AAIGuard [%s]: Heard noise at %s — transitioning to Suspicious."),
	       *GetName(), *Location.ToString());
}

void AAIGuard::ResetRotation()
{
	// Guard may have been alerted while the reset timer was running.
	if (AIState == EAIState::Alerted)
	{
		return;
	}

	SetActorRotation(InitialRotation);
	SetAIState(EAIState::Idle);

	if (bCanPatrol)
	{
		MoveToNextPatrolPoint();
	}
}

// ─── State ────────────────────────────────────────────────────────────────────

void AAIGuard::SetAIState(const EAIState NewState)
{
	if (AIState == NewState)
	{
		return;
	}

	AIState = NewState;

	// RepNotify (OnRep_AIState) only fires automatically on clients, not on the server
	// that set the value. Call it manually here so the server's Blueprint event fires too.
	OnRep_AIState();
}

void AAIGuard::OnRep_AIState()
{
	OnAIStateChanged(AIState);
}

// ─── Patrol ───────────────────────────────────────────────────────────────────

void AAIGuard::MoveToNextPatrolPoint()
{
	if (!IsValid(FirstPatrolPoint) || !IsValid(LastPatrolPoint))
	{
		UE_LOG(LogStealthGame, Warning,
		       TEXT("AAIGuard [%s]: Patrol is enabled but patrol points are not set."), *GetName());
		return;
	}

	// Alternate between the two waypoints.
	if (!IsValid(CurrentPatrolPoint) || CurrentPatrolPoint == LastPatrolPoint)
	{
		CurrentPatrolPoint = FirstPatrolPoint;
	}
	else
	{
		CurrentPatrolPoint = LastPatrolPoint;
	}

	UAIBlueprintHelperLibrary::SimpleMoveToActor(GetController(), CurrentPatrolPoint);
}

void AAIGuard::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Check proximity to the current patrol waypoint and advance when close enough.
	// 50 cm threshold avoids the guard oscillating around a point it can't reach exactly.
	if (IsValid(CurrentPatrolPoint))
	{
		const float Distance = FVector::Dist(CurrentPatrolPoint->GetActorLocation(), GetActorLocation());
		if (Distance < 50.0f)
		{
			MoveToNextPatrolPoint();
		}
	}
}
