// Kjøres med -Selvtest -Handel: avtaler et bytte hver årstid med den nærmeste byen, får varene, og lar dem vente på noe bygda ikke har
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

void ASkog::LagHandelstest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Frem = [this](bool bVed, TFunction<bool()> Ferdig) { for (int32 I = 0; I < 6 * DOGN && !Ferdig(); ++I) { if (Bygd.tikk % DOGN == 0) for (const Vare V : {VED, KAAL, FISK}) if (bVed || V != VED) Juks::Gi(Bygd, V, 20); if (!bVed) Juks::Ta(Bygd, VED, 100000); Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); } return Ferdig(); };
	const auto Klikk = [this](FVector2D F) { Mus = F * Flateskala(); Trykk(); Slipp(); Mus = FVector2D(2, 200) * Flateskala(); };
	// knappene står i Byskjerm. Midten av den nederst til høyre på siden om handelen, og av den i høyre kant på siden til byen, der høyden følger det som står over
	const auto Svar = [this] { return FVector2D(Flatebredde() * 0.5 + 226.0, 96.0 + 320.0 - 21.0); };
	const TSharedRef<int32> A = MakeShared<int32>(-1); const TSharedRef<double> Y = MakeShared<double>(150.0);
	const auto Let = [=, this] { Gjor([=, this] { *Y = 150.0; ApneByer(byskjerm::Ark::Byer, *A); Mus = FVector2D(Flatebredde() * 0.5 + 261.0, *Y) * Flateskala(); }); Steg.Add([=, this] { if (Nabotegning.Pekes() || *Y > 390.0) return true; *Y += 5.0; Mus = FVector2D(Flatebredde() * 0.5 + 261.0, *Y) * Flateskala(); return false; }); };

	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; for (int32 I = 0; I < 14; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, false, 0, 0); const FIntPoint M = Rute(Hjem()); int32 Hus = 0; for (int32 I = -8; I < 10 && Hus < 6; I += 5) for (int32 X = -9; X < 10 && Hus < 6; X += 6) if (Juks::Sett(Bygd, Slag::Hus, M.X + X, M.Y + I) >= 0) ++Hus;
		for (int32 I = 0; I < static_cast<int32>(Bygd.utland.byer.size()) && *A < 0; ++I) if (Bygd.utland.byer[static_cast<size_t>(I)].lever) *A = I;
		Sjekk(TEXT("den nærmeste byen kjenner oss"), *A >= 0 && Juks::Byvenn(Bygd, *A, 30)); if (*A < 0) return;
		// de har lite ved og mye mat, og noen herfra har nettopp sett det
		nabo::By& Q = Bygd.utland.byer[static_cast<size_t>(*A)]; Bygd.utland.brukt[nabo::Ved] += Q.lager[nabo::Ved]; Q.lager[nabo::Ved] = 0; Bygd.utland.laget[nabo::Mat] += 900; Q.lager[nabo::Mat] += 900; nabo::Se(Bygd.utland, *A, Bygd.Dag()); Juks::Gi(Bygd, VED, 60); for (const byhandel::Nytt& N : byhandel::NyMorgen(Bygd.byhandel, Bygd.utland, Bygd.Vi())) Sjekk(TEXT("det ene nye er at de mangler ved"), N.slag == byhandel::Nytt::Mangler && N.v.gir == nabo::Ved);
	});
	Let(); Vent(0.4); Ta(TEXT("104_byen_uten_avtale")); Gjor([=, this] { Klikk(FVector2D(Flatebredde() * 0.5 + 261.0, *Y)); }); Vent(0.6); Ta(TEXT("105_forslaget"));
	Gjor([this] { Sjekk(TEXT("mat og ved haster, men panelet stikker ikke fram bak forslaget"), Forraadhaster() && Nabotegning.Midt() && !Vinterpanel()); });
	Gjor([=, this] { Klikk(Svar()); Sjekk(TEXT("en gikk for å spørre om handel"), Bygd.Ute() == 1 && Bygd.byhandel.spurt.count(*A)); Sjekk(TEXT("de sa ja, og kom med varene"), Frem(true, [=, this] { const auto I = Bygd.byhandel.avtaler.find(*A); return I != Bygd.byhandel.avtaler.end() && I->second.handler > 0; })); }); Vent(0.4); Ta(TEXT("106_byttet"));
	Let(); Vent(0.4); Ta(TEXT("107_byen_med_avtale")); Gjor([=, this] { Klikk(FVector2D(Flatebredde() * 0.5 + 261.0, *Y)); }); Vent(0.6); Ta(TEXT("108_avtalen"));
	Gjor([=, this] { Klikk(Svar()); Sjekk(TEXT("det neste byttet er det siste"), Bygd.byhandel.avtaler[*A].slutt); Klikk(Svar()); Sjekk(TEXT("eller likevel ikke"), !Bygd.byhandel.avtaler[*A].slutt); Nabotegning.Lukk(); });
	// neste gang mangler vi veden
	Gjor([=, this] { Sjekk(TEXT("de kom, og vi hadde ikke veden"), Frem(false, [=, this] { return Bygd.byhandel.avtaler.count(*A) && Bygd.byhandel.avtaler[*A].venter >= 0; })); StellSaker(); Sjekk(TEXT("det står en lapp under dagen"), Saker.Num() == 1); Kameramal = (FVector2D(Nabosyn.Leirplass) + 0.5) * R; }); Vent(1.0); Ta(TEXT("109_de_venter"));
	Gjor([=, this] { Klikk(Sakboks(0).Sted + Sakboks(0).Str * 0.5); Sjekk(TEXT("lappen åpner avtalen"), Nabotegning.Apent()); }); Vent(0.6); Ta(TEXT("110_vi_mangler_det"));
	Gjor([=, this] { Nabotegning.Lukk(); Sjekk(TEXT("de gikk hjem, og avtalen er brutt"), Frem(false, [=, this] { return !Bygd.byhandel.avtaler.count(*A); }) && Bygd.byhandel.mistenksom.count(*A)); const std::string L = Bygd.Lagre(); gard::Bygd N; Sjekk(TEXT("handelen er med i lagringen"), N.Last(L) && N.Lagre() == L && N.byhandel == Bygd.byhandel); }); Vent(0.5); Ta(TEXT("111_brutt"));
}
