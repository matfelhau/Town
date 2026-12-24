// Arbeidshyttene på skjermen: sirkelen de rekker, og panelet som viser arbeidere, varer og hva hytta venter på.
// Reglene står i Kjerne/Arbeidsplass.cpp, og alt her leses derfra. En ny arbeidsplass trenger ingenting nytt her
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double PLASS = 92.0; // bredden på plassen til én arbeider
const FLinearColor Svak = UPensel::Farge(0x8f9cc4), Daarlig = UPensel::Farge(0xff8a7c);
FString Ord(const char* S) { return FString(UTF8_TO_TCHAR(S)); }
}

// ------------------------------------------------ hvor alt står, og hva musa treffer
const Ting* ASkog::Hytta() const { const auto I = Bygd.ting.find(Hytte); return I != Bygd.ting.end() && Bygd::Plassen(I->second.slag) ? &I->second : nullptr; }
int32 ASkog::HytteUnder(FVector2D Skjerm) const
{
	const FVector2D V = TilVerden(Skjerm); int32 Best = 0; double Fremst = -1e9;
	for (const FByggverk& B : Byggverk) if (Bygd::Plassen(B.Slag)) for (const int Id : Bygd.Alle(B.Slag))
	{
		const Ting& T = Bygd.ting.at(Id); const double Bunn = (T.y + T.h) * R; const FVector2D M = Byggmaal(T.slag); if (FMath::Abs(V.X - (T.x + T.b * 0.5) * R) < M.X && V.Y < Bunn && V.Y > Bunn - M.Y && Bunn > Fremst) { Fremst = Bunn; Best = Id; }
	}
	return Best;
}
ASkog::FBoks ASkog::Hytteboks() const
{
	// ved siden av hytta, på den siden det er plass, og aldri oppå det som alltid står på flaten
	const Ting* T = Hytta(); if (!T) return {}; const double BR = Hyttemaal(*T).X, HO = Hyttemaal(*T).Y, Ut = (T->slag == Slag::Smie ? 88.0 : 60.0); const double Z = Zoom / Flateskala(); const FVector2D M = ((FVector2D(T->x + T->b * 0.5, T->y + T->h * 0.5) * R - Kamera) * Zoom + Vindu * 0.5) / Flateskala();
	double X = M.X + Ut * Z + 8.0; if (X + BR > Flatebredde() - MARG) X = M.X - Ut * Z - 8.0 - BR; X = FMath::Clamp(X, MARG, FMath::Max(MARG, Flatebredde() - MARG - BR));
	const double Topp = Vinterpanel() && X + BR > Vintersted().X - 6.0 ? Vintersted().Y + VH + 8.0 : LISTETOPP; return {FVector2D(X, FMath::Clamp(M.Y - HO * 0.5, Topp, FMath::Max(Topp, 540.0 - MARG - KH - 8.0 - HO))), FVector2D(BR, HO)};
}
ASkog::FBoks ASkog::Arbeiderboks(int32 I) const { return {Hytteboks().Sted + FVector2D(9.0 + I * (PLASS + 2.0), 38.0), FVector2D(PLASS, 26.0)}; }
bool ASkog::HyttepanelUnder(FVector2D Skjerm) const { return Hytta() && Hytteboks().Har(TilFlate(Skjerm)); }
void ASkog::VelgHytte(int32 Id) { Hytte = Id; Valgt = 0; Apent = EPanel::Ingen; Paneltid = Korull = 0.0; Lyd->Spill(Id ? ELyd::Klikk : ELyd::Slipp); }
void ASkog::Hytteklikk() // et klikk på en arbeider åpner jobbpanelet for den personen
{
	if (const int32 K = HytteknappUnder(Mus); K >= 0) { if (HytteknappUnder(Trykket) == K) Hytteknapp(K); return; }
	const std::vector<int> Hvem = Bygd.Arbeidere(Hytte); for (int32 I = 0; I < static_cast<int32>(Hvem.size()); ++I) if (Arbeiderboks(I).Har(TilFlate(Mus))) { Hytte = 0; Velg(Hvem[I], false); return; }
}

