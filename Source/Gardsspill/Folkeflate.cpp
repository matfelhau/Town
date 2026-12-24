// Folk på flaten: portrettene eller feltene nede til venstre, folkelisten og jobbpanelet, både hvordan de tegnes og hva musa treffer.
// Jobbene og gruppene kommer fra Yrker og Grupper i Tegnehjelp.h. En ny jobb er én ny linje der
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr int32 KOLONNER = 4, REKKE = 12;                                    // jobber per linje i jobbpanelet, og ansikter per linje i folkelisten
constexpr double YB = 63.0, YH = 40.0, GB = 70.0, HODE = 34.0, FOT = 28.0;   // jobbpanelet: en jobb, bredden på gruppenavnet, toppen og bunnen
constexpr double LB = 272.0, LH = 29.0, LINJE = 24.0, TITTEL = 15.0, LUFT = 5.0, LTOPP = 28.0, ANSIKT = 22.0; // folkelisten: en kolonne, en rad, hver ekstra linje med ansikter, overskriften, og toppen med fanene
constexpr double LISTEBREDDE = 2 * LB + 22.0;
int32 PerLinje(bool bBred) { return bBred ? 16 : REKKE; } // en bred rad går over begge kolonnene
const FLinearColor Svak = Farge(0x8f9cc4);
}

// ------------------------------------------------ hvor alt står
bool ASkog::Kortrad() const { return static_cast<int32>(Bygd.folk.size()) <= KORTREKKE; }

TArray<ASkog::FFelt> ASkog::Folkefelt() const
{
	TArray<FFelt> Ut; if (Kortrad()) return Ut;
	FFelt Alle{FOLK, TEXT("People"), {}, {}}, Ledige{LEDIGE, TEXT("Free"), {}, {}}, Nod{NOD, nullptr, {}, {}}; bool bSulten = false, bKald = false;
	for (const Folk& F : Bygd.folk) { Alle.Hvem.Add(F.id); if (!F.barn && F.jobb == Jobb::Ingen) Ledige.Hvem.Add(F.id); if (Trenger(F)) { Nod.Hvem.Add(F.id); bSulten |= F.sult < SULTEN; bKald |= F.kald(); } }
	Nod.Navn = bSulten && bKald ? TEXT("In need") : bKald ? TEXT("Cold") : TEXT("Hungry");
	double X = MARG; const auto Legg = [&](FFelt& F, double Bredde) { F.Boks = {FVector2D(X, 540.0 - MARG - KH), FVector2D(Bredde, KH)}; X += Bredde + 2 * MELLOM; Ut.Add(MoveTemp(F)); };
	Legg(Alle, 58.0); if (Ledige.Hvem.Num()) Legg(Ledige, 50.0); if (Nod.Hvem.Num()) Legg(Nod, 62.0); // de to siste finnes bare når de gjelder noen
	return Ut;
}

