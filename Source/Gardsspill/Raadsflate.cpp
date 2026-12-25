// Rådet, siden «Council» i byoversikten: saken som avgjøres øverst, og under den hvem som har makt, hva de voksne mener, og hva spilleren kan gjøre.
// Hva som står der, regnes ut i Kjerne/Raadsside.cpp av reglene i Lov.h og Styre.h. Spilleren kan foreslå og be, aldri bestemme. Har ikke bygda lovene, vises bare den som styrer. Byflate.cpp kaller funksjonene her
#include "Bytegn.h"
#include "Lagring.h"

using namespace gard;
using namespace tegning;
using namespace bytegn;
using ESyn = raadsside::Syn;

namespace
{
constexpr double TOPPEN = 30.0, SAKH = 172.0, ROM = 7.0, KANTEN = 14.0, STEMMERY = 72.0, STEMMEH = 58.0, KNAPPH = 20.0, LOVRAD = 21.0, ANDREH = 34.0, SYNH = 62.0, RUTEH = 23.0, HODER[] = {28.0, 24.0, 20.0, 16.0, 13.0, 10.0, 8.0}; // høydene på delene, luften mellom dem, der teksten begynner, og ansiktene når mange stemmer
constexpr int32 KORTENE = 5; constexpr double GAMMELT = 0.5; // så mange får hvert sitt kort, og sekunder før siden regnes ut på nytt
constexpr uint32 FELTET = 0x222d52, KORT = 0x1a2342, LYST = 0x33467a, SAKEN = 0x2a3862, LILLA = 0x9a7cf0, BLEK = 0xc3cbe6, KNAPPEN = 0x3a4f86, LYSKNAPP = 0x4a62a4, BUNN = 0x10142c;
constexpr uint32 SYNTONE[] = {0x8ff0b4, 0xffd86a, 0xff8a7c}; constexpr const TCHAR* SYNORD[] = {TEXT("For"), TEXT("Unsure"), TEXT("Against")}; static_assert(UE_ARRAY_COUNT(SYNORD) == static_cast<int32>(ESyn::Antall));
constexpr uint32 PRIKK[] = {0x4aa8f0, 0x7fb0e0, 0x9aa4c8, 0xd89c74, 0xf09a4a}; static_assert(UE_ARRAY_COUNT(PRIKK) == raadsside::FELT); // fra den ene ytterkanten til den andre
struct FHjelp { const TCHAR* Navn; const TCHAR* Mer; const TCHAR* Ellers; }; constexpr FHjelp GJOREMAAL[] = {{TEXT("Talk to one person"), TEXT("Once for each question"), TEXT("When someone is unsure")}, {TEXT("Suggest a law"), TEXT("They can say no"), nullptr}, {TEXT("Send a sign about a town"), TEXT("Costs influence"), TEXT("When we know another town")}}; // Ellers står der når det ikke går nå
const FLinearColor Svak = Farge(0x8f9cc4);
void Prikken(UPensel& P, FVector2D H, double St, const FLinearColor& C) { if (St < 4.0) { P.Flate(H, FVector2D(St, St), C); return; } P.Flate(H + FVector2D(1, 0), FVector2D(St - 2.0, St), C); P.Flate(H + FVector2D(0, 1), FVector2D(St, St - 2.0), C); } // rund når den er stor nok
}

const raadsside::Side& ASkog::Raadstall()
{
	if (Raadsett >= 0.0 && FMath::Abs(Tid - Raadsett) < GAMMELT) return Raadsiden;
	Raadsett = Tid; Raadsiden = raadsside::Lag(Raadsreglene(), raadsside::Les(Bygd)); return Raadsiden;
}
int32 ASkog::Raadside() // den som er valgt, så lenge den finnes. Ellers saken, og uten noen sak lovene eller styreformene
{
	bool bLov = false, bStyre = false; for (const raadsside::Sak& S : Raadstall().saker) (S.styreform ? bStyre : bLov) = true;
	const bool bLover = !Raadstall().lover.empty(); if (Raadvist == FORMENE || (Raadvist == LOVENE && bLover) || (Raadvist == RAADSSAK && bLov) || (Raadvist == STYRESAK && bStyre)) return Raadvist; return bLov ? RAADSSAK : bStyre ? STYRESAK : bLover ? LOVENE : FORMENE;
}
const raadsside::Sak* ASkog::Raadsak() { const int32 S = Raadside(); if (S >= LOVENE) return nullptr; for (const raadsside::Sak& Q : Raadstall().saker) if (Q.styreform == (S == STYRESAK)) return &Q; return nullptr; }
int32 ASkog::Raadsvalgt() { const raadsside::Sak* S = Raadsak(); if (!S) return -1; if (S->KanHviske(Raadvelger)) return Raadvelger; for (const raadsside::Stemme& Q : S->stemmer) if (S->KanHviske(Q.id)) return Q.id; return -1; } // den spilleren kan snakke med, ellers -1

