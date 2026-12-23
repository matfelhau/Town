// Alt som ligger oppå verdenen: knapper, paneler, beskjeder, mål og åpningen, både hvordan det tegnes og hva musa treffer
#include "Tegnehjelp.h"
#include "Utvikler.h"
#include "Kismet/KismetSystemLibrary.h"

using namespace gard;
using namespace tegning;

void ASkog::TegnFlate()
{
	const double B = P->Vindu.X / (P->Vindu.Y / 540.0); const FLinearColor Bunn = Farge(Morkt, 0.88f), Svak = Farge(0x8f9cc4);
	for (int32 I = 0; I < 6; ++I) { const FLinearColor V(0.02f, 0.03f, 0.10f, 0.018f); const double D = 10.0 * (6 - I); P->Flate(FVector2D(0, 0), FVector2D(D, 540), V); P->Flate(FVector2D(B - D, 0), FVector2D(D, 540), V); P->Flate(FVector2D(0, 0), FVector2D(B, D * 0.7), V); P->Flate(FVector2D(0, 540 - D), FVector2D(B, D), V); }

	// øverst til venstre: varene og målet i samme panel. Streken viser hvor fullt lageret er: grønn, gul over 60 prosent og rød når det nesten er fullt
	int32 F = 0, T = 1; const FString Ml = Mal(F, T); const FString Antall = FString::Printf(TEXT("%d/%d"), FMath::Max(0, F), T); int32 Rom = 0; for (auto& [Id, Q] : Bygd.ting) if (Q.slag == Slag::Lager) Rom += Bygd::Rom();
	const double Bredde = FMath::Max(200.0, Ml.IsEmpty() ? 0.0 : P->Bredde(Ml) + P->Bredde(Antall) + 34.0); P->Panel(FVector2D(MARG, MARG), Venstre = FVector2D(Bredde, Ml.IsEmpty() ? TOPP : TOPP + 26.0), Bunn, 2.0);
	for (int32 V = 0; V < VARER; ++V) { const int32 N = Bygd.Antall(static_cast<Vare>(V)); const double X = MARG + 10.0 + V * 48.0; FStil S; S.Skala = FVector2D(0.8, 0.8); S.Tone.A = N ? 1.0f : 0.4f; P->Figur(Varefigur[V], FVector2D(X + 8.0, MARG + 18.5), S); P->Tekst(FString::FromInt(N), FVector2D(X + 21.0, MARG + 7.0), N ? FLinearColor::White : Svak); const double Fullt = Rom ? FMath::Min(1.0, static_cast<double>(N) / Rom) : 0.0; P->Flate(FVector2D(X, MARG + 20), FVector2D(38, 2), Farge(0x3a4a78)); P->Flate(FVector2D(X, MARG + 20), FVector2D(38.0 * Fullt, 2), Farge(Fullt > 0.9 ? Rodt : Fullt > 0.6 ? Gull : Gront)); }
	if (!Ml.IsEmpty())
	{
		const double Y = MARG + TOPP; P->Flate(FVector2D(MARG + 10, Y), FVector2D(Bredde - 20, 1), Farge(0x3a4a78, 0.7f)); P->Tekst(Ml, FVector2D(MARG + 10, Y + 5), Malpop > 0.0 ? Farge(0x8ff0b4) : Farge(Krem)); P->Tekst(Antall, FVector2D(MARG + Bredde - 10, Y + 5), Svak, 1.0, 1.0);
		P->Flate(FVector2D(MARG + 10, Y + 20), FVector2D(Bredde - 20, 2), Farge(0x3a4a78)); P->Flate(FVector2D(MARG + 10, Y + 20), FVector2D((Bredde - 20) * FMath::Clamp(static_cast<double>(FMath::Max(0, F)) / T, 0.0, 1.0), 2), Farge(Gull));
	}

	// øverst til høyre: dagen, døgnet og farten i ett panel
	{
		static const TCHAR* Tegn[] = {TEXT("t_vaar"), TEXT("t_sommer"), TEXT("t_host"), TEXT("t_vinter")}; const FForraad Fo = Forraad(); const auto Dager = [](int32 N, const TCHAR* En, const TCHAR* Flere) { return FString::Printf(TEXT("%d %s"), N, N == 1 ? En : Flere); };
		const FString Dag = FString::Printf(TEXT("Day %d"), Bygd.Dag()), Aarstekst = Fo.bVinter ? TEXT("Winter: ") + Dager(Fo.Dager, TEXT("day left"), TEXT("days left")) : TEXT("Winter in ") + Dager(Bygd.DagerTilVinter(), TEXT("day"), TEXT("days"));
		const double Ab = P->Bredde(Aarstekst), Db = P->Bredde(Dag) + Ab + 32.0, Alt = Db + 40.0 + 3 * KNAPP + 32.0, X = B - MARG - Alt, Dg = static_cast<double>(Bygd.tikk % DOGN) / DOGN; Hoyre = Alt; P->Panel(FVector2D(X, MARG), FVector2D(Alt, TOPP), Bunn, 2.0); P->Tekst(Dag, FVector2D(X + 10, MARG + 7), FLinearColor::White);
		{ FStil S; S.Skala = FVector2D(0.7, 0.7); P->Figur(Tegn[static_cast<int32>(Bygd.Tid())], FVector2D(X + Db - Ab - 1.0, MARG + 12), S); P->Tekst(Aarstekst, FVector2D(X + 10 + Db - Ab, MARG + 7), Fo.bVinter || Bygd.DagerTilVinter() <= AARSDAGER ? Farge(0xcfe6ff) : Svak); }
		const double Bx = X + Db + 19.0; P->Flate(FVector2D(Bx, MARG + 11), FVector2D(40, 2), Farge(0x4a5c90)); P->Flate(FVector2D(Bx + 40.0 * NATT / DOGN, MARG + 11), FVector2D(40.0 * (DOGN - NATT) / DOGN, 2), Farge(0x7d4cc0)); P->Flate(FVector2D(Bx - 2.5 + 40 * Dg, MARG + 9.5), FVector2D(5, 5), Bygd.Natt() ? Farge(0xdfe8ff) : Farge(Gull));
		for (int32 I = 0; I < 3; ++I) { const bool bPaa = (I == 0 && Fart == 0) || (I == 1 && Fart == 1) || (I == 2 && Fart > 1); const FVector2D H = Fartsted(I) + FVector2D(0, 7); const FLinearColor C = bPaa ? Farge(Gull) : KnappUnder(Mus) == I ? FLinearColor::White : Svak; if (I == 0) { P->Flate(H + FVector2D(6, 0), FVector2D(3, 10), C); P->Flate(H + FVector2D(11, 0), FVector2D(3, 10), C); } else for (int32 K = 0; K < I; ++K) for (int32 J = 0; J < 5; ++J) P->Flate(H + FVector2D((I == 1 ? 7 : 4) + K * 6 + J, J), FVector2D(1, 10 - J * 2), C); }
	}

	// under dagen: hvor lenge maten og veden varer, og det viktigste å gjøre nå. Streken er full når det rekker vinteren ut
	if (Vinterpanel())
	{
		const FForraad Fo = Forraad(); const FVector2D H = Vintersted(); P->Panel(H, FVector2D(VB, VH), Bunn, 2.0);
		const auto Rad = [&](double Y, const TCHAR* Bilde, const TCHAR* Navn, int32 Har, int32 Per, int32 Mangler, const TCHAR* En, const TCHAR* Flere)
		{
			const int32 N = Har / Per; const double Q = static_cast<double>(Har) / FMath::Max(1, Har + Mangler); const FLinearColor C = !Mangler ? Farge(0x8ff0b4) : Q >= 0.5 ? Farge(Gull) : Farge(0xff8a7c); FStil S; S.Skala = FVector2D(0.8, 0.8);
			P->Figur(Bilde, H + FVector2D(20, Y + 13), S); P->Tekst(Navn, H + FVector2D(38, Y), FLinearColor::White); P->Tekst(N ? FString::Printf(TEXT("%d %s"), N, N == 1 ? En : Flere) : FString(TEXT("Less than 1 ")) + En, H + FVector2D(VB - 10, Y), C, 1.0, 1.0);
			P->Flate(H + FVector2D(38, Y + 14), FVector2D(VB - 48, 2), Farge(0x3a4a78)); P->Flate(H + FVector2D(38, Y + 14), FVector2D((VB - 48) * Q, 2), C);
		};
		Rad(10, TEXT("i_3"), TEXT("Food"), Fo.Mat, Fo.MatPerDag, Fo.ManglerMat, TEXT("day"), TEXT("days")); Rad(40, TEXT("i_0"), TEXT("Firewood"), Fo.Ved, Fo.VedPerNatt, Fo.ManglerVed, TEXT("night"), TEXT("nights"));
		P->Flate(H + FVector2D(10, 70), FVector2D(VB - 20, 1), Farge(0x3a4a78, 0.7f)); P->Tekst(Raad(Fo), H + FVector2D(10, 78), Farge(Krem));
	}

	// midt på øverst: det som nettopp skjedde
	for (int32 I = 0; I < FMath::Min(SYNLIG, Meldinger.Num()); ++I)
	{
		const FMelding& M = Meldinger[I]; const float A = static_cast<float>(FMath::Clamp(FMath::Min(M.Tid * 5.0, (7.0 - M.Tid) * 2.0), 0.0, 1.0)); const double Ib = M.Ikon ? 18.0 : 0.0, L = P->Bredde(M.Tekst) + 20.0 + Ib; const FVector2D H(FMath::RoundToDouble((B - L) * 0.5), 70.0 + I * 26.0 - 6.0 * FMath::Exp(-M.Tid * 9.0));
		P->Panel(H, FVector2D(L, 22), Farge(Morkt, 0.92f * A), 2.0); if (M.Ikon && FCString::Strcmp(M.Ikon, TEXT("hjerte")) == 0) { if (A > 0.5f) Hjerte(H + FVector2D(16, 11), 1.3); } else if (M.Ikon) { FStil S; S.Skala = FVector2D(0.7, 0.7); S.Tone.A = A; P->Figur(M.Ikon, H + FVector2D(16, 11), S); } P->Tekst(M.Tekst, H + FVector2D(10 + Ib, 6), Klar(M.Tone, A));
	}

	const auto Hint = [&](const FString& Ord, double Midt, double Ekstra) { const double L = P->Bredde(Ord) + 16.0 + Ekstra, X = FMath::Clamp(Midt - L * 0.5, MARG, B - MARG - L); P->Panel(FVector2D(X, 540.0 - MARG - KH - 27.0), FVector2D(L, 20), Farge(Morkt, 0.95f), 2.0); P->Tekst(Ord, FVector2D(X + 8, 540.0 - MARG - KH - 22.0), FLinearColor::White); return X + P->Bredde(Ord) + 14.0; };

	// nederst til venstre: ett portrett per person, med merke for jobben. Rød kant betyr sulten
	const int32 Over = Dra == EDra::Ingen && !PanelUnder(Mus) ? KortUnder(Mus) : 0; static const TCHAR* Jobbredskap[] = {nullptr, TEXT("r_oks"), TEXT("r_hakke"), TEXT("r_stang"), TEXT("r_kanne"), TEXT("r_hammer"), nullptr};
	// ligger kortene oppå hverandre, tegnes det man peker på og det som er valgt til slutt, og merkene står på den siden som synes
	const bool bTett = Kortsteg() < KB; TArray<int32> Rekke; for (int32 Runde = 0; Runde < 3; ++Runde) for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I) if ((Bygd.folk[I].id == Over ? 2 : Bygd.folk[I].id == Valgt ? 1 : 0) == Runde) Rekke.Add(I);
	const Folk* Fokus = Valgt || Over ? Bygd.Finn(Valgt ? Valgt : Over) : nullptr;
	for (const int32 I : Rekke)
	{
		const double Mx = bTett ? 0.0 : KB - 13.0; const Folk& A = Bygd.folk[I]; const FVis* V = Vis.Find(A.id); if (!V) continue;
		const bool bValgt = Valgt == A.id; const FVector2D H = Kortsted(I) - FVector2D(0, Over == A.id || bValgt ? 3 : 0); const uint32 C = Jobbfarge[static_cast<int32>(A.jobb)]; const float De = 1.0f;
		if (bValgt) P->Panel(H - FVector2D(2, 2), FVector2D(KB + 4, KH + 4), Farge(Gull), 0.0); else if (A.sult < tall::METT / 4) P->Panel(H - FVector2D(1.5, 1.5), FVector2D(KB + 3, KH + 3), Farge(Rodt, De * (0.7f + 0.3f * static_cast<float>(FMath::Sin(Tid * 5.0)))), 0.0); P->Panel(H, FVector2D(KB, KH), Over == A.id ? Farge(0x3a4f86, De) : Farge(Panelfarge, De * 0.95f), 2.0);
		FFigur Fi = P->Finn(TEXT("f_") + V->Figur); Fi.Hjorne.X += Fi.Fot.X - 27.0f; Fi.Fot.X = 27.0f; Fi.Storrelse.X = 54.0f; FStil S; S.Skala = FVector2D(0.7, 0.7); S.Bunn = 0.62f; S.Tone.A = De; P->Figur(Fi, H + FVector2D(KB * 0.5, KH - 5.0 + (Fi.Fot.Y - Fi.Storrelse.Y * 0.62) * 0.7), S);
		if (A.kald()) { FStil K; K.Skala = FVector2D(0.6, 0.6); P->Figur(TEXT("t_kald"), H + FVector2D(7, bTett ? 24 : 8), K); }
		P->Flate(H + FVector2D(4, KH - 5), FVector2D(KB - 8, 2), Farge(A.jobb == Jobb::Ingen ? 0x4a5c90 : C, De));
		if (Fokus && Fokus->id != A.id && Familie(*Fokus, A)) Hjerte(H + FVector2D(bTett ? 9 : KB - 9, KH - 13), 1.4);
		if (A.barn) continue; // barn leker, og venter ikke på en oppgave
		if (A.jobb == Jobb::Ingen) { P->Panel(H + FVector2D(Mx, -3), FVector2D(16, 16), Farge(Gull, De), 1.0); P->Tekst(TEXT("?"), H + FVector2D(Mx + 8, -1), Farge(0x22264a, De), 1.0, 0.5, false); }
		else { P->Panel(H + FVector2D(Mx, -3), FVector2D(16, 16), Farge(C, De), 1.0); FStil K; K.Tone.A = De; if (const TCHAR* N = Jobbredskap[static_cast<int32>(A.jobb)]) { K.Skala = FVector2D(0.34, 0.34); P->Figur(N, H + FVector2D(Mx + 4, 11), K); } else { K.Skala = FVector2D(0.5, 0.5); P->Figur(TEXT("i_0"), H + FVector2D(Mx + 8, 9), K); } }
	}
	if (Over && !Valgt) for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I) if (Bygd.folk[I].id == Over) Hint(FString(UTF8_TO_TCHAR(Bygd.folk[I].navn.c_str())) + TEXT(" - ") + UTF8_TO_TCHAR(Bygd.Gjoremaal(Bygd.folk[I]).c_str()), Kortsted(I).X + KB * 0.5, 0.0);

	// nederst til høyre: det man kan bygge. Navn og pris kommer når man peker
	const int32 Vo = Dra == EDra::Ingen && !PanelUnder(Mus) ? VerktoyUnder(Mus) : -1; for (int32 I = 0; I < 3; ++I)
	{
		const FVector2D H = Verktoysted(I) - FVector2D(0, Vo == I ? 3 : 0); P->Panel(H, FVector2D(KB, KH), Vo == I ? Farge(0x3a4f86) : Farge(Panelfarge, 0.95f), 2.0); FStil S;
		if (I == 0) for (int32 K = 0; K < 4; ++K) { S.Skala = FVector2D(0.48, 0.48); const FVector2D Q = H + FVector2D(12.5 + (K % 2) * 15.0, 14.5 + (K / 2) * 15.0); P->Figur(TEXT("jordvaat"), Q, S); FStil W; W.Skala = FVector2D(0.4, 0.4); P->Figur(K % 3 ? TEXT("v_spire") : TEXT("v_kal"), Q + FVector2D(0, 6), W); } else { S.Skala = I == 1 ? FVector2D(0.31, 0.31) : FVector2D(0.23, 0.23); P->Figur(I == 1 ? TEXT("lager") : TEXT("hus"), H + FVector2D(KB * 0.5, I == 1 ? 34 : 38), S); }
	}
	if (Vo >= 0)
	{
		int32 Pris[2] = {}; Bygd::Pris(Verktoy[Vo], Pris[0], Pris[1]); const int32 Ant = (Pris[0] > 0) + (Pris[1] > 0); double X = Hint(Verktoynavn[Vo], Verktoysted(Vo).X + KB * 0.5, Ant ? Ant * 34.0 + 4.0 : P->Bredde(TEXT("Free")) + 8.0); const double Y = 540.0 - MARG - KH - 22.0;
		for (int32 V = 0; V < 2; ++V) if (Pris[V]) { FStil W; W.Skala = FVector2D(0.6, 0.6); P->Figur(Varefigur[V], FVector2D(X + 7, Y + 10.5), W); P->Tekst(FString::FromInt(Pris[V]), FVector2D(X + 16, Y), Bygd.Antall(static_cast<Vare>(V)) >= Pris[V] ? FLinearColor::White : Farge(0xff8a7c)); X += 34.0; } if (!Ant) P->Tekst(TEXT("Free"), FVector2D(X, Y), Farge(Gull));
	}

	// jobbpanelet: ett ikon per jobb. Den personen har nå, er fylt
	if (const Folk* A = Valgt ? Bygd.Finn(Valgt) : nullptr)
	{
		const FVector2D Inn(0, 6.0 * FMath::Exp(-Paneltid * 16.0)), H = Panelsted + Inn; const int32 Jo = JobbUnder(Mus); P->Panel(H - FVector2D(1.5, 1.5), FVector2D(PB + 3, PH + 3), Farge(Gull, 0.9f), 2.0); P->Panel(H, FVector2D(PB, PH), Farge(Morkt), 0.0);
		const FString Eget(UTF8_TO_TCHAR(A->navn.c_str())), Make = Navn(A->partner); P->Tekst(Eget, H + FVector2D(10, 7), Farge(Gull)); if (!Make.IsEmpty()) { const double Nb = P->Bredde(Eget); Hjerte(H + FVector2D(20 + Nb, 12), 1.0); P->Tekst(Make, H + FVector2D(30 + Nb, 7), Farge(0xff9ab8)); } P->Tekst(UTF8_TO_TCHAR(Bygd.Gjoremaal(*A).c_str()), H + FVector2D(PB - 10, 7), Svak, 1.0, 1.0);
		if (A->barn)
		{
			// et barn har ingen jobber: alder, foreldre, og når det blir voksent
			const auto Dager = [](int32 N) { return FString::Printf(TEXT("%d %s"), N, N == 1 ? TEXT("day") : TEXT("days")); }; const FString Mor = Navn(A->mor), Far = Navn(A->far);
			P->Tekst(FString(A->kvinne ? TEXT("Girl, ") : TEXT("Boy, ")) + (A->alder ? Dager(A->alder) + TEXT(" old") : FString(TEXT("born today"))), H + FVector2D(10, 28), FLinearColor::White);
			P->Tekst(Mor.IsEmpty() && Far.IsEmpty() ? FString(TEXT("The parents have left")) : TEXT("Child of ") + (Mor.IsEmpty() ? Far : Far.IsEmpty() ? Mor : Mor + TEXT(" and ") + Far), H + FVector2D(10, 45), Farge(0xff9ab8));
			P->Tekst(TEXT("Grows up in ") + Dager(FMath::Max(1, familie::VOKSEN_ALDER - A->alder)), H + FVector2D(10, 62), Farge(Krem));
		}
		else for (int32 I = 0; I < 7; ++I)
		{
			const Jobb J = JOBBVALG[I]; const int32 Nr = static_cast<int32>(J); const bool bNaa = A->jobb == J, bO = Jo == I; const FVector2D Q = Jobbsted(I) + Inn + FVector2D(2, bO ? -2 : 0); const double Bb = JB - 4.0;
			P->Panel(Q, FVector2D(Bb, JH - 2.0), bNaa ? Farge(Jobbfarge[Nr]) : bO ? Farge(0x3a4f86) : Farge(Panelfarge), 2.0);
			FStil K; if (const TCHAR* N = Jobbredskap[Nr]) { K.Skala = FVector2D(0.62, 0.62); P->Figur(N, Q + FVector2D(Bb * 0.5 - 7.0, 25), K); }
			else if (J == Jobb::Baer) for (int32 V = 0; V < 3; ++V) { K.Skala = FVector2D(0.7, 0.7); P->Figur(Varefigur[V == 2 ? 0 : V], Q + FVector2D(Bb * 0.5 + (V == 2 ? 0 : V ? 7 : -7), V == 2 ? 16 : 24), K); }
			else { K.Skala = FVector2D(0.6, 0.6); P->Figur(TEXT("baal"), Q + FVector2D(Bb * 0.5, 23), K); K.Skala = FVector2D(0.5, 0.5); for (int32 F1 = 0; F1 < 3; ++F1) P->Figur(*FString::Printf(TEXT("flamme%d"), F1), Q + FVector2D(Bb * 0.5, 20), K); }
			P->Tekst(UTF8_TO_TCHAR(Bygd::Tekst(J)), Q + FVector2D(Bb * 0.5, 28), bNaa || bO ? FLinearColor::White : Farge(Krem), 1.0, 0.5);
		}
		if (!A->barn) P->Tekst(TEXT("Or click a tree, a rock, a field..."), H + FVector2D(PB * 0.5, PH - 17.0), Svak, 1.0, 0.5);
	}
	if (bMeny) { P->Flate(FVector2D(0, 0), FVector2D(B, 540), Farge(0x0a1028, 0.6f)); P->Panel(FVector2D(B * 0.5 - 100, 170), FVector2D(200, 248), Farge(Morkt), 5.0); if (Menyside) { TegnForrige(); return; }
		P->Tekst(TEXT("Paused"), FVector2D(B * 0.5, 184), Farge(Gull), 2.0, 0.5); const bool bForrige = Forrige(); const TCHAR* K[] = {TEXT("Continue"), bSikker ? TEXT("Sure? Click once more") : TEXT("New forest"), TEXT("Previous towns"), TEXT("Save and quit")}; for (int32 I = 0; I < 4; ++I) { const bool bO = KnappUnder(Mus) == MENY[I] && (I != 2 || bForrige); P->Panel(FVector2D(B * 0.5 - 80, 216 + I * 40 - (bO ? 2 : 0)), FVector2D(160, 30), I == 1 && bSikker ? Farge(bO ? 0xd84a40 : 0xb23a34) : bO ? Farge(0x3a4f86) : Farge(Panelfarge)); P->Tekst(K[I], FVector2D(B * 0.5, 225 + I * 40 - (bO ? 2 : 0)), I == 2 && !bForrige ? Farge(0x5f6e9a) : FLinearColor::White, 1.0, 0.5); }
		// lydstyrken: ti streker å klikke på, og en knapp som slår lyden av
		const int32 O = KnappUnder(Mus), Na = FMath::RoundToInt(Lyd->Volum * 10.0f); const double M = B * 0.5; P->Tekst(TEXT("Sound"), FVector2D(M - 80, 386), Farge(Krem));
		for (int32 I = 0; I < 10; ++I) { const double H = 5.0 + I; P->Flate(FVector2D(M - 39 + I * 8, 398 - H), FVector2D(6, H), I < Na && !Lyd->bStille ? Farge(Gull) : O >= 20 && I <= O - 20 ? Farge(0x8f9cc4) : Farge(0x3a4a78)); }
		P->Panel(FVector2D(M + 46, 381), FVector2D(34, 20), O == 13 ? Farge(0x3a4f86) : Farge(Panelfarge), 2.0); P->Tekst(Lyd->bStille ? TEXT("Off") : TEXT("On"), FVector2D(M + 63, 386), Lyd->bStille ? Farge(0xff8a7c) : FLinearColor::White, 1.0, 0.5); }
}

