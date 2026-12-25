#include "Gatelykter.h"
#include "Plassbilde.h"

using namespace gard;

namespace
{
constexpr double R = 32.0, HVERT = 0.5;                     // piksler per rute, og sekunder mellom hver gang det ses etter om noe har endret seg
constexpr int32 AVSTAND = 6;                                // ruter mellom to lykter, minst
const FIntPoint SIDER[] = {FIntPoint(0, -1), FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1)}; // helst bak gata, så lykta ikke dekker dem som går der, men aldri rett foran et hus
const FVector2D INNTIL[] = {FVector2D(0.5, 0.8), FVector2D(0.28, 0.6), FVector2D(0.72, 0.6), FVector2D(0.5, 0.55)}; // foten i ruten, nær kantsteinen
}

void FGatelykter::Stell(const Bygd& G, double Tid, TFunctionRef<bool(int32, int32)> Ledig)
{
	if (Tid < Neste && Neste - Tid <= HVERT) return; Neste = Tid + HVERT;
	const size_t T = G.ting.size(), V = G.veier.lagt.size() * 1000 + G.veier.bestilt.size(); const int32 I = G.Dag(); if (T == Ting && V == Veier && I == Dag) return; Ting = T; Veier = V; Dag = I;
	Staar.Reset(); TArray<FIntPoint> Tatt;
	for (const auto& [Q, S] : G.veier.lagt)
	{
		if (S != veinett::Slag::Gate) continue; const int32 X = Q.first + G.HjorneX(), Y = Q.second + G.HjorneY();
		if (Tatt.ContainsByPredicate([&](const FIntPoint& A) { return FMath::Abs(A.X - X) < AVSTAND && FMath::Abs(A.Y - Y) < AVSTAND; })) continue;
		for (int32 K = 0; K < 4; ++K)
		{
			const int32 A = X + SIDER[K].X, B = Y + SIDER[K].Y; if (!G.Fri(A, B) || G.Paa(A, B) || G.Paa(A, B - 1) || G.Veien(A, B) || G.Grav(A, B) || !Ledig(A, B)) continue;
			Tatt.Add(FIntPoint(X, Y)); Staar.Add((FVector2D(A, B) + INNTIL[K]) * R); break;
		}
	}
}

void FGatelykter::Tegn(UPensel& P, FVector2D Fot, bool bVinter, double Natt, double Tid, const FLinearColor& Lys)
{
	const FPlassbilde::FTing LYKT = {TEXT("plass_lykt"), 0.0, 0.0, 1, 1, Natt > 0.05 ? 50.0 : 0.0}; FStil K; K.Skala = FVector2D(0.55, 0.8); K.Tone = FLinearColor(1, 1, 1, 0.3f); P.Figur(TEXT("skygge"), Fot, K); // lyset tennes når det skumrer
	K = FStil(); K.Tone = Lys; FPlassbilde::Ting(P, LYKT, Fot - (FPlassbilde::Fot(LYKT, FVector2D::ZeroVector)), bVinter, Natt, Tid, K);
}
