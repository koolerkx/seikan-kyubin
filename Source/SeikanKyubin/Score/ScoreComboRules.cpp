#include "Score/ScoreComboRules.h"

namespace
{
	/** The multiplier is kept to three decimals when it pays out: a float step such as 0.10 is not exact. */
	constexpr double MultPayoutDecimals = 1000.0;

	/** Covers the last bit of double rounding before the payout is floored. */
	constexpr double PayoutFloorEpsilon = 1e-6;

	/** Runs the sharp-turn cooldown down and adds this step's turn to the accumulator, or clears it. */
	void AccumulateSharpTurn(FScoreComboState& State, const FScoreStepInput& Input, float Dt,
		const FSKKBScoreParams& Params)
	{
		State.SharpTurnCooldown = FMath::Max(0.f, State.SharpTurnCooldown - Dt);
		if (Input.SpeedMs >= Params.SharpTurnMinSpeed && Input.TurnRateRatio >= Params.SharpTurnRateRatio)
		{
			State.SharpTurnAccumDeg = FMath::Min(2.f * Params.SharpTurnAngleDeg,
				State.SharpTurnAccumDeg + Input.TurnAmountDeg);
		}
		else
		{
			State.SharpTurnAccumDeg = 0.f;
		}
	}

	/** Decides whether the accumulator holds a full sharp turn, and spends it when it does. */
	bool DetectSharpTurn(FScoreComboState& State, const FSKKBScoreParams& Params)
	{
		if (State.SharpTurnCooldown > 0.f || State.SharpTurnAccumDeg < Params.SharpTurnAngleDeg)
		{
			return false;
		}
		State.SharpTurnAccumDeg -= Params.SharpTurnAngleDeg;
		State.SharpTurnCooldown = Params.SharpTurnCooldownSeconds;
		return true;
	}

	float DriftLevelPointsOf(int32 Level, const FSKKBScoreParams& Params)
	{
		return Params.DriftLevelPoints.IsValidIndex(Level - 1) ? Params.DriftLevelPoints[Level - 1] : 0.f;
	}

	/** Pays each drift charge level reached since the last step, once per drift. */
	void PayDriftLevels(FScoreComboState& State, FScoreFrame& Frame, const FScoreStepInput& Input,
		const FSKKBScoreParams& Params)
	{
		if (!Input.bDrifting)
		{
			State.DriftLevelsPaid = 0;
			return;
		}
		const FSKKBScoreEventParams LevelEvent(0.f, Params.DriftMultStep, true);
		while (State.DriftLevelsPaid < Input.DriftLevel)
		{
			++State.DriftLevelsPaid;
			const float Points = DriftLevelPointsOf(State.DriftLevelsPaid, Params);
			if (Points > 0.f)
			{
				ScoreCombo::ApplyEvent(State, Frame, ESKKBScoreEventKind::Drift,
					ScoreCombo::LabelFor(ESKKBScoreEventKind::Drift, false), Points, LevelEvent, 0, Params);
			}
		}
	}

	float OutcomeScaleOf(EDeliveryOutcome Outcome, const FSKKBScoreParams& Params)
	{
		switch (Outcome)
		{
		case EDeliveryOutcome::Failed:
			return Params.DeliveryFailedScale;
		case EDeliveryOutcome::Perfect:
			return Params.DeliveryPerfectScale;
		case EDeliveryOutcome::Normal:
			break;
		}
		return 1.f;
	}

