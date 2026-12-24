#include "Tun.h"

#include "Kjerne/Bygd.h"

using namespace gard;

namespace
{
constexpr double HVERT = 0.5;                               // sekunder mellom hver gang det regnes ut
constexpr int32 SLITT[] = {0, 100, 180, 255};               // i samme rekkefølge som sti::Nivaa
constexpr int32 DOR = 200, LAGER = 175, BAALNAER = 215, BAALRUNDT = 175, BAALUTE = 90; // tunet er slitt fra første dag, så husene ikke står rett på enga
}

bool FTun::Stell(const Bygd& G, double Tid)
{
	if (Tid < Neste && Neste - Tid <= HVERT) return false; Neste = Tid + HVERT; Ruter.Reset();
	const int32 Hx = G.HjorneX(), Hy = G.HjorneY(); G.stier.Hver([&](int X, int Y, sti::Nivaa N) { if (N != sti::Nivaa::Ingen) Legg(Ruter, X + Hx, Y + Hy, SLITT[static_cast<int32>(N)]); });
	for (const int Id : G.Alle(Slag::Hus)) { const Ting& T = G.ting.at(Id); const int32 X = T.x + T.b / 2; Legg(Ruter, X, T.y + T.h, DOR); Legg(Ruter, X - (T.b % 2 == 0), T.y + T.h, DOR); }
	for (const int Id : G.Alle(Slag::Lager)) { const Ting& T = G.ting.at(Id); for (int32 I = 0; I < T.b; ++I) Legg(Ruter, T.x + I, T.y + T.h, LAGER); }
	for (const int Id : G.Alle(Slag::Baal)) { const Ting& T = G.ting.at(Id); for (int32 J = -2; J <= 2; ++J) for (int32 I = -2; I <= 2; ++I) if (const int32 D = I * I + J * J; D <= 4) Legg(Ruter, T.x + I, T.y + J, D <= 1 ? BAALNAER : D == 2 ? BAALRUNDT : BAALUTE); }
	return true;
}

uint8 FTun::Paa(int32 X, int32 Y) const
{
	const uint8* A = Ruter.Find(FIntPoint(X, Y)); return A ? *A : 0;
}

double FTun::Planter(int32 X, int32 Y) const
{
	int32 Mest = 0; for (int32 J = -1; J <= 1; ++J) for (int32 I = -1; I <= 1; ++I) Mest = FMath::Max<int32>(Mest, I || J ? Paa(X + I, Y + J) * 2 / 3 : Paa(X, Y)); // naborutene teller litt mindre
	return 1.0 - FMath::Clamp((Mest - 60) / 110.0, 0.0, 1.0);
}
