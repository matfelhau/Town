// Folk på flaten: portrettene eller feltene nede til venstre, folkelisten og jobbpanelet, både hvordan de tegnes og hva musa treffer.
// Jobbene og gruppene kommer fra Yrker og Grupper i Tegnehjelp.h. En ny jobb er én ny linje der
#include "Tegnehjelp.h"
#include "Kjerne/Jobbvalg.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr int32 KOLONNER = 4, REKKE = 12;                                    // jobber per linje i jobbpanelet, og ansikter per linje i folkelisten
constexpr double YB = 69.0, YH = 40.0, GB = 70.0, HODE = 58.0, FOT = 28.0, LAVTOPP = 34.0, RAADH = 28.0, RAADB = 92.0, FORDELH = 30.0; constexpr int32 RAAD = 3;   // LAVTOPP: toppen når jobbene står i to lave rader. jobbpanelet: en jobb, bredden på gruppenavnet, toppen med fanene, og bunnen
constexpr double LB = 284.0, LH = 29.0, LINJE = 24.0, TITTEL = 15.0, LUFT = 5.0, LTOPP = 28.0, ANSIKT = 22.0; // folkelisten: en kolonne, en rad, hver ekstra linje med ansikter, overskriften, og toppen med fanene
constexpr double LISTEBREDDE = 2 * LB + 22.0;
constexpr double PB = 40.0, PH = 41.0, PANSIKT = 26.0, KORTLUFT = 6.0; constexpr int32 PERLINJE = 14; // familiene: plassen til en person med navnet under, ansiktet, luften mellom kortene, og så mange på en linje
const FLinearColor Svak = Farge(0x8f9cc4); constexpr uint32 SYKT = 0xb6e07a; // rammen rundt en som er syk
// Grunnene til at noen med jobb ikke får gjort den, og fanen i byggemenyen som hjelper. Uten fane viser knappen personen
const struct { Grunn G; const TCHAR* Tekst; int32 Fane; } Hinder[] =
{
	{Grunn::FulltLager, TEXT("Storage is full"), LAGRE}, {Grunn::IngenLager, TEXT("No storage within reach"), LAGRE}, {Grunn::IngenAaker, TEXT("No field within reach"), MATBYGG}, {Grunn::IngenTomt, TEXT("Nothing to build"), BOLIGER},
	{Grunn::IngenVann, TEXT("No path to the water"), -1}, {Grunn::IngenTraer, TEXT("No trees within reach"), -1}, {Grunn::IngenStein, TEXT("No rocks within reach"), -1}, {Grunn::ManglerVed, TEXT("Waiting for wood"), -1}, {Grunn::ManglerStein, TEXT("Waiting for stone"), -1},
	{Grunn::Innestengt, TEXT("Can't get out"), -1}, {Grunn::IngenHytte, TEXT("No hut with room"), -1}, {Grunn::IngenSkole, TEXT("No school to teach in"), BOLIGER}, {Grunn::VenterBud, TEXT("Hut is full, needs a courier"), -1}, {Grunn::FaaTraer, TEXT("Too few trees by the hut"), -1}, {Grunn::IngenBaer, TEXT("Nothing to gather in winter"), -1}, {Grunn::AltSett, TEXT("Nothing new to explore"), -1},
};
constexpr double SB = 262.0, SH = 23.0, STOPP = 24.0; constexpr int32 STILLERADER = 8, FLOKK = 2, VARTE = 8 /* sekunder */; // panelet over dem som står stille: bredden, en rad og toppen
}

// ------------------------------------------------ hvor alt står
bool ASkog::Kortrad() const { return static_cast<int32>(Bygd.folk.size()) <= KORTREKKE && Kortsted(static_cast<int32>(Bygd.folk.size())).X + MELLOM + STILLEB <= Verktoyknapp(0).Sted.X; } // på en smal skjerm må raden og Stuck få plass ved siden av verktøylinjen. Plassen til Stuck er alltid med, så raden ikke skifter når noen blir stående

TArray<ASkog::FFelt> ASkog::Folkefelt() const
{
	TArray<FFelt> Ut; double X = MARG; const auto Legg = [&](FFelt& F, double Bredde) { F.Boks = {FVector2D(X, 540.0 - MARG - KH), FVector2D(Bredde, KH)}; X += Bredde + 2 * MELLOM; Ut.Add(MoveTemp(F)); };
	FFelt Fast{STILLE, TEXT("Stuck"), {}, {}}; for (const FStille& S : Stillefolk()) { for (const int32 Id : S.Hvem) Fast.Hvem.AddUnique(Id); if (S.Hinder < 0) Fast.Navn = TEXT("Help"); }
	if (Kortrad()) { X = Kortsted(static_cast<int32>(Bygd.folk.size())).X + MELLOM; if (Fast.Hvem.Num()) Legg(Fast, STILLEB); return Ut; }
	FFelt Alle{FOLK, TEXT("People"), {}, {}}, Ledige{LEDIGE, TEXT("Free"), {}, {}}, Nod{NOD, nullptr, {}, {}}; bool bSulten = false, bKald = false, bSyk = false;
	for (const Folk& F : Bygd.folk) { Alle.Hvem.Add(F.id); if (!F.barn && F.jobb == Jobb::Ingen) Ledige.Hvem.Add(F.id); if (Trenger(F)) { Nod.Hvem.Add(F.id); bSulten |= F.sult < SULTEN; bKald |= F.kald(); bSyk |= Syk(F); } }
	Nod.Navn = bSulten + bKald + bSyk > 1 ? TEXT("In need") : bKald ? TEXT("Cold") : bSyk ? TEXT("Sick") : TEXT("Hungry");
	Legg(Alle, 58.0); if (Ledige.Hvem.Num()) Legg(Ledige, 50.0); if (Nod.Hvem.Num()) Legg(Nod, 62.0); if (Fast.Hvem.Num()) Legg(Fast, STILLEB); // de tre siste finnes bare når de gjelder noen
	return Ut;
}

