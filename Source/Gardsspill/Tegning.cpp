// Alt som tegnes i ASkog: lys, trær, folk, bygninger og flaten øverst
#include "Spill.h"
#include "Replikker.h"

using namespace gard;

namespace
{
double Slump(int32 A, int32 B) { const double N = FMath::Sin(A * 127.1 + B * 311.7) * 43758.5453; return N - FMath::FloorToDouble(N); }
FLinearColor Farge(uint32 F, float A = 1.0f) { return UPensel::Farge(F, A); }
FLinearColor Gang(const FLinearColor& A, const FLinearColor& B) { return FLinearColor(A.R * B.R, A.G * B.G, A.B * B.B, A.A * B.A); }
FLinearColor Klar(FLinearColor F, float A) { F.A = A; return F; }
constexpr uint32 Morkt = 0x18213f, Panelfarge = 0x2b3d68, Gull = 0xffc83d, Rodt = 0xf4554a, Gront = 0x3fbf7a, Blaatt = 0x3f9be8, Krem = 0xfff6dc;
const Slag Verktoy[] = {Slag::Aaker, Slag::Lager, Slag::Hus};
const TCHAR* Verktoynavn[] = {TEXT("Field"), TEXT("Storage"), TEXT("House")};
const TCHAR* Varefigur[] = {TEXT("i_0"), TEXT("i_1"), TEXT("i_2"), TEXT("i_3")};
constexpr int32 KALDT = 4, FROST = 5, HJERTE = 6; // ikoner i boblene ved siden av varene
[[maybe_unused]] const uint32 Jobbfarge[] = {0x6b7a9e, 0xd8762c, 0x7d8ca8, 0x3f9be8, 0x3fbf7a, 0xe0a92c, 0xb04cae};
constexpr double Startlengde = 15.0;
// hvor høyre skulder er på hver figur, regnet fra føttene. Hånden følger armen i bildene _f og _o fra skog.js
FVector2D Skulder(const FString& N) { return N == TEXT("ida") ? FVector2D(8, -34) : N == TEXT("bo") ? FVector2D(15, -35) : N == TEXT("ned") ? FVector2D(7, -33) : N == TEXT("ada") ? FVector2D(4, -33) : N.StartsWith(TEXT("barn")) ? FVector2D(4, -25) : FVector2D(8, -31); }
}

int32 ASkog::Tegn(const FGeometry& Plass, FSlateWindowElementList& Ut, int32 Lag)
{
	if (!P) return Lag;
	P->Ny(Plass); const FVector2D Skjerm = Vindu; if (P->Vindu.X < 2.0) return Lag;
	const double K = P->Vindu.Y / FMath::Max(1.0, Skjerm.Y); // vindusskalering
	P->Kamera(Kamera, Zoom * K); TegnVerden();
	P->Kamera(P->Vindu * 0.5 / (Flateskala() * K), Flateskala() * K); if (Start <= 0.0) TegnFlate(); else TegnStart();
	P->Send(Ut, Plass, Lag); return Lag;
}

double ASkog::Skygge(double X, double Y) const
{
	const double A = X / R - 0.5, B = Y / R - 0.5; const int32 I = FMath::FloorToInt(A), J = FMath::FloorToInt(B); const double U = A - I, V = B - J;
	const auto Hent = [this](int32 C, int32 D) { return C < 0 || D < 0 || C >= Bygd.B || D >= Bygd.H || Skyggekart.IsEmpty() ? 0.85 : static_cast<double>(Skyggekart[D * Bygd.B + C]); };
	return FMath::Lerp(FMath::Lerp(Hent(I, J), Hent(I + 1, J), U), FMath::Lerp(Hent(I, J + 1), Hent(I + 1, J + 1), U), V);
}

FLinearColor ASkog::Lys(double X, double Y) const
{
	// døgnet: rosa morgen, varm dag, oransje kveld og blå natt
	static const struct { double T; FLinearColor F; } D[] = {{0, {0.62f, 0.56f, 0.78f}}, {130, {1.0f, 0.86f, 0.80f}}, {330, {1.0f, 0.99f, 0.93f}}, {1000, {1.0f, 0.97f, 0.86f}}, {1230, {1.0f, 0.74f, 0.56f}}, {1400, {0.50f, 0.42f, 0.74f}}, {1480, {0.27f, 0.33f, 0.62f}}, {1720, {0.27f, 0.33f, 0.62f}}, {1800, {0.62f, 0.56f, 0.78f}}};
	const double T = Start > 0.0 ? FMath::Lerp(130.0, -0.0, FMath::Clamp(Start / Startlengde, 0.0, 1.0)) : FMath::Min(1800.0, Bygd.tikk % DOGN + (Bygd.tikk < DOGN ? 130.0 * FMath::Max(0.0, 1.0 - Bygd.tikk / 400.0) : 0.0) + Rest); FLinearColor L = D[0].F;
	for (int32 I = 0; I + 1 < static_cast<int32>(UE_ARRAY_COUNT(D)); ++I) if (T >= D[I].T && T <= D[I + 1].T) L = FMath::Lerp(D[I].F, D[I + 1].F, static_cast<float>((T - D[I].T) / (D[I + 1].T - D[I].T)));
	L = FMath::Lerp(L, Gang(L, FLinearColor(0.88f, 0.96f, 1.08f)), static_cast<float>(Sno)); // kaldere lys om vinteren
	const float S = static_cast<float>(Skygge(X, Y)); L = Gang(L, FMath::Lerp(FLinearColor(1, 1, 1), FLinearColor(0.60f, 0.70f, 0.82f), FMath::Clamp(S * 1.15f, 0.0f, 1.0f)));
	for (const FLampe& Q : Lamper) { const double A = FVector2D::Distance(FVector2D(X, (Y - Q.Sted.Y) * 1.25 + Q.Sted.Y), Q.Sted) / Q.Radius; if (A < 1.0) { const float W = static_cast<float>(FMath::Square(1.0 - A)) * Q.Styrke; L.R += W * 0.95f; L.G += W * 0.62f; L.B += W * 0.22f; } }
	L.A = 1.0f; return L.GetClamped(0.0f, 1.0f);
}

void ASkog::TegnTre(FVector2D Fot, int32 Fro, double Rist, double Vinkel, float Dekning, bool bSkygge)
{
	const double A = Slump(Fro, 1), B = Slump(Fro, 2), S = 1.0 + 0.3 * Slump(Fro, 3), Vind = FMath::Sin(Tid * 0.9 + Fot.X * 0.012 + Fot.Y * 0.006) * 2.4 + FMath::Sin(Tid * 2.3 + Fot.X * 0.03) * 0.9; const FLinearColor L = Klar(Lys(Fot.X, Fot.Y), Dekning);
	const bool bV = Sno > 0.15 + 0.7 * Slump(Fro, 9); // trærne får snø litt etter hvert
	FStil Q; if (bSkygge) { Q.Skala = FVector2D(1.5 * S, 1.3 * S); Q.Tone = FLinearColor(1, 1, 1, 0.42f * Dekning); P->Figur(TEXT("skygge"), Fot + FVector2D(8, 0), Q); }
	double Si, Co; FMath::SinCos(&Si, &Co, FMath::DegreesToRadians(Vinkel));
	// hvert lag svaier for seg: jo høyere opp, desto mer, og litt i utakt
	const auto Lag = [&](const FString& Navn, double X, double Y, float Lyshet, double Str, double Fase)
	{
		const double Hoyde = -Y / 80.0; X = X * S + (Vind + Rist) * Hoyde + FMath::Sin(Tid * 1.7 + Fase + Fro) * 0.9; Y = Y * S + FMath::Cos(Tid * 1.3 + Fase + Fro) * 0.7;
		FStil K; K.Skala = FVector2D(Str * S, Str * S); K.Vinkel = Vinkel; K.Svai = (Vind + Rist) * 0.35; K.Tone = FLinearColor(L.R * Lyshet, L.G * Lyshet, L.B * Lyshet, Dekning); K.bSpeil = Slump(Fro, static_cast<int32>(Fase * 7)) > 0.5; P->Figur(P->Finn(Navn, bV), Fot + FVector2D(X * Co - Y * Si, X * Si + Y * Co), K);
	};
	const auto Stamme = [&](const TCHAR* Navn, double H) { FStil K; K.Skala = FVector2D(S, S * H); K.Vinkel = Vinkel; K.Svai = (Vind + Rist) * 0.6; K.Tone = L; K.bSpeil = B > 0.5; P->Figur(Navn, bV, Fot, K); };
	if (A < 0.36)
	{
		Stamme(TEXT("stamme"), 0.7); const double Y[] = {-46, -62, -78, -93}; for (int32 I = 0; I < 4; ++I) Lag(FString::Printf(TEXT("gran%d"), I), 0, Y[I] - 6, 0.74f + I * 0.1f, 1.08, I * 0.8);
		return;
	}
	const TCHAR* N = A > 0.965 ? TEXT("lilla") : A > 0.88 ? TEXT("gull") : TEXT("eik"); Stamme(A > 0.88 && A <= 0.965 ? TEXT("bjork") : TEXT("stamme"), 0.95);
	const auto K = [&](int32 I) { return FString::Printf(TEXT("%s%d"), N, I); };
	Lag(K(1), -21, -56, 0.66f, 1.0, 1); Lag(K(1), 21, -58, 0.62f, 1.0, 2); Lag(K(0), 0, -80, 0.78f, 1.0, 3); Lag(K(2), -15, -50, 0.86f, 1.0, 4); Lag(K(2), 17, -52, 0.82f, 1.0, 5); Lag(K(0), -2, -66, 0.94f, 1.02, 6); Lag(K(2), -7, -88, 1.0f, 0.96, 7);
}

