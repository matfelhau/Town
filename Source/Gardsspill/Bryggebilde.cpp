#include "Bryggebilde.h"

namespace bryggebilde
{
constexpr double RUTA = 32.0, GRAD = 0.017453292519943295;
const TCHAR* const LIGGENDE[] = {TEXT("brygge_l0"), TEXT("brygge_l1"), TEXT("brygge_l2"), TEXT("brygge_l3")};
const TCHAR* const STAAENDE[] = {TEXT("brygge_s0"), TEXT("brygge_s1"), TEXT("brygge_s2"), TEXT("brygge_s3")};
const TCHAR* const ROBAK[] = {TEXT("robaat_bak"), TEXT("robaat_bla_bak"), TEXT("robaat_rod_bak")};
const TCHAR* const ROFREM[] = {TEXT("robaat_frem"), TEXT("robaat_bla_frem"), TEXT("robaat_rod_frem")};
const TCHAR* const OPPBAK[] = {TEXT("robaat_opp_bak"), TEXT("robaat_bla_opp_bak"), TEXT("robaat_rod_opp_bak")};
const TCHAR* const OPPFREM[] = {TEXT("robaat_opp_frem"), TEXT("robaat_bla_opp_frem"), TEXT("robaat_rod_opp_frem")};
const TCHAR* const AARENE[] = {TEXT("aare0"), TEXT("aare1"), TEXT("aare2"), TEXT("aare1")};
const TCHAR* const AARENE_OPP[] = {TEXT("aare_opp0"), TEXT("aare_opp1"), TEXT("aare_opp2"), TEXT("aare_opp1")};
const TCHAR* const STORBAK[] = {TEXT("handelsbaat_bak"), TEXT("handelsbaat_1_bak"), TEXT("handelsbaat_2_bak")};
const TCHAR* const STORFREM[] = {TEXT("handelsbaat_frem"), TEXT("handelsbaat_1_frem"), TEXT("handelsbaat_2_frem")};
FVector2D Midt(int32 X, int32 Y) { return FVector2D((X + 0.5) * RUTA, (Y + 0.5) * RUTA); }
bool MotVest(const FBryggebilde::FBaat& B) { return FMath::Cos(B.Vei * GRAD) < 0.0; }
// hele piksler, ellers flimrer kantene når båten vugger
double Vugg(const FBryggebilde::FBaat& B) { return FMath::RoundToDouble(FMath::Sin(B.Tid * 1.7 + B.Sted.X * 0.05) * 1.2); }
int32 Tak(const FBryggebilde::FBaat& B) { return B.bRor && B.Fart > 0.0 ? FMath::FloorToInt(B.Tid * 4.0) & 3 : 1; }
int32 Seil(const FBryggebilde::FBaat& B) { return B.Fart > 0.0 ? 1 + (FMath::FloorToInt(B.Tid * 1.6) & 1) : 0; }
}
using namespace bryggebilde;

void FBryggebilde::Dekk(UPensel& P, int32 X, int32 Y, bool bStaaende, bool bVinter, const FStil& Stil) { P.Figur(bStaaende ? STAAENDE[X & 3] : LIGGENDE[Y & 3], bVinter, Midt(X, Y), Stil); }

void FBryggebilde::Kant(UPensel& P, int32 X, int32 Y, int32 Maske, bool bStaaende, bool bVinter, const FStil& Stil)
{
	const FVector2D M = Midt(X, Y);
	if (!(Maske & 1)) P.Figur(TEXT("brygge_nord"), bVinter, M, Stil);
	if (!(Maske & 8)) P.Figur(TEXT("brygge_vest"), bVinter, M, Stil);
	if (!(Maske & 2)) P.Figur(TEXT("brygge_ost"), bVinter, M, Stil);
	if (!(Maske & 4)) P.Figur(bStaaende ? TEXT("brygge_sor") : TEXT("brygge_sor_l"), bVinter, M, Stil);
}

