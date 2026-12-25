#include "Nabotegning.h"

#include "Aakertegn.h"
#include "Kjerne/Tall.h"
#include "Pensel.h"

#include <algorithm>

using namespace gard;

namespace
{
constexpr double RUTEN = 32.0, FOLK = 0.7, HUSET = 1.12, FANGEMERKE = 0.36; // som R, FS og HS i Spill.h
double Flis(int32 A, int32 B) { const double N = FMath::Sin(A * 127.1 + B * 311.7) * 43758.5453; return N - FMath::FloorToDouble(N); }
FLinearColor Ganget(const FLinearColor& A, const FLinearColor& B) { return FLinearColor(A.R * B.R, A.G * B.G, A.B * B.B, A.A * B.A); }
FString TilFString(const std::string& T) { return FString(UTF8_TO_TCHAR(T.c_str())); }
void Skyggen(UPensel* P, FVector2D Fot, double B, double H, float A) { FStil K; K.Skala = FVector2D(B, H); K.Tone = FLinearColor(1, 1, 1, A); P->Figur(TEXT("skygge"), Fot, K); }
}

// ------------------------------------------------ hvilke byer som er i bildet
void FNabotegning::FinnByer(const FNabosyn& S)
{
	// planen regnes ut på nytt bare når byen er endret, eller når noen begynner eller slutter å se den
	const FIntRect Rute = S.P->Synlig(); constexpr int32 REKKE = (byplan::RADER + 1) * byplan::GATE + 4, TVERS = (byplan::TOMTER + 1) * byplan::TOMT; TArray<FSynligby> Nye;
	for (int32 I = 0; I < static_cast<int32>(S.Verden->byer.size()); ++I)
	{
		const nabo::By& B = S.Verden->byer[I]; const nabo::Vet& K = S.Verden->vet[I]; const int32 X = B.x + S.Hjorne.X, Y = B.y + S.Hjorne.Y; if (X + TVERS < Rute.Min.X || X - TVERS > Rute.Max.X || Y + REKKE < Rute.Min.Y || Y - REKKE > Rute.Max.Y) continue;
		bool bSer = false; for (int32 J = -1; J <= 1 && !bSer; ++J) for (int32 A = -1; A <= 1 && !bSer; ++A) bSer = S.Sikt(X + A * byplan::TOMT, Y + J * byplan::GATE) == ENabosikt::Synlig;
		if (!bSer && !K.sett) continue; // bare hørt om: da vet ingen hvordan den ser ut
		const byplan::Grunnlag G = bSer ? byplan::Fra(B, S.Vi->dag) : byplan::Fra(B, K, S.Vi->dag);
		FSynligby* Fra = Byer.FindByPredicate([I](const FSynligby& Q) { return Q.By == I; }); FSynligby N; N.By = I; N.bSer = bSer;
		const auto Likt = [](const byplan::Grunnlag& A, const byplan::Grunnlag& C) { return A.x == C.x && A.y == C.y && A.fro == C.fro && A.hus == C.hus && A.folk == C.folk && A.alder == C.alder && A.lever == C.lever && A.taarn == C.taarn; };
		if (Fra && Likt(Fra->Plan.av, G)) N.Plan = MoveTemp(Fra->Plan); else N.Plan = byplan::Lag(G, [&S](int X1, int Y1) { return S.Fri(X1 + S.Hjorne.X, Y1 + S.Hjorne.Y); });
		N.Plan.av = G; Nye.Add(MoveTemp(N));
	}
	Byer = MoveTemp(Nye);
}

float FNabotegning::Naer(const FNabosyn& S, FVector2D Kamera) const
{
	constexpr double NOK = 6.0, LANGT = 26.0; constexpr float FULLT = 30.0f; double Mest = 0.0; // ruter fra kanten av byen, og så mange folk at det er fullt liv
	for (const FSynligby& B : Byer) if (B.bSer && B.Plan.av.lever)
	{
		const FVector2D Q = Kamera - FVector2D(S.Hjorne); const double Dx = FMath::Max(FMath::Max(B.Plan.x0 - Q.X, Q.X - B.Plan.x1), 0.0), Dy = FMath::Max(FMath::Max(B.Plan.y0 - Q.Y, Q.Y - B.Plan.y1), 0.0);
		Mest = FMath::Max(Mest, FMath::Clamp((LANGT - FMath::Sqrt(Dx * Dx + Dy * Dy)) / (LANGT - NOK), 0.0, 1.0) * FMath::Clamp(B.Plan.av.folk / FULLT, 0.25f, 1.0f));
	}
	return static_cast<float>(Mest);
}

FVector2D FNabotegning::Tettest(int32 By, FVector2D Str) const
{
	constexpr double OVER = 5.5, UNDER = 1.8, SIDE = 3.0; const FSynligby* const B = Byer.FindByPredicate([By](const FSynligby& Q) { return Q.By == By; }); if (!B) return FVector2D::ZeroVector; // så langt taket rekker over føttene, og luften rundt
	FVector2D Best(0, 0); double Mest = -1.0; for (int32 Y = -40; Y <= 40; ++Y) for (int32 X = -8; X <= 8; X += 4)
	{
		double N = -0.02 * FMath::Abs(Y) - 0.03 * FMath::Abs(X); for (const byplan::Sted& T : B->Plan.steder)
		{
			const double Verdi = T.slag == byplan::Slag::Hus || T.slag == byplan::Slag::Ruin ? 1.0 : T.slag == byplan::Slag::Baal || T.slag == byplan::Slag::Lager ? 0.8 : T.slag == byplan::Slag::Taarn ? 0.4 : 0.0; if (Verdi <= 0.0) continue;
			const double Dx = T.x + T.b * 0.5 - B->Plan.av.x - X, Fot = T.y + T.h - B->Plan.av.y - Y; if (FMath::Abs(Dx) + SIDE <= Str.X * 0.5 && Fot + UNDER <= Str.Y * 0.5 && Fot - OVER >= -Str.Y * 0.5) N += Verdi;
		}
		if (N > Mest) { Mest = N; Best = FVector2D(X, Y); }
	}
	return Best;
}

bool FNabotegning::Ryddet(int32 X, int32 Y) const { for (const FSynligby& B : Byer) if (B.Plan.Ryddet(X - Flyttet.X, Y - Flyttet.Y)) return true; return false; }

