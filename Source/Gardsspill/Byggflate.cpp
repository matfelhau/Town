// Byggemenyen nederst til høyre: knappen, fanene og bygningene, både hvordan de tegnes og hva musa treffer.
// Bygningene kommer fra Byggverk i Tegnehjelp.h. En ny bygning er én ny linje der
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double RUTE = 82.0, FANEB = 56.0, FANER = 46.0, HODE = 30.0, FOT = 23.0; // en bygning, bredden på en fane, der fanene begynner, toppen med fanene, og setningen nederst
int32 Antall(int32 Fane) { int32 N = 0; for (const FByggverk& B : Byggverk) N += B.Fane == Fane; return N; } // en fane uten bygninger vises ikke
int32 Fanetall() { int32 N = 0; for (int32 I = 0; I < UE_ARRAY_COUNT(Byggfaner); ++I) N += Antall(I) > 0; return N; }
int32 PerLinje() { return FMath::Max(3, static_cast<int32>((FANER + Fanetall() * FANEB + 48.0 - 12.0) / RUTE)); } // menyen er så bred som fanene trenger
}

// ------------------------------------------------ hvor alt står
ASkog::FBoks ASkog::Byggknapp() const { return {FVector2D(Flatebredde() - MARG - 58.0, 540.0 - MARG - KH), FVector2D(58.0, KH)}; }
ASkog::FBoks ASkog::Byggmeny() const
{
	const int32 Linjer = FMath::Max(1, (Antall(Byggfane) + PerLinje() - 1) / PerLinje()); const FVector2D Str(FMath::Max(PerLinje() * RUTE + 12.0, FANER + Fanetall() * FANEB + 48.0), HODE + Linjer * (RUTE + 4.0) + FOT);
	return {FVector2D(Flatebredde() - MARG - Str.X, 540.0 - MARG - KH - 6.0 - Str.Y), Str};
}
ASkog::FBoks ASkog::Byggboks(int32 Nr) const
{
	const FBoks M = Byggmeny(); if (Nr == BYGGKNAPP) return Byggknapp();
	if (Nr < BYGGVERK) { int32 Foran = 0; for (int32 I = 0; I < Nr - BYGGFANE; ++I) Foran += Antall(I) > 0; return {M.Sted + FVector2D(FANER + Foran * FANEB, 5.0), FVector2D(FANEB - 4.0, 18.0)}; }
	int32 Foran = 0; for (int32 I = 0; I < Nr - BYGGVERK; ++I) Foran += Byggverk[I].Fane == Byggverk[Nr - BYGGVERK].Fane; return {M.Sted + FVector2D(8.0 + (Foran % PerLinje()) * RUTE, HODE + (Foran / PerLinje()) * (RUTE + 4.0)), FVector2D(RUTE - 4.0, RUTE)};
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
	else { Loft(Nr); bBaerer = Dra == EDra::Bygg; } // et klikk løfter bygningen, og neste klikk setter den ned
}
void ASkog::Loft(int32 Nr) { if (Folkets(Byggomraade(Byggverk[Nr - BYGGVERK].Slag))) { bNede = false; return; } Dra = EDra::Bygg; Verktoy = EVerktoy::Ingen; DraSlag = Byggverk[Nr - BYGGVERK].Slag; bBaerer = false; Valgt = 0; Apent = EPanel::Ingen; Lyd->Spill(ELyd::Loft); }