ASkog::FListe ASkog::Folkeliste() const
{
	struct FDel { FString Navn; uint32 Farge; TArray<FListerad> Rader; }; TArray<FDel> Deler;
	const auto Hoyde = [](const FListerad& Rd) { return LH + FMath::Max(0, (Rd.Hvem.Num() - 1) / PerLinje(Rd.bBred)) * LINJE; };
	if (!bFamilier)
	{
		for (int32 G = 0; G < UE_ARRAY_COUNT(Grupper); ++G)
		{
			FDel D{Gruppenavn(G), Grupper[G].Farge, {}};
			for (const FYrke& Y : Yrker) if (Y.Gruppe == G) { FListerad Rd; Rd.Navn = Y.Navn; Rd.Ikon = Y.Ikon; Rd.Skala = Y.Skala; for (const Folk& F : Bygd.folk) if (!F.barn && F.jobb == Y.Jobb) Rd.Hvem.Add(F.id); D.Rader.Add(Rd); }
			if (D.Rader.Num()) Deler.Add(D);
		}
		FListerad L, B; L.Navn = TEXT("Free"); B.Navn = TEXT("Children"); B.Ikon = TEXT("t_vaar"); B.Skala = 0.7; B.Farge = 0x8f9cc4; for (const Folk& F : Bygd.folk) if (F.barn) B.Hvem.Add(F.id); else if (F.jobb == Jobb::Ingen) L.Hvem.Add(F.id);
		FDel D{TEXT("Not working"), Gull, {L}}; if (B.Hvem.Num()) D.Rader.Add(B); Deler.Add(D);
	}
	else
	{
		// samme deling som reglene bruker når de gir familiene hvert sitt hus: et par med barna sine
		TMap<int32, TArray<int32>> Fam; TArray<int32> Alene; for (const Folk& F : Bygd.folk) { const Folk* V = &F; if (F.barn) for (const int32 Id : {F.far, F.mor}) for (const Folk& Q : Bygd.folk) if (Q.id == Id) V = &Q; Fam.FindOrAdd(V->partner >= 0 ? FMath::Min(V->id, V->partner) : V->id).Add(F.id); }
		FDel Hus{TEXT("Own house"), Gront, {}}, Uten{TEXT("Waiting for a house"), Gull, {}}, En{TEXT("Living alone"), 0x8f9cc4, {}};
		for (auto& [Id, Hvem] : Fam)
		{
			if (Hvem.Num() < 2) { Alene.Append(Hvem); continue; }
			FListerad Rd; Rd.Hvem = Hvem; const Folk* Hode = nullptr; for (const int32 K : Hvem) for (const Folk& F : Bygd.folk) if (F.id == K && !F.barn) { Rd.Navn += (Rd.Navn.IsEmpty() ? TEXT("") : TEXT(" & ")) + Navn(K); Hode = &F; }
			if (!Hode) { Rd.Navn = TEXT("Children"); Uten.Rader.Add(Rd); } else (Bygd.Hjem(*Hode) >= 0 ? Hus : Uten).Rader.Add(Rd);
		}
		if (Alene.Num()) { FListerad Rd; Rd.Navn = TEXT("Singles"); Rd.Hvem = Alene; Rd.bBred = true; En.Rader.Add(Rd); }
		for (FDel* D : {&Hus, &Uten, &En}) if (D->Rader.Num()) Deler.Add(*D);
	}

	FListe Ut; double Y[2] = {0.0, 0.0}, Alt = 0.0; for (const FDel& D : Deler) { Alt += TITTEL + LUFT; for (const FListerad& Rd : D.Rader) Alt += Hoyde(Rd); }
	const auto Tittel = [&](int32 K, const FDel& D) { if (Y[K] > 0.0) Y[K] += LUFT; FListerad Rd; Rd.Navn = D.Navn; Rd.Farge = D.Farge; Rd.bTittel = true; Rd.Boks = {FVector2D(8.0 + K * (LB + 6.0), Y[K]), FVector2D(LB, TITTEL)}; Ut.Rader.Add(Rd); Y[K] += TITTEL; };
	const auto Rad = [&](int32 K, FListerad Rd, const FDel& D) { if (!Rd.Farge) Rd.Farge = D.Farge; Rd.Boks = {FVector2D(8.0 + K * (LB + 6.0), Y[K]), FVector2D(Rd.bBred ? 2 * LB + 6.0 : LB, Hoyde(Rd) - 3.0)}; Y[K] += Hoyde(Rd); Ut.Rader.Add(Rd); };
	if (bFamilier) for (const FDel& D : Deler) { Tittel(0, D); Y[1] = Y[0]; for (const FListerad& Rd : D.Rader) Rad(Y[1] < Y[0] ? 1 : 0, Rd, D); Y[0] = Y[1] = FMath::Max(Y[0], Y[1]); }
	else { int32 K = 0; for (const FDel& D : Deler) { double H = TITTEL + LUFT; for (const FListerad& Rd : D.Rader) H += Hoyde(Rd); if (K == 0 && Y[0] > 0.0 && Y[0] + H * 0.5 > Alt * 0.5) K = 1; Tittel(K, D); for (const FListerad& Rd : D.Rader) Rad(K, Rd, D); } }

	const double Innhold = FMath::Max(Y[0], Y[1]), Bunn = 540.0 - MARG - KH - 6.0, Plass = FMath::Min(Innhold, Bunn - LISTETOPP - LTOPP - 6.0);
	Ut.Boks = {FVector2D(MARG, Bunn - Plass - LTOPP - 6.0), FVector2D(LISTEBREDDE, Plass + LTOPP + 6.0)}; Ut.Maks = FMath::Max(0.0, Innhold - Plass); Ut.Synlig = Innhold > 0.0 ? Plass / Innhold : 1.0;
	// er listen for høy, rulles den. Det som ikke får plass i helhet, vises ikke
	const double Rullet = FMath::Clamp(Rull, 0.0, Ut.Maks); Ut.Rader.RemoveAll([&](const FListerad& Rd) { return Rd.Boks.Sted.Y < Rullet - 0.5 || Rd.Boks.Sted.Y + Rd.Boks.Str.Y > Rullet + Plass + 0.5; });
	for (FListerad& Rd : Ut.Rader) Rd.Boks.Sted += Ut.Boks.Sted + FVector2D(0, LTOPP - Rullet); return Ut;
}

