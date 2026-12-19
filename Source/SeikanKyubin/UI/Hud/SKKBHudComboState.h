#pragma once

#include "CoreMinimal.h"
#include "SKKBHudComboState.generated.h"

/** Flavour of a score event: only a delivery shows its chain count, and NearMiss means any non-delivery event. A combo interrupt travels in FHudSettle::bInterrupt. */
enum class EHudEventKind : uint8
{
	Delivery,
	NearMiss,
};

/** Timing and motion of the combo row, the event list and the settle ghost. Times are seconds. */
USTRUCT(BlueprintType)
struct SEIKANKYUBIN_API FHudComboTuning
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Combo Row", meta = (ClampMin = 0))
	float PoolCountTime = 0.3f;

	/** How long the mult punch takes to settle after the mult rises. */
	UPROPERTY(EditAnywhere, Category = "Combo Row", meta = (ClampMin = 0))
	float PunchTime = 0.15f;

	/** Extra mult scale at the start of a punch: 0.25 draws it 25 % larger. */
	UPROPERTY(EditAnywhere, Category = "Combo Row", meta = (ClampMin = 0))
	float PunchScale = 0.25f;

	/** The timer bar blinks once its time left is below this. */
	UPROPERTY(EditAnywhere, Category = "Combo Row", meta = (ClampMin = 0))
	float TimerBlinkBelow = 1.f;

	/** One on beat plus one off beat. */
	UPROPERTY(EditAnywhere, Category = "Combo Row", meta = (ClampMin = 0.01))
	float TimerBlinkPeriod = 0.25f;

	UPROPERTY(EditAnywhere, Category = "Combo Row", meta = (ClampMin = 0, ClampMax = 1))
	float TimerBlinkOffAlpha = 0.2f;

	/** Gap between two queued events appearing. */
	UPROPERTY(EditAnywhere, Category = "Event List", meta = (ClampMin = 0))
	float EventInterval = 0.25f;

	UPROPERTY(EditAnywhere, Category = "Event List", meta = (ClampMin = 0.01))
	float EventEntryTime = 0.2f;

	/** A new row starts this much larger and shrinks to 1 over the entry. */
	UPROPERTY(EditAnywhere, Category = "Event List", meta = (ClampMin = 0))
	float EventEntryScale = 1.5f;

	/** A new row starts this far below its slot, in design units. */
	UPROPERTY(EditAnywhere, Category = "Event List")
	float EventEntryOffset = 12.f;

	/** A row is removed this long after it appears; it fades out over the last EventFadeTime. */
	UPROPERTY(EditAnywhere, Category = "Event List", meta = (ClampMin = 0))
	float EventLife = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Event List", meta = (ClampMin = 0.01))
	float EventFadeTime = 0.3f;

	/** Time constant of a row gliding to its new slot. */
	UPROPERTY(EditAnywhere, Category = "Event List", meta = (ClampMin = 0.001))
	float EventSlideTime = 0.0667f;

	UPROPERTY(EditAnywhere, Category = "Event List", meta = (ClampMin = 1))
	int32 MaxEvents = 3;

	/** Per slot from the newest; slots past the end use the last entry. */
	UPROPERTY(EditAnywhere, Category = "Event List")
	TArray<float> LadderScale = { 1.f, 0.85f, 0.7f };

	UPROPERTY(EditAnywhere, Category = "Event List")
	TArray<float> LadderOpacity = { 1.f, 0.7f, 0.45f };

	UPROPERTY(EditAnywhere, Category = "Settle", meta = (ClampMin = 0))
	float GhostCountTime = 0.4f;

	UPROPERTY(EditAnywhere, Category = "Settle", meta = (ClampMin = 0))
	float GhostFlyStart = 0.6f;

	/** The ghost lands now; the total starts counting only then. */
	UPROPERTY(EditAnywhere, Category = "Settle", meta = (ClampMin = 0))
	float GhostLife = 0.9f;

	/** Seconds the landed ghost takes to fade out on the score; 0 hides it at the landing. */
	UPROPERTY(EditAnywhere, Category = "Settle", meta = (ClampMin = 0))
	float GhostFadeTime = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Settle", meta = (ClampMin = 0))
	float TotalCountTime = 0.6f;

	UPROPERTY(EditAnywhere, Category = "Settle", meta = (ClampMin = 0))
	float InterruptShakeTime = 0.2f;

	UPROPERTY(EditAnywhere, Category = "Settle", meta = (ClampMin = 0))
	float InterruptShakeHz = 25.f;

	/** In design units. */
	UPROPERTY(EditAnywhere, Category = "Settle", meta = (ClampMin = 0))
	float InterruptShakeAmplitude = 3.f;
};

/** One score event as handed to the HUD. The HUD only formats it; it never scores. */
struct FHudEventLine
{
	FString Label;
	/** The points the event added to the pool; a merged loose cargo line holds the sum of its shots. */
	float Base = 0.f;
	EHudEventKind Kind = EHudEventKind::Delivery;
	/** The delivery's number in its combo; no longer shown. */
	int32 Chain = 1;
	/** A loose cargo shot: consecutive ones merge into one line. */
	bool bLooseCargo = false;
	/** How many loose cargo shots the line holds. */
	int32 Count = 1;
	/** A special order's outcome scale; 1 shows nothing. Base already includes it. */
	float OutcomeScale = 1.f;
	/** The multiplier the event really added; shown on a special order. */
	float MultGain = 0.f;
};

