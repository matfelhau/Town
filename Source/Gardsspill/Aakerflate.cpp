// Panelet for et jorde: hva som skal vokse der. Folk velger selv til spilleren bestemmer noe. Reglene står i Kjerne/Aakeren.cpp, og en ny avling er én linje i Avlinger i Tegnehjelp.h.
// Jordet er alle rutene som henger sammen, og det som alt vokser, får vokse ferdig
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double BR = 212.0, TOPPEN = 28.0, RADEN = 32.0, BUNNEN = 24.0;
constexpr int32 RADER = 1 + UE_ARRAY_COUNT(Avlinger); // «Folk choose», og så én for hver avling
const FLinearColor Svak = UPensel::Farge(0x8f9cc4);
int32 Radavling(int32 I) { return I > 0 ? Avlinger[I - 1].Nr : -1; }
}

// ------------------------------------------------ hvor alt står, og hva musa treffer
const Ting* ASkog::Aakeren() const { const auto I = Bygd.ting.find(Hytte); return I != Bygd.ting.end() && I->second.slag == Slag::Aaker ? &I->second : nullptr; }
int32 ASkog::AakerUnder(FVector2D Skjerm) const { const FIntPoint Q = Rute(TilVerden(Skjerm)); const Ting* T = Bygd.Paa(Q.X, Q.Y); if (!T || T->slag != Slag::Aaker) return 0; if (Aakeren()) for (const int Id : Bygd.Jordet(Hytte)) if (Id == T->id) return Hytte; return T->id; } // samme jorde er samme panel
ASkog::FBoks ASkog::Aakerboks() const
{
	const Ting* T = Aakeren(); if (!T) return {}; const double HO = TOPPEN + RADER * RADEN + BUNNEN, Z = Zoom / Flateskala(); FVector2D Fra(1e9, 1e9), Til(-1e9, -1e9); for (const int Id : Bygd.Jordet(T->id)) { const Ting& A = Bygd.ting.at(Id); Fra = FVector2D(FMath::Min(Fra.X, A.x * R), FMath::Min(Fra.Y, A.y * R)); Til = FVector2D(FMath::Max(Til.X, (A.x + 1) * R), FMath::Max(Til.Y, (A.y + 1) * R)); }
	const auto Flat = [&](FVector2D V) { return ((V - Kamera) * Zoom + Vindu * 0.5) / Flateskala(); }; const FVector2D V = Flat(Fra), O = Flat(Til); // ved siden av hele jordet, på den siden det er plass
	double X = O.X + 10.0; if (X + BR > Flatebredde() - MARG) X = V.X - 10.0 - BR; X = FMath::Clamp(X, MARG, FMath::Max(MARG, Flatebredde() - MARG - BR));
	const double Topp = Vinterpanel() && X + BR > Vintersted().X - 6.0 ? Vintersted().Y + VH + Rasjonh + 8.0 : LISTETOPP; return {FVector2D(X, FMath::Clamp((V.Y + O.Y - HO) * 0.5, Topp, FMath::Max(Topp, 540.0 - MARG - KH - 8.0 - HO))), FVector2D(BR, HO)};
}
ASkog::FBoks ASkog::Avlingsboks(int32 I) const { return {Aakerboks().Sted + FVector2D(8.0, TOPPEN + I * RADEN), FVector2D(BR - 16.0, RADEN - 3.0)}; }
bool ASkog::AakerpanelUnder(FVector2D Skjerm) const { return Aakeren() && Aakerboks().Har(TilFlate(Skjerm)); }
void ASkog::Aakerklikk()
{
	for (int32 I = 0; I < RADER; ++I) if (Avlingsboks(I).Har(TilFlate(Mus)) && Avlingsboks(I).Har(TilFlate(Trykket))) { if (Folkets(selvstyre::Omraade::Mat)) return; Lyd->Spill(Bygd.Velgavling(Hytte, Radavling(I)) ? ELyd::Kort : ELyd::Feil); return; }
}

// ------------------------------------------------ panelet, og jordet det gjelder
FString ASkog::Aakerstatus(const Ting& T, FLinearColor& Tone) const
{
	Tone = Svak; if (T.onske < 0 || Bygd.Folkene(selvstyre::Omraade::Mat)) return TEXT("Farmers pick what suits the season");
	if (Bygd.Rekker(T.onske)) { Tone = Farge(0x8ff0b4); return TEXT("Sown when a plot is free"); }
	Tone = Farge(Gull); return avling::KanSaa(T.onske, static_cast<int32>(Bygd.Tid())) ? TEXT("Too late this year. Folk choose now") : TEXT("Not in season. Folk choose for now");
}
void ASkog::TegnValgtjorde() { if (Aakeren()) for (const int Id : Bygd.Jordet(Hytte)) { const Ting& T = Bygd.ting.at(Id); P->Flate(FVector2D(T.x, T.y) * R, FVector2D(R, R), Farge(Gull, 0.16f)); } }
void ASkog::TegnAakerpanel()
{
	const Ting* T = Aakeren(); if (!T) return;
	const FBoks Boks = Aakerboks(); const FVector2D H = Boks.Sted, M = TilFlate(Mus); P->Panel(H - FVector2D(1.5, 1.5), Boks.Str + FVector2D(3, 3), Farge(Gull, 0.9f), 2.0); P->Panel(H, Boks.Str, Farge(Morkt), 0.0);
	const int32 N = static_cast<int32>(Bygd.Jordet(T->id).size()); Paneltopp(Boks, TEXT("What grows here?"), Farge(Gull), FString::Printf(TEXT("%d %s"), N, N == 1 ? TEXT("plot") : TEXT("plots")), nullptr, 90.0);
	for (int32 I = 0; I < RADER; ++I)
	{
		const FBoks K = Avlingsboks(I); const bool bPaa = (Bygd.Folkene(selvstyre::Omraade::Mat) ? -1 : T->onske) == Radavling(I), bO = Dra == EDra::Ingen && K.Har(M); const FLinearColor Ord = Farge(bPaa ? Morkt : Krem), Under = bPaa ? Farge(Morkt, 0.75f) : Svak; P->Panel(K.Sted, K.Str, bPaa ? Farge(Gull) : bO ? Farge(0x3a4f86) : Farge(Panelfarge), 0.0);
		if (!I) { Ikon(TEXT("r_kanne"), K.Sted + FVector2D(15, 14.5), 0.5); P->Tekst(TEXT("Folk choose"), K.Sted + FVector2D(31, 4), Ord, 1.0, 0.0, !bPaa); P->Tekst(TEXT("One crop in each row"), K.Sted + FVector2D(31, 16), Under, 1.0, 0.0, !bPaa); continue; }
		const FAvling& A = Avlinger[I - 1]; const int32 Gir = avling::SLAG[A.Nr].gir; Ikon(A.Ikon, K.Sted + FVector2D(16, 11.5), 0.58); P->Tekst(A.Navn, K.Sted + FVector2D(31, 4), Ord, 1.0, 0.0, !bPaa); P->Tekst(A.Naar, K.Sted + FVector2D(K.Str.X - 7, 4), Under, 1.0, 1.0, !bPaa); P->Tekst(FString::Printf(TEXT("%d food. %s"), Gir, A.Hva), K.Sted + FVector2D(31, 16), Under, 1.0, 0.0, !bPaa);
	}
	FLinearColor Tone; const FString S = Aakerstatus(*T, Tone); P->Tekst(S, H + FVector2D(11, Boks.Str.Y - 17), Tone);
}
