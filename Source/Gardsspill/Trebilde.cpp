// Hvordan et tre ser ut i hvert biom
#include "Tegnehjelp.h"
#include "Aakertegn.h"
#include "Natur.h"
#include "Husbilde.h"

using namespace gard;
using namespace tegning;

namespace
{
// Hvilke trær, steiner og småting som hører til hvert biom. Bildene kommer fra skog.js og biomtraer.js
enum class EForm : uint8 { Gran, Lauv, Hel }; // fire lag oppå hverandre, sju klaser på en stamme, eller ett helt bilde
struct FSort { const TCHAR* Navn; EForm Form; const TCHAR* Stamme; double Andel; FVector2D Maal = FVector2D(1, 1); double Skygge = 1.0; }; // Maal: bredde og høyde mot et vanlig tre. Skygge: et tre uten løv kaster nesten ingen
struct FDeler { FFigur Del[2][4], Stamme[2]; };
const TCHAR *const ST = TEXT("stamme"), *const BJ = TEXT("bjork");
const FSort GRAN{TEXT("gran"), EForm::Gran, ST, 0.0};
constexpr Biom PALMELAND = static_cast<Biom>(ALLE_BIOMER); // ørken ved vannet. Bare trærne er annerledes der
const TArray<FSort>& Sorter(Biom B)
{
	const auto Med = [](FSort S, double A) { S.Andel = A; return S; }; const FSort Eik{TEXT("eik"), EForm::Lauv, ST, 0.0}, Gulltre{TEXT("gull"), EForm::Lauv, BJ, 0.0}, Lilla{TEXT("lilla"), EForm::Lauv, ST, 0.0};
	static const TArray<FSort> Alle[ALLE_BIOMER + 1] = {
		{Med(GRAN, 0.36), Med(Eik, 0.52), Med(Gulltre, 0.085), Med(Lilla, 0.035)},
		{Med(Gulltre, 0.8), Med(Eik, 0.2)},
		{Med(GRAN, 1.0)},
		{Med(Lilla, 0.8), Med(GRAN, 0.2)},
		{{TEXT("bok"), EForm::Lauv, ST, 0.45}, {TEXT("lonn"), EForm::Lauv, ST, 0.2}, {TEXT("lind"), EForm::Lauv, BJ, 0.2}, Med(Eik, 0.15)},
		{{TEXT("furu0"), EForm::Hel, nullptr, 0.5, FVector2D(1.3, 1.0)}, {TEXT("furu1"), EForm::Hel, nullptr, 0.5, FVector2D(1.3, 1.0)}},
		{{TEXT("snogran"), EForm::Gran, ST, 0.6}, {TEXT("fjellbjork0"), EForm::Hel, nullptr, 0.2, FVector2D(1.0, 0.75)}, {TEXT("fjellbjork1"), EForm::Hel, nullptr, 0.2, FVector2D(1.0, 0.75)}},
		{{TEXT("rosa"), EForm::Lauv, ST, 0.6}, {TEXT("kirse"), EForm::Lauv, BJ, 0.25}, Med(Gulltre, 0.15)},
		{{TEXT("kaktus0"), EForm::Hel, nullptr, 0.5, FVector2D(0.7, 0.6)}, {TEXT("kaktus1"), EForm::Hel, nullptr, 0.5, FVector2D(0.7, 0.6)}},
		{{TEXT("dodtre0"), EForm::Hel, nullptr, 0.25, FVector2D(1.0, 0.75)}, {TEXT("dodtre1"), EForm::Hel, nullptr, 0.21, FVector2D(1.0, 0.75)}, {TEXT("dodtre2"), EForm::Hel, nullptr, 0.14, FVector2D(1.0, 0.75)}, {TEXT("dodtre3"), EForm::Hel, nullptr, 0.2, FVector2D(1.0, 0.75)}, {TEXT("dodtre4"), EForm::Hel, nullptr, 0.2, FVector2D(1.0, 0.75)}},
		{{TEXT("kjempetre0"), EForm::Hel, nullptr, 0.09, FVector2D(2.2, 1.8)}, {TEXT("kjempetre1"), EForm::Hel, nullptr, 0.09, FVector2D(2.2, 1.8)}, Med(GRAN, 0.32), Med(Eik, 0.3), {TEXT("storsopp0"), EForm::Hel, nullptr, 0.1, FVector2D(1.0, 0.7)}, {TEXT("storsopp1"), EForm::Hel, nullptr, 0.1, FVector2D(0.8, 0.5)}},
		{{TEXT("saguaro0"), EForm::Hel, nullptr, 0.35, FVector2D(0.8, 1.0)}, {TEXT("saguaro1"), EForm::Hel, nullptr, 0.35, FVector2D(0.8, 1.0)}, {TEXT("saguaro2"), EForm::Hel, nullptr, 0.3, FVector2D(0.7, 0.8)}},
		{{TEXT("jungel0"), EForm::Hel, nullptr, 0.23, FVector2D(1.7, 1.9)}, {TEXT("jungel1"), EForm::Hel, nullptr, 0.2, FVector2D(1.7, 1.9)}, {TEXT("jungel2"), EForm::Hel, nullptr, 0.12, FVector2D(1.7, 1.9)}, {TEXT("jungel3"), EForm::Hel, nullptr, 0.14, FVector2D(1.7, 1.5)}, {TEXT("bregnetre0"), EForm::Hel, nullptr, 0.09, FVector2D(0.9, 0.9)}, {TEXT("bregnetre1"), EForm::Hel, nullptr, 0.08, FVector2D(0.9, 0.7)}, {TEXT("banan0"), EForm::Hel, nullptr, 0.06, FVector2D(0.9, 0.9)}, {TEXT("banan1"), EForm::Hel, nullptr, 0.08, FVector2D(0.9, 0.9)}},
		{{TEXT("bleiktre0"), EForm::Hel, nullptr, 0.24, FVector2D(0.9, 0.75), 0.45}, {TEXT("bleiktre1"), EForm::Hel, nullptr, 0.2, FVector2D(0.9, 0.75), 0.45}, {TEXT("bleiktre2"), EForm::Hel, nullptr, 0.14, FVector2D(0.9, 0.75), 0.45}, {TEXT("bleiktre3"), EForm::Hel, nullptr, 0.22, FVector2D(0.9, 0.75), 0.45}, {TEXT("bleiktre4"), EForm::Hel, nullptr, 0.2, FVector2D(0.9, 0.75), 0.45}},
		{{TEXT("salttre0"), EForm::Hel, nullptr, 0.24, FVector2D(0.9, 0.75), 0.45}, {TEXT("salttre1"), EForm::Hel, nullptr, 0.2, FVector2D(0.9, 0.75), 0.45}, {TEXT("salttre2"), EForm::Hel, nullptr, 0.14, FVector2D(0.9, 0.75), 0.45}, {TEXT("salttre3"), EForm::Hel, nullptr, 0.22, FVector2D(0.9, 0.75), 0.45}, {TEXT("salttre4"), EForm::Hel, nullptr, 0.2, FVector2D(0.9, 0.75), 0.45}},
		{{TEXT("palme0"), EForm::Hel, nullptr, 0.35, FVector2D(1.0, 1.2)}, {TEXT("palme1"), EForm::Hel, nullptr, 0.35, FVector2D(1.0, 1.2)}, {TEXT("palme2"), EForm::Hel, nullptr, 0.3, FVector2D(0.8, 0.9)}}};
	return Alle[FMath::Clamp(static_cast<int32>(B), 0, ALLE_BIOMER)];
}
const FSort& Sorten(Biom B, int32 Fro) { const TArray<FSort>& S = Sorter(B); double A = Slump(Fro, 1); for (const FSort& Q : S) { if (A < Q.Andel) return Q; A -= Q.Andel; } return S.Last(); }
const FDeler& Delene(const UPensel* P, const FSort& S)
{
	static TMap<const void*, TUniquePtr<FDeler>> Lest; if (const TUniquePtr<FDeler>* D = Lest.Find(S.Navn)) return **D;
	TUniquePtr<FDeler> D = MakeUnique<FDeler>(); for (int32 V = 0; V < 2; ++V) { const int32 N = S.Form == EForm::Gran ? 4 : S.Form == EForm::Lauv ? 3 : 1; for (int32 I = 0; I < N; ++I) D->Del[V][I] = P->Finn(N == 1 ? FString(S.Navn) : FString::Printf(TEXT("%s%d"), S.Navn, I), V > 0); if (S.Stamme) D->Stamme[V] = P->Finn(S.Stamme, V > 0); }
	return *Lest.Add(S.Navn, MoveTemp(D));
}
}