// ------------------------------------------------ tegningen
void ASkog::TegnByggflate()
{
	const int32 O = Dra == EDra::Ingen && !PanelUnder(Mus) ? ByggUnder(Mus) : -1; const bool bApen = Apent == EPanel::Bygg;
	const auto Passe = [this](const TCHAR* Navn, FVector2D M, double Br, double Ho) { const FFigur& F = P->Finn(Navn); Ikon(Navn, M, FMath::Min(Br / F.Storrelse.X, Ho / F.Storrelse.Y)); }; // så stor den kan være i ruten
	{ const FBoks K = Byggknapp(); const FVector2D H = K.Sted - FVector2D(0, O == BYGGKNAPP && !bApen ? 3 : 0); P->Panel(H, K.Str, bApen ? Farge(Gull) : O == BYGGKNAPP ? Farge(0x3a4f86) : Farge(Panelfarge, 0.97f), 2.0); Passe(TEXT("r_hammer"), H + FVector2D(29, 15), 28, 22); P->Tekst(TEXT("Build"), H + FVector2D(29, 29.5), bApen ? Farge(Morkt) : Farge(Krem), 1.0, 0.5, !bApen); }
	if (Dra == EDra::Bygg && bBaerer) Hint(TEXT("Click to place, hold Shift for more, right click to cancel"), Flatebredde() * 0.5);
	if (!bApen) return;

	const FBoks M = Byggmeny(); P->Panel(M.Sted, M.Str, Farge(Morkt, 0.94f), 2.0);
	Paneltopp(M, TEXT("Build"), Farge(Gull), FString(), TEXT("B"), 0.0); for (int32 I = 0; I < UE_ARRAY_COUNT(Byggfaner); ++I) if (Antall(I)) Tegnfane(Byggboks(BYGGFANE + I), Byggfaner[I].Navn, I == Byggfane, O == BYGGFANE + I);
	for (int32 I = 0; I < UE_ARRAY_COUNT(Byggverk); ++I) if (Byggverk[I].Fane == Byggfane)
	{
		const FByggverk& V = Byggverk[I]; const FBoks K = Byggboks(BYGGVERK + I); const bool bO = O == BYGGVERK + I; const double Mi = K.Str.X * 0.5; if (bO) P->Panel(K.Sted - FVector2D(1.5, 1.5), K.Str + FVector2D(3, 3), Farge(Gull), 0.0); P->Panel(K.Sted, K.Str, Farge(bO ? 0x3a4f86 : Panelfarge), 0.0);
		if (V.Slag == Slag::Brygge) FBryggeflate::TegnIkon(*P, K.Sted + FVector2D(Mi, 26), 0.42); // satt sammen av de samme bitene som i vannet
		else if (V.Ikon) { const FFigur& F = P->Finn(V.Ikon); FStil S; const double Q = FMath::Min(60.0 / F.Storrelse.X, 42.0 / F.Storrelse.Y); S.Skala = FVector2D(Q, Q); TegnBygning(V.Slag, false, K.Sted + FVector2D(Mi, 26) + FVector2D(F.Fot.X - F.Storrelse.X * 0.5, F.Fot.Y - F.Storrelse.Y * 0.5) * Q, S); }
		else for (int32 Q = 0; Q < 4; ++Q) { const FVector2D S = K.Sted + FVector2D(Mi - 9.5 + (Q % 2) * 19.0, 16.5 + (Q / 2) * 19.0); FStil A, B; A.Skala = FVector2D(0.6, 0.6); B.Skala = FVector2D(0.52, 0.52); P->Figur(P->Finn(FString::Printf(TEXT("jord_n%d"), Q % 2 + Q / 2 * 4)), S, A); P->Figur(Q % 3 ? TEXT("v_spire") : TEXT("v_kal"), S + FVector2D(0, 8), B); } // et jorde er flere ruter
		P->Tekst(V.Navn, K.Sted + FVector2D(Mi, 51), FLinearColor::White, 1.0, 0.5);
		// prisen, rød for det bygda ikke har nok av
		int32 Pris[2] = {}; Bygd::Pris(V.Slag, Pris[0], Pris[1]); const int32 N = (Pris[0] > 0) + (Pris[1] > 0); double X = K.Sted.X + Mi - N * 15.0; const double Y = K.Sted.Y + 65.0; if (!N) P->Tekst(TEXT("No cost"), FVector2D(K.Sted.X + Mi, Y), Farge(Gull), 1.0, 0.5);
		for (int32 W = 0; W < 2; ++W) if (Pris[W]) { Ikon(Varefigur[W], FVector2D(X + 7, Y + 4), 0.6); P->Tekst(FString::FromInt(Pris[W]), FVector2D(X + 16, Y), Bygd.Antall(static_cast<Vare>(W)) >= Pris[W] ? FLinearColor::White : Farge(0xff8a7c)); X += 30.0; }
	}
	P->Tekst(O >= BYGGVERK ? Byggverk[O - BYGGVERK].Nytte : TEXT("Click a building, then click where it goes"), M.Sted + FVector2D(M.Str.X * 0.5, M.Str.Y - 17), O >= BYGGVERK ? Farge(Krem) : Farge(0x8f9cc4), 1.0, 0.5);
}

