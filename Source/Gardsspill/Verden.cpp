// Verdenen under flaten: bakken, lyset, tåken og rekkefølgen alt tegnes i. Trærne er i Trebilde.cpp, tingene i Tingbilde.cpp og folkene i Folkebilde.cpp
#include "Tegnehjelp.h"
#include "Aakertegn.h"
#include "Natur.h"
#include "Husbilde.h"

using namespace gard;
using namespace tegning;

namespace
{
bergform::Farge Bergfarge(Biom B) { return B == Biom::Kloft ? bergform::Farge::Rod : B == Biom::Aske ? bergform::Farge::Svart : B == Biom::Tundra ? bergform::Farge::Is : bergform::Farge::Graa; }
const TCHAR* const SOPP = TEXT("sopp0"); // blir et av slagene i Soppen
// Det samme slaget vokser gjerne sammen, og et annet kommer innimellom
const TCHAR* Soppen(int32 X, int32 Y)
{
	static const TCHAR* const Alle[] = {TEXT("sopp0"), TEXT("sopp1"), TEXT("sopp2"), TEXT("sopp3"), TEXT("sopp4")}; const int32 Her = FMath::FloorToInt32(Slump(FMath::FloorToInt32(X / 6.0) * 7 + 3, FMath::FloorToInt32(Y / 5.0) * 11) * 4.0), Nr = Slump(X * 5 + 2, Y * 9) < 0.7 ? Her : FMath::FloorToInt32(Slump(X + 61, Y * 7) * 4.0);
	return Alle[Nr > 0 ? Nr + 1 : Slump(X, Y + 71) < 0.5];
}
const TCHAR* Smaatt(Biom B, double A) // A er fra 0 til 1
{
	static const TArray<const TCHAR*> Alle[ALLE_BIOMER] = {
		{TEXT("gress0"), TEXT("gress1"), TEXT("gress2"), TEXT("gress3"), TEXT("gress1"), TEXT("bregne0"), TEXT("bregne1"), TEXT("gress2"), SOPP, TEXT("gress0")},
		{TEXT("gress1"), TEXT("gress2"), TEXT("gress1"), TEXT("gress3")},
		{TEXT("gress0"), TEXT("bregne1"), TEXT("gress0")},
		{TEXT("landsiv0"), SOPP, TEXT("bregne0"), TEXT("landsiv1"), TEXT("landsiv2")},
		{TEXT("lovhaug"), TEXT("gress2"), TEXT("kantarell"), TEXT("gress2"), TEXT("gress1"), TEXT("bregne0"), TEXT("gress2"), TEXT("hassel")},
		{TEXT("strandgress0"), TEXT("strandgress1"), TEXT("strandgress0"), TEXT("tindved"), TEXT("strandgress1"), TEXT("strandgress0"), TEXT("nype"), TEXT("strandgress1")},
		{TEXT("vier"), TEXT("myrull"), TEXT("lyng"), TEXT("lyng"), TEXT("myrull")},
		{TEXT("gress2"), TEXT("bladhaug"), TEXT("gress1"), TEXT("gress1"), TEXT("rosenbusk")},
		{TEXT("kaktus2"), TEXT("torrgress"), TEXT("rullebusk"), TEXT("torrgress"), TEXT("torrgress"), TEXT("tornbusk"), TEXT("torrgress")},
		{TEXT("askegress"), TEXT("askegress"), TEXT("forkullet"), TEXT("askegress")},
		{TEXT("bregne0"), TEXT("bregne1"), TEXT("lyssopp"), SOPP, TEXT("bregne0"), TEXT("gress1")},
		{TEXT("sandgress0"), TEXT("opuntia"), TEXT("orkenbusk"), TEXT("agave"), TEXT("sandgress1"), TEXT("opuntia"), TEXT("tonnekaktus"), TEXT("orkenbusk"), TEXT("agave"), TEXT("tonnekaktus")},
		{TEXT("bregne0"), TEXT("gress2"), TEXT("bregne1"), TEXT("gress3"), TEXT("bregne0"), TEXT("gress1")},
		{TEXT("okergress"), TEXT("torrgress"), TEXT("okergress"), TEXT("svovel"), TEXT("okergress"), TEXT("torrgress"), TEXT("okergress"), TEXT("vindfall")},
		{TEXT("salthaug")}};
	const TArray<const TCHAR*>& S = Alle[FMath::Clamp(static_cast<int32>(B), 0, ALLE_BIOMER - 1)]; return S[FMath::Clamp(FMath::FloorToInt32(A * S.Num()), 0, S.Num() - 1)];
}
// Ville blomster, se blomster.js. Eng sier hvor mye av landet som er blomstereng, fra 0 til 1
struct FEng { double Eng; TArray<const TCHAR*> Slag; };
const FEng& Blomsten(Biom B)
{
	static const FEng Alle[ALLE_BIOMER] = {
		{0.5, {TEXT("v_blaveis0"), TEXT("v_blaveis1"), TEXT("v_skogstjerne0"), TEXT("v_skogstjerne1"), TEXT("v_revebjelle0"), TEXT("v_revebjelle1")}},
		{0.7, {TEXT("v_valmue0"), TEXT("v_valmue1"), TEXT("v_prestekrage0"), TEXT("v_prestekrage1"), TEXT("v_kornblomst0"), TEXT("v_kornblomst1")}},
		{0.22, {TEXT("v_fjellvalmue0"), TEXT("v_fjellvalmue1"), TEXT("v_fjellsmelle0"), TEXT("v_fjellsmelle1")}},
		{0.45, {TEXT("v_sverdlilje0"), TEXT("v_sverdlilje1"), TEXT("v_kattehale0"), TEXT("v_kattehale1")}},
		{0.6, {TEXT("v_liljekonvall0"), TEXT("v_liljekonvall1"), TEXT("hvitveis"), TEXT("v_nokleblom0"), TEXT("v_nokleblom1")}},
		{0.35, {TEXT("v_strandnellik0"), TEXT("v_strandnellik1"), TEXT("v_strandvikke0"), TEXT("v_strandvikke1")}},
		{0.4, {TEXT("v_reinrose0"), TEXT("v_reinrose1"), TEXT("v_issildre0"), TEXT("v_issildre1")}},
		{0.9, {TEXT("v_lavendel0"), TEXT("v_lavendel1"), TEXT("tulipan0"), TEXT("tulipan1"), TEXT("v_allium0"), TEXT("v_allium1"), TEXT("v_akeleie0"), TEXT("v_akeleie1")}},
		{0.35, {TEXT("v_solhatt0"), TEXT("v_solhatt1"), TEXT("v_pensel0"), TEXT("v_pensel1")}},
		{0.3, {TEXT("v_geitrams0"), TEXT("v_geitrams1")}},
		{0.5, {TEXT("v_maaneklokke0"), TEXT("v_maaneklokke1"), TEXT("v_skyggelilje0"), TEXT("v_skyggelilje1")}},
		{0.0, {TEXT("v_solhatt0"), TEXT("v_solhatt1")}},
		{0.4, {TEXT("v_orkide0"), TEXT("v_orkide1"), TEXT("v_ildlilje0"), TEXT("v_ildlilje1")}},
		{0.0, {TEXT("v_solhatt0"), TEXT("v_solhatt1")}},
		{0.0, {TEXT("v_solhatt0"), TEXT("v_solhatt1")}}};
	return Alle[FMath::Clamp(static_cast<int32>(B), 0, ALLE_BIOMER - 1)];
}
}

double ASkog::Skygge(double X, double Y) const
{
	const double A = X / R - 0.5, B = Y / R - 0.5; const int32 I = FMath::FloorToInt(A), J = FMath::FloorToInt(B); const double U = A - I, V = B - J;
	const auto Hent = [this](int32 C, int32 D)
	{
		if (C < 0 || D < 0 || C >= Bygd.B || D >= Bygd.H || Skygger.Rute.IsEmpty()) return 0.85;
		const int32 P1 = FVindu::Plass(C, D); if (Skygger.Rute[P1] != D * Bygd.B + C) { Skygger.Rute[P1] = D * Bygd.B + C; Skygger.Naa[P1] = Skygger.Mal[P1] = Trekrone(C, D); }
		return static_cast<double>(Skygger.Naa[P1]);
	};
	return FMath::Lerp(FMath::Lerp(Hent(I, J), Hent(I + 1, J), U), FMath::Lerp(Hent(I, J + 1), Hent(I + 1, J + 1), U), V);
}

FLinearColor ASkog::Dagslyset() const
{
	// døgnet: rosa morgen, varm dag, oransje kveld og blå natt
	static const struct { double T; FLinearColor F; } D[] = {{0, {0.62f, 0.56f, 0.78f}}, {130, {1.0f, 0.86f, 0.80f}}, {330, {1.0f, 0.99f, 0.93f}}, {1000, {1.0f, 0.97f, 0.86f}}, {1230, {1.0f, 0.74f, 0.56f}}, {1400, {0.50f, 0.42f, 0.74f}}, {1480, {0.27f, 0.33f, 0.62f}}, {1720, {0.27f, 0.33f, 0.62f}}, {1800, {0.62f, 0.56f, 0.78f}}};
	const double T = Start > 0.0 ? FMath::Lerp(130.0, -0.0, FMath::Clamp(Start / Startlengde, 0.0, 1.0)) : FMath::Min(1800.0, Klokke(Bygd.tikk + FMath::Min(Rest, 0.999)) + (Bygd.tikk < DOGN ? 130.0 * FMath::Max(0.0, 1.0 - Klokke(Bygd.tikk) / 400.0) : 0.0)); FLinearColor L = D[0].F;
	for (int32 I = 0; I + 1 < static_cast<int32>(UE_ARRAY_COUNT(D)); ++I) if (T >= D[I].T && T <= D[I + 1].T) L = FMath::Lerp(D[I].F, D[I + 1].F, static_cast<float>((T - D[I].T) / (D[I + 1].T - D[I].T)));
	L = FMath::Lerp(L, Gang(L, FLinearColor(0.88f, 0.96f, 1.08f)), static_cast<float>(Sno)); // kaldere lys om vinteren
	L = FMath::Lerp(L, Gang(L, FLinearColor(0.84f, 0.93f, 0.68f)), static_cast<float>(Sno) * FMath::Clamp((0.55f - L.R) / 0.30f, 0.0f, 1.0f)); // snøen er lys nok selv, så vinternatten er dempet og stålblå, ikke fiolett
	return L;
}

