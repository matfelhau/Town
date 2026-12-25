// De fem sidene i statistikken som forklarer: om forrådet varer til våren, hva som sinker arbeidet, et år mot året før, hva folk dør av, og byene vi har hørt om. Tallene kommer fra Kjerne/Prognose og Kjerne/Analyse.
// Alt man kan klikke på, kommer fra Analyseknapper(), så det som tegnes og det musa treffer, alltid er det samme
#include "Tegnehjelp.h"
#include "Kjerne/Prognose.h"

using namespace gard;
using namespace gard::stat;
using namespace tegning;

namespace
{
constexpr double TOPPEN = 58.0, AARRAD = 16.0, AARB = 430.0, BYRAD = 20.0, BYB = 400.0; constexpr int32 BYRADER = 14; // under sidenavnene, og listen over det som sammenlignes
constexpr uint32 Bunnen = 0x1f2a4e, Bra = 0x8ff0b4, Ille = 0xff8a7c, Skille = 0x4a5c90, Ifjor = 0x338ced;
const FLinearColor Svak = Farge(0x8f9cc4);
constexpr int32 LINJER = static_cast<int32>(AARSTALL);
const TCHAR* const Tidene[] = {TEXT("Whole year"), TEXT("Spring"), TEXT("Summer"), TEXT("Autumn"), TEXT("Winter")};
constexpr uint32 Tidfarge[] = {0x00a888, 0x338ced, 0xd28e05, 0xe24d8b}; // jobber, går, bærer og venter, som i grafen over dagen
const TCHAR* const Tidnavn[] = {TEXT("Working"), TEXT("Walking"), TEXT("Carrying"), TEXT("Waiting")};
const struct { Grunn G; const TCHAR* Navn; } Aarsaker[] =
{
	{Grunn::FulltLager, TEXT("Storage is full")}, {Grunn::IngenLager, TEXT("No storage within reach")}, {Grunn::ManglerVed, TEXT("Waiting for wood")}, {Grunn::SparerVed, TEXT("Wood is saved for winter")}, {Grunn::ManglerStein, TEXT("Waiting for stone")}, {Grunn::VenterBud, TEXT("Hut is full, needs a courier")}, {Grunn::IngenHytte, TEXT("No hut with room")}, {Grunn::Opptatt, TEXT("Others are already on it")},
	{Grunn::IngenTomt, TEXT("Nothing to build")}, {Grunn::IngentingAaBaere, TEXT("Nothing to carry")}, {Grunn::IngenAaker, TEXT("No field within reach")}, {Grunn::Vokser, TEXT("The crops are growing")}, {Grunn::SkogVokser, TEXT("The trees are growing")}, {Grunn::FaaTraer, TEXT("Too few trees by the hut")}, {Grunn::IngenTraer, TEXT("No trees within reach")}, {Grunn::IngenStein, TEXT("No rocks within reach")},
	{Grunn::IngenVann, TEXT("No path to the water")}, {Grunn::IngenBaer, TEXT("Nothing to gather in winter")}, {Grunn::ForKaldt, TEXT("The ground is frozen")}, {Grunn::AltSett, TEXT("Nothing new to explore")}, {Grunn::ForLangt, TEXT("Too far to go")}, {Grunn::ForSent, TEXT("Too late in the day")}, {Grunn::Innestengt, TEXT("Can't get out")}, {Grunn::TrengerOppgave, TEXT("Needs something to do")},
	{Grunn::GruveTom, TEXT("The mine is empty")}, {Grunn::ManglerJern, TEXT("Waiting for iron")}, {Grunn::ManglerKull, TEXT("Waiting for coal")}, {Grunn::IngenBestilling, TEXT("Nothing to forge")}, {Grunn::IngenSmie, TEXT("No smithy with room")}, {Grunn::VenterNatt, TEXT("Resting until dark")}, {Grunn::IngenSyke, TEXT("Nobody needs care")}, {Grunn::Uvaer, TEXT("Snowstorm outside")},
};
// I samme rekkefølge som person::Dodsfall. Fargen er den samme på hele siden
const struct { const TCHAR* Navn; const TCHAR* Setning; uint32 Farge; } Dodene[] = {{TEXT("Old age"), TEXT("Most of them died of old age"), 0x338ced}, {TEXT("Hunger"), TEXT("Most of them starved"), 0xe76624}, {TEXT("Cold"), TEXT("Most of them froze to death"), 0x00a888}, {TEXT("Sickness"), TEXT("Most of them died of sickness"), 0xd28e05}, {TEXT("Attacks"), TEXT("Most of them died in attacks"), 0xe24d8b}, {TEXT("Murder"), TEXT("Most of them were murdered"), 0x9887ef}, {TEXT("Thirst"), TEXT("Most of them died of thirst"), 0xb9c7e8}, {TEXT("Snakebites"), TEXT("Most of them died of snakebites"), 0x7fae3c}, {TEXT("Wolves"), TEXT("Most of them were killed by wolves"), 0xa9a196}};
static_assert(UE_ARRAY_COUNT(Dodene) == Doeden::SLAG);
const TCHAR* const Alderne[] = {TEXT("Children"), TEXT("Adults"), TEXT("Old people")};
FString Tall1(double V) { return FMath::Abs(V) < 10.0 && FMath::Abs(V - FMath::RoundToDouble(V)) > 0.05 ? FString::Printf(TEXT("%.1f"), V) : FString::Printf(TEXT("%.0f"), V); }
FString Dager1(double D) { const FString T = Tall1(D); return T + (T == TEXT("1") ? TEXT(" day") : TEXT(" days")); }
FString Timer(double Tikk) { const double T = Tikk * 24.0 / DOGN; if (T < 1.0) { const int32 M = FMath::Max(1, FMath::RoundToInt(T * 60.0)); return FString::Printf(TEXT("%d %s"), M, M == 1 ? TEXT("minute") : TEXT("minutes")); } return T < 10.0 ? FString::Printf(TEXT("%.1f h"), T) : FString::Printf(TEXT("%.0f h"), T); }
double Pent(double V) { double T = 4.0; for (int32 I = 0; I < 40 && T < V; ++I) T *= I % 3 == 0 ? 2.5 : I % 3 == 1 ? 2.0 : 2.0; return T; } // 4, 10, 20, 40, 100 og så videre
}

bool ASkog::Harfjoraar() const { const auto& D = Tall.aarbok.Dager(); return D.size() > 1 && Bygd.Aar(D.front().dag) < Bygd.Aar(D.back().dag); } // siden vises først når det finnes et år å sammenligne med

