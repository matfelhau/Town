// Arbeidshyttene og lageret på skjermen: sirkelen hytta rekker, og panelet som viser arbeidere, varer, hva hytta venter på og neste nivå.
// Reglene står i Kjerne/Arbeidsplass.cpp og Kjerne/Oppgradering.cpp, og alt her leses derfra. En ny arbeidsplass trenger ingenting nytt her
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double BR = 204.0, PLASS = 92.0, RADH = 28.0; // panelet, og plassen til én arbeider
constexpr double VALGH = 44.0, GANGH = 94.0, HJELPH = 20.0, KNAPPH = 20.0; // neste nivå før og mens det bygges, linjen under og knappen
const FLinearColor Svak = UPensel::Farge(0x8f9cc4), Daarlig = UPensel::Farge(0xff8a7c);
FString Ord(const char* S) { return FString(UTF8_TO_TCHAR(S)); }
}

// ------------------------------------------------ hvor alt står, og hva musa treffer
const Ting* ASkog::Hytta() const { const auto I = Bygd.ting.find(Hytte); return I != Bygd.ting.end() && (Bygd::Tallene(I->second.slag, 1) || Bygd::Plassen(I->second.slag)) ? &I->second : nullptr; }
int32 ASkog::HytteUnder(FVector2D Skjerm) const
{
	const FVector2D V = TilVerden(Skjerm); int32 Best = 0; double Fremst = -1e9;
	for (const FByggverk& B : Byggverk) if (Bygd::Tallene(B.Slag, 1) || B.Slag == Slag::Skole || B.Slag == Slag::Kro || Bygd::Plassen(B.Slag)) for (const int Id : Bygd.Alle(B.Slag))
	{
		const Ting& T = Bygd.ting.at(Id); const double Bunn = (T.y + T.h) * R; const FVector2D M = Bygd::Tallene(T.slag, 1) ? FVector2D(52.0, Bygghoyde(T) - 4.0) : Byggmaal(T.slag); if (FMath::Abs(V.X - (T.x + T.b * 0.5) * R) < M.X && V.Y < Bunn && V.Y > Bunn - M.Y && Bunn > Fremst) { Fremst = Bunn; Best = Id; }
	}
	return Best;
}
double ASkog::Hyttetopp(const Ting& T) const { return Bygd::Plassen(T.slag) ? 98.0 + (Bygd.Folkeplass(T.id) + 1) / 2 * RADH : 44.0; } // det som står over neste nivå
ASkog::FBoks ASkog::Oppknapp() const
{
	const Ting* T = Hytta(); if (!T || !Bygd::Tallene(T->slag, 1)) return {}; const Oppfeil F = Bygd.HindringOpp(T->id); if (F != Oppfeil::Ingen && F != Oppfeil::Opptatt) return {};
	return {Hytteboks().Sted + FVector2D(9.0, Hyttetopp(*T) + 8.0 + (F == Oppfeil::Opptatt ? GANGH : VALGH) + HJELPH), FVector2D(BR - 18.0, KNAPPH)};
}
FVector2D ASkog::Oppmaal(const Ting& T) const { const Oppfeil F = Bygd.HindringOpp(T.id); return FVector2D(BR, Hyttetopp(T) + (F == Oppfeil::Hoyest ? 28.0 : 16.0 + (F == Oppfeil::Opptatt ? GANGH : VALGH) + HJELPH + KNAPPH)); } // panelet for det som kan bygges ut
ASkog::FBoks ASkog::Hytteboks() const
{
	// ved siden av hytta, på den siden det er plass, og aldri oppå det som alltid står på flaten
	const Ting* T = Hytta(); if (!T) return {}; const double Br = Hyttemaal(*T).X, HO = Hyttemaal(*T).Y, Ut = (T->slag == Slag::Smie ? 88.0 : 60.0); const double Z = Zoom / Flateskala(); const FVector2D M = ((FVector2D(T->x + T->b * 0.5, T->y + T->h * 0.5) * R - Kamera) * Zoom + Vindu * 0.5) / Flateskala();
	double X = M.X + Ut * Z + 8.0; if (X + Br > Flatebredde() - MARG) X = M.X - Ut * Z - 8.0 - Br; X = FMath::Clamp(X, MARG, FMath::Max(MARG, Flatebredde() - MARG - Br));
	const double Topp = Vinterpanel() && X + Br > Vintersted().X - 6.0 ? Vintersted().Y + VH + Rasjonh + 8.0 : LISTETOPP; return {FVector2D(X, FMath::Clamp(M.Y - HO * 0.5, Topp, FMath::Max(Topp, 540.0 - MARG - KH - 8.0 - HO))), FVector2D(Br, HO)};
}
ASkog::FBoks ASkog::Arbeiderboks(int32 I) const { const FBoks B = Hytteboks(); const int32 Per = FMath::Max(1, static_cast<int32>((B.Str.X - 16.0) / (PLASS + 2.0))); return {B.Sted + FVector2D(9.0 + I % Per * (PLASS + 2.0), 42.0 + I / Per * RADH), FVector2D(PLASS, 26.0)}; } // så mange i hver rad som panelet er bredt til
bool ASkog::HyttepanelUnder(FVector2D Skjerm) const { return Hytta() && Hytteboks().Har(TilFlate(Skjerm)); }
void ASkog::VelgHytte(int32 Id) { Hytte = Id; bVelgLaerer = false; Valgt = 0; Apent = EPanel::Ingen; Paneltid = Korull = 0.0; Lyd->Spill(Id ? ELyd::Klikk : ELyd::Slipp); }
void ASkog::Hytteklikk() // et klikk på en arbeider åpner jobbpanelet for den personen
{
	if (const int32 K = HytteknappUnder(Mus); K >= 0) { if (HytteknappUnder(Trykket) == K) Hytteknapp(K); return; }
	if (Oppknapp().Har(TilFlate(Mus))) { if (Oppknapp().Har(TilFlate(Trykket)) && !Folkets(selvstyre::Omraade::Bygging)) { const bool bStans = Bygd.Trinnet(Hytte).bygger, bOk = bStans ? Bygd.StansOpp(Hytte) : Bygd.Oppgrader(Hytte); Lyd->Spill(!bOk ? ELyd::Feil : bStans ? ELyd::Slipp : ELyd::Kort); } return; }
	if (Sengeklikk()) return;
	const std::vector<int> Hvem = Bygd.Arbeidere(Hytte); for (int32 I = 0; I < static_cast<int32>(Hvem.size()); ++I) if (Arbeiderboks(I).Har(TilFlate(Mus))) { Hytte = 0; Velg(Hvem[I], false); return; }
}

