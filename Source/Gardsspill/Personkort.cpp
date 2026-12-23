// Personkortet: fanene Needs, Friends og About, og ordrene spilleren kan gi én person. Fanen Job tegnes i Folkeflate.cpp.
// Alle knappene kommer fra Kortknapper(), så det som tegnes og det musa treffer, alltid er det samme
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double KANTEN = 8.0, FANEY = 35.0, INNHOLD = 60.0, FELT = 160.0, BEHOVH = 22.0, VENNH = 26.0; // FELT: der mood, hjelp og svar står, regnet fra INNHOLD
constexpr int32 VENNRADER = 7; constexpr uint32 Svakt = 0x8f9cc4, Bra = 0x8ff0b4, Ille = 0xff8a7c, Rosa = 0xff9ab8;
struct FBehovrad { behov::Slag Slag; behov::Ordre Ordre; const TCHAR* Ikon; const TCHAR* Knapp; };
const FBehovrad Rader[] =
{
	{behov::Slag::Mat, behov::Ordre::Spis, TEXT("behov_mat"), TEXT("Eat")}, {behov::Slag::Sovn, behov::Ordre::Sov, TEXT("behov_sovn"), TEXT("Sleep")}, {behov::Slag::Do, behov::Ordre::Do, TEXT("behov_do"), TEXT("Go now")},
	{behov::Slag::Vask, behov::Ordre::Vask, TEXT("behov_vask"), TEXT("Wash")}, {behov::Slag::Prat, behov::Ordre::Prat, TEXT("behov_prat"), TEXT("Talk")}, {behov::Slag::Moro, behov::Ordre::Slapp, TEXT("behov_moro"), TEXT("Relax")},
};
static_assert(UE_ARRAY_COUNT(Rader) == behov::SLAG, "et behov mangler på personkortet");
FString Ord(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
}

// et barn har ingen jobb, og viser hvem det er i stedet
ASkog::EKortfane ASkog::Kortside() const { return Barn(Valgt) && Kortfane == KORT_JOBB ? KORT_OM : Kortfane; }

// De personen kjenner, familien først og så de sterkeste følelsene. Bare de som bor her
TArray<ASkog::FKjent> ASkog::Kjente(const Folk& A) const
{
	TArray<FKjent> Ut;
	for (const Folk& F : Bygd.folk)
	{
		if (F.id == A.id) continue; const auto K = A.person.kjente.find(F.id); const bool bKjenner = K != A.person.kjente.end();
		FKjent N; N.Id = F.id; N.bFamilie = Familie(A, F); if (!N.bFamilie && !bKjenner) continue;
		const person::Forhold Nivaa = bKjenner ? K->second.nivaa : person::Forhold::Bekjent; N.bUvenn = Nivaa < person::Forhold::Bekjent; N.bVenn = Nivaa > person::Forhold::Bekjent;
		N.Vekt = (N.bFamilie ? 1000 : 0) + (bKjenner ? FMath::Abs(K->second.tall) : 0) + (N.bVenn || N.bUvenn ? 100 : 0);
		if (A.partner == F.id) { N.Tekst = TEXT("Partner"); N.Vekt += 1000; } else if (A.mor == F.id) N.Tekst = TEXT("Mother"); else if (A.far == F.id) N.Tekst = TEXT("Father"); else if (N.bFamilie) N.Tekst = F.kvinne ? TEXT("Daughter") : TEXT("Son");
		else { N.Tekst = Ord(person::Forholdnavn(Nivaa)); if (N.bUvenn) if (const FString G = Ord(person::Aarsaktekst(K->second.aarsak)); !G.IsEmpty()) N.Tekst += TEXT(", ") + G; }
		Ut.Add(N);
	}
	Ut.Sort([](const FKjent& X, const FKjent& Y) { return X.Vekt != Y.Vekt ? X.Vekt > Y.Vekt : X.Id < Y.Id; }); return Ut;
}

