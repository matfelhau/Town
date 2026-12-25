// Kroa på skjermen: panelet med dem som sitter der i kveld, og fortellingen fra forrige kveld. Reglene står i Kjerne/Kro.cpp og Kjerne/Vertshus.cpp.
// Det er ikke noe å velge her: folk går dit når de har lyst. Et klikk på en gjest åpner kortet
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double BR = 232.0, HO = 204.0, GJEST = 34.0; // panelet, og ruta til én gjest
constexpr int32 PER_LINJE = 6;
const FLinearColor Svak = UPensel::Farge(0x8f9cc4), Daarlig = UPensel::Farge(0xff8a7c), God = UPensel::Farge(0x8ff0b4);
FString Ord(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
FString Antall(int32 N, const TCHAR* En, const TCHAR* Flere) { return FString::Printf(TEXT("%d %s"), N, N == 1 ? En : Flere); }
}

// ------------------------------------------------ hvor alt står, og hva musa treffer
const Ting* ASkog::Kroen() const { const auto I = Bygd.ting.find(Hytte); return I != Bygd.ting.end() && I->second.slag == Slag::Kro ? &I->second : nullptr; }
ASkog::FBoks ASkog::Kroboks() const
{
	// ved siden av kroa, på den siden det er plass, som panelet til skolen
	const Ting* T = Kroen(); if (!T) return {}; const double Z = Zoom / Flateskala(); const FVector2D M = ((FVector2D(T->x + T->b * 0.5, T->y + T->h * 0.5) * R - Kamera) * Zoom + Vindu * 0.5) / Flateskala();
	double X = M.X + 112.0 * Z + 8.0; if (X + BR > Flatebredde() - MARG) X = M.X - 112.0 * Z - 8.0 - BR; X = FMath::Clamp(X, MARG, FMath::Max(MARG, Flatebredde() - MARG - BR));
	const double Topp = Vinterpanel() && X + BR > Vintersted().X - 6.0 ? Vintersted().Y + VH + 8.0 : LISTETOPP; return {FVector2D(X, FMath::Clamp(M.Y - HO * 0.5, Topp, FMath::Max(Topp, 540.0 - MARG - KH - 8.0 - HO))), FVector2D(BR, HO)};
}
ASkog::FBoks ASkog::Gjesteboks(int32 I) const { return {Kroboks().Sted + FVector2D(8.0 + (I % PER_LINJE) * (GJEST + 2.4), 24.0 + (I / PER_LINJE) * (GJEST + 2.0)), FVector2D(GJEST, GJEST)}; }
int32 ASkog::Krogjest(int32 I) const { const std::vector<int> G = Kroen() ? Bygd.Krogjester(Hytte) : std::vector<int>(); return I >= 0 && I < static_cast<int32>(G.size()) ? G[I] : 0; } // de herfra kommer først, og så de reisende, som ikke har noe kort
bool ASkog::KropanelUnder(FVector2D Skjerm) const { return Kroen() && Kroboks().Har(TilFlate(Skjerm)); }
void ASkog::Kroklikk()
{
	const FVector2D M = TilFlate(Mus); if (Kryss(Kroboks()).Har(M)) { VelgHytte(0); return; } for (int32 I = 0; I < vertshus::PLASSER; ++I) if (const int32 Id = Krogjest(I); Id && Gjesteboks(I).Har(M)) { Hytte = 0; Velg(Id, false); return; }
}

// ------------------------------------------------ hvordan det står til der nå, og fargen på setningen
FString ASkog::Krostatus(const Ting& T, FLinearColor& Tone) const
{
	Tone = Svak; const int32 N = Bygd.Kroa(T.id); if (!N && !Bygd.Kroaapen()) return Bygd.Natt() ? TEXT("Closed for the night") : TEXT("Opens in the evening");
	Tone = Daarlig; if (Bygd.Mat() <= vertshus::MATDAGER * Bygd.MatPerDag()) return TEXT("Food is short, so there are no meals");
	Tone = God; if (const auto Q = Bygd.Overnatter(T.id); N && !Q.empty()) return FString::Printf(TEXT("Guests from %s sleep here"), *Ord(Bygd.utland.byer[Q[0].by].navn));
	Tone = Farge(Krem); return N ? TEXT("The fire is lit") : TEXT("Open, waiting for guests");
}

