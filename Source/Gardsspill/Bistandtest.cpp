// Kjøres med -Selvtest -Bistand: en alliert ber om hjelp, innbyggerne bestemmer hvem som går, de slåss der og kommer hjem med nytt
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

void ASkog::LagBistandtest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const TSharedRef<int32> A = MakeShared<int32>(-1); const TSharedRef<int32> M = MakeShared<int32>(-1);
	const auto Stell = [=, this] { nabo::Verden& V = Bygd.utland; for (nabo::By& B : V.byer) { B.syk = B.sult = 0; B.tillit = FMath::Max(B.tillit, 60); B.lager[nabo::Mat] = FMath::Max(B.lager[nabo::Mat], 500); } nabo::By& F = V.byer[*M]; while (F.Voksne() < V.byer[*A].Voksne() + 2) F.folk.push_back({F.fro, F.nesteNr++, 20, F.biom}); V.Venn(*A, *M) = -60; V.sistTrussel = Bygd.Dag() + 1; };
	const auto Frem = [=, this](TFunction<bool()> Ferdig, int32 Dager) { for (int32 I = 0; I < Dager * DOGN && !Ferdig(); ++I) { if (Bygd.tikk % DOGN == 0) { Stell(); for (const Vare V : {VED, KAAL, FISK}) Juks::Gi(Bygd, V, 20); } Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); } return Ferdig(); };
	const auto Meldt = [this](const TCHAR* Ord) { return std::any_of(Bygd.dagbok.linjer.begin(), Bygd.dagbok.linjer.end(), [Ord](const byskjerm::Linje& L) { return FString(UTF8_TO_TCHAR(L.ord.c_str())).Contains(Ord); }); };
	const auto Venter = [this] { return Bygd.Bistandssak().by >= 0; };

	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; for (int32 I = 0; I < 8; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, false, 0, 0); for (const Vare V : {VED, KAAL, FISK, STEIN}) Juks::Gi(Bygd, V, 60); nabo::Verden& W = Bygd.utland; const nabo::Bygda Vi = Bygd.Vi();
		for (int32 I = 0; I < static_cast<int32>(W.byer.size()); ++I) if (*A < 0 && W.byer[I].lever && W.byer[I].Voksne() >= 8 && nabo::Reise(W, nabo::VI, I, Vi) <= 2) for (const int J : W.byer[I].naboer) if (*A < 0 && W.byer[J].lever && W.byer[J].Voksne() >= 8) { *A = I; *M = J; }
		Sjekk(TEXT("to byer som kan bli uvenner"), *A >= 0); if (*A < 0) return; Stell(); nabo::Se(W, *A, Bygd.Dag()); nabo::Se(W, *M, Bygd.Dag()); allianse::Inngaa(Bygd.allianser, W, *A, Bygd.Dag());
		Sjekk(TEXT("den allierte ber om hjelp"), Frem(Venter, 40) && Bygd.Bistandssak().by == *A && Meldt(TEXT("asks us to come and help"))); LesBynytt(); SettNabosyn(); Mus = FVector2D(2, 200) * Flateskala();
	});
	Vent(0.8); Ta(TEXT("150_lappen"));
	Gjor([=, this] { const auto L = Hentsaker(); const auto S = std::find_if(L.begin(), L.end(), [](const saker::Sak& Q) { return Q.ark == byskjerm::Ark::Hjelp; }); Sjekk(TEXT("lappen under dagen"), S != L.end()); if (S != L.end()) Apnesak(*S); Sjekk(TEXT("siden er åpen"), Nabotegning.Apent()); });
	Vent(0.6); Ta(TEXT("151_hvem_vil_gaa"));
	Gjor([=, this]
	{
		Mus = FVector2D(Flatebredde() * 0.5 + 226.0, 96.0 + 320.0 - 21.0) * Flateskala(); Trykk(); Slipp(); Mus = FVector2D(2, 200) * Flateskala(); // «Send a sign» nederst til høyre
		Sjekk(TEXT("tegnene er åpne på denne saken"), Apent == EPanel::Aand && !Nabotegning.Apent() && Aand.Saker.IsValidIndex(Aand.Sak) && Aand.Saker[Aand.Sak].slag == avgjorelse::Slag::Bistand);
	});
	Vent(0.6); Ta(TEXT("152_send_et_tegn"));
	Gjor([=, this]
	{
		Apne(EPanel::Ingen); const int32 Vil = Bygd.Bistandssak().vil, Ute = Bygd.Ute(); Sjekk(TEXT("noen vil gå"), Vil >= bistand::MINST_TO); Sjekk(TEXT("og de går når fristen er ute"), Frem([=] { return !Venter(); }, 4) && (avskjed::Venter(Bygd.avskjeder) || Bygd.Ute() > Ute) && Meldt(TEXT("left to help"))); Sjekk(TEXT("følget går samme dag, når de har tatt farvel"), Frem([=, this] { return Bygd.Ute() > Ute; }, 1) && !avskjed::Venter(Bygd.avskjeder)); LesBynytt(); ApneByer(byskjerm::Ark::Byer, *A);
	});
	Vent(0.6); Ta(TEXT("153_paa_vei"));
	Gjor([=, this] { Nabotegning.Lukk(); Sjekk(TEXT("spillet kan lagres mens de er borte"), [this] { const std::string L = Bygd.Lagre(); gard::Bygd Ny; return Ny.Last(L) && Ny.Lagre() == L; }()); Sjekk(TEXT("de kommer hjem og forteller hvordan det gikk"), Frem([=] { return Meldt(TEXT("Our people are back from")); }, 14)); LesBynytt(); ApneByer(byskjerm::Ark::Nytt); });
	Vent(0.6); Ta(TEXT("154_nytt_fra_byen"));
	Gjor([this] { Nabotegning.Lukk(); bool bRett = true; for (int32 V = 0; V < VARER; ++V) bRett &= Juks::Avvik(Bygd, static_cast<Vare>(V)) == 0; Sjekk(TEXT("varene stemmer"), bRett); });
}