TArray<ASkog::FKortknapp> ASkog::Kortknapper() const
{
	TArray<FKortknapp> Ut; const Folk* A = nullptr; for (const Folk& F : Bygd.folk) if (Valgt && F.id == Valgt) A = &F; if (!A) return Ut;
	const FVector2D H = Panelsted; const double Bredde = Panelmaal().X; const EKortfane Side = Kortside();
	const auto Legg = [&](EKortslag Slag, int32 Id, const TCHAR* Tekst, double X, double Y, double B, bool bPaa, bool bAv = false) { FKortknapp K; K.Slag = Slag; K.Id = Id; K.Tekst = Tekst; K.Boks = {H + FVector2D(X, Y), FVector2D(B, 18.0)}; K.bPaa = bPaa; K.bAv = bAv && !bPaa; Ut.Add(K); };
	static const TCHAR* const Navn1[] = {TEXT("Job"), TEXT("Needs"), TEXT("Friends"), TEXT("About")}; static_assert(UE_ARRAY_COUNT(Navn1) == KORTFANER, "en fane mangler navn");
	const int32 Forste = A->barn ? 1 : 0; const double Fb = (Bredde - 2 * KANTEN + MELLOM) / (KORTFANER - Forste); for (int32 I = Forste; I < KORTFANER; ++I) Legg(KORT_FANE, I, Navn1[I], KANTEN + (I - Forste) * Fb, FANEY, Fb - MELLOM, Side == I);
	if (Side == KORT_BEHOV)
	{
		for (int32 I = 0; I < behov::SLAG; ++I)
		{
			// det som alt er dekket, kan man ikke be om
			const FBehovrad& R1 = Rader[I]; const bool bDekket = R1.Slag == behov::Slag::Mat ? A->sult > tall::METT - tall::MAALTID / 2 : behov::Verdi(A->behov, R1.Slag, A->sult) > 90;
			Legg(KORT_ORDRE, static_cast<int32>(R1.Ordre), R1.Knapp, Bredde - KANTEN - 70.0, INNHOLD + I * BEHOVH, 70.0, A->ordre == R1.Ordre, bDekket);
		}
		if (!A->barn) Legg(KORT_ORDRE, static_cast<int32>(behov::Ordre::Arbeid), TEXT("Keep working"), KANTEN, INNHOLD + 6 * BEHOVH + 4.0, 100.0, A->ordre == behov::Ordre::Arbeid, A->jobb == Jobb::Ingen || Bygd.Natt());
		Legg(KORT_GAA, 0, TEXT("Go somewhere"), A->barn ? KANTEN : KANTEN + 104.0, INNHOLD + 6 * BEHOVH + 4.0, 100.0, bVelgSted || A->ordre == behov::Ordre::Gaa);
	}
	else if (Side == KORT_VENNER)
	{
		const TArray<FKjent> K = Kjente(*A); const int32 Fra = FMath::Clamp(Kortrull, 0, FMath::Max(0, K.Num() - VENNRADER));
		for (int32 I = Fra; I < FMath::Min(K.Num(), Fra + VENNRADER); ++I)
		{
			const double Y = INNHOLD + (I - Fra) * VENNH; const bool bUnna = A->unna.count(K[I].Id) > 0;
			FKortknapp F; F.Slag = KORT_ANSIKT; F.Id = K[I].Id; F.Boks = {H + FVector2D(KANTEN + 1.0, Y), FVector2D(22.0, 22.0)}; Ut.Add(F);
			Legg(KORT_SNAKK, K[I].Id, TEXT("Talk"), Bredde - KANTEN - 114.0, Y + 2.0, 40.0, A->ordre == behov::Ordre::Prat && A->ordreMaal == K[I].Id, bUnna);
			if (!K[I].bFamilie) Legg(KORT_UNNA, K[I].Id, TEXT("Keep apart"), Bredde - KANTEN - 70.0, Y + 2.0, 70.0, bUnna);
		}
	}
	return Ut;
}

int32 ASkog::KortknappUnder(FVector2D Skjerm) const
{
	if (!Valgt) return -1; const FVector2D F = TilFlate(Skjerm); const TArray<FKortknapp> K = Kortknapper(); for (int32 I = 0; I < K.Num(); ++I) if (K[I].Boks.Har(F)) return I; return -1;
}

