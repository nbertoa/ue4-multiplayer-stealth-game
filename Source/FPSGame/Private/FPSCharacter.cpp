// Copyright 1998-2017 Epic Games, Inc. All Rights Reserved.

#include "FPSCharacter.h"

#include "FPSGame.h"
#include "FPSProjectile.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PawnNoiseEmitterComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

AFPSCharacter::AFPSCharacter()
{
	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	CameraComponent->SetupAttachment(GetCapsuleComponent());
	CameraComponent->SetRelativeLocation(FVector(0, 0, BaseEyeHeight));
	CameraComponent->bUsePawnControlRotation = true;

	Mesh1PComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CharacterMesh"));
	Mesh1PComponent->SetupAttachment(CameraComponent);
	Mesh1PComponent->CastShadow = false;
	Mesh1PComponent->SetRelativeRotation(FRotator(2.0f, -15.0f, 5.0f));
	Mesh1PComponent->SetRelativeLocation(FVector(0, 0, -160.0f));
	Mesh1PComponent->SetOnlyOwnerSee(false);

	GunMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FP_Gun"));
	GunMeshComponent->CastShadow = false;
	GunMeshComponent->SetupAttachment(Mesh1PComponent, "GripPoint");
	GunMeshComponent->SetOnlyOwnerSee(false);

	// UPawnNoiseEmitterComponent is required for the AI's UPawnSensingComponent
	// to receive MakeNoise() events when the projectile hits something.
	PawnNoiseEmitter = CreateDefaultSubobject<UPawnNoiseEmitterComponent>(TEXT("PawnNoiseEmitter"));
}

void AFPSCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	check(PlayerInputComponent);

	PlayerInputComponent->BindAction("Jump", IE_Pressed, this, &ACharacter::Jump);
	PlayerInputComponent->BindAction("Fire", IE_Pressed, this, &AFPSCharacter::Fire);

	PlayerInputComponent->BindAxis("MoveForward", this, &AFPSCharacter::MoveForward);
	PlayerInputComponent->BindAxis("MoveRight",   this, &AFPSCharacter::MoveRight);
	PlayerInputComponent->BindAxis("Turn",         this, &APawn::AddControllerYawInput);
	PlayerInputComponent->BindAxis("LookUp",       this, &APawn::AddControllerPitchInput);
}

void AFPSCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// Replicate to all clients so ExtractionZone and any HUD can reflect carrying state.
	DOREPLIFETIME(AFPSCharacter, bIsCarryingObjective);
}

void AFPSCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// UE4 compresses remote pawn pitch into a uint8 (RemoteViewPitch, range 0-255).
	// For non-locally-controlled instances, decompress and apply it to the camera
	// so other clients see the correct head/weapon orientation of remote players.
	if (!IsLocallyControlled())
	{
		FRotator NewRotator = CameraComponent->GetRelativeRotation();
		NewRotator.Pitch = RemoteViewPitch * 360.0f / 255.0f;
		CameraComponent->SetRelativeRotation(NewRotator);
	}
}

// ─── Fire ─────────────────────────────────────────────────────────────────────

void AFPSCharacter::Fire()
{
	// Route projectile spawning through the server RPC — clients never spawn projectiles directly.
	ServerFire();

	// Local feedback runs immediately on the firing client without waiting for the server round-trip.
	if (IsValid(FireSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, GetActorLocation());
	}

	if (IsValid(FireAnimation))
	{
		UAnimInstance* AnimInstance = Mesh1PComponent->GetAnimInstance();
		if (IsValid(AnimInstance))
		{
			AnimInstance->PlaySlotAnimationAsDynamicMontage(FireAnimation, "Arms", 0.0f);
		}
	}
}

void AFPSCharacter::ServerFire_Implementation()
{
	if (!ensureMsgf(IsValid(ProjectileClass),
	                TEXT("AFPSCharacter [%s]: ProjectileClass is not set — projectile not spawned."),
	                *GetName()))
	{
		return;
	}

	const FVector  MuzzleLocation = GunMeshComponent->GetSocketLocation("Muzzle");
	const FRotator MuzzleRotation = GunMeshComponent->GetSocketRotation("Muzzle");

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
	SpawnParams.Instigator = this;

	// Server spawns the projectile; SetReplicates(true) on AFPSProjectile replicates it to clients.
	GetWorld()->SpawnActor<AFPSProjectile>(ProjectileClass, MuzzleLocation, MuzzleRotation, SpawnParams);

	UE_LOG(LogStealthGame, Log,
	       TEXT("AFPSCharacter [%s]: ServerFire — projectile spawned at muzzle."), *GetName());
}

bool AFPSCharacter::ServerFire_Validate()
{
	// Basic anti-cheat hook. Return false here to kick the client if validation fails.
	// Currently always valid — extend with rate-limit or position checks as needed.
	return true;
}

// ─── Movement ─────────────────────────────────────────────────────────────────

void AFPSCharacter::MoveForward(float Value)
{
	if (Value != 0.0f)
	{
		AddMovementInput(GetActorForwardVector(), Value);
	}
}

void AFPSCharacter::MoveRight(float Value)
{
	if (Value != 0.0f)
	{
		AddMovementInput(GetActorRightVector(), Value);
	}
}
