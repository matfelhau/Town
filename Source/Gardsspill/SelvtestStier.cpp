// Selvtesten som kjøres med -Selvtest -Stier: stiene folk tråkker i en bygd med 40 folk, om sommeren og vinteren, og at de gror igjen når ingen går der. Se Selvtest.cpp og Kjerne/Sti.h
#include "Spill.h"
#include "Kjerne/Juks.h"

#include "../../Tester/storbygd.h"

using namespace gard;

void ASkog::LagStitest()
{
	constexpr int32 BEBOERE = 40;
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Dager = [this](int32 N) { for (int32 D = 0; D < N; ++D) { for (const Vare V : {KAAL, FISK, VED, STEIN}) Juks::Gi(Bygd, V, BEBOERE * 4); for (int32 I = 0; I < DOGN; ++I) Bygd.Tikk(); } Tall.Start(Bygd, Bygd.teller); Meldinger.Reset(); };
	const auto Slitne = [this] { int32 N = 0; Bygd.stier.Hver([&N](int, int, sti::Nivaa T) { N += T == sti::Nivaa::Vei; }); return N; }; const TSharedRef<int32> Husk = MakeShared<int32>(0);

	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; Mus = FVector2D(4, Vindu.Y * 0.5); Bygd = storbygd::Verden(144, 102, 144, 102, BEBOERE); Bygd.tikk = 500; Vis.Reset(); Fnugg.Reset(); Fall.Reset(); Skygger.Tom(); Taaken.Tom(); Sloret.Tom(); Lysner.Reset(); FinnKjentland(); Rest = 0.0; Dagvist = Bygd.Dag();
		Dager(3); SeEtterEndringer(); Zoommal = 1.0; Kamera = Kameramal = Hjem();
	});
	Vent(1.5); Ta(TEXT("120_stier_tre_dager")); Gjor([=, this] { Dager(11); *Husk = Slitne(); Sjekk(TEXT("de faste rutene er slitt etter to uker"), *Husk > 0); }); Vent(1.5); Ta(TEXT("120b_stier_to_uker"));
	Gjor([this] { Zoommal = UTSIKT; }); Vent(1.5); Ta(TEXT("120c_naer")); Gjor([this] { Sno = 1.0; }); Vent(1.5); Ta(TEXT("120d_vinter")); Gjor([this] { Sno = 0.0; Zoommal = 1.0; });
	Gjor([=, this] { Dager(24); Sjekk(TEXT("de brer seg ikke ut med tiden"), Slitne() < *Husk * 2); }); Vent(1.5); Ta(TEXT("120e_stier_tre_aar"));
	Gjor([this] { for (int32 I = 0; I < 4; ++I) Bygd.stier.Morgen(); }); Vent(1.5); Ta(TEXT("120f_gror_igjen")); Gjor([=, this] { for (int32 I = 0; I < 6; ++I) Bygd.stier.Morgen(); int32 N = 0; Bygd.stier.Hver([&N](int, int, sti::Nivaa T) { N += T != sti::Nivaa::Ingen; }); Sjekk(TEXT("et år uten folk, og stiene er grodd igjen"), N == 0); }); Vent(1.5); Ta(TEXT("120g_grodd_igjen"));
}
