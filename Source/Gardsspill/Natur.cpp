#include "Natur.h"
#include "Tegnehjelp.h"

using namespace gard; using namespace tegning;

namespace natur
{
enum EBilde : int32 { AND, AND_1 = AND + 2, AND_B = AND + 4, UNGE = AND + 6, LILJE = UNGE + 2, ELVESTEIN = LILJE + 3, HOPP = ELVESTEIN + 3, PLASK = HOPP + 3, FROSK = PLASK + 3, OYE = FROSK + 2, SOMMERFUGL = OYE + 2, REV = SOMMERFUGL + 2, PINN = REV + 5, FUGL = PINN + 3, DEKKE = FUGL + 12, DUNGE = DEKKE + 2, SNOMANN = DUNGE + 2, SPOR = SNOMANN + 3, NORDLYS, SKUDD = NORDLYS + 2 , STRYK = SKUDD + 1};
const TCHAR* const Navn[] = {TEXT("and_brun"), TEXT("and_gronn"), TEXT("and_brun_1"), TEXT("and_gronn_1"), TEXT("and_brun_b"), TEXT("and_gronn_b"), TEXT("andunge"), TEXT("andunge_1"), TEXT("vannlilje0"), TEXT("vannlilje1"), TEXT("vannlilje2"), TEXT("elvestein0"), TEXT("elvestein1"), TEXT("elvestein2"),
	TEXT("fisk_hopp0"), TEXT("fisk_hopp1"), TEXT("fisk_hopp2"), TEXT("plask0"), TEXT("plask1"), TEXT("plask2"), TEXT("frosk"), TEXT("frosk_1"), TEXT("oyestikker0"), TEXT("oyestikker1"), TEXT("sommerfugl0"), TEXT("sommerfugl1"), TEXT("rev"), TEXT("rev_1"), TEXT("rev_2"), TEXT("rev_s"), TEXT("rev_n"), TEXT("pinnsvin"), TEXT("pinnsvin_1"), TEXT("pinnsvin_l"),
	TEXT("fugl_spurv"), TEXT("fugl_spurv_b"), TEXT("fugl_spurv_f0"), TEXT("fugl_spurv_f1"), TEXT("fugl_meis"), TEXT("fugl_meis_b"), TEXT("fugl_meis_f0"), TEXT("fugl_meis_f1"), TEXT("fugl_dompap"), TEXT("fugl_dompap_b"), TEXT("fugl_dompap_f0"), TEXT("fugl_dompap_f1"),
	TEXT("lovdekke0"), TEXT("lovdekke1"), TEXT("lovdunge0"), TEXT("lovdunge1"), TEXT("snomann0"), TEXT("snomann1"), TEXT("snomann2"), TEXT("fotspor"), TEXT("nordlys0"), TEXT("nordlys1"), TEXT("stjerneskudd"), TEXT("strykskum0"), TEXT("strykskum1"), TEXT("strykskum2"), TEXT("strykskum3")};
static_assert(UE_ARRAY_COUNT(Navn) == STRYK + 4);
constexpr double RUTE = 32.0, STR = 0.7; // dyrene er tegnet i samme mål som folk
double Opp(double V, double Fra, double Til) { return FMath::Clamp((V - Fra) / (Til - Fra), 0.0, 1.0); }
int32 K8(int32 K, int32 Slag) { return (K * 8 + Slag) | 1 << 30; } // id til et dyr når det lager lyd: aldri 0, og aldri den samme som en person
double Glatt(double V) { V = FMath::Clamp(V, 0.0, 1.0); return V * V * (3.0 - 2.0 * V); }
// Hvor glad dyrene er i hvert biom, fra 0 til 1: skog, eng, fjell, myr, lauvskog, kyst, tundra, blomstereng, kløft, aske, kjempeskog, ørken, regnskog, kildeland og saltslette
constexpr double SOMMERFUGLER[] = {0.15, 0.5, 0.0, 0.2, 0.25, 0.1, 0.0, 0.9, 0.0, 0.0, 0.2, 0.05, 0.8, 0.1, 0.0}, SMAAFUGLER[] = {0.35, 0.45, 0.2, 0.25, 0.45, 0.3, 0.15, 0.45, 0.1, 0.0, 0.35, 0.1, 0.5, 0.2, 0.1}, REVER[] = {0.4, 0.3, 0.3, 0.1, 0.4, 0.0, 0.4, 0.2, 0.0, 0.0, 0.3, 0.1, 0.0, 0.2, 0.1}, PINNSVIN[] = {0.25, 0.2, 0.0, 0.0, 0.35, 0.0, 0.0, 0.3, 0.0, 0.0, 0.2, 0.0, 0.0, 0.0, 0.0}, FROSKER[] = {0.25, 0.25, 0.0, 0.7, 0.3, 0.0, 0.0, 0.3, 0.0, 0.0, 0.3, 0.0, 0.7, 0.0, 0.0}, LILJER[] = {0.3, 0.3, 0.0, 0.7, 0.35, 0.0, 0.0, 0.5, 0.0, 0.0, 0.4, 0.15, 0.6, 0.0, 0.0}, LOVET[] = {0.45, 0.15, 0.0, 0.0, 0.8, 0.0, 0.0, 0.4, 0.0, 0.0, 0.3, 0.0, 0.1, 0.0, 0.0};
static_assert(UE_ARRAY_COUNT(SOMMERFUGLER) == ALLE_BIOMER && UE_ARRAY_COUNT(SMAAFUGLER) == ALLE_BIOMER && UE_ARRAY_COUNT(REVER) == ALLE_BIOMER && UE_ARRAY_COUNT(PINNSVIN) == ALLE_BIOMER && UE_ARRAY_COUNT(FROSKER) == ALLE_BIOMER && UE_ARRAY_COUNT(LILJER) == ALLE_BIOMER && UE_ARRAY_COUNT(LOVET) == ALLE_BIOMER);
}