FLinearColor ASkog::Lys(double X, double Y) const
{
	FLinearColor L = Daglys; const float S = static_cast<float>(Skygge(X, Y)); L = Gang(L, FMath::Lerp(FLinearColor(1, 1, 1), FLinearColor(0.60f, 0.70f, 0.82f), FMath::Clamp(S * 1.15f, 0.0f, 1.0f)));
	for (const FLampe& Q : Lamper) { if (FMath::Abs(X - Q.Sted.X) >= Q.Radius || FMath::Abs(Y - Q.Sted.Y) * 1.25 >= Q.Radius) continue; const double A = FVector2D::Distance(FVector2D(X, (Y - Q.Sted.Y) * 1.25 + Q.Sted.Y), Q.Sted) / Q.Radius; if (A < 1.0) { const float W = static_cast<float>(FMath::Square(1.0 - A)) * Q.Styrke; L.R += W * 0.95f; L.G += W * 0.62f; L.B += W * 0.22f; } }
	L.A = 1.0f; return L.GetClamped(0.0f, 1.0f);
}

void ASkog::TegnTaake(double Dt)
{
	if (!bUkjent) return;
	// to lag: et mørkt slør over land som er sett før, og tett tåke over det ingen har sett. Begge kommer og går over et par sekunder
	FIntRect S = P->Synlig(); S.InflateRect(3); const float Steg1 = static_cast<float>(Dt * 0.9);
	const auto Er = [this](int32 X, int32 Y) { return X >= 0 && Y >= 0 && X < Bygd.B && Y < Bygd.H; };
	const auto Mot = [Steg1](FVindu& V, int32 I, int32 N, float M) { if (V.Rute[I] != N) { V.Rute[I] = N; V.Naa[I] = M; } else V.Naa[I] += FMath::Clamp(M - V.Naa[I], -Steg1, Steg1); };
	for (int32 Y = S.Min.Y; Y < S.Max.Y; ++Y) for (int32 X = S.Min.X; X < S.Max.X; ++X) if (Er(X, Y)) { const int32 I = FVindu::Plass(X, Y), N = Y * Bygd.B + X; const ESikt Q = Sikt(X, Y); Mot(Taaken, I, N, Q == ESikt::Ukjent ? 1.0f : 0.0f); Mot(Sloret, I, N, Q == ESikt::Synlig ? 0.0f : 1.0f); }
	const auto Tett = [&](const FVindu& V, int32 X, int32 Y) { float T = 0.0f; for (int32 J = -2; J < 2; ++J) for (int32 I = -2; I < 2; ++I) T += Er(X + I, Y + J) ? V.Naa[FVindu::Plass(X + I, Y + J)] : 1.0f; return FMath::SmoothStep(0.0f, 1.0f, FMath::Clamp((T / 16.0f - 0.04f) / 0.42f, 0.0f, 1.0f)); };
	FLinearColor L = FMath::Lerp(Daglys, FLinearColor::White, 0.25f); P->Taake([&](int32 X, int32 Y) { return Tett(Sloret, X, Y) * 0.55f; }, FLinearColor(L.R * 0.45f, L.G * 0.45f, L.B * 0.5f));
	P->Taake([&](int32 X, int32 Y) { return Tett(Taaken, X, Y); }, L);
}

// Det lille som vokser i ørkenen, kildelandet og på saltsletta, eller nullptr. Hver plante har bakken rundt seg for seg selv: tre ruter til den neste, og god plass til alt som er stort.
// Figurene rekker høyere enn ruten sin, så det som står foran, må være lenger unna enn det som står bak
const TCHAR* ASkog::Orkenplante(int32 X, int32 Y) const
{
	const auto Kast = [](int32 I, int32 J) { return Slump(I * 3 + 7, J * 7 + 11); }; const double Her = Kast(X, Y), A = Slump(X + 11, Y * 3);
	const Biom Land = static_cast<Biom>(Landet(X, Y) & FLand::BIOM); if (Land == Biom::Orken && Oase(X, Y)) return Her < 0.3 || (X >= 0 && Y >= 0 && X < Bygd.B && Y < Bygd.H && Bygd.Paa(X, Y)) ? nullptr : A < 0.4 ? TEXT("gress2") : A < 0.68 ? TEXT("gress3") : A < 0.76 ? TEXT("bregne0") : A < 0.86 ? TEXT("v_akeleie1") : TEXT("gress1"); // ved vannet er det gress nesten overalt
	const bool bFlekk = Land != Biom::Orken && FBakke::Flekk(X + 0.5, Y + 0.5); const double Tett = Land == Biom::Orken ? 0.0 : FBakke::Stoy(X * 0.35, Y * 0.42, 433); if (bFlekk && Her > 1.0 - Tett * 1.1 && !(X >= 0 && Y >= 0 && X < Bygd.B && Y < Bygd.H && Bygd.Paa(X, Y))) // det er mer som vokser der det er gress i kalken eller alger på saltet
	{
		for (int32 J = 0; J <= 2; ++J) for (int32 I = -2; I <= 2; ++I) if (const Ting* T = X + I >= 0 && Y + J >= 0 && X + I < Bygd.B && Y + J < Bygd.H ? Bygd.Paa(X + I, Y + J) : nullptr; T && T->slag == Slag::Berg) return nullptr;
		if (Land == Biom::Kilder) return A < 0.4 ? TEXT("gress2") : A < 0.62 ? TEXT("gress3") : A < 0.76 ? TEXT("lyng") : A < 0.88 ? TEXT("gress1") : TEXT("v_fjellvalmue1");
		return Her > 1.18 - Tett * 0.85 ? A < 0.5 ? TEXT("urt0") : TEXT("urt1") : nullptr;
	}
	const int32 Luft = Land == Biom::Kilder ? 1 : 2; if (Her < (Land == Biom::Kilder ? 0.72 : Land == Biom::Salt ? 0.9 : 0.8)) return nullptr; for (int32 J = -Luft; J <= Luft; ++J) for (int32 I = -Luft; I <= Luft; ++I) if ((I || J) && Kast(X + I, Y + J) > Her) return nullptr;
	for (int32 J = -2; J <= 4; ++J) for (int32 I = -3; I <= 3; ++I) if (const Ting* T = X + I >= 0 && Y + J >= 0 && X + I < Bygd.B && Y + J < Bygd.H ? Bygd.Paa(X + I, Y + J) : nullptr) if (T->slag == Slag::Berg || T->slag == Slag::Sted || (FMath::Abs(I) < 3 && T->slag != Slag::Spire)) return nullptr;
	return Land == Biom::Orken && A < 0.03 ? TEXT("hodeskalle") : Smaatt(Land, Slump(X + 13, Y * 5));
}

// de brede plantene på bunnen i regnskogen, monstera og helikonia, med luft mellom hver
const TCHAR* ASkog::Jungelplante(int32 X, int32 Y) const
{
	const auto Kast = [](int32 I, int32 J) { return Slump(I * 5 + 3, J * 11 + 7); }; const double Her = Kast(X, Y); if (Her < 0.6) return nullptr;
	for (int32 J = -1; J <= 1; ++J) for (int32 I = -2; I <= 2; ++I) if (((I || J) && Kast(X + I, Y + J) > Her) || (X + I >= 0 && Y + J >= 0 && X + I < Bygd.B && Y + J < Bygd.H && FMath::Abs(I) < 2 && Bygd.Paa(X + I, Y + J))) return nullptr;
	return FBakke::Stoy(X * 0.16, Y * 0.2, 431) + 0.3 * Slump(X + 13, Y * 5) > 0.72 ? TEXT("helikonia") : TEXT("monstera");
}

// damp som stiger og brer seg ut, fra varmt vann. Bredde er hvor langt fra hverandre pustene ligger
void ASkog::Damp(FVector2D Fot, int32 Fro, int32 Antall, double Bredde, FLinearColor L)
{
	for (int32 K = 0; K < Antall; ++K) { const double Q = FMath::Fmod(Tid * 0.16 + static_cast<double>(K) / Antall + Slump(Fro, K + 5), 1.0); FStil G; G.Skala = FVector2D(0.14 + 0.3 * Q, 0.28 + 0.55 * Q); G.Tone = Gang(FLinearColor(1, 1, 1, static_cast<float>(0.42 * FMath::Sin(FMath::Sqrt(Q) * UE_DOUBLE_PI))), L); P->Figur(TEXT("taake"), Fot + FVector2D((Slump(Fro, K + 11) - 0.5) * 2.0 * Bredde + FMath::Sin(Tid * 0.6 + K * 2.1 + Fro) * 4.0 + Q * 9.0, 6.0 - Q * 62.0), G); }
}

// Stormen blåser opp om morgenen og legger seg før midnatt. Den dør ut mot kanten av ørkenen, og vises bare der noen ser den nå
double ASkog::Sandstorm(double X, double Y) const
{
	const int32 T = Bygd.tikk % DOGN; const double Styrke = FMath::Clamp(FMath::Min(T, DOGN - T) / 700.0, 0.0, 1.0); double Sum = 0.0; if (Styrke <= 0.0) return 0.0;
	for (int32 J = -1; J <= 1; ++J) for (int32 I = -1; I <= 1; ++I) { const int32 U = FMath::FloorToInt32(X / R) + I * 3, V = FMath::FloorToInt32(Y / R) + J * 3; if (Bygd.Stormer(U, V, Bygd.Dag()) && Sikt(U, V) == ESikt::Synlig) Sum += 1.0 / 9.0; }
	return Sum * Styrke;
}

