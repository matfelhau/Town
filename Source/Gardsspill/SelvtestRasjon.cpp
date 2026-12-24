// Selvtesten som kjøres med -Selvtest -Rasjon. Se Selvtest.cpp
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

void ASkog::LagRasjontest()
{
#include "Selvtest.inl"

	// matrasjonene midt på vinteren, med for lite mat. Tiden står. Til slutt beskjedene om liv og død
	const auto Mat = [this](int32 N) { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Lager) { T.varer[FISK] = 0; T.varer[KAAL] = N; N = 0; } };
	const auto Paa = [=, this](rasjon::Porsjon V) { const int32 I = Rasjonrader.Find(V); if (I < 0) return false; Peker(Rasjonboks(I)); return RasjonUnder(Mus) == I; };
	Steg.Add([=, this] { Start = 0.0; Fart = 0; Bygd.tikk = 3 * AARSDAGER * DOGN + 400; Mat(400); Apent = EPanel::Forraad; Kameramal = Hjem(); return Stegtid > 0.5; });
	Steg.Add([=, this] { Sjekk(TEXT("med nok mat er det ingenting å velge"), Vinterpanel() && Rasjonh == 0.0 && Rasjonrader.IsEmpty()); Mat(30); Meldinger.Reset(); return true; }); Vent(0.3);
	Steg.Add([this] { Sjekk(TEXT("er det for lite mat, kan man velge, og det kommer én beskjed"), Rasjonrader.Num() == 2 && Rasjonh > 0.0 && Meldinger.Num() == 1); Mus = FVector2D(Vindu.X * 0.5, Vindu.Y * 0.6); return true; }); Ta(TEXT("r1_velg"));
	Steg.Add([=, this] { Bygd.folk[3].barn = true; return Stegtid > 0.2; });
	Steg.Add([=, this] { Sjekk(TEXT("med barn i bygda kan barna få først"), Rasjonrader.Num() == 3 && Paa(rasjon::Porsjon::Halv)); return true; }); Vent(0.2); Ta(TEXT("r2_hjelp"));
	Steg.Add([=, this] { const int32 For = static_cast<int32>(Bygd.ting.size()); Paa(rasjon::Porsjon::Halv); Klikk(); Sjekk(TEXT("et klikk velger halv porsjon, og panelet blir stående"), Bygd.porsjon.valg == rasjon::Porsjon::Halv && Apent == EPanel::Forraad && static_cast<int32>(Bygd.ting.size()) == For); Paa(rasjon::Porsjon::Full); Klikk(); Sjekk(TEXT("valget kan ikke endres igjen samme dag"), Bygd.porsjon.valg == rasjon::Porsjon::Halv); Mus = FVector2D(Vindu.X * 0.5, Vindu.Y * 0.6); return true; }); Vent(0.2); Ta(TEXT("r3_valgt"));
	Steg.Add([=, this] { Mat(400); return Stegtid > 0.3; }); Steg.Add([=, this] { Sjekk(TEXT("det sies fra når det er nok igjen"), rasjon::Raadet(Bygd.porsjon, Matbygd) == rasjon::Raad::Nok && Rasjonh > 0.0); return true; }); Ta(TEXT("r4_nok"));
	Steg.Add([this] { Bygd.tikk += DOGN; return true; }); Vent(0.2); Steg.Add([=, this] { Paa(rasjon::Porsjon::Full); Klikk(); Sjekk(TEXT("neste dag kan man gå tilbake til full porsjon"), Bygd.porsjon.valg == rasjon::Porsjon::Full); return true; }); Vent(0.2);
	Steg.Add([this] { Sjekk(TEXT("er det nok mat, er valget borte"), Rasjonh == 0.0 && Rasjonrader.IsEmpty()); return true; });
	Steg.Add([this] { for (const Vanskelighet V : {Vanskelighet::Rolig, Vanskelighet::Hard}) { Bygd.vanskelighet = V; Bygd.tikk = (4 * AARSDAGER - Bygd.Vinterdager()) * DOGN + 400; const bool bHele = Bygd.Tid() == Aarstid::Vinter && VinterIgjen() == Bygd.Vinterdager() && Forraad().Dager == Bygd.Vinterdager(); Sjekk(TEXT("hele vinteren telles, også når den er kort eller lang"), bHele); } return true; });
	Steg.Add([this] { Apent = EPanel::Ingen; Meldinger.Reset(); Bygd.hendelser.clear(); const Hendelse::Slag Slagene[] = {Hendelse::Nytt, Hendelse::Varsel, Hendelse::Dod}; const char* Ord[] = {"Ada takes care of Leo", "Bo is starving and may die soon", "Ned died of old age"}; for (int32 I = 0; I < 3; ++I) { Hendelse H; H.slag = Slagene[I]; H.tekst = Ord[I]; Bygd.hendelser.push_back(H); }
		LesHendelser(); bool bAlle = Meldinger.Num() == 3; for (const char* O : Ord) bAlle &= Meldinger.ContainsByPredicate([O](const FMelding& M) { return M.Tekst == UTF8_TO_TCHAR(O); }); Sjekk(TEXT("varsler, dødsfall og ny verge får hver sin beskjed"), bAlle); return true; }); Vent(0.6); Ta(TEXT("r5_liv_og_dod"));
}
