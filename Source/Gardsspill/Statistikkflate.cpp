// Statistikken på skjermen: levende grafer, tabeller over folk og bygninger, og rekorder. Tallene kommer fra Kjerne/Statistikk.
// En ny rekke dukker opp av seg selv i ruten sin. En ny side er én linje i Sider.
#include "Tegnehjelp.h"

using namespace gard;
using namespace gard::stat;
using namespace tegning;

namespace
{
constexpr double SMALT = 14.0; // i et smalt vindu går statistikken litt ned, så én beskjed får plass mellom dagen og den
constexpr double BREDDE = 880.0, HOYDE = 408.0, FANEH = 20.0, INNTOPP = 58.0, RADH = 17.0, TABELLH = 24.0, NAVNEB = 150.0, AKSE = 30.0, STOLPE = 96.0, DELT = 8.0; /* så lang er hver bit når flere linjer deler plass */ // stolpen i hver rad under grafen
enum { GRAFER, FOLKENE, BYGNINGENE, REKORDENE, MINNENE, PROGNOSEN, FLASKEHALSEN, AARENE, DODEN, BYENE, NETTET }; // som ETallslag
const TCHAR* const Faner[] = {TEXT("Goods"), TEXT("People"), TEXT("Work"), TEXT("Town"), TEXT("Records")}; // høyst fem, se Stilguide.md
// Sidene i hver fane, i den rekkefølgen de står. En side med grafer vises når noe på den har skjedd, og navnene når det er mer enn én
struct FSide { int32 Fane; const TCHAR* Navn; int32 Slag; Kort A = Kort::Skjult, B = Kort::Skjult; int32 Nr = 0; /* plassen i fanen, også når andre er skjult */ };
const FSide Sider[] =
{
	{0, TEXT("In town"), GRAFER, Kort::Laget, Kort::Brukt}, {0, TEXT("Storage"), GRAFER, Kort::Lager, Kort::Rekker}, {0, TEXT("Trade"), GRAFER, Kort::Kjopt, Kort::Solgt}, {0, TEXT("Losses"), GRAFER, Kort::Tapt}, {0, TEXT("Forecast"), PROGNOSEN},
	{1, TEXT("Who lives here"), GRAFER, Kort::Folket, Kort::Kommer}, {1, TEXT("Needs"), GRAFER, Kort::Velferd, Kort::Noed}, {1, TEXT("Daily life"), GRAFER, Kort::Hverdag, Kort::Uhell}, {1, TEXT("Friends"), GRAFER, Kort::Forhold, Kort::Vennskap}, {1, TEXT("Deaths"), DODEN}, {1, TEXT("Everyone"), FOLKENE}, {1, TEXT("Remembered"), MINNENE}, {1, TEXT("Crime"), GRAFER, Kort::Strid}, {1, TEXT("Relationships"), NETTET}, {1, TEXT("Health"), GRAFER, Kort::Syke, Kort::Helse}, {1, TEXT("School"), GRAFER, Kort::Skolen, Kort::Skolegang},
	{2, TEXT("Jobs"), GRAFER, Kort::Jobber, Kort::Tiden}, {2, TEXT("Work done"), GRAFER, Kort::Utfoert}, {2, TEXT("Workplaces"), GRAFER, Kort::Hyttene, Kort::Hyttelager}, {2, TEXT("Bottlenecks"), FLASKEHALSEN}, {2, TEXT("Smithy"), GRAFER, Kort::Smidd, Kort::Redskap},
	{3, TEXT("Overview"), GRAFER, Kort::Bygg, Kort::Land}, {3, TEXT("Weather"), GRAFER, Kort::Vaeret}, {3, TEXT("Trade and raids"), GRAFER, Kort::Handel, Kort::Krig}, {3, TEXT("Every building"), BYGNINGENE}, {3, TEXT("Compare years"), AARENE}, {3, TEXT("Other towns"), BYENE}, {3, TEXT("Wolves"), GRAFER, Kort::Ulver}, {4, TEXT("Records"), REKORDENE},
};
constexpr int32 FANER = UE_ARRAY_COUNT(Faner);
const TCHAR* const Navnet = TEXT("Statistics");
const TCHAR* const Titler[] = {TEXT(""), TEXT("Made, per day"), TEXT("Used, per day"), TEXT("In storage"), TEXT("How long it will last"), TEXT("Who lives here"), TEXT("Comings and goings"), TEXT("Needs and mood, average %"), TEXT("People in need"), TEXT("People in each job"), TEXT("How adults spend the day, %"), TEXT("What the town has"), TEXT("Work done, per day"), TEXT("Daily life, per day"), TEXT("When things go wrong"), TEXT("The land, per day"), TEXT("Mines and huts, per day"), TEXT("In the workplaces now"), TEXT("Friends and rivals now"), TEXT("Deaths, by cause"), TEXT("New friends and rivals"), TEXT("Crimes"), TEXT("Bought, per day"), TEXT("Sold, per day"), TEXT("Lost to raids, fires and wolves"), TEXT("Raids on the town"), TEXT("The weather, %"), TEXT("Trade and travel"), TEXT("Sick and wounded now"), TEXT("Illness and wounds"), TEXT("Wolves"), TEXT("From the smithy"), TEXT("Tools and weapons now"), TEXT("Children and school"), TEXT("Schooling")};
static_assert(UE_ARRAY_COUNT(Titler) == static_cast<int32>(Kort::Antall));
const TCHAR* const Romnavn[] = {TEXT("Day"), TEXT("Season"), TEXT("Year"), TEXT("10 years"), TEXT("All")};
const FLinearColor Svak = Farge(0x8f9cc4);
// Åtte farger som kan skilles fra hverandre på den mørke bunnen, også av fargeblinde. Rekkefølgen er en del av det, så ikke bytt om
constexpr uint32 Farger[] = {0x338ced, 0xe76624, 0x00a888, 0xd28e05, 0xe24d8b, 0x0aac23, 0x9887ef, 0xeb6263};

FString Ord(const std::string& S) { return UTF8_TO_TCHAR(S.c_str()); }
const Rekke& Rk(int32 I) { return Rekker()[static_cast<size_t>(I)]; }
bool ErJobb(int32 I) { return I >= R_JOBB && I < R_JOBB + JOBBER; }
bool ErVare(int32 I) { return I < R_JOBB; }
bool Vistvare(int32 V, const Bygd& By) { return V <= BAER || By.laget[V] > 0 || By.Antall(static_cast<Vare>(V)) > 0; } // de fem første er der fra begynnelsen. De andre vises når bygda har hatt dem
// Samme farge for samme vare eller jobb overalt. Ellers følger fargen plassen i ruten, så den ikke endres når noe slås av
uint32 Rekkefarge(int32 I)
{
	int32 N = 0; if (ErVare(I)) N = I % VARER; else if (I == R_JOBB || I == R_TID + static_cast<int32>(LEDIG)) return 0x8f9cc4; else if (I == R_HJELPERE) return 0x6fd3e8; else if (ErJobb(I)) N = I - R_JOBB - 1; else for (int32 K = 0; K < I; ++K) N += Rk(K).kort == Rk(I).kort;
	return N < static_cast<int32>(UE_ARRAY_COUNT(Farger)) ? Farger[N] : 0xc3cbe6;
}
FString Rekkenavn(int32 I) { if (I == R_JOBB) return TEXT("Free"); if (ErJobb(I)) if (const FYrke* Y = Yrke(static_cast<Jobb>(I - R_JOBB))) return Y->Navn; return Ord(Rk(I).navn); }
FString Tekst(double V, bool bDesimal = false)
{
	const double A = FMath::Abs(V); if (A >= 1e6) return FString::Printf(TEXT("%.1fM"), V / 1e6); if (A >= 1e4) return FString::Printf(TEXT("%.1fk"), V / 1e3);
	return bDesimal && A < 100.0 ? FString::Printf(TEXT("%.1f"), V) : FString::Printf(TEXT("%.0f"), V);
}
FString Siden(double Dogn)
{
	if (Dogn < 0.01) return TEXT("Now"); if (Dogn < 1.0) { const int32 T = FMath::Max(1, FMath::RoundToInt(Dogn * 24.0)); return FString::Printf(TEXT("%d %s ago"), T, T == 1 ? TEXT("hour") : TEXT("hours")); }
	const double Aar = Dogn / (4 * AARSDAGER); if (Aar >= 2.0) return FString::Printf(TEXT("%.0f years ago"), Aar);
	const int32 D = FMath::RoundToInt(Dogn); return FString::Printf(TEXT("%d %s ago"), D, D == 1 ? TEXT("day") : TEXT("days"));
}
FString Varighet(double Tikk) { const double D = Tikk / DOGN; if (D >= 0.95) return FString::Printf(TEXT("%.1f days"), D); const int32 T = FMath::RoundToInt(D * 24.0); return FString::Printf(TEXT("%d %s"), T, T == 1 ? TEXT("hour") : TEXT("hours")); }
// Det dagboken til hver person kan vise, én knapp for hver
const struct { int32 Tall; const TCHAR* Navn; const TCHAR* Tittel; bool bProsent; } Dagvalg[] = {{D_ARBEID, TEXT("Work"), TEXT("Part of the day spent working"), true}, {D_SKRITT, TEXT("Steps"), TEXT("Steps walked"), false}, {D_LAGET, TEXT("Made"), TEXT("Goods made"), false}, {D_LEVERT, TEXT("Carried"), TEXT("Goods carried home"), false}, {D_MAALTID, TEXT("Meals"), TEXT("Meals eaten"), false}, {D_PRAT, TEXT("Chats"), TEXT("Chats with others"), false}, {D_METT, TEXT("Fullness"), TEXT("How full, on average"), true}, {D_FRI, TEXT("Free"), TEXT("Part of the day with free time"), true}};
bool Finnes(Kort K, const Statistikk& T) { if (K != Kort::Skjult) for (int32 I = 0; I < REKKER; ++I) if (Rk(I).kort == K && T.Hendt(I)) return true; return false; }
TArray<FSide> Sidene(int32 Fane, const Statistikk& T, bool bFjoraar)
{
	TArray<FSide> Ut; int32 Nr = 0; for (FSide Q : Sider) if (Q.Fane == Fane) { Q.Nr = Nr++; if (Q.Slag == GRAFER) { const bool bA = Finnes(Q.A, T), bB = Finnes(Q.B, T); if (!bA && !bB) continue; if (!bA) Q.A = Q.B; if (!bA || !bB) Q.B = Kort::Skjult; } else if (Q.Slag == AARENE && !bFjoraar) continue; else if (Q.Slag == NETTET && !Finnes(Kort::Forhold, T)) continue; else if (Q.Slag == BYENE && T.bybok.Alle().empty()) continue; else if (Q.Slag == DODEN && std::none_of(T.bok.Alle().begin(), T.bok.Alle().end(), [](const auto& A) { return A.second.skjebne == slekt::Skjebne::Dod; })) continue; else if (Q.Slag == MINNENE && std::none_of(T.bok.Alle().begin(), T.bok.Alle().end(), [](const auto& A) { return A.second.skjebne != slekt::Skjebne::Her; })) continue; Ut.Add(Q); } return Ut;
}
FSide Aapen(int32 Fane, int32 Nr, const Statistikk& T, bool bFjoraar) { const TArray<FSide> Alle = Sidene(Fane, T, bFjoraar); for (const FSide& Q : Alle) if (Q.Nr == Nr) return Q; return Alle.Num() ? Alle[0] : FSide{Fane, TEXT(""), GRAFER}; } // den åpne siden, eller den første
double Pent(double V) // det første runde tallet som er stort nok til toppen av en akse
{
	if (V <= 4.0) return 4.0; const double T = FMath::Pow(10.0, FMath::FloorToDouble(FMath::LogX(10.0, V))); for (const double K : {1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 8.0, 10.0}) if ((T > 5.0 || (K != 3.0 && K != 5.0)) /* halvparten står også på aksen */ && K * T >= V - 1e-9) return K * T; return V;
}
}

