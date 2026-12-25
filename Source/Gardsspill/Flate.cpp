// Alt som ligger oppå verdenen: knapper, paneler, beskjeder, mål og åpningen, både hvordan det tegnes og hva musa treffer
#include "Tegnehjelp.h"
#include "Utvikler.h"

using namespace gard;
using namespace tegning;

void ASkog::TegnFlate()
{
	const double B = P->Vindu.X / (P->Vindu.Y / 540.0); const FLinearColor Bunn = Farge(Morkt, 0.88f), Svak = Farge(0x8f9cc4);
	for (int32 I = 0; I < 6; ++I) { const FLinearColor V(0.02f, 0.03f, 0.10f, 0.018f); const double D = 10.0 * (6 - I); P->Flate(FVector2D(0, 0), FVector2D(D, 540), V); P->Flate(FVector2D(B - D, 0), FVector2D(D, 540), V); P->Flate(FVector2D(0, 0), FVector2D(B, D * 0.7), V); P->Flate(FVector2D(0, 540 - D), FVector2D(B, D), V); }

	const auto Rekker = [](int32 Har, int32 Mangler) { return !Mangler ? Farge(0x8ff0b4) : Har >= Mangler ? Farge(Gull) : Farge(0xff8a7c); }; // grønt når det rekker vinteren ut, gult når minst halvparten er på plass

	// øverst til venstre: varene og målet i samme panel
	int32 F = 0, T = 1; const FString Ml = Mal(F, T); TegnVarer(Ml, FString::Printf(TEXT("%d/%d"), FMath::Max(0, F), T), static_cast<double>(F) / FMath::Max(1, T));

	// øverst til høyre: dagen, døgnet og farten, og på linjen under hvor lenge maten og veden varer
	{
		static const TCHAR* Tegn[] = {TEXT("t_vaar"), TEXT("t_sommer"), TEXT("t_host"), TEXT("t_vinter")}; const FForraad Fo = Forraad(); const auto Dager = [](int32 N, const TCHAR* En, const TCHAR* Mange) { return FString::Printf(TEXT("%d %s"), N, N == 1 ? En : Mange); };
		const FString Dag = FString::Printf(TEXT("Day %d"), Bygd.Dag()), Aarstekst = Fo.bVinter ? TEXT("Winter: ") + Dager(Fo.Dager, TEXT("day left"), TEXT("days left")) : TEXT("Winter in ") + Dager(Bygd.DagerTilVinter(), TEXT("day"), TEXT("days"));
		const auto Varer1 = [&](const TCHAR* Hva, int32 N, const TCHAR* En, const TCHAR* Mange) { return FString(Hva) + (N ? Dager(N, En, Mange) : FString(TEXT("under 1 ")) + En); }; const FString Mt = Varer1(TEXT("Food: "), Fo.Mat / Fo.MatPerDag, TEXT("day"), TEXT("days")), Vt = Varer1(TEXT("Firewood: "), Fo.Ved / Fo.VedPerNatt, TEXT("night"), TEXT("nights"));
		const double Ab = P->Bredde(Aarstekst), Db = P->Bredde(Dag) + Ab + 32.0, Smaa = P->Bredde(Mt) + P->Bredde(Vt) + 88.0, Alt = FMath::Max(Smaa, Db + 40.0 + 3 * KNAPP + 32.0), X = B - MARG - Alt, Dg = static_cast<double>(Bygd.tikk % DOGN) / DOGN; Hoyre = Alt; P->Panel(FVector2D(X, MARG), FVector2D(Alt, DAGH), Bunn, 2.0); P->Tekst(Dag, FVector2D(X + 10, MARG + 7), FLinearColor::White);
		{ FStil S; S.Skala = FVector2D(0.7, 0.7); P->Figur(Tegn[static_cast<int32>(Bygd.Tid())], FVector2D(X + Db - Ab - 1.0, MARG + 12), S); P->Tekst(Aarstekst, FVector2D(X + 10 + Db - Ab, MARG + 7), Fo.bVinter || Bygd.DagerTilVinter() <= AARSDAGER ? Farge(0xcfe6ff) : Svak); }
		const double Bx = X + Db + 19.0; P->Flate(FVector2D(Bx, MARG + 11), FVector2D(40, 2), Farge(0x4a5c90)); P->Flate(FVector2D(Bx + 40.0 * NATT / DOGN, MARG + 11), FVector2D(40.0 * (DOGN - NATT) / DOGN, 2), Farge(0x7d4cc0)); P->Flate(FVector2D(Bx - 2.5 + 40 * Dg, MARG + 9.5), FVector2D(5, 5), Bygd.Natt() ? Farge(0xdfe8ff) : Farge(Gull));
		for (int32 I = 0; I < 3; ++I) { const bool bPaa = (I == 0 && Fart == 0) || (I == 1 && Fart == 1) || (I == 2 && Fart > 1); const FVector2D H = Fartsted(I) + FVector2D(0, 7); const FLinearColor C = bPaa ? Farge(Gull) : KnappUnder(Mus) == I ? FLinearColor::White : Svak; if (I == 0) { P->Flate(H + FVector2D(6, 0), FVector2D(3, 10), C); P->Flate(H + FVector2D(11, 0), FVector2D(3, 10), C); } else for (int32 K = 0; K < I; ++K) for (int32 J = 0; J < 5; ++J) P->Flate(H + FVector2D((I == 1 ? 7 : 4) + K * 6 + J, J), FVector2D(1, 10 - J * 2), C); }
		const double Y = MARG + TOPP, Vx = X + 38.0 + P->Bredde(Mt); const bool bApen = Vinterpanel(), bVedhaster = Bygd.Tid() == Aarstid::Host || Fo.bVinter; /* om våren og sommeren er det lenge til veden trengs */ P->Flate(FVector2D(X + 10, Y), FVector2D(Alt - 20, 1), Farge(0x3a4a78, 0.7f)); Ikon(TEXT("r_kurv"), FVector2D(X + 17, Y + 10), 0.45); P->Tekst(Mt, FVector2D(X + 28, Y + 6), Rekker(Fo.Mat, Fo.ManglerMat)); Ikon(TEXT("i_0"), FVector2D(Vx + 8, Y + 10), 0.7); P->Tekst(Vt, FVector2D(Vx + 20, Y + 6), bVedhaster ? Rekker(Fo.Ved, Fo.ManglerVed) : Farge(Krem));
		for (int32 I = 0; I < 4; ++I) P->Flate(FVector2D(X + Alt - 18.0 + I, Y + (bApen ? 12.0 - I : 9.0 + I)), FVector2D(8.0 - 2 * I, 1), Dra == EDra::Ingen && DagUnder(Mus) ? FLinearColor::White : Svak);
	}

	// det viktigste å gjøre nå, og matrasjonene. Hvor lenge maten og veden varer, står allerede på linjen over
	if (Vinterpanel()) { const FVector2D H = Vintersted(); P->Panel(H, FVector2D(VB, VH + Rasjonh), Farge(Morkt, 0.94f), 2.0); Paneltopp(Vinterboks(), TEXT("Food and firewood"), Farge(Gull), FString(), nullptr, 0.0); P->Tekst(Raad(Forraad()), H + FVector2D(12, 29), Farge(Krem)); TegnRasjoner(); }

	TegnSaker(); TegnFolkeflate();

	TegnKnapper(); TegnKrig(); TegnByknapp();
	if (Apent == EPanel::Tall) TegnTall();
	if (Apent == EPanel::Byen) { TegnByen(); return; } // dekker alt
	TegnNytt(); TegnAand();

	if (Stortre()) return; // slekten dekker resten
	TegnHyttepanel();
	TegnSkolepanel(); TegnKropanel(); TegnAakerpanel(); TegnVerktoyflate(); TegnByggflate();
	TegnPlass(); TegnHuspanel(); TegnJobbpanel(); TegnPeking(); TegnFilmlinje();
	if (const int32 Nr = Dra == EDra::Ingen ? KnappUnder(Mus) : -1; Nr >= 0 && Nr < 3) { static const TCHAR* Ord[] = {TEXT("Pause (Space)"), TEXT("Normal speed"), TEXT("Fast (4x)")}; Hint(Ord[Nr], Fartsted(Nr).X + KNAPP * 0.5, 0.0, MARG + DAGH + 5.0); }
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

void ASkog::Boble(const FString& Ord, FVector2D Over, FLinearColor Tone, int32 Ikon, double Skala)
{
	const double Ib = Ikon >= 0 ? 15.0 : 0.0, B = P->Bredde(Ord) + 10.0 + Ib; const FVector2D H(Skala == 1.0 ? FMath::RoundToDouble(Over.X - B * 0.5) : Over.X - B * 0.5 * Skala, Over.Y - 18.0 * Skala); const bool bLys = Tone.R + Tone.G + Tone.B > 2.0f;
	P->Panel(H, FVector2D(FMath::Max(B, 16.0), 16.0) * Skala, Tone, 1.5 * Skala); P->Flate(Over - FVector2D(2, 2) * Skala, FVector2D(4, 2) * Skala, Tone); P->Flate(Over - FVector2D(1, 0) * Skala, FVector2D(2, 1.5) * Skala, Tone);
	if (Ikon >= 0) { FStil S; S.Skala = FVector2D(0.6, 0.6); if (Ikon < KALDT) P->Figur(Varefigur[Ikon], H + FVector2D(11.0, 12.5), S); else if (Ikon == HJERTE) Hjerte(H + FVector2D(11.0, 8.0), 1.0); else P->Figur(Ikon == KALDT ? TEXT("t_kald") : TEXT("t_vinter"), H + FVector2D(Ord.IsEmpty() ? 12.5 : 11.0, 8.0), S); } // tegnene har midten som fotpunkt
	P->Tekst(Ord, H + FVector2D(B < 16.0 ? (16.0 - P->Bredde(Ord)) * 0.5 : 5.0 + Ib, 2.0) * Skala, bLys ? Farge(0x22264a) : FLinearColor::White, Skala, 0.0, !bLys);
}
void ASkog::Skilt(const FString& Ord, FVector2D Over, FLinearColor Tone)
{
	const double B = FMath::Max(P->Bredde(Ord) + 10.0, 16.0) * 0.5; FVector2D F = FraVerden(Over); F.X = FMath::Clamp(F.X, MARG + B, FMath::Max(MARG + B, Flatebredde() - MARG - B)); F.Y = FMath::Clamp(F.Y, MARG + DAGH + 24.0, 540.0 - MARG - KH - 32.0); // under dagen, og over hjelpen nederst
	Sisteskilt = {F - FVector2D(B, 18.0), FVector2D(B * 2.0, 16.0)}; Boble(Ord, TilVerden(F * Flateskala()), Tone, -1, Skiltskala());
}

// et lite hjerte av sju ganger seks prikker
void ASkog::Hjerte(FVector2D M, double S)
{
	static const struct { double X, Y, B; } Rad[] = {{1, 0, 2}, {4, 0, 2}, {0, 1, 7}, {0, 2, 7}, {1, 3, 5}, {2, 4, 3}, {3, 5, 1}};
	for (int32 I = 0; I < 2; ++I) for (const auto& Q : Rad) P->Flate(M + FVector2D(Q.X - 3.5 - (I ? 0 : 1), Q.Y - 3.0 - (I ? 0 : 1)) * S, FVector2D(Q.B + (I ? 0 : 2), I ? 1 : 3) * S, I ? Farge(0xff5f86) : Farge(0x3a1230));
	P->Flate(M + FVector2D(-2.5, -2.0) * S, FVector2D(S, S), Farge(0xffd0dc));
}

bool ASkog::PaaFlate(FVector2D Skjerm) const
{
	const FVector2D F = TilFlate(Skjerm); if (bMeny || Apent == EPanel::Byen || Krigsflate(Skjerm) || (Nabotegning.Apent() && Skjerm == Mus && Nabotegning.Over(Nabosyn)) || PanelUnder(Skjerm) || HyttepanelUnder(Skjerm) || SkolepanelUnder(Skjerm) || KropanelUnder(Skjerm) || AakerpanelUnder(Skjerm) || HuspanelUnder(Skjerm) || KortUnder(Skjerm) || FolkeknappUnder(Skjerm) >= 0 || ListeUnder(Skjerm) || ByggUnder(Skjerm) >= 0 || VerktoyUnder(Skjerm) >= 0 || ByggmenyUnder(Skjerm) || VaremenyUnder(Skjerm) || PlassUnder(Skjerm) || (Apent == EPanel::Stille && Stilleboks().Har(F)) || KnappUnder(Skjerm) >= 0 || MeldingUnder(Skjerm) || (Apent == EPanel::Nytt && Nyttboks().Har(F)) || (Apent == EPanel::Aand && Aandboks().Har(F)) || SakUnder(Skjerm) >= 0 || (Apent == EPanel::Tall && Tallboks().Har(F)) || (Utvikler && Utvikler->Over(Skjerm))) return true;
	return (F.X < MARG + Venstre.X && F.Y < MARG + Venstre.Y) || (F.X > Flatebredde() - MARG - Hoyre && F.Y < MARG + DAGH) || (Vinterpanel() && F.X > Vintersted().X && F.Y < Vintersted().Y + VH + Rasjonh);
}

int32 ASkog::KnappUnder(FVector2D Skjerm) const // 0 pause, 1 vanlig, 2 fort, 4 byoversikten, 5 statistikken, 6 de andre byene, 7 kartet, 8 det som har skjedd, 9 tegnene fra ånden, 10 til 14 det folk blir bedt om når noen angriper, 15 merket som viser hvor de er. Knappene i menyen ligger i Meny.cpp
{
	const FVector2D F = TilFlate(Skjerm); if (bMeny) return -1;
	for (int32 I = 0; I < 3; ++I) { const FVector2D D = F - Fartsted(I); if (D.X >= 0.0 && D.X < KNAPP && D.Y >= -4.0 && D.Y < TOPP + 4.0) return I; }
	if (Tallikon().Har(F)) return 5; if (Kartikon().Har(F)) return 7; if (Nyttikon().Har(F)) return 8; if (Oversiktikon().Har(F)) return 4;
	if (!Bygd.utland.byer.empty() && Byikon().Har(F)) return 6; if (!Bygd.utland.byer.empty() && Aandikon().Har(F)) return 9;
	if (Krigsflate(Skjerm)) for (int32 I = 0; I < 5; ++I) if ((!Slagute() || I == 4) && Ordreknapp(I).Har(F)) return 10 + I;
	if (Slaget) { FBoks M; FVector2D V; int32 N = 0; if (Fiendene(M, V, N) && M.Har(F)) return 15; }
	return -1;
}

void ASkog::Knapp(int32 Nr)
{
	if (Nr == 6) { Byknapp(); return; } if (Nr == 9) { Aapneaand(); return; }
	if (Nr == 15) { FBoks M; int32 N = 0; Lyd->Spill(ELyd::Klikk); FVector2D V; if (Fiendene(M, V, N)) Kameramal = V; return; }
	if (Nr >= 10 && Slagute()) { Lyd->Spill(ELyd::Klikk); Kameramal = Serslaget() ? Hjem() : Slagmidt(); return; }
	if (Nr >= 10) { Lyd->Spill(ELyd::Klikk); Bygd.GiOrdre(static_cast<herjing::Ordre>(Nr - 10)); return; }
	if (Nr != 7) Lyd->Spill(ELyd::Klikk); if (Nr < 3) Fart = Nr == 0 ? 0 : Nr == 1 ? 1 : 4; else if (Nr == 4) { Bysett = -1.0; Apne(Apent == EPanel::Byen ? EPanel::Ingen : EPanel::Byen); } else if (Nr == 5) Apne(Apent == EPanel::Tall ? EPanel::Ingen : EPanel::Tall); else if (Nr == 7) Aapnekart(!bKart); else if (Nr == 8) Apne(Apent == EPanel::Nytt ? EPanel::Ingen : EPanel::Nytt);
}

int32 ASkog::VinterIgjen()
{
	const int32 For = Bygd.tikk; int32 N = 0; for (; N < Bygd.Vinterdager() && Bygd.Tid() == Aarstid::Vinter; ++N) Bygd.tikk += DOGN; // spør reglene om dagene framover
	Bygd.tikk = For; return N;
}

ASkog::FForraad ASkog::Forraad()
{
	const int32 Igjen = VinterIgjen(), T = Bygd.tikk % DOGN; FForraad F; F.bVinter = Igjen > 0; F.Dager = F.bVinter ? Igjen : Bygd.Vinterdager();
	F.Mat = Bygd.Mat(); F.Ved = Bygd.Antall(VED); F.MatPerDag = FMath::Max(1, Bygd.MatPerDag()); F.VedPerNatt = FMath::Max(1, Bygd.VedPerNatt());
	// det som alt er gått av dagen og natten, trengs det ikke noe til
	const double D = F.Dager - (F.bVinter ? static_cast<double>(T) / DOGN : 0.0), N = F.Dager - (F.bVinter ? FMath::Max(0.0, static_cast<double>(T - NATT) / (DOGN - NATT)) : 0.0);
	F.ManglerMat = FMath::Max(0, FMath::CeilToInt(D * F.MatPerDag) - F.Mat); F.ManglerVed = FMath::Max(0, FMath::CeilToInt(N * F.VedPerNatt) - F.Ved); return F;
}

FString ASkog::Raad(const FForraad& F)
{
	if (!F.bVinter && F.Mat < F.MatPerDag) return FString::Printf(TEXT("Fish or harvest %d food today"), F.MatPerDag - F.Mat);
	// det som rekker kortest, kommer først
	if (F.ManglerVed && (!F.ManglerMat || F.Ved * F.MatPerDag <= F.Mat * F.VedPerNatt))
		return !F.bVinter ? FString::Printf(TEXT("Store %d more wood by winter"), F.ManglerVed) : F.Ved < F.VedPerNatt && !Bygd.Natt() ? FString::Printf(TEXT("Chop %d more wood today"), F.VedPerNatt - F.Ved) : FString::Printf(TEXT("Chop %d more wood"), F.ManglerVed);
	if (const std::string S = Bygd.Matvarsel(); !S.empty()) return UTF8_TO_TCHAR(S.c_str());
	if (F.ManglerMat) return F.bVinter ? FString::Printf(TEXT("Catch %d more fish"), F.ManglerMat) : FString::Printf(TEXT("Store %d more food by winter"), F.ManglerMat);
	for (const Folk& A : Bygd.folk) if (A.grunn == Grunn::ForKaldt) return FString::Printf(TEXT("Give %s a winter job"), UTF8_TO_TCHAR(A.navn.c_str()));
	return F.bVinter ? TEXT("Enough to last the winter") : TEXT("Ready for winter");
}

bool ASkog::Forraadhaster() const { return Bygd.Mat() < Bygd.MatPerDag() || (Bygd.DagerTilVinter() <= AARSDAGER && Bygd.Antall(VED) < Bygd.VedPerNatt()); } // veden haster først når vinteren er nær
bool ASkog::Vinterpanel() const
{
	if (Apent == EPanel::Hus || Apent == EPanel::Aand) return false; // de står på samme sted. Mat og ved under dagen sier fortsatt fra
	if (Apent == EPanel::Tall || Apent == EPanel::Byen) return false; // statistikken ligger der, og viser det samme
	if (bKart || Nabotegning.Midt()) return false; // kartet og sidene om de andre byene dekker halve panelet, og resten ville stukket fram bak dem
	if (Apent == EPanel::Folk && !Kortrad() && Folkeliste().Boks.Treffer(Vinterboks())) return false; // i et smalt vindu når listen helt bort dit
	if (Apent == EPanel::Folk && Flere.Num() > 1 && FBoks{Panelsted, Panelmaal()}.Treffer(Vinterboks())) return false; // og når jobbene for flere står der
	return Apent == EPanel::Forraad || (!bForraadbort && Forraadhaster());
}

// Målene leder spilleren gjennom starten. De ser bare på hva som faktisk er gjort
const Folk* ASkog::Flinkest(Jobb J) const { const Folk* B = nullptr; for (const Folk& F : Bygd.folk) if (!F.barn && (!B || Dyktig(F, J) > Dyktig(*B, J))) B = &F; return B; }
FString ASkog::Mal(int32& Ferdig, int32& Trengs)
{
	const int32 Aakre = static_cast<int32>(Bygd.Alle(Slag::Aaker).size()), Hus = static_cast<int32>(Bygd.Alle(Slag::Hus).size()); int32 Saadd = 0; for (const int Id : Bygd.Alle(Slag::Aaker)) Saadd += Bygd.ting.at(Id).saadd;
	const auto Gi = [&](int64 A, int32 B, const FString& S) { Ferdig = static_cast<int32>(FMath::Min<int64>(A, B)); Trengs = B; return S; };
	const auto Best = [this](Jobb J) { const Folk* B = Flinkest(J); return B ? FString(UTF8_TO_TCHAR(B->navn.c_str())) : FString(TEXT("someone")); }; // den flinkeste nevnes med navn
	switch (Bygd.maalnr)
	{
	case 0: return Gi(Bygd.laget[VED] - tall::START_VED, 12, TEXT("Click ") + Best(Jobb::Hogg) + TEXT(", then click a tree"));
	case 1: return Gi(Aakre, 6, TEXT("Build a Field on open ground"));
	case 2: return Gi(FMath::Max<int64>(Saadd, (Bygd.laget[KAAL] - tall::START_KAAL)), 6, TEXT("Click ") + Best(Jobb::Dyrk) + TEXT(", then the field"));
	case 3: return Gi(Bygd.laget[STEIN], 6, TEXT("Click someone, then a rock"));
	case 4: return Gi(Hus, 1, TEXT("Place a House, then click ") + Best(Jobb::Bygg) + TEXT(" and the site"));
	case 5: return Gi(Bygd.laget[FISK], 6, TEXT("Clear a path to water, then let ") + Best(Jobb::Fiske) + TEXT(" fish"));
	case 6: return Gi(Bygd.Tid() >= Aarstid::Host || Bygd.Aar() > 1 ? 6 : static_cast<int32>(Bygd.folk.size()), 6, TEXT("Spare beds and food bring new people")); // om høsten er det vinteren som gjelder
	case 7: { const FForraad F = Forraad(); const int32 M = F.Dager * F.MatPerDag, V = F.Dager * F.VedPerNatt; return Gi(F.bVinter || Bygd.Aar() > 1 ? M + V : FMath::Min(F.Mat, M) + FMath::Min(F.Ved, V), M + V, TEXT("Store food and wood for winter")); } // blir tidligst ferdig om høsten, se MalVenter
	case 8: return Gi(Bygd.Aar() > 1 ? Bygd.Vinterdager() : Bygd.Tid() == Aarstid::Vinter ? Bygd.Vinterdager() - VinterIgjen() : 0, Bygd.Vinterdager(), TEXT("Survive the winter"));
	case 9: return Gi(static_cast<int32>(Bygd.folk.size()), 12, TEXT("Grow into a town"));
	default: // etter det er målene retninger for byen, se Kjerne/Bymaal.h
	{
		int32 Nr = Bygd.maalnr - bymaal::FORST; const auto Se = [&] { if (Bymaalet.Nr != Nr || Bymaalet.Tikk != Bygd.tikk / 30) Bymaalet = {Nr, Bygd.tikk / 30, bymaal::Se(Bygd, Nr)}; }; // telles ikke på nytt i hvert bilde
		Se(); if (!Bymaalet.Naa.gjelder) { Nr = bymaal::Neste(Bygd, Nr); Bygd.maalnr = bymaal::FORST + Nr; if (Nr == bymaal::ANTALL) { Ferdig = 0; Trengs = 1; return FString(); } Se(); }
		return Gi(Bymaalet.Naa.har, Bymaalet.Naa.av, UTF8_TO_TCHAR(bymaal::Tekst(Nr)));
	}
	}
}