ASkog::FListe ASkog::Folkeliste() const
{
	struct FDel { FString Navn; uint32 Farge; TArray<FListerad> Rader; }; TArray<FDel> Deler;
	const auto Hoyde = [](const FListerad& Rd) { return LH + FMath::Max(0, (Rd.Hvem.Num() - 1) / REKKE) * LINJE; };
	if (!bFamilier)
	{
		for (int32 G = 0; G < UE_ARRAY_COUNT(Grupper); ++G)
		{
			FDel D{Gruppenavn(G), Grupper[G].Farge, {}};
			for (const FYrke& Y : Yrker) if (Y.Gruppe == G) { FListerad Rd; Rd.Yrke = static_cast<int32>(&Y - Yrker); Rd.Navn = Y.Navn; Rd.Ikon = Y.Ikon; Rd.Skala = Y.Skala; for (const Folk& F : Bygd.folk) if (!F.barn && F.jobb == Y.Jobb) Rd.Hvem.Add(F.id); D.Rader.Add(Rd); }
			if (D.Rader.Num()) Deler.Add(D);
		}
		FListerad L, B; L.Navn = TEXT("Free"); B.Navn = TEXT("Children"); B.Ikon = TEXT("t_vaar"); B.Skala = 0.7; B.Farge = 0x8f9cc4; for (const Folk& F : Bygd.folk) if (F.barn) B.Hvem.Add(F.id); else if (F.jobb == Jobb::Ingen) L.Hvem.Add(F.id);
		FDel D{TEXT("Not working"), Gull, {L}}; if (B.Hvem.Num()) D.Rader.Add(B); Deler.Add(D);
	}
	else
	{
		// samme deling som reglene bruker når de gir familiene hvert sitt hus: et par med barna sine
		TMap<int32, TArray<int32>> Fam; TArray<int32> Alene; TSet<int32> Barna; for (const Folk& F : Bygd.folk) { if (F.barn) Barna.Add(F.id); const Folk* V = &F; if (F.barn) for (const int32 Id : {F.far, F.mor}) for (const Folk& Q : Bygd.folk) if (Q.id == Id) V = &Q; Fam.FindOrAdd(V->partner >= 0 ? FMath::Min(V->id, V->partner) : V->id).Add(F.id); }
		FDel Hus{TEXT("Own house"), Gront, {}}, Uten{TEXT("Waiting for a house"), Gull, {}}, En{TEXT("Living alone"), 0x8f9cc4, {}};
		for (auto& [Id, Hvem] : Fam)
		{
			if (Hvem.Num() < 2) { Alene.Append(Hvem); continue; }
			FListerad Rd; Rd.Hvem = Hvem; const Folk* Hode = nullptr; for (const int32 K : Hvem) for (const Folk& F : Bygd.folk) if (F.id == K && !F.barn) Hode = &F; Rd.Hvem.StableSort([&](int32 A, int32 B) { return !Barna.Contains(A) && Barna.Contains(B); }); // de voksne først
			(Hode && Bygd.Hjem(*Hode) >= 0 ? Hus : Uten).Rader.Add(Rd);
		}
		for (int32 I = 0; I < Alene.Num(); I += PERLINJE) { FListerad Rd; Rd.bBred = true; for (int32 J = I; J < FMath::Min(I + PERLINJE, Alene.Num()); ++J) Rd.Hvem.Add(Alene[J]); En.Rader.Add(Rd); } // en rad per linje, så en lang liste kan rulles
		for (FDel* D : {&Hus, &Uten, &En}) if (D->Rader.Num()) Deler.Add(*D);
	}

	FListe Ut; double Y[2] = {0.0, 0.0}, Alt = 0.0; for (const FDel& D : Deler) { Alt += TITTEL + LUFT; for (const FListerad& Rd : D.Rader) Alt += Hoyde(Rd); }
	const auto Tittel = [&](int32 K, const FDel& D) { if (Y[K] > 0.0) Y[K] += LUFT; FListerad Rd; Rd.Navn = D.Navn; Rd.Farge = D.Farge; Rd.bTittel = true; Rd.Boks = {FVector2D(8.0 + K * (LB + 6.0), Y[K]), FVector2D(LB, TITTEL)}; Ut.Rader.Add(Rd); Y[K] += TITTEL; };
	const auto Rad = [&](int32 K, FListerad Rd, const FDel& D) { if (!Rd.Farge) Rd.Farge = D.Farge; Rd.Boks = {FVector2D(8.0 + K * (LB + 6.0), Y[K]), FVector2D(LB, Hoyde(Rd) - 3.0)}; Y[K] += Hoyde(Rd); Ut.Rader.Add(Rd); };
	if (bFamilier) for (const FDel& D : Deler)
	{
		// kortene er så brede som familien trenger, og legges bortover til linjen er full
		Tittel(0, D); double X = 0.0, H = 0.0; for (FListerad Rd : D.Rader)
		{
			const FVector2D S(Rd.bBred ? 2 * LB + 6.0 : FMath::Min(PERLINJE, Rd.Hvem.Num()) * PB + 6.0, FMath::DivideAndRoundUp(Rd.Hvem.Num(), PERLINJE) * PH); if (X > 0.0 && X + S.X > 2 * LB + 6.5) { X = 0.0; Y[0] += H + KORTLUFT; H = 0.0; }
			Rd.Farge = D.Farge; Rd.Boks = {FVector2D(8.0 + X, Y[0]), S}; Ut.Rader.Add(Rd); X += S.X + KORTLUFT; H = FMath::Max(H, S.Y); if (Rd.bBred) { X = 0.0; Y[0] += H; H = 0.0; }
		}
		Y[0] += H;
	}
	else { int32 K = 0; for (const FDel& D : Deler) { double H = TITTEL + LUFT; for (const FListerad& Rd : D.Rader) H += Hoyde(Rd); if (K == 0 && Y[0] > 0.0 && Y[0] + H * 0.5 > Alt * 0.5) K = 1; Tittel(K, D); for (const FListerad& Rd : D.Rader) Rad(K, Rd, D); } }

	const double Innhold = FMath::Max(Y[0], Y[1]), Bunn = 540.0 - MARG - KH - 6.0, Oppe = Kompakt() ? MARG + DAGH + 26.0 + Panelmaal().Y + 6.0 : LISTETOPP, /* plass til jobbene over, og til en beskjed over dem */ Plass = FMath::Min(Innhold, Bunn - Oppe - LTOPP - 6.0);
	Ut.Boks = {FVector2D(MARG, Bunn - Plass - LTOPP - 6.0), FVector2D(LISTEBREDDE, Plass + LTOPP + 6.0)}; Ut.Maks = FMath::Max(0.0, Innhold - Plass); Ut.Synlig = Innhold > 0.0 ? Plass / Innhold : 1.0;
	// er listen for høy, rulles den. Det som ikke får plass i helhet, vises ikke
	const double Rullet = FMath::Clamp(Rull, 0.0, Ut.Maks); Ut.Rader.RemoveAll([&](const FListerad& Rd) { return Rd.Boks.Sted.Y < Rullet - 0.5 || Rd.Boks.Sted.Y + Rd.Boks.Str.Y > Rullet + Plass + 0.5; });
	for (FListerad& Rd : Ut.Rader) Rd.Boks.Sted += Ut.Boks.Sted + FVector2D(0, LTOPP - Rullet); return Ut;
}

FVector2D ASkog::Ansiktsted(const FListerad& Rd, int32 I) const
{
	// blir det mange i raden, legges ansiktene tettere
	if (bFamilier) return Rd.Boks.Sted + FVector2D(3.0 + (I % PERLINJE) * PB + (PB - PANSIKT) * 0.5, 3.0 + (I / PERLINJE) * PH);
	const double Fra = 110.0; const int32 N = FMath::Min(REKKE, Rd.Hvem.Num()); const double Mellom = FMath::Min(ANSIKT + 4.0, (Rd.Boks.Str.X - Fra - (Rd.Yrke >= 0 ? 48.0 : 4.0) - ANSIKT) / FMath::Max(1, N - 1));
	return Rd.Boks.Sted + FVector2D(Fra + (I % REKKE) * Mellom, 2.0 + (I / REKKE) * LINJE);
}

namespace { constexpr int32 LAVE = (static_cast<int32>(UE_ARRAY_COUNT(Yrker)) + 1) / 2; } // jobber per rad når de står lavt
FVector2D ASkog::Kompaktplass() const { const double H = Panelmaal().Y; return FVector2D(MARG, (Apent == EPanel::Folk && !Kortrad() ? Folkeliste().Boks.Sted.Y - 6.0 : 540.0 - MARG - KH - 8.0) - H); }
FVector2D ASkog::Panelmaal() const
{
	if (Kompakt()) return FVector2D(12.0 + LAVE * YB, LAVTOPP + 2 * YH + 4.0);
	int32 Linjer = 0, Flest = 1; for (int32 G = 0; G < UE_ARRAY_COUNT(Grupper); ++G) { int32 N = 0; for (const FYrke& Y : Yrker) N += Y.Gruppe == G; Linjer += (N + KOLONNER - 1) / KOLONNER; Flest = FMath::Max(Flest, FMath::Min(N, KOLONNER)); }
	return FVector2D(GB + Flest * YB + 4.0, HODE + (Mange() ? 0.0 : RAADH) + Linjer * YH + FOT + (Fordelfag() ? FORDELH : 0.0));
}

TArray<ASkog::FBoks> ASkog::Jobbknapper() const
{
	TArray<FBoks> Ut; Ut.SetNum(UE_ARRAY_COUNT(Yrker) + 1); double Y = HODE + (Mange() ? 0.0 : RAADH);
	if (Kompakt()) { for (int32 I = 0; I < UE_ARRAY_COUNT(Yrker); ++I) Ut[I] = {Panelsted + FVector2D(8.0 + (I % LAVE) * YB, LAVTOPP + (I / LAVE) * YH), FVector2D(YB - 4.0, YH - 4.0)}; Ut.Last() = {Panelsted + FVector2D(Panelmaal().X - 98.0, 6.0), FVector2D(66.0, 20.0)}; return Ut; }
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

// Det som passer best for den valgte, som snarveier over jobbene. Tallene er plassen i Yrker, og reglene står i Kjerne/Jobbvalg.cpp
TArray<int32> ASkog::Raad() const
{
	TArray<int32> Ut; const Folk* F = nullptr; for (const Folk& Q : Bygd.folk) if (Q.id == Valgt && !Mange()) F = &Q; if (!F) return Ut;
	for (const Jobb J : jobbvalg::Beste(Bygd, *F, RAAD)) for (int32 I = 0; I < UE_ARRAY_COUNT(Yrker); ++I) if (Yrker[I].Jobb == J) Ut.Add(I);
	return Ut;
}
// Faget fordelene nederst på kortet gjelder: jobben under musa, ellers den personen har, ellers det beste faget. 0 når personen ikke har noen fordeler, og da er det ikke satt av plass
int32 ASkog::Fordelfag(int32 Over) const
{
	const Folk* F = nullptr; for (const Folk& Q : Bygd.folk) if (Q.id == Valgt && !Mange()) F = &Q; const person::Fag Best = F && !F->barn ? Bygd.Bestefag(*F) : person::Fag::Ingen; if (Best == person::Fag::Ingen) return 0;
	if (Over >= 0 && Over < UE_ARRAY_COUNT(Yrker)) return static_cast<int32>(gard::Bygd::Faget(Yrker[Over].Jobb)); const person::Fag Naa = gard::Bygd::Faget(F->jobb); return static_cast<int32>(Bygd.Bonusene(*F, Naa).empty() ? Best : Naa);
}
ASkog::FBoks ASkog::Raadboks(int32 I) const { return {Panelsted + FVector2D(GB + I * RAADB, HODE), FVector2D(RAADB - 4.0, 20.0)}; }

// ------------------------------------------------ hva musa treffer
bool ASkog::PanelUnder(FVector2D Skjerm) const { return Valgt && FBoks{Panelsted, Panelmaal()}.Har(TilFlate(Skjerm)); }

int32 ASkog::JobbUnder(FVector2D Skjerm) const
{
	if (!Valgt || Kortside() != KORT_JOBB || Barn(Valgt)) return -1; // barn har knappene i Skoleflate.cpp
	const TArray<FBoks> K = Jobbknapper(); for (int32 I = 0; I < K.Num(); ++I) if (K[I].Har(TilFlate(Skjerm))) return I;
	const TArray<int32> Best = Raad(); for (int32 I = 0; I < Best.Num(); ++I) if (Raadboks(I).Har(TilFlate(Skjerm))) return Best[I]; return -1;
}
Jobb ASkog::Jobbvalg(int32 I) { return I < UE_ARRAY_COUNT(Yrker) ? Yrker[I].Jobb : Jobb::Ingen; }

int32 ASkog::KortUnder(FVector2D Skjerm) const
{
	const FVector2D F = TilFlate(Skjerm);
	if (Kortrad()) { for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I) { const FVector2D D = F - Kortsted(I); if (D.X >= 0.0 && D.Y >= -4.0 && D.X < KB + MELLOM && D.Y < KH + MARG) return Bygd.folk[I].id; } return 0; }
	if (Apent != EPanel::Folk) return 0;
	// det siste ansiktet ligger øverst der de overlapper
	for (const FListerad& Rd : Folkeliste().Rader) if (Rd.Boks.Har(F)) for (int32 I = Rd.Hvem.Num() - 1; I >= 0; --I) if (const double Sa = bFamilier ? PANSIKT : ANSIKT; FBoks{Ansiktsted(Rd, I), FVector2D(Sa, bFamilier ? PH - 4.0 : Sa)}.Har(F)) return Rd.Hvem[I]; // navnet under ansiktet hører med
	return 0;
}