void ASkog::TegnTing(const Ting& T)
{
	const FVector2D Fot((T.x + T.b * 0.5) * R, (T.y + T.h) * R - 4.0); const FLinearColor L = Lys(Fot.X, Fot.Y); FStil S; S.Tone = L; const int32 Fro = T.x * 131 + T.y * 17;
	bool bJobb = false; for (const Folk& F : Bygd.folk) bJobb |= F.plan.maal == T.id && F.plan.begynt && F.plan.gjor == Gjor::Arbeid;
	const double Slag1 = FMath::Fmod(Tid * 1.7, 1.0), Rist = bJobb && Fart > 0 && !bMeny ? FMath::Exp(-Slag1 * 5.0) * FMath::Sin(Slag1 * 40.0) * 5.0 : 0.0;
	const bool bV = Sno > 0.15 + 0.7 * Slump(Fro, 9);
	const auto Skyg = [&](double B, double H, float A) { FStil K; K.Skala = FVector2D(B, H); K.Tone = FLinearColor(1, 1, 1, A); P->Figur(TEXT("skygge"), Fot, K); };
	switch (T.slag)
	{
	case Slag::Tre:
	{
		// trær foran folk blir gjennomsiktige, så ingen blir borte i skogen
		const FVector2D F = Trefot(T); double D = 1.0;
		for (const Folk& A : Bygd.folk) if (const FVis* V = Vis.Find(A.id)) { const double X = FMath::Abs(V->Sted.X - F.X) / 50.0, Y = (F.Y - V->Sted.Y) / 112.0; if (Y > -0.02) D = FMath::Min(D, FMath::Clamp(FMath::Max(X, Y) * 3.0 - 2.0, 0.0, 1.0)); }
		// og de slipper fram jorder og tomter rett bak seg
		for (int32 J = 1; J < 4; ++J) for (int32 I = -1; I < 2; ++I) if (const Ting* B = Bygd.Paa(T.x + I, T.y - J)) if (B->slag == Slag::Aaker || B->slag == Slag::Tomt || B->slag == Slag::Haug) D = FMath::Min(D, 0.12);
		const bool bMaal = Maal == FIntPoint(T.x, T.y);
		TegnTre(F, Fro, Rist + (bMaal ? FMath::Sin(Tid * 22.0) * 1.5 : 0.0), 0.0, static_cast<float>(0.28 + 0.72 * D), true); break;
	}
	case Slag::Spire: Skyg(0.6, 0.6, 0.3f); P->Figur(TEXT("stubbe"), bV, Fot, S); break;
	case Slag::Berg: Skyg(1.1, 1.0, 0.4f); S.Skala = FVector2D(0.86, 0.8 + 0.12 * T.mengde / 40.0); S.bSpeil = Slump(Fro, 2) > 0.5; P->Figur(*FString::Printf(TEXT("berg%d"), Fro % 3), bV, Fot + FVector2D(Rist * 0.4, 0), S); break;
	case Slag::Haug: { int32 N = 0; Skyg(0.7, 0.7, 0.3f); for (int32 V = 0; V < VARER; ++V) for (int32 I = 0; I < FMath::Min(5, (T.varer[V] + 1) / 2); ++I, ++N) P->Figur(Varefigur[V], Fot + FVector2D((N % 3 - 1) * 9.0 + (N / 3 % 2) * 4.0, -(N / 3) * 6.0), S); break; }
	case Slag::Lager:
	{
		Skyg(2.3, 1.2, 0.4f); P->Figur(TEXT("lager"), bV, Fot, S); FStil K; K.Tone = L; K.Skala = FVector2D(0.92, 0.92);
		for (int32 V = 0; V < VARER; ++V) for (int32 I = 0; I < FMath::Min(20, FMath::CeilToInt(20.0 * FMath::Sqrt(static_cast<double>(T.varer[V]) / Bygd::Rom()))); ++I) P->Figur(Varefigur[V], Fot + FVector2D(-33.0 + V * 22.0 + (I % 2) * 8.0 - 4.0, -12.0 - (I / 2) * 6.0), K);
		break;
	}
	case Slag::Hus: Skyg(3.6, 1.9, 0.45f); S.Skala = FVector2D(HS, HS); P->Figur(TEXT("hus"), bV, Fot + FVector2D(0, 2), S); break;
	case Slag::Tomt:
	{
		int32 V = 0, St = 0; Bygd::Pris(T.blir, V, St); const TCHAR* N = T.blir == Slag::Hus ? TEXT("hus") : TEXT("lager"); const double Alt = T.blir == Slag::Hus ? 40000.0 : 12000.0, Gjort = 1.0 - T.arbeid / Alt;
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
		const bool bModen = T.mengde >= Bygd::Moden(); const double G = FMath::Clamp(static_cast<double>(T.mengde) / Bygd::Moden(), 0.0, 1.0); S.Svai = FMath::Sin(Tid * 1.6 + T.x) * 1.6; const double B = bModen ? 1.0 + 0.03 * FMath::Sin(Tid * 3.0 + T.x * 2) : 0.55 + 0.45 * (G < 0.45 ? G / 0.45 : G); S.Skala = FVector2D(B, B) * 0.86; P->Figur(G < 0.45 ? TEXT("v_spire") : TEXT("v_kal"), bV, Fot - FVector2D(0, 3), S);
		if (!T.vaat && !bModen && Bygd.Tid() != Aarstid::Vinter) P->Figur(TEXT("draape"), Fot + FVector2D(0, -30.0 * B + FMath::Sin(Tid * 3.0 + T.x) * 1.5)); // vil ha vann
		if (bModen && Slump(T.x, static_cast<int32>(Tid * 2.0) + T.y) > 0.9) P->Figur(TEXT("prikk"), Fot + FVector2D(6, -26));
		break;
	}
	}
}