// ------------------------------------------------ det hytta trenger nå, og fargen på setningen
FString ASkog::Hyttestatus(const Ting& T, FLinearColor& Tone)
{
	const Arbeidsplass& A = *Bygd::Plassen(T.slag); const std::vector<int> Hvem = Bygd.Arbeidere(T.id); Tone = Daarlig;
	if (Bygd.VenterBud(T.id)) { bool bBud = false; for (const Folk& F : Bygd.folk) bBud |= F.jobb == Jobb::Baer; return bBud ? TEXT("Full. Waiting for a courier") : TEXT("Full. Give someone the job Courier"); }
	Tone = Farge(Gull); if (Hvem.empty()) return T.slag == Slag::Gruvehus ? TEXT("Click someone, then click the mine") : T.slag == Slag::Smie ? TEXT("Click someone, then click the smithy") : T.slag == Slag::Vakttaarn ? TEXT("Click someone, then the tower") : TEXT("Click someone, then click the hut");
	// står alle, er grunnen den samme som arbeiderne selv sier
	for (const int Id : Hvem) if (const Folk* F = Bygd.Finn(Id); F && F->plan.gjor != Gjor::Ingenting) { Tone = Farge(0x8ff0b4); return static_cast<int32>(Hvem.size()) < A.folk ? TEXT("Working. Room for one more") : TEXT("Working"); }
	const Folk* F = Bygd.Finn(Hvem[0]); return F && F->grunn != Grunn::Ingen ? Ord(Bygd::Tekst(F->grunn)) : FString(TEXT("Taking a break"));
}
FString ASkog::Skogtekst(Slag S, int32 X, int32 Y, FLinearColor& Tone) const
{
	const Skogtall N = Bygd.Skogen(S, X, Y); const Arbeidsplass* A = Bygd::Plassen(S); FString Ut = FString::Printf(TEXT("%d %s"), N.gamle, N.gamle == 1 ? TEXT("tree") : TEXT("trees")); if (N.unge) Ut += FString::Printf(TEXT(", %d young"), N.unge);
	Tone = Farge(Krem); if (!A || A->jobb != Jobb::Sank) return Ut; // bare sankeren lever av at skogen er tett
	Tone = N.gamle < tall::SANK_MINST ? Daarlig : N.gamle < tall::SANK_SKOG / 2 ? Farge(Gull) : Farge(0x8ff0b4); return Ut + (N.gamle < tall::SANK_MINST ? TEXT(": too few for berries") : N.gamle < tall::SANK_SKOG / 2 ? TEXT(": slow gathering") : N.gamle < tall::SANK_SKOG ? TEXT(": good gathering") : TEXT(": best gathering"));
}

// ------------------------------------------------ tegningen i verden
void ASkog::TegnSirkel(Slag S, int32 X, int32 Y)
{
	const Arbeidsplass* A = Bygd::Plassen(S); const int32 Langt = S == Slag::Fakkel ? ulv::FAKKEL_LYS : S == Slag::Vakttaarn ? ulv::TAARN_LYS + 1 : A ? A->sirkel : 0; if (!Langt) return; // lyset til en fakkel og et tårn, og ellers det arbeiderne rekker
	int B, H; Bygd::Storrelse(S, B, H); const FVector2D M(FVector2D(X + B * 0.5, Y + H * 0.5) * R); const double Ra = Langt * R;
	for (double D = -Ra; D < Ra; D += 8.0) { const double Br = FMath::Sqrt(FMath::Max(0.0, Ra * Ra - (D + 4.0) * (D + 4.0))); P->Flate(M + FVector2D(-Br, D), FVector2D(2.0 * Br, 8.0), Farge(Krem, 0.10f)); }
	const int32 N = 72; for (int32 I = 0; I < N; ++I) { const double V = (I + Tid * 0.6) * 2.0 * UE_DOUBLE_PI / N; P->Flate(M + FVector2D(FMath::Cos(V), FMath::Sin(V)) * Ra - 2.0, FVector2D(4, 4), Farge(I % 2 ? Gull : Krem, 0.9f)); }
	if (Dra != EDra::Bygg) return; if (S == Slag::Fakkel || S == Slag::Vakttaarn) { for (const int32 Id : Morkmaten()) if (const auto I = Bygd.ting.find(Id); I != Bygd.ting.end()) Bobler.Add({TEXT("Food in the dark"), FVector2D((I->second.x + I->second.b * 0.5) * R, I->second.y * R - 26.0), Farge(Gull)}); return; }
	if (S == Slag::Gruvehus) return; FLinearColor Tone; const FString T = Skogtekst(S, X, Y, Tone); Boble(T, FVector2D(M.X, (Y + H) * R + 26.0), Farge(Morkt), -1); // under hytta, for over står det som er galt med stedet
}
void ASkog::TegnHyttevarer(const Ting& T, FVector2D Fot, const FStil& S)
{
	// benken til høyre: midt på 35, 12 over fotpunktet og 30 bred
	const Arbeidsplass& A = *Bygd::Plassen(T.slag); FStil K = S; K.Skala = FVector2D(0.62, 0.62); const int32 N = FMath::Min(15, FMath::CeilToInt(15.0 * T.varer[A.vare] / A.rom)); for (int32 I = 0; I < N; ++I) P->Figur(Varefigur[A.vare], Fot + FVector2D(35.0 + (I % 3 - 1) * 9.0 + (I / 3 % 2 ? 1.5 : -1.5), -12.0 - (I / 3) * 5.5), K);
	if (Bygd.VenterBud(T.id)) Bobler.Add({TEXT("!"), Fot + FVector2D(35, -58), Farge(Rodt), A.vare});
}

