// Byggemenyen nederst til høyre: knappen, fanene og bygningene, både hvordan de tegnes og hva musa treffer.
// Bygningene kommer fra Byggverk i Tegnehjelp.h. En ny bygning er én ny linje der
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr int32 PER_LINJE = 3;                                         // bygninger ved siden av hverandre
constexpr double RUTE = 82.0, FANEH = 40.0, HODE = 54.0, FOT = 23.0;   // en bygning, høyden på fanene, toppen med fanene, og setningen nederst
int32 Antall(int32 Fane) { int32 N = 0; for (const FByggverk& B : Byggverk) N += B.Fane == Fane; return N; } // en fane uten bygninger vises ikke
}

// ------------------------------------------------ hvor alt står
ASkog::FBoks ASkog::Byggknapp() const { return {FVector2D(Flatebredde() - MARG - 58.0, 540.0 - MARG - KH), FVector2D(58.0, KH)}; }
ASkog::FBoks ASkog::Byggmeny() const
{
	const int32 Linjer = FMath::Max(1, (Antall(Byggfane) + PER_LINJE - 1) / PER_LINJE); const FVector2D Str(PER_LINJE * RUTE + 12.0, HODE + Linjer * (RUTE + 4.0) + FOT);
	return {FVector2D(Flatebredde() - MARG - Str.X, 540.0 - MARG - KH - 6.0 - Str.Y), Str};
}
ASkog::FBoks ASkog::Byggboks(int32 Nr) const
{
	const FBoks M = Byggmeny(); if (Nr == BYGGKNAPP) return Byggknapp();
	if (Nr < BYGGVERK) { int32 N = 0, Foran = 0; for (int32 I = 0; I < UE_ARRAY_COUNT(Byggfaner); ++I) if (Antall(I)) { ++N; Foran += I < Nr - BYGGFANE; } const double Br = (M.Str.X - 12.0) / FMath::Max(1, N); return {M.Sted + FVector2D(8.0 + Foran * Br, 8.0), FVector2D(Br - 4.0, FANEH)}; }
	int32 Foran = 0; for (int32 I = 0; I < Nr - BYGGVERK; ++I) Foran += Byggverk[I].Fane == Byggverk[Nr - BYGGVERK].Fane; return {M.Sted + FVector2D(8.0 + (Foran % PER_LINJE) * RUTE, HODE + (Foran / PER_LINJE) * (RUTE + 4.0)), FVector2D(RUTE - 4.0, RUTE)};
}

// ------------------------------------------------ hva musa treffer
bool ASkog::ByggmenyUnder(FVector2D Skjerm) const { return Apent == EPanel::Bygg && Byggmeny().Har(TilFlate(Skjerm)); }
int32 ASkog::ByggUnder(FVector2D Skjerm) const
{
	const FVector2D F = TilFlate(Skjerm); if (Byggknapp().Har(F)) return BYGGKNAPP; if (Apent != EPanel::Bygg) return -1;
	for (int32 I = 0; I < UE_ARRAY_COUNT(Byggfaner); ++I) if (Antall(I) && Byggboks(BYGGFANE + I).Har(F)) return BYGGFANE + I;
	for (int32 I = 0; I < UE_ARRAY_COUNT(Byggverk); ++I) if (Byggverk[I].Fane == Byggfane && Byggboks(BYGGVERK + I).Har(F)) return BYGGVERK + I;
	return -1;
}
void ASkog::Byggvalg(int32 Nr)
{
	if (Nr == BYGGKNAPP) Apne(Apent == EPanel::Bygg ? EPanel::Ingen : EPanel::Bygg);
	else if (Nr < BYGGVERK) { Byggfane = Nr - BYGGFANE; Lyd->Spill(ELyd::Klikk); }
	else { Loft(Nr); bBaerer = true; } // et klikk løfter bygningen, og neste klikk setter den ned
}
void ASkog::Loft(int32 Nr) { Dra = EDra::Bygg; DraSlag = Byggverk[Nr - BYGGVERK].Slag; bBaerer = false; Valgt = 0; Apent = EPanel::Ingen; Lyd->Spill(ELyd::Loft); }