// ------------------------------------------------ panelet
void ASkog::TegnKropanel()
{
	const Ting* T = Kroen(); if (!T) return;
	const FBoks Boks = Kroboks(); const FVector2D H = Boks.Sted, M = TilFlate(Mus); P->Panel(H - FVector2D(1.5, 1.5), Boks.Str + FVector2D(3, 3), Farge(Gull, 0.9f), 2.0); P->Panel(H, Boks.Str, Farge(Morkt), 0.0);
	const std::vector<int> G = Bygd.Krogjester(T->id); const int32 Egne = static_cast<int32>(G.size()), Alle = Bygd.Kroa(T->id); std::vector<gard::Bygd::Krogjest> Reisende; if (Alle > Egne) Reisende = Bygd.Overnatter(T->id);
	P->Tekst(TEXT("Inn"), H + FVector2D(10, 7), Farge(Gull)); P->Tekst(FString::Printf(TEXT("%d of %d places"), Alle, vertshus::PLASSER), H + FVector2D(BR - 32, 7), Svak, 1.0, 1.0); Tegnkryss(Kryss(Boks));

	FLinearColor Tone; FString Nederst = Krostatus(*T, Tone);
	for (int32 I = 0; I < vertshus::PLASSER; ++I)
	{
		const FBoks K = Gjesteboks(I); const bool bSitter = I < Alle, bO = bSitter && K.Har(M); P->Panel(K.Sted, K.Str, bO ? Farge(0x3a4f86) : Farge(Panelfarge, bSitter ? 1.0f : 0.45f), 0.0); if (!bSitter) continue;
		if (I < Egne) { const Folk* F = Bygd.Finn(G[I]); Ansikt(*F, K.Sted + FVector2D(2, 2), GJEST - 4, Farge(0x3a4f86)); if (bO) { const FYrke* Y = Yrke(F->jobb); Nederst = Ord(F->navn) + (Y ? TEXT(", ") + FString(Y->Navn).ToLower() : FString()); Tone = Farge(Krem); } continue; }
		const gard::Bygd::Krogjest& Q = Reisende[I - Egne]; const FString By = Ord(Bygd.utland.byer[Q.by].navn); const FByfolk* B = Bygd::Deler ? &Byfolket(*Q.hvem) : nullptr; // gull rundt, så de skiller seg ut
		P->Panel(K.Sted + FVector2D(1, 1), K.Str - FVector2D(2, 2), Farge(Gull), 0.0); Ansikt(B ? B->Figur : FString(), false, K.Sted + FVector2D(2, 2), GJEST - 4, Farge(0x3a4f86)); if (bO) { Nederst = (B ? B->Navn : FString(TEXT("A stranger"))) + TEXT(" from ") + By; Tone = Farge(Krem); }
	}

	// det som skjedde sist noen var her
	const auto I = Bygd.kroer.hus.find(T->id); const vertshus::Sist S = I == Bygd.kroer.hus.end() ? vertshus::Sist() : I->second.sist; const FVector2D L = H + FVector2D(10, 104); P->Flate(H + FVector2D(10, 98), FVector2D(BR - 20, 1), Farge(0x3a4a78));
	if (S.dag < 0 && Alle) // den første kvelden er i gang. Regnskapet for den kommer først når de har spist
	{
		TArray<FString> Hvem; for (int32 J = 0; J < FMath::Min(Egne, Egne > 3 ? 2 : 3); ++J) Hvem.Add(Navn(G[J])); if (Egne > 3) Hvem.Add(FString::Printf(TEXT("%d others"), Egne - 2)); if (!Reisende.empty()) Hvem.Add(TEXT("travellers from ") + Ord(Bygd.utland.byer[Reisende[0].by].navn));
		FString Alt1; for (int32 J = 0; J < Hvem.Num(); ++J) Alt1 += (J == 0 ? TEXT("") : J == Hvem.Num() - 1 ? TEXT(" and ") : TEXT(", ")) + Hvem[J];
		P->Tekst(TEXT("The first evening"), L, Farge(Gull)); Avsnitt(Alt1 + (Alle == 1 ? TEXT(" sits by the fire") : TEXT(" sit by the fire")), L + FVector2D(0, 16), BR - 20.0, Farge(Krem), 4);
	}
	else if (S.dag < 0) Avsnitt(TEXT("No evenings here yet. People come when the day's work is done."), L, BR - 20.0, Svak, 3);
	else
	{
		const int32 Siden = Bygd.Dag() - S.dag; P->Tekst(Siden <= 0 ? TEXT("Tonight") : Siden == 1 ? TEXT("Last evening") : *FString::Printf(TEXT("%d days ago"), Siden), L, Farge(Gull)); P->Tekst(Antall(S.gjester, TEXT("guest"), TEXT("guests")) + (S.maaltider ? TEXT(", ") + Antall(S.maaltider, TEXT("meal"), TEXT("meals")) : FString()), L + FVector2D(BR - 20, 0), Svak, 1.0, 1.0);
		if (S.historie < 0) P->Tekst(TEXT("Friends talked by the fire"), L + FVector2D(0, 16), Farge(Krem));
		else { const double Y = Avsnitt(FString::Printf(TEXT("\"%s\""), *Ord(vertshus::Historie(S.historie))), L + FVector2D(0, 16), BR - 20.0, Farge(Krem), 3); P->Tekst(FString::Printf(TEXT("%s from %s"), *Ord(S.forteller), *Ord(S.fra)), FVector2D(H.X + BR - 10, Y + 2.0), Svak, 1.0, 1.0); }
	}
	P->Flate(H + FVector2D(10, HO - 22), FVector2D(BR - 20, 1), Farge(0x3a4a78)); P->Tekst(Nederst, H + FVector2D(10, HO - 16), Tone);
}