int32 ASkog::FolkeknappUnder(FVector2D Skjerm) const
{
	const FVector2D F = TilFlate(Skjerm); for (const FFelt& Q : Folkefelt()) if (Q.Boks.Har(F)) return Q.Slag;
	if (Apent == EPanel::Folk) { const FVector2D H = Folkeliste().Boks.Sted; for (int32 I = 0; I < 2; ++I) if (Fane(H, I).Har(F)) return FANE_JOBBER + I; }
	if (Apent == EPanel::Folk && !bFamilier) for (const FListerad& Rd : Folkeliste().Rader) if (Rd.Yrke >= 0) for (const bool bPluss : {true, false}) if (Trinn(Rd, bPluss).Har(F)) return (bPluss ? PLUSS : MINUS) + Rd.Yrke;
	if (Apent == EPanel::Stille) for (int32 I = 0; I < FMath::Min(STILLERADER, Stillefolk().Num()); ++I) if (Stilleknapp(I).Har(F)) return HJELP + I;
	return -1;
}
ASkog::FBoks ASkog::Fane(FVector2D H, int32 I) { return {H + FVector2D(I ? 110.0 : 60.0, 5.0), FVector2D(I ? 58.0 : 46.0, 18.0)}; }
bool ASkog::ListeUnder(FVector2D Skjerm) const { return Apent == EPanel::Folk && Folkeliste().Boks.Har(TilFlate(Skjerm)); }

void ASkog::Folkeknapp(int32 Nr)
{
	if (Nr == FOLK) { Apne(Apent == EPanel::Folk ? EPanel::Ingen : EPanel::Folk); return; }
	if (Nr == STILLE) { Apne(Apent == EPanel::Stille ? EPanel::Ingen : EPanel::Stille); return; }
	if (Nr >= HJELP) { Hjelp(Nr - HJELP); return; }
	if (Nr >= PLUSS) { if (Folkets(selvstyre::Omraade::Jobber)) return; const bool bPluss = Nr < MINUS; Lyd->Spill(Endre(Yrker[Nr - (bPluss ? PLUSS : MINUS)].Jobb, bPluss) ? ELyd::Kort : ELyd::Feil); return; }
	if (Nr >= FANE_JOBBER) { bFamilier = Nr > FANE_JOBBER; Rull = 0.0; Lyd->Spill(ELyd::Klikk); return; }
	// Free og det røde feltet går til den neste det gjelder, så hvert klikk viser en ny
	for (const FFelt& F : Folkefelt()) if (F.Slag == Nr) { const int32 Id = F.Hvem[(F.Hvem.Find(Sistvist) + 1) % F.Hvem.Num()]; Sistvist = Id; Velg(Id, true); if (const FVis* V = Vis.Find(Id)) Kameramal = V->Sted - FVector2D(0, 20); return; }
}
void ASkog::Apne(EPanel Nytt) { Apent = Nytt; if (Nytt != EPanel::Ingen) Verktoy = EVerktoy::Ingen; Valgt = 0; bFraListe = false; Rull = 0.0; Lyd->Spill(Nytt == EPanel::Ingen ? ELyd::Slipp : ELyd::Klikk); }

// ------------------------------------------------ pluss og minus
ASkog::FBoks ASkog::Trinn(const FListerad& Rd, bool bPluss) { return {Rd.Boks.Sted + FVector2D(Rd.Boks.Str.X - (bPluss ? 22.0 : 43.0), 4.0), FVector2D(18.0, 18.0)}; }
int32 ASkog::Mangler(Jobb J) const
{
	int32 Har = 0, Trengs = 0; for (const Folk& F : Bygd.folk) Har += !F.barn && F.jobb == J;
	if (J == Jobb::Bygg) Trengs = !Bygd.Alle(Slag::Tomt).empty(); else if (J == Jobb::Dyrk) Trengs = !Bygd.Alle(Slag::Aaker).empty(); else if (J == Jobb::Laerer) { for (const Folk& F : Bygd.folk) if (Bygd::Skolebarn(F)) Trengs = !Bygd.Alle(Slag::Skole).empty(); } else if (const Arbeidsplass* A = Bygd::Plassen(J); A && J != Jobb::Fiske /* kan fiske fra land */) Trengs = static_cast<int32>(Bygd.Alle(A->slag).size()) * A->folk;
	return FMath::Max(0, Trengs - Har);
}
bool ASkog::Endre(Jobb J, bool bPluss)
{
	const Folk* Best = nullptr; for (const Folk& F : Bygd.folk) if (!F.barn && F.jobb == (bPluss ? Jobb::Ingen : J) && (!Best || (bPluss ? Dyktig(F, J) > Dyktig(*Best, J) : Dyktig(F, J) < Dyktig(*Best, J)))) Best = &F;
	return Best && Bygd.GiJobb(Best->id, bPluss ? J : Jobb::Ingen);
}

// ------------------------------------------------ de som står stille
TArray<ASkog::FStille> ASkog::Stillefolk() const
{
	TArray<FStille> Ut;
	for (const Bygd::Nod& N : Bygd.Trenger()) { FStille* S = Ut.FindByPredicate([&](const FStille& Q) { return Q.Ordre == N.ordre; }); if (!S) S = &Ut.Add_GetRef({-1, -1, {}, N.ordre, N.haster}); S->Hvem.Add(N.id); S->bHaster |= N.haster; }
	for (int32 I = 0; I < UE_ARRAY_COUNT(Hinder); ++I) for (const Folk& F : Bygd.folk)
	{
		if (F.barn || F.jobb == Jobb::Ingen || F.plan.gjor != Gjor::Ingenting || F.grunn != Hinder[I].G) continue;
		const int32 Vare1 = Hinder[I].G == Grunn::FulltLager ? F.vare : -1; FStille* S = Ut.FindByPredicate([&](const FStille& Q) { return Q.Hinder == I && Q.Vare == Vare1; }); if (!S) S = &Ut.Add_GetRef({I, Vare1, {}, behov::Ordre::Ingen, false}); S->Hvem.Add(F.id);
	}
	return Ut;
}
// Når flere har stått stille av samme grunn en stund, kommer det én rolig beskjed om dagen, og ikke et tegn over hver av dem
void ASkog::MeldStille()
{
	if (Tid - Stillesett < 1.0) return;
	Stillesett = Tid; const TArray<FStille> S = Stillefolk(); const int32 Dag = Bygd.Dag();
	// den som ikke spiser uten beskjed, kan dø av det. Én beskjed om dagen, lenge før
	for (const FStille& Q : S) if (Q.Ordre == behov::Ordre::Spis && Q.bHaster) if (FStilletid& M = Stillemeldt.FindOrAdd(-1); M.Dag != Dag) { M.Dag = Dag; Meld({Q.Hvem.Num() == 1 ? Navn(Q.Hvem[0]) + TEXT(" must eat soon. Click Help") : FString::Printf(TEXT("%d people must eat soon. Click Help"), Q.Hvem.Num()), nullptr, Farge(0xff8a7c), 0.0, true}); }
	for (int32 I = 0; I < UE_ARRAY_COUNT(Hinder); ++I)
	{
		int32 N = 0; for (const FStille& Q : S) if (Q.Hinder == I) N += Q.Hvem.Num();
		FStilletid& M = Stillemeldt.FindOrAdd(I); M.Siden = N >= FLOKK ? M.Siden + 1 : 0; if (M.Siden < VARTE || M.Dag == Dag) continue;
		M.Dag = Dag; Meld({FString::Printf(TEXT("%s: %d people can't do their jobs"), Hinder[I].Tekst, N), nullptr, Farge(Krem)});
	}
}