void ASkog::TegnFolk(const Folk& F, FVis& V)
{
	V.Bilde.Reset(); const bool bSover = F.plan.gjor == Gjor::Sov && F.bane.empty() && F.steg == 0, bGaar = F.steg > 0 && Fart > 0;
	if (bSover && Bygd.ting.count(F.plan.maal) && Bygd.ting[F.plan.maal].slag == Slag::Hus) return; // ligger inne i huset
	const FVector2D Fot = V.Sted; FLinearColor L = Lys(Fot.X, Fot.Y); L = FMath::Lerp(L, FLinearColor::White, 0.18f); L.A = 1.0f; FStil S; S.Tone = L; S.bSpeil = V.bSpeil;
	if (F.kald()) S.Tone = L = Gang(L, FLinearColor(0.72f, 0.88f, 1.0f)); // blå av kulde
	if (Valgt == F.id) { FStil K; const double Q = 1.0 + 0.05 * FMath::Sin(Tid * 6.0); K.Skala = FVector2D(1.05, 0.6) * Q; K.Tone = Farge(Gull); P->Figur(TEXT("ring"), Fot, K); }
	{ FStil K; K.Skala = FVector2D(0.6, 0.5); K.Tone = FLinearColor(1, 1, 1, 0.4f); P->Figur(TEXT("skygge"), Fot, K); }
	const bool bHover = Dra == EDra::Ingen && Start <= 0.0 && Pekt() == F.id, bStille = F.bane.empty() && F.steg == 0, bFri = F.plan.gjor == Gjor::Ingenting && bStille, bMot = V.bSpeil;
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
		if (V.Figur == TEXT("ned")) Vinkel *= 1.7; if (V.Figur == TEXT("ada")) Y *= 0.4; if (V.Figur == TEXT("bo")) Vinkel += FMath::Sin(V.Hopp) * 2.5; // hver sin måte å gå på
	}
	else if (V.Vaakn > 0.0) { const double Q = FMath::Sin(FMath::Min(1.0, V.Vaakn) * UE_DOUBLE_PI); Bilde = V.Vaakn > 0.5 ? TEXT("_o") : TEXT("_b"); Sk = FVector2D(1.0 - Q * 0.05, 1.0 + Q * 0.09); Vinkel = Q * (bMot ? 5.0 : -5.0); } // strekker seg om morgenen
	else if (F.plan.gjor == Gjor::Arbeid && bStille)
	{
		const TCHAR* N[] = {nullptr, TEXT("r_oks"), TEXT("r_hakke"), TEXT("r_stang"), TEXT("r_kanne"), TEXT("r_hammer"), nullptr}; Redskap = N[static_cast<int32>(F.plan.jobb)]; const double Vei = bMot ? -1.0 : 1.0;
		if (F.plan.jobb == Jobb::Fiske) { const double Napp = FMath::Fmod(Puls, 5.0); Sving = FMath::Sin(Tid * 1.5) * 4.0 + 12.0 - (Napp < 0.5 ? FMath::Sin(Napp * 2.0 * UE_DOUBLE_PI) * 26.0 : 0.0); Bilde = TEXT("_f"); }
		else if (F.plan.jobb == Jobb::Dyrk) { Sving = 26.0 + FMath::Sin(Tid * 5.0) * 16.0; Vinkel = Vei * (7.0 + FMath::Sin(Tid * 2.5) * 3.0); Bilde = TEXT("_f"); if (F.plan.antall > 0) { Redskap = nullptr; Y = FMath::Abs(FMath::Sin(Tid * 6.0)) * 3.0; } }
		else { Sving = St < 0.65 ? FMath::Lerp(30.0, -48.0, FMath::SmoothStep(0.0, 0.65, St)) : St < 0.78 ? FMath::Lerp(-48.0, 66.0, (St - 0.65) / 0.13) : FMath::Lerp(66.0, 30.0, (St - 0.78) / 0.22); Vinkel = Vei * Sving * 0.13; Bilde = Sving < -4.0 ? TEXT("_o") : TEXT("_f"); const double Slag1 = St > 0.75 ? FMath::Exp(-(St - 0.75) * 14.0) : 0.0; Sk = FVector2D(1.0 + Slag1 * 0.06, 1.0 - Slag1 * 0.08); }
	}
	else if (F.plan.gjor == Gjor::Spis && F.plan.begynt) { bMat = true; Bilde = FMath::Fmod(Puls, 0.5) < 0.25 ? TEXT("_m") : TEXT(""); }
	else if (bFri && F.fritid == Fritid::Sitt) { Bilde = Blunk < 0.16 || FMath::Fmod(Puls, 11.0) > 9.4 ? TEXT("_t") : TEXT("_s"); Vinkel = FMath::Sin(Tid * 0.9 + F.id) * 1.6; } // døser av og til
	else if (bFri && F.fritid == Fritid::Prat)
	{
		const bool bSnakker = (static_cast<int32>(Tid / 2.4) + (F.id < F.med ? 1 : 0)) % 2 == 0;
		if (bSnakker) { Bilde = FMath::Fmod(Puls, 1.9) > 1.3 ? TEXT("_f") : FMath::Fmod(Tid * 6.0, 2.0) < 1.0 ? TEXT("_m") : TEXT(""); Y = -FMath::Abs(FMath::Sin(Tid * 6.0)) * 1.5; if (!Bobler.ContainsByPredicate([](const FBoble& O) { return O.Ord.Len() > 4; })) Bobler.Add({Replikk(V.Figur, static_cast<int32>(Tid / 4.8) + F.id), Fot - FVector2D(0, F.barn ? 44 : 53), Farge(Krem), F.partner >= 0 && F.partner == F.med ? HJERTE : -1}); }
		else Vinkel = FMath::Sin(Tid * 4.0) * FMath::Max(0.0, FMath::Sin(Tid * 0.8 + F.id)) * 4.0; // nikker
	}
	else if (bFri && F.fritid == Fritid::Egen)
	{
		if (V.Figur == TEXT("ned")) { Bilde = TEXT("_x"); Vinkel = FMath::Sin(Tid * 34.0) * 1.6; Y = -FMath::Abs(FMath::Sin(Tid * 9.0)) * 3.0; } // skvetter
		else if (V.Figur == TEXT("ida")) { const double Q = FMath::Sin(Tid * 5.0); Bilde = Q > 0.0 ? TEXT("_o") : TEXT("_f"); Sk = FVector2D(1.0 + Q * 0.04, 1.0 - Q * 0.05); } // trener
		else if (V.Figur == TEXT("bo")) { Bilde = FMath::Fmod(Tid, 1.6) < 0.8 ? TEXT("_m") : TEXT("_b"); Vinkel = (bMot ? 1.0 : -1.0) * (5.0 + FMath::Sin(Tid * 2.0) * 2.0); } // koser med fuglen
		else if (V.Figur == TEXT("ada")) { Bilde = TEXT("_b"); Vinkel = FMath::Sin(Tid * 7.0) * 3.0 * FMath::Max(0.0, FMath::Sin(Tid * 1.3)); } // rister på hodet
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

// et lite hjerte av sju ganger seks prikker
void ASkog::Hjerte(FVector2D M, double S)
{
	static const struct { double X, Y, B; } Rad[] = {{1, 0, 2}, {4, 0, 2}, {0, 1, 7}, {0, 2, 7}, {1, 3, 5}, {2, 4, 3}, {3, 5, 1}};
	for (int32 I = 0; I < 2; ++I) for (const auto& Q : Rad) P->Flate(M + FVector2D(Q.X - 3.5 - (I ? 0 : 1), Q.Y - 3.0 - (I ? 0 : 1)) * S, FVector2D(Q.B + (I ? 0 : 2), I ? 1 : 3) * S, I ? Farge(0xff5f86) : Farge(0x3a1230));
	P->Flate(M + FVector2D(-2.5, -2.0) * S, FVector2D(S, S), Farge(0xffd0dc));
}

void ASkog::Boble(const FString& Ord, FVector2D Over, FLinearColor Tone, int32 Ikon)
{
	const double Ib = Ikon >= 0 ? 15.0 : 0.0, B = P->Bredde(Ord) + 10.0 + Ib; const FVector2D H(FMath::RoundToDouble(Over.X - B * 0.5), Over.Y - 18.0); const bool bLys = Tone.R + Tone.G + Tone.B > 2.0f;
	P->Panel(H, FVector2D(FMath::Max(B, 16.0), 16.0), Tone, 1.5); P->Flate(FVector2D(Over.X - 2, Over.Y - 2), FVector2D(4, 2), Tone); P->Flate(FVector2D(Over.X - 1, Over.Y), FVector2D(2, 1.5), Tone);
	if (Ikon >= 0) { FStil S; S.Skala = FVector2D(0.6, 0.6); if (Ikon < KALDT) P->Figur(Varefigur[Ikon], H + FVector2D(11.0, 12.5), S); else if (Ikon == HJERTE) Hjerte(H + FVector2D(11.0, 8.0), 1.0); else P->Figur(Ikon == KALDT ? TEXT("t_kald") : TEXT("t_vinter"), H + FVector2D(Ord.IsEmpty() ? 12.5 : 11.0, 8.0), S); } // tegnene har midten som fotpunkt
	P->Tekst(Ord, FVector2D(H.X + (B < 16.0 ? (16.0 - P->Bredde(Ord)) * 0.5 : 5.0 + Ib), H.Y + 2.0), bLys ? Farge(0x22264a) : FLinearColor::White, 1.0, 0.0, !bLys);
}

bool ASkog::Skjult(FVector2D Fot) const
{
	for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Hus || T.slag == Slag::Lager)
	{
		const bool bHus = T.slag == Slag::Hus; const double X = FMath::Abs(Fot.X - (T.x + T.b * 0.5) * R), Y = (T.y + T.h) * R - 4.0 - Fot.Y;
		if (X < (bHus ? 73.0 : 48.0) && Y > 4.0 && Y < (bHus ? 158.0 : 78.0)) return true;
	}
	return false;
}