// sidene i menyen med de forrige bygdene: én å hente, eller én å slette når det ikke er plass til flere
void ASkog::TegnForrige()
{
	const double M = Flatebredde() * 0.5; const int32 O = KnappUnder(Mus); const bool bSlett = Menyside == 2;
	P->Tekst(bSlett ? TEXT("No room left") : TEXT("Previous towns"), FVector2D(M, 175), Farge(Gull), 2.0, 0.5); P->Tekst(bSlett ? TEXT("Pick a town to delete") : TEXT("The current town is kept"), FVector2D(M, 200), bSlett ? Farge(0xff8a7c) : Farge(0x8f9cc4), 1.0, 0.5);
	const auto Linje = [&](int32 Nr, double Y, const FString& T, bool bRod, bool bSvak) { const bool bO = O == Nr && !bSvak; const double L = bO ? 1.0 : 0.0; P->Panel(FVector2D(M - 80, Y - 13 - L), FVector2D(160, 26), bRod ? Farge(bO ? 0xd84a40 : 0xb23a34) : bO ? Farge(0x3a4f86) : Farge(Panelfarge)); P->Tekst(T, FVector2D(M, Y - 6 - L), bSvak ? Farge(0x5f6e9a) : FLinearColor::White, 1.0, 0.5); };
	for (int32 I = 0; I < Gamle.Num(); ++I)
	{
		const FForrige& G = Gamle[I]; const bool bSpor = bSlett && bSikker && Sikkerrad == 40 + I;
		Linje(40 + I, Radhoyde(I), bSpor && G.bLest ? FString::Printf(TEXT("Delete day %d? Click again"), G.Dag) : bSpor ? FString(TEXT("Delete? Click once more")) : !G.bLest ? FString(TEXT("Can't be opened")) : FString::Printf(TEXT("Day %d, "), G.Dag) + (G.Folk == 1 ? FString(TEXT("1 person")) : FString::Printf(TEXT("%d people"), G.Folk)), bSpor, !G.bLest && !bSlett);
	}
	Linje(15, 398, TEXT("Back"), false, false);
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

bool ASkog::PanelUnder(FVector2D Skjerm) const { const FVector2D D = TilFlate(Skjerm) - Panelsted; return Valgt && D.X >= 0.0 && D.Y >= 0.0 && D.X < PB && D.Y < PH; }

int32 ASkog::JobbUnder(FVector2D Skjerm) const
{
	if (Valgt && !Barn(Valgt)) for (int32 I = 0; I < 7; ++I) { const FVector2D D = TilFlate(Skjerm) - Jobbsted(I); if (D.X >= 0.0 && D.Y >= 0.0 && D.X < JB && D.Y < JH) return I; }
	return -1;
}

bool ASkog::PaaFlate(FVector2D Skjerm) const
{
	const FVector2D F = TilFlate(Skjerm); if (bMeny || PanelUnder(Skjerm) || KortUnder(Skjerm) || VerktoyUnder(Skjerm) >= 0 || KnappUnder(Skjerm) >= 0 || (Utvikler && Utvikler->Over(Skjerm))) return true;
	return (F.X < MARG + Venstre.X && F.Y < MARG + Venstre.Y) || (F.X > Flatebredde() - MARG - Hoyre && F.Y < MARG + TOPP) || (Vinterpanel() && F.X > Vintersted().X && F.Y < Vintersted().Y + VH);
}

int32 ASkog::KortUnder(FVector2D Skjerm) const
{
	const FVector2D F = TilFlate(Skjerm); const int32 N = static_cast<int32>(Bygd.folk.size()); for (int32 I = 0; I < N; ++I) { const FVector2D D = F - Kortsted(I); if (D.X >= 0.0 && D.Y >= -4.0 && D.X < (I == N - 1 ? KB + MELLOM : Kortsteg()) && D.Y < KH + MARG) return Bygd.folk[I].id; }
	return 0;
}

int32 ASkog::VerktoyUnder(FVector2D Skjerm) const
{
	const FVector2D F = TilFlate(Skjerm); for (int32 I = 0; I < 3; ++I) { const FVector2D D = F - Verktoysted(I); if (D.X >= 0.0 && D.Y >= -4.0 && D.X < KB + MELLOM && D.Y < KH + MARG) return I; }
	return -1;
}

int32 ASkog::KnappUnder(FVector2D Skjerm) const // 0 pause, 1 vanlig, 2 fort. I menyen: 10 fortsett, 11 ny skog, 12 avslutt, 13 lyd av og på, 14 forrige bygder, 15 tilbake, 20 til 29 lydstyrke, 40 og opp bygdene i Gamle
{
	const FVector2D F = TilFlate(Skjerm); const double B = Vindu.X / Flateskala();
	if (bMeny && Menyside) { if (FMath::Abs(F.X - B * 0.5) < 80.0) { for (int32 I = 0; I < Gamle.Num(); ++I) if (FMath::Abs(F.Y - Radhoyde(I)) < 14.0) return 40 + I; if (FMath::Abs(F.Y - 398.0) < 14.0) return 15; } return -1; }
	if (bMeny) { for (int32 I = 0; I < 4; ++I) if (FMath::Abs(F.X - B * 0.5) < 80.0 && FMath::Abs(F.Y - (232.0 + I * 40.0)) < 16.0) return MENY[I]; if (FMath::Abs(F.Y - 391.0) < 12.0) { const double X = F.X - B * 0.5; if (X >= 44.0 && X < 82.0) return 13; if (X >= -40.0 && X < 40.0) return 20 + FMath::FloorToInt((X + 40.0) / 8.0); } return -1; }
	for (int32 I = 0; I < 3; ++I) { const FVector2D D = F - Fartsted(I); if (D.X >= 0.0 && D.X < KNAPP && D.Y >= -4.0 && D.Y < TOPP + 4.0) return I; }
	return -1;
}

void ASkog::Knapp(int32 Nr)
{
	if (Nr == 13) Lyd->bStille = !Lyd->bStille; else if (Nr >= 20 && Nr < 30) { Lyd->Volum = (Nr - 19) / 10.0f; Lyd->bStille = false; } if (Nr == 13 || (Nr >= 20 && Nr < 30)) LagreLyd();
	Lyd->Spill(ELyd::Klikk); if (Nr != 11 && Nr < 40) bSikker = false;
	if (Nr < 3) Fart = Nr == 0 ? 0 : Nr == 1 ? 1 : 4;
	else if (Nr == 10) bMeny = false; else if (Nr == 11 && Verdt() && !LedigPlass()) { LesForrige(); Menyside = 2; bSikker = false; } else if (Nr == 11) { if (!bSikker) { bSikker = true; Sikkertid = Tid; } else if (Tid - Sikkertid > 0.5) { if (TaVare()) NyttSpill(); else Lyd->Spill(ELyd::Feil); } } /* et dobbeltklikk er ikke et ja */ else if (Nr == 14) { LesForrige(); if (Gamle.Num()) Menyside = 1; } else if (Nr == 15) Menyside = 0;
	else if (Nr >= 40 && Gamle.IsValidIndex(Nr - 40))
	{
		const FForrige G = Gamle[Nr - 40];
		if (Menyside == 1) { if (G.bLest) ByttBygd(G.Plass); else Lyd->Spill(ELyd::Feil); }
		else if (!bSikker || Sikkerrad != Nr) { bSikker = true; Sikkerrad = Nr; Sikkertid = Tid; }
		else if (Tid - Sikkertid > 0.5) { if (TaVare(G.Plass)) NyttSpill(); else Lyd->Spill(ELyd::Feil); }
	}
	 else if (Nr == 12) UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

int32 ASkog::VinterIgjen()
{
	const int32 For = Bygd.tikk; int32 N = 0; for (; N < AARSDAGER && Bygd.Tid() == Aarstid::Vinter; ++N) Bygd.tikk += DOGN; // spør reglene om dagene framover
	Bygd.tikk = For; return N;
}

ASkog::FForraad ASkog::Forraad()
{
	const int32 Igjen = VinterIgjen(), T = Bygd.tikk % DOGN; FForraad F; F.bVinter = Igjen > 0; F.Dager = F.bVinter ? Igjen : AARSDAGER;
	F.Mat = Bygd.Antall(FISK) + Bygd.Antall(KAAL); F.Ved = Bygd.Antall(VED); F.MatPerDag = FMath::Max(1, Bygd.MatPerDag()); F.VedPerNatt = FMath::Max(1, Bygd.VedPerNatt());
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
	if (F.ManglerMat) return F.bVinter ? FString::Printf(TEXT("Catch %d more fish"), F.ManglerMat) : FString::Printf(TEXT("Store %d more food by winter"), F.ManglerMat);
	for (const Folk& A : Bygd.folk) if (A.grunn == Grunn::ForKaldt) return FString::Printf(TEXT("Give %s a winter job"), UTF8_TO_TCHAR(A.navn.c_str()));
	return F.bVinter ? TEXT("Enough to last the winter") : TEXT("Ready for winter");
}

bool ASkog::Vinterpanel() const
{
	const FVector2D F = TilFlate(Mus); if (F.Y >= 0.0 && F.Y < MARG + TOPP && F.X > Flatebredde() - MARG - Hoyre && F.X < Flatebredde()) return true;
	return Bygd.DagerTilVinter() <= AARSDAGER || Bygd.Antall(FISK) + Bygd.Antall(KAAL) < Bygd.MatPerDag();
}

void ASkog::LesHendelser()
{
	// flere av samme slag på én gang blir til én beskjed
	TMap<int32, TArray<FString>> Hvem; for (const Hendelse& H : Bygd.hendelser)
	{
		Skjedd.Add(H.slag); const FString N = UTF8_TO_TCHAR(H.navn.c_str()); const Folk* F = Bygd.Finn(H.folk); const FLinearColor Rosa = Farge(0xff9ab8);
		if (H.slag == Hendelse::Par || H.slag == Hendelse::Fodt || H.slag == Hendelse::Voksen) { Feire(H.x, H.y, H.slag == Hendelse::Par ? Rosa : Farge(Gull)); if (F) Vis.FindOrAdd(F->id).Sprett = 1.0; }
		// par og fødsler har to navn hver, og får alltid sin egen beskjed
		if (const FString M = F && H.slag == Hendelse::Par ? Navn(F->partner) : FString(); !M.IsEmpty()) Meld({N + TEXT(" and ") + M + TEXT(" are a couple now"), TEXT("hjerte"), Rosa});
		else if (const FString A = F && H.slag == Hendelse::Fodt ? Navn(F->mor) : FString(), C = F ? Navn(F->far) : FString(); !A.IsEmpty() && !C.IsEmpty()) Meld({A + TEXT(" and ") + C + TEXT(" had a child: ") + N, TEXT("hjerte"), Rosa});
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
		case Hendelse::Kaldt: M = {Navn + TEXT(" froze last night"), TEXT("t_kald"), Ille}; break;
		case Hendelse::Sulten: M = {Navn + (bFlere ? TEXT(" are starving") : TEXT(" is starving")), nullptr, Ille}; break;
		}
		M.bIlle = M.Tone == Ille; Meld(M); if (M.bIlle) Lyd->Spill(ELyd::Feil, 0.5f);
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
FString ASkog::Mal(int32& Ferdig, int32& Trengs)
{
	int32 Aakre = 0, Hus = 0, Saadd = 0; for (auto& [Id, T] : Bygd.ting) { Aakre += T.slag == Slag::Aaker; Saadd += T.slag == Slag::Aaker && T.saadd; Hus += T.slag == Slag::Hus; }
	const auto Gi = [&](int64 A, int32 B, const TCHAR* S) { Ferdig = static_cast<int32>(FMath::Min<int64>(A, B)); Trengs = B; return FString(S); };
	switch (Bygd.maalnr)
	{
	case 0: return Gi(Bygd.laget[VED] - 10, 12, TEXT("Click Bo, then click a tree"));
	case 1: return Gi(Aakre, 6, TEXT("Drag a Field onto open ground"));
	case 2: return Gi(FMath::Max<int64>(Saadd, (Bygd.laget[KAAL] - 16)), 6, TEXT("Click Ned, then the field"));
	case 3: return Gi(Bygd.laget[STEIN], 6, TEXT("Click someone, then a rock"));
	case 4: return Gi(Hus, 1, TEXT("Place a House, then click Ida and the site"));
	case 5: return Gi(Bygd.laget[FISK], 6, TEXT("Clear a path east, then let Ada fish"));
	case 6: return Gi(Bygd.Tid() >= Aarstid::Host || Bygd.Aar() > 1 ? 6 : static_cast<int32>(Bygd.folk.size()), 6, TEXT("Spare beds and food bring new people")); // om høsten er det vinteren som gjelder
	case 7: { const FForraad F = Forraad(); const int32 M = F.Dager * F.MatPerDag, V = F.Dager * F.VedPerNatt; return Gi(F.bVinter || Bygd.Aar() > 1 ? M + V : FMath::Min(F.Mat, M) + FMath::Min(F.Ved, V), M + V, TEXT("Store food and wood for winter")); } // blir tidligst ferdig om høsten, se MalVenter
	case 8: return Gi(Bygd.Aar() > 1 ? AARSDAGER : Bygd.Tid() == Aarstid::Vinter ? AARSDAGER - VinterIgjen() : 0, AARSDAGER, TEXT("Survive the winter"));
	case 9: return Gi(static_cast<int32>(Bygd.folk.size()), 12, TEXT("Grow into a town"));
	default: Ferdig = 0; Trengs = 1; return FString();
	}
}
