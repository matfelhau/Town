// Personkortet: fanene Needs, Friends og About. De viser hvordan folk har det, men folk styrer livet sitt selv. Spilleren velger bare jobben, i fanen Job i Folkeflate.cpp.
// Alle knappene kommer fra Kortknapper(), så det som tegnes og det musa treffer, alltid er det samme
#include "Tegnehjelp.h"
#include <algorithm>

using namespace gard;
using namespace tegning;

namespace
{
constexpr double KANTEN = 8.0, FANEY = 35.0, INNHOLD = 60.0, FELT = 142.0, BEHOVH = 22.0, VENNH = 30.0, VENNA = 26.0, MAALB = 84.0, MERKEH = 19.0; /* en venn, ansiktet, og måleren for hva personen føler */ // FELT: der humøret og hjelpen står, regnet fra INNHOLD
constexpr int32 VENNRADER = 6; constexpr uint32 Svakt = 0x8f9cc4, Bra = 0x8ff0b4, Ille = 0xff8a7c, Rosa = 0xff9ab8;
struct FBehovrad { behov::Slag Slag; const TCHAR* Ikon; };
const FBehovrad Rader[] =
{
	{behov::Slag::Mat, TEXT("behov_mat")}, {behov::Slag::Sovn, TEXT("behov_sovn")}, {behov::Slag::Do, TEXT("behov_do")},
	{behov::Slag::Vask, TEXT("behov_vask")}, {behov::Slag::Prat, TEXT("behov_prat")}, {behov::Slag::Moro, TEXT("behov_moro")},
};
static_assert(UE_ARRAY_COUNT(Rader) == behov::SLAG, "et behov mangler på personkortet");
constexpr double ORDREB = 42.0; // knappen på raden til et behov spilleren har tatt over
behov::Ordre Ordren(behov::Slag S) { for (int32 I = 1; I < static_cast<int32>(behov::Ordre::Antall); ++I) if (behov::Gjelder(static_cast<behov::Ordre>(I)) == S) return static_cast<behov::Ordre>(I); return behov::Ordre::Ingen; }
bool Styrer(const Bygd& B, const Folk& A, behov::Slag S) { return !A.barn && (S == behov::Slag::Prat ? !B.Folkene(selvstyre::Omraade::Venner) : !B.Selvhjulpen(A)); }
FString Ord(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
}

// et barn som er stort nok, har valget mellom skole og lett arbeid der de voksne har jobben. De minste viser hvem de er i stedet. Er flere valgt, er det bare jobben de har felles
ASkog::EKortfane ASkog::Kortside() const { return Mange() ? KORT_JOBB : Kortfane == KORT_JOBB && Barn(Valgt) && !Skolebarn(Valgt) ? KORT_OM : Kortfane; }

// Det folk sier om personen nå. Den skyldige vises aldri før bygda selv har funnet det ut
FString ASkog::Rykte(const Folk& A) const
{
	const std::vector<int> M = feide::Mistenkte(Bygd.uvenner); if (std::find(M.begin(), M.end(), A.id) != M.end()) return TEXT("People suspect ") + Navn(A.id) + TEXT(" of a killing");
	return feide::Soner(Bygd.uvenner, A.id, Bygd.Dag()) ? Navn(A.id) + TEXT(" is making amends for a killing") : FString();
}

// De personen kjenner, familien først og så de sterkeste følelsene. Bare de som bor her
TArray<ASkog::FKjent> ASkog::Kjente(const Folk& A) const
{
	TArray<FKjent> Ut;
	for (const Folk& F : Bygd.folk)
	{
		if (F.id == A.id) continue; const auto K = A.person.kjente.find(F.id); const bool bKjenner = K != A.person.kjente.end();
		person::Trussel Egen = person::Trussel::Ingen, Mot = Egen; for (const feide::Feiden& X : Bygd.uvenner.feider) if (X.fra == A.id && X.mot == F.id) Egen = X.trinn; else if (X.fra == F.id && X.mot == A.id) Mot = X.trinn;
		FKjent N; N.Id = F.id; N.bFamilie = Familie(A, F); if (!N.bFamilie && !bKjenner && Mot == person::Trussel::Ingen) continue;
		const person::Forhold Nivaa = bKjenner ? K->second.nivaa : person::Forhold::Bekjent; N.bUvenn = Nivaa < person::Forhold::Bekjent; N.bVenn = Nivaa > person::Forhold::Bekjent;
		N.Vekt = (N.bFamilie ? 1000 : 0) + (bKjenner ? FMath::Abs(K->second.tall) : 0) + (N.bVenn || N.bUvenn ? 100 : 0);
		if (A.partner == F.id) { N.Tekst = TEXT("Partner"); N.Vekt += 1000; } else if (A.mor == F.id) N.Tekst = TEXT("Mother"); else if (A.far == F.id) N.Tekst = TEXT("Father"); else if (N.bFamilie) N.Tekst = F.kvinne ? TEXT("Daughter") : TEXT("Son");
		else { N.Tekst = Ord(person::Forholdnavn(Nivaa)); if (N.bUvenn) if (const FString G = Ord(person::Aarsaktekst(K->second.aarsak)); !G.IsEmpty()) N.Tekst += TEXT(", ") + G; }
		// hatet kan gå én vei, og det er ofte den som er i fare, man klikker på. Derfor sier linjen alltid hvem som hater
		if (Mot > Egen) { N.Tekst = Mot == person::Trussel::Nag ? TEXT("Holds a grudge against ") + Navn(A.id) : Mot == person::Trussel::Hat ? TEXT("Hates ") + Navn(A.id) : TEXT("Could do something terrible to ") + Navn(A.id); }
		else if (Egen != person::Trussel::Ingen) { N.Tekst = Navn(A.id) + (Egen == person::Trussel::Nag ? TEXT(" holds a grudge") : Egen == person::Trussel::Hat ? TEXT(" is consumed by hatred") : TEXT(" could do something terrible")); if (bKjenner) if (const FString G = Ord(person::Aarsaktekst(K->second.aarsak)); !G.IsEmpty()) N.Tekst += TEXT(", ") + G; }
		if (const person::Trussel Verst = Mot > Egen ? Mot : Egen; Verst != person::Trussel::Ingen) { N.bUvenn = true; N.bVenn = false; N.bFare = Verst == person::Trussel::Fare; N.Vekt += 3000 * static_cast<int32>(Verst); }
		Ut.Add(N);
	}
	Ut.Sort([](const FKjent& X, const FKjent& Y) { return X.Vekt != Y.Vekt ? X.Vekt > Y.Vekt : X.Id < Y.Id; }); return Ut;
}

// Under navnet, og ved siden av det: er linjen for lang for kortet, står grunnen på linjen med navnet
double ASkog::Vennlinje(const FKjent& K, FString& Under, FString& Ved) const
{
	const double Plass = Panelmaal().X - 2 * KANTEN - VENNA - 14.0; Under = K.Tekst; Ved.Reset(); if (int32 I; P->Bredde(Under) > Plass && Under.FindChar(TEXT(','), I)) { Ved = Under.Mid(I + 2); Under = Under.Left(I); }
	return Plass - FMath::Max(P->Bredde(Under), Ved.IsEmpty() ? 0.0 : 22.0 + P->Bredde(Navn(K.Id)) + P->Bredde(Ved)); // det som er igjen
}

TArray<ASkog::FKortknapp> ASkog::Kortknapper() const
{
	TArray<FKortknapp> Ut; if (Mange()) return Ut; const Folk* A = nullptr; for (const Folk& F : Bygd.folk) if (Valgt && F.id == Valgt) A = &F; if (!A) return Ut;
	const FVector2D H = Panelsted; const double Bredde = Panelmaal().X; const EKortfane Side = Kortside();
	const auto Legg = [&](EKortslag Slag, int32 Id, const TCHAR* Tekst, double X, double Y, double B, bool bPaa) { FKortknapp K; K.Slag = Slag; K.Id = Id; K.Tekst = Tekst; K.Boks = {H + FVector2D(X, Y), FVector2D(B, 18.0)}; K.bPaa = bPaa; Ut.Add(K); };
	static const TCHAR* const Navn1[] = {TEXT("Job"), TEXT("Needs"), TEXT("Friends"), TEXT("About")}; static_assert(UE_ARRAY_COUNT(Navn1) == KORTFANER, "en fane mangler navn");
	const int32 Forste = A->barn && A->alder < skole::SKOLE_FRA ? 1 : 0; const double Fb = (Bredde - 2 * KANTEN + MELLOM) / (KORTFANER - Forste); for (int32 I = Forste; I < KORTFANER; ++I) Legg(KORT_FANE, I, Barn(A->id) && I == KORT_JOBB ? TEXT("Day") : Navn1[I], KANTEN + (I - Forste) * Fb, FANEY, Fb - MELLOM, Side == I);
	// det spilleren har tatt over, får en knapp på raden sin
	if (Side == KORT_BEHOV) for (int32 I = 0; I < behov::SLAG; ++I) if (Styrer(Bygd, *A, Rader[I].Slag)) Legg(KORT_ORDRE, I, Nodord(Ordren(Rader[I].Slag)).Knapp, Bredde - KANTEN - ORDREB, INNHOLD + I * BEHOVH - 1.0, ORDREB, A->ordre == Ordren(Rader[I].Slag));
	if (Side == KORT_VENNER)
	{
		const TArray<FKjent> K = Kjente(*A); const int32 Fra = FMath::Clamp(Kortrull, 0, FMath::Max(0, K.Num() - VENNRADER));
		for (int32 I = Fra; I < FMath::Min(K.Num(), Fra + VENNRADER); ++I) { FKortknapp F; F.Slag = KORT_ANSIKT; F.Id = K[I].Id; F.Boks = {H + FVector2D(KANTEN + 2.0, INNHOLD + (I - Fra) * VENNH + 1.0), FVector2D(VENNA, VENNA)}; Ut.Add(F); }
	}
	return Ut;
}

int32 ASkog::KortknappUnder(FVector2D Skjerm) const
{
	if (!Valgt) return -1; const FVector2D F = TilFlate(Skjerm); const TArray<FKortknapp> K = Kortknapper(); for (int32 I = 0; I < K.Num(); ++I) if (K[I].Boks.Har(F)) return I; return -1;
}

void ASkog::Kortklikk(int32 Nr)
{
	const TArray<FKortknapp> Alle = Kortknapper(); if (!Alle.IsValidIndex(Nr)) return;
	const FKortknapp K = Alle[Nr]; Kortrull = 0; Lyd->Spill(ELyd::Klikk);
	switch (K.Slag)
	{
	case KORT_FANE: Kortfane = static_cast<EKortfane>(K.Id); break;
	case KORT_ORDRE: if (!Bygd.GiOrdre(Valgt, Ordren(Rader[K.Id].Slag))) Lyd->Spill(ELyd::Feil); break;
	case KORT_ANSIKT: Flere.Reset(); Valgt = K.Id; if (const FVis* V = Vis.Find(K.Id)) Kameramal = V->Sted - FVector2D(0, 20); break; // kortet blir stående, så man kan gå fra venn til venn
	}
}

bool ASkog::Kortrulling(int32 Vei)
{
	const Folk* A = Valgt ? Bygd.Finn(Valgt) : nullptr; if (!A || !PanelUnder(Mus)) return false;
	if (Kortside() == KORT_VENNER) Kortrull = FMath::Clamp(Kortrull + Vei, 0, FMath::Max(0, Kjente(*A).Num() - VENNRADER)); return true;
}

// Deler teksten der det er plass, og svarer hvor neste linje skal stå
double ASkog::Avsnitt(const FString& Tekst, FVector2D Hjorne, double Bredde, const FLinearColor& Tone, int32 Linjer)
{
	TArray<FString> Ordene; Tekst.ParseIntoArray(Ordene, TEXT(" ")); FString L; double Y = Hjorne.Y;
	for (const FString& O : Ordene) { const FString Ny = L.IsEmpty() ? O : L + TEXT(" ") + O; if (L.IsEmpty() || P->Bredde(Ny) <= Bredde) { L = Ny; continue; } P->Tekst(L, FVector2D(Hjorne.X, Y), Tone); Y += 12.0; L = O; if (--Linjer <= 0) return Y; }
	if (!L.IsEmpty()) { P->Tekst(L, FVector2D(Hjorne.X, Y), Tone); Y += 12.0; } return Y;
}

void ASkog::TegnKort(const Folk& A, FVector2D Inn)
{
	const FVector2D H = Panelsted + Inn, I0 = H + FVector2D(KANTEN, INNHOLD); const double Bredde = Panelmaal().X, Indre = Bredde - 2 * KANTEN; const EKortfane Side = Kortside(); const int32 Over = Dra == EDra::Ingen ? KortknappUnder(Mus) : -1;
	bool bHaster = false; for (int32 I = 0; I < behov::SLAG; ++I) bHaster |= behov::Nivaaet(A.behov, static_cast<behov::Slag>(I), A.sult) <= behov::Nivaa::Kritisk;
	bHaster |= lege::Trinnet(A.saar) >= lege::Trinn::Dypt;
	bHaster |= sykdom::Trinnet(A.syk) >= sykdom::Trinn::Verre;

	bool bUro = !Rykte(A).IsEmpty(); for (const FKjent& N : Kjente(A)) bUro |= N.bFare;

	if (Side == KORT_BEHOV)
	{
		int32 Pekt1 = -1; const FVector2D M = TilFlate(Mus);
		for (int32 I = 0; I < behov::SLAG; ++I)
		{
			const FBehovrad& R1 = Rader[I]; const FVector2D Q = I0 + FVector2D(0, I * BEHOVH); const int32 V = behov::Verdi(A.behov, R1.Slag, A.sult); const behov::Nivaa Nv = behov::Nivaaet(A.behov, R1.Slag, A.sult); const bool bGalt = Nv <= behov::Nivaa::Kritisk;
			if (FBoks{Q, FVector2D(Indre, BEHOVH)}.Har(M)) Pekt1 = I;
			const double Bx = 84.0, Bb = Indre - Bx - 34.0 - (Styrer(Bygd, A, R1.Slag) ? ORDREB + 6.0 : 0.0); Ikon(R1.Ikon, Q + FVector2D(9, 9), 0.9); P->Tekst(Ord(behov::Navn(R1.Slag)), Q + FVector2D(24, 5), bGalt ? Farge(Ille) : FLinearColor::White);
			P->Flate(Q + FVector2D(Bx, 6), FVector2D(Bb, 6), Farge(0x3a4a78)); P->Flate(Q + FVector2D(Bx, 6), FVector2D(Bb * V / 100.0, 6), Farge(bGalt ? Rodt : Nv == behov::Nivaa::Lavt ? Krem : Bra)); P->Tekst(FString::FromInt(V), Q + FVector2D(Bx + Bb + 24, 5), bGalt ? Farge(Ille) : Farge(Svakt), 1.0, 1.0);
		}
		// nederst: hjelp til raden under musa, eller humøret og de tre viktigste grunnene
		const FVector2D Q = I0 + FVector2D(0, FELT);
		const FString Saaret = Pekt1 >= 0 ? FString() : Ord(Bygd.Saartekst(A)); if (!Saaret.IsEmpty()) P->Tekst(Saaret, Q, Saarfarge(A)); // et sår går foran humøret
		else if (Pekt1 >= 0) Avsnitt(Ord(behov::Hjelp(Rader[Pekt1].Slag)), Q, Indre, Farge(Svakt), 2);
		else
		{
			const std::vector<person::Grunn> G = Bygd.Grunner(A); const int32 Hu = person::Humor(G); const FString T = Ord(person::Humornavn(Hu)); P->Tekst(T, Q, Hu < 40 ? Farge(Ille) : Farge(Gull));
			const double X = FMath::Max(64.0, P->Bredde(T) + 12.0); for (int32 I = 0; I < FMath::Min(3, static_cast<int32>(G.size())); ++I) { const bool bGod = G[I].poeng > 0; P->Tekst(FString::Printf(TEXT("%+d"), G[I].poeng), Q + FVector2D(X + 18, I * 12), Farge(bGod ? Bra : Ille), 1.0, 1.0); P->Tekst(Ord(G[I].tekst), Q + FVector2D(X + 24, I * 12), Farge(Krem)); }
		}
	}
	else if (Side == KORT_VENNER)
	{
		const TArray<FKjent> K = Kjente(A); const int32 Maks = FMath::Max(0, K.Num() - VENNRADER), Fra = FMath::Clamp(Kortrull, 0, Maks);
		if (!K.Num()) P->Tekst(Navn(A.id) + TEXT(" does not know anyone yet"), I0 + FVector2D(0, 4), Farge(Svakt));
		for (int32 I = Fra; I < FMath::Min(K.Num(), Fra + VENNRADER); ++I)
		{
			const FVector2D Q = I0 + FVector2D(0, (I - Fra) * VENNH), T = Q + FVector2D(VENNA + 9.0, 3.0); const FString N = Navn(K[I].Id); P->Panel(Q, FVector2D(Indre - (Maks ? 4.0 : 0.0), VENNH - 2.0), K[I].bFare ? Farge(Rodt, 0.35f) : Farge(Panelfarge, 0.55f), 0.0); P->Tekst(N, T, FLinearColor::White);
			if (K[I].bUvenn) Ikon(TEXT("uvenn"), T + FVector2D(10 + P->Bredde(N), 5), 0.7); else if (A.partner == K[I].Id) Hjerte(T + FVector2D(8 + P->Bredde(N), 5), 1.0); else if (K[I].bVenn) Ikon(TEXT("venn"), T + FVector2D(10 + P->Bredde(N), 5), 0.7);
			const FLinearColor C = K[I].bUvenn ? Farge(Ille) : K[I].bFamilie ? Farge(Rosa) : K[I].bVenn ? Farge(Bra) : Farge(Svakt); FString Under, Ved; const double Rom = Vennlinje(K[I], Under, Ved); P->Tekst(Under, T + FVector2D(0, 12), C); P->Tekst(Ved, T + FVector2D(22 + P->Bredde(N), 0), C);
			// måleren har midten i null: mot høyre liker personen den andre, mot venstre ikke. Er linjen lang, viker den for teksten
			if (const auto Kj = A.person.kjente.find(K[I].Id); Kj != A.person.kjente.end() && Rom > MAALB + 22.0)
			{
				const double V = FMath::Clamp(Kj->second.tall / 100.0, -1.0, 1.0), Halv = MAALB * 0.5; const FVector2D M = Q + FVector2D(Indre - MAALB - 14.0, 11.0);
				P->Flate(M, FVector2D(MAALB, 6), Farge(0x3a4a78)); P->Flate(M + FVector2D(V < 0.0 ? Halv + Halv * V : Halv, 0), FVector2D(Halv * FMath::Abs(V), 6), Farge(V < 0.0 ? Rodt : Bra)); P->Flate(M + FVector2D(Halv - 0.5, -2), FVector2D(1, 10), Farge(Svakt));
			}
		}
		if (Maks) { const double Hh = VENNRADER * VENNH - 6.0, Del = static_cast<double>(VENNRADER) / K.Num(); P->Flate(H + FVector2D(Bredde - 5, INNHOLD), FVector2D(2, Hh), Farge(0x3a4a78)); P->Flate(H + FVector2D(Bredde - 5, INNHOLD + Hh * (1.0 - Del) * Fra / Maks), FVector2D(2, Hh * Del), Farge(Svakt)); }
	}
	else if (Side == KORT_OM)
	{
		double Y = I0.Y; const double Bunn = H.Y + Panelmaal().Y - 14.0; const auto Linje = [&](const FString& T, const FLinearColor& C, int32 N = 2) { if (!T.IsEmpty()) Y = Avsnitt(T, FVector2D(I0.X, Y), Indre, C, N); };
		if (A.barn)
		{
			const auto Dager = [](int32 N) { return FString::Printf(TEXT("%d %s"), N, N == 1 ? TEXT("day") : TEXT("days")); }; const FString Mor = Navn(A.mor), Far = Navn(A.far);
			Linje(FString(A.kvinne ? TEXT("Girl, ") : TEXT("Boy, ")) + (A.alder ? Dager(A.alder) + TEXT(" old") : FString(TEXT("born today"))) + TEXT(". Grows up in ") + Dager(FMath::Max(1, familie::VOKSEN_ALDER - A.alder)), FLinearColor::White);
			Linje(Mor.IsEmpty() && Far.IsEmpty() ? FString(TEXT("The parents have left")) : TEXT("Child of ") + (Mor.IsEmpty() ? Far : Far.IsEmpty() ? Mor : Mor + TEXT(" and ") + Far), Farge(Rosa));
		}
		else Linje(Ord(Bygd.Bakgrunn(A)), FLinearColor::White);
		// ett merke for hvert trekk, og under dem det personen liker og ikke liker
		double X = 0.0; const auto Merke = [&](const FString& T, uint32 Tone, const TCHAR* Bilde = nullptr) { if (T.IsEmpty()) return; const double Fra = Bilde ? 18.0 : 7.0, B = Fra + P->Bredde(T) + 7.0; if (X > 0.0 && X + B > Indre) { X = 0.0; Y += MERKEH; } P->Panel(FVector2D(I0.X + X, Y), FVector2D(B, MERKEH - 3.0), Farge(Panelfarge, 0.8f), 0.0); if (Bilde) Ikon(Bilde, FVector2D(I0.X + X + 10.0, Y + 7.5), 0.6); P->Tekst(T, FVector2D(I0.X + X + Fra, Y + 2.0), Farge(Tone)); X += B + 4.0; };
		const auto Ny = [&] { if (X > 0.0) { X = 0.0; Y += MERKEH; } };
		Y += 4.0; for (int32 I = 0; I < person::AKSER; ++I) Merke(Ord(person::Trekknavn(static_cast<person::Akse>(I), A.person.trekk[I])), Krem); Merke(Ord(person::Saernavn(A.person.saertrekk)), Gull); Merke(Ord(person::Rytmenavn(A.person.rytme)), Krem); Ny();
		if (!A.barn) { for (const int32 F : A.person.liker) Merke(Ord(person::Fagnavn(static_cast<person::Fag>(F))), Bra, TEXT("venn")); if (A.person.misliker) Merke(Ord(person::Fagnavn(static_cast<person::Fag>(A.person.misliker))), Ille, TEXT("uvenn")); Ny(); }
		// livshistorien: så mange av de siste linjene som det er plass til
		Y += 6.0; const int32 Alle1 = static_cast<int32>(A.person.historie.size()); int32 Plass = FMath::Max(0, static_cast<int32>((Bunn - Y - 14.0) / 12.0) + 1);
		// over den: de to sterkeste minnene, når det likevel blir plass til fire linjer av livet
		if (const std::vector<std::string> Husker = Bygd.Husker(A, FMath::Clamp(Plass - 2 - FMath::Min(Alle1, 4), 0, 2)); !Husker.empty())
		{
			P->Tekst(TEXT("Remembers"), FVector2D(I0.X, Y), Farge(Gull)); Y += 14.0; for (const std::string& T : Husker) { Avsnitt(Ord(T), FVector2D(I0.X, Y), Indre, FLinearColor::White, 1); Y += 12.0; }
			Y += 4.0; Plass = FMath::Max(0, static_cast<int32>((Bunn - Y - 14.0) / 12.0) + 1);
		}
		if (Alle1 && Plass) { P->Tekst(TEXT("Life story"), FVector2D(I0.X, Y), Farge(Gull)); Y += 14.0; } // uten historie skal fanene under likevel tegnes
		for (int32 I = Plass ? FMath::Max(0, Alle1 - Plass) : Alle1; I < Alle1; ++I, Y += 12.0) { const person::Minne& Mi = A.person.historie[I]; P->Tekst(FString::Printf(TEXT("Year %d"), Bygd.Aar(Mi.dag)), FVector2D(I0.X, Y), Farge(Svakt)); P->Tekst(Ord(person::Tekst(Mi)), FVector2D(I0.X + 46, Y), FLinearColor::White); }
	}

	const TArray<FKortknapp> K = Kortknapper();
	for (int32 I = 0; I < K.Num(); ++I)
	{
		const bool bO = Over == I; const FVector2D Q = K[I].Boks.Sted + Inn;
		if (K[I].Slag == KORT_ANSIKT) { if (bO) P->Panel(Q - FVector2D(1.5, 1.5), K[I].Boks.Str + FVector2D(3, 3), Farge(Gull), 0.0); if (const Folk* F = Bygd.Finn(K[I].Id)) Ansikt(*F, Q, K[I].Boks.Str.X, Farge(0x3f5590)); continue; }
		const bool bVarsel = K[I].Slag == KORT_FANE && ((K[I].Id == KORT_BEHOV && bHaster) || (K[I].Id == KORT_VENNER && bUro)); P->Panel(Q, K[I].Boks.Str, Farge(K[I].bPaa ? Gull : bO ? 0x3a4f86 : Panelfarge), 0.0);
		P->Tekst(bVarsel ? K[I].Tekst + TEXT(" !") : K[I].Tekst, Q + FVector2D(K[I].Boks.Str.X * 0.5, 5), K[I].bPaa ? Farge(Morkt) : bVarsel ? Farge(Ille) : Farge(Krem), 1.0, 0.5, !K[I].bPaa);
	}
}
