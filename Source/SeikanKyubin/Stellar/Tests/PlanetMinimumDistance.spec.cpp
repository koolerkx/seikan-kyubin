#include "Misc/AutomationTest.h"

#include "Engine/World.h"
#include "Score/Tests/ScoreTestWorld.h"
#include "Stellar/Planet.h"
#include "Stellar/StellarOrbitActor.h"

#if WITH_DEV_AUTOMATION_TESTS

BEGIN_DEFINE_SPEC(FPlanetMinimumDistanceSpec, "SKKB.Stellar.PlanetMinimumDistance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

	UWorld* World = nullptr;

	APlanet* SpawnPlanetAt(const FVector& LocationCm) const
	{
		return SKKBScoreTest::SpawnScoreTestPlanet(World, LocationCm, 400.f);
	}

	/** A circle in the XY plane around the world origin. */
	AStellarOrbitActor* SpawnCircularOrbit(float RadiusCm) const
	{
		AStellarOrbitActor* Orbit = World->SpawnActor<AStellarOrbitActor>(AStellarOrbitActor::StaticClass(), FTransform::Identity);
		Orbit->SemiMajorAxis = RadiusCm;
		Orbit->SemiMinorAxis = RadiusCm;
		return Orbit;
	}

	static void PlaceOnOrbit(APlanet& Planet, AStellarOrbitActor* Orbit, float OrbitalSpeedDegS, float InitialPhaseDeg)
	{
		Planet.Orbit = Orbit;
		Planet.OrbitalSpeedDegS = OrbitalSpeedDegS;
		Planet.InitialPhaseDeg = InitialPhaseDeg;
	}

END_DEFINE_SPEC(FPlanetMinimumDistanceSpec)

void FPlanetMinimumDistanceSpec::Define()
{
	BeforeEach([this]()
	{
		World = UWorld::CreateWorld(EWorldType::Game, false);
		TestNotNull(TEXT("test world"), World);
	});

	AfterEach([this]()
	{
		if (World)
		{
			World->DestroyWorld(false);
		}
		World = nullptr;
	});

	It("returns the current distance between two planets without an orbit", [this]()
	{
		APlanet* A = SpawnPlanetAt(FVector::ZeroVector);
		APlanet* B = SpawnPlanetAt(FVector(3000.0, 4000.0, 0.0));
		if (TestNotNull(TEXT("planet A"), A) && TestNotNull(TEXT("planet B"), B))
		{
			TestEqual(TEXT("distance"), A->GetMinimumCentreDistanceCm(*B), 5000.0, 0.01);
			TestEqual(TEXT("symmetric"), B->GetMinimumCentreDistanceCm(*A), 5000.0, 0.01);
		}
	});

	It("returns the current distance when only one planet has an orbit", [this]()
	{
		APlanet* A = SpawnPlanetAt(FVector::ZeroVector);
		APlanet* B = SpawnPlanetAt(FVector(3000.0, 4000.0, 0.0));
		if (TestNotNull(TEXT("planet A"), A) && TestNotNull(TEXT("planet B"), B))
		{
			PlaceOnOrbit(*A, SpawnCircularOrbit(1000.f), 30.f, 0.f);
			TestEqual(TEXT("distance"), A->GetMinimumCentreDistanceCm(*B), 5000.0, 0.01);
			TestEqual(TEXT("symmetric"), B->GetMinimumCentreDistanceCm(*A), 5000.0, 0.01);
		}
	});

	It("returns the least distance between the paths of two different orbits", [this]()
	{
		APlanet* A = SpawnPlanetAt(FVector::ZeroVector);
		APlanet* B = SpawnPlanetAt(FVector(9000.0, 0.0, 0.0));
		if (TestNotNull(TEXT("planet A"), A) && TestNotNull(TEXT("planet B"), B))
		{
			PlaceOnOrbit(*A, SpawnCircularOrbit(1000.f), 30.f, 0.f);
			PlaceOnOrbit(*B, SpawnCircularOrbit(1500.f), 30.f, 0.f);
			TestEqual(TEXT("distance"), A->GetMinimumCentreDistanceCm(*B), 500.0, 0.5);
		}
	});

	It("returns zero for planets on one orbit that move at different speeds", [this]()
	{
		APlanet* A = SpawnPlanetAt(FVector::ZeroVector);
		APlanet* B = SpawnPlanetAt(FVector(9000.0, 0.0, 0.0));
		if (TestNotNull(TEXT("planet A"), A) && TestNotNull(TEXT("planet B"), B))
		{
			AStellarOrbitActor* Orbit = SpawnCircularOrbit(1000.f);
			PlaceOnOrbit(*A, Orbit, 30.f, 0.f);
			PlaceOnOrbit(*B, Orbit, 60.f, 90.f);
			TestEqual(TEXT("distance"), A->GetMinimumCentreDistanceCm(*B), 0.0, 0.01);
		}
	});

	It("keeps the phase gap of planets on one orbit that move at one speed", [this]()
	{
		APlanet* A = SpawnPlanetAt(FVector::ZeroVector);
		APlanet* B = SpawnPlanetAt(FVector(9000.0, 0.0, 0.0));
		if (TestNotNull(TEXT("planet A"), A) && TestNotNull(TEXT("planet B"), B))
		{
			AStellarOrbitActor* Orbit = SpawnCircularOrbit(1000.f);
			PlaceOnOrbit(*A, Orbit, 30.f, 0.f);
			PlaceOnOrbit(*B, Orbit, 30.f, 90.f);
			TestEqual(TEXT("chord of a quarter turn"), A->GetMinimumCentreDistanceCm(*B), 1000.0 * FMath::Sqrt(2.0), 0.5);
		}
	});
}

#endif
