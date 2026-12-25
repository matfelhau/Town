#include "Aandbilde.h"

#include "Pensel.h"

namespace aandbilde
{
double Slump(int32 A, int32 B) { const double N = FMath::Sin(A * 127.1 + B * 311.7) * 43758.5453; return N - FMath::FloorToDouble(N); }
double Mykt(double T) { T = FMath::Clamp(T, 0.0, 1.0); return T * T * (3.0 - 2.0 * T); }
double Sprett(double T) { T = FMath::Clamp(T, 0.0, 1.0); return 1.0 + 2.2 * FMath::Pow(T - 1.0, 3.0) + 1.2 * FMath::Pow(T - 1.0, 2.0); } // litt for stor, og så på plass
FLinearColor Klar(double A) { return FLinearColor(1.0f, 1.0f, 1.0f, static_cast<float>(A)); }
const FLinearColor FIOLETT(0.8f, 0.68f, 1.0f);
const TCHAR* const VARSLER[3][3] = {{TEXT("varsel_ulv0"), TEXT("varsel_ulv1"), TEXT("varsel_ulv2")}, {TEXT("varsel_sverd0"), TEXT("varsel_sverd1"), TEXT("varsel_sverd2")}, {TEXT("varsel_tre0"), TEXT("varsel_tre1"), TEXT("varsel_tre2")}};
const TCHAR* const FUGLER[2][7] = {{TEXT("tegnfugl_hvit"), TEXT("tegnfugl_hvit_ser"), TEXT("tegnfugl_hvit_nikk"), TEXT("tegnfugl_hvit_f0"), TEXT("tegnfugl_hvit_f1"), TEXT("tegnfugl_hvit_f2"), TEXT("tegnfugl_hvit_f3")}, {TEXT("tegnfugl_svart"), TEXT("tegnfugl_svart_ser"), TEXT("tegnfugl_svart_nikk"), TEXT("tegnfugl_svart_f0"), TEXT("tegnfugl_svart_f1"), TEXT("tegnfugl_svart_f2"), TEXT("tegnfugl_svart_f3")}};
constexpr double FUGLSTR = 0.62, DROMSTR = 1.1, ILDSTR = 0.9;
}
using namespace aandbilde;

// små fiolette lys som stiger og blir borte: det eneste som røper at det er ånden
void FAandbilde::Glitter(const FNaa& N, FVector2D Om, FVector2D Vidde, int32 Antall, double Styrke)
{
	for (int32 I = 0; I < Antall; ++I)
	{
		const double A = FMath::Frac(N.Alder * (0.16 + 0.1 * Slump(I, 2)) + Slump(I, 3)), X = (Slump(I, 5 + FMath::FloorToInt32(N.Alder * 0.16)) * 2.0 - 1.0) * Vidde.X + FMath::Sin(N.Alder * 1.3 + I) * 5.0; const FVector2D Sted = Om + FVector2D(X, Vidde.Y * (0.5 - A));
		FStil S; S.Tone = FIOLETT; S.Tone.A = static_cast<float>(Styrke * 0.55 * FMath::Sin(A * UE_DOUBLE_PI)); S.Skala = FVector2D(0.12, 0.12); N.P->Figur(TEXT("glod"), Sted, S);
		N.P->Flate(Sted - FVector2D(1.0, 1.0), FVector2D(2.0, 2.0), Klar(Styrke * FMath::Sin(A * UE_DOUBLE_PI)));
	}
}