void ASkog::Analyseknapper(TArray<FTallsted>& Ut) const
{
	if (Tallslag() == TALL_BYENE) { const auto L = Storst(Bygd, Tall.bybok, Folkfoer()); for (int32 I = 0; I < FMath::Min(BYRADER, static_cast<int32>(L.size())); ++I) if (L[static_cast<size_t>(I)].by >= 0) Ut.Add({BYEN1 + L[static_cast<size_t>(I)].by, {Tallboks().Sted + FVector2D(12.0, TOPPEN + 46.0 + I * BYRAD), FVector2D(BYB - 8.0, BYRAD - 2.0)}}); return; }
	if (Tallslag() != TALL_AARENE) return; const FBoks M = Tallboks(); double X = 8.0;
	for (int32 I = 0; I < UE_ARRAY_COUNT(Tidene); ++I) { const double B = P->Bredde(Tidene[I]) + 18.0; Ut.Add({AARSTIDEN1 + I, {M.Sted + FVector2D(X + 8.0, TOPPEN + 6.0), FVector2D(B, 18.0)}}); X += B + 4.0; }
	int32 N = 0; for (int32 I = 0; I < LINJER; ++I) if (Aarslinjevises(I)) Ut.Add({AARSLINJEN + I, {M.Sted + FVector2D(12.0, TOPPEN + 46.0 + N++ * AARRAD), FVector2D(AARB - 8.0, AARRAD - 1.0)}});
}
bool ASkog::Aarslinjevises(int32 I) const { if (!Aarslinjer[I].sent) return true; for (const auto& D : Tall.aarbok.Dager()) if (D.tall[static_cast<size_t>(I)]) return true; return false; }
void ASkog::Analyseklikk(int32 Nr) { if (Nr >= BYEN1) Statistikkby = Nr - BYEN1; else if (Nr >= AARSTIDEN1) Aarsvalg = Nr - AARSTIDEN1; else Aarsrad = Nr - AARSLINJEN; }

// ------------------------------------------------ varer det til våren?
void ASkog::TegnPrognose()
{
	const FBoks M = Tallboks(); const Prognose Pr = Spaa(Bygd, Tall); const double L = (M.Str.X - 24.0) * 0.5, H = M.Str.Y - TOPPEN - 8.0; const FVector2D Pek = TilFlate(Mus); const bool bVinter = Pr.vinter <= 0.0;
	for (int32 K = 0; K < 2; ++K)
	{
		const Spaadd& U = K ? Pr.ved : Pr.mat; const FVector2D S = M.Sted + FVector2D(8.0 + K * (L + 8.0), TOPPEN); P->Panel(S, FVector2D(L, H), Farge(Bunnen), 0.0); Ikon(K ? Varefigur[VED] : Varefigur[FISK], S + FVector2D(16, 15), 0.8); P->Tekst(K ? TEXT("Firewood") : TEXT("Food"), S + FVector2D(30, 9), Farge(Gull));
		// svaret først: klarer vi vinteren?
		const bool bKlarer = U.tomt < 0.0; const double Ut = U.tomt - Pr.vinter; const bool bSaavidt = bKlarer && U.Igjen() < U.trengs; FString Svar;
		if (bSaavidt) Svar = TEXT("Only just lasts through winter"); else if (bKlarer) Svar = FString::Printf(TEXT("Lasts through winter with %.0f to spare"), U.Igjen()); else if (U.tomt < 1.0) Svar = TEXT("Runs out within a day"); else if (bVinter || Ut < 0.0) Svar = TEXT("Runs out in ") + Dager1(U.tomt); else Svar = FString::Printf(TEXT("Runs out on day %d of winter"), static_cast<int32>(FMath::FloorToInt(Ut)) + 1);
		P->Tekst(Svar, S + FVector2D(8, 28), Farge(bSaavidt ? Gull : bKlarer ? Bra : Ille)); P->Tekst(Pr.kjent ? TEXT("At the pace of the last days") : TEXT("Without any more work"), S + FVector2D(L - 10, 9), Svak, 1.0, 1.0);

		const FBoks G{S + FVector2D(38, 48), FVector2D(L - 50, H - 48 - 18 - 92)}; double Hoyest = 0.0; for (const double V : U.linje) Hoyest = FMath::Max(Hoyest, V); const double Topp = Pent(Hoyest); const int32 N = static_cast<int32>(U.linje.size());
		const auto X = [&](double Dag) { return G.Sted.X + G.Str.X * FMath::Clamp(Dag / Pr.vaar, 0.0, 1.0); }; const auto Y = [&](double V) { return G.Sted.Y + G.Str.Y * (1.0 - FMath::Clamp(V / Topp, 0.0, 1.0)); }; const auto Dag1 = [&](int32 I) { return FMath::Min(Pr.vaar, static_cast<double>(I) / PR_SPAADAG); };
		P->Flate(FVector2D(X(Pr.vinter), G.Sted.Y), FVector2D(X(Pr.vaar) - X(Pr.vinter), G.Str.Y), Farge(0x8fc4ff, 0.10f)); for (int32 I = 0; I <= 2; ++I) { const double V = Topp * I / 2.0; P->Flate(FVector2D(G.Sted.X, Y(V)), FVector2D(G.Str.X, 0.7), Farge(Skille, I ? 0.45f : 0.9f)); P->Tekst(FString::Printf(TEXT("%.0f"), V), FVector2D(G.Sted.X - 5, Y(V) - 5), Svak, 1.0, 1.0); }
		const double Under = G.Sted.Y + G.Str.Y + 4.0; P->Tekst(TEXT("Now"), FVector2D(G.Sted.X, Under), Svak); P->Tekst(TEXT("Spring"), FVector2D(G.Sted.X + G.Str.X, Under), Svak, 1.0, 1.0); if (!bVinter && X(Pr.vinter) > G.Sted.X + 60.0) P->Tekst(TEXT("Winter"), FVector2D(FMath::Min(X(Pr.vinter), G.Sted.X + G.Str.X - 84.0), Under), Farge(0x8fc4ff));
		const auto Linje = [&](const std::vector<double>& V, double Tykk, const FLinearColor& C) { for (int32 I = 0; I + 1 < N; ++I) { const double A = Y(V[static_cast<size_t>(I)]), B = Y(V[static_cast<size_t>(I) + 1]), X0 = X(Dag1(I)); P->Flate(FVector2D(X0, FMath::Min(A, B) - Tykk * 0.5), FVector2D(X(Dag1(I + 1)) - X0, FMath::Abs(A - B) + Tykk), C); } };
		if (Pr.kjent) Linje(U.uten, 1.0, Farge(0x8f9cc4, 0.6f)); Linje(U.linje, 2.0, Farge(K ? 0xe0833a : 0x3fbf7a)); if (!bKlarer) { P->Flate(FVector2D(X(U.tomt) - 0.5, G.Sted.Y), FVector2D(1, G.Str.Y), Farge(Ille, 0.7f)); P->Flate(FVector2D(X(U.tomt) - 3, Y(0.0) - 3), FVector2D(6, 6), Farge(Ille)); }
		int32 Paa = -1; if (Dra == EDra::Ingen && G.Har(Pek)) { Paa = FMath::Clamp(FMath::RoundToInt((Pek.X - G.Sted.X) / G.Str.X * Pr.vaar * PR_SPAADAG), 0, N - 1); P->Flate(FVector2D(X(Dag1(Paa)) - 0.5, G.Sted.Y), FVector2D(1, G.Str.Y), Farge(Krem, 0.6f)); }

		// tallene bak. Peker man på grafen, gjelder den øverste raden det stedet
		double Yr = S.Y + H - 90.0; const auto Rad = [&](const FString& Navn, const FString& T, const FLinearColor& C, uint32 Merke = 0) { P->Panel(FVector2D(S.X + 6, Yr), FVector2D(L - 12, 16), Farge(Panelfarge, 0.45f), 0.0); if (Merke) P->Flate(FVector2D(S.X + 12, Yr + 7), FVector2D(8, 2), Farge(Merke)); P->Tekst(Navn, FVector2D(S.X + (Merke ? 26 : 12), Yr + 3), Farge(Krem)); P->Tekst(T, FVector2D(S.X + L - 12, Yr + 3), C, 1.0, 1.0); Yr += 17.0; };
		if (Paa > 0) Rad(TEXT("In ") + Dager1(Dag1(Paa)), FString::Printf(TEXT("%.0f"), U.linje[static_cast<size_t>(Paa)]), FLinearColor::White); else Rad(TEXT("In storage now"), FString::Printf(TEXT("%.0f"), U.naa), FLinearColor::White);
		Rad(TEXT("Made per day"), Pr.kjent ? Tall1(U.lages) : FString(TEXT("Too early to tell")), Pr.kjent ? FLinearColor::White : Svak); Rad(K ? TEXT("Burned per winter night") : TEXT("Eaten per day"), Tall1(U.trengs), FLinearColor::White);
		Rad(TEXT("With this pace"), bKlarer ? FString(TEXT("Lasts to spring")) : Dager1(U.tomt), Farge(bKlarer ? Bra : Ille), K ? 0xe0833a : 0x3fbf7a); Rad(TEXT("If work stopped now"), U.tomtUten < 0.0 ? FString(TEXT("Lasts to spring")) : Dager1(U.tomtUten), Farge(U.tomtUten < 0.0 ? Bra : 0xfff6dc), 0x8f9cc4);
	}
}