// ------------------------------------------------ tegningen
void ASkog::TegnByggflate()
{
	const int32 O = Dra == EDra::Ingen && !PanelUnder(Mus) ? ByggUnder(Mus) : -1; const bool bApen = Apent == EPanel::Bygg;
	const auto Passe = [this](const TCHAR* Navn, FVector2D M, double Br, double Ho) { const FFigur& F = P->Finn(Navn); Ikon(Navn, M, FMath::Min(Br / F.Storrelse.X, Ho / F.Storrelse.Y)); }; // så stor den kan være i ruten
	{ const FBoks K = Byggknapp(); const FVector2D H = K.Sted - FVector2D(0, O == BYGGKNAPP && !bApen ? 3 : 0); P->Panel(H, K.Str, bApen ? Farge(Gull) : O == BYGGKNAPP ? Farge(0x3a4f86) : Farge(Panelfarge, 0.97f), 2.0); Passe(TEXT("r_hammer"), H + FVector2D(29, 15), 28, 22); P->Tekst(TEXT("Build"), H + FVector2D(29, 28), bApen ? Farge(Morkt) : Farge(Krem), 1.0, 0.5, !bApen); }
	if (Dra == EDra::Bygg && bBaerer) Hint(TEXT("Click to place, hold Shift for more, right click to cancel"), Flatebredde() * 0.5);
	if (!bApen) return;

	const FBoks M = Byggmeny(); P->Panel(M.Sted, M.Str, Farge(Morkt, 0.94f), 2.0);
	for (int32 I = 0; I < UE_ARRAY_COUNT(Byggfaner); ++I) if (Antall(I))
	{
		const FByggfane& F = Byggfaner[I]; const FBoks K = Byggboks(BYGGFANE + I); const bool bPaa = I == Byggfane; const double Mi = K.Str.X * 0.5; P->Panel(K.Sted, K.Str, bPaa ? Farge(0x3a5a78) : Farge(O == BYGGFANE + I ? 0x3a4f86 : Panelfarge), 0.0);
		Passe(F.Ikon, K.Sted + FVector2D(Mi, 14), 32, 22); P->Tekst(F.Navn, K.Sted + FVector2D(Mi, 26), bPaa ? FLinearColor::White : Farge(Krem), 1.0, 0.5); P->Flate(K.Sted + FVector2D(6, 37), FVector2D(K.Str.X - 12, 2), Farge(F.Farge, bPaa ? 1.0f : 0.5f));
	}
	for (int32 I = 0; I < UE_ARRAY_COUNT(Byggverk); ++I) if (Byggverk[I].Fane == Byggfane)
	{
		const FByggverk& V = Byggverk[I]; const FBoks K = Byggboks(BYGGVERK + I); const bool bO = O == BYGGVERK + I; const double Mi = K.Str.X * 0.5; if (bO) P->Panel(K.Sted - FVector2D(1.5, 1.5), K.Str + FVector2D(3, 3), Farge(Gull), 0.0); P->Panel(K.Sted, K.Str, Farge(bO ? 0x3a4f86 : Panelfarge), 0.0);
		if (V.Ikon) { const FFigur& F = P->Finn(V.Ikon); FStil S; const double Q = FMath::Min(60.0 / F.Storrelse.X, 42.0 / F.Storrelse.Y); S.Skala = FVector2D(Q, Q); TegnBygning(V.Slag, false, K.Sted + FVector2D(Mi, 26) + FVector2D(F.Fot.X - F.Storrelse.X * 0.5, F.Fot.Y - F.Storrelse.Y * 0.5) * Q, S); }
		else for (int32 Q = 0; Q < 4; ++Q) { const FVector2D S = K.Sted + FVector2D(Mi - 9.5 + (Q % 2) * 19.0, 16.5 + (Q / 2) * 19.0); FStil A, B; A.Skala = FVector2D(0.6, 0.6); B.Skala = FVector2D(0.52, 0.52); P->Figur(TEXT("jordvaat"), S, A); P->Figur(Q % 3 ? TEXT("v_spire") : TEXT("v_kal"), S + FVector2D(0, 8), B); } // et jorde er flere ruter
		P->Tekst(V.Navn, K.Sted + FVector2D(Mi, 51), FLinearColor::White, 1.0, 0.5);
		// prisen, rød for det bygda ikke har nok av
		int32 Pris[2] = {}; Bygd::Pris(V.Slag, Pris[0], Pris[1]); const int32 N = (Pris[0] > 0) + (Pris[1] > 0); double X = K.Sted.X + Mi - N * 15.0; const double Y = K.Sted.Y + 65.0; if (!N) P->Tekst(TEXT("Free"), FVector2D(K.Sted.X + Mi, Y), Farge(Gull), 1.0, 0.5);
		for (int32 W = 0; W < 2; ++W) if (Pris[W]) { Ikon(Varefigur[W], FVector2D(X + 7, Y + 4), 0.6); P->Tekst(FString::FromInt(Pris[W]), FVector2D(X + 16, Y), Bygd.Antall(static_cast<Vare>(W)) >= Pris[W] ? FLinearColor::White : Farge(0xff8a7c)); X += 30.0; }
	}
	P->Tekst(O >= BYGGVERK ? Byggverk[O - BYGGVERK].Nytte : TEXT("Click a building, then click where it goes"), M.Sted + FVector2D(M.Str.X * 0.5, M.Str.Y - 17), O >= BYGGVERK ? Farge(Krem) : Farge(0x8f9cc4), 1.0, 0.5);
}
