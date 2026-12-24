// Kjøres med -Selvtest -Reisende: en av hver sak fra dem som kommer innom, svart med klikk, og byggerne fra nabobyen i leiren
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

void ASkog::LagReisetest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Klikk = [this](FVector2D F) { Mus = F * Flateskala(); Trykk(); Slipp(); Mus = FVector2D(2, 200) * Flateskala(); };
	const TSharedRef<int32> A = MakeShared<int32>(-1);
	const auto Sak = [=, this](reisende::Slag S, bool bGjor, int32 Vare, int32 Antall, int32 Faar, int32 FaarAntall)
	{
		reisende::Sak Q; Q.slag = S; Q.gjor = bGjor; Q.nr = Bygd.reisen.nummer++; Q.dag = Bygd.Dag(); Q.frist = Bygd.Dag() + 1; Q.vare = Vare; Q.antall = Antall; Q.faar = Faar; Q.faarAntall = FaarAntall; if (S == reisende::Slag::Bytte) Q.by = *A;
		if (S == reisende::Slag::Mester) { Q.fag = static_cast<int32>(person::Fag::Smi); for (const Folk& F : Bygd.folk) if (!F.barn && Q.elever.size() < 2) Q.elever.push_back({F.id, F.navn}); }
		Bygd.reisen.saker = {Q}; Bygd.reisen.gjester = 0; StellSaker();
	};
	// det øverste svaret: til venstre når det er to, og ellers den øverste av tre. Høyden på arket følger teksten
	const auto Ja = [=, this] { if (Bygd.reisen.saker.empty()) return FVector2D(0, 0); byskjerm::Valg Q; Q.side = byskjerm::Ark::Reisende; Q.by = Bygd.reisen.saker[0].nr; byskjerm::Omgivelser O; O.bredde = Flatebredde(); O.maal = [this](const std::string& T) { return P->Bredde(UTF8_TO_TCHAR(T.c_str())); }; O.reisende = [this] { return Bygd.Reisesider(); }; const byskjerm::Skjerm S = byskjerm::Lag(Bygd.utland, Bygd.Vi(), byskjerm::Dagbok(), Q, O); if (S.knapper.size() < 2) return FVector2D(0, 0); const byskjerm::Knapp& K = S.knapper[1]; return FVector2D(K.x + K.b * 0.5, K.y + K.h * 0.5); };
	const auto Prov = [=, this](const TCHAR* Navn, reisende::Slag S, bool bGjor, int32 Vare, int32 Antall, int32 Faar, int32 FaarAntall)
	{
		Gjor([=, this] { Sak(S, bGjor, Vare, Antall, Faar, FaarAntall); Sjekk(TEXT("det står en lapp under dagen"), Saker.Num() == 1); Klikk(Sakboks(0).Sted + Sakboks(0).Str * 0.5); Sjekk(TEXT("lappen åpner arket"), Nabotegning.Apent()); }); Vent(0.5); Ta(Navn);
		Gjor([=, this] { Klikk(Ja()); StellSaker(); Sjekk(TEXT("svaret er gitt, og lappen er borte"), Bygd.reisen.saker.empty() && Saker.IsEmpty() && !Nabotegning.Apent()); });
	};
	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; const FIntPoint M = Rute(Hjem()); int32 Hus = 0; Juks::Avdekk(Bygd, M.X, M.Y, 30); for (int32 I = -28; I < 28 && Hus < 6; ++I) for (int32 X = -28; X < 28 && Hus < 6; ++X) if (Juks::Sett(Bygd, Slag::Hus, M.X + X, M.Y + I) >= 0) ++Hus; Juks::Gi(Bygd, VED, 60); Juks::Gi(Bygd, KAAL, 60); for (int32 I = 0; I < 4; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, false, M.X, M.Y + 2); *A = Juks::Tillit(Bygd, 30); Sjekk(TEXT("det finnes en by i nærheten"), *A >= 0); if (*A >= 0) nabo::Se(Bygd.utland, *A, Bygd.Dag()); Sjekk(TEXT("det er ledige senger"), Bygd.Sengene() > static_cast<int32>(Bygd.folk.size()));
	});
	Prov(TEXT("120_mesteren"), reisende::Slag::Mester, false, KAAL, reisende::MESTER_MAT, VED, 0); Gjor([this] { Sjekk(TEXT("en har lært å smi"), std::any_of(Bygd.folk.begin(), Bygd.folk.end(), [](const Folk& F) { return F.person.ferdighet[static_cast<int32>(person::Fag::Smi)] >= reisende::LAERT; })); });
	Prov(TEXT("121_bestillingen"), reisende::Slag::Bestilling, false, VED, 24, KRYSTALL, reisende::KRYSTALLER); Gjor([this] { Sjekk(TEXT("løftet er husket"), Bygd.reisen.avtaler.size() == 1); }); Prov(TEXT("122_henter_varene"), reisende::Slag::Bestilling, true, VED, 24, KRYSTALL, reisende::KRYSTALLER); Gjor([this] { Sjekk(TEXT("vi fikk krystallene"), Bygd.Antall(KRYSTALL) >= reisende::KRYSTALLER); });
	Prov(TEXT("123_paa_krita"), reisende::Slag::Krita, false, KAAL, 15, VED, 24); Prov(TEXT("124_vaerfast"), reisende::Slag::Vaerfast, false, 0, 2, 0, 2); Prov(TEXT("125_vil_bli"), reisende::Slag::Blir, false, 0, 0, 0, 0);
	Prov(TEXT("126_byggere"), reisende::Slag::Bytte, false, 0, reisende::BYTTE_FOLK, 0, 0);
	Gjor([this] { const auto Her = [this] { return std::any_of(Bygd.utland.flokker.begin(), Bygd.utland.flokker.end(), [](const nabo::Flokk& F) { return F.aerend == nabo::Aerend::Laan && F.vist && !F.hjem; }); }; for (int32 I = 0; I < 3 * DOGN && !Her(); ++I) { Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); } for (int32 I = 0; I < 1500; ++I) { Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); } Sjekk(TEXT("byggerne er framme"), Her()); SettNabosyn(); Kameramal = (FVector2D(Nabosyn.Leirplass) + 0.5) * R; }); Vent(1.0); Ta(TEXT("127_byggerne_er_her"));
	Prov(TEXT("128_de_vil_ha_vaare"), reisende::Slag::Bytte, true, 0, reisende::BYTTE_FOLK, 0, 0); Gjor([this] { Sjekk(TEXT("to av våre er på vei"), Bygd.Ute() == reisende::BYTTE_FOLK); const std::string L = Bygd.Lagre(); gard::Bygd N; Sjekk(TEXT("alt er med i lagringen"), N.Last(L) && N.reisen == Bygd.reisen && N.Lagre() == L); });
}
