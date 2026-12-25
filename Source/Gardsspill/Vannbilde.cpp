#include "Vannbilde.h"

#include "Async/ParallelFor.h"

namespace
{
double Rutetall(int32 X, int32 Y, uint32 Fro) { uint32 H = static_cast<uint32>(X) * 374761393u + static_cast<uint32>(Y) * 668265263u + Fro * 2246822519u; H = (H ^ (H >> 13)) * 1274126177u; return ((H ^ (H >> 16)) & 0xffffff) / 16777216.0; }
// piksler i sekundet for det grove og det fine mønsteret. Det fine går dobbelt så fort, så det ser ut som om vannet er dypt
constexpr double GROV[FVannbilde::ANTALL] = {1.6, 9.0, 17.0, 2.0}, FIN[FVannbilde::ANTALL] = {3.0, 18.0, 34.0, 4.0};
}

FVannbilde::FVannbilde()
{
	// jevn støy som gjentas, dratt ut langs hver retning. Til slutt byttes hver verdi med plassen sin i rekken, så like mye er lyst i alle retninger
	const auto Lag = [](int32 D, int32 Celle, int32 Lengde, uint32 Fro, TArray<uint8>& Ut)
	{
		TArray<float> A, B; A.SetNum(N * N); B.SetNum(N * N); const int32 C = N / Celle;
		for (int32 Y = 0; Y < N; ++Y) for (int32 X = 0; X < N; ++X)
		{
			const int32 I = X / Celle, J = Y / Celle; double U = static_cast<double>(X % Celle) / Celle, V = static_cast<double>(Y % Celle) / Celle; U = U * U * (3 - 2 * U); V = V * V * (3 - 2 * V);
			const auto R = [&](int32 P, int32 Q) { return Rutetall((I + P) % C, (J + Q) % C, Fro); }; A[Y * N + X] = static_cast<float>((R(0, 0) * (1 - U) + R(1, 0) * U) * (1 - V) + (R(0, 1) * (1 - U) + R(1, 1) * U) * V);
		}
		const double W = D * UE_DOUBLE_PI / (RETNINGER / 2), Dx = FMath::Cos(W), Dy = FMath::Sin(W);
		for (int32 Y = 0; Y < N; ++Y) for (int32 X = 0; X < N; ++X) { float S = 0.0f; for (int32 K = -Lengde; K <= Lengde; ++K) S += A[((FMath::RoundToInt32(Y + Dy * K) & (N - 1)) * N) + (FMath::RoundToInt32(X + Dx * K) & (N - 1))]; B[Y * N + X] = S; }
		TArray<int32> Rekke; Rekke.SetNum(N * N); for (int32 I = 0; I < N * N; ++I) Rekke[I] = I;
		Rekke.Sort([&B](int32 P, int32 Q) { return B[P] != B[Q] ? B[P] < B[Q] : P < Q; }); Ut.SetNum(N * N); for (int32 I = 0; I < N * N; ++I) Ut[Rekke[I]] = static_cast<uint8>(I * 256 / (N * N));
	};
	for (int32 D = 0; D < RETNINGER / 2; ++D) { Lag(D, 8, 9, 501, Grov[D]); Lag(D, 2, 5, 502, Fin[D]); }

	// sju trinn med rutemønster mellom trinnene, de samme fargene som fossen
	static const double Rute[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5}; static const FColor Hoved[2][4] = {{FColor(0x14, 0x34, 0x68), FColor(0x1f, 0x55, 0x8f), FColor(0x2f, 0x88, 0xba), FColor(0xa4, 0xe2, 0xee)}, {FColor(0x10, 0x2a, 0x5c), FColor(0x1c, 0x48, 0x82), FColor(0x3a, 0x84, 0xb4), FColor(0xc4, 0xe8, 0xf4)}};
	for (int32 V = 0; V < 2; ++V) for (int32 L = 0; L < 256; ++L) for (int32 I = 0; I < 16; ++I)
	{
		const double T = FMath::Clamp(FMath::RoundToInt32(L / 255.0 * 6.0 + (Rute[I] / 16.0 - 0.47) * 0.55), 0, 6) / 6.0 * 3.0; const int32 K = FMath::Min(2, static_cast<int32>(T)); const double U = T - K; const FColor A = Hoved[V][K], B = Hoved[V][K + 1];
		Trapp[V][L][I] = FColor(static_cast<uint8>(A.R + (B.R - A.R) * U), static_cast<uint8>(A.G + (B.G - A.G) * U), static_cast<uint8>(A.B + (B.B - A.B) * U));
	}
}