// ------------------------------------------------ hvor alt står. Tegningen og klikkene bruker de samme plassene
ASkog::FRaadplass ASkog::Raadsplass()
{
	const raadsside::Side& S = Raadstall(); FRaadplass U; const FBoks M = Byboks(); const double L = M.Str.X, Deler = S.lover.empty() ? 2.0 : 3.0, Sp = FMath::FloorToDouble((L - 16.0 - (Deler - 1.0) * ROM) / Deler), Y = M.Sted.Y + TOPPEN + SAKH + ROM, H = M.Sted.Y + M.Str.Y - 8.0 - Y;
	U.Sak = {M.Sted + FVector2D(8, TOPPEN), FVector2D(L - 16.0, SAKH)}; const auto Del = [&](int32 I) { return FBoks{FVector2D(M.Sted.X + 8.0 + I * (Sp + ROM), Y), FVector2D(Sp, H)}; }; U.Makt = Del(0); if (!S.lover.empty()) U.Syn = Del(1); /* holdningene følger med lovene */ U.Hjelp = Del(S.lover.empty() ? 1 : 2); const double Bred = U.Sak.Str.X - 2.0 * KANTEN;
	double X = U.Sak.Sted.X + U.Sak.Str.X - 8.0; const auto Side1 = [&](int32 Nr, const FString& T) { const double B = P->Bredde(T) + 14.0; X -= B; U.Sider.Add({RAADSIDE + Nr, {FVector2D(X, U.Sak.Sted.Y + 5.0), FVector2D(B, 17.0)}}); X -= 4.0; }; // fra høyre
	Side1(FORMENE, TEXT("All ways to rule")); if (!S.lover.empty()) Side1(LOVENE, TEXT("All laws")); for (int32 I = static_cast<int32>(S.saker.size()) - 1; I >= 0; --I) Side1(S.saker[static_cast<size_t>(I)].styreform ? STYRESAK : RAADSSAK, Ord8(S.saker[static_cast<size_t>(I)].kort));
	const auto Rekke = [&](int32 N, double Y0, double Hoy, double Mest) { const double B = FMath::Min(Mest, FMath::FloorToDouble((Bred - (N - 1) * 6.0) / N)); for (int32 I = 0; I < N; ++I) U.Kort.Add({U.Sak.Sted + FVector2D(KANTEN + I * (B + 6.0), Y0), FVector2D(B, Hoy)}); };
	if (const raadsside::Sak* Q = Raadsak())
	{
		const int32 N = static_cast<int32>(Q->stemmer.size()); if (N && N <= KORTENE) { Rekke(N, STEMMERY, STEMMEH, 226.0); for (int32 I = 0; I < N; ++I) U.Stemmer.Add({I, true, U.Kort[I]}); }
		else if (N)
		{
			Rekke(3, STEMMERY, STEMMEH, 1000.0); const double Rom = U.Kort[0].Str.X - 16.0, Rh = STEMMEH - 20.0; const int32 Flest = FMath::Max3(Q->antall[0], Q->antall[1], Q->antall[2]); int32 Rad1 = 1, Rader = 1;
			for (const double St : HODER) { U.Hode = St; Rad1 = FMath::Max(1, FMath::FloorToInt((Rom + 2.0) / (St + 2.0))); Rader = FMath::Max(1, FMath::FloorToInt((Rh + 2.0) / (St + 2.0))); if (Rad1 * Rader >= Flest) break; }
			int32 Nr[3] = {}; for (int32 I = 0; I < N; ++I) { const int32 K = static_cast<int32>(Q->stemmer[static_cast<size_t>(I)].syn), J = Nr[K]++; if (J < Rad1 * Rader) U.Stemmer.Add({I, false, {U.Kort[K].Sted + FVector2D(8.0 + J % Rad1 * (U.Hode + 2.0), 18.0 + J / Rad1 * (U.Hode + 2.0)), FVector2D(U.Hode, U.Hode)}}); else ++U.Utenfor[K]; }
		}
		if (const int32 V = Raadsvalgt(); V >= 0)
		{
			const FString Navnet = Ord8(Bygd.Finn(V) ? Bygd.Finn(V)->navn : Bygd.Borte(V) ? Bygd.Borte(V)->navn : std::string()); const double B = FMath::Min(P->Bredde(TEXT("Ask ") + Navnet + TEXT(" to say yes")) + 22.0, FMath::FloorToDouble(Bred * 0.32)); const FVector2D H1 = U.Sak.Sted + FVector2D(KANTEN, SAKH - KNAPPH - 9.0);
			U.Ja = {H1, FVector2D(B, KNAPPH)}; U.Nei = {H1 + FVector2D(B + 6.0, 0), FVector2D(B, KNAPPH)};
		}
	}
	else Rekke(Raadside() == LOVENE ? static_cast<int32>(S.lover.size()) : static_cast<int32>(S.former.size()), 27.0, SAKH - 34.0, 1000.0);

	// lederen, de andre folk hører på, og knappen nederst
	const int32 N = static_cast<int32>(S.leder.hvem.size()); const double Stor = N > 1 ? FMath::Min(40.0, FMath::FloorToDouble((Sp - 2.0 * KANTEN - (N - 1) * 5.0) / N)) : Sp < 260.0 ? 56.0 : 80.0; for (int32 I = 0; I < N; ++I) U.Ledere.Add({U.Makt.Sted + FVector2D(KANTEN + I * (Stor + 5.0), 26), FVector2D(Stor, Stor)});
	U.Bytte = {U.Makt.Sted + FVector2D(KANTEN, H - KNAPPH - 9.0), FVector2D(Sp - 2.0 * KANTEN, KNAPPH)}; U.Rad = U.Makt.Sted.Y + (N > 1 ? 26.0 + Stor + 81.0 : 26.0 + FMath::Max(Stor, 80.0) + 30.0);
	for (int32 I = 0; I < static_cast<int32>(S.andre.size()); ++I) { const FBoks K{FVector2D(U.Makt.Sted.X + KANTEN - 4.0, U.Rad + 15.0 + I * ANDREH), FVector2D(Sp - 2.0 * KANTEN + 8.0, ANDREH - 2.0)}; if (K.Sted.Y + K.Str.Y < U.Bytte.Sted.Y - 2.0) U.Andre.Add(K); }
	const int32 Hva[] = {Raadsvalgt() >= 0 ? RAADSIDE + RAADSSAK : -1, RAADSIDE + LOVENE, Bygd.utland.byer.empty() ? -1 : int32(RAADTEGN)}; static_assert(UE_ARRAY_COUNT(Hva) == UE_ARRAY_COUNT(GJOREMAAL));
	double Yh = U.Hjelp.Sted.Y + 99.0; for (const int32 Nr : Hva) { if (S.lover.empty() && Nr != Hva[2]) continue; U.Gjor.Add({Nr, {FVector2D(U.Hjelp.Sted.X + KANTEN - 4.0, Yh), FVector2D(Sp - 2.0 * KANTEN + 8.0, 34.0)}}); Yh += 38.0; }
	return U;
}
ASkog::FBoks ASkog::Lovrad(const FBoks& K, int32 I) const { return {K.Sted + FVector2D(4.0, 47.0 + I * LOVRAD), FVector2D(K.Str.X - 8.0, LOVRAD - 2.0)}; }
ASkog::FBoks ASkog::Formknapp(const FBoks& K) const { return {K.Sted + FVector2D(6.0, K.Str.Y - KNAPPH - 6.0), FVector2D(K.Str.X - 12.0, KNAPPH)}; }
ASkog::FBoks ASkog::Synsrute(int32 A, int32 F) { const FBoks M = Raadsplass().Syn; const double B = FMath::FloorToDouble((M.Str.X - 2.0 * KANTEN - (raadsside::FELT - 1) * 3.0) / raadsside::FELT); return {M.Sted + FVector2D(KANTEN + F * (B + 3.0), 39.0 + A * SYNH), FVector2D(B, RUTEH)}; }
ASkog::FBoks ASkog::Synsprikk(const FBoks& R1, int32 I, int32 Antall) const // prikkene blir mindre når det er mange
{
	for (double St = 6.0;; St -= 1.0) { const int32 Rad1 = FMath::FloorToInt((R1.Str.X - 5.0) / (St + 1.0)), Rader = FMath::FloorToInt((R1.Str.Y - 3.0) / (St + 1.0)); if (Rad1 * Rader >= Antall || St <= 2.0) return {R1.Sted + FVector2D(3.0 + I % Rad1 * (St + 1.0), 2.0 + FMath::Min(I / Rad1, Rader - 1) * (St + 1.0)), FVector2D(St, St)}; }
}

