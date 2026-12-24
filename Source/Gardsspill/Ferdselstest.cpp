// Kjøres med -Selvtest -Ferdsel: handelsfolk har vært på besøk i en bygd med en elv rett ved, og går hjem over vadestedet
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

void ASkog::LagFerdselstest()
{
	constexpr uint32 ELV = 3131835183u; // den samme som i Tester/ferdsel_test.cpp
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Flokken = [this]() -> nabo::Flokk* { for (nabo::Flokk& F : Bygd.utland.flokker) if (F.aerend == nabo::Aerend::Handel && F.hjem && F.fra != nabo::VI) return &F; return nullptr; };
	const auto Der = [this](const nabo::Flokk& F) { const ferdsel::Punkt Q = Bygd.Underveis(F, Bygd.Vi(), static_cast<double>(Bygd.tikk % DOGN) / DOGN); return FIntPoint(FMath::FloorToInt32(Q.x + 0.5) + Bygd.HjorneX(), FMath::FloorToInt32(Q.y + 0.5) + Bygd.HjorneY()); };
	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; Mus = FVector2D(2, 200) * Flateskala(); Bygd.NyVerden(ELV, gard::Bygd::STOR); Nullstill(true); Start = 0.0; Fart = 0; const FIntPoint B = Rute(Hjem()); Juks::Avdekk(Bygd, B.X, B.Y, 60);
		Sjekk(TEXT("handelsfolk er på besøk"), Juks::Besok(Bygd, nabo::Aerend::Handel, 6) >= 0); for (int32 I = 0; I < 3 * DOGN && !Flokken(); ++I) Bygd.Tikk(); Sjekk(TEXT("de går hjem"), Flokken() != nullptr);
		int32 Vaate = 0; bool bOver = false; for (int32 I = 0; I < DOGN / 3 && Flokken() && !bOver; ++I) { Bygd.Tikk(); const FIntPoint Q = Der(*Flokken()); Vaate += Bygd.Vann(Q.X, Q.Y); bOver = Bygd.Vad(Q.X, Q.Y) || Bygd.Vann(Q.X, Q.Y); }
		Sjekk(TEXT("de går over vadestedet og aldri på dypt vann"), bOver && !Vaate); if (!Flokken()) return;
		for (int32 I = 0; I < 34; ++I) Bygd.Tikk(); // så hele flokken er uti
		const FIntPoint Q = Der(*Flokken()); Flokken()->sett = true; for (int32 L = 3; L < 12; ++L) if (const int32 X = Q.X - L; Bygd.Fri(X, Q.Y)) { Folk& F = Bygd.folk[0]; F.plan = {}; F.bane.clear(); F.steg = 0; F.x = F.tx = X; F.y = F.ty = Q.Y; break; } // noen herfra ser dem
		Bygd.Tikk(); FinnKjentland(); Vis.Reset(); Meldinger.Reset(); SettNabosyn(); Kameramal = Kamera = (FVector2D(Q) + 0.5) * R; Zoommal = 1.6;
	});
	Vent(1.6); Ta(TEXT("120_over_vadestedet")); Gjor([this] { Zoommal = 1.0; }); Vent(1.2); Ta(TEXT("121_vadestedet_oversikt"));
}