	/** Only loose cargo participates in a combo. */
	FScoreEvent ApplyDelivery(FScoreComboState& State, FScoreFrame& Frame, const FSKKBScoreParams& Params,
		const FScoreDelivery& Delivery)
	{
		const FString KindLabel = Delivery.KindLabel.IsEmpty()
			? ScoreCombo::LabelFor(ESKKBScoreEventKind::Delivery, false) : Delivery.KindLabel;
		const FString Label = Delivery.CargoName.IsEmpty() ? KindLabel : KindLabel + TEXT("：") + Delivery.CargoName;
		if (Delivery.bLooseCargo)
		{
			++State.ChainCount;
			ScoreCombo::ApplyEvent(State, Frame, ESKKBScoreEventKind::Delivery, Label, Params.DeliveryLooseCargo.BasePoints,
				Params.DeliveryLooseCargo, State.ChainCount, Params, Params.LooseCargoDeliveryEnergy);
			Frame.Events.Last().bLooseCargo = true;
			return Frame.Events.Last();
		}

		FScoreEvent& Event = Frame.Events.AddDefaulted_GetRef();
		Event.Kind = ESKKBScoreEventKind::Delivery;
		Event.Label = Label;
		Event.OutcomeScale = OutcomeScaleOf(Delivery.Outcome, Params);
		Event.Scale = Delivery.CargoScale * Event.OutcomeScale;
		Event.Base = Params.DeliverySpecialOrder.BasePoints * Event.Scale;
		Event.Outcome = Delivery.Outcome;
		Event.PoolAfter = State.Pool;
		Event.MultAfter = State.Mult;
		State.TotalScore += Event.Base;
		State.Energy = FMath::Min(static_cast<double>(Params.EnergyMax), State.Energy + Event.Base);
		return Event;
	}

	/**
	 * Tells an entry into a ride and an exit from it. An entry protects an open combo: its countdown stands still
	 * while riding. Returns true on the step that leaves a ride with a protected combo, which gets the full window again.
	 */
	bool TrackRide(FScoreComboState& State, const FScoreStepInput& Input)
	{
		const bool bEntered = Input.bRiding && !State.bWasRiding;
		const bool bLeft = !Input.bRiding && State.bWasRiding;
		State.bWasRiding = Input.bRiding;
		if (bEntered)
		{
			State.bRideProtected = State.bComboActive;
		}
		if (!bLeft)
		{
			return false;
		}
		const bool bGivesWindow = State.bRideProtected && State.bComboActive;
		State.bRideProtected = false;
		return bGivesWindow;
	}
}

FScoreFrame ScoreCombo::Step(FScoreComboState& State, const FScoreStepInput& Input, float Dt,
	const FSKKBScoreParams& Params)
{
	FScoreFrame Frame;
	if (Dt <= 0.f)
	{
		return Frame;
	}

	const bool bRideEndedWithProtectedCombo = TrackRide(State, Input);

	// 1. Flight reward and energy: the score follows the speed tier, the energy is flat while flight score is paid.
	const float Rate = FlightRate(Input.SpeedMs, Params);
	State.TotalScore += Rate * Dt;
	const double FlightEnergyRate = Rate > 0.f ? static_cast<double>(Params.FlightEnergyPerSecond) : 0.0;
	const double BurnCostRate = Input.bBurning ? static_cast<double>(Params.AfterburnerEnergyCost) : 0.0;
	State.Energy += (FlightEnergyRate - BurnCostRate) * Dt
		+ static_cast<double>(Input.CargoPickups) * Params.CargoPickupEnergy;
	State.Energy = FMath::Clamp(State.Energy, 0.0, static_cast<double>(Params.EnergyMax));
	if (Input.bBurning && State.Energy <= 0.0)
	{
		// A delivery later in this step may refill the energy; the burn that emptied it still has to be pressed again.
		State.bAfterburnerLocked = true;
	}

	// 2. Sharp-turn cooldown and accumulation.
	AccumulateSharpTurn(State, Input, Dt, Params);

	// 3. Drift charge levels reached.
	PayDriftLevels(State, Frame, Input, Params);

	// 4. Near miss.
	DetectNearMiss(State, Input, Params, Frame);

	// 5. Sharp turn: at most one per step.
	if (DetectSharpTurn(State, Params))
	{
		ApplyEvent(State, Frame, ESKKBScoreEventKind::SharpTurn,
			LabelFor(ESKKBScoreEventKind::SharpTurn, false), Params.SharpTurn.BasePoints, Params.SharpTurn, 0,
			Params);
	}

	// 6. Deliveries.
	ApplyDeliveries(State, Frame, Input.Deliveries, Params);

	// 7. A planet hit settles the combo immediately and ends the step.
	if (Input.bPlanetHit)
	{
		if (const TOptional<FScoreSettle> Settled = Settle(State, ESKKBSettleKind::Interrupt, Params))
		{
			Frame.Settles.Add(*Settled);
		}
		return Frame;
	}

	// 8. An event this step refreshed the window, so do not also spend this step's Dt. A protected combo keeps its
	// countdown while riding, and gets the full window on the step the ride ends.
	if (bRideEndedWithProtectedCombo)
	{
		State.ComboTimer = Params.ComboWindowSeconds;
	}
	else if (!Frame.bWindowRefreshed && !(Input.bRiding && State.bRideProtected))
	{
		State.ComboTimer = FMath::Max(0.f, State.ComboTimer - Dt);
		if (State.bComboActive && State.ComboTimer <= 0.f)
		{
			if (const TOptional<FScoreSettle> Settled = Settle(State, ESKKBSettleKind::Auto, Params))
			{
				Frame.Settles.Add(*Settled);
			}
		}
	}

	return Frame;
}

