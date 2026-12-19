#include "Misc/AutomationTest.h"

#include "Cargo/CargoReceiverComponent.h"
#include "Cargo/CargoReceiverSubsystem.h"
#include "Delivery/Orders/CargoTypeDefinition.h"
#include "Delivery/Orders/DeliveryOrder.h"
#include "Delivery/Orders/SeedRule.h"
#include "Delivery/Orders/TimeLimitRule.h"
#include "Delivery/Round/DeliveryTags.h"
#include "Delivery/SpecialCargoRun.h"
#include "Delivery/Tests/DeliveryTestWorld.h"
#include "Delivery/World/DeliverySite.h"
#include "EngineUtils.h"
#include "Flight/Game/SKKBGameState.h"
#include "GameRound/GameRoundClockComponent.h"
#include "Score/Tests/ScoreTestWorld.h"
#include "Ship/SKKBShipPawn.h"
#include "Ship/SKKBShipTuning.h"
#include "Stellar/Planet.h"
#include "Stellar/StellarSystemActor.h"
#include "Stellar/StellarSystemDefinition.h"

#if WITH_DEV_AUTOMATION_TESTS

BEGIN_DEFINE_SPEC(FSpecialCargoRunSpec, "SKKB.Delivery.SpecialCargoRun",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

	const FSpecialCargoSphere PickupSphere{ FVector(1000.0, 0.0, 0.0), 100.0 };

END_DEFINE_SPEC(FSpecialCargoRunSpec)

void FSpecialCargoRunSpec::Define()
{
	Describe("SegmentHitsSphere", [this]()
	{
		It("hits a sphere the segment passes through while both ends are outside", [this]()
		{
			TestTrue(TEXT("through"), SpecialCargoRun::SegmentHitsSphere(FVector(800.0, 0.0, 0.0), FVector(1200.0, 0.0, 0.0), PickupSphere));
		});

		It("misses a sphere the segment passes beside", [this]()
		{
			TestFalse(TEXT("beside"), SpecialCargoRun::SegmentHitsSphere(FVector(800.0, 200.0, 0.0), FVector(1200.0, 200.0, 0.0), PickupSphere));
		});

		It("misses a sphere beyond the segment's end", [this]()
		{
			TestFalse(TEXT("short"), SpecialCargoRun::SegmentHitsSphere(FVector(0.0, 0.0, 0.0), FVector(800.0, 0.0, 0.0), PickupSphere));
		});

		It("hits when a zero-length segment sits inside the sphere", [this]()
		{
			TestTrue(TEXT("inside"), SpecialCargoRun::SegmentHitsSphere(FVector(1050.0, 0.0, 0.0), FVector(1050.0, 0.0, 0.0), PickupSphere));
		});
	});
}

BEGIN_DEFINE_SPEC(FSpecialCargoRunSitesSpec, "SKKB.Delivery.SpecialCargoRun.Sites",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

	UWorld* World = nullptr;
	ASKKBGameState* GameState = nullptr;
	ASKKBShipPawn* Ship = nullptr;
	const FDeliveryPlaceRef PickupPlace = DeliveryTest::MakePlace(TEXT("PlanetA"));
	const FDeliveryPlaceRef TargetPlace = DeliveryTest::MakePlace(TEXT("planet-0"));

	void SpawnTargetPlanet() const
	{
		UStellarSystemDefinition* Definition = NewObject<UStellarSystemDefinition>(World, TargetPlace.SystemId);
		Definition->Orbits.AddDefaulted();
		Definition->Planets.AddDefaulted_GetRef().PlanetClass = APlanet::StaticClass();
		Definition->AssignMissingIds();
		const FTransform Where(FVector(0.0, 0.0, -5000.0));
		AStellarSystemActor* System = World->SpawnActorDeferred<AStellarSystemActor>(AStellarSystemActor::StaticClass(), Where);
		System->Definition = Definition;
		System->FinishSpawning(Where);
	}

	/** A 1500 cm capture sphere around a 1000 cm body, off the shared capture settings. */
	static void GiveCaptureSphere(APlanet& Planet)
	{
		Planet.CaptureSettings = nullptr;
		Planet.CaptureOverrides.bOverride_CaptureRadiusScale = true;
		Planet.CaptureOverrides.CaptureRadiusScale = 1.5f;
	}

	/** The system's bare planet has no mesh, so no radius: give it the 1000 cm engine sphere. */
	APlanet* SizeTargetPlanet() const
	{
		APlanet* Planet = AStellarSystemActor::FindPlanetInWorld(World, TargetPlace.SystemId, TargetPlace.PlanetId);
		UStaticMesh* Sphere = SKKBScoreTest::LoadEngineSphere();
		if (Planet && Sphere)
		{
			Planet->FindComponentByClass<UStaticMeshComponent>()->SetStaticMesh(Sphere);
			Planet->Scale = 1000.f / static_cast<float>(Sphere->GetBounds().SphereRadius);
			GiveCaptureSphere(*Planet);
		}
		return Planet;
	}

	/** What a ship of the default tuning makes of the planet's drop-off radius, before any neighbour is considered. */
	static float EnlargedRadiusCmOf(const APlanet& Planet)
	{
		const USKKBShipTuning* Numbers = GetDefault<USKKBShipTuning>();
		return DeliverySiteRadius::EnlargedRadiusCm(
			Planet.GetCaptureRadius(), Planet.GetCollisionRadiusCm(), Numbers->ModelRadiusM, Numbers->CollisionRadiusM);
	}

	ADeliverySite* FindSite(FOrderId Id, EDeliverySitePurpose Purpose) const
	{
		for (TActorIterator<ADeliverySite> It(World); It; ++It)
		{
			if (It->GetOrderId() == Id && It->GetPurpose() == Purpose && !It->IsActorBeingDestroyed())
			{
				return *It;
			}
		}
		return nullptr;
	}

	FOrderId AddCarryingOrder(const UCargoTypeDefinition* CargoType)
	{
		const FOrderId Id = GameState->GetOrderBoard()->Add(CargoType, PickupPlace, DeliveryTest::MakeShipArrival(TargetPlace.PlanetId));
		TestTrue(TEXT("picked up"), GameState->GetOrderBoard()->TryPickup(Id, Ship));
		return Id;
	}

	int32 CountDropoffSites(FOrderId Id) const
	{
		int32 Count = 0;
		for (TActorIterator<ADeliverySite> It(World); It; ++It)
		{
			Count += It->GetOrderId() == Id && It->GetPurpose() == EDeliverySitePurpose::Dropoff && !It->IsActorBeingDestroyed() ? 1 : 0;
		}
		return Count;
	}

END_DEFINE_SPEC(FSpecialCargoRunSitesSpec)

void FSpecialCargoRunSitesSpec::Define()
{
	BeforeEach([this]()
	{
		World = UWorld::CreateWorld(EWorldType::Game, false);
		World->InitializeActorsForPlay(FURL());
		GameState = World->SpawnActor<ASKKBGameState>(ASKKBGameState::StaticClass(), FTransform::Identity);
		if (!TestNotNull(TEXT("game state"), GameState))
		{
			return;
		}
		World->SetGameState(GameState);
		SpawnTargetPlanet();
		// A bare ship has no collision sphere, so planet contact logs this; the spec does not use contact.
		AddExpectedError(TEXT("planet contact disabled"), EAutomationExpectedMessageFlags::Contains, -1);
		Ship = World->SpawnActor<ASKKBShipPawn>(ASKKBShipPawn::StaticClass(), FTransform::Identity);
		if (TestNotNull(TEXT("ship"), Ship))
		{
			Ship->DispatchBeginPlay();
		}
		GameState->DispatchBeginPlay();
		GameState->GetGameRoundClock()->BeginRoundForTest(true, 0.f);
	});

	AfterEach([this]()
	{
		if (World)
		{
			World->DestroyWorld(false);
		}
		World = nullptr;
		GameState = nullptr;
		Ship = nullptr;
	});

	It("spawns the dropoff site of a seed order only once its rule can deliver", [this]()
	{
		UCargoTypeDefinition* SeedCargo = NewObject<UCargoTypeDefinition>(GetTransientPackage());
		USeedRule* Template = NewObject<USeedRule>(SeedCargo);
		Template->RequiredCargoCount = 2;
		SeedCargo->RuleTemplate = Template;
		UCargoReceiverSubsystem* Receivers = World->GetSubsystem<UCargoReceiverSubsystem>();
		if (!Ship || !TestNotNull(TEXT("receivers"), Receivers))
		{
			return;
		}

		const FOrderId Id = AddCarryingOrder(SeedCargo);
		TestEqual(TEXT("no dropoff at the pickup"), CountDropoffSites(Id), 0);

		const UCargoReceiverComponent* Receiver = NewObject<UCargoReceiverComponent>(GetTransientPackage());
		Receivers->OnAnyCargoReceived.Broadcast(*Receiver, FVector::ForwardVector);
		TestEqual(TEXT("no dropoff one short"), CountDropoffSites(Id), 0);
		Receivers->OnAnyCargoReceived.Broadcast(*Receiver, FVector::ForwardVector);
		TestEqual(TEXT("one dropoff once met"), CountDropoffSites(Id), 1);
		Receivers->OnAnyCargoReceived.Broadcast(*Receiver, FVector::ForwardVector);
		TestEqual(TEXT("still one dropoff"), CountDropoffSites(Id), 1);
	});

	It("hides the dropoff site again when a met seed order is dropped and picked up again", [this]()
	{
		UCargoTypeDefinition* SeedCargo = NewObject<UCargoTypeDefinition>(GetTransientPackage());
		USeedRule* Template = NewObject<USeedRule>(SeedCargo);
		Template->RequiredCargoCount = 1;
		SeedCargo->RuleTemplate = Template;
		UCargoReceiverSubsystem* Receivers = World->GetSubsystem<UCargoReceiverSubsystem>();
		if (!Ship || !TestNotNull(TEXT("receivers"), Receivers))
		{
			return;
		}
		const FOrderId Id = AddCarryingOrder(SeedCargo);
		const UCargoReceiverComponent* Receiver = NewObject<UCargoReceiverComponent>(GetTransientPackage());
		Receivers->OnAnyCargoReceived.Broadcast(*Receiver, FVector::ForwardVector);
		TestEqual(TEXT("one dropoff once met"), CountDropoffSites(Id), 1);

		TestTrue(TEXT("dropped"), GameState->GetOrderBoard()->ReturnToOffered(Id, Ship));
		TestTrue(TEXT("picked up again"), GameState->GetOrderBoard()->TryPickup(Id, Ship));
		TestEqual(TEXT("no dropoff after the second pickup"), CountDropoffSites(Id), 0);
	});

	It("spawns the dropoff site of a special cargo without a rule at the pickup", [this]()
	{
		if (!Ship)
		{
			return;
		}
		UCargoTypeDefinition* PlainCargo = NewObject<UCargoTypeDefinition>(GetTransientPackage());
		const FOrderId Id = AddCarryingOrder(PlainCargo);
		TestEqual(TEXT("one dropoff at the pickup"), CountDropoffSites(Id), 1);
	});

	It("spawns the dropoff site of a special cargo with a time limit rule at the pickup", [this]()
	{
		if (!Ship)
		{
			return;
		}
		UCargoTypeDefinition* TimedCargo = NewObject<UCargoTypeDefinition>(GetTransientPackage());
		TimedCargo->RuleTemplate = NewObject<UTimeLimitRule>(TimedCargo);
		const FOrderId Id = AddCarryingOrder(TimedCargo);
		TestEqual(TEXT("one dropoff at the pickup"), CountDropoffSites(Id), 1);
	});

	It("spawns no dropoff site for a seed order one cargo short", [this]()
	{
		UCargoTypeDefinition* SeedCargo = NewObject<UCargoTypeDefinition>(GetTransientPackage());
		USeedRule* Template = NewObject<USeedRule>(SeedCargo);
		Template->RequiredCargoCount = 5;
		SeedCargo->RuleTemplate = Template;
		UCargoReceiverSubsystem* Receivers = World->GetSubsystem<UCargoReceiverSubsystem>();
		if (!Ship || !TestNotNull(TEXT("receivers"), Receivers))
		{
			return;
		}
		const FOrderId Id = AddCarryingOrder(SeedCargo);
		const UCargoReceiverComponent* Receiver = NewObject<UCargoReceiverComponent>(GetTransientPackage());
		for (int32 Index = 0; Index < Template->RequiredCargoCount - 1; ++Index)
		{
			Receivers->OnAnyCargoReceived.Broadcast(*Receiver, FVector::ForwardVector);
		}
		TestEqual(TEXT("no dropoff one short"), CountDropoffSites(Id), 0);
	});

	It("enlarges the dropoff site of a planet with no neighbour and keeps the capture radius as its original", [this]()
	{
		APlanet* Planet = SizeTargetPlanet();
		if (!Ship || !TestNotNull(TEXT("planet"), Planet))
		{
			return;
		}
		const float CaptureRadiusCm = Planet->GetCaptureRadius();
		TestTrue(TEXT("the planet can capture"), CaptureRadiusCm > 0.f);
		const FOrderId Id = AddCarryingOrder(NewObject<UCargoTypeDefinition>(GetTransientPackage()));
		const ADeliverySite* Site = FindSite(Id, EDeliverySitePurpose::Dropoff);
		if (TestNotNull(TEXT("site"), Site))
		{
			TestEqual(TEXT("original radius"), Site->GetOriginalRadiusCm(), CaptureRadiusCm);
			TestTrue(TEXT("enlarged"), Site->GetRadiusCm() > CaptureRadiusCm);
			TestEqual(TEXT("applied radius"), Site->GetRadiusCm(), EnlargedRadiusCmOf(*Planet), 0.01f);
		}
	});

	It("gives a dropoff site half the gap to a neighbour's capture sphere when the enlarged radius would take more", [this]()
	{
		APlanet* Planet = SizeTargetPlanet();
		APlanet* Neighbour = SKKBScoreTest::SpawnScoreTestPlanet(World, FVector::ZeroVector, 1000.f);
		if (!Ship || !TestNotNull(TEXT("planet"), Planet) || !TestNotNull(TEXT("neighbour"), Neighbour))
		{
			return;
		}
		GiveCaptureSphere(*Neighbour);
		const float CaptureRadiusCm = Planet->GetCaptureRadius();
		constexpr float GapCm = 400.f;
		TestTrue(TEXT("the enlarged radius takes more than half the gap"), EnlargedRadiusCmOf(*Planet) > CaptureRadiusCm + 0.5f * GapCm);
		const double CentreDistanceCm = CaptureRadiusCm + GapCm + Neighbour->GetCaptureRadius();
		Neighbour->SetActorLocation(Planet->GetActorLocation() + FVector(CentreDistanceCm, 0.0, 0.0));
		TestEqual(TEXT("the planets' least distance is the current one without an orbit"),
			Planet->GetMinimumCentreDistanceCm(*Neighbour), CentreDistanceCm, 0.01);

		const FOrderId Id = AddCarryingOrder(NewObject<UCargoTypeDefinition>(GetTransientPackage()));
		const ADeliverySite* Site = FindSite(Id, EDeliverySitePurpose::Dropoff);
		if (TestNotNull(TEXT("site"), Site))
		{
			TestEqual(TEXT("original radius"), Site->GetOriginalRadiusCm(), CaptureRadiusCm);
			TestEqual(TEXT("applied radius"), Site->GetRadiusCm(), CaptureRadiusCm + 0.5f * GapCm, 0.01f);
		}
	});

	It("never enlarges a pickup site", [this]()
	{
		APlanet* Planet = SizeTargetPlanet();
		if (!Ship || !TestNotNull(TEXT("planet"), Planet))
		{
			return;
		}
		const float CaptureRadiusCm = Planet->GetCaptureRadius();
		TestTrue(TEXT("the dropoff of this planet would be enlarged"), EnlargedRadiusCmOf(*Planet) > CaptureRadiusCm);
		const FOrderId Id = GameState->GetOrderBoard()->Add(
			NewObject<UCargoTypeDefinition>(GetTransientPackage()), TargetPlace, DeliveryTest::MakeShipArrival(TEXT("planet-9")));
		const ADeliverySite* Site = FindSite(Id, EDeliverySitePurpose::Pickup);
		if (TestNotNull(TEXT("site"), Site))
		{
			TestEqual(TEXT("original radius"), Site->GetOriginalRadiusCm(), CaptureRadiusCm);
			TestEqual(TEXT("applied radius"), Site->GetRadiusCm(), CaptureRadiusCm);
		}
	});
}

BEGIN_DEFINE_SPEC(FPlanetSpacingSpec, "SKKB.Delivery.PlanetSpacing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

	UWorld* World = nullptr;

END_DEFINE_SPEC(FPlanetSpacingSpec)

void FPlanetSpacingSpec::Define()
{
	BeforeEach([this]()
	{
		World = UWorld::CreateWorld(EWorldType::Game, false);
		World->InitializeActorsForPlay(FURL());
	});

	AfterEach([this]()
	{
		World->DestroyWorld(false);
		World = nullptr;
	});

	// Two drop-offs stay apart by rule as long as these spheres do.
	for (const TCHAR* Name : { TEXT("DA_StellarSystem_Home"), TEXT("DA_StellarSystem_Dense"), TEXT("DA_StellarSystem_Sparse") })
	{
		It(FString::Printf(TEXT("keeps the capture spheres of %s apart over every orbit"), Name), [this, Name]()
		{
			UStellarSystemDefinition* Definition = LoadObject<UStellarSystemDefinition>(nullptr, *FString::Printf(TEXT("/Game/Stellar/%s.%s"), Name, Name));
			if (!TestNotNull(TEXT("definition"), Definition))
			{
				return;
			}
			AStellarSystemActor* System = World->SpawnActorDeferred<AStellarSystemActor>(AStellarSystemActor::StaticClass(), FTransform::Identity);
			System->Definition = Definition;
			System->FinishSpawning(FTransform::Identity);

			TArray<TObjectPtr<APlanet>> Planets;
			System->GetPlanets().GenerateValueArray(Planets);
			TestEqual(TEXT("every planet is built"), Planets.Num(), Definition->Planets.Num());
			for (int32 First = 0; First < Planets.Num(); ++First)
			{
				const APlanet& Planet = *Planets[First];
				TestTrue(FString::Printf(TEXT("%s can capture"), *Planet.PlanetId.ToString()), Planet.CanCapture());
				for (int32 Second = First + 1; Second < Planets.Num(); ++Second)
				{
					const APlanet& Other = *Planets[Second];
					const double GapCm = Planet.GetMinimumCentreDistanceCm(Other) - Planet.GetCaptureRadius() - Other.GetCaptureRadius();
					TestTrue(FString::Printf(TEXT("%s and %s: gap %.0f cm"), *Planet.PlanetId.ToString(), *Other.PlanetId.ToString(), GapCm), GapCm >= 0.0);
				}
			}
		});
	}
}

#endif
