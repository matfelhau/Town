#include "Bytrinnbilde.h"
#include "Tegnehjelp.h"
#include "Kjerne/Bygd.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double R = 32.0, HVERT = 0.5; // piksler per rute, og sekunder mellom hver gang det ses etter om noe har endret seg
constexpr int32 SKIFTER = 6, GANGVEI = 150; // så mange dager bruker husene på å skifte, og så slitt er en rute folk går i til daglig
}

void FBytrinnbilde::Stell(const Bygd& G, double Tid, TFunctionRef<bool(int32, int32)> Vann, TFunctionRef<int32(int32, int32)> Slitt)
{
	const int32 Ny = static_cast<int32>(G.bytrinnet.trinn), I = G.Dag(); if (Ny != Naa) { Skiftet = Naa >= 0 && Ny == Naa + 1 ? I : -1000; Naa = Ny; Neste = 0.0; Dag = -1; }
	if (Tid < Neste && Neste - Tid <= HVERT) return; Neste = Tid + HVERT;
	if (const int32 N = static_cast<int32>(G.ting.size()); N == Antall && I == Dag) return; else Antall = N; Dag = I;
	Staar.Reset(); bBunn = false; const std::vector<int> Alle = G.Alle(Slag::Baal); Baal = Alle.empty() ? -1 : Alle.front(); if (Baal < 0) return;
	const Ting& T = G.ting.at(Baal); Sted = FVector2D(T.x + 0.5, T.y + 0.5) * R; bBunn = Naa > 0;
	for (int32 Y = -4; Y <= 4 && bBunn; ++Y) for (int32 X = -5; X <= 5; ++X) if (Vann(T.x + X, T.y + Y) && FPlassbilde::Dekker(Sted, Sted + FVector2D(X, Y) * R, Naa)) bBunn = false;
	for (const FPlassbilde::FTing& Q : FPlassbilde::Tingene(Naa))
	{
		const FVector2D F = FPlassbilde::Fot(Q, Sted) / R; const int32 Y1 = FMath::FloorToInt32(F.Y - 0.1), X0 = FMath::FloorToInt32(F.X - Q.B * 0.5 + 0.2), X1 = FMath::FloorToInt32(F.X + Q.B * 0.5 - 0.2); bool bPlass = true;
		for (int32 Y = Y1 - Q.H + 1; Y <= Y1; ++Y) for (int32 X = X0; X <= X1; ++X) bPlass &= G.Fri(X, Y) && !G.Paa(X, Y) && !G.Veien(X, Y) && !Vann(X, Y) && Slitt(X, Y) < GANGVEI;
		if (bPlass) Staar.Add(&Q);
	}
}

int32 FBytrinnbilde::Huset(const Bygd& G, int32 Id) const
{
	const int32 Mitt = Naa > 0 && G.Dag() - Skiftet < static_cast<int32>(Slump(Id, 281) * SKIFTER) + 1 ? Naa - 1 : Naa; return Mitt == 0 && G.stelt.count(Id) ? -1 : Mitt;
}