void ASkog::Raadsfelter(TArray<FTallsted>& Ut)
{
	const raadsside::Side& S = Raadstall(); const FRaadplass U = Raadsplass(); Ut.Append(U.Sider); const int32 Vist = Raadside();
	if (const raadsside::Sak* Q = Raadsak()) for (const FRaadstemme& K : U.Stemmer) { const int32 Id = Q->stemmer[static_cast<size_t>(K.Nr)].id; Ut.Add({Q->KanHviske(Id) ? RAADVELG + K.Nr : BYPERSON + Id, K.Boks}); }
	if (U.Ja.Str.X > 0.0) { Ut.Add({RAADJA, U.Ja}); Ut.Add({RAADNEI, U.Nei}); }
	for (int32 I = 0; I < U.Kort.Num() && Vist >= LOVENE; ++I)
	{
		if (Vist == FORMENE) { if (S.former[static_cast<size_t>(I)].kan) Ut.Add({RAADFORM + I, Formknapp(U.Kort[I])}); continue; }
		const auto& V = S.lover[static_cast<size_t>(I)].valg; for (int32 K = 0; K < static_cast<int32>(V.size()); ++K) if (V[static_cast<size_t>(K)].kan) Ut.Add({RAADLOV + I * avgjorelse::VALG + K, Lovrad(U.Kort[I], K)});
	}
	for (int32 I = 0; I < U.Ledere.Num(); ++I) Ut.Add({BYPERSON + S.leder.hvem[static_cast<size_t>(I)], U.Ledere[I]});
	for (int32 I = 0; I < U.Andre.Num(); ++I) Ut.Add({BYPERSON + S.andre[static_cast<size_t>(I)].id, U.Andre[I]});
	Ut.Add({RAADSIDE + FORMENE, U.Bytte}); for (const FTallsted& Q : U.Gjor) if (Q.Nr >= 0) Ut.Add(Q);
	if (U.Syn.Str.X > 0.0) for (int32 A = 0; A < holdning::SLAG; ++A) for (int32 F = 0; F < raadsside::FELT; ++F) { const auto& L = S.akser[A].felt[F]; const FBoks R1 = Synsrute(A, F); for (int32 I = 0; I < static_cast<int32>(L.size()); ++I) Ut.Add({BYPERSON + L[static_cast<size_t>(I)], Synsprikk(R1, I, static_cast<int32>(L.size()))}); }
}