void ScoreCombo::ApplyDeliveries(FScoreComboState& State, FScoreFrame& Frame,
	TArrayView<const FScoreDelivery> Deliveries, const FSKKBScoreParams& Params)
{
	for (const FScoreDelivery& Delivery : Deliveries)
	{
		ApplyDelivery(State, Frame, Params, Delivery);
	}
}

TOptional<FScoreSettle> ScoreCombo::Settle(FScoreComboState& State, ESKKBSettleKind Kind,
	const FSKKBScoreParams& Params)
{
	if (!State.bComboActive)
	{
		return TOptional<FScoreSettle>();
	}

	const double PayoutRatio = Kind == ESKKBSettleKind::Interrupt ? Params.InterruptPayoutRatio : 1.0;
	const double PayoutMult = FMath::RoundToDouble(static_cast<double>(State.Mult) * MultPayoutDecimals) / MultPayoutDecimals;
	const double Score = FMath::FloorToDouble(State.Pool * PayoutMult * PayoutRatio + PayoutFloorEpsilon);
	// The settle carries the numbers its payout used, so take them before the state is cleared.
	const FScoreSettle Settled{ Kind, Score, State.Pool, State.Mult };
	State.TotalScore += Score;
	State.BestSettleScore = FMath::Max(State.BestSettleScore, Score);
	State.Pool = 0.0;
	State.Mult = 1.f;
	State.ChainCount = 0;
	State.bComboActive = false;
	State.ComboTimer = 0.f;
	State.bRideProtected = false;
	return TOptional<FScoreSettle>(Settled);
}

FScoreEvent ScoreCombo::EmitForDebug(FScoreComboState& State, ESKKBScoreEventKind Kind, bool bBurning,
	const FSKKBScoreParams& Params)
{
	FScoreFrame Frame;
	switch (Kind)
	{
	case ESKKBScoreEventKind::NearMiss:
		ApplyEvent(State, Frame, Kind, LabelFor(Kind, bBurning),
			bBurning ? Params.NearMissBurnBase : Params.NearMiss.BasePoints, Params.NearMiss, 0, Params);
		break;
	case ESKKBScoreEventKind::SharpTurn:
		ApplyEvent(State, Frame, Kind, LabelFor(Kind, bBurning), Params.SharpTurn.BasePoints, Params.SharpTurn,
			0, Params);
		break;
	case ESKKBScoreEventKind::Drift:
		ApplyEvent(State, Frame, Kind, LabelFor(Kind, bBurning), DriftLevelPointsOf(1, Params),
			FSKKBScoreEventParams(0.f, Params.DriftMultStep, true), 0, Params);
		break;
	case ESKKBScoreEventKind::Delivery:
		return ApplyDelivery(State, Frame, Params, FScoreDelivery());
	}
	return Frame.Events.Last();
}