// ------------------------------------------------ det hytta trenger nå, og fargen på setningen
FString ASkog::Hyttestatus(const Ting& T, FLinearColor& Tone)
{
	const Arbeidsplass& A = *Bygd::Plassen(T.slag); const std::vector<int> Hvem = Bygd.Arbeidere(T.id); Tone = Daarlig;
	if (Bygd.VenterBud(T.id)) { bool bBud = false; for (const Folk& F : Bygd.folk) bBud |= F.jobb == Jobb::Baer; return bBud ? TEXT("Full. Waiting for a courier") : TEXT("Full. Give someone the job Courier"); }
	Tone = Farge(Gull); if (Hvem.empty()) return T.slag == Slag::Gruvehus ? TEXT("Click someone, then click the mine") : T.slag == Slag::Smie ? TEXT("Click someone, then click the smithy") : T.slag == Slag::Vakttaarn ? TEXT("Click someone, then the tower") : T.slag == Slag::Brygge ? TEXT("Click someone, then click the dock") : TEXT("Click someone, then click the hut");
	// står alle, er grunnen den samme som arbeiderne selv sier
	for (const int Id : Hvem) if (const Folk* F = Bygd.Finn(Id); F && F->plan.gjor != Gjor::Ingenting) { Tone = Farge(0x8ff0b4); return static_cast<int32>(Hvem.size()) < Bygd.Folkeplass(T.id) ? (T.slag == Slag::Legehytte ? TEXT("Working. Room for one more healer") : TEXT("Working. Room for more")) : TEXT("Working"); }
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
	if (S == Slag::Gruvehus) return; FLinearColor Tone; const FString T = Skogtekst(S, X, Y, Tone); Skilt(T, FVector2D(M.X, (Y + H) * R + 8.0 + 18.0 * Skiltskala()), Farge(Morkt)); // under hytta, for over står det som er galt med stedet
}
void ASkog::TegnHyttevarer(const Ting& T, FVector2D Fot, const FStil& S)
{
	// benken til høyre: midt på 35, 12 over fotpunktet og 30 bred
	const Arbeidsplass& A = *Bygd::Plassen(T.slag); FStil K = S; K.Skala = FVector2D(0.62, 0.62); const int32 N = FMath::Min(15, FMath::CeilToInt(15.0 * T.varer[A.vare] / Bygd.Rommer(T))); for (int32 I = 0; I < N; ++I) P->Figur(Varefigur[A.vare], Fot + FVector2D(35.0 + (I % 3 - 1) * 9.0 + (I / 3 % 2 ? 1.5 : -1.5), -12.0 - (I / 3) * 5.5), K);
	if (Bygd.VenterBud(T.id)) Bobler.Add({TEXT("!"), Fot + FVector2D(35, -58), Farge(Rodt), A.vare});
}