// ------------------------------------------------ hva et klikk gjør. Sier reglene nei, skjer ingenting
bool ASkog::Raadsvalg(int32 Nr)
{
	if (Nr == BYRAADET || Nr == BYNAA || Nr == BYKRONIKE) { bRaadet = Nr == BYRAADET; if (!bRaadet) return false; bKronike = false; Raadsett = -1.0; Raadvist = Raadvelger = -1; return true; }
	if (!Raadet() || Nr < RAADSIDE || Nr >= BYPERSON) return false; const raadsside::Regler Q = Raadsreglene(); bool bGikk = true;
	if (Nr < RAADSIDE + RAADSSIDER) Raadvist = Nr - RAADSIDE; else if (Nr == RAADTEGN) { Aapneaand(); return true; }
	else if (Nr >= RAADVELG && Nr < RAADLOV) { const raadsside::Sak* S = Raadsak(); if (S && Nr - RAADVELG < static_cast<int32>(S->stemmer.size())) Raadvelger = S->stemmer[static_cast<size_t>(Nr - RAADVELG)].id; }
	else
	{
		const raadsside::Grunnlag G = raadsside::Les(Bygd);
		if (Nr == RAADJA || Nr == RAADNEI) bGikk = Q.Lover() && !Q.bok->saker.empty() && lov::Hvisk(*Q.bok, *Q.vedtatt, G.velgere, *G.minner, G.sted, raadsside::Styret(Q, G), Raadsvalgt(), Nr == RAADJA ? Q.bok->saker[0].valg : lov::Gjelder(*Q.vedtatt, Q.bok->saker[0].lov), G.dag);
		else if (Nr >= RAADFORM) { bGikk = styre::Foresla(*Q.styre, static_cast<styre::Form>(Nr - RAADFORM), G.dag); if (bGikk) Raadvist = STYRESAK; }
		else { bGikk = Q.Lover() && lov::Foreslaa(*Q.bok, *Q.vedtatt, static_cast<lov::Lov>((Nr - RAADLOV) / avgjorelse::VALG), (Nr - RAADLOV) % avgjorelse::VALG, G.sted, G.dag); if (bGikk) Raadvist = RAADSSAK; }
	}
	Raadsett = -1.0; Lyd->Spill(bGikk ? ELyd::Klikk : ELyd::Feil); return true;
}