/** A settle worth showing: the score that arrived, and whether a planet collision interrupted the combo. The score is paid either way. */
struct FHudSettle
{
	double Score = 0.0;
	bool bInterrupt = false;
};

/** One row of the score event list, with its own animation clock. */
struct SEIKANKYUBIN_API FHudComboEvent
{
	/** What the row was made from, kept so a merged loose cargo shot can rewrite the text. */
	FHudEventLine Source;
	FString Text;
	float Age = 0.f;

	/** Slot from the top, 0 = newest. Its y chases the slot so a shift glides. */
	int32 Index = 0;

	/** Layout of the event list, in design units; FHudComboState repeats them for its callers. */
	static constexpr float EventTop = 452.8f;
	static constexpr float EventStep = 12.f;

	float Y = EventTop;
};

/** A number shown counting from its previous value to a new one, easing out over Duration. */
struct SEIKANKYUBIN_API FHudCountUp
{
	float Duration = 0.5f;
	double From = 0.0;
	double To = 0.0;
	float Age = 0.f;

	double Value() const;

	/** Counts up to a larger target from the value shown now; a smaller one is shown at once. */
	void Retarget(double Target);
	void Snap(double Target);
};

/** The score layer: the counted pool and total, the combo row's punch, the event list, the settle ghost. */
struct SEIKANKYUBIN_API FHudComboState
{
	/** Layout of the event list, in design units. */
	static constexpr float EventTop = FHudComboEvent::EventTop;
	static constexpr float EventStep = FHudComboEvent::EventStep;

	/** The ghost counts from the pool to the settled score, holds, then flies to the total, which counts up after it lands. */
	FHudComboTuning Tuning;

	FHudCountUp Pool;
	FHudCountUp Total;
	FHudCountUp GhostCount;
	float TotalHold = 0.f;
	float Punch = 0.f;
	float Blink = 0.f;
	float LastMult = 1.f;

	TArray<FHudComboEvent> Events;
	TArray<FHudEventLine> PendingEvents;
	float EventCooldown = 0.f;

	bool bGhost = false;
	float GhostAge = 0.f;
	bool bGhostInterrupt = false;
	bool bGhostJustLanded = false;

	/** The landed ghost is still drawn while it fades; the combo logic already treats it as gone. */
	bool bGhostFading = false;
	float GhostFadeAge = 0.f;

	/** The scores of the ghosts that the current one replaced before they landed. */
	double CarriedPending = 0.0;

	bool IsGhostShown() const { return bGhost || bGhostFading; }

	/** The settled scores SCORE must not show yet: the flying ghost's and those it carries; 0 once it lands. */
	double PendingScore() const { return bGhost && GhostFly() < 1.f ? GhostCount.To + CarriedPending : 0.0; }

	void Reset();

	/** True only on the Update in which the ghost reached GhostLife. */
	bool HasSettleGhostJustLanded() const;

	/**
	 * Queues the line; Update shows one queued line every EventInterval. A line pushed while a ghost is up is
	 * dropped: the next combo shows from its current state at the landing. A loose cargo line merges into the
	 * newest loose cargo line, queued or shown, and adds its count and points.
	 */
	void Push(const FHudEventLine& Line);

	/**
	 * Clears the event rows, freezes the total until the ghost lands and sends a ghost counting from the pool's
	 * current display value, hidden or not, to InScore.
	 */
	void Settle(double InScore, bool bInterrupt);

	void Update(float Dt, double TotalScore, double InPool, float Mult);

	double DisplayTotal() const { return Total.Value(); }
	double DisplayPool() const { return Pool.Value(); }
	double GhostValue() const { return GhostCount.Value(); }

	/** A row's entry and fade, combined with its slot on the ladder. */
	float EventScale(const FHudComboEvent& Event) const;
	float EventOffset(const FHudComboEvent& Event) const;
	float EventOpacity(const FHudComboEvent& Event) const;

	float PunchScale() const { return 1.f + Tuning.PunchScale * Punch; }

	/** Alpha of the timer bar's fill: dimmed on the off beats once the time left is short. */
	float TimerAlpha(float TimeLeft) const;

	/** 0 before GhostFlyStart, 1 at GhostLife and while the landed ghost fades. */
	float GhostFly() const;
	/** 1 while the ghost counts and flies, 1 to 0 over GhostFadeTime after the landing; 0 when no ghost is shown. */
	float GhostOpacity() const;

	/** Horizontal design-unit jitter of an interrupt ghost during its first InterruptShakeTime. */
	float GhostShake() const;

private:
	/** True when Line was added to the newest queued or shown loose cargo line. */
	bool MergeIntoLooseCargoLine(const FHudEventLine& Line);

	/** Newest first; the fourth one pushes the oldest out without a fade. */
	void ShowEvent(const FHudEventLine& Line);
	void ShowNextPendingEvent(float Dt);
};
