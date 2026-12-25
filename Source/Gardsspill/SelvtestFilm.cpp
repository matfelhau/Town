// Selvtesten som kjøres med -Selvtest -Film: bildet som følger historien. Se Filmflate.cpp
#include "Spill.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"
#include "Kjerne/Klipperkobling.h"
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

void ASkog::LagFilmtest()
{
#include "Selvtest.inl"

	const auto Tast = [this](const FKey& K) { InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.0f)); };
	const auto Slipptak = [this] { Filmhvile = 0.0; }; // hopper over ventingen etter at spilleren har rørt noe
	const auto Rolig = [this] { return Klipp.Naa() && !bFilmbytt && Filmmorke <= 0.0 && Klipp.Vist() > 3.0; };
	struct FMaaling { FVector2D Sted, Fart; double Hopp = 0.0, Rykk = 0.0, Siste = 0.0, Kortest = 1e9; int32 Nr = 0, Bytter = 0; bool bForst = true; }; TSharedRef<FMaaling> Ma = MakeShared<FMaaling>();
	// ser på bildet i noen sekunder: hopper det uten at det er mørkt, og hvor kort står en scene?
	const auto Se = [=, this](double Sek) { Steg.Add([=, this]
	{
		FMaaling& Q = *Ma; const FVector2D V = Kamera - Q.Sted; if (!Q.bForst && Filmmorke < 0.9) { Q.Hopp = FMath::Max(Q.Hopp, V.Size() * Zoom); Q.Rykk = FMath::Max(Q.Rykk, (V - Q.Fart).Size() * Zoom); } Q.Fart = Q.bForst || Filmmorke >= 0.9 ? FVector2D::ZeroVector : V; Q.Sted = Kamera; Q.bForst = false;
		if (Klipp.Nummer() != Q.Nr) { if (Q.Bytter++) Q.Kortest = FMath::Min(Q.Kortest, Stegtid - Q.Siste); Q.Siste = Stegtid; Q.Nr = Klipp.Nummer(); } return Stegtid > Sek;
	}); };

	Steg.Add([=, this]
	{
		Start = 0.0; Bygd.selvstyre = selvstyre::Oppsett(selvstyre::Nivaa::Film); for (int32 I = 0; I < 8 * DOGN; ++I) { Bygd.Tikk(); Bygd.hendelser.clear(); } while (Bygd.tikk % DOGN != 1200) { Bygd.Tikk(); Bygd.hendelser.clear(); }
		SeEtterEndringer(); Meldinger.Reset(); Mus = FVector2D(Vindu.X * 0.5, 4); Kamera = Kameramal = Hjem(); Fart = 1; Valgt = 0; Apent = EPanel::Ingen; return true;
	}); Vent(0.5);
	Steg.Add([=, this] { Sjekk(TEXT("bildet står stille i de andre prøvene"), !Filmen() && !Klipp.Naa()); bFilmprov = true; Slipptak(); return true; }); Vent(6.0);
	Steg.Add([=, this] { const klipper::Scene* S = Klipp.Naa(); Sjekk(TEXT("bildet finner noen selv, og linjen sier hvem"), S && !S->tekst.empty()); return true; }); Ta(TEXT("f1_en_rolig_stund"));
	Steg.Add([=, this] { Ma->bForst = true; return true; }); Se(70.0);
	Steg.Add([=, this] { UE_LOG(LogTemp, Display, TEXT("film: %d bytter, kortest %.1f s, største steg %.1f px, største rykk %.1f px"), Ma->Bytter, Ma->Kortest, Ma->Hopp, Ma->Rykk); Sjekk(TEXT("bildet byttet, men sto alltid lenge nok"), Ma->Bytter >= 3 && Ma->Bytter <= 9 && Ma->Kortest >= 5.0); Sjekk(TEXT("bildet hoppet aldri mens det var lyst"), Ma->Hopp < 60.0 && Ma->Rykk < 12.0); return true; });
	// en krangel, og så en til mens den første vises
	const auto Hendt = [this](Hendelse::Slag S, const Folk& A, const Folk& B) { Hendelse H; H.slag = S; H.folk = A.id; H.navn = A.navn; H.x = A.x; H.y = A.y; H.med = B.id; H.medNavn = B.navn; Bygd.hendelser.push_back(H); };
	const auto Hos = [this](int32 Nr) { const klipper::Scene* S = Klipp.Naa(); return S && !S->folk.empty() && S->folk[0] == Bygd.folk[static_cast<size_t>(Nr)].id && S->slag < klipper::Arbeid; };
	TSharedRef<bool> Fulgt = MakeShared<bool>(false); Steg.Add([=, this] { *Fulgt = false; return true; }); Steg.Add([=, this] { if (!*Fulgt) { Hendt(Hendelse::Krangel, Bygd.folk[0], Bygd.folk[1]); *Fulgt = true; } return Hos(0) || Stegtid > 16.0; });
	Steg.Add([=, this] { Sjekk(TEXT("krangelen fikk bildet"), Hos(0)); Hendt(Hendelse::Krangel, Bygd.folk[2], Bygd.folk[3]); return true; }); Vent(5.0);
	Steg.Add([=, this] { Sjekk(TEXT("bildet blir hos den første krangelen"), Hos(0)); return true; }); Ta(TEXT("f2_krangel"));
	Steg.Add([=, this] { return Hos(2) || Stegtid > 16.0; }); Steg.Add([=, this] { Sjekk(TEXT("så kommer den andre"), Hos(2)); return true; }); Vent(3.0); Ta(TEXT("f3_den_andre"));
	// spilleren tar over
	TSharedRef<FVector2D> Der = MakeShared<FVector2D>(0, 0);
	Steg.Add([=, this] { Mus += FVector2D(30, 40); return true; }); Steg.Add([=, this] { *Der = Kamera; Sjekk(TEXT("rører man musa, slipper filmen med en gang"), !Klipp.Naa() && Filmhvile > 9.0); return true; }); Vent(4.0);
	Steg.Add([=, this] { Sjekk(TEXT("bildet blir der spilleren stoppet det"), FVector2D::Distance(Kamera, *Der) < 2.0); return true; }); Vent(7.0); Steg.Add([=, this] { Sjekk(TEXT("filmen går videre når ingen rører noe"), Klipp.Naa() != nullptr); Tast(EKeys::H); Sjekk(TEXT("en tast stopper den også"), !Klipp.Naa() && FVector2D::Distance(Kameramal, Hjem()) < 1.0); return true; });
	Steg.Add([=, this] { Slipptak(); Velg(Bygd.folk[1].id, true); return true; }); Vent(2.0); Steg.Add([=, this] { Sjekk(TEXT("med et kort oppe venter filmen"), !Klipp.Naa()); Tast(EKeys::F); Sjekk(TEXT("F følger familien i et år"), !Valgt && !Folges && !Bygd.film.Tom() && Bygd.film.folk[0] == Bygd.folk[1].id && Bygd.film.til > Bygd.Dag()); return true; }); Vent(12.0);
	Steg.Add([=, this] { const klipper::Scene* S = Klipp.Naa(); Sjekk(TEXT("bildet er hos familien"), S && !S->folk.empty() && std::find(Bygd.film.folk.begin(), Bygd.film.folk.end(), S->folk[0]) != Bygd.film.folk.end()); return true; }); Ta(TEXT("f4_familien"));
	Steg.Add([=, this] { Tast(EKeys::F); Sjekk(TEXT("F en gang til, og hele byen er med igjen"), Bygd.film.Tom()); while (Bygd.tikk % DOGN < NATT + 250) { Bygd.Tikk(); Bygd.hendelser.clear(); } SeEtterEndringer(); Slipptak(); return true; });
	Steg.Add([=, this] { const klipper::Scene* S = Klipp.Naa(); return (S && S->slag == klipper::Takene && Rolig()) || Stegtid > 75.0; }); Steg.Add([=, this] { const klipper::Scene* S = Klipp.Naa(); Sjekk(TEXT("om natten viser bildet takene"), S && S->slag == klipper::Takene); return true; }); Ta(TEXT("f5_natt_over_takene"));
	Steg.Add([=, this] { Meny->Apne(FMeny::ESide::Styre); return true; }); Vent(0.4); Ta(TEXT("f6_valget"));
	Steg.Add([=, this] { Meny->Lukk(); bFilm = false; Slipptak(); return true; }); Vent(1.0); Steg.Add([=, this] { Sjekk(TEXT("er det slått av, står bildet i ro"), !Filmen() && !Klipp.Naa()); bFilm = true; bFilmprov = false; return true; });
}
