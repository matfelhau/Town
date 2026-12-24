// Selvtesten som kjøres med -Selvtest -Steder. Se Selvtest.cpp
#include "Spill.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"
#include "Utvikler.h"
#include "Meny.h"
#include "Peker.h"

#include "HAL/FileManager.h"
#include "HighResScreenshot.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

using namespace gard;
using namespace tegning;

void ASkog::LagStedertest()
{
#include "Selvtest.inl"

	// i en ny verden skal den som utforsker, finne et sjeldent sted i løpet av de fire første dagene, og det skal meldes
	Steg.Add([=, this]
	{
		gard::Bygd N; N.NyVerden(7, gard::Bygd::STOR); N.GiJobb(N.folk[0].id, Jobb::Utforsk); std::string For = N.Lagre(); bool bFant = false; int32 Dagen = 0;
		for (int32 T = 0; T < 4 * DOGN && !bFant; ++T) { if (T % 20 == 0) For = N.Lagre(); N.Tikk(); for (const Hendelse& H : N.hendelser) if (H.slag == Hendelse::Sted) { bFant = true; Dagen = N.Dag(); } N.hendelser.clear(); }
		Sjekk(*FString::Printf(TEXT("et sjeldent sted ble funnet innen dag fire, på dag %d"), Dagen), bFant); Sjekk(TEXT("bygda like før funnet kan åpnes"), Bygd.Last(For)); Nullstill(false); Start = 0.0; Fart = 1; Skjedd.Reset(); return true;
	});
	Steg.Add([=, this] { if (const FVis* V = Vis.Find(Bygd.folk[0].id)) Kameramal = V->Sted; Zoommal = UTSIKT; if (!Skjedd.Contains(Hendelse::Sted) && Stegtid < 15.0) return false; Sjekk(TEXT("funnet meldes"), Meldinger.ContainsByPredicate([](const FMelding& M) { return M.Tekst.Contains(TEXT(" found ")); })); for (const FMelding& M : Meldinger) UE_LOG(LogTemp, Display, TEXT("SELVTEST melding: %s"), *M.Tekst); return true; });
	Vent(1.0); Ta(TEXT("s1_funnet")); Vent(4.0); Ta(TEXT("s2_stedet"));
}
