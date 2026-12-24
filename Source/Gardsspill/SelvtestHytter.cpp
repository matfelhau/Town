// Selvtesten som kjøres med -Selvtest -Hytter. Se Selvtest.cpp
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

void ASkog::LagHyttertest()
{
#include "Selvtest.inl"

	// arbeidshyttene: fra byggemenyen, via tomta, til arbeidere, bær og et bud som henter
	TSharedRef<int32> Sanker = MakeShared<int32>(0), Skog = MakeShared<int32>(0); const auto Lagerting = [this]() -> Ting* { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Lager) return &T; return nullptr; };
	const auto Ny = [this](Slag S) { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Tomt && T.blir == S) return Id; return 0; };
	const auto Paataket = [=, this](int32 Id) { const Ting& T = Bygd.ting.at(Id); return Skjerm(T.x + T.b * 0.5, T.y + T.h - 2.6); }; // et sted på taket, over rutene hytta står på
	// stedet med flest trær i sirkelen, ikke lenger unna enn at alle står i bildet
	const auto Tett = [this](Slag S) { int B, H; Bygd::Storrelse(S, B, H); FVector2D Best(0, 0); int32 Flest = -1; const FIntPoint C = Rute(Hjem()); for (int32 Y = C.Y - 6; Y < C.Y + 8; ++Y) for (int32 X = C.X - 6; X < C.X + 14; ++X) if (Bygd.KanBygge(S, X, Y)) if (const int32 N = Bygd.Skogen(S, X, Y).gamle; N > Flest) { Flest = N; Best = FVector2D(X + B * 0.5, Y + H * 0.5); } return Best; };
	const auto Klikkhytte = [=, this](int32 Id) { Mus = Paataket(Id); Klikk(); };
	const auto Ansett = [=, this](int32 Nr, int32 Id) { const int32 Hvem = Bygd.folk[Nr].id; TilPortrett(Hvem); Klikk(); Klikkhytte(Id); return Hvem; };
	const auto Status = [this] { FLinearColor Tone; const Ting* T = Hytta(); return T ? Hyttestatus(*T, Tone) : FString(); };
	Steg.Add([=, this] { Start = 0.0; Bygd.tikk = 300; Bygd.GiVarer(Lagerting()->id, VED, 80); Bygd.GiVarer(Lagerting()->id, STEIN, 20); Bygd.GiVarer(Lagerting()->id, KAAL, 130); Kameramal = Sted(25, 17) * R; return true; }); Vent(1.0);
	Sett(Slag::Sankerhytte, [=] { return Tett(Slag::Sankerhytte); }, TEXT("70_plasser_sankerhytte")); Steg.Add([=, this] { *Sanker = Ny(Slag::Sankerhytte); Sjekk(TEXT("sankerhytta er en tomt"), *Sanker > 0); return true; });
	Sett(Slag::Skogvokterhytte, [=] { return Plass(Slag::Skogvokterhytte); }, TEXT("71_plasser_skogvokterhytte")); Steg.Add([=, this] { *Skog = Ny(Slag::Skogvokterhytte); Sjekk(TEXT("skogvokterhytta er en tomt"), *Skog > 0); for (Folk& F : Bygd.folk) Bygd.GiJobb(F.id, Jobb::Bygg); return *Skog > 0; });
	TilDet(TEXT("en hytte er halvferdig"), 60, [=, this] { for (const int32 Id : {*Sanker, *Skog}) if (const Ting& T = Bygd.ting.at(Id); T.slag == Slag::Tomt && T.arbeid > 0 && T.arbeid < tall::ARBEID_HYTTE / 2) return true; return false; }); Ta(TEXT("72_tomt"));
	TilDet(TEXT("begge hyttene er bygget"), 90, [=, this] { return Bygd.ting.at(*Sanker).slag == Slag::Sankerhytte && Bygd.ting.at(*Skog).slag == Slag::Skogvokterhytte; });
	Steg.Add([=, this] { for (Folk& F : Bygd.folk) Bygd.GiJobb(F.id, Jobb::Ingen); Klikkhytte(*Sanker); Sjekk(TEXT("et klikk på taket åpner panelet"), Hytte == *Sanker && Status() == TEXT("Click someone, then click the hut")); return true; }); Vent(0.5); Ta(TEXT("73_tom_hytte"));
	Steg.Add([=, this] { const FBoks K = Hytteboks(); bool bInne = K.Sted.X >= MARG && K.Sted.Y >= MARG && K.Sted.X + K.Str.X <= Flatebredde() - MARG && K.Sted.Y + K.Str.Y <= 540.0 - MARG; Sjekk(TEXT("panelet står inne på skjermen og over portrettene"), bInne && !K.Treffer({Kortsted(0), FVector2D(Bygd.folk.size() * (KB + MELLOM), KH)}) && !K.Treffer(Byggknapp()));
		InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape, IE_Pressed, 1.0f)); Sjekk(TEXT("Escape lukker panelet og ikke mer"), !Hytte && !bMeny); return true; });
	Steg.Add([=, this] { const int32 A = Ansett(0, *Sanker), B = Ansett(1, *Sanker); Sjekk(TEXT("to fikk jobb i hytta ved klikk"), Bygd.Finn(A)->jobb == Jobb::Sank && Bygd.Finn(B)->jobb == Jobb::Sank && Bygd.Arbeidere(*Sanker).size() == 2);
		const int32 C = Ansett(2, *Sanker); Sjekk(TEXT("den tredje får ikke plass, og panelet viser hvorfor"), Bygd.Finn(C)->jobb == Jobb::Ingen && Hytte == *Sanker && !Valgt); return true; });
	Steg.Add([=, this] { if (Hytte != *Sanker) VelgHytte(*Sanker); Mus = (Kryss(Hytteboks()).Sted + FVector2D(9, 9)) * Flateskala(); const bool bTraff = KryssUnder(Mus); Klikk(); Sjekk(TEXT("krysset lukker hyttepanelet"), bTraff && !Hytte); return true; });
	TilDet(TEXT("det kom bær i hytta"), 90, [=, this] { return Bygd.ting.at(*Sanker).varer[BAER] >= 4; }); Steg.Add([=, this] { Mus = FVector2D(Vindu.X * 0.5, 4); if (Hytte != *Sanker) VelgHytte(*Sanker); return Stegtid > 0.5; }); Ta(TEXT("74_sankere"));
	Steg.Add([=, this] { Ting& T = Bygd.ting.at(*Sanker); Bygd.GiVarer(T.id, BAER, tall::HYTTE_ROM - T.varer[BAER]); for (Folk& F : Bygd.folk) if (F.jobb == Jobb::Baer) Bygd.GiJobb(F.id, Jobb::Ingen); Sjekk(TEXT("en full hytte ber om et bud"), Bygd.VenterBud(T.id) && Status() == TEXT("Full. Give someone the job Courier")); return Stegtid > 0.0; }); Vent(0.5); Ta(TEXT("75_full"));
	Steg.Add([=, this] { Bygd.GiJobb(Bygd.folk[2].id, Jobb::Baer); Sjekk(TEXT("med et bud venter hytta bare"), Status() == TEXT("Full. Waiting for a courier")); return true; }); TilDet(TEXT("budet bar bær til lageret"), 60, [=, this] { return Lagerting()->varer[BAER] > 0 && !Bygd.VenterBud(*Sanker); });
	Steg.Add([=, this] { VelgHytte(*Sanker); const std::vector<int> De = Bygd.Arbeidere(*Sanker); Sjekk(TEXT("sankerne er her fortsatt"), De.size() == 2 && Bygd.folk.size() >= 4); const int32 Hvem = De.empty() ? -1 : De[0]; Peker(Arbeiderboks(0)); Klikk(); Sjekk(TEXT("et klikk på en arbeider åpner jobbpanelet"), Valgt == Hvem && !Hytte); return true; }); Vent(0.4); Ta(TEXT("76_arbeider")); Steg.Add([this] { Valgt = 0; return true; });
	Steg.Add([=, this] { const int32 D = Ansett(3, *Skog); Sjekk(TEXT("skogvokteren fikk jobb"), Bygd.Finn(D)->jobb == Jobb::Skog); int32 N = 0; const Ting H = Bygd.ting.at(*Skog); for (int32 Y = H.y - 5; Y < H.y + 7 && N < 6; ++Y) for (int32 X = H.x - 6; X < H.x + 9 && N < 6; ++X) { bool bRom = (X + Y) % 3 == 0; for (int32 J = -1; J < 2; ++J) for (int32 I = -1; I < 2; ++I) bRom &= Bygd.Fri(X + I, Y + J) && (!Bygd.Paa(X + I, Y + J) || Bygd.Paa(X + I, Y + J)->slag == Slag::Plante); if (!bRom || Bygd.Paa(X, Y)) continue; /* luft på alle kanter, så ingen stenges inne */ const int32 Id = Bygd.NyTing(Slag::Plante, X, Y); Bygd.ting.at(Id).mengde = N++ % 2 ? tall::TRE_VOKSER * 3 / 4 : 100; }
		Sjekk(TEXT("plantene telles i sirkelen"), N > 0 && Bygd.Skogen(H.slag, H.x, H.y).unge > 0); VelgHytte(*Skog); Mus = FVector2D(Vindu.X * 0.5, 4); return true; }); Vent(1.0); Ta(TEXT("77_skogvokter"));
	Steg.Add([this] { Zoommal = 1.0; return Stegtid > 1.2; }); Ta(TEXT("78_oversikt")); Steg.Add([=, this] { Zoommal = UTSIKT; Bygd.tikk = 3 * AARSDAGER * DOGN + 700; Bygd.GiVarer(Lagerting()->id, VED, 60); Hytte = 0; return true; }); Vent(4.5);
	Steg.Add([=, this] { if (Hytte != *Sanker) VelgHytte(*Sanker); Fart = 1; return Status() == FString(UTF8_TO_TCHAR(Bygd::Tekst(Grunn::IngenBaer))) || Stegtid > 25.0; }); /* den siste kurven bæres hjem først */ Vent(0.5); Steg.Add([=, this] { Sjekk(TEXT("om vinteren sier panelet at det ikke er noe å plukke"), Status() == FString(UTF8_TO_TCHAR(Bygd::Tekst(Grunn::IngenBaer)))); const std::string S = Bygd.Lagre(); gard::Bygd N; Sjekk(TEXT("lagring og lasting med hytter"), N.Last(S) && N.Lagre() == S); return true; }); Ta(TEXT("79_vinter"));
	// lageret og hyttene i større utgaver: klikk, bestill, angre, bestill igjen og bygg
	const auto Knappen = [=, this] { Peker(Oppknapp()); Klikk(); }; const auto Inne = [this] { const FBoks K = Hytteboks(); return K.Sted.Y >= MARG && K.Sted.X >= MARG && K.Sted.X + K.Str.X <= Flatebredde() - MARG && K.Sted.Y + K.Str.Y <= 540.0 - MARG - KH; };
	Steg.Add([=, this] { Hytte = 0; Bygd.tikk = 4 * AARSDAGER * DOGN + 700; Ting& L = *Lagerting(); for (int32& V : L.varer) V = 0; Bygd.GiVarer(L.id, VED, 90); Bygd.GiVarer(L.id, STEIN, 60); Bygd.GiVarer(L.id, KAAL, 120); Kameramal = FVector2D(L.x + 1.5, L.y) * R; return true; }); Vent(1.5);
	Steg.Add([=, this]
	{
		const Ting L = *Lagerting(); Mus = Skjerm(L.x + 1.5, L.y + 1.0); Klikk(); Sjekk(TEXT("et klikk på lageret åpner panelet"), Hytte == L.id && Inne()); const int32 Ved = Bygd.Antall(VED); Knappen(); Sjekk(TEXT("knappen bestiller neste nivå"), Bygd.Trinnet(L.id).bygger);
		Knappen(); Sjekk(TEXT("knappen avbryter arbeidet, og ingen ved er borte"), !Bygd.Trinnet(L.id).bygger && Bygd.Antall(VED) == Ved); for (Folk& F : Bygd.folk) Bygd.GiJobb(F.id, Jobb::Ingen); Mus = FVector2D(Vindu.X * 0.5, 4); return true;
	}); Vent(0.5); Ta(TEXT("80_lager"));
	Steg.Add([=, this] { Knappen(); for (Folk& F : Bygd.folk) if (!F.barn) Bygd.GiJobb(F.id, Jobb::Bygg); Mus = FVector2D(Vindu.X * 0.5, 4); return Bygd.Trinnet(Lagerting()->id).bygger; });
	TilDet(TEXT("lageret er halvveis oppgradert"), 60, [=, this] { const gard::Trinn& N = Bygd.Trinnet(Lagerting()->id); return N.nivaa > 1 || (N.igjen < 60000 && N.igjen > 0); }); Ta(TEXT("81_lager_bygges")); TilDet(TEXT("lageret er på nivå 2"), 60, [=, this] { return Bygd.Trinnet(Lagerting()->id).nivaa == 2; });
	Steg.Add([=, this] { if (!Hytte) VelgHytte(Lagerting()->id); Sjekk(TEXT("lageret rommer mer, og panelet er åpent"), Bygd.Rommer(*Lagerting()) > Bygd::Rom() && Hytte == Lagerting()->id); return true; }); Vent(0.6); Ta(TEXT("82_storre_lager"));
	Steg.Add([=, this] { Bygd.trinn[Lagerting()->id].nivaa = Bygd::NIVAAER; gard::Trinn& N = Bygd.trinn[*Sanker]; N.nivaa = 2; Bygd.trinn[*Skog].nivaa = 3; VelgHytte(*Sanker); Knappen(); Sjekk(TEXT("panelet til en hytte som bygges, får plass"), Bygd.Trinnet(*Sanker).bygger && Inne()); N.igjen /= 2; const Ting& T = Bygd.ting.at(*Sanker); Kameramal = FVector2D(T.x + 3.0, T.y) * R; Mus = FVector2D(Vindu.X * 0.5, 4); return true; }); Vent(1.5); Ta(TEXT("83_hytte_bygges"));
	Steg.Add([=, this] { Bygd.StansOpp(*Sanker); Bygd.trinn[*Sanker].nivaa = 3; for (int32 I = 0; I < 4; ++I) { Folk& F = Bygd.folk[I]; const Ting& T = Bygd.ting.at(*Sanker); Bygd.GiOppgave(F.id, T.x, T.y); } VelgHytte(*Sanker); Sjekk(TEXT("fire jobber i den største hytta, og alle synes i panelet"), Bygd.Arbeidere(*Sanker).size() == 4 && Inne() && Hytteboks().Har(Arbeiderboks(3).Sted + Arbeiderboks(3).Str) && Oppknapp().Str.X <= 0.0);
		const std::string S = Bygd.Lagre(); gard::Bygd N; Sjekk(TEXT("lagring og lasting med nivåene"), N.Last(S) && N.Lagre() == S); return true; }); Vent(1.0); Ta(TEXT("84_storste_hytte")); Steg.Add([this] { VelgHytte(0); Zoommal = 1.35; return Stegtid > 1.2; }); Ta(TEXT("85_nivaaer"));
}
