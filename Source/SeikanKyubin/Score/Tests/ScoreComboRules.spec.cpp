#include "Misc/AutomationTest.h"

#include "Score/ScoreComboRules.h"
#include "Score/Tests/ScoreTestParams.h"

#if WITH_DEV_AUTOMATION_TESTS

BEGIN_DEFINE_SPEC(FScoreComboRulesSpec, "SKKB.Score.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

	FSKKBScoreParams P;
	const TArray<FScoreDelivery> OneDelivery = { FScoreDelivery() };

	/** An input with every field at zero: stationary, not burning, not drifting, no bodies. */
	static FScoreStepInput MakeInput()
	{
		return FScoreStepInput();
	}

	void ExpectEventKind(const TCHAR* What, ESKKBScoreEventKind Actual, ESKKBScoreEventKind Expected)
	{
		TestEqual(What, static_cast<int32>(Actual), static_cast<int32>(Expected));
	}

	void ExpectSettleKind(const TCHAR* What, ESKKBSettleKind Actual, ESKKBSettleKind Expected)
	{
		TestEqual(What, static_cast<int32>(Actual), static_cast<int32>(Expected));
	}

END_DEFINE_SPEC(FScoreComboRulesSpec)

void FScoreComboRulesSpec::Define()
{
	BeforeEach([this]()
	{
		P = MakeScoreTestParams();
	});

	It("pins the default numbers", [this]()
	{
		const FSKKBScoreParams D;

		TestEqual(TEXT("ComboWindowSeconds"), D.ComboWindowSeconds, 3.f, 1e-6f);
		TestEqual(TEXT("MultMax"), D.MultMax, 5.f, 1e-6f);
		TestEqual(TEXT("EnergyMax"), D.EnergyMax, 30000.f, 1e-6f);
		TestEqual(TEXT("AfterburnerEnergyCost"), D.AfterburnerEnergyCost, 1500.f, 1e-6f);
		TestEqual(TEXT("LooseCargoDeliveryEnergy"), D.LooseCargoDeliveryEnergy, 2000.f, 1e-6f);
		TestEqual(TEXT("CargoPickupEnergy"), D.CargoPickupEnergy, 300.f, 1e-6f);
		TestEqual(TEXT("FlightEnergyPerSecond"), D.FlightEnergyPerSecond, 500.f, 1e-6f);
		TestEqual(TEXT("RateMove"), D.RateMove, 50.f, 1e-6f);
		TestEqual(TEXT("RateMid"), D.RateMid, 150.f, 1e-6f);
		TestEqual(TEXT("RateHigh"), D.RateHigh, 400.f, 1e-6f);
		TestEqual(TEXT("RateBurn"), D.RateBurn, 600.f, 1e-6f);
		TestEqual(TEXT("SpeedMoveMin"), D.SpeedMoveMin, 5.f, 1e-6f);
		TestEqual(TEXT("SpeedMid"), D.SpeedMid, 50.f, 1e-6f);
		TestEqual(TEXT("SpeedHigh"), D.SpeedHigh, 80.f, 1e-6f);
		TestEqual(TEXT("SpeedBurnTier"), D.SpeedBurnTier, 95.f, 1e-6f);
		TestEqual(TEXT("NearMiss.BasePoints"), D.NearMiss.BasePoints, 1000.f, 1e-6f);
		TestEqual(TEXT("NearMiss.MultStep"), D.NearMiss.MultStep, 0.25f, 1e-6f);
		TestTrue(TEXT("NearMiss.bRefreshesWindow"), D.NearMiss.bRefreshesWindow);
		TestEqual(TEXT("NearMissBurnBase"), D.NearMissBurnBase, 1500.f, 1e-6f);
		TestEqual(TEXT("SharpTurn.BasePoints"), D.SharpTurn.BasePoints, 200.f, 1e-6f);
		TestEqual(TEXT("SharpTurn.MultStep"), D.SharpTurn.MultStep, 0.10f, 1e-6f);
		TestTrue(TEXT("SharpTurn.bRefreshesWindow"), D.SharpTurn.bRefreshesWindow);
		if (TestEqual(TEXT("DriftLevelPoints count"), D.DriftLevelPoints.Num(), 3))
		{
			TestEqual(TEXT("DriftLevelPoints level 1"), D.DriftLevelPoints[0], 500.f, 1e-6f);
			TestEqual(TEXT("DriftLevelPoints level 2"), D.DriftLevelPoints[1], 1000.f, 1e-6f);
			TestEqual(TEXT("DriftLevelPoints level 3"), D.DriftLevelPoints[2], 3000.f, 1e-6f);
		}
		TestEqual(TEXT("DriftMultStep"), D.DriftMultStep, 0.25f, 1e-6f);
		TestEqual(TEXT("DeliveryLooseCargo.BasePoints"), D.DeliveryLooseCargo.BasePoints, 1000.f, 1e-6f);
		TestEqual(TEXT("DeliveryLooseCargo.MultStep"), D.DeliveryLooseCargo.MultStep, 0.25f, 1e-6f);
		TestTrue(TEXT("DeliveryLooseCargo.bRefreshesWindow"), D.DeliveryLooseCargo.bRefreshesWindow);
		TestEqual(TEXT("DeliverySpecialOrder.BasePoints"), D.DeliverySpecialOrder.BasePoints, 30000.f, 1e-6f);
		TestEqual(TEXT("DeliverySpecialOrder.MultStep"), D.DeliverySpecialOrder.MultStep, 1.5f, 1e-6f);
		TestTrue(TEXT("DeliverySpecialOrder.bRefreshesWindow"), D.DeliverySpecialOrder.bRefreshesWindow);
		TestEqual(TEXT("DeliveryFailedScale"), D.DeliveryFailedScale, 0.75f, 1e-6f);
		TestEqual(TEXT("DeliveryPerfectScale"), D.DeliveryPerfectScale, 2.f, 1e-6f);
		TestEqual(TEXT("NearMissClearanceM"), D.NearMissClearanceM, 3.f, 1e-6f);
		TestEqual(TEXT("NearMissRearmScale"), D.NearMissRearmScale, 1.5f, 1e-6f);
		TestEqual(TEXT("NearMissMinSpeed"), D.NearMissMinSpeed, 30.f, 1e-6f);
		TestEqual(TEXT("SharpTurnAngleDeg"), D.SharpTurnAngleDeg, 30.f, 1e-6f);
		TestEqual(TEXT("SharpTurnRateRatio"), D.SharpTurnRateRatio, 0.75f, 1e-6f);
		TestEqual(TEXT("SharpTurnMinSpeed"), D.SharpTurnMinSpeed, 10.f, 1e-6f);
		TestEqual(TEXT("SharpTurnCooldownSeconds"), D.SharpTurnCooldownSeconds, 0.6f, 1e-6f);
		TestEqual(TEXT("PlanetContactRearmSeconds"), D.PlanetContactRearmSeconds, 0.35f, 1e-6f);
		TestEqual(TEXT("InterruptPayoutRatio"), D.InterruptPayoutRatio, 1.f, 1e-6f);

		const FSKKBScoreEventParams E;
		TestEqual(TEXT("BasePoints default"), E.BasePoints, 0.f, 1e-6f);
		TestEqual(TEXT("MultStep default"), E.MultStep, 0.f, 1e-6f);
		TestTrue(TEXT("bRefreshesWindow default"), E.bRefreshesWindow);
	});

	It("pays the flight table, not burning", [this]()
	{
		struct FCase
		{
			float Speed;
			double ExpectedScore;
			double ExpectedEnergy;
		};
		const FCase Cases[] = {
			{ 4.9f, 0.0, 0.0 }, { 5.f, 5.0, 20.0 }, { 50.f, 15.0, 20.0 }, { 80.f, 40.0, 20.0 }, { 95.f, 60.0, 20.0 }
		};
		for (const FCase& Case : Cases)
		{
			FScoreComboState State;
			FScoreStepInput Input = MakeInput();
			Input.SpeedMs = Case.Speed;
			const FScoreFrame Frame = ScoreCombo::Step(State, Input, 1.f, P);

			TestEqual(*FString::Printf(TEXT("score at %.1f m/s"), Case.Speed), State.TotalScore, Case.ExpectedScore, 1e-9);
			TestEqual(*FString::Printf(TEXT("energy at %.1f m/s"), Case.Speed), State.Energy, Case.ExpectedEnergy, 1e-9);
			TestEqual(*FString::Printf(TEXT("pool at %.1f m/s"), Case.Speed), State.Pool, 0.0, 1e-9);
			TestEqual(*FString::Printf(TEXT("mult at %.1f m/s"), Case.Speed), State.Mult, 1.f, 1e-6f);
			TestFalse(*FString::Printf(TEXT("combo closed at %.1f m/s"), Case.Speed), State.bComboActive);
			TestEqual(*FString::Printf(TEXT("no events at %.1f m/s"), Case.Speed), Frame.Events.Num(), 0);
		}
	});

	It("pays the flight table, burning", [this]()
	{
		struct FCase
		{
			float Speed;
			double ExpectedScore;
			double ExpectedEnergy;
		};
		const FCase Cases[] = {
			{ 4.9f, 0.0, 390.0 }, { 5.f, 5.0, 410.0 }, { 50.f, 15.0, 410.0 },
			{ 80.f, 40.0, 410.0 }, { 95.f, 60.0, 410.0 }
		};
		for (const FCase& Case : Cases)
		{
			FScoreComboState State;
			State.Energy = 500.0;
			FScoreStepInput Input = MakeInput();
			Input.SpeedMs = Case.Speed;
			Input.bBurning = true;
			ScoreCombo::Step(State, Input, 1.f, P);

			TestEqual(*FString::Printf(TEXT("score at %.1f m/s"), Case.Speed), State.TotalScore, Case.ExpectedScore, 1e-9);
			TestEqual(*FString::Printf(TEXT("energy at %.1f m/s"), Case.Speed), State.Energy, Case.ExpectedEnergy, 1e-9);
			TestEqual(*FString::Printf(TEXT("pool at %.1f m/s"), Case.Speed), State.Pool, 0.0, 1e-9);
			TestEqual(*FString::Printf(TEXT("mult at %.1f m/s"), Case.Speed), State.Mult, 1.f, 1e-6f);
			TestFalse(*FString::Printf(TEXT("combo closed at %.1f m/s"), Case.Speed), State.bComboActive);
		}
	});

	It("clamps energy", [this]()
	{
		FScoreComboState Empty;
		Empty.Energy = 20.0;
		FScoreStepInput Input = MakeInput();
		Input.SpeedMs = 95.f;
		Input.bBurning = true;
		ScoreCombo::Step(Empty, Input, 1.f, P);
		TestEqual(TEXT("spending below zero clamps to zero"), Empty.Energy, 0.0, 1e-9);

		FScoreComboState Full;
		Full.Energy = 990.0;
		Input.bBurning = false;
		ScoreCombo::Step(Full, Input, 1.f, P);
		TestEqual(TEXT("earning above the cap clamps to the cap"), Full.Energy, 1000.0, 1e-9);
	});

	Describe("energy sources at the real defaults", [this]()
	{
		const FSKKBScoreParams D;

		It("burns a full gauge for exactly 20 seconds with no income", [this, D]()
		{
			FScoreComboState State;
			State.Energy = D.EnergyMax;
			FScoreStepInput Input = MakeInput();
			Input.bBurning = true;

			constexpr float StepSeconds = 0.5f;
			float BurnedSeconds = 0.f;
			while (State.Energy > 0.0 && BurnedSeconds < 60.f)
			{
				ScoreCombo::Step(State, Input, StepSeconds, D);
				BurnedSeconds += StepSeconds;
			}

			TestEqual(TEXT("seconds burned"), BurnedSeconds, 20.f, 1e-4f);
			TestEqual(TEXT("energy"), State.Energy, 0.0, 1e-9);
			TestTrue(TEXT("locked at zero"), State.bAfterburnerLocked);
		});

		It("pays 2000 energy and 1000 pool for one loose cargo delivery", [this, D]()
		{
			FScoreComboState State;
			FScoreStepInput Input = MakeInput();
			Input.Deliveries = OneDelivery;
			const FScoreFrame Frame = ScoreCombo::Step(State, Input, 1.f / 60.f, D);

			TestEqual(TEXT("energy"), State.Energy, 2000.0, 1e-9);
			TestEqual(TEXT("pool"), State.Pool, 1000.0, 1e-9);
			if (TestEqual(TEXT("one event"), Frame.Events.Num(), 1))
			{
				TestEqual(TEXT("event base"), Frame.Events[0].Base, 1000.f, 1e-6f);
			}
		});

		It("pays 300 energy and nothing else for one pickup", [this, D]()
		{
			FScoreComboState State;
			FScoreStepInput Input = MakeInput();
			Input.CargoPickups = 1;
			const FScoreFrame Frame = ScoreCombo::Step(State, Input, 1.f / 60.f, D);

			TestEqual(TEXT("energy"), State.Energy, 300.0, 1e-9);
			TestEqual(TEXT("total score"), State.TotalScore, 0.0, 1e-9);
			TestEqual(TEXT("pool"), State.Pool, 0.0, 1e-9);
			TestEqual(TEXT("mult"), State.Mult, 1.f, 1e-6f);
			TestEqual(TEXT("chain"), State.ChainCount, 0);
			TestFalse(TEXT("combo closed"), State.bComboActive);
			TestEqual(TEXT("no events"), Frame.Events.Num(), 0);

			Input.CargoPickups = 2;
			ScoreCombo::Step(State, Input, 1.f / 60.f, D);
			TestEqual(TEXT("two more pickups"), State.Energy, 900.0, 1e-9);
		});

		It("pays 500 energy per second at every flight speed band while the score follows the band", [this, D]()
		{
			struct FCase
			{
				float Speed;
				double ExpectedScore;
				double ExpectedEnergy;
			};
			const FCase Cases[] = {
				{ 4.9f, 0.0, 0.0 }, { 5.f, 50.0, 500.0 }, { 50.f, 150.0, 500.0 }, { 80.f, 400.0, 500.0 }, { 95.f, 600.0, 500.0 }
			};
			for (const FCase& Case : Cases)
			{
				FScoreComboState State;
				FScoreStepInput Input = MakeInput();
				Input.SpeedMs = Case.Speed;
				ScoreCombo::Step(State, Input, 1.f, D);

				TestEqual(*FString::Printf(TEXT("score at %.1f m/s"), Case.Speed), State.TotalScore, Case.ExpectedScore, 1e-9);
				TestEqual(*FString::Printf(TEXT("energy at %.1f m/s"), Case.Speed), State.Energy, Case.ExpectedEnergy, 1e-9);
			}
		});

		It("keeps a special order's energy equal to its base points", [this, D]()
		{
			FScoreDelivery Order;
			Order.bLooseCargo = false;
			const TArray<FScoreDelivery> Orders = { Order };
			FScoreComboState State;
			FScoreStepInput Input = MakeInput();
			Input.Deliveries = Orders;
			const FScoreFrame Frame = ScoreCombo::Step(State, Input, 1.f / 60.f, D);

			if (TestEqual(TEXT("one event"), Frame.Events.Num(), 1))
			{
				TestEqual(TEXT("event base"), Frame.Events[0].Base, 30000.f, 1e-3f);
			}
			TestEqual(TEXT("energy equals the base points"), State.Energy, 30000.0, 1e-9);
			TestEqual(TEXT("independent payout"), State.TotalScore, 30000.0, 1e-9);
			TestFalse(TEXT("order never opens a combo"), State.bComboActive);
			TestEqual(TEXT("empty pool"), State.Pool, 0.0, 1e-9);
		});
	});

	It("settles once after the window", [this]()
	{
		FScoreComboState State;
		const FScoreEvent Event = ScoreCombo::EmitForDebug(State, ESKKBScoreEventKind::NearMiss, false, P);

		TestEqual(TEXT("pool"), State.Pool, 200.0, 1e-9);
		TestEqual(TEXT("mult"), State.Mult, 1.25f, 1e-6f);
		TestEqual(TEXT("energy"), State.Energy, 200.0, 1e-9);
		TestTrue(TEXT("combo open"), State.bComboActive);
		TestEqual(TEXT("timer"), State.ComboTimer, 3.f, 1e-6f);
		TestEqualSensitive(TEXT("label"), Event.Label, FString(TEXT("ニアミス")));

		const FScoreFrame Frame = ScoreCombo::Step(State, MakeInput(), 3.f, P);
		if (TestEqual(TEXT("one settle"), Frame.Settles.Num(), 1))
		{
			ExpectSettleKind(TEXT("settle kind"), Frame.Settles[0].Kind, ESKKBSettleKind::Auto);
			TestEqual(TEXT("settle score"), Frame.Settles[0].Score, 250.0, 1e-9);
		}
		TestEqual(TEXT("total"), State.TotalScore, 250.0, 1e-9);
		TestEqual(TEXT("pool cleared"), State.Pool, 0.0, 1e-9);
		TestEqual(TEXT("mult reset"), State.Mult, 1.f, 1e-6f);
		TestFalse(TEXT("combo closed"), State.bComboActive);
		TestEqual(TEXT("energy unchanged by the settle"), State.Energy, 200.0, 1e-9);

		const FScoreFrame Again = ScoreCombo::Step(State, MakeInput(), 3.f, P);
		TestEqual(TEXT("no second settle"), Again.Settles.Num(), 0);
		TestEqual(TEXT("total unchanged"), State.TotalScore, 250.0, 1e-9);
	});

	It("caps the multiplier", [this]()
	{
		FScoreComboState State;
		for (int32 Index = 0; Index < 20; ++Index)
		{
			ScoreCombo::EmitForDebug(State, ESKKBScoreEventKind::NearMiss, false, P);
		}

		TestEqual(TEXT("mult"), State.Mult, 5.f, 1e-6f);
		TestEqual(TEXT("pool"), State.Pool, 4000.0, 1e-9);
		TestEqual(TEXT("energy capped"), State.Energy, 1000.0, 1e-9);

		const TOptional<FScoreSettle> Settled = ScoreCombo::Settle(State, ESKKBSettleKind::Auto, P);
		TestTrue(TEXT("settled"), Settled.IsSet());
		if (Settled.IsSet())
		{
			TestEqual(TEXT("score"), Settled->Score, 20000.0, 1e-9);
		}
	});

	It("chains deliveries", [this]()
	{
		FScoreComboState State;
		const FScoreEvent First = ScoreCombo::EmitForDebug(State, ESKKBScoreEventKind::Delivery, false, P);
		const FScoreEvent Second = ScoreCombo::EmitForDebug(State, ESKKBScoreEventKind::Delivery, false, P);

		TestEqual(TEXT("first base"), First.Base, 1000.f, 1e-6f);
		TestEqual(TEXT("first chain"), First.Chain, 1);
		TestEqual(TEXT("second base: the chain count no longer raises it"), Second.Base, 1000.f, 1e-6f);
		TestEqual(TEXT("second chain"), Second.Chain, 2);
		TestEqualSensitive(TEXT("delivery label"), First.Label, FString(TEXT("納品")));
		TestTrue(TEXT("a debug delivery is loose cargo"), First.bLooseCargo);
		TestEqual(TEXT("pool"), State.Pool, 2000.0, 1e-9);
		TestEqual(TEXT("mult"), State.Mult, 1.5f, 1e-6f);

		const TOptional<FScoreSettle> Settled = ScoreCombo::Settle(State, ESKKBSettleKind::Auto, P);
		TestTrue(TEXT("settled"), Settled.IsSet());
		if (Settled.IsSet())
		{
			TestEqual(TEXT("score"), Settled->Score, 3000.0, 1e-9);
		}
		TestEqual(TEXT("chain cleared"), State.ChainCount, 0);
	});

	Describe("drift charge levels", [this]()
	{
		It("pays each level once when it is reached, with a multiplier step each", [this]()
		{
			FScoreComboState State;
			FScoreStepInput Input = MakeInput();
			Input.SpeedMs = 20.f;
			Input.bDrifting = true;

			Input.DriftLevel = 0;
			TestEqual(TEXT("no level, no event"), ScoreCombo::Step(State, Input, 0.5f, P).Events.Num(), 0);

			Input.DriftLevel = 1;
			const FScoreFrame Level1 = ScoreCombo::Step(State, Input, 0.5f, P);
			if (TestEqual(TEXT("level 1 pays"), Level1.Events.Num(), 1))
			{
				ExpectEventKind(TEXT("drift kind"), Level1.Events[0].Kind, ESKKBScoreEventKind::Drift);
				TestEqual(TEXT("level 1 base"), Level1.Events[0].Base, 500.f, 1e-6f);
				TestEqualSensitive(TEXT("drift label"), Level1.Events[0].Label, FString(TEXT("ドリフト")));
			}
			TestEqual(TEXT("holding level 1 pays nothing more"), ScoreCombo::Step(State, Input, 0.5f, P).Events.Num(), 0);

			Input.DriftLevel = 2;
			const FScoreFrame Level2 = ScoreCombo::Step(State, Input, 0.5f, P);
			if (TestEqual(TEXT("level 2 pays"), Level2.Events.Num(), 1))
			{
				TestEqual(TEXT("level 2 base"), Level2.Events[0].Base, 1000.f, 1e-6f);
			}

			Input.DriftLevel = 3;
			const FScoreFrame Level3 = ScoreCombo::Step(State, Input, 0.5f, P);
			if (TestEqual(TEXT("level 3 pays"), Level3.Events.Num(), 1))
			{
				TestEqual(TEXT("level 3 base"), Level3.Events[0].Base, 3000.f, 1e-6f);
			}
			TestEqual(TEXT("holding the top level pays nothing more"), ScoreCombo::Step(State, Input, 2.f, P).Events.Num(), 0);
			TestEqual(TEXT("one full drift is 4500"), State.Pool, 4500.0, 1e-9);
			TestEqual(TEXT("three steps of 0.25"), State.Mult, 1.75f, 1e-6f);
		});

		It("pays every level a step crossed, and nothing for a release", [this]()
		{
			FScoreComboState State;
			FScoreStepInput Input = MakeInput();
			Input.bDrifting = true;
			Input.DriftLevel = 3;
			const FScoreFrame Frame = ScoreCombo::Step(State, Input, 1.f / 60.f, P);
			if (TestEqual(TEXT("three events"), Frame.Events.Num(), 3))
			{
				TestEqual(TEXT("level 1"), Frame.Events[0].Base, 500.f, 1e-6f);
				TestEqual(TEXT("level 2"), Frame.Events[1].Base, 1000.f, 1e-6f);
				TestEqual(TEXT("level 3"), Frame.Events[2].Base, 3000.f, 1e-6f);
			}

			Input.bDrifting = false;
			Input.DriftLevel = 0;
			TestEqual(TEXT("the release pays nothing"), ScoreCombo::Step(State, Input, 1.f / 60.f, P).Events.Num(), 0);
			TestEqual(TEXT("levels paid reset"), State.DriftLevelsPaid, 0);

			Input.bDrifting = true;
			Input.DriftLevel = 1;
			TestEqual(TEXT("a new drift pays level 1 again"), ScoreCombo::Step(State, Input, 1.f / 60.f, P).Events.Num(), 1);
		});

		It("pays nothing for a drift that never reaches level 1", [this]()
		{
			FScoreComboState State;
			FScoreStepInput Input = MakeInput();
			Input.bDrifting = true;
			ScoreCombo::Step(State, Input, 0.4f, P);
			Input.bDrifting = false;
			TestEqual(TEXT("no event"), ScoreCombo::Step(State, Input, 1.f / 60.f, P).Events.Num(), 0);
			TestEqual(TEXT("pool"), State.Pool, 0.0, 1e-9);
		});
	});

	It("floors the payout once at the settle", [this]()
	{
		FScoreComboState State;
		State.bComboActive = true;
		State.Pool = 1001.0;
		State.Mult = 1.25f;

		const TOptional<FScoreSettle> Settled = ScoreCombo::Settle(State, ESKKBSettleKind::Auto, P);
		TestTrue(TEXT("settled"), Settled.IsSet());
		if (Settled.IsSet())
		{
			TestEqual(TEXT("1251.25 floors to 1251"), Settled->Score, 1251.0, 1e-9);
		}

		FScoreComboState Tenths;
		FScoreFrame TenthsFrame;
		for (int32 Index = 0; Index < 10; ++Index)
		{
			ScoreCombo::ApplyEvent(Tenths, TenthsFrame, ESKKBScoreEventKind::SharpTurn, FString(), 200.f,
				FSKKBScoreEventParams(200.f, 0.10f, true), 0, P);
		}
		const TOptional<FScoreSettle> TenthsSettled = ScoreCombo::Settle(Tenths, ESKKBSettleKind::Auto, P);
		if (TestTrue(TEXT("tenths settled"), TenthsSettled.IsSet()))
		{
			TestEqual(TEXT("2000 x 2.0 stays 4000 although 0.10 is not exact in a float"), TenthsSettled->Score, 4000.0, 1e-9);
		}
	});

	It("carries the pool and mult a settle paid from", [this]()
	{
		FScoreComboState Auto;
		ScoreCombo::EmitForDebug(Auto, ESKKBScoreEventKind::NearMiss, false, P);
		const TOptional<FScoreSettle> AutoSettled = ScoreCombo::Settle(Auto, ESKKBSettleKind::Auto, P);
		if (TestTrue(TEXT("the auto settle is set"), AutoSettled.IsSet()))
		{
			TestEqual(TEXT("the auto settle's pool before"), AutoSettled->PoolBefore, 200.0, 1e-9);
			TestEqual(TEXT("the auto settle's mult before"), AutoSettled->MultBefore, 1.25f, 1e-6f);
			TestEqual(TEXT("the auto settle's score"), AutoSettled->Score, 250.0, 1e-9);
		}
		TestEqual(TEXT("the auto settle clears the pool"), Auto.Pool, 0.0, 1e-9);
		TestEqual(TEXT("the auto settle resets the mult"), Auto.Mult, 1.f, 1e-6f);

		FScoreComboState Interrupt;
		ScoreCombo::EmitForDebug(Interrupt, ESKKBScoreEventKind::NearMiss, false, P);
		const TOptional<FScoreSettle> InterruptSettled =
			ScoreCombo::Settle(Interrupt, ESKKBSettleKind::Interrupt, P);
		if (TestTrue(TEXT("the interrupt settle is set"), InterruptSettled.IsSet()))
		{
			TestEqual(TEXT("the interrupt settle's pool before"), InterruptSettled->PoolBefore, 200.0, 1e-9);
			TestEqual(TEXT("the interrupt settle's mult before"), InterruptSettled->MultBefore, 1.25f, 1e-6f);
			TestEqual(TEXT("the interrupt settle's score"), InterruptSettled->Score, 250.0, 1e-9);
		}

		FSKKBScoreParams HalfPayout = MakeScoreTestParams();
		HalfPayout.InterruptPayoutRatio = 0.5f;
		FScoreComboState Half;
		ScoreCombo::EmitForDebug(Half, ESKKBScoreEventKind::NearMiss, false, HalfPayout);
		const TOptional<FScoreSettle> HalfSettled =
			ScoreCombo::Settle(Half, ESKKBSettleKind::Interrupt, HalfPayout);
		if (TestTrue(TEXT("the half-payout settle is set"), HalfSettled.IsSet()))
		{
			TestEqual(TEXT("the half payout still reports the pool before"), HalfSettled->PoolBefore, 200.0, 1e-9);
			TestEqual(TEXT("the half payout still reports the mult before"), HalfSettled->MultBefore, 1.25f, 1e-6f);
			TestEqual(TEXT("the half payout's score"), HalfSettled->Score, 125.0, 1e-9);
		}
	});

	Describe("BestSettleScore", [this]()
	{
		It("records the score of an auto settle", [this]()
		{
			FScoreComboState RecordAutoState;
			ScoreCombo::EmitForDebug(RecordAutoState, ESKKBScoreEventKind::NearMiss, false, P);
			const TOptional<FScoreSettle> RecordSettled =
				ScoreCombo::Settle(RecordAutoState, ESKKBSettleKind::Auto, P);

			if (TestTrue(TEXT("the settle is set"), RecordSettled.IsSet()))
			{
				TestEqual(TEXT("the best is the settle's score"), RecordAutoState.BestSettleScore, RecordSettled->Score,
					1e-9);
			}
			TestEqual(TEXT("200 x 1.25"), RecordAutoState.BestSettleScore, 250.0, 1e-9);
		});

		It("keeps the best over a smaller settle", [this]()
		{
			FScoreComboState RecordBestState;
			ScoreCombo::EmitForDebug(RecordBestState, ESKKBScoreEventKind::NearMiss, false, P);
			ScoreCombo::Settle(RecordBestState, ESKKBSettleKind::Auto, P);
			TestEqual(TEXT("the first settle"), RecordBestState.BestSettleScore, 250.0, 1e-9);

			ScoreCombo::EmitForDebug(RecordBestState, ESKKBScoreEventKind::SharpTurn, false, P);
			const TOptional<FScoreSettle> RecordSmaller =
				ScoreCombo::Settle(RecordBestState, ESKKBSettleKind::Auto, P);
			if (TestTrue(TEXT("the smaller settle is set"), RecordSmaller.IsSet()))
			{
				TestEqual(TEXT("it pays 125"), RecordSmaller->Score, 125.0, 1e-9);
			}
			TestEqual(TEXT("the best stays the larger"), RecordBestState.BestSettleScore, 250.0, 1e-9);
		});

		It("counts an interrupt at its discounted score", [this]()
		{
			FSKKBScoreParams RecordHalfPayout = MakeScoreTestParams();
			RecordHalfPayout.InterruptPayoutRatio = 0.5f;

			FScoreComboState RecordInterruptState;
			ScoreCombo::EmitForDebug(RecordInterruptState, ESKKBScoreEventKind::NearMiss, false, RecordHalfPayout);
			const TOptional<FScoreSettle> RecordSettled =
				ScoreCombo::Settle(RecordInterruptState, ESKKBSettleKind::Interrupt, RecordHalfPayout);
			if (TestTrue(TEXT("the interrupt settle is set"), RecordSettled.IsSet()))
			{
				TestEqual(TEXT("half of 250"), RecordSettled->Score, 125.0, 1e-9);
				TestEqual(TEXT("the best is the discounted score"), RecordInterruptState.BestSettleScore, 125.0,
					1e-9);
			}
		});

		It("lets a match end raise the best", [this]()
		{
			FScoreComboState RecordMatchState;
			ScoreCombo::EmitForDebug(RecordMatchState, ESKKBScoreEventKind::NearMiss, false, P);
			ScoreCombo::Settle(RecordMatchState, ESKKBSettleKind::Auto, P);

			ScoreCombo::EmitForDebug(RecordMatchState, ESKKBScoreEventKind::Delivery, false, P);
			ScoreCombo::EmitForDebug(RecordMatchState, ESKKBScoreEventKind::Delivery, false, P);
			const TOptional<FScoreSettle> RecordSettled =
				ScoreCombo::Settle(RecordMatchState, ESKKBSettleKind::MatchEnd, P);
			if (TestTrue(TEXT("the match end settle is set"), RecordSettled.IsSet()))
			{
				TestEqual(TEXT("2000 x 1.5"), RecordSettled->Score, 3000.0, 1e-9);
			}
			TestEqual(TEXT("the match end raises the best"), RecordMatchState.BestSettleScore, 3000.0, 1e-9);
		});

		It("clears on reset", [this]()
		{
			FScoreComboState RecordResetState;
			ScoreCombo::EmitForDebug(RecordResetState, ESKKBScoreEventKind::NearMiss, false, P);
			ScoreCombo::Settle(RecordResetState, ESKKBSettleKind::Auto, P);
			TestEqual(TEXT("a settle recorded a best"), RecordResetState.BestSettleScore, 250.0, 1e-9);

			ScoreCombo::Reset(RecordResetState);
			TestEqual(TEXT("reset clears the best"), RecordResetState.BestSettleScore, 0.0, 1e-9);
		});
	});

	It("fires a sharp turn and cools down", [this]()
	{
		FScoreComboState State;
		FScoreStepInput Input = MakeInput();
		Input.SpeedMs = 20.f;
		Input.TurnAmountDeg = 10.f;
		Input.TurnRateRatio = 1.f;

		int32 Events = 0;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Events += ScoreCombo::Step(State, Input, 1.f / 60.f, P).Events.Num();
		}
		TestEqual(TEXT("one event after 30 deg"), Events, 1);
		TestEqual(TEXT("pool"), State.Pool, 100.0, 1e-9);
		TestEqual(TEXT("cooldown"), State.SharpTurnCooldown, 0.6f, 1e-5f);

		for (int32 Index = 0; Index < 3; ++Index)
		{
			ScoreCombo::Step(State, Input, 1.f / 60.f, P);
		}
		TestEqual(TEXT("still cooling down"), State.Pool, 100.0, 1e-9);
	});

	It("needs speed and rate for a sharp turn", [this]()
	{
		FScoreComboState Parked;
		FScoreStepInput Input = MakeInput();
		Input.SpeedMs = 0.f;
		Input.TurnAmountDeg = 10.f;
		Input.TurnRateRatio = 1.f;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			ScoreCombo::Step(Parked, Input, 1.f / 60.f, P);
		}
		TestEqual(TEXT("no event without speed"), Parked.Pool, 0.0, 1e-9);
		TestEqual(TEXT("no accumulation without speed"), Parked.SharpTurnAccumDeg, 0.f, 1e-6f);

		FScoreComboState Slow;
		Input.SpeedMs = 20.f;
		Input.TurnRateRatio = 0.74f;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			ScoreCombo::Step(Slow, Input, 1.f / 60.f, P);
		}
		TestEqual(TEXT("no event at a low turn rate"), Slow.Pool, 0.0, 1e-9);

		FScoreComboState State;
		FScoreStepInput Turn = MakeInput();
		Turn.SpeedMs = 20.f;
		Turn.TurnRateRatio = 1.f;
		Turn.TurnAmountDeg = 20.f;
		TestEqual(TEXT("20 deg is not enough"), ScoreCombo::Step(State, Turn, 1.f / 60.f, P).Events.Num(), 0);
		Turn.TurnAmountDeg = 10.f;
		Turn.TurnRateRatio = 0.74f;
		TestEqual(TEXT("slowing below the ratio resets the accumulation"),
			ScoreCombo::Step(State, Turn, 1.f / 60.f, P).Events.Num(), 0);
		Turn.TurnRateRatio = 1.f;
		TestEqual(TEXT("10 more deg is not enough"), ScoreCombo::Step(State, Turn, 1.f / 60.f, P).Events.Num(), 0);
		TestEqual(TEXT("accumulation"), State.SharpTurnAccumDeg, 10.f, 1e-5f);
		TestEqual(TEXT("pool"), State.Pool, 0.0, 1e-9);
	});

	It("keeps the turn remainder and its cap", [this]()
	{
		FScoreComboState First;
		FScoreStepInput Input = MakeInput();
		Input.SpeedMs = 20.f;
		Input.TurnRateRatio = 1.f;
		Input.TurnAmountDeg = 40.f;
		const FScoreFrame FirstFrame = ScoreCombo::Step(First, Input, 1.f / 60.f, P);
		TestEqual(TEXT("one event"), FirstFrame.Events.Num(), 1);
		TestEqual(TEXT("remainder"), First.SharpTurnAccumDeg, 10.f, 1e-5f);

		FScoreComboState Second;
		Input.TurnAmountDeg = 100.f;
		const FScoreFrame SecondFrame = ScoreCombo::Step(Second, Input, 1.f / 60.f, P);
		TestEqual(TEXT("one event"), SecondFrame.Events.Num(), 1);
		TestEqual(TEXT("capped accumulation"), Second.SharpTurnAccumDeg, 30.f, 1e-5f);
	});

	It("interrupts on a hit and keeps the score", [this]()
	{
		FScoreComboState State;
		ScoreCombo::EmitForDebug(State, ESKKBScoreEventKind::NearMiss, false, P);

		FScoreStepInput Input = MakeInput();
		Input.bPlanetHit = true;
		const FScoreFrame Frame = ScoreCombo::Step(State, Input, 1.f / 60.f, P);
		if (TestEqual(TEXT("one settle"), Frame.Settles.Num(), 1))
		{
			ExpectSettleKind(TEXT("interrupt settle"), Frame.Settles[0].Kind, ESKKBSettleKind::Interrupt);
			TestEqual(TEXT("interrupt score"), Frame.Settles[0].Score, 250.0, 1e-9);
		}
		TestEqual(TEXT("total"), State.TotalScore, 250.0, 1e-9);
		TestFalse(TEXT("combo closed"), State.bComboActive);

		const FScoreFrame Again = ScoreCombo::Step(State, Input, 1.f / 60.f, P);
		TestEqual(TEXT("a closed combo does not settle"), Again.Settles.Num(), 0);
	});

	Describe("special order delivery", [this]()
	{
		It("scales an order without increasing the multiplier", [this]()
		{
			FScoreComboState State;
			FScoreDelivery FailedFrozen;
			FailedFrozen.bLooseCargo = false;
			FailedFrozen.CargoScale = 1.5f;
			FailedFrozen.CargoName = TEXT("冷凍便");
			FailedFrozen.Outcome = EDeliveryOutcome::Failed;
			const TArray<FScoreDelivery> Deliveries = { FailedFrozen };
			FScoreStepInput Input = MakeInput();
			Input.Deliveries = Deliveries;
			const FScoreFrame Frame = ScoreCombo::Step(State, Input, 1.f / 60.f, P);

			if (TestEqual(TEXT("one event"), Frame.Events.Num(), 1))
			{
				TestEqual(TEXT("base 30000 x 1.5 x 0.75"), Frame.Events[0].Base, 33750.f, 1e-2f);
				TestEqual(TEXT("outcome scale"), Frame.Events[0].OutcomeScale, 0.75f, 1e-6f);
				TestEqual(TEXT("scale 1.5 x 0.75"), Frame.Events[0].Scale, 1.125f, 1e-6f);
				TestEqual(TEXT("unchanged multiplier"), Frame.Events[0].MultAfter, 1.f, 1e-6f);
				TestEqual(TEXT("no multiplier gain"), Frame.Events[0].MultGain, 0.f, 1e-6f);
				TestFalse(TEXT("not loose cargo"), Frame.Events[0].bLooseCargo);
				TestEqualSensitive(TEXT("label names the cargo"), Frame.Events[0].Label, FString(TEXT("納品：冷凍便")));
			}
		});

		It("passes a delivery's outcome on to its event", [this]()
		{
			FScoreComboState State;
			FScoreDelivery Failed;
			Failed.bLooseCargo = false;
			Failed.Outcome = EDeliveryOutcome::Failed;
			FScoreDelivery Perfect;
			Perfect.bLooseCargo = false;
			Perfect.Outcome = EDeliveryOutcome::Perfect;
			FScoreDelivery Normal;
			Normal.bLooseCargo = false;
			const TArray<FScoreDelivery> Deliveries = { Failed, Perfect, Normal };
			FScoreStepInput Input = MakeInput();
			Input.Deliveries = Deliveries;
			const FScoreFrame Frame = ScoreCombo::Step(State, Input, 1.f / 60.f, P);

			if (TestEqual(TEXT("three events"), Frame.Events.Num(), 3))
			{
				TestTrue(TEXT("failed"), Frame.Events[0].Outcome == EDeliveryOutcome::Failed);
				TestEqual(TEXT("failed base"), Frame.Events[0].Base, 22500.f, 1e-2f);
				TestTrue(TEXT("perfect"), Frame.Events[1].Outcome == EDeliveryOutcome::Perfect);
				TestEqual(TEXT("perfect base"), Frame.Events[1].Base, 60000.f, 1e-2f);
				TestTrue(TEXT("normal"), Frame.Events[2].Outcome == EDeliveryOutcome::Normal);
				TestEqual(TEXT("normal base"), Frame.Events[2].Base, 30000.f, 1e-2f);
			}
		});

		It("a failed order that also crossed a gate pays only the failed scale", [this]()
		{
			FScoreComboState State;
			FScoreDelivery FailedAndGate;
			FailedAndGate.bLooseCargo = false;
			FailedAndGate.Outcome = EDeliveryOutcome::Failed;
			const TArray<FScoreDelivery> Deliveries = { FailedAndGate };
			FScoreStepInput Input = MakeInput();
			Input.Deliveries = Deliveries;
			const FScoreFrame Frame = ScoreCombo::Step(State, Input, 1.f / 60.f, P);

			if (TestEqual(TEXT("one event"), Frame.Events.Num(), 1))
			{
				TestEqual(TEXT("30000 x 0.75"), Frame.Events[0].Base, 22500.f, 1e-2f);
			}
		});

		It("pays a perfect order independently of six loose cargo in either order", [this]()
		{
			FScoreDelivery PerfectFrozen;
			PerfectFrozen.bLooseCargo = false;
			PerfectFrozen.CargoScale = 1.5f;
			PerfectFrozen.Outcome = EDeliveryOutcome::Perfect;
			const FScoreDelivery Loose;

			TArray<FScoreDelivery> OrderFirst = { PerfectFrozen };
			TArray<FScoreDelivery> OrderLast;
			for (int32 Index = 0; Index < 6; ++Index)
			{
				OrderFirst.Add(Loose);
				OrderLast.Add(Loose);
			}
			OrderLast.Add(PerfectFrozen);

			for (const TArray<FScoreDelivery>* Deliveries : { &OrderFirst, &OrderLast })
			{
				FScoreComboState State;
				FScoreStepInput Input = MakeInput();
				Input.Deliveries = *Deliveries;
				ScoreCombo::Step(State, Input, 1.f / 60.f, P);
				TestEqual(TEXT("loose pool"), State.Pool, 6000.0, 1e-3);
				TestEqual(TEXT("loose multiplier"), State.Mult, 2.5f, 1e-6f);
				TestEqual(TEXT("loose chain"), State.ChainCount, 6);
				TestEqual(TEXT("order paid immediately"), State.TotalScore, 90000.0, 1e-3);
				const TOptional<FScoreSettle> Settled = ScoreCombo::Settle(State, ESKKBSettleKind::Auto, P);
				if (TestTrue(TEXT("settled"), Settled.IsSet()))
				{
					TestEqual(TEXT("combo only"), Settled->Score, 15000.0, 1e-3);
					TestEqual(TEXT("combined total"), State.TotalScore, 105000.0, 1e-3);
				}
			}
		});

		It("does not refresh a running combo or expose an order to interruption", [this]()
		{
			FScoreDelivery PerfectOrder;
			PerfectOrder.bLooseCargo = false;
			PerfectOrder.CargoScale = 1.5f;
			PerfectOrder.Outcome = EDeliveryOutcome::Perfect;

			FScoreComboState State;
			FScoreStepInput LooseInput = MakeInput();
			LooseInput.Deliveries = OneDelivery;
			ScoreCombo::Step(State, LooseInput, 0.01f, P);
			State.ComboTimer = 1.f;
			const TArray<FScoreDelivery> OrderOnly = { PerfectOrder };
			FScoreStepInput OrderInput = MakeInput();
			OrderInput.Deliveries = OrderOnly;
			ScoreCombo::Step(State, OrderInput, 1.f / 60.f, P);
			TestEqual(TEXT("timer runs normally"), State.ComboTimer, 1.f - 1.f / 60.f, 1e-5f);
			P.InterruptPayoutRatio = 0.f;
			ScoreCombo::Settle(State, ESKKBSettleKind::Interrupt, P);
			TestEqual(TEXT("order survives"), State.TotalScore, 90000.0, 1e-3);
		});

		It("ten loose cargo in one chain pay 35,000", [this]()
		{
			FScoreComboState State;
			TArray<FScoreDelivery> Ten;
			for (int32 Index = 0; Index < 10; ++Index)
			{
				Ten.Add(FScoreDelivery());
			}
			FScoreStepInput Input = MakeInput();
			Input.Deliveries = Ten;
			ScoreCombo::Step(State, Input, 1.f / 60.f, P);
			const TOptional<FScoreSettle> Settled = ScoreCombo::Settle(State, ESKKBSettleKind::Auto, P);
			if (TestTrue(TEXT("settled"), Settled.IsSet()))
			{
				TestEqual(TEXT("10,000 x 3.5"), Settled->Score, 35000.0, 1e-3);
			}
		});
	});

	It("labels a delivery with its own word in place of the default one", [this]()
	{
		FScoreComboState State;
		FScoreDelivery Rush;
		Rush.bLooseCargo = false;
		Rush.CargoName = TEXT("Express");
		Rush.KindLabel = TEXT("Rushed");
		FScoreDelivery Plain;
		Plain.bLooseCargo = false;
		Plain.CargoName = TEXT("Express");
		const TArray<FScoreDelivery> Deliveries = { Rush, Plain };
		FScoreStepInput Input = MakeInput();
		Input.Deliveries = Deliveries;
		const FScoreFrame Frame = ScoreCombo::Step(State, Input, 1.f / 60.f, P);

		if (TestEqual(TEXT("two events"), Frame.Events.Num(), 2))
		{
			TestEqualSensitive(TEXT("its own word"), Frame.Events[0].Label, FString(TEXT("Rushed：Express")));
			TestEqualSensitive(TEXT("the default word without one"), Frame.Events[1].Label,
				ScoreCombo::LabelFor(ESKKBScoreEventKind::Delivery, false) + TEXT("：Express"));
		}
	});

	It("puts a same-step delivery in before the hit", [this]()
	{
		FScoreComboState State;
		FScoreStepInput Input = MakeInput();
		Input.Deliveries = OneDelivery;
		Input.bPlanetHit = true;
		const FScoreFrame Frame = ScoreCombo::Step(State, Input, 1.f / 60.f, P);

		TestEqual(TEXT("one event"), Frame.Events.Num(), 1);
		if (TestEqual(TEXT("one settle"), Frame.Settles.Num(), 1))
		{
			ExpectSettleKind(TEXT("interrupt settle"), Frame.Settles[0].Kind, ESKKBSettleKind::Interrupt);
			TestEqual(TEXT("delivery then interrupt: 1000 x 1.25"), Frame.Settles[0].Score, 1250.0, 1e-9);
		}
	});

	It("survives a long frame", [this]()
	{
		FScoreComboState State;
		ScoreCombo::EmitForDebug(State, ESKKBScoreEventKind::NearMiss, false, P);

		FScoreStepInput Input = MakeInput();
		Input.SpeedMs = 95.f;
		const FScoreFrame Frame = ScoreCombo::Step(State, Input, 100.f, P);
		if (TestEqual(TEXT("one settle"), Frame.Settles.Num(), 1))
		{
			ExpectSettleKind(TEXT("settle kind"), Frame.Settles[0].Kind, ESKKBSettleKind::Auto);
			TestEqual(TEXT("settle score"), Frame.Settles[0].Score, 250.0, 1e-9);
		}
		TestEqual(TEXT("total"), State.TotalScore, 6250.0, 1e-9);
		TestEqual(TEXT("energy capped"), State.Energy, 1000.0, 1e-9);
		TestFalse(TEXT("combo closed"), State.bComboActive);

		Input.SpeedMs = 0.f;
		const FScoreFrame Again = ScoreCombo::Step(State, Input, 1.f / 60.f, P);
		TestEqual(TEXT("no second settle"), Again.Settles.Num(), 0);
		TestEqual(TEXT("total unchanged"), State.TotalScore, 6250.0, 1e-9);
	});

	It("lets an expiry-step delivery extend the chain", [this]()
	{
		FScoreComboState State;
		ScoreCombo::EmitForDebug(State, ESKKBScoreEventKind::Delivery, false, P);

		const FScoreFrame Waiting = ScoreCombo::Step(State, MakeInput(), 2.99f, P);
		TestEqual(TEXT("no settle before the expiry step"), Waiting.Settles.Num(), 0);
		TestTrue(TEXT("still open"), State.bComboActive);

		FScoreStepInput Input = MakeInput();
		Input.Deliveries = OneDelivery;
		const FScoreFrame Frame = ScoreCombo::Step(State, Input, 0.02f, P);
		TestEqual(TEXT("the delivery keeps the combo open"), Frame.Settles.Num(), 0);
		TestEqual(TEXT("chain"), State.ChainCount, 2);
		TestEqual(TEXT("pool"), State.Pool, 2000.0, 1e-9);
		TestEqual(TEXT("mult"), State.Mult, 1.5f, 1e-6f);

		const TOptional<FScoreSettle> Settled = ScoreCombo::Settle(State, ESKKBSettleKind::Auto, P);
		TestTrue(TEXT("settled"), Settled.IsSet());
		if (Settled.IsSet())
		{
			TestEqual(TEXT("score"), Settled->Score, 3000.0, 1e-9);
		}
	});

	It("does not spend the window on an event step", [this]()
	{
		FScoreComboState State;
		ScoreCombo::EmitForDebug(State, ESKKBScoreEventKind::NearMiss, false, P);

		FScoreStepInput Input = MakeInput();
		Input.SpeedMs = 20.f;
		Input.TurnAmountDeg = 30.f;
		Input.TurnRateRatio = 1.f;
		const FScoreFrame Frame = ScoreCombo::Step(State, Input, 0.1f, P);
		TestEqual(TEXT("one sharp turn"), Frame.Events.Num(), 1);
		TestEqual(TEXT("timer untouched"), State.ComboTimer, 3.f, 1e-6f);
	});

	It("ignores Dt <= 0", [this]()
	{
		FScoreComboState State;
		FScoreStepInput Input = MakeInput();
		Input.Deliveries = OneDelivery;
		const FScoreFrame Frame = ScoreCombo::Step(State, Input, 0.f, P);

		TestEqual(TEXT("no events"), Frame.Events.Num(), 0);
		TestEqual(TEXT("no settles"), Frame.Settles.Num(), 0);
		TestEqual(TEXT("pool"), State.Pool, 0.0, 1e-9);
		TestEqual(TEXT("chain"), State.ChainCount, 0);
		TestFalse(TEXT("combo closed"), State.bComboActive);
		TestEqual(TEXT("total"), State.TotalScore, 0.0, 1e-9);
	});

	It("clears everything on reset", [this]()
	{
		FScoreComboState State;
		ScoreCombo::EmitForDebug(State, ESKKBScoreEventKind::Delivery, false, P);
		FScoreStepInput Input = MakeInput();
		Input.SpeedMs = 60.f;
		Input.bDrifting = true;
		ScoreCombo::Step(State, Input, 0.2f, P);
		State.LatchedBodyIds.Add(7);

		ScoreCombo::Reset(State);

		const FScoreComboState FreshState;
		TestEqual(TEXT("total"), State.TotalScore, FreshState.TotalScore, 1e-9);
		TestEqual(TEXT("energy"), State.Energy, FreshState.Energy, 1e-9);
		TestEqual(TEXT("pool"), State.Pool, FreshState.Pool, 1e-9);
		TestEqual(TEXT("mult"), State.Mult, FreshState.Mult, 1e-6f);
		TestEqual(TEXT("timer"), State.ComboTimer, FreshState.ComboTimer, 1e-6f);
		TestEqual(TEXT("combo active"), State.bComboActive, FreshState.bComboActive);
		TestEqual(TEXT("chain"), State.ChainCount, FreshState.ChainCount);
		TestEqual(TEXT("drift levels paid"), State.DriftLevelsPaid, FreshState.DriftLevelsPaid);
		TestEqual(TEXT("ride protection"), State.bRideProtected, FreshState.bRideProtected);
		TestEqual(TEXT("start energy granted"), State.bRoundEnergyGranted, FreshState.bRoundEnergyGranted);
		TestEqual(TEXT("afterburner lock"), State.bAfterburnerLocked, FreshState.bAfterburnerLocked);
		TestEqual(TEXT("turn accumulation"), State.SharpTurnAccumDeg, FreshState.SharpTurnAccumDeg, 1e-6f);
		TestEqual(TEXT("turn cooldown"), State.SharpTurnCooldown, FreshState.SharpTurnCooldown, 1e-6f);
		TestEqual(TEXT("latch set"), State.LatchedBodyIds.Num(), 0);
	});

	It("knob: a sharp turn that does not refresh", [this]()
	{
		FSKKBScoreParams Knob = MakeScoreTestParams();
		Knob.SharpTurn.bRefreshesWindow = false;

		FScoreComboState State;
		ScoreCombo::EmitForDebug(State, ESKKBScoreEventKind::NearMiss, false, Knob);
		FScoreStepInput Input = MakeInput();
		Input.SpeedMs = 20.f;
		Input.TurnAmountDeg = 30.f;
		Input.TurnRateRatio = 1.f;

		const FScoreFrame TurnFrame = ScoreCombo::Step(State, Input, 0.5f, Knob);
		TestEqual(TEXT("one sharp turn"), TurnFrame.Events.Num(), 1);
		TestEqual(TEXT("the window keeps counting"), State.ComboTimer, 2.5f, 1e-5f);

		const FScoreFrame WindowFrame = ScoreCombo::Step(State, MakeInput(), 2.5f, Knob);
		TestEqual(TEXT("the old window expires"), WindowFrame.Settles.Num(), 1);
		if (WindowFrame.Settles.Num() == 1)
		{
			ExpectSettleKind(TEXT("settle kind"), WindowFrame.Settles[0].Kind, ESKKBSettleKind::Auto);
		}

		FScoreComboState Closed;
		const FScoreFrame OpenFrame = ScoreCombo::Step(Closed, Input, 0.5f, Knob);
		TestEqual(TEXT("one sharp turn opens the combo"), OpenFrame.Events.Num(), 1);
		TestEqual(TEXT("a closed combo still gets the full window"), Closed.ComboTimer, 3.f, 1e-5f);
	});

	It("knob: interrupt payout", [this]()
	{
		FSKKBScoreParams Knob = MakeScoreTestParams();
		Knob.InterruptPayoutRatio = 0.5f;

		FScoreComboState Hit;
		ScoreCombo::EmitForDebug(Hit, ESKKBScoreEventKind::NearMiss, false, Knob);
		FScoreStepInput Input = MakeInput();
		Input.bPlanetHit = true;
		const FScoreFrame HitFrame = ScoreCombo::Step(Hit, Input, 1.f / 60.f, Knob);
		if (TestEqual(TEXT("one hit settle"), HitFrame.Settles.Num(), 1))
		{
			TestEqual(TEXT("half the pool"), HitFrame.Settles[0].Score, 125.0, 1e-9);
		}

		FScoreComboState Expired;
		ScoreCombo::EmitForDebug(Expired, ESKKBScoreEventKind::NearMiss, false, Knob);
		const FScoreFrame WindowFrame = ScoreCombo::Step(Expired, MakeInput(), 3.f, Knob);
		if (TestEqual(TEXT("one auto settle"), WindowFrame.Settles.Num(), 1))
		{
			TestEqual(TEXT("the auto settle pays in full"), WindowFrame.Settles[0].Score, 250.0, 1e-9);
		}
	});

	Describe("round start energy and the afterburner gate", [this]()
	{
		It("gives a third of the energy cap once, with no score, combo or event", [this]()
		{
			FScoreComboState State;
			ScoreCombo::GrantRoundStartEnergy(State, P);
			TestEqual(TEXT("energy is a third of the cap"), State.Energy, 1000.0 / 3.0, 1e-9);
			TestTrue(TEXT("granted"), State.bRoundEnergyGranted);
			TestEqual(TEXT("no score"), State.TotalScore, 0.0, 1e-9);
			TestFalse(TEXT("no combo"), State.bComboActive);
			TestEqual(TEXT("no pool"), State.Pool, 0.0, 1e-9);

			FSKKBScoreParams Defaults;
			FScoreComboState Real;
			ScoreCombo::GrantRoundStartEnergy(Real, Defaults);
			TestEqual(TEXT("30,000 / 3"), Real.Energy, 10000.0, 1e-9);
		});

		It("holding the key through the intro never starts the afterburner", [this]()
		{
			FScoreComboState State;
			TestFalse(TEXT("no energy yet: locked"), ScoreCombo::UpdateAfterburnerGate(State, true));
			ScoreCombo::GrantRoundStartEnergy(State, P);
			TestFalse(TEXT("energy granted but the key is still the old press"), ScoreCombo::UpdateAfterburnerGate(State, true));
			TestFalse(TEXT("released"), ScoreCombo::UpdateAfterburnerGate(State, false));
			TestTrue(TEXT("a new press starts it"), ScoreCombo::UpdateAfterburnerGate(State, true));
			TestTrue(TEXT("holding keeps it"), ScoreCombo::UpdateAfterburnerGate(State, true));
		});

		It("empty energy turns it off and only a release and a new press at one point restarts it", [this]()
		{
			FScoreComboState State;
			State.Energy = 50.0;
			TestTrue(TEXT("starts on a press"), ScoreCombo::UpdateAfterburnerGate(State, true));

			FScoreStepInput Burn = MakeInput();
			Burn.bBurning = true;
			ScoreCombo::Step(State, Burn, 1.f, P);
			TestEqual(TEXT("energy ran out"), State.Energy, 0.0, 1e-9);
			TestFalse(TEXT("held through the depletion: off"), ScoreCombo::UpdateAfterburnerGate(State, true));

			State.Energy = 1.0;
			TestFalse(TEXT("energy back but the key was never released"), ScoreCombo::UpdateAfterburnerGate(State, true));
			TestFalse(TEXT("released"), ScoreCombo::UpdateAfterburnerGate(State, false));
			TestTrue(TEXT("pressed again at one point"), ScoreCombo::UpdateAfterburnerGate(State, true));
		});

		It("a press with no energy does not unlock", [this]()
		{
			FScoreComboState State;
			State.Energy = 0.0;
			ScoreCombo::UpdateAfterburnerGate(State, false);
			TestFalse(TEXT("pressed at zero"), ScoreCombo::UpdateAfterburnerGate(State, true));
			State.Energy = 5.0;
			TestFalse(TEXT("still held"), ScoreCombo::UpdateAfterburnerGate(State, true));
		});

		It("a respawn in the same round keeps the energy and the depleted state", [this]()
		{
			FScoreComboState State;
			State.Energy = 0.0;
			State.bAfterburnerLocked = true;
			State.bAfterburnerKeyWasHeld = true;
			State.bRoundEnergyGranted = true;
			State.TotalScore = 500.0;
			ScoreCombo::EmitForDebug(State, ESKKBScoreEventKind::NearMiss, false, P);
			const double EnergyBefore = State.Energy;

			ScoreCombo::ResetKeepingEnergyState(State);

			TestEqual(TEXT("energy kept"), State.Energy, EnergyBefore, 1e-9);
			TestTrue(TEXT("lock kept"), State.bAfterburnerLocked);
			TestTrue(TEXT("key state kept"), State.bAfterburnerKeyWasHeld);
			TestTrue(TEXT("granted kept"), State.bRoundEnergyGranted);
			TestEqual(TEXT("score cleared"), State.TotalScore, 0.0, 1e-9);
			TestEqual(TEXT("pool cleared"), State.Pool, 0.0, 1e-9);
			TestFalse(TEXT("combo cleared"), State.bComboActive);
		});
	});

	Describe("expressway ride protection", [this]()
	{
		It("holds the countdown while riding and gives 3 s on the exit", [this]()
		{
			FScoreComboState State;
			ScoreCombo::EmitForDebug(State, ESKKBScoreEventKind::NearMiss, false, P);
			ScoreCombo::Step(State, MakeInput(), 2.f, P);
			TestEqual(TEXT("1 s left at the entry"), State.ComboTimer, 1.f, 1e-5f);

			FScoreStepInput Riding = MakeInput();
			Riding.bRiding = true;
			for (int32 Second = 0; Second < 4; ++Second)
			{
				const FScoreFrame Frame = ScoreCombo::Step(State, Riding, 1.f, P);
				TestEqual(TEXT("no settle while riding"), Frame.Settles.Num(), 0);
			}
			TestTrue(TEXT("still protected"), State.bRideProtected);
			TestEqual(TEXT("the countdown stood still"), State.ComboTimer, 1.f, 1e-5f);

			const FScoreFrame Exit = ScoreCombo::Step(State, MakeInput(), 1.f / 60.f, P);
			TestEqual(TEXT("no settle on the exit"), Exit.Settles.Num(), 0);
			TestEqual(TEXT("3 s on the exit"), State.ComboTimer, 3.f, 1e-5f);
			TestFalse(TEXT("protection ends"), State.bRideProtected);

			TestEqual(TEXT("2.9 s later still open"), ScoreCombo::Step(State, MakeInput(), 2.9f, P).Settles.Num(), 0);
			TestEqual(TEXT("then it settles"), ScoreCombo::Step(State, MakeInput(), 0.2f, P).Settles.Num(), 1);
		});

		It("gives no protection without a chain at the entry", [this]()
		{
			FScoreComboState State;
			FScoreStepInput Riding = MakeInput();
			Riding.bRiding = true;
			ScoreCombo::Step(State, Riding, 1.f / 60.f, P);
			TestFalse(TEXT("nothing to protect"), State.bRideProtected);

			ScoreCombo::EmitForDebug(State, ESKKBScoreEventKind::NearMiss, false, P);
			ScoreCombo::Step(State, Riding, 1.f, P);
			TestEqual(TEXT("a chain started mid-ride counts down normally"), State.ComboTimer, 2.f, 1e-5f);

			ScoreCombo::Step(State, MakeInput(), 1.f / 60.f, P);
			TestEqual(TEXT("the exit gives no new window"), State.ComboTimer, 2.f - 1.f / 60.f, 1e-4f);
		});

		It("a hit while protected settles, and the exit does not revive the pool", [this]()
		{
			FScoreComboState State;
			ScoreCombo::EmitForDebug(State, ESKKBScoreEventKind::NearMiss, false, P);
			FScoreStepInput Riding = MakeInput();
			Riding.bRiding = true;
			ScoreCombo::Step(State, Riding, 1.f, P);

			Riding.bPlanetHit = true;
			const FScoreFrame Hit = ScoreCombo::Step(State, Riding, 1.f / 60.f, P);
			TestEqual(TEXT("the hit settles"), Hit.Settles.Num(), 1);
			TestFalse(TEXT("combo closed"), State.bComboActive);

			const FScoreFrame Exit = ScoreCombo::Step(State, MakeInput(), 1.f / 60.f, P);
			TestEqual(TEXT("no second settle"), Exit.Settles.Num(), 0);
			TestFalse(TEXT("combo stays closed"), State.bComboActive);
			TestEqual(TEXT("timer stays empty"), State.ComboTimer, 0.f, 1e-6f);
		});
	});

	It("keeps each event in rules order before a hit", [this]()
	{
		FScoreComboState State;
		FScoreStepInput Hit = MakeInput();
		Hit.SpeedMs = 20.f;
		Hit.bDrifting = true;
		Hit.DriftLevel = 1;
		Hit.TurnAmountDeg = 30.f;
		Hit.TurnRateRatio = 1.f;
		Hit.Deliveries = OneDelivery;
		Hit.bPlanetHit = true;
		const FScoreFrame Frame = ScoreCombo::Step(State, Hit, 1.f / 60.f, P);

		if (TestEqual(TEXT("three events"), Frame.Events.Num(), 3))
		{
			ExpectEventKind(TEXT("drift first"), Frame.Events[0].Kind, ESKKBScoreEventKind::Drift);
			ExpectEventKind(TEXT("sharp turn second"), Frame.Events[1].Kind, ESKKBScoreEventKind::SharpTurn);
			ExpectEventKind(TEXT("delivery third"), Frame.Events[2].Kind, ESKKBScoreEventKind::Delivery);
		}
		if (TestEqual(TEXT("one settle"), Frame.Settles.Num(), 1))
		{
			ExpectSettleKind(TEXT("interrupt settle"), Frame.Settles[0].Kind, ESKKBSettleKind::Interrupt);
			TestEqual(TEXT("the settle pays all three events: 1600 x 1.75"), Frame.Settles[0].Score, 2800.0, 1e-9);
		}
	});
}

#endif