void FBryggebilde::Kjolvann(UPensel& P, const FBaat& B, bool bStor)
{
	const double L = bStor ? 66.0 : 38.0; const FVector2D S = B.Sted;
	if (B.Fart <= 0.0) { const double T = FMath::Fmod(B.Tid * 0.35 + S.X * 0.01, 1.0); for (int32 I = -1; I < 2; I += 2) P.Flate(S + FVector2D(I * (L * 0.7 + T * 12.0) - 7.0, 3.0 + T * 4.0), FVector2D(14.0, 1.0), FLinearColor(0.75f, 0.93f, 1.0f, static_cast<float>(0.4 * (1.0 - T)))); return; }
	const FVector2D F(FMath::Cos(B.Vei * GRAD), FMath::Sin(B.Vei * GRAD)); const double Bak = Oppover(B) && !bStor ? 16.0 : L * 0.9;
	// to striper som sprer seg bakover og blir borte
	for (int32 I = 0; I < 9; ++I) { const double T = FMath::Fmod(I / 9.0 + B.Tid * 0.5, 1.0), A = 0.55 * (1.0 - T) * FMath::Min(1.0, B.Fart); for (int32 D = -1; D < 2; D += 2) { const FVector2D Q = S - F * (Bak + T * L * 1.5) + FVector2D(-F.Y, F.X * 0.55) * (D * (5.0 + T * 13.0)); const double Br = 9.0 - T * 5.0; P.Flate(FVector2D(FMath::RoundToDouble(Q.X - Br * 0.5), FMath::RoundToDouble(Q.Y)), FVector2D(Br, 1.0), FLinearColor(0.82f, 0.96f, 1.0f, static_cast<float>(A))); } }
}

void FBryggebilde::RobaatBak(UPensel& P, const FBaat& B, const FStil& Stil)
{
	const int32 F = static_cast<int32>(B.Farge); FStil S = Stil; S.bSpeil = !Oppover(B) && MotVest(B); P.Figur(Oppover(B) ? OPPBAK[F] : ROBAK[F], B.Sted + FVector2D(0.0, Vugg(B)), S);
}

void FBryggebilde::RobaatFrem(UPensel& P, const FBaat& B, const FStil& Stil)
{
	const int32 F = static_cast<int32>(B.Farge); const bool bOpp = Oppover(B); FStil S = Stil; S.bSpeil = !bOpp && MotVest(B); const FVector2D V = B.Sted + FVector2D(0.0, Vugg(B)); P.Figur(bOpp ? OPPFREM[F] : ROFREM[F], V, S);
	if (B.bRor) P.Figur(bOpp ? AARENE_OPP[Tak(B)] : AARENE[Tak(B)], V + (bOpp ? FVector2D(0.0, -31.0) : FVector2D(S.bSpeil ? -9.0 : 9.0, -12.0)), S);
}

void FBryggebilde::HandelBak(UPensel& P, const FBaat& B, const FStil& Stil) { FStil S = Stil; S.bSpeil = MotVest(B); P.Figur(STORBAK[Seil(B)], B.Sted + FVector2D(0.0, Vugg(B)), S); }
void FBryggebilde::HandelFrem(UPensel& P, const FBaat& B, const FStil& Stil) { FStil S = Stil; S.bSpeil = MotVest(B); P.Figur(STORFREM[Seil(B)], B.Sted + FVector2D(0.0, Vugg(B)), S); }

FVector2D FBryggebilde::Plass(const FBaat& B, bool bStor, int32 Nr)
{
	const double V = Vugg(B), W = MotVest(B) ? -1.0 : 1.0;
	if (bStor) { static const double X[] = {-30.0, 18.0, -46.0, 38.0}; return B.Sted + FVector2D(X[Nr & 3] * W, -20.0 + V); }
	if (Oppover(B)) { static const double Y[] = {-20.0, -44.0, -8.0}; return B.Sted + FVector2D(0.0, Y[FMath::Clamp(Nr, 0, 2)] + V); }
	static const double X[] = {2.0, 24.0, -22.0}; return B.Sted + FVector2D(X[FMath::Clamp(Nr, 0, 2)] * W, -4.0 + V);
}

void FBryggebilde::Tau(UPensel& P, FVector2D Fra, FVector2D Til, const FLinearColor& Tone)
{
	const int32 N = FMath::Clamp(FMath::CeilToInt(FVector2D::Distance(Fra, Til) / 2.0), 2, 64); const double Heng = FMath::Min(10.0, N * 0.5);
	for (int32 I = 0; I <= N; ++I) { const double T = static_cast<double>(I) / N; const FVector2D Q = Fra + (Til - Fra) * T + FVector2D(0.0, 4.0 * T * (1.0 - T) * Heng); P.Flate(FVector2D(FMath::RoundToDouble(Q.X), FMath::RoundToDouble(Q.Y)), FVector2D(2.0, 2.0), FLinearColor(0.62f, 0.45f, 0.26f, 1.0f) * Tone); }
}

void FBryggebilde::Bygges(UPensel& P, FVector2D Fot, double Ferdig, bool bVinter, const FStil& Stil) { P.Figur(Ferdig < 0.34 ? TEXT("baatbygg0") : Ferdig < 0.7 ? TEXT("baatbygg1") : TEXT("baatbygg2"), bVinter, Fot, Stil); }
