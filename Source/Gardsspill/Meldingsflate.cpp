// Beskjedene øverst til venstre: de ligger over alle paneler og kartet, like slås sammen, og et klikk går dit det skjedde.
// Den som trenger hjelp utenfor bildet, får et ansikt med pil i kanten. What happened viser det siste som har skjedd. Hva som meldes, avgjøres i LesHendelser i Flate.cpp
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double LENGE = 7.0, RADH = 22.0, HOPP = 26.0, VIS = 34.0, IKONB = 20.0, ANSIKT = 26.0; // sekunder på skjermen, en beskjed, avstanden til neste, knappen Show, plassen til ikonet, og ansiktet i kanten
constexpr double LRAD = 19.0, LHODE = 28.0; constexpr int32 LRADER = 8, HUSKER = 40; // What happened
}

// ------------------------------------------------ køen
int32 ASkog::Maksmeldinger() const { return Livssiden() || Apent == EPanel::Byen ? 1 /* slekten og livshistorien fyller skjermen, og har plass til én mellom fanene og krysset */ : bKart ? 1 /* resten ville dekket topplinja på kartet */ : Apent == EPanel::Tall || Apent == EPanel::Nytt || Nabotegning.Midt() || Slaget ? 2 : SYNLIG; } // flere ville dekket det spilleren leser

void ASkog::Skriv(FMelding& M) const
{
	if (M.Navn.IsEmpty()) return;
	const int32 N = M.Navn.Num(); M.Tekst = M.Foran + (N == 1 ? M.Navn[0] + M.Hale : (N == 2 ? M.Navn[0] + TEXT(" and ") + M.Navn[1] : FString::Printf(TEXT("%s and %d others"), *M.Navn[0], N - 1)) + M.FlereHale);
}

void ASkog::Meld(FMelding M)
{
	M.Dag = Bygd.Dag(); M.Tikk = Bygd.tikk; M.Nr = ++Meldingsnr; Skriv(M);
	// det samme som står der fra før, eller venter, gjelder nå flere
	if (!M.Navn.IsEmpty()) for (FMelding& G : Meldinger) if (G.Slag == M.Slag && G.Foran == M.Foran && G.Hale == M.Hale && !G.Navn.IsEmpty())
	{
		for (int32 I = 0; I < M.Navn.Num(); ++I) if (M.Folk[I] ? !G.Folk.Contains(M.Folk[I]) : !G.Navn.Contains(M.Navn[I])) { G.Navn.Add(M.Navn[I]); G.Folk.Add(M.Folk[I]); }
		Skriv(G); G.Tid = FMath::Min(G.Tid, 0.5); G.Dag = M.Dag; G.Tikk = M.Tikk;
		Siste.RemoveAll([&G](const FMelding& L) { return L.Nr == G.Nr; }); Siste.Add(G); return;
	}
	// den samme setningen to ganger er én beskjed med nytt klokkeslett, for eksempel at ingen skaffer mat, som sies hver morgen
	if (M.Slag == Hendelse::Nytt && M.Folk.IsEmpty()) for (TArray<FMelding>* A : {&Meldinger, &Siste}) A->RemoveAll([&M](const FMelding& G) { return G.Slag == M.Slag && G.Tekst == M.Tekst && G.Folk == M.Folk; });
	if (M.Slag >= 0 || M.bIlle || M.Ikon) { Siste.Add(M); if (Siste.Num() > HUSKER) Siste.RemoveAt(0); } // svar på et klikk er ikke noe som har skjedd
	const int32 Maks = Maksmeldinger(); int32 I = Meldinger.Num(); if (M.bIlle) while (I > Maks && !Meldinger[I - 1].bIlle) --I;
	Meldinger.Insert(M, I);
	// blir køen lang, for eksempel når tiden går fort, ryker de eldste gode nyhetene som venter
	while (Meldinger.Num() > 16) { int32 K = Maks; while (K < Meldinger.Num() - 1 && Meldinger[K].bIlle) ++K; Meldinger.RemoveAt(K); }
}

