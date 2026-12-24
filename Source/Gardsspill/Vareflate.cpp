// Varene øverst til venstre: tallene man trenger hele tiden, og panelet med alle varene i grupper, både hvordan de tegnes og hva musa treffer.
// Varene kommer fra Varer i Tegnehjelp.h. En ny vare er én ny linje der
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr int32 PER_LINJE = 3;                                                    // varer ved siden av hverandre
constexpr double VB1 = 92.0, VH1 = 26.0, HODE = 16.0, LUFT = 6.0, KANT1 = 30.0;    // en vare, overskriften til en gruppe, mellom gruppene, og over den første
const FLinearColor Svak = Farge(0x8f9cc4), Strek = Farge(0x3a4a78);
constexpr int32 PER_LINJE2 = 2; constexpr double VB2 = VB1 * PER_LINJE / PER_LINJE2, VH2 = 20.0; // en vare fra langt borte har lengre navn, og ingen strek for hvor fullt det er
constexpr uint32 Viltfarge = 0xe8a860;
int32 AntallVilt(const Bygd& By) { int32 N = 0; for (const long long L : By.villmark.bod.laget) N += L > 0; return N; } // de ligger i sitt eget regnskap, se Villvarer.h
FLinearColor Fylt(double F) { return Farge(F > 0.9 ? Rodt : F > 0.6 ? Gull : Gront); } // grønn, gul over 60 prosent og rød når det nesten er fullt
}

// ------------------------------------------------ hvor alt står
bool ASkog::Kjent(Vare V) const { return Bygd.laget[V] > 0 || Bygd.Antall(V) > 0; }
double ASkog::Fullt(Vare V) const { const int32 Rom = static_cast<int32>(Bygd.Alle(Slag::Lager).size()) * Bygd::Rom(); return Rom ? FMath::Min(1.0, static_cast<double>(Bygd.Antall(V)) / Rom) : 0.0; }
ASkog::FBoks ASkog::Vareknapp() const { return {FVector2D(MARG, MARG), FVector2D(Venstre.X, TOPP)}; }
ASkog::FBoks ASkog::Varemeny() const
{
	double Y = KANT1; for (int32 G = 0; G < UE_ARRAY_COUNT(Grupper); ++G) { int32 N = 0; for (const FVareslag& V : Varer) N += V.Gruppe == G && Kjent(V.Vare); if (N) Y += HODE + (N + PER_LINJE - 1) / PER_LINJE * VH1 + LUFT; }
	if (const int32 N = AntallVilt(Bygd)) Y += HODE + (N + PER_LINJE2 - 1) / PER_LINJE2 * VH2 + LUFT;
	return {FVector2D(MARG, MARG + Venstre.Y + 6.0), FVector2D(PER_LINJE * VB1 + 14.0, Y)};
}
bool ASkog::VarerUnder(FVector2D Skjerm) const { return Vareknapp().Har(TilFlate(Skjerm)); }
bool ASkog::VaremenyUnder(FVector2D Skjerm) const { return Apent == EPanel::Varer && Varemeny().Har(TilFlate(Skjerm)); }

