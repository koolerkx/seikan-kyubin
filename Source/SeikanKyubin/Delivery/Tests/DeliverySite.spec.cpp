#include "Misc/AutomationTest.h"

#include "Delivery/Orders/CargoTypeDefinition.h"
#include "Components/StaticMeshComponent.h"
#include "Delivery/Orders/DeliveryOrder.h"
#include "Delivery/Presentation/DeliverySiteLook.h"
#include "Delivery/Round/DeliveryTags.h"
#include "Delivery/Ship/CargoHoldComponent.h"
#include "Delivery/Tests/DeliveryTestWorld.h"
#include "Delivery/World/DeliverySite.h"
#include "GameFramework/DefaultPawn.h"

#if WITH_DEV_AUTOMATION_TESTS

BEGIN_DEFINE_SPEC(FDeliverySiteSpec, "SKKB.Delivery.Site",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

	UWorld* World = nullptr;
	DeliveryTest::FRound Round;
	APawn* Ship = nullptr;
	TArray<FDeliveryFact> Facts;
	FOrderId CarriedId;

	const FDeliveryPlaceRef PickupPlace = DeliveryTest::MakePlace(TEXT("PlanetA"));
	const FDeliveryPlaceRef DropoffPlace = DeliveryTest::MakePlace(TEXT("PlanetB"));
	const FVector SiteCentre = FVector(1000.0, 0.0, 0.0);
	const float SiteRadiusCm = 100.f;

	FOrderId AddOrder()
	{
		return Round.Board->Add(nullptr, PickupPlace,DeliveryTest::MakeShipArrival(DropoffPlace.PlanetId));
	}

	UDeliverySiteLook* MakeLook()
	{
		UDeliverySiteLook* Look = NewObject<UDeliverySiteLook>(GetTransientPackage());
		Look->Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/EngineMeshes/Sphere.Sphere"));
		return Look;
	}

	FOrderId AddOrderWithLook(UDeliverySiteLook* Look)
	{
		UCargoTypeDefinition* CargoType = NewObject<UCargoTypeDefinition>(GetTransientPackage());
		CargoType->SiteLook = Look;
		return Round.Board->Add(CargoType, PickupPlace, DeliveryTest::MakeShipArrival(DropoffPlace.PlanetId));
	}

	void ExpectShell(const ADeliverySite& Site, const UDeliverySiteLook& Look, const FLinearColor& Color)
	{
		const UStaticMeshComponent* Shell = Site.GetShell();
		if (!TestNotNull(TEXT("shell"), Shell))
		{
			return;
		}
		TestTrue(TEXT("shell visible"), Shell->IsVisible());
		TestTrue(TEXT("shell mesh"), Shell->GetStaticMesh() == Look.Mesh);
		TestEqual(TEXT("shell radius"), Shell->Bounds.BoxExtent.X, static_cast<double>(SiteRadiusCm), 1.0);
		const TArray<float>& Data = Shell->GetCustomPrimitiveData().Data;
		if (TestTrue(TEXT("shell colour and fade set"), Data.Num() >= 4))
		{
			TestTrue(TEXT("shell colour"), FLinearColor(Data[0], Data[1], Data[2]).Equals(Color));
			TestEqual(TEXT("shell fade"), Data[3], 1.f);
		}
	}

	static double ShellRadius(const ADeliverySite& Site)
	{
		return Site.GetShell()->Bounds.BoxExtent.X;
	}

	static float ShellFade(const ADeliverySite& Site)
	{
		const TArray<float>& Data = Site.GetShell()->GetCustomPrimitiveData().Data;
		return Data.Num() >= 4 ? Data[3] : -1.f;
	}

	ADeliverySite* SpawnSiteWithLook(const UDeliverySiteLook*& OutLook)
	{
		UDeliverySiteLook* Look = MakeLook();
		OutLook = Look;
		return Look->Mesh ? SpawnSite(EDeliverySitePurpose::Pickup, AddOrderWithLook(Look)) : nullptr;
	}

	ADeliverySite* SpawnSite(EDeliverySitePurpose Purpose, FOrderId OrderId)
	{
		ADeliverySite* Site = World->SpawnActor<ADeliverySite>(ADeliverySite::StaticClass(), FTransform(SiteCentre));
		if (Site)
		{
			const FDeliveryPlaceRef& Place = Purpose == EDeliverySitePurpose::Pickup ? PickupPlace : DropoffPlace;
			Site->Initialize(Purpose, SiteRadiusCm, OrderId, Place, Round.Board, Round.Router);
		}
		return Site;
	}

	/** A Dropoff site for a carried order whose radius was enlarged from SiteRadiusCm to AppliedRadiusCm. */
	ADeliverySite* SpawnEnlargedDropoff(FOrderId Id, float AppliedRadiusCm)
	{
		ADeliverySite* Site = World->SpawnActor<ADeliverySite>(ADeliverySite::StaticClass(), FTransform(SiteCentre));
		if (Site)
		{
			Site->Initialize(EDeliverySitePurpose::Dropoff, AppliedRadiusCm, Id, DropoffPlace, Round.Board, Round.Router, SiteRadiusCm);
		}
		return Site;
	}

	int32 CountFacts(const FGameplayTag& Type) const
	{
		return Facts.FilterByPredicate([&Type](const FDeliveryFact& Fact) { return Fact.Type == Type; }).Num();
	}

	void MoveShipTo(const FVector& Location)
	{
		Ship->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
	}

	EOrderState StateOf(FOrderId Id) const
	{
		const UDeliveryOrder* Order = Round.Board->FindOrder(Id);
		return Order ? Order->GetState() : EOrderState::Completed;
	}

	void ExpectState(const TCHAR* What, FOrderId Id, EOrderState Expected)
	{
		TestEqual(What, static_cast<int32>(StateOf(Id)), static_cast<int32>(Expected));
	}

	bool HasFact(const FGameplayTag& Type) const
	{
		return Facts.ContainsByPredicate([&Type](const FDeliveryFact& Fact) { return Fact.Type == Type; });
	}

END_DEFINE_SPEC(FDeliverySiteSpec)

void FDeliverySiteSpec::Define()
{
	BeforeEach([this]()
	{
		Facts.Reset();
		World = UWorld::CreateWorld(EWorldType::Game, false);
		Round = DeliveryTest::SpawnRound(World);
		Ship = World ? World->SpawnActor<ADefaultPawn>(ADefaultPawn::StaticClass(), FTransform::Identity) : nullptr;
		if (TestNotNull(TEXT("events"), Round.Events) && TestNotNull(TEXT("ship"), Ship))
		{
			Round.Events->OnFact.AddLambda([this](const FDeliveryFact& Fact) { Facts.Add(Fact); });
		}
	});

	AfterEach([this]()
	{
		if (World)
		{
			World->DestroyWorld(false);
		}
		World = nullptr;
		Round = {};
		Ship = nullptr;
		Facts.Reset();
	});

	It("a Pickup site reports a ship inside its sphere to the board", [this]()
	{
		const FOrderId Id = AddOrder();
		ADeliverySite* Site = SpawnSite(EDeliverySitePurpose::Pickup, Id);
		if (!TestNotNull(TEXT("site"), Site))
		{
			return;
		}
		MoveShipTo(SiteCentre + FVector(50.0, 0.0, 0.0));
		Site->CheckShipArrival(*Ship);
		ExpectState(TEXT("state"), Id, EOrderState::Carrying);
		TestTrue(TEXT("picked up fact"), HasFact(DeliveryTags::CargoPickedUp));
	});

	It("a Pickup site does not report a ship whose cargo hold is full", [this]()
	{
		UCargoTypeDefinition* SpecialCargo = NewObject<UCargoTypeDefinition>(GetTransientPackage());
		SpecialCargo->SlotTag = DeliveryTags::CargoSlotSpecial;
		UCargoHoldComponent* Hold = DeliveryTest::AddComponent<UCargoHoldComponent>(*Ship);
		Hold->Load(SpecialCargo, FOrderId{ 999 }, PickupPlace);
		const FOrderId Id = Round.Board->Add(SpecialCargo, PickupPlace, DeliveryTest::MakeShipArrival(DropoffPlace.PlanetId));
		ADeliverySite* Site = SpawnSite(EDeliverySitePurpose::Pickup, Id);
		if (!TestNotNull(TEXT("site"), Site))
		{
			return;
		}
		MoveShipTo(SiteCentre);
		Site->CheckShipArrival(*Ship);
		ExpectState(TEXT("state"), Id, EOrderState::Offered);
		TestFalse(TEXT("picked up fact"), HasFact(DeliveryTags::CargoPickedUp));
	});

	It("a Pickup site ignores a ship outside its sphere", [this]()
	{
		const FOrderId Id = AddOrder();
		ADeliverySite* Site = SpawnSite(EDeliverySitePurpose::Pickup, Id);
		if (!TestNotNull(TEXT("site"), Site))
		{
			return;
		}
		MoveShipTo(SiteCentre + FVector(0.0, 500.0, 0.0));
		Site->CheckShipArrival(*Ship);
		ExpectState(TEXT("state"), Id, EOrderState::Offered);
	});

	It("a Dropoff site reports a ship that flies through its sphere in one step to the router", [this]()
	{
		const FOrderId Id = AddOrder();
		Round.Board->TryPickup(Id, Ship);
		ADeliverySite* Site = SpawnSite(EDeliverySitePurpose::Dropoff, Id);
		if (!TestNotNull(TEXT("site"), Site))
		{
			return;
		}
		MoveShipTo(SiteCentre - FVector(300.0, 0.0, 0.0));
		Site->CheckShipArrival(*Ship);
		ExpectState(TEXT("before"), Id, EOrderState::Carrying);

		MoveShipTo(SiteCentre + FVector(300.0, 0.0, 0.0));
		Site->CheckShipArrival(*Ship);
		TestNull(TEXT("order completed and removed"), Round.Board->FindOrder(Id));
		TestTrue(TEXT("delivered fact"), HasFact(DeliveryTags::CargoDelivered));
	});

	It("a Dropoff site does not deliver an order that is not carried", [this]()
	{
		const FOrderId Id = AddOrder();
		ADeliverySite* Site = SpawnSite(EDeliverySitePurpose::Dropoff, Id);
		if (!TestNotNull(TEXT("site"), Site))
		{
			return;
		}
		MoveShipTo(SiteCentre);
		Site->CheckShipArrival(*Ship);
		ExpectState(TEXT("state"), Id, EOrderState::Offered);
		TestFalse(TEXT("delivered fact"), HasFact(DeliveryTags::CargoDelivered));
	});

	It("a site tests only the ship's location after ForgetShipLocation", [this]()
	{
		const FOrderId Id = AddOrder();
		ADeliverySite* Site = SpawnSite(EDeliverySitePurpose::Pickup, Id);
		if (!TestNotNull(TEXT("site"), Site))
		{
			return;
		}
		MoveShipTo(SiteCentre - FVector(300.0, 0.0, 0.0));
		Site->CheckShipArrival(*Ship);
		Site->ForgetShipLocation();
		MoveShipTo(SiteCentre + FVector(300.0, 0.0, 0.0));
		Site->CheckShipArrival(*Ship);
		ExpectState(TEXT("state"), Id, EOrderState::Offered);
	});

	It("a Pickup site shows its cargo type's shell as large as its sphere in the pickup colour", [this]()
	{
		UDeliverySiteLook* Look = MakeLook();
		if (!TestNotNull(TEXT("sphere mesh"), Look->Mesh.Get()))
		{
			return;
		}
		ADeliverySite* Site = SpawnSite(EDeliverySitePurpose::Pickup, AddOrderWithLook(Look));
		if (TestNotNull(TEXT("site"), Site))
		{
			ExpectShell(*Site, *Look, Look->PickupColor);
		}
	});

	It("a Dropoff site shows its cargo type's shell in the drop-off colour", [this]()
	{
		UDeliverySiteLook* Look = MakeLook();
		const FOrderId Id = AddOrderWithLook(Look);
		Round.Board->TryPickup(Id, Ship);
		ADeliverySite* Site = SpawnSite(EDeliverySitePurpose::Dropoff, Id);
		if (TestNotNull(TEXT("site"), Site))
		{
			ExpectShell(*Site, *Look, Look->DropoffColor);
		}
	});

	It("a site whose cargo type has no SiteLook hides its shell", [this]()
	{
		ADeliverySite* Site = SpawnSite(EDeliverySitePurpose::Pickup, AddOrder());
		if (TestNotNull(TEXT("site"), Site))
		{
			TestFalse(TEXT("shell visible"), Site->GetShell()->IsVisible());
		}
	});

	It("an appearing site grows its shell from the given radius to its sphere while it fades in", [this]()
	{
		const UDeliverySiteLook* Look = nullptr;
		ADeliverySite* Site = SpawnSiteWithLook(Look);
		if (!TestNotNull(TEXT("site"), Site))
		{
			return;
		}
		Site->Appear(40.f);
		TestEqual(TEXT("start radius"), ShellRadius(*Site), 40.0, 1.0);
		TestEqual(TEXT("start fade"), ShellFade(*Site), 0.f);

		Site->Tick(Look->AppearDurationS * 0.5f);
		TestTrue(TEXT("midway radius"), ShellRadius(*Site) > 40.0 && ShellRadius(*Site) < SiteRadiusCm);
		TestEqual(TEXT("midway fade"), ShellFade(*Site), 0.5f, 0.01f);

		Site->Tick(Look->AppearDurationS * 0.5f);
		TestEqual(TEXT("end radius"), ShellRadius(*Site), static_cast<double>(SiteRadiusCm), 1.0);
		TestEqual(TEXT("end fade"), ShellFade(*Site), 1.f);
	});

	It("an appearing site reports a ship inside its sphere before its shell reaches the sphere", [this]()
	{
		const UDeliverySiteLook* Look = nullptr;
		ADeliverySite* Site = SpawnSiteWithLook(Look);
		if (!TestNotNull(TEXT("site"), Site))
		{
			return;
		}
		Site->Appear(40.f);
		MoveShipTo(SiteCentre + FVector(80.0, 0.0, 0.0));
		Site->CheckShipArrival(*Ship);
		TestTrue(TEXT("picked up fact"), HasFact(DeliveryTags::CargoPickedUp));
	});

	It("a dismissed site no longer reports a ship", [this]()
	{
		const UDeliverySiteLook* Look = nullptr;
		ADeliverySite* Site = SpawnSiteWithLook(Look);
		if (!TestNotNull(TEXT("site"), Site))
		{
			return;
		}
		Site->Dismiss(EDeliverySiteDismissal::Dropped);
		MoveShipTo(SiteCentre);
		Site->CheckShipArrival(*Ship);
		TestFalse(TEXT("picked up fact"), HasFact(DeliveryTags::CargoPickedUp));
	});

	It("a successful dismissal grows the shell to SuccessRadiusScale, fades it after the hold and destroys the site", [this]()
	{
		const UDeliverySiteLook* Look = nullptr;
		ADeliverySite* Site = SpawnSiteWithLook(Look);
		if (!TestNotNull(TEXT("site"), Site))
		{
			return;
		}
		const float DurationS = Look->SuccessDurationS;
		Site->Dismiss(EDeliverySiteDismissal::Success);

		Site->Tick(DurationS * Look->SuccessHoldShare);
		TestEqual(TEXT("fade at the end of the hold"), ShellFade(*Site), 1.f);
		TestTrue(TEXT("growing"), ShellRadius(*Site) > SiteRadiusCm);

		Site->Tick(DurationS * (0.95f - Look->SuccessHoldShare));
		TestEqual(TEXT("near final radius"), ShellRadius(*Site), static_cast<double>(SiteRadiusCm * Look->SuccessRadiusScale), 2.0);
		TestTrue(TEXT("fading"), ShellFade(*Site) > 0.f && ShellFade(*Site) < 0.1f);
		TestTrue(TEXT("alive before the end"), IsValid(Site));

		Site->Tick(DurationS * 0.05f);
		TestFalse(TEXT("destroyed at the end"), IsValid(Site));
	});

	It("a dropped dismissal fades the shell at its size and destroys the site", [this]()
	{
		const UDeliverySiteLook* Look = nullptr;
		ADeliverySite* Site = SpawnSiteWithLook(Look);
		if (!TestNotNull(TEXT("site"), Site))
		{
			return;
		}
		Site->Dismiss(EDeliverySiteDismissal::Dropped);
		Site->Tick(Look->DroppedDurationS * 0.5f);
		TestEqual(TEXT("radius"), ShellRadius(*Site), static_cast<double>(SiteRadiusCm), 1.0);
		TestEqual(TEXT("midway fade"), ShellFade(*Site), 0.5f, 0.01f);
		TestTrue(TEXT("alive before the end"), IsValid(Site));

		Site->Tick(Look->DroppedDurationS * 0.5f);
		TestFalse(TEXT("destroyed at the end"), IsValid(Site));
	});

	Describe("an enlarged drop-off radius", [this]()
	{
		const float AppliedRadiusCm = 300.f;

		BeforeEach([this]()
		{
			CarriedId = AddOrder();
			Round.Board->TryPickup(CarriedId, Ship);
		});

		It("exposes the original radius, the applied radius and the purpose", [this, AppliedRadiusCm]()
		{
			ADeliverySite* Site = SpawnEnlargedDropoff(CarriedId, AppliedRadiusCm);
			if (!TestNotNull(TEXT("site"), Site))
			{
				return;
			}
			TestEqual(TEXT("original radius"), Site->GetOriginalRadiusCm(), SiteRadiusCm);
			TestEqual(TEXT("applied radius"), Site->GetRadiusCm(), AppliedRadiusCm);
			TestTrue(TEXT("purpose"), Site->GetPurpose() == EDeliverySitePurpose::Dropoff);
		});

		It("keeps the applied radius as the original one when no original is given", [this]()
		{
			ADeliverySite* Site = SpawnSite(EDeliverySitePurpose::Dropoff, CarriedId);
			if (TestNotNull(TEXT("site"), Site))
			{
				TestEqual(TEXT("original radius"), Site->GetOriginalRadiusCm(), SiteRadiusCm);
				TestEqual(TEXT("applied radius"), Site->GetRadiusCm(), SiteRadiusCm);
			}
		});

		It("delivers a ship at the centre", [this, AppliedRadiusCm]()
		{
			ADeliverySite* Site = SpawnEnlargedDropoff(CarriedId, AppliedRadiusCm);
			if (!TestNotNull(TEXT("site"), Site))
			{
				return;
			}
			MoveShipTo(SiteCentre);
			Site->CheckShipArrival(*Ship);
			TestEqual(TEXT("delivered facts"), CountFacts(DeliveryTags::CargoDelivered), 1);
		});

		It("delivers a ship that grazes inside the new band, which the original radius would miss", [this, AppliedRadiusCm]()
		{
			ADeliverySite* Site = SpawnEnlargedDropoff(CarriedId, AppliedRadiusCm);
			if (!TestNotNull(TEXT("site"), Site))
			{
				return;
			}
			MoveShipTo(SiteCentre + FVector(0.0, 250.0, 0.0));
			Site->CheckShipArrival(*Ship);
			TestEqual(TEXT("delivered facts"), CountFacts(DeliveryTags::CargoDelivered), 1);
		});

		It("does not deliver a ship just outside the applied radius", [this, AppliedRadiusCm]()
		{
			ADeliverySite* Site = SpawnEnlargedDropoff(CarriedId, AppliedRadiusCm);
			if (!TestNotNull(TEXT("site"), Site))
			{
				return;
			}
			MoveShipTo(SiteCentre + FVector(0.0, AppliedRadiusCm + 10.0, 0.0));
			Site->CheckShipArrival(*Ship);
			ExpectState(TEXT("state"), CarriedId, EOrderState::Carrying);
			TestEqual(TEXT("delivered facts"), CountFacts(DeliveryTags::CargoDelivered), 0);
		});

		It("delivers a ship that crosses the new band in one frame", [this, AppliedRadiusCm]()
		{
			ADeliverySite* Site = SpawnEnlargedDropoff(CarriedId, AppliedRadiusCm);
			if (!TestNotNull(TEXT("site"), Site))
			{
				return;
			}
			MoveShipTo(SiteCentre + FVector(-5000.0, 250.0, 0.0));
			Site->CheckShipArrival(*Ship);
			ExpectState(TEXT("before"), CarriedId, EOrderState::Carrying);
			MoveShipTo(SiteCentre + FVector(5000.0, 250.0, 0.0));
			Site->CheckShipArrival(*Ship);
			TestEqual(TEXT("delivered facts"), CountFacts(DeliveryTags::CargoDelivered), 1);
		});

		It("delivers a route through the original radius as before", [this, AppliedRadiusCm]()
		{
			ADeliverySite* Site = SpawnEnlargedDropoff(CarriedId, AppliedRadiusCm);
			if (!TestNotNull(TEXT("site"), Site))
			{
				return;
			}
			MoveShipTo(SiteCentre + FVector(-300.0, 50.0, 0.0));
			Site->CheckShipArrival(*Ship);
			MoveShipTo(SiteCentre + FVector(300.0, 50.0, 0.0));
			Site->CheckShipArrival(*Ship);
			TestEqual(TEXT("delivered facts"), CountFacts(DeliveryTags::CargoDelivered), 1);
		});

		It("does not reward a second entry of the same site", [this, AppliedRadiusCm]()
		{
			ADeliverySite* Site = SpawnEnlargedDropoff(CarriedId, AppliedRadiusCm);
			if (!TestNotNull(TEXT("site"), Site))
			{
				return;
			}
			MoveShipTo(SiteCentre);
			Site->CheckShipArrival(*Ship);
			MoveShipTo(SiteCentre + FVector(0.0, 1000.0, 0.0));
			Site->CheckShipArrival(*Ship);
			MoveShipTo(SiteCentre + FVector(0.0, 250.0, 0.0));
			Site->CheckShipArrival(*Ship);
			TestEqual(TEXT("delivered facts"), CountFacts(DeliveryTags::CargoDelivered), 1);
		});

		It("draws the shell as large as the applied radius", [this, AppliedRadiusCm]()
		{
			UDeliverySiteLook* Look = MakeLook();
			if (!TestNotNull(TEXT("sphere mesh"), Look->Mesh.Get()))
			{
				return;
			}
			const FOrderId LookId = AddOrderWithLook(Look);
			Round.Board->TryPickup(LookId, Ship);
			ADeliverySite* Site = SpawnEnlargedDropoff(LookId, AppliedRadiusCm);
			if (TestNotNull(TEXT("site"), Site))
			{
				TestEqual(TEXT("shell radius"), ShellRadius(*Site), static_cast<double>(AppliedRadiusCm), 1.0);
			}
		});
	});

	Describe("DeliverySiteRadius", [this]()
	{
		const float ModelRadiusM = 2.6f;
		const float ShipCollisionRadiusM = 1.f;

		It("adds one ship model diameter to the capture radius of a large planet", [this, ModelRadiusM, ShipCollisionRadiusM]()
		{
			TestEqual(TEXT("radius"), DeliverySiteRadius::EnlargedRadiusCm(20000.f, 10000.f, ModelRadiusM, ShipCollisionRadiusM), 20520.f, 0.01f);
		});

		It("gives a small planet the planet collision radius plus the ship radius and the tolerance", [this, ModelRadiusM, ShipCollisionRadiusM]()
		{
			const float ExpectedCm = 300.f + (ShipCollisionRadiusM + DeliverySiteRadius::RadialToleranceM) * 100.f;
			TestEqual(TEXT("radius"), DeliverySiteRadius::EnlargedRadiusCm(500.f, 300.f, ModelRadiusM, ShipCollisionRadiusM), ExpectedCm, 0.01f);
		});

		It("leaves a disabled site disabled", [this, ModelRadiusM, ShipCollisionRadiusM]()
		{
			TestEqual(TEXT("radius"), DeliverySiteRadius::EnlargedRadiusCm(0.f, 300.f, ModelRadiusM, ShipCollisionRadiusM), 0.f);
		});

		It("applies the enlarged radius when no neighbour is in reach", [this]()
		{
			const TArray<DeliverySiteRadius::FNeighbour> Neighbours = { { 10000.f, 500.f } };
			TestEqual(TEXT("radius"), DeliverySiteRadius::FitBetweenNeighboursCm(500.f, 1500.f, Neighbours), 1500.f);
		});

		It("takes at most half the gap between the capture spheres, of the tightest neighbour", [this]()
		{
			const TArray<DeliverySiteRadius::FNeighbour> Neighbours = { { 10000.f, 500.f }, { 1400.f, 500.f }, { 1800.f, 500.f } };
			TestEqual(TEXT("500 + (1400 - 500 - 500) / 2"), DeliverySiteRadius::FitBetweenNeighboursCm(500.f, 1500.f, Neighbours), 700.f);
		});

		It("rounds down to half a metre and keeps a whole step that float error puts just below", [this]()
		{
			TestEqual(TEXT("19.1 m"), DeliverySiteRadius::FitBetweenNeighboursCm(1400.f, 1910.f, {}), 1900.f);
			TestEqual(TEXT("25.99 m"), DeliverySiteRadius::FitBetweenNeighboursCm(2080.f, 2599.f, {}), 2550.f);
			TestEqual(TEXT("26 m less float error"), DeliverySiteRadius::FitBetweenNeighboursCm(2080.f, 2599.9995f, {}), 2600.f);
		});

		It("keeps two neighbouring drop-offs apart where both enlarged radii would meet", [this]()
		{
			const float SmallCaptureCm = 1400.f;
			const float LargeCaptureCm = 2080.f;
			const float CentreDistanceCm = 4500.f;
			TestTrue(TEXT("the enlarged radii meet"), 2000.f + 2600.f > CentreDistanceCm);
			const float SmallCm = DeliverySiteRadius::FitBetweenNeighboursCm(SmallCaptureCm, 2000.f, { { CentreDistanceCm, LargeCaptureCm } });
			const float LargeCm = DeliverySiteRadius::FitBetweenNeighboursCm(LargeCaptureCm, 2600.f, { { CentreDistanceCm, SmallCaptureCm } });
			TestEqual(TEXT("small planet"), SmallCm, 1900.f);
			TestEqual(TEXT("large planet"), LargeCm, 2550.f);
			TestTrue(TEXT("apart"), SmallCm + LargeCm <= CentreDistanceCm);
		});

		It("never goes below the capture radius", [this]()
		{
			TestEqual(TEXT("the capture spheres overlap already"), DeliverySiteRadius::FitBetweenNeighboursCm(500.f, 1500.f, { { 900.f, 500.f } }), 500.f);
			TestEqual(TEXT("the step below is inside the capture sphere"), DeliverySiteRadius::FitBetweenNeighboursCm(2080.f, 2090.f, {}), 2080.f);
		});
	});

	It("a site whose cargo type has no SiteLook is destroyed at once when dismissed", [this]()
	{
		ADeliverySite* Site = SpawnSite(EDeliverySitePurpose::Pickup, AddOrder());
		if (!TestNotNull(TEXT("site"), Site))
		{
			return;
		}
		Site->Dismiss(EDeliverySiteDismissal::Success);
		TestFalse(TEXT("destroyed"), IsValid(Site));
	});
}

#endif
