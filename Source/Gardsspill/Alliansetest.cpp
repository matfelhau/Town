// Kjøres med -Selvtest -Allianse: spør den nærmeste byen om en allianse, får svar, og sier ja til en by som spør selv
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

void ASkog::LagAlliansetest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Frem = [this](TFunction<bool()> Ferdig) { for (int32 I = 0; I < 6 * DOGN && !Ferdig(); ++I) { if (Bygd.tikk % DOGN == 0) for (const Vare V : {VED, KAAL, FISK}) Juks::Gi(Bygd, V, 20); Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); } return Ferdig(); };
	const auto Klikk = [this](FVector2D F) { Mus = F * Flateskala(); Trykk(); Slipp(); Mus = FVector2D(2, 200) * Flateskala(); };
	// knappene står i Byskjerm. Midten av den tredje nederst på siden til byen, og av den nederst til høyre på siden om alliansen
	const auto Knapp = [this] { return FVector2D(Flatebredde() * 0.5 + 95.0, 82.0 + 356.0 - 23.0); }; const auto Svar = [this] { return FVector2D(Flatebredde() * 0.5 + 226.0, 96.0 + 320.0 - 21.0); };
	const TSharedRef<int32> A = MakeShared<int32>(-1), B = MakeShared<int32>(-1);

	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; for (int32 I = 0; I < 14; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, false, 0, 0); const FIntPoint M = Rute(Hjem()); int32 Hus = 0; for (int32 Y = -8; Y < 10 && Hus < 6; Y += 5) for (int32 X = -9; X < 10 && Hus < 6; X += 6) if (Juks::Sett(Bygd, Slag::Hus, M.X + X, M.Y + Y) >= 0) ++Hus; for (const Vare V : {VED, KAAL, FISK, STEIN}) Juks::Gi(Bygd, V, 60);
		for (int32 I = 0; I < static_cast<int32>(Bygd.utland.byer.size()) && *B < 0; ++I) if (Bygd.utland.byer[static_cast<size_t>(I)].lever) (*A < 0 ? *A : *B) = I;
		Sjekk(TEXT("to byer har venner her"), *A >= 0 && *B >= 0 && Juks::Byvenn(Bygd, *A, 60) && Juks::Byvenn(Bygd, *B, 60)); if (*B < 0) return; for (const int I : Bygd.utland.byer[static_cast<size_t>(*A)].naboer) if (Bygd.utland.byer[static_cast<size_t>(I)].lever) { nabo::Se(Bygd.utland, I, Bygd.Dag()); if (I != *B) { Bygd.utland.Venn(*A, I) = -50; break; } }
		{ minner::Hvem De, Ned; De.by = *A; Ned.id = 9999; Bygd.Husk(minner::Slag::Drap, De, Bygd.utland.byer[*A].navn, Ned, "Ned", {minner::Vitne{Bygd.folk[1].id, minner::Kilde::Hoerte, minner::Naer::Familie}, minner::Vitne{Bygd.folk[4].id, minner::Kilde::Hoerte, minner::Naer::Venn}}); } // to har mistet noen til dem
		Mus = FVector2D(2, 200) * Flateskala(); ApneByer(byskjerm::Ark::Byer, *A);
	});
	Vent(0.6); Ta(TEXT("95_byen")); Gjor([=, this] { Klikk(Knapp()); }); Vent(0.6); Ta(TEXT("96_alliansen"));
	Gjor([=, this] { const byskjerm::Paktside S = Bygd.Pakten(*A); Sjekk(TEXT("de som har mistet noen, sier nei, og flertallet ja"), S.nei >= 2 && S.ja > S.nei && S.hvorfor.empty()); Klikk(Svar()); Sjekk(TEXT("en gikk for å spørre"), Bygd.Ute() == 1); Sjekk(TEXT("svaret kommer hjem med budet"), Frem([=, this] { return Bygd.utland.vet[static_cast<size_t>(*A)].alliert; }) && Bygd.Ute() == 0); LesBynytt(); });
	Vent(0.4); Ta(TEXT("97_svaret")); Gjor([=, this] { Bygd.allianser.pakter[*A].bytter = {{Bygd.Dag() - 1, *B}, {Bygd.Dag(), *B}}; ApneByer(byskjerm::Ark::Byer, *A); }); Vent(0.6); Ta(TEXT("98_allierte")); Gjor([=, this] { Klikk(Knapp()); }); Vent(0.6); Ta(TEXT("99_alliert_side"));
	// en by spør selv. Lappen står under dagen til den er besvart
	Gjor([=, this] { Nabotegning.Lukk(); Bygd.oppsigelser = {}; Bygd.allianser.pakter[*A].bytter.clear(); Bygd.utland.tilbud = {}; Bygd.allianser.tilbud = *B; Bygd.allianser.frist = Bygd.Dag() + 1; }); Vent(0.6); Ta(TEXT("99b_de_spor"));
	Gjor([=, this] { StellSaker(); Sjekk(TEXT("det står en lapp under dagen"), Saker.Num() == 1); Klikk(Sakboks(0).Sted + Sakboks(0).Str * 0.5); Sjekk(TEXT("lappen åpner siden om alliansen"), Nabotegning.Apent()); }); Vent(0.6); Ta(TEXT("99c_svar_dem"));
	Gjor([=, this] { Klikk(Svar()); Sjekk(TEXT("et ja gir en allianse til"), Bygd.utland.vet[static_cast<size_t>(*B)].alliert && Bygd.allianser.tilbud < 0); StellSaker(); Sjekk(TEXT("lappen er borte"), Saker.IsEmpty()); Sjekk(TEXT("alliansene er med i lagringen"), [this] { const std::string L = Bygd.Lagre(); gard::Bygd N; return N.Last(L) && N.Lagre() == L; }()); Nabotegning.Lukk(); });
	// styreformen avgjør hvem som kan si opp en allianse: først vil bare høvdingen ut, og så bestemmer alle voksne
	Gjor([=, this]
	{
		Nabotegning.Lukk(); Bygd.minnebok = {}; Bygd.oppsigelser = {}; Bygd.selvstyre[static_cast<size_t>(selvstyre::Omraade::Forsvar)] = true; int Leder = 0; for (const Folk& F : Bygd.folk) if (!F.barn && !Leder) Leder = F.id; Bygd.styret.form = styre::Form::Hovding; Bygd.styret.ledere = {Leder};
		minner::Hvem De, Ned; De.by = *B; Ned.id = 9999; for (int32 I = 0; I < 3; ++I) Bygd.Husk(minner::Slag::Drap, De, Bygd.utland.byer[*B].navn, Ned, "Ned", {minner::Vitne{Leder, minner::Kilde::Hoerte, minner::Naer::Familie}});
		Bygd.Oppsigelsesmorgen(); Sjekk(TEXT("høvdingen tar det opp"), Bygd.oppsigelser.by == *B); StellSaker(); Sjekk(TEXT("det står en lapp om det"), Saker.Num() == 1 && Saker[0].slutt); LesBynytt(); ApneByer(byskjerm::Ark::Allianse, *B);
	});
	Vent(0.6); Ta(TEXT("99d_hovdingen_vil_ut")); Gjor([=, this] { Bygd.styret.form = styre::Form::Eldste; Bygd.styret.ledere.clear(); Nabotegning.Lukk(); ApneByer(byskjerm::Ark::Allianse, *B); }); Vent(0.6); Gjor([=, this] { Klikk(Svar()); Sjekk(TEXT("de voksne vil bli"), Bygd.utland.vet[static_cast<size_t>(*B)].alliert); }); Vent(0.6); Ta(TEXT("99e_de_voksne_vil_bli"));
	Gjor([=, this] { Bygd.styret.form = styre::Form::Hovding; for (const Folk& F : Bygd.folk) if (!F.barn && Bygd.styret.ledere.empty()) Bygd.styret.ledere = {F.id}; Nabotegning.Lukk(); ApneByer(byskjerm::Ark::Allianse, *B); }); Vent(0.6); Gjor([=, this] { Klikk(Svar()); Sjekk(TEXT("høvdingen får viljen sin"), !Bygd.utland.vet[static_cast<size_t>(*B)].alliert); }); Vent(0.6); Ta(TEXT("99f_det_er_slutt"));
}