FVector2D ASkog::Tremaal(Biom B, int32 Fro) { return Sorten(B, Fro).Maal; }

FVector2D ASkog::Trefot(const Ting& T) { const int32 Fro = T.x * 131 + T.y * 17; return FVector2D((T.x + 0.5) * R + (Slump(Fro, 5) - 0.5) * 12.0, (T.y + 0.85) * R + (Slump(Fro, 6) - 0.5) * 8.0); }

Biom ASkog::Planteart(int32 X, int32 Y) const
{
	// hver plante ser etter i en rute i nærheten, oftest like ved, så artene går over i hverandre
	const double A = Slump(X + 301, Y + 17) + Slump(X + 53, Y + 409) - 1.0, B = Slump(X + 211, Y + 131) + Slump(X + 19, Y + 503) - 1.0;
	const Biom Svar = static_cast<Biom>(Landet(X + FMath::RoundToInt32(A * 5.0), Y + FMath::RoundToInt32(B * 5.0)) & FLand::BIOM); return Svar == Biom::Orken && Oase(X, Y) ? PALMELAND : Svar;
}
bool ASkog::Oase(int32 X, int32 Y) const { for (int32 J = -gard::OASE; J <= gard::OASE; ++J) for (int32 I = -gard::OASE; I <= gard::OASE; ++I) if (Landet(X + I, Y + J) & (FLand::VANN | FLand::VAD)) return true; return false; } // se OASE i Kart.h