// ------------------------------------------------ hvor alt står
ASkog::FBoks ASkog::Tallboks() const { if (Livssiden()) return {FVector2D::ZeroVector, Vindu / Flateskala()}; const double B = Flatebredde(), L = FMath::Min(BREDDE, B - 2 * MARG); return {FVector2D(FMath::RoundToDouble((B - L) * 0.5), MARG + TOPP + 32.0 + (L < BREDDE ? SMALT : 0.0)), FVector2D(L, HOYDE - (L < BREDDE ? SMALT : 0.0))} /* under varene og målet, og over folkene nederst */; }
bool ASkog::Vises(int32 I) const { return Rk(I).av == Snudd.Contains(I); }

namespace { double Tallbredde(double Bredde) { return Bredde < BREDDE ? 228.0 : 300.0; } } // listen med alle tallene på siden til en person
TArray<ASkog::FTallsted> ASkog::Tallknapper() const
{
	TArray<FTallsted> Ut; if (Livssiden()) { Livsknapper(Ut); return Ut; } const FBoks M = Tallboks(); double X = 24.0 + P->Bredde(Navnet);
	for (int32 I = 0; I < FANER; ++I) { const double B = P->Bredde(Faner[I]) + 20.0; Ut.Add({FANEN + I, {M.Sted + FVector2D(X, 8.0), FVector2D(B, FANEH)}}); X += B + 4.0; }
	Ut.Add({LUKK, {M.Sted + FVector2D(M.Str.X - 28.0, 8.0), FVector2D(FANEH, FANEH)}});
	const bool bGrafer = Aapen(Tallfane, Tallside, Tall, Harfjoraar()).Slag == GRAFER; if (bGrafer) for (int32 I = 0; I < TIDSROM; ++I) Ut.Add({ROMMET + I, {M.Sted + (M.Str.X < BREDDE ? FVector2D(M.Str.X - 56.0 - (TIDSROM - I) * 54.0, 9.0) : FVector2D(M.Str.X - 8.0 - (TIDSROM - I) * 56.0, 34.0)), FVector2D(M.Str.X < BREDDE ? 51.0 : 53.0, 18.0)}}); // i et smalt vindu står de ved fanene, så sidene får hele linjen under
	if (const TArray<FSide> Alle = Sidene(Tallfane, Tall, Harfjoraar()); Alle.Num() > 1 && !Bladet())
	{
		double Sum = 0.0; for (const FSide& Q : Alle) Sum += P->Bredde(Q.Navn); const double Luft = FMath::Min(18.0, (M.Str.X - 16.0 - (M.Str.X < BREDDE ? 0.0 : static_cast<double>(TIDSROM) * 56.0) - Sum) / Alle.Num()); /* smalere på en smal skjerm */ X = 8.0;
		for (const FSide& Q : Alle) { const double B = P->Bredde(Q.Navn) + Luft; Ut.Add({SIDEN + Q.Nr, {M.Sted + FVector2D(X, 34.0), FVector2D(B, 18.0)}}); X += B; }
	}
	Analyseknapper(Ut); if (Tallslag() == NETTET) Nettknapper(Ut);
	if (Bladet())
	{
		const double H = M.Sted.X + M.Str.X - 14.0, Y = M.Sted.Y + 43.0; const bool bHer = Personen() != nullptr; if (bHer) Ut.Add({VISDEM, {FVector2D(H - 90.0, Y), FVector2D(90.0, 20.0)}}); Ut.Add({TILBAKE, {FVector2D(H - 174.0, Y), FVector2D(80.0, 20.0)}}); if (bHer) Ut.Add({NESTE, {FVector2D(H - 198.0, Y), FVector2D(20.0, 20.0)}}); if (bHer) Ut.Add({FORRIGE, {FVector2D(H - 222.0, Y), FVector2D(20.0, 20.0)}});
		if (bHer) { Ut.Add({LIVET, {FVector2D(H - 348.0, Y + 1.0), FVector2D(42.0, 18.0)}}); Ut.Add({PERSONTALL, {FVector2D(H - 300.0, Y + 1.0), FVector2D(66.0, 18.0)}}); }
		const double Bred = FMath::Min(67.0, (M.Str.X - 32.0 - Tallbredde(M.Str.X)) / UE_ARRAY_COUNT(Dagvalg)); for (int32 I = 0; I < UE_ARRAY_COUNT(Dagvalg); ++I) Ut.Add({DAGTALLET + I, {M.Sted + FVector2D(14.0 + I * Bred, 86.0), FVector2D(Bred - 3.0, 18.0)}});
	}
	return Ut;
}

// Rutene med graf og rader. Grafen får plassen som er til overs når alle radene har fått sin
TArray<ASkog::FTallrute> ASkog::Tallruter() const
{
	TArray<FTallrute> Ut; const FSide F = Aapen(Tallfane, Tallside, Tall, Harfjoraar()); if (F.Slag != GRAFER || F.A == Kort::Skjult) return Ut;
	const FBoks M = Tallboks(); const bool bTo = F.B != Kort::Skjult; const double L = bTo ? (M.Str.X - 24.0) * 0.5 : M.Str.X - 16.0;
	for (int32 K = 0; K < (bTo ? 2 : 1); ++K)
	{
		FTallrute T; T.Kort = K ? F.B : F.A; T.Boks = {M.Sted + FVector2D(8.0 + K * (L + 8.0), INNTOPP), FVector2D(L, M.Str.Y - INNTOPP - 8.0)};
		// varer og jobber deles i de samme gruppene som i resten av spillet. En jobb ingen har hatt i tidsrommet, og en vare bygda aldri har hatt, tar ikke plass
		const auto Ubrukt = [this](int32 I) { if (ErVare(I)) return !Vistvare(I % VARER, Bygd); if (!ErJobb(I) || I == R_JOBB) return false; const std::vector<double> V = Tall.Kurve(I, Tallrom); return std::none_of(V.begin(), V.end(), [](double Q) { return Q > 0.0; }); };
		struct FLinje { int32 Gruppe, Rekke; }; TArray<FLinje> Liste; for (int32 I = 0; I < REKKER; ++I) if (Rk(I).kort == T.Kort && Tall.Hendt(I) && !Ubrukt(I)) { int32 G = I == R_HJELPERE ? static_cast<int32>(UE_ARRAY_COUNT(Grupper)) : -1; if (ErVare(I)) G = Mat(I % VARER) ? MATEN : MATERIALER; else if (ErJobb(I)) { const FYrke* Y = Yrke(static_cast<Jobb>(I - R_JOBB)); G = Y ? Y->Gruppe : static_cast<int32>(UE_ARRAY_COUNT(Grupper)); } Liste.Add(FLinje{G, I}); }
		Liste.StableSort([](const FLinje& A, const FLinje& B) { return A.Gruppe < B.Gruppe; });
		int32 Linjer = Liste.Num(), For = -1; for (const auto& [G, I] : Liste) { Linjer += G >= 0 && G != For; For = G; }
		// blir det for mange linjer, slås gruppenavnene av før grafen blir for lav
		const double Plass = T.Boks.Str.Y - 40.0; const bool bGrupper = Linjer * RADH <= Plass - 110.0; const int32 Kol = Liste.Num() * RADH > Plass - 110.0 ? 2 : 1; const int32 Hoyde = bGrupper ? Linjer : (Liste.Num() + Kol - 1) / Kol;
		const double Gh = FMath::Max(90.0, Plass - Hoyde * RADH); T.Graf = {T.Boks.Sted + FVector2D(AKSE + 6.0, 24.0), FVector2D(L - AKSE - 16.0, Gh - 8.0)};
		const double Y0 = T.Boks.Sted.Y + 24.0 + Gh + 10.0; int32 N = 0; For = -1;
		for (const auto& [G, I] : Liste)
		{
			if (bGrupper && G >= 0 && G != For) { T.Titler.Add({G, {FVector2D(T.Boks.Sted.X + 8.0, Y0 + N * RADH), FVector2D(100.0, RADH)}}); ++N; } For = G;
			const double Kb = (L - 12.0) / Kol; T.Rader.Add({I, {FVector2D(T.Boks.Sted.X + 6.0 + (Kol > 1 ? N / Hoyde * Kb : 0.0), Y0 + (Kol > 1 ? N % Hoyde : N) * RADH), FVector2D(Kb - (Kol > 1 ? 4.0 : 0.0), RADH - 1.0)}}); ++N;
		}
		Ut.Add(MoveTemp(T));
	}
	return Ut;
}