void ASkog::Kortsvar(bool bGikk, const FString& Nei)
{
	Lyd->Spill(bGikk ? ELyd::Kort : ELyd::Feil); if (bGikk) { Vis.FindOrAdd(Valgt).Sprett = 1.0; Kortbeskjed.Reset(); } else { Kortbeskjed = Nei; Korttid = Tid; }
}

void ASkog::Kortklikk(int32 Nr)
{
	const TArray<FKortknapp> Alle = Kortknapper(); const Folk* A = Bygd.Finn(Valgt); if (!Alle.IsValidIndex(Nr) || !A) return;
	const FKortknapp K = Alle[Nr]; const FString N = Navn(Valgt); const bool bVar = bVelgSted; bVelgSted = false;
	switch (K.Slag)
	{
	case KORT_FANE: Kortfane = static_cast<EKortfane>(K.Id); Kortrull = 0; Kortbeskjed.Reset(); Lyd->Spill(ELyd::Klikk); break;
	case KORT_ORDRE: if (K.bPaa) { Bygd.GiOrdre(Valgt, behov::Ordre::Ingen); Kortsvar(true); } else Kortsvar(!K.bAv && Bygd.GiOrdre(Valgt, static_cast<behov::Ordre>(K.Id)), N + (K.bAv && K.Id != static_cast<int32>(behov::Ordre::Arbeid) ? TEXT(" does not need that now") : TEXT(" can't do that right now"))); break; // et klikk til tar ordren tilbake
	case KORT_GAA: if (A->ordre == behov::Ordre::Gaa) { Bygd.GiOrdre(Valgt, behov::Ordre::Ingen); Kortsvar(true); } else { bVelgSted = !bVar; Kortbeskjed.Reset(); Lyd->Spill(ELyd::Klikk); } break;
	case KORT_SNAKK: if (K.bPaa) { Bygd.GiOrdre(Valgt, behov::Ordre::Ingen); Kortsvar(true); } else Kortsvar(!K.bAv && Bygd.GiOrdre(Valgt, behov::Ordre::Prat, K.Id), N + (K.bAv ? TEXT(" is kept apart from ") : TEXT(" can't talk to ")) + Navn(K.Id) + (K.bAv ? TEXT("") : TEXT(" right now"))); break;
	case KORT_UNNA: Kortsvar(Bygd.HoldUnna(Valgt, K.Id, !K.bPaa)); break;
	case KORT_ANSIKT: Valgt = K.Id; Kortrull = 0; Kortbeskjed.Reset(); Lyd->Spill(ELyd::Klikk); if (const FVis* V = Vis.Find(K.Id)) Kameramal = V->Sted - FVector2D(0, 20); break; // kortet blir stående, så man kan gå fra venn til venn
	}
}