// ------------------------------------------------ verdenen
// Hvor gammelt det spilleren vet om byen, er. Etter en årstid blir det gult, og etter et halvt år rødt, så ingen tror at gammelt nytt er sant
static FString Alder(const FNabosyn& S, int32 By, const TCHAR* Foran, uint32& Tone)
{
	const int32 Dager = FMath::Max(0, S.Vi->dag - S.Verden->vet[By].dag); Tone = Dager > 2 * tall::AARSDAGER ? 0xff8a7c : Dager > tall::AARSDAGER ? 0xffc83d : 0xb8c4e4;
	return Foran + (Dager == 0 ? FString(TEXT("today")) : Dager == 1 ? FString(TEXT("yesterday")) : FString::Printf(TEXT("%d days ago"), Dager));
}

void FNabotegning::Gater(const FNabosyn& S, TFunctionRef<void(int32, int32, int32)> Legg) const
{
	if (S.Verden) for (const FSynligby& B : Byer) for (int32 Y = B.Plan.y0; Y <= B.Plan.y1; ++Y) for (int32 X = B.Plan.x0; X <= B.Plan.x1; ++X) if (B.Plan.Gate(X, Y) && S.Sikt(X + S.Hjorne.X, Y + S.Hjorne.Y) != ENabosikt::Ukjent) Legg(X + S.Hjorne.X, Y + S.Hjorne.Y, 255);
	// og bakken rundt bålet deres
	if (S.Verden) for (const FSynligby& B : Byer) for (const byplan::Sted& T : B.Plan.steder) if (T.slag == byplan::Slag::Baal) for (int32 J = -1; J <= 1; ++J) for (int32 I = -1; I <= 1; ++I) if (S.Sikt(T.x + I + S.Hjorne.X, T.y + J + S.Hjorne.Y) != ENabosikt::Ukjent) Legg(T.x + I + S.Hjorne.X, T.y + J + S.Hjorne.Y, I && J ? 150 : 215);
}

void FNabotegning::Bakke(const FNabosyn& S)
{
	Ting.Reset(); if (!S.P || !S.Verden || !S.Vi) { Byer.Reset(); return; }
	Flyttet = S.Hjorne; FinnByer(S); const FIntRect Rute = S.P->Synlig();
	for (const FSynligby& B : Byer)
	{
		const byplan::Plan& Pl = B.Plan; const int32 X0 = FMath::Max(Pl.x0 + S.Hjorne.X, Rute.Min.X), X1 = FMath::Min(Pl.x1 + S.Hjorne.X, Rute.Max.X), Y0 = FMath::Max(Pl.y0 + S.Hjorne.Y, Rute.Min.Y), Y1 = FMath::Min(Pl.y1 + S.Hjorne.Y, Rute.Max.Y);
		// halvparten av radene på hvert jorde er vannet, to og to
		const auto Paa = [&Pl, &S](int32 X, int32 Y) { const int32 A = X - S.Hjorne.X, B1 = Y - S.Hjorne.Y; for (const byplan::Sted& T : Pl.steder) if (T.slag == byplan::Slag::Aaker && A >= T.x && B1 >= T.y && A < T.x + T.b && B1 < T.y + T.h) return Flis(T.nr, (B1 - T.y) / 2) < 0.5 ? aaker::EJord::Vaat : aaker::EJord::Torr; return aaker::EJord::Ingen; };
		TArray<FIntPoint> Aakre; for (const byplan::Sted& T : Pl.steder) if (T.slag == byplan::Slag::Aaker) for (int32 J = 0; J < T.h; ++J) for (int32 I = 0; I < T.b; ++I)
		{
			const int32 X = T.x + I + S.Hjorne.X, Y = T.y + J + S.Hjorne.Y; if (X >= Rute.Min.X && X <= Rute.Max.X && Y >= Rute.Min.Y && Y <= Rute.Max.Y && S.Sikt(X, Y) != ENabosikt::Ukjent) Aakre.Add(FIntPoint(X, Y));
		}
		aaker::Jord(*S.P, Aakre, S.bVinter, Paa, S.Lys);
	}
}