// ------------------------------------------------ saken, lovene og styreformene
void ASkog::TegnRaadssaken(const FRaadplass& U, int32 Over)
{
	const raadsside::Sak& Q = *Raadsak(); const FVector2D H = U.Sak.Sted; const double L = U.Sak.Str.X; const FVector2D Pek = TilFlate(Mus);
	const FString Sp = Ord8(Q.sporsmaal), Frist = Ord8(Q.frist); const double Rom = L - 2.0 * KANTEN - P->Bredde(Frist) - 16.0; const bool bStor = P->Bredde(Sp, 2.0) <= Rom; P->Tekst(Ord8(Q.hvem), H + FVector2D(KANTEN, 8), Farge(Gull)); P->Tekst(Sp, H + FVector2D(KANTEN, bStor ? 21 : 27), Farge(Krem), bStor ? 2.0 : 1.0);
	P->Tekst(Frist, H + FVector2D(L - KANTEN, 28), Farge(Q.haster ? 0xff8a7c : Gull), 1.0, 1.0); const FString F = TEXT("New: ") + Ord8(Q.forslag); P->Tekst(F, H + FVector2D(KANTEN, 43), Farge(0xd8c8ff)); P->Tekst(TEXT("Today: ") + Ord8(Q.naa), H + FVector2D(KANTEN + P->Bredde(F) + 18.0, 43), Farge(BLEK)); P->Tekst(Kutt(*P, Ord8(Q.av + ". " + Q.regel), L - 2.0 * KANTEN), H + FVector2D(KANTEN, 56), Svak);
	const raadsside::Stemme* Pekt = nullptr; const int32 Valgte = Raadsvalgt(); const bool bKort = U.Stemmer.Num() && U.Stemmer[0].bKort;
	if (!U.Stemmer.Num()) P->Tekst(TEXT("No one can vote on this now"), H + FVector2D(KANTEN, STEMMERY + 8.0), Svak);
	else if (!bKort) for (int32 I = 0; I < 3; ++I) { const FBoks& M = U.Kort[I]; P->Panel(M.Sted, M.Str, Farge(KORT), 0.0); P->Flate(M.Sted + FVector2D(0, 1), FVector2D(3, M.Str.Y - 2), Farge(SYNTONE[I])); P->Tekst(FString::Printf(TEXT("%s  %d"), SYNORD[I], Q.antall[I]), M.Sted + FVector2D(8, 5), Farge(SYNTONE[I])); if (U.Utenfor[I]) P->Tekst(FString::Printf(TEXT("+%d more"), U.Utenfor[I]), M.Sted + FVector2D(M.Str.X - 6.0, 5), Svak, 1.0, 1.0); }
	for (const FRaadstemme& K : U.Stemmer)
	{
		const raadsside::Stemme& S = Q.stemmer[static_cast<size_t>(K.Nr)]; const FBoks& M = K.Boks; const uint32 Tone = SYNTONE[static_cast<int32>(S.syn)]; const bool bO = M.Har(Pek) && Over > 0, bV = S.id == Valgte; const Folk* A = Bygd.Finn(S.id); if (!A) A = Bygd.Borte(S.id); if (bO) Pekt = &S; if (!A) continue;
		if (!K.bKort) { if (bO || bV) P->Flate(M.Sted - 1.0, M.Str + 2.0, Farge(bO ? Krem : Gull)); Ansikt(*A, M.Sted, M.Str.X, Farge(LYST)); continue; }
		if (bV) P->Panel(M.Sted - 1.0, M.Str + 2.0, Farge(Gull), 0.0); P->Panel(M.Sted, M.Str, Farge(bO ? LYST : KORT), 0.0); P->Flate(M.Sted + FVector2D(0, 1), FVector2D(3, M.Str.Y - 2), Farge(Tone)); const double St = M.Str.X < 150.0 ? 26.0 : 42.0; Ansikt(*A, M.Sted + FVector2D(8, 8), St, Farge(LYST));
		const TCHAR* T = SYNORD[static_cast<int32>(S.syn)]; const double X = St + 15.0, R1 = M.Str.X - X - 6.0; P->Tekst(Kutt(*P, Ord8(A->navn), St > 30.0 ? R1 - P->Bredde(T) - 6.0 : R1), M.Sted + FVector2D(X, 8), Farge(Krem)); P->Tekst(T, St > 30.0 ? M.Sted + FVector2D(M.Str.X - 7.0, 8) : M.Sted + FVector2D(X, 21), Farge(Tone), 1.0, St > 30.0 ? 1.0 : 0.0);
		if (St > 30.0) Brutt(*P, Ord8(S.hvorfor), M.Sted + FVector2D(X, 23), R1, S.hvisket ? 1 : 2, Svak); else P->Tekst(Kutt(*P, Ord8(S.hvorfor), M.Str.X - 14.0), M.Sted + FVector2D(8, 40), Svak); if (S.hvisket && St > 30.0) P->Tekst(TEXT("You talked"), M.Sted + FVector2D(X, 38), Farge(0xd8c8ff));
	}
	// nederst: knappene, eller hvorfor det ikke er noen. Den man peker på blant mange, står her med ord
	const double Y = SAKH - KNAPPH - 9.0; const FString Naa = Q.stemmer.empty() ? FString() : Q.ja ? FString(TEXT("Today it would pass")) : FString(TEXT("Today it would fail")); P->Tekst(Naa, H + FVector2D(L - KANTEN, Y + 5.0), Farge(Q.ja ? 0x8ff0b4 : 0xff8a7c), 1.0, 1.0); double X = KANTEN; const double Slutt = L - KANTEN - P->Bredde(Naa) - 14.0;
	const auto Navnet = [&](int32 Id) { const Folk* A = Bygd.Finn(Id); if (!A) A = Bygd.Borte(Id); return A ? Ord8(A->navn) : FString(TEXT("Someone")); };
	if (Valgte >= 0) for (const auto& [Nr, M] : {FTallsted{RAADJA, U.Ja}, FTallsted{RAADNEI, U.Nei}}) { const bool bO = Over == Nr; P->Panel(M.Sted, M.Str, Farge(bO ? LYSKNAPP : KNAPPEN), 1.5); P->Tekst(Kutt(*P, TEXT("Ask ") + Navnet(Valgte) + (Nr == RAADJA ? TEXT(" to say yes") : TEXT(" to say no")), M.Str.X - 8.0), M.Sted + FVector2D(M.Str.X * 0.5, 5), Farge(Krem), 1.0, 0.5); X += M.Str.X + 6.0; }
	FString T; if (Pekt && !bKort) T = Navnet(Pekt->id) + TEXT(": ") + Ord8(Pekt->hvorfor); else if (Valgte >= 0) T = TEXT("You can ask one person. They decide."); else if (Q.styreform) T = TEXT("You can suggest it, but they decide"); else if (Q.hvisket >= 0) T = TEXT("You asked ") + Navnet(Q.hvisket) + (Q.hviskja ? TEXT(" to say yes. Now it is up to them") : TEXT(" to say no. Now it is up to them")); else if (Q.stemmer.size()) T = TEXT("Everyone has made up their mind");
	if (Valgte >= 0) X += 6.0; P->Tekst(Kutt(*P, T, Slutt - X), H + FVector2D(X, Y + 5.0), Pekt && !bKort ? Farge(Krem) : Svak);
}