FVector2D ASkog::Ansiktsted(const FListerad& Rd, int32 I) const
{
	// blir det mange i raden, legges ansiktene tettere
	const double Fra = bFamilier ? 132.0 : 110.0; const int32 Maks = PerLinje(Rd.bBred), N = FMath::Min(Maks, Rd.Hvem.Num()); const double Mellom = FMath::Min(ANSIKT + 4.0, (Rd.Boks.Str.X - Fra - 4.0 - ANSIKT) / FMath::Max(1, N - 1));
	return Rd.Boks.Sted + FVector2D(Fra + (I % Maks) * Mellom, 2.0 + (I / Maks) * LINJE);
}

FVector2D ASkog::Panelmaal() const
{
	int32 Linjer = 0, Flest = 1; for (int32 G = 0; G < UE_ARRAY_COUNT(Grupper); ++G) { int32 N = 0; for (const FYrke& Y : Yrker) N += Y.Gruppe == G; Linjer += (N + KOLONNER - 1) / KOLONNER; Flest = FMath::Max(Flest, FMath::Min(N, KOLONNER)); }
	return FVector2D(GB + Flest * YB + 4.0, Barn(Valgt) ? HODE + 54.0 : HODE + Linjer * YH + FOT);
}

TArray<ASkog::FBoks> ASkog::Jobbknapper() const
{
	TArray<FBoks> Ut; Ut.SetNum(UE_ARRAY_COUNT(Yrker) + 1); double Y = HODE;
	for (int32 G = 0; G < UE_ARRAY_COUNT(Grupper); ++G)
	{
		int32 N = 0; for (int32 I = 0; I < UE_ARRAY_COUNT(Yrker); ++I) if (Yrker[I].Gruppe == G) { Ut[I] = {Panelsted + FVector2D(GB + (N % KOLONNER) * YB, Y + (N / KOLONNER) * YH), FVector2D(YB - 4.0, YH - 4.0)}; ++N; }
		Y += (N + KOLONNER - 1) / KOLONNER * YH;
	}
	Ut.Last() = {Panelsted + FVector2D(8.0, Y), FVector2D(66.0, 20.0)}; return Ut;
}

bool ASkog::Portrett(int32 Id, FVector2D& Midt) const
{
	if (Kortrad()) { for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I) if (Bygd.folk[I].id == Id) { Midt = Kortsted(I) + FVector2D(KB, KH) * 0.5; return true; } return false; }
	if (Apent != EPanel::Folk) return false;
	// ligger ansiktene tett, synes bare venstre kant av hvert
	for (const FListerad& Rd : Folkeliste().Rader) for (int32 I = 0; I < Rd.Hvem.Num(); ++I) if (Rd.Hvem[I] == Id) { Midt = Ansiktsted(Rd, I) + FVector2D(4.0, ANSIKT * 0.5); return true; }
	return false;
}

// ------------------------------------------------ hva musa treffer
bool ASkog::PanelUnder(FVector2D Skjerm) const { return Valgt && FBoks{Panelsted, Panelmaal()}.Har(TilFlate(Skjerm)); }

int32 ASkog::JobbUnder(FVector2D Skjerm) const
{
	if (!Valgt || Barn(Valgt)) return -1;
	const TArray<FBoks> K = Jobbknapper(); for (int32 I = 0; I < K.Num(); ++I) if (K[I].Har(TilFlate(Skjerm))) return I; return -1;
}
Jobb ASkog::Jobbvalg(int32 I) { return I < UE_ARRAY_COUNT(Yrker) ? Yrker[I].Jobb : Jobb::Ingen; }