// ------------------------------------------------ en byggeplass, og ruter som fjernes
namespace { constexpr double PB = 186.0, PTOPP = 28.0, PRAD = 22.0, PFOLK = 21.0; constexpr int32 PMAKS = 3; } // panelet over en byggeplass: bredden, toppen, en vare, en som kommer, og hvor mange av dem som vises
const Ting* ASkog::Plassen() const { const auto I = Bygd.ting.find(Plassvalgt); return Apent == EPanel::Plass && I != Bygd.ting.end() && I->second.slag == Slag::Tomt ? &I->second : nullptr; }
bool ASkog::Apneplass(FVector2D Skjerm)
{
	const FIntPoint Q = Rute(TilVerden(Skjerm)); const Ting* T = Bygd.Paa(Q.X, Q.Y); if (!T || T->slag != Slag::Tomt || (Apent == EPanel::Plass && Plassvalgt == T->id)) return false;
	Plassvalgt = T->id; Apne(EPanel::Plass); return true;
}
ASkog::FPlassfolk ASkog::Paavei(const Ting& T) const
{
	FPlassfolk Ut; for (const Folk& F : Bygd.folk)
	{
		const FString N(UTF8_TO_TCHAR(F.navn.c_str())); const auto Vare1 = [](int32 V) { for (const FVareslag& S : Varer) if (S.Vare == V) return FString(S.Navn).ToLower(); return FString(TEXT("materials")); };
		if (F.tilTomt == T.id) Ut.Add({F.id, N + (F.antall ? TEXT(" is bringing ") + Vare1(F.vare) : TEXT(" is fetching ") + Vare1(F.plan.vare))});
		else if (F.plan.gjor == Gjor::Arbeid && F.plan.jobb == Jobb::Bygg && F.plan.maal == T.id) Ut.Add({F.id, N + (F.plan.begynt ? TEXT(" is building") : TEXT(" is coming to build"))});
	}
	return Ut;
}
namespace
{
FString Plasstittel(const Ting& T, const int32 (&Pris)[2])
{
	FString Navnet; for (const FByggverk& V : Byggverk) if (V.Slag == T.blir) Navnet = V.Navn; if (const Arbeidsplass* A = Bygd::Plassen(T.blir); A && Navnet.IsEmpty()) Navnet = UTF8_TO_TCHAR(A->navn);
	const bool bVed = T.varer[VED] < Pris[0], bStein = T.varer[STEIN] < Pris[1]; return Navnet + (bVed && bStein ? TEXT(", needs wood and stone") : bVed ? TEXT(", needs wood") : bStein ? TEXT(", needs stone") : TEXT(", ready to build"));
}
}
ASkog::FBoks ASkog::Plassboks() const
{
	const Ting* T = Plassen(); if (!T) return {}; int32 Pris[2] = {}; { const husbygg::Kost K1 = Bygd.Trengs(*T); Pris[0] = K1.ved; Pris[1] = K1.stein; }
	const FVector2D Str(FMath::Max(PB, P->Bredde(Plasstittel(*T, Pris)) + 44.0), PTOPP + ((Pris[0] > 0) + (Pris[1] > 0)) * PRAD + FMath::Clamp(Paavei(*T).Num(), 1, PMAKS) * PFOLK + 27.0), Hjorne = FraVerden(FVector2D(T->x + T->b, T->y) * R), Motsatt = FraVerden(FVector2D(T->x, T->y) * R); double X = Hjorne.X + 8.0; if (X + Str.X > Flatebredde() - MARG) X = Motsatt.X - 8.0 - Str.X; // til venstre når det ikke er plass til høyre
	FBoks Ut{FVector2D(FMath::Clamp(X, MARG, Flatebredde() - MARG - Str.X), FMath::Clamp(Hjorne.Y, TOPP + 30.0, 540.0 - MARG - KH - 8.0 - Str.Y)), Str};
	if (Vinterpanel() && Ut.Treffer(Vinterboks())) { Ut.Sted.X = FMath::Max(MARG, Motsatt.X - 8.0 - Str.X); if (Ut.Treffer(Vinterboks())) Ut.Sted.X = FMath::Max(MARG, Vintersted().X - 8.0 - Str.X); } // aldri over mat og ved
	return Ut;
}
ASkog::FBoks ASkog::Plassknapp() const { const FBoks B = Plassboks(); return {B.Sted + FVector2D(B.Str.X - 64.0, B.Str.Y - 24.0), FVector2D(56.0, 18.0)}; }
bool ASkog::PlassUnder(FVector2D Skjerm) const { return Plassen() && Plassboks().Har(TilFlate(Skjerm)); }
bool ASkog::Fjern(FVector2D Skjerm)
{
	const FIntPoint Q = Rute(TilVerden(Skjerm)); const Ting* T = Bygd.Paa(Q.X, Q.Y); if (!T) return false;
	if ((T->slag == Slag::Aaker || T->slag == Slag::Tomt || T->slag == Slag::Fakkel) && Folkets(Byggomraade(T->slag))) return false;
	if (T->slag == Slag::Aaker && T->saadd && !(Fjernes == T->id && Fjerntid > 0.0)) { Fjernes = T->id; Fjerntid = 4.0; Lyd->Spill(ELyd::Klikk); return false; } // noe vokser her, så det må klikkes en gang til
	Fjerntid = 0.0; return Bygd.Fjern(T->id);
}
void ASkog::TegnPlass()
{
	if (const auto I = Bygd.ting.find(Fjernes); Fjerntid > 0.0 && I != Bygd.ting.end() && I->second.slag == Slag::Aaker)
	{
		const Ting& T = I->second; const FVector2D A = FraVerden(FVector2D(T.x, T.y) * R), S = FraVerden(FVector2D(T.x + T.b, T.y + T.h) * R) - A; P->Flate(A, S, Farge(Rodt, 0.4f)); for (const double Y : {0.0, S.Y - 2.0}) P->Flate(A + FVector2D(0, Y), FVector2D(S.X, 2), Farge(Rodt)); for (const double X : {0.0, S.X - 2.0}) P->Flate(A + FVector2D(X, 0), FVector2D(2, S.Y), Farge(Rodt));
		Hint(T.mengde >= Bygd.Moden(T) ? TEXT("Ready to harvest! Right click again to remove") : TEXT("Something grows here. Right click again to remove"), A.X + S.X * 0.5, 0.0, FMath::Min(A.Y + S.Y + 6.0, 540.0 - MARG - KH - 27.0));
	}
	const Ting* T = Plassen(); if (!T) return;
	const FBoks B = Plassboks(); int32 Pris[2] = {}; { const husbygg::Kost K1 = Bygd.Trengs(*T); Pris[0] = K1.ved; Pris[1] = K1.stein; }
	const FPlassfolk Folk1 = Paavei(*T); const bool bVed = T->varer[VED] < Pris[0], bStein = T->varer[STEIN] < Pris[1]; bool bBygger = false; for (const Folk& F : Bygd.folk) bBygger |= !F.barn && F.jobb == Jobb::Bygg;
	P->Panel(B.Sted, B.Str, Farge(Morkt, 0.94f), 2.0); Paneltopp(B, Plasstittel(*T, Pris), Farge(Gull), FString(), nullptr, 0.0); double Y = PTOPP;
	for (int32 V = 0; V < 2; ++V) if (Pris[V])
	{
		const int32 Har = FMath::Min(T->varer[V], Pris[V]); const FLinearColor C = Farge(Har == Pris[V] ? 0x8ff0b4 : Gull); const FVector2D H = B.Sted + FVector2D(0, Y); Ikon(Varefigur[V], H + FVector2D(18, 9), 0.8);
		P->Tekst(V ? TEXT("Stone") : TEXT("Wood"), H + FVector2D(33, 4), Farge(Krem)); P->Tekst(FString::Printf(TEXT("%d / %d"), Har, Pris[V]), H + FVector2D(B.Str.X - 10, 4), C, 1.0, 1.0); P->Flate(H + FVector2D(33, 15), FVector2D(B.Str.X - 43, 2), Farge(0x3a4a78)); P->Flate(H + FVector2D(33, 15), FVector2D((B.Str.X - 43) * Har / Pris[V], 2), C); Y += PRAD;
	}
	if (Folk1.IsEmpty()) P->Tekst(bBygger ? TEXT("Nobody is on the way") : TEXT("Nobody is a builder yet"), B.Sted + FVector2D(10, Y + 6), Farge(0xff8a7c));
	for (int32 I = 0; I < FMath::Min(PMAKS, Folk1.Num()); ++I) { const FVector2D H = B.Sted + FVector2D(10, Y + I * PFOLK); if (const Folk* A = Bygd.Finn(Folk1[I].Key)) Ansikt(*A, H, 18, Farge(0x3f5590)); P->Tekst(Folk1[I].Value, H + FVector2D(24, 6), FLinearColor::White); }
	if (Folk1.Num() > PMAKS) P->Tekst(FString::Printf(TEXT("+%d more"), Folk1.Num() - PMAKS), B.Sted + FVector2D(10, B.Str.Y - 19), Farge(0x8f9cc4));
	const FBoks K = Plassknapp(); const bool bO = Dra == EDra::Ingen && K.Har(TilFlate(Mus)); P->Panel(K.Sted, K.Str, Farge(bO ? 0xd84a40 : 0xb23a34), 0.0); P->Tekst(TEXT("Remove"), K.Sted + FVector2D(K.Str.X * 0.5, 5), FLinearColor::White, 1.0, 0.5);
}