void ASkog::TegnVerden()
{
	constexpr int32 Kant = KANT; Bobler.Reset(); P->Bakke(FVector2D(-Kant * R, -Kant * R), FVector2D((Bygd.B + 2 * Kant) * R, (Bygd.H + 2 * Kant) * R), [this](double X, double Y) { return Lys(X, Y); });
	const FVector2D Halv = P->Vindu * 0.5 / FMath::Max(0.2, Zoom * P->Vindu.Y / FMath::Max(1.0, Vindu.Y)); const int32 X0 = FMath::Max(-Kant, FMath::FloorToInt((Kamera.X - Halv.X) / R) - 3), X1 = FMath::Min(Bygd.B + Kant - 1, FMath::CeilToInt((Kamera.X + Halv.X) / R) + 3), Y0 = FMath::Max(-Kant, FMath::FloorToInt((Kamera.Y - Halv.Y) / R) - 2), Y1 = FMath::Min(Bygd.H + Kant - 1, FMath::CeilToInt((Kamera.Y + Halv.Y) / R) + 5);
	const auto Vann = [this](int32 X, int32 Y) { Y = FMath::Clamp(Y, 0, Bygd.H - 1); return X >= 0 && X < Bygd.B && Bygd.vann[Y * Bygd.B + X] != 0; };
	// snøen er en hvit hinne over den samme bakken, litt ujevn, og tynn mot vannet
	if (Sno > 0.0) P->Bakke(FVector2D(-Kant * R, -Kant * R), FVector2D((Bygd.B + 2 * Kant) * R, (Bygd.H + 2 * Kant) * R), [&](double X, double Y)
	{
		const int32 I = FMath::RoundToInt(X / R), J = FMath::RoundToInt(Y / R); const bool bVann = Vann(I, J) || Vann(I - 1, J) || Vann(I, J - 1) || Vann(I - 1, J - 1);
		return Gang(Farge(0xeaf0ff, static_cast<float>(bVann ? 0.0 : Sno * (0.78 + 0.06 * FMath::Sin(I * 0.7 + J * 0.4) + 0.10 * Slump(I, J + 60)))), Lys(X, Y));
	}, true);
	// flate ting på bakken: jorder, solflekker som driver, og glitter i elven
	for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Aaker) { FStil S; S.Tone = Lys((T.x + 0.5) * R, (T.y + 0.5) * R); P->Figur(T.vaat ? TEXT("jordvaat") : TEXT("jordtorr"), Sno > 0.5, FVector2D(T.x + 0.5, T.y + 0.5) * R, S); }
	const double Dagslys = FMath::Clamp(1.0 - (Bygd.tikk % DOGN - 1150) / 200.0, 0.0, 1.0);
	for (int32 I = 0; I < 46; ++I) { const FVector2D S(Slump(I, 1) * Bygd.B * R + FMath::Sin(Tid * 0.13 + I) * 40.0, Slump(I, 2) * Bygd.H * R + FMath::Cos(Tid * 0.11 + I * 2) * 26.0); FStil K; K.Skala = FVector2D(0.8 + Slump(I, 3), 0.45 + Slump(I, 3) * 0.4); K.Tone = Farge(0xffe98a, static_cast<float>((1.0 - Sno) * Dagslys * (0.13 + 0.10 * FMath::Sin(Tid * 0.6 + I * 1.7)))); P->Figur(TEXT("glod"), S, K); }
	for (int32 Y = Y0; Y <= Y1; ++Y) for (int32 X = X0; X <= X1; ++X) if (Vann(X, Y)) for (int32 K = 0; K < 2; ++K) { const double F = FMath::Fmod(Tid * 0.35 + Slump(X * 3 + K, Y), 1.0), B = 6.0 + Slump(X, Y * 5 + K) * 14.0; const FLinearColor L = Lys(X * R, Y * R); P->Flate(FVector2D(X * R + Slump(X + K * 7, Y + 3) * 22.0, (Y + F) * R), FVector2D(B, 1.5), Gang(Farge(0xb8f2f4, static_cast<float>(FMath::Sin(F * UE_DOUBLE_PI) * 0.6)), L)); }

	// alt som står, sortert etter hvor langt fram føttene er
	struct FStaar { double Y; int32 Slag; int32 A, B; }; TArray<FStaar> Q; Q.Reserve(2600);
	for (int32 Y = Y0; Y <= Y1; ++Y) for (int32 X = X0; X <= X1; ++X)
	{
		const bool bInne = X >= 0 && Y >= 0 && X < Bygd.B && Y < Bygd.H; if (Vann(X, Y)) continue;
		if (bInne) if (const Ting* T = Bygd.Paa(X, Y)) { if (T->x == X && T->y + T->h - 1 == Y) Q.Add({(Y + 0.92) * R + T->id * 1e-6, 0, T->id, 0}); if (T->slag != Slag::Tre) continue; }
		const bool bStrand = Vann(X - 1, Y) || Vann(X + 1, Y); if (!bInne && !bStrand && Slump(X, Y + 90) < 0.74) Q.Add({(Y + 0.85) * R, 1, X, Y});
		if (bStrand && Slump(X, Y) < 0.55) Q.Add({(Y + 0.6) * R, 3, X, Y}); else if (Slump(X * 3, Y * 7) < 0.5) Q.Add({(Y + 0.3 + 0.6 * Slump(X, Y + 5)) * R, 2, X, Y});
	}
	for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I) if (const FVis* V = Vis.Find(Bygd.folk[I].id)) Q.Add({V->Sted.Y + 1.0, 4, I, 0});
	for (int32 I = 0; I < Fall.Num(); ++I) Q.Add({Fall[I].Sted.Y, 5, I, 0});
	Q.Sort([](const FStaar& A, const FStaar& B) { return A.Y != B.Y ? A.Y < B.Y : A.Slag != B.Slag ? A.Slag < B.Slag : A.A < B.A; });
	static const TCHAR* Smaatt[] = {TEXT("gress0"), TEXT("gress1"), TEXT("gress2"), TEXT("gress3"), TEXT("gress1"), TEXT("bregne0"), TEXT("bregne1"), TEXT("gress2"), TEXT("sopp"), TEXT("blom0"), TEXT("blom1"), TEXT("blom2")};
	for (const FStaar& S : Q)
	{
		if (S.Slag == 0) TegnTing(Bygd.ting.at(S.A));
		else if (S.Slag == 1) TegnTre(FVector2D((S.A + 0.5) * R + (Slump(S.A, S.B) - 0.5) * 14.0, S.Y), S.A * 131 + S.B * 17, 0.0, 0.0, 1.0f, true);
		else if (S.Slag == 2 || S.Slag == 3) { FStil K; const FVector2D F((S.A + 0.2 + 0.6 * Slump(S.A, S.B + 3)) * R, S.Y); K.Tone = Lys(F.X, F.Y); K.Svai = FMath::Sin(Tid * 1.8 + F.X * 0.03) * 2.6; P->Figur(S.Slag == 3 ? TEXT("siv") : Smaatt[static_cast<int32>(Slump(S.A + 11, S.B * 3) * 11.99)], Sno > 0.15 + 0.7 * Slump(S.A, S.B + 9), F, K); }
		else if (S.Slag == 4) { const Folk& F = Bygd.folk[S.A]; TegnFolk(F, Vis.FindOrAdd(F.id)); }
		else { const FFall& F = Fall[S.A]; const double K = FMath::Min(1.0, F.Tid / 0.85), V = 88.0 * K * K * K - (F.Tid > 0.85 ? FMath::Sin((F.Tid - 0.85) * 30.0) * 3.0 : 0.0); TegnTre(F.Sted, F.Fro, 0.0, V * F.Vei, static_cast<float>(1.0 - FMath::Clamp((F.Tid - 0.95) / 0.2, 0.0, 1.0)), false); }
	}
	// den som står bak et hus eller et lager, vises med omrisset sitt. Den som er valgt, får det i gull
	Bakhus = 0; if (Start <= 0.0) for (const Folk& F : Bygd.folk) if (const FVis* V = Vis.Find(F.id); V && !V->Bilde.IsEmpty() && Skjult(V->Sted)) { FStil K = V->Stil; K.Tone = Valgt == F.id ? Farge(Gull) : Farge(Krem); const FFigur& O = P->Finn(V->Bilde + TEXT("_k")); for (const FVector2D& D : {FVector2D(-0.6, 0), FVector2D(0.6, 0), FVector2D(0, -0.6), FVector2D(0, 0.6)}) P->Figur(O, V->Bildested + D, K); ++Bakhus; }
	for (const FFnugg& F : Fnugg) { FStil K; const double A = F.Liv / F.Alt; K.Tone = Gang(F.Tone, F.Alt > 5.0 ? Lys(F.Sted.X, F.Sted.Y) : FLinearColor::White); K.Tone.A *= static_cast<float>(FMath::Min(1.0, A * 2.5)); K.Vinkel = F.Vri * F.Liv; K.Skala = FVector2D(F.Storrelse, F.Storrelse) * (FCString::Strcmp(F.Figur, TEXT("poff")) == 0 ? 0.6 + A * 0.7 : 1.0); P->Figur(F.Figur, F.Sted + FVector2D(F.Alt > 5.0 ? FMath::Sin(F.Liv * 2.0) * 10.0 : 0.0, 0.0), K); }

	// luften: lysstråler om dagen, tåke mellom trærne og ildfluer om natten
	for (int32 I = 0; I < 16; ++I) { const FVector2D S(Slump(I, 21) * Bygd.B * R, Slump(I, 22) * Bygd.H * R + 80.0); const double Sk = Skygge(S.X, S.Y); FStil K; K.Vinkel = 24.0; K.Skala = FVector2D(0.7 + Slump(I, 23) * 0.9, 1.5); K.Tone = Farge(0xfff0a8, static_cast<float>(Dagslys * Sk * (0.17 + 0.09 * FMath::Sin(Tid * 0.4 + I * 2.3)))); P->Figur(TEXT("straale"), S, K); }
	const double Tk = FMath::Clamp(1.0 - (Bygd.tikk % DOGN) / 500.0, 0.0, 1.0) * 0.26 + 0.10; for (int32 I = 0; I < 34; ++I) { const double B = (Bygd.B + 16) * R; const FVector2D S(FMath::Fmod(Slump(I, 31) * B + Tid * (5.0 + 6.0 * Slump(I, 32)), B) - 8 * R, Slump(I, 33) * (Bygd.H + 8) * R - 4 * R); FStil K; K.Skala = FVector2D(2.2, 1.4) * (0.8 + Slump(I, 34) * 0.7); K.Tone = Gang(Farge(0xbfe6ee, static_cast<float>((Tk + (Start > 0.0 ? 0.3 : 0.0)) * (0.25 + Skygge(S.X, S.Y)))), Lys(S.X, S.Y)); P->Figur(TEXT("taake"), S, K); }
	// snøfnuggene fyller utsnittet og følger bakken når kameraet flytter seg
	if (Sno > 0.0) for (int32 I = 0; I < 320; ++I)
	{
		const FVector2D W = Halv * 2.0 + 60.0; const double Dyp = Slump(I, 53); const auto Rundt = [](double V, double M, double L) { const double D = FMath::Fmod(V - M, L); return M + (D < 0.0 ? D + L : D) - L * 0.5; };
		const FVector2D S(Rundt(Slump(I, 51) * W.X - Tid * (6.0 + 8.0 * Dyp) + FMath::Sin(Tid * 0.8 + I) * 9.0, Kamera.X, W.X), Rundt(Slump(I, 52) * W.Y + Tid * (24.0 + 30.0 * Dyp), Kamera.Y, W.Y));
		FStil K; K.Skala = FVector2D(1, 1) * (0.35 + 0.5 * Dyp); K.Tone = Klar(FMath::Lerp(Lys(S.X, S.Y), FLinearColor::White, 0.5f), static_cast<float>(Sno * (0.45 + 0.45 * Dyp))); P->Figur(TEXT("snofnugg"), S, K);
	}
	if (Dagslys < 0.6 && Sno < 0.5) for (int32 I = 0; I < 90; ++I) { const FVector2D S(Slump(I, 41) * Bygd.B * R + FMath::Sin(Tid * 0.5 + I) * 30.0, Slump(I, 42) * Bygd.H * R + FMath::Cos(Tid * 0.4 + I * 3) * 22.0); const float A = static_cast<float>(FMath::Max(0.0, FMath::Sin(Tid * 1.4 + I * 2.7)) * (1.0 - Dagslys / 0.6)); FStil K; K.Skala = FVector2D(0.14, 0.14); K.Tone = Farge(0xd8ff7a, A * 0.8f); P->Figur(TEXT("glod"), S, K); K.Skala = FVector2D(0.6, 0.6); K.Tone = Farge(0xf6ffd0, A); P->Figur(TEXT("prikk"), S, K); }
	if (Start > 0.0) { Bobler.Reset(); return; }

	// hva de sier, og hva de fikk tak i. Pekes det på noen, vises familien med navn og hjerte
	const int32 Midtpunkt = Valgt ? Valgt : Dra == EDra::Ingen ? Pekt() : 0; const Folk* Fokus = Midtpunkt ? Bygd.Finn(Midtpunkt) : nullptr;
	for (const Folk& F : Bygd.folk)
	{
		const FVis* V = Vis.Find(F.id); if (!V || Valgt == F.id) continue; // panelet sier det samme om den som er valgt
		const bool bHover = Dra == EDra::Ingen && Pekt() == F.id, bVenter = F.plan.gjor == Gjor::Ingenting && F.grunn != Grunn::Ingen && F.fritid != Fritid::Prat; const FVector2D Over = V->Sted - FVector2D(0, (F.fritid == Fritid::Sitt && F.steg == 0 && F.plan.gjor == Gjor::Ingenting ? 47 : 53) - (F.barn ? 9 : 0) - FMath::Sin(Tid * 3.0 + F.id) * 1.5); const double Naa = FMath::Fmod(Tid + F.id * 2.3, 9.0);
		// til vanlig bare små tegn: ? vil ha en oppgave, ! mangler noe. Teksten kommer når man peker
		if (bHover) { const FString Navn(UTF8_TO_TCHAR(F.navn.c_str())); Bobler.Add({KortUnder(Mus) == F.id ? Navn : Navn + TEXT(" - ") + UTF8_TO_TCHAR(Bygd.Gjoremaal(F).c_str()), Over, Farge(Morkt)}); continue; }
		if (Fokus && Familie(*Fokus, F)) { Bobler.Add({UTF8_TO_TCHAR(F.navn.c_str()), Over, Farge(Krem), HJERTE}); continue; }
		if (F.kald()) { Bobler.Add({TEXT(""), Over, Farge(0xcfe6ff), KALDT}); continue; }
		if (!bVenter) continue;
		const int32 Jobbvare = F.jobb == Jobb::Gruve ? STEIN : F.jobb == Jobb::Fiske ? FISK : F.jobb == Jobb::Dyrk ? KAAL : VED;
		switch (F.grunn)
		{
		case Grunn::TrengerOppgave: if (Naa < 2.5) Bobler.Add({TEXT("?"), Over, Farge(Gull)}); break;
		case Grunn::ForKaldt: if (Naa < 2.5) Bobler.Add({TEXT("?"), Over, Farge(Gull), FROST}); break; // jorden er frosset, vil ha noe annet å gjøre
		case Grunn::ManglerVed: Bobler.Add({TEXT("!"), Over, Farge(Krem), VED}); break;
		case Grunn::ManglerStein: Bobler.Add({TEXT("!"), Over, Farge(Krem), STEIN}); break;
		case Grunn::FulltLager: Bobler.Add({TEXT("Full"), Over, Farge(Krem), Jobbvare}); break;
		case Grunn::Vokser: case Grunn::Opptatt: case Grunn::IngenTomt: case Grunn::IngentingAaBaere: case Grunn::Leker: break;
		default: Bobler.Add({TEXT("!"), Over, Farge(Rodt)}); break;
		}
	}
	// bobler som ville dekket hverandre, stables oppover
	Bobler.Sort([](const FBoble& A, const FBoble& B) { return A.Over.Y != B.Over.Y ? A.Over.Y > B.Over.Y : A.Over.X < B.Over.X; }); TArray<FBox2D> Opptatt;
	for (const FBoble& O : Bobler) { const double H = P->Bredde(O.Ord) * 0.5 + 8.0; FVector2D Pl = O.Over; for (int32 I = 0; I < 12; ++I) { bool bDekker = false; for (const FBox2D& A : Opptatt) if (Pl.X + H > A.Min.X && Pl.X - H < A.Max.X && Pl.Y > A.Min.Y && Pl.Y - 22.0 < A.Max.Y) { Pl.Y = A.Min.Y - 1.0; bDekker = true; } if (!bDekker) break; } Opptatt.Add(FBox2D(Pl - FVector2D(H, 22.0), Pl + FVector2D(H, 0.0))); Boble(O.Ord, Pl, O.Tone, O.Ikon); }
	for (const FOppsprett& O : Oppsprett) { const double Y = -26.0 * (1.0 - FMath::Exp(-O.Tid * 4.0)), S = 1.0 + 0.5 * FMath::Exp(-O.Tid * 9.0); const float A = static_cast<float>(FMath::Clamp((1.3 - O.Tid) * 3.0, 0.0, 1.0)); FStil K; K.Tone.A = A; if (O.Vare >= 0) P->Figur(Varefigur[O.Vare], O.Sted + FVector2D(14, Y + 13), K); P->Tekst(O.Tekst, O.Sted + FVector2D(O.Vare >= 0 ? -8 : 0, Y), Farge(Gull, A), S, 0.5); }

	// det man peker på mens noen er valgt: ring rundt, og hva et klikk vil bety
	if (const Jobb J = Bygd.JobbPaa(Maal.X, Maal.Y); Valgt && J != Jobb::Ingen)
	{
		FVector2D Mt = (FVector2D(Maal.X, Maal.Y) + 0.5) * R, St(1, 1); if (const Ting* T = Bygd.Paa(Maal.X, Maal.Y)) { Mt = FVector2D(T->x + T->b * 0.5, T->y + T->h * 0.5) * R; St = FVector2D(T->b, T->h); }
		FStil K; K.Skala = St * (1.0 + 0.06 * FMath::Sin(Tid * 8.0)); K.Tone = Farge(Gull); P->Figur(TEXT("ring"), Mt, K);
		Boble(UTF8_TO_TCHAR(Bygd::Tekst(J)), TilVerden(Mus) - FVector2D(0, 8), Farge(Jobbfarge[static_cast<int32>(J)]));
	}
	if (Dra == EDra::Bygg)
	{
		const FIntPoint Q1 = Byggested(DraSlag, Mus); int B, H; Bygd::Storrelse(DraSlag, B, H); const bool bAaker = DraSlag == Slag::Aaker; bool bNoe = false;
		if (bAaker) { for (int32 I = 0; I < 6; ++I) { const int32 X = Q1.X + I % 3, Y = Q1.Y + I / 3; const bool bOk = Bygd.KanBygge(DraSlag, X, Y); bNoe |= bOk; FStil K; K.Tone = bOk ? FLinearColor(0.8f, 1.0f, 0.8f, 0.9f) : FLinearColor(1.0f, 0.3f, 0.3f, 0.5f); P->Figur(TEXT("jordtorr"), (FVector2D(X, Y) + 0.5) * R, K); } B = 3; H = 2; }
		else { bNoe = Bygd.KanBygge(DraSlag, Q1.X, Q1.Y); for (int32 Y = 0; Y < H; ++Y) for (int32 X = 0; X < B; ++X) { const bool bOk = Bygd.Fri(Q1.X + X, Q1.Y + Y) && (!Bygd.Paa(Q1.X + X, Q1.Y + Y) || Bygd.Paa(Q1.X + X, Q1.Y + Y)->slag == Slag::Spire); P->Flate(FVector2D(Q1.X + X, Q1.Y + Y) * R + 1.0, FVector2D(R - 2, R - 2), bOk ? Farge(Gront, 0.5f) : Farge(Rodt, 0.6f)); } FStil K; if (DraSlag == Slag::Hus) K.Skala = FVector2D(HS, HS); K.Tone = bNoe ? FLinearColor(1, 1, 1, 0.8f) : FLinearColor(1.0f, 0.5f, 0.5f, 0.6f); P->Figur(DraSlag == Slag::Hus ? TEXT("hus") : TEXT("lager"), FVector2D(Q1.X + B * 0.5, Q1.Y + H) * R - FVector2D(0, 4), K); }
		if (!bNoe) Boble(TEXT("Needs open ground"), FVector2D(Q1.X + B * 0.5, Q1.Y) * R - FVector2D(0, bAaker ? 6 : 76), Farge(Rodt));
	}
}