void FNabotegning::Samle(const FNabosyn& S, TFunctionRef<void(double, int32)> Legg)
{
	Folget = 0; if (!S.P || !S.Verden || !S.Vi) return;
	const FIntRect Rute = S.P->Synlig(); const auto Ser = [&](double X, double Y, int32 Luft) { return X > Rute.Min.X - Luft && X < Rute.Max.X + Luft && Y > Rute.Min.Y - 1 && Y < Rute.Max.Y + Luft; };
	const auto Inn = [&](FTing T) { const double Y = T.Fot.Y + Ting.Num() * 1e-6; Ting.Add(MoveTemp(T)); Legg(Y, Ting.Num() - 1); };
	const auto Alle = [&](const std::vector<byplan::Figur>& Hvem, FVector2D Fra, bool bFolges = false)
	{
		for (const byplan::Figur& F : Hvem)
		{
			const double X = F.x + Fra.X, Y = F.y + Fra.Y; if (F.gjor == byplan::Gjor::Inne || !Ser(X, Y, 3) || (!bFolges && S.Sikt(FMath::FloorToInt32(X), FMath::FloorToInt32(Y)) != ENabosikt::Synlig)) continue;
			FTing T; T.Slag = FTing::Person; T.A = bFolges; T.Hvem = F; T.Fot = FVector2D(X, Y) * RUTEN; Inn(MoveTemp(T));
		}
	};
	const FVector2D Hjorne(S.Hjorne);
	for (int32 I = 0; I < Byer.Num(); ++I)
	{
		const FSynligby& B = Byer[I];
		for (int32 J = 0; J < static_cast<int32>(B.Plan.steder.size()); ++J)
		{
			const byplan::Sted& T = B.Plan.steder[J]; const int32 X = T.x + S.Hjorne.X, Y = T.y + S.Hjorne.Y; if (!Ser(X + T.b * 0.5, Y + T.h, 8) || S.Sikt(X + T.b / 2, Y + T.h - 1) == ENabosikt::Ukjent) continue;
			if (T.slag == byplan::Slag::Aaker) { if (!S.bVinter) for (int32 K = 0; K < T.h * T.b; ++K) { FTing P1; P1.A = I; P1.B = J; P1.Hvem.hvem.nr = K + 1; P1.Fot = FVector2D(X + K % T.b + 0.5, Y + K / T.b + 1) * RUTEN - FVector2D(0, 7); Inn(MoveTemp(P1)); } continue; }
			FTing Q; Q.A = I; Q.B = J; Q.Fot = FVector2D(T.slag == byplan::Slag::Hus || T.slag == byplan::Slag::Ruin ? T.dor + S.Hjorne.X + 1.0 : X + T.b * 0.5, Y + T.h) * RUTEN - FVector2D(0, 4); Inn(MoveTemp(Q));
		}
		if (B.bSer && B.By != S.Slagby) Alle(byplan::Folk(B.Plan, S.Verden->byer[B.By].folk, S.Vi->dag, S.Tikk, S.bVinter), Hjorne);
	}
	if (!S.Fanger.empty()) { Alle(S.Fanger, FVector2D::ZeroVector); const FVector2D F(S.Fangeplass.X + 0.5, S.Fangeplass.Y - 0.5); if (Ser(F.X, F.Y, 3) && S.Sikt(S.Fangeplass.X, S.Fangeplass.Y) == ENabosikt::Synlig) { FTing V; V.Slag = FTing::Flagg; V.Fot = F * RUTEN; Inn(MoveTemp(V)); } } // de har gitt seg, så det står et hvitt flagg der
	// flokker spilleren vet om. De på besøk står i leiren, og resten er på veien
	const double Dogn = static_cast<double>(S.Tikk) / DOGN;
	const bool bSlag = std::any_of(S.Verden->flokker.begin(), S.Verden->flokker.end(), [](const nabo::Flokk& F) { return F.slaass && F.til == nabo::VI; });
	for (const nabo::Flokk& F : S.Verden->flokker)
	{
		if (!F.sett || F.hvem.empty() || F.slaass) continue; // bygdas egne folk tegner spillet selv, og et slag tegnes av Herjing
		const bool bVern = F.aerend == nabo::Aerend::Vern && !F.hjem && F.vist; if (bVern && bSlag) continue; // allierte som slåss, tegnes av Krigsbilde
		if (bVern || (F.aerend == nabo::Aerend::Laan && F.til == nabo::VI && !F.hjem && F.vist) || ((F.aerend == nabo::Aerend::Handel || F.aerend == nabo::Aerend::Levering) && F.til == nabo::VI && !F.hjem && F.framme <= S.Vi->dag + 1 && (S.Verden->tilbud.by == F.fra || F.vist)))
		{
			byplan::Leir L = byplan::Besok(F, S.Leirplass.X, S.Leirplass.Y, [&S](int X, int Y) { return S.Fri(X, Y); }); std::erase_if(L.folk, [&S](const byplan::Figur& Q) { return std::any_of(S.Paakro.begin(), S.Paakro.end(), [&Q](const nabo::Innbygger& I) { return I.fro == Q.hvem.fro && I.nr == Q.hvem.nr; }); }); Alle(L.folk, FVector2D::ZeroVector);
			if (!bVern && Ser(L.x, L.y, 3)) { FTing V; V.Slag = FTing::Vogn; V.bFull = F.gods[nabo::Mat] + F.gods[nabo::Ved] + F.gods[nabo::Stein] > 0; V.Fot = FVector2D(L.x, L.y) * RUTEN; Inn(MoveTemp(V)); }
			continue;
		}
		const auto Ved = [&S, &F, Dogn, Hjorne](double Bak) { ferdsel::Punkt Q = S.Underveis(F, Dogn, Bak); Q.x += Hjorne.X + 0.5; Q.y += Hjorne.Y + 0.5; return Q; };
		if (const ferdsel::Punkt Q = Ved(0.0); Ser(Q.x, Q.y, 12)) Alle(byplan::Rekke(F, Ved, S.Vann, S.Stengt), FVector2D::ZeroVector, S.Folges && F.id == S.Folges);
	}
}