// ------------------------------------------------ hva som sinker arbeidet
void ASkog::TegnFlaskehals()
{
	const FBoks M = Tallboks(); const Sinke::Dag D = Tall.sinke.Sum(); const FVector2D S = M.Sted + FVector2D(8, TOPPEN); const double L = M.Str.X - 16.0, Hb = 330.0, Vb = L - Hb - 8.0, H = M.Str.Y - TOPPEN - 8.0; const double Dager2 = FMath::Max(0.1, D.dag - 1 + static_cast<double>(Bygd.tikk % DOGN) / DOGN);
	// til venstre: hver jobb, og hvor mye av tiden som er arbeid
	P->Panel(S, FVector2D(Vb, H), Farge(Bunnen), 0.0); P->Tekst(TEXT("Where working time goes"), S + FVector2D(8, 9), Farge(Gull)); P->Tekst(D.dag > 1 ? FString::Printf(TEXT("Today and %d %s before"), D.dag - 1, D.dag == 2 ? TEXT("day") : TEXT("days")) : FString(TEXT("Today so far")), S + FVector2D(Vb - 10, 9), Svak, 1.0, 1.0); double X = 8.0; for (int32 I = 0; I < 4; ++I) { P->Flate(S + FVector2D(X, 29), FVector2D(8, 8), Farge(Tidfarge[I])); P->Tekst(Tidnavn[I], S + FVector2D(X + 13, 28), Svak); X += P->Bredde(Tidnavn[I]) + 28.0; }
	struct FRad { int32 Jobb; double Sum; }; TArray<FRad> Rader; for (int32 J = 0; J < JOBBER; ++J) { double N = 0.0; for (const long long V : D.jobb[static_cast<size_t>(J)]) N += static_cast<double>(V); if (N > 0.0) Rader.Add(FRad{J, N}); } const auto Del = [&](int32 J, int32 T) { return static_cast<double>(D.jobb[static_cast<size_t>(J)][static_cast<size_t>(T)]); };
	Rader.StableSort([&](const FRad& A, const FRad& B) { return Del(A.Jobb, 0) / A.Sum < Del(B.Jobb, 0) / B.Sum; }); if (!Rader.Num()) P->Tekst(TEXT("Nobody has worked yet"), S + FVector2D(8, 50), Svak);
	const double Rh = FMath::Min(30.0, (H - 48.0) / FMath::Max(1, Rader.Num())); for (int32 I = 0; I < Rader.Num(); ++I)
	{
		const int32 J = Rader[I].Jobb; const FVector2D R1 = S + FVector2D(8, 46 + I * Rh); const FYrke* Y = Yrke(static_cast<Jobb>(J)); if (Y) { Ikon(Y->Ikon, R1 + FVector2D(9, 9), Y->Skala * 0.75); P->Tekst(Y->Navn, R1 + FVector2D(22, 4), FLinearColor::White); } else P->Tekst(TEXT("Helping out"), R1 + FVector2D(22, 4), FLinearColor::White); const double Bx = 100.0, Bb = Vb - 16.0 - Bx - 38.0; double Fra = 0.0;
		for (int32 T = 0; T < 4; ++T) { const double B = Bb * Del(J, T) / Rader[I].Sum; if (B > 0.4) P->Flate(R1 + FVector2D(Bx + Fra, 3), FVector2D(B > 2.0 ? B - 1.0 : B, 12), Farge(Tidfarge[T])); if (B > 34.0) P->Tekst(FString::Printf(TEXT("%.0f%%"), 100.0 * Del(J, T) / Rader[I].Sum), R1 + FVector2D(Bx + Fra + B * 0.5, 4), FLinearColor::White, 1.0, 0.5); Fra += B; }
		P->Tekst(Timer(Rader[I].Sum / Dager2), R1 + FVector2D(Vb - 18, 4), Svak, 1.0, 1.0); // timer hver dag, alle i jobben lagt sammen
	}

	// til høyre: hvorfor noen venter, og hvilke steder det tar lengst tid å komme til
	const double H1 = FMath::FloorToDouble(H * 0.46), H2 = H - H1 - 8.0; const FVector2D Hoyreb = S + FVector2D(Vb + 8, 0), Hoyreb2 = Hoyreb + FVector2D(0, H1 + 8.0); P->Panel(Hoyreb, FVector2D(Hb, H1), Farge(Bunnen), 0.0); P->Tekst(TEXT("Why people wait"), Hoyreb + FVector2D(8, 9), Farge(Gull)); P->Tekst(TEXT("Hours a day"), Hoyreb + FVector2D(Hb - 10, 9), Svak, 1.0, 1.0);
	struct FPost { FString Navn; double Tid; double Snitt; }; const auto Liste = [&](TArray<FPost>& Q, FVector2D Hj, double Hoyde, uint32 C, const TCHAR* Tomt, bool bSnitt)
	{
		Q.StableSort([](const FPost& A, const FPost& B) { return A.Tid > B.Tid; }); if (!Q.Num()) P->Tekst(Tomt, Hj + FVector2D(8, 28), Svak); const int32 Plass = FMath::FloorToInt((Hoyde - 28.0) / 18.0);
		for (int32 I = 0; I < FMath::Min(Plass, Q.Num()); ++I) { const FVector2D R3 = Hj + FVector2D(8, 25 + I * 18.0); P->Tekst(Q[I].Navn, R3 + FVector2D(0, 2), FLinearColor::White); P->Tekst(Timer(Q[I].Tid / Dager2), R3 + FVector2D(Hb - 18, 2), FLinearColor::White, 1.0, 1.0); if (bSnitt) P->Tekst(Timer(Q[I].Snitt), R3 + FVector2D(Hb - 98, 2), Svak, 1.0, 1.0); P->Flate(R3 + FVector2D(0, 14), FVector2D(Hb - 18, 2), Farge(0x3a4a78, 0.6f)); P->Flate(R3 + FVector2D(0, 14), FVector2D((Hb - 18) * Q[I].Tid / Q[0].Tid, 2), Farge(C)); }
	};
	TArray<FPost> Grunner; for (int32 G = 0; G < GRUNNER; ++G) if (const double T = static_cast<double>(D.grunn[static_cast<size_t>(G)]); T / Dager2 >= 20.0) { FString N = TEXT("Other"); for (const auto& A : Aarsaker) if (static_cast<int32>(A.G) == G) N = A.Navn; Grunner.Add(FPost{N, T, 0.0}); } Liste(Grunner, Hoyreb, H1, Tidfarge[3], TEXT("Nobody has had to wait"), false);

	P->Panel(Hoyreb2, FVector2D(Hb, H2), Farge(Bunnen), 0.0); P->Tekst(TEXT("Time spent getting there"), Hoyreb2 + FVector2D(8, 9), Farge(Gull)); P->Tekst(TEXT("Each trip"), Hoyreb2 + FVector2D(Hb - 90, 9), Svak, 1.0, 1.0); P->Tekst(TEXT("A day"), Hoyreb2 + FVector2D(Hb - 10, 9), Svak, 1.0, 1.0);
	TArray<FPost> Steder; Sinke::Vei Jordet; for (const Slag V : {Slag::Lager, Slag::Sankerhytte, Slag::Skogvokterhytte, Slag::Aaker}) { int32 Nr = 0; for (const int Id : Bygd.Alle(V)) { ++Nr; const auto I = D.sted.find(Id); if (I == D.sted.end() || !I->second.turer) continue; if (V == Slag::Aaker) { Jordet.tid += I->second.tid; Jordet.turer += I->second.turer; continue; } const Arbeidsplass* Pl = Bygd::Plassen(V); Steder.Add(FPost{FString::Printf(TEXT("%s %d"), Pl ? UTF8_TO_TCHAR(Pl->navn) : TEXT("Storage"), Nr), static_cast<double>(I->second.tid), static_cast<double>(I->second.tid) / static_cast<double>(I->second.turer)}); } }
	if (Jordet.turer) Steder.Add(FPost{TEXT("Fields"), static_cast<double>(Jordet.tid), static_cast<double>(Jordet.tid) / static_cast<double>(Jordet.turer)}); Liste(Steder, Hoyreb2, H2, Tidfarge[1], TEXT("Nobody has gone anywhere yet"), true);
}

