#pragma once

#include "CoreMinimal.h"
#include "Delivery/Orders/DeliveryTypes.h"
#include "Score/ScoreComboParams.h"

/** One body the near-miss check can score, in rules units: position and radius in metres. */
struct FScoreBody
{
	int32 Id = 0;
	FVector PositionM = FVector::ZeroVector;
	float RadiusM = 0.f;
};

/** One delivery: a loose cargo shot, or a special order with its cargo scale, outcome and label. */
struct FScoreDelivery
{
	/** True for a loose cargo shot: a fixed payout, no cargo scale and no outcome. */
	bool bLooseCargo = true;
	/** A special order's cargo type factor. */
	float CargoScale = 1.f;
	/** Appended to the delivery label as "納品：<name>"; empty keeps "納品". */
	FString CargoName;
	/** The word before the cargo name instead of 納品; empty keeps it. */
	FString KindLabel;
	/** A special order's outcome: Failed wins over Perfect, and scales the points once. */
	EDeliveryOutcome Outcome = EDeliveryOutcome::Normal;
};

/** Everything one rules step reads, in metres, m/s, degrees and seconds. */
struct FScoreStepInput
{
	FVector FromM = FVector::ZeroVector;
	FVector ToM = FVector::ZeroVector;
	/** False: this step's movement is a jump, skip the geometric near-miss check. */
	bool bSweepValid = true;
	float ShipRadiusM = 1.f;
	float SpeedMs = 0.f;
	bool bBurning = false;
	bool bDrifting = false;
	/** The drift charge level the ship holds while drifting, 0..3; 0 when not drifting. */
	int32 DriftLevel = 0;
	/** True while an expressway carries the ship. */
	bool bRiding = false;
	float TurnAmountDeg = 0.f;
	float TurnRateRatio = 0.f;
	TArrayView<const FScoreDelivery> Deliveries;
	bool bPlanetHit = false;
	/** Cargo picked up this step; each gives CargoPickupEnergy and nothing else. */
	int32 CargoPickups = 0;
	TArrayView<const FScoreBody> Bodies;
	/** Bodies touched this step. */
	TArrayView<const int32> LatchBodyIds;
};

/** One score event the HUD can show, with the pool and multiplier right after it. */
struct FScoreEvent
{
	ESKKBScoreEventKind Kind = ESKKBScoreEventKind::NearMiss;
	FString Label;
	float Base = 0.f;
	float MultStep = 0.f;
	int32 Chain = 0;
	double PoolAfter = 0.0;
	float MultAfter = 1.f;
	/** The multiplier this event really added, after the cap. */
	float MultGain = 0.f;
	/** A special order's outcome scale; Base already includes it. */
	float OutcomeScale = 1.f;
	/** A delivery's cargo and outcome scales multiplied: Base is the delivery's base points times this. */
	float Scale = 1.f;
	/** Set on a delivery. */
	EDeliveryOutcome Outcome = EDeliveryOutcome::Normal;
	/** Set on a loose cargo delivery. */
	bool bLooseCargo = false;
};

/** One payout of a combo. */
struct FScoreSettle
{
	ESKKBSettleKind Kind = ESKKBSettleKind::Auto;
	double Score = 0.0;

	/** The pool the payout was computed from, before the settle cleared it. */
	double PoolBefore = 0.0;

	/** The multiplier the payout was computed from, before the settle reset it. */
	float MultBefore = 1.f;
};

/** What one rules step produced. */
struct FScoreFrame
{
	TArray<FScoreEvent> Events;
	TArray<FScoreSettle> Settles;
	bool bWindowRefreshed = false;
};

/** The combo's whole mutable state. Plain data, so the rules need no UObject. */
struct FScoreComboState
{
	double TotalScore = 0.0;

	/** The round's highest single settle payout; every settle kind counts, at its paid (possibly discounted) score. */
	double BestSettleScore = 0.0;

