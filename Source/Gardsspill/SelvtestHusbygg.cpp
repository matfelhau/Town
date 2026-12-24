// Selvtesten som kjøres med -Selvtest -Husbygg. Se Selvtest.cpp
#include "Spill.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"
#include "Utvikler.h"
#include "Meny.h"
#include "Peker.h"

#include <array>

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

void ASkog::LagHusbyggtest()
{
#include "Selvtest.inl"

	// panelet for å bygge ut hus. Tiden står, og arbeidet gjøres ferdig med en gang av testen
	using husbygg::Del; TSharedRef<int32> Husnr = MakeShared<int32>(-1); const auto H = [=, this]() -> husbygg::Hus& { return Bygd.hus.at(*Husnr); };
	const auto Utvid = [=, this](Del D) { if (!Bygd.ByggUt(*Husnr, D)) return false; husbygg::Bygg(H(), H().igjen, Bygd.Dag()); return H().bygger == Del::Ingen; };
	const auto Trykk1 = [=, this](int32 Nr) { FHusdata D; if (!Huset(D)) return false; for (const FHusknapp& K : Husknapper(D)) if (K.Nr == Nr) { Peker(K.Boks); const bool bTraff = HusUnder(Mus) == Nr; Klikk(); return bTraff; } return false; };
	const auto Bort = [this] { Mus = FVector2D(Vindu.X * 0.3, Vindu.Y * 0.8); };
	const auto Paahus = [=, this] { const Ting& T = Bygd.ting.at(*Husnr); for (int32 I = 0; I < T.b * T.h; ++I) { Mus = Skjerm(T.x + I % T.b + 0.5, T.y + I / T.b + 0.5); if (!FolkUnder(Mus) && !PaaFlate(Mus)) break; } };
	const auto Ryddig = [this] { FHusdata D; if (!Huset(D)) return false; const TArray<FHusknapp> K = Husknapper(D); for (int32 I = 0; I < K.Num(); ++I) { if (!Husboks().Treffer(K[I].Boks) || K[I].Boks.Str.Y < 18.0) return false; for (int32 J = 0; J < I; ++J) if (K[I].Boks.Treffer(K[J].Boks)) return false; } return true; };
	Steg.Add([=, this] { Start = 0.0; Fart = 0; int B, Y; Bygd::Storrelse(Slag::Hus, B, Y); const FVector2D M = Plass(Slag::Hus); *Husnr = Bygd.NyTing(Slag::Hus, FMath::RoundToInt(M.X - B * 0.5), FMath::RoundToInt(M.Y - Y * 0.5), B, Y); Kameramal = M * R; Bygd.GiJobb(Bygd.folk[0].id, Jobb::Bygg); Valgt = 0; Apent = EPanel::Ingen; Bort(); return true; }); Vent(1.5);
	Steg.Add([=, this] { Paahus(); Klikk(); Sjekk(TEXT("et klikk på huset åpner panelet"), Apent == EPanel::Hus && Husid == *Husnr && Ryddig()); Sjekk(TEXT("først vises bare hvem som bor der, uten felt på kartet"), !bHusbygg && Husbor.IsEmpty() && [this] { FHusdata D; return Huset(D) && Husfelt(D, Del::Etasje).Str.X <= 0.0; }()); Bort(); return true; }); Vent(1.0); Ta(TEXT("h0_tomt_hus"));
	// en familie flytter inn, og et klikk på en av dem åpner personkortet
	Steg.Add([=, this] { H().etasje = true; H().hoyre = true; Folk &A = Bygd.folk[0], &B = Bygd.folk[1]; A.partner = B.id; B.partner = A.id; Folk C = B; C.id = 90001; C.partner = -1; C.barn = true; C.alder = 16; C.mor = A.id; C.far = B.id; C.navn = "Una"; C.jobb = Jobb::Ingen; Bygd.folk.push_back(C); Husborid = 0; return true; }); Vent(0.6);
	Steg.Add([=, this] { Sjekk(TEXT("familien står i panelet, de voksne først"), Husbor.Num() == 3 && Husbor[2] == 90001 && Ryddig()); return true; }); Ta(TEXT("h0_familien"));
	Steg.Add([=, this] { H().bygger = Del::RomVenstre; H().igjen = husbygg::Koster(H(), Del::RomVenstre).arbeid / 3; return true; }); Vent(0.2); Ta(TEXT("h0_familien_bygger"));
	// en stor familie står to og to, og den som ikke har noe hjem, men sover der, står nederst
	Steg.Add([=, this] { for (int32 I = 0; I < 4; ++I) { Folk C = Bygd.folk.back(); C.id = 90002 + I; C.navn = std::array{"Valentina", "Jo", "Nils", "Mira"}[I]; Bygd.folk.push_back(C); } Folk& G = Bygd.folk[2]; G.plan = {}; G.plan.gjor = Gjor::Sov; G.plan.maal = *Husnr; Husborid = 0; return true; }); Vent(0.2);
	Steg.Add([=, this] { Sjekk(TEXT("en stor familie og en gjest får plass i panelet"), Husbor.Num() == 7 && Husgjester.Num() == 1 && Ryddig()); return true; }); Ta(TEXT("h0_mange"));
	Steg.Add([=, this] { Bygd.folk.resize(Bygd.folk.size() - 4); Bygd.folk[0].sult = SULTEN - 1; Husborid = 0; return true; }); Vent(0.2); Ta(TEXT("h0_gjest")); Steg.Add([=, this] { Bygd.folk[2].plan = {}; Bygd.folk[0].sult = tall::METT; return true; });
	Steg.Add([=, this] { const int32 Hvem = Husbor[1]; const bool bTraff = Trykk1(HUSBEBOER + 1); Sjekk(TEXT("et klikk på en beboer åpner personkortet"), bTraff && Valgt == Hvem && Apent == EPanel::Ingen); return true; }); Vent(0.6); Ta(TEXT("h0_personkortet"));
	Steg.Add([=, this] { Valgt = 0; Bygd.folk.pop_back(); Bygd.folk[0].partner = Bygd.folk[1].partner = -1; H() = husbygg::Hus(); Kameramal = Husfot(Bygd.ting.at(*Husnr)); return true; }); Vent(1.0);
	Steg.Add([=, this] { Paahus(); Klikk(); const bool bInn = Trykk1(HUSENDRE) && bHusbygg && Ryddig(), bUt = Trykk1(HUSTILBAKE) && !bHusbygg; Sjekk(TEXT("knappen åpner utbyggingen, og pilen går tilbake"), bInn && bUt && Trykk1(HUSENDRE)); Bort(); return true; }); Vent(1.0); Ta(TEXT("h1_huset"));
	Steg.Add([=, this] { FHusdata D; Huset(D); const FBoks F = Husfelt(D, D.bVenstre ? Del::RomVenstre : Del::Etasje); Peker(F); const Del Q = HusfeltUnder(Mus); Klikk(); FHusdata E; Sjekk(TEXT("plusset ved huset velger det samme som raden, og bygger ikke med en gang"), Q != Del::Ingen && Huset(E) && Husvalgt(E) == Q && E.Hus.bygger == Del::Ingen); return true; }); Vent(0.2); Ta(TEXT("h2_felt"));
	Steg.Add([=, this] { const Del Q = Husdel; const bool bTraff = Trykk1(HUSBYGG); Sjekk(TEXT("den grønne knappen starter arbeidet"), bTraff && H().bygger == Q && Ryddig()); { Ting& T = Bygd.ting.at(*Husnr); T.varer[VED] = 20; T.varer[STEIN] = 3; } H().igjen = H().igjen * 6 / 10; Bort(); return true; }); Vent(0.2); Ta(TEXT("h3_bygges"));
	Steg.Add([=, this] { Sjekk(TEXT("Stop work avbryter"), Trykk1(HUSBYGG) && H().bygger == Del::Ingen); H().slitt = 800; Bort(); return true; }); Vent(0.2);
	Steg.Add([=, this] { FHusdata D; Huset(D); Sjekk(TEXT("er taket lekk, kommer reparasjon først"), Husrader(D).Num() == 3 && Husvalgt(D) == Del::Reparasjon && Ryddig()); return true; }); Ta(TEXT("h4_lekk"));
	Steg.Add([=, this] { const bool bTraff = Trykk1(HUSFANEN + HUSVEGGER); FHusdata D; Huset(D); Sjekk(TEXT("veggene har sin egen fane"), bTraff && Husrader(D).Num() == 2 && Ryddig()); Bort(); return true; }); Vent(0.2); Ta(TEXT("h5_vegger"));
	Steg.Add([=, this] { const bool bTraff = Trykk1(HUSFANEN + HUSTAK) && Trykk1(HUSTAKET + 4) && Trykk1(HUSDOREN + 1); Sjekk(TEXT("tak og dør får ny farge"), bTraff && H().tak == husbygg::Tak::Lilla && H().dor == husbygg::Dor::Rod && Ryddig()); return true; }); Vent(0.2); Ta(TEXT("h6_farger"));
	Steg.Add([=, this] { const bool bTraff = Trykk1(HUSFANEN + HUSPYNT) && Trykk1(HUSPYNTEN) && Trykk1(HUSPYNTEN + 3); Sjekk(TEXT("pynt slås av og på"), bTraff && H().pynt == husbygg::BLOMSTER && H().speilvendt && Trykk1(HUSPYNTEN) && H().pynt == 0 && Ryddig()); Bort(); return true; }); Vent(0.2); Ta(TEXT("h7_pynt"));
	// hver utbygging skal synes på huset, og alt av huset kan klikkes på
	Steg.Add([=, this] { H().slitt = 0; H().pynt = 0; H().speilvendt = false; Apent = EPanel::Ingen; Bort(); return true; }); Vent(0.6); Ta(TEXT("h8a_lite_hus"));
	for (const auto& [D, Bilde] : {TPair<Del, const TCHAR*>{Del::Etasje, TEXT("h8b_etasje")}, {Del::RomHoyre, TEXT("h8c_rom_hoyre")}, {Del::RomVenstre, TEXT("h8d_rom_venstre")}, {Del::Stein, TEXT("h8e_stein")}})
	{
		Steg.Add([=, this] { const FVector2D For = Husfot(Bygd.ting.at(*Husnr)); const bool bFerdig = Utvid(D); const FVector2D Fot = Husfot(Bygd.ting.at(*Husnr)); Sjekk(*FString::Printf(TEXT("%s: huset blir stående der det sto"), Bilde), bFerdig && Fot.Equals(For)); Kameramal = Fot - FVector2D(0, 60); Bort(); return true; }); Vent(0.9); Ta(Bilde);
	}
	Steg.Add([=, this] { const FVector2D F = Husfot(Bygd.ting.at(*Husnr)); bool bAlle = true; for (const FVector2D& V : {FVector2D(0, -190), FVector2D(-125, -30), FVector2D(125, -30), FVector2D(0, -20)}) bAlle &= BoligUnder(FraVerden(F + V) * Flateskala()) == *Husnr; Sjekk(TEXT("taket og begge rommene hører til huset"), bAlle && !BoligUnder(FraVerden(F + FVector2D(0, 20)) * Flateskala())); return true; });
	Steg.Add([=, this] { Paahus(); Klikk(); Trykk1(HUSENDRE); FHusdata D; const bool bApen = Huset(D); Sjekk(TEXT("er alt bygget, er det ingen grønn knapp"), bApen && Husrader(D).IsEmpty() && Husvalgt(D) == Del::Ingen && Husknapper(D).Num() == 5); return true; }); Vent(0.2); Ta(TEXT("h8_ferdig"));
	Steg.Add([=, this] { Sjekk(TEXT("krysset lukker huspanelet"), Trykk1(HUSLUKK) && Apent == EPanel::Ingen); return true; });
	Steg.Add([this] { Meldinger.Reset(); Bygd.hendelser.clear(); const Ting& T = Bygd.ting.at(Bygd.Alle(Slag::Hus).front()); for (const Hendelse::Slag Hva : {Hendelse::Slitt, Hendelse::Lekk, Hendelse::Utbygd}) { Hendelse E; E.slag = Hva; E.x = T.x + T.b / 2; E.y = T.y + T.h; Bygd.hendelser.push_back(E); } LesHendelser(); Sjekk(TEXT("slitt, lekk og utbygd får hver sin beskjed"), Meldinger.Num() == 3); return true; }); Vent(0.4); Ta(TEXT("h9_beskjeder"));
}
