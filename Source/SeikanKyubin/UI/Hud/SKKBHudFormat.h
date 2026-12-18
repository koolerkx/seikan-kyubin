#pragma once

#include "CoreMinimal.h"

struct FHudEventLine;

/** The strings of the score layer. Pure, so the rounding rules stay testable without Slate. */
namespace FHudFormat
{
	/** Floor, with thousands separators. Double, so every digit of a score above 16,777,216 shows. */
	SEIKANKYUBIN_API FString Score(double Value);

	SEIKANKYUBIN_API FString Mult(float Value);
	SEIKANKYUBIN_API FString Ghost(double Value);

	/**
	 * "納品 ×3 +3,000" for loose cargo (the count only from two), "納品：冷凍便 +45,000 (×0.75) 倍率+1.5" for a
	 * special order, "ニアミス +1,000" for a trick.
	 */
	SEIKANKYUBIN_API FString EventLine(const FHudEventLine& Line);
}
