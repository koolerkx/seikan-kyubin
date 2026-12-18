#pragma once

#include "CoreMinimal.h"
#include "Delivery/Orders/DeliveryTypes.h"
#include "GameFramework/Actor.h"
#include "DeliverySite.generated.h"

class APawn;
class UDeliveryRouterComponent;
class UDeliverySiteLook;
class UOrderBoardComponent;
class UStaticMeshComponent;

UENUM()
enum class EDeliverySitePurpose : uint8
{
	Pickup,
	Dropoff
};

UENUM()
enum class EDeliverySiteDismissal : uint8
{
	None,
	/** The cargo was picked up or delivered: the shell grows and fades out. */
	Success,
	/** The cargo was dropped: the shell fades out at its size. */
	Dropped
};

/** How large a drop-off site is, and whether the planets around it leave room for that. */
namespace DeliverySiteRadius
{
	/** The sideways slack beyond the planet's collision sphere and the ship's collision radius: 0.2 s of cruise at 60 m/s. */
	inline constexpr float RadialToleranceM = 12.f;

	/** Another planet's capture sphere and the least distance between the two planets' centres over their orbits. */
	struct FNeighbour
	{
		FName PlanetId;
		float MinCentreDistanceCm;
		float RadiusCm;
	};

	struct FDecision
	{
		float AppliedRadiusCm = 0.f;
		/** The enlarged radius a neighbour refused; 0 when none was refused. */
		float RejectedRadiusCm = 0.f;
		/** The neighbour behind a refusal, or one whose sphere met the original radius already. */
		FName ConflictPlanetId;
		bool bAlreadyOverlapping = false;
	};

	/**
	 * The larger of the capture radius plus one ship model diameter, and the planet's collision radius plus the ship's
	 * collision radius plus RadialToleranceM. A capture radius of 0 or less (a disabled site) is returned unchanged.
	 */
	SEIKANKYUBIN_API float EnlargedRadiusCm(float CaptureRadiusCm, float CollisionRadiusCm, float ShipModelRadiusM, float ShipCollisionRadiusM);

	/** EnlargedRadiusCm unless it reaches a neighbour's sphere; then OriginalRadiusCm, which is never made smaller. */
	SEIKANKYUBIN_API FDecision Decide(float OriginalRadiusCm, float EnlargedRadiusCm, TConstArrayView<FNeighbour> Neighbours);
}

class ADeliverySite;

/** Fires from Dismiss, before the site's dismissal plays or the site destroys itself. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnDeliverySiteDismissed, const ADeliverySite& /*Site*/, EDeliverySiteDismissal /*Kind*/);

/** Fires once when a ship's movement first meets the site's sphere, with the site's purpose. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnDeliverySiteEntered, const ADeliverySite& /*Site*/, EDeliverySitePurpose /*Purpose*/);

/** Fires once at the entry of a ship to a Pickup site, when the ship's hold cannot accept the order's cargo. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnDeliverySitePickupRefused, const ADeliverySite& /*Site*/);

/**
 * A sphere on a planet where player 0's ship picks up or drops off one order's cargo. It reports a hit to the board
 * (Pickup) or the router (Dropoff) and never changes the order itself. It shows as the shell of the order's cargo type
 * SiteLook, or as a debug sphere without one.
 */
UCLASS(NotPlaceable)
class SEIKANKYUBIN_API ADeliverySite : public AActor
{
	GENERATED_BODY()

public:
	ADeliverySite();

	/** InRadiusCm is the radius the site tests and draws; InOriginalRadiusCm is the planet's capture radius before any enlargement, InRadiusCm when unset. */
	void Initialize(EDeliverySitePurpose InPurpose, float InRadiusCm, FOrderId InOrderId, const FDeliveryPlaceRef& InPlace,
		UOrderBoardComponent* InBoard, UDeliveryRouterComponent* InRouter, TOptional<float> InOriginalRadiusCm = TOptional<float>());

	virtual void Tick(float DeltaSeconds) override;

	/** Grows the shell from FromRadiusCm to the sphere while it fades in; the sphere reports ships at full size meanwhile. */
	void Appear(float FromRadiusCm);

	/** Stops reporting ships and plays the dismissal from the shell's current size and fade; the site destroys itself
	 * when it ends, or at once without a shell. */
	void Dismiss(EDeliverySiteDismissal Kind);

	/** Tests the ship's movement since the last check against the sphere; the first check of a ship tests its location
	 * only. A dismissed site tests nothing. */
	void CheckShipArrival(APawn& Ship);

	/** The next check tests the ship's location only, as after a teleport. */
	void ForgetShipLocation();

	EDeliverySitePurpose GetPurpose() const { return Purpose; }
	/** The applied radius: what the hit test and the shell use. */
	float GetRadiusCm() const { return RadiusCm; }
	float GetOriginalRadiusCm() const { return OriginalRadiusCm; }
	FOrderId GetOrderId() const { return OrderId; }
	const FDeliveryPlaceRef& GetPlace() const { return Place; }
	UStaticMeshComponent* GetShell() const { return Shell; }

	FOnDeliverySiteEntered OnShipEntered;
	FOnDeliverySitePickupRefused OnPickupRefused;
	FOnDeliverySiteDismissed OnDismissed;

private:
	/** True for a ship without a cargo hold, or whose hold has room for the order's cargo type. */
	bool CanShipHoldOrderCargo(const APawn& Ship) const;

	void ApplyShellLook();
	void TickAppear(float DeltaSeconds);
	void TickDismissal(float DeltaSeconds);
	void SetShellRadiusAndFade(float InShellRadiusCm, float InShellFade);

	UPROPERTY(VisibleAnywhere, Category = "Delivery")
	TObjectPtr<UStaticMeshComponent> Shell;

	UPROPERTY(VisibleAnywhere, Category = "Delivery")
	EDeliverySiteDismissal Dismissal = EDeliverySiteDismissal::None;

	bool bAppearing = false;
	float AnimationElapsedS = 0.f;
	float AnimationFromRadiusCm = 0.f;
	float AnimationFromFade = 1.f;
	float ShellRadiusCm = 0.f;
	float ShellFade = 1.f;

	UPROPERTY(Transient)
	TObjectPtr<const UDeliverySiteLook> Look;

	UPROPERTY(VisibleAnywhere, Category = "Delivery")
	EDeliverySitePurpose Purpose = EDeliverySitePurpose::Pickup;

	UPROPERTY(VisibleAnywhere, Category = "Delivery")
	float OriginalRadiusCm = 0.f;

	/** The applied radius. */
	UPROPERTY(VisibleAnywhere, Category = "Delivery")
	float RadiusCm = 0.f;

	UPROPERTY(VisibleAnywhere, Category = "Delivery")
	FOrderId OrderId;

	UPROPERTY(VisibleAnywhere, Category = "Delivery")
	FDeliveryPlaceRef Place;

	UPROPERTY(Transient)
	TObjectPtr<UOrderBoardComponent> Board;

	UPROPERTY(Transient)
	TObjectPtr<UDeliveryRouterComponent> Router;

	TWeakObjectPtr<APawn> TrackedShip;
	FVector LastShipLocation = FVector::ZeroVector;
	bool bShipInside = false;
};