// Klikket i verden etter Go somewhere
void ASkog::Velgsted(FIntPoint Q)
{
	const bool bInne = Q.X >= 0 && Q.Y >= 0 && Q.X < Bygd.B && Q.Y < Bygd.H, bGikk = bInne && Bygd.GiOrdre(Valgt, behov::Ordre::Gaa, Q.Y * Bygd.B + Q.X);
	Kortsvar(bGikk, Navn(Valgt) + TEXT(" can't get there")); if (bGikk) { bVelgSted = false; Stov(FVector2D(Q.X + 0.5, Q.Y + 0.5) * R, TEXT("prikk"), 8, Farge(Gull), 80, 100); }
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

	if (Side == KORT_BEHOV)
	{
		int32 Pekt1 = -1; const FVector2D M = TilFlate(Mus);
		for (int32 I = 0; I < behov::SLAG; ++I)
		{
			const FBehovrad& R1 = Rader[I]; const FVector2D Q = I0 + FVector2D(0, I * BEHOVH); const int32 V = behov::Verdi(A.behov, R1.Slag, A.sult); const behov::Nivaa Nv = behov::Nivaaet(A.behov, R1.Slag, A.sult); const bool bGalt = Nv <= behov::Nivaa::Kritisk;
			if (FBoks{Q, FVector2D(Indre, BEHOVH)}.Har(M)) Pekt1 = I;
			const double Bx = 84.0, Bb = Indre - 70.0 - Bx - 34.0; Ikon(R1.Ikon, Q + FVector2D(9, 9), 0.9); P->Tekst(Ord(behov::Navn(R1.Slag)), Q + FVector2D(24, 5), bGalt ? Farge(Ille) : FLinearColor::White);
			P->Flate(Q + FVector2D(Bx, 6), FVector2D(Bb, 6), Farge(0x3a4a78)); P->Flate(Q + FVector2D(Bx, 6), FVector2D(Bb * V / 100.0, 6), Farge(bGalt ? Rodt : Nv == behov::Nivaa::Lavt ? Krem : Bra)); P->Tekst(FString::FromInt(V), Q + FVector2D(Bx + Bb + 24, 5), bGalt ? Farge(Ille) : Farge(Svakt), 1.0, 1.0);
		}
		// nederst: det siste svaret, hjelp til raden under musa, eller humøret og de to viktigste grunnene
		const FVector2D Q = I0 + FVector2D(0, FELT);
		if (bVelgSted) P->Tekst(TEXT("Click where ") + Navn(A.id) + TEXT(" should go"), Q, Farge(Gull));
		else if (!Kortbeskjed.IsEmpty() && Tid - Korttid < 4.0) P->Tekst(Kortbeskjed, Q, Farge(Ille));
		else if (Pekt1 >= 0) Avsnitt(Ord(behov::Hjelp(Rader[Pekt1].Slag)), Q, Indre, Farge(Svakt), 2);
		else
		{
			const std::vector<person::Grunn> G = Bygd.Grunner(A); const int32 Hu = person::Humor(G); const FString T = Ord(person::Humornavn(Hu)); P->Tekst(T, Q, Hu < 40 ? Farge(Ille) : Farge(Gull));
			const double X = FMath::Max(64.0, P->Bredde(T) + 12.0); for (int32 I = 0; I < FMath::Min(2, static_cast<int32>(G.size())); ++I) { const bool bGod = G[I].poeng > 0; P->Tekst(FString::Printf(TEXT("%+d"), G[I].poeng), Q + FVector2D(X + 18, I * 12), Farge(bGod ? Bra : Ille), 1.0, 1.0); P->Tekst(Ord(G[I].tekst), Q + FVector2D(X + 24, I * 12), Farge(Krem)); }
		}
	}
	else if (Side == KORT_VENNER)
	{
		const TArray<FKjent> K = Kjente(A); const int32 Maks = FMath::Max(0, K.Num() - VENNRADER), Fra = FMath::Clamp(Kortrull, 0, Maks);
		if (!K.Num()) P->Tekst(Navn(A.id) + TEXT(" does not know anyone yet"), I0 + FVector2D(0, 4), Farge(Svakt));
		for (int32 I = Fra; I < FMath::Min(K.Num(), Fra + VENNRADER); ++I)
		{
			const FVector2D Q = I0 + FVector2D(0, (I - Fra) * VENNH); const FString N = Navn(K[I].Id); P->Tekst(N, Q + FVector2D(30, 0), FLinearColor::White);
			if (K[I].bUvenn) Ikon(TEXT("uvenn"), Q + FVector2D(40 + P->Bredde(N), 5), 0.7); else if (A.partner == K[I].Id) Hjerte(Q + FVector2D(38 + P->Bredde(N), 5), 1.0); else if (K[I].bVenn) Ikon(TEXT("venn"), Q + FVector2D(40 + P->Bredde(N), 5), 0.7);
			P->Tekst(K[I].Tekst, Q + FVector2D(30, 12), K[I].bUvenn ? Farge(Ille) : K[I].bFamilie ? Farge(Rosa) : K[I].bVenn ? Farge(Bra) : Farge(Svakt));
		}
		if (Maks) { const double Hh = VENNRADER * VENNH - 6.0, Del = static_cast<double>(VENNRADER) / K.Num(); P->Flate(H + FVector2D(Bredde - 5, INNHOLD), FVector2D(2, Hh), Farge(0x3a4a78)); P->Flate(H + FVector2D(Bredde - 5, INNHOLD + Hh * (1.0 - Del) * Fra / Maks), FVector2D(2, Hh * Del), Farge(Svakt)); }
		if (!Kortbeskjed.IsEmpty() && Tid - Korttid < 4.0) { const FVector2D Q = I0 + FVector2D(0, VENNRADER * VENNH - 14.0); P->Flate(Q - FVector2D(2, 3), FVector2D(Indre - 2, 16), Farge(Morkt)); P->Tekst(Kortbeskjed, Q, Farge(Ille)); }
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
		FString Trekk; const auto Og = [](FString& S, const FString& Ny) { if (!Ny.IsEmpty()) S += (S.IsEmpty() ? TEXT("") : TEXT(", ")) + Ny; };
		for (int32 I = 0; I < person::AKSER; ++I) Og(Trekk, Ord(person::Trekknavn(static_cast<person::Akse>(I), A.person.trekk[I]))); Og(Trekk, Ord(person::Saernavn(A.person.saertrekk))); Og(Trekk, Ord(person::Rytmenavn(A.person.rytme)));
		Y += 4.0; Linje(Trekk, Farge(Krem));
		if (!A.barn) { FString L; for (const int32 F : A.person.liker) Og(L, Ord(person::Fagnavn(static_cast<person::Fag>(F)))); if (!L.IsEmpty()) Linje(TEXT("Likes: ") + L, Farge(Bra), 1); if (A.person.misliker) Linje(TEXT("Dislikes: ") + Ord(person::Fagnavn(static_cast<person::Fag>(A.person.misliker))), Farge(Ille), 1); }
		// livshistorien: så mange av de siste linjene som det er plass til
		Y += 6.0; const int32 Alle1 = static_cast<int32>(A.person.historie.size()), Plass = FMath::Max(0, static_cast<int32>((Bunn - Y - 14.0) / 12.0) + 1); if (!Alle1 || !Plass) return;
		P->Tekst(TEXT("Life story"), FVector2D(I0.X, Y), Farge(Gull)); Y += 14.0;
		for (int32 I = FMath::Max(0, Alle1 - Plass); I < Alle1; ++I, Y += 12.0) { const person::Minne& Mi = A.person.historie[I]; P->Tekst(FString::Printf(TEXT("Year %d"), Bygd.Aar(Mi.dag)), FVector2D(I0.X, Y), Farge(Svakt)); P->Tekst(Ord(person::Tekst(Mi)), FVector2D(I0.X + 46, Y), FLinearColor::White); }
	}

	const TArray<FKortknapp> K = Kortknapper();
	for (int32 I = 0; I < K.Num(); ++I)
	{
		const bool bO = Over == I; const FVector2D Q = K[I].Boks.Sted + Inn;
		if (K[I].Slag == KORT_ANSIKT) { if (bO) P->Panel(Q - FVector2D(1.5, 1.5), K[I].Boks.Str + FVector2D(3, 3), Farge(Gull), 0.0); if (const Folk* F = Bygd.Finn(K[I].Id)) Ansikt(*F, Q, K[I].Boks.Str.X, Farge(0x3f5590)); continue; }
		const bool bVarsel = K[I].Slag == KORT_FANE && K[I].Id == KORT_BEHOV && bHaster; P->Panel(Q, K[I].Boks.Str, Farge(K[I].bPaa ? Gull : bO && !K[I].bAv ? 0x3a4f86 : Panelfarge, K[I].bAv ? 0.45f : 1.0f), 0.0);
		P->Tekst(bVarsel ? K[I].Tekst + TEXT(" !") : K[I].Tekst, Q + FVector2D(K[I].Boks.Str.X * 0.5, 5), K[I].bPaa ? Farge(Morkt) : K[I].bAv ? Farge(Svakt) : bVarsel ? Farge(Ille) : Farge(Krem), 1.0, 0.5, !K[I].bPaa);
	}
}