void FNabotegning::Hus(const FNabosyn& S, const FSynligby& B, const byplan::Sted& T, FVector2D Fot)
{
	const byplan::Husstil H = byplan::Stil(T, B.Plan.av.biom); const FLinearColor L = S.Lys(Fot.X, Fot.Y); Skyggen(S.P, Fot + FVector2D(((H.hoyre ? 1 : 0) - (H.venstre ? 1 : 0)) * 30.0, 0), 3.6 + 1.4 * ((H.hoyre ? 1 : 0) + (H.venstre ? 1 : 0)), 1.9, 0.45f);
	const herjing::Hus* Rammet = nullptr; if (S.Slaget && S.Slagby == B.By && T.slag == byplan::Slag::Hus) for (const herjing::Hus& Q : S.Slaget->hus) if (Q.id == T.nr) Rammet = &Q; // våre er der og slåss
	if (Rammet && Rammet->nede) { FStil K; K.Tone = L; S.P->Figur(TEXT("branntomt"), S.bVinter, Fot, K); return; }
	const bool bRuin = T.slag == byplan::Slag::Ruin; if (bRuin) // tomme vegger uten tak
	{
		FStil K; K.Skala = FVector2D(HUSET, HUSET); K.Tone = Ganget(L, FLinearColor(0.5f, 0.46f, 0.5f)); K.Topp = 0.3f; S.P->Figur(*FString::Printf(TEXT("h_vegg_%s"), UTF8_TO_TCHAR(H.vegg)), S.bVinter, Fot + FVector2D(0, 2), K); return;
	}
	const bool bLys = S.bLys && B.bSer; for (const byplan::Bit& Q : byplan::Husbiter(H, bLys, S.bVinter))
	{
		const FString N = TilFString(Q.navn); FStil K; K.Skala = FVector2D(HUSET, HUSET); K.bSpeil = Q.speil; K.Tone = N.EndsWith(TEXT("_l")) ? FLinearColor::White : L; S.P->Figur(*N, S.bVinter, Fot + FVector2D(Q.x * HUSET, 2.0 + Q.y * HUSET), K);
	}
	if (Rammet && Rammet->brenner) // flammer i vinduene først, så på taket, og svart røyk
	{
		static constexpr struct { double X, Y; int32 Fra; } ILD[] = {{-34, -28, 0}, {32, -30, 120}, {-6, -84, 200}, {-40, -92, 320}, {36, -88, 430}, {8, -112, 560}}; const double Loft = H.etasje ? -40.0 : 0.0;
		for (int32 I = 0; I < 7; ++I) { const double Q = FMath::Frac(S.Tid * 0.28 + I / 7.0); FStil K; K.Skala = FVector2D(1, 1) * (0.7 + Q * 1.5); K.Tone = FLinearColor(0.2f, 0.19f, 0.23f, static_cast<float>(0.62 * FMath::Min(1.0, Q * 5.0) * (1.0 - Q))); S.P->Figur(TEXT("poff"), Fot + FVector2D((I % 3 - 1) * 26.0 + Q * 30.0, -96.0 + Loft - Q * 96.0), K); }
		for (int32 I = 0; I < static_cast<int32>(UE_ARRAY_COUNT(ILD)); ++I) if (Rammet->brann >= ILD[I].Fra)
		{
			const FVector2D F = Fot + FVector2D(ILD[I].X, ILD[I].Y + (I > 1 ? Loft : 0.0)); const double Str = 0.9 + 0.5 * FMath::Min(1.0, (Rammet->brann - ILD[I].Fra) / 260.0); FStil G; G.Skala = FVector2D(1.5, 1.3) * Str; G.Tone = UPensel::Farge(0xff9a3c, 0.34f); S.P->Figur(TEXT("glod"), F - FVector2D(0, 14), G);
			for (int32 K1 = 0; K1 < 3; ++K1) for (int32 J = -1; J < 2; ++J) { const double Fa = S.Tid * (9.0 + K1 * 2.0) + J * 2.1 + I * 1.7 + K1; FStil K; K.Skala = FVector2D(0.7 + 0.08 * FMath::Sin(Fa), (J ? 0.7 : 1.1) * (0.95 + 0.18 * FMath::Sin(Fa * 1.3))) * Str; K.Svai = FMath::Sin(Fa * 0.7) * 4.0; S.P->Figur(*FString::Printf(TEXT("flamme%d"), K1), F + FVector2D(J * 10.0 * Str, K1), K); }
		}
	}
	else if (B.bSer) for (int32 I = 0; I < 5; ++I) // røyk fra pipa
	{
		const double Q = FMath::Frac(S.Tid * 0.16 + I * 0.2 + T.nr * 0.37); FStil K; K.Skala = FVector2D(1, 1) * (0.4 + Q * 0.7); K.Tone = Ganget(L, FLinearColor(1, 1, 1, static_cast<float>(0.34 * (1.0 - Q)))); S.P->Figur(TEXT("poff"), Fot + FVector2D(46.0 + Q * 24.0 + FMath::Sin(S.Tid + I) * 3.0, -166.0 - (H.etasje ? 52.0 : 0.0) - Q * 58.0), K);
	}
}

FString FNabotegning::Bilde(const FNabosyn& S, const nabo::Innbygger& Q, const TCHAR* Endelse) const
{
	if (S.Figur) if (const FString N = S.Figur(Q, Endelse); !N.IsEmpty()) return N;
	static const TCHAR* const VOKSNE[] = {TEXT("rosa"), TEXT("liv"), TEXT("una"), TEXT("mira"), TEXT("noor"), TEXT("signe"), TEXT("astrid"), TEXT("tor"), TEXT("finn"), TEXT("sam"), TEXT("jo"), TEXT("erik"), TEXT("omar"), TEXT("nils")}; const uint32 N = Q.fro * 31u + static_cast<uint32>(Q.nr) * 2654435761u;
	return Q.alder < nabo::VOKSEN ? FString::Printf(TEXT("f_barn%u%s"), (N >> 8) % 8u, Endelse) : FString::Printf(TEXT("f_%s%s"), VOKSNE[(N >> 8) % UE_ARRAY_COUNT(VOKSNE)], Endelse);
}

// ligger på siden. Den som blir stelt, ligger på en båre, og den ingen hjelper, får et merke over seg
void FNabotegning::Liggende(const FNabosyn& S, const byplan::Figur& F, FVector2D Fot, const FLinearColor& L)
{
	const double Vei = F.mot ? 1.0 : -1.0; FStil K; K.Tone = L; K.bSpeil = F.mot; K.Skala = FVector2D(FOLK, FOLK); if (F.gjor == byplan::Gjor::Baare) S.P->Figur(TEXT("baare"), Fot + FVector2D(0, 5), K);
	K.Skala.X *= 1.0 + 0.02 * FMath::Sin(S.Tid * 2.2 + F.hvem.nr); K.Vinkel = Vei * 84.0; S.P->Figur(*Bilde(S, F.hvem, TEXT("_b")), Fot + FVector2D(-Vei * 32.0, -8.0) * FOLK, K); // puster
	if (F.gjor != byplan::Gjor::Ligger) { FStil T; T.Tone = L; T.bSpeil = F.mot; T.Skala = FVector2D(FOLK * 0.9, FOLK * 1.05); S.P->Figur(TEXT("sove_teppe"), Fot - FVector2D(Vei * 12.0, 0), T); return; } // hodet er bart, så ingen tror at de er døde
	FStil M; M.Skala = FVector2D(1, 1) * (0.72 + 0.08 * FMath::Sin(S.Tid * 5.0)); S.P->Figur(TEXT("m_hjelper"), Fot - FVector2D(0, 28), M);
}