ASkog::FBoks ASkog::Stilleboks() const { const double H = STOPP + FMath::Min(STILLERADER, Stillefolk().Num()) * SH + 5.0; return {FVector2D(MARG, 540.0 - MARG - KH - 6.0 - H), FVector2D(SB, H)}; }
ASkog::FBoks ASkog::Stilleknapp(int32 I) const { return {Stilleboks().Sted + FVector2D(SB - 52.0, STOPP + I * SH + 1.0), FVector2D(43.0, 18.0)}; }
void ASkog::Hjelp(int32 I)
{
	const TArray<FStille> S = Stillefolk(); if (!S.IsValidIndex(I)) return; // den som sto der, er i gang igjen
	if (const int32 F = S[I].Hinder < 0 ? -1 : Hinder[S[I].Hinder].Fane; F >= 0) { Apne(EPanel::Bygg); Byggfane = F; return; }
	if (S[I].Ordre != behov::Ordre::Ingen) { std::vector<int> Hvem; for (const int32 Id : S[I].Hvem) Hvem.push_back(Id); Lyd->Spill(Bygd.GiOrdre(Hvem, S[I].Ordre) ? ELyd::Kort : ELyd::Feil); for (const int32 Id : S[I].Hvem) Kvitter(Id, Vis.FindOrAdd(Id).Sted); return; }
	const int32 Id = S[I].Hvem[(S[I].Hvem.Find(Sistvist) + 1) % S[I].Hvem.Num()]; Sistvist = Id; Velg(Id, true); if (const FVis* V = Vis.Find(Id)) Kameramal = V->Sted - FVector2D(0, 20);
}
void ASkog::TegnStille()
{
	const TArray<FStille> S = Stillefolk(); if (Apent != EPanel::Stille || S.IsEmpty()) return;
	const FBoks B = Stilleboks(); const int32 Knapp = PanelUnder(Mus) ? -1 : FolkeknappUnder(Mus); TSet<int32> Hvem; bool bBehov = false; for (const FStille& Q : S) { Hvem.Append(Q.Hvem); bBehov |= Q.Hinder < 0; } const int32 Alle = Hvem.Num();
	P->Panel(B.Sted, B.Str, Farge(Morkt, 0.94f), 2.0); Paneltopp(B, bBehov ? Alle == 1 ? FString(TEXT("1 person needs you")) : FString::Printf(TEXT("%d people need you"), Alle) : Alle == 1 ? FString(TEXT("1 person can't work")) : FString::Printf(TEXT("%d people can't work"), Alle), Farge(0xff8a7c), FString(), nullptr, 0.0);
	for (int32 I = 0; I < FMath::Min(STILLERADER, S.Num()); ++I)
	{
		const FStille& Q = S[I]; const FVector2D H = B.Sted + FVector2D(6, STOPP + I * SH); P->Panel(H, FVector2D(SB - 12, SH - 3), Farge(Panelfarge, 0.8f), 0.0); if (const Folk* A = Bygd.Finn(Q.Hvem[0])) Ansikt(*A, H + FVector2D(2, 1), 18, Farge(0x3f5590));
		FString T = Q.Hinder < 0 ? Nodord(Q.Ordre).Hva : Hinder[Q.Hinder].Tekst; if (Q.Vare >= 0) for (const FVareslag& V : Varer) if (V.Vare == Q.Vare) T += FString(TEXT(" of ")) + FString(V.Navn).ToLower(); if (Q.Hvem.Num() > 1) T += FString::Printf(TEXT(" (%d)"), Q.Hvem.Num());
		P->Tekst(T, H + FVector2D(26, 6), Q.bHaster ? Farge(0xff8a7c) : FLinearColor::White); const FBoks K = Stilleknapp(I); P->Panel(K.Sted, K.Str, Farge(Knapp == HJELP + I ? 0xffdc7a : Gull), 0.0); P->Tekst(Q.Hinder < 0 ? Nodord(Q.Ordre).Knapp : Hinder[Q.Hinder].Fane >= 0 ? TEXT("Build") : TEXT("Show"), K.Sted + FVector2D(K.Str.X * 0.5, 5), Farge(Morkt), 1.0, 0.5, false);
	}
}

// ------------------------------------------------ flere på én gang
bool ASkog::Skift() const { return bTest ? bTestshift : IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift); }
void ASkog::VelgFlere(const TArray<int32>& Hvem, bool bFraKort)
{
	const bool bListe = Apent == EPanel::Folk; if (Hvem.IsEmpty()) { Valgt = 0; Flere.Reset(); Lyd->Spill(ELyd::Slipp); return; }
	Velg(Hvem.Last(), bFraKort); Flere = Hvem; if (bListe) Apent = EPanel::Folk; if (Kompakt()) Panelsted = Kompaktplass(); if (!bListe) return;
	// listen blir stående, så man kan velge flere i den. Jobbene kommer ved siden av
	bFraListe = true; if (Kompakt()) return; const FVector2D M = Panelmaal(); Panelsted.X = FMath::Min(MARG + LISTEBREDDE + 6.0, Flatebredde() - MARG - M.X);
}
void ASkog::Veksle(int32 Id, bool bFraKort)
{
	if (Barn(Id)) { Lyd->Spill(ELyd::Feil); return; } // barn velges ett og ett
	TArray<int32> Ny = Flere; if (Ny.IsEmpty() && Valgt && !Barn(Valgt)) Ny.Add(Valgt); if (!Ny.Remove(Id)) Ny.Add(Id); VelgFlere(Ny, bFraKort);
}
void ASkog::VelgFirkant()
{
	const FVector2D A = TilVerden(Trykket), B = TilVerden(Mus), Fra(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y)), Til(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y)); TArray<int32> Hvem; const auto Sted = [this](int32 Id) { const FVis* V = Vis.Find(Id); return V ? V->Sted : FVector2D(-1e9, -1e9); };
	for (const Folk& F : Bygd.folk) { const FVector2D S = Sted(F.id) - FVector2D(0, 14); if (!F.barn && S.X >= Fra.X && S.X <= Til.X && S.Y >= Fra.Y && S.Y <= Til.Y) Hvem.Add(F.id); }
	Hvem.Sort([&](int32 K, int32 L) { return Sted(K).X < Sted(L).X; }); if (Hvem.Num()) VelgFlere(Hvem, false); // panelet kommer til høyre for den som står lengst til høyre
}
void ASkog::GiAlle(TFunction<bool(int32)> Gi)
{
	const TArray<int32> Hvem = Utvalg(); const bool bListe = bFraListe; int32 Fikk = 0; for (const int32 Id : Hvem) if (Gi(Id)) { ++Fikk; Kvitter(Id, Vis.FindOrAdd(Id).Sted); }
	Flere.Reset(); if (Fikk && bListe && !Kortrad()) Apent = EPanel::Folk; if (Fikk < Hvem.Num()) { Lyd->Spill(ELyd::Feil); if (Hvem.Num() > 1) Meld({FString::Printf(TEXT("%d of %d got the job"), Fikk, Hvem.Num()), nullptr, Farge(0xffc83d)}); else Valgt = 0; }
}