void ASkog::TegnFlate()
{
	const double B = P->Vindu.X / (P->Vindu.Y / 540.0); const FLinearColor Bunn = Farge(Morkt, 0.88f), Svak = Farge(0x8f9cc4);
	for (int32 I = 0; I < 6; ++I) { const FLinearColor V(0.02f, 0.03f, 0.10f, 0.018f); const double D = 10.0 * (6 - I); P->Flate(FVector2D(0, 0), FVector2D(D, 540), V); P->Flate(FVector2D(B - D, 0), FVector2D(D, 540), V); P->Flate(FVector2D(0, 0), FVector2D(B, D * 0.7), V); P->Flate(FVector2D(0, 540 - D), FVector2D(B, D), V); }

	// øverst til venstre: varene og målet i samme panel. Streken viser hvor fullt lageret er: grønn, gul over 60 prosent og rød når det nesten er fullt
	int32 F = 0, T = 1; const FString Ml = Mal(F, T); const FString Antall = FString::Printf(TEXT("%d/%d"), FMath::Max(0, F), T); int32 Rom = 0; for (auto& [Id, Q] : Bygd.ting) if (Q.slag == Slag::Lager) Rom += Bygd::Rom();
	const double Bredde = FMath::Max(200.0, Ml.IsEmpty() ? 0.0 : P->Bredde(Ml) + P->Bredde(Antall) + 34.0); P->Panel(FVector2D(MARG, MARG), Venstre = FVector2D(Bredde, Ml.IsEmpty() ? TOPP : TOPP + 26.0), Bunn, 2.0);
	for (int32 V = 0; V < VARER; ++V) { const int32 N = Bygd.Antall(static_cast<Vare>(V)); const double X = MARG + 10.0 + V * 48.0; FStil S; S.Skala = FVector2D(0.8, 0.8); S.Tone.A = N ? 1.0f : 0.4f; P->Figur(Varefigur[V], FVector2D(X + 8.0, MARG + 18.5), S); P->Tekst(FString::FromInt(N), FVector2D(X + 21.0, MARG + 7.0), N ? FLinearColor::White : Svak); const double Fullt = Rom ? FMath::Min(1.0, static_cast<double>(N) / Rom) : 0.0; P->Flate(FVector2D(X, MARG + 20), FVector2D(38, 2), Farge(0x3a4a78)); P->Flate(FVector2D(X, MARG + 20), FVector2D(38.0 * Fullt, 2), Farge(Fullt > 0.9 ? Rodt : Fullt > 0.6 ? Gull : Gront)); }
	if (!Ml.IsEmpty())
	{
		const double Y = MARG + TOPP; P->Flate(FVector2D(MARG + 10, Y), FVector2D(Bredde - 20, 1), Farge(0x3a4a78, 0.7f)); P->Tekst(Ml, FVector2D(MARG + 10, Y + 5), Malpop > 0.0 ? Farge(0x8ff0b4) : Farge(Krem)); P->Tekst(Antall, FVector2D(MARG + Bredde - 10, Y + 5), Svak, 1.0, 1.0);
		P->Flate(FVector2D(MARG + 10, Y + 20), FVector2D(Bredde - 20, 2), Farge(0x3a4a78)); P->Flate(FVector2D(MARG + 10, Y + 20), FVector2D((Bredde - 20) * FMath::Clamp(static_cast<double>(FMath::Max(0, F)) / T, 0.0, 1.0), 2), Farge(Gull));
	}

	// øverst til høyre: dagen, døgnet og farten i ett panel
	{
		static const TCHAR* Tegn[] = {TEXT("t_vaar"), TEXT("t_sommer"), TEXT("t_host"), TEXT("t_vinter")}; const FForraad Fo = Forraad(); const auto Dager = [](int32 N, const TCHAR* En, const TCHAR* Flere) { return FString::Printf(TEXT("%d %s"), N, N == 1 ? En : Flere); };
		const FString Dag = FString::Printf(TEXT("Day %d"), Bygd.Dag()), Aarstekst = Fo.bVinter ? TEXT("Winter: ") + Dager(Fo.Dager, TEXT("day left"), TEXT("days left")) : TEXT("Winter in ") + Dager(Bygd.DagerTilVinter(), TEXT("day"), TEXT("days"));
		const double Ab = P->Bredde(Aarstekst), Db = P->Bredde(Dag) + Ab + 32.0, Alt = Db + 40.0 + 3 * KNAPP + 32.0, X = B - MARG - Alt, Dg = static_cast<double>(Bygd.tikk % DOGN) / DOGN; Hoyre = Alt; P->Panel(FVector2D(X, MARG), FVector2D(Alt, TOPP), Bunn, 2.0); P->Tekst(Dag, FVector2D(X + 10, MARG + 7), FLinearColor::White);
		{ FStil S; S.Skala = FVector2D(0.7, 0.7); P->Figur(Tegn[static_cast<int32>(Bygd.Tid())], FVector2D(X + Db - Ab - 1.0, MARG + 12), S); P->Tekst(Aarstekst, FVector2D(X + 10 + Db - Ab, MARG + 7), Fo.bVinter || Bygd.DagerTilVinter() <= AARSDAGER ? Farge(0xcfe6ff) : Svak); }
		const double Bx = X + Db + 19.0; P->Flate(FVector2D(Bx, MARG + 11), FVector2D(40, 2), Farge(0x4a5c90)); P->Flate(FVector2D(Bx + 40.0 * NATT / DOGN, MARG + 11), FVector2D(40.0 * (DOGN - NATT) / DOGN, 2), Farge(0x7d4cc0)); P->Flate(FVector2D(Bx - 2.5 + 40 * Dg, MARG + 9.5), FVector2D(5, 5), Bygd.Natt() ? Farge(0xdfe8ff) : Farge(Gull));
		for (int32 I = 0; I < 3; ++I) { const bool bPaa = (I == 0 && Fart == 0) || (I == 1 && Fart == 1) || (I == 2 && Fart > 1); const FVector2D H = Fartsted(I) + FVector2D(0, 7); const FLinearColor C = bPaa ? Farge(Gull) : KnappUnder(Mus) == I ? FLinearColor::White : Svak; if (I == 0) { P->Flate(H + FVector2D(6, 0), FVector2D(3, 10), C); P->Flate(H + FVector2D(11, 0), FVector2D(3, 10), C); } else for (int32 K = 0; K < I; ++K) for (int32 J = 0; J < 5; ++J) P->Flate(H + FVector2D((I == 1 ? 7 : 4) + K * 6 + J, J), FVector2D(1, 10 - J * 2), C); }
	}

	// under dagen: hvor lenge maten og veden varer, og det viktigste å gjøre nå. Streken er full når det rekker vinteren ut
	if (Vinterpanel())
	{
		const FForraad Fo = Forraad(); const FVector2D H = Vintersted(); P->Panel(H, FVector2D(VB, VH), Bunn, 2.0);
		const auto Rad = [&](double Y, const TCHAR* Bilde, const TCHAR* Navn, int32 Har, int32 Per, int32 Mangler, const TCHAR* En, const TCHAR* Flere)
		{
			const int32 N = Har / Per; const double Q = static_cast<double>(Har) / FMath::Max(1, Har + Mangler); const FLinearColor C = !Mangler ? Farge(0x8ff0b4) : Q >= 0.5 ? Farge(Gull) : Farge(0xff8a7c); FStil S; S.Skala = FVector2D(0.8, 0.8);
			P->Figur(Bilde, H + FVector2D(20, Y + 13), S); P->Tekst(Navn, H + FVector2D(38, Y), FLinearColor::White); P->Tekst(N ? FString::Printf(TEXT("%d %s"), N, N == 1 ? En : Flere) : FString(TEXT("Less than 1 ")) + En, H + FVector2D(VB - 10, Y), C, 1.0, 1.0);
			P->Flate(H + FVector2D(38, Y + 14), FVector2D(VB - 48, 2), Farge(0x3a4a78)); P->Flate(H + FVector2D(38, Y + 14), FVector2D((VB - 48) * Q, 2), C);
		};
		Rad(10, TEXT("i_3"), TEXT("Food"), Fo.Mat, Fo.MatPerDag, Fo.ManglerMat, TEXT("day"), TEXT("days")); Rad(40, TEXT("i_0"), TEXT("Firewood"), Fo.Ved, Fo.VedPerNatt, Fo.ManglerVed, TEXT("night"), TEXT("nights"));
		P->Flate(H + FVector2D(10, 70), FVector2D(VB - 20, 1), Farge(0x3a4a78, 0.7f)); P->Tekst(Raad(Fo), H + FVector2D(10, 78), Farge(Krem));
	}

	// midt på øverst: det som nettopp skjedde
	for (int32 I = 0; I < FMath::Min(SYNLIG, Meldinger.Num()); ++I)
	{
		const FMelding& M = Meldinger[I]; const float A = static_cast<float>(FMath::Clamp(FMath::Min(M.Tid * 5.0, (7.0 - M.Tid) * 2.0), 0.0, 1.0)); const double Ib = M.Ikon ? 18.0 : 0.0, L = P->Bredde(M.Tekst) + 20.0 + Ib; const FVector2D H(FMath::RoundToDouble((B - L) * 0.5), 70.0 + I * 26.0 - 6.0 * FMath::Exp(-M.Tid * 9.0));
		P->Panel(H, FVector2D(L, 22), Farge(Morkt, 0.92f * A), 2.0); if (M.Ikon && FCString::Strcmp(M.Ikon, TEXT("hjerte")) == 0) { if (A > 0.5f) Hjerte(H + FVector2D(16, 11), 1.3); } else if (M.Ikon) { FStil S; S.Skala = FVector2D(0.7, 0.7); S.Tone.A = A; P->Figur(M.Ikon, H + FVector2D(16, 11), S); } P->Tekst(M.Tekst, H + FVector2D(10 + Ib, 6), Klar(M.Tone, A));
	}

	const auto Hint = [&](const FString& Ord, double Midt, double Ekstra) { const double L = P->Bredde(Ord) + 16.0 + Ekstra, X = FMath::Clamp(Midt - L * 0.5, MARG, B - MARG - L); P->Panel(FVector2D(X, 540.0 - MARG - KH - 27.0), FVector2D(L, 20), Farge(Morkt, 0.95f), 2.0); P->Tekst(Ord, FVector2D(X + 8, 540.0 - MARG - KH - 22.0), FLinearColor::White); return X + P->Bredde(Ord) + 14.0; };

	// nederst til venstre: ett portrett per person, med merke for jobben. Rød kant betyr sulten
	const int32 Over = Dra == EDra::Ingen && !PanelUnder(Mus) ? KortUnder(Mus) : 0; static const TCHAR* Jobbredskap[] = {nullptr, TEXT("r_oks"), TEXT("r_hakke"), TEXT("r_stang"), TEXT("r_kanne"), TEXT("r_hammer"), nullptr};
	// ligger kortene oppå hverandre, tegnes det man peker på og det som er valgt til slutt, og merkene står på den siden som synes
	const bool bTett = Kortsteg() < KB; TArray<int32> Rekke; for (int32 Runde = 0; Runde < 3; ++Runde) for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I) if ((Bygd.folk[I].id == Over ? 2 : Bygd.folk[I].id == Valgt ? 1 : 0) == Runde) Rekke.Add(I);
	const Folk* Fokus = Valgt || Over ? Bygd.Finn(Valgt ? Valgt : Over) : nullptr;
	for (const int32 I : Rekke)
	{
		const double Mx = bTett ? 0.0 : KB - 13.0; const Folk& A = Bygd.folk[I]; const FVis* V = Vis.Find(A.id); if (!V) continue;
		const bool bValgt = Valgt == A.id; const FVector2D H = Kortsted(I) - FVector2D(0, Over == A.id || bValgt ? 3 : 0); const uint32 C = Jobbfarge[static_cast<int32>(A.jobb)]; const float De = 1.0f;
		if (bValgt) P->Panel(H - FVector2D(2, 2), FVector2D(KB + 4, KH + 4), Farge(Gull), 0.0); else if (A.sult < 2500) P->Panel(H - FVector2D(1.5, 1.5), FVector2D(KB + 3, KH + 3), Farge(Rodt, De * (0.7f + 0.3f * static_cast<float>(FMath::Sin(Tid * 5.0)))), 0.0); P->Panel(H, FVector2D(KB, KH), Over == A.id ? Farge(0x3a4f86, De) : Farge(Panelfarge, De * 0.95f), 2.0);
		FFigur Fi = P->Finn(TEXT("f_") + V->Figur); Fi.Hjorne.X += Fi.Fot.X - 27.0f; Fi.Fot.X = 27.0f; Fi.Storrelse.X = 54.0f; FStil S; S.Skala = FVector2D(0.7, 0.7); S.Bunn = 0.62f; S.Tone.A = De; P->Figur(Fi, H + FVector2D(KB * 0.5, KH - 5.0 + (Fi.Fot.Y - Fi.Storrelse.Y * 0.62) * 0.7), S);
		if (A.kald()) { FStil K; K.Skala = FVector2D(0.6, 0.6); P->Figur(TEXT("t_kald"), H + FVector2D(7, bTett ? 24 : 8), K); }
		P->Flate(H + FVector2D(4, KH - 5), FVector2D(KB - 8, 2), Farge(A.jobb == Jobb::Ingen ? 0x4a5c90 : C, De));
		if (Fokus && Fokus->id != A.id && Familie(*Fokus, A)) Hjerte(H + FVector2D(bTett ? 9 : KB - 9, KH - 13), 1.4);
		if (A.barn) continue; // barn leker, og venter ikke på en oppgave
		if (A.jobb == Jobb::Ingen) { P->Panel(H + FVector2D(Mx, -3), FVector2D(16, 16), Farge(Gull, De), 1.0); P->Tekst(TEXT("?"), H + FVector2D(Mx + 8, -1), Farge(0x22264a, De), 1.0, 0.5, false); }
		else { P->Panel(H + FVector2D(Mx, -3), FVector2D(16, 16), Farge(C, De), 1.0); FStil K; K.Tone.A = De; if (const TCHAR* N = Jobbredskap[static_cast<int32>(A.jobb)]) { K.Skala = FVector2D(0.34, 0.34); P->Figur(N, H + FVector2D(Mx + 4, 11), K); } else { K.Skala = FVector2D(0.5, 0.5); P->Figur(TEXT("i_0"), H + FVector2D(Mx + 8, 9), K); } }
	}
	if (Over && !Valgt) for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I) if (Bygd.folk[I].id == Over) Hint(FString(UTF8_TO_TCHAR(Bygd.folk[I].navn.c_str())) + TEXT(" - ") + UTF8_TO_TCHAR(Bygd.Gjoremaal(Bygd.folk[I]).c_str()), Kortsted(I).X + KB * 0.5, 0.0);

	// nederst til høyre: det man kan bygge. Navn og pris kommer når man peker
	const int32 Vo = Dra == EDra::Ingen && !PanelUnder(Mus) ? VerktoyUnder(Mus) : -1; for (int32 I = 0; I < 3; ++I)
	{
		const FVector2D H = Verktoysted(I) - FVector2D(0, Vo == I ? 3 : 0); P->Panel(H, FVector2D(KB, KH), Vo == I ? Farge(0x3a4f86) : Farge(Panelfarge, 0.95f), 2.0); FStil S;
		if (I == 0) for (int32 K = 0; K < 4; ++K) { S.Skala = FVector2D(0.48, 0.48); const FVector2D Q = H + FVector2D(12.5 + (K % 2) * 15.0, 14.5 + (K / 2) * 15.0); P->Figur(TEXT("jordvaat"), Q, S); FStil W; W.Skala = FVector2D(0.4, 0.4); P->Figur(K % 3 ? TEXT("v_spire") : TEXT("v_kal"), Q + FVector2D(0, 6), W); } else { S.Skala = I == 1 ? FVector2D(0.31, 0.31) : FVector2D(0.23, 0.23); P->Figur(I == 1 ? TEXT("lager") : TEXT("hus"), H + FVector2D(KB * 0.5, I == 1 ? 34 : 38), S); }
	}
	if (Vo >= 0)
	{
		int32 Pris[2] = {}; Bygd::Pris(Verktoy[Vo], Pris[0], Pris[1]); const int32 Ant = (Pris[0] > 0) + (Pris[1] > 0); double X = Hint(Verktoynavn[Vo], Verktoysted(Vo).X + KB * 0.5, Ant ? Ant * 34.0 + 4.0 : P->Bredde(TEXT("Free")) + 8.0); const double Y = 540.0 - MARG - KH - 22.0;
		for (int32 V = 0; V < 2; ++V) if (Pris[V]) { FStil W; W.Skala = FVector2D(0.6, 0.6); P->Figur(Varefigur[V], FVector2D(X + 7, Y + 10.5), W); P->Tekst(FString::FromInt(Pris[V]), FVector2D(X + 16, Y), Bygd.Antall(static_cast<Vare>(V)) >= Pris[V] ? FLinearColor::White : Farge(0xff8a7c)); X += 34.0; } if (!Ant) P->Tekst(TEXT("Free"), FVector2D(X, Y), Farge(Gull));
	}

	// jobbpanelet: ett ikon per jobb. Den personen har nå, er fylt
	if (const Folk* A = Valgt ? Bygd.Finn(Valgt) : nullptr)
	{
		const FVector2D Inn(0, 6.0 * FMath::Exp(-Paneltid * 16.0)), H = Panelsted + Inn; const int32 Jo = JobbUnder(Mus); P->Panel(H - FVector2D(1.5, 1.5), FVector2D(PB + 3, PH + 3), Farge(Gull, 0.9f), 2.0); P->Panel(H, FVector2D(PB, PH), Farge(Morkt), 0.0);
		const FString Eget(UTF8_TO_TCHAR(A->navn.c_str())), Make = Navn(A->partner); P->Tekst(Eget, H + FVector2D(10, 7), Farge(Gull)); if (!Make.IsEmpty()) { const double Nb = P->Bredde(Eget); Hjerte(H + FVector2D(20 + Nb, 12), 1.0); P->Tekst(Make, H + FVector2D(30 + Nb, 7), Farge(0xff9ab8)); } P->Tekst(UTF8_TO_TCHAR(Bygd.Gjoremaal(*A).c_str()), H + FVector2D(PB - 10, 7), Svak, 1.0, 1.0);
		if (A->barn)
		{
			// et barn har ingen jobber: alder, foreldre, og når det blir voksent
			const auto Dager = [](int32 N) { return FString::Printf(TEXT("%d %s"), N, N == 1 ? TEXT("day") : TEXT("days")); }; const FString Mor = Navn(A->mor), Far = Navn(A->far);
			P->Tekst(FString(A->kvinne ? TEXT("Girl, ") : TEXT("Boy, ")) + (A->alder ? Dager(A->alder) + TEXT(" old") : FString(TEXT("born today"))), H + FVector2D(10, 28), FLinearColor::White);
			P->Tekst(Mor.IsEmpty() && Far.IsEmpty() ? FString(TEXT("The parents have left")) : TEXT("Child of ") + (Mor.IsEmpty() ? Far : Far.IsEmpty() ? Mor : Mor + TEXT(" and ") + Far), H + FVector2D(10, 45), Farge(0xff9ab8));
			P->Tekst(TEXT("Grows up in ") + Dager(FMath::Max(1, familie::VOKSEN_ALDER - A->alder)), H + FVector2D(10, 62), Farge(Krem));
		}
		else for (int32 I = 0; I < 7; ++I)
		{
			const Jobb J = JOBBVALG[I]; const int32 Nr = static_cast<int32>(J); const bool bNaa = A->jobb == J, bO = Jo == I; const FVector2D Q = Jobbsted(I) + Inn + FVector2D(2, bO ? -2 : 0); const double Bb = JB - 4.0;
			P->Panel(Q, FVector2D(Bb, JH - 2.0), bNaa ? Farge(Jobbfarge[Nr]) : bO ? Farge(0x3a4f86) : Farge(Panelfarge), 2.0);
			FStil K; if (const TCHAR* N = Jobbredskap[Nr]) { K.Skala = FVector2D(0.62, 0.62); P->Figur(N, Q + FVector2D(Bb * 0.5 - 7.0, 25), K); }
			else if (J == Jobb::Baer) for (int32 V = 0; V < 3; ++V) { K.Skala = FVector2D(0.7, 0.7); P->Figur(Varefigur[V == 2 ? 0 : V], Q + FVector2D(Bb * 0.5 + (V == 2 ? 0 : V ? 7 : -7), V == 2 ? 16 : 24), K); }
			else { K.Skala = FVector2D(0.6, 0.6); P->Figur(TEXT("baal"), Q + FVector2D(Bb * 0.5, 23), K); K.Skala = FVector2D(0.5, 0.5); for (int32 F1 = 0; F1 < 3; ++F1) P->Figur(*FString::Printf(TEXT("flamme%d"), F1), Q + FVector2D(Bb * 0.5, 20), K); }
			P->Tekst(UTF8_TO_TCHAR(Bygd::Tekst(J)), Q + FVector2D(Bb * 0.5, 28), bNaa || bO ? FLinearColor::White : Farge(Krem), 1.0, 0.5);
		}
		if (!A->barn) P->Tekst(TEXT("Or click a tree, a rock, a field..."), H + FVector2D(PB * 0.5, PH - 17.0), Svak, 1.0, 0.5);
	}
	if (bMeny) { P->Flate(FVector2D(0, 0), FVector2D(B, 540), Farge(0x0a1028, 0.6f)); P->Panel(FVector2D(B * 0.5 - 100, 170), FVector2D(200, 248), Farge(Morkt), 5.0); P->Tekst(TEXT("Paused"), FVector2D(B * 0.5, 184), Farge(Gull), 2.0, 0.5); const bool bForrige = Forrige(); const TCHAR* K[] = {TEXT("Continue"), bSikker ? TEXT("Sure? Click once more") : TEXT("New forest"), TEXT("Previous town"), TEXT("Save and quit")}; for (int32 I = 0; I < 4; ++I) { const bool bO = KnappUnder(Mus) == MENY[I] && (I != 2 || bForrige); P->Panel(FVector2D(B * 0.5 - 80, 216 + I * 40 - (bO ? 2 : 0)), FVector2D(160, 30), I == 1 && bSikker ? Farge(bO ? 0xd84a40 : 0xb23a34) : bO ? Farge(0x3a4f86) : Farge(Panelfarge)); P->Tekst(K[I], FVector2D(B * 0.5, 225 + I * 40 - (bO ? 2 : 0)), I == 2 && !bForrige ? Farge(0x5f6e9a) : FLinearColor::White, 1.0, 0.5); }
		// lydstyrken: ti streker å klikke på, og en knapp som slår lyden av
		const int32 O = KnappUnder(Mus), Na = FMath::RoundToInt(Lyd->Volum * 10.0f); const double M = B * 0.5; P->Tekst(TEXT("Sound"), FVector2D(M - 80, 386), Farge(Krem));
		for (int32 I = 0; I < 10; ++I) { const double H = 5.0 + I; P->Flate(FVector2D(M - 39 + I * 8, 398 - H), FVector2D(6, H), I < Na && !Lyd->bStille ? Farge(Gull) : O >= 20 && I <= O - 20 ? Farge(0x8f9cc4) : Farge(0x3a4a78)); }
		P->Panel(FVector2D(M + 46, 381), FVector2D(34, 20), O == 13 ? Farge(0x3a4f86) : Farge(Panelfarge), 2.0); P->Tekst(Lyd->bStille ? TEXT("Off") : TEXT("On"), FVector2D(M + 63, 386), Lyd->bStille ? Farge(0xff8a7c) : FLinearColor::White, 1.0, 0.5); }
}

