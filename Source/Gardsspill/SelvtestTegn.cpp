// Selvtesten som kjøres med -Selvtest -Tegn. Se Selvtest.cpp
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

void ASkog::LagTegntest()
{
#include "Selvtest.inl"

	// spilleren sender en fugl, en drøm og et varsel i bålet, og ser hvem som så det og hva de tror
	const auto Paa = [=, this](int32 Nr) { const TArray<FAandknapp> L = Aandknapper(); const FAandknapp* K = L.FindByPredicate([Nr](const FAandknapp& Q) { return Q.Nr == Nr; }); if (!K) return false; Peker(K->Boks); return AandUnder(Mus) == Nr; }; const auto Trykk1 = [=, this](int32 Nr) { const bool bPaa = Paa(Nr); if (bPaa) Klikk(); return bPaa; };
	const auto Bort = [this] { Mus = FVector2D(Vindu.X * 0.5, 4); }; const auto Tast1 = [this](const FKey& K) { InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.0f)); }; const TSharedRef<int32> A = MakeShared<int32>(-1), B = MakeShared<int32>(-1), Husk = MakeShared<int32>(0);
	const auto Frem = [this](TFunction<bool()> Ferdig) { for (int32 I = 0; I < 2 * DOGN && !Ferdig(); ++I) { if (Bygd.tikk % DOGN == 0) for (const Vare V : {VED, KAAL, FISK}) Juks::Gi(Bygd, V, 20); Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); } return Ferdig(); };
	const auto By1 = [this] { return Aand.Saker.IsValidIndex(Aand.Sak) && Aand.Saker[Aand.Sak].slag == avgjorelse::Slag::Allianse ? Aand.Saker[Aand.Sak].gjelder.by : -1; }; const auto Finn1 = [=, this](avgjorelse::Slag S, int32 By) { for (int32 I = 0; I <= Aand.Saker.Num(); ++I) { if (Aand.Saker.IsValidIndex(Aand.Sak) && Aand.Saker[Aand.Sak].slag == S && Aand.Saker[Aand.Sak].gjelder.by == By) return true; if (!Trykk1(AANDBY + 1)) return false; } return false; };
	const auto Stemt = [this] { int32 Ut = 0; for (const TPair<int32, int32>& Q : Aand.Byttet) Ut += Q.Value == 1 ? 1 : -1; if (Aand.JaNa != Aand.Ja + Ut) return false; const avgjorelse::Spm& Q = Aand.Saker[Aand.Sak]; if (Q.slag == avgjorelse::Slag::Allianse) { const byskjerm::Paktside S = Bygd.Pakten(Q.gjelder.by); return Aand.JaNa == S.ja && Aand.NeiNa == S.nei; } const avgjorelse::Utfall U = Bygd.Stemmer(Q.slag, Q.gjelder.by); return Aand.JaNa == U.stemmer[1] && Aand.NeiNa == U.stemmer[0]; };
	const auto Plass1 = [this] { const FBoks K = Aandboks(); return !K.Treffer(Dagsted()) && K.Sted.Y + K.Str.Y < Byggknapp().Sted.Y && K.Sted.X + K.Str.X <= Flatebredde(); };
	Steg.Add([=, this]
	{
		Start = 0.0; Fart = 0; for (int32 I = 0; I < 9; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, false, 0, 0); const FIntPoint M = Rute(Hjem()); int32 N = 0; for (int32 Y = -8; Y < 10 && N < 5; Y += 5) for (int32 X = -9; X < 10 && N < 5; X += 6) if (Juks::Sett(Bygd, Slag::Hus, M.X + X, M.Y + Y) >= 0) ++N; for (const Vare V : {VED, KAAL, FISK, STEIN}) Juks::Gi(Bygd, V, 60);
		Tast1(EKeys::G); Sjekk(TEXT("uten en by å bestemme noe om, kan ikke tegnet sendes"), Apent == EPanel::Aand && Aand.Sak < 0 && !Aand.Hinder.IsEmpty()); Bort(); return true;
	}); Vent(0.3); Ta(TEXT("t0_ingen_by"));
	Steg.Add([=, this]
	{
		Tast1(EKeys::G); Sjekk(TEXT("G lukker panelet igjen"), Apent == EPanel::Ingen); for (int32 I = 0; I < static_cast<int32>(Bygd.utland.byer.size()) && *B < 0; ++I) if (Bygd.utland.byer[static_cast<size_t>(I)].lever) (*A < 0 ? *A : *B) = I;
		Sjekk(TEXT("to byer er kjent"), *A >= 0 && *B >= 0 && Juks::Byvenn(Bygd, *A, 60) && Juks::Byvenn(Bygd, *B, 60)); if (*B < 0) return true;
		Bygd.hevner.folk[Bygd.folk[1].id].by[*A] = hevn::FAMILIE; Bygd.hevner.folk[Bygd.folk[4].id].by[*A] = hevn::NAER_VENN; Bygd.aand.konto.poeng = 0; SeEtterEndringer(); Frem([this] { return Bygd.tikk % DOGN > 400 && Bygd.tikk % DOGN < NATT / 2; }); Meldinger.Reset(); Peker(Aandikon()); return true;
	}); Vent(0.3); Ta(TEXT("t1_knappen"));
	Steg.Add([=, this] { Klikk(); Bygd.aand.konto.poeng = 0; Aand.Regnet = -1.0; Sjekk(TEXT("knappen åpner panelet"), Apent == EPanel::Aand && Aand.Sak >= 0 && Plass1()); Bort(); return true; }); Vent(0.5);
	Steg.Add([=, this] { const size_t For = Bygd.tegnbok.l.size(); const bool bPaa = Trykk1(AANDSEND); Sjekk(TEXT("uten innflytelse sier panelet hvorfor, og ingenting sendes"), bPaa && Aand.Hinder == UTF8_TO_TCHAR(aand::Tekst(aand::Nei::Poeng)) && !Aand.bSendt && Bygd.tegnbok.l.size() == For); return true; }); Vent(0.2); Ta(TEXT("t2_for_lite"));
	Steg.Add([=, this] { Bygd.aand.konto.poeng = 14; Aand.Regnet = -1.0; return true; }); Vent(0.2);
	Steg.Add([=, this] { const int32 For = Aand.Sak; const bool bPil = Trykk1(AANDBY + 1) && Aand.Sak != For; Trykk1(AANDBY); Sjekk(TEXT("pilene bytter sak"), bPil && Aand.Sak == For); Finn1(avgjorelse::Slag::Allianse, *A); Sjekk(TEXT("den svarte fuglen kan velges"), By1() == *A && Trykk1(AANDMOTIV + 1) && Aand.Motiv == 1 && Aand.Hinder.IsEmpty() && Aand.Sjanser.Num() > 1); Paa(AANDSEND); return true; }); Vent(0.4); Ta(TEXT("t3_velger_fugl"));
	Steg.Add([=, this] { Klikk(); bool bVoksne = Aand.Tanker.Num() > 0; for (const tegn::Tolkning& T : Aand.Tanker) { const Folk* F = Bygd.Finn(T.folk); bVoksne &= F && !F->barn && T.motiv == tegn::Motiv::SvartFugl; } Sjekk(TEXT("fuglen er sendt, prisen er betalt, og bare voksne så den"), Aand.bSendt && Bygd.aand.konto.poeng == 13 && bVoksne && Aand.Alder >= 0.0); Bort(); return true; }); Vent(1.6); Ta(TEXT("t4_fuglen_kommer")); Vent(1.7); Ta(TEXT("t5_de_lurer")); Vent(3.0); Ta(TEXT("t5b_etter_tur"));
	Steg.Add([this] { return !Aandtenker() || Stegtid > 12.0; }); Steg.Add([=, this] { Sjekk(TEXT("panelet teller det samme som siden om alliansen"), Stemt() && Plass1()); return true; }); Ta(TEXT("t6_de_tror"));
	Steg.Add([this] { return Aand.Alder < 0.0 || Stegtid > 12.0; }); Steg.Add([=, this] { Sjekk(TEXT("fuglen er borte, og svaret står til man går videre"), Aand.Alder < 0.0 && Aand.bSendt); const std::string For = Bygd.Lagre(); const auto L = Bygd.tegnbok; Sjekk(TEXT("det folk tenkte, er med i lagringen"), Bygd.Last(For) && Bygd.tegnbok == L && L.l.size() >= static_cast<size_t>(Aand.Tanker.Num())); SeEtterEndringer(); Sjekk(TEXT("man kan velge et nytt tegn"), Trykk1(AANDFERDIG) && !Aand.bSendt); return true; });
	// drømmen, om natten
	Steg.Add([=, this] { Sjekk(TEXT("noen sover om natten"), Frem([this] { return aand::Mulige(Bygd, aand::Tegn::Drom, aand::ALLE).size() > 3; })); Bygd.aand.konto.poeng = 14; return true; }); Vent(0.5);
	Steg.Add([=, this] { Sjekk(TEXT("om natten ser ingen en fugl"), Aand.Hinder == UTF8_TO_TCHAR(aand::Tekst(aand::Nei::Natt))); Sjekk(TEXT("fanen viser drømmene"), Trykk1(AANDTEGN + 1) && Aand.Sovende.Num() > 3 && Plass1()); Sjekk(TEXT("man kan velge hvem som drømmer"), Trykk1(AANDHVEM + 1) && Aand.Hvem == Aand.Sovende[0] && Trykk1(AANDHVEM) && Aand.Hvem == aand::ALLE && Trykk1(AANDHVEM + 1)); Trykk1(AANDMOTIV + 5); *Husk = Aand.Hvem; Bort(); return true; }); Vent(0.4); Ta(TEXT("t7_velger_drom"));
	Steg.Add([=, this] { Sjekk(TEXT("bare den ene drømmer"), Trykk1(AANDSEND) && Aand.bSendt && Aand.Tanker.Num() == 1 && Aand.Tanker[0].folk == *Husk && Bygd.aand.konto.poeng == 12 && !Aand.Drommer.IsEmpty()); Bort(); return true; }); Vent(4.0); Ta(TEXT("t8_drommen")); Vent(3.0); Ta(TEXT("t9_etter_drommen"));
	// varselet i bålet, for dem som sitter der
	Steg.Add([=, this] { Aand.Alder = -1.0; Trykk1(AANDFERDIG); Frem([this] { return Bygd.tikk % DOGN > 400 && Bygd.tikk % DOGN < NATT / 2; }); Bygd.aand.konto.poeng = 14; return true; }); Vent(0.3);
	Steg.Add([=, this] { Sjekk(TEXT("fanen viser bålet"), Trykk1(AANDTEGN + 2) && Aand.Motiv == static_cast<int32>(tegn::Motiv::IldUlv)); Sjekk(TEXT("noen kommer til bålet"), Frem([this] { return aand::Mulige(Bygd, aand::Tegn::Baal, aand::ALLE).size() > 1; })); Aand.Regnet = -1.0; Bort(); return true; }); Vent(0.4); Ta(TEXT("t10_velger_baal"));
	Steg.Add([=, this] { Sjekk(TEXT("ulven viser seg i bålet"), Trykk1(AANDSEND) && Aand.bSendt && Aand.Ild >= 0 && Bygd.aand.konto.poeng == 11 && Aandlys(Aand.Ild) >= 0.0); Bort(); return true; }); Vent(3.0); Ta(TEXT("t11_ulven")); Vent(2.6); Ta(TEXT("t11b_etter_tur")); Steg.Add([this] { return !Aandtenker() || Stegtid > 12.0; }); Ta(TEXT("t12_etter_ulven"));
	Steg.Add([=, this] { Sjekk(TEXT("de som skiftet mening, er talt riktig"), Stemt() && Plass1()); Sjekk(TEXT("krysset lukker panelet"), [&] { Peker(Kryss(Aandboks())); Klikk(); return Apent == EPanel::Ingen; }()); Bort(); return true; }); Vent(0.5); Ta(TEXT("t13_bare_kartet"));
	// folk fra en sulten by, og en by som er på vei for å angripe
	Steg.Add([=, this] { Aand.Alder = -1.0; Bygd.aand.konto.poeng = 14; Bygd.utland.vet[static_cast<size_t>(*A)].forraad = 0; Frem([this] { return Bygd.tikk % DOGN > 400 && Bygd.tikk % DOGN < NATT / 2; }); Bygd.utland.vet[static_cast<size_t>(*A)].forraad = 0; Meldinger.Reset(); Tast1(EKeys::G); Aand.Regnet = -1.0; StellAand(0.0); if (Aand.bSendt) Trykk1(AANDFERDIG); Trykk1(AANDTEGN); Trykk1(AANDMOTIV); Sjekk(TEXT("en sulten by gir et spørsmål om folk på flukt"), Finn1(avgjorelse::Slag::Flyktninger, *A) && Aandsak().StartsWith(TEXT("Take in people from")) && Aand.Ja + Aand.Nei > 5 && Plass1()); Bort(); return true; }); Vent(0.4); Ta(TEXT("t14_flukt"));
	Steg.Add([=, this] { Sjekk(TEXT("fuglen kan sendes om folk på flukt"), Trykk1(AANDSEND) && Aand.bSendt && Stemt() && Bygd.tegnbok.l.back().sak == avgjorelse::Slag::Flyktninger); Bort(); return true; }); Vent(1.0); Steg.Add([this] { return !Aandtenker() || Stegtid > 12.0; }); Ta(TEXT("t15_etter_flukt"));
	Steg.Add([=, this] { Trykk1(AANDFERDIG); Tast1(EKeys::G); *B = Juks::Angrep(Bygd, 3, true); Tast1(EKeys::G); Sjekk(TEXT("en by som er på vei, kommer først"), *B >= 0 && Aand.Sak == 0 && Aand.Saker[0].slag == avgjorelse::Slag::Krig && Aand.Saker[0].gjelder.by == *B && Aandsak().StartsWith(TEXT("Stand against")) && Aand.Ja + Aand.Nei > 5 && Plass1()); Bygd.aand.konto.poeng = 14; Aand.Regnet = -1.0; Bort(); return true; }); Vent(0.4); Ta(TEXT("t16_angrep"));
	Steg.Add([=, this] { Sjekk(TEXT("tegnet teller hvem som er klare"), Trykk1(AANDSEND) && Aand.bSendt && Stemt() && Plass1()); Bort(); return true; }); Vent(1.0); Steg.Add([this] { return !Aandtenker() || Stegtid > 12.0; }); Ta(TEXT("t17_etter_angrep"));
}