// ------------------------------------------------ et år mot året før
void ASkog::TegnAarene(int32 Over)
{
	const FBoks M = Tallboks(); const Sammenligning Sm = Sammenlign(Bygd, Aarsvalg - 1); const FVector2D S = M.Sted + FVector2D(8, TOPPEN); const double H = M.Str.Y - TOPPEN - 8.0, Gb = M.Str.X - 16.0 - AARB - 8.0; const bool bFjor = Sm.i_fjor.til >= Sm.i_fjor.fra; P->Panel(S, FVector2D(AARB, H), Farge(Bunnen), 0.0);
	const double Kx[] = {AARB - 150.0, AARB - 80.0, AARB - 12.0}; const FString I1 = FString::Printf(TEXT("Year %d"), Sm.aar), I2 = FString::Printf(TEXT("Year %d"), Sm.aar - 1); P->Tekst(I2, S + FVector2D(Kx[0], 32), Farge(0x7fb8f5), 1.0, 1.0); P->Tekst(I1, S + FVector2D(Kx[1], 32), Farge(Gull), 1.0, 1.0); P->Tekst(TEXT("Change"), S + FVector2D(Kx[2], 32), Svak, 1.0, 1.0);
	const int32 Lengde = Sm.naa.til - Sm.naa.fra + 1; if (!Sm.ferdig) P->Tekst(FString::Printf(TEXT("The first %d %s of both"), Lengde, Lengde == 1 ? TEXT("day") : TEXT("days")), S + FVector2D(8, 32), Svak);
	for (const auto& [Nr, K] : Tallknapper())
	{
		if (Nr >= AARSTIDEN1 && Nr < AARSTIDEN1 + static_cast<int32>(UE_ARRAY_COUNT(Tidene))) { const bool bPaa = Nr - AARSTIDEN1 == Aarsvalg; P->Panel(K.Sted, K.Str, Farge(bPaa ? Gull : Over == Nr ? 0x3a4f86 : Panelfarge), 0.0); P->Tekst(Tidene[Nr - AARSTIDEN1], K.Sted + FVector2D(K.Str.X * 0.5, 4), bPaa ? Farge(Morkt) : Farge(Krem), 1.0, 0.5, !bPaa); }
		if (Nr < AARSLINJEN || Nr >= AARSLINJEN + LINJER) continue; const int32 I = Nr - AARSLINJEN; const Aarslinje& A = Aarslinjer[I]; const bool bPaa = I == Aarsrad; P->Panel(K.Sted, K.Str, bPaa ? Farge(0x3a4f86) : Farge(Panelfarge, Over == Nr ? 1.0f : 0.45f), 0.0); P->Tekst(UTF8_TO_TCHAR(A.navn), K.Sted + FVector2D(6, 3), bPaa ? FLinearColor::White : Farge(Krem));
		double Naa = 0.0, For = 0.0; const bool bNaa = Tall.aarbok.Tallet(I, Sm.naa.fra, Sm.naa.til, Naa), bFor = bFjor && Tall.aarbok.Tallet(I, Sm.i_fjor.fra, Sm.i_fjor.til, For); const auto T = [&](double V) { return A.desimal ? FString::Printf(TEXT("%.1f"), V) : FString::Printf(TEXT("%.0f"), V); }; const double X0 = S.X; P->Tekst(bFor ? T(For) : FString(TEXT("-")), FVector2D(X0 + Kx[0], K.Sted.Y + 3), bFor ? FLinearColor::White : Svak, 1.0, 1.0); P->Tekst(bNaa ? T(Naa) : FString(TEXT("-")), FVector2D(X0 + Kx[1], K.Sted.Y + 3), FLinearColor::White, 1.0, 1.0);
		if (bNaa && bFor) { const double E = Naa - For; const bool bLikt = FMath::Abs(E) < (A.desimal ? 0.05 : 0.5); P->Tekst(bLikt ? FString(TEXT("Same")) : (E > 0.0 ? TEXT("+") : TEXT("-")) + T(FMath::Abs(E)), FVector2D(X0 + Kx[2], K.Sted.Y + 3), bLikt || !A.godt ? Svak : Farge((E > 0.0) == (A.godt > 0) ? Bra : Ille), 1.0, 1.0); }
	}

	// grafen: den valgte linjen dag for dag gjennom året, det nyeste året i gull, og inntil to år før det
	const FVector2D Hoyreb = S + FVector2D(AARB + 8, 0); P->Panel(Hoyreb, FVector2D(Gb, H), Farge(Bunnen), 0.0); const int32 Valg1 = Aarslinjevises(Aarsrad) ? Aarsrad : 0; P->Tekst(UTF8_TO_TCHAR(Aarslinjer[Valg1].navn), Hoyreb + FVector2D(8, 9), Farge(Gull)); P->Tekst(TEXT("Day by day"), Hoyreb + FVector2D(Gb - 10, 9), Svak, 1.0, 1.0);
	const FBoks G{Hoyreb + FVector2D(40, 52), FVector2D(Gb - 52, H - 52 - 22)}; const double Kb = G.Str.X / AARET_ER; constexpr uint32 C[] = {Gull, Ifjor, 0x5f6e9a}; double Hoyest = 0.0; const int32 Flest = FMath::Min(3, Bygd.Aar()); const auto Dagtall = [&](int32 Aar1, int32 I, double& V) { const int32 D = Aarstiden(Bygd, Aar1, -1).fra + I; return Tall.aarbok.Tallet(Valg1, D, D, V); };
	for (int32 A = 0; A < Flest; ++A) for (int32 I = 0; I < AARET_ER; ++I) if (double V = 0.0; Dagtall(Bygd.Aar() - A, I, V)) Hoyest = FMath::Max(Hoyest, V); const double Topp = Pent(Hoyest); const auto Y = [&](double V) { return G.Sted.Y + G.Str.Y * (1.0 - FMath::Clamp(V / Topp, 0.0, 1.0)); };
	const int32 Foerste = Aarstiden(Bygd, Bygd.Aar(), -1).fra; for (int32 T = 0; T < 4; ++T) { const Dager D = Aarstiden(Bygd, Bygd.Aar(), T); if (D.til < D.fra) continue; const double Fra = (D.fra - Foerste) * Kb, B = (D.til - D.fra + 1) * Kb; if (T == 3) P->Flate(G.Sted + FVector2D(Fra, 0), FVector2D(B, G.Str.Y), Farge(0x8fc4ff, 0.10f)); if (Aarsvalg == T + 1) P->Flate(G.Sted + FVector2D(Fra + 1, G.Str.Y + 18), FVector2D(B - 2, 2), Farge(Gull)); P->Tekst(Tidene[T + 1], G.Sted + FVector2D(Fra + B * 0.5, G.Str.Y + 5), Svak, 1.0, 0.5); }
	for (int32 I = 0; I <= 2; ++I) { const double V = Topp * I / 2.0; P->Flate(FVector2D(G.Sted.X, Y(V)), FVector2D(G.Str.X, 0.7), Farge(Skille, I ? 0.45f : 0.9f)); P->Tekst(FString::Printf(TEXT("%.0f"), V), FVector2D(G.Sted.X - 5, Y(V) - 5), Svak, 1.0, 1.0); }
	const FVector2D Pek = TilFlate(Mus); const int32 Paa = Dra == EDra::Ingen && G.Har(Pek) ? FMath::Clamp(FMath::FloorToInt((Pek.X - G.Sted.X) / Kb), 0, AARET_ER - 1) : -1; if (Paa >= 0) P->Flate(G.Sted + FVector2D(Paa * Kb, 0), FVector2D(Kb, G.Str.Y), Farge(Krem, 0.10f)); double Tx = 8.0;
	for (int32 A = Flest - 1; A >= 0; --A)
	{
		const double Tykk = A ? 1.5 : 2.4; bool bFor = false; double Xf = 0.0, Yf = 0.0; for (int32 I = 0; I < AARET_ER; ++I) { double V = 0.0; if (!Dagtall(Bygd.Aar() - A, I, V)) { bFor = false; continue; } const double X1 = G.Sted.X + (I + 0.5) * Kb, Y1 = Y(V); if (bFor) for (int32 Q = 0; Q < 16; ++Q) { const double A0 = FMath::Lerp(Yf, Y1, Q / 16.0), A1 = FMath::Lerp(Yf, Y1, (Q + 1) / 16.0); P->Flate(FVector2D(Xf + (X1 - Xf) * Q / 16.0, FMath::Min(A0, A1) - Tykk * 0.5), FVector2D((X1 - Xf) / 16.0, FMath::Abs(A1 - A0) + Tykk), Farge(C[A])); } P->Flate(FVector2D(X1 - 2, Y1 - 2), FVector2D(4, 4), Farge(C[A])); bFor = true; Xf = X1; Yf = Y1; }
		FString T = FString::Printf(TEXT("Year %d"), Bygd.Aar() - A); if (Paa >= 0) { double V = 0.0; T += Dagtall(Bygd.Aar() - A, Paa, V) ? TEXT(": ") + Tall1(V) : FString(TEXT(": -")); } P->Flate(Hoyreb + FVector2D(Tx, 31), FVector2D(10, 3), Farge(C[A])); P->Tekst(T, Hoyreb + FVector2D(Tx + 15, 28), FLinearColor::White); Tx += P->Bredde(T) + 30.0;
	}
}

