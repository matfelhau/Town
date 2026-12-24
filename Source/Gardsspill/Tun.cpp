#include "Tun.h"

#include "Kjerne/Bygd.h"

using namespace gard;

namespace
{
constexpr double HVERT = 0.5;                               // sekunder mellom hver gang det regnes ut
constexpr int32 SLITT[] = {0, 120, 205, 240};               // ved hver grense i sti::grenser, og jevnt mellom dem, så stien gror litt igjen for hver dag. Stiene er én rute brede, og må være godt slitt for ikke å bli flekker
constexpr double SKRAA = 0.3;                               // går stien på skrå, blir de to rutene i hjørnet så mye slitt, ellers brytes den der
int32 Slitt(int32 S)
{
	for (int32 N = 1; N < static_cast<int32>(UE_ARRAY_COUNT(SLITT)); ++N) if (const int32 A = sti::grenser[N - 1].fra * sti::SKRITT, B = sti::grenser[N].fra * sti::SKRITT; S < B) return SLITT[N - 1] + (SLITT[N] - SLITT[N - 1]) * (S - A) / (B - A);
	return 255;
}
constexpr int32 DOR = 200, LAGER = 175, BAALNAER = 215, BAALRUNDT = 175, BAALUTE = 90; // tunet er slitt fra første dag, så husene ikke står rett på enga
}

bool FTun::Stell(const Bygd& G, double Tid)
{
	if (Tid < Neste && Neste - Tid <= HVERT) return false; Neste = Tid + HVERT; Ruter.Reset();
	for (const int Id : G.Alle(Slag::Hus)) { const Ting& T = G.ting.at(Id); const int32 X = T.x + T.b / 2; Legg(Ruter, X, T.y + T.h, DOR); Legg(Ruter, X - (T.b % 2 == 0), T.y + T.h, DOR); }
	for (const int Id : G.Alle(Slag::Lager)) { const Ting& T = G.ting.at(Id); for (int32 I = 0; I < T.b; ++I) Legg(Ruter, T.x + I, T.y + T.h, LAGER); }
	for (const int Id : G.Alle(Slag::Baal)) { const Ting& T = G.ting.at(Id); for (int32 J = -2; J <= 2; ++J) for (int32 I = -2; I <= 2; ++I) if (const int32 D = I * I + J * J; D <= 4) Legg(Ruter, T.x + I, T.y + J, D <= 1 ? BAALNAER : D == 2 ? BAALRUNDT : BAALUTE); }
	const int32 Hx = G.HjorneX(), Hy = G.HjorneY(); std::set<sti::Rute> Fast; for (const auto& [R, M] : Ruter) Fast.insert({R.X - Hx, R.Y - Hy});
	uint64 Sum = 0; G.stier.HverSlitt([&Sum](int X, int Y, int S) { Sum += static_cast<uint64>(S) * static_cast<uint64>(X * 7919 + Y * 104729 + 1000003); }); // slitasjen endres bare om morgenen, og når noe bygges
	if (Sum != Stisum || Fast != Stifast) { Stier = sti::Smale(G.stier, Fast); Stisum = Sum; Stifast = MoveTemp(Fast); }
	TMap<FIntPoint, int32> Synes; for (const sti::Sted& T : Stier) Synes.Add(FIntPoint(T.rute.first + Hx, T.rute.second + Hy), Slitt(T.slitasje)); for (const auto& [R, M] : Ruter) Synes.FindOrAdd(R) = M;
	for (const auto& [R, M] : Synes)
	{
		Legg(Ruter, R.X, R.Y, M); for (const int32 I : {-1, 1}) if (const int32* N = Synes.Find(FIntPoint(R.X + I, R.Y + 1)); N && !Synes.Contains(FIntPoint(R.X + I, R.Y)) && !Synes.Contains(FIntPoint(R.X, R.Y + 1))) { const int32 Halv = static_cast<int32>(FMath::Min(M, *N) * SKRAA); Legg(Ruter, R.X + I, R.Y, Halv); Legg(Ruter, R.X, R.Y + 1, Halv); }
	}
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
