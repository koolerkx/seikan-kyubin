#include "UI/Hud/SKKBHudFormat.h"

#include "UI/Hud/SKKBHudComboState.h"

namespace
{
	FString Thousands(int64 Value)
	{
		const bool bNegative = Value < 0;
		const FString Digits = FString::Printf(TEXT("%lld"), bNegative ? -Value : Value);
		FString Out;
		Out.Reserve(Digits.Len() + Digits.Len() / 3);
		for (int32 Index = 0; Index < Digits.Len(); ++Index)
		{
			if (Index > 0 && (Digits.Len() - Index) % 3 == 0)
			{
				Out.AppendChar(TEXT(','));
			}
			Out.AppendChar(Digits[Index]);
		}
		return bNegative ? TEXT("-") + Out : Out;
	}

	int64 Floored(double Value)
	{
		return int64(FMath::FloorToDouble(Value));
	}
}

FString FHudFormat::Score(double Value)
{
	return Thousands(Floored(Value));
}

FString FHudFormat::Mult(float Value)
{
	// Printf breaks exact ties to even (1.25 prints 1.2), so round to the shown tenth first, as the prototype does.
	return FString::Printf(TEXT("%.1f"), FMath::RoundToFloat(Value * 10.f) / 10.f);
}

FString FHudFormat::Ghost(double Value)
{
	return FString::Printf(TEXT("+%s"), *Thousands(Floored(Value)));
}

FString FHudFormat::EventLine(const FHudEventLine& Line)
{
	const FString Base = FString::Printf(TEXT("+%s"), *Thousands(Floored(Line.Base)));
	if (Line.bLooseCargo)
	{
		return Line.Count >= 2
			? FString::Printf(TEXT("%s ×%d %s"), *Line.Label, Line.Count, *Base)
			: FString::Printf(TEXT("%s %s"), *Line.Label, *Base);
	}

	const FString Outcome = Line.OutcomeScale != 1.f
		? FString::Printf(TEXT(" (×%s)"), *FString::SanitizeFloat(Line.OutcomeScale, 0)) : FString();
	const FString MultGain = Line.Kind == EHudEventKind::Delivery && Line.MultGain > 0.f
		? FString::Printf(TEXT(" 倍率+%s"), *Mult(Line.MultGain)) : FString();
	return FString::Printf(TEXT("%s %s%s%s"), *Line.Label, *Base, *Outcome, *MultGain);
}