// ------------------------------------------------ tabellene
namespace
{
struct FKolonne { const TCHAR* Navn; int32 Vare = -1; bool bProsent = false; };
TArray<FKolonne> Kolonner(bool bFolk, const Bygd& By)
{
	TArray<FKolonne> K; if (!bFolk) { for (const TCHAR* N : {TEXT("Brought in"), TEXT("Taken out"), TEXT("Stored now"), TEXT("Nights slept"), TEXT("Harvested")}) K.Add({N}); K.Add({TEXT("Full"), -1, true}); return K; }
	K.Add({TEXT("Steps")}); for (int32 V = 0; V < VARER; ++V) if (Vistvare(V, By)) K.Add({nullptr, V}); for (const TCHAR* N : {TEXT("Carried"), TEXT("Trees"), TEXT("Meals"), TEXT("Chats"), TEXT("Cold")}) K.Add({N}); for (const TCHAR* N : {TEXT("Working"), TEXT("Walking"), TEXT("Free time")}) K.Add({N, -1, true}); return K;
}
// kantene mellom kolonnene. Varene har bare et bilde, så de er smalere, og et langt navn får mer plass
TArray<double> Kanter(double Bredde, bool bFolk, const Bygd& By)
{
	const TArray<FKolonne> K = Kolonner(bFolk, By); const bool bSmal = Bredde < BREDDE; const auto Vekt = [bSmal](const FKolonne& Q) { if (bSmal && Q.Navn) return FMath::Max(0.9, FCString::Strlen(Q.Navn) * 0.165); if (bSmal) return 0.75; return Q.Vare >= 0 ? 0.85 : FCString::Strlen(Q.Navn) > 8 ? 1.35 : 1.0; }; double Sum = 0.0; for (const FKolonne& Q : K) Sum += Vekt(Q);
	TArray<double> Ut; const double Fra = bSmal ? 96.0 : NAVNEB; double X = Fra; Ut.Add(X); for (const FKolonne& Q : K) { X += (Bredde - 24.0 - Fra) * Vekt(Q) / Sum; Ut.Add(X); } return Ut;
}
}

TArray<ASkog::FTallrad> ASkog::Tallrader() const
{
	TArray<FTallrad> Ut; const int32 Slag1 = Aapen(Tallfane, Tallside, Tall, Harfjoraar()).Slag;
	if (Slag1 == FOLKENE) for (const Folk& F : Bygd.folk)
	{
		const auto I = Tall.folk.find(F.id); if (I == Tall.folk.end()) continue;
		const Ferd& A = I->second; FTallrad Rd; Rd.Navn = Ord(A.navn); Rd.Folk = F.id; Rd.Tall.Add(static_cast<double>(A.skritt)); for (int32 V = 0; V < VARER; ++V) if (Vistvare(V, Bygd)) Rd.Tall.Add(static_cast<double>(A.laget[V])); for (const long long N : {A.levert, A.felt, A.maaltid, A.prat, A.kalde}) Rd.Tall.Add(static_cast<double>(N));
		const double Vaaken = FMath::Max(1.0, static_cast<double>(A.Tid() - A.sover)); for (const long long N : {A.arbeid, A.gaar, A.fri}) Rd.Tall.Add(100.0 * N / Vaaken); Ut.Add(Rd);
	}
	else if (Slag1 == MINNENE) { for (const int Id : Tall.bok.Borte()) { FTallrad Rd; Rd.Navn = Ord(Tall.bok.Finn(Id)->navn); Rd.Folk = Id; Ut.Add(Rd); } return Ut; }
	else if (Slag1 == BYGNINGENE)
	{
		const auto Steder = [this](int32 Id) { const auto I = Tall.steder.find(Id); return I == Tall.steder.end() ? Sted() : I->second; };
		int32 N = 0; for (const int Id : Bygd.Alle(Slag::Lager)) { const Ting& T = Bygd.ting.at(Id); const Sted S = Steder(Id); FTallrad Rd; Rd.Navn = FString::Printf(TEXT("%s %d"), UTF8_TO_TCHAR(Bygd.Navnet(T)), ++N); Rd.Ikon = TEXT("lager"); int32 Fullest = 0; for (const int V : T.varer) Fullest = FMath::Max(Fullest, V); Rd.Tall = {static_cast<double>(S.inn), static_cast<double>(S.ut), static_cast<double>(T.sum()), -1.0, -1.0, 100.0 * Fullest / Bygd.Rommer(T)}; Ut.Add(Rd); }
		N = 0; for (const int Id : Bygd.Alle(Slag::Hus)) { FTallrad Rd; Rd.Navn = FString::Printf(TEXT("House %d"), ++N); Rd.Ikon = TEXT("hus"); int32 Bor = 0; for (const Folk& F : Bygd.folk) Bor += Bygd.Hjem(F) == Id || (F.plan.gjor == Gjor::Sov && F.plan.maal == Id && Bygd.Hjem(F) < 0); Rd.Tall = {-1.0, -1.0, -1.0, static_cast<double>(Steder(Id).netter), -1.0, FMath::Min(100.0, 100.0 * Bor / husbygg::Senger(Bygd.Huset(Id)))}; Ut.Add(Rd); }
		for (const Slag V : {Slag::Sankerhytte, Slag::Skogvokterhytte}) { const Arbeidsplass& Pl = *Bygd::Plassen(V); N = 0; for (const int Id : Bygd.Alle(V)) { const Ting& T = Bygd.ting.at(Id); const Sted S = Steder(Id); FTallrad Rd; Rd.Navn = FString::Printf(TEXT("%s %d"), UTF8_TO_TCHAR(Pl.navn), ++N); Rd.Ikon = V == Slag::Sankerhytte ? TEXT("sankerhytte") : TEXT("skogvokterhytte"); Rd.Tall = {static_cast<double>(S.inn), static_cast<double>(S.ut), static_cast<double>(T.sum()), -1.0, -1.0, 100.0 * T.sum() / Bygd.Rommer(T)}; Ut.Add(Rd); } }
		for (const int Id : Bygd.Alle(Slag::Baal)) { FTallrad Rd; Rd.Navn = TEXT("Campfire"); Rd.Tall = {-1.0, -1.0, -1.0, static_cast<double>(Steder(Id).netter), -1.0, -1.0}; Ut.Add(Rd); }
		if (const int32 J = static_cast<int32>(Bygd.Alle(Slag::Aaker).size())) { FTallrad Rd; Rd.Navn = FString::Printf(TEXT("Fields (%d plots)"), J); Rd.Ikon = TEXT("v_kal"); double H = 0.0; int32 Saadd = 0; for (const int Id : Bygd.Alle(Slag::Aaker)) { H += static_cast<double>(Steder(Id).hostet); Saadd += Bygd.ting.at(Id).saadd; } Rd.Tall = {-1.0, -1.0, -1.0, -1.0, H, 100.0 * Saadd / J}; Ut.Add(Rd); }
	}
	if (Ut.Num() && Tallsorter > 0 && Tallsorter <= Ut[0].Tall.Num()) Ut.StableSort([this](const FTallrad& A, const FTallrad& B) { return A.Tall[Tallsorter - 1] > B.Tall[Tallsorter - 1]; });
	return Ut;
}
double ASkog::Tallmaks() const { return FMath::Max(0.0, Tallrader().Num() * TABELLH - (Tallboks().Str.Y - INNTOPP - 26.0 - 8.0)); }

namespace
{
// bildet foran rekordene som ikke er en vare, i samme rekkefølge som REK_FOLK og videre
const TCHAR* const Rekordbilder[] = {TEXT("hus"), TEXT("v_kal"), TEXT("i_0"), TEXT("r_stav"), TEXT("r_stav"), TEXT("r_kurv"), TEXT("r_hammer"), TEXT("behov_mat"), TEXT("behov_prat"), TEXT("r_oks"), TEXT("r_fakkel_1"), TEXT("r_plante"), TEXT("r_kikkert"), TEXT("r_kikkert"), TEXT("venn"), TEXT("behov_moro")}; static_assert(UE_ARRAY_COUNT(Rekordbilder) == REKORDER - REK_FOLK);
constexpr double REKORDHVEM = 100.0; // plassen til høyre for hvem eller når
TArray<int32> Rekordene(const Bygd& By) { TArray<int32> Ut; for (int32 I = 0; I < REKORDER; ++I) if (I >= REK_FOLK || Vistvare(I % VARER, By)) Ut.Add(I); return Ut; } // de som vises
template <class B> B Rekordboks(const B& M, int32 I, int32 Antall) { const int32 Rader = (Antall + 1) / 2; const double L = (M.Str.X - 24.0) * 0.5, Rh = FMath::Min(38.0, (M.Str.Y - 44.0) / Rader); return {M.Sted + FVector2D(8.0 + I / Rader * (L + 8.0), 36.0 + I % Rader * Rh), FVector2D(L, Rh - 3)}; }
}

