#include "Misc/AutomationTest.h"

#include "UI/Style/SKKBTextLibrary.h"

#if WITH_DEV_AUTOMATION_TESTS

BEGIN_DEFINE_SPEC(FSKKBTextLibrarySpec, "SKKB.Style.TextLibrary",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
END_DEFINE_SPEC(FSKKBTextLibrarySpec)

void FSKKBTextLibrarySpec::Define()
{
	It("writes a score as the flight HUD does: floored, with thousands separators", [this]()
	{
		TestEqual(TEXT("zero"), USKKBTextLibrary::FormatScore(0.0).ToString(), FString(TEXT("0")));
		TestEqual(TEXT("under a thousand"), USKKBTextLibrary::FormatScore(999.9).ToString(), FString(TEXT("999")));
		TestEqual(TEXT("thousands"), USKKBTextLibrary::FormatScore(123456.7).ToString(), FString(TEXT("123,456")));
		TestEqual(TEXT("millions"), USKKBTextLibrary::FormatScore(1234567.0).ToString(), FString(TEXT("1,234,567")));
		TestEqual(TEXT("first integer a float cannot hold"), USKKBTextLibrary::FormatScore(16777217.0).ToString(), FString(TEXT("16,777,217")));
		TestEqual(TEXT("past 44 million"), USKKBTextLibrary::FormatScore(44000001.0).ToString(), FString(TEXT("44,000,001")));
	});
}

#endif