int32 ASkog::KortUnder(FVector2D Skjerm) const
{
	const FVector2D F = TilFlate(Skjerm);
	if (Kortrad()) { for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I) { const FVector2D D = F - Kortsted(I); if (D.X >= 0.0 && D.Y >= -4.0 && D.X < KB + MELLOM && D.Y < KH + MARG) return Bygd.folk[I].id; } return 0; }
	if (Apent != EPanel::Folk) return 0;
	// det siste ansiktet ligger øverst der de overlapper
	for (const FListerad& Rd : Folkeliste().Rader) if (Rd.Boks.Har(F)) for (int32 I = Rd.Hvem.Num() - 1; I >= 0; --I) if (FBoks{Ansiktsted(Rd, I), FVector2D(ANSIKT, ANSIKT)}.Har(F)) return Rd.Hvem[I];
	return 0;
}

int32 ASkog::FolkeknappUnder(FVector2D Skjerm) const
{
	const FVector2D F = TilFlate(Skjerm); for (const FFelt& Q : Folkefelt()) if (Q.Boks.Har(F)) return Q.Slag;
	if (Apent == EPanel::Folk) { const FVector2D H = Folkeliste().Boks.Sted; for (int32 I = 0; I < 2; ++I) if (Fane(H, I).Har(F)) return FANE_JOBBER + I; }
	return -1;
}
ASkog::FBoks ASkog::Fane(FVector2D H, int32 I) { return {H + FVector2D(I ? 110.0 : 60.0, 5.0), FVector2D(I ? 58.0 : 46.0, 18.0)}; }
bool ASkog::ListeUnder(FVector2D Skjerm) const { return Apent == EPanel::Folk && Folkeliste().Boks.Har(TilFlate(Skjerm)); }

void ASkog::Folkeknapp(int32 Nr)
{
	if (Nr == FOLK) { Apne(Apent == EPanel::Folk ? EPanel::Ingen : EPanel::Folk); return; }
	if (Nr >= FANE_JOBBER) { bFamilier = Nr > FANE_JOBBER; Rull = 0.0; Lyd->Spill(ELyd::Klikk); return; }
	// Free og det røde feltet går til den neste det gjelder, så hvert klikk viser en ny
	for (const FFelt& F : Folkefelt()) if (F.Slag == Nr) { const int32 Id = F.Hvem[(F.Hvem.Find(Sistvist) + 1) % F.Hvem.Num()]; Sistvist = Id; Velg(Id, true); if (const FVis* V = Vis.Find(Id)) Kameramal = V->Sted - FVector2D(0, 20); return; }
}
void ASkog::Apne(EPanel Nytt) { Apent = Nytt; Valgt = 0; bFraListe = false; Rull = 0.0; Lyd->Spill(Nytt == EPanel::Ingen ? ELyd::Slipp : ELyd::Klikk); }

// ------------------------------------------------ tegningen
void ASkog::Ikon(const FString& Navn, FVector2D Midt, double Skala, float Dekning)
{
	// midt i punktet, uansett hvor foten står på figuren
	const FFigur& F = P->Finn(Navn); FStil S; S.Skala = FVector2D(Skala, Skala); S.Tone.A = Dekning; P->Figur(F, Midt + FVector2D(F.Fot.X - F.Storrelse.X * 0.5, F.Fot.Y - F.Storrelse.Y * 0.5) * Skala, S);
}
void ASkog::Ansikt(const Folk& A, FVector2D H, double St, const FLinearColor& Bunn)
{
	const FVis* V = Vis.Find(A.id); P->Panel(H, FVector2D(St, St), Bunn, 1.0); if (!V || V->Figur.IsEmpty()) return;
	FFigur F = P->Finn(TEXT("f_") + V->Figur); F.Hjorne.X += F.Fot.X - 24.0f; F.Fot.X = 24.0f; F.Storrelse.X = 48.0f; const double Sk = St / 46.0;
	FStil S; S.Skala = FVector2D(Sk, Sk); S.Topp = A.barn ? 0.12f : 0.0f; S.Bunn = S.Topp + 0.46f; P->Figur(F, H + FVector2D(St * 0.5, St - 1.0 + (F.Fot.Y - F.Storrelse.Y * S.Bunn) * Sk), S);
}
double ASkog::Hint(const FString& Ord, double Midt, double Ekstra, double Y)
{
	const double B = Flatebredde(), L = P->Bredde(Ord) + 16.0 + Ekstra, X = FMath::Clamp(Midt - L * 0.5, MARG, B - MARG - L); P->Panel(FVector2D(X, Y), FVector2D(L, 20), Farge(Morkt, 0.95f), 2.0); P->Tekst(Ord, FVector2D(X + 8, Y + 5.0), FLinearColor::White); return X + P->Bredde(Ord) + 14.0;
}

