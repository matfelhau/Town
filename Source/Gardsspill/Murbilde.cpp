#include "Murbilde.h"

namespace murbilde
{
const TCHAR* const RUTEN[16] = {TEXT("mur_0"), TEXT("mur_1"), TEXT("mur_2"), TEXT("mur_3"), TEXT("mur_4"), TEXT("mur_5"), TEXT("mur_6"), TEXT("mur_7"), TEXT("mur_8"), TEXT("mur_9"), TEXT("mur_10"), TEXT("mur_11"), TEXT("mur_12"), TEXT("mur_13"), TEXT("mur_14"), TEXT("mur_15")};
const TCHAR* const BORT[] = {TEXT("mur_10"), TEXT("mur_10_1"), TEXT("mur_10"), TEXT("mur_10_2")};
const TCHAR* const PORTEN[] = {TEXT("port"), TEXT("port_aapen"), TEXT("port_brutt")};
const TCHAR* const NORDRE[] = {TEXT("port_nord"), TEXT("port_nord_aapen"), TEXT("port_nord_brutt")};
const TCHAR* const SONDRE[] = {TEXT("port_sor"), TEXT("port_sor_aapen"), TEXT("port_sor_brutt")};
uint32 Terning(int32 X, int32 Y) { uint32 N = static_cast<uint32>(X) * 374761393u + static_cast<uint32>(Y) * 668265263u; N = (N ^ (N >> 13)) * 1274126177u; return (N ^ (N >> 16)) >> 4; }
// skyggen på bakken, til høyre for og foran muren
void Skygge(UPensel& P, FVector2D Fot, int32 Maske) { const FLinearColor S(0.0f, 0.02f, 0.06f, 0.26f); if (Maske & 10 || !(Maske & 5)) P.Flate(Fot + FVector2D(Maske & 8 ? -16.0 : -8.0, -1.0), FVector2D((Maske & 8 ? 16.0 : 8.0) + (Maske & 2 ? 16.0 : 12.0), 7.0), S); if (Maske & 5) P.Flate(Fot + FVector2D(6.0, Maske & 1 ? -16.0 : 0.0), FVector2D(10.0, (Maske & 1 ? 16.0 : 0.0) + (Maske & 4 ? 16.0 : 4.0)), S); }
}
using namespace murbilde;

int32 FMurbilde::Maske(int32 X, int32 Y, TFunctionRef<bool(int32, int32)> Paa) { return (Paa(X, Y - 1) ? 1 : 0) | (Paa(X + 1, Y) ? 2 : 0) | (Paa(X, Y + 1) ? 4 : 0) | (Paa(X - 1, Y) ? 8 : 0); }

void FMurbilde::Mur(UPensel& P, int32 X, int32 Y, int32 Maske, double Hel, bool bVinter, const FStil& Stil)
{
	const FVector2D Fot = Midt(X, Y); const bool bOpp = Oppover(Maske); const uint32 Hvilken = Terning(X, Y);
	if (Hel <= 0.0) { P.Figur(bOpp ? TEXT("mur_brutt_opp") : TEXT("mur_brutt"), bVinter, Fot, Stil); return; }
	Skygge(P, Fot, Maske); P.Figur(Maske == 10 ? BORT[Hvilken % 4] : Maske == 5 && Hvilken % 2 ? TEXT("mur_5_1") : RUTEN[Maske & 15], bVinter, Fot, Stil);
	Skade(P, X, Y, Maske, Hel, Stil);
}

void FMurbilde::Skade(UPensel& P, int32 X, int32 Y, int32 Maske, double Hel, const FStil& Stil)
{
	if (Hel <= 0.0 || Hel >= 0.7) return; const bool bMye = Hel < 0.35;
	if (Maske & 4) P.Figur(bMye ? TEXT("mur_hogg4") : TEXT("mur_hogg3"), Midt(X, Y), Stil); else P.Figur(bMye ? TEXT("mur_hogg2") : TEXT("mur_hogg1"), Midt(X, Y), Stil);
}

void FMurbilde::Bygges(UPensel& P, int32 X, int32 Y, int32 Maske, double Ferdig, bool bVinter, const FStil& Stil)
{
	if (Ferdig >= 1.0) { Mur(P, X, Y, Maske, 1.0, bVinter, Stil); return; }
	P.Figur(Ferdig < 0.4 ? TEXT("mur_bygges0") : TEXT("mur_bygges1"), bVinter, Midt(X, Y), Stil);
}

void FMurbilde::Port(UPensel& P, int32 X, int32 Y, bool bOpp, int32 Del, EPort Stand, bool bVinter, const FStil& Stil)
{
	const int32 S = static_cast<int32>(Stand);
	if (bOpp) P.Figur(Del ? SONDRE[S] : NORDRE[S], bVinter, Midt(X, Y + (Del ? 1 : 0)), Stil);
	else if (Del) P.Figur(PORTEN[S], bVinter, Midt(X, Y) + FVector2D(16.0, 2.0), Stil); // begge rutene ligger på samme rad, så hele porten tegnes én gang
}
