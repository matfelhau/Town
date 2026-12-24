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
		static const TCHAR* Tegn[] = {TEXT("t_vaar"), TEXT("t_sommer"), TEXT("t_host"), TEXT("t_vinter")}; const FForraad Fo = Forraad(); const auto Dager = [](int32 N, const TCHAR* En, const TCHAR* Flere) { return FString::Printf(TEXT("%d %s"), N, N == 1 ? En : Flere); };
		const FString Dag = FString::Printf(TEXT("Day %d"), Bygd.Dag()), Aarstekst = Fo.bVinter ? TEXT("Winter: ") + Dager(Fo.Dager, TEXT("day left"), TEXT("days left")) : TEXT("Winter in ") + Dager(Bygd.DagerTilVinter(), TEXT("day"), TEXT("days"));
		const auto Varer1 = [&](const TCHAR* Hva, int32 N, const TCHAR* En, const TCHAR* Flere) { return FString(Hva) + (N ? Dager(N, En, Flere) : FString(TEXT("under 1 ")) + En); }; const FString Mt = Varer1(TEXT("Food: "), Fo.Mat / Fo.MatPerDag, TEXT("day"), TEXT("days")), Vt = Varer1(TEXT("Firewood: "), Fo.Ved / Fo.VedPerNatt, TEXT("night"), TEXT("nights"));
		const double Ab = P->Bredde(Aarstekst), Db = P->Bredde(Dag) + Ab + 32.0, Smaa = P->Bredde(Mt) + P->Bredde(Vt) + 88.0, Alt = FMath::Max(Smaa, Db + 40.0 + 3 * KNAPP + 32.0), X = B - MARG - Alt, Dg = static_cast<double>(Bygd.tikk % DOGN) / DOGN; Hoyre = Alt; P->Panel(FVector2D(X, MARG), FVector2D(Alt, DAGH), Bunn, 2.0); P->Tekst(Dag, FVector2D(X + 10, MARG + 7), FLinearColor::White);
		{ FStil S; S.Skala = FVector2D(0.7, 0.7); P->Figur(Tegn[static_cast<int32>(Bygd.Tid())], FVector2D(X + Db - Ab - 1.0, MARG + 12), S); P->Tekst(Aarstekst, FVector2D(X + 10 + Db - Ab, MARG + 7), Fo.bVinter || Bygd.DagerTilVinter() <= AARSDAGER ? Farge(0xcfe6ff) : Svak); }
		const double Bx = X + Db + 19.0; P->Flate(FVector2D(Bx, MARG + 11), FVector2D(40, 2), Farge(0x4a5c90)); P->Flate(FVector2D(Bx + 40.0 * NATT / DOGN, MARG + 11), FVector2D(40.0 * (DOGN - NATT) / DOGN, 2), Farge(0x7d4cc0)); P->Flate(FVector2D(Bx - 2.5 + 40 * Dg, MARG + 9.5), FVector2D(5, 5), Bygd.Natt() ? Farge(0xdfe8ff) : Farge(Gull));
		for (int32 I = 0; I < 3; ++I) { const bool bPaa = (I == 0 && Fart == 0) || (I == 1 && Fart == 1) || (I == 2 && Fart > 1); const FVector2D H = Fartsted(I) + FVector2D(0, 7); const FLinearColor C = bPaa ? Farge(Gull) : KnappUnder(Mus) == I ? FLinearColor::White : Svak; if (I == 0) { P->Flate(H + FVector2D(6, 0), FVector2D(3, 10), C); P->Flate(H + FVector2D(11, 0), FVector2D(3, 10), C); } else for (int32 K = 0; K < I; ++K) for (int32 J = 0; J < 5; ++J) P->Flate(H + FVector2D((I == 1 ? 7 : 4) + K * 6 + J, J), FVector2D(1, 10 - J * 2), C); }
		const double Y = MARG + TOPP, Vx = X + 38.0 + P->Bredde(Mt); const bool bApen = Vinterpanel(), bVedhaster = Bygd.Tid() == Aarstid::Host || Fo.bVinter; /* om våren og sommeren er det lenge til veden trengs */ P->Flate(FVector2D(X + 10, Y), FVector2D(Alt - 20, 1), Farge(0x3a4a78, 0.7f)); Ikon(TEXT("r_kurv"), FVector2D(X + 17, Y + 10), 0.45); P->Tekst(Mt, FVector2D(X + 28, Y + 6), Rekker(Fo.Mat, Fo.ManglerMat)); Ikon(TEXT("i_0"), FVector2D(Vx + 8, Y + 10), 0.7); P->Tekst(Vt, FVector2D(Vx + 20, Y + 6), bVedhaster ? Rekker(Fo.Ved, Fo.ManglerVed) : Farge(Krem));
		for (int32 I = 0; I < 4; ++I) P->Flate(FVector2D(X + Alt - 18.0 + I, Y + (bApen ? 12.0 - I : 9.0 + I)), FVector2D(8.0 - 2 * I, 1), Dra == EDra::Ingen && DagUnder(Mus) ? FLinearColor::White : Svak);
	}

	// det viktigste å gjøre nå, og matrasjonene. Hvor lenge maten og veden varer, står allerede på linjen over
	if (Vinterpanel()) { const FVector2D H = Vintersted(); P->Panel(H, FVector2D(VB, VH + Rasjonh), Farge(Morkt, 0.94f), 2.0); P->Tekst(Raad(Forraad()), H + FVector2D(10, 10), Farge(Krem)); TegnRasjoner(); }

	TegnFolkeflate();

	{ const FBoks K = Tallikon(); const bool bPaa = Apent == EPanel::Tall, bO = KnappUnder(Mus) == 5; P->Panel(K.Sted, K.Str, bPaa ? Farge(Gull) : bO ? Farge(0x3a4f86) : Bunn, 2.0); for (int32 I = 0; I < 3; ++I) { const double H1 = 5.0 + I * 4.0; P->Flate(K.Sted + FVector2D(6.0 + I * 5.0, 18.5 - H1), FVector2D(3.5, H1), bPaa ? Farge(Morkt) : bO ? FLinearColor::White : Farge(Krem)); } if (bO && !bPaa) Hint(TEXT("Statistics (P)"), K.Sted.X + K.Str.X * 0.5, 0.0, MARG + TOPP + 6.0); }
	if (Apent == EPanel::Tall) TegnTall();
	// midt på øverst: det som nettopp skjedde, over panelene. Er statistikken åpen, står det mellom de to panelene øverst når det er plass, så fanene ikke dekkes
	const double Fra = Tallikon().Sted.X + Tallikon().Str.X, Til = B - MARG - Hoyre; Meldeboks.Reset();
	for (int32 I = 0; I < FMath::Min(SYNLIG, Meldinger.Num()); ++I)
	{
		const FMelding& M = Meldinger[I]; const float A = static_cast<float>(FMath::Clamp(FMath::Min(M.Tid * 5.0, (7.0 - M.Tid) * 2.0), 0.0, 1.0)); const double Ib = M.Ikon ? 18.0 : 0.0, L = P->Bredde(M.Tekst) + 20.0 + Ib; const bool bOver = Apent == EPanel::Tall && L + 12.0 <= Til - Fra; const FVector2D H(FMath::RoundToDouble(bOver ? (Fra + Til - L) * 0.5 : (B - L) * 0.5), (bOver ? 14.0 : 70.0) + I * 26.0 - 6.0 * FMath::Exp(-M.Tid * 9.0));
		Meldeboks.Add({H, FVector2D(L, 22)}); P->Panel(H, FVector2D(L, 22), Farge(Morkt, 0.92f * A), 2.0); if (M.Ikon && FCString::Strcmp(M.Ikon, TEXT("hjerte")) == 0) { if (A > 0.5f) Hjerte(H + FVector2D(16, 11), 1.3); } else if (M.Ikon && M.Ikon[0] == TCHAR(0x72)) Ikon(M.Ikon, H + FVector2D(15, 11), 0.5, A); else if (M.Ikon && M.Ikon[0] == TCHAR(0x75)) Ikon(M.Ikon, H + FVector2D(15, 11), 0.3, A); /* ulven */ else if (M.Ikon) { FStil S; S.Skala = FVector2D(0.7, 0.7); S.Tone.A = A; P->Figur(M.Ikon, H + FVector2D(16, 11), S); } P->Tekst(M.Tekst, H + FVector2D(10 + Ib, 6), Klar(M.Tone, A));
	}

	TegnHyttepanel();
	TegnByggflate();
	TegnPlass(); TegnHuspanel(); TegnJobbpanel(); TegnPeking();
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