void ASkog::StellMeldinger(double Dt)
{
	Meldinger.RemoveAll([](const FMelding& M) { return M.Gjelder && !M.Gjelder(); }); // saken er over
	if (Slaget) Meldinger.RemoveAll([](const FMelding& M) { return !M.bIlle; }); // mens de slåss, vises bare det som haster. Resten står i What happened
	// handelsfolk som venter på svar, har sin egen lapp under dagen med det samme tilbudet. Da sies det ikke to steder
	if (!bKart && !Nabotegning.Midt() && Apent != EPanel::Byen) for (int32 I = 0; I < Saker.Num(); ++I) if (!Saker[I].fare && !Sakskjult(I)) { const FString Lapp = FString(UTF8_TO_TCHAR(Saker[I].tittel.c_str())) + TEXT(" "); Meldinger.RemoveAll([&Lapp](const FMelding& M) { return !M.bIlle && M.Tekst.StartsWith(Lapp); }); }
	const int32 Maks = Maksmeldinger(); if (MeldingUnder(Mus)) return; // den man peker på, blir stående
	for (int32 I = 0; I < FMath::Min(Maks, Meldinger.Num()); ++I) Meldinger[I].Tid += Dt;
	Meldinger.RemoveAll([](const FMelding& M) { return M.Tid > LENGE && !M.bFast; });
	// venter det noe mer som er like viktig, gir den som har stått lengst, fra seg plassen etter tjue sekunder. Ellers stopper køen når ingen klikker
	if (Meldinger.Num() > Maks && Meldinger[Maks].bIlle) { int32 E = 0; for (int32 I = 1; I < Maks; ++I) if (Meldinger[I].Tid > Meldinger[E].Tid) E = I; if (Meldinger[E].Tid > 20.0) Meldinger.RemoveAt(E); }
	// venter det en rød beskjed, gir en god nyhet som har stått en stund, fra seg plassen
	if (Meldinger.Num() > Maks && Meldinger[Maks].bIlle) for (int32 I = 0; I < Maks; ++I) if (!Meldinger[I].bIlle && Meldinger[I].Tid > 2.0) { Meldinger.RemoveAt(I); break; }
}

// ------------------------------------------------ hvor de står
const Folk* ASkog::Den(int32 Id) const { for (const Folk& F : Bygd.folk) if (F.id == Id) return &F; return nullptr; }
bool ASkog::Harmaal(const FMelding& M) const { if (M.Sted.X >= 0.0) return true; for (const int32 Id : M.Folk) if (Den(Id)) return true; return false; }

