#include "Aakertegn.h"
#include "Kjerne/Avling.h"

namespace aaker
{
namespace
{
constexpr double RUTE = 32.0;
const TCHAR* const BOKSTAV[] = {TEXT(""), TEXT("t"), TEXT("n"), TEXT("v")};
const TCHAR* const SIDE[] = {TEXT("n"), TEXT("s"), TEXT("v"), TEXT("o")};
const FIntPoint MOT[] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
// navnene settes sammen én gang, så ingenting må lages på nytt i hvert bilde
struct FNavn
{
	FString Jord[4][8], Over[4][4][8], Kant[4][4][4], Hjorne[4][4], Plante[4][8][3]; // kål, gulrot, potet og rug
	FNavn()
	{
		for (int32 J = 1; J < 4; ++J)
		{
			for (int32 I = 0; I < 8; ++I) { Jord[J][I] = FString::Printf(TEXT("jord_%s%d"), BOKSTAV[J], I); if (J > 1) for (int32 S = 0; S < 4; ++S) Over[J][S][I] = FString::Printf(TEXT("jordover_%s%s%d"), BOKSTAV[J], SIDE[S], I); }
			for (int32 I = 0; I < 4; ++I) { Hjorne[J][I] = FString::Printf(TEXT("jordhj_%s%d"), BOKSTAV[J], I); for (int32 S = 0; S < 4; ++S) Kant[J][S][I] = FString::Printf(TEXT("jordkant_%s%s%d"), BOKSTAV[J], SIDE[S], S < 2 ? I : I % 2); }
		}
		for (int32 T = 1; T < 8; ++T) for (int32 I = 0; I < 3; ++I) { Plante[0][T][I] = FString::Printf(TEXT("kaal%d_%d"), T, I); Plante[1][T][I] = FString::Printf(TEXT("gulrot%d_%d"), T, I); Plante[2][T][I] = FString::Printf(TEXT("potet%d_%d"), T, I); Plante[3][T][I] = FString::Printf(TEXT("rug%d_%d"), T, I); }
	}
};
const FNavn& Navn() { static const FNavn N; return N; }
int32 Utgave(int32 X, int32 Y) { return (X & 3) + 4 * (Y & 1); } // jorda gjentar seg etter 4 x 2 ruter, også for tall under null
FVector2D Midt(int32 X, int32 Y) { return FVector2D(X + 0.5, Y + 0.5) * RUTE; }
}

void Rute(UPensel& P, int32 X, int32 Y, EJord Slag, bool bVinter, const FStil& Stil)
{
	if (Slag != EJord::Ingen) P.Figur(P.Finn(Navn().Jord[static_cast<int32>(Slag)][Utgave(X, Y)], bVinter), Midt(X, Y), Stil);
}

void Jord(UPensel& P, const TArray<FIntPoint>& Ruter, bool bVinter, TFunctionRef<EJord(int32, int32)> Paa, TFunctionRef<FLinearColor(double, double)> Lys)
{
	const FNavn& N = Navn();
	for (int32 Lag = 0; Lag < 2; ++Lag) for (const FIntPoint& Q : Ruter) // kantene sist, så gresset ligger over jorda i naboruten
	{
		const EJord Her = Paa(Q.X, Q.Y); if (Her == EJord::Ingen) continue;
		const int32 J = static_cast<int32>(Her), U = Utgave(Q.X, Q.Y); const FVector2D M = Midt(Q.X, Q.Y); FStil S; S.Tone = Lys(M.X, M.Y); bool bUte[4];
		if (!Lag) Rute(P, Q.X, Q.Y, Her, bVinter, S);
		for (int32 I = 0; I < 4; ++I)
		{
			const EJord Nabo = Paa(Q.X + MOT[I].X, Q.Y + MOT[I].Y); bUte[I] = Nabo == EJord::Ingen;
			if (!Lag && Nabo > Her) P.Figur(P.Finn(N.Over[static_cast<int32>(Nabo)][I][U], bVinter), M, S);
			if (Lag && bUte[I]) P.Figur(P.Finn(N.Kant[J][I][I < 2 ? Q.X & 3 : Q.Y & 1], bVinter), M, S);
		}
		if (Lag) for (int32 I = 0; I < 4; ++I) if (bUte[I / 2] && bUte[2 + I % 2] && Paa(Q.X + (I % 2 ? 1 : -1), Q.Y + (I / 2 ? 1 : -1)) == EJord::Ingen) P.Figur(P.Finn(N.Hjorne[J][I], bVinter), M, S);
	}
}

void Plante(UPensel& P, int32 X, int32 Y, int32 Trinn, bool bVinter, FVector2D Fot, FStil Stil, int32 Avling)
{
	namespace av = gard::avling; const int32 Nr = Avling == av::GULROT ? 1 : Avling == av::POTET ? 2 : Avling == av::RUG ? 3 : 0; const uint32 H = static_cast<uint32>(X) * 73856093u ^ static_cast<uint32>(Y) * 19349663u; Stil.bSpeil = (H >> 7) & 1u;
	P.Figur(P.Finn(Navn().Plante[Nr][FMath::Clamp(Trinn, 1, 7)][(H >> 3) % 3u], bVinter), Fot, Stil);
}
}