void ASkog::TegnLovene(const FRaadplass& U, int32 Over)
{
	const auto& L = Raadstall().lover; P->Tekst(TEXT("Our laws"), U.Sak.Sted + FVector2D(KANTEN, 8), Farge(Gull)); const double X = KANTEN + P->Bredde(TEXT("Our laws")) + 12.0; P->Tekst(Kutt(*P, TEXT("Click one to suggest it. The numbers are adults who like it best."), U.Sider.Last().Boks.Sted.X - U.Sak.Sted.X - X - 8.0), U.Sak.Sted + FVector2D(X, 8), Svak);
	for (int32 I = 0; I < U.Kort.Num(); ++I)
	{
		const raadsside::Lovkort& K = L[static_cast<size_t>(I)]; const FBoks& M = U.Kort[I]; P->Panel(M.Sted, M.Str, Farge(KORT), 0.0); P->Tekst(Ord8(K.navn), M.Sted + FVector2D(8, 6), Farge(Gull)); Brutt(*P, Ord8(K.sporsmaal), M.Sted + FVector2D(8, 19), M.Str.X - 14.0, 2, Farge(BLEK));
		for (int32 V = 0; V < static_cast<int32>(K.valg.size()); ++V)
		{
			const raadsside::Lovvalg& Q = K.valg[static_cast<size_t>(V)]; const FBoks R1 = Lovrad(M, V); const bool bO = Over == RAADLOV + I * avgjorelse::VALG + V; if (Q.gjelder || Q.kan) P->Panel(R1.Sted, R1.Str, Farge(Q.gjelder ? 0x5a4a20 : bO ? LYSKNAPP : KNAPPEN), 0.0);
			const FString N = FString::FromInt(Q.liker); const FLinearColor C = Q.gjelder ? Farge(Gull) : Q.kan ? Farge(Krem) : Svak; P->Tekst(N, R1.Sted + FVector2D(R1.Str.X - 5.0, 5), C, 1.0, 1.0); P->Tekst(Kutt(*P, Ord8(Q.navn), R1.Str.X - P->Bredde(N) - 16.0), R1.Sted + FVector2D(5, 5), C);
		}
		P->Tekst(Kutt(*P, Ord8(K.hvorfor), M.Str.X - 14.0), M.Sted + FVector2D(8, M.Str.Y - 16.0), Svak);
	}
}

void ASkog::TegnFormene(const FRaadplass& U, int32 Over)
{
	const auto& L = Raadstall().former; P->Tekst(TEXT("Ways to rule"), U.Sak.Sted + FVector2D(KANTEN, 8), Farge(Gull)); const double X = KANTEN + P->Bredde(TEXT("Ways to rule")) + 12.0; P->Tekst(Kutt(*P, TEXT("You can suggest one. The town decides."), U.Sider.Last().Boks.Sted.X - U.Sak.Sted.X - X - 8.0), U.Sak.Sted + FVector2D(X, 8), Svak);
	for (int32 I = 0; I < U.Kort.Num(); ++I)
	{
		const raadsside::Formkort& K = L[static_cast<size_t>(I)]; const FBoks& M = U.Kort[I]; P->Panel(M.Sted, M.Str, Farge(K.gjelder ? 0x5a4a20 : KORT), 0.0); P->Tekst(Ord8(K.navn), M.Sted + FVector2D(8, 7), K.gjelder ? Farge(Gull) : K.aapen ? Farge(Krem) : Svak); Brutt(*P, Ord8(K.linje), M.Sted + FVector2D(8, 23), M.Str.X - 14.0, 4, K.gjelder ? Farge(Krem) : K.aapen ? Farge(BLEK) : Svak);
		if (K.kan) { const FBoks Kn = Formknapp(M); P->Panel(Kn.Sted, Kn.Str, Farge(Over == RAADFORM + I ? LYSKNAPP : KNAPPEN), 1.5); P->Tekst(TEXT("Suggest"), Kn.Sted + FVector2D(Kn.Str.X * 0.5, 5), Farge(Krem), 1.0, 0.5); }
		else P->Tekst(Kutt(*P, K.gjelder ? FString(TEXT("How we rule now")) : Ord8(K.hvorfor), M.Str.X - 14.0), M.Sted + FVector2D(8, M.Str.Y - 18.0), K.gjelder ? Farge(Gull) : Svak); P->Tekst(Kutt(*P, Ord8(K.folket), M.Str.X - 14.0), M.Sted + FVector2D(8, M.Str.Y - 42.0), Farge(0xd8c8ff));
	}
}

