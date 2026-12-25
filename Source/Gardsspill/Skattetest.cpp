// Kjøres med -Selvtest -Skatt: en by som tapte en krig, betaler skatt. Vi ber om mye, de slutter å betale, og så reiser de seg
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

void ASkog::LagSkattetest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const TSharedRef<int32> A = MakeShared<int32>(-1);
	const auto Sinte = [=, this] { int32 N = 0; for (const Folk& F : Bygd.folk) if (!F.barn) Bygd.hevner.folk[F.id].by[*A] = 20 + 25 * (N++ % 4); };
	const auto Frem = [=, this](TFunction<bool()> Ferdig, int32 Dager) { for (int32 I = 0; I < Dager * DOGN && !Ferdig(); ++I) { if (Bygd.tikk % DOGN == 0) { Sinte(); for (const Vare V : {VED, KAAL, FISK}) Juks::Gi(Bygd, V, 20); } Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); } return Ferdig(); };
	const auto Meldt = [this](const TCHAR* Ord) { return std::any_of(Bygd.dagbok.linjer.begin(), Bygd.dagbok.linjer.end(), [Ord](const byskjerm::Linje& L) { return FString(UTF8_TO_TCHAR(L.ord.c_str())).Contains(Ord); }); };
	const auto Trykkpaa = [this](double X, double Y) { Mus = FVector2D(Flatebredde() * 0.5 - 290.0 + X, 82.0 + Y) * Flateskala(); Trykk(); Slipp(); Mus = FVector2D(2, 200) * Flateskala(); };
	const auto Avtalen = [=, this]() -> skatt::Avtale* { const auto I = Bygd.skattbok.l.find(*A); return I == Bygd.skattbok.l.end() ? nullptr : &I->second; };

	Gjor([=, this]
	{
		Bygd.NyVerden(3131835183u, gard::Bygd::STOR); Nullstill(true); Start = 0.0; Fart = 0; for (int32 I = 0; I < 14; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, false, 0, 0); for (const Vare V : {VED, KAAL, FISK, STEIN}) Juks::Gi(Bygd, V, 40);
		for (int32 I = 0, D = 1 << 30; I < static_cast<int32>(Bygd.utland.byer.size()); ++I) if (const nabo::By& B = Bygd.utland.byer[I]; B.lever && B.Voksne() >= 8) if (const int32 L = FMath::Max(FMath::Abs(B.x - Bygd.Vi().x), FMath::Abs(B.y - Bygd.Vi().y)); L < D) { D = L; *A = I; }
		Sjekk(TEXT("en by som kan betale"), *A >= 0); if (*A < 0) return; nabo::Se(Bygd.utland, *A, Bygd.Dag()); nabo::By& B = Bygd.utland.byer[*A]; B.skatt = Bygd.Dag() + nabo::AAR; Bygd.skattbok.l[*A] = skatt::Ny(3, B.tillit, Bygd.Dag());
		Sjekk(TEXT("de betaler hver årstid"), Frem([=] { return Meldt(TEXT("paid tribute")); }, 4)); LesBynytt(); SettNabosyn(); Mus = FVector2D(2, 200) * Flateskala(); ApneByer(byskjerm::Ark::Byer, *A);
	});
	Vent(0.8); Ta(TEXT("170_byen_betaler"));
	Gjor([=, this] { Nabotegning.Lukk(); ApneByer(byskjerm::Ark::Skatt, *A); }); Vent(0.6); Ta(TEXT("171_skatten"));
	Gjor([=, this] { Trykkpaa(14.0 + 2 * 98.0 + 40.0, 14.0 + 38.0 + 16.0 + 10.0); const skatt::Avtale* S = Avtalen(); Sjekk(TEXT("vi ber om mye"), S && S->trinn == 2 && Nabotegning.Apent()); });
	Vent(0.6); Ta(TEXT("172_vi_ber_om_mye"));
	Gjor([=, this] { Nabotegning.Lukk(); Sjekk(TEXT("de slutter å betale"), Frem([=] { const skatt::Avtale* S = Avtalen(); return !S || S->sluttet; }, 14) && Avtalen() && Meldt(TEXT("has stopped paying tribute"))); LesBynytt(); ApneByer(byskjerm::Ark::Skatt, *A); });
	Vent(0.6); Ta(TEXT("173_de_har_sluttet"));
	Gjor([=, this]
	{
		Nabotegning.Lukk(); Sjekk(TEXT("spillet kan lagres"), [this] { const std::string L = Bygd.Lagre(); gard::Bygd Ny; return Ny.Last(L) && Ny.Lagre() == L; }());
		Sjekk(TEXT("og så reiser de seg"), Frem([=] { return !Avtalen(); }, 4) && Meldt(TEXT("has risen against us"))); LesBynytt(); ApneByer(byskjerm::Ark::Nytt);
	});
	Vent(0.6); Ta(TEXT("174_opproeret"));
}