// ------------------------------------------------ tegningen
void ASkog::TegnVarer(const FString& Ml, const FString& Antall, double Andel)
{
	// maten samlet, ved og stein. Streken viser hvor fullt lageret er
	const bool bApen = Apent == EPanel::Varer, bO = Dra == EDra::Ingen && !PanelUnder(Mus) && VarerUnder(Mus); const double Bredde = FMath::Max(200.0, Ml.IsEmpty() ? 0.0 : P->Bredde(Ml) + P->Bredde(Antall) + 34.0);
	P->Panel(FVector2D(MARG, MARG), Venstre = FVector2D(Bredde, Ml.IsEmpty() ? TOPP : TOPP + 26.0), Farge(Morkt, 0.88f), 2.0);
	int32 Mat = 0, Slags = 0; double Matfullt = 0.0, Fullest = 0.0; for (const FVareslag& V : Varer) if (V.Gruppe == MATEN) { Mat += Bygd.Antall(V.Vare); ++Slags; Matfullt += Fullt(V.Vare); Fullest = FMath::Max(Fullest, Fullt(V.Vare)); }
	const struct { const TCHAR* Bilde; double Skala; int32 N; double Fullt, Verst; } Hoved[] = {{TEXT("r_kurv"), 0.55, Mat, Matfullt / FMath::Max(1, Slags), Fullest}, {Varefigur[VED], 0.8, Bygd.Antall(VED), Fullt(VED), Fullt(VED)}, {Varefigur[STEIN], 0.8, Bygd.Antall(STEIN), Fullt(STEIN), Fullt(STEIN)}};
	for (int32 I = 0; I < UE_ARRAY_COUNT(Hoved); ++I)
	{
		const auto& T = Hoved[I]; const double X = MARG + 10.0 + I * 54.0; Ikon(T.Bilde, FVector2D(X + 8.0, MARG + 10.5), T.Skala, T.N ? 1.0f : 0.4f); P->Tekst(FString::FromInt(T.N), FVector2D(X + 21.0, MARG + 7.0), T.N ? FLinearColor::White : Svak);
		P->Flate(FVector2D(X, MARG + 20), FVector2D(44, 2), Strek); P->Flate(FVector2D(X, MARG + 20), FVector2D(44.0 * T.Fullt, 2), Fylt(T.Verst)); // fargen følger den matvaren det er mest av, for hver vare har sin egen plass på lageret
	}
	{ const FVector2D H(MARG + Bredde - 25.0, MARG + 4.0); const FLinearColor C = bApen ? Farge(Morkt) : FLinearColor::White; P->Panel(H, FVector2D(18, 16), bApen ? Farge(Gull) : Farge(bO ? 0x3a4f86 : Panelfarge), 0.0); for (int32 I = 0; I < 4; ++I) P->Flate(H + FVector2D(5.0 + I, bApen ? 10.0 - I : 6.0 + I), FVector2D(8.0 - 2 * I, 1), C); }
	if (!Ml.IsEmpty())
	{
		const double Y = MARG + TOPP; P->Flate(FVector2D(MARG + 10, Y), FVector2D(Bredde - 20, 1), Farge(0x3a4a78, 0.7f)); P->Tekst(Ml, FVector2D(MARG + 10, Y + 5), Malpop > 0.0 ? Farge(0x8ff0b4) : Farge(Krem)); P->Tekst(Antall, FVector2D(MARG + Bredde - 10, Y + 5), Svak, 1.0, 1.0);
		P->Flate(FVector2D(MARG + 10, Y + 20), FVector2D(Bredde - 20, 2), Strek); P->Flate(FVector2D(MARG + 10, Y + 20), FVector2D((Bredde - 20) * FMath::Clamp(Andel, 0.0, 1.0), 2), Farge(Gull));
	}
	if (!bApen) return;

	// alle varene bygda har hatt, i gruppene sine. Til høyre står det hvor lenge de varer
	const FBoks M = Varemeny(); const FForraad Fo = Forraad(); double Y = KANT1; P->Panel(M.Sted, M.Str, Farge(Morkt, 0.94f), 2.0); Paneltopp(M, TEXT("Goods"), Farge(Gull), FString(), nullptr, 0.0);
	const auto Varer1 = [](const TCHAR* Hva, int32 N, const TCHAR* En) { return FString::Printf(TEXT("%s %s %s%s"), Hva, N ? *FString::FromInt(N) : TEXT("less than 1"), En, N > 1 ? TEXT("s") : TEXT("")); };
	for (int32 G = 0; G < UE_ARRAY_COUNT(Grupper); ++G)
	{
		int32 N = 0; for (const FVareslag& V : Varer) if (V.Gruppe == G && Kjent(V.Vare))
		{
			const FVector2D H = M.Sted + FVector2D(8.0 + (N % PER_LINJE) * VB1, Y + HODE + (N / PER_LINJE) * VH1); const double F = Fullt(V.Vare); ++N; P->Panel(H, FVector2D(VB1 - 4, 22), Farge(Panelfarge), 0.0);
			Ikon(Varefigur[V.Vare], H + FVector2D(12, 11), 0.8); P->Tekst(V.Navn, H + FVector2D(24, 5), FLinearColor::White); P->Tekst(FString::FromInt(Bygd.Antall(V.Vare)), H + FVector2D(VB1 - 10, 5), Farge(Krem), 1.0, 1.0); P->Flate(H + FVector2D(24, 17), FVector2D(VB1 - 34, 1.5), Strek); P->Flate(H + FVector2D(24, 17), FVector2D((VB1 - 34) * F, 1.5), Fylt(F));
		}
		if (!N) continue;
		const FLinearColor C = Farge(Grupper[G].Farge); const FVector2D H = M.Sted + FVector2D(0, Y); P->Flate(H + FVector2D(10, 0), FVector2D(3, 9), C); P->Tekst(Gruppenavn(G), H + FVector2D(18, 0), C);
		if (G == MATEN) P->Tekst(Varer1(TEXT("Lasts"), Fo.Mat / Fo.MatPerDag, TEXT("day")), H + FVector2D(M.Str.X - 10, 0), Fo.Mat < 2 * Fo.MatPerDag ? Farge(Gull) : Svak, 1.0, 1.0);
		else if (G == MATERIALER) P->Tekst(Varer1(TEXT("Wood lasts"), Fo.Ved / Fo.VedPerNatt, TEXT("winter night")), H + FVector2D(M.Str.X - 10, 0), Svak, 1.0, 1.0);
		Y += HODE + (N + PER_LINJE - 1) / PER_LINJE * VH1 + LUFT;
	}
	if (!AntallVilt(Bygd)) return;
	{ const FVector2D H = M.Sted + FVector2D(0, Y); P->Flate(H + FVector2D(10, 0), FVector2D(3, 9), Farge(Viltfarge)); P->Tekst(TEXT("From far away"), H + FVector2D(18, 0), Farge(Viltfarge)); }
	int32 Nr = 0; for (int32 S = 0; S < villvarer::SLAG; ++S) if (Bygd.villmark.bod.laget[S] > 0)
	{
		const FVector2D H = M.Sted + FVector2D(8.0 + (Nr % PER_LINJE2) * VB2, Y + HODE + (Nr / PER_LINJE2) * VH2); const villvarer::Slag V = static_cast<villvarer::Slag>(S); ++Nr; P->Panel(H, FVector2D(VB2 - 4, 17), Farge(Panelfarge), 0.0);
		Ikon(*FString::Printf(TEXT("iv_%d"), S), H + FVector2D(12, 8.5), 0.7); P->Tekst(UTF8_TO_TCHAR(villvarer::Navn(V)), H + FVector2D(24, 5), FLinearColor::White); P->Tekst(FString::FromInt(Bygd.villmark.bod.Inne(V)), H + FVector2D(VB2 - 10, 5), Farge(Krem), 1.0, 1.0);
	}
}