// ------------------------------------------------ tegningen
void ASkog::Ikon(const FString& Navn, FVector2D Midt, double Skala, float Dekning)
{
	// midt i punktet, uansett hvor foten står på figuren
	const FFigur& F = P->Finn(Navn); FStil S; S.Skala = FVector2D(Skala, Skala); S.Tone.A = Dekning; P->Figur(F, Midt + FVector2D(F.Fot.X - F.Storrelse.X * 0.5, F.Fot.Y - F.Storrelse.Y * 0.5) * Skala, S);
}
void ASkog::Ansikt(const Folk& A, FVector2D H, double St, const FLinearColor& Bunn)
{
	const FVis* V = Vis.Find(A.id); Ansikt(V ? V->Figur : FString(), A.barn && !Bygd::Ung(A), H, St, Bunn);
}
void ASkog::Ansikt(const FString& Figur, bool bBarn, FVector2D H, double St, const FLinearColor& Bunn) // også for folk fra andre byer
{
	P->Panel(H, FVector2D(St, St), Bunn, 1.0); if (Figur.IsEmpty()) return;
	FFigur F = P->Finn(TEXT("f_") + Figur); F.Hjorne.X += F.Fot.X - 24.0f; F.Fot.X = 24.0f; F.Storrelse.X = 48.0f; const double Sk = St / 46.0;
	FStil S; S.Skala = FVector2D(Sk, Sk); S.Topp = bBarn ? 0.12f : 0.0f; S.Bunn = S.Topp + 0.46f; P->Figur(F, H + FVector2D(St * 0.5, St - 1.0 + (F.Fot.Y - F.Storrelse.Y * S.Bunn) * Sk), S);
}
void ASkog::Tegnkryss(const FBoks& K)
{
	const bool bO = K.Har(TilFlate(Mus)); P->Panel(K.Sted, K.Str, Farge(bO ? 0x3a4f86 : Panelfarge), 0.0); const FLinearColor C = bO ? FLinearColor::White : Farge(Krem);
	for (int32 I = 0; I < 7; ++I) { P->Flate(K.Sted + FVector2D(5.5 + I, 5.5 + I), FVector2D(1.5, 1.5), C); P->Flate(K.Sted + FVector2D(5.5 + I, 11.5 - I), FVector2D(1.5, 1.5), C); }
}
void ASkog::Tegnfane(const FBoks& K, const TCHAR* Navnet, bool bValgt, bool bLys) { P->Panel(K.Sted, K.Str, Farge(bValgt ? Gull : bLys ? 0x3a4f86 : Panelfarge), 0.0); P->Tekst(Navnet, K.Sted + FVector2D(K.Str.X * 0.5, 5), bValgt ? Farge(Morkt) : Farge(Krem), 1.0, 0.5, !bValgt); }
void ASkog::Paneltopp(const FBoks& M, const FString& Navnet, const FLinearColor& Tone, FString Hjelp, const TCHAR* Tast, double Fra)
{
	P->Tekst(Navnet, M.Sted + FVector2D(12, 10), Tone); double X = M.Str.X - 28.0; Tegnkryss(Kryss(M));
	if (Tast) { X -= 16.0; const FVector2D H = M.Sted + FVector2D(X, 6); P->Panel(H, FVector2D(15, 16), Farge(Krem), 0.0); P->Tekst(Tast, H + FVector2D(7.5, 3), Farge(Morkt), 1.0, 0.5, false); X -= 4.0; }
	const double Rom = X - Fra - 12.0; if (P->Bredde(Hjelp) > Rom) { while (Hjelp.Len() && P->Bredde(Hjelp + TEXT("...")) > Rom) Hjelp.LeftChopInline(1); Hjelp += TEXT("..."); } if (Hjelp.Len() > 3) P->Tekst(Hjelp, M.Sted + FVector2D(X - 4.0, 10), Svak, 1.0, 1.0);
}
bool ASkog::KryssUnder(FVector2D Skjerm) const
{
	const FVector2D F = TilFlate(Skjerm); return (Apent == EPanel::Folk && !Kortrad() && Kryss(Folkeliste().Boks).Har(F)) || (Apent == EPanel::Bygg && Kryss(Byggmeny()).Har(F)) || (Apent == EPanel::Stille && Stillefolk().Num() && Kryss(Stilleboks()).Har(F))
		|| (Apent == EPanel::Varer && Kryss(Varemeny()).Har(F)) || (Vinterpanel() && Kryss(Vinterboks()).Har(F)) || (Apent == EPanel::Aand && Kryss(Aandboks()).Har(F)) || (Hytta() && Kryss(Hytteboks()).Har(F)) || (Skolen() && Kryss(Skoleboks()).Har(F)) || (Aakeren() && Kryss(Aakerboks()).Har(F))
		|| (Apent == EPanel::Nytt && Kryss(Nyttboks()).Har(F)) || (Plassen() && Kryss(Plassboks()).Har(F));
}
void ASkog::Lukkryss() // det krysset musa er over
{
	const FVector2D F = TilFlate(Mus);
	if (Vinterpanel() && Kryss(Vinterboks()).Har(F)) { bForraadbort = true; if (Apent == EPanel::Forraad) Apne(EPanel::Ingen); else Lyd->Spill(ELyd::Slipp); return; } // det kan stå ved siden av et annet panel
	if ((Hytta() && Kryss(Hytteboks()).Har(F)) || (Skolen() && Kryss(Skoleboks()).Har(F)) || (Aakeren() && Kryss(Aakerboks()).Har(F))) VelgHytte(0); else Apne(EPanel::Ingen);
}
void ASkog::Hake(FVector2D Sted, const FLinearColor& C) { for (int32 I = 0; I < 7; ++I) P->Flate(Sted + FVector2D(I, I < 3 ? 3 + I : 7 - I), FVector2D(1, 2.5), C); }

double ASkog::Knapphint(const FString& Ord, double Midt) // under knappene øverst, med plass til tasten. Går ikke lenger til høyre enn den siste knappen, for der begynner beskjedene
{
	const double L = P->Bredde(Ord) + 36.0; return Hint(Ord, FMath::Min(Midt, Sisteknapp().Sted.X + Sisteknapp().Str.X + 4.0 - L * 0.5), 20.0, MARG + TOPP + 6.0);
}
double ASkog::Hint(const FString& Ord, double Midt, double Ekstra, double Y)
{
	const double B = Flatebredde(), L = P->Bredde(Ord) + 16.0 + Ekstra, X = FMath::Clamp(Midt - L * 0.5, MARG, B - MARG - L); P->Panel(FVector2D(X, Y), FVector2D(L, 20), Farge(Morkt, 0.94f), 2.0); P->Tekst(Ord, FVector2D(X + 8, Y + 5.0), FLinearColor::White); return X + P->Bredde(Ord) + 14.0;
}