// ------------------------------------------------ hva folk dør av
void ASkog::TegnDoden()
{
	const FBoks M = Tallboks(); const Doeden D = Doedsfallene(Bygd, Tall.bok); const FVector2D S = M.Sted + FVector2D(8, TOPPEN); const double H = M.Str.Y - TOPPEN - 8.0, Vb = AARB, Hb = M.Str.X - 16.0 - Vb - 8.0, H1 = 196.0, H2 = H - H1 - 8.0;
	const auto Rad = [&](FVector2D Hj, double Bredden, const TCHAR* Navn, int32 N, int32 Mest, uint32 C) { const double Fra = 74.0, B = Bredden - Fra - 26.0; P->Tekst(Navn, Hj + FVector2D(0, 2), N ? FLinearColor::White : Svak); P->Flate(Hj + FVector2D(Fra, 3), FVector2D(B, 9), Farge(0x3a4a78, 0.45f)); if (N) P->Flate(Hj + FVector2D(Fra, 3), FVector2D(FMath::Max(2.0, B * N / FMath::Max(1, Mest)), 9), Farge(C)); P->Tekst(FString::FromInt(N), Hj + FVector2D(Fra + B + 22, 2), N ? FLinearColor::White : Svak, 1.0, 1.0); };

	// svaret først, så hver årsak som har hendt, den vanligste øverst
	P->Panel(S, FVector2D(Vb, H1), Farge(Bunnen), 0.0); P->Tekst(TEXT("What people die of"), S + FVector2D(8, 9), Farge(Gull)); P->Tekst(TEXT("Average age"), S + FVector2D(Vb - 10, 9), Svak, 1.0, 1.0); const int32 Mest = D.Mest();
	P->Tekst(D.antall == 1 ? FString(TEXT("One person has died here")) : FString::Printf(TEXT("%d people have died here"), D.antall) + (Mest >= 0 && D.av[static_cast<size_t>(Mest)].antall * 2 > D.antall ? FString(TEXT(". ")) + Dodene[Mest].Setning : FString()), S + FVector2D(8, 28), Farge(Krem));
	TArray<int32> Slagene; for (int32 I = 0; I < Doeden::SLAG; ++I) if (D.av[static_cast<size_t>(I)].antall) Slagene.Add(I); Slagene.StableSort([&](int32 A, int32 B) { return D.av[static_cast<size_t>(A)].antall > D.av[static_cast<size_t>(B)].antall; });
	for (int32 I = 0; I < Slagene.Num(); ++I) { const Doeden::Slag& Q = D.av[static_cast<size_t>(Slagene[I])]; const FVector2D Hj = S + FVector2D(8, 48 + I * 24.0); Rad(Hj, Vb - 94.0, Dodene[Slagene[I]].Navn, Q.antall, D.av[static_cast<size_t>(Slagene[0])].antall, Dodene[Slagene[I]].Farge); P->Tekst(Dager1(static_cast<double>(Q.alder) / Q.antall / AARET_ER).Replace(TEXT("day"), TEXT("year")), Hj + FVector2D(Vb - 18, 2), Farge(Krem), 1.0, 1.0); }

	// hvem de var, og når på året det skjedde
	const double Halv = (Vb - 8.0) * 0.5; const FVector2D S2 = S + FVector2D(0, H1 + 8.0), S3 = S2 + FVector2D(Halv + 8.0, 0); P->Panel(S2, FVector2D(Halv, H2), Farge(Bunnen), 0.0); P->Tekst(TEXT("Who they were"), S2 + FVector2D(8, 9), Farge(Gull)); P->Panel(S3, FVector2D(Halv, H2), Farge(Bunnen), 0.0); P->Tekst(TEXT("When it happened"), S3 + FVector2D(8, 9), Farge(Gull));
	for (int32 I = 0; I < Doeden::HVEM; ++I) Rad(S2 + FVector2D(8, 30 + I * 22.0), Halv - 12.0, Alderne[I], D.hvem[static_cast<size_t>(I)], *std::max_element(D.hvem.begin(), D.hvem.end()), 0x8f9cc4); for (int32 I = 0; I < 4; ++I) Rad(S3 + FVector2D(8, 30 + I * 22.0), Halv - 12.0, Tidene[I + 1], D.tid[static_cast<size_t>(I)], *std::max_element(D.tid.begin(), D.tid.end()), 0x8f9cc4);

	// til høyre: hvert år for seg, delt opp etter årsak. Er det mange år, vises de siste
	const FVector2D S4 = S + FVector2D(Vb + 8.0, 0); P->Panel(S4, FVector2D(Hb, H), Farge(Bunnen), 0.0); P->Tekst(TEXT("Year by year"), S4 + FVector2D(8, 9), Farge(Gull)); double X = 8.0; for (const int32 I : Slagene) { const double B = P->Bredde(Dodene[I].Navn) + 26.0; P->Flate(S4 + FVector2D(X, 30), FVector2D(8, 8), Farge(Dodene[I].Farge)); P->Tekst(Dodene[I].Navn, S4 + FVector2D(X + 12, 29), Svak); X += B; }
	constexpr int32 FLEST = 20; const int32 Naa1 = Bygd.Aar(), Fra1 = FMath::Max(1, Naa1 - FLEST + 1), N = Naa1 - Fra1 + 1; const FBoks G{S4 + FVector2D(30, 52), FVector2D(Hb - 42, H - 52 - 40)}; const auto Aaret = [&](int32 A) { const auto I = D.aar.find(A); return I == D.aar.end() ? std::array<int, static_cast<size_t>(Doeden::SLAG)>{} : I->second; }; const auto Sum = [&](int32 A) { int32 V = 0; for (const int Q : Aaret(A)) V += Q; return V; };
	double Hoyest = 0.0; for (int32 A = Fra1; A <= Naa1; ++A) Hoyest = FMath::Max(Hoyest, static_cast<double>(Sum(A))); const double Topp = Pent(Hoyest), Kb = FMath::Min(60.0, G.Str.X / N); for (int32 I = 0; I <= 2; ++I) { const double V = Topp * I / 2.0, Y = G.Sted.Y + G.Str.Y * (1.0 - I / 2.0); P->Flate(FVector2D(G.Sted.X, Y), FVector2D(G.Str.X, 0.7), Farge(Skille, I ? 0.45f : 0.9f)); P->Tekst(FString::Printf(TEXT("%.0f"), V), FVector2D(G.Sted.X - 5, Y - 5), Svak, 1.0, 1.0); }
	const FVector2D Pek = TilFlate(Mus); const int32 Paa = Dra == EDra::Ingen && G.Har(Pek) && Pek.X < G.Sted.X + N * Kb ? Fra1 + FMath::FloorToInt((Pek.X - G.Sted.X) / Kb) : 0;
	for (int32 A = Fra1; A <= Naa1; ++A)
	{
		const double X0 = G.Sted.X + (A - Fra1) * Kb, B = FMath::Min(26.0, Kb - 3.0); double Y = G.Sted.Y + G.Str.Y; if (A == Paa) P->Flate(FVector2D(X0, G.Sted.Y), FVector2D(Kb, G.Str.Y), Farge(Krem, 0.10f)); const auto Q = Aaret(A);
		for (int32 I = 0; I < Doeden::SLAG; ++I) if (const int V = Q[static_cast<size_t>(I)]) { const double Hoy = G.Str.Y * V / Topp; Y -= Hoy; P->Flate(FVector2D(X0 + (Kb - B) * 0.5, Y), FVector2D(B, FMath::Max(1.0, Hoy - 1.0)), Farge(Dodene[I].Farge)); }
		if (N <= 10 || (A - Fra1) % 2 == 0) P->Tekst(FString::FromInt(A), FVector2D(X0 + Kb * 0.5, G.Sted.Y + G.Str.Y + 5), A == Paa ? FLinearColor::White : Svak, 1.0, 0.5);
	}
	FString T = TEXT("Year"); if (Paa) { T = FString::Printf(TEXT("Year %d: "), Paa); const auto Q = Aaret(Paa); bool bNoe = false; for (int32 I = 0; I < Doeden::SLAG; ++I) if (Q[static_cast<size_t>(I)]) { T += FString::Printf(TEXT("%s%s %d"), bNoe ? TEXT(", ") : TEXT(""), Dodene[I].Navn, Q[static_cast<size_t>(I)]); bNoe = true; } if (!bNoe) T += TEXT("nobody died"); } P->Tekst(T, S4 + FVector2D(8, H - 16), Paa ? Farge(Krem) : Svak);
}

