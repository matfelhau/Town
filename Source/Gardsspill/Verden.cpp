// Verdenen under flaten: bakken, lyset, trærne, bygningene og folkene
#include "Tegnehjelp.h"
#include "Aakertegn.h"
#include "Natur.h"
#include "Husbilde.h"

using namespace gard;
using namespace tegning;

namespace
{
// hvor høyre skulder er på hver figur, regnet fra føttene. Hånden følger armen i bildene _f og _o fra skog.js
FVector2D Skulder(const FString& N) { return N.StartsWith(TEXT("@")) ? (N.EndsWith(TEXT("c")) ? FVector2D(2, -23) : FVector2D(7, -31)) : N == TEXT("ida") ? FVector2D(8, -34) : N == TEXT("bo") ? FVector2D(15, -35) : N == TEXT("ned") ? FVector2D(7, -33) : N == TEXT("ada") ? FVector2D(4, -33) : N.StartsWith(TEXT("barn")) ? FVector2D(4, -25) : FVector2D(8, -31); }

// Hvilke trær, steiner og småting som hører til hvert biom. Bildene kommer fra skog.js og biomtraer.js
enum class EForm : uint8 { Gran, Lauv, Hel }; // fire lag oppå hverandre, sju klaser på en stamme, eller ett helt bilde
struct FSort { const TCHAR* Navn; EForm Form; const TCHAR* Stamme; double Andel; FVector2D Maal = FVector2D(1, 1); }; // Maal: bredde og høyde mot et vanlig tre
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
		{{TEXT("dodtre0"), EForm::Hel, nullptr, 0.5, FVector2D(1.0, 0.75)}, {TEXT("dodtre1"), EForm::Hel, nullptr, 0.5, FVector2D(1.0, 0.75)}},
		{{TEXT("kjempetre0"), EForm::Hel, nullptr, 0.09, FVector2D(2.2, 1.8)}, {TEXT("kjempetre1"), EForm::Hel, nullptr, 0.09, FVector2D(2.2, 1.8)}, Med(GRAN, 0.32), Med(Eik, 0.3), {TEXT("storsopp0"), EForm::Hel, nullptr, 0.1, FVector2D(1.0, 0.7)}, {TEXT("storsopp1"), EForm::Hel, nullptr, 0.1, FVector2D(0.8, 0.5)}},
		{{TEXT("saguaro0"), EForm::Hel, nullptr, 0.35, FVector2D(0.8, 1.0)}, {TEXT("saguaro1"), EForm::Hel, nullptr, 0.35, FVector2D(0.8, 1.0)}, {TEXT("saguaro2"), EForm::Hel, nullptr, 0.3, FVector2D(0.7, 0.8)}},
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
bergform::Farge Bergfarge(Biom B) { return B == Biom::Kloft ? bergform::Farge::Rod : B == Biom::Aske ? bergform::Farge::Svart : B == Biom::Tundra ? bergform::Farge::Is : bergform::Farge::Graa; }
const TCHAR* Sandfigur(int32 Fro) { static const TCHAR* S[] = {TEXT("sandstein0"), TEXT("sandstein4"), TEXT("sandstein1"), TEXT("sandstein2"), TEXT("sandstein3")}; return S[Fro % 5]; } // i ørkenen ligger bergene enkeltvis
const TCHAR* Smaatt(Biom B, double A) // A er fra 0 til 1
{
	static const TArray<const TCHAR*> Alle[ALLE_BIOMER] = {
		{TEXT("gress0"), TEXT("gress1"), TEXT("gress2"), TEXT("gress3"), TEXT("gress1"), TEXT("bregne0"), TEXT("bregne1"), TEXT("gress2"), TEXT("sopp"), TEXT("gress0")},
		{TEXT("gress1"), TEXT("gress2"), TEXT("gress1"), TEXT("gress3")},
		{TEXT("gress0"), TEXT("bregne1"), TEXT("gress0")},
		{TEXT("landsiv0"), TEXT("sopp"), TEXT("bregne0"), TEXT("landsiv1"), TEXT("landsiv2")},
		{TEXT("lovhaug"), TEXT("gress2"), TEXT("kantarell"), TEXT("gress2"), TEXT("gress1"), TEXT("bregne0"), TEXT("gress2"), TEXT("hassel")},
		{TEXT("strandgress0"), TEXT("strandgress1"), TEXT("strandgress0"), TEXT("tindved"), TEXT("strandgress1"), TEXT("strandgress0"), TEXT("nype"), TEXT("strandgress1")},
		{TEXT("vier"), TEXT("myrull"), TEXT("lyng"), TEXT("lyng"), TEXT("myrull")},
		{TEXT("gress2"), TEXT("bladhaug"), TEXT("gress1"), TEXT("gress1"), TEXT("rosenbusk")},
		{TEXT("kaktus2"), TEXT("torrgress"), TEXT("rullebusk"), TEXT("torrgress"), TEXT("torrgress"), TEXT("tornbusk"), TEXT("torrgress")},
		{TEXT("askegress"), TEXT("askegress"), TEXT("forkullet"), TEXT("askegress")},
		{TEXT("bregne0"), TEXT("bregne1"), TEXT("lyssopp"), TEXT("sopp"), TEXT("bregne0"), TEXT("gress1")},
		{TEXT("sandgress0"), TEXT("opuntia"), TEXT("orkenbusk"), TEXT("agave"), TEXT("sandgress1"), TEXT("opuntia"), TEXT("tonnekaktus"), TEXT("orkenbusk"), TEXT("agave"), TEXT("tonnekaktus")}};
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
	return L;
}

FLinearColor ASkog::Lys(double X, double Y) const
{
	FLinearColor L = Daglys; const float S = static_cast<float>(Skygge(X, Y)); L = Gang(L, FMath::Lerp(FLinearColor(1, 1, 1), FLinearColor(0.60f, 0.70f, 0.82f), FMath::Clamp(S * 1.15f, 0.0f, 1.0f)));
	for (const FLampe& Q : Lamper) { const double A = FVector2D::Distance(FVector2D(X, (Y - Q.Sted.Y) * 1.25 + Q.Sted.Y), Q.Sted) / Q.Radius; if (A < 1.0) { const float W = static_cast<float>(FMath::Square(1.0 - A)) * Q.Styrke; L.R += W * 0.95f; L.G += W * 0.62f; L.B += W * 0.22f; } }
	L.A = 1.0f; return L.GetClamped(0.0f, 1.0f);
}

FVector2D ASkog::Tremaal(Biom B, int32 Fro) { return Sorten(B, Fro).Maal; }

Biom ASkog::Planteart(int32 X, int32 Y) const
{
	// hver plante ser etter i en rute i nærheten, oftest like ved, så artene går over i hverandre
	const double A = Slump(X + 301, Y + 17) + Slump(X + 53, Y + 409) - 1.0, B = Slump(X + 211, Y + 131) + Slump(X + 19, Y + 503) - 1.0;
	const Biom Svar = static_cast<Biom>(Landet(X + FMath::RoundToInt32(A * 5.0), Y + FMath::RoundToInt32(B * 5.0)) & FLand::BIOM); return Svar == Biom::Orken && Oase(X, Y) ? PALMELAND : Svar;
}
bool ASkog::Oase(int32 X, int32 Y) const { for (int32 J = -gard::OASE; J <= gard::OASE; ++J) for (int32 I = -gard::OASE; I <= gard::OASE; ++I) if (Landet(X + I, Y + J) & (FLand::VANN | FLand::VAD)) return true; return false; } // se OASE i Kart.h

// Det lille som vokser i ørkenen, eller nullptr. Hver plante har sanden rundt seg for seg selv: tre ruter til den neste, og god plass til alt som er stort.
// Figurene rekker høyere enn ruten sin, så det som står foran, må være lenger unna enn det som står bak
const TCHAR* ASkog::Orkenplante(int32 X, int32 Y) const
{
	const auto Kast = [](int32 I, int32 J) { return Slump(I * 3 + 7, J * 7 + 11); }; const double Her = Kast(X, Y), A = Slump(X + 11, Y * 3);
	if (Oase(X, Y)) return Her < 0.3 || (X >= 0 && Y >= 0 && X < Bygd.B && Y < Bygd.H && Bygd.Paa(X, Y)) ? nullptr : A < 0.4 ? TEXT("gress2") : A < 0.68 ? TEXT("gress3") : A < 0.76 ? TEXT("bregne0") : A < 0.86 ? TEXT("v_akeleie1") : TEXT("gress1"); // ved vannet er det gress nesten overalt
	if (Her < 0.8) return nullptr; for (int32 J = -2; J <= 2; ++J) for (int32 I = -2; I <= 2; ++I) if ((I || J) && Kast(X + I, Y + J) > Her) return nullptr;
	for (int32 J = -2; J <= 4; ++J) for (int32 I = -3; I <= 3; ++I) if (const Ting* T = X + I >= 0 && Y + J >= 0 && X + I < Bygd.B && Y + J < Bygd.H ? Bygd.Paa(X + I, Y + J) : nullptr) if (T->slag == Slag::Berg || T->slag == Slag::Sted || (FMath::Abs(I) < 3 && T->slag != Slag::Spire)) return nullptr;
	return A < 0.03 ? TEXT("hodeskalle") : Smaatt(Biom::Orken, Slump(X + 13, Y * 5));
}

void ASkog::TegnTre(FVector2D Fot, int32 Fro, Biom Biomet, double Rist, double Vinkel, float Dekning, bool bSkygge)
{
	const FSort& Sort = Sorten(Biomet, Fro); const FDeler& Kr = Delene(P, Sort); const double B = Slump(Fro, 2), S = 1.0 + (Sort.Maal.Y > 1.5 ? 0.1 : 0.3) * Slump(Fro, 3), Vind = FMath::Sin(Tid * 0.9 + Fot.X * 0.012 + Fot.Y * 0.006) * 2.4 + FMath::Sin(Tid * 2.3 + Fot.X * 0.03) * 0.9; const FLinearColor L = Klar(Lys(Fot.X, Fot.Y), Dekning);
	const bool bV = Sno > 0.15 + 0.7 * Slump(Fro, 9); // trærne får snø litt etter hvert
	FStil Q; if (bSkygge) { Q.Skala = FVector2D(1.5 * S, 1.3 * S) * Sort.Maal.X; Q.Tone = FLinearColor(1, 1, 1, 0.42f * Dekning); P->Figur(TEXT("skygge"), Fot + FVector2D(8, 0), Q); }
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

void ASkog::TegnTing(const Ting& T)
{
	const FVector2D Fot((T.x + T.b * 0.5) * R, (T.y + T.h) * R - 4.0); const FLinearColor L = Lys(Fot.X, Fot.Y); FStil S; S.Tone = L; const int32 Fro = T.x * 131 + T.y * 17;
	const bool bJobb = Arbeid.Contains(T.id);
	const double Slag1 = FMath::Fmod(Tid * 1.7, 1.0), Rist = bJobb && Fart > 0 && !bMeny ? FMath::Exp(-Slag1 * 5.0) * FMath::Sin(Slag1 * 40.0) * 5.0 : 0.0;
	const bool bV = Sno > 0.15 + 0.7 * Slump(Fro, 9);
	const auto Skyg = [&](double B, double H, float A) { FStil K; K.Skala = FVector2D(B, H); K.Tone = FLinearColor(1, 1, 1, A); P->Figur(TEXT("skygge"), Fot, K); };
	switch (T.slag)
	{
	case Slag::Tre:
	{
		// trær foran folk og hytter blir gjennomsiktige, så ingen blir borte i skogen
		const FVector2D F = Trefot(T), M = Tremaal(Planteart(T.x, T.y), Fro); double D = 1.0;
		for (const FVector2D& V : Synlige) { const double X = FMath::Abs(V.X - F.X) / (50.0 * M.X), Y = (F.Y - V.Y) / (112.0 * M.Y); if (Y > -0.02) D = FMath::Min(D, FMath::Clamp(FMath::Max(X, Y) * 3.0 - 2.0, 0.0, 1.0)); }
		// og de slipper fram jorder, tomter og hauger rett bak seg, og stein litt mindre
		for (int32 J = 1; J < 4; ++J) for (int32 I = -1; I < 2; ++I) if (const Ting* B = Bygd.Paa(T.x + I, T.y - J)) if (B->slag == Slag::Aaker || B->slag == Slag::Tomt || B->slag == Slag::Haug) D = FMath::Min(D, 0.12); else if (B->slag == Slag::Berg) D = FMath::Min(D, 0.45);
		const bool bMaal = Maal == FIntPoint(T.x, T.y);
		TegnTre(F, Fro, Planteart(T.x, T.y), Rist + (bMaal ? FMath::Sin(Tid * 22.0) * 1.5 : 0.0), 0.0, static_cast<float>(0.28 + 0.72 * D), true); break;
	}
	case Slag::Spire: Skyg(0.6, 0.6, 0.3f); P->Figur(TEXT("stubbe"), bV, Fot, S); break;
	case Slag::Berg: Skyg(1.1, 1.0, 0.4f); S.Skala = FVector2D(0.86, 0.8 + 0.12 * FMath::Min(T.mengde, 40) / 40.0) * (0.86 + 0.42 * Slump(Fro, 5)); // ulike og litt skjeve, så de ikke ser ut som ruter
	 S.bSpeil = Slump(Fro, 2) > 0.5; P->Figur(Sandfigur(Fro), bV, Fot + FVector2D(Rist * 0.4 + (Slump(Fro, 6) - 0.5) * 14.0, -6.0 * Slump(Fro, 7)), S); break;
	case Slag::Haug: { int32 N = 0; Skyg(0.7, 0.7, 0.3f); for (int32 V = 0; V < VARER; ++V) for (int32 I = 0; I < FMath::Min(5, (T.varer[V] + 1) / 2); ++I, ++N) P->Figur(Varefigur[V], Fot + FVector2D((N % 3 - 1) * 9.0 + (N / 3 % 2) * 4.0, -(N / 3) * 6.0), S); break; }
	case Slag::Lager:
	{
		Skyg(2.3, 1.2, 0.4f); P->Figur(TEXT("lager"), bV, Fot, S); FStil K; K.Tone = L; K.Skala = FVector2D(0.92, 0.92);
		for (int32 V = 0; V < VARER; ++V) for (int32 I = 0; I < FMath::Min(20, FMath::CeilToInt(20.0 * FMath::Sqrt(static_cast<double>(T.varer[V]) / Bygd::Rom()))); ++I) P->Figur(Varefigur[V], Fot + FVector2D(-33.0 + V * 66.0 / (VARER - 1) + (I % 2) * 8.0 - 4.0, -12.0 - (I / 2) * 6.0), K);
		break;
	}
	case Slag::Sted:
	{
		static const TCHAR* const Bilde[] = {TEXT("sted_bier"), TEXT("sted_vrak"), TEXT("sted_skute"), TEXT("sted_knokler"), TEXT("sted_kilde"), TEXT("sted_krystaller"), TEXT("sted_drivgods")}; static_assert(UE_ARRAY_COUNT(Bilde) == steder::SLAG);
		const auto I = Bygd.steder.poster.find(T.mengde); if (I == Bygd.steder.poster.end()) break;
		const steder::Slag Hva = I->second.sted.slag; Skyg(T.b * 0.8, 0.7 + 0.25 * T.h, 0.35f); if (Hva == steder::Slag::Krystaller) S.Tone = FMath::Lerp(L, FLinearColor::White, 0.6f); P->Figur(Bilde[static_cast<int32>(Hva)], bV, Fot, S);
		if (Hva == steder::Slag::Krystaller) { FStil G; const float Puls = static_cast<float>(0.5 + 0.12 * FMath::Sin(Tid * 1.3 + Fro)); G.Skala = FVector2D(1.9, 1.5); G.Tone = Farge(0xa89cff, Puls * (Klokke(Bygd.tikk) > 1230.0 ? 0.7f : 0.3f)); P->Figur(TEXT("glod"), Fot - FVector2D(0, 36), G); } // lyser i mørket
		if (Hva == steder::Slag::Kilde) for (int32 K = 0; K < 5; ++K) { const double Q = FMath::Fmod(Tid * 0.22 + K * 0.2, 1.0); FStil G; G.Skala = FVector2D(0.35 + 0.35 * Q, 0.4 + 0.5 * Q); G.Tone = FLinearColor(1, 1, 1, static_cast<float>(0.5 * FMath::Sin(Q * UE_DOUBLE_PI))); P->Figur(TEXT("taake"), Fot + FVector2D((K * 2 % 5 - 2) * 13.0 + FMath::Sin(Tid * 0.7 + K) * 4.0, -26.0 - Q * 46.0), G); } // damp
		break;
	}
	case Slag::Sankerhytte: case Slag::Skogvokterhytte: Skyg(2.4, 1.3, 0.4f); P->Figur(Byggbilde(T.slag), bV, Fot, S); TegnHyttevarer(T, Fot, S); break;
	case Slag::Plante: { const bool bStor = T.mengde * 2 >= tall::TRE_VOKSER; Skyg(bStor ? 0.7 : 0.4, 0.5, 0.3f); S.Svai = FMath::Sin(Tid * 1.4 + T.x) * 1.2; P->Figur(bStor ? TEXT("plante1") : TEXT("plante0"), bV, Fot, S); break; }
	case Slag::Hus: Skyg(0.9 * T.b, 1.9, 0.45f); Tegnhus(T, L); break;
	case Slag::Tomt:
	{
		int32 V = 0, St = 0; Bygd::Pris(T.blir, V, St); const TCHAR* N = Byggbilde(T.blir); const double Alt = Bygd.Trengs(T).arbeid, Gjort = 1.0 - T.arbeid / Alt;
		const FVector2D H(T.x * R + 3, T.y * R + 3), B(T.b * R - 6, T.h * R - 6); P->Flate(H, B, Gang(Farge(0x5a3a2c, 0.75f), L)); for (int32 I = 0; I < 4; ++I) P->Figur(TEXT("stake"), H + FVector2D(I % 2 ? B.X : 0, I / 2 ? B.Y : 6), S); P->Flate(H - FVector2D(0, 6), FVector2D(B.X, 1.5), Gang(Farge(0xf1e4c3), L)); P->Flate(H + FVector2D(0, B.Y - 12), FVector2D(B.X, 1.5), Gang(Farge(0xf1e4c3), L));
		FStil K; if (T.blir == Slag::Hus) K.Skala = FVector2D(HS, HS); K.Tone = Klar(L, 0.16f); P->Figur(N, Fot, K); if (Gjort > 0.0) { K.Tone = L; K.Topp = static_cast<float>(1.0 - Gjort); P->Figur(N, Fot + FVector2D(Rist * 0.2, 0), K); } // reiser seg nedenfra
		if (Gjort <= 0.0) { for (int32 I = 0; I < T.varer[VED]; ++I) P->Figur(TEXT("i_0"), H + FVector2D(18 + (I % 2) * 22.0, B.Y - 8 - (I / 2) * 6.0), S); for (int32 I = 0; I < T.varer[STEIN]; ++I) P->Figur(TEXT("i_1"), H + FVector2D(B.X - 14 - (I % 2) * 18.0, B.Y - 8 - (I / 2) * 8.0), S); }
		break;
	}
	case Slag::Baal:
	{
		if (!Slukket(T)) S.Tone = FLinearColor::White; P->Figur(TEXT("baal"), bV, Fot, S); if (Slukket(T)) break; FStil G; G.Skala = FVector2D(1.6, 1.2); G.Tone = Farge(0xff9a3c, 0.32f); P->Figur(TEXT("glod"), Fot - FVector2D(0, 20), G);
		const uint32 F[] = {0, 1, 2}; for (const uint32 I : F) for (int32 J = -1; J < 2; ++J) { FStil K; const double Fa = Tid * (9.0 + I * 2.0) + J * 2.1 + I; K.Skala = FVector2D(0.62 + 0.08 * FMath::Sin(Fa), (J ? 0.62 : 1.0) * (0.95 + 0.18 * FMath::Sin(Fa * 1.3))); K.Svai = FMath::Sin(Fa * 0.7) * 4.0; P->Figur(*FString::Printf(TEXT("flamme%d"), I), Fot + FVector2D(J * 9.0, -8 + I * 1.0), K); }
		break;
	}
	case Slag::Aaker:
	{
		if (!T.saadd) break;
		const bool bModen = T.mengde >= Bygd::Moden(); const int32 Trinn = aaker::Stadium(static_cast<double>(T.mengde) / Bygd::Moden()); if (Trinn > 1) S.Svai = FMath::Sin(Tid * 1.6 + T.x) * (Trinn > 3 ? 1.0 : 1.6); if (bModen) S.Skala = FVector2D(1.0, 1.0 + 0.03 * FMath::Sin(Tid * 3.0 + T.x * 2)); aaker::Plante(*P, T.x, T.y, Trinn, bV, Fot + FVector2D(0, 2), S);
		if (bModen && Slump(T.x, static_cast<int32>(Tid * 2.0) + T.y) > 0.9) P->Figur(TEXT("prikk"), Fot + FVector2D(6, -26));
		break;
	}
	}
}

FDagligbilde::FNaa ASkog::Dagligdag()
{
	return {P, &Bygd, Tid, Bygd.Tid() == Aarstid::Vinter, [this](double X, double Y) { return Lys(X, Y); }, [this](int32 Id) -> const FVector2D* { const FVis* O = Vis.Find(Id); return O ? &O->Sted : nullptr; }};
}

void ASkog::TegnFolk(const Folk& F, FVis& V)
{
	const FString Vesen = UTF8_TO_TCHAR(F.figur.c_str()); // måten å gå, prate og bruke fritiden på
	V.Bilde.Reset(); const bool bSover = F.plan.gjor == Gjor::Sov && F.bane.empty() && F.steg == 0, bGaar = F.steg > 0 && Fart > 0;
	if (bSover && Bygd.ting.count(F.plan.maal) && Bygd.ting[F.plan.maal].slag == Slag::Hus) return; // ligger inne i huset
	const FVector2D Fot = V.Sted; FLinearColor L = Lys(Fot.X, Fot.Y); L = FMath::Lerp(L, FLinearColor::White, 0.18f); L.A = 1.0f; FStil S; S.Tone = L; S.bSpeil = V.bSpeil;
	if (F.kald()) S.Tone = L = Gang(L, FLinearColor(0.72f, 0.88f, 1.0f)); // blå av kulde
	if (Valgt == F.id) { FStil K; const double Q = 1.0 + 0.05 * FMath::Sin(Tid * 6.0); K.Skala = FVector2D(1.05, 0.6) * Q; K.Tone = Farge(Gull); P->Figur(TEXT("ring"), Fot, K); }
	if (!bSover && Start <= 0.0 && F.antall == 0 && V.Vaakn <= 0.0) if (FDagligbilde::FHvem H = Daglig.Finn(Dagligdag(), F, V.bSpeil); H.Gjor != FDagligbilde::EGjor::Ingen)
	{
		H.bPekt = Dra == EDra::Ingen && Pekt() == F.id; const FDagligbilde::FKropp K = FDagligbilde::Tegn(Dagligdag(), H, V.Figur); if (bTest && !K.Bilde.IsEmpty()) Brukt.Add(K.Bilde); V.Bilde = K.Bilde; V.Bildested = K.Sted; V.Stil = K.Stil; return;
	}
	{ FStil K; K.Skala = FVector2D(0.6, 0.5); K.Tone = FLinearColor(1, 1, 1, 0.4f); P->Figur(TEXT("skygge"), Fot, K); }
	const bool bHover = Dra == EDra::Ingen && Start <= 0.0 && Pekt() == F.id, bStille = F.bane.empty() && F.steg == 0, bFri = (F.plan.gjor == Gjor::Ingenting || F.plan.gjor == Gjor::Dekk) && bStille, bMot = V.bSpeil;
	const double Puls = Tid + F.id * 1.7, Blunk = FMath::Fmod(Puls, 3.9); double Y = 0.0, Vinkel = 0.0; FVector2D Sk(1, 1); const TCHAR* Bilde = Blunk < 0.13 || (Blunk > 0.3 && Blunk < 0.4 && F.id % 2) ? TEXT("_b") : TEXT("");
	const auto Vis1 = [&](const TCHAR* E) { const FString N = TEXT("f_") + V.Figur + E; if (bTest) Brukt.Add(N); S.Skala = Sk * FS; V.Bilde = N; V.Bildested = Fot + FVector2D(0, Y * FS); V.Stil = S; P->Figur(*N, V.Bildested, S); };
	const TCHAR* Redskap = nullptr; double Sving = 0.0; const double St = FMath::Fmod(Tid * 1.7 + F.id * 0.37, 1.0); bool bMat = false;
	if (bSover || Start > 4.5)
	{
		S.Vinkel = bMot ? 84.0 : -84.0; S.Skala = FVector2D(1.0 + 0.025 * FMath::Sin(Tid * 1.6 + F.id), 1.0) * FS; const FString N = TEXT("f_") + V.Figur + TEXT("_b"); if (bTest) Brukt.Add(N); V.Bilde = N; V.Bildested = Fot + FVector2D(bMot ? -34 : 34, -10) * FS; V.Stil = S; P->Figur(*N, V.Bildested, S);
		for (int32 I = 0; I < 2; ++I) { const double Q = FMath::Fmod(Tid * 0.45 + F.id * 0.3 + I * 0.5, 1.0); P->Tekst(TEXT("z"), Fot + FVector2D((bMot ? 18 : -18) + Q * 10.0, -20 - Q * 22.0), Farge(0xdfe8ff, static_cast<float>(FMath::Sin(Q * UE_DOUBLE_PI))), 1.0 + I * 0.0, 0.5); }
		return;
	}
	{ const double B = FMath::Sin(Tid * 2.4 + F.id); Sk = FVector2D(1.0 - B * 0.010, 1.0 + B * 0.016); } // puster
	if (bGaar)
	{
		// fire takter: høyt på beinet, ned, andre beinet, ned
		const int32 Takt = static_cast<int32>(V.Hopp / (UE_DOUBLE_PI * 0.5)) % 4; Bilde = Takt == 0 ? TEXT("_1") : Takt == 2 ? TEXT("_2") : TEXT(""); const double H = FMath::Abs(FMath::Cos(V.Hopp - UE_DOUBLE_PI * 0.25)); Y = -H * 2.5; Vinkel = FMath::Sin(V.Hopp) * 2.4 + (bMot ? -2.0 : 2.0) * (F.stegAlt < 6 ? 1.0 : 0.3); Sk = FVector2D(1.0, 1.0 + H * 0.02);
		if (Vesen == TEXT("ned")) Vinkel *= 1.7; if (Vesen == TEXT("ada")) Y *= 0.4; if (Vesen == TEXT("bo")) Vinkel += FMath::Sin(V.Hopp) * 2.5; // hver sin måte å gå på
		if (!F.barn && (F.gammel || F.alder >= familie::ALDER_GAMMEL)) { Y *= 0.4; Vinkel = Vinkel * 0.5 + (bMot ? -4.0 : 4.0); } else if (F.barn && F.alder < 4) { Y *= 0.7; Vinkel *= 1.7; } // gamle går rolig og litt bøyd, og de minste vagger
	}
	else if (V.Vaakn > 0.0) { const double Q = FMath::Sin(FMath::Min(1.0, V.Vaakn) * UE_DOUBLE_PI); Bilde = V.Vaakn > 0.5 ? TEXT("_o") : TEXT("_b"); Sk = FVector2D(1.0 - Q * 0.05, 1.0 + Q * 0.09); Vinkel = Q * (bMot ? 5.0 : -5.0); } // strekker seg om morgenen
	else if (F.plan.gjor == Gjor::Arbeid && bStille)
	{
		const TCHAR* N[] = {nullptr, TEXT("r_oks"), TEXT("r_hakke"), TEXT("r_stang"), TEXT("r_kanne"), TEXT("r_hammer"), nullptr, TEXT("r_kurv"), F.plan.sted >= 0 ? TEXT("r_spade") : TEXT("r_oks"), TEXT("r_kikkert")}; const int32 Nr = static_cast<int32>(F.plan.jobb); Redskap = Nr < static_cast<int32>(UE_ARRAY_COUNT(N)) ? N[Nr] : nullptr; const double Vei = bMot ? -1.0 : 1.0;
		if (F.plan.jobb == Jobb::Fiske) { const double Napp = FMath::Fmod(Puls, 5.0); Sving = FMath::Sin(Tid * 1.5) * 4.0 + 12.0 - (Napp < 0.5 ? FMath::Sin(Napp * 2.0 * UE_DOUBLE_PI) * 26.0 : 0.0); Bilde = TEXT("_f"); }
		else if (F.plan.jobb == Jobb::Dyrk) { Sving = 26.0 + FMath::Sin(Tid * 5.0) * 16.0; Vinkel = Vei * (7.0 + FMath::Sin(Tid * 2.5) * 3.0); Bilde = TEXT("_f"); if (F.plan.antall > 0) { Redskap = nullptr; Y = FMath::Abs(FMath::Sin(Tid * 6.0)) * 3.0; } }
		else { Sving = St < 0.65 ? FMath::Lerp(30.0, -48.0, FMath::SmoothStep(0.0, 0.65, St)) : St < 0.78 ? FMath::Lerp(-48.0, 66.0, (St - 0.65) / 0.13) : FMath::Lerp(66.0, 30.0, (St - 0.78) / 0.22); Vinkel = Vei * Sving * 0.13; Bilde = Sving < -4.0 ? TEXT("_o") : TEXT("_f"); const double Slag1 = St > 0.75 ? FMath::Exp(-(St - 0.75) * 14.0) : 0.0; Sk = FVector2D(1.0 + Slag1 * 0.06, 1.0 - Slag1 * 0.08); }
	}
	else if (F.plan.gjor == Gjor::Spis && F.plan.begynt) { bMat = true; Bilde = FMath::Fmod(Puls, 0.5) < 0.25 ? TEXT("_m") : TEXT(""); }
	else if (bFri && F.fritid == Fritid::Sitt) { Bilde = Blunk < 0.16 || FMath::Fmod(Puls, 11.0) > 9.4 ? TEXT("_t") : TEXT("_s"); Vinkel = FMath::Sin(Tid * 0.9 + F.id) * 1.6; } // døser av og til
	else if (bFri && F.fritid == Fritid::Prat)
	{
		const bool bSnakker = (static_cast<int32>(Tid / 2.4) + (F.id < F.med ? 1 : 0)) % 2 == 0;
		if (bSnakker) { Bilde = FMath::Fmod(Puls, 1.9) > 1.3 ? TEXT("_f") : FMath::Fmod(Tid * 6.0, 2.0) < 1.0 ? TEXT("_m") : TEXT(""); Y = -FMath::Abs(FMath::Sin(Tid * 6.0)) * 1.5; }
		else Vinkel = FMath::Sin(Tid * 4.0) * FMath::Max(0.0, FMath::Sin(Tid * 0.8 + F.id)) * 4.0; // nikker
	}
	else if (bFri && F.fritid == Fritid::Egen)
	{
		if (Vesen == TEXT("ned")) { Bilde = TEXT("_x"); Vinkel = FMath::Sin(Tid * 34.0) * 1.6; Y = -FMath::Abs(FMath::Sin(Tid * 9.0)) * 3.0; } // skvetter
		else if (Vesen == TEXT("ida")) { const double Q = FMath::Sin(Tid * 5.0); Bilde = Q > 0.0 ? TEXT("_o") : TEXT("_f"); Sk = FVector2D(1.0 + Q * 0.04, 1.0 - Q * 0.05); } // trener
		else if (Vesen == TEXT("bo")) { Bilde = FMath::Fmod(Tid, 1.6) < 0.8 ? TEXT("_m") : TEXT("_b"); Vinkel = (bMot ? 1.0 : -1.0) * (5.0 + FMath::Sin(Tid * 2.0) * 2.0); } // koser med fuglen
		else if (Vesen == TEXT("ada")) { Bilde = TEXT("_b"); Vinkel = FMath::Sin(Tid * 7.0) * 3.0 * FMath::Max(0.0, FMath::Sin(Tid * 1.3)); } // rister på hodet
		else { Bilde = FMath::Fmod(Tid * 3.0, 2.0) < 1.0 ? TEXT("_o") : TEXT("_f"); Y = -FMath::Abs(FMath::Sin(Tid * 4.7)) * 3.0; } // vinker
	}
	else if (F.antall > 0) Bilde = TEXT("_f");
	if (bHover) { Vinkel += FMath::Sin(Tid * 14.0) * 2.0; Sk *= 1.06; if (bFri && F.fritid != Fritid::Sitt) Bilde = TEXT("_o"); } // vinker til deg
	if (F.kald() && !bGaar) Vinkel += FMath::Sin(Tid * 38.0 + F.id) * 1.1; // skjelver
	if (V.Sprett > 0.0) { const double Q = FMath::Sin(V.Sprett * 16.0) * V.Sprett * 0.16; Sk *= FVector2D(1.0 + Q, 1.0 - Q); }
	S.Vinkel = Vinkel; Vis1(Bilde); const double Vei = bMot ? -1.0 : 1.0; const FVector2D Sku = Skulder(V.Figur), Haand = (Sku + (FCString::Strcmp(Bilde, TEXT("_o")) == 0 ? FVector2D(9, -16) : FVector2D(13, 3))) * FS;
	if (Redskap) { FStil K; K.Tone = L; K.Skala = FVector2D(FS, FS) * 1.08; K.Vinkel = Vei * Sving; K.bSpeil = bMot; P->Figur(Redskap, Fot + FVector2D(Vei * Haand.X, Y * FS + Haand.Y + 1.5), K); }
	if (bMat && F.plan.vare >= 0) { FStil K; K.Tone = L; K.Skala = FVector2D(0.6, 0.6) * (0.5 + 0.5 * FMath::Clamp(F.plan.igjen / 2500.0, 0.0, 1.0)); P->Figur(Varefigur[F.plan.vare], Fot + FVector2D(Vei * 7.0, -24.0 + FMath::Sin(Tid * 12.5) * 1.5), K); }
	for (int32 I = 0; I < FMath::Min(5, (F.antall + 1) / 2); ++I) { FStil K; K.Tone = L; K.Skala = FVector2D(0.78, 0.78); P->Figur(Varefigur[F.vare], Fot + FVector2D((I % 2) * 4.0 - 1.5 + (bGaar ? 0.0 : Vei * 6.0), Y * FS - 15.0 - I * 5.5), K); }
}

bool ASkog::Skjult(FVector2D Fot) const
{
	for (const Slag S : {Slag::Hus, Slag::Lager, Slag::Sankerhytte, Slag::Skogvokterhytte}) for (const int Id : Bygd.Alle(S))
	{
		const Ting& T = Bygd.ting.at(Id); if (T.slag == Slag::Hus) { if (Fot.Y < Husfot(T).Y - 4.0 && Ihus(T, Fot)) return true; continue; } const double X = FMath::Abs(Fot.X - (T.x + T.b * 0.5) * R), Y = (T.y + T.h) * R - 4.0 - Fot.Y;
		if (X < 48.0 && Y > 4.0 && Y < (S == Slag::Lager ? 78.0 : 100.0)) return true;
	}
	const FIntPoint Q = Rute(Fot); const Ting* T = Bygd.Paa(Q.X, Q.Y + 1); return T && T->slag == Slag::Berg && (Q.Y + 1) * R - Fot.Y < 14.0; // rett bak et berg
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

void ASkog::TegnVerden()
{
	Bobler.Reset(); Daglys = Dagslyset(); FIntRect Del(0, 0, Bygd.B, Bygd.H); Del.InflateRect(KANT); // så langt kameraet ser
	const auto Land = [this](int32 X, int32 Y) { return Landet(X, Y); }; const auto Strom = [this](int32 X, int32 Y) { return Stromen(X, Y); }; const auto Strand = [this](int32 X, int32 Y) { return Strandbredde(X, Y); }; const FLand Her{Land, Strom, Strand};
	P->Land(Her, Del, [this](double X, double Y) { return Lys(X, Y); }, Sno, Tid);
	const FVector2D Halv = P->Vindu * 0.5 / FMath::Max(0.2, Zoom * P->Vindu.Y / FMath::Max(1.0, Vindu.Y)); const int32 X0 = FMath::Max(Del.Min.X, FMath::FloorToInt((Kamera.X - Halv.X) / R) - 3), X1 = FMath::Min(Del.Max.X - 1, FMath::CeilToInt((Kamera.X + Halv.X) / R) + 3), Y0 = FMath::Max(Del.Min.Y, FMath::FloorToInt((Kamera.Y - Halv.Y) / R) - 2), Y1 = FMath::Min(Del.Max.Y - 1, FMath::CeilToInt((Kamera.Y + Halv.Y) / R) + 5);
	// utenfor kartet fortsetter vannet og biomet som ligger ytterst, akkurat som bakken
	const auto Vann = [this](int32 X, int32 Y) { return (Landet(X, Y) & FLand::VANN) != 0; }; const auto Biomet = [&](int32 X, int32 Y) { return static_cast<Biom>(Landet(X, Y) & FLand::BIOM); };
	// flate ting på bakken: jorder, og solflekker som driver
	{ TArray<FIntPoint> Aakre; for (const int Id : Bygd.Alle(Slag::Aaker)) { const Ting& T = Bygd.ting.at(Id); if (T.x >= X0 && T.x <= X1 && T.y >= Y0 && T.y <= Y1) Aakre.Add(FIntPoint(T.x, T.y)); } aaker::Jord(*P, Aakre, Sno > 0.5, [this](int32 X, int32 Y) { const Ting* T = Bygd.Paa(X, Y); return T && T->slag == Slag::Aaker ? aaker::Jorda(T->vaat != 0, T->saadd != 0) : aaker::EJord::Ingen; }, [this](double X, double Y) { return Lys(X, Y); }); }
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
	Natur.Steg(*P, {Kamera, Halv, Tid, Klokke(Bygd.tikk), Sno, Bygd.Dag(), Bygd.Tid(), Gaar, Hus, Land, Strom, [this](int32 X, int32 Y) { return Start <= 0.0 && Sikt(X, Y) == ESikt::Synlig; }, [this](int32 X, int32 Y) { return Bygd.Fri(X, Y) && !Bygd.Paa(X, Y); }, [this](int32 X, int32 Y) { const Ting* T = Bygd.Paa(X, Y); return T && T->slag == Slag::Tre; }, [this](double X, double Y) { return Lys(X, Y); }}); FNatur::Tegn(*P, Natur.Flatt);
	if (!bMeny && Fart > 0) for (const FNatur::FLaat& L : Natur.Laater) if (L.Id) Lyd->Dyr(L.Id, L.Lyd, L.Sted / R); else Lyd->Spill(L.Lyd, 0.45f * static_cast<float>(FMath::Max(0.0, 1.0 - FVector2D::Distance(L.Sted, Kamera) / Halv.Size())));

	// folk i nærheten av utsnittet, og tingene det arbeides på, så ikke hvert tre må gå gjennom alle
	Synlige.Reset(); Arbeid.Reset(); for (const Folk& F : Bygd.folk) { if (F.plan.begynt && F.plan.gjor == Gjor::Arbeid) Arbeid.Add(F.plan.maal); if (const FVis* V = Vis.Find(F.id); V && FMath::Abs(V->Sted.X - Kamera.X) < Halv.X + 200.0 && FMath::Abs(V->Sted.Y - Kamera.Y) < Halv.Y + 300.0) Synlige.Add(V->Sted); }
	for (const Slag S : {Slag::Sankerhytte, Slag::Skogvokterhytte}) for (const int Id : Bygd.Alle(S)) { const Ting& T = Bygd.ting.at(Id); const FVector2D M((T.x + T.b * 0.5) * R, (T.y + T.h) * R - 4.0); if (FMath::Abs(M.X - Kamera.X) < Halv.X + 200.0 && FMath::Abs(M.Y - Kamera.Y) < Halv.Y + 300.0) { Synlige.Add(M); Synlige.Add(M + FVector2D(35, 0)); } } // døra og benken med varer
	// alt som står, sortert etter hvor langt fram føttene er
	struct FStaar { double Y; int32 Slag; int32 A, B; }; TArray<FStaar> Q; Q.Reserve(2600);
	// Planter står enten på land eller ute i vannet, aldri over bredden. Det måles der foten av bildet er, HB piksler til hver side av F
	const auto Vaatt = [&](double X, double Y) { return FBakke::Vaat(Her, X / R, Y / R); };
	const auto Toert = [&](FVector2D F, double HB) { return FMath::Max3(Vaatt(F.X, F.Y + 3.0), Vaatt(F.X - HB, F.Y), Vaatt(F.X + HB, F.Y)) < 0.32; };
	const auto Uti = [&](FVector2D F, double HB) { return FMath::Min(FMath::Min3(Vaatt(F.X, F.Y - 7.0), Vaatt(F.X - HB, F.Y - 5.0), Vaatt(F.X + HB, F.Y - 5.0)), FMath::Min3(Vaatt(F.X, F.Y + 8.0), Vaatt(F.X - HB, F.Y + 5.0), Vaatt(F.X + HB, F.Y + 5.0))) > 0.58; };
	struct FSiv { FVector2D F; int32 Bilde; double Skala; bool bSpeil; }; TArray<FSiv> Siv; struct FSmaa { FVector2D F; const TCHAR* Navn; int32 X, Y; }; TArray<FSmaa> Smaa;
	const double Naer = FMath::Clamp(Zoom * 1.1, 0.4, 1.0); // langt unna tegnes færre av de minste plantene, litt etter litt, så det ikke koster mer enn det synes
	const double Blomstring = Bygd.Tid() == Aarstid::Vaar ? 1.0 : Bygd.Tid() == Aarstid::Sommer ? 0.8 : Bygd.Tid() == Aarstid::Host ? 0.16 : 0.0; // hvor mange av blomstene som står
	static const double SIVTETT[] = {0.38, 0.36, 0.2, 0.6, 0.4, 0.15, 0.0, 0.4, 0.0, 0.0, 0.32, 0.3}; static_assert(UE_ARRAY_COUNT(SIVTETT) == ALLE_BIOMER); // hvor mye av bredden som har siv, i samme rekkefølge som Biom
	for (int32 Y = Y0; Y <= Y1; ++Y) for (int32 X = X0; X <= X1; ++X)
	{
		const bool bInne = X >= 0 && Y >= 0 && X < Bygd.B && Y < Bygd.H; if (Ukjent(X, Y) || (bInne && (Landet(X, Y) & FLand::VAD))) continue;
		if (Vann(X, Y))
		{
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
		const bool bStrand = Vann(X - 1, Y) || Vann(X + 1, Y) || Vann(X, Y - 1) || Vann(X, Y + 1); if (!bInne && !bStrand && Slump(X, Y + 90) < 0.74) Q.Add({(Y + 0.85) * R, 1, X, Y});
		if (Biomet(X, Y) == Biom::Orken) { if (const TCHAR* const Navn = Orkenplante(X, Y)) { const FVector2D F((X + 0.35 + 0.3 * Slump(X + 29, Y + 3)) * R, (Y + 0.5 + 0.4 * Slump(X + 31, Y + 5)) * R); if (Toert(F, 14.0)) { Smaa.Add({F, Navn, X, Y}); Q.Add({F.Y, 2, Smaa.Num() - 1, 0}); } } continue; }
		if (const int32 Sand = P->Grunnen().Strand(Her, X, Y); Sand > 40)
		{
			// på stranden: gress innerst, og ute ved vannet skjell i små samlinger, en og annen stokk, stein og krabbe
			const double H = Slump(X * 3 + 5, Y * 7 + 2), Skjell = FBakke::Stoy(X * 0.45, Y * 0.45, 411); const TCHAR* const Navn = Sand < 130 ? H < 0.4 ? H < 0.2 ? TEXT("strandgress0") : TEXT("strandgress1") : nullptr : H < 0.022 ? TEXT("drivved") : H < 0.05 ? TEXT("strandstein0") : H < 0.075 ? TEXT("strandstein1") : H < 0.09 ? TEXT("krabbe") : Skjell > 0.68 && H > 0.5 ? TEXT("skjell") : nullptr;
			if (Navn) for (int32 K = 0; K < 3; ++K) { const FVector2D F((X + Slump(X + K * 29, Y + 3)) * R, (Y + 0.1 + 0.9 * Slump(X + K * 31, Y + 5)) * R); if (!Toert(F, H < 0.022 ? 30.0 : 14.0)) continue; Smaa.Add({F, Navn, X, Y}); Q.Add({F.Y, 2, Smaa.Num() - 1, 0}); break; }
			continue;
		}
		// blomsterenger: store flekker med ett slag blomster som råder, og litt av de andre. Flest om våren, noen få om høsten, og ingen der snøen ligger
		const Biom Art = Planteart(X, Y); const FEng& Eng = Blomsten(Art); const double Enga = FBakke::Stoy(X * 0.11, Y * 0.14, 421) * 0.72 + FBakke::Stoy(X * 0.37, Y * 0.43, 422) * 0.28 - 0.86 + 0.36 * Eng.Eng; const bool bEng = Enga > 0.0;
		if ((bEng || Slump(X * 9 + 1, Y * 5) < 0.03 * Eng.Eng) && Blomstring > 0.0 && Sno <= 0.1 + 0.5 * Slump(X, Y + 9))
		{
			const int32 Antall = !bEng ? 1 : FMath::FloorToInt32(FMath::Min(1.0, Enga / 0.15) * 1.7 + Slump(X * 13, Y * 17) * 0.9); const int32 Raar = FMath::FloorToInt32((FBakke::Stoy(X * 0.09, Y * 0.11, 423) * 1.6 - 0.3 + (Slump(X * 19, Y * 23) - 0.5) * 0.24) * Eng.Slag.Num());
			for (int32 N = 0; N < Antall; ++N)
			{
				if (Slump(X * 7 + N, Y * 11 + 3) > Blomstring * Naer) continue;
				const FVector2D F((X + Slump(X + N * 37, Y + 23)) * R, (Y + (N + 0.2 + 0.7 * Slump(X + N * 41, Y + 29)) / Antall) * R); if (!Toert(F, 14.0)) continue;
				const int32 Hvilken = Slump(X * 3 + N, Y + 47) < 0.76 ? FMath::Clamp(Raar, 0, Eng.Slag.Num() - 1) / 2 * 2 + (Slump(X + N, Y + 53) < 0.4) : FMath::FloorToInt32(Slump(X + N, Y + 59) * Eng.Slag.Num());
				Smaa.Add({F, Eng.Slag[FMath::Min(Hvilken, Eng.Slag.Num() - 1)], X, Y}); Q.Add({F.Y, 2, Smaa.Num() - 1, 0});
			}
		}
		// gress og busker vokser i klynger på noen ruter, med ett eller to slag i hver, og bare en og annen plante imellom
		const double Tett = FBakke::Stoy(X * 0.23, Y * 0.29, 401) * 0.7 + FBakke::Stoy(X * 0.6, Y * 0.7, 402) * 0.3; const int32 Antall = Tett > 0.7 ? 2 : Tett > 0.57 ? 1 + (Slump(X * 3, Y * 7) < 0.35) : Slump(X * 3, Y * 7) < (Tett > 0.48 ? 0.3 : 0.05);
		for (int32 N = 0; N < (bEng ? FMath::Min(Antall, 1) : Antall); ++N) if (Slump(X * 23 + N, Y * 29) < Naer) for (int32 K = N; K < 9; K += 3)
		{
			const FVector2D F((X + Slump(X + K * 29, Y + 3)) * R, (Y + 0.1 + 0.9 * Slump(X + K * 31, Y + 5)) * R); if (!Toert(F, 14.0)) continue;
			const bool bGoldt = Art == Biom::Kloft || Art == Biom::Aske; if (bGoldt && Slump(X * 7 + N, Y * 3 + 67) < 0.4) break; // åpen mark mellom bergene
			const double Slag = Slump(X + 11 + N * 7, Y * 3); Smaa.Add({F, bGoldt && Slump(X * 3 + 17, Y * 7 + 5) < 0.06 ? Art == Biom::Kloft ? TEXT("leirstein") : TEXT("glostein") : Smaatt(Art, Slag < 0.72 && Tett > 0.48 ? FBakke::Stoy(X * 0.17, Y * 0.2, 403 + (Slag < 0.28)) * 1.5 - 0.25 : Slump(X + 13 + N, Y * 5)), X, Y}); Q.Add({F.Y, 2, Smaa.Num() - 1, 0}); break;
		}
	}
	for (const int Id : Bygd.Alle(Slag::Sted)) { const Ting& T = Bygd.ting.at(Id); if (T.x + T.b + 3 >= X0 && T.x - 3 <= X1 && T.y + T.h + 1 >= Y0 && T.y - 1 <= Y1 + 2) Q.Add({(T.y + T.h - 0.08) * R + Id * 1e-6, 0, Id, 0}); } // brede bilder må med også når midten er utenfor
	for (const int Id : Bygd.Alle(Slag::Hus)) if (const Ting& T = Bygd.ting.at(Id); Ser(Husfot(T)) && !Ukjent(T.x, T.y + T.h - 1)) Q.Add({(T.y + T.h - 0.08) * R + Id * 1e-6, 0, Id, 0}); // et hus med to rom er for bredt til å finnes fra den ytterste ruten
	for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I) if (const FVis* V = Vis.Find(Bygd.folk[I].id)) if (Sikt(Bygd.folk[I].x, Bygd.folk[I].y) == ESikt::Synlig) Q.Add({V->Sted.Y + 1.0, 4, I, 0});
	Berget.Samle(FIntRect(X0, Y0, X1 + 1, Y1 + 1), Sno > 0.5, [this](int32 X, int32 Y) { const Ting* T = X >= 0 && Y >= 0 && X < Bygd.B && Y < Bygd.H ? Bygd.Paa(X, Y) : nullptr; return T && T->slag == Slag::Berg && !Ukjent(X, Y) && !Sandstein(X, Y) ? FBergbilde::FRute{FMath::Clamp((T->mengde * bergform::FULL + 39) / 40, 1, bergform::FULL), 0} : FBergbilde::FRute(); },
		[this](int32 X, int32 Y) { return Bergfarge(Bygd.BiomPaa(X, Y)); }, [&](double Y, int32 Nr) { Q.Add({Y, 7, Nr, 0}); }); // malmen er 0 til rutene i reglene har det
	for (int32 I = 0; I < Fall.Num(); ++I) Q.Add({Fall[I].Sted.Y, 5, I, 0});
	for (int32 I = 0; I < Natur.Staar.Num(); ++I) Q.Add({Natur.Staar[I].Y, 6, I, 0});
	Q.Sort([](const FStaar& A, const FStaar& B) { return A.Y != B.Y ? A.Y < B.Y : A.Slag != B.Slag ? A.Slag < B.Slag : A.A < B.A; });
	for (const FStaar& S : Q)
	{
		if (S.Slag == 0) TegnTing(Bygd.ting.at(S.A));
		else if (S.Slag == 1) TegnTre(FVector2D((S.A + 0.5) * R + (Slump(S.A, S.B) - 0.5) * 14.0, S.Y), S.A * 131 + S.B * 17, Planteart(S.A, S.B), 0.0, 0.0, 1.0f, true);
		else if (S.Slag == 2) { const FSmaa& G = Smaa[S.A]; FStil K; K.Tone = Lys(G.F.X, G.F.Y); K.Svai = FMath::Sin(Tid * 1.8 + G.F.X * 0.03) * 2.6; P->Figur(G.Navn, Sno > 0.15 + 0.7 * Slump(G.X, G.Y + 9), G.F, K); }
		else if (S.Slag == 3)
		{
			static const TCHAR* const Navn[] = {TEXT("vannsiv0"), TEXT("vannsiv1"), TEXT("vannsiv2"), TEXT("vannsiv3"), TEXT("vannsiv4"), TEXT("vannsiv5")};
			const FSiv& G = Siv[S.A]; FStil K; K.Tone = Lys(G.F.X, G.F.Y); K.Svai = FMath::Sin(Tid * 1.3 + G.F.X * 0.03) * 3.0; K.Skala = FVector2D(1.0, G.Skala); K.bSpeil = G.bSpeil; P->Figur(Navn[G.Bilde], Sno > 0.3, G.F, K);
			const double A = FMath::Fmod(Tid * 0.45 + Slump(S.A, 83), 1.0), B = 8.0 + G.Bilde * 3.0 + A * 10.0; P->Flate(G.F + FVector2D(-B * 0.5, 2.0 + A * 5.0), FVector2D(B, 1.0), Gang(Farge(0xb8f2f4, static_cast<float>(0.4 * (1.0 - A))), K.Tone)); // en ring som brer seg ut
		}
		else if (S.Slag == 4) { const Folk& F = Bygd.folk[S.A]; TegnFolk(F, Vis.FindOrAdd(F.id)); }
		else if (S.Slag == 7) Berget.Tegn(*P, S.A, [this](double X, double Y) { return Lys(X, Y); });
		else if (S.Slag == 6) FNatur::Tegn(*P, Natur.Staar[S.A]);
		else { const FFall& F = Fall[S.A]; const double K = FMath::Min(1.0, F.Tid / 0.85), V = 88.0 * K * K * K - (F.Tid > 0.85 ? FMath::Sin((F.Tid - 0.85) * 30.0) * 3.0 : 0.0); const FIntPoint U = Rute(F.Sted); TegnTre(F.Sted, F.Fro, Planteart(U.X, U.Y), 0.0, V * F.Vei, static_cast<float>(1.0 - FMath::Clamp((F.Tid - 0.95) / 0.2, 0.0, 1.0)), false); }
	}
	Daglig.Over(Dagligdag());
	// den som står bak et hus eller et lager, vises med omrisset sitt. Den som er valgt, får det i gull
	Bakhus = 0; if (Start <= 0.0) for (const Folk& F : Bygd.folk) if (const FVis* V = Vis.Find(F.id); V && !V->Bilde.IsEmpty() && Sikt(F.x, F.y) == ESikt::Synlig && Skjult(V->Sted)) { FStil K = V->Stil; K.Tone = Valgt == F.id ? Farge(Gull) : Farge(Krem); const FFigur& O = P->Finn(V->Bilde + TEXT("_k")); for (const FVector2D& D : {FVector2D(-0.6, 0), FVector2D(0.6, 0), FVector2D(0, -0.6), FVector2D(0, 0.6)}) P->Figur(O, V->Bildested + D, K); ++Bakhus; }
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
	TegnTaake(FMath::Clamp(Tid - Sisttegnet, 0.0, 0.1)); Sisttegnet = Tid;
	if (Start > 0.0) { Bobler.Reset(); return; }

	// det folk sier til hverandre, se Kjerne/Replikk.h. Bare én boble om gangen, så det kan leses: den som betyr mest av dem som er i bildet
	{
		const int32 Tur = static_cast<int32>(Tid / 2.4); const replikk::Ord* Best = nullptr; const Folk* Hvem = nullptr;
		for (const Folk& F : Bygd.folk) if (const Folk* M = replikk::Snakker(Bygd, F); M && (Tur + (F.id < M->id ? 1 : 0)) % 2 == 0)
			if (const FVis* V = Vis.Find(F.id); V && FMath::Abs(V->Sted.X - Kamera.X) < Halv.X && FMath::Abs(V->Sted.Y - Kamera.Y) < Halv.Y && Sikt(F.x, F.y) == ESikt::Synlig) if (const replikk::Ord* O = Praten.Si(Bygd, F, Tur); O && (!Best || O->vekt > Best->vekt)) { Best = O; Hvem = &F; }
		if (Best) Bobler.Add({UTF8_TO_TCHAR(Best->tekst.c_str()), Vis[Hvem->id].Sted - FVector2D(0, Hvem->barn ? 44 : 53), Farge(Best->vondt() ? 0xffc4b0 : Krem), Best->kjaert() ? HJERTE : -1});
	}

	// hva de sier, og hva de fikk tak i. Pekes det på noen, vises familien med navn og hjerte
	const int32 Midtpunkt = Valgt ? Valgt : Dra == EDra::Ingen ? Pekt() : 0; const Folk* Fokus = Midtpunkt ? Bygd.Finn(Midtpunkt) : nullptr;
	for (const Folk& F : Bygd.folk)
	{
		const FVis* V = Vis.Find(F.id); if (!V || (Valgt == F.id && !Alt()) || Sikt(F.x, F.y) != ESikt::Synlig) continue; // panelet sier det samme om den som er valgt
		const bool bHover = Dra == EDra::Ingen && Pekt() == F.id, bVenter = F.plan.gjor == Gjor::Ingenting && F.grunn != Grunn::Ingen && F.fritid != Fritid::Prat; const FVector2D Over = V->Sted - FVector2D(0, (F.fritid == Fritid::Sitt && F.steg == 0 && F.plan.gjor == Gjor::Ingenting ? 47 : 53) - (F.barn ? 9 : 0) - FMath::Sin(Tid * 3.0 + F.id) * 1.5); const double Naa = FMath::Fmod(Tid + F.id * 2.3, 9.0);
		// til vanlig bare små tegn: ? vil ha en oppgave, ! mangler noe. Teksten kommer når man peker
		if (Alt()) { const FYrke* Y = Yrke(F.jobb); Bobler.Add({FString(UTF8_TO_TCHAR(F.navn.c_str())) + TEXT(": ") + (F.barn ? TEXT("Child") : Y ? Y->Navn : TEXT("Free")), Over, F.barn ? Farge(0xff9ab8) : Y ? Farge(Grupper[Y->Gruppe].Farge) : Farge(Gull)}); continue; }
		if (bHover) { const FString Navn(UTF8_TO_TCHAR(F.navn.c_str())); Bobler.Add({KortUnder(Mus) == F.id ? Navn : Navn + TEXT(" - ") + UTF8_TO_TCHAR(Bygd.Gjoremaal(F).c_str()), Over, Farge(Morkt)}); continue; }
		if (Fokus && Familie(*Fokus, F)) { Bobler.Add({UTF8_TO_TCHAR(F.navn.c_str()), Over, Farge(Krem), HJERTE}); continue; }
		if (F.kald()) { Bobler.Add({TEXT(""), Over, Farge(0xcfe6ff), KALDT}); continue; }
		if (!bVenter) continue;
		const int32 Jobbvare = F.jobb == Jobb::Gruve ? STEIN : F.jobb == Jobb::Fiske ? FISK : F.jobb == Jobb::Dyrk ? KAAL : VED;
		switch (F.grunn)
		{
		case Grunn::TrengerOppgave: if (Naa < 2.5 && !Daglig.Opptatt(F.id)) Bobler.Add({TEXT("?"), Over, Farge(Gull)}); break;
		case Grunn::ForKaldt: if (Naa < 2.5) Bobler.Add({TEXT("?"), Over, Farge(Gull), FROST}); break; // jorden er frosset, vil ha noe annet å gjøre
		case Grunn::ManglerVed: Bobler.Add({TEXT("!"), Over, Farge(Krem), VED}); break;
		case Grunn::ManglerStein: Bobler.Add({TEXT("!"), Over, Farge(Krem), STEIN}); break;
		case Grunn::FulltLager: Bobler.Add({TEXT("Full"), Over, Farge(Krem), Jobbvare}); break;
		case Grunn::Vokser: case Grunn::Opptatt: case Grunn::IngenTomt: case Grunn::IngentingAaBaere: case Grunn::Leker: break;
		default: Bobler.Add({TEXT("!"), Over, Farge(Rodt)}); break;
		}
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
		Boble(UTF8_TO_TCHAR(Bygd::Tekst(J)), TilVerden(Mus) - FVector2D(0, 8), Farge(Jobbfarge[static_cast<int32>(J)]));
	}
	else if (!Valgt && Dra == EDra::Ingen && !Pekt()) if (const FIntPoint Q1 = Rute(TilVerden(Mus)); const Ting* T = Bygd.Paa(Q1.X, Q1.Y)) if (T->slag == Slag::Sted) if (const auto I = Bygd.steder.poster.find(T->mengde); I != Bygd.steder.poster.end()) Boble(UTF8_TO_TCHAR(steder::Navn(I->second.sted.slag)), TilVerden(Mus) - FVector2D(0, 8), Farge(Gull));
	if (const Ting* H = Hytta()) TegnSirkel(H->slag, H->x, H->y);
	if (Dra == EDra::Bygg)
	{
		const FIntPoint Q1 = Byggested(DraSlag, Mus); TegnSirkel(DraSlag, Q1.X, Q1.Y); int B, H; Bygd::Storrelse(DraSlag, B, H); const bool bAaker = DraSlag == Slag::Aaker; bool bNoe = false; Byggfeil Hvorfor = Byggfeil::Opptatt;
		if (bAaker) { for (int32 I = 0; I < 6; ++I) { const int32 X = Q1.X + I % 3, Y = Q1.Y + I / 3; const Byggfeil Galt = Bygd.Hindring(DraSlag, X, Y); const bool bOk = Galt == Byggfeil::Ingen; bNoe |= bOk; if (Galt != Byggfeil::Opptatt) Hvorfor = Galt; FStil K; K.Tone = bOk ? FLinearColor(0.8f, 1.0f, 0.8f, 0.9f) : FLinearColor(1.0f, 0.3f, 0.3f, 0.5f); aaker::Rute(*P, X, Y, aaker::EJord::Torr, Sno > 0.5, K); } B = 3; H = 2; }
		else { Hvorfor = Bygd.Hindring(DraSlag, Q1.X, Q1.Y); bNoe = Hvorfor == Byggfeil::Ingen; for (int32 Y = 0; Y < H; ++Y) for (int32 X = 0; X < B; ++X) { const bool bOk = Hvorfor != Byggfeil::Stenger && Hvorfor != Byggfeil::IngenVei && Bygd.Fri(Q1.X + X, Q1.Y + Y) && !(Landet(Q1.X + X, Q1.Y + Y) & FLand::VAD) && (!Bygd.Paa(Q1.X + X, Q1.Y + Y) || Bygd.Paa(Q1.X + X, Q1.Y + Y)->slag == Slag::Spire); P->Flate(FVector2D(Q1.X + X, Q1.Y + Y) * R + 1.0, FVector2D(R - 2, R - 2), bOk ? Farge(Gront, 0.5f) : Farge(Rodt, 0.6f)); } FStil K; if (DraSlag == Slag::Hus) K.Skala = FVector2D(HS, HS); K.Tone = bNoe ? FLinearColor(1, 1, 1, 0.8f) : FLinearColor(1.0f, 0.5f, 0.5f, 0.6f); P->Figur(Byggbilde(DraSlag), FVector2D(Q1.X + B * 0.5, Q1.Y + H) * R - FVector2D(0, 4), K); }
		if (!bNoe) Boble(Hvorfor != Byggfeil::Opptatt ? FString(UTF8_TO_TCHAR(Bygd::Tekst(Hvorfor))) : FString(TEXT("Needs open ground")), FVector2D(Q1.X + B * 0.5, Q1.Y) * R - FVector2D(0, bAaker ? 6 : 76), Farge(Rodt));
	}
}

FVector2D ASkog::Trefot(const Ting& T) { const int32 Fro = T.x * 131 + T.y * 17; return FVector2D((T.x + 0.5) * R + (Slump(Fro, 5) - 0.5) * 12.0, (T.y + 0.85) * R + (Slump(Fro, 6) - 0.5) * 8.0); }

bool ASkog::Slukket(const Ting& T) const { return Bygd.Tid() == Aarstid::Vinter && T.varme <= 0 && Bygd.Antall(VED) == 0; }