// ------------------------------------------------ musa
int32 ASkog::TallUnder(FVector2D Skjerm) const
{
	if (Apent != EPanel::Tall || bMeny) return -1;
	const FVector2D F = TilFlate(Skjerm); const FBoks M = Tallboks(); if (!M.Har(F)) return -1;
	for (const auto& [Nr, K] : Tallknapper()) if (K.Har(F)) return Nr;
	for (const FTallrute& T : Tallruter()) for (const auto& [I, K] : T.Rader) if (K.Har(F)) return REKKEN + I;
	const int32 S = Aapen(Tallfane, Tallside, Tall, Harfjoraar()).Slag; if (S == REKORDENE) { const TArray<int32> L = Rekordene(Bygd); for (int32 N = 0; N < L.Num(); ++N) if (Tall.rekorder[L[N]].hvem && Rekordboks(M, N, L.Num()).Har(F)) return PERSONEN + Tall.rekorder[L[N]].hvem; } // den som satte rekorden
	if ((S != FOLKENE && S != BYGNINGENE && S != MINNENE) || Bladet()) return -1;
	const FVector2D D = F - M.Sted - FVector2D(8.0, INNTOPP);
	if (S != MINNENE && D.Y >= 0.0 && D.Y < 22.0 && D.X >= 0.0) { const TArray<double> Ka = Kanter(M.Str.X, S == FOLKENE, Bygd); int32 I = 0; while (I < Ka.Num() - 1 && D.X >= Ka[I]) ++I; return KOLONNEN + I; }
	if (S != BYGNINGENE && D.Y >= 26.0 && F.Y < M.Sted.Y + M.Str.Y - 8.0) { const TArray<FTallrad> Rader = Tallrader(); const int32 I = FMath::FloorToInt((D.Y - 26.0) / TABELLH) + FMath::RoundToInt(FMath::Clamp(Rull, 0.0, Tallmaks()) / TABELLH); if (Rader.IsValidIndex(I)) return PERSONEN + Rader[I].Folk; }
	return -1;
}

void ASkog::Tallknapp(int32 Nr)
{
	if (Nr == LUKK) { Apne(EPanel::Ingen); return; }
	if (Nr == VISDEM) { const int32 Hvem = Tallperson; Velg(Hvem, true); if (const FVis* V = Vis.Find(Hvem)) Kameramal = V->Sted - FVector2D(0, 20); return; } // jobbpanelet, og kameraet dit
	Lyd->Spill(ELyd::Klikk);
	if (Nr >= PERSONEN) { bHistorie = Livssiden() || Tallslag() == MINNENE || Tallslag() == REKORDENE; if (Tallslag() == REKORDENE) bPersontall = false; Visperson(Nr - PERSONEN); if (Tallslag() != MINNENE) for (int32 I = 0; I < FANER; ++I) for (const FSide& Q : Sidene(I, Tall, Harfjoraar())) if (Q.Slag == FOLKENE) { Tallfane = I; Tallside = Q.Nr; } }
	else if (Nr >= AARSLINJEN) Analyseklikk(Nr);
	else if (Nr == TILBAKE) Tallperson = 0;
	else if (Nr == LIVET || Nr == PERSONTALL) { bPersontall = Nr == PERSONTALL; Sentrer(); }
	else if (Nr >= HISTORIEN && Nr < ROMMET) Livsklikk(Nr);
	else if (Nr == FORRIGE || Nr == NESTE) { const TArray<FTallrad> Rader = Tallrader(); const int32 I = Rader.IndexOfByPredicate([this](const FTallrad& Rd) { return Rd.Folk == Tallperson; }); if (I >= 0) Visperson(Rader[(I + (Nr == NESTE ? 1 : Rader.Num() - 1)) % Rader.Num()].Folk); } // i den rekkefølgen tabellen er sortert
	else if (Nr >= REKKEN) { if (Snudd.Contains(Nr - REKKEN)) Snudd.Remove(Nr - REKKEN); else Snudd.Add(Nr - REKKEN); }
	else if (Nr >= SIDEN) { Tallside = Nr - SIDEN; Rull = 0.0; Tallsorter = 0; }
	else if (Nr >= DAGTALLET) Tallvalg = FMath::Clamp(Nr - DAGTALLET, 0, static_cast<int32>(UE_ARRAY_COUNT(Dagvalg)) - 1);
	else if (Nr >= KOLONNEN) { Tallsorter = Nr - KOLONNEN; Rull = 0.0; }
	else if (Nr >= ROMMET) Tallrom = FMath::Clamp(Nr - ROMMET, 0, TIDSROM - 1);
	else { Tallfane = FMath::Clamp(Nr, 0, FANER - 1); Rull = 0.0; Tallside = Tallsorter = Tallperson = 0; }
}

void ASkog::Apnetall(int32 Slag)
{
	Apne(EPanel::Tall); Tallsorter = Tallperson = 0; for (int32 I = 0; I < FANER; ++I) for (const FSide& Q : Sidene(I, Tall, Harfjoraar())) if (Q.Slag == Slag) { Tallfane = I; Tallside = Q.Nr; return; }
}

// hjulet over statistikken: lengre eller kortere tidsrom på grafene, og rulling i tabellene
bool ASkog::Tallhjul(int32 Vei)
{
	if (Apent != EPanel::Tall || !Tallboks().Har(TilFlate(Mus))) return false;
	if (Treet(Mus)) { Trehjul(Vei); return true; } if (Livssiden()) { if (bHistorie) Livsrull = FMath::Clamp(FMath::Min(Livsrull, Livsmaks()) + Vei * 3, 0, Livsmaks()); return true; }
	if (Bladet()) return true;
	if (Aapen(Tallfane, Tallside, Tall, Harfjoraar()).Slag == GRAFER) Tallrom = FMath::Clamp(Tallrom + Vei, 0, TIDSROM - 1); else Rull = FMath::Clamp(FMath::RoundToDouble(Rull / TABELLH) * TABELLH + Vei * TABELLH, 0.0, FMath::CeilToDouble(Tallmaks() / TABELLH) * TABELLH);
	return true;
}

// ------------------------------------------------ tegningen
void ASkog::TegnTall()
{
	const int32 Over = Dra == EDra::Ingen ? TallUnder(Mus) : -1; if (Livssiden()) { TegnLiv(Over); return; } const FSide Her = Aapen(Tallfane, Tallside, Tall, Harfjoraar()); const FBoks M = Tallboks(); P->Panel(M.Sted, M.Str, Farge(Morkt, 0.97f), 3.0); if (Bladet()) P->Panel(M.Sted + FVector2D(8, 34), FVector2D(M.Str.X - 16, 38), Farge(0x1f2a4e), 0.0);
	P->Tekst(Navnet, M.Sted + FVector2D(12, 13), Farge(Gull)); double X = 0.0; // der fanene slutter
	for (const auto& [Nr, K] : Tallknapper())
	{
		const bool bO = Over == Nr; if (Nr < ROMMET) X = K.Sted.X + K.Str.X + 14.0;
		if (Nr >= AARSLINJEN) continue; // tegnes på siden med årene
		if (Nr >= SIDEN && Nr < FORRIGE) // sidene er ord med strek under, så de ikke ligner på fanene
		{
			const bool bDenne = Nr == PERSONTALL || Nr == SIDEN + Her.Nr; const TCHAR* Ord1 = Nr == LIVET ? TEXT("Family") : Nr == PERSONTALL ? TEXT("In numbers") : TEXT(""); if (Nr < LIVET) for (const FSide& Q : Sidene(Tallfane, Tall, Harfjoraar())) if (Q.Nr == Nr - SIDEN) Ord1 = Q.Navn;
			P->Tekst(Ord1, K.Sted + FVector2D(4, 4), bDenne || bO ? FLinearColor::White : Farge(Krem)); if (bDenne || bO) P->Flate(K.Sted + FVector2D(4, 16), FVector2D(P->Bredde(Ord1), 2), Farge(bDenne ? Gull : 0x3a4f86)); continue;
		}
		if (Nr == LUKK) { Tegnkryss(K); continue; }
		const bool bPaa = Nr == FANEN + Tallfane || Nr == ROMMET + Tallrom || Nr == DAGTALLET + Tallvalg; P->Panel(K.Sted, K.Str, Farge(bPaa ? Gull : bO ? 0x3a4f86 : Panelfarge), 0.0);
		P->Tekst(Nr == TILBAKE ? TEXT("All people") : Nr == VISDEM ? TEXT("Show in town") : Nr == FORRIGE ? TEXT("<") : Nr == NESTE ? TEXT(">") : Nr >= DAGTALLET ? Dagvalg[Nr - DAGTALLET].Navn : Nr >= ROMMET ? Romnavn[Nr - ROMMET] : Faner[Nr], K.Sted + FVector2D(K.Str.X * 0.5, K.Str.Y * 0.5 - 5.0), bPaa ? Farge(Morkt) : bO ? FLinearColor::White : Farge(Krem), 1.0, 0.5, !bPaa);
	}
	const FVector2D Tast = M.Sted + FVector2D(M.Str.X - 49.0, 10.0); P->Panel(Tast, FVector2D(15, 16), Farge(Krem), 0.0); P->Tekst(TEXT("P"), Tast + FVector2D(7.5, 3), Farge(Morkt), 1.0, 0.5, false);
	if (Her.Slag == REKORDENE) { TegnRekorder(); return; } if (Bladet()) { TegnPersontopp(M.Sted + FVector2D(8, 34)); TegnPerson(Over); return; } if (Her.Slag == MINNENE) { TegnMinner(Over); return; } if (Her.Slag == PROGNOSEN) { TegnPrognose(); return; } if (Her.Slag == FLASKEHALSEN) { TegnFlaskehals(); return; } if (Her.Slag == AARENE) { TegnAarene(Over); return; } if (Her.Slag == DODEN) { TegnDoden(); return; } if (Her.Slag == NETTET) { TegnNettet(Over); return; } if (Her.Slag == BYENE) { TegnByene(Over); return; } if (Her.Slag != GRAFER) { TegnTabell(Over); return; }
	// til høyre for fanene: hva skyggene i grafene betyr, når de finnes i tidsrommet, og et råd hvis det er plass
	const bool bSmal = M.Str.X < BREDDE; if (bSmal) X = M.Sted.X + M.Str.X - 124.0; const double Y = M.Sted.Y + (bSmal ? 38.0 : 13.0); const auto Merke = [&](uint32 C, const TCHAR* T) { P->Flate(FVector2D(X, Y + 0.5), FVector2D(9, 9), Farge(C, 0.55f)); P->Tekst(T, FVector2D(X + 13, Y), Svak); X += P->Bredde(T) + 26.0; };
	if (Tallrom <= AARSTIDEN) Merke(0x7d4cc0, TEXT("Night")); if (Tallrom <= TI_AAR) for (const double V : Tall.Kurve(R_VINTER, Tallrom)) if (V > 0.5) { Merke(0x8fc4ff, TEXT("Winter")); break; }
	const TCHAR* const Raad = TEXT("Click a name to hide or show its line"); if (!bSmal && X + P->Bredde(Raad) < Tast.X - 8.0) P->Tekst(Raad, FVector2D(Tast.X - 8.0, Y), Svak, 1.0, 1.0);
	for (const FTallrute& T : Tallruter()) TegnRute(T, Over);
}