// ------------------------------------------------ panelet
void ASkog::TegnHyttepanel()
{
	const Ting* T = Hytta(); if (!T) return;
	const FBoks Boks = Hytteboks(); const FVector2D H = Boks.Sted; P->Panel(H - FVector2D(1.5, 1.5), Boks.Str + FVector2D(3, 3), Farge(Gull, 0.9f), 2.0); P->Panel(H, Boks.Str, Farge(Morkt), 0.0);
	if (!Bygd::Plassen(T->slag))
	{
		Paneltopp(Boks, Ord(Bygd.Navnet(*T)), Farge(Gull), FString(), nullptr, 0.0); P->Tekst(FString::Printf(TEXT("Room for %d of each"), Bygd.Rommer(*T)), H + FVector2D(12, 25), Farge(Krem)); TegnOppgradering(*T); return;
	}
	const Arbeidsplass& A = *Bygd::Plassen(T->slag); const FByggverk* V = Verket(T->slag); FLinearColor Tone; const FString Linje = Hyttelinje(*T, Tone); const int32 Niva = Bygd.Trinnet(T->id).nivaa; Paneltopp(Boks, (V ? FString(V->Navn) : Ord(A.navn)) + (Niva > 1 ? FString::Printf(TEXT(", level %d"), Niva) : FString()), Farge(Gull), FString(), nullptr, 0.0); P->Tekst(Linje, H + FVector2D(12, 25), Tone);

	// én plass per arbeider. En tom plass sier hva slags folk som mangler
	const std::vector<int> Hvem = Bygd.Arbeidere(T->id); const FYrke* Y = Yrke(A.jobb);
	for (int32 I = 0; I < Bygd.Folkeplass(T->id); ++I)
	{
		const FBoks K = Arbeiderboks(I); const Folk* F = I < static_cast<int32>(Hvem.size()) ? Bygd.Finn(Hvem[I]) : nullptr; const bool bO = F && K.Har(TilFlate(Mus)); P->Panel(K.Sted, K.Str, bO ? Farge(0x3a4f86) : Farge(Panelfarge, F ? 1.0f : 0.5f), 0.0);
		if (F) { Ansikt(*F, K.Sted + FVector2D(2, 2), 22, Farge(0x3a4f86)); P->Tekst(Ord(F->navn.c_str()), K.Sted + FVector2D(29, 8), Farge(Krem)); }
		else { if (Y) Ikon(Y->Ikon, K.Sted + FVector2D(13, 13), Y->Skala * 0.8, 0.5f); P->Tekst(TEXT("Open place"), K.Sted + FVector2D(29, 8), Svak); }
	}
	if (!Bygd::Tallene(T->slag, 1)) // disse har én utgave, og sitt eget innhold under plassene
	{
		const double Br = Boks.Str.X, Ho = Boks.Str.Y; if (T->slag == Slag::Gruvehus) TegnGruvepanel(*T, H); else if (T->slag == Slag::Smie) TegnSmiepanel(*T, H); else if (T->slag == Slag::Legehytte) TegnLegepanel(*T, H); else if (T->slag == Slag::Brygge) TegnBryggepanel(*T, H);
		else if (T->slag == Slag::Vakttaarn) { Ikon(TEXT("fakkel"), H + FVector2D(18, 85), 0.45); P->Tekst(TEXT("Guards watch at night. Torches"), H + FVector2D(32, 75), Svak); P->Tekst(TEXT("keep wolves away from the food"), H + FVector2D(32, 86), Svak); }
		P->Flate(H + FVector2D(10, Ho - 28), FVector2D(Br - 20, 1), Farge(0x3a4a78)); const FString Status = Hyttestatus(*T, Tone); P->Tekst(Status, H + FVector2D(10, Ho - 19), Tone); return;
	}
	const bool bFull = Bygd.VenterBud(T->id); const int32 N = T->varer[A.vare]; const double Y0 = Hyttetopp(*T) - 56.0; Ikon(Varefigur[A.vare], H + FVector2D(18, Y0 + 13), 0.8); P->Tekst(FString::Printf(TEXT("%d of %d"), N, Bygd.Rommer(*T)), H + FVector2D(32, Y0 + 4), bFull ? Daarlig : Farge(Krem));
	P->Flate(H + FVector2D(32, Y0 + 17), FVector2D(BR - 42, 3), Farge(0x3a4a78)); P->Flate(H + FVector2D(32, Y0 + 17), FVector2D((BR - 42) * FMath::Clamp(static_cast<double>(N) / Bygd.Rommer(*T), 0.0, 1.0), 3), bFull ? Farge(Rodt) : Farge(Gront));
	P->Flate(H + FVector2D(10, Y0 + 32), FVector2D(BR - 20, 1), Farge(0x3a4a78)); const FString Status = Hyttestatus(*T, Tone); P->Tekst(Status, H + FVector2D(10, Y0 + 40), Tone); TegnOppgradering(*T);
}

