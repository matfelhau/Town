// Spiller åpningen med en liksommus: klikker på folk og drar bygninger slik en spiller gjør, og tar bilder. Kjøres med -Selvtest
#include "Spill.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"
#include "Utvikler.h"
#include "Kjerne/Juks.h"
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

// Den ferdige utgaven skriver ingen logg, og Unreal mister avslutningskoden når spillet går uten vindu. Derfor skrives svaret i selvtest.txt ved siden av bildene.
// Første linje er antall feil og antall sjekker, og så kommer ett navn på hver linje. Mangler filen, ble ikke testen ferdig
namespace { TArray<FString> Testfeil; int32 Testantall = 0; }
void ASkog::Sjekk(const TCHAR* Navn, bool bOk) { ++Testantall; if (!bOk) { ++Feil; Testfeil.Add(Navn); } UE_LOG(LogTemp, Display, TEXT("SELVTEST %s %s"), bOk ? TEXT("OK") : TEXT("FEIL"), Navn); }
void ASkog::Bilde(const TCHAR* Navn) { FScreenshotRequest::RequestScreenshot(Bildemappe / Navn + TEXT(".png"), true, false); Testpause = 0.35; }

void ASkog::LagTest()
{
	if (!FParse::Value(FCommandLine::Get(), TEXT("Bildemappe="), Bildemappe)) Bildemappe = FPaths::ProjectSavedDir() / TEXT("Bilder");
	IFileManager::Get().Delete(*(Bildemappe / TEXT("selvtest.txt")), false, false, true); // fra forrige kjøring
	if (FParse::Param(FCommandLine::Get(), TEXT("Raad"))) { Bygd.reisen.neste = reisende::ALDRI; LagRaadstest(); return; } // SelvtestRaad.cpp
	if (FParse::Param(FCommandLine::Get(), TEXT("Utvikler"))) { Utvikler->LagTest(); return; }
	if (FParse::Param(FCommandLine::Get(), TEXT("Forside"))) { Meny->LagTest(); return; }
	Bygd.reisen.neste = reisende::ALDRI; // ingen kommer innom av seg selv midt i en prøve. -Reisende lager sine egne
	// en ny selvtest er en egen fil og én linje her, og en linje i Tester/skjerm.sh
	struct FProve { const TCHAR* Navn; void (ASkog::*Lag)(); }; static const FProve Prover[] = {{TEXT("Byer"), &ASkog::LagBytest}, {TEXT("Krig"), &ASkog::LagKrigstest}, {TEXT("Allianse"), &ASkog::LagAlliansetest}, {TEXT("Fanger"), &ASkog::LagFangetest}, {TEXT("Handel"), &ASkog::LagHandelstest}, {TEXT("Reisende"), &ASkog::LagReisetest}, {TEXT("Hjelp"), &ASkog::LagHjelptest}, {TEXT("Bistand"), &ASkog::LagBistandtest}, {TEXT("Krigstog"), &ASkog::LagKrigstogtest}, {TEXT("Trinn"), &ASkog::LagTrinntest}, {TEXT("Marked"), &ASkog::LagMarkedstest}, {TEXT("Avskjed"), &ASkog::LagAvskjedstest}, {TEXT("Brygge"), &ASkog::LagBryggetest}, {TEXT("Ferdsel"), &ASkog::LagFerdselstest}, {TEXT("Bypil"), &ASkog::LagBypiltest}, {TEXT("Pek"), &ASkog::LagPektest}, {TEXT("Husbygg"), &ASkog::LagHusbyggtest}, {TEXT("Rasjon"), &ASkog::LagRasjontest}, {TEXT("Aaker"), &ASkog::LagAakertest}, {TEXT("Familie"), &ASkog::LagFamilietest}, {TEXT("Vinter"), &ASkog::LagVintertest}, {TEXT("Steder"), &ASkog::LagStedertest}, {TEXT("Hytter"), &ASkog::LagHyttertest}, {TEXT("Skole"), &ASkog::LagSkoletest}, {TEXT("Kro"), &ASkog::LagKrotest}, {TEXT("Omraader"), &ASkog::LagOmraadertest}, {TEXT("Haandverk"), &ASkog::LagHaandverktest}, {TEXT("Lege"), &ASkog::LagLegetest}, {TEXT("Tegn"), &ASkog::LagTegntest}, {TEXT("Ekstra"), &ASkog::LagEkstratest}, {TEXT("Graver"), &ASkog::LagGravtest}, {TEXT("Mur"), &ASkog::LagMurtest}, {TEXT("Stier"), &ASkog::LagStitest}, {TEXT("Tegnmur"), &ASkog::LagTegnmurtest}, {TEXT("Virketall"), &ASkog::LagVirketalltest}, {TEXT("Byen"), &ASkog::LagByentest}, {TEXT("Kronike"), &ASkog::LagKroniketest}, {TEXT("Sjeldent"), &ASkog::LagSjeldentest}, {TEXT("Vei"), &ASkog::LagVeitest}, {TEXT("Veivekst"), &ASkog::LagVeiveksttest}, {TEXT("Styre"), &ASkog::LagStyretest}, {TEXT("Film"), &ASkog::LagFilmtest}, {TEXT("Aapning"), &ASkog::LagAapningstest}};
	for (const FProve& Q : Prover) if (FParse::Param(FCommandLine::Get(), Q.Navn)) { (this->*Q.Lag)(); return; }
#include "Selvtest.inl"
	Vent(3.2); Ta(TEXT("01_mork")); Steg.Add([this] { return Start < 4.7; }); Ta(TEXT("02_vaakner")); Steg.Add([this] { return Start <= 0.0; }); Vent(0.8); Ta(TEXT("03_lysningen"));
	// målet viser først Bo, så et tre
	Steg.Add([=, this] { Mus = FVector2D(MARG + 20, MARG + TOPP + 8) * Flateskala(); Klikk(); TArray<FMerke> M; Malmerker(M); Sjekk(TEXT("det første målet viser Bo og et tre"), Visermal == 0 && M.Num() == 2 && M[0].Nr == 1 && M[1].Nr == 2); Mus = FVector2D(Vindu.X * 0.5, 4); return true; }); Vent(0.3); Ta(TEXT("03b_maalet_viser")); Steg.Add([this] { Visermal = -1; return true; });
	const auto Gjor1 = [](Fritid S) { return [S](const Folk& F) { return (F.plan.gjor == Gjor::Ingenting || F.plan.gjor == Gjor::Dekk) && F.fritid == S && F.steg == 0 && F.bane.empty(); }; };
	const auto Fritid1 = [=, this](const TCHAR* Navn, Fritid S, const TCHAR* Bilde1) { Steg.Add([=, this] { Fart = 4; bool b = false; for (const Folk& F : Bygd.folk) b |= Gjor1(S)(F) && F.friTid > 40; if (b || Stegtid > 25) { Fart = 1; Sjekk(Navn, b); return true; } return false; }); Naermere(Gjor1(S)); Ta(Bilde1); };
	Fritid1(TEXT("noen satte seg ved bålet"), Fritid::Sitt, TEXT("03b_sitter")); Fritid1(TEXT("to begynte å prate"), Fritid::Prat, TEXT("03c_prater"));
	// boblene sier hva samtalen endte med
	const auto Endte = [=, this](const TCHAR* Navn, Hendelse::Slag S, const TCHAR* Bilde1) { Steg.Add([=, this] { Fart = 0; for (Folk& F : Bygd.folk) if (Gjor1(Fritid::Prat)(F) && F.med >= 0) F.utfall = {static_cast<int>(S), F.med, Bygd.tikk}; Praten.Nullstill(); return true; }); Vent(0.4); Steg.Add([=, this] { bool b = false; for (const Folk& F : Bygd.folk) if (const Folk* M = replikk::Snakker(Bygd, F)) for (const FBoble& O : Bobler) b |= replikk::Saker(Bygd, F, *M)[0].vekt == 100 && O.Ord.Len() > 4; Sjekk(Navn, b); return true; }); Ta(Bilde1); };
	Endte(TEXT("krangelen høres i boblene"), Hendelse::Krangel, TEXT("03c_krangler")); Endte(TEXT("forsoningen høres i boblene"), Hendelse::Forsonet, TEXT("03c_forsones")); Steg.Add([this] { Fart = 1; return true; });
	Steg.Add([this] { Zoommal = UTSIKT; Kameramal = Hjem(); return Stegtid > 0.9; });
	// klikk på en person i verden åpner panelet, klikk på bar bakke lukker det uten å endre noe, og å dra i en person flytter bare kartet
	Steg.Add([=, this] { Mus = Skjerm(0, 0) + (Vis.Find(Finn("Bo")->id)->Sted - FVector2D(0, 18)) * Zoom; Klikk(); Sjekk(TEXT("klikk på en person åpner panelet"), Valgt != 0); return true; }); Vent(0.4); Ta(TEXT("03d_panel_ved_person"));
	Steg.Add([=, this] { const TArray<FBoks> K = Jobbknapper(); int32 Smed = -1; bool bRett = true; for (int32 I = 0; I < UE_ARRAY_COUNT(Yrker); ++I) { const Jobb J = Yrker[I].Jobb; if (J == Jobb::Smi) Smed = I; bRett &= Savner(J).IsEmpty() == (J != Jobb::Sank && J != Jobb::Skog && J != Jobb::Laerer && J != Jobb::Smi && J != Jobb::Lege); } Mus = (K[Smed].Sted + K[Smed].Str * 0.5) * Flateskala(); Sjekk(TEXT("jobbene som mangler bygning, sier hvilken"), bRett && JobbUnder(Mus) == Smed && Savner(Jobb::Smi) == TEXT("Smithy")); return true; }); Vent(0.2); Ta(TEXT("03e_mangler_bygning")); Steg.Add([this] { Mus = FVector2D(Vindu.X * 0.5, 4); return true; });
	Steg.Add([=, this] { const FIntPoint C = Rute(Hjem()) - FIntPoint(21, 17); for (int32 Y = C.Y + 12; Y < C.Y + 24; ++Y) for (int32 X = C.X + 14; X < C.X + 30; ++X) { Mus = Skjerm(X + 0.5, Y + 0.5); const FIntPoint Q = Maalrute(Mus); if (!PaaFlate(Mus) && !FolkUnder(Mus) && Bygd.JobbPaa(Q.X, Q.Y) == Jobb::Ingen) { Klikk(); bool bUendret = !Valgt; for (const Folk& F : Bygd.folk) bUendret &= F.jobb == Jobb::Ingen; Sjekk(TEXT("klikk på bar bakke lukker panelet"), bUendret); return true; } } Sjekk(TEXT("fant bar bakke"), false); return true; });
	Steg.Add([=, this] { Mus = Skjerm(0, 0) + (Vis.Find(Finn("Bo")->id)->Sted - FVector2D(0, 18)) * Zoom; Trykk(); Mus += FVector2D(40, 0); return true; }); Vent(0.2); Steg.Add([=, this] { const bool bDrar = Dra == EDra::Kart; Slipp(); Sjekk(TEXT("folk kan ikke dras"), bDrar && !Valgt); Kameramal = Hjem(); Mus = FVector2D(Vindu.X * 0.5, 4); return true; }); Vent(0.9);
	Gi("Bo", [=] { const Ting* T = Naer(Slag::Tre, Sted(27, 18)); return FVector2D(T->x + 0.5, T->y + 0.5); }, Jobb::Hogg, TEXT("04_klikk_tre"));
	Sett(Slag::Aaker, [=] { return Sted(17.5, 21); }, TEXT("05_dra_jorde")); Gi("Ned", [=] { return Sted(17.5, 20.5); }, Jobb::Dyrk, nullptr); GiIkon("Ada", Jobb::Gruve, TEXT("05b_jobbpanel"));
	Vent(5.0); Naermere([](const Folk& F) { return F.navn == "Bo"; }); Ta(TEXT("06_arbeid")); Steg.Add([this] { Zoommal = UTSIKT; Kameramal = Hjem(); return true; }); Steg.Add([this] { Fart = 1; return !Fall.IsEmpty() && Fall[0].Tid > 0.55; }); Ta(TEXT("07_treet_faller"));
	TilDet(TEXT("Bo skaffet ved"), 20, [this] { return Bygd.laget[VED] >= tall::START_VED + 12; });
	Sett(Slag::Hus, [=] { return Plass(Slag::Hus); }, TEXT("08_dra_hus")); Gi("Ida", [Hus] { return *Hus; }, Jobb::Bygg, nullptr);
	TilDet(TEXT("byggingen kom i gang"), 40, [this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Tomt && T.arbeid < 24000) return true; return false; }); Ta(TEXT("09_bygger"));
	TilDet(TEXT("huset ble ferdig"), 30, [this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Hus) return true; return false; }); Vent(0.5); Ta(TEXT("10_huset_ferdig"));
	TilDet(TEXT("det ble natt"), 30, [this] { return Bygd.tikk % DOGN > NATT + 170; }); Vent(1.0); Ta(TEXT("11_natt"));
	TilDet(TEXT("ny dag"), 20, [this] { return Bygd.tikk % DOGN < 300 && Bygd.Dag() > 1; });
	Sett(Slag::Hus, [=] { return Plass(Slag::Hus); }, nullptr); GiIkon("Ida", Jobb::Bygg, nullptr);
	TilDet(TEXT("grønnsakene ble høstet"), 60, [this] { return Bygd.laget[KAAL] >= tall::START_KAAL + 18; }); TilDet(TEXT("hus nummer to"), 90, [this] { int32 N = 0; for (auto& [Id, T] : Bygd.ting) N += T.slag == Slag::Hus; return N > 1; });
	GiIkon("Ada", Jobb::Hogg, nullptr);
	Steg.Add([this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Lager) { Bygd.GiVarer(Id, KAAL, 40); break; } return true; }); // hvor lett det er å skaffe maten, prøves i vinter_test
	// to små hus har bare senger til de fire, så det trengs en etasje før noen flytter inn
	Steg.Add([this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Lager) { Bygd.GiVarer(Id, VED, 40); Bygd.GiVarer(Id, STEIN, 20); break; } Sjekk(TEXT("et hus kan få en etasje"), Bygd.ByggUt(Bygd.Alle(Slag::Hus)[0], husbygg::Del::Etasje)); return true; });
	TilDet(TEXT("etasjen ga to senger til"), 90, [this] { return Bygd.Sengene() == 6; });
	TilDet(TEXT("det kom en ny person"), 60, [this] { return Bygd.folk.size() > 4; });
	TilDet(TEXT("dag"), 30, [this] { const int32 T = Bygd.tikk % DOGN; return T > 500 && T < 900; }); Vent(0.5); Ta(TEXT("12_bygda")); LagSyntest(); Musepeker->LagTest(); Steg.Add([this] { Mus = (Kortsted(1) + FVector2D(KB, KH) * 0.5) * Flateskala(); return Stegtid > 0.4; }); Ta(TEXT("12b_peker_paa_bo")); Steg.Add([=, this] { Tilbygg(Slag::Hus); return Stegtid > 0.4; }); Ta(TEXT("12c_peker_paa_hus"));
	// menyen: hver bygning ligger i en fane, klikk i den gjør ikke noe i bygda, og Esc lukker den før pausemenyen
	Steg.Add([=, this]
	{
		const auto Esc = [this] { InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape, IE_Pressed, 1.0f)); }; const size_t For = Bygd.ting.size(); const int32 ForsteNye = Bygd.ting.rbegin()->first + 1; bool bAlle = true; for (const FByggverk& B : Byggverk) bAlle &= Tilbygg(B.Slag) && Byggfane == B.Fane; Sjekk(TEXT("alle bygningene kan nås i menyen"), bAlle);
		Mus = (Byggmeny().Sted + FVector2D(3, 60)) * Flateskala(); Klikk(); Sjekk(TEXT("klikk i menyen gjør ikke noe i bygda"), Apent == EPanel::Bygg && PaaFlate(Mus) && Bygd.ting.size() == For && !Valgt);
		Esc(); Sjekk(TEXT("Esc lukker byggemenyen først"), Apent == EPanel::Ingen && !bMeny); const int32 Fane1 = Byggfane; Peker(Byggknapp()); Klikk(); const bool bApnet = Apent == EPanel::Bygg && Byggfane == Fane1; Klikk(); Sjekk(TEXT("Build åpner på den forrige fanen, og lukker igjen"), bApnet && Apent == EPanel::Ingen);
		// et klikk løfter bygningen, og Esc, høyreklikk eller et klikk på en knapp legger den fra seg
		Tilbygg(Slag::Lager); Klikk(); const bool bLoftet = Dra == EDra::Bygg && DraSlag == Slag::Lager && Apent == EPanel::Ingen; Esc(); const bool bEsc = Dra == EDra::Ingen && !bMeny; Tilbygg(Slag::Lager); Klikk(); InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::RightMouseButton, IE_Pressed, 1.0f)); const bool bHoyre = Dra == EDra::Ingen; Tilbygg(Slag::Lager); Klikk(); Peker(Byggknapp()); Klikk(); const bool bKnapp = Dra == EDra::Ingen && Apent == EPanel::Bygg; Esc();
		Sjekk(TEXT("et klikk løfter bygningen, og den kan legges fra seg"), bLoftet && bEsc && bHoyre && bKnapp && Bygd.ting.size() == For);
		// med Shift settes to jorder etter hverandre uten å åpne menyen igjen
		{ TArray<int32> Nye; bTestshift = true; Tilbygg(Slag::Aaker); Klikk(); bool bIgjen = true; for (int32 I = 0; I < 2; ++I) { TSet<int32> Var; for (auto& [Id, T] : Bygd.ting) Var.Add(Id); for (int32 Y = Rute(Hjem()).Y - 5; Y < Rute(Hjem()).Y + 9 && Nye.Num() == I; ++Y) for (int32 X = Rute(Hjem()).X - 9; X < Rute(Hjem()).X + 11 && Nye.Num() == I; ++X) { Mus = Skjerm(X + 0.5, Y + 0.5); const FIntPoint Q = Byggested(Slag::Aaker, Mus); if (PaaFlate(Mus) || !Bygd.KanBygge(Slag::Aaker, Q.X, Q.Y)) continue; Klikk(); for (auto& [Id, T] : Bygd.ting) if (!Var.Contains(Id)) { Nye.Add(Id); break; } } bIgjen &= Dra == EDra::Bygg; } bTestshift = false; Esc(); Sjekk(TEXT("Shift setter ned flere etter hverandre"), Nye.Num() == 2 && bIgjen && Dra == EDra::Ingen && !bMeny); }
		TArray<int32> Tomme; for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Aaker && Id >= ForsteNye) Tomme.Add(Id); bool bBorte = Tomme.Num() >= 2; for (const int32 Id : Tomme) bBorte &= Bygd.Fjern(Id);
		Sjekk(TEXT("prøvejordene er fjernet igjen"), bBorte); Tilbygg(Slag::Lager); Klikk(); *Hus = Plass(Slag::Lager); return true;
	});
	Steg.Add([=, this] { Mus = FMath::Lerp(Mus, Skjerm(Hus->X, Hus->Y), 0.12); return Stegtid > 0.8; }); Ta(TEXT("12d_klikk_lager"));
	Steg.Add([=, this]
	{
		// der det alt står noe, blir den værende i hånden
		const size_t For = Bygd.ting.size(); for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Baal) Mus = Skjerm(T.x + 0.5, T.y + 0.5); if (!PaaFlate(Mus)) { Klikk(); Sjekk(TEXT("på et opptatt sted blir bygningen i hånden"), Dra == EDra::Bygg && Bygd.ting.size() == For); }
		Mus = Skjerm(Hus->X, Hus->Y); Klikk(); Sjekk(TEXT("neste klikk setter bygningen ned"), Dra == EDra::Ingen && Bygd.ting.size() > For); Mus = FVector2D(Vindu.X * 0.5, 4); return true;
	});
	// musa: den zoomer mot det den peker på, og boksen sier hva det er
	{
		TSharedRef<FVector2D> Festet = MakeShared<FVector2D>(0, 0); Steg.Add([=, this] { Kameramal = Hjem(); return Stegtid > 1.2; }); Steg.Add([=, this] { Mus = Vindu * FVector2D(0.7, 0.4); *Festet = TilVerden(Mus); Zoomtil(2.5); return true; }); Vent(1.8);
		Steg.Add([=, this] { Sjekk(TEXT("det musa peker på, blir stående når man zoomer"), FVector2D::Distance(TilVerden(Mus), *Festet) < 6.0); Mus = Vindu * 0.5; Zoomtil(UTSIKT); return true; }); Vent(1.5);
		Steg.Add([=, this] { const Ting& T = Bygd.ting.at(Bygd.Alle(Slag::Lager)[0]); Kameramal = FVector2D(T.x + 1.5, T.y + 1.0) * R; return Stegtid > 1.0; });
		Steg.Add([=, this] { const Ting& T = Bygd.ting.at(Bygd.Alle(Slag::Lager)[0]); if (Stegtid < 0.1 || FolkUnder(Mus)) for (int32 I = 0; I < T.b * T.h; ++I) { Mus = Skjerm(T.x + I % T.b + 0.5, T.y + I / T.b + 0.5); if (!FolkUnder(Mus)) break; } return Stegtid > 0.8; });
		Steg.Add([=, this] { Sjekk(TEXT("boksen forteller om lageret"), Peketittel == TEXT("Storage") && Pekelinjer.Num() >= 2 && Peketid > 0.3);
			const TArray<FBoks> Foer = Meldeboks; const double B = Flatebredde(); const FVector2D Str(190, 96); bool bFri = true; Meldeboks = {{FVector2D(B * 0.5 - 90, 70), FVector2D(180, 22)}, {FVector2D(B * 0.5 - 60, 96), FVector2D(120, 22)}};
			for (double Y = 8.0; Y < 540.0; Y += 13.0) for (double X = 8.0; X < B; X += 17.0) { const FBoks K{Pekested(FVector2D(X, Y), Str), Str}; bFri &= K.Sted.X >= 0.0 && K.Sted.Y >= 0.0 && K.Sted.X + Str.X <= B && K.Sted.Y + Str.Y <= 540.0 && !K.Treffer(Dagsted()) && !K.Treffer({FVector2D(MARG, MARG), Venstre}); for (const FBoks& M : Meldeboks) bFri &= !K.Treffer(M); }
			Meldeboks = Foer; Sjekk(TEXT("boksen dekker aldri tallene, dagen eller en melding"), bFri); return true; }); Ta(TEXT("12f_peker_paa_lager"));
		Steg.Add([=, this] { for (const int Id : Bygd.Alle(Slag::Aaker)) if (Bygd.ting.at(Id).saadd) { const Ting& T = Bygd.ting.at(Id); Kameramal = FVector2D(T.x, T.y) * R; Mus = Skjerm(T.x + 0.5, T.y + 0.5); break; } return Stegtid > 1.8; }); Ta(TEXT("12g_peker_paa_jorde"));
		Steg.Add([=, this] { Mus = FVector2D(Vindu.X * 0.5, 4); bTestalt = true; return Stegtid > 0.3; }); Ta(TEXT("12h_navn_med_alt"));
		Steg.Add([=, this] { bTestalt = false; Velg(Finn("Bo")->id, true); { TArray<FBoks> K = Jobbknapper(); K.Add(Folgknapp()); K.Add(Tallsnarvei()); K.Add(Slektsnarvei()); for (const FKortknapp& Q : Kortknapper()) K.Add(Q.Boks); bool bFri = true; const auto Over = [](const FBoks& A, const FBoks& B) { return A.Sted.X < B.Sted.X + B.Str.X && B.Sted.X < A.Sted.X + A.Str.X && A.Sted.Y < B.Sted.Y + B.Str.Y && B.Sted.Y < A.Sted.Y + A.Str.Y; }; for (int32 I = 0; I < K.Num(); ++I) for (int32 J = I + 1; J < K.Num(); ++J) bFri &= !Over(K[I], K[J]); Sjekk(TEXT("ingen knapper i jobbpanelet ligger oppå hverandre"), bFri); } Peker(Folgknapp()); const int32 Bo = Finn("Bo")->id; Klikk(); Sjekk(TEXT("Follow følger personen"), Folges == Bo && !Valgt); return true; }); Vent(1.5);
		Steg.Add([=, this] { Sjekk(TEXT("bildet holder seg på den man følger"), Folges && FVector2D::Distance(Kamera, Vis.Find(Folges)->Sted - FVector2D(0, 20)) < 24.0); return true; }); Ta(TEXT("12i_folger_bo"));
		Steg.Add([=, this] { InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape, IE_Pressed, 1.0f)); Sjekk(TEXT("Esc slutter å følge"), !Folges && !bMeny); return true; });
		// målet: de seks første har merker, og et klikk på målet viser og skjuler dem
		Steg.Add([=, this] { const int32 For = Bygd.maalnr; bool bAlle = true; for (int32 I = 0; I < 10; ++I) { Bygd.maalnr = I; TArray<FMerke> M; bAlle &= Malmerker(M) == (I < 6); } Bygd.maalnr = For; Sjekk(TEXT("målene som er ett klikk, har merker"), bAlle);
			TArray<FMerke> M; const bool bKan = Malmerker(M); Mus = (FVector2D(MARG + 20, MARG + TOPP + 8)) * Flateskala(); Klikk(); const bool bPaa = Visermal >= 0; Klikk(); Sjekk(TEXT("et klikk på målet viser merkene, og et til skjuler dem"), bPaa == bKan && Visermal < 0); return true; });
	}
	// varene: tallene øverst åpner alle varene, og bare det bygda har hatt, vises
	Steg.Add([=, this]
	{
		Peker(Vareknapp()); Klikk(); const size_t For = Bygd.ting.size(); bool bAlle = Apent == EPanel::Varer; Peker(Varemeny()); Klikk(); bAlle &= Apent == EPanel::Varer && Bygd.ting.size() == For; Sjekk(TEXT("varene åpnes, og klikk i dem gjør ikke noe i bygda"), bAlle);
		// her er det hogd, hugget stein og høstet, men ingen har plukket bær ennå (de ledige kan ha fisket)
		const auto For1 = Bygd.laget[BAER]; const bool bSkjult = !Kjent(BAER); Bygd.laget[BAER] = 1; const bool bVises = Kjent(BAER); Bygd.laget[BAER] = For1; Sjekk(TEXT("en vare vises først når bygda har hatt den"), bSkjult && bVises && Kjent(VED) && Kjent(STEIN) && Kjent(KAAL));
		Sjekk(TEXT("streken viser hvor fullt lageret er"), Fullt(VED) > 0.0 && Fullt(VED) <= 1.0 && Fullt(BAER) == 0.0);
		const double Hoyde = Varemeny().Str.Y; villvarer::Sted S{villvarer::Slag::Daddel, 0, 8, 0}, K{villvarer::Slag::Kaktusfrukt, 0, 4, 0}; villvarer::Plukk(S, Bygd.villmark.bod, 8); villvarer::Plukk(K, Bygd.villmark.bod, 4); villvarer::Sted B1{villvarer::Slag::Banan, 0, 9, 0}, L1{villvarer::Slag::Legeplante, 0, 2, 0}; villvarer::Plukk(B1, Bygd.villmark.bod, 9); villvarer::Plukk(L1, Bygd.villmark.bod, 2); villvarer::Sted V1{villvarer::Slag::Svovel, 0, 6, 0}, S1{villvarer::Slag::Salt, 0, 5, 0}; villvarer::Plukk(V1, Bygd.villmark.bod, 6); villvarer::Plukk(S1, Bygd.villmark.bod, 5); Sjekk(TEXT("varer fra langt borte får sin egen gruppe"), Varemeny().Str.Y > Hoyde + 20.0); return true;
	});
	Vent(0.2); Ta(TEXT("varer_langt_borte")); Steg.Add([=, this] { Bygd.villmark = {}; return true; });
	Vent(0.3); Ta(TEXT("12e_varer"));
	Steg.Add([=, this] { InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape, IE_Pressed, 1.0f)); const bool bEsc = Apent == EPanel::Ingen && !bMeny; Peker(Vareknapp()); Klikk(); Klikk(); Sjekk(TEXT("Esc og et nytt klikk lukker varene"), bEsc && Apent == EPanel::Ingen); return true; });
	Steg.Add([this] { Mus = (Fartsted(0) + FVector2D(KNAPP, TOPP) * 0.5) * Flateskala(); Trykk(); Slipp(); Sjekk(TEXT("pauseknappen virker"), Fart == 0); Mus = (Fartsted(1) + FVector2D(KNAPP, TOPP) * 0.5) * Flateskala(); Trykk(); Slipp(); Sjekk(TEXT("spillknappen virker"), Fart == 1); Mus = (Fartsted(2) + FVector2D(KNAPP, TOPP) * 0.5) * Flateskala(); return true; }); Vent(0.3); Ta(TEXT("12j_fart_forklart"));
	Steg.Add([this] { Mus = FVector2D(Vindu.X * 0.5, 4); return true; });
	Steg.Add([this] { Zoommal = 1.0; Bildetid.Reset(); return true; }); Vent(2.5); Ta(TEXT("13_oversikt"));
	// i alle fire hjørnene, langt ute og nær, skal utsnittet holde seg innenfor skogen
	for (const double Z : {4.0, 1.0}) for (int32 I = 0; I < 4; ++I)
	{
		Steg.Add([this, Z, I] { Zoommal = Z; Kameramal = FVector2D(I % 2 ? 1e5 : -1e5, I / 2 ? 1e5 : -1e5); return Stegtid > 1.2; });
		Steg.Add([this, Z, I] { const FVector2D A = TilVerden(FVector2D::ZeroVector), C = TilVerden(Vindu); Sjekk(*FString::Printf(TEXT("ingen svart kant i hjørne %d, zoom %.0f"), I, Z), A.X >= -KANT * R - 0.01 && A.Y >= -KANT * R - 0.01 && C.X <= (Bygd.B + KANT) * R + 0.01 && C.Y <= (Bygd.H + KANT) * R + 0.01); Sjekk(*FString::Printf(TEXT("kjent land er fortsatt i bildet i hjørne %d, zoom %.0f"), I, Z), SerKjent(Kamera, Zoom * 0.95)); return true; });
		if (Z == 1.0 && I % 3 == 0) Ta(I ? TEXT("15_hjorne_nede") : TEXT("14_hjorne_oppe"));
	}
	DraUt(TEXT("15"));
	Steg.Add([this] { Kameramal = Hjem(); for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Lager) { Bygd.GiVarer(Id, VED, FMath::Max(0, 146 - T.varer[VED])); Bygd.GiVarer(Id, STEIN, FMath::Max(0, 100 - T.varer[STEIN])); break; } return true; }); Vent(0.3); Ta(TEXT("16_lagerstrek"));
	// oversiktskartet: et klikk flytter kameraet, verden bak får det ikke, og H går hjem
	const auto Tast = [this](FKey K) { InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.0f)); };
	// kartknappen, og lappene for saker som venter. Byene er ikke koblet inn her, så prøven lager to saker selv
	const auto Midtpaa = [this](const FBoks& K) { Mus = (K.Sted + K.Str * 0.5) * Flateskala(); };
	Steg.Add([=, this] { Midtpaa(Kartikon()); return Stegtid > 0.3; }); Ta(TEXT("16b_kartknapp"));
	Steg.Add([=, this] { const bool bPaa = PaaFlate(Mus) && KnappUnder(Mus) == 7; Klikk(); const bool bAapen = bKart; Klikk(); Sjekk(TEXT("kartknappen åpner og lukker kartet"), bPaa && bAapen && !bKart); Sjekk(TEXT("knappene ved varene dekker ikke hverandre eller dagen"), !Kartikon().Treffer(Tallikon()) && !Kartikon().Treffer(Dagsted()) && !Kartikon().Treffer({FVector2D(MARG, MARG), Venstre})); return true; });
	TSharedRef<nabo::Verden> Byer = MakeShared<nabo::Verden>(); TSharedRef<int32> Apnet = MakeShared<int32>(0);
	Steg.Add([=, this]
	{
		Byer->byer.resize(2); Byer->vet.resize(2); Byer->byer[0].navn = "Oakrest"; Byer->byer[1].navn = "Bloomstead"; Byer->tilbud = {1, nabo::Stein, 18, nabo::Mat, 22, 21}; Byer->krav.by = 0; Byer->krav.frist = 22; Byer->krav.gods[nabo::Mat] = 40; Byer->krav.gods[nabo::Ved] = 28; Byer->krav.gods[nabo::Stein] = 9;
		Hentsaker = nullptr; StellSaker(); Sjekk(TEXT("ingen lapper når byene ikke er koblet inn"), Saker.IsEmpty()); Hentsaker = [Byer] { nabo::Bygda Vi; Vi.dag = 20; return saker::Venter(*Byer, Vi); }; Apnesak = [Byer, Apnet](const saker::Sak& S) { *Apnet = static_cast<int32>(S.ark); if (S.fare) nabo::Nekt(*Byer); }; Mus = FVector2D(Vindu.X * 0.5, 4); Zoommal = UTSIKT; Kameramal = Hjem(); return true;
	});
	Vent(1.0); Ta(TEXT("16c_saker"));
	Steg.Add([=, this]
	{
		Sjekk(TEXT("to saker vises, og faren står først"), Saker.Num() == 2 && Saker[0].fare); const auto Fri = [this] { bool bFri = Saker.Num() == 2; for (int32 I = 0; I < Saker.Num(); ++I) { const FBoks K = Sakboks(I); bFri &= K.Sted.X >= MARG && K.Sted.Y + K.Str.Y <= 540.0 - MARG && !K.Treffer(Dagsted()) && !K.Treffer(Byggknapp()) && !K.Treffer(Kartikon()) && (Apent != EPanel::Bygg || !K.Treffer(Byggmeny())) && (!Vinterpanel() || !K.Treffer({Vintersted(), FVector2D(VB, VH + Rasjonh)})) && (!I || !K.Treffer(Sakboks(I - 1))); } return bFri; };
		bool bAlle = Fri(); const double For = Rasjonh; for (const EPanel E : {EPanel::Forraad, EPanel::Bygg}) for (const double H : {0.0, 136.0}) { Apent = E; Rasjonh = H; bAlle &= Fri(); } Rasjonh = For; Apent = EPanel::Ingen; Sjekk(TEXT("lappene dekker ikke dagen, forrådet eller byggemenyen"), bAlle);
		Apent = EPanel::Forraad; return true;
	});
	Vent(0.3); Ta(TEXT("16d_saker_og_forraad"));
	Steg.Add([=, this] { Apent = EPanel::Ingen; const size_t Ting = Bygd.ting.size(); Midtpaa(Sakboks(0)); const bool bPaa = PaaFlate(Mus); Klikk(); StellSaker(); Sjekk(TEXT("et klikk på lappen åpner saken, og den er borte etter svaret"), bPaa && *Apnet == static_cast<int32>(byskjerm::Ark::Krav) && Saker.Num() == 1 && !Saker[0].fare && Bygd.ting.size() == Ting); Midtpaa(Sakboks(0)); Klikk(); Sjekk(TEXT("lappen fra handelsfolkene åpner besøket"), *Apnet == static_cast<int32>(byskjerm::Ark::Besok)); Hentsaker = nullptr; Apnesak = nullptr; StellSaker(); return true; });
	// beskjedene: like slås sammen, de ligger over panelene og kartet, og et klikk går dit det skjedde
	const auto Hender = [this](Hendelse::Slag S, const Folk* F, const char* Tekst = "", FIntPoint Q = FIntPoint(0, 0)) { Hendelse H; H.slag = S; H.tekst = Tekst; H.x = Q.X; H.y = Q.Y; if (F) { H.folk = F->id; H.navn = F->navn; H.x = F->x; H.y = F->y; } Bygd.hendelser.push_back(H); LesHendelser(); };
	const auto Paamelding = [=, this](int32 I) { const TArray<FMeldeboks> B = Meldebokser(); if (B.IsValidIndex(I)) Midtpaa(B[I].Boks); return B.IsValidIndex(I); };
	Steg.Add([=, this]
	{
		Fart = 0; Meldinger.Reset(); Siste.Reset(); for (int32 I = 0; I < 3; ++I) Hender(Hendelse::Sulten, &Bygd.folk[I]); const FString Ventet = FString(UTF8_TO_TCHAR(Bygd.folk[0].navn.c_str())) + TEXT(" and 2 others are starving");
		Hender(Hendelse::Sulten, &Bygd.folk[0]); Sjekk(TEXT("sulter flere etter hverandre, blir det én beskjed"), Meldinger.Num() == 1 && Meldinger[0].Tekst == Ventet && Meldinger[0].bIlle && Siste.Num() == 1);
		Hender(Hendelse::Varsel, &Bygd.folk[0], (Bygd.folk[0].navn + " is starving and may die soon").c_str()); Hender(Hendelse::Varsel, &Bygd.folk[1], (Bygd.folk[1].navn + " is starving and may die soon").c_str()); Sjekk(TEXT("like varsler slås sammen med riktig tekst"), Meldinger.Num() == 2 && Meldinger[1].Tekst.EndsWith(TEXT(" are starving and may die soon")));
		Hender(Hendelse::Dod, nullptr, "Ned died of old age", FIntPoint(5, 6)); Hender(Hendelse::Dod, nullptr, "Ada died of old age", FIntPoint(7, 6)); Sjekk(TEXT("hvert dødsfall får sin egen beskjed"), Meldinger.Num() == 4);
		Hender(Hendelse::Vaar, nullptr); Hender(Hendelse::Kom, &Bygd.folk[3]); Hender(Hendelse::Dod, nullptr, "Bo died of old age", FIntPoint(8, 6)); Sjekk(TEXT("dødsfall går foran gode nyheter i køen"), Meldinger.Num() == 7 && Meldinger[4].Tekst.StartsWith(TEXT("Bo died")));
		Apne(EPanel::Tall); Mus = FVector2D(4, Vindu.Y * 0.5); return true;
	});
	Vent(0.5); Ta(TEXT("16e_beskjed_over_statistikk"));
	Steg.Add([=, this]
	{
		const TArray<FMeldeboks> B = Meldebokser(); bool bFri = B.Num() >= 1; for (const FMeldeboks& M : B) bFri &= !M.Boks.Treffer(Tallboks()) && !M.Boks.Treffer(Dagsted()) && !M.Boks.Treffer(Sisteknapp()); Sjekk(TEXT("beskjedene synes over statistikken, og dekker verken faner, dagen eller knappene"), bFri);
		Apne(EPanel::Ingen); Aapnekart(true); Meldinger.SetNum(1); return true;
	});
	Vent(0.3); Ta(TEXT("16f_beskjed_over_kartet"));
	Steg.Add([=, this]
	{
		TArray<int32> Sett; bool bDit = true; for (int32 I = 0; I < 3; ++I) { bDit &= Paamelding(0) && PaaFlate(Mus); Klikk(); const FVis* V = Vis.Find(Valgt); bDit &= !bKart && V && FVector2D::Distance(Kameramal, V->Sted - FVector2D(0, 20)) < 1.0; Sett.AddUnique(Valgt); }
		Sjekk(TEXT("klikk på en beskjed går til hver av dem den gjelder, og åpner personkortet"), bDit && Sett.Num() == 3 && !Sett.Contains(0)); Sjekk(TEXT("beskjeden er borte når alle er sett, men står i listen"), Meldinger.IsEmpty() && Siste.Num() == 7); Valgt = 0; return true;
	});
	Steg.Add([=, this] { Meldinger.Reset(); Hender(Hendelse::Dod, nullptr, "Ned died of old age", Rute(Hjem()) + FIntPoint(4, 3)); Paamelding(0); Klikk(); Sjekk(TEXT("er personen borte, går klikket til stedet"), !Valgt && FVector2D::Distance(Kameramal, (FVector2D(Rute(Hjem()) + FIntPoint(4, 3)) + 0.5) * R) < 1.0); Hender(Hendelse::Sulten, &Bygd.folk[1]); Kameramal = Vis.FindChecked(Bygd.folk[1].id).Sted - FVector2D(1400, 60); Mus = FVector2D(4, Vindu.Y * 0.5); return true; }); Vent(1.5); Ta(TEXT("16g_pil_i_kanten"));
	Steg.Add([=, this] { const TArray<FKantpil> K = Kantpiler(); const bool bEn = K.Num() == 1 && K[0].Folk == Bygd.folk[1].id && K[0].Retning == 1; if (bEn) { Midtpaa(K[0].Boks); Klikk(); } Sjekk(TEXT("den som trenger hjelp utenfor bildet, får et ansikt i kanten, og et klikk går dit"), bEn && Valgt == Bygd.folk[1].id && Kantpiler().IsEmpty()); Valgt = 0; Hender(Hendelse::Land, &Bygd.folk[2]); Meldinger.Reset(); Tast(EKeys::N); const bool bTast = Apent == EPanel::Nytt; Tast(EKeys::N); Midtpaa(Nyttikon()); Klikk(); Sjekk(TEXT("N og knappen åpner det som har skjedd"), bTast && Apent == EPanel::Nytt); Midtpaa(Nyttrad(1)); return true; });
	Vent(0.3); Ta(TEXT("16h_det_som_har_skjedd"));
	Steg.Add([=, this] { const size_t Ting = Bygd.ting.size(); Sjekk(TEXT("listen viser det siste, med det nyeste øverst"), Siste.Num() == 10 && Siste.Last().Slag == Hendelse::Land && NyttUnder(Mus) == 1 && !Nyttboks().Treffer(Dagsted())); Klikk(); Sjekk(TEXT("et klikk i listen går dit"), Valgt == Bygd.folk[1].id && Apent == EPanel::Ingen && Bygd.ting.size() == Ting); Valgt = 0; Meldinger.Reset(); Siste.Reset(); Skjedd.Remove(Hendelse::Land); return true; });
	// sak 174: det folk sier, skal kunne leses under beskjedene. Og en beskjed om noe som er over, tas bort
	Steg.Add([=, this] { Zoommal = 4.0; Hender(Hendelse::Kaldt, &Bygd.folk[1]); Hender(Hendelse::Sulten, &Bygd.folk[1]); Hender(Hendelse::Dod, nullptr, "Ned died of old age", FIntPoint(5, 6)); Bygd.folk[1].kulde = 2; return true; });
	Steg.Add([=, this] { for (FMelding& M : Meldinger) M.Tid = 1.0; Mus = Vindu * 0.5; if (const TArray<FMeldeboks> B = Meldebokser(); B.Num()) Kameramal = Vis.FindChecked(Bygd.folk[1].id).Sted - FVector2D(0, 67) - (TilVerden((B[0].Boks.Sted + B[0].Boks.Str * 0.5) * Flateskala()) - Kamera); return Stegtid > 2.5; }); Ta(TEXT("16i_boble_under_beskjed")); // boblen hens ville stått bak den øverste beskjeden
	Steg.Add([=, this] { bool bFri = Meldebokser().Num() == 3, bEn = false; for (const FBoble& O : Bobler) { const FVector2D A = FraVerden(O.Over - FVector2D(8, 18)), B = FraVerden(O.Over + FVector2D(8, 0)); bEn |= O.Ikon == KALDT; for (const FMeldeboks& M : Meldebokser()) bFri &= !M.Boks.Treffer({A, B - A}); } Sjekk(TEXT("det folk sier, dekkes ikke av beskjedene"), bFri && bEn);
		Bygd.folk[1].kulde = 0; Meldinger.Reset(); TSharedRef<bool> Paa = MakeShared<bool>(true); FMelding M{TEXT("Strangers are on their way"), nullptr, Farge(Gull)}; M.Slag = 999; M.Gjelder = [Paa] { return *Paa; }; Meld(M); StellMeldinger(0.0); const bool bVar = Meldinger.Num() == 1; *Paa = false; StellMeldinger(0.0); Sjekk(TEXT("en beskjed om noe som er over, tas bort, men står i listen"), bVar && Meldinger.IsEmpty() && Siste.Last().Slag == 999);
		Siste.Reset(); Zoommal = UTSIKT; Mus = FVector2D(Vindu.X * 0.5, 4); Fart = 1; return true; });
	Steg.Add([=, this] { Zoommal = UTSIKT; Kameramal = Hjem(); return Stegtid > 1.0; }); Steg.Add([=, this] { Tast(EKeys::M); Sjekk(TEXT("M åpner kartet"), bKart); const double T0 = FPlatformTime::Seconds(); LagKartbilde(true); const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0; Sjekk(*FString::Printf(TEXT("kartet tegnes på %.1f ms"), Ms), Ms < 250.0); return true; }); Vent(0.3); Ta(TEXT("17_kart"));
	Steg.Add([=, this] { FVector2D H, S; Kartflate(H, S); const FVector2D D(0.45, 0.55); Mus = (H + S * D) * Flateskala(); const auto Under = [=, this] { const FBox2D Q = Kartsyn(); return Q.Min + (Q.Max - Q.Min) * D; }; const auto Bred = [this] { return Kartsyn().Max.X - Kartsyn().Min.X; }; const FVector2D For = Under(); const double B0 = Bred(), Kamerazoom = Zoommal; Tast(EKeys::MouseScrollUp); Tast(EKeys::MouseScrollUp); Sjekk(TEXT("hjulet zoomer kartet mot musa, og ikke bygda bak"), Bred() < B0 * 0.6 && FVector2D::Distance(Under(), For) < 1.0 && Zoommal == Kamerazoom); return true; }); Vent(0.3); Ta(TEXT("17b_kart_naer"));
	Steg.Add([=, this] { for (int32 I = 0; I < 9; ++I) Tast(EKeys::MouseScrollDown); Sjekk(TEXT("hjulet zoomer kartet ut igjen til alt det kjente landet"), Kartzoom == 1.0 && Kartsyn().Min.X <= Kjentland.Min.X && Kartsyn().Max.X >= Kjentland.Max.X); return true; });
	Steg.Add([=, this] { FVector2D H, S; Kartflate(H, S); Mus = (H + S * FVector2D(0.7, 0.3)) * Flateskala(); Klikk(); const FBox2D Syn = Kartsyn(); const FVector2D V = (Syn.Min + (Syn.Max - Syn.Min) * FVector2D(0.7, 0.3)) * R; Sjekk(TEXT("kartet viser alt det kjente landet"), Syn.Min.X <= Kjentland.Min.X && Syn.Min.Y <= Kjentland.Min.Y && Syn.Max.X >= Kjentland.Max.X && Syn.Max.Y >= Kjentland.Max.Y); Sjekk(TEXT("et klikk på kartet flytter kameraet dit og lukker kartet"), !bKart && !Valgt && FVector2D::Distance(Kameramal, V) < R); Mus = FVector2D(Vindu.X * 0.5, 4); return true; });
	Vent(1.0); Ta(TEXT("18_fra_kartet")); Steg.Add([=, this] { Tast(EKeys::H); return true; }); Steg.Add([=, this] { if (Stegtid < 1.0) return false; Sjekk(TEXT("H går hjem"), FVector2D::Distance(Kamera, Hjem()) < R); return true; });
	// et klikk i tåken sender noen dit, og nytt land lages, vises og meldes
	TSharedRef<int32> Dit = MakeShared<int32>(0); TSharedRef<int32> Stort = MakeShared<int32>(0);
	Steg.Add([this] { Zoommal = 1.0; Mus = FVector2D(Vindu.X * 0.5, 4); return Stegtid > 1.0; }); Ta(TEXT("18c_taake")); TilDet(TEXT("det ble morgen"), 60, [this] { const int32 T = Bygd.tikk % DOGN; return T > 60 && T < 300; });
	Steg.Add([=, this] { *Stort = Kjentland.Area(); const FIntPoint B = Rute(Hjem()); FIntPoint Q = B; while (Bygd.Kjent(Q.X, Q.Y)) --Q.X; Kameramal = FVector2D(Q) * R; *Dit = Bygd.folk[0].id; if (Stegtid < 1.0) return false;
		Valgt = *Dit; for (int32 I = 0; I < 12; ++I) { Mus = Skjerm(Q.X - 5.5, Q.Y + 0.5 - I); if (!PaaFlate(Mus) && !Bygd.Kjent(Q.X - 6, Q.Y - I)) break; } /* over panelet i et lite vindu */ return Stegtid > 1.4; }); Ta(TEXT("18d_klikk_i_taaken"));
	Steg.Add([=, this] { const FIntPoint Q = Rute(TilVerden(Mus)); Klikk(); const Folk* F = Bygd.Finn(*Dit); Sjekk(TEXT("et klikk i tåken gir jobben som utforsker, og målet er der det ble klikket"), F && F->jobb == Jobb::Utforsk && F->gaaDit && F->ox == Q.X && F->oy == Q.Y); for (int32 I = 1; I < 3; ++I) Bygd.GiJobb(Bygd.folk[I].id, Jobb::Utforsk); return true; });
	TilDet(TEXT("noen fant et nytt biom"), 400, [this] { return Skjedd.Contains(Hendelse::Land); });
	Steg.Add([=, this] { Fart = 1; Sjekk(TEXT("det nye landet meldes"), Meldinger.ContainsByPredicate([](const FMelding& M) { return M.Tekst.Contains(TEXT(" found ")); })); if (const FVis* V = Vis.Find(Bygd.folk[0].id)) Kameramal = V->Sted; return true; });
	TilDet(TEXT("det kjente landet har vokst"), 400, [=, this] { return Kjentland.Area() > *Stort; }); Vent(1.0); Ta(TEXT("18e_nytt_land")); // biomet kan være sett før noen har gått et skritt
	Steg.Add([=, this] { Aapnekart(true); return true; }); Vent(0.4); Ta(TEXT("18f_kart")); Steg.Add([=, this] { Aapnekart(false); Zoommal = UTSIKT; Kameramal = Hjem(); return Stegtid > 1.0; });
	// land som er sett før: kjent, men uten noen i nærheten
	Steg.Add([=, this] { FIntPoint Best(-1, -1); double Naer = 1e9; const FIntPoint B = Rute(Hjem()); for (int32 Y = Kjentland.Min.Y; Y < Kjentland.Max.Y; ++Y) for (int32 X = Kjentland.Min.X; X < Kjentland.Max.X; ++X) if (Sikt(X, Y) == ESikt::Husket) if (const double D = FVector2D::Distance(FVector2D(X, Y), FVector2D(B)); D < Naer) { Naer = D; Best = FIntPoint(X, Y); }
		if (Best.X < 0 && Stegtid < 60.0) { Fart = 24; return false; } Fart = 1; Sjekk(TEXT("noe land er sett før, men ikke nå"), Best.X >= 0); if (Best.X >= 0) Kameramal = FVector2D(Best) * R; return true; }); Vent(2.5); Ta(TEXT("18b_husket_land"));
	Steg.Add([=, this] { const FIntRect For = Kjentland; const double T0 = FPlatformTime::Seconds(); FinnKjentland(); const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0; Sjekk(*FString::Printf(TEXT("det kjente landet finnes igjen på %.1f ms, %d x %d ruter av %d"), Ms, Kjentland.Width(), Kjentland.Height(), Bygd.B), Ms < 50.0 && FMath::Abs(For.Width() - Kjentland.Width()) < 12 && FMath::Abs(For.Height() - Kjentland.Height()) < 12); return true; });
	// statistikken: alle fanene, en linje som skjules, folk i tabellen, og at den følger med i lagringen
	Steg.Add([=, this]
	{
		const std::string For = Bygd.Lagre(); const auto Pa = [this](int32 Nr) { for (const FTallsted& K : Tallknapper()) if (K.Nr == Nr) { Mus = (K.Boks.Sted + K.Boks.Str * 0.5) * Flateskala(); return TallUnder(Mus) == Nr && PaaFlate(Mus); } return false; };
		Tast(EKeys::P); const bool bP = Apent == EPanel::Tall; Tast(EKeys::P); const bool bIgjen = Apent == EPanel::Ingen; Mus = (Tallikon().Sted + Tallikon().Str * 0.5) * Flateskala(); Klikk(); Sjekk(TEXT("P og knappen åpner statistikken"), bP && bIgjen && Apent == EPanel::Tall);
		bool bAlle = true; for (int32 I = 4; I >= 0; --I) { bAlle &= Pa(FANEN + I); Klikk(); bAlle &= Tallfane == I && Apent == EPanel::Tall; } Sjekk(TEXT("alle fanene i statistikken kan åpnes"), bAlle);
		Tallknapp(FANEN + 1); const bool bVenner = Pa(SIDEN + 3); Klikk(); Sjekk(TEXT("sidene i en fane kan byttes"), bVenner && Tallside == 3 && Tallruter()[0].Kort == gard::stat::Kort::Forhold); Tallknapp(FANEN);
		const FTallsted Rad = Tallruter()[0].Rader[0]; const bool bVist = Vises(Rad.Nr); Mus = (Rad.Boks.Sted + Rad.Boks.Str * 0.5) * Flateskala(); Klikk(); const bool bSkjult = Vises(Rad.Nr) != bVist; Klikk(); Sjekk(TEXT("en linje kan skjules og vises igjen"), bSkjult && Vises(Rad.Nr) == bVist);
		const std::string T = Tall.Lagre(); Tall.Start(Bygd, Bygd.teller); Tall.Last(T, Bygd, Bygd.teller); Sjekk(TEXT("statistikken er lik etter lagring og lasting"), Tall.Lagre() == T && T.size() > 1000); Sjekk(TEXT("statistikken endrer ikke bygda"), Bygd.Lagre() == For);
		Pa(ROMMET + 1); Klikk(); return true;
	});
	Vent(0.3); Ta(TEXT("19s_statistikk"));
	for (int32 I = 1; const int32 Side : {1, 10, 11, 12, 13, 15, 20, 21, 30, 33, 40}) { Steg.Add([this, Side] { Tallknapp(FANEN + Side / 10); Tallknapp(SIDEN + Side % 10); return true; }); Vent(0.2); Ta(*FString::Printf(TEXT("19s_statistikk_%d"), I++)); } // fanen, og plassen til siden i den
	// siden til en person, fra tabellen og fra jobbpanelet
	Steg.Add([=, this]
	{
		const auto Pa = [this](int32 Nr) { for (const FTallsted& K : Tallknapper()) if (K.Nr == Nr) { Mus = (K.Boks.Sted + K.Boks.Str * 0.5) * Flateskala(); return TallUnder(Mus) == Nr; } return false; };
		Tallknapp(FANEN + 1); const bool bFolkene = Pa(SIDEN + 5); Klikk(); Mus = (Tallboks().Sted + FVector2D(60, 96)) * Flateskala(); Klikk(); const int32 En = Tallperson; Sjekk(TEXT("et klikk i tabellen åpner siden til personen"), bFolkene && En == Bygd.folk[0].id && Personen()); const bool bNeste = Pa(NESTE); Klikk(); const bool bByttet = Tallperson != En; Pa(FORRIGE); Klikk(); Sjekk(TEXT("man kan bla mellom personene"), bNeste && bByttet && Tallperson == En); const bool bSteg = Pa(DAGTALLET + 1); Klikk(); Sjekk(TEXT("dagboken kan vise noe annet"), bSteg && Tallvalg == 1); return true;
	});
	Vent(0.3); Ta(TEXT("19s_statistikk_person"));
	Steg.Add([=, this]
	{
		const int32 En = Tallperson; Tallknapp(VISDEM); const bool bPanel = Valgt == En && Apent == EPanel::Ingen; Mus = (Tallsnarvei().Sted + Tallsnarvei().Str * 0.5) * Flateskala(); Klikk(); Sjekk(TEXT("jobbpanelet og statistikken åpner hverandre"), bPanel && !Valgt && Apent == EPanel::Tall && Tallperson == En); Tallknapp(TILBAKE); Sjekk(TEXT("tilbake til alle"), !Tallperson && Apent == EPanel::Tall); return true;
	});
	Steg.Add([=, this]
	{
		// et klikk på en rekord går til den som satte den
		Tallknapp(FANEN + 4); const FVector2D Forst = Tallboks().Sted + FVector2D(60, 48); int32 Hvem = 0; for (double Y = 0.0; !Hvem && Y < 360.0; Y += 9.0) { Mus = (Forst + FVector2D(0, Y)) * Flateskala(); if (const int32 K = TallUnder(Mus); K >= PERSONEN) Hvem = K - PERSONEN; } Klikk(); Sjekk(TEXT("et klikk på en rekord åpner livshistorien til den som satte den"), Hvem && Tallperson == Hvem && bHistorie && Livssiden()); Tallknapp(TILBAKE); bHistorie = false; Tallknapp(FANEN + 1); return true;
	});
	// slektstreet: fire ledd, der én er død og én har dratt, og bygda settes tilbake etterpå
	const TSharedRef<FString> Bygdafoer = MakeShared<FString>(), Boken = MakeShared<FString>();
	Steg.Add([=, this]
	{
		*Bygdafoer = UTF8_TO_TCHAR(Bygd.Lagre().c_str()); *Boken = UTF8_TO_TCHAR(Tall.Lagre().c_str()); const auto Ny = [this](bool bKvinne, bool bGammel, int32 Alder) { const int Id = gard::Juks::NyVoksen(Bygd, bKvinne, bGammel, 12, 12); Bygd.Finn(Id)->alder = Alder; return Id; }; const auto Gift = [this](int A, int B) { for (const auto& [Q, W] : {std::pair(A, B), std::pair(B, A)}) { Folk& F = *Bygd.Finn(Q); F.partner = W; person::Husk(F.person, person::Minne::Par, Bygd.Dag(), Bygd.Finn(W)->navn); } Tall.Folg(Bygd); };
		const auto Barnet = [this](int Mor, int32 Alder) { const int Id = gard::Juks::NyttBarn(Bygd, Mor, 12, 12); Folk& F = *Bygd.Finn(Id); for (const int V : {F.mor, F.far}) if (Folk* Q = Bygd.Finn(V)) person::Husk(Q->person, person::Minne::Barn, Bygd.Dag(), F.navn); F.alder = Alder; if (Alder >= familie::VOKSEN_ALDER) { F.barn = false; F.figur = F.kvinne ? "ida" : "tor"; } Tall.Folg(Bygd); return Id; };
		const auto Fram = [this](int32 N) { gard::Juks::Fram(Bygd, N); Tall.Folg(Bygd); };
		// døden finnes i reglene når gravene gjør det. Før det drar alle
		const auto Dod = [](auto& G, int Id) { if constexpr (requires { G.graver; }) { Folk& F = *G.Finn(Id); person::Avslutt(F.person, person::Dodsfall::Alder, G.Dag()); typename decltype(G.graver)::value_type Gr; Gr.hvem.id = Id; Gr.hvem.navn = F.navn; Gr.dag = G.Dag(); Gr.aar = G.Aar(); Gr.historie = F.person.historie; const std::string Navn1 = F.navn; std::erase_if(G.folk, [Id](const Folk& Q) { return Q.id == Id; }); for (Folk& Q : G.folk) { if (Q.partner == Id || Q.far == Id) person::Dode(Q.person, Id, Navn1, Q.partner == Id ? person::Baand::Partner : person::Baand::Familie, person::Dodsfall::Alder, G.Dag()); if (Q.partner == Id) Q.partner = -1; } G.graver.push_back(Gr); } else gard::Juks::Reis(G, Id); };
		constexpr int V = familie::VOKSEN_ALDER, E = familie::ALDER_GAMMEL; const int M1 = Ny(true, true, E + 24), F1 = Ny(false, true, E + 29), M2 = Ny(true, true, E + 16), F2 = Ny(false, true, E + 20); Gift(M1, F1); Gift(M2, F2); const int A = Barnet(M1, V + 12), S1 = Barnet(M1, V + 6), S2 = Barnet(M1, V + 1), B = Barnet(M2, V + 9); Bygd.Finn(A)->jobb = Jobb::Hogg; Tall.Folg(Bygd); Fram(1); Tall.Folg(Bygd); Gift(A, B); Fram(8); Bygd.Finn(A)->jobb = Jobb::Dyrk; Tall.Folg(Bygd); Fram(1); const int C = Barnet(A, V + 2); Barnet(A, 9); Barnet(A, 3); const int D = Ny(true, false, V + 13); person::Husk(Bygd.Finn(A)->person, person::Minne::Mester, Bygd.Dag(), "", 4); Dod(Bygd, F1); Tall.Folg(Bygd); Fram(9); Gift(C, D); Barnet(C, 2); Barnet(C, 1);
		person::Husk(Bygd.Finn(A)->person, person::Minne::Fiende, Bygd.Dag(), Bygd.folk[0].navn, 2); gard::Juks::Reis(Bygd, S2); Tall.Folg(Bygd); (void)S1;
		Tallknapp(TILBAKE); bPersontall = false; Tallknapp(PERSONEN + A); const TArray<FSlektskort> K = Slektskort(); int32 Ledd[4] = {}; for (const FSlektskort& Q : K) if (Q.Ledd < 4) ++Ledd[Q.Ledd]; Sjekk(TEXT("slekten har én rad for hvert ledd, også med dem som er borte"), Slekta().ledd == 4 && Ledd[0] == 2 && Ledd[1] == 4 && Ledd[2] == 4 && Ledd[3] == 2 && Slektsrot() == M1);
		const FBoks R1 = Treflate(); bool bFritt = !bHistorie; for (int32 I = 0; I < K.Num(); ++I) { bFritt &= K[I].Boks.Sted.X >= R1.Sted.X && K[I].Boks.Sted.Y >= R1.Sted.Y && K[I].Boks.Sted.X + K[I].Boks.Str.X <= R1.Sted.X + R1.Str.X && K[I].Boks.Sted.Y + K[I].Boks.Str.Y <= R1.Sted.Y + R1.Str.Y; for (int32 Q = 0; Q < I; ++Q) bFritt &= !K[I].Boks.Treffer(K[Q].Boks); } Sjekk(TEXT("ansiktene i slekten står fritt"), bFritt); Sjekk(TEXT("den som er mester, står øverst"), Kjente().Num() == 1 && Kjente()[0].Id == A); Mus = FVector2D(4, Vindu.Y - 4); return true;
	});
	Vent(0.5); Ta(TEXT("19t_slekt"));
	Steg.Add([this] { Trezoom = 4; Mus = (Treflate().Sted + FVector2D(100, 200)) * Flateskala(); Trykk(); Mus -= FVector2D(80, 30) * Flateskala(); return true; }); Vent(0.2); Steg.Add([this] { const bool bDrar = Dra == EDra::Tre; const int32 Hvem = Tallperson; Slipp(); Sjekk(TEXT("treet kan dras uten at noe blir valgt"), bDrar && Tallperson == Hvem && Apent == EPanel::Tall && !bHistorie); Flytttre(FVector2D(-9000, -9000)); const FBoks Fl = Treflate(); bool bSer = false; for (const FSlektskort& K : Slektskort()) bSer |= K.bSynes; Sjekk(TEXT("treet kan ikke dras bort"), bSer); return Fl.Str.X > 100.0; });
	Steg.Add([=, this]
	{
		const auto Pa = [this](int32 Nr) { for (const FTallsted& K : Tallknapper()) if (K.Nr == Nr) { Mus = (K.Boks.Sted + K.Boks.Str * 0.5) * Flateskala(); return TallUnder(Mus) == Nr; } return false; };
				const bool bMidt = Pa(MIDTEN); Klikk(); Sjekk(TEXT("treet kan settes midt på igjen"), bMidt && Trezoom < 4 && !bHistorie); const bool bHist = Pa(HISTORIEN); Klikk(); const TArray<FLivslinje> L = Livslinjer(); Livsrull = Livsmaks(); const TArray<FLivsrad> R1 = Livsrader(L, Livsrull); Sjekk(TEXT("livshistorien kan åpnes, og hele kan leses"), bHist && bHistorie && L.Num() > 8 && R1.Num() && R1.Last().Nr == L.Num() - 1); Livsrull = 0; bool bPlass = Livskort().Num() > 4; for (const FLivskort& K : Livskort()) for (const FLivskort& Q : Livskort()) bPlass &= K.Id == Q.Id || !K.Boks.Treffer(Q.Boks); Sjekk(TEXT("familien får plass ved siden av historien"), bPlass);
		// knapper og folk som ligger bak, skal ikke få klikkene
		const int32 Hvem = Tallperson; for (const FVector2D& Q : {FVector2D(40, 520), FVector2D(480, 534), FVector2D(6, 30), FVector2D(900, 532)}) { Mus = Q * Flateskala(); Klikk(); } Sjekk(TEXT("det som er bak slekten, får ingen klikk"), Apent == EPanel::Tall && Tallperson == Hvem && !Valgt && Dra == EDra::Ingen); Mus = FVector2D(4, Vindu.Y - 4); return true;
	});
	Vent(0.3); Ta(TEXT("19t_slekt_historie")); Steg.Add([this] { Tallknapp(MIDTEN); Trezoom = 0; return !bHistorie; }); Vent(0.3); Ta(TEXT("19t_slekt_langt")); Steg.Add([this] { Trezoom = 4; return true; }); Vent(0.3); Ta(TEXT("19t_slekt_naer")); Steg.Add([this] { Tallknapp(MIDTEN); return true; });
	Steg.Add([=, this]
	{
		const auto Pa = [this](int32 Nr) { for (const FTallsted& K : Tallknapper()) if (K.Nr == Nr) { Mus = (K.Boks.Sted + K.Boks.Str * 0.5) * Flateskala(); return TallUnder(Mus) == Nr; } return false; };
		const int32 En = Tallperson, Rot = Slektsrot(); int32 Barn1 = 0, Borte1 = 0, Gift1 = 0; for (const FSlektskort& K : Slektskort()) { if (K.Ledd == 2 && !Barn1) Barn1 = K.Id; if (K.Ledd == 0 && !Bygd.Finn(K.Id)) Borte1 = K.Id; if (K.Ledd == 1 && K.Make >= 0) Gift1 = K.Id; }
		const bool bTil = Pa(PERSONEN + Barn1); Klikk(); Sjekk(TEXT("et klikk på et ansikt åpner livshistorien, og slekten blir stående"), bTil && Barn1 && Tallperson == Barn1 && bHistorie && Slektsrot() == Rot && Treflate().Har(Treselv()));
		bool bAlle = true; for (const FSlektskort& K : Slektskort()) { Tallknapp(MIDTEN); Tallknapp(PERSONEN + K.Id); bAlle &= Tallperson == K.Id && bHistorie && Bladet() && Treflate().Har(Treselv()); } Sjekk(TEXT("hvert ansikt har en livshistorie"), bAlle);
		Tallknapp(PERSONEN + Borte1); Sjekk(TEXT("den som er borte, har fortsatt en slekt og en historie"), Borte1 && Livssiden() && !Personen() && Livslinjer().Num() > 0 && Livslinjer().Last().bEtter); const bool bTilbake = Pa(TILTREET); Klikk(); Sjekk(TEXT("knappen under fører tilbake til treet"), bTilbake && !bHistorie && Slektsrot() == Rot); Tallknapp(PERSONEN + Gift1); const bool bEgen = Pa(EGNE); Klikk(); Sjekk(TEXT("den som er giftet inn, har sin egen slekt"), bEgen && Tallperson == Gift1 && Slektsrot() != Rot && Slekta().Finn(Gift1) >= 0); const slekt::Skjold V1 = slekt::Vaapen(*Tall.bok.Finn(Rot)), V2 = slekt::Vaapen(*Tall.bok.Finn(Slektsrot())); Sjekk(TEXT("to slekter har hvert sitt skjold"), !(V1 == V2) && V1 == slekt::Vaapen(*Tall.bok.Finn(Rot)));
		Tallknapp(PERSONEN + Borte1); Mus = FVector2D(4, Vindu.Y - 4); return En != 0;
	});
	Vent(0.4); Ta(TEXT("19t_slekt_borte")); Steg.Add([this] { Tallknapp(TILBAKE); return true; });
	Steg.Add([this] // en stor slekt: seks ledd, der de fleste gifter seg og får flere barn
	{
		std::vector<int> Ledd1; Ledd1.push_back(gard::Juks::NyVoksen(Bygd, true, true, 12, 12)); Bygd.Finn(Ledd1[0])->alder = 400; const int32 Forst = Ledd1[0]; for (int32 L = 0; L < 5; ++L)
		{
			std::vector<int> Neste1; for (size_t I = 0; I < Ledd1.size() && Neste1.size() < 26; ++I)
			{
				if (L && I % 4 == 3) continue; const int En = Ledd1[I], To = gard::Juks::NyVoksen(Bygd, !Bygd.Finn(En)->kvinne, L < 2, 12, 12); Folk &A = *Bygd.Finn(En), &B = *Bygd.Finn(To); A.partner = To; B.partner = En; B.alder = A.alder; const int Mor = A.kvinne ? En : To;
				for (size_t K = 0; K < 2 + (I + static_cast<size_t>(L)) % 2; ++K) { const int Id = gard::Juks::NyttBarn(Bygd, Mor, 12, 12); if (Id < 0) continue; Folk& F = *Bygd.Finn(Id); if (L < 4) { F.barn = false; F.figur = F.kvinne ? "ida" : "tor"; } F.alder = L < 4 ? 320 - 60 * L : 8 + static_cast<int>(K) * 6; Neste1.push_back(Id); }
			}
			Tall.Folg(Bygd); Ledd1 = Neste1;
		}
		for (size_t I = 0; I < Ledd1.size(); I += 9) gard::Juks::Reis(Bygd, Ledd1[I]); Tall.Folg(Bygd); bPersontall = false; bHistorie = false; Tallknapp(PERSONEN + Forst); bHistorie = false; Sentrer();
		const slekt::Dynasti& D = Slekta(); int32 Feil1 = 0; for (const FSlektskort& K : Slektskort()) { Tallknapp(PERSONEN + K.Id); Feil1 += Tallperson != K.Id || !Treflate().Har(Treselv()) || Slektsrot() != Forst; } Sjekk(TEXT("en stor slekt får plass, og alle kan velges"), D.ledd == 6 && D.folk.size() > 60 && !Feil1);
		Tallknapp(MIDTEN); const FBoks Fl = Treflate(); Treflytt = FVector2D(0.0, 3.0 * 79.0); Flytttre(FVector2D::ZeroVector); Mus = (Fl.Sted + Fl.Str * 0.5) * Flateskala(); const FVector2D For = Treutsnitt(); Tallhjul(-1); const bool bNaer = Trezoom == 3 && (Treutsnitt() - For).Size() < 1.0; Tallhjul(1); Sjekk(TEXT("hjulet zoomer der musa er"), bNaer && Trezoom == 2 && (Treutsnitt() - For).Size() < 1.0);
		Tallknapp(PERSONEN + Ledd1.back()); Tallknapp(MIDTEN); Mus = FVector2D(4, Vindu.Y - 4); return true;
	});
	Vent(0.5); Ta(TEXT("19t_slekt_stor")); Steg.Add([this] { Trezoom = 0; Treflytt = FVector2D::ZeroVector; return true; }); Vent(0.4); Ta(TEXT("19t_slekt_stor_langt")); Steg.Add([this] { for (const FSlektskort& K : Slektskort()) if (K.Ledd == 1) { Tallknapp(PERSONEN + K.Id); break; } Folk& F = *Bygd.Finn(Tallperson); const int32 Foer1 = Livslinjer().Num(); for (int32 I = 0; I < 8; ++I) { person::Husk(F.person, person::Minne::Venn, Bygd.Dag() + AARSDAGER, Bygd.folk[static_cast<size_t>(I)].navn); Tall.Folg(Bygd); } Sjekk(TEXT("mange nye venner i samme årstid står på én linje"), Livslinjer().Num() <= Foer1 + 1 && Livslinjer().ContainsByPredicate([](const FLivslinje& Q) { return Q.Navn.Num() > 5; })); for (int32 I = 0; I < 30; ++I) { person::Husk(F.person, I % 3 ? person::Minne::Venn : person::Minne::Fiende, Bygd.Dag() + I / 2 * AARSDAGER, Bygd.folk[static_cast<size_t>(I)].navn, 2); Tall.Folg(Bygd); } Mus = (Livsboken().Sted + FVector2D(200, 200)) * Flateskala(); for (int32 I = 0; I < 40; ++I) Tallhjul(1); const int32 Nederst = Livsrull; Tallhjul(-1); Sjekk(TEXT("en lang livshistorie kan rulles"), Nederst > 5 && Nederst == Livsmaks() && Livsrull < Nederst); Mus = FVector2D(4, Vindu.Y - 4); return true; }); Vent(0.4); Ta(TEXT("19t_slekt_lang_historie")); Steg.Add([this] { Tallknapp(TILBAKE); Tallknapp(FANEN + 1); Tallknapp(SIDEN + 6); Sjekk(TEXT("de som er borte, har sin egen liste"), Tallslag() == TALL_MINNER && Tallrader().Num() >= 2); return true; }); Vent(0.3); Ta(TEXT("19t_borte")); Steg.Add([this] { TArray<int32> Alle1; for (const Folk& F : Bygd.folk) Alle1.Add(F.id); const person::Dodsfall A[] = {person::Dodsfall::Kulde, person::Dodsfall::Alder, person::Dodsfall::Sult, person::Dodsfall::Kulde, person::Dodsfall::Kulde, person::Dodsfall::Alder, person::Dodsfall::Kulde}; for (int32 I = 0; I < 7; ++I) { gard::Juks::Do(Bygd, Alle1[I * 9 + 4], A[I]); Tall.Folg(Bygd); } Tallknapp(SIDEN + 4); const auto D = gard::stat::Doedsfallene(Bygd, Tall.bok); Sjekk(TEXT("dødsfallene har sin egen side"), Tallslag() == TALL_DODEN && D.antall >= 7 && D.Mest() == static_cast<int>(person::Dodsfall::Kulde)); return true; }); Vent(0.3); Ta(TEXT("19u_deaths"));
	Steg.Add([=, this] { Tallknapp(FANEN); bPersontall = true; Bygd.Last(TCHAR_TO_UTF8(**Bygdafoer)); Tall.Last(TCHAR_TO_UTF8(**Boken), Bygd); Velg(Bygd.folk[0].id, true); const int32 Hvem = Valgt; Mus = (Slektsnarvei().Sted + Slektsnarvei().Str * 0.5) * Flateskala(); return Hvem != 0; }); Vent(0.3); Ta(TEXT("19t_knappen")); Steg.Add([=, this] { const int32 Hvem = Valgt; Klikk(); Sjekk(TEXT("knappen i jobbpanelet åpner familien"), Hvem && Tallperson == Hvem && Livssiden() && !bHistorie); Mus = FVector2D(4, Vindu.Y - 4); return true; }); Vent(0.3); Ta(TEXT("19t_slekt_liten")); Steg.Add([this] { Tallknapp(TILBAKE); bPersontall = true; return true; });
	// sidene som forklarer. Siden med årene krever et år å sammenligne med, så det spilles fram her
	Steg.Add([=, this] { Sjekk(TEXT("årene vises først når det finnes et år før"), !Harfjoraar()); Bygd.utland = {}; /* uten nabobyer, så ingen angriper midt i året. Bygda lastes på nytt etterpå */ const Jobb J[] = {Jobb::Hogg, Jobb::Fiske, Jobb::Dyrk, Jobb::Baer, Jobb::Gruve, Jobb::Dyrk}; int32 Nr = 0; TArray<int32> Voksne; for (const Folk& F : Bygd.folk) if (!F.barn) Voksne.Add(F.id); for (const int32 Id : Voksne) Bygd.GiJobb(Id, J[Nr++ % UE_ARRAY_COUNT(J)]); for (int32 I = 0; I < 4 * AARSDAGER * DOGN + 2 * DOGN; ++I) { if (I % DOGN == 0) for (const int Id : Bygd.Alle(Slag::Lager)) if (Bygd.Mat() < 60) { Bygd.GiVarer(Id, KAAL, 40); break; } Bygd.Tikk(); Tall.Folg(Bygd); } Bygd.hendelser.clear(); Tallknapp(FANEN); Tallknapp(SIDEN + 4); Sjekk(TEXT("spådommen er en egen side"), Tallslag() == TALL_PROGNOSE); return true; }); Vent(0.3); Ta(TEXT("19u_forecast"));
	Steg.Add([this] { Tallknapp(FANEN + 2); Tallknapp(SIDEN + 3); Sjekk(TEXT("det som sinker, er en egen side"), Tallslag() == TALL_FLASKEHALS); return true; }); Vent(0.3); Ta(TEXT("19u_bottlenecks"));
	Steg.Add([=, this]
	{
		const auto Pa = [this](int32 Nr) { for (const FTallsted& K : Tallknapper()) if (K.Nr == Nr) { Mus = (K.Boks.Sted + K.Boks.Str * 0.5) * Flateskala(); return TallUnder(Mus) == Nr; } return false; };
		Tallknapp(FANEN + 3); Tallknapp(SIDEN + 4); const bool bSide = Tallslag() == TALL_AARENE; const bool bTid = Pa(AARSTIDEN1 + 1); Klikk(); const bool bLinje = Pa(AARSLINJEN + static_cast<int32>(gard::stat::A_FOLK)); Klikk(); Sjekk(TEXT("årstiden og linjen kan velges"), bSide && bTid && bLinje && Aarsvalg == 1 && Aarsrad == gard::stat::A_FOLK); return true;
	});
	Vent(0.3); Ta(TEXT("19u_compare")); Steg.Add([this] { Tallknapp(AARSTIDEN1); Tallknapp(AARSLINJEN + static_cast<int32>(gard::stat::A_MAT)); Mus = FVector2D(4, Vindu.Y - 4); return true; }); Vent(0.3); Ta(TEXT("19u_compare_aar"));
	Steg.Add([=, this]
	{
		// nyheter fra byene over en tid, uten å vente på at noen reiser dit
		{ gard::Bygd Med; Med.Last(TCHAR_TO_UTF8(**Bygdafoer)); Bygd.utland = Med.utland; } const int32 Antall = FMath::Min(6, static_cast<int32>(Bygd.utland.vet.size())); for (int32 D = 2; D <= Bygd.Dag(); D += 3) for (int32 I = 0; I < Antall; ++I) { auto& V = Bygd.utland.vet[static_cast<size_t>(I)]; V.dag = D - I % 2; V.lever = V.sett = true; V.folk = FMath::Max(2, 4 + I * 3 + (I % 3 - 1) * D / 3 + D % 2); if (I == Antall - 1) Tall.bybok.Folg(Bygd); }
		Tallknapp(FANEN + 3); Tallknapp(SIDEN + 5); int32 By = 0; for (const FTallsted& K : Tallknapper()) if (K.Nr >= BYEN1 && K.Nr < PERSONEN) { By = K.Nr; Mus = (K.Boks.Sted + K.Boks.Str * 0.5) * Flateskala(); } Klikk(); Sjekk(TEXT("byene har sin egen side, og kan velges"), Antall > 0 && Tallslag() == TALL_BYENE && By && Statistikkby == By - BYEN1); return true;
	});
	Vent(0.3); Ta(TEXT("19u_towns")); Steg.Add([=, this]
	{
		// handel, angrep og hjelpere. Alle har samme jobb og ingenting å gjøre i den, så de finner på noe annet
		Bygd.utland = {}; Tallknapp(FANEN + 2); Tallknapp(SIDEN); for (const Folk& F : Bygd.folk) if (!F.barn) Bygd.GiJobb(F.id, Jobb::Bygg); for (int32 D = 0; D < 8; ++D) { gard::Tellere& T = Bygd.teller; T.handler += 1 + D % 3; if (D % 3 == 1) { ++T.angrep; T.vunnet += D > 3; T.fiender += D / 2; T.husbrent += D < 3; } for (const int Id : Bygd.Alle(Slag::Lager)) { gard::Ting& L = Bygd.ting.at(Id); for (const Vare V : {KAAL, FISK, BAER}) { Bygd.brukt[V] += L.varer[V]; L.varer[V] = 0; } } for (int32 I = 0; I < DOGN; ++I) { Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); } } Bygd.hendelser.clear(); Sjekk(TEXT("den som ikke har noe å gjøre, telles som hjelper"), Tall.Alt(gard::stat::R_HJELPERE) > 0); return true;
	});
	Vent(0.3); Ta(TEXT("19u_jobs")); Steg.Add([this] { Tallknapp(SIDEN + 3); return true; }); Vent(0.3); Ta(TEXT("19u_helpers")); Steg.Add([this] { Tallknapp(FANEN + 3); Tallknapp(SIDEN + 2); Tallknapp(ROMMET + 2); return true; }); Vent(0.3); Ta(TEXT("19u_raids"));
	// hvem som er noe for hverandre: først med få, så med flere enn det er plass til
	const auto Knytt = [this](int32 Nr1, int32 Nr2, int32 Poeng, person::Aarsak Grunnen) { Folk &A = Bygd.folk[static_cast<size_t>(Nr1)], &B = Bygd.folk[static_cast<size_t>(Nr2)]; person::Endre(A.person, B.id, B.navn, Poeng, Grunnen, Bygd.Dag()); person::Endre(B.person, A.id, A.navn, Poeng - 5, Grunnen, Bygd.Dag()); };
	Steg.Add([=, this]
	{
		while (Bygd.folk.size() < 4) gard::Juks::NyVoksen(Bygd, Bygd.folk.size() % 2 == 0, false, 12, 12); /* dagene uten mat over kan ha tatt noen */ Tallknapp(FANEN + 1); Knytt(0, 2, 200, person::Aarsak::Arbeid); Knytt(1, 2, -200, person::Aarsak::Krangel); Knytt(1, 3, 60, person::Aarsak::Ulike); Bygd.hendelser.clear(); Nettnokkel = FIntVector(-1, -1, -1); Tall.Start(Bygd, Bygd.teller); Tallknapp(SIDEN + 8); Mus = FVector2D(4, Vindu.Y - 4);
		Sjekk(TEXT("forholdene er en egen side"), Tallslag() == TALL_NETTET && !Nettet().vennskap.empty() && !Nettet().uvennskap.empty()); return true;
	});
	Vent(0.3); Ta(TEXT("19u_relationships"));
	Steg.Add([=, this]
	{
		for (int32 I = 0; I < 18; ++I) gard::Juks::NyVoksen(Bygd, I % 2 == 0, I % 7 == 6, 12, 12); const int32 N = static_cast<int32>(Bygd.folk.size()); const person::Aarsak G[] = {person::Aarsak::Arbeid, person::Aarsak::Hjelp, person::Aarsak::Ulike, person::Aarsak::Krangel, person::Aarsak::Sjalusi, person::Aarsak::Mat};
		for (int32 I = 0; I < N - 3; ++I) { Knytt(I, I + 1 + I % 2, I % 4 == 3 ? 180 : 55 + I, G[I % 3]); if (I % 3 == 0) Knytt(I, (I * 5 + 7) % N == I ? 0 : (I * 5 + 7) % N, I % 6 ? -60 : -190, G[3 + I / 3 % 3]); } Bygd.hendelser.clear(); Nettnokkel = FIntVector(-1, -1, -1); Tall.Folg(Bygd, Bygd.teller); Nettnokkel = FIntVector(-1, -1, -1);
		bool bAlle = true; const TArray<FTallsted> Kn = Tallknapper(); int32 Folkene = 0; for (const FTallsted& K : Kn) if (K.Nr >= PERSONEN) { ++Folkene; bAlle &= Tallboks().Har(K.Boks.Sted) && Tallboks().Har(K.Boks.Sted + K.Boks.Str - FVector2D(1, 1)); Mus = (K.Boks.Sted + K.Boks.Str * 0.5) * Flateskala(); bAlle &= TallUnder(Mus) == K.Nr; } Sjekk(TEXT("alle på siden får plass og kan klikkes på"), bAlle && Folkene > 40 && Nettet().utelatt == N - 18);
		const std::vector<int>& L = Nettet().folk; int32 X = 0, Y = 1; for (int32 I = 0; I < 18; ++I) for (int32 J = 0; J < I; ++J) if (const auto* Q = Nettet().Mellom(L[static_cast<size_t>(I)], L[static_cast<size_t>(J)]); Q && Q->Vondt()) { X = I; Y = J; } const FBoks K = Nettrute(X, Y); Mus = (K.Sted + K.Str * 0.5) * Flateskala(); return true;
	});
	Vent(0.3); Ta(TEXT("19u_relationships_many"));
	Steg.Add([=, this] { const TArray<FNettrad> R1 = Nettrader(); Mus = (R1[0].A.Sted + R1[0].A.Str * 0.5) * Flateskala(); return true; }); Vent(0.3); Ta(TEXT("19u_relationships_one")); Steg.Add([=, this] { const int32 Hvem = Nettrader()[0].Q.a; Klikk(); Sjekk(TEXT("et klikk på et ansikt åpner den personen"), Tallperson == Hvem); Tallknapp(TILBAKE); return true; });
	Steg.Add([=, this] { Bygd.Last(TCHAR_TO_UTF8(**Bygdafoer)); Tall.Last(TCHAR_TO_UTF8(**Boken), Bygd); Tallknapp(FANEN); return true; });
	Steg.Add([=, this] { Tast(EKeys::Escape); Sjekk(TEXT("Esc lukker statistikken"), Apent == EPanel::Ingen && !bMeny); Tallfane = Tallrom = 0; return true; });
	Biomer(TEXT("19"));
	Steg.Add([this] { Bildetid.Sort(); const double M = Bildetid[Bildetid.Num() / 2]; UE_LOG(LogTemp, Display, TEXT("SELVTEST TALL %.1f ms per bilde med hele skogen, dag %d, ved %lld, stein %lld, mat %lld, folk %d"), M * 1000.0, Bygd.Dag(), Bygd.laget[VED], Bygd.laget[STEIN], Bygd.laget[KAAL], static_cast<int32>(Bygd.folk.size())); Sjekk(TEXT("under 17 ms per bilde"), M < 0.017);
		TSet<FString> Slag1; for (const FString& B : Brukt) Slag1.Add(B.Right(2)); Sjekk(*FString::Printf(TEXT("animasjoner i bruk: %d bilder"), Brukt.Num()), Slag1.Contains(TEXT("_1")) && Slag1.Contains(TEXT("_2")) && Slag1.Contains(TEXT("_b")) && Slag1.Contains(TEXT("_m")) && Slag1.Contains(TEXT("_f")) && Slag1.Contains(TEXT("_o")) && Slag1.Contains(TEXT("_s")));
		const std::string S = Bygd.Lagre(); gard::Bygd N; Sjekk(TEXT("lagring og lasting gir samme bygd"), N.Last(S) && N.Lagre() == S); return true; });
}

void ASkog::KjorTest(double Dt)
{
	Stegtid += Dt; if (Testpause > 0.0) { Testpause -= Dt; return; }
	if (Stegnr < Steg.Num()) { if (Steg[Stegnr]()) { ++Stegnr; Stegtid = 0.0; } return; }
	Sjekk(TEXT("skjermkortet tar hele arket med figurer"), P->FarPlass()); // gjelder alle selvtestene, for uten arket er alt hvite firkanter
	FFileHelper::SaveStringToFile(FString::Printf(TEXT("%d errors, %d checks\n"), Feil, Testantall) + FString::Join(Testfeil, TEXT("\n")), *(Bildemappe / TEXT("selvtest.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	UE_LOG(LogTemp, Display, TEXT("SELVTEST FERDIG %d feil"), Feil); FPlatformMisc::RequestExitWithStatus(false, Feil ? 1 : 0); bTest = Stegnr == 0; Steg.Reset(); Stegnr = 0;
}
