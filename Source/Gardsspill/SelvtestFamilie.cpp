// Selvtesten som kjøres med -Selvtest -Familie. Se Selvtest.cpp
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

void ASkog::LagFamilietest()
{
#include "Selvtest.inl"

	// to blir et par, får barn, og barnet blir voksent. Reglene gjør alt selv, testen gir bare hus, mat og ved, og lar tiden gå
	TSharedRef<int32> Barnet = MakeShared<int32>(0);
	const auto Fyll = [this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Lager) { if (T.varer[KAAL] < 90) Bygd.GiVarer(Id, KAAL, 50); if (T.varer[VED] < 60) Bygd.GiVarer(Id, VED, 60); break; } };
	Steg.Add([=, this] { Start = 0.0; for (int32 I = 0; I < 3; ++I) { int B, H; Bygd::Storrelse(Slag::Hus, B, H); const FVector2D M = Plass(Slag::Hus); Bygd.NyTing(Slag::Hus, FMath::RoundToInt(M.X - B * 0.5), FMath::RoundToInt(M.Y - H * 0.5), B, H); }
		Fyll(); Folk *A = Finn("Ida"), *B = Finn("Bo"); if (A->id > B->id) Swap(A, B); A->kjent[B->id] = {familie::PAR_KJENT - 1, 0}; Sjekk(TEXT("familieprøven er stilt opp"), Bygd.Last(Bygd.Lagre())); Kameramal = Hjem(); return true; }); Vent(1.0);
	TilDet(TEXT("to ble et par"), 60, [this] { return Skjedd.Contains(Hendelse::Par); }); Vent(0.4); Ta(TEXT("40_par"));
	Steg.Add([this] { Sjekk(TEXT("det meldes hvem som er par"), Meldinger.ContainsByPredicate([](const FMelding& M) { return M.Tekst.Contains(TEXT(" are a couple now")); })); return true; });
	TilDet(TEXT("dag etter paret"), 20, [this] { const int32 T = Bygd.tikk % DOGN; return T > 300 && T < 900; });
	Steg.Add([=, this] { for (const Folk& F : Bygd.folk) if (F.partner >= 0) { Velg(F.id, true); break; } return true; }); Vent(0.5); Ta(TEXT("41_par_panel")); Steg.Add([this] { Valgt = 0; return true; });
	TilDet(TEXT("et barn ble født"), 130, [=, this] { Fyll(); return Skjedd.Contains(Hendelse::Fodt); }); Vent(0.4); Ta(TEXT("42_fodt"));
	Steg.Add([=, this] { for (const Folk& F : Bygd.folk) if (F.barn) *Barnet = F.id; const FVis* V = Vis.Find(*Barnet); Sjekk(TEXT("barnet har barnefigur, og foreldrene meldes"), V && (V->Figur.StartsWith(TEXT("@")) ? V->Figur.EndsWith(TEXT("c")) : V->Figur.StartsWith(TEXT("barn"))) && Meldinger.ContainsByPredicate([](const FMelding& M) { return M.Tekst.Contains(TEXT(" had a child: ")); })); return true; });
	TilDet(TEXT("barnet leker om dagen"), 20, [this] { const int32 T = Bygd.tikk % DOGN; return T > 300 && T < 900; });
	Steg.Add([=, this] { TilPortrett(*Barnet); Klikk(); Sjekk(TEXT("klikk på barnet åpner panelet"), Valgt == *Barnet); return true; }); Vent(0.5); Ta(TEXT("43_barn_panel"));
	Steg.Add([=, this] { const FBoks K = Jobbknapper()[0]; Mus = (K.Sted + K.Str * 0.5) * Flateskala(); Klikk(); Sjekk(TEXT("et barn kan ikke få en jobb"), Valgt == *Barnet && Bygd.Finn(*Barnet)->jobb == Jobb::Ingen); Valgt = 0; Mus = FVector2D(Vindu.X * 0.5, 4); return true; });
	Naermere([](const Folk& F) { return F.barn; }); Ta(TEXT("44_barn_naer")); Steg.Add([this] { Zoommal = UTSIKT; Kameramal = Hjem(); return Stegtid > 0.8; });
	Steg.Add([=, this] { Bygd.Finn(*Barnet)->alder = familie::VOKSEN_ALDER - 1; return true; }); // hopper over oppveksten
	TilDet(TEXT("barnet ble voksent"), 30, [=, this] { Fyll(); return Skjedd.Contains(Hendelse::Voksen); }); Vent(0.5); Ta(TEXT("45_voksen"));
	Steg.Add([=, this] { const Folk* F = Bygd.Finn(*Barnet); Sjekk(TEXT("den voksne har ny figur og kan få jobb"), F && !Vis.Find(F->id)->Figur.StartsWith(TEXT("barn")) && Bygd.GiJobb(F->id, Jobb::Hogg));
		Bygd.maalnr = 5; Sjekk(TEXT("bygda kan lagres og lastes"), Bygd.Last(Bygd.Lagre())); Nullstill(false); return true; }); Vent(0.3); Steg.Add([this] { Sjekk(TEXT("nådde mål er fortsatt nådd etter lasting"), Bygd.maalnr >= 5); return true; });
	// målene før vinteren: seks folk eller høst, og så vinterlageret, som ikke blir ferdig før høsten
	Steg.Add([this] { Fart = 0; Bygd.maalnr = 6; Bygd.tikk = DOGN; int32 A = 0, B = 0; Mal(A, B); Sjekk(TEXT("om våren er målet seks folk"), B == 6 && A == FMath::Min(6, static_cast<int32>(Bygd.folk.size()))); return true; });
	Steg.Add([this] { Bygd.maalnr = 7; int32 A = 0, B = 0; Mal(A, B); Sjekk(TEXT("vinterlageret viser fremdrift om våren, men venter på høsten"), B > 6 && MalVenter()); Bygd.maalnr = 6; Bygd.tikk = 2 * AARSDAGER * DOGN; Sjekk(TEXT("om høsten kan lageret bli ferdig"), !MalVenter()); return true; });
	Vent(0.3); Steg.Add([this] { Sjekk(TEXT("om høsten går målet videre til vinterlageret"), Bygd.maalnr >= 7); return true; });
	// mye på én gang: to par, tre andre gode nyheter, og så noen som sulter og en som drar
	Steg.Add([=, this] { Fart = 0; Meldinger.Reset(); const auto Hend = [=, this](Hendelse::Slag S, const char* N, int32 Id) { Hendelse H; H.slag = S; H.navn = N; H.folk = Id; H.x = static_cast<int>(Sted(21, 20).X); H.y = static_cast<int>(Sted(21, 20).Y); Bygd.hendelser.push_back(H); };
		Hend(Hendelse::Par, "Ida", Finn("Ida")->id); Hend(Hendelse::Par, "Bo", Finn("Bo")->id); LesHendelser(); Sjekk(TEXT("hvert par får sin egen beskjed"), Meldinger.Num() == 2);
		Hend(Hendelse::Kom, "Mira", -1); Hend(Hendelse::Voksen, "Maya", -1); Hend(Hendelse::Vaar, "", -1); LesHendelser(); Hend(Hendelse::Sulten, "Ned", -1); Hend(Hendelse::Dro, "Ada", -1); LesHendelser();
		Sjekk(TEXT("ingen beskjeder forsvinner, og de røde står først i køen"), Meldinger.Num() == 7 && Meldinger[SYNLIG].bIlle && Meldinger[SYNLIG + 1].bIlle); return true; });
	Vent(3.0); Steg.Add([this] { int32 N = 0; for (int32 I = 0; I < FMath::Min(SYNLIG, Meldinger.Num()); ++I) N += Meldinger[I].bIlle; Sjekk(TEXT("de røde beskjedene vises etter kort tid"), N == 2); return true; }); Ta(TEXT("46_beskjeder"));
}