void ASkog::TegnTre(FVector2D Fot, int32 Fro, Biom Biomet, double Rist, double Vinkel, float Dekning, bool bSkygge)
{
	const FSort& Sort = Sorten(Biomet, Fro); const FDeler& Kr = Delene(P, Sort); const double B = Slump(Fro, 2), S = 1.0 + (Sort.Maal.Y > 1.5 ? 0.1 : 0.3) * Slump(Fro, 3), Vind = FMath::Sin(Tid * 0.9 + Fot.X * 0.012 + Fot.Y * 0.006) * 2.4 + FMath::Sin(Tid * 2.3 + Fot.X * 0.03) * 0.9; const FLinearColor L = Klar(Lys(Fot.X, Fot.Y), Dekning);
	const bool bV = Sno > 0.15 + 0.7 * Slump(Fro, 9); // trærne får snø litt etter hvert
	FStil Q; if (bSkygge) { Q.Skala = FVector2D(1.5 * S, 1.3 * S) * Sort.Maal.X * (0.4 + 0.6 * Sort.Skygge); Q.Tone = FLinearColor(1, 1, 1, 0.42f * static_cast<float>(Sort.Skygge) * Dekning); P->Figur(TEXT("skygge"), Fot + FVector2D(8, 0), Q); }
	double Si, Co; FMath::SinCos(&Si, &Co, FMath::DegreesToRadians(Vinkel));
	// hvert lag svaier for seg: jo høyere opp, desto mer, og litt i utakt
	const auto Lag = [&](const FFigur& Fi, double X, double Y, float Lyshet, double Str, double Fase)
	{
		const double Hoyde = -Y / 80.0; X = X * S + (Vind + Rist) * Hoyde + FMath::Sin(Tid * 1.7 + Fase + Fro) * 0.9; Y = Y * S + FMath::Cos(Tid * 1.3 + Fase + Fro) * 0.7;
		FStil K; K.Skala = FVector2D(Str * S, Str * S); K.Vinkel = Vinkel; K.Svai = (Vind + Rist) * 0.35; K.Tone = FLinearColor(L.R * Lyshet, L.G * Lyshet, L.B * Lyshet, Dekning); K.bSpeil = Slump(Fro, static_cast<int32>(Fase * 7)) > 0.5; P->Figur(Fi, Fot + FVector2D(X * Co - Y * Si, X * Si + Y * Co), K);
	};
	const auto Stamme = [&](const FFigur& Fi, double H) { FStil K; K.Skala = FVector2D(S, S * H); K.Vinkel = Vinkel; K.Svai = (Vind + Rist) * 0.6; K.Tone = L; K.bSpeil = B > 0.5; P->Figur(Fi, Fot, K); };
	if (Sort.Form == EForm::Hel) { FStil K; K.Skala = FVector2D(S, S); K.Vinkel = Vinkel; K.Svai = (Vind + Rist) * 0.8; K.Tone = L; K.bSpeil = B > 0.5; P->Figur(Kr.Del[bV][0], Fot, K); return; }
	if (Sort.Form == EForm::Gran)
	{
		Stamme(Kr.Stamme[bV], 0.7); const double Y[] = {-46, -62, -78, -93}; for (int32 I = 0; I < 4; ++I) Lag(Kr.Del[bV][I], 0, Y[I] - 6, 0.74f + I * 0.1f, 1.08, I * 0.8);
		return;
	}
	const FFigur* N = Kr.Del[bV]; Stamme(Kr.Stamme[bV], 0.95);
	const auto K = [&](int32 I) -> const FFigur& { return N[I]; };
	Lag(K(1), -21, -56, 0.66f, 1.0, 1); Lag(K(1), 21, -58, 0.62f, 1.0, 2); Lag(K(0), 0, -80, 0.78f, 1.0, 3); Lag(K(2), -15, -50, 0.86f, 1.0, 4); Lag(K(2), 17, -52, 0.82f, 1.0, 5); Lag(K(0), -2, -66, 0.94f, 1.02, 6); Lag(K(2), -7, -88, 1.0f, 0.96, 7);
}