void ScoreCombo::Reset(FScoreComboState& State)
{
	State = FScoreComboState();
}

void ScoreCombo::ResetKeepingEnergyState(FScoreComboState& State)
{
	const FScoreComboState Before = State;
	Reset(State);
	State.Energy = Before.Energy;
	State.bAfterburnerLocked = Before.bAfterburnerLocked;
	State.bAfterburnerKeyWasHeld = Before.bAfterburnerKeyWasHeld;
	State.bRoundEnergyGranted = Before.bRoundEnergyGranted;
}

void ScoreCombo::GrantRoundStartEnergy(FScoreComboState& State, const FSKKBScoreParams& Params)
{
	State.Energy = static_cast<double>(Params.EnergyMax) / 3.0;
	State.bRoundEnergyGranted = true;
	State.bAfterburnerLocked = true;
}

bool ScoreCombo::UpdateAfterburnerGate(FScoreComboState& State, bool bKeyHeld)
{
	const bool bPressed = bKeyHeld && !State.bAfterburnerKeyWasHeld;
	State.bAfterburnerKeyWasHeld = bKeyHeld;
	if (State.Energy <= 0.0)
	{
		State.bAfterburnerLocked = true;
	}
	else if (bPressed)
	{
		State.bAfterburnerLocked = false;
	}
	return !State.bAfterburnerLocked;
}

float ScoreCombo::FlightRate(float SpeedMs, const FSKKBScoreParams& Params)
{
	if (SpeedMs >= Params.SpeedBurnTier)
	{
		return Params.RateBurn;
	}
	if (SpeedMs >= Params.SpeedHigh)
	{
		return Params.RateHigh;
	}
	if (SpeedMs >= Params.SpeedMid)
	{
		return Params.RateMid;
	}
	if (SpeedMs >= Params.SpeedMoveMin)
	{
		return Params.RateMove;
	}
	return 0.f;
}

FString ScoreCombo::LabelFor(ESKKBScoreEventKind Kind, bool bBurning)
{
	switch (Kind)
	{
	case ESKKBScoreEventKind::NearMiss:
		return bBurning ? TEXT("ブーストニアミス") : TEXT("ニアミス");
	case ESKKBScoreEventKind::SharpTurn:
		return TEXT("急旋回");
	case ESKKBScoreEventKind::Drift:
		return TEXT("ドリフト");
	case ESKKBScoreEventKind::Delivery:
		return NSLOCTEXT("SeikanKyubin", "ScoreDeliveryLabel", "納品").ToString();
	}
	return FString();
}

void ScoreCombo::ApplyEvent(FScoreComboState& State, FScoreFrame& Frame, ESKKBScoreEventKind Kind,
	const FString& Label, float Base, const FSKKBScoreEventParams& EventParams, int32 Chain,
	const FSKKBScoreParams& Params, TOptional<float> EnergyGain)
{
	const bool bWasClosed = !State.bComboActive;
	const float MultBefore = State.Mult;
	State.Energy = FMath::Min(static_cast<double>(Params.EnergyMax), State.Energy + EnergyGain.Get(Base));
	State.Pool += Base;
	State.Mult = FMath::Min(Params.MultMax, State.Mult + EventParams.MultStep);
	State.bComboActive = true;
	if (EventParams.bRefreshesWindow || bWasClosed)
	{
		State.ComboTimer = Params.ComboWindowSeconds;
		Frame.bWindowRefreshed = true;
	}

	FScoreEvent& Event = Frame.Events.AddDefaulted_GetRef();
	Event.Kind = Kind;
	Event.Label = Label;
	Event.Base = Base;
	Event.MultStep = EventParams.MultStep;
	Event.Chain = Chain;
	Event.PoolAfter = State.Pool;
	Event.MultAfter = State.Mult;
	Event.MultGain = State.Mult - MultBefore;
}