void ASkog::Boble(const FString& Ord, FVector2D Over, FLinearColor Tone, int32 Ikon)
{
	const double Ib = Ikon >= 0 ? 15.0 : 0.0, B = P->Bredde(Ord) + 10.0 + Ib; const FVector2D H(FMath::RoundToDouble(Over.X - B * 0.5), Over.Y - 18.0); const bool bLys = Tone.R + Tone.G + Tone.B > 2.0f;
	P->Panel(H, FVector2D(FMath::Max(B, 16.0), 16.0), Tone, 1.5); P->Flate(FVector2D(Over.X - 2, Over.Y - 2), FVector2D(4, 2), Tone); P->Flate(FVector2D(Over.X - 1, Over.Y), FVector2D(2, 1.5), Tone);
	if (Ikon >= 0) { FStil S; S.Skala = FVector2D(0.6, 0.6); if (Ikon < KALDT) P->Figur(Varefigur[Ikon], H + FVector2D(11.0, 12.5), S); else if (Ikon == HJERTE) Hjerte(H + FVector2D(11.0, 8.0), 1.0); else P->Figur(Ikon == KALDT ? TEXT("t_kald") : TEXT("t_vinter"), H + FVector2D(Ord.IsEmpty() ? 12.5 : 11.0, 8.0), S); } // tegnene har midten som fotpunkt
	P->Tekst(Ord, FVector2D(H.X + (B < 16.0 ? (16.0 - P->Bredde(Ord)) * 0.5 : 5.0 + Ib), H.Y + 2.0), bLys ? Farge(0x22264a) : FLinearColor::White, 1.0, 0.0, !bLys);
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
	const FVector2D F = TilFlate(Skjerm); if (bMeny || PanelUnder(Skjerm) || HyttepanelUnder(Skjerm) || HuspanelUnder(Skjerm) || KortUnder(Skjerm) || FolkeknappUnder(Skjerm) >= 0 || ListeUnder(Skjerm) || ByggUnder(Skjerm) >= 0 || ByggmenyUnder(Skjerm) || VaremenyUnder(Skjerm) || PlassUnder(Skjerm) || (Apent == EPanel::Stille && Stilleboks().Har(F)) || KnappUnder(Skjerm) >= 0 || (Apent == EPanel::Tall && Tallboks().Har(F)) || (Utvikler && Utvikler->Over(Skjerm))) return true;
	return (F.X < MARG + Venstre.X && F.Y < MARG + Venstre.Y) || (F.X > Flatebredde() - MARG - Hoyre && F.Y < MARG + DAGH) || (Vinterpanel() && F.X > Vintersted().X && F.Y < Vintersted().Y + VH + Rasjonh);
}