void ASkog::TegnRute(const FTallrute& T, int32 Over)
{
	const FBoks& G = T.Graf; const FVector2D F = TilFlate(Mus); P->Panel(T.Boks.Sted, T.Boks.Str, Farge(0x1f2a4e), 0.0); P->Tekst(Titler[static_cast<int32>(T.Kort)], T.Boks.Sted + FVector2D(8, 7), Farge(Gull));
	const int32 Antall = FMath::Max(1, static_cast<int32>(Tall.Kurve(R_VINTER, Tallrom).size())), Bredest = Tallrom == ALT ? FMath::Max(2, Antall) : PUNKTER + 1; // «All» fyller hele bredden, de andre fylles fra høyre
	const double Steg1 = G.Str.X / (Bredest - 1); const auto X = [&](int32 I) { return G.Sted.X + G.Str.X - (Antall - 1 - I) * Steg1; };

	// musa over en av grafene gir tallene på det stedet, i begge rutene
	int32 Pek = -1; for (const FTallrute& Q : Tallruter()) if (Over < 0 && Dra == EDra::Ingen && Q.Graf.Har(F)) { Pek = Antall - 1 - FMath::RoundToInt((Q.Graf.Sted.X + Q.Graf.Str.X - F.X) / (Q.Graf.Str.X / (Bredest - 1))); if (Pek < 0) Pek = -1; }

	TMap<int32, std::vector<double>> Kurver; double Hoyest = 0.0, Storst = 0.0; for (const auto& [I, K] : T.Rader) { const std::vector<double>& V = Kurver.Add(I, Tall.Kurve(I, Tallrom)); if (Vises(I)) for (const double A : V) Hoyest = FMath::Max(Hoyest, A); }
	const auto Verdi = [&](int32 I) { return Pek >= 0 ? Kurver[I][static_cast<size_t>(Pek)] : Tall.Verdi(I, Tallrom); }; for (const auto& [I, K] : T.Rader) if (Vises(I)) Storst = FMath::Max(Storst, Verdi(I));
	const bool bStabel = T.Kort == Kort::Tiden; /* delene av en dag, lagt oppå hverandre */ const double Topp = bStabel ? 100.0 : Pent(Hoyest); const auto Y = [&](double V) { return G.Sted.Y + G.Str.Y * (1.0 - FMath::Clamp(V / Topp, 0.0, 1.0)); };

	// natt og vinter bak, så hjelpelinjene
	const auto Skygge1 = [&](int32 R1, uint32 C, float A) { const std::vector<double> V = Tall.Kurve(R1, Tallrom); for (int32 I = 0; I < Antall;) { if (V[I] <= 0.5) { ++I; continue; } int32 J = I; while (J + 1 < Antall && V[J + 1] > 0.5) ++J; const double Fra = FMath::Max(G.Sted.X, X(I) - Steg1 * 0.5), Til = FMath::Min(G.Sted.X + G.Str.X, X(J) + Steg1 * 0.5); P->Flate(FVector2D(Fra, G.Sted.Y), FVector2D(Til - Fra, G.Str.Y), Farge(C, A)); I = J + 1; } };
	if (Tallrom <= TI_AAR) Skygge1(R_VINTER, 0x8fc4ff, 0.10f); if (Tallrom <= AARSTIDEN) Skygge1(R_NATT, 0x7d4cc0, 0.20f);
	for (int32 I = 0; I <= 2; ++I) { const double V = Topp * I / 2.0; P->Flate(FVector2D(G.Sted.X, Y(V)), FVector2D(G.Str.X, 0.7), Farge(0x4a5c90, I ? 0.45f : 0.9f)); P->Tekst(Tekst(V), FVector2D(G.Sted.X - 5.0, Y(V) - 5.0), Svak, 1.0, 1.0); }
	P->Tekst(Siden(Tallrom == ALT ? Tall.Siden(ALT, Antall) : static_cast<double>(PUNKTER) * (Tallrom == DOGNET ? 1.0 : Tallrom == AARSTIDEN ? AARSDAGER : Tallrom == AARET ? 4.0 * AARSDAGER : 40.0 * AARSDAGER) / PUNKTER), FVector2D(G.Sted.X, G.Sted.Y + G.Str.Y + 4.0), Svak); P->Tekst(TEXT("Now"), G.Sted + G.Str + FVector2D(0, 4), Svak, 1.0, 1.0);

	// linjene. Den man peker på i listen, tegnes sist og tykkere, og de andre blir svake
	const int32 Fram = Over >= REKKEN && Over < PERSONEN && Kurver.Contains(Over - REKKEN) ? Over - REKKEN : -1;
	// ligger flere linjer oppå hverandre, får de annenhver bit, så ingen av dem blir borte. Helt nederst er de null, og da er én nok
	TArray<const std::vector<double>*> Medlinjer; for (const auto& [I, K] : T.Rader) if (Vises(I)) Medlinjer.Add(&Kurver[I]);
	struct FDeling { int32 Nr = 0, Av = 1; };
	const auto Deler = [&](const std::vector<double>& V, int32 K) { const double Y0 = Y(V[K]); FDeling Ut; Ut.Av = 0; for (const std::vector<double>* Q : Medlinjer) if (FMath::Abs(Y((*Q)[K]) - Y0) < 0.05 && FMath::Abs(Y((*Q)[K + 1]) - Y0) < 0.05) { if (Q == &V) Ut.Nr = Ut.Av; ++Ut.Av; } Ut.Av = FMath::Max(1, Ut.Av); return Ut; };
	const auto Linje = [&](int32 I, double Tykk, float A)
	{
		const std::vector<double>& V = Kurver[I]; const FLinearColor C = Farge(Rekkefarge(I), A);
		for (int32 K = 0; K + 1 < static_cast<int32>(V.size());)
		{
			const double Y0 = Y(V[K]); int32 J = K + 1; if (FMath::Abs(Y(V[J]) - Y0) < 0.05) {
				while (J + 1 < static_cast<int32>(V.size()) && FMath::Abs(Y(V[J + 1]) - Y0) < 0.05) ++J;
				for (int32 Fra = K; Fra < J;)
				{
					const bool bKan = V[K] > 0.0 && I != Fram; const FDeling D = bKan ? Deler(V, Fra) : FDeling(); int32 Til = bKan ? Fra + 1 : J; while (Til < J) { const FDeling E = Deler(V, Til); if (E.Nr != D.Nr || E.Av != D.Av) break; ++Til; }
					const double X0 = X(Fra), X1 = X(Til); if (D.Av == 1) P->Flate(FVector2D(X0, Y0 - Tykk * 0.5), FVector2D(X1 - X0, Tykk), C);
					else for (int32 Q = FMath::FloorToInt((X0 - G.Sted.X) / DELT); G.Sted.X + Q * DELT < X1; ++Q) if ((Q % D.Av + D.Av) % D.Av == D.Nr) { const double A0 = FMath::Max(X0, G.Sted.X + Q * DELT), A1 = FMath::Min(X1, G.Sted.X + (Q + 1) * DELT); P->Flate(FVector2D(A0, Y0 - Tykk * 0.5), FVector2D(A1 - A0, Tykk), C); }
					Fra = Til;
				}
				K = J; continue;
			}
			// en skrå bit er noen få loddrette streker, så den passer til pikslene ellers
			const double Y1 = Y(V[J]); const int32 N = FMath::Clamp(FMath::CeilToInt(FMath::Min(X(J) - X(K), FMath::Abs(Y1 - Y0) + 1.0)), 1, 12); for (int32 Q = 0; Q < N; ++Q) { const double A0 = FMath::Lerp(Y0, Y1, static_cast<double>(Q) / N), A1 = FMath::Lerp(Y0, Y1, static_cast<double>(Q + 1) / N); P->Flate(FVector2D(X(K) + (X(J) - X(K)) * Q / N, FMath::Min(A0, A1) - Tykk * 0.5), FVector2D((X(J) - X(K)) / N, FMath::Abs(A1 - A0) + Tykk), C); }
			K = J;
		}
		const FVector2D Slutt(X(static_cast<int32>(V.size()) - 1), Y(V.back())); const FDeling D = I == Fram || V.size() < 2 ? FDeling() : Deler(V, static_cast<int32>(V.size()) - 2); P->Flate(Slutt - FVector2D(2.0 - 4.0 * D.Nr / D.Av, 2), FVector2D(4.0 / D.Av, 4), C); // der grafen er akkurat nå
	};
	if (bStabel) for (int32 K = 0; K < Antall; ++K)
	{
		double Sum = 0.0; const double Fra = FMath::Max(G.Sted.X, X(K) - Steg1 * 0.5), Til = FMath::Min(G.Sted.X + G.Str.X, X(K) + Steg1 * 0.5);
		for (const auto& [I, Bk] : T.Rader) if (Vises(I)) { const double V = Kurver[I][static_cast<size_t>(K)], Hy = G.Str.Y * V / Topp; if (Hy > 0.3) P->Flate(FVector2D(Fra, Y(Sum + V)), FVector2D(Til - Fra, Hy > 2.0 ? Hy - 0.7 : Hy), Farge(Rekkefarge(I), Fram >= 0 && I != Fram ? 0.25f : 0.9f)); Sum += V; }
	}
	else for (const auto& [I, K] : T.Rader) if (Vises(I) && I != Fram) Linje(I, 1.4, Fram >= 0 ? 0.25f : 1.0f);
	if (!bStabel && Fram >= 0 && Vises(Fram)) Linje(Fram, 2.4, 1.0f);
	if (Pek >= 0) { P->Flate(FVector2D(X(Pek) - 0.5, G.Sted.Y), FVector2D(1, G.Str.Y), Farge(Krem, 0.6f)); if (!bStabel) for (const auto& [I, K] : T.Rader) if (Vises(I)) P->Flate(FVector2D(X(Pek), Y(Kurver[I][static_cast<size_t>(Pek)])) - FVector2D(2.5, 2.5), FVector2D(5, 5), Farge(Rekkefarge(I))); }

	// radene: hva linjen er, en stolpe, og tallet. Tallet er slik det er nå, eller summen i tidsrommet
	const bool bNivaa = Rk(T.Rader[0].Nr).type == Type::Nivaa, bStrom = Rk(T.Rader[0].Nr).type == Type::Strom;
	P->Tekst(Pek >= 0 ? Siden(Tall.Siden(Tallrom, Antall - 1 - Pek)) : bStabel ? FString(TEXT("On average")) : bNivaa ? FString(TEXT("Now")) : FString(TEXT("In total")), T.Boks.Sted + FVector2D(T.Boks.Str.X - 10, 7), Pek >= 0 ? FLinearColor::White : Svak, 1.0, 1.0);
	for (const auto& [G1, S] : T.Titler) { const bool bFri = G1 >= static_cast<int32>(UE_ARRAY_COUNT(Grupper)); P->Tekst(bFri ? FString(TEXT("Not working")) : Gruppenavn(G1), S.Sted + FVector2D(0, 5), bFri ? Svak : Farge(Grupper[G1].Farge)); }
	for (const auto& [I, K] : T.Rader)
	{
		const bool bPaa = Vises(I), bO = Over == REKKEN + I; const FVector2D S = K.Sted; const double V = Verdi(I), Hx = K.Str.X, Bx = Hx - STOLPE - 48.0; if (bO) P->Panel(S, K.Str, Farge(0x3a4f86), 0.0);
		P->Flate(S + FVector2D(5, 4), FVector2D(8, 8), Farge(Rekkefarge(I), bPaa ? 1.0f : 0.3f)); if (!bPaa) P->Flate(S + FVector2D(6.5, 5.5), FVector2D(5, 5), Farge(0x1f2a4e)); double Nx = 19.0;
		if (ErVare(I) && I % VARER < static_cast<int32>(UE_ARRAY_COUNT(Varefigur))) { Ikon(Varefigur[I % VARER], S + FVector2D(26, 8), 0.6, bPaa ? 1.0f : 0.4f); Nx = 38.0; } else if (ErJobb(I)) { if (const FYrke* Yr = Yrke(static_cast<Jobb>(I - R_JOBB))) Ikon(Yr->Ikon, S + FVector2D(26, 8), Yr->Skala * 0.65, bPaa ? 1.0f : 0.4f); Nx = 38.0; }
		P->Tekst(Rekkenavn(I), S + FVector2D(Nx, 3), bPaa ? FLinearColor::White : Farge(0x5f6e9a)); if (bPaa) { P->Flate(S + FVector2D(Bx, 7), FVector2D(STOLPE, 3), Farge(0x3a4a78, 0.6f)); if (Storst > 0.0) P->Flate(S + FVector2D(Bx, 7), FVector2D(STOLPE * FMath::Clamp(V / Storst, 0.0, 1.0), 3), Farge(Rekkefarge(I))); }
		P->Tekst(Tekst(V, Rk(I).desimal || (Pek >= 0 && bStrom)) + (bStabel ? TEXT("%") : TEXT("")), S + FVector2D(Hx - 6, 3), bPaa ? FLinearColor::White : Farge(0x5f6e9a), 1.0, 1.0);
	}
}

