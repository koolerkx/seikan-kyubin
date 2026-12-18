#pragma once

#include "CoreMinimal.h"
#include "ScoreComboParams.generated.h"

/** Which trick produced a score event. */
UENUM(BlueprintType)
enum class ESKKBScoreEventKind : uint8
{
	NearMiss,
	SharpTurn,
	Drift,
	Delivery
};

/** Why a combo was settled. */
UENUM(BlueprintType)
enum class ESKKBSettleKind : uint8
{
	Auto,
	Interrupt,
	MatchEnd
};

/** One event type's payout and combo behaviour. */
USTRUCT(BlueprintType)
struct SEIKANKYUBIN_API FSKKBScoreEventParams
{
	GENERATED_BODY()

	/** Points added to the pool by one event; also its energy, except for a loose cargo delivery. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float BasePoints = 0.f;

	/** Combo multiplier added by one event, dimensionless. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float MultStep = 0.f;

	/** Whether one event resets the combo window to ComboWindowSeconds. */
	UPROPERTY(EditAnywhere)
	bool bRefreshesWindow = true;

	FSKKBScoreEventParams() = default;

	FSKKBScoreEventParams(float InBasePoints, float InMultStep, bool bInRefreshesWindow)
		: BasePoints(InBasePoints)
		, MultStep(InMultStep)
		, bRefreshesWindow(bInRefreshesWindow)
	{
	}
};

/** Every number of the score and combo rules, authored in metres, m/s, degrees and seconds. */
USTRUCT(BlueprintType)
struct SEIKANKYUBIN_API FSKKBScoreParams
{
	GENERATED_BODY()

	/** Time after the last event before the combo settles by itself, seconds. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float ComboWindowSeconds = 3.f;

	/** Highest combo multiplier, dimensionless. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "1"))
	float MultMax = 5.f;

	/** Energy held at most, energy points. The round starts with a third of it. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float EnergyMax = 30000.f;

	/** Energy spent per second while burning, energy points/s. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float AfterburnerEnergyCost = 1500.f;

	/** Energy added by one loose cargo delivery, energy points; its score is DeliveryLooseCargo.BasePoints. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float LooseCargoDeliveryEnergy = 2000.f;

	/** Energy added by one cargo picked up in play, energy points; a pickup gives no score. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float CargoPickupEnergy = 300.f;

	/** Energy gained per second while flight score is paid (speed at or above SpeedMoveMin), energy points/s. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float FlightEnergyPerSecond = 500.f;

	/** Flight rate at the move tier, points/s. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float RateMove = 50.f;

	/** Flight rate at the mid tier, points/s. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float RateMid = 150.f;

	/** Flight rate at the high tier, points/s. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float RateHigh = 400.f;

	/** Flight rate at the burn tier, points/s. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float RateBurn = 600.f;

	/** Lowest speed of the move tier, m/s. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float SpeedMoveMin = 5.f;

	/** Lowest speed of the mid tier, m/s. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float SpeedMid = 50.f;

	/** Lowest speed of the high tier, m/s. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float SpeedHigh = 80.f;

	/** Lowest speed of the burn tier, m/s; reads speed only, never bBurning. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float SpeedBurnTier = 95.f;

	/** Near miss: points, multiplier step and window refresh. */
	UPROPERTY(EditAnywhere)
	FSKKBScoreEventParams NearMiss{ 1000.f, 0.25f, true };

	/** Near miss while burning, points. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float NearMissBurnBase = 1500.f;

	/** Sharp turn: points, multiplier step and window refresh. */
	UPROPERTY(EditAnywhere)
	FSKKBScoreEventParams SharpTurn{ 200.f, 0.10f, true };

	/** Points paid when a drift reaches charge level 1, 2 and 3, in that order. A level past the list pays nothing. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	TArray<float> DriftLevelPoints = { 500.f, 1000.f, 3000.f };

	/** Combo multiplier added by each drift charge level reached, dimensionless. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float DriftMultStep = 0.25f;

	/** A loose cargo shot at a planet: BasePoints is the fixed payout, plus its multiplier step and window refresh. */
	UPROPERTY(EditAnywhere)
	FSKKBScoreEventParams DeliveryLooseCargo{ 1000.f, 0.25f, true };

	/** A special order delivery: BasePoints is multiplied by the cargo type's DeliveryScoreScale and the outcome scale. */
	UPROPERTY(EditAnywhere)
	FSKKBScoreEventParams DeliverySpecialOrder{ 30000.f, 1.5f, true };

	/** Multiplies a special order's points when its cargo rule failed; it wins over a perfect delivery, factor. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float DeliveryFailedScale = 0.75f;

	/** Multiplies a special order's points for a perfect delivery (gate shot or fulfilled speed objective), factor. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float DeliveryPerfectScale = 2.f;

	/** Surface distance of the near-miss band, metres. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float NearMissClearanceM = 3.f;

	/** The band must open to this multiple of NearMissClearanceM before a body can score again, factor. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float NearMissRearmScale = 1.5f;

	/** Lowest speed for a near miss, m/s. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float NearMissMinSpeed = 30.f;

	/** Turn angle a sharp turn needs, degrees. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float SharpTurnAngleDeg = 30.f;

	/** Lowest turn rate ratio for a sharp turn, ratio of the reachable rate. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float SharpTurnRateRatio = 0.75f;

	/** Lowest speed for a sharp turn, m/s. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float SharpTurnMinSpeed = 10.f;

	/** Wait after a sharp turn before the next one, seconds. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float SharpTurnCooldownSeconds = 0.6f;

	/** Time with no planet contact before a contact counts as new, seconds. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float PlanetContactRearmSeconds = 0.35f;

	/** Share of the pool paid out by an interrupt settle, fraction 0..1. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0", ClampMax = "1"))
	float InterruptPayoutRatio = 1.f;
};