// ------------------------------------------------ nivåene
FString ASkog::Byggbildet(Slag S, int32 Nivaa, int32 Id) const { if (S == Slag::Lager) return FHusbilde::Lager(Id, Nivaa); const FString N = FString::Printf(TEXT("%s_%d"), Byggbilde(S), Nivaa); return P->Finnes(N) ? N : FString(Byggbilde(S)); }
double ASkog::Bygghoyde(const Ting& T) const { return P->Finn(Byggbildet(T.slag, Bygd.Trinnet(T.id).nivaa, T.id)).Fot.Y; }
void ASkog::TegnBygning(const Ting& T, FVector2D Fot, const FStil& S, bool bV, double Rist)
{
	const gard::Trinn& N = Bygd.Trinnet(T.id); P->Figur(*Byggbildet(T.slag, N.nivaa, T.id), bV, Fot, S); if (!N.bygger) return;
	// det nye reiser seg nedenfra foran det gamle, bak et stillas. Materialene ligger ved siden av til arbeidet begynner
	const FString Ny = Byggbildet(T.slag, N.nivaa + 1, T.id); const double Alt = Bygd.Trengs(T).arbeid, Gjort = Alt > 0.0 ? 1.0 - N.igjen / Alt : 0.0, Ho = P->Finn(Ny).Fot.Y; if (Gjort > 0.0) { FStil K = S; K.Topp = static_cast<float>(1.0 - Gjort); P->Figur(*Ny, bV, Fot + FVector2D(Rist * 0.2, 0), K); }
	const FLinearColor Tre = Gang(Farge(0xb88452), S.Tone), Kant = Gang(Farge(0x3c2434), S.Tone); const double Planke = FMath::Clamp(Ho * Gjort, 20.0, Ho - 4.0);
	for (const double X : {-52.0, 48.0}) { P->Flate(Fot + FVector2D(X - 1.0, -Ho - 1.0), FVector2D(6, Ho + 3.0), Kant); P->Flate(Fot + FVector2D(X, -Ho), FVector2D(4, Ho + 1.0), Tre); }
	P->Flate(Fot + FVector2D(-57, -Planke - 1.0), FVector2D(114, 6), Kant); P->Flate(Fot + FVector2D(-56, -Planke), FVector2D(112, 4), Tre);
	if (Gjort <= 0.0) { FStil K = S; K.Skala = FVector2D(0.8, 0.8); for (int32 I = 0; I < FMath::Min(8, (N.ved + 2) / 3); ++I) P->Figur(Varefigur[VED], Fot + FVector2D(-36.0 + I % 2 * 14.0, 2.0 - I / 2 * 5.0), K); for (int32 I = 0; I < FMath::Min(6, (N.stein + 2) / 3); ++I) P->Figur(Varefigur[STEIN], Fot + FVector2D(24.0 + I % 2 * 12.0, 2.0 - I / 2 * 6.0), K); }
}
void ASkog::TegnOppgradering(const Ting& T)
{
	const FVector2D H = Hytteboks().Sted + FVector2D(9.0, Hyttetopp(T)); const double Br = BR - 18.0; const gard::Trinn& N = Bygd.Trinnet(T.id); P->Flate(H + FVector2D(1, 0), FVector2D(Br - 2, 1), Farge(0x3a4a78));
	const Nivaa* Neste = Bygd::Tallene(T.slag, N.nivaa + 1); if (!Neste) { P->Tekst(Ord(Bygd::Tekst(Oppfeil::Hoyest)), H + FVector2D(Br * 0.5, 10), Farge(0x8ff0b4), 1.0, 0.5); return; }
	const FVector2D A = H + FVector2D(0, 8); const FString Navnet = Neste->navn[0] ? Ord(Neste->navn) : FString::Printf(TEXT("Level %d"), N.nivaa + 1);
	if (N.bygger) { const int32 Har[2] = {Bygd.Kommet(T, VED), Bygd.Kommet(T, STEIN)}; Tegnframdrift(Navnet, Bygd.Trengs(T), Har, N.igjen, A, Br); }
	else
	{
		const FString Bilde = Byggbildet(T.slag, N.nivaa + 1, T.id); const FVector2f M = P->Finn(Bilde).Storrelse; const FString Gir = Neste->folk ? FString::Printf(TEXT("Room for %d, %d workers"), Neste->rom, Neste->folk) : FString::Printf(TEXT("Room for %d of each"), Neste->rom);
		Tegnrad({husbygg::Del::Ingen, Navnet, Gir, true, *Bilde, FMath::Min(46.0 / FMath::Max(1.0, static_cast<double>(M.X)), 38.0 / FMath::Max(1.0, static_cast<double>(M.Y))), Neste->kost, Farge(0x8ff0b4)}, {A, FVector2D(Br, VALGH)}, false, false);
	}
	FLinearColor Tone = Svak; const FString Hjelp = Byggetid(N.bygger ? N.igjen : Neste->kost.arbeid, Tone); P->Tekst(Hjelp, A + FVector2D(2, (N.bygger ? GANGH : VALGH) + 6.0), Tone);
	const FBoks K = Oppknapp(); const bool bO = Dra == EDra::Ingen && K.Har(TilFlate(Mus)); P->Panel(K.Sted, K.Str, N.bygger ? Farge(bO ? 0xd84a40 : 0xb23a34) : Farge(bO ? 0x4fd08c : Gront), 0.0); P->Tekst(N.bygger ? TEXT("Stop work") : TEXT("Upgrade"), K.Sted + FVector2D(K.Str.X * 0.5, 6), FLinearColor::White, 1.0, 0.5);
}