void ASkog::TegnTabell(int32 Over)
{
	const bool bFolk = Aapen(Tallfane, Tallside, Tall, Harfjoraar()).Slag == FOLKENE; const FBoks M = Tallboks(); const FVector2D H = M.Sted + FVector2D(8, INNTOPP); const TArray<FKolonne> K = Kolonner(bFolk, Bygd); const TArray<FTallrad> Rader = Tallrader(); const double L = M.Str.X - 16.0; const TArray<double> Ka = Kanter(M.Str.X, bFolk, Bygd); const auto Hx = [&](int32 I) { return Ka[I + 1] - 8.0; };
	P->Panel(H, FVector2D(L, 22), Farge(0x1f2a4e), 0.0); P->Tekst(bFolk ? TEXT("Name") : TEXT("Building"), H + FVector2D(8, 6), Tallsorter == 0 ? Farge(Gull) : Over == KOLONNEN ? FLinearColor::White : Svak);
	TArray<double> Best; for (int32 I = 0; I < K.Num(); ++I)
	{
		double B = 0.0; for (const FTallrad& Rd : Rader) B = FMath::Max(B, Rd.Tall[I]); Best.Add(B); const bool bPaa = Tallsorter == I + 1, bO = Over == KOLONNEN + I + 1; if (bO) P->Panel(H + FVector2D(Ka[I], 1), FVector2D(Ka[I + 1] - Ka[I], 20), Farge(0x3a4f86), 0.0);
		if (K[I].Vare >= 0) { if (K[I].Vare < static_cast<int32>(UE_ARRAY_COUNT(Varefigur))) Ikon(Varefigur[K[I].Vare], H + FVector2D(Hx(I) - 7, 11), 0.75); } else P->Tekst(K[I].Navn, H + FVector2D(Hx(I), 6), bPaa ? Farge(Gull) : bO ? FLinearColor::White : Svak, 1.0, 1.0);
		if (bPaa) P->Flate(H + FVector2D(Ka[I] + 6, 19), FVector2D(Ka[I + 1] - Ka[I] - 14, 2), Farge(Gull));
	}
	const int32 Synes = FMath::FloorToInt((M.Str.Y - INNTOPP - 26.0 - 8.0) / TABELLH), Fra = FMath::Clamp(FMath::RoundToInt(Rull / TABELLH), 0, FMath::Max(0, Rader.Num() - Synes));
	for (int32 I = Fra; I < FMath::Min(Rader.Num(), Fra + Synes); ++I)
	{
		const FTallrad& Rd = Rader[I]; const FVector2D S = H + FVector2D(0, 26.0 + (I - Fra) * TABELLH); const bool bO = Rd.Folk && Over == PERSONEN + Rd.Folk; P->Panel(S, FVector2D(L, TABELLH - 2), bO ? Farge(0x3a4f86) : Farge(Panelfarge, I % 2 ? 0.45f : 0.7f), 0.0);
		if (const Folk* F = Rd.Folk ? Bygd.Finn(Rd.Folk) : nullptr) Ansikt(*F, S + FVector2D(4, 1), 20, Farge(0x3f5590)); else if (Rd.Ikon) { const FFigur& Fi = P->Finn(Rd.Ikon); Ikon(Rd.Ikon, S + FVector2D(14, 11), 18.0 / FMath::Max(Fi.Storrelse.X, Fi.Storrelse.Y)); }
		P->Tekst(Rd.Navn, S + FVector2D(30, 6), FLinearColor::White);
		for (int32 Q = 0; Q < K.Num(); ++Q) { const double V = Rd.Tall[Q]; const bool bBest = V > 0.0 && V >= Best[Q] && Rader.Num() > 1; if (V >= 0.0) P->Tekst(Tekst(V) + (K[Q].bProsent ? TEXT("%") : TEXT("")), S + FVector2D(Hx(Q), 6), bBest ? Farge(Gull) : V > 0.0 ? FLinearColor::White : Farge(0x5f6e9a), 1.0, 1.0); }
	}
	if (Rader.Num() > Synes) { const double Hh = Synes * TABELLH - 2.0; P->Flate(H + FVector2D(L + 2, 26), FVector2D(2, Hh), Farge(0x3a4a78)); P->Flate(H + FVector2D(L + 2, 26 + Hh * Fra / Rader.Num()), FVector2D(2, Hh * Synes / Rader.Num()), Svak); }
}