void FNabotegning::Person(const FNabosyn& S, const byplan::Figur& F, FVector2D Fot)
{
	using byplan::Gjor; const double T = S.Tid + F.hvem.nr * 1.7, Takt = FMath::Frac(T * 1.6); const TCHAR* E = TEXT(""); const TCHAR* Redskap = nullptr; double Sving = 0.0, Vinkel = 0.0, Y = 0.0;
	switch (F.gjor)
	{
	case Gjor::Gaar: E = Takt < 0.25 ? TEXT("_1") : Takt >= 0.5 && Takt < 0.75 ? TEXT("_2") : TEXT(""); Vinkel = FMath::Sin(T * 10.0) * 2.4; Y = -FMath::Abs(FMath::Cos(T * 10.0)) * 1.8; break;
	case Gjor::Prater: E = FMath::Frac(T * 0.21) < 0.5 && Takt < 0.5 ? TEXT("_m") : TEXT(""); break;
	case Gjor::Sitter: E = FMath::Frac(T * 0.1) < 0.08 ? TEXT("_t") : TEXT("_s"); break;
	case Gjor::Dyrker: E = TEXT("_f"); Redskap = TEXT("r_kanne"); Sving = 26.0 + FMath::Sin(T * 5.0) * 16.0; Vinkel = 6.0; break;
	case Gjor::Hogger: Sving = Takt < 0.7 ? FMath::Lerp(30.0, -48.0, Takt / 0.7) : FMath::Lerp(-48.0, 30.0, (Takt - 0.7) / 0.3); E = Sving < -4.0 ? TEXT("_o") : TEXT("_f"); Redskap = TEXT("r_oks"); Vinkel = Sving * 0.13; break;
	case Gjor::Baerer: E = TEXT("_f"); break;
	case Gjor::Leker: E = Takt < 0.5 ? TEXT("_o") : TEXT(""); Y = -FMath::Abs(FMath::Sin(T * 6.0)) * 4.0; break;
	default: E = FMath::Frac(T * 0.26) < 0.03 ? TEXT("_b") : TEXT(""); break;
	}
	Skyggen(S.P, Fot, 0.6, 0.5, 0.4f); const double Vei = F.mot ? -1.0 : 1.0; FLinearColor L = FMath::Lerp(S.Lys(Fot.X, Fot.Y), FLinearColor::White, 0.18f); L.A = 1.0f; 
	const bool bFange = std::any_of(S.Fanger.begin(), S.Fanger.end(), [&F](const byplan::Figur& Q) { return Q.hvem.fro == F.hvem.fro && Q.hvem.nr == F.hvem.nr; }); const auto Fangemerke = [&](double Hoyde, double Side) { FStil V; V.Skala = FVector2D(1, 1) * FANGEMERKE; S.P->Figur(FMath::Frac(S.Tid * 1.3 + F.hvem.nr * 0.3) < 0.5 ? TEXT("flagg_hvitt_1") : TEXT("flagg_hvitt_2"), Fot + FVector2D(Side, Hoyde), V); }; // et lite hvitt flagg over hver fange, så de ikke forveksles med bygdas egne
	if (byplan::Ligger(F.gjor)) { Liggende(S, F, Fot, L); if (bFange) Fangemerke(-8.0, 22.0); return; }
	FStil K; K.Skala = FVector2D(FOLK, FOLK); K.Tone = L; K.bSpeil = F.mot; K.Vinkel = Vinkel * Vei; S.P->Figur(*Bilde(S, F.hvem, E), Fot + FVector2D(0, Y), K);
	if (Redskap) { FStil V; V.Skala = FVector2D(FOLK, FOLK) * 1.08; V.Tone = L; V.bSpeil = F.mot; V.Vinkel = Vei * Sving; const FVector2D H = FCString::Strcmp(E, TEXT("_o")) == 0 ? FVector2D(17, -47) : FVector2D(21, -28); S.P->Figur(Redskap, Fot + FVector2D(Vei * H.X * FOLK, Y + H.Y * FOLK + 1.5), V); }
	if (bFange) Fangemerke(F.gjor == Gjor::Sitter ? -34.0 : -45.0, 0.0);
	if (F.gjor == Gjor::Baerer) { FStil V; V.Skala = FVector2D(0.78, 0.78); V.Tone = L; S.P->Figur(TEXT("i_0"), Fot + FVector2D(Vei * 6.0, -15), V); }
}

void FNabotegning::Tegn(const FNabosyn& S, int32 Nr)
{
	if (!Ting.IsValidIndex(Nr)) return;
	const FTing& T = Ting[Nr]; const FVector2D Fot = T.Fot; if (T.Slag == FTing::Person) { Folget += T.A; Person(S, T.Hvem, Fot); return; }
	FStil K; K.Tone = S.Lys(Fot.X, Fot.Y); if (T.Slag == FTing::Vogn) { Skyggen(S.P, Fot, 1.4, 0.6, 0.4f); S.P->Figur(T.bFull ? TEXT("handkjerre_full") : TEXT("handkjerre"), Fot, K); return; }
	if (T.Slag == FTing::Flagg) { Skyggen(S.P, Fot, 0.4, 0.3, 0.4f); K.Skala = FVector2D(0.7, 0.7); S.P->Figur(FMath::Frac(S.Tid * 1.3) < 0.5 ? TEXT("flagg_hvitt_1") : TEXT("flagg_hvitt_2"), Fot, K); return; }
	const FSynligby& B = Byer[T.A]; const byplan::Sted& Q = B.Plan.steder[T.B];
	switch (Q.slag)
	{
	case byplan::Slag::Hus: case byplan::Slag::Ruin: Hus(S, B, Q, Fot); break;
	case byplan::Slag::Aaker: { const int32 I = T.Hvem.hvem.nr - 1, X = Q.x + I % Q.b, Y = Q.y + I / Q.b; const double V = Flis(Q.nr, static_cast<int32>(Q.fro % 997)) * 0.9 + 0.2 * Flis(I * 3, Q.nr); K.Svai = FMath::Sin(S.Tid * 1.6 + I); aaker::Plante(*S.P, X, Y, V > 0.6 ? 5 : aaker::Stadium(V * 1.6), S.bVinter, Fot + FVector2D(0, 5), K); break; } // ett jorde er kommet omtrent like langt overalt
	case byplan::Slag::Lager:
		Skyggen(S.P, Fot, 2.3, 1.2, 0.4f); S.P->Figur(TEXT("lager"), S.bVinter, Fot, K); K.Skala = FVector2D(0.92, 0.92);
		{ static const TCHAR* const V[] = {TEXT("i_0"), TEXT("i_1"), TEXT("i_3")}; const int32 Fullt = S.Verden->vet[B.By].forraad; const int32 N[] = {8, 6, 2 + Fullt * 6}; for (int32 A = 0; A < 3; ++A) for (int32 I = 0; I < N[A]; ++I) S.P->Figur(V[A], Fot + FVector2D(-26.0 + A * 26.0 + (I % 2) * 8.0 - 4.0, -12.0 - (I / 2) * 6.0), K); }
		break;
	case byplan::Slag::Baal:
		if (B.bSer) K.Tone = FLinearColor::White; S.P->Figur(TEXT("baal"), S.bVinter, Fot, K); if (!B.bSer) break;
		{ FStil G; G.Skala = FVector2D(1.6, 1.2); G.Tone = UPensel::Farge(0xff9a3c, 0.32f); S.P->Figur(TEXT("glod"), Fot - FVector2D(0, 20), G); for (int32 I = 0; I < 3; ++I) for (int32 J = -1; J < 2; ++J) { FStil F; const double Fa = S.Tid * (9.0 + I * 2.0) + J * 2.1 + I; F.Skala = FVector2D(0.62 + 0.08 * FMath::Sin(Fa), (J ? 0.62 : 1.0) * (0.95 + 0.18 * FMath::Sin(Fa * 1.3))); F.Svai = FMath::Sin(Fa * 0.7) * 4.0; S.P->Figur(*FString::Printf(TEXT("flamme%d"), I), Fot + FVector2D(J * 9.0, -8.0 + I), F); } }
		break;
	case byplan::Slag::Taarn: Skyggen(S.P, Fot, 2.0, 1.1, 0.45f); S.P->Figur(TEXT("taarn"), S.bVinter, Fot, K); break;
	case byplan::Slag::Grav: Skyggen(S.P, Fot, 0.6, 0.4, 0.4f); S.P->Figur(*FString::Printf(TEXT("grav%u"), Q.fro % 3u), S.bVinter, Fot, K); break;
	case byplan::Slag::Skilt: Skyggen(S.P, Fot, 0.6, 0.4, 0.4f); S.P->Figur(TEXT("veiskilt"), S.bVinter, Fot, K); S.P->Tekst(TilFString(S.Verden->byer[B.By].navn), Fot + FVector2D(0, 6), UPensel::Farge(0xfff6dc), 1.0, 0.5); break;
	default: break;
	}
}