void ASkog::TegnSandstorm(FVector2D Halv)
{
	bool bNoen = false; for (int32 J = -4; J <= 4 && !bNoen; ++J) for (int32 I = -6; I <= 6 && !bNoen; ++I) bNoen = Sandstorm(Kamera.X + Halv.X * I / 6.0, Kamera.Y + Halv.Y * J / 4.0) > 0.0;
	if (!bNoen) return;
	const FVector2D W(1600.0, 900.0), Fra = Kamera - Halv - FVector2D(200.0, 120.0), Til = Kamera + Halv + FVector2D(200.0, 120.0);
	// samme mønster i hver rute, så sanden driver fra den ene til den neste uten skjøt
	const auto Drift = [&](int32 Antall, int32 Fro, double Bort, double Nedover, TFunctionRef<void(int32, FVector2D, double)> F)
	{
		for (int32 I = 0; I < Antall; ++I)
		{
			const double Kast = 0.75 + 0.5 * Slump(I, Fro + 2); const auto Foerste = [](double V, double M, double L) { const double D = FMath::Fmod(V - M, L); return M + (D < 0.0 ? D + L : D); };
			for (double Y = Foerste(Slump(I, Fro + 1) * W.Y + Tid * Nedover * Kast, Fra.Y, W.Y); Y < Til.Y; Y += W.Y) for (double X = Foerste(Slump(I, Fro) * W.X + Tid * Bort * Kast, Fra.X, W.X); X < Til.X; X += W.X) if (const double S = Sandstorm(X, Y); S > 0.0) F(I, FVector2D(X, Y), S);
		}
	};
	const FFigur& Sky = P->Finn(TEXT("taake")); const FFigur& Korn = P->Finn(TEXT("prikk"));
	Drift(120, 61, 110.0, 14.0, [&](int32 I, FVector2D S, double T) { FStil K; K.Skala = FVector2D(2.8, 1.5) * (0.8 + 0.9 * Slump(I, 64)); K.Tone = Gang(Farge(I % 3 ? 0xeab868 : 0xa86c34, static_cast<float>(0.6 * T)), Lys(S.X, S.Y)); P->Figur(Sky, S, K); });
	Drift(110, 71, 420.0, 40.0, [&](int32 I, FVector2D S, double T) { FStil K; K.Vinkel = 5.0; K.Skala = FVector2D(1.2 + 1.2 * Slump(I, 74), 0.14 + 0.22 * Slump(I, 75)); K.Tone = Gang(Farge(0xffe2a4, static_cast<float>(0.6 * T)), Lys(S.X, S.Y)); P->Figur(Sky, S, K); });
	Drift(420, 81, 620.0, 90.0, [&](int32 I, FVector2D S, double T) { FStil K; K.Vinkel = 8.0; K.Skala = FVector2D(3.0 + 4.0 * Slump(I, 84), 0.7); K.Tone = Gang(Farge(I % 2 ? 0xfff0c8 : 0x8c5a2c, static_cast<float>(0.8 * T)), Lys(S.X, S.Y)); P->Figur(Korn, S + FVector2D(0.0, FMath::Sin(Tid * 3.0 + I) * 7.0), K); });
}