TArray<ASkog::FMeldeboks> ASkog::Meldebokser() const
{
	// under varene til venstre når det er fritt der, ellers mellom varene og dagen, eller rett under dem. Er statistikken åpen, vises bare de første som får plass der oppe, og ellers én under den, så fanene aldri dekkes
	TArray<FMeldeboks> Ut; int32 N = FMath::Min(Maksmeldinger(), Meldinger.Num()); if (!N || bMeny || Start > 0.0) return Ut;
	TArray<double> L; double Storst = 0.0; for (int32 I = 0; I < N; ++I) { const FMelding& M = Meldinger[I]; L.Add(FMath::RoundToDouble(P->Bredde(M.Tekst) + 20.0 + (Portrettet(M) || M.Ikon ? IKONB : 0.0) + (Harmaal(M) ? VIS + 6.0 : 0.0))); Storst = FMath::Max(Storst, L[I]); }
	const double B = Flatebredde(), Fra = Sisteknapp().Sted.X + Sisteknapp().Str.X + 8.0, Til = B - MARG - Hoyre - 8.0; bool bOver = Storst <= Til - Fra; TArray<int32> Vises; for (int32 I = 0; I < N; ++I) Vises.Add(I);
	// oversikten fyller hele skjermen, så der står den første som får plass i toppen, mellom fanene og krysset
	if (Apent == EPanel::Byen) { const FBoks M = Byboks(); const TArray<FTallsted> F = Byfaner(); const double X0 = F.Last().Boks.Sted.X + F.Last().Boks.Str.X + 12.0, X1 = M.Sted.X + M.Str.X - 52.0; for (const int32 I : Vises) if (L[I] <= X1 - X0) { Ut.Add({Meldinger[I].Nr, {FVector2D(X1 - L[I], M.Sted.Y + 4.0), FVector2D(L[I], RADH)}}); return Ut; } }
	// er et stort panel åpent, står bare de som får plass mellom, for under ville de dekket fanene. Resten står i What happened. Får ingen plass, står én under statistikken
	const bool bLavt = Kompakt() && Apent == EPanel::Folk; if (!bOver && (Apent == EPanel::Tall || bKart || Nabotegning.Midt() || bLavt)) { TArray<int32> Korte; Storst = 0.0; for (const int32 I : Vises) if (L[I] <= Til - Fra) { Korte.Add(I); Storst = FMath::Max(Storst, L[I]); } bOver = !Korte.IsEmpty(); if (bOver) Vises = Korte; else Vises.SetNum(1); }
	double Midt = bOver ? FMath::Clamp(B * 0.5, Fra + Storst * 0.5, Til - Storst * 0.5) : B * 0.5, Topp = bOver ? MARG + 1.0 : LISTETOPP;
	TArray<FBoks> Paneler; if (Apent == EPanel::Varer) Paneler.Add(Varemeny()); if (Apent == EPanel::Nytt) Paneler.Add(Nyttboks()); if (Vinterpanel()) Paneler.Add(Vinterboks()); if (Hytta()) Paneler.Add(Hytteboks()); if (Skolen()) Paneler.Add(Skoleboks()); if (Aakeren()) Paneler.Add(Aakerboks()); if (Apent == EPanel::Aand) Paneler.Add(Aandboks()); if (Plassen()) Paneler.Add(Plassboks()); if (Valgt) Paneler.Add({Panelsted, Panelmaal()}); for (int32 I = 0; I < Saker.Num(); ++I) Paneler.Add(Sakboks(I));
	if (!bOver && bKart) // øverst på selve kartet, under topplinja, eller det første stedet lenger ned der den ikke dekker en by, en pil eller et navn
	{
		FVector2D H, S; Kartflate(H, S); Topp = H.Y + 4.0; const double Halv = L[Vises[0]] * 0.5 + 1.0; const auto Fritt = [&](double Y) { const FBox2D K(FVector2D(Midt - Halv, Y), FVector2D(Midt + Halv, Y + RADH)); return !Nabotegning.Kartnavn().ContainsByPredicate([&](const FBox2D& A) { return A.Intersect(K); }); };
		for (double Y = Topp; Y + RADH <= H.Y + S.Y; Y += 4.0) if (Fritt(Y)) { Topp = Y; break; }
	}
	else if (!bOver && Apent == EPanel::Tall) { const FBoks T = Tallboks(); Topp = T.Sted.Y >= MARG + DAGH + RADH + 2.0 ? MARG + DAGH + 1.0 : T.Sted.Y + T.Str.Y + 4.0; } else if (!bOver && (Nabotegning.Midt() || bLavt)) Topp = MARG + DAGH + 1.0; // stripen mellom dagen og panelet
	else if (Apent != EPanel::Tall && !bKart && !Nabotegning.Midt() && !bLavt)
	{
		// i et smalt vindu ligger de lave panelene der beskjedene ellers står. Da står de ved siden av, og er det ikke plass der, under
		const double Hh = Vises.Num() * HOPP; const auto Fritt = [&](double X, double Y) { if (X < MARG || X + Storst > B - MARG) return false; const FBoks K{FVector2D(X, Y), FVector2D(Storst, Hh)}; return !Paneler.ContainsByPredicate([&](const FBoks& Q) { return Q.Treffer(K); }); };
		if (Fritt(MARG, LISTETOPP)) { for (int32 J = 0; J < Vises.Num(); ++J) Ut.Add({Meldinger[Vises[J]].Nr, {FVector2D(MARG, LISTETOPP + J * HOPP), FVector2D(L[Vises[J]], RADH)}}); return Ut; } // under varene til venstre, for midt på skjermen dekker de bygda
		if (bOver && !Fritt(Midt - Storst * 0.5, Topp)) { Midt = B * 0.5; Topp = LISTETOPP; } // stabelen når ned i et panel, så alle flyttes ut av raden øverst og ved siden av det
		if (const double X0 = Midt - Storst * 0.5; !Fritt(X0, Topp))
		{
			TArray<double> Steder; for (const FBoks& Q : Paneler) { Steder.Add(Q.Sted.X + Q.Str.X + 6.0); Steder.Add(Q.Sted.X - 6.0 - Storst); }
			if (const double* X = Steder.FindByPredicate([&](double Q) { return Fritt(Q, Topp); })) Midt = *X + Storst * 0.5; else for (int32 I = 0; I < Paneler.Num() && !Fritt(X0, Topp); ++I) for (const FBoks& Q : Paneler) if (Q.Treffer({FVector2D(X0, Topp), FVector2D(Storst, Hh)})) Topp = Q.Sted.Y + Q.Str.Y + 6.0; // under ett panel kan det ligge et til
		}
	}
	if (bOver) while (Vises.Num() > 1 && Paneler.ContainsByPredicate([&](const FBoks& Q) { return Q.Treffer({FVector2D(Midt - L[Vises.Last()] * 0.5, Topp + (Vises.Num() - 1) * HOPP), FVector2D(L[Vises.Last()], RADH)}); })) Vises.Pop(); // den nederste viker for et panel som står høyt
	for (int32 J = 0; J < Vises.Num(); ++J) { const int32 I = Vises[J]; Ut.Add({Meldinger[I].Nr, {FVector2D(FMath::RoundToDouble(Midt - L[I] * 0.5), Topp + J * HOPP), FVector2D(L[I], RADH)}}); }
	return Ut;
}