// Byene spilleren har hørt om, på oversiktskartet. Ligger en by utenfor det kjente landet, står den ved kanten den ligger mot. Gir byen musa er over, eller -1
// En pil ved kanten av kartet: byen ligger lenger unna, den veien. V er retningen, med lengde 1
static void Pil(UPensel& P, FVector2D M, FVector2D V, const FLinearColor& Tone)
{
	constexpr double PIKSEL = 1.5, FORAN = 9.0, BAK = 7.0, BREDDE = 7.5, HAKK = 5.0; constexpr int32 RUND = 8; // spissen, vingene, halve bredden, og hvor dypt hakket bak er
	const auto Inne = [&](int32 X, int32 Y) { const FVector2D Q(X * PIKSEL, Y * PIKSEL); const double L = Q.X * V.X + Q.Y * V.Y, T = FMath::Abs(Q.Y * V.X - Q.X * V.Y); return L <= FORAN && T <= BREDDE * (FORAN - L) / (FORAN + BAK) && L >= -BAK + HAKK * (1.0 - T / BREDDE); };
	for (int32 Lag = 0; Lag < 2; ++Lag) for (int32 Y = -RUND; Y <= RUND; ++Y) for (int32 X = -RUND; X <= RUND; ++X) if (Inne(X, Y)) { const double K = Lag ? 0.0 : PIKSEL; P.Flate(M + FVector2D(X - 0.5, Y - 0.5) * PIKSEL - FVector2D(K, K), FVector2D(PIKSEL + 2.0 * K, PIKSEL + 2.0 * K), Lag ? Tone : UPensel::Farge(0x18213f)); }
}