void ASkog::TegnVerden()
{
	Pektnaa = Pekt(); // går gjennom alle folkene, så det spørres én gang per bilde og ikke én gang per person
	Bobler.Reset(); Daglys = Dagslyset(); FIntRect Del(0, 0, Bygd.B, Bygd.H); Del.InflateRect(KANT); // så langt kameraet ser
	const auto Land = [this](int32 X, int32 Y) { return Landet(X, Y); }; const auto Strom = [this](int32 X, int32 Y) { return Stromen(X, Y); }; const auto Strand = [this](int32 X, int32 Y) { return Strandbredde(X, Y); }; const FLand Her{Land, Strom, Strand};
	if (Tun.Stell(Bygd, Tid)) Nabotegning.Gater(Nabosyn, [this](int32 X, int32 Y, int32 Mye) { Tun.Gate(X, Y, Mye); }); P->SettSlitt([this](int32 X, int32 Y) { return Tun.Paa(X, Y); }); // stiene og tunet
	const bool bVinter = Bygd.Tid() == Aarstid::Vinter, bBytter = (Bygd.Tid((Bygd.tikk + DOGN / 9) / DOGN + 1) == Aarstid::Vinter) != bVinter; // et minutt før
	P->Land(Her, Del, [this](double X, double Y) { return Lys(X, Y); }, Sno, Tid, bBytter);
	const FVector2D Halv = P->Vindu * 0.5 / FMath::Max(0.2, Zoom * P->Vindu.Y / FMath::Max(1.0, Vindu.Y)); const int32 X0 = FMath::Max(Del.Min.X, FMath::FloorToInt((Kamera.X - Halv.X) / R) - 3), X1 = FMath::Min(Del.Max.X - 1, FMath::CeilToInt((Kamera.X + Halv.X) / R) + 3), Y0 = FMath::Max(Del.Min.Y, FMath::FloorToInt((Kamera.Y - Halv.Y) / R) - 2), Y1 = FMath::Min(Del.Max.Y - 1, FMath::CeilToInt((Kamera.Y + Halv.Y) / R) + 5);
	// utenfor kartet fortsetter vannet og biomet som ligger ytterst, akkurat som bakken
	const auto Vann = [this](int32 X, int32 Y) { return (Landet(X, Y) & FLand::VANN) != 0; }; const auto Biomet = [&](int32 X, int32 Y) { return static_cast<Biom>(Landet(X, Y) & FLand::BIOM); };
	// flate ting på bakken: jorder, og solflekker som driver
	{ TArray<FIntPoint> Aakre; for (const int Id : Bygd.Alle(Slag::Aaker)) { const Ting& T = Bygd.ting.at(Id); if (T.x >= X0 && T.x <= X1 && T.y >= Y0 && T.y <= Y1) Aakre.Add(FIntPoint(T.x, T.y)); } aaker::Jord(*P, Aakre, Sno > 0.5, [this](int32 X, int32 Y) { const Ting* T = Bygd.Paa(X, Y); return T && T->slag == Slag::Aaker ? aaker::Jorda(T->vaat != 0, T->saadd || T->mengde) : aaker::EJord::Ingen; }, [this](double X, double Y) { return Lys(X, Y); }); }
	const bool bTorg = Bytrinnet.HarBunn() && Bytrinnet.Trinn() >= static_cast<int32>(bytrinn::Trinn::By); if (bTorg) TegnVeier(FIntRect(X0, Y0, X1, Y1)); // i en by ligger plassen oppå gatene, midt på torget
	if (Bytrinnet.HarBunn()) FPlassbilde::Bunn(*P, Bytrinnet.Midt(), Bytrinnet.Trinn(), Sno > 0.5, [this](double X, double Y) { return Lys(X, Y); });
	Brygga.TegnDekk(*P, Sno > 0.5, [this](double X, double Y) { return Lys(X, Y); }); Brygga.TegnKjolvann(*P, Tid); if (!bTorg) TegnVeier(FIntRect(X0, Y0, X1, Y1)); Nabotegning.Bakke(Nabosyn); // gatene og jordene i de andre byene
	const double Dagslys = FMath::Clamp(1.0 - (Klokke(Bygd.tikk) - 1150.0) / 200.0, 0.0, 1.0);
	// lyset i luften ligger i et mønster på 48 x 34 ruter som gjentas over hele landet
	const FVector2D Luftrute(48 * R, 34 * R); const auto Overalt = [&](int32 Antall, TFunctionRef<void(int32, FVector2D)> F)
	{
		for (int32 B = FMath::FloorToInt32((Kamera.Y - Halv.Y) / Luftrute.Y) - 1; B <= FMath::FloorToInt32((Kamera.Y + Halv.Y) / Luftrute.Y) + 1; ++B) for (int32 A = FMath::FloorToInt32((Kamera.X - Halv.X) / Luftrute.X) - 1; A <= FMath::FloorToInt32((Kamera.X + Halv.X) / Luftrute.X) + 1; ++A) for (int32 I = 0; I < Antall; ++I) F(I, FVector2D(A, B) * Luftrute);
	};
	const auto Ser = [&](FVector2D S) { return FMath::Abs(S.X - Kamera.X) < Halv.X + 260.0 && FMath::Abs(S.Y - Kamera.Y) < Halv.Y + 260.0; };
	if (Sno < 1.0 && Dagslys > 0.0) Overalt(46, [&](int32 I, FVector2D O) { const FVector2D S = O + FVector2D(Slump(I, 1) * Luftrute.X + FMath::Sin(Tid * 0.13 + I) * 40.0, Slump(I, 2) * Luftrute.Y + FMath::Cos(Tid * 0.11 + I * 2) * 26.0); if (!Ser(S)) return; FStil K; K.Skala = FVector2D(0.8 + Slump(I, 3), 0.45 + Slump(I, 3) * 0.4); K.Tone = Farge(0xffe98a, static_cast<float>((1.0 - Sno) * Dagslys * (0.13 + 0.10 * FMath::Sin(Tid * 0.6 + I * 1.7)))); P->Figur(TEXT("glod"), S, K); });

	// dyr, løv og fotspor. Bare pynt, se Natur.h. De vises bare der noen ser, og aldri i åpningen
	static FNatur Natur; TArray<FNatur::FNoen> Gaar, Hus; for (const Folk& F : Bygd.folk) if (const FVis* V = Vis.Find(F.id); V && Ser(V->Sted) && F.plan.gjor != Gjor::Sov) Gaar.Add({F.id, V->Sted});
	// hvor barna bor, regnes bare ut når det er snø, og bare når noe kan være endret: det er mye arbeid i en stor bygd
	static TSet<int32> Barnehus; static FIntVector Regnet(-1, 0, 0); const FIntVector Teller(Bygd.Dag(), static_cast<int32>(Bygd.folk.size()), static_cast<int32>(Bygd.Alle(Slag::Hus).size())); if (Sno > 0.5 && Teller != Regnet) { Regnet = Teller; Barnehus.Reset(); for (const Folk& F : Bygd.folk) if (F.barn) Barnehus.Add(Bygd.Hjem(F)); }
	for (const int Id : Bygd.Alle(Slag::Hus)) { const FVector2D F = Husfot(Bygd.ting.at(Id)); if (Ser(F)) Hus.Add({Id, F, Barnehus.Contains(Id)}); }
	const auto Naturland = [this](int32 X, int32 Y) { return static_cast<uint8>(Landet(X, Y) | (Brygga.Paa(X, Y) ? FLand::VAD : 0)); }; // ingen ender eller liljer oppå brygga
	Natur.Steg(*P, {Kamera, Halv, Tid, Klokke(Bygd.tikk), Sno, Bygd.Dag(), Bygd.Tid(), Gaar, Hus, Naturland, Strom, [this](int32 X, int32 Y) { return Start <= 0.0 && Sikt(X, Y) == ESikt::Synlig; }, [this](int32 X, int32 Y) { return Bygd.Fri(X, Y) && !Bygd.Paa(X, Y); }, [this](int32 X, int32 Y) { const Ting* T = Bygd.Paa(X, Y); return T && T->slag == Slag::Tre; }, [this](double X, double Y) { return Lys(X, Y); }}); FNatur::Tegn(*P, Natur.Flatt);
	if (!bMeny && Fart > 0) for (const FNatur::FLaat& L : Natur.Laater) if (L.Id) Lyd->Dyr(L.Id, L.Lyd, L.Sted / R); else Lyd->Spill(L.Lyd, 0.45f * static_cast<float>(FMath::Max(0.0, 1.0 - FVector2D::Distance(L.Sted, Kamera) / Halv.Size())));

	// folk i nærheten av utsnittet, og tingene det arbeides på, så ikke hvert tre må gå gjennom alle
	Synlige.Reset(); Arbeid.Reset(); for (const Folk& F : Bygd.folk) { if (F.plan.begynt && F.plan.gjor == Gjor::Arbeid) Arbeid.Add(F.plan.maal); if (const FVis* V = Vis.Find(F.id); V && FMath::Abs(V->Sted.X - Kamera.X) < Halv.X + 200.0 && FMath::Abs(V->Sted.Y - Kamera.Y) < Halv.Y + 300.0) Synlige.Add(V->Sted); }
	for (const Slag S : {Slag::Sankerhytte, Slag::Skogvokterhytte, Slag::Gruvehus, Slag::Smie, Slag::Vakttaarn, Slag::Legehytte, Slag::Fakkel, Slag::Kro}) for (const int Id : Bygd.Alle(S)) { const Ting& T = Bygd.ting.at(Id); const FVector2D M((T.x + T.b * 0.5) * R, (T.y + T.h) * R - 4.0); if (FMath::Abs(M.X - Kamera.X) < Halv.X + 200.0 && FMath::Abs(M.Y - Kamera.Y) < Halv.Y + 300.0) { Synlige.Add(M); Synlige.Add(M + FVector2D(35, 0)); } } // døra og benken med varer
	if (Bygd.ulver.ute && Bygd.ulver.varslet) for (const auto& [Id, V] : Ulvesteder) Synlige.Add(V.Sted); // når noen har sett ulvene, skjuler ikke trærne dem
	// alt som står, sortert etter hvor langt fram føttene er
	enum : int32 { PORTSTOLPE = 11, GRAV, DAMP, FLAMINGO, ULV, PLASS, SEIL, BORD, BRYGGA, BAATEN, GATELYKT }; // Slag under. Et nytt slag får et navn her, for to like tall flettes uten konflikt
	struct FStaar { double Y; int32 Slag; int32 A, B; }; TArray<FStaar> Q; Q.Reserve(2600);
	// Planter står enten på land eller ute i vannet, aldri over bredden. Det måles der foten av bildet er, HB piksler til hver side av F
	const auto Vaatt = [&](double X, double Y) { return FBakke::Vaat(Her, X / R, Y / R); };
	const auto Toert = [&](FVector2D F, double HB) { return FMath::Max3(Vaatt(F.X, F.Y + 3.0), Vaatt(F.X - HB, F.Y), Vaatt(F.X + HB, F.Y)) < 0.32; };
	const auto Uti = [&](FVector2D F, double HB) { return FMath::Min(FMath::Min3(Vaatt(F.X, F.Y - 7.0), Vaatt(F.X - HB, F.Y - 5.0), Vaatt(F.X + HB, F.Y - 5.0)), FMath::Min3(Vaatt(F.X, F.Y + 8.0), Vaatt(F.X - HB, F.Y + 5.0), Vaatt(F.X + HB, F.Y + 5.0))) > 0.58; };
	struct FSiv { FVector2D F; int32 Bilde; double Skala; bool bSpeil; }; TArray<FSiv> Siv; struct FSmaa { FVector2D F; const TCHAR* Navn; int32 X, Y; }; TArray<FSmaa> Smaa;
	const double Naer = FMath::Clamp(Zoom * 1.1, 0.4, 1.0); // langt unna tegnes færre av de minste plantene, litt etter litt, så det ikke koster mer enn det synes
	const double Blomstring = Bygd.Tid() == Aarstid::Vaar ? 1.0 : Bygd.Tid() == Aarstid::Sommer ? 0.8 : Bygd.Tid() == Aarstid::Host ? 0.16 : 0.0; // hvor mange av blomstene som står
	static const double SIVTETT[] = {0.38, 0.36, 0.2, 0.6, 0.4, 0.15, 0.0, 0.4, 0.0, 0.0, 0.32, 0.3, 0.22, 0.0, 0.0}; static_assert(UE_ARRAY_COUNT(SIVTETT) == ALLE_BIOMER); // hvor mye av bredden som har siv, i samme rekkefølge som Biom
	for (int32 Y = Y0; Y <= Y1; ++Y) for (int32 X = X0; X <= X1; ++X)
	{
		const bool bInne = X >= 0 && Y >= 0 && X < Bygd.B && Y < Bygd.H; if (Nabotegning.Ryddet(X, Y) || Ukjent(X, Y) || (Brygga.Finnes() && Vann(X, Y) && Brygga.Ved(X, Y)) || (bInne && ((Landet(X, Y) & FLand::VAD) || (!Bygd.veier.lagt.empty() && Bygd.Veien(X, Y))))) continue;
		if (Vann(X, Y))
		{
			if (Biomet(X, Y) == Biom::Salt && FBakke::Stoy(X * 0.19, Y * 0.23, 441) > 0.42) // flamingoer i flokk ute i saltsjøen, aldri inntil land
			{
				const auto Kast = [](int32 I, int32 J) { return Slump(I * 7 + 5, J * 13 + 9); }; bool bStaar = Kast(X, Y) > 0.3; for (int32 J = -1; J <= 1; ++J) for (int32 I = -1; I <= 1; ++I) bStaar &= Vann(X + I, Y + J) && ((!I && !J) || Kast(X + I, Y + J) < Kast(X, Y));
				if (bStaar) Q.Add({(Y + 0.3 + 0.5 * Slump(X + 3, Y + 43)) * R, FLAMINGO, X, Y}); continue;
			}
			if (Biomet(X, Y) == Biom::Kilder && Slump(X * 3 + 1, Y * 5 + 2) < 0.14) Q.Add({(Y + 0.6) * R, DAMP, X, Y});
			// siv i grunt vann, i klynger på noen ruter med åpen bredd imellom
			bool bBredd = false; for (int32 J = -1; J <= 1; ++J) for (int32 I = -1; I <= 1; ++I) bBredd |= (Landet(X + I, Y + J) & (FLand::VANN | FLand::VAD)) == 0; if (!bBredd || (P->Grunnen().Strand(Her, X, Y) > 0 && Biomet(X, Y) != Biom::Orken)) continue;
			const double Tett = SIVTETT[static_cast<int32>(Biomet(X, Y))] - Slump(FMath::FloorToInt32(X / 4.0) + 700, FMath::FloorToInt32(Y / 4.0) + 900); if (Tett <= 0.0) continue;
			for (int32 K = 0; K < 3; ++K)
			{
				if (Slump(X * 5 + K, Y * 3 + 41) > 0.3 + Tett) continue;
				const FVector2D F((X + Slump(X + K * 13, Y + 61)) * R, (Y + Slump(X + 67, Y + K * 17)) * R); const double S = 0.8 + 0.4 * Slump(X + K * 7, Y + 71), V = Slump(X + K, Y + 73);
				for (int32 B = 2; B >= 0; --B) if (Uti(F, (6.0 + B * 7.0) * S)) { Siv.Add({F, B * 2 + (V < 0.5), S, Slump(X + K, Y + 79) < 0.5}); Q.Add({F.Y, 3, Siv.Num() - 1, 0}); break; }
			}
			continue;
		}
		if (bInne) if (const Ting* T = Bygd.Paa(X, Y)) { if (T->slag == Slag::Hus) continue; if (T->x == X && T->y + T->h - 1 == Y && T->slag != Slag::Sted && (T->slag != Slag::Berg || Sandstein(X, Y))) Q.Add({(Y + 0.92) * R + T->id * 1e-6, 0, T->id, 0}); if (T->slag != Slag::Tre) continue; }
		if (Bytrinnet.Dekker(FVector2D(X + 0.5, Y + 0.7) * R)) continue; // steinene på plassen
		const double Staar = Tun.Planter(X, Y); // der folk går, tråkkes plantene ned
		if (Enkeltberg(Biomet(X, Y))) { if (const TCHAR* const Navn = Slump(X + 43, Y * 3 + 7) < Staar ? Orkenplante(X, Y) : nullptr) { const double Spredt = Biomet(X, Y) == Biom::Orken ? 0.3 : 1.0; const FVector2D F((X + 0.5 + Spredt * (Slump(X + 29, Y * 3 + 3) - 0.5)) * R, (Y + 0.7 + Spredt * (Slump(X * 5 + 31, Y + 5) - 0.5)) * R); if (Toert(F, 14.0)) { Smaa.Add({F, Navn, X, Y}); Q.Add({F.Y, 2, Smaa.Num() - 1, 0}); } } continue; }
		const bool bStrand = Vann(X - 1, Y) || Vann(X + 1, Y) || Vann(X, Y - 1) || Vann(X, Y + 1); if (!bInne && !bStrand && Slump(X, Y + 90) < 0.74) Q.Add({(Y + 0.85) * R, 1, X, Y});
		if (const int32 Sand = P->Grunnen().Strand(Her, X, Y); Sand > 40)
		{
			// på stranden: gress innerst, og ute ved vannet skjell i små samlinger, en og annen stokk, stein og krabbe
			const double H = Slump(X * 3 + 5, Y * 7 + 2), Skjell = FBakke::Stoy(X * 0.45, Y * 0.45, 411); const TCHAR* const Navn = Sand < 130 ? H < 0.4 ? H < 0.2 ? TEXT("strandgress0") : TEXT("strandgress1") : nullptr : H < 0.022 ? TEXT("drivved") : H < 0.05 ? TEXT("strandstein0") : H < 0.075 ? TEXT("strandstein1") : H < 0.09 ? TEXT("krabbe") : Skjell > 0.68 && H > 0.5 ? TEXT("skjell") : nullptr;
			if (Navn) for (int32 K = 0; K < 3; ++K) { const FVector2D F((X + Slump(X + K * 29, Y + 3)) * R, (Y + 0.1 + 0.9 * Slump(X + K * 31, Y + 5)) * R); if (!Toert(F, H < 0.022 ? 30.0 : 14.0)) continue; Smaa.Add({F, Navn, X, Y}); Q.Add({F.Y, 2, Smaa.Num() - 1, 0}); break; }
			continue;
		}
		if (const TCHAR* const Navn = Planteart(X, Y) == Biom::Regnskog && Slump(X + 43, Y * 3 + 7) < Staar ? Jungelplante(X, Y) : nullptr) { const FVector2D F((X + 0.3 + 0.4 * Slump(X + 37, Y + 3)) * R, (Y + 0.6 + 0.3 * Slump(X + 41, Y + 5)) * R); if (Toert(F, 22.0)) { Smaa.Add({F, Navn, X, Y}); Q.Add({F.Y, 2, Smaa.Num() - 1, 0}); continue; } }
		// blomsterenger: store flekker med ett slag blomster som råder, og litt av de andre. Flest om våren, noen få om høsten, og ingen der snøen ligger
		const Biom Art = Planteart(X, Y); const FEng& Eng = Blomsten(Art); const double Enga = FBakke::Stoy(X * 0.11, Y * 0.14, 421) * 0.72 + FBakke::Stoy(X * 0.37, Y * 0.43, 422) * 0.28 - 0.86 + 0.36 * Eng.Eng; const bool bEng = Enga > 0.0;
		if ((bEng || Slump(X * 9 + 1, Y * 5) < 0.03 * Eng.Eng) && Blomstring > 0.0 && Sno <= 0.1 + 0.5 * Slump(X, Y + 9))
		{
			const int32 Antall = !bEng ? 1 : FMath::FloorToInt32(FMath::Min(1.0, Enga / 0.15) * 1.7 + Slump(X * 13, Y * 17) * 0.9); const int32 Raar = FMath::FloorToInt32((FBakke::Stoy(X * 0.09, Y * 0.11, 423) * 1.6 - 0.3 + (Slump(X * 19, Y * 23) - 0.5) * 0.24) * Eng.Slag.Num());
			for (int32 N = 0; N < Antall; ++N)
			{
				if (Slump(X * 7 + N, Y * 11 + 3) > Blomstring * Naer * Staar) continue;
				const FVector2D F((X + Slump(X + N * 37, Y + 23)) * R, (Y + (N + 0.2 + 0.7 * Slump(X + N * 41, Y + 29)) / Antall) * R); if (!Toert(F, 14.0)) continue;
				const int32 Hvilken = Slump(X * 3 + N, Y + 47) < 0.76 ? FMath::Clamp(Raar, 0, Eng.Slag.Num() - 1) / 2 * 2 + (Slump(X + N, Y + 53) < 0.4) : FMath::FloorToInt32(Slump(X + N, Y + 59) * Eng.Slag.Num());
				Smaa.Add({F, Eng.Slag[FMath::Min(Hvilken, Eng.Slag.Num() - 1)], X, Y}); Q.Add({F.Y, 2, Smaa.Num() - 1, 0});
			}
		}
		// gress og busker vokser i klynger på noen ruter, med ett eller to slag i hver, og bare en og annen plante imellom. Snøen dekker de fleste, så flaten får ro
		const double Tett = FBakke::Stoy(X * 0.23, Y * 0.29, 401) * 0.7 + FBakke::Stoy(X * 0.6, Y * 0.7, 402) * 0.3; const int32 Antall = Tett > 0.7 ? 2 : Tett > 0.57 ? 1 + (Slump(X * 3, Y * 7) < 0.35) : Slump(X * 3, Y * 7) < (Tett > 0.48 ? 0.3 : 0.05);
		for (int32 N = 0; N < (bEng ? FMath::Min(Antall, 1) : Antall); ++N) if (Slump(X * 23 + N, Y * 29) < Naer * Staar * (1.0 - 0.62 * Sno)) for (int32 K = N; K < 9; K += 3)
		{
			const FVector2D F((X + Slump(X + K * 29, Y + 3)) * R, (Y + 0.1 + 0.9 * Slump(X + K * 31, Y + 5)) * R); if (!Toert(F, 14.0)) continue;
			const bool bGoldt = Art == Biom::Kloft || Art == Biom::Aske; if (bGoldt && Slump(X * 7 + N, Y * 3 + 67) < 0.4) break; // åpen mark mellom bergene
			const double Slag = Slump(X + 11 + N * 7, Y * 3); const TCHAR* Navn = bGoldt && Slump(X * 3 + 17, Y * 7 + 5) < 0.06 ? Art == Biom::Kloft ? TEXT("leirstein") : TEXT("glostein") : Smaatt(Art, Slag < 0.72 && Tett > 0.48 ? FBakke::Stoy(X * 0.17, Y * 0.2, 403 + (Slag < 0.28)) * 1.5 - 0.25 : Slump(X + 13 + N, Y * 5));
			if (Navn == SOPP) { bool bTre = false; for (int32 J = -1; J < 2; ++J) for (int32 I = -2; I < 3; ++I) if (const Ting* T = X + I >= 0 && Y + J >= 0 && X + I < Bygd.B && Y + J < Bygd.H ? Bygd.Paa(X + I, Y + J) : nullptr) bTre |= T->slag == Slag::Tre; Navn = bTre && Slump(X * 11 + 5, Y * 3 + N) < 0.75 ? Soppen(X, Y) : Slump(X + 3, Y * 13) < 0.5 ? TEXT("gress2") : TEXT("gress1"); } // sopp vokser ved trær, ikke midt på enga
			Smaa.Add({F, Navn, X, Y}); Q.Add({F.Y, 2, Smaa.Num() - 1, 0}); break;
		}
	}
	for (const int Id : Bygd.Alle(Slag::Sted)) { const Ting& T = Bygd.ting.at(Id); if (T.x + T.b + 3 >= X0 && T.x - 3 <= X1 && T.y + T.h + 1 >= Y0 && T.y - 1 <= Y1 + 2) Q.Add({(T.y + T.h - 0.08) * R + Id * 1e-6, 0, Id, 0}); } // brede bilder må med også når midten er utenfor
	for (const int Id : Bygd.Alle(Slag::Port)) if (const Ting& T = Bygd.ting.at(Id); T.h > 1 && T.x + 1 >= X0 && T.x <= X1 && T.y + 1 >= Y0 && T.y <= Y1 + 2 && !Ukjent(T.x, T.y)) Q.Add({(T.y + 0.1) * R, PORTSTOLPE, Id, 0}); // den bakerste stolpen i en port som går oppover
	for (const int Id : Bygd.Alle(Slag::Hus)) if (const Ting& T = Bygd.ting.at(Id); Ser(Husfot(T)) && !Ukjent(T.x, T.y + T.h - 1)) Q.Add({(T.y + T.h - 0.08) * R + Id * 1e-6, 0, Id, 0}); // et hus med to rom er for bredt til å finnes fra den ytterste ruten
	const FKrigsbilde::FNaa Striden = Krigen(0.0); TSet<int32> Med; if (Slaget) { for (const herjing::Kar& K : Slaget->folk) if (!K.angriper) Med.Add(K.id); Krig.Samle([&](double Y, int32 Nr) { Q.Add({Y, 8, Nr, 0}); }); } // de som er med i slaget, tegnes av Krigsbilde
	for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I) if (const FVis* V = Med.Contains(Bygd.folk[I].id) ? nullptr : Vis.Find(Bygd.folk[I].id)) if (Sikt(Bygd.folk[I].x, Bygd.folk[I].y) == ESikt::Synlig) Q.Add({V->Sted.Y + 1.0, 4, I, 0});
	if (Bygd.ulver.ute) for (int32 I = 0; I < static_cast<int32>(Bygd.ulver.ulver.size()); ++I) { const ulv::Ulv& U = Bygd.ulver.ulver[I]; if (const FUlv* V = Ulvesteder.Find(U.id); V && Sikt(U.x, U.y) == ESikt::Synlig) Q.Add({V->Sted.Y + 1.0, ULV, I, 0}); }
	Berget.Samle(FIntRect(X0, Y0, X1 + 1, Y1 + 1), Sno > 0.5, [this](int32 X, int32 Y) { const Ting* T = X >= 0 && Y >= 0 && X < Bygd.B && Y < Bygd.H ? Bygd.Paa(X, Y) : nullptr; return T && T->slag == Slag::Berg && !Ukjent(X, Y) && !Sandstein(X, Y) ? FBergbilde::FRute{FMath::Clamp((T->mengde * bergform::FULL + 39) / 40, 1, bergform::FULL), 0} : FBergbilde::FRute(); },
		[this](int32 X, int32 Y) { return Bergfarge(Bygd.BiomPaa(X, Y)); }, [&](double Y, int32 Nr) { Q.Add({Y, 10, Nr, 0}); }); // malmen er 0 til rutene i reglene har det
	for (const int Id : Bygd.Markerte()) if (const Ting& T = Bygd.ting.at(Id); T.slag == Slag::Berg && !Sandstein(T.x, T.y) && !Ukjent(T.x, T.y) && Ser(Merkested(T))) Merkene.push_back(Id); // knausene tegnes samlet, og ikke én og én ting i Tingbilde.cpp
	for (int32 I = 0; I < Fall.Num(); ++I) Q.Add({Fall[I].Sted.Y, 5, I, 0});
	for (int32 I = 0; I < Natur.Staar.Num(); ++I) Q.Add({Natur.Staar[I].Y, 6, I, 0});
	for (int32 I = 0; I < static_cast<int32>(Bygd.branntomter.size()); ++I) { const Bygd::Branntomt& T = Bygd.branntomter[I]; const int32 X = T.x + Bygd.HjorneX(), Y = T.y + Bygd.HjorneY(); if (X + T.b >= X0 && X <= X1 && Y + T.h >= Y0 && Y <= Y1 + 2) Q.Add({(Y + 0.2) * R, 9, I, 0}); } // folk går over dem
	for (int32 I = 0; I < static_cast<int32>(Bygd.graver.size()); ++I) if (const FVector2D F = Gravfot(I); Ser(F) && Gravsynlig(I)) Q.Add({F.Y - 6.0, GRAV, I, 0});
	const TArray<FBryggeflate::FTing> Bryggeting = Brygga.Tingene(); for (int32 I = 0; I < Bryggeting.Num(); ++I) Q.Add({Bryggeting[I].Fot.Y, BRYGGA, I, 0}); for (const int Id : Bygd.Alle(Slag::Tomt)) if (const Ting& T = Bygd.ting.at(Id); T.blir == Slag::Brygge) Q.Add({(T.y + T.h) * R, 0, Id, 0}); /* rutene i vannet gås ikke over ellers */ if (Brygga.Baat()) Q.Add({Brygga.Baatsted().Y, BAATEN, 0, 0});
	Nabotegning.Samle(Nabosyn, [&](double Y, int32 Nr) { Q.Add({Y, 7, Nr, 0}); });
	for (int32 I = 0; I < Gatelykter.Steder().Num(); ++I) if (const FVector2D F = Gatelykter.Steder()[I]; Ser(F) && !Ukjent(FMath::FloorToInt32(F.X / R), FMath::FloorToInt32(F.Y / R))) Q.Add({F.Y, GATELYKT, I, 0});
	for (int32 I = 0; I < Bytrinnet.Tingene().Num(); ++I) if (const FVector2D F = FPlassbilde::Fot(*Bytrinnet.Tingene()[I], Bytrinnet.Midt()); Ser(F)) Q.Add({F.Y, PLASS, I, 0});
	for (int32 I = 0; I < Bytrinnet.Boder().Num(); ++I) if (const Bygd::Utsalg& U = Bytrinnet.Boder()[I]; Ser(FBytrinnbilde::Bordet(U))) { Q.Add({FBytrinnbilde::Seilet(U).Y, SEIL, I, 0}); Q.Add({FBytrinnbilde::Bordet(U).Y, BORD, I, 0}); }
	Q.Sort([](const FStaar& A, const FStaar& B) { return A.Y != B.Y ? A.Y < B.Y : A.Slag != B.Slag ? A.Slag < B.Slag : A.A < B.A; });
	for (const FStaar& S : Q)
	{
		if (S.Slag == 0) TegnTing(Bygd.ting.at(S.A));
		else if (S.Slag == PLASS) { const FPlassbilde::FTing& T = *Bytrinnet.Tingene()[S.A]; const FVector2D F = FPlassbilde::Fot(T, Bytrinnet.Midt()); FStil K; K.Skala = FVector2D(0.55 * T.B, 0.8); K.Tone = FLinearColor(1, 1, 1, 0.3f); P->Figur(TEXT("skygge"), F, K); K = FStil(); K.Tone = Lys(F.X, F.Y); FPlassbilde::Ting(*P, T, Bytrinnet.Midt(), Sno > 0.5, 1.0 - Dagslys, Tid, K); }
		else if (S.Slag == GATELYKT) { const FVector2D F = Gatelykter.Steder()[S.A]; FGatelykter::Tegn(*P, F, Sno > 0.5, 1.0 - Dagslys, Tid, Lys(F.X, F.Y)); }
		else if (S.Slag == SEIL || S.Slag == BORD) { const Bygd::Utsalg& U = Bytrinnet.Boder()[S.A]; const FVector2D F = FBytrinnbilde::Bordet(U); FStil K; K.Tone = Lys(F.X, F.Y); K.Tone.A = Bytrinnet.Oppe(); if (S.Slag == SEIL) FBytrinnbilde::TegnSeil(*P, U, K); else { FStil G; G.Skala = FVector2D(1.7, 0.9); G.Tone = FLinearColor(1, 1, 1, 0.3f * Bytrinnet.Oppe()); P->Figur(TEXT("skygge"), F, G); FBytrinnbilde::TegnBord(*P, U, K); } }
		else if (S.Slag == PORTSTOLPE) { FStil K; const Ting& T = Bygd.ting.at(S.A); K.Tone = Lys((T.x + 0.5) * R, (T.y + 0.5) * R); TegnMur(T, 0, K); }
		else if (S.Slag == BAATEN) { const FVector2D F = Brygga.Baatsted(); Brygga.TegnBaat(*P, Tid, Lys(F.X, F.Y)); }
		else if (S.Slag == BRYGGA) { FStil K; const FVector2D F = Bryggeting[S.A].Fot; K.Tone = Lys(F.X, F.Y); P->Figur(Bryggeting[S.A].Navn, Sno > 0.5, F, K); if (const double Nattgrad = FMath::Clamp((Klokke(Bygd.tikk) - 1200.0) / 200.0, 0.0, 1.0); Nattgrad > 0.0 && FCString::Strcmp(Bryggeting[S.A].Navn, TEXT("brygge_lykt")) == 0) { FStil G; G.Skala = FVector2D(1.7, 1.5); G.Tone = Farge(0xffb450, static_cast<float>((0.42 + 0.04 * FMath::Sin(Tid * 5.7)) * Nattgrad)); P->Figur(TEXT("glod"), F - FVector2D(-3, 24), G); } }
		else if (S.Slag == 1) TegnTre(FVector2D((S.A + 0.5) * R + (Slump(S.A, S.B) - 0.5) * 14.0, S.Y), S.A * 131 + S.B * 17, Planteart(S.A, S.B), 0.0, 0.0, 1.0f, true);
		else if (S.Slag == 2) { const FSmaa& G = Smaa[S.A]; FStil K; K.Tone = Lys(G.F.X, G.F.Y); K.Svai = FMath::Sin(Tid * 1.8 + G.F.X * 0.03) * 2.6; P->Figur(G.Navn, Sno > 0.15 + 0.7 * Slump(G.X, G.Y + 9), G.F, K); }
		else if (S.Slag == 3)
		{
			static const TCHAR* const Navn[] = {TEXT("vannsiv0"), TEXT("vannsiv1"), TEXT("vannsiv2"), TEXT("vannsiv3"), TEXT("vannsiv4"), TEXT("vannsiv5")};
			const FSiv& G = Siv[S.A]; FStil K; K.Tone = Lys(G.F.X, G.F.Y); K.Svai = FMath::Sin(Tid * 1.3 + G.F.X * 0.03) * 3.0; K.Skala = FVector2D(1.0, G.Skala); K.bSpeil = G.bSpeil; P->Figur(Navn[G.Bilde], Sno > 0.3, G.F, K);
			const double A = FMath::Fmod(Tid * 0.45 + Slump(S.A, 83), 1.0), B = 8.0 + G.Bilde * 3.0 + A * 10.0; P->Flate(G.F + FVector2D(-B * 0.5, 2.0 + A * 5.0), FVector2D(B, 1.0), Gang(Farge(0xb8f2f4, static_cast<float>(0.4 * (1.0 - A))), K.Tone)); // en ring som brer seg ut
		}
		else if (S.Slag == 4) { const Folk& F = Bygd.folk[S.A]; if (!Taarnet(F)) TegnFolk(F, Vis.FindOrAdd(F.id)); } // den som står i et tårn, tegnes sammen med det
		else if (S.Slag == FLAMINGO)
		{
			static const TCHAR* const Navn[] = {TEXT("flamingo0"), TEXT("flamingo1"), TEXT("flamingo2")}; const FVector2D F((S.A + 0.3 + 0.4 * Slump(S.A + 7, S.B)) * R, S.Y); const double Naa = Tid * 0.11 + Slump(S.A, S.B + 3) * 9.0; // hver av dem skifter mellom å stå, løfte et bein og beite
			FStil K; K.Tone = Lys(F.X, F.Y); K.bSpeil = Slump(S.A + 5, S.B + FMath::FloorToInt32(Naa * 0.5)) < 0.5; K.Svai = FMath::Sin(Tid * 1.1 + S.A) * 0.7; P->Figur(Navn[FMath::FloorToInt32(Slump(S.A + FMath::FloorToInt32(Naa), S.B) * 3.0) % 3], F, K);
			P->Flate(F - FVector2D(9.0, 0.0), FVector2D(18.0, 1.0), Gang(Farge(0xffffff, 0.6f), K.Tone));
		}
		else if (S.Slag == DAMP) Damp(FVector2D((S.A + 0.5) * R, S.Y), S.A * 131 + S.B * 17, 4, 9.0, Lys((S.A + 0.5) * R, S.Y));
		else if (S.Slag == 10) Berget.Tegn(*P, S.A, [this](double X, double Y) { return Lys(X, Y); });
		else if (S.Slag == 6) FNatur::Tegn(*P, Natur.Staar[S.A]);
		else if (S.Slag == 7) Nabotegning.Tegn(Nabosyn, S.A);
		else if (S.Slag == 8) Krig.Tegn(Striden, S.A);
		else if (S.Slag == GRAV) TegnGrav(S.A);
		else if (S.Slag == ULV) TegnUlv(Bygd.ulver.ulver[S.A]);
		else if (S.Slag == 9) { const Bygd::Branntomt& T = Bygd.branntomter[S.A]; const FVector2D Fot((T.x + Bygd.HjorneX() + T.b * 0.5) * R, (T.y + Bygd.HjorneY() + T.h) * R); FStil K; K.Tone = Lys(Fot.X, Fot.Y); P->Figur(TEXT("branntomt"), Fot, K); }
		else { const FFall& F = Fall[S.A]; const double K = FMath::Min(1.0, F.Tid / 0.85), V = 88.0 * K * K * K - (F.Tid > 0.85 ? FMath::Sin((F.Tid - 0.85) * 30.0) * 3.0 : 0.0); const FIntPoint U = Rute(F.Sted); TegnTre(F.Sted, F.Fro, Planteart(U.X, U.Y), 0.0, V * F.Vei, static_cast<float>(1.0 - FMath::Clamp((F.Tid - 0.95) / 0.2, 0.0, 1.0)), false); }
	}
	TegnUlveoyne();
	Daglig.Over(Dagligdag()); if (Slaget) { Krig.Omriss(Striden, [this](FVector2D F) { const FIntPoint Q = Rute(F); for (int32 J = 1; J <= 2; ++J) for (int32 I = -1; I <= 1; ++I) if (const Ting* T = Bygd.Paa(Q.X + I, Q.Y + J); T && T->slag == Slag::Tre) return true; return Skjult(F); }); /* også bak trær, for skogen er tett rundt bygda */ Krig.Over(Striden); }
	// den som står bak et hus eller et lager, vises med omrisset sitt. Den som er valgt, får det i gull
	// Står flere tett bak det samme, får bare én av dem omriss, ellers blir det et rot av streker. Den valgte og den man peker på, får alltid sitt
	Bakhus = 0; TArray<FVector2D> Omrisset; const int32 Pekes1 = Dra == EDra::Ingen ? Pektnaa : 0; for (const bool bViktig : {true, false}) if (Start <= 0.0) for (const Folk& F : Bygd.folk) if (const FVis* V = Med.Contains(F.id) || (F.id == Valgt || F.id == Pekes1) != bViktig ? nullptr : Vis.Find(F.id); V && !V->Bilde.IsEmpty() && Sikt(F.x, F.y) == ESikt::Synlig && !Taarnet(F) && Skjult(V->Sted)) { { FStil I = V->Stil; I.Tone = FLinearColor(1.0f, 1.0f, 1.0f, 0.62f); P->Figur(P->Finn(V->Bilde), V->Bildested, I); } if (!bViktig && FKrigsbilde::Tett(Omrisset, V->Sted)) continue; Omrisset.Add(V->Sted); FStil K = V->Stil; K.Tone = Valgt == F.id ? Farge(Gull) : Farge(Krem); const FFigur& O = P->Finn(V->Bilde + TEXT("_k")); for (const FVector2D& D : {FVector2D(-0.6, 0), FVector2D(0.6, 0), FVector2D(0, -0.6), FVector2D(0, 0.6)}) P->Figur(O, V->Bildested + D, K); ++Bakhus; }
	for (const FFnugg& F : Fnugg) { FStil K; const double A = F.Liv / F.Alt; K.Tone = Gang(F.Tone, F.Alt > 5.0 ? Lys(F.Sted.X, F.Sted.Y) : FLinearColor::White); K.Tone.A *= static_cast<float>(FMath::Min(1.0, A * 2.5)); K.Vinkel = F.Vri * F.Liv; K.Skala = FVector2D(F.Storrelse, F.Storrelse) * (FCString::Strcmp(F.Figur, TEXT("poff")) == 0 ? 0.6 + A * 0.7 : 1.0); P->Figur(F.Figur, F.Sted + FVector2D(F.Alt > 5.0 ? FMath::Sin(F.Liv * 2.0) * 10.0 : 0.0, 0.0), K); }

	FNatur::Tegn(*P, Natur.Luft);
	// luften: lysstråler om dagen, tåke mellom trærne og ildfluer om natten
	if (Dagslys > 0.0) Overalt(16, [&](int32 I, FVector2D O) { const FVector2D S = O + FVector2D(Slump(I, 21) * Luftrute.X, Slump(I, 22) * Luftrute.Y + 80.0); if (!Ser(S)) return; const double Sk = Skygge(S.X, S.Y); FStil K; K.Vinkel = 24.0; K.Skala = FVector2D(0.7 + Slump(I, 23) * 0.9, 1.5); K.Tone = Farge(0xfff0a8, static_cast<float>(Dagslys * Sk * (0.17 + 0.09 * FMath::Sin(Tid * 0.4 + I * 2.3)))); P->Figur(TEXT("straale"), S, K); });
	const double Tk = FMath::Clamp(1.0 - Klokke(Bygd.tikk) / 500.0, 0.0, 1.0) * 0.26 + 0.10; Overalt(28, [&](int32 I, FVector2D O) { const FVector2D S = O + FVector2D(FMath::Fmod(Slump(I, 31) * Luftrute.X + Tid * (5.0 + 6.0 * Slump(I, 32)), Luftrute.X), Slump(I, 33) * Luftrute.Y); if (!Ser(S)) return; FStil K; K.Skala = FVector2D(2.2, 1.4) * (0.8 + Slump(I, 34) * 0.7); K.Tone = Gang(Farge(0xbfe6ee, static_cast<float>((Tk + (Start > 0.0 ? 0.3 : 0.0)) * (0.25 + Skygge(S.X, S.Y)))), Lys(S.X, S.Y)); P->Figur(TEXT("taake"), S, K); });
	// snøfnuggene fyller utsnittet og følger bakken når kameraet flytter seg
	if (Sno > 0.0) for (int32 I = 0; I < 320; ++I)
	{
		const FVector2D W = Halv * 2.0 + 60.0; const double Dyp = Slump(I, 53); const auto Rundt = [](double V, double M, double L) { const double D = FMath::Fmod(V - M, L); return M + (D < 0.0 ? D + L : D) - L * 0.5; };
		const FVector2D S(Rundt(Slump(I, 51) * W.X - Tid * (6.0 + 8.0 * Dyp) + FMath::Sin(Tid * 0.8 + I) * 9.0, Kamera.X, W.X), Rundt(Slump(I, 52) * W.Y + Tid * (24.0 + 30.0 * Dyp), Kamera.Y, W.Y));
		FStil K; K.Skala = FVector2D(1, 1) * (0.35 + 0.5 * Dyp); K.Tone = Klar(FMath::Lerp(Lys(S.X, S.Y), FLinearColor::White, 0.5f), static_cast<float>(Sno * (0.45 + 0.45 * Dyp))); P->Figur(TEXT("snofnugg"), S, K);
	}
	if (Dagslys < 0.6 && Sno < 0.5) Overalt(90, [&](int32 I, FVector2D O) { const FVector2D S = O + FVector2D(Slump(I, 41) * Luftrute.X + FMath::Sin(Tid * 0.5 + I) * 30.0, Slump(I, 42) * Luftrute.Y + FMath::Cos(Tid * 0.4 + I * 3) * 22.0); if (!Ser(S)) return; const float A = static_cast<float>(FMath::Max(0.0, FMath::Sin(Tid * 1.4 + I * 2.7)) * (1.0 - Dagslys / 0.6)); FStil K; K.Skala = FVector2D(0.14, 0.14); K.Tone = Farge(0xd8ff7a, A * 0.8f); P->Figur(TEXT("glod"), S, K); K.Skala = FVector2D(0.6, 0.6); K.Tone = Farge(0xf6ffd0, A); P->Figur(TEXT("prikk"), S, K); });
	TegnSandstorm(Halv);
	TegnTaake(FMath::Clamp(Tid - Sisttegnet, 0.0, 0.1)); Sisttegnet = Tid;
	if (Start > 0.0) { Bobler.Reset(); return; }

	// det folk sier til hverandre, se Kjerne/Replikk.h. Bare én boble om gangen, så det kan leses: den som betyr mest av dem som er i bildet
	if (!Aandtenker()) // da er det tankene om tegnet som skal leses
	{
		const int32 Tur = static_cast<int32>(Tid / 2.4); const replikk::Ord* Best = nullptr; const Folk* Hvem = nullptr;
		for (const Folk& F : Bygd.folk) if (const Folk* M = replikk::Snakker(Bygd, F); M && (Tur + (F.id < M->id ? 1 : 0)) % 2 == 0)
			if (const FVis* V = Vis.Find(F.id); V && FMath::Abs(V->Sted.X - Kamera.X) < Halv.X && FMath::Abs(V->Sted.Y - Kamera.Y) < Halv.Y && Sikt(F.x, F.y) == ESikt::Synlig) if (const replikk::Ord* O = Praten.Si(Bygd, F, Tur); O && (!Best || O->vekt > Best->vekt)) { Best = O; Hvem = &F; }
		if (Best) Bobler.Add({UTF8_TO_TCHAR(Best->tekst.c_str()), Vis[Hvem->id].Sted - FVector2D(0, Hvem->barn ? 44 : 53), Farge(Best->vondt() ? 0xffc4b0 : Krem), Best->kjaert() ? HJERTE : -1});
	}

	// hva de sier, og hva de fikk tak i. Pekes det på noen, vises familien med navn og hjerte
	TSet<int32> Sagt; // står flere stille av samme grunn, sier bare den første det. Resten står i panelet Stuck
	const int32 Midtpunkt = Valgt ? Valgt : Dra == EDra::Ingen ? Pektnaa : 0; const Folk* Fokus = Midtpunkt ? Bygd.Finn(Midtpunkt) : nullptr;
	for (const Folk& F : Bygd.folk)
	{
		const FVis* V = Med.Contains(F.id) ? nullptr : Vis.Find(F.id); if (!V || (Valgt == F.id && !Alt()) || Sikt(F.x, F.y) != ESikt::Synlig) continue; // panelet sier det samme om den som er valgt
		const bool bHover = Dra == EDra::Ingen && Pektnaa == F.id, bVenter = F.plan.gjor == Gjor::Ingenting && F.grunn != Grunn::Ingen && F.fritid != Fritid::Prat; const FVector2D Over = V->Sted - FVector2D(0, (F.fritid == Fritid::Sitt && F.steg == 0 && F.plan.gjor == Gjor::Ingenting ? 47 : 53) - (F.barn ? 9 : 0) - FMath::Sin(Tid * 3.0 + F.id) * 1.5);
		// til vanlig bare små tegn: ! mangler noe. Den som bare har fri, sier ingenting. Teksten kommer når man peker
		if (FString Tanken; !bHover) if (FLinearColor Tone; Aandtanke(F.id, Tanken, Tone)) { Bobler.Add({Tanken, Over, Tone}); continue; } // de så et tegn fra ånden
		if (Alt()) { const FYrke* Y = Yrke(F.jobb); Bobler.Add({FString(UTF8_TO_TCHAR(F.navn.c_str())) + TEXT(": ") + (F.barn && !Bygd::Ung(F) ? TEXT("Child") : Y ? Y->Navn : TEXT("Free")), Over, F.barn && !Bygd::Ung(F) ? Farge(0xff9ab8) : Y ? Farge(Grupper[Y->Gruppe].Farge) : Farge(Gull)}); continue; }
		if (bHover) { const FString Navn(UTF8_TO_TCHAR(F.navn.c_str())); Bobler.Add({KortUnder(Mus) == F.id ? Navn : Navn + TEXT(" - ") + UTF8_TO_TCHAR(Bygd.Gjoremaal(F).c_str()), Over, Farge(Morkt)}); continue; }
		if (Fokus && Familie(*Fokus, F)) { Bobler.Add({UTF8_TO_TCHAR(F.navn.c_str()), Over, Farge(Krem), HJERTE}); continue; }
		if (F.kald()) { Bobler.Add({TEXT(""), Over, Farge(0xcfe6ff), KALDT}); continue; }
		if (!bVenter || Sagt.Contains(static_cast<int32>(F.grunn))) continue;
		const int32 Jobbvare = F.jobb == Jobb::Gruve ? STEIN : F.jobb == Jobb::Fiske ? FISK : F.jobb == Jobb::Dyrk ? KAAL : VED;
		switch (F.grunn)
		{
		case Grunn::ManglerVed: Bobler.Add({TEXT("!"), Over, Farge(Krem), VED}); break;
		case Grunn::ManglerStein: Bobler.Add({TEXT("!"), Over, Farge(Krem), STEIN}); break;
		case Grunn::FulltLager: Bobler.Add({TEXT("Full"), Over, Farge(Krem), Jobbvare}); break;
		case Grunn::TrengerOppgave: case Grunn::ForKaldt: case Grunn::Vokser: case Grunn::Opptatt: case Grunn::IngenTomt: case Grunn::IngentingAaBaere: case Grunn::Leker: case Grunn::VenterNatt: case Grunn::IngenSyke: case Grunn::Uvaer: break;
		default: Bobler.Add({TEXT("!"), Over, Farge(Rodt)}); break;
		}
		Sagt.Add(static_cast<int32>(F.grunn));
	}
	// bobler som ville dekket hverandre, stables oppover. Den som ville havnet bak en beskjed, står rett under beskjeden i stedet (sak 174)
	Bobler.Sort([](const FBoble& A, const FBoble& B) { return A.Over.Y != B.Over.Y ? A.Over.Y > B.Over.Y : A.Over.X < B.Over.X; }); TArray<FBox2D> Opptatt;
	for (const FMeldeboks& M : Meldebokser()) { const FBoks& B = M.Boks; Opptatt.Add(FBox2D(TilVerden((B.Sted - 3.0) * Flateskala()), TilVerden((B.Sted + B.Str + 3.0) * Flateskala()))); } const int32 Beskjeder = Opptatt.Num();
	for (FBoble& O : Bobler) { const double H = P->Bredde(O.Ord) * 0.5 + (O.Ikon >= 0 ? 15.5 : 8.0); FVector2D Pl = O.Over; bool bNed = false; for (int32 I = 0; I < 12; ++I) { bool bDekker = false; for (int32 K = 0; K < Opptatt.Num(); ++K) if (const FBox2D& A = Opptatt[K]; Pl.X + H > A.Min.X && Pl.X - H < A.Max.X && Pl.Y > A.Min.Y && Pl.Y - 22.0 < A.Max.Y) { bNed |= K < Beskjeder; Pl.Y = bNed ? A.Max.Y + 23.0 : A.Min.Y - 1.0; bDekker = true; } if (!bDekker) break; } Opptatt.Add(FBox2D(Pl - FVector2D(H, 22.0), Pl + FVector2D(H, 0.0))); O.Over = Pl; Boble(O.Ord, Pl, O.Tone, O.Ikon); }
	for (const FOppsprett& O : Oppsprett) { const double Y = -26.0 * (1.0 - FMath::Exp(-O.Tid * 4.0)), S = 1.0 + 0.5 * FMath::Exp(-O.Tid * 9.0); const float A = static_cast<float>(FMath::Clamp((1.3 - O.Tid) * 3.0, 0.0, 1.0)); FStil K; K.Tone.A = A; if (O.Vare >= 0) P->Figur(Varefigur[O.Vare], O.Sted + FVector2D(14, Y + 13), K); P->Tekst(O.Tekst, O.Sted + FVector2D(O.Vare >= 0 ? -8 : 0, Y), Farge(Gull, A), S, 0.5); }

	// det man peker på mens noen er valgt: ring rundt, og hva et klikk vil bety
	if (const Jobb J = Bygd.JobbPaa(Maal.X, Maal.Y); Valgt && J != Jobb::Ingen)
	{
		FVector2D Mt = (FVector2D(Maal.X, Maal.Y) + 0.5) * R, St(1, 1); if (const Ting* T = Bygd.Paa(Maal.X, Maal.Y)) { Mt = FVector2D(T->x + T->b * 0.5, T->y + T->h * 0.5) * R; St = FVector2D(T->b, T->h); }
		FStil K; K.Skala = St * (1.0 + 0.06 * FMath::Sin(Tid * 8.0)); K.Tone = Farge(Gull); P->Figur(TEXT("ring"), Mt, K);
		Skilt(UTF8_TO_TCHAR(Bygd::Tekst(J)), TilVerden(Mus) - FVector2D(0, 8) * Skiltskala(), Farge(Jobbfarge[static_cast<int32>(J)]));
	}
	else if (!Valgt && Dra == EDra::Ingen && !Pektnaa) if (const FIntPoint Q1 = Rute(TilVerden(Mus)); const Ting* T = Bygd.Paa(Q1.X, Q1.Y)) if (T->slag == Slag::Sted) if (const auto I = Bygd.steder.poster.find(T->mengde); I != Bygd.steder.poster.end()) Skilt(UTF8_TO_TCHAR(steder::Navn(I->second.sted.slag)), TilVerden(Mus) - FVector2D(0, 8) * Skiltskala(), Farge(Gull));
	TegnValgtjorde(); if (const Ting* H = Hytta()) TegnSirkel(H->slag, H->x, H->y);
	TegnOmraade(); TegnAandtegn();
	if (Dra == EDra::Bygg)
	{
		const FIntPoint Q1 = Byggested(DraSlag, Mus); TegnSirkel(DraSlag, Q1.X, Q1.Y); int B, H; Bygd::Storrelse(DraSlag, B, H); const bool bAaker = DraSlag == Slag::Aaker; bool bNoe = false; Byggfeil Hvorfor = Byggfeil::Opptatt;
		if (bAaker) { for (int32 I = 0; I < 6; ++I) { const int32 X = Q1.X + I % 3, Y = Q1.Y + I / 3; const Byggfeil Galt = Bygd.Hindring(DraSlag, X, Y); const bool bOk = Galt == Byggfeil::Ingen; bNoe |= bOk; if (Galt != Byggfeil::Opptatt) Hvorfor = Galt; FStil K; K.Tone = bOk ? FLinearColor(0.8f, 1.0f, 0.8f, 0.9f) : FLinearColor(1.0f, 0.3f, 0.3f, 0.5f); aaker::Rute(*P, X, Y, aaker::EJord::Torr, Sno > 0.5, K); } B = 3; H = 2; }
		else if (DraSlag == Slag::Brygge) { Hvorfor = Bygd.Hindring(DraSlag, Q1.X, Q1.Y); bNoe = Hvorfor == Byggfeil::Ingen; FStil K; K.Tone = bNoe ? FLinearColor(0.8f, 1.0f, 0.8f, 0.85f) : FLinearColor(1.0f, 0.4f, 0.4f, 0.6f); TegnBryggeonske(Q1); FBryggeflate::TegnOmriss(*P, Q1.X, Q1.Y, Bygd.Bryggeside(Q1.X, Q1.Y), K); }
		else { Hvorfor = Bygd.Hindring(DraSlag, Q1.X, Q1.Y); bNoe = Hvorfor == Byggfeil::Ingen; for (int32 Y = 0; Y < H; ++Y) for (int32 X = 0; X < B; ++X) { const bool bOk = Hvorfor != Byggfeil::Stenger && Hvorfor != Byggfeil::IngenVei && !Bygd.Grav(Q1.X + X, Q1.Y + Y) && !Bygd.Veifast(Q1.X + X, Q1.Y + Y) && Bygd.Fri(Q1.X + X, Q1.Y + Y) && !(Landet(Q1.X + X, Q1.Y + Y) & FLand::VAD) && (!Bygd.Paa(Q1.X + X, Q1.Y + Y) || Bygd.Paa(Q1.X + X, Q1.Y + Y)->slag == Slag::Spire); P->Flate(FVector2D(Q1.X + X, Q1.Y + Y) * R + 1.0, FVector2D(R - 2, R - 2), bOk ? Farge(Gront, 0.5f) : Farge(Rodt, 0.6f)); } FStil K; if (DraSlag == Slag::Hus || DraSlag == Slag::Skole) K.Skala = FVector2D(HS, HS); K.Tone = bNoe ? FLinearColor(1, 1, 1, 0.8f) : FLinearColor(1.0f, 0.5f, 0.5f, 0.6f); TegnBygning(DraSlag, false, FVector2D(Q1.X + B * 0.5, Q1.Y + H) * R - FVector2D(0, 4), K); }
		if (!bNoe) Skilt(Hvorfor != Byggfeil::Opptatt ? FString(UTF8_TO_TCHAR(Bygd::Tekst(Hvorfor))) : FString(TEXT("Needs open ground")), FVector2D(Q1.X + B * 0.5, Q1.Y) * R - FVector2D(0, bAaker ? 6 : 76), Farge(Rodt));
	}
}