const Folk* ASkog::Portrettet(const FMelding& M) const { return !M.Ikon && !M.Folk.IsEmpty() ? Den(M.Folk[0]) : nullptr; }

// Ansiktene i kanten: en for hver rød beskjed på skjermen der den det gjelder, er utenfor bildet
TArray<ASkog::FKantpil> ASkog::Kantpiler() const
{
	TArray<FKantpil> Ut; if (bKart || Apent == EPanel::Tall || Apent == EPanel::Byen || Dra == EDra::Bygg) return Ut;
	const double B = Flatebredde();
	for (const FMeldeboks& Mb : Meldebokser()) if (const FMelding* M = Meldinger.FindByPredicate([&Mb](const FMelding& Q) { return Q.Nr == Mb.Nr; }); M && M->bIlle) for (int32 J = 0; J < M->Folk.Num(); ++J)
	{
		const int32 Id = M->Folk[(M->Neste + J) % M->Folk.Num()]; const FVis* V = Den(Id) ? Vis.Find(Id) : nullptr; if (!V) continue;
		const FVector2D Q = FraVerden(V->Sted - FVector2D(0, 20)); if (Q.X >= 0.0 && Q.X <= B && FraVerden(V->Sted).Y >= 0.0 && FraVerden(V->Sted - FVector2D(0, 34)).Y <= 540.0) break; // den er i bildet, om så bare hodet
		FKantpil K; K.Nr = M->Nr; K.Folk = Id; K.Retning = Q.X < 0.0 ? 0 : Q.X > B ? 1 : Q.Y < 0.0 ? 2 : 3; const double Ut1 = MARG + 8.0;
		K.Boks = {FVector2D(FMath::Clamp(Q.X - ANSIKT * 0.5, Ut1, B - Ut1 - ANSIKT), FMath::Clamp(Q.Y - ANSIKT * 0.5, LISTETOPP + 3 * HOPP + 14.0, 440.0)), FVector2D(ANSIKT, ANSIKT)};
		// ligger noe annet der, flyttes ansiktet nedover til det er fritt
		const auto Opptatt = [&] { if ((Vinterpanel() && K.Boks.Treffer({Vintersted(), FVector2D(VB, VH + Rasjonh)})) || (Apent == EPanel::Bygg && K.Boks.Treffer(Byggmeny())) || (Apent == EPanel::Folk && K.Boks.Treffer(Folkeliste().Boks)) || (Apent == EPanel::Varer && K.Boks.Treffer(Varemeny())) || (Apent == EPanel::Stille && K.Boks.Treffer(Stilleboks())) || (Apent == EPanel::Nytt && K.Boks.Treffer(Nyttboks())) || (Apent == EPanel::Aand && K.Boks.Treffer(Aandboks())) || (Valgt && K.Boks.Treffer({Panelsted, Panelmaal()}))) return true; for (int32 I = 0; I < Saker.Num(); ++I) if (K.Boks.Treffer(Sakboks(I))) return true; for (const FKantpil& A : Ut) if (K.Boks.Treffer(A.Boks)) return true; return false; };
		while (K.Boks.Sted.Y <= 448.0 && Opptatt()) K.Boks.Sted.Y += 8.0;
		if (K.Boks.Sted.Y <= 448.0) Ut.Add(K); break;
	}
	return Ut;
}