constexpr double NED = 24.0; // så langt kan et navn på kartet flyttes ned fra pilen sin
constexpr double HUSNED = 23.0, HUSOPP = 21.0; // så langt når husene i Klynge i Oversikt.cpp under og over midten av byen
int32 FNabotegning::Kart(const FNabosyn& S, FVector2D H, FVector2D Str, const TArray<FBox2D>& Eget, TFunctionRef<FVector2D(double, double)> Til)
{
	Navnene = Eget; if (!S.P || !S.Verden || !S.Vi) return -1;
	int32 Pekt = -1; const std::vector<int> K = byskjerm::Kjente(*S.Verden, *S.Vi); TArray<FBox2D> Opptatt = Eget; // navnet på bygda vår skal alltid kunne leses
	const FVector2D Hjem = Til(S.Vi->x + S.Hjorne.X + 0.5, S.Vi->y + S.Hjorne.Y + 0.5), Inn0 = H + FVector2D(11, 11), Inn1 = H + Str - FVector2D(11, 11);
	for (int32 I = 0; I < static_cast<int32>(K.size()); ++I) // den nærmeste først, så det er den som får stå når det er trangt
	{
		const nabo::By& B = S.Verden->byer[K[I]]; const FVector2D Q = Til(B.x + S.Hjorne.X + 0.5, B.y + S.Hjorne.Y + 0.5), Vei = Q - Hjem; double Del = 1.0; // en by utenfor kartet står der linjen fra bygda går ut av det, så retningen er rett
		if (Vei.X > 0.0) Del = FMath::Min(Del, (Inn1.X - Hjem.X) / Vei.X); if (Vei.X < 0.0) Del = FMath::Min(Del, (Inn0.X - Hjem.X) / Vei.X); if (Vei.Y > 0.0) Del = FMath::Min(Del, (Inn1.Y - Hjem.Y) / Vei.Y); if (Vei.Y < 0.0) Del = FMath::Min(Del, (Inn0.Y - Hjem.Y) / Vei.Y);
		const bool bUte = Del < 1.0; const FVector2D Paa = Hjem + Vei * FMath::Max(0.0, Del), M(FMath::Clamp(Paa.X, Inn0.X, Inn1.X), FMath::Clamp(Paa.Y, Inn0.Y, Inn1.Y)); const bool bPekt = Pekt < 0 && FMath::Abs(S.Mus.X - M.X) < 9.0 && FMath::Abs(S.Mus.Y - M.Y) < 9.0;
		if (bUte && I >= 6 && !bPekt) continue; // bare de nærmeste ved kanten, ellers blir det en vegg av piler
		const FLinearColor Tonen = UPensel::Farge(byskjerm::Forholdet(*S.Verden, K[I]).farge); constexpr double D = 8.0; const int32 Mot = (FMath::RoundToInt32(FMath::Atan2(Vei.Y, Vei.X) / (UE_DOUBLE_PI / 4.0)) + 8) % 8; // pilen og ordet er alltid enige
		if (bUte) Pil(*S.P, M, FVector2D(FMath::Cos(Mot * UE_DOUBLE_PI / 4.0), FMath::Sin(Mot * UE_DOUBLE_PI / 4.0)), Tonen); else { S.P->Flate(M - FVector2D(D * 0.5 + 1.0, D * 0.5 + 1.0), FVector2D(D + 2.0, D + 2.0), UPensel::Farge(0x18213f)); S.P->Flate(M - FVector2D(D * 0.5, D * 0.5), FVector2D(D, D), Tonen); }
		if (bPekt) Pekt = K[I];
		static const TCHAR* const RETNING[] = {TEXT("east"), TEXT("south-east"), TEXT("south"), TEXT("south-west"), TEXT("west"), TEXT("north-west"), TEXT("north"), TEXT("north-east")}; const int32 Dager = nabo::Reise(*S.Verden, nabo::VI, K[I], *S.Vi);
		const FString Navn = TilFString(B.navn), Veien = bUte ? FString::Printf(TEXT("%d %s "), Dager, Dager == 1 ? TEXT("day") : TEXT("days")) + RETNING[Mot] : FString();
		uint32 Tone; const FString Naar = Alder(S, K[I], K[I] < static_cast<int32>(S.Verden->vet.size()) && S.Verden->vet[K[I]].sett ? TEXT("Last news ") : TEXT("Only heard of. Last news "), Tone);
		const nabo::Vet* const V = K[I] < static_cast<int32>(S.Verden->vet.size()) ? &S.Verden->vet[K[I]] : nullptr; const bool bHus = !bUte && V && V->sett && V->lever; // da står husene rundt merket, og navnet skal ikke ligge oppå dem
		const double Under = bUte ? 11.0 : bHus ? HUSNED : 7.0, Over = bUte ? 9.0 : bHus ? HUSOPP : 5.0; Navnene.Add(FBox2D(M - FVector2D(9, bUte ? 9.0 : Over), M + FVector2D(9, bUte ? 9.0 : Under)));
		// helst på én linje under merket, ellers over det. Står det noe der, deles navnet på to linjer, for da er det bare halvparten så bredt
		for (int32 Forsok = 0; Forsok < (bUte ? 4 : 2); ++Forsok)
		{
			TArray<FString> Linjer; if (Forsok < 2) Linjer.Add(bUte ? Navn + TEXT(", ") + Veien : Navn); else { Linjer.Add(Navn); Linjer.Add(Veien); } const int32 Hvite = Linjer.Num(); if (bPekt) Linjer.Add(Naar);
			double Halv = 0.0; for (const FString& L : Linjer) Halv = FMath::Max(Halv, S.P->Bredde(L) * 0.5 + 4.0); const double Hoyde = 2.0 + 12.0 * Linjer.Num(); const bool bUnder = M.Y + Under + Hoyde <= H.Y + Str.Y;
			if (Forsok % 2 && (!bUnder || M.Y - Hoyde - Over < H.Y)) continue; // det er bare plass på den ene siden, og den er prøvd
			FVector2D T(FMath::Clamp(M.X, H.X + Halv, H.X + Str.X - Halv), bUnder && Forsok % 2 == 0 ? M.Y + Under : M.Y - Hoyde - Over); const auto Plassen = [&] { return FBox2D(T - FVector2D(Halv, 1), T + FVector2D(Halv, Hoyde - 1)); }; const auto Iveien = [&] { const FBox2D K1 = Plassen(); return Opptatt.FindByPredicate([&](const FBox2D& A) { return A.Intersect(K1); }); };
			if (const FBox2D* A = Forsok == 2 && bUnder && !bPekt ? Iveien() : nullptr; A && A->Max.Y + 2.0 - T.Y <= NED && A->Max.Y + 2.0 + Hoyde <= H.Y + Str.Y) T.Y = A->Max.Y + 2.0; // rett nedenfor det som står der, når det er nær nok til at pilen og navnet fortsatt hører sammen
			if (!bPekt && Iveien()) continue; const FBox2D Plass = Plassen();
			Opptatt.Add(Plass); Navnene.Add(Plass); S.P->Flate(Plass.Min, Plass.GetSize(), UPensel::Farge(0x18213f, 0.75f)); for (int32 J = 0; J < Linjer.Num(); ++J) S.P->Tekst(Linjer[J], T + FVector2D(0, 12 * J), UPensel::Farge(J >= Hvite ? Tone : bPekt ? 0xffc83d : 0xfff6dc), 1.0, 0.5);
			break;
		}
	}
	return Pekt;
}

// ------------------------------------------------ flaten
// Over en by ingen ser nå, står navnet og hvor gammelt bildet er
void FNabotegning::Merker(const FNabosyn& S, TFunctionRef<FVector2D(FVector2D)> Til)
{
	if (!S.P || !S.Verden || !S.Vi) return;
	for (const FSynligby& B : Byer)
	{
		if (B.bSer) continue; const nabo::By& Q = S.Verden->byer[B.By]; const FVector2D M = Til(FVector2D(Q.x + S.Hjorne.X + 0.5, Q.y + S.Hjorne.Y + 0.5) * RUTEN); if (M.X < -80.0 || M.X > S.Bredde + 80.0 || M.Y < -40.0 || M.Y > 580.0) continue;
		uint32 Tone; const FString Navn = TilFString(Q.navn), Naar = Alder(S, B.By, TEXT("Last seen "), Tone); const double L = FMath::Max(S.P->Bredde(Navn), S.P->Bredde(Naar)) + 20.0; const FVector2D H(FMath::RoundToDouble(M.X - L * 0.5), FMath::RoundToDouble(M.Y - 17.0));
		S.P->Panel(H, FVector2D(L, 34), UPensel::Farge(0x18213f, 0.88f), 2.0); S.P->Tekst(Navn, H + FVector2D(L * 0.5, 6), UPensel::Farge(0xfff6dc), 1.0, 0.5); S.P->Tekst(Naar, H + FVector2D(L * 0.5, 19), UPensel::Farge(Tone), 1.0, 0.5);
	}
}

