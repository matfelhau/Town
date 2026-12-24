// Kjøres med -Selvtest -Fanger: fem fanger fra den nærmeste byen holder til i bygda, og boksene forteller hvordan de har det
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"
#include "Kjerne/Fangeleir.h"

using namespace gard;
using namespace tegning;

void ASkog::LagFangetest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Pek = [this](int32 I) { const byplan::Figur& F = Nabosyn.Fanger[I]; Mus = FraVerden(FVector2D(F.x, F.y) * R - FVector2D(0, 8)) * Flateskala(); };
	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; Mus = FVector2D(2, 200) * Flateskala(); for (int32 I = 0; I < 4; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, false, 0, 0); int32 By = -1; for (int32 I = 0; I < static_cast<int32>(Bygd.utland.byer.size()) && By < 0; ++I) if (Bygd.utland.byer[I].lever) By = I;
		SettNabosyn(); Sjekk(TEXT("uten fanger er det ingen leir"), Nabosyn.Fanger.empty());
		Sjekk(TEXT("fem fanger"), Juks::Fange(Bygd, By, 30, 30, false) && Juks::Fange(Bygd, By, 50, 30, true) && Juks::Fange(Bygd, By, 100, 40, true) && Juks::Fange(Bygd, By, 100, 70, true) && Juks::Fange(Bygd, By, 100, 10, true));
		SettNabosyn(); Sjekk(TEXT("alle fem har en plass, unna leiren til de som er på besøk"), Nabosyn.Fanger.size() == 5 && FMath::Max(FMath::Abs(Nabosyn.Fangeplass.X - Nabosyn.Leirplass.X), FMath::Abs(Nabosyn.Fangeplass.Y - Nabosyn.Leirplass.Y)) > 5); Zoommal = 1.6; Kameramal = (FVector2D(Nabosyn.Fangeplass) + FVector2D(0.5, 1.0)) * R;
	});
	Vent(1.6); Ta(TEXT("100_fanger")); Gjor([=] { Pek(0); }); Vent(0.8); Gjor([this] { Sjekk(TEXT("boksen sier at en såret fange trenger hjelp"), FangeUnder(Mus) == 0 && Pekelinjer.Num() == 3 && Pekelinjer[0].Tekst.Contains(TEXT("getting worse"))); }); Ta(TEXT("101_saaret_fange"));
	Gjor([=] { Pek(3); }); Vent(0.8); Gjor([this] { Sjekk(TEXT("boksen sier at en som trives, vil bli"), FangeUnder(Mus) == 3 && Pekelinjer.Num() == 3 && Pekelinjer[1].Tekst.Contains(TEXT("will stay"))); }); Ta(TEXT("102_fange_som_trives"));
	Gjor([this] { Mus = FVector2D(2, 200) * Flateskala(); Juks::Til(Bygd, Juks::Klokke::Natt); SettNabosyn(); bool bAlle = Nabosyn.Fanger.size() == 5; for (const byplan::Figur& F : Nabosyn.Fanger) bAlle &= byplan::Ligger(F.gjor); Sjekk(TEXT("om natten sover de"), bAlle); }); Vent(1.0); Ta(TEXT("103_fanger_om_natten"));
	Gjor([this] { const std::string L = Bygd.Lagre(); gard::Bygd N; Sjekk(TEXT("fangene er de samme etter lagring"), N.Last(L) && fangeleir::Folk(N.fanger, N.krigsfolk, 0, 0, false).size() == 5 && N.Lagre() == L); });
}