int32 ASkog::MeldingUnder(FVector2D Skjerm) const // nummeret på beskjeden, eller 0. Et ansikt i kanten hører til beskjeden sin
{
	if (Meldinger.IsEmpty() || bMeny || Start > 0.0) return 0; const FVector2D F = TilFlate(Skjerm);
	for (const FMeldeboks& M : Meldebokser()) if (M.Boks.Har(F)) return M.Nr;
	for (const FKantpil& K : Kantpiler()) if (K.Boks.Har(F)) return K.Nr;
	return 0;
}

// ------------------------------------------------ å gå dit
bool ASkog::Gaatil(FMelding& M)
{
	if (!Harmaal(M)) { M.Neste = M.Folk.Num(); return false; }
	Aapnekart(false); const int32 N = M.Folk.Num();
	if (M.Sted.X < 0.0 || M.bPerson) for (int32 K = 0; K < N; ++K) // gjelder den flere, går neste klikk til neste person
	{
		const int32 I = (M.Neste + K) % N, Id = M.Folk[I]; const FVis* V = Den(Id) ? Vis.Find(Id) : nullptr; if (!V) continue;
		M.Neste = M.Neste + K + 1; Apent = EPanel::Ingen; Hytte = Folges = 0; Kameramal = V->Sted - FVector2D(0, 20); Velg(Id, true); if (M.bFast) Kortfane = sykdom::Trinnet(Den(Id)->syk) >= sykdom::Trinn::Verre ? KORT_BEHOV : KORT_VENNER; return true;
	}
	M.Neste = N; if (M.Sted.X < 0.0) return false;
	// ingen å vise fram: stedet, og det som står der. Huspanelet kobles inn her når det kommer
	Apne(EPanel::Ingen); Hytte = Folges = 0; Kameramal = M.Sted; const FIntPoint Q = Rute(M.Sted);
	if (const Ting* T = Bygd.Paa(Q.X, Q.Y)) { if (T->slag == Slag::Tomt) { Plassvalgt = T->id; Apne(EPanel::Plass); } else if (Bygd::Plassen(T->slag)) VelgHytte(T->id); }
	return true;
}