byskjerm::Omgivelser FNabotegning::Om(const FNabosyn& S) const
{
	byskjerm::Omgivelser O; O.folkene = S.bFolkene; O.bredde = S.Bredde; O.musx = S.Mus.X; O.musy = S.Mus.Y; O.utstyr = S.Utstyr; for (int32 G = 0; G < nabo::GODS; ++G) O.rom[G] = S.Rom[G]; const UPensel* Pe = S.P; O.maal = [Pe](const std::string& T) { return Pe->Bredde(TilFString(T)); };
	if (S.Navn) O.navn = [&S](const nabo::Innbygger& Q) { return std::string(TCHAR_TO_UTF8(*S.Navn(Q))); }; if (S.Pakt) O.pakt = [&S](int By) { return S.Pakt(By); }; if (S.Hjelp) O.hjelp = [&S](int By) { return S.Hjelp(By); }; if (S.Krig) O.krig = [&S](int By, int Maal) { return S.Krig(By, Maal); }; if (S.Skatt) O.skatt = [&S](int By) { return S.Skatt(By); }; if (S.Venner) O.venner = [&S](int By) { return S.Venner(By); }; if (S.Handel) O.handel = [&S](int By, const byhandel::Vilkaar& V, bool bStemmer) { return S.Handel(By, V, bStemmer); }; if (S.Reisende) O.reisende = [&S] { return S.Reisende(); }; return O;
}

void FNabotegning::Flate(const FNabosyn& S)
{
	if (!Apent() || !S.P || !S.Verden || !S.Vi || !S.Dagbok) return;
	const byskjerm::Skjerm Sk = byskjerm::Lag(*S.Verden, *S.Vi, *S.Dagbok, Valg, Om(S)); bPekes = false; Bildeby = Sk.bilde.by; Bildested = FVector2D(Sk.bilde.x, Sk.bilde.y); Bildestr = FVector2D(Sk.bilde.b, Sk.bilde.h); if (Sk.deler.empty()) { Lukk(); return; } // de som kom, har gått igjen
	for (const byskjerm::Knapp& K : Sk.knapper) bPekes |= K.kan && K.Har(S.Mus.X, S.Mus.Y);
	for (const byskjerm::Del& D : Sk.deler)
	{
		const FLinearColor F = UPensel::Farge(D.farge, D.dekning); const FVector2D H(D.x, D.y), Str(D.b, D.h);
		switch (D.slag)
		{
		case byskjerm::Del::Panel: S.P->Panel(H, Str, F, 0.0); break;
		case byskjerm::Del::Flate: S.P->Flate(H, Str, F); break;
		case byskjerm::Del::Tekst: if (D.ord == "x") { for (int32 I = 0; I < 7; ++I) for (const double Y : {1.5 + I, 7.5 - I}) S.P->Flate(H + FVector2D(-3.5 + I, Y), FVector2D(1.5, 1.5), F); break; } /* det samme krysset som ASkog::Tegnkryss */ S.P->Tekst(TilFString(D.ord), H, F, D.str, D.just, D.farge != 0x18213f); break;
		case byskjerm::Del::Ikon: { const FFigur& B = S.P->Finn(TilFString(D.ord)); FStil K; K.Skala = FVector2D(D.str, D.str); K.Tone.A = D.dekning; S.P->Figur(B, H + FVector2D(B.Fot.X - B.Storrelse.X * 0.5, B.Fot.Y - B.Storrelse.Y * 0.5) * D.str, K); break; }
		case byskjerm::Del::Ansikt: // som ASkog::Ansikt
		{
			S.P->Panel(H, Str, F, 0.0); FFigur B = S.P->Finn(Bilde(S, D.hvem, TEXT(""))); B.Hjorne.X += B.Fot.X - 24.0f; B.Fot.X = 24.0f; B.Storrelse.X = 48.0f; const double Sk1 = D.b / 46.0; FStil K; K.Skala = FVector2D(Sk1, Sk1); K.Topp = D.hvem.alder < nabo::VOKSEN ? 0.12f : 0.0f; K.Bunn = K.Topp + 0.46f;
			S.P->Figur(B, H + FVector2D(D.b * 0.5, D.h - 1.0 + (B.Fot.Y - B.Storrelse.Y * K.Bunn) * Sk1), K); break;
		}
		}
	}
}

bool FNabotegning::Over(const FNabosyn& S) const { return Apent() && S.Verden && S.Vi && S.Dagbok && byskjerm::Lag(*S.Verden, *S.Vi, *S.Dagbok, Valg, Om(S)).Har(S.Mus.X, S.Mus.Y); }
byskjerm::Svar FNabotegning::Klikk(const FNabosyn& S)
{
	if (!Apent() || !S.Verden || !S.Vi || !S.Dagbok) return {};
	if (!Over(S)) { Lukk(); byskjerm::Svar U; U.hva = byskjerm::Svar::Lukket; return U; } // et klikk utenfor lukker panelet
	return byskjerm::Klikk(*S.Verden, *S.Vi, *S.Dagbok, Valg, Om(S));
}
void FNabotegning::Apne(const FNabosyn& S, byskjerm::Ark Side_, int32 By) { if (S.Verden && S.Vi) byskjerm::Apne(*S.Verden, *S.Vi, Valg, Side_, By); }
bool FNabotegning::Tast(const FNabosyn& S, const FKey& Knapp)
{
	using byskjerm::Ark; if (!S.Verden || !S.Vi || !S.Dagbok) return false;
	if (Knapp == EKeys::T) { if (Apent()) Lukk(); else Apne(S, Ark::Byer); return true; }
	if (!Apent()) return false;
	if (Knapp == EKeys::Escape || Knapp == EKeys::RightMouseButton) { const Ark N = Valg.side; if (N == Ark::Handel || N == Ark::Gave || N == Ark::Fred || N == Ark::Angrep) Apne(S, Ark::Byer, Valg.by); else Lukk(); return true; }
	if ((Knapp == EKeys::MouseScrollUp || Knapp == EKeys::MouseScrollDown) && Over(S)) { byskjerm::Rull(*S.Verden, *S.Vi, *S.Dagbok, Valg, Knapp == EKeys::MouseScrollUp ? -1 : 1, Om(S)); return true; }
	return false;
}
int32 FNabotegning::Uro(const FNabosyn& S) const { return S.Verden ? (S.Verden->krav.by >= 0 && !S.Verden->krav.svart) + (S.Verden->tilbud.by >= 0) + (S.Spor >= 0) : 0; }