void FVannbilde::Tegn(const TArray<FVannpiksel>& Vann, int32 Hx, int32 Hy, double Tid, bool bVinter, FColor* Ut) const
{
	FMemory::Memzero(Ut, SIDE * SIDE * sizeof(FColor));
	// hvor langt hvert mønster har kommet, i hele piksler
	FIntPoint G[ANTALL][RETNINGER], F[ANTALL][RETNINGER]; for (int32 S = 0; S < ANTALL; ++S) for (int32 D = 0; D < RETNINGER; ++D)
	{
		const double W = D * 2.0 * UE_DOUBLE_PI / RETNINGER, Dx = FMath::Cos(W), Dy = FMath::Sin(W); const auto Om = [](double V) { return FMath::RoundToInt32(V - FMath::FloorToDouble(V / N) * N); };
		G[S][D] = FIntPoint(Om(Hx - Dx * GROV[S] * Tid), Om(Hy - Dy * GROV[S] * Tid)); F[S][D] = FIntPoint(Om(Hx - Dx * FIN[S] * Tid), Om(Hy - Dy * FIN[S] * Tid));
	}
	const int32 Dra = static_cast<int32>(FMath::Fmod(Tid * 7.0, 256.0)); // bølgene i havet, 16-deler av en rute
	constexpr int32 DEL = 8192; ParallelFor(FMath::DivideAndRoundUp(Vann.Num(), DEL), [&](int32 Nr) { for (int32 I = Nr * DEL; I < FMath::Min(Vann.Num(), (Nr + 1) * DEL); ++I)
	{
		const FVannpiksel& P = Vann[I]; const int32 X = P.Plass & 255, Y = P.Plass >> 8, D = P.Retning, E = (D + 1) & 15, W = P.Blanding; constexpr int32 M = N - 1;
		const auto Hent = [&](const TArray<uint8>* T, const FIntPoint(&O)[RETNINGER]) { const int32 A = T[D & 7][((Y + O[D].Y) & M) * N + ((X + O[D].X) & M)]; return W == 0 ? A : A + ((T[E & 7][((Y + O[E].Y) & M) * N + ((X + O[E].X) & M)] - A) * W >> 8); };
		const int32 A = Hent(Grov, G[P.Slag]), B = Hent(Fin, F[P.Slag]); int32 L = P.Lys;
		if (P.Slag == Stille) { L += (A - 128) * 34 / 256; if (B > 236) L += 46; }
		else if (P.Slag == Hav)
		{
			L += (A - 128) * 44 / 256; if (B > 244) L += 50;
			// lange bølger som går mot land, og blir hvite før de når fram
			const int32 K = (P.Bolge + Dra + A / 16) & 31; if (P.Bolge < 40 && K < 6 && B > 40 + P.Bolge * 4) L += (K < 2 ? 40 : 18) + (40 - P.Bolge) * 2;
		}
		else { const bool bStryk = P.Slag == Stryk; L += (A - 128) * (bStryk ? 84 : 66) / 256; if (B > 188) L += 30; if (B > (bStryk ? 222 : 238) && A > (bStryk ? 90 : 120)) L = 232; }
		if (P.Klart > 80 && B > 214) L = 225; // vannet bruser over grusen
		if (P.Kant < 4 + (A >> 5) + (P.Slag == Stryk ? 3 : 0)) L = 225; else if (P.Kant < 12) L = FMath::Max(L, 150); // skummet langs bredden puster med strømmen
		Ut[P.Plass] = Trapp[bVinter][FMath::Clamp(L, 0, 255)][((Y + Hy) & 3) * 4 + ((X + Hx) & 3)]; Ut[P.Plass].A = P.Klart == 0 ? 255 : L >= 200 ? 235 : 255 - P.Klart * 185 / 255;
	} });
}
