#include "Plassbilde.h"

namespace plassbilde
{
using FTing = FPlassbilde::FTing;
const FTing LEIR[] = {{TEXT("plass_telt"), -4.2, -2.2, 3, 2, 0.0}, {TEXT("plass_telt_bla"), 4.0, -2.4, 3, 2, 0.0}, {TEXT("plass_gryte"), 3.8, 0.0, 1, 1, 6.0}, {TEXT("plass_ved"), -5.0, 0.6, 2, 1, 0.0}, {TEXT("plass_stokk"), -2.6, 1.7, 2, 1, 0.0}, {TEXT("plass_stokk"), 2.9, 1.6, 2, 1, 0.0}};
const FTing LANDSBY[] = {{TEXT("plass_stolpe"), 0.0, -2.4, 1, 1, 0.0}, {TEXT("bronn"), -5.0, -1.4, 2, 1, 0.0}, {TEXT("plass_kjerre"), 5.0, -1.3, 2, 1, 0.0}, {TEXT("plass_fakkel"), -3.4, -1.0, 1, 1, 40.0}, {TEXT("plass_fakkel"), 3.4, -1.0, 1, 1, 40.0}, {TEXT("benk"), -3.0, 1.9, 2, 1, 0.0}, {TEXT("benk"), 3.0, 1.9, 2, 1, 0.0}, {TEXT("plass_krakk"), -1.4, 2.7, 1, 1, 0.0}, {TEXT("plass_krakk"), 1.4, 2.7, 1, 1, 0.0}};
const FTing BY[] = {{TEXT("plass_tavle"), -2.0, -2.8, 2, 1, 0.0}, {TEXT("plass_lykt"), 2.4, -2.6, 1, 1, 50.0}, {TEXT("plass_bod"), 4.6, -1.8, 3, 1, 0.0}, {TEXT("bronn"), -5.0, -0.8, 2, 1, 0.0}, {TEXT("plass_lykt"), -3.6, 1.7, 1, 1, 50.0}, {TEXT("plass_bod_bla"), 5.0, 1.8, 3, 1, 0.0}, {TEXT("plass_raadsbord"), 0.0, 4.0, 4, 1, 0.0}, {TEXT("plass_krakk"), -2.4, 4.0, 1, 1, 0.0}, {TEXT("plass_krakk"), 2.4, 4.0, 1, 1, 0.0}};
const FTing STORBY[] = {{TEXT("plass_banner"), -2.0, -2.6, 1, 1, 0.0}, {TEXT("plass_banner"), 2.0, -2.6, 1, 1, 0.0}, {TEXT("plass_klokke"), -4.8, -2.0, 2, 1, 0.0}, {TEXT("plass_fontene"), 5.2, 0.6, 4, 2, 0.0}, {TEXT("plass_tavle"), -5.6, 1.0, 2, 1, 0.0}, {TEXT("plass_lykt"), -4.6, 2.6, 1, 1, 50.0}, {TEXT("plass_lykt"), 4.4, 3.0, 1, 1, 50.0}, {TEXT("benk"), -2.6, 3.4, 2, 1, 0.0}, {TEXT("benk"), 2.2, 3.6, 2, 1, 0.0}};
template <int32 N> TArrayView<const FTing> Vis(const FTing (&T)[N]) { return TArrayView<const FTing>(T, N); }
const TCHAR* const BUNNEN[] = {TEXT("plass_bunn0"), TEXT("plass_bunn1"), TEXT("plass_bunn2"), TEXT("plass_bunn3")};
const TCHAR* const SMAA[] = {TEXT("ild_s0"), TEXT("ild_s1"), TEXT("ild_s2")};
}
using namespace plassbilde;

void FPlassbilde::Bunn(UPensel& P, FVector2D Baal, int32 Trinn, bool bVinter, TFunctionRef<FLinearColor(double, double)> Lys) { P.Paabakken(BUNNEN[FMath::Clamp(Trinn, 0, TRINN - 1)], bVinter, Baal, Lys); }

bool FPlassbilde::Dekker(FVector2D Baal, FVector2D Sted, int32 Trinn)
{
	static const FVector2D S[] = {FVector2D(66, 44), FVector2D(102, 74), FVector2D(140, 102), FVector2D(166, 124)}; const FVector2D& Q = S[FMath::Clamp(Trinn, 0, TRINN - 1)]; const double X = (Sted.X - Baal.X) / Q.X, Y = (Sted.Y - 4.0 - Baal.Y) / Q.Y; return X * X + Y * Y < 1.0;
}

TArrayView<const FTing> FPlassbilde::Tingene(int32 Trinn) { return Trinn <= 0 ? Vis(LEIR) : Trinn == 1 ? Vis(LANDSBY) : Trinn == 2 ? Vis(BY) : Vis(STORBY); }

void FPlassbilde::Ting(UPensel& P, const FTing& T, FVector2D Baal, bool bVinter, double Natt, double Tid, const FStil& Stil)
{
	const FVector2D F = Fot(T, Baal); P.Figur(T.Navn, bVinter, F, Stil); if (T.Flamme <= 0.0) return;
	const double B = Tid * 7.0 + F.X * 0.13; const FVector2D I = F - FVector2D(0.0, T.Flamme); const bool bLykt = T.Flamme > 45.0; // i lykta er det et stearinlys
	FStil G; G.Skala = FVector2D(1.0, 0.8) * (bLykt ? 0.7 : 1.0) * (1.0 + 0.04 * FMath::Sin(Tid * 5.0 + F.X)); G.Tone = FLinearColor(1.0f, 0.42f, 0.1f, static_cast<float>(0.08 + 0.3 * Natt)); P.Figur(TEXT("glod"), I, G);
	FStil K; K.Skala = bLykt ? FVector2D(0.3, 0.32) : FVector2D(0.75, 0.7); P.Figur(SMAA[(FMath::FloorToInt(B) % 3 + 3) % 3], I + FVector2D(0.0, bLykt ? 3.0 : 2.0), K);
}

void FPlassbilde::TegnIldfat(UPensel& P, FVector2D Baal, bool bVinter, const FStil& Stil) { P.Figur(TEXT("plass_ildfat"), bVinter, Baal + FVector2D(0.0, 17.0), Stil); }