void ASkog::Meldingsklikk(int32 Nr)
{
	const int32 I = Meldinger.IndexOfByPredicate([Nr](const FMelding& M) { return M.Nr == Nr; }); if (I == INDEX_NONE) return;
	if (!Gaatil(Meldinger[I])) Lyd->Spill(ELyd::Slipp);
	if (Meldinger[I].Neste >= Meldinger[I].Folk.Num()) Meldinger.RemoveAt(I); // alle er sett. Den står fortsatt i What happened
}

// ------------------------------------------------ What happened
ASkog::FBoks ASkog::Nyttboks() const
{
	double B = P->Bredde(TEXT("What happened")) + P->Bredde(TEXT("Click to go there")) + 90.0; const int32 N = FMath::Min(LRADER, Siste.Num()); for (int32 I = 0; I < N; ++I) { const FMelding& M = Siste.Last(I); B = FMath::Max(B, 34.0 + P->Bredde(M.Tekst) + 14.0 + P->Bredde(Naar(M)) + 14.0); }
	return {FVector2D(FMath::Clamp(Nyttikon().Sted.X - 60.0, MARG, FMath::Max(MARG, Flatebredde() - MARG - B)), LISTETOPP), FVector2D(B, LHODE + FMath::Max(1, N) * (LRAD + 2.0) + 6.0)};
}
ASkog::FBoks ASkog::Nyttrad(int32 I) const { const FBoks B = Nyttboks(); return {B.Sted + FVector2D(6.0, LHODE + I * (LRAD + 2.0)), FVector2D(B.Str.X - 12.0, LRAD)}; }
int32 ASkog::NyttUnder(FVector2D Skjerm) const // raden, med den nyeste som 0, eller -1
{
	if (Apent != EPanel::Nytt || bMeny || bKart || MeldingUnder(Skjerm)) return -1; const FVector2D F = TilFlate(Skjerm);
	for (int32 I = 0; I < FMath::Min(LRADER, Siste.Num()); ++I) if (Nyttrad(I).Har(F)) return I;
	return -1;
}
void ASkog::Nyttklikk(int32 I) { if (Siste.IsValidIndex(Siste.Num() - 1 - I)) if (FMelding M = Siste.Last(I); Harmaal(M)) { Gaatil(M); Siste.Last(I).Neste = M.Neste; } }
FString ASkog::Naar(const FMelding& M) const
{
	const int32 D = Bygd.Dag() - M.Dag; return D <= 0 ? (Bygd.tikk - M.Tikk < DOGN / 12 ? TEXT("now") : TEXT("today")) : D == 1 ? FString(TEXT("yesterday")) : FString::Printf(TEXT("%d days ago"), D);
}

// ------------------------------------------------ tegningen
void ASkog::TegnMeldingsbilde(const FMelding& M, FVector2D Midt, float A)
{
	if (const Folk* F = Portrettet(M)) { if (A > 0.5f) Ansikt(*F, Midt - FVector2D(8.5, 8.5), 17.0, Farge(M.bIlle ? 0xb23a34 : 0x3f5590)); return; }
	if (!M.Ikon) return;
	if (FCString::Strcmp(M.Ikon, TEXT("hjerte")) == 0) { if (A > 0.5f) Hjerte(Midt, 1.3); } else Ikon(M.Ikon, Midt, M.Ikon[0] == TCHAR(0x72) ? 0.5 : M.Ikon[0] == TCHAR(0x75) ? 0.3 : 0.7, A); // r_ er redskap og ulv_ er ulven, som er større
}