void ASkog::TegnFolkeflate()
{
	const int32 Over = Dra == EDra::Ingen && !PanelUnder(Mus) ? KortUnder(Mus) : 0; const Folk* Pekes = Over ? Bygd.Finn(Over) : nullptr; const Folk* Fokus = Valgt ? Bygd.Finn(Valgt) : Pekes; const float Puls = 0.7f + 0.3f * static_cast<float>(FMath::Sin(Tid * 5.0));
	const FString Tips = Pekes ? FString(UTF8_TO_TCHAR(Pekes->navn.c_str())) + TEXT(" - ") + UTF8_TO_TCHAR(Bygd.Gjoremaal(*Pekes).c_str()) : FString();
	if (Kortrad())
	{
		// en liten bygd: ett portrett per person, med merke for jobben. Rød kant betyr sulten
		for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I)
		{
			const Folk& A = Bygd.folk[I]; const FVis* V = Vis.Find(A.id); if (!V) continue;
			const bool bValgt = Valgt == A.id; const FVector2D H = Kortsted(I) - FVector2D(0, Over == A.id || bValgt ? 3 : 0), M = H + FVector2D(KB - 13.0, -3); const FYrke* Y = Yrke(A.jobb);
			if (bValgt) P->Panel(H - FVector2D(2, 2), FVector2D(KB + 4, KH + 4), Farge(Gull), 0.0); else if (A.sult < SULTEN) P->Panel(H - FVector2D(1.5, 1.5), FVector2D(KB + 3, KH + 3), Farge(Rodt, Puls), 0.0); P->Panel(H, FVector2D(KB, KH), Over == A.id ? Farge(0x3a4f86) : Farge(Panelfarge, 0.95f), 2.0);
			FFigur Fi = P->Finn(TEXT("f_") + V->Figur); Fi.Hjorne.X += Fi.Fot.X - 27.0f; Fi.Fot.X = 27.0f; Fi.Storrelse.X = 54.0f; FStil S; S.Skala = FVector2D(0.7, 0.7); S.Bunn = 0.62f; P->Figur(Fi, H + FVector2D(KB * 0.5, KH - 5.0 + (Fi.Fot.Y - Fi.Storrelse.Y * 0.62) * 0.7), S);
			if (A.kald()) { FStil K; K.Skala = FVector2D(0.6, 0.6); P->Figur(TEXT("t_kald"), H + FVector2D(7, 8), K); }
			P->Flate(H + FVector2D(4, KH - 5), FVector2D(KB - 8, 2), Farge(Y ? Jobbfarge[static_cast<int32>(A.jobb)] : 0x4a5c90));
			if (Fokus && Fokus->id != A.id && Familie(*Fokus, A)) Hjerte(H + FVector2D(KB - 9, KH - 13), 1.4);
			if (A.barn) continue; // barn leker, og venter ikke på en oppgave
			P->Panel(M, FVector2D(16, 16), Farge(Y ? Jobbfarge[static_cast<int32>(A.jobb)] : Gull), 1.0); if (Y) Ikon(Y->Ikon, M + FVector2D(8, 8), Y->Skala * 0.6); else P->Tekst(TEXT("?"), M + FVector2D(8, 2), Farge(0x22264a), 1.0, 0.5, false);
		}
		if (Pekes && !Valgt) for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I) if (Bygd.folk[I].id == Over) Hint(Tips, Kortsted(I).X + KB * 0.5);
		return;
	}

	// en større bygd: ett felt for alle, og ett hver for dem som er ledige eller trenger hjelp
	const int32 Knapp = Dra == EDra::Ingen && !PanelUnder(Mus) ? FolkeknappUnder(Mus) : -1;
	for (const FFelt& F : Folkefelt())
	{
		const bool bO = Knapp == F.Slag, bPaa = F.Slag == FOLK && Apent == EPanel::Folk; const FVector2D H = F.Boks.Sted - FVector2D(0, bO && !bPaa ? 3 : 0); const double Br = F.Boks.Str.X, M = Br * 0.5; const FString N = FString::FromInt(F.Hvem.Num());
		P->Panel(H, F.Boks.Str, bPaa ? Farge(Gull) : F.Slag == NOD ? Farge(bO ? 0xa83a3e : 0x8e2f33, 0.97f) : bO ? Farge(0x3a4f86) : Farge(Panelfarge, 0.97f), 2.0);
		if (F.Slag == LEDIGE) { P->Panel(H + FVector2D(M - 17, 7), FVector2D(16, 16), Farge(Gull), 1.0); P->Tekst(TEXT("?"), H + FVector2D(M - 9, 9), Farge(0x22264a), 1.0, 0.5, false); P->Flate(H + FVector2D(6, KH - 4), FVector2D(Br - 12, 2), Farge(Gull)); }
		else if (const Folk* A = Bygd.Finn(F.Hvem[0])) Ansikt(*A, H + FVector2D(6, 5), 20, Farge(bPaa ? 0xd9a62c : F.Slag == NOD ? 0xb8444a : 0x3a4f86));
		P->Tekst(N, H + FVector2D(Br - 8, 11), bPaa ? Farge(Morkt) : FLinearColor::White, 1.0, 1.0, !bPaa); P->Tekst(F.Navn, H + FVector2D(M, 28), bPaa ? Farge(Morkt) : F.Slag == NOD ? Farge(0xffd0c8) : F.Slag == LEDIGE ? Farge(Gull) : Farge(Krem), 1.0, 0.5, !bPaa);
	}
	if (Apent != EPanel::Folk) return;

	// folkelisten: én rad per jobb eller familie, med antall og ansikter
	const FListe L = Folkeliste(); const FVector2D H = L.Boks.Sted; const double Br = L.Boks.Str.X; FVector2D Tipssted(-1, -1); P->Panel(H, L.Boks.Str, Farge(Morkt, 0.94f), 2.0); P->Tekst(TEXT("People"), H + FVector2D(12, 10), Farge(Gull));
	for (int32 I = 0; I < 2; ++I) { const FBoks F = Fane(H, I); const bool bPaa = bFamilier == (I == 1); P->Panel(F.Sted, F.Str, Farge(bPaa ? Gull : Knapp == FANE_JOBBER + I ? 0x3a4f86 : Panelfarge), 0.0); P->Tekst(I ? TEXT("Families") : TEXT("Jobs"), F.Sted + FVector2D(F.Str.X * 0.5, 5), bPaa ? Farge(Morkt) : Farge(Krem), 1.0, 0.5, !bPaa); }
	P->Tekst(TEXT("Click a face to change the job"), H + FVector2D(Br - 12, 10), Svak, 1.0, 1.0);
	for (const FListerad& Rd : L.Rader)
	{
		const FVector2D Q = Rd.Boks.Sted; if (Rd.bTittel) { P->Flate(Q + FVector2D(0, 1), FVector2D(3, 9), Farge(Rd.Farge)); P->Tekst(Rd.Navn, Q + FVector2D(8, 1), Farge(Rd.Farge)); continue; }
		const int32 N = Rd.Hvem.Num(); P->Panel(Q, Rd.Boks.Str, Farge(Panelfarge, N ? 0.8f : 0.45f), 0.0);
		if (bFamilier) P->Tekst(Rd.Navn, Q + FVector2D(8, 8), FLinearColor::White);
		else
		{
			if (Rd.Ikon) Ikon(Rd.Ikon, Q + FVector2D(14, 13), Rd.Skala, N ? 1.0f : 0.5f); else P->Tekst(TEXT("?"), Q + FVector2D(14, 8), Farge(Gull), 1.0, 0.5); P->Tekst(Rd.Navn, Q + FVector2D(28, 8), N ? FLinearColor::White : Svak);
			const FString T = FString::FromInt(N); const double Mb = FMath::Max(16.0, P->Bredde(T) + 8.0); P->Panel(Q + FVector2D(104.0 - Mb, 5.5), FVector2D(Mb, 16), N ? Farge(Rd.Farge) : Farge(0x3a4a78), 0.0); P->Tekst(T, Q + FVector2D(104.5 - Mb * 0.5, 8.5), N ? Farge(Morkt) : Svak, 1.0, 0.5, false);
		}
		for (int32 I = 0; I < N; ++I) if (const Folk* A = Bygd.Finn(Rd.Hvem[I]))
		{
			const FVector2D S = Ansiktsted(Rd, I); const bool bO = Over == A->id; if (bO) Tipssted = S; if (bO || Trenger(*A)) P->Panel(S - FVector2D(1.5, 1.5), FVector2D(ANSIKT + 3, ANSIKT + 3), bO ? Farge(Gull) : A->sult < SULTEN ? Farge(Rodt, Puls) : Farge(0x9fd4ff), 0.0);
			Ansikt(*A, S, ANSIKT, Farge(0x3f5590)); if (Fokus && Fokus->id != A->id && Familie(*Fokus, *A)) Hjerte(S + FVector2D(ANSIKT - 5, 5), 1.0);
		}
	}
	// ligger ansiktene oppå hverandre, tegnes det man peker på til slutt
	if (Pekes && Tipssted.X >= 0.0) { P->Panel(Tipssted - FVector2D(1.5, 1.5), FVector2D(ANSIKT + 3, ANSIKT + 3), Farge(Gull), 0.0); Ansikt(*Pekes, Tipssted, ANSIKT, Farge(0x3f5590)); Hint(Tips, Tipssted.X + ANSIKT * 0.5, 0.0, Tipssted.Y - 24.0); }
	if (L.Maks > 0.0) { const double Hh = L.Boks.Str.Y - LTOPP - 8.0, Y = FMath::Clamp(Rull, 0.0, L.Maks) / L.Maks * Hh * (1.0 - L.Synlig); P->Flate(H + FVector2D(Br - 5, LTOPP), FVector2D(2, Hh), Farge(0x3a4a78)); P->Flate(H + FVector2D(Br - 5, LTOPP + Y), FVector2D(2, Hh * L.Synlig), Farge(0x8f9cc4)); }
}