void FNatur::Steg(const UPensel& P, const FSyn& S)
{
	using namespace natur;
	Flatt.Reset(); Staar.Reset(); Luft.Reset(); Laater.Reset(); if (Bilder.IsEmpty()) for (const TCHAR* N : Navn) Bilder.Add(P.Finn(FString(N)));
	const double Tid = S.Tid, Dt = Tid - Forrige; Forrige = Tid; const bool bHopp = Dt < 0.0 || Dt > 5.0; if (bHopp) { Skremt.Reset(); Spor.Reset(); Sist.Reset(); Neste = 0; } if (Skremt.Num() > 300) Skremt.Reset();
	const double Bar = 1.0 - Opp(S.Sno, 0.2, 0.6), Dag = Opp(S.Klokke, 30, 160) * (1.0 - Opp(S.Klokke, 1200, 1380)), Natt = Opp(S.Klokke, 1420, 1500) * (1.0 - Opp(S.Klokke, 1700, 1780));
	const bool bHost = S.Aarstid == Aarstid::Host, bSommer = S.Aarstid == Aarstid::Sommer, bVarmt = bSommer || S.Aarstid == Aarstid::Vaar;
	const double LovMaal = bHost ? 1.0 : 0.0; Lov = Lov < 0.0 || bHopp ? LovMaal : Lov + FMath::Clamp(LovMaal - Lov, -FMath::Max(0.0, Dt) / 20.0, FMath::Max(0.0, Dt) / 60.0); // løvet faller litt etter litt

	const auto Vis = [&](TArray<FStykke>& Hvor, int32 Bilde, FVector2D Sted, double Dekning, bool bSpeil = false, double Str = STR, double Y = -1.0e9, FLinearColor Tone = FLinearColor::White, double Vinkel = 0.0)
	{
		if (Dekning < 0.02 || Flatt.Num() + Staar.Num() + Luft.Num() >= MEST) return; FStil K; K.Skala = FVector2D(Str, Str); K.bSpeil = bSpeil; K.Vinkel = Vinkel; K.Tone = Klar(Gang(S.Lys(Sted.X, Sted.Y), Tone), static_cast<float>(FMath::Min(1.0, Dekning))); Hvor.Add({Sted, Y < -1.0e8 ? Sted.Y : Y, &Bilder[Bilde], K});
	};
	const auto Er = [&](int32 X, int32 Y, uint8 Hva) { return (S.Land(X, Y) & Hva) != 0; }; const auto Vann = [&](int32 X, int32 Y) { return Er(X, Y, FLand::VANN) && !Er(X, Y, FLand::VAD); };
	const auto Biomet = [&](int32 X, int32 Y) { return FMath::Min<int32>(S.Land(X, Y) & FLand::BIOM, ALLE_BIOMER - 1); };
	const auto Rad = [&](int32 X, int32 Y, int32 N, bool bVann) { for (int32 I = 0; I < N; ++I) if (bVann ? !Vann(X + I, Y) : !S.Ledig(X + I, Y) || Er(X + I, Y, FLand::VANN)) return false; return S.Ser(X, Y) && S.Ser(X + N - 1, Y); };
	// Sekunder siden noen kom for nær, eller -1. Et skremt dyr kommer ikke tilbake før neste gang det er dets tur
	const auto Redd = [&](int32 Nokkel, FVector2D Sted, double Langt) { if (const double* T = Skremt.Find(Nokkel)) return Tid - *T; for (const FNoen& F : S.Folk) if (FVector2D::Distance(F.Sted, Sted) < Langt) { Skremt.Add(Nokkel, Tid); return 0.0; } return -1.0; };
	// Landet er delt i firkanter på N ruter, og hver av dem har sitt eget frø
	const auto Deler = [&](int32 N, auto Gjor) { const double M = N * RUTE; for (int32 Y = FMath::FloorToInt32((S.Midt.Y - S.Halv.Y - 90.0) / M); Y <= FMath::FloorToInt32((S.Midt.Y + S.Halv.Y + 90.0) / M); ++Y) for (int32 X = FMath::FloorToInt32((S.Midt.X - S.Halv.X - 90.0) / M); X <= FMath::FloorToInt32((S.Midt.X + S.Halv.X + 90.0) / M); ++X) Gjor(X * N, Y * N, X * 131 + Y * 977); };
	// Tiden er delt i stunder. Nr er hvilken stund det er, og svaret er hvor mange sekunder den har vart
	const auto Stund = [&](int32 Fro, int32 Hva, double Lengde, int32& Nr) { const double T = Tid + Slump(Fro, Hva) * Lengde; Nr = FMath::FloorToInt32(T / Lengde); return T - Nr * Lengde; };
	const auto Naa = [&](double T, double Ved) { return !bHopp && T >= Ved && T - Dt < Ved; }; // skjedde det i dette bildet?
	const auto Ute = [](double T, double Lengde, double Kant) { return FMath::Min(Opp(T, 0.0, Kant), 1.0 - Opp(T, Lengde - Kant, Lengde)); }; // synlig fra 0 til Lengde, med myke kanter

	// ------------------------------------------------ det som ligger stille: steiner og vannliljer i elva, og løv under trærne
	Deler(4, [&](int32 X, int32 Y, int32 Fro)
	{
		X += static_cast<int32>(Slump(Fro, 1) * 4); Y += static_cast<int32>(Slump(Fro, 2) * 4); if (!S.Ser(X, Y)) return; const int32 B = Biomet(X, Y); const double V = Slump(Fro, 3); const FVector2D F((X + 0.5) * RUTE, (Y + 0.6) * RUTE);
		if (Vann(X, Y)) { if (V < 0.22)
			{
				// elven bryter mot steinen, og skummet driver videre nedover
				bool bInnsjo = true; for (const FIntPoint& D : {FIntPoint(4, 0), FIntPoint(3, 3), FIntPoint(0, 4), FIntPoint(-3, 3), FIntPoint(-4, 0), FIntPoint(-3, -3), FIntPoint(0, -4), FIntPoint(3, -3)}) bInnsjo &= Er(X + D.X, Y + D.Y, FLand::VANN | FLand::VAD);
				if (const FVector2D S2 = S.Strom(X, Y); !bInnsjo && !S2.IsZero() && Bar > 0.0) Vis(Flatt, STRYK + (static_cast<int32>(Tid * 8.0 + Fro) & 3), F - FVector2D(0, 4), 0.9, false, 1.0, -1.0e9, FLinearColor::White, FMath::RadiansToDegrees(FMath::Atan2(S2.Y, S2.X)));
				Vis(Flatt, ELVESTEIN + static_cast<int32>(Slump(Fro, 4) * 3), F, 1.0);
			}
			else if (V > 1.0 - LILJER[B] && (!Er(X - 1, Y, FLand::VANN) || !Er(X + 1, Y, FLand::VANN))) Vis(Flatt, LILJE + (bSommer ? static_cast<int32>(Slump(Fro, 4) * 3) : 0), F + FVector2D(0, FMath::Sin(Tid * 1.1 + Fro) * 0.8), Bar, V > 0.8); return; }
		if (Lov <= 0.0 || Bar <= 0.0 || V > LOVET[B]) return;
		for (int32 I = 0; I < 6; ++I) // det ligger bare tett ved et tre, så let etter en slik rute
		{
			const int32 LX = X + static_cast<int32>(Slump(Fro + I, 7) * 5) - 2, LY = Y + static_cast<int32>(Slump(Fro + I, 8) * 5) - 2; if (!S.Ledig(LX, LY) || !S.Ser(LX, LY) || Er(LX, LY, FLand::VANN | FLand::VAD) || !(S.Tre(LX, LY - 1) || S.Tre(LX - 1, LY) || S.Tre(LX + 1, LY))) continue;
			const FVector2D L((LX + 0.3 + 0.4 * Slump(Fro, 9)) * RUTE, (LY + 0.6) * RUTE); const double D = Bar * Opp(Lov, Slump(Fro, 5) * 0.8, Slump(Fro, 5) * 0.8 + 0.2); const int32 N = Slump(Fro, 6) > 0.5; if (V < LOVET[B] * 0.25) Vis(Staar, DUNGE + N, L, D); else Vis(Flatt, DEKKE + N, L, D, V > LOVET[B] * 0.6, 1.0); return;
		}
	});

	// ------------------------------------------------ elva: fisk som hopper, ender, frosker og øyestikkere
	const auto Plask = [&](FVector2D F, double T) { if (T >= 0.0 && T < 0.75) Vis(Flatt, PLASK + FMath::Min(2, static_cast<int32>(T * 4)), F, 1.0 - Opp(T, 0.5, 0.75)); };
	if (Bar > 0.0) Deler(6, [&](int32 X, int32 Y, int32 Fro)
	{
		int32 Nr; const double T = Stund(Fro, 10, 13.0, Nr); const int32 K = Fro + Nr * 7, FX = X + static_cast<int32>(Slump(K, 11) * 6), FY = Y + static_cast<int32>(Slump(K, 12) * 6);
		if (T < 1.8 && Slump(K, 13) < 0.45 && Rad(FX - 1, FY, 3, true)) { const double H = T / 0.9; const bool bV = Slump(K, 14) > 0.5; const FVector2D F((FX + 0.5) * RUTE, (FY + 0.5) * RUTE), Vei(bV ? -15 : 15, 0); Plask(F - Vei, T); Plask(F + Vei, T - 0.85); if (Naa(T, 0.85)) Laater.Add({0, ELyd::Plask, F + Vei}); if (H < 1.0) Vis(Flatt, HOPP + static_cast<int32>(H * 3), F + Vei * (H * 2.0 - 1.0) - FVector2D(0, FMath::Sin(H * UE_DOUBLE_PI) * 20.0), Bar, bV); }
		if (bSommer && Slump(Fro, 15) < 0.5 && Dag > 0.0)
		{
			const int32 OX = X + static_cast<int32>(Slump(Fro, 16) * 6), OY = Y + static_cast<int32>(Slump(Fro, 17) * 6); if (!Vann(OX, OY) || !S.Ser(OX, OY)) return; // den står stille i lufta, og piler så videre
			const double U = Tid * 0.7 + Slump(Fro, 18); const int32 N = FMath::FloorToInt32(U); const auto Punkt = [&](int32 I) { return FVector2D((OX + 0.5 + (Slump(Fro + I, 19) - 0.5) * 2.4) * RUTE, (OY + (Slump(Fro + I, 20) - 0.5) * 1.6) * RUTE); }; const FVector2D A = Punkt(N), B = Punkt(N + 1);
			Vis(Luft, OYE + (static_cast<int32>(Tid * 16) & 1), FMath::Lerp(A, B, Glatt((U - N) * 4.0)) + FVector2D(0, FMath::Sin(Tid * 3.0 + Fro)), Dag * Bar, B.X < A.X, 0.8);
		}
	});
	if (Bar > 0.0) Deler(8, [&](int32 X, int32 Y, int32 Fro)
	{
		const double V = Slump(Fro, 25); X += static_cast<int32>(Slump(Fro, 26) * 8); Y += static_cast<int32>(Slump(Fro, 27) * 8); if (V > 0.45 || !Rad(X - 1, Y, 3, true)) return;
		const double A = Tid * 0.12 + Fro, Fart = FMath::Cos(A); const bool bV = Fart < 0.0; const FVector2D F((X + 0.5 + FMath::Sin(A) * 0.8) * RUTE, (Y + 0.6) * RUTE);
		const auto And = [&](int32 I, FVector2D D) { const double N = FMath::Sin(Tid * 0.45 + Fro + I * 2.1); Vis(Flatt, (N > 0.9 ? AND_B : FMath::Sin(Tid * 1.6 + I) > 0.6 ? AND_1 : AND) + I, F + D + FVector2D(0, FMath::Sin(Tid * 1.3 + I * 2) * 0.8), Bar, bV); };
		Laater.Add({K8(Fro, 6), ELyd::And, F}); And(1, FVector2D::ZeroVector); And(0, FVector2D(bV ? 26 : -26, 9)); if (bVarmt && V < 0.25) for (int32 I = 0; I < 3; ++I) Vis(Flatt, UNGE + (static_cast<int32>(Tid * 2.2 + I) & 1), F + FVector2D((bV ? 1 : -1) * (46 + I * 13), 10 + FMath::Sin(Tid * 1.7 + I * 1.9) * 1.5), Bar, bV);
	});
	if (Bar > 0.0 && bVarmt) Deler(6, [&](int32 X, int32 Y, int32 Fro)
	{
		int32 Nr; const double T = Stund(Fro, 30, 50.0, Nr); const int32 K = Fro + Nr * 7; X += static_cast<int32>(Slump(K, 31) * 6); if (!S.Ser(X, Y)) return;
		// den sitter på bredden, og hopper i vannet når noen kommer
		for (int32 I = 0; I < 6; ++I) for (const int32 Vei : {-1, 1}) if (S.Ledig(X, Y + I) && !Er(X, Y + I, FLand::VAD | FLand::VANN) && Vann(X + Vei, Y + I))
		{
			if (Slump(K, 32) > FROSKER[Biomet(X, Y + I)]) return; const FVector2D F((X + 0.5 + Vei * 0.1) * RUTE, (Y + I + 0.7) * RUTE); const double Sk = Redd(K * 8 + 1, F, 60.0), Slutt = Sk >= 0.0 ? Sk : T - 48.0;
			if (Slutt >= 0.0) { const double H = Slutt / 0.45; if (H < 1.0) Vis(Staar, FROSK + 1, F + FVector2D(Vei * 30.0 * H, -FMath::Sin(H * UE_DOUBLE_PI) * 14.0), 1.0, Vei < 0, STR, F.Y); else Plask(F + FVector2D(Vei * 30.0, 0), Slutt - 0.45); if (Naa(Slutt, 0.45)) Laater.Add({0, ELyd::Plask, F}); return; }
			Laater.Add({K8(K, 1), ELyd::Frosk, F});
			const double U = FMath::Fmod(T, 6.0), H = FMath::Min(1.0, U / 0.4); const bool bUt = static_cast<int32>(T / 6.0) & 1; Vis(Staar, FROSK + (H < 1.0 ? 1 : 0), F + FVector2D(0, (bUt ? H : 1.0 - H) * 12.0 - FMath::Sin(H * UE_DOUBLE_PI) * 8.0), Opp(T, 0.0, 0.8) * Bar, Vei < 0, STR, F.Y); return;
		}
	});

	// ------------------------------------------------ på land: sommerfugler, småfugler, rev og pinnsvin
	if (bVarmt && Dag * Bar > 0.0) Deler(7, [&](int32 X, int32 Y, int32 Fro)
	{
		X += static_cast<int32>(Slump(Fro, 40) * 7); Y += static_cast<int32>(Slump(Fro, 41) * 7); if (!S.Ser(X, Y) || !S.Ledig(X, Y) || Slump(Fro, 42) > SOMMERFUGLER[Biomet(X, Y)]) return; static const uint32 Farger[] = {0xf8a040, 0x80b0ff, 0xfff8b0, 0xf890d0};
		for (int32 I = 0, N = 1 + static_cast<int32>(Slump(Fro, 43) * 3); I < N; ++I) { const double A = Tid * (0.5 + 0.2 * Slump(Fro, 44 + I)) + Fro + I * 2.4; Vis(Luft, SOMMERFUGL + (FMath::Sin(Tid * 15.0 + I * 2) > 0.2), FVector2D((X + 0.5) * RUTE + FMath::Sin(A) * 40.0 + FMath::Sin(A * 2.7) * 12.0, (Y + 0.3) * RUTE + FMath::Cos(A * 1.3) * 22.0 + FMath::Sin(A * 5.0) * 4.0), Dag * Bar, FMath::Cos(A) < 0.0, STR, -1.0e9, Farge(Farger[static_cast<int32>(Slump(Fro, 47 + I) * 4)])); }
	});
	// En liten flokk kommer flygende, hopper rundt og hakker, og drar igjen. Kommer noen nær, letter den med en gang
	const auto Flokk = [&](FVector2D F, int32 Fro, int32 Nr, double T, int32 Antall, bool bTak)
	{
		const int32 K = Fro + Nr * 7, Slag = FUGL + 4 * (S.Sno > 0.3 || bHost ? static_cast<int32>(Slump(K, 50) * 3) : static_cast<int32>(Slump(K, 50) * 2)); const double Sk = bTak ? -1.0 : Redd(K * 8 + 2, F, 80.0), Vei = Slump(K, 51) > 0.5 ? 1.0 : -1.0;
		if (T > 1.6 && T < 38.5 && (Sk == 0.0 || (Sk < 0.0 && Naa(T, 38.0)))) Laater.Add({0, ELyd::Vinger, F}); else if (Sk < 0.0 && T > 1.6 && T < 38.0) Laater.Add({K8(K, 2), ELyd::Kvitter, F});
		for (int32 I = 0; I < Antall; ++I)
		{
			const double A = T - I * 0.35, U = Sk >= 0.0 ? Sk - I * 0.08 : A - 38.0; if (A < 0.0 || U > 1.4 || (Sk >= 0.0 && T - Sk < I * 0.35)) continue; const double Q = Tid * (0.7 + 0.2 * Slump(K, 52 + I)) + I * 0.37, B = Q - FMath::FloorToDouble(Q), H = FMath::Min(1.0, B / 0.22); const int32 N = FMath::FloorToInt32(Q);
			const double X0 = bTak ? 0.0 : (Slump(K + N * 13 - 13, 56 + I) - 0.5) * 18.0, X1 = bTak ? 0.0 : (Slump(K + N * 13, 56 + I) - 0.5) * 18.0; const FVector2D Her = F + (bTak ? FVector2D(I * 17.0, 0.0) : FVector2D(I * 21.0 + FMath::Lerp(X0, X1, H), (Slump(K, 60 + I) - 0.5) * 26.0)); const int32 Ving = Slag + 2 + (static_cast<int32>(Tid * 14.0 + I) & 1);
			if (U > 0.0) Vis(Luft, Ving, Her + FVector2D(Vei * 170.0 * U, -130.0 * U), 1.0 - Opp(U, 0.8, 1.4), Vei < 0.0);
			else if (A < 1.6) { const double W = FMath::Square(1.0 - A / 1.6); Vis(Luft, Ving, Her + FVector2D(-Vei * 150.0, -120.0) * W, Opp(A, 0.0, 0.4), Vei < 0.0); }
			else Vis(Staar, Slag + (!bTak && B > 0.4 && B < 0.8 && Slump(N, 64 + I) < 0.6), Her - FVector2D(0, bTak ? 0.0 : FMath::Sin(H * UE_DOUBLE_PI) * 4.0), 1.0, bTak ? Slump(N / 3, 68 + I) > 0.5 : X1 < X0, STR, bTak ? F.Y + 145.0 : Her.Y);
		}
	};
	if (Dag > 0.5) Deler(8, [&](int32 X, int32 Y, int32 Fro) { int32 Nr; const double T = Stund(Fro, 70, 55.0, Nr); const int32 K = Fro + Nr * 7; X += static_cast<int32>(Slump(K, 71) * 8); Y += static_cast<int32>(Slump(K, 72) * 8); if (Rad(X, Y, 3, false) && Slump(K, 73) < SMAAFUGLER[Biomet(X, Y)]) Flokk(FVector2D((X + 0.5) * RUTE, (Y + 0.5) * RUTE), Fro, Nr, T, 2 + static_cast<int32>(Slump(K, 74) * 3), false); });
	if (Dag > 0.5) for (const FNoen& H : S.Hus) { int32 Nr; const double T = Stund(H.Id, 75, 55.0, Nr); if (Slump(H.Id + Nr * 7, 76) < 0.5) Flokk(H.Sted + FVector2D(-50.0 + 20.0 * Slump(H.Id + Nr, 77), -139.0), H.Id * 31 + 5, Nr, T, 1 + static_cast<int32>(Slump(H.Id + Nr, 78) * 3), true); }
	const double Skumring = FMath::Max(Opp(S.Klokke, 1080, 1180) * (1.0 - Opp(S.Klokke, 1500, 1560)), 1.0 - Opp(S.Klokke, 120, 220));
	if (Skumring > 0.0) Deler(9, [&](int32 X, int32 Y, int32 Fro)
	{
		// reven lusker fram, setter seg og ser seg om, og går videre. Kommer noen nær, løper den
		int32 Nr; const double T = Stund(Fro, 80, 40.0, Nr); const int32 K = Fro + Nr * 7; X += static_cast<int32>(Slump(K, 81) * 9); Y += static_cast<int32>(Slump(K, 82) * 9); if (T > 15.0 || !Rad(X, Y, 5, false) || Slump(K, 83) > REVER[Biomet(X, Y)]) return;
		const bool bV = Slump(K, 84) > 0.5; const auto Langs = [](double A) { return 14.0 * (FMath::Min(A, 5.0) + FMath::Max(0.0, A - 10.0)); }; const auto Sted = [&](double L) { return FVector2D((X + 0.5) * RUTE + (bV ? 128.0 - L : L), (Y + 0.7) * RUTE); };
		const double Sk = Redd(K * 8 + 3, Sted(Langs(T)), 110.0); if (Sk >= 0.0) { if (Sk < 1.2) Vis(Staar, REV + 1 + (static_cast<int32>(Tid * 9) & 1), Sted(Langs(T - Sk) + Sk * 120.0) - FVector2D(0, FMath::Abs(FMath::Sin(Sk * 14.0)) * 3.0), (1.0 - Opp(Sk, 0.5, 1.2)) * Skumring, bV); return; }
		if (Naa(T, 7.0) && Slump(K, 85) < 0.5) Laater.Add({0, ELyd::Rev, Sted(Langs(T))});
		const int32 Skritt = static_cast<int32>(Tid * 4.0) & 3; Vis(Staar, T > 5.0 && T < 10.0 ? REV + 3 : T < 5.0 ? (Skritt & 1 ? REV + 4 : REV + 1) : Skritt == 1 ? REV + 1 : Skritt == 3 ? REV + 2 : REV, Sted(Langs(T)), Ute(T, 15.0, 1.0) * Skumring, bV);
	});
	const double Kveld = FMath::Max(Opp(S.Klokke, 1200, 1350), 1.0 - Opp(S.Klokke, 60, 160)) * Bar; // pinnsvinet sover hele vinteren
	const auto Pinnsvin = [&](FVector2D F, int32 Nokkel, double T, bool bV) { if (T > 22.0) return; F.X += (bV ? -1.0 : 1.0) * 5.0 * T; const double Sk = Redd(Nokkel, F, 45.0); if (Sk > 6.0) Skremt.Remove(Nokkel); Vis(Staar, Sk >= 0.0 ? PINN + 2 : PINN + (static_cast<int32>(Tid * 4) & 1), F, Ute(T, 22.0, 1.2) * Kveld, bV); };
	if (Kveld > 0.0)
	{
		Deler(8, [&](int32 X, int32 Y, int32 Fro) { int32 Nr; const double T = Stund(Fro, 85, 45.0, Nr); const int32 K = Fro + Nr * 7; X += static_cast<int32>(Slump(K, 86) * 8); Y += static_cast<int32>(Slump(K, 87) * 8); const bool bV = Slump(K, 88) > 0.5; if (Rad(X, Y, 4, false) && Slump(K, 89) < PINNSVIN[Biomet(X, Y)]) Pinnsvin(FVector2D((X + (bV ? 3.7 : 0.3)) * RUTE, (Y + 0.7) * RUTE), K * 8 + 4, T, bV); });
		for (const FNoen& H : S.Hus) { int32 Nr; const double T = Stund(H.Id, 90, 45.0, Nr); const bool bV = Slump(H.Id + Nr, 91) > 0.5; if (Slump(H.Id + Nr * 7, 92) < 0.35) Pinnsvin(H.Sted + FVector2D(bV ? 60 : -60, 12), (H.Id * 31 + Nr) * 8 + 5, T, bV); }
	}

	// ------------------------------------------------ vinteren: snømenn der det bor barn, og fotspor som snør igjen
	if (S.Sno > 0.6) for (const FNoen& H : S.Hus) if (H.bBarn) { const double Side = Slump(H.Id, 95) > 0.5 ? 62.0 : -62.0; const FVector2D F = H.Sted + FVector2D(Side, 20.0); if (S.Ledig(FMath::FloorToInt32(F.X / RUTE), FMath::FloorToInt32(F.Y / RUTE))) Vis(Staar, SNOMANN + static_cast<int32>(Slump(H.Id, 96) * 3), F, Opp(S.Sno, 0.6, 0.9), Side > 0.0, 0.62); }
	if (S.Sno > 0.5)
	{
		for (const FNoen& F : S.Folk) { FVector2D* A = Sist.Find(F.Id); if (!A) { Sist.Add(F.Id, F.Sted); continue; } const FVector2D D = F.Sted - *A; const double L = D.Size(); if (L < 13.0) continue; *A = F.Sted; if (L > 60.0) continue; const FSpor Ny{F.Sted - D * 0.5, FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)), Tid}; if (Spor.Num() < SPOR) Spor.Add(Ny); else { Spor[Neste] = Ny; Neste = (Neste + 1) % SPOR; } }
		const FLinearColor Blaa = Farge(0x8ca4d8); for (const FSpor& F : Spor) { const double A = 1.0 - Opp(Tid - F.Fra, 25.0, 45.0); if (A <= 0.0 || FMath::Abs(F.Sted.X - S.Midt.X) > S.Halv.X + 20.0 || FMath::Abs(F.Sted.Y - S.Midt.Y) > S.Halv.Y + 20.0) continue; FStil K; K.Skala = FVector2D(0.75, 0.75); K.Vinkel = F.Vinkel; K.Tone = Klar(Gang(S.Lys(F.Sted.X, F.Sted.Y), Blaa), static_cast<float>(A * Opp(S.Sno, 0.5, 0.8))); Flatt.Add({F.Sted, F.Sted.Y, &Bilder[natur::SPOR], K}); }
	}
	else if (Spor.Num()) { Spor.Reset(); Sist.Reset(); Neste = 0; }

	// ------------------------------------------------ himmelen om natten: nordlys annenhver vinternatt, og et stjerneskudd av og til
	if (Natt <= 0.0) return;
	if (S.Sno > 0.6 && Slump(S.Dag, 100) < 0.5) for (int32 I = 0; I < 3; ++I)
	{
		FStil K; K.Skala = FVector2D(S.Halv.X * 0.95 / 200.0, S.Halv.Y * 0.75 / 90.0) * (1.0 + 0.06 * FMath::Sin(Tid * 0.21 + I)); K.Svai = FMath::Sin(Tid * 0.3 + I * 2) * 30.0; K.bSpeil = I == 2; K.Tone = Farge(I == 1 ? 0xa088f8 : 0x70f8b0, static_cast<float>(Natt * (0.34 + 0.12 * FMath::Sin(Tid * 0.5 + I * 1.9))));
		const FVector2D F = S.Midt + FVector2D((I - 1) * 0.68 * S.Halv.X + FMath::Sin(Tid * 0.13 + I) * 24.0, S.Halv.Y * (I == 1 ? -0.12 : -0.3)); Luft.Add({F, F.Y, &Bilder[NORDLYS + (I & 1)], K});
	}
	int32 Nr; const double T = Stund(7, 101, 45.0, Nr); if (T < 0.7 && Slump(Nr, 102) < 0.6) { FStil K; K.Skala = FVector2D(1.6, 1.6); K.Tone = Klar(FLinearColor::White, static_cast<float>(Natt * FMath::Sin(T / 0.7 * UE_DOUBLE_PI))); const FVector2D F = S.Midt + FVector2D((Slump(Nr, 103) - 0.3) * S.Halv.X + 260.0 * T, -S.Halv.Y * (0.5 + 0.4 * Slump(Nr, 104)) - 100.0 * T); Luft.Add({F, F.Y, &Bilder[SKUDD], K}); }
}