void ASkog::TegnFolkeflate()
{
	const int32 Over = Dra == EDra::Ingen && !PanelUnder(Mus) ? KortUnder(Mus) : 0; const Folk* Pekes = Over ? Bygd.Finn(Over) : nullptr; const Folk* Fokus = Valgt ? Bygd.Finn(Valgt) : Pekes; const float Puls = 0.7f + 0.3f * static_cast<float>(FMath::Sin(Tid * 5.0));
	// firkanten man drar, og et merke under hver av dem som er valgt
	const auto Ramme = [this](FVector2D Fra, FVector2D Str, const FLinearColor& C, double L) { for (const double X : {0.0, Str.X - L}) for (const double Y : {0.0, Str.Y - 1.5}) P->Flate(Fra + FVector2D(X, Y), FVector2D(L, 1.5), C); for (const double X : {0.0, Str.X - 1.5}) for (const double Y : {0.0, Str.Y - L * 0.6}) P->Flate(Fra + FVector2D(X, Y), FVector2D(1.5, L * 0.6), C); };
	if (Dra == EDra::Velg) { const FVector2D A = TilFlate(Trykket), C = TilFlate(Mus), Fra(FMath::Min(A.X, C.X), FMath::Min(A.Y, C.Y)), Str(FMath::Abs(A.X - C.X), FMath::Abs(A.Y - C.Y)); P->Flate(Fra, Str, Farge(Gull, 0.10f)); for (double X = 0.0; X < Str.X; X += 10.0) for (const double Y : {0.0, Str.Y}) P->Flate(Fra + FVector2D(X, Y), FVector2D(FMath::Min(6.0, Str.X - X), 1.5), Farge(Gull)); for (double Y = 0.0; Y < Str.Y; Y += 10.0) for (const double X : {0.0, Str.X}) P->Flate(Fra + FVector2D(X, Y), FVector2D(1.5, FMath::Min(6.0, Str.Y - Y)), Farge(Gull)); }
	if (Flere.Num() > 1) for (const int32 Id : Flere) if (const FVis* V = Vis.Find(Id)) { const double K = Zoom / Flateskala(); Ramme(FraVerden(V->Sted) - FVector2D(18, 12) * K, FVector2D(36, 18) * K, Farge(Gull), 10.0 * K); }
	const FString Tips = Pekes ? FString(UTF8_TO_TCHAR(Pekes->navn.c_str())) + TEXT(" - ") + UTF8_TO_TCHAR(Bygd.Gjoremaal(*Pekes).c_str()) : FString();
	if (Kortrad())
	{
		// en liten bygd: ett portrett per person, med merke for jobben. Rød kant betyr sulten
		for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I)
		{
			const Folk& A = Bygd.folk[I]; const FVis* V = Vis.Find(A.id); if (!V) continue;
			const bool bValgt = Valgt == A.id || Flere.Contains(A.id); const FVector2D H = Kortsted(I) - FVector2D(0, Over == A.id || bValgt ? 3 : 0), M = H + FVector2D(KB - 13.0, -3); const FYrke* Y = Yrke(A.jobb);
			if (bValgt) P->Panel(H - FVector2D(2, 2), FVector2D(KB + 4, KH + 4), Farge(Gull), 0.0); else if (A.sult < SULTEN || Syk(A)) P->Panel(H - FVector2D(1.5, 1.5), FVector2D(KB + 3, KH + 3), A.sult < SULTEN ? Farge(Rodt, Puls) : Farge(SYKT), 0.0); P->Panel(H, FVector2D(KB, KH), Over == A.id ? Farge(0x3a4f86) : Farge(Panelfarge, 0.95f), 2.0);
			FFigur Fi = P->Finn(TEXT("f_") + V->Figur); Fi.Hjorne.X += Fi.Fot.X - 27.0f; Fi.Fot.X = 27.0f; Fi.Storrelse.X = 54.0f; FStil S; S.Skala = FVector2D(0.7, 0.7); S.Bunn = 0.62f; P->Figur(Fi, H + FVector2D(KB * 0.5, KH - 5.0 + (Fi.Fot.Y - Fi.Storrelse.Y * 0.62) * 0.7), S);
			if (A.kald()) { FStil K; K.Skala = FVector2D(0.6, 0.6); P->Figur(TEXT("t_kald"), H + FVector2D(7, 8), K); }
			P->Flate(H + FVector2D(4, KH - 5), FVector2D(KB - 8, 2), Farge(Y ? Jobbfarge[static_cast<int32>(A.jobb)] : 0x4a5c90));
			if (Fokus && Fokus->id != A.id && Familie(*Fokus, A)) Hjerte(H + FVector2D(KB - 9, KH - 13), 1.4);
			if (A.barn) continue; // barn leker, og venter ikke på en oppgave
			P->Panel(M, FVector2D(16, 16), Farge(Y ? Jobbfarge[static_cast<int32>(A.jobb)] : Gull), 1.0); if (Y) Ikon(Y->Ikon, M + FVector2D(8, 8), Y->Skala * 0.6); else P->Tekst(TEXT("?"), M + FVector2D(8, 2), Farge(0x22264a), 1.0, 0.5, false);
		}
		if (Pekes && !Valgt) for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I) if (Bygd.folk[I].id == Over) Hint(Tips, Kortsted(I).X + KB * 0.5);
	}

	// en større bygd: ett felt for alle, og ett hver for dem som er ledige eller trenger hjelp
	const int32 Knapp = Dra == EDra::Ingen && !PanelUnder(Mus) ? FolkeknappUnder(Mus) : -1;
	for (const FFelt& F : Folkefelt())
	{
		const bool bO = Knapp == F.Slag, bPaa = (F.Slag == FOLK && Apent == EPanel::Folk) || (F.Slag == STILLE && Apent == EPanel::Stille); const FVector2D H = F.Boks.Sted - FVector2D(0, bO && !bPaa ? 3 : 0); const double Br = F.Boks.Str.X, M = Br * 0.5; const FString N = FString::FromInt(F.Hvem.Num());
		P->Panel(H, F.Boks.Str, bPaa ? Farge(Gull) : F.Slag == NOD ? Farge(bO ? 0xa83a3e : 0x8e2f33, 0.97f) : bO ? Farge(0x3a4f86) : Farge(Panelfarge, 0.97f), 2.0);
		if (F.Slag == LEDIGE) { P->Panel(H + FVector2D(M - 17, 7), FVector2D(16, 16), Farge(Gull), 1.0); P->Tekst(TEXT("?"), H + FVector2D(M - 9, 9), Farge(0x22264a), 1.0, 0.5, false); P->Flate(H + FVector2D(6, KH - 4), FVector2D(Br - 12, 2), Farge(Gull)); }
		else if (F.Slag == STILLE) { P->Panel(H + FVector2D(M - 17, 7), FVector2D(16, 16), Farge(bPaa ? Morkt : Gull), 1.0); P->Tekst(TEXT("!"), H + FVector2D(M - 9, 9), Farge(bPaa ? Gull : 0x22264a), 1.0, 0.5, false); P->Flate(H + FVector2D(6, KH - 4), FVector2D(Br - 12, 2), Farge(Gull)); }
		else if (const Folk* A = Bygd.Finn(F.Hvem[0])) Ansikt(*A, H + FVector2D(6, 5), 20, Farge(bPaa ? 0xd9a62c : F.Slag == NOD ? 0xb8444a : 0x3a4f86));
		P->Tekst(N, H + FVector2D(Br - 8, 11), bPaa ? Farge(Morkt) : FLinearColor::White, 1.0, 1.0, !bPaa); P->Tekst(F.Navn, H + FVector2D(M, 28), bPaa ? Farge(Morkt) : F.Slag == NOD ? Farge(0xffd0c8) : F.Slag == LEDIGE ? Farge(Gull) : Farge(Krem), 1.0, 0.5, !bPaa);
	}
	TegnStille(); if (Apent != EPanel::Folk) return;

	// folkelisten: én rad per jobb eller familie, med antall og ansikter
	const FListe L = Folkeliste(); const FVector2D H = L.Boks.Sted; const double Br = L.Boks.Str.X; FVector2D Tipssted(-1, -1); const double Sa = bFamilier ? PANSIKT : ANSIKT; P->Panel(H, L.Boks.Str, Farge(Morkt, 0.94f), 2.0);
	Paneltopp(L.Boks, TEXT("People"), Farge(Gull), Pekes ? Tips : FString(bFamilier ? TEXT("Click a face to change the job") : TEXT("Use + and - to fill a job")), TEXT("J"), 170.0); // det man peker på, står i toppen, så det ikke dekker raden over
	for (int32 I = 0; I < 2; ++I) { const FBoks F = Fane(H, I); Tegnfane(F, I ? TEXT("Families") : TEXT("Jobs"), bFamilier == (I == 1), Knapp == FANE_JOBBER + I); }
	bool bLedig = false; for (const Folk& F : Bygd.folk) bLedig |= !F.barn && F.jobb == Jobb::Ingen;
	for (const FListerad& Rd : L.Rader)
	{
		const FVector2D Q = Rd.Boks.Sted; if (Rd.bTittel) { P->Flate(Q + FVector2D(0, 1), FVector2D(3, 9), Farge(Rd.Farge)); P->Tekst(Rd.Navn, Q + FVector2D(8, 1), Farge(Rd.Farge)); continue; }
		const int32 N = Rd.Hvem.Num(); if (Rd.bBred) P->Flate(Q, Rd.Boks.Str, Farge(Panelfarge, 0.8f)); else P->Panel(Q, Rd.Boks.Str, Farge(Panelfarge, N ? 0.8f : 0.45f), 0.0); // linjene med dem som bor alene, henger sammen
		if (!bFamilier)
		{
			if (Rd.Ikon) Ikon(Rd.Ikon, Q + FVector2D(14, 13), Rd.Skala, N ? 1.0f : 0.5f); else P->Tekst(TEXT("?"), Q + FVector2D(14, 8), Farge(Gull), 1.0, 0.5); P->Tekst(Rd.Navn, Q + FVector2D(28, 8), N ? FLinearColor::White : Svak);
			const FString T = FString::FromInt(N); const double Mb = FMath::Max(16.0, P->Bredde(T) + 8.0); P->Panel(Q + FVector2D(104.0 - Mb, 5.5), FVector2D(Mb, 16), N ? Farge(Rd.Farge) : Farge(0x3a4a78), 0.0); P->Tekst(T, Q + FVector2D(104.5 - Mb * 0.5, 8.5), N ? Farge(Morkt) : Svak, 1.0, 0.5, false);
		}
		if (Rd.Yrke >= 0) for (const bool bPluss : {false, true})
		{
			// lyser når det hjelper: pluss når noen er ledig, og minus når noen har jobben
			const FBoks T = Trinn(Rd, bPluss); const bool bKan = bPluss ? bLedig : N > 0, bPek = bKan && Knapp == (bPluss ? PLUSS : MINUS) + Rd.Yrke; const FLinearColor C = bPek ? Farge(Morkt) : bKan ? FLinearColor::White : Farge(0x5f6e9a); P->Panel(T.Sted, T.Str, Farge(bPek ? Gull : 0x3f5590, bKan ? 1.0f : 0.5f), 0.0); P->Flate(T.Sted + FVector2D(5, 8), FVector2D(8, 2), C); if (bPluss) P->Flate(T.Sted + FVector2D(8, 5), FVector2D(2, 8), C);
		}
		if (const int32 Mg = Rd.Yrke >= 0 && N < 4 ? Mangler(Yrker[Rd.Yrke].Jobb) : 0) P->Tekst(FString::Printf(TEXT("%d missing"), Mg), Q + FVector2D(Rd.Boks.Str.X - 48, 8), Farge(0xff8a7c), 1.0, 1.0);
		for (int32 I = 0; I < N; ++I) if (const Folk* A = Bygd.Finn(Rd.Hvem[I]))
		{
			const FVector2D S = Ansiktsted(Rd, I); const bool bO = Over == A->id; if (bO) Tipssted = S; if (bO || Trenger(*A) || Flere.Contains(A->id)) P->Panel(S - FVector2D(1.5, 1.5), FVector2D(Sa + 3, Sa + 3), bO || Flere.Contains(A->id) ? Farge(Gull) : A->sult < SULTEN ? Farge(Rodt, Puls) : Farge(Syk(*A) ? SYKT : 0x9fd4ff), 0.0);
			Ansikt(*A, S, Sa, Farge(0x3f5590)); if (Fokus && Fokus->id != A->id && Familie(*Fokus, *A)) Hjerte(S + FVector2D(Sa - 5, 5), 1.0);
			if (!bFamilier) continue; FString Nv = Navn(A->id); while (Nv.Len() > 3 && P->Bredde(Nv) > PB - 1.0) Nv.LeftChopInline(1); P->Tekst(Nv, S + FVector2D(Sa * 0.5, Sa + 1.0), bO ? Farge(Gull) : A->barn ? Svak : FLinearColor::White, 1.0, 0.5);
			if (I == 1 && A->partner == Rd.Hvem[0]) Hjerte(S + FVector2D((Sa - PB) * 0.5, Sa * 0.5), 1.0); // mellom de to som er et par
		}
	}
	// ligger ansiktene oppå hverandre, tegnes det man peker på til slutt
	if (Pekes && Tipssted.X >= 0.0) { P->Panel(Tipssted - FVector2D(1.5, 1.5), FVector2D(Sa + 3, Sa + 3), Farge(Gull), 0.0); Ansikt(*Pekes, Tipssted, Sa, Farge(0x3f5590)); }
	if (L.Maks > 0.0) { const double Hh = L.Boks.Str.Y - LTOPP - 8.0, Y = FMath::Clamp(Rull, 0.0, L.Maks) / L.Maks * Hh * (1.0 - L.Synlig); P->Flate(H + FVector2D(Br - 5, LTOPP), FVector2D(2, Hh), Farge(0x3a4a78)); P->Flate(H + FVector2D(Br - 5, LTOPP + Y), FVector2D(2, Hh * L.Synlig), Farge(0x8f9cc4)); }
}