int32 ASkog::KnappUnder(FVector2D Skjerm) const // 0 pause, 1 vanlig, 2 fort, 5 statistikken. Knappene i menyen ligger i Meny.cpp
{
	const FVector2D F = TilFlate(Skjerm); if (bMeny) return -1;
	for (int32 I = 0; I < 3; ++I) { const FVector2D D = F - Fartsted(I); if (D.X >= 0.0 && D.X < KNAPP && D.Y >= -4.0 && D.Y < TOPP + 4.0) return I; }
	if (Tallikon().Har(F)) return 5;
	return -1;
}

void ASkog::Knapp(int32 Nr)
{
	Lyd->Spill(ELyd::Klikk); if (Nr < 3) Fart = Nr == 0 ? 0 : Nr == 1 ? 1 : 4; else if (Nr == 5) Apne(Apent == EPanel::Tall ? EPanel::Ingen : EPanel::Tall);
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

bool ASkog::Vinterpanel() const
{
	if (Apent == EPanel::Hus) return false; // de står på samme sted. Mat og ved under dagen sier fortsatt fra
	if (Apent == EPanel::Tall) return false; // statistikken ligger der, og viser det samme
	if (Apent == EPanel::Forraad || Bygd.Mat() < Bygd.MatPerDag()) return true;
	return Bygd.DagerTilVinter() <= AARSDAGER && Bygd.Antall(VED) < Bygd.VedPerNatt(); // veden haster først når vinteren er nær
}

void ASkog::LesHendelser()
{
	// flere av samme slag på én gang blir til én beskjed
	TMap<int32, TArray<FString>> Hvem; for (const Hendelse& H : Bygd.hendelser)
	{
		Daglig.Hendt(H, Tid); Skjedd.Add(H.slag); const FString N = UTF8_TO_TCHAR(H.navn.c_str()); const Folk* F = Bygd.Finn(H.folk); const FLinearColor Rosa = Farge(0xff9ab8);
		if (H.slag == Hendelse::Par || H.slag == Hendelse::Fodt || H.slag == Hendelse::Voksen) { Feire(H.x, H.y, H.slag == Hendelse::Par ? Rosa : Farge(Gull)); if (F) Vis.FindOrAdd(F->id).Sprett = 1.0; }
		switch (H.slag)
		{
		case Hendelse::Par: Lyd->Spill(ELyd::Frieri, 0.8f); break;
		case Hendelse::Fodt: Lyd->Spill(ELyd::Spedbarn, 0.7f); break;
		case Hendelse::Kom: Lyd->Spill(ELyd::Reisende, 0.7f); break;
		case Hendelse::Venner: case Hendelse::Forsonet: Lyd->Spill(ELyd::Venner, 0.6f); break;
		case Hendelse::Uvenner: case Hendelse::Krangel: Lyd->Spill(ELyd::Uvenner, 0.6f); break;
		case Hendelse::Uhell: Lyd->Spill(ELyd::Uhell, 0.6f); break;
		case Hendelse::Sovnet: Lyd->Spill(ELyd::Gjesp, 0.7f); break;
		default: break;
		}
		// par og fødsler har to navn hver, og får alltid sin egen beskjed
		if (const FString M = F && H.slag == Hendelse::Par ? Navn(F->partner) : FString(); !M.IsEmpty()) Meld({N + TEXT(" and ") + M + TEXT(" are a couple now"), TEXT("hjerte"), Rosa});
		else if (const FString A = F && H.slag == Hendelse::Fodt ? Navn(F->mor) : FString(), C = F ? Navn(F->far) : FString(); !A.IsEmpty() && !C.IsEmpty()) Meld({A + TEXT(" and ") + C + TEXT(" had a child: ") + N, TEXT("hjerte"), Rosa});
		// liv og død: reglene har skrevet teksten, og ingen skal bli borte uten at det sies. bIlle gjør at de går foran i køen
		else if (H.slag == Hendelse::Varsel || H.slag == Hendelse::Dod || H.slag == Hendelse::Nytt)
		{
			FMelding Ny{UTF8_TO_TCHAR(H.tekst.c_str()), nullptr, H.slag == Hendelse::Varsel ? Farge(0xff8a7c) : Farge(Krem)}; if (Ny.Tekst.IsEmpty()) continue;
			Ny.bIlle = H.slag != Hendelse::Nytt; Meld(Ny); if (H.slag == Hendelse::Varsel) Lyd->Spill(ELyd::Feil, 0.5f);
		}
		else if (H.slag == Hendelse::Utbygd)
		{
			// huset står på ruten rett over stedet i hendelsen
			const Ting* T = Bygd.Paa(H.x, H.y - 1); const husbygg::Del D = T && T->slag == Slag::Hus ? Bygd.Huset(T->id).siste : husbygg::Del::Ingen; Feire(H.x, H.y, Farge(Gull)); Lyd->Spill(ELyd::Ferdig);
			Meld({D == husbygg::Del::Etasje ? TEXT("A house has a new floor") : D == husbygg::Del::Puss || D == husbygg::Del::Stein ? TEXT("A house has new walls") : TEXT("A house has a new room"), TEXT("r_hammer"), Farge(Gull)});
		}
		else if (H.slag == Hendelse::Land) { Feire(H.x, H.y, Farge(Gull)); Meld({N + TEXT(" found ") + Biomfunn[FMath::Clamp(H.biom, 0, ALLE_BIOMER - 1)], TEXT("r_kikkert"), Farge(Gull)}); }
		else if (H.slag == Hendelse::Verksted) Meld({UTF8_TO_TCHAR(H.tekst.c_str()), TEXT("r_hammer_jern"), Farge(H.hva == gard::smie::Hendelse::Brakk || H.hva == gard::smie::Hendelse::Glemt ? 0xff8a7c : 0x8ff0b4)});
		else if (H.slag == Hendelse::Ulver) { using U = gard::ulv::Hendelse; const bool bIlle = H.hva == U::Tok || H.hva == U::Bitt || H.hva == U::Drept || H.hva == U::Varsel || (H.hva == U::Slutt && (Bygd.ulver.rapport.tatt || Bygd.ulver.rapport.bitt || Bygd.ulver.rapport.drept >= 0)); if (H.hva == U::Kommer || H.hva == U::Hyl) Lyd->Spill(ELyd::Ulvehyl, 0.7f); if (!H.tekst.empty()) Meld({UTF8_TO_TCHAR(H.tekst.c_str()), TEXT("ulv_u"), Farge(bIlle ? 0xff8a7c : H.hva == U::Hyl ? Gull : 0x8ff0b4), 0.0, bIlle}); }
		else if (H.slag == Hendelse::Sted && H.sted >= 0) { Feire(H.x, H.y, Farge(Gull)); Meld({N + TEXT(" found ") + UTF8_TO_TCHAR(steder::Funnet(static_cast<steder::Slag>(H.sted))), TEXT("r_kikkert"), Farge(Gull)}); }
		else if (H.slag == Hendelse::Undersokt && H.sted >= 0) Meld({H.funn.empty() ? N + TEXT(" had a warm bath and feels well again") : N + TEXT(" brought back ") + UTF8_TO_TCHAR(H.funn.c_str()), TEXT("r_kikkert"), Farge(0x8ff0b4)});
		else if (H.slag == Hendelse::Kart && H.sted >= 0) Meld({FString(TEXT("An old map shows ")) + UTF8_TO_TCHAR(steder::Funnet(static_cast<steder::Slag>(H.sted))) + TEXT(" to the ") + UTF8_TO_TCHAR(H.funn.c_str()), TEXT("r_kikkert"), Farge(Gull)});
		else if (H.slag == Hendelse::Bok) Meld({FString(TEXT("The book is full: everything that lives in ")) + Biomfunn[FMath::Clamp(H.biom, 0, ALLE_BIOMER - 1)], TEXT("r_kikkert"), Farge(Gull)});
		// vennskap og uvennskap gjelder to. I en større bygd blir de for mange, så der meldes bare det spilleren kan gjøre noe med
		else if (const FString To = UTF8_TO_TCHAR(H.medNavn.c_str()); !To.IsEmpty())
		{
			if (H.slag == Hendelse::Uvenner) Meld({N + TEXT(" and ") + To + TEXT(" do not get along"), TEXT("uvenn"), Farge(0xffd9a0)});
			else if (Kortrad() && H.slag == Hendelse::Venner) Meld({N + TEXT(" and ") + To + TEXT(" are friends now"), TEXT("venn"), Farge(0x8ff0b4)});
			else if (H.slag == Hendelse::Forsonet) Meld({N + TEXT(" and ") + To + TEXT(" made up"), TEXT("venn"), Farge(0x8ff0b4)});
		}
		else Hvem.FindOrAdd(H.slag).Add(N);
	}
	Bygd.hendelser.clear();
	for (const auto& [S, N] : Hvem)
	{
		const bool bFlere = N.Num() > 1; const FString Navn = !bFlere ? N[0] : N.Num() == 2 ? N[0] + TEXT(" and ") + N[1] : FString::Printf(TEXT("%s and %d others"), *N[0], N.Num() - 1); const FLinearColor God = Farge(0x8ff0b4), Ille = Farge(0xff8a7c); FMelding M{FString(), nullptr, God};
		switch (S)
		{
		case Hendelse::Par: M.Tekst = Navn + TEXT(" fell in love"); break;
		case Hendelse::Fodt: M.Tekst = Navn + (bFlere ? TEXT(" were born") : TEXT(" was born")); break;
		case Hendelse::Voksen: M.Tekst = Navn + (bFlere ? TEXT(" are all grown up") : TEXT(" is all grown up")); break;
		case Hendelse::Kom: M.Tekst = Navn + TEXT(" moved in"); break;
		case Hendelse::Dro: M = {Navn + TEXT(" gave up and left"), nullptr, Ille}; break;
		case Hendelse::Vinter: M = {TEXT("Winter is here. Nothing grows now"), TEXT("t_vinter"), Farge(0xcfe6ff)}; break;
		case Hendelse::Vaar: M = {TEXT("Spring! Time to plant again"), TEXT("t_vaar"), God}; break;
		case Hendelse::Slitt: M = {bFlere ? FString::Printf(TEXT("%d houses are worn"), N.Num()) : FString(TEXT("A house is worn")), TEXT("r_hammer"), Farge(0xffd9a0)}; break;
		case Hendelse::Lekk: M = {bFlere ? FString::Printf(TEXT("%d roofs leak. Builders can repair them"), N.Num()) : FString(TEXT("A roof leaks. A builder can repair it")), TEXT("r_hammer"), Ille}; break;
		case Hendelse::Kaldt: M = {Navn + TEXT(" froze last night"), TEXT("t_kald"), Ille}; break;
		case Hendelse::Sulten: M = {Navn + (bFlere ? TEXT(" are starving") : TEXT(" is starving")), nullptr, Ille}; break;
		case Hendelse::Uhell: M = {Navn + TEXT(" did not make it to the toilet"), TEXT("behov_do"), Farge(0xffd9a0)}; break;
		case Hendelse::Sovnet: M = {Navn + TEXT(" fell asleep from exhaustion"), TEXT("behov_sovn"), Farge(0xffd9a0)}; break;
		}
		if (M.Tekst.IsEmpty()) continue; M.bIlle = M.Tone == Ille; Meld(M); if (M.bIlle) Lyd->Spill(ELyd::Feil, 0.5f);
	}
}

void ASkog::Meld(FMelding M)
{
	int32 I = Meldinger.Num(); if (M.bIlle) while (I > SYNLIG && !Meldinger[I - 1].bIlle) --I;
	Meldinger.Insert(M, I);
	// blir køen lang, for eksempel når tiden går fort, ryker de eldste gode nyhetene som venter
	while (Meldinger.Num() > 16) { int32 K = SYNLIG; while (K < Meldinger.Num() - 1 && Meldinger[K].bIlle) ++K; Meldinger.RemoveAt(K); }
}

void ASkog::StellMeldinger(double Dt)
{
	for (int32 I = 0; I < FMath::Min(SYNLIG, Meldinger.Num()); ++I) Meldinger[I].Tid += Dt;
	Meldinger.RemoveAll([](const FMelding& M) { return M.Tid > 7.0; });
	// venter det en rød beskjed, gir en god nyhet som har stått en stund, fra seg plassen
	if (Meldinger.Num() > SYNLIG && Meldinger[SYNLIG].bIlle) for (int32 I = 0; I < SYNLIG; ++I) if (!Meldinger[I].bIlle && Meldinger[I].Tid > 2.0) { Meldinger.RemoveAt(I); break; }
}

// Målene leder spilleren gjennom starten. De ser bare på hva som faktisk er gjort
const Folk* ASkog::Flinkest(Jobb J) const { const Folk* B = nullptr; for (const Folk& F : Bygd.folk) if (!F.barn && (!B || F.evne[static_cast<int32>(J)] > B->evne[static_cast<int32>(J)])) B = &F; return B; }
FString ASkog::Mal(int32& Ferdig, int32& Trengs)
{
	const int32 Aakre = static_cast<int32>(Bygd.Alle(Slag::Aaker).size()), Hus = static_cast<int32>(Bygd.Alle(Slag::Hus).size()); int32 Saadd = 0; for (const int Id : Bygd.Alle(Slag::Aaker)) Saadd += Bygd.ting.at(Id).saadd;
	const auto Gi = [&](int64 A, int32 B, const FString& S) { Ferdig = static_cast<int32>(FMath::Min<int64>(A, B)); Trengs = B; return S; };
	const auto Best = [this](Jobb J) { const Folk* B = Flinkest(J); return B ? FString(UTF8_TO_TCHAR(B->navn.c_str())) : FString(TEXT("someone")); }; // den flinkeste nevnes med navn
	switch (Bygd.maalnr)
	{
	case 0: return Gi(Bygd.laget[VED] - 10, 12, TEXT("Click ") + Best(Jobb::Hogg) + TEXT(", then click a tree"));
	case 1: return Gi(Aakre, 6, TEXT("Build a Field on open ground"));
	case 2: return Gi(FMath::Max<int64>(Saadd, (Bygd.laget[KAAL] - 16)), 6, TEXT("Click ") + Best(Jobb::Dyrk) + TEXT(", then the field"));
	case 3: return Gi(Bygd.laget[STEIN], 6, TEXT("Click someone, then a rock"));
	case 4: return Gi(Hus, 1, TEXT("Place a House, then click ") + Best(Jobb::Bygg) + TEXT(" and the site"));
	case 5: return Gi(Bygd.laget[FISK], 6, TEXT("Clear a path to water, then let ") + Best(Jobb::Fiske) + TEXT(" fish"));
	case 6: return Gi(Bygd.Tid() >= Aarstid::Host || Bygd.Aar() > 1 ? 6 : static_cast<int32>(Bygd.folk.size()), 6, TEXT("Spare beds and food bring new people")); // om høsten er det vinteren som gjelder
	case 7: { const FForraad F = Forraad(); const int32 M = F.Dager * F.MatPerDag, V = F.Dager * F.VedPerNatt; return Gi(F.bVinter || Bygd.Aar() > 1 ? M + V : FMath::Min(F.Mat, M) + FMath::Min(F.Ved, V), M + V, TEXT("Store food and wood for winter")); } // blir tidligst ferdig om høsten, se MalVenter
	case 8: return Gi(Bygd.Aar() > 1 ? Bygd.Vinterdager() : Bygd.Tid() == Aarstid::Vinter ? Bygd.Vinterdager() - VinterIgjen() : 0, Bygd.Vinterdager(), TEXT("Survive the winter"));
	case 9: return Gi(static_cast<int32>(Bygd.folk.size()), 12, TEXT("Grow into a town"));
	default: Ferdig = 0; Trengs = 1; return FString();
	}
}