// jobbpanelet: én rad per gruppe. Tallet viser hvor mange som har jobben, og den personen har nå, er fylt
void ASkog::TegnJobbpanel()
{
	const Folk* A = Valgt ? Bygd.Finn(Valgt) : nullptr; if (!A) return;
	const FVector2D Inn(0, 6.0 * FMath::Exp(-Paneltid * 16.0)), H = Panelsted + Inn, Str = Panelmaal(); P->Panel(H - FVector2D(1.5, 1.5), Str + FVector2D(3, 3), Farge(Gull, 0.9f), 2.0); P->Panel(H, Str, Farge(Morkt), 0.0); Ansikt(*A, H + FVector2D(7, 6), 23, Farge(0x3a4f86));
	const FYrke* Naa = Yrke(A->jobb); const FString Eget(UTF8_TO_TCHAR(A->navn.c_str())), Make = Navn(A->partner), Gjor1(UTF8_TO_TCHAR(Bygd.Gjoremaal(*A).c_str())); P->Tekst(Eget, H + FVector2D(36, 7), Farge(Gull)); if (!Make.IsEmpty()) { const double Nb = P->Bredde(Eget); Hjerte(H + FVector2D(46 + Nb, 12), 1.0); P->Tekst(Make, H + FVector2D(56 + Nb, 7), Farge(0xff9ab8)); }
	P->Tekst(Naa ? FString(Naa->Navn) + TEXT(": ") + Gjor1 : Gjor1, H + FVector2D(36, 19), Svak);
	if (Trenger(*A)) P->Tekst(A->sult < SULTEN ? TEXT("Hungry") : TEXT("Cold"), H + FVector2D(Str.X - 34, 7), A->sult < SULTEN ? Farge(0xff8a7c) : Farge(0x9fd4ff), 1.0, 1.0);
	{ FBoks K = Tallsnarvei(); K.Sted += Inn; const bool bO = K.Har(TilFlate(Mus)); P->Panel(K.Sted, K.Str, Farge(bO ? 0x3a4f86 : Panelfarge), 0.0); Sylen(K, bO ? FLinearColor::White : Farge(Krem)); if (bO) Hint(TEXT("Statistics"), K.Sted.X + 10.0, 0.0, K.Sted.Y - 20.0); }
	if (A->barn)
	{
		// et barn har ingen jobber: alder, foreldre, og når det blir voksent
		const auto Dager = [](int32 N) { return FString::Printf(TEXT("%d %s"), N, N == 1 ? TEXT("day") : TEXT("days")); }; const FString Mor = Navn(A->mor), Far = Navn(A->far);
		P->Tekst(FString(A->kvinne ? TEXT("Girl, ") : TEXT("Boy, ")) + (A->alder ? Dager(A->alder) + TEXT(" old") : FString(TEXT("born today"))), H + FVector2D(10, HODE + 2), FLinearColor::White);
		P->Tekst(Mor.IsEmpty() && Far.IsEmpty() ? FString(TEXT("The parents have left")) : TEXT("Child of ") + (Mor.IsEmpty() ? Far : Far.IsEmpty() ? Mor : Mor + TEXT(" and ") + Far), H + FVector2D(10, HODE + 18), Farge(0xff9ab8));
		P->Tekst(TEXT("Grows up in ") + Dager(FMath::Max(1, familie::VOKSEN_ALDER - A->alder)), H + FVector2D(10, HODE + 34), Farge(Krem)); return;
	}
	const TArray<FBoks> K = Jobbknapper(); const int32 Jo = JobbUnder(Mus);
	for (int32 G = 0; G < UE_ARRAY_COUNT(Grupper); ++G)
	{
		double Fra = 1e9, Til = 0.0; for (int32 I = 0; I < UE_ARRAY_COUNT(Yrker); ++I) if (Yrker[I].Gruppe == G) { Fra = FMath::Min(Fra, K[I].Sted.Y); Til = FMath::Max(Til, K[I].Sted.Y + K[I].Str.Y); } if (Til <= 0.0) continue; // en gruppe uten jobber vises ikke
		const FVector2D S = FVector2D(Panelsted.X, Fra) + Inn; const double M = (Til - Fra) * 0.5 - 5.0; const FLinearColor C = Farge(Grupper[G].Farge); P->Flate(S + FVector2D(8, 1), FVector2D(3, Til - Fra - 2), C);
		P->Tekst(Grupper[G].Navn, S + FVector2D(16, Grupper[G].Mer ? M - 6 : M), C); if (Grupper[G].Mer) P->Tekst(Grupper[G].Mer, S + FVector2D(16, M + 6), C);
	}
	for (int32 I = 0; I < K.Num(); ++I)
	{
		const bool bFri = I == UE_ARRAY_COUNT(Yrker), bNaa = A->jobb == Jobbvalg(I), bO = Jo == I; const FVector2D Q = K[I].Sted + Inn - FVector2D(0, bO ? 2 : 0); const double M = K[I].Str.X * 0.5; const uint32 C = bFri ? 0x6b7a9e : Grupper[Yrker[I].Gruppe].Farge;
		P->Panel(Q, K[I].Str, bNaa ? Farge(C) : bO ? Farge(0x3a4f86) : Farge(Panelfarge), 0.0); if (bFri) { P->Tekst(TEXT("Free time"), Q + FVector2D(M, 5), bNaa || bO ? FLinearColor::White : Farge(Krem), 1.0, 0.5); continue; }
		int32 N = 0; for (const Folk& F : Bygd.folk) N += !F.barn && F.jobb == Yrker[I].Jobb;
		Ikon(Yrker[I].Ikon, Q + FVector2D(M, 13), Yrker[I].Skala); P->Tekst(Yrker[I].Navn, Q + FVector2D(M, 24), bNaa || bO ? FLinearColor::White : Farge(Krem), 1.0, 0.5); if (N) P->Tekst(FString::FromInt(N), Q + FVector2D(K[I].Str.X - 4, 3), bNaa ? FLinearColor::White : Farge(C), 1.0, 1.0);
	}
	P->Tekst(TEXT("Or click a tree, a rock, a field..."), FVector2D(H.X + Str.X - 10, K.Last().Sted.Y + Inn.Y + 5), Svak, 1.0, 1.0);
}