// ------------------------------------------------ siden til hver person
const Ferd* ASkog::Personen() const { if (!Tallperson || Aapen(Tallfane, Tallside, Tall, Harfjoraar()).Slag != FOLKENE) return nullptr; const auto I = Tall.folk.find(Tallperson); return I != Tall.folk.end() && std::any_of(Bygd.folk.begin(), Bygd.folk.end(), [this](const Folk& F) { return F.id == Tallperson; }) ? &I->second : nullptr; }

int32 ASkog::Tallslag() const { return Aapen(Tallfane, Tallside, Tall, Harfjoraar()).Slag; }

// linjen med ansiktet og navnet, lik for livet og tallene
void ASkog::TegnPersontopp(FVector2D H)
{
	const slekt::Blad& B = *Bladet(); const Ferd* A = Personen(); Slektsansikt(Tallperson, H + FVector2D(5, 4), 30); P->Tekst(Ord(B.navn), H + FVector2D(44, 6), Farge(Gull));
	FString T; if (A) { const Folk& F = *Bygd.Finn(Tallperson); const FYrke* Yr = Yrke(F.jobb); T = (F.barn ? FString(F.kvinne ? TEXT("Girl") : TEXT("Boy")) : Yr ? FString(Yr->Navn) : FString(TEXT("Free"))) + TEXT(", ") + Livslengde(B); if (!Livssiden()) T += TEXT(". Followed since day ") + FString::FromInt(A->fra); } else T = Ord(slekt::Skjebnen(B, Bygd.Aar(B.slutt))) + TEXT(". ") + Livslengde(B);
	P->Tekst(T + TEXT("."), H + FVector2D(44, 20), Svak);
}

void ASkog::TegnPerson(int32 Over)
{
	const Ferd& A = *Personen(); const Folk& F = *Bygd.Finn(Tallperson); const FBoks M = Tallboks(); const FVector2D Pek = TilFlate(Mus); const uint32 Bunnen = 0x1f2a4e; const double L = M.Str.X - 16.0, Hb = Tallbredde(M.Str.X), Vb = L - Hb - 8.0;
	// dagboken: en stolpe for hver dag, og et merke for hvor de andre lå den dagen
	const auto& Dv = Dagvalg[Tallvalg]; const FBoks B{M.Sted + FVector2D(8, 80), FVector2D(Vb, 178)}; P->Panel(B.Sted, B.Str, Farge(Bunnen), 0.0);
	for (const auto& [Nr, K] : Tallknapper()) if (Nr >= DAGTALLET && Nr < DAGTALLET + static_cast<int32>(UE_ARRAY_COUNT(Dagvalg))) { const bool bPaa = Nr == DAGTALLET + Tallvalg; P->Panel(K.Sted, K.Str, Farge(bPaa ? Gull : Over == Nr ? 0x3a4f86 : Panelfarge), 0.0); P->Tekst(Dagvalg[Nr - DAGTALLET].Navn, K.Sted + FVector2D(K.Str.X * 0.5, 4), bPaa ? Farge(Morkt) : Farge(Krem), 1.0, 0.5, !bPaa); }
	const FBoks G{B.Sted + FVector2D(AKSE + 6.0, 46), FVector2D(Vb - AKSE - 16.0, 112)}; const std::vector<double> V = A.Dagene(Dv.Tall); const int32 N = static_cast<int32>(V.size());
	double Snitt[DAGBOK + 1] = {}; int32 Antall[DAGBOK + 1] = {}; for (const auto& [Id, Q] : Tall.folk) { const std::vector<double> W = Q.Dagene(Dv.Tall); for (int32 I = 0; I < static_cast<int32>(W.size()); ++I) { const int32 Sia = static_cast<int32>(W.size()) - 1 - I; Snitt[Sia] += W[I]; ++Antall[Sia]; } }
	double Hoyest = 0.0; for (int32 I = 0; I <= DAGBOK; ++I) { Snitt[I] /= FMath::Max(1, Antall[I]); if (I < N) Hoyest = FMath::Max3(Hoyest, Snitt[I], V[N - 1 - I]); } const double Topp = Dv.Tall == D_METT ? 100.0 : Pent(Hoyest), Steg1 = G.Str.X / (DAGBOK + 1); const auto Y = [&](double T) { return G.Sted.Y + G.Str.Y * (1.0 - FMath::Clamp(T / Topp, 0.0, 1.0)); };
	const FString Enhet = Dv.bProsent ? TEXT("%") : TEXT(""); for (int32 I = 0; I <= 2; ++I) { const double T = Topp * I / 2.0; P->Flate(FVector2D(G.Sted.X, Y(T)), FVector2D(G.Str.X, 0.7), Farge(0x4a5c90, I ? 0.45f : 0.9f)); P->Tekst(Tekst(T) + Enhet, FVector2D(G.Sted.X - 5, Y(T) - 5), Svak, 1.0, 1.0); }
	int32 Dag1 = -1; if (G.Har(Pek)) { Dag1 = DAGBOK - FMath::Clamp(FMath::FloorToInt((Pek.X - G.Sted.X) / Steg1), 0, DAGBOK); if (Dag1 >= N) Dag1 = -1; }
	for (int32 I = 0; I < N; ++I)
	{
		const double X = G.Sted.X + (DAGBOK - I) * Steg1, T = V[N - 1 - I]; if (Dag1 == I) P->Flate(FVector2D(X, G.Sted.Y), FVector2D(Steg1, G.Str.Y), Farge(Krem, 0.10f));
		P->Flate(FVector2D(X + 3, Y(T)), FVector2D(Steg1 - 6, G.Sted.Y + G.Str.Y - Y(T)), Farge(Farger[0], I ? 1.0f : 0.6f)); P->Flate(FVector2D(X + 1, Y(Snitt[I]) - 1), FVector2D(Steg1 - 2, 2), Farge(Farger[3]));
	}
	const int32 Vist = FMath::Max(0, Dag1); const FString Naar = Vist == 0 ? FString(TEXT("Today so far")) : Vist == 1 ? FString(TEXT("Yesterday")) : FString::Printf(TEXT("%d days ago"), Vist);
	P->Tekst(Dv.Tittel, B.Sted + FVector2D(8, 30), Farge(Gull)); const FString Snitt1 = TEXT("Town average: ") + Tekst(Snitt[Vist], Snitt[Vist] < 10.0 && !Dv.bProsent) + Enhet, Egen1 = Naar + TEXT(": ") + Tekst(V[N - 1 - Vist]) + Enhet;
	double Hx = Vb - 10.0; P->Tekst(Snitt1, B.Sted + FVector2D(Hx, 30), FLinearColor::White, 1.0, 1.0); Hx -= P->Bredde(Snitt1) + 14.0; P->Flate(B.Sted + FVector2D(Hx, 34), FVector2D(10, 2), Farge(Farger[3])); Hx -= 14.0; P->Tekst(Egen1, B.Sted + FVector2D(Hx, 30), FLinearColor::White, 1.0, 1.0); Hx -= P->Bredde(Egen1) + 13.0; P->Flate(B.Sted + FVector2D(Hx, 31), FVector2D(8, 8), Farge(Farger[0]));
	P->Tekst(FString::Printf(TEXT("%d days ago"), DAGBOK), G.Sted + FVector2D(0, G.Str.Y + 4), Svak); P->Tekst(TEXT("Today"), G.Sted + G.Str + FVector2D(0, 4), Svak, 1.0, 1.0);

	// under: jobbene, en vanlig dag, og varene
	const double Lik = (Vb - 16.0) / 3.0, Mer = M.Str.X < BREDDE ? 20.0 : 0.0, Hn = M.Str.Y - 266.0 - 8.0; double Kb = Lik; /* bredden på ruten som tegnes nå. I et smalt vindu får dagen mer enn de andre */ const auto Rute = [&](int32 I, const TCHAR* T) { Kb = Lik + (I == 1 ? Mer : -Mer * 0.5); const FVector2D S = M.Sted + FVector2D(8 + I * (Lik + 8.0) - (I == 1 ? Mer * 0.5 : I == 2 ? -Mer * 0.5 : 0.0), 266); P->Panel(S, FVector2D(Kb, Hn), Farge(Bunnen), 0.0); P->Tekst(T, S + FVector2D(8, 7), Farge(Gull)); return S + FVector2D(8, 24); };
	const auto Rad = [&](FVector2D S, const FString& Navn1, double Andel, const FString& T, uint32 C) { P->Tekst(Navn1, S + FVector2D(20, 3), FLinearColor::White); P->Tekst(T, S + FVector2D(Kb - 16, 3), FLinearColor::White, 1.0, 1.0); P->Flate(S + FVector2D(20, 14), FVector2D(Kb - 36, 2), Farge(0x3a4a78, 0.6f)); P->Flate(S + FVector2D(20, 14), FVector2D((Kb - 36) * FMath::Clamp(Andel, 0.0, 1.0), 2), Farge(C)); };
	{
		FVector2D S = Rute(0, TEXT("Time worked in each job")); TArray<int32> J; for (int32 I = 0; I < JOBBER; ++I) if (A.jobbtid[I]) J.Add(I); J.StableSort([&](int32 Q, int32 W) { return A.jobbtid[Q] > A.jobbtid[W]; }); if (!J.Num()) P->Tekst(F.barn ? TEXT("Too young to work") : TEXT("No work yet"), S + FVector2D(0, 3), Svak);
		for (int32 I = 0; I < FMath::Min(5, J.Num()); ++I) { const FYrke* Q = Yrke(static_cast<Jobb>(J[I])); if (Q) Ikon(Q->Ikon, S + FVector2D(8, 9), Q->Skala * 0.65); Rad(S, Rekkenavn(R_JOBB + J[I]), static_cast<double>(A.jobbtid[J[I]]) / A.jobbtid[J[0]], Varighet(static_cast<double>(A.jobbtid[J[I]])), Rekkefarge(R_JOBB + J[I])); S.Y += 20.0; }
	}
	{
		FVector2D S = Rute(1, TEXT("A usual day")); const long long T[] = {A.arbeid, A.gaar, A.frakter, A.spiser, A.steller, A.prater, A.sover, A.fri}; static_assert(UE_ARRAY_COUNT(T) == BRUK); const double Alt = FMath::Max(1.0, static_cast<double>(A.Tid()));
		for (int32 I = 0; I < BRUK; ++I) { P->Flate(S + FVector2D(4, 2), FVector2D(8, 8), Farge(Rekkefarge(R_TID + I))); P->Tekst(Rekkenavn(R_TID + I), S + FVector2D(20, 1), FLinearColor::White); P->Tekst(Tekst(100.0 * T[I] / Alt) + TEXT("%"), S + FVector2D(Kb - 16, 1), FLinearColor::White, 1.0, 1.0); S.Y += FMath::Min(13.0, (Hn - 26.0) / static_cast<double>(BRUK)); }
	}
	{
		FVector2D S = Rute(2, TEXT("Goods")); P->Tekst(TEXT("Made"), S + FVector2D(Kb - 60, -17), Svak, 1.0, 1.0); P->Tekst(TEXT("Eaten"), S + FVector2D(Kb - 16, -17), Svak, 1.0, 1.0);
		const double Radh = FMath::Min(20.0, (Hn - 26.0) / static_cast<double>(VARER)); for (int32 I = 0; I < VARER; ++I) if (Vistvare(I, Bygd)) { if (I < static_cast<int32>(UE_ARRAY_COUNT(Varefigur))) Ikon(Varefigur[I], S + FVector2D(8, 9), 0.6); P->Tekst(Ord(Varenavn(I)), S + FVector2D(20, 3), FLinearColor::White); P->Tekst(Tekst(static_cast<double>(A.laget[I])), S + FVector2D(Kb - 60, 3), A.laget[I] ? FLinearColor::White : Farge(0x5f6e9a), 1.0, 1.0); if (Mat(I)) P->Tekst(Tekst(static_cast<double>(A.spist[I])), S + FVector2D(Kb - 16, 3), A.spist[I] ? FLinearColor::White : Farge(0x5f6e9a), 1.0, 1.0); S.Y += Radh; }
	}

	// til høyre: alle tallene, og hvor man ligger blant de andre
	const FVector2D R1 = M.Sted + FVector2D(8 + Vb + 8, 80); P->Panel(R1, FVector2D(Hb, M.Str.Y - 88), Farge(Bunnen), 0.0); P->Tekst(TEXT("In numbers"), R1 + FVector2D(8, 7), Farge(Gull)); P->Tekst(TEXT("Place in town"), R1 + FVector2D(Hb - 10, 7), Svak, 1.0, 1.0);
	const struct { const TCHAR* Navn; long long (*Hent)(const Ferd&); bool bTid, bSent, bVondt; } Linjer[] =
	{
		{TEXT("Time at work"), [](const Ferd& Q) { return Q.arbeid; }, true, false, false}, {TEXT("Steps walked"), [](const Ferd& Q) { return Q.skritt; }, false, false, false}, {TEXT("Goods made"), [](const Ferd& Q) { return Q.Laget(); }, false, false, false}, {TEXT("Goods carried home"), [](const Ferd& Q) { return Q.levert; }, false, false, false},
		{TEXT("Meals eaten"), [](const Ferd& Q) { return Q.maaltid; }, false, false, false}, {TEXT("Chats"), [](const Ferd& Q) { return Q.prat; }, false, false, false}, {TEXT("Trees chopped"), [](const Ferd& Q) { return Q.felt; }, false, false, false}, {TEXT("Trees planted"), [](const Ferd& Q) { return Q.plantet; }, false, false, false}, {TEXT("Farthest from home, tiles"), [](const Ferd& Q) { return Q.lengst; }, false, false, false},
		{TEXT("Time hungry"), [](const Ferd& Q) { return Q.sulten; }, true, false, true}, {TEXT("Time cold"), [](const Ferd& Q) { return Q.kald; }, true, false, true}, {TEXT("Cold nights"), [](const Ferd& Q) { return Q.kalde; }, false, false, true}, {TEXT("Time sick"), [](const Ferd& Q) { return Q.syk; }, true, true, true}, {TEXT("Friends now"), [](const Ferd& Q) { return Q.venner; }, false, true, false}, {TEXT("Rivals now"), [](const Ferd& Q) { return Q.uvenner; }, false, true, true},
	};
	double Yl = 26.0; const double Rh = FMath::Min(19.0, (M.Str.Y - 88.0 - 28.0) / UE_ARRAY_COUNT(Linjer)); for (const auto& Q : Linjer)
	{
		const long long T = Q.Hent(A); int32 Foran = 0; bool bNoen = false; for (const auto& [Id, E] : Tall.folk) { const long long O = Q.Hent(E); Foran += O > T; bNoen |= O > 0; } if (Q.bSent && !bNoen) continue; // sykdom og vennskap vises først når det finnes
		const FVector2D S = R1 + FVector2D(4, Yl); Yl += Rh; P->Panel(S, FVector2D(Hb - 8, Rh - 1.0), Farge(Panelfarge, 0.45f), 0.0); P->Tekst(Q.Navn, S + FVector2D(6, 4), Farge(Krem)); P->Tekst(Q.bTid ? Varighet(static_cast<double>(T)) : Tekst(static_cast<double>(T)), S + FVector2D(Hb - 74, 4), T ? FLinearColor::White : Farge(0x5f6e9a), 1.0, 1.0);
		if (T) P->Tekst(FString::Printf(TEXT("%d of %d"), Foran + 1, static_cast<int32>(Tall.folk.size())), S + FVector2D(Hb - 14, 4), Foran || Q.bVondt ? Svak : Farge(Gull), 1.0, 1.0);
	}
}