// Et lite fjes: grønt og blidt for det personen liker, og rødt og surt for det hen misliker. Munnen viser det også uten fargen
void ASkog::Smakstegn(FVector2D H, bool bLiker)
{
	const FLinearColor C = Farge(bLiker ? 0x6fdc8c : 0xff7a6b), K = Farge(Morkt); P->Flate(H + FVector2D(1, -1), FVector2D(7, 11), K); P->Flate(H + FVector2D(-1, 1), FVector2D(11, 7), K); P->Flate(H, FVector2D(9, 9), K); // en mørk kant, så det synes på gult også
	P->Flate(H + FVector2D(2, 0), FVector2D(5, 9), C); P->Flate(H + FVector2D(0, 2), FVector2D(9, 5), C); P->Flate(H + FVector2D(1, 1), FVector2D(7, 7), C); for (const double X : {2.0, 6.0}) P->Flate(H + FVector2D(X, 2), FVector2D(1, 2), K);
	P->Flate(H + FVector2D(3, bLiker ? 6 : 5), FVector2D(3, 1), K); for (const double X : {2.0, 6.0}) P->Flate(H + FVector2D(X, bLiker ? 5 : 6), FVector2D(1, 1), K);
}
void ASkog::Stjerne(FVector2D H, const FLinearColor& C) { static const struct { double X, Y, B; } Rad[] = {{3, 0, 1}, {2, 1, 3}, {0, 2, 7}, {1, 3, 5}, {1, 4, 5}, {1, 5, 2}, {4, 5, 2}}; for (const auto& Q : Rad) P->Flate(H + FVector2D(Q.X, Q.Y), FVector2D(Q.B, 1), C); }

// Bygningen en jobb ikke kan gjøres uten. Til den står, vises jobben svakt. Den kan fortsatt velges, så noen kan være klar når bygningen er ferdig
FString ASkog::Savner(Jobb J) const
{
	static const struct { Jobb J; Slag S; } Trenger1[] = {{Jobb::Sank, Slag::Sankerhytte}, {Jobb::Skog, Slag::Skogvokterhytte}, {Jobb::Laerer, Slag::Skole}, {Jobb::Smi, Slag::Smie}, {Jobb::Lege, Slag::Legehytte}};
	for (const auto& T : Trenger1) if (T.J == J && Bygd.Alle(T.S).empty()) if (const FByggverk* B = Verket(T.S)) return B->Navn; return FString();
}

