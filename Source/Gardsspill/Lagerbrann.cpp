#include "Lagerbrann.h"
#include "Tegnehjelp.h"
#include "Kjerne/Bygd.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr int32 STOR = 260, UTE = 500, KLAR = NATT - 2400; // tikk ilden er stor etter at varene tok fyr, til den er ute, og når på neste dag soten er vasket bort
double Myk(double X) { X = FMath::Clamp(X, 0.0, 1.0); return X * X * (3.0 - 2.0 * X); }
}

void FLagerbrann::Stell(const Bygd& G)
{
	using vinterfare::Slag; const int32 I = G.Dag(), T = G.tikk % DOGN; Flamme = Os = Svart = 0.0;
	if (vinterfare::Naa(G.farer, Slag::Brann, I) && T >= vinterfare::ROYK)
	{
		const int32 Trengs = vinterfare::Trengs(Slag::Brann, static_cast<int32>(G.folk.size())); const double Etter = T - vinterfare::SKJER;
		if (Etter < 0.0) { Hvor = G.Brannlager(); Dag = I; Hjulpet = Trengs ? FMath::Min(1.0, static_cast<double>(G.Farehjelp(Slag::Brann)) / Trengs) : 0.0; }
		if (Hvor < 0 || Dag != I) return; // lastet etter at det brant
		const double Tatt = static_cast<double>(T - vinterfare::ROYK) / (vinterfare::SKJER - vinterfare::ROYK), Mest = 1.0 - 0.6 * Hjulpet;
		Flamme = Mest * (Etter < 0.0 ? 0.75 * Myk((Tatt - 0.4) / 0.6) : Etter < STOR ? 0.75 + 0.25 * Myk(Etter / 40.0) : 1.0 - Myk((Etter - STOR) / (UTE - STOR)));
		Os = FMath::Max(0.25 + 0.5 * Myk(Tatt * 1.6), Flamme); Svart = Mest * Myk((Tatt - 0.55) / 0.5);
	}
	else if (Hvor >= 0 && I == Dag + 1 && T < KLAR) { const double Igjen = 1.0 - static_cast<double>(T) / KLAR; Svart = (1.0 - 0.6 * Hjulpet) * FMath::Min(1.0, Igjen * 2.0); Os = 0.3 * Igjen; }
	else Hvor = -1;
	if (Hvor >= 0 && !G.ting.count(Hvor)) Nullstill();
}

void FLagerbrann::Tegn(UPensel& P, FVector2D Fot, int32 Trinn, double Tid, FLinearColor Lys) const
{
	const int32 N = FMath::Clamp(Trinn, 1, 3) - 1; const double Topp = N == 0 ? 56.0 : N == 1 ? 62.0 : 76.0; // så høyt åpningen i lageret går
	if (Svart > 0.02) { FStil K; K.Tone = Gang(Lys, FLinearColor(1, 1, 1, static_cast<float>(Svart))); P.Figur(Svart > 0.6 ? TEXT("lager_sot2") : TEXT("lager_sot1"), Fot - FVector2D(0, Topp - 5.0), K); }
	// ilden begynner med én flamme i det ene hjørnet, og tar mer og mer av varene
	struct FTunge { double X, Y, Fra, Str; int32 Bilde; }; static const TCHAR* const Bilder[] = {TEXT("ild_s0"), TEXT("ild_s1"), TEXT("ild_s2"), TEXT("ild_m0"), TEXT("ild_m1"), TEXT("ild_m2"), TEXT("ild_l0"), TEXT("ild_l1"), TEXT("ild_l2")};
	const FTunge Tunger[] = {{-4, 26, 0.5, 0.8, 1}, {18, 22, 0.35, 0.9, 1}, {-20, 9, 0.0, 1.1, 1}, {21, 8, 0.55, 0.85, 2}, {-2, 7, 0.25, 0.8, 2}, {-31, 6, 0.4, 1.1, 0}, {33, 6, 0.3, 1.1, 0}};
	if (Flamme > 0.01) { FStil G; G.Skala = FVector2D(1.2 + 1.4 * Flamme, 0.9 + 1.0 * Flamme); G.Tone = Farge(0xff8a34, static_cast<float>(0.45 * FMath::Min(1.0, Flamme * 2.0) * (0.92 + 0.08 * FMath::Sin(Tid * 7.0)))); P.Figur(TEXT("glod"), Fot - FVector2D(0, 34), G); }
	int32 Nr = 0; for (const FTunge& Q : Tunger)
	{
		++Nr; const double A = Myk((Flamme - Q.Fra) / 0.3); if (A < 0.05) continue; const double Vift = FMath::Sin(Tid * (5.0 + Nr * 0.7) + Nr * 1.9);
		FStil K; K.Skala = FVector2D(Q.Str * (0.55 + 0.45 * A), Q.Str * (0.35 + 0.65 * A) * (1.0 + 0.07 * Vift)); K.bSpeil = (Nr & 1) != 0; P.Figur(Bilder[Q.Bilde * 3 + static_cast<int32>(Tid * 9.0 + Nr * 1.7) % 3], Fot + FVector2D(Q.X, -Q.Y), K);
	}
	// røyken velter ut under taket og stiger. Slukker noen, er den lysere, for da er det mye damp i den
	static const TCHAR* const Skyer[] = {TEXT("royk0"), TEXT("royk1"), TEXT("royk2")}; const float Lyst = static_cast<float>(0.62 + 0.45 * Hjulpet * FMath::Min(1.0, Flamme * 4.0)); const int32 Antall = FMath::CeilToInt(4.0 + 18.0 * Os);
	TArray<TPair<double, int32>> Rekke; for (int32 I = 0; I < Antall; ++I) Rekke.Add({FMath::Frac(Tid * (0.13 + 0.07 * Flamme) + I * 0.618), I}); Rekke.Sort([](const TPair<double, int32>& X, const TPair<double, int32>& Y) { return X.Key > Y.Key; }); // de eldste ligger bakerst
	for (const auto& [A, I] : Rekke)
	{
		// skyene er tette, vokser fort, og blir små igjen mot slutten i stedet for å bli gjennomsiktige
		const double Str = (0.35 + 1.1 * Myk(A * 2.2)) * (1.0 - 0.75 * Myk((A - 0.55) / 0.45)) * (0.38 + 0.67 * Os), Ut = (I % 5 - 2) * (4.0 + 7.0 * Os) * (1.0 - 0.5 * A), Lysere = 1.0 + 0.5 * A; FStil K; K.Skala = FVector2D(Str, Str * 0.92); K.bSpeil = (I & 1) != 0;
		K.Tone = Gang(Lys, FLinearColor(static_cast<float>(Lyst * Lysere), static_cast<float>(Lyst * Lysere * 0.96), static_cast<float>(Lyst * Lysere), static_cast<float>(0.92 * FMath::Min(1.0, A * 8.0) * (1.0 - 0.6 * Myk((A - 0.5) / 0.5))))); P.Figur(Skyer[I % 3], Fot + FVector2D(Ut + 46.0 * A * A + 5.0 * FMath::Sin(Tid * 0.8 + I + A * 5.0), -Topp - 2.0 - (76.0 + 64.0 * Os) * A), K);
	}
}
