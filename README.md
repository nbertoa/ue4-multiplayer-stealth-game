# ue4-multiplayer-stealth-game

A UE4 C++ multiplayer first-person stealth game prototype. The player must pick up an objective and reach the extraction zone without being spotted by AI guards. Built with full multiplayer support using UE4's replication system.

This project was developed as a teaching resource — the full implementation walkthrough is available in the YouTube playlist below.

📺 [Demo Video](https://www.youtube.com/watch?v=WPLLVINwReo) &nbsp;|&nbsp; 📋 [Full Playlist](https://www.youtube.com/playlist?list=PLtR9QbM1yHYjYM7Llxs1_6SbaNXX1vCbw) &nbsp;|&nbsp; 📝 [Blog Post](https://nbertoa.wordpress.com/2021/07/23/stealth-game-unreal-c/)

---

## Features

- Multiplayer first-person stealth gameplay
- Server-authoritative fire via `ServerFire` RPC (`Server, Reliable, WithValidation`)
- AI guard with `UPawnSensingComponent` — sight and hearing detection
- Replicated AI state (`DOREPLIFETIME` + `ReplicatedUsing`) with Blueprint visual response
- Two-point patrol system driven by `UAIBlueprintHelperLibrary::SimpleMoveToActor()`
- `NetMulticast` mission completion broadcast from `AStealthGameState`
- Replicated objective pickup (`bIsCarryingObjective` replicated on `AFPSCharacter`)
- `BlueprintImplementableEvent` UI events on `AStealthPlayerController`
- Black hole actor with radial force attraction and inner destroy sphere
- Launch pad applying directional impulse to characters and physics objects
- Custom `LogStealthGame` log category throughout

---

## Architecture

```
AFPSGameMode  (server only)
│  CompleteMission() — switches all controllers to spectating viewpoint
│                     → AStealthGameState::MulticastOnMissionCompleted()
│                     → OnMissionCompleted() BlueprintImplementableEvent
│
AStealthGameState
│  MulticastOnMissionCompleted() — NetMulticast RPC
│    → AStealthPlayerController::OnMissionCompleted() (local controllers only)
│    → DisableInput() on controlled pawn
│
AFPSCharacter
│  Fire() — local audio/animation feedback → ServerFire() RPC
│  ServerFire_Implementation() — server spawns AFPSProjectile
│  bIsCarryingObjective — DOREPLIFETIME replicated bool
│  Tick() — decompresses RemoteViewPitch for remote camera pitch accuracy
│
AAIGuard
│  UPawnSensingComponent → OnSeePawn() → CompleteMission(false)
│                        → OnHearNoise() → Suspicious state + 3s reset timer
│  AIState — ReplicatedUsing=OnRep_AIState → OnAIStateChanged() BP event
│  Patrol — SimpleMoveToActor() between FirstPatrolPoint / LastPatrolPoint
│
AObjectiveActor
│  SetReplicates(true)
│  NotifyActorBeginOverlap() — PlayEffects() on all machines
│                            — HasAuthority(): set bIsCarryingObjective, Destroy()
│
AExtractionZone
│  HandleOverlap() — checks bIsCarryingObjective → CompleteMission(true)
│                  — plays ObjectiveMissingSound if player arrives without it
│
AFPSProjectile
│  SetReplicates(true) + SetReplicateMovement(true)
│  OnHit() — HasAuthority(): MakeNoise() + Destroy()
```

---

## Key Design Decisions

**Why `AStealthGameState` hosts the multicast RPC** — `AGameModeBase` only exists on the server. A `NetMulticast` on the game mode would never execute on clients because they have no game mode instance. `AGameStateBase` replicates to all clients, making it the correct host for any server-to-all-clients broadcast. The game mode calls `CompleteMission()` which delegates the actual client notification to the game state.

**`ServerFire` with `WithValidation`** — The fire RPC is marked `Server, Reliable, WithValidation`. `ServerFire_Validate()` returning false kicks the client — this is the anti-cheat hook point. Currently it always returns true (no validation logic beyond the null check), but the architecture is in place for rate-limit or position validation to be added without changing the calling code.

**Remote view pitch decompression** — UE4 compresses the camera pitch of remote pawns into a `uint8` (`RemoteViewPitch`, 0–255 range) to save bandwidth. For a first-person game this matters: without decompression, remote players' cameras appear locked at zero pitch. `AFPSCharacter::Tick()` applies the decompression on non-locally-controlled instances so the camera orientation of remote players is accurate for all clients.

**`ReplicatedUsing` for AI state** — `AIState` uses `UPROPERTY(ReplicatedUsing=OnRep_AIState)` so that the `OnAIStateChanged()` Blueprint event fires on every client when the state changes — without requiring the server to call any additional RPCs. The RepNotify callback only fires automatically on clients, so `SetAIState()` calls `OnRep_AIState()` manually on the server to maintain parity.

**Objective pickup: split authority** — `AObjectiveActor::NotifyActorBeginOverlap()` runs `PlayEffects()` on all machines unconditionally for immediate visual feedback, then gates the authoritative logic (`bIsCarryingObjective = true`, `Destroy()`) behind `HasAuthority()`. This split gives responsive cosmetics without compromising server authority on the game state change.

**`AStealthPlayerController` as a typed cast target** — `AStealthPlayerController` contains only a single `BlueprintImplementableEvent`. It exists primarily so `AStealthGameState` can cast to it and call `OnMissionCompleted()` with type safety — and to give Blueprint a dedicated controller class to implement the win/lose screen in.

---

## Engine Version

Unreal Engine **4** (UE4)

---

## Repository Structure

```
FPSGame.uproject
Config/
Source/FPSGame/
  FPSGame.Build.cs
  FPSGame.h / .cpp
  FPSCharacter.h / .cpp
  FPSGameMode.h / .cpp
  FPSHUD.h / .cpp
  FPSProjectile.h / .cpp
  AIGuard.h / .cpp
  BlackHole.h / .cpp
  ExtractionZone.h / .cpp
  LaunchPad.h / .cpp
  ObjectiveActor.h / .cpp
  StealthGameState.h / .cpp
  StealthPlayerController.h / .cpp
```