// jobbpanelet: én rad per gruppe. Tallet viser hvor mange som har jobben, og den personen har nå, er fylt
void ASkog::TegnJobbpanel()
{
	const Folk* A = Valgt ? Bygd.Finn(Valgt) : nullptr; if (!A) return;
	const FVector2D Inn(0, 6.0 * FMath::Exp(-Paneltid * 16.0)), H = Panelsted + Inn, Str = Panelmaal(); P->Panel(H - FVector2D(1.5, 1.5), Str + FVector2D(3, 3), Farge(Gull, 0.9f), 2.0); P->Panel(H, Str, Farge(Morkt), 0.0); const bool bMange = Mange(), bLavt = Kompakt();
	if (bMange) { const int32 N = FMath::Min(6, Flere.Num()); for (int32 I = 0; I < N; ++I) if (const Folk* F = Bygd.Finn(Flere[I])) Ansikt(*F, H + FVector2D(7 + I * 25, 6), 23, Farge(0x3a4f86)); P->Tekst(Flere.Num() == 1 ? FString(TEXT("1 person")) : FString::Printf(TEXT("%d people"), Flere.Num()), H + FVector2D(13 + N * 25, 13), Farge(Gull)); }
	else Ansikt(*A, H + FVector2D(7, 6), 23, Farge(0x3a4f86));
	{ FBoks K = Kortkryss(); K.Sted += Inn; Tegnkryss(K); }
	const FYrke* Naa = Yrke(A->jobb); const FString Eget(UTF8_TO_TCHAR(A->navn.c_str())), Make = Navn(A->partner), Gjor1(UTF8_TO_TCHAR(Bygd.Gjoremaal(*A).c_str())); if (!bMange) P->Tekst(Eget, H + FVector2D(36, 7), Farge(Gull)); if (!bMange && !Make.IsEmpty()) { const double Nb = P->Bredde(Eget); Hjerte(H + FVector2D(46 + Nb, 12), 1.0); if (56 + Nb + P->Bredde(Make) < Str.X - (Trenger(*A) ? 178.0 : 134.0)) P->Tekst(Make, H + FVector2D(56 + Nb, 7), Farge(0xff9ab8)); } // er det trangt, står bare hjertet
	const auto Plass1 = [&](FString T) { const double Rom = Str.X - 136.0 - 36.0; if (P->Bredde(T) > Rom) { while (T.Len() && P->Bredde(T + TEXT("...")) > Rom) T.LeftChopInline(1); T += TEXT("..."); } return T; }; // aldri under knappene
	if (const FString R1 = bMange ? FString() : Rykte(*A); !R1.IsEmpty()) P->Tekst(Plass1(R1), H + FVector2D(36, 19), Farge(0xff8a7c)); // det folk snakker om, går foran det personen gjør
	else if (const FString Fe = bMange ? FString() : FString(UTF8_TO_TCHAR(Bygd.Feber(*A).c_str())); !Fe.IsEmpty()) P->Tekst(Plass1(Fe), H + FVector2D(36, 19), Farge(sykdom::Trinnet(A->syk) == sykdom::Trinn::Feber ? 0xffd27a : 0xff8a7c)); // feberen og hva som hjelper
	else if (const FString Sa = bMange ? FString() : FString(UTF8_TO_TCHAR(Bygd.Saartekst(*A).c_str())); !Sa.IsEmpty()) P->Tekst(Plass1(Sa), H + FVector2D(36, 19), Saarfarge(*A)); // såret og hva som hjelper
	else if (!bMange) P->Tekst(Plass1(Naa ? FString(Naa->Navn) + TEXT(": ") + Gjor1 : Gjor1), H + FVector2D(36, 19), Svak);
	if (!bMange && (A->sult < SULTEN || A->kald())) P->Tekst(A->sult < SULTEN ? TEXT("Hungry") : TEXT("Cold"), H + FVector2D(Str.X - 134, 7), A->sult < SULTEN ? Farge(0xff8a7c) : Farge(0x9fd4ff), 1.0, 1.0);
	if (!bMange) { const FBoks K = Folgknapp(); const bool bO = K.Har(TilFlate(Mus)); P->Panel(K.Sted + Inn, K.Str, Farge(bO ? 0x3a4f86 : Panelfarge), 0.0); P->Tekst(TEXT("Follow"), K.Sted + Inn + FVector2D(K.Str.X * 0.5, 5), bO ? FLinearColor::White : Farge(Krem), 1.0, 0.5); }
	if (!bMange) { FBoks K = Tallsnarvei(); K.Sted += Inn; const bool bO = K.Har(TilFlate(Mus)); P->Panel(K.Sted, K.Str, Farge(bO ? 0x3a4f86 : Panelfarge), 0.0); Sylen(K, bO ? FLinearColor::White : Farge(Krem)); if (bO) Hint(TEXT("Statistics"), K.Sted.X + 10.0, 0.0, K.Sted.Y - 20.0); }
	if (!bMange) { FBoks K = Slektsnarvei(); K.Sted += Inn; const bool bO = K.Har(TilFlate(Mus)); P->Panel(K.Sted, K.Str, Farge(bO ? 0x3a4f86 : Panelfarge), 0.0); Slektstegn(K, bO ? FLinearColor::White : Farge(Krem)); if (bO) Hint(TEXT("Family and life story"), K.Sted.X + 10.0, 0.0, K.Sted.Y - 20.0); }
	if (bMange) { if (!bLavt) P->Tekst(TEXT("One job for all of them"), H + FVector2D(10, 40), Svak); } else { TegnKort(*A, Inn); if (Kortside() != KORT_JOBB) return; if (Barn(A->id)) { TegnBarnevalg(*A, Inn); return; } } // resten er fanen Job
	const TArray<FBoks> K = Jobbknapper(); const int32 Jo = JobbUnder(Mus);
	if (!bMange)
	{
		const TArray<int32> Best = Raad(); P->Tekst(TEXT("Best for"), H + FVector2D(10, HODE - 1), Svak); P->Tekst(Eget, H + FVector2D(10, HODE + 10), Farge(Gull)); if (!Best.Num()) P->Tekst(TEXT("Nothing stands out yet"), H + FVector2D(GB + 2, HODE + 5), Svak);
		for (int32 I = 0; I < Best.Num(); ++I)
		{
			const FBoks R1 = Raadboks(I); const FYrke& Y = Yrker[Best[I]]; const bool bO = R1.Har(TilFlate(Mus)), bNaa = A->jobb == Y.Jobb; const FVector2D Q = R1.Sted + Inn; P->Panel(Q, R1.Str, Farge(bNaa ? Gull : bO ? 0x3a4f86 : Panelfarge), 0.0);
			Ikon(Y.Ikon, Q + FVector2D(12, 10), Y.Skala * 0.8); P->Tekst(Y.Navn, Q + FVector2D(24, 6), bNaa ? Farge(Morkt) : bO ? FLinearColor::White : Farge(Krem), 1.0, 0.0, !bNaa);
		}
	}
	for (int32 G = 0; G < UE_ARRAY_COUNT(Grupper) && !bLavt; ++G)
	{
		double Fra = 1e9, Til = 0.0; for (int32 I = 0; I < UE_ARRAY_COUNT(Yrker); ++I) if (Yrker[I].Gruppe == G) { Fra = FMath::Min(Fra, K[I].Sted.Y); Til = FMath::Max(Til, K[I].Sted.Y + K[I].Str.Y); } if (Til <= 0.0) continue; // en gruppe uten jobber vises ikke
		const FVector2D S = FVector2D(Panelsted.X, Fra) + Inn; const double M = (Til - Fra) * 0.5 - 5.0; const FLinearColor C = Farge(Grupper[G].Farge); P->Flate(S + FVector2D(8, 1), FVector2D(3, Til - Fra - 2), C);
		P->Tekst(Grupper[G].Navn, S + FVector2D(16, Grupper[G].Mer ? M - 6 : M), C); if (Grupper[G].Mer) P->Tekst(Grupper[G].Mer, S + FVector2D(16, M + 6), C);
	}
	for (int32 I = 0; I < K.Num(); ++I)
	{
		const bool bFri = I == UE_ARRAY_COUNT(Yrker), bNaa = !Utvalg().ContainsByPredicate([&](int32 Id) { const Folk* F = Bygd.Finn(Id); return F && F->jobb != Jobbvalg(I); }), bO = Jo == I; const FVector2D Q = K[I].Sted + Inn - FVector2D(0, bO ? 2 : 0); const double M = K[I].Str.X * 0.5; const uint32 C = bFri ? 0x6b7a9e : Grupper[Yrker[I].Gruppe].Farge; const bool bSvak = !bFri && !bNaa && !Savner(Yrker[I].Jobb).IsEmpty(); const FLinearColor Tone = bNaa ? Farge(Morkt) : bO ? FLinearColor::White : bSvak ? Farge(0x6b7a9e) : Farge(Krem);
		const jobbvalg::Syn S = bFri || bMange ? jobbvalg::Syn() : jobbvalg::Se(*A, Yrker[I].Jobb); const uint32 Bunn = S.smak > 0 ? (bO ? 0x35776b : 0x285b57) : S.smak < 0 ? (bO ? 0x7a4260 : 0x5c3450) : bO ? 0x3a4f86 : Panelfarge; // grønt og rødt skjær for det personen liker og misliker
		P->Panel(Q, K[I].Str, Farge(bNaa ? Gull : Bunn, bSvak && !bO ? 0.4f : 1.0f), 0.0); if (bFri) { P->Tekst(TEXT("Free time"), Q + FVector2D(M + (bNaa ? 6.0 : 0.0), 5), Tone, 1.0, 0.5, !bNaa); continue; }
		int32 N = 0; for (const Folk& F : Bygd.folk) N += !F.barn && F.jobb == Yrker[I].Jobb; if (bLavt) P->Flate(Q + FVector2D(3, K[I].Str.Y - 2.0), FVector2D(K[I].Str.X - 6.0, 2), Farge(C)); // fargen til gruppen, for navnet på den er det ikke plass til
		Ikon(Yrker[I].Ikon, Q + FVector2D(M, 13), Yrker[I].Skala, bSvak && !bO ? 0.35f : 1.0f); P->Tekst(Yrker[I].Navn, Q + FVector2D(M, 24), Tone, 1.0, 0.5, !bNaa); if (N) P->Tekst(FString::FromInt(N), Q + FVector2D(K[I].Str.X - 4, 3), bNaa ? Farge(Morkt) : Farge(C), 1.0, 1.0, !bNaa);
		if (S.smak) Smakstegn(Q + FVector2D(4, 14), S.smak > 0); for (int32 St = 0; St < S.stjerner; ++St) Stjerne(Q + FVector2D(K[I].Str.X - 10 - St * 7, 16), bNaa ? Farge(Morkt) : Farge(Gull));
	}
	for (int32 I = 0; I < K.Num(); ++I) if (!Utvalg().ContainsByPredicate([&](int32 Id) { const Folk* F = Bygd.Finn(Id); return F && F->jobb != Jobbvalg(I); })) Hake(K[I].Sted + Inn + FVector2D(5, 3 - (Jo == I ? 2 : 0)), Farge(Morkt)); // valget skal ikke bare synes på fargen
	const FString Bv = Jo >= 0 && Jo < UE_ARRAY_COUNT(Yrker) ? Savner(Yrker[Jo].Jobb) : FString();
	if (!Bv.IsEmpty()) P->Tekst(FString(TEXT("Needs a ")) + Bv, FVector2D(H.X + Str.X - 10, K.Last().Sted.Y + Inn.Y + 5), Farge(Gull), 1.0, 1.0);
	else if (const FString Hvorfor = !bMange && Jo >= 0 && Jo < UE_ARRAY_COUNT(Yrker) ? FString(UTF8_TO_TCHAR(jobbvalg::Se(*A, Yrker[Jo].Jobb).grunn.c_str())) : FString(); !Hvorfor.IsEmpty()) P->Tekst(Hvorfor, FVector2D(H.X + Str.X - 10, K.Last().Sted.Y + Inn.Y + 5), Farge(Krem), 1.0, 1.0); // hva personen mener om jobben under musa
	else if (!bLavt) P->Tekst(bMange ? FString(TEXT("Give them all a job")) : Bygd::Ung(*A) ? TEXT("Almost grown. ") + FString(UTF8_TO_TCHAR(skole::Tekst(A->skoledag.hvorfor))) : FString(TEXT("Or click a tree, a rock, a field...")), FVector2D(H.X + Str.X - 10, K.Last().Sted.Y + Inn.Y + 5), Svak, 1.0, 1.0);
	if (!bLavt && Fordelfag()) // det personen har lært seg i faget, og som hen har valgt selv
	{
		const int32 Fag = Fordelfag(Jo); const FYrke* Y = nullptr; for (const FYrke& Q : Yrker) if (Fag && static_cast<int32>(gard::Bygd::Faget(Q.Jobb)) == Fag) Y = &Q;
		const FVector2D Q(H.X + 10, H.Y + Str.Y - FORDELH); P->Flate(Q - FVector2D(0, 4), FVector2D(Str.X - 20, 1), Farge(0x3a4a78)); FString L; for (const std::string& T : Bygd.Bonusene(*A, static_cast<person::Fag>(Fag))) { const FString En(UTF8_TO_TCHAR(T.c_str())); L += L.IsEmpty() ? En : TEXT(", ") + En.ToLower(); }
		P->Tekst(TEXT("Learned as"), Q, Svak); P->Tekst(Y ? Y->Navn : TEXT("This job"), Q + FVector2D(0, 11), Farge(Gull)); Avsnitt(L.IsEmpty() ? FString(TEXT("Nothing special yet")) : L, Q + FVector2D(GB - 2, L.IsEmpty() ? 5 : 0), Str.X - GB - 18, L.IsEmpty() ? Svak : Farge(Krem), 2);
	}
}