// ------------------------------------------------ panelet
void ASkog::TegnHyttepanel()
{
	const Ting* T = Hytta(); if (!T) return;
	const Arbeidsplass& A = *Bygd::Plassen(T->slag); const FBoks Boks = Hytteboks(); const FVector2D H = Boks.Sted; P->Panel(H - FVector2D(1.5, 1.5), Boks.Str + FVector2D(3, 3), Farge(Gull, 0.9f), 2.0); P->Panel(H, Boks.Str, Farge(Morkt), 0.0);
	const FByggverk* V = Verket(T->slag); FLinearColor Tone; const FString Linje = Hyttelinje(*T, Tone); const double BR = Boks.Str.X, HO = Boks.Str.Y; P->Tekst(V ? FString(V->Navn) : Ord(A.navn), H + FVector2D(10, 7), Farge(Gull)); P->Tekst(Linje, H + FVector2D(10, 21), Tone);
	{ const FBoks K = Hytteknapper()[0].Boks; const bool bO = K.Har(TilFlate(Mus)); P->Panel(K.Sted, K.Str, Farge(bO ? 0x3a4f86 : Panelfarge), 0.0); P->Tekst(TEXT("x"), K.Sted + FVector2D(10, 6), bO ? FLinearColor::White : Farge(Krem), 1.0, 0.5); }

	// én plass per arbeider. En tom plass sier hva slags folk som mangler
	const std::vector<int> Hvem = Bygd.Arbeidere(T->id); const FYrke* Y = Yrke(A.jobb);
	for (int32 I = 0; I < A.folk; ++I)
	{
		const FBoks K = Arbeiderboks(I); const Folk* F = I < static_cast<int32>(Hvem.size()) ? Bygd.Finn(Hvem[I]) : nullptr; const bool bO = F && K.Har(TilFlate(Mus)); P->Panel(K.Sted, K.Str, bO ? Farge(0x3a4f86) : Farge(Panelfarge, F ? 1.0f : 0.5f), 0.0);
		if (F) { Ansikt(*F, K.Sted + FVector2D(2, 2), 22, Farge(0x3a4f86)); P->Tekst(Ord(F->navn.c_str()), K.Sted + FVector2D(29, 8), Farge(Krem)); }
		else { if (Y) Ikon(Y->Ikon, K.Sted + FVector2D(13, 13), Y->Skala * 0.8, 0.5f); P->Tekst(TEXT("Open place"), K.Sted + FVector2D(29, 8), Svak); }
	}
	if (T->slag == Slag::Gruvehus) TegnGruvepanel(*T, H); else if (T->slag == Slag::Smie) TegnSmiepanel(*T, H);
	else if (T->slag == Slag::Vakttaarn) { Ikon(TEXT("fakkel"), H + FVector2D(18, 81), 0.45); P->Tekst(TEXT("Guards watch at night. Torches"), H + FVector2D(32, 71), Svak); P->Tekst(TEXT("keep wolves away from the food"), H + FVector2D(32, 82), Svak); }
	else
	{
		const bool bFull = Bygd.VenterBud(T->id); const int32 N = T->varer[A.vare]; Ikon(Varefigur[A.vare], H + FVector2D(18, 79), 0.8); P->Tekst(FString::Printf(TEXT("%d of %d"), N, A.rom), H + FVector2D(32, 70), bFull ? Daarlig : Farge(Krem));
		P->Flate(H + FVector2D(32, 83), FVector2D(BR - 42, 3), Farge(0x3a4a78)); P->Flate(H + FVector2D(32, 83), FVector2D((BR - 42) * FMath::Clamp(static_cast<double>(N) / A.rom, 0.0, 1.0), 3), bFull ? Farge(Rodt) : Farge(Gront));
	}
	P->Flate(H + FVector2D(10, HO - 28), FVector2D(BR - 20, 1), Farge(0x3a4a78)); const FString Status = Hyttestatus(*T, Tone); P->Tekst(Status, H + FVector2D(10, HO - 19), Tone);
}