void ASkog::TegnMeldinger()
{
	Meldeboks.Reset(); if (bMeny) return; const int32 Over = MeldingUnder(Mus);
	for (const FMeldeboks& K : Meldebokser())
	{
		Meldeboks.Add(K.Boks);
		const FMelding& M = *Meldinger.FindByPredicate([&K](const FMelding& Q) { return Q.Nr == K.Nr; }); const float A = static_cast<float>(FMath::Clamp(M.bFast ? M.Tid * 5.0 : FMath::Min(M.Tid * 5.0, (LENGE - M.Tid) * 2.0), 0.0, 1.0));
		const bool bBilde = Portrettet(M) || M.Ikon; const FVector2D H = K.Boks.Sted - FVector2D(0, 6.0 * FMath::Exp(-M.Tid * 9.0)); if (M.bIlle) P->Panel(H - FVector2D(1.5, 1.5), K.Boks.Str + FVector2D(3, 3), Farge(Rodt, A), 2.0);
		P->Panel(H, K.Boks.Str, Farge(Over == M.Nr ? Panelfarge : Morkt, (M.bIlle ? 1.0f : 0.92f) * A), M.bIlle ? 0.0 : 2.0); TegnMeldingsbilde(M, H + FVector2D(14, 11), A); P->Tekst(M.Tekst, H + FVector2D(10 + (bBilde ? IKONB - 2.0 : 0.0), 6), Klar(M.Tone, A));
		if (Harmaal(M)) { const FVector2D S = H + FVector2D(K.Boks.Str.X - VIS - 3.0, 3.0); P->Panel(S, FVector2D(VIS, RADH - 6.0), Klar(Over == M.Nr ? Farge(Krem) : Farge(Gull), A), 0.0); P->Tekst(TEXT("Show"), S + FVector2D(VIS * 0.5, 3.0), Farge(Morkt, A), 1.0, 0.5, false); }
	}
	for (const FKantpil& K : Kantpiler()) if (const Folk* F = Den(K.Folk))
	{
		const FVector2D H = K.Boks.Sted, M = H + K.Boks.Str * 0.5; const FLinearColor C = Farge(Over == K.Nr ? 0xff8a7c : Rodt); P->Panel(H - FVector2D(2, 2), K.Boks.Str + FVector2D(4, 4), C, 1.0); Ansikt(*F, H, ANSIKT, Farge(0xb23a34));
		const double Hopp = 1.0 + FMath::Sin(Tid * 5.0), Ut = ANSIKT * 0.5 + 3.0 + Hopp; for (int32 I = 0; I < 6; ++I) { const double L = 12.0 - 2 * I; if (K.Retning < 2) P->Flate(FVector2D(K.Retning ? M.X + Ut + I : M.X - Ut - I - 1.0, M.Y - L * 0.5), FVector2D(1, L), C); else P->Flate(FVector2D(M.X - L * 0.5, K.Retning == 3 ? M.Y + Ut + I : M.Y - Ut - I - 1.0), FVector2D(L, 1), C); }
	}
}

void ASkog::TegnNytt()
{
	if (Apent != EPanel::Nytt) return;
	const FBoks B = Nyttboks(); const int32 N = FMath::Min(LRADER, Siste.Num()), Over = NyttUnder(Mus); const FLinearColor Svak = Farge(0x8f9cc4); P->Panel(B.Sted, B.Str, Farge(Morkt, 0.94f), 2.0); Paneltopp(B, TEXT("What happened"), Farge(Gull), N ? TEXT("Click to go there") : TEXT(""), TEXT("N"), 12.0 + P->Bredde(TEXT("What happened")));
	if (!N) { P->Tekst(TEXT("Nothing yet"), B.Sted + FVector2D(10, LHODE + 5.0), Svak); return; }
	for (int32 I = 0; I < N; ++I)
	{
		const FMelding& M = Siste.Last(I); const FBoks K = Nyttrad(I); const bool bKan = Harmaal(M); if (bKan) P->Panel(K.Sted, K.Str, Farge(Over == I ? 0x3a4f86 : Panelfarge), 0.0);
		TegnMeldingsbilde(M, K.Sted + FVector2D(12, LRAD * 0.5), 1.0f); P->Tekst(M.Tekst, K.Sted + FVector2D(24, 5), M.Tone); P->Tekst(Naar(M), K.Sted + FVector2D(K.Str.X - 7.0, 5), Svak, 1.0, 1.0);
	}
}