void ASkog::TegnRaadet(int32 Over)
{
	const raadsside::Side& S = Raadstall(); const FRaadplass U = Raadsplass(); const FVector2D Pek = TilFlate(Mus); Paneltopp(Byboks(), TEXT("Overview"), Farge(Gull), FString(), TEXT("O"), 0.0); TegnByfaner(Over);
	const auto Felt = [&](const FBoks& K, uint32 Bunn, uint32 C) { P->Panel(K.Sted, K.Str, Farge(Bunn), 0.0); P->Flate(K.Sted + FVector2D(0, 1), FVector2D(4, K.Str.Y - 2), Farge(C)); };
	const auto Hode = [&](int32 Id, const FBoks& M) { const Folk* A = Bygd.Finn(Id); if (!A) A = Bygd.Borte(Id); if (A) Ansikt(*A, M.Sted, M.Str.X, Farge(LYST)); };
	const int32 Vist = Raadside(); Felt(U.Sak, SAKEN, LILLA); for (const auto& [Nr, K] : U.Sider) { const int32 N = Nr - RAADSIDE; FString T = N == LOVENE ? TEXT("All laws") : TEXT("All ways to rule"); if (N < LOVENE) for (const raadsside::Sak& Q : S.saker) if (Q.styreform == (N == STYRESAK)) T = Ord8(Q.kort); const bool bPaa = N == Vist; P->Panel(K.Sted, K.Str, Farge(bPaa ? Gull : Over == Nr ? LYSKNAPP : KNAPPEN), 0.0); P->Tekst(T, K.Sted + FVector2D(K.Str.X * 0.5, 4), bPaa ? Farge(Morkt) : Farge(Krem), 1.0, 0.5, !bPaa); }
	if (Vist == LOVENE) TegnLovene(U, Over); else if (Vist == FORMENE) TegnFormene(U, Over); else TegnRaadssaken(U, Over);

	// hvem som har makt
	Felt(U.Makt, FELTET, Gull); P->Tekst(TEXT("Who has power"), U.Makt.Sted + FVector2D(KANTEN, 8), Farge(Gull));
	{
		const raadsside::Leder& L = S.leder; for (int32 I = 0; I < U.Ledere.Num(); ++I) { P->Flate(U.Ledere[I].Sted - 1.0, U.Ledere[I].Str + 2.0, U.Ledere[I].Har(Pek) ? Farge(Krem) : Farge(Gull)); Hode(L.hvem[static_cast<size_t>(I)], U.Ledere[I]); }
		const bool bMange = U.Ledere.Num() > 1; const FVector2D H = U.Makt.Sted + (bMange ? FVector2D(KANTEN, 32.0 + U.Ledere[0].Str.Y) : FVector2D(U.Ledere.Num() ? KANTEN + U.Ledere[0].Str.X + 10.0 : KANTEN, 26.0)); const double Rom = U.Makt.Sted.X + U.Makt.Str.X - KANTEN - H.X; const FString N = Ord8(L.navn); const bool bStor = P->Bredde(N, 2.0) <= Rom;
		P->Tekst(N, H + FVector2D(0, bStor ? 0 : 5), Farge(Gull), bStor ? 2.0 : 1.0); if (bMange) P->Tekst(Ord8(L.tittel + ". " + L.siden), H + FVector2D(0, 20), Svak); else { P->Tekst(Kutt(*P, Ord8(L.tittel), Rom), H + FVector2D(0, 22), Farge(Krem)); P->Tekst(Kutt(*P, Ord8(L.siden), Rom), H + FVector2D(0, 35), Svak); }
		if (L.av) { const FVector2D St = H + FVector2D(0, bMange ? 34 : 50); P->Flate(St, FVector2D(Rom, 6), Farge(0x7a3a44)); P->Flate(St, FVector2D(FMath::RoundToDouble(Rom * L.stoler / L.av), 6), Farge(Gront)); const FString Til = bMange ? FString(TEXT("them")) : N, T = FString::Printf(TEXT("%d of %d adults trust %s"), L.stoler, L.av, *Til); P->Tekst(Kutt(*P, P->Bredde(T) <= Rom ? T : FString::Printf(TEXT("%d of %d trust %s"), L.stoler, L.av, *Til), Rom), St + FVector2D(0, 10), Farge(BLEK)); }
		const FString Linje = L.protest ? FString::Printf(TEXT("%d %s in the open"), L.protest, L.protest == 1 ? TEXT("person protests") : TEXT("people protest")) : Ord8(L.linje); if (!Linje.IsEmpty()) P->Tekst(Kutt(*P, Linje, U.Makt.Str.X - 2.0 * KANTEN), FVector2D(U.Makt.Sted.X + KANTEN, U.Rad - 18.0), L.protest ? Farge(0xff8a7c) : Farge(0xd8c8ff));
		if (U.Andre.Num()) { P->Tekst(TEXT("Others people listen to"), FVector2D(U.Makt.Sted.X + KANTEN, U.Rad), Svak); P->Tekst(TEXT("Respect"), FVector2D(U.Makt.Sted.X + U.Makt.Str.X - KANTEN, U.Rad), Svak, 1.0, 1.0); }
		for (int32 I = 0; I < U.Andre.Num(); ++I)
		{
			const raadsside::Paavirker& Q = S.andre[static_cast<size_t>(I)]; const FBoks& M = U.Andre[I]; if (M.Har(Pek)) P->Panel(M.Sted, M.Str, Farge(LYST), 0.0); Hode(Q.id, {M.Sted + FVector2D(4, 2), FVector2D(28, 28)}); const Folk* A = Bygd.Finn(Q.id); if (!A) A = Bygd.Borte(Q.id); const FString T = FString::FromInt(Q.tall); const double R1 = M.Str.X - 48.0 - P->Bredde(T, 2.0);
			if (A) P->Tekst(Kutt(*P, Ord8(A->navn), R1), M.Sted + FVector2D(38, 5), Farge(Krem)); P->Tekst(Kutt(*P, Ord8(Q.linje), R1), M.Sted + FVector2D(38, 18), Svak); P->Tekst(T, M.Sted + FVector2D(M.Str.X - 4.0, 8), Farge(Krem), 2.0, 1.0);
		}
		P->Panel(U.Bytte.Sted, U.Bytte.Str, Farge(U.Bytte.Har(Pek) ? LYSKNAPP : KNAPPEN), 1.5); P->Tekst(Kutt(*P, TEXT("Suggest another way to rule"), U.Bytte.Str.X - 8.0), U.Bytte.Sted + FVector2D(U.Bytte.Str.X * 0.5, 5), Farge(Krem), 1.0, 0.5);
	}

	// hva de voksne mener. Alle prikkene til den man peker på, lyser
	if (U.Syn.Str.X > 0.0)
	{
		Felt(U.Syn, FELTET, 0x4a5c92); P->Tekst(TEXT("What adults think"), U.Syn.Sted + FVector2D(KANTEN, 8), Farge(Gull)); const int32 Pekt = U.Syn.Har(Pek) && Over >= BYPERSON ? Over - BYPERSON : -1; bool bNoen = false;
		for (int32 A = 0; A < holdning::SLAG; ++A)
		{
			const raadsside::Akse& Q = S.akser[A]; const FVector2D H = U.Syn.Sted + FVector2D(KANTEN, 26.0 + A * SYNH); const double L = U.Syn.Str.X - 2.0 * KANTEN; P->Tekst(Ord8(Q.venstre), H, Farge(PRIKK[1])); P->Tekst(Ord8(Q.hoyre), H + FVector2D(L, 0), Farge(PRIKK[4]), 1.0, 1.0);
			for (int32 F = 0; F < raadsside::FELT; ++F) { const FBoks R1 = Synsrute(A, F); P->Flate(R1.Sted, R1.Str, Farge(KORT)); const auto& M = Q.felt[F]; for (int32 I = 0; I < static_cast<int32>(M.size()); ++I) { const FBoks K = Synsprikk(R1, I, static_cast<int32>(M.size())); const bool bO = M[static_cast<size_t>(I)] == Pekt; bNoen = true; if (bO) Prikken(*P, K.Sted - 1.0, K.Str.X + 2.0, Farge(Krem)); Prikken(*P, K.Sted, K.Str.X, bO ? Farge(Gull) : Farge(PRIKK[F])); } }
			P->Tekst(Kutt(*P, Ord8(Q.hvorfor), L), H + FVector2D(0, 39), Svak);
		}
		{ const Folk* A = Pekt >= 0 ? Bygd.Finn(Pekt) : nullptr; if (!A && Pekt >= 0) A = Bygd.Borte(Pekt); P->Tekst(Kutt(*P, A ? Ord8(A->navn) : FString(bNoen ? TEXT("One dot is one adult. Point to see who.") : TEXT("We will know more tomorrow morning")), U.Syn.Str.X - 2.0 * KANTEN), U.Syn.Sted + FVector2D(KANTEN, U.Syn.Str.Y - 17.0), A ? Farge(Krem) : Farge(0x6a78a4)); }
	}

	// innflytelsen, og det spilleren kan gjøre. Bare tegnene om andre byer har en pris i reglene
	{
		const int32 Po = Bygd.aand.konto.poeng, Tak = innflytelse::TAK, Antall = 10; Felt(U.Hjelp, FELTET, LILLA); const FVector2D H = U.Hjelp.Sted + FVector2D(KANTEN, 0); const double L = U.Hjelp.Str.X - 2.0 * KANTEN; P->Tekst(TEXT("Your influence"), H + FVector2D(0, 8), Farge(Gull)); P->Tekst(FString::Printf(TEXT("%d of %d"), Po, Tak), H + FVector2D(L, 8), Farge(0xd8c8ff), 1.0, 1.0);
		for (int32 I = 0; I < Antall; ++I) Krystall(*P, H + FVector2D(5.0 + I * 15.0, 32), Farge(Po * Antall >= (I + 1) * Tak ? LILLA : 0x3a4a78)); const raadsside::Vekst V = raadsside::Innflytelsen(Bygd); const bool bStans = V.dode || V.sultne;
		P->Tekst(Kutt(*P, Po >= Tak ? FString(TEXT("You can't have more")) : V.inn ? FString::Printf(TEXT("About +%d tomorrow"), V.inn) : FString(bStans ? TEXT("Nothing more tomorrow") : TEXT("Little or nothing tomorrow")), L), H + FVector2D(0, 47), Farge(V.inn ? 0x8ff0b4 : BLEK));
		P->Tekst(Kutt(*P, V.dode ? FString(TEXT("Someone died today")) : V.sultne ? FString::Printf(TEXT("%d went hungry today"), V.sultne) : FString::Printf(TEXT("%d of %d adults are happy"), V.fornoyde, V.voksne), L), H + FVector2D(0, 60), bStans ? Farge(0xff8a7c) : Svak); P->Tekst(TEXT("What you can do"), H + FVector2D(0, 85), Farge(BLEK));
		for (int32 I = 0; I < U.Gjor.Num(); ++I) { const FHjelp& Q = GJOREMAAL[UE_ARRAY_COUNT(GJOREMAAL) - U.Gjor.Num() + I]; const FBoks& M = U.Gjor[I].Boks; const bool bKan = U.Gjor[I].Nr >= 0, bO = bKan && M.Har(Pek); P->Panel(M.Sted, M.Str, Farge(!bKan ? KORT : bO ? LYSKNAPP : KNAPPEN), 0.0); P->Tekst(Kutt(*P, Q.Navn, M.Str.X - 28.0), M.Sted + FVector2D(9, 5), bKan ? Farge(Krem) : Svak); P->Tekst(Kutt(*P, bKan ? Q.Mer : Q.Ellers, M.Str.X - 28.0), M.Sted + FVector2D(9, 18), Svak); if (bKan) Pil(*P, M.Sted + FVector2D(M.Str.X - 13.0, 13), bO ? FLinearColor::White : Svak); }
		P->Tekst(Kutt(*P, TEXT("The people always have the last word"), L), H + FVector2D(0, U.Hjelp.Str.Y - 17.0), Farge(0x6a78a4));
	}
}