void FAandbilde::Fugl(const FNaa& N, EFugl Slag)
{
	if (N.Alder < 0.0 || N.Alder > N.Varer) return;
	const TCHAR* const* Bilder = FUGLER[static_cast<int32>(Slag)]; const double Side = N.Fro & 1 ? 1.0 : -1.0; FStil S; S.Skala = FVector2D(FUGLSTR, FUGLSTR); S.Tone = FMath::Lerp(N.Lys, FLinearColor::White, 0.25f); S.Tone.A = 1.0f; S.bSpeil = Side > 0.0;
	{ FStil G; G.Skala = FVector2D(0.9, 0.8); G.Tone = Slag == EFugl::Hvit ? FLinearColor(1.0f, 0.97f, 0.84f) : FLinearColor(0.62f, 0.5f, 1.0f); G.Tone.A = static_cast<float>(0.3 * Mykt((N.Alder - INN * 0.7) / 1.2) * Mykt((N.Varer - UT - N.Alder) / 0.8 + 1.0)); N.P->Figur(TEXT("glod"), N.Sted - FVector2D(0, 14), G); }
	if (Sitter(N))
	{
		// ser rundt seg, ser rett på deg, og nikker til slutt
		const double T = N.Alder - INN, F = FMath::Frac(T / 3.4); S.bSpeil = (FMath::FloorToInt32(T / 3.4) + (Side > 0.0 ? 1 : 0)) % 2 == 1; const int32 Nr = F > 0.5 && F < 0.74 ? 1 : F > 0.86 && F < 0.92 ? 2 : 0;
		S.Skala.Y *= T < 0.18 ? 0.88 + 0.12 * T / 0.18 : 1.0 + 0.012 * FMath::Sin(T * 2.6); N.P->Figur(Bilder[Nr], N.Sted, S); Glitter(N, N.Sted - FVector2D(0, 16), FVector2D(46, 62), 7, 0.8); return;
	}
	const bool bKommer = N.Alder < INN; const double T = bKommer ? N.Alder / INN : (N.Alder - N.Varer + UT) / UT; // 0 til 1 på vei inn, og så på vei ut til den andre siden
	const FVector2D Borte(bKommer ? Side * 430.0 : -Side * 460.0, bKommer ? -250.0 : -330.0); const double L = bKommer ? 1.0 - T : T, K = bKommer ? FMath::Pow(L, 1.35) : L * L; if (!bKommer) S.bSpeil = Side > 0.0;
	const FVector2D Her = N.Sted + FVector2D(Borte.X * K, Borte.Y * FMath::Pow(K, 0.7) + 16.0 * FMath::Sin(K * UE_DOUBLE_PI)); const bool bSeiler = bKommer && L < 0.62 && L > 0.24; // seiler det siste stykket, og bremser med vingene
	S.Vinkel = (S.bSpeil ? -1.0 : 1.0) * (bKommer ? (L < 0.16 ? -16.0 : 7.0) : -12.0); S.Tone.A = static_cast<float>(FMath::Min(1.0, (1.0 - L) * 6.0)); static const int32 Slagene[] = {3, 4, 5, 6}; const double Vakt = N.Alder * (bKommer && L > 0.2 ? 3.0 : 4.4);
	N.P->Figur(Bilder[bSeiler ? 4 : Slagene[FMath::FloorToInt32(Vakt * 4.0) % 4]], Her, S);
}

void FAandbilde::Drom(const FNaa& N, EDrom Slag, const FString& Figur, const FString& Annen)
{
	if (N.Alder < 0.0 || N.Alder > N.Varer) return;
	const double Bort = Mykt((N.Varer - N.Alder) / 0.7), Opp = Sprett((N.Alder - 0.6) / 0.55); const FVector2D Sky = N.Sted + FVector2D(46.0, -118.0 + 2.5 * FMath::Sin(N.Alder * 0.9));
	static const TCHAR* const SMAA[] = {TEXT("drom_b2"), TEXT("drom_b1"), TEXT("drom_b0")}; for (int32 I = 0; I < 3; ++I) if (const double A = Sprett((N.Alder - I * 0.2) / 0.25); N.Alder > I * 0.2) { FStil S; S.Skala = FVector2D(A, A); S.Tone = Klar(Bort); N.P->Figur(SMAA[I], N.Sted + FVector2D(8.0 + I * 9.0 + FMath::Sin(N.Alder * 1.4 + I), -16.0 - I * 17.0), S); }
	if (N.Alder < 0.6) return;
	const double Str = DROMSTR * FMath::Max(0.05, Opp); FStil S; S.Skala = FVector2D(Str, Str); S.Tone = Klar(Bort); N.P->Figur(TEXT("drom_sky"), Sky, S);
	// motivet: vanlige bilder i dempet fiolett, små nok til å ligge innenfor kanten. Bakken ligger 30 under midten
	const double Inn = Bort * Mykt((N.Alder - 1.1) / 0.6); const FLinearColor Drommelys(0.86f, 0.74f, 1.0f, static_cast<float>(Inn)), Klart = Klar(Inn);
	const auto Ting = [&](const FString& Navn, double X, double Y, double Skala, const FLinearColor& Tone, bool bSpeil = false, double Vinkel = 0.0) { FStil Q; Q.Skala = FVector2D(Skala * Str, Skala * Str); Q.Tone = Tone; Q.bSpeil = bSpeil; Q.Vinkel = Vinkel; N.P->Figur(*Navn, Sky + FVector2D(X, Y) * Str, Q); };
	const double T = N.Alder; const FString Den = TEXT("f_") + Figur, Andre = TEXT("f_") + Annen; const TCHAR* Blunk = FMath::Frac(T * 0.27) < 0.04 ? TEXT("_b") : TEXT("");
	if (Inn > 0.0) switch (Slag)
	{
	case EDrom::Brann:
	{
		const FLinearColor Morkt(0.62f, 0.4f, 0.62f, static_cast<float>(Inn)); Ting(TEXT("hus"), -46, 31, 0.44, Morkt); Ting(TEXT("hus"), 42, 28, 0.4, Morkt, true);
		static const TCHAR* const L[] = {TEXT("ild_l0"), TEXT("ild_l1"), TEXT("ild_l2")}; static const TCHAR* const M[] = {TEXT("ild_m0"), TEXT("ild_m1"), TEXT("ild_m2")}; const auto B = [&](int32 I) { return FMath::FloorToInt32(T * 8.0 + I * 1.3) % 3; };
		Ting(L[B(0)], -52, -3, 0.5, Klart); Ting(M[B(1)], -34, 2, 0.5, Klart, true); Ting(M[B(2)], -62, 22, 0.42, Klart); Ting(L[B(3)], 46, -2, 0.46, Klart, true); Ting(M[B(4)], 58, 20, 0.4, Klart); Ting(M[B(5)], -29, 22, 0.42, Klart, true); Ting(M[B(6)], 26, 20, 0.4, Klart, true); /* også i de andre vinduene */ Ting(Den + TEXT("_m"), 0, 36, 0.52, Drommelys, FMath::Frac(T * 0.3) < 0.5); break;
	}
	case EDrom::TomtLager: Ting(TEXT("lager_1b"), 24, 34, 0.56, Drommelys); Ting(TEXT("bytte_kiste"), -20, 37, 0.5, Drommelys, false, 22.0); { const double X = 74.0 - FMath::Fmod(T * 20.0, 120.0); if (X > -20.0) Ting(FMath::Frac(T * 5.0) < 0.5 ? TEXT("rotte") : TEXT("rotte_1"), X, 39, 0.5, Drommelys, true); } Ting(Den + (FMath::Frac(T * 0.3) < 0.6 ? TEXT("_s") : TEXT("")), -46, 37, 0.54, Drommelys); break;
	case EDrom::GammelVenn: { const double Naer = 30.0 - 16.0 * Mykt((T - 1.6) / 2.4); Ting(Den + Blunk, -Naer, 37, 0.62, Drommelys); Ting(Andre + (T > 4.0 && FMath::Frac(T * 0.5) < 0.6 ? TEXT("_o") : TEXT("")), Naer, 37, 0.62, Drommelys, true); if (T > 4.0) Ting(TEXT("m_berger"), 0, -16 + 2.0 * FMath::Sin(T * 2.4), 0.9 + 0.06 * FMath::Sin(T * 4.8), Klart); break; }
	case EDrom::LangtBord: Ting(Andre + Blunk, -22, 24, 0.5, Drommelys); Ting(Den + (FMath::Frac(T * 0.8) < 0.5 ? TEXT("_m") : TEXT("")), 20, 24, 0.5, Drommelys, true); Ting(TEXT("langbord_dekket"), -38, 36, 0.74, Drommelys); Ting(TEXT("langbord_dekket"), 38, 36, 0.74, Drommelys); break;
	}
	N.P->Figur(TEXT("drom_kant"), Sky, S); Glitter(N, Sky, FVector2D(130, 120), 9, 0.7 * Bort);
}