void ASkog::TegnStart()
{
	// svart, noen linjer, og så øyne som blunker seg opp
	const double B = P->Vindu.X / (P->Vindu.Y / 540.0), T = Startlengde - Start; double Aapen = 0.0;
	if (T > 6.0) { const double Q = T - 6.0; Aapen = Q < 1.0 ? FMath::Sin(Q * UE_DOUBLE_PI) * 0.22 : Q < 2.2 ? FMath::Sin((Q - 1.0) / 1.2 * UE_DOUBLE_PI) * 0.5 : FMath::SmoothStep(2.2, 4.2, Q) * 1.3; }
	if (Start <= 1.5) Aapen = FMath::Max(Aapen, 1.3 * (1.0 - Start / 1.5));
	const FLinearColor S = Farge(0x050712); for (int32 I = 0; I < 48; ++I) { const double X = B * I / 48.0, U = (I + 0.5) / 24.0 - 1.0, H = 270.0 * Aapen * FMath::Sqrt(FMath::Max(0.0, 1.0 - U * U * 0.55)); if (H >= 270.0) continue; for (int32 K = 0; K < 5; ++K) { const FLinearColor F = K < 4 ? Klar(S, 0.25f + K * 0.18f) : S; const double E = K * 9.0; P->Flate(FVector2D(X, K < 4 ? 270.0 - H - E - 9.0 : 0.0), FVector2D(B / 48.0 + 0.5, K < 4 ? 9.0 : FMath::Max(0.0, 270.0 - H - E)), F); P->Flate(FVector2D(X, 270.0 + H + E), FVector2D(B / 48.0 + 0.5, K < 4 ? 9.0 : FMath::Max(0.0, 270.0 - H - E)), F); } }
	const auto Linje = [&](const TCHAR* Ord, double Fra, double Til, double Y, uint32 C) { const float A = static_cast<float>(FMath::Clamp((T - Fra) * 2.0, 0.0, 1.0) * FMath::Clamp((Til - T) * 2.0, 0.0, 1.0)); if (A > 0.0f) P->Tekst(Ord, FVector2D(B * 0.5, Y), Farge(C, A), 2.0, 0.5); };
	Linje(TEXT("The wagon stopped in the night."), 0.4, 5.8, 220, Krem); Linje(TEXT("Someone said: \"This is far enough.\""), 2.0, 5.8, 254, Krem); Linje(TEXT("Then it left."), 3.8, 5.8, 288, Gull); Linje(TEXT("Four people. One fire. A very big forest."), 10.4, 14.6, 90, Krem);
}