// ------------------------------------------------ de andre byene
int32 ASkog::Folkfoer() const { double V = 0.0; const auto& D = Tall.aarbok.Dager(); if (D.empty()) return -1; const int32 Dag1 = FMath::Max(Bygd.Dag() - AARET_ER, D.front().dag); return Tall.aarbok.Tallet(A_FOLK, Dag1, Dag1, V) ? static_cast<int32>(V) : -1; } // et år siden, eller så langt tilbake som boken går
void ASkog::TegnByene(int32 Over)
{
	const FBoks M = Tallboks(); const FVector2D S = M.Sted + FVector2D(8, TOPPEN); const double H = M.Str.Y - TOPPEN - 8.0, Gb = M.Str.X - 16.0 - BYB - 8.0; const auto L = Storst(Bygd, Tall.bybok, Folkfoer()); const auto Navn = [&](int32 By) { return By < 0 ? FString(TEXT("Your town")) : FString(UTF8_TO_TCHAR(Bygd.utland.byer[static_cast<size_t>(By)].navn.c_str())); };
	int32 Valgt1 = -1; for (const Byrad& Q : L) if (Q.by == Statistikkby) Valgt1 = Q.by; if (Valgt1 < 0) for (const Byrad& Q : L) if (Q.by >= 0) { Valgt1 = Q.by; break; } // den største, til spilleren velger selv
	P->Panel(S, FVector2D(BYB, H), Farge(Bunnen), 0.0); int32 Plass = 0; for (int32 I = 0; I < static_cast<int32>(L.size()); ++I) if (L[static_cast<size_t>(I)].by < 0) Plass = I + 1; const int32 N = static_cast<int32>(L.size());
	P->Tekst(TEXT("Biggest towns we know of"), S + FVector2D(8, 9), Farge(Gull)); P->Tekst(FString::Printf(TEXT("Yours is number %d of %d"), Plass, N), S + FVector2D(8, 28), Farge(Krem)); P->Tekst(TEXT("In a year"), S + FVector2D(BYB - 74, 28), Svak, 1.0, 1.0); P->Tekst(TEXT("Last news"), S + FVector2D(BYB - 10, 28), Svak, 1.0, 1.0);
	const double Fra = 98.0, B = BYB - 8.0 - Fra - 150.0; const int32 Synes = FMath::Min(BYRADER, N); for (int32 I = 0; I < Synes; ++I)
	{
		const Byrad& Q = L[static_cast<size_t>(I)]; const FVector2D Hj = S + FVector2D(4, 46 + I * BYRAD); const bool bVi = Q.by < 0, bPaa = !bVi && Q.by == Valgt1; P->Panel(Hj, FVector2D(BYB - 8, BYRAD - 2), bPaa ? Farge(0x3a4f86) : Farge(Panelfarge, !bVi && Over == BYEN1 + Q.by ? 1.0f : 0.45f), 0.0); P->Tekst(Navn(Q.by), Hj + FVector2D(6, 4), bVi ? Farge(Gull) : FLinearColor::White);
		P->Flate(Hj + FVector2D(Fra, 5), FVector2D(FMath::Max(2.0, B * Q.folk / FMath::Max(1, L[0].folk)), 8), Farge(bVi ? Gull : bPaa ? Ifjor : 0x5f6e9a)); P->Tekst(FString::FromInt(Q.folk), Hj + FVector2D(Fra + B + 28, 4), FLinearColor::White, 1.0, 1.0);
		P->Tekst(Q.endring ? FString::Printf(TEXT("%s%d"), Q.endring > 0 ? TEXT("+") : TEXT(""), Q.endring) : FString(Q.kjent ? TEXT("Same") : TEXT("-")), Hj + FVector2D(BYB - 78, 4), Q.endring ? Farge(Q.endring > 0 ? Bra : Ille) : Svak, 1.0, 1.0); const int32 Gammel = Bygd.Dag() - Q.dag; P->Tekst(bVi ? FString() : Gammel <= 0 ? FString(TEXT("Today")) : Dager1(Gammel), Hj + FVector2D(BYB - 14, 4), Svak, 1.0, 1.0);
	}
	if (N > Synes) P->Tekst(FString::Printf(TEXT("And %d smaller"), N - Synes), S + FVector2D(8, 48 + Synes * BYRAD), Svak);

	// grafen: bygda i gull, den valgte i blått, og de andre i grått bak. Hvert punkt er en nyhet, og mellom dem vet ingen
	const FVector2D S2 = S + FVector2D(BYB + 8, 0); P->Panel(S2, FVector2D(Gb, H), Farge(Bunnen), 0.0); P->Tekst(TEXT("People over time"), S2 + FVector2D(8, 9), Farge(Gull)); P->Tekst(TEXT("As far as we have heard"), S2 + FVector2D(Gb - 10, 9), Svak, 1.0, 1.0);
	double X1 = 8.0; for (const int32 By : {-1, Valgt1}) if (By < 0 ? X1 < 9.0 : true) { P->Flate(S2 + FVector2D(X1, 32), FVector2D(10, 3), Farge(By < 0 ? Gull : Ifjor)); P->Tekst(Navn(By), S2 + FVector2D(X1 + 15, 29), FLinearColor::White); X1 += P->Bredde(Navn(By)) + 30.0; } if (N > 2) { P->Flate(S2 + FVector2D(X1, 32), FVector2D(10, 3), Farge(0x5f6e9a)); P->Tekst(TEXT("Others"), S2 + FVector2D(X1 + 15, 29), Svak); }
	const FBoks G{S2 + FVector2D(34, 52), FVector2D(Gb - 46, H - 52 - 24)}; const auto& Egne = Tall.aarbok.Dager(); int32 D0 = Egne.empty() ? Bygd.Dag() : Egne.front().dag; double Hoyest = L[0].folk; for (const auto& [By, Q] : Tall.bybok.Alle()) { D0 = FMath::Min(D0, FMath::Max(1, Q.front().dag)); for (const auto& Z : Q) Hoyest = FMath::Max(Hoyest, static_cast<double>(Z.folk)); } for (const auto& Q : Egne) Hoyest = FMath::Max(Hoyest, static_cast<double>(Q.tall[A_FOLK]));
	const double Topp = Pent(Hoyest), Dager2 = FMath::Max(1, Bygd.Dag() - D0); const auto Xd = [&](double D) { return G.Sted.X + G.Str.X * FMath::Clamp((D - D0) / Dager2, 0.0, 1.0); }; const auto Y = [&](double V) { return G.Sted.Y + G.Str.Y * (1.0 - FMath::Clamp(V / Topp, 0.0, 1.0)); };
	for (int32 I = 0; I <= 2; ++I) { const double V = Topp * I / 2.0; P->Flate(FVector2D(G.Sted.X, Y(V)), FVector2D(G.Str.X, 0.7), Farge(Skille, I ? 0.45f : 0.9f)); P->Tekst(FString::Printf(TEXT("%.0f"), V), FVector2D(G.Sted.X - 5, Y(V) - 5), Svak, 1.0, 1.0); } P->Tekst(FString::Printf(TEXT("Day %d"), D0), G.Sted + FVector2D(0, G.Str.Y + 6), Svak); P->Tekst(TEXT("Now"), G.Sted + FVector2D(G.Str.X, G.Str.Y + 6), Svak, 1.0, 1.0);
	const auto Strek = [&](double Xa, double Ya, double Xb, double Yb, double Tykk, FLinearColor C) { const int32 Ant = FMath::Clamp(FMath::CeilToInt(FMath::Max(Xb - Xa, FMath::Abs(Yb - Ya)) / 1.5), 1, 240); for (int32 I = 0; I < Ant; ++I) { const double A0 = FMath::Lerp(Ya, Yb, static_cast<double>(I) / Ant), A1 = FMath::Lerp(Ya, Yb, static_cast<double>(I + 1) / Ant); P->Flate(FVector2D(Xa + (Xb - Xa) * I / Ant, FMath::Min(A0, A1) - Tykk * 0.5), FVector2D(FMath::Max(1.0, (Xb - Xa) / Ant), FMath::Abs(A1 - A0) + Tykk), C); } };
	const auto Byen = [&](int32 By, double Tykk, uint32 C, bool bPrikker) { const auto* Q = Tall.bybok.Finn(By); if (!Q) return; for (size_t I = 0; I < Q->size(); ++I) { const auto& Z = (*Q)[I]; if (I) Strek(Xd((*Q)[I - 1].dag), Y((*Q)[I - 1].folk), Xd(Z.dag), Y(Z.folk), Tykk, Farge(C)); if (bPrikker || Q->size() == 1) P->Flate(FVector2D(Xd(Z.dag) - 2, Y(Z.folk) - 2), FVector2D(4, 4), Farge(C)); } if (Q->back().lever) Strek(Xd(Q->back().dag), Y(Q->back().folk), Xd(Bygd.Dag()), Y(Q->back().folk), 1.0, Farge(C, 0.45f)); };
	for (const auto& [By, Q] : Tall.bybok.Alle()) if (By != Valgt1) Byen(By, 1.2, 0x5f6e9a, false); for (size_t I = 1; I < Egne.size(); ++I) Strek(Xd(Egne[I - 1].dag), Y(static_cast<double>(Egne[I - 1].tall[A_FOLK])), Xd(Egne[I].dag), Y(static_cast<double>(Egne[I].tall[A_FOLK])), 2.4, Farge(Gull)); if (Valgt1 >= 0) Byen(Valgt1, 2.0, Ifjor, true);
}