// tegnet for statistikk: tre stolper
void ASkog::Sylen(const FBoks& K, FLinearColor C) { for (int32 I = 0; I < 3; ++I) { const double H1 = 4.0 + I * 3.0; P->Flate(K.Sted + FVector2D(4.0 + I * 4.5, 15.0 - H1), FVector2D(3.0, H1), C); } }

void ASkog::TegnRekorder()
{
	const int32 Over = Dra == EDra::Ingen ? TallUnder(Mus) : -1; const FVector2D Pek = TilFlate(Mus); const uint32 Matt = 0x5f6e9a; const TArray<int32> Liste = Rekordene(Bygd);
	for (int32 N = 0; N < Liste.Num(); ++N)
	{
		const int32 I = Liste[N]; const Rekord& Rd = Tall.rekorder[I]; const FBoks K = Rekordboks(Tallboks(), N, Liste.Num()); const FVector2D S = K.Sted; const double L = K.Str.X, Y = K.Str.Y * 0.5 - 5.0, Hx = L - REKORDHVEM; const bool bO = Rd.hvem && Over == PERSONEN + Rd.hvem && K.Har(Pek);
		P->Panel(S, K.Str, bO ? Farge(0x3a4f86) : Farge(Panelfarge, Rd.tall ? 0.7f : 0.35f), 0.0); const TCHAR* const Bilde = I >= REK_FOLK ? Rekordbilder[I - REK_FOLK] : I % VARER < static_cast<int32>(UE_ARRAY_COUNT(Varefigur)) ? Varefigur[I % VARER] : TEXT("i_0");
		const FFigur& Fi = P->Finn(Bilde); Ikon(Bilde, S + FVector2D(14, Y + 5), FMath::Min(1.0, 17.0 / FMath::Max(Fi.Storrelse.X, Fi.Storrelse.Y)), Rd.tall ? 1.0f : 0.35f);
		P->Tekst(Ord(Rekordnavn(I)), S + FVector2D(28, Y), Rd.tall ? Farge(Krem) : Farge(Matt)); if (!Rd.tall) { P->Tekst(TEXT("Not yet"), S + FVector2D(Hx + 22, Y), Farge(Matt)); continue; }
		const FString Enhet = Ord(Rekordenhet(I, Rd.tall)); if (Rd.hvem) Slektsansikt(Rd.hvem, S + FVector2D(Hx, (K.Str.Y - 18.0) * 0.5), 18);
		P->Tekst(Rd.navn.empty() ? FString::Printf(TEXT("Day %d"), Rd.dag) : Ord(Rd.navn), S + FVector2D(Hx + 22, Y), Rd.navn.empty() ? Svak : FLinearColor::White);
		P->Tekst(I == REK_ARBEID || I == REK_LEDIG ? Varighet(static_cast<double>(Rd.tall)) : Tekst(static_cast<double>(Rd.tall)) + (Enhet.IsEmpty() ? TEXT("") : TEXT(" ")) + Enhet, S + FVector2D(Hx - 12, Y), Farge(Gull), 1.0, 1.0);
	}
}