	double Energy = 0.0;
	double Pool = 0.0;
	float Mult = 1.f;
	float ComboTimer = 0.f;
	bool bComboActive = false;
	int32 ChainCount = 0;
	/** The highest drift charge level already paid in the current drift. */
	int32 DriftLevelsPaid = 0;
	/** The previous step's riding state, to tell an entry and an exit. */
	bool bWasRiding = false;
	/** The pool at the entry of the current ride: its countdown is paused until the ride ends. */
	bool bRideProtected = false;
	/** The afterburner may not burn until the player presses the key again with energy left. */
	bool bAfterburnerLocked = false;
	/** The afterburner key as the last gate update read it, to tell a new press. */
	bool bAfterburnerKeyWasHeld = false;
	/** The round's start energy has been given. */
	bool bRoundEnergyGranted = false;
	float SharpTurnAccumDeg = 0.f;
	float SharpTurnCooldown = 0.f;
	TSet<int32> LatchedBodyIds;
};

/**
 * The score and combo rules, a port of the prototype's scoring.ts. Pure functions over plain data: no UObject,
 * world or HUD type, so the rules run and test without an engine world.
 */
namespace ScoreCombo
{
	/** One step in the order of 04 §4.4. Dt <= 0 returns an empty frame and changes nothing. */
	SEIKANKYUBIN_API FScoreFrame Step(FScoreComboState& State, const FScoreStepInput& Input, float Dt,
		const FSKKBScoreParams& Params);

	/** Applies the deliveries in order, adding their events to Frame. The chain count only numbers them. */
	SEIKANKYUBIN_API void ApplyDeliveries(FScoreComboState& State, FScoreFrame& Frame,
		TArrayView<const FScoreDelivery> Deliveries, const FSKKBScoreParams& Params);

	/** Pays out an open combo. Nothing when the combo is closed. */
	SEIKANKYUBIN_API TOptional<FScoreSettle> Settle(FScoreComboState& State, ESKKBSettleKind Kind,
		const FSKKBScoreParams& Params);

	/** Development hook: applies one event outside a step, as the console commands need. */
	SEIKANKYUBIN_API FScoreEvent EmitForDebug(FScoreComboState& State, ESKKBScoreEventKind Kind,
		bool bBurning, const FSKKBScoreParams& Params);

	/** Restores every field to its default, including the latch set. */
	SEIKANKYUBIN_API void Reset(FScoreComboState& State);

	/** Reset, except that the energy and the afterburner's lock, key and start-energy state stay: a respawn in the same round. */
	SEIKANKYUBIN_API void ResetKeepingEnergyState(FScoreComboState& State);

	/** Gives the round its start energy, a third of EnergyMax, once. Locks the afterburner until a new key press. */
	SEIKANKYUBIN_API void GrantRoundStartEnergy(FScoreComboState& State, const FSKKBScoreParams& Params);

	/**
	 * One frame of the afterburner gate. Returns whether the afterburner may burn. bKeyHeld is the real key, not the
	 * input mask. Empty energy locks it; a new press with energy left unlocks it.
	 */
	SEIKANKYUBIN_API bool UpdateAfterburnerGate(FScoreComboState& State, bool bKeyHeld);

	/** Flight points per second at SpeedMs; reads speed only, never bBurning. */
	SEIKANKYUBIN_API float FlightRate(float SpeedMs, const FSKKBScoreParams& Params);

	// Shared with the near-miss detector.

	/** HUD text for one event kind; burning only changes a near miss. */
	SEIKANKYUBIN_API FString LabelFor(ESKKBScoreEventKind Kind, bool bBurning);

	/** The one place an event changes the state and appends to the frame. The energy gain is Base unless EnergyGain is set. */
	SEIKANKYUBIN_API void ApplyEvent(FScoreComboState& State, FScoreFrame& Frame,
		ESKKBScoreEventKind Kind, const FString& Label, float Base,
		const FSKKBScoreEventParams& EventParams, int32 Chain, const FSKKBScoreParams& Params,
		TOptional<float> EnergyGain = TOptional<float>());

	/** Geometric near-miss check. Defined in ScoreNearMiss.cpp. */
	SEIKANKYUBIN_API void DetectNearMiss(FScoreComboState& State, const FScoreStepInput& Input,
		const FSKKBScoreParams& Params, FScoreFrame& Frame);
}
