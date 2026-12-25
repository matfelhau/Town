// Selvtesten som kjøres med -Selvtest -Pek. Se Selvtest.cpp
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

void ASkog::LagPektest()
{
#include "Selvtest.inl"

	// boksen over hver hytte, tom og med folk, og merkene for hvert av de seks målene. Tiden står, så ingen går fra stedet
	TSharedRef<int32> Hytta = MakeShared<int32>(-1); const auto Bort = [this] { Mus = FVector2D(Vindu.X * 0.5, Vindu.Y * 0.6); };
	Steg.Add([this] { Start = 0.0; Fart = 0; return true; });
	for (const Slag S : {Slag::Sankerhytte, Slag::Skogvokterhytte})
	{
		const bool bSank = S == Slag::Sankerhytte; const FString N = bSank ? TEXT("sankerhytta") : TEXT("skogvokterhytta");
		Steg.Add([=, this] { int B, H; Bygd::Storrelse(S, B, H); const FVector2D M = Plass(S); *Hytta = Bygd.NyTing(S, FMath::RoundToInt(M.X - B * 0.5), FMath::RoundToInt(M.Y - H * 0.5), B, H); Kameramal = M * R; Valgt = 0; return true; }); Vent(1.5);
		const auto Pek = [=, this] { const Ting& T = Bygd.ting.at(*Hytta); for (int32 I = 0; I < T.b * T.h; ++I) { Mus = Skjerm(T.x + I % T.b + 0.5, T.y + I / T.b + 0.5); if (!FolkUnder(Mus)) break; } };
		Steg.Add([=, this] { if (Stegtid < 0.1) Pek(); return Stegtid > 0.8; });
		Steg.Add([=, this] { const Arbeidsplass* A = Bygd::Plassen(S); Sjekk(*(TEXT("boksen sier at ingen jobber i ") + N), Peketittel == UTF8_TO_TCHAR(A->navn) && Pekelinjer.Num() == 3 && Pekelinjer[2].Tekst == TEXT("Click to upgrade it") && Pekelinjer[0].Tekst == TEXT("Nobody works here yet") && Pekelinjer[1].Tekst == FString::Printf(TEXT("Room for %d more"), A->folk)); return true; }); Ta(bSank ? TEXT("p1_sanker_tom") : TEXT("p3_skogvokter_tom"));
		Steg.Add([=, this] { const Ting T = Bygd.ting.at(*Hytta); const char* Hvem = bSank ? "Ida" : "Bo"; const bool bGitt = Bygd.GiOppgave(Finn(Hvem)->id, T.x, T.y); Peketing = 0; Peketid = 0.0; Mus = FVector2D(-1, -1); Sjekk(*(TEXT("det gikk an å gi jobb i ") + N), bGitt && Bygd.Arbeidere(*Hytta).size() == 1); return true; }); Vent(0.3);
		Steg.Add([=, this] { if (Stegtid < 0.1 || Mus.X < 0.0) Pek(); return Stegtid > 0.8; }); // et tregt bilde kan hoppe over den første tidelen
		Steg.Add([=, this] { Sjekk(*(TEXT("boksen sier hvem som jobber i ") + N), Pekelinjer.Num() >= 1 && Pekelinjer[0].Tekst == (bSank ? TEXT("Ida works here") : TEXT("Bo works here"))); return true; }); Ta(bSank ? TEXT("p2_sanker_folk") : TEXT("p4_skogvokter_folk"));
	}
	for (int32 M = 0; M < 6; ++M)
	{
		Steg.Add([=, this] { for (Folk& F : Bygd.folk) F.jobb = Jobb::Ingen; if (M == 2) for (int32 I = 0; I < 6; ++I) Bygd.Bygg(Slag::Aaker, static_cast<int32>(Sted(16, 20).X) + I % 3, static_cast<int32>(Sted(16, 20).Y) + I / 3); Valgt = 0; Apent = EPanel::Ingen; Kameramal = Hjem(); Bort(); Bygd.maalnr = M; Visermal = M; return true; }); Vent(1.2);
		Steg.Add([=, this] { TArray<FMerke> Ut; Malmerker(Ut); const int32 Antall = M == 1 || M == 4 ? 1 : 2; Sjekk(*FString::Printf(TEXT("mål %d har %d merker"), M, Antall), Bygd.maalnr == M && Visermal == M && Ut.Num() == Antall); for (const FMerke& Q : Ut) UE_LOG(LogTemp, Display, TEXT("SELVTEST merke mål %d nr %d: %.0f, %.0f av %.0f"), M, Q.Nr, Q.Sted.X, Q.Sted.Y, Flatebredde()); return true; }); Ta(*FString::Printf(TEXT("m%d_maal"), M));
		// byggemålene har ett merke for hvert steg: knappen, fanen og bygningen
		if (M == 1 || M == 4) { Steg.Add([=, this] { Apne(EPanel::Bygg); Byggfane = Byggverk[0].Fane; for (const FByggverk& V : Byggverk) if (V.Slag == (M == 1 ? Slag::Aaker : Slag::Hus)) Byggfane = V.Fane; return Stegtid > 0.5; }); Steg.Add([=, this] { TArray<FMerke> Ut; Malmerker(Ut); Sjekk(*FString::Printf(TEXT("mål %d peker på bygningen i menyen"), M), Ut.Num() == 1 && Ut[0].Nr == 3); return true; }); Ta(*FString::Printf(TEXT("m%d_meny"), M)); }
	}
}