double FAandbilde::Lyser(const FNaa& N) { return N.Alder < 0.0 || N.Alder > N.Varer ? 0.0 : Mykt(N.Alder / 0.8) * Mykt((N.Varer - N.Alder) / 1.2) * (0.92 + 0.08 * FMath::Sin(N.Alder * 13.0) * FMath::Sin(N.Alder * 5.3)); }

void FAandbilde::Varsel(const FNaa& N, EVarsel Slag)
{
	const double Styrke = Lyser(N); if (Styrke <= 0.0) return;
	const double Vokser = Sprett(N.Alder / 0.9) * (0.35 + 0.65 * Mykt((N.Varer - N.Alder) / 1.2)); FStil G; G.Skala = FVector2D(1.9, 1.7); G.Tone = FLinearColor(1.0f, 0.62f, 0.26f, static_cast<float>(0.34 * Styrke)); N.P->Figur(TEXT("glod"), N.Sted - FVector2D(0, 52), G);
	FStil S; S.Skala = FVector2D(ILDSTR * (0.64 + 0.3 * Vokser), ILDSTR * Vokser); S.Tone = Klar(FMath::Min(1.0, Styrke * 1.6)); S.Svai = 2.0 * FMath::Sin(N.Alder * 1.7); N.P->Figur(VARSLER[static_cast<int32>(Slag)][FMath::FloorToInt32(N.Alder * 7.0) % 3], N.Sted - FVector2D(0, 5), S);
	{ FStil B; B.Topp = 0.52f; N.P->Figur(TEXT("baal"), N.bVinter, N.Sted, B); } // steinene foran ligger foran flammene
	for (int32 I = 0; I < 14; ++I) { const double A = FMath::Frac(N.Alder * 0.5 + I * 0.271); FLinearColor F = I % 3 ? FLinearColor(1.0f, 0.62f, 0.2f) : FIOLETT; F.A = static_cast<float>(Styrke * (1.0 - A)); N.P->Flate(N.Sted + FVector2D((Slump(I, 7) - 0.5) * 80.0 + 12.0 * FMath::Sin(N.Alder * 2.0 + I), -96.0 - 90.0 * A), FVector2D(I % 4 ? 2.0 : 3.0, I % 4 ? 2.0 : 3.0), F); }
	Glitter(N, N.Sted - FVector2D(0, 110), FVector2D(60, 130), 6, 0.8 * Styrke);
}
