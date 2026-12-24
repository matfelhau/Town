// Byoversikten, siden «Now» («Chronicle» står i Kronikeflate.cpp): det som venter på et valg, folkene og humøret, forrådet til våren, det som kunne vært bedre, naboene og innflytelsen.
// Hva som skal stå der, regnes ut i Kjerne/Byoversikt.cpp. Her står plassene, tegningen og hva et klikk gjør. Siden dekker hele skjermen, og ingenting bak den får klikk
#include "Lagring.h"
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;
using Bygjor = byoversikt::Trykk; // Trykk er museknappen i ASkog

namespace
{
constexpr double TOPPH = 30.0, BANNERH = 62.0, LUFT = 7.0, KORTH = 98.0, INN = 14.0, AANDH = 66.0, VAARH = 118.0; // høydene på delene, luften mellom dem, og der teksten begynner
constexpr double RAADH = 40.0, NABOH = 36.0, HODER[] = {26.0, 22.0, 18.0, 14.0, 11.0, 9.0, 7.0}, TITTELH = 13.0, HUMORH = 44.0; // ansiktene blir mindre når det er mange
constexpr double GAMMEL = 0.5; // sekunder før tallene regnes ut på nytt
constexpr uint32 FELT = 0x222d52, RAD = 0x1a2342, LYSRAD = 0x33467a, LILLA = 0x9a7cf0, BLEK = 0xc3cbe6;
constexpr uint32 HUMORTONE[] = {0xff8a7c, 0xffd86a, 0x8ff0b4}; constexpr const TCHAR* HUMORORD[] = {TEXT("unhappy"), TEXT("fine"), TEXT("happy")};
const FLinearColor Svak = Farge(0x8f9cc4);

// et lite fjes av ni ganger ni piksler
void Fjes(UPensel& P, FVector2D H, int32 Humor)
{
	const FLinearColor M = Farge(0x10142a), C = Farge(HUMORTONE[Humor]); static const int32 Inn1[] = {2, 1, 0, 0, 0, 0, 0, 1, 2};
	for (int32 Y = 0; Y < 9; ++Y) { P.Flate(H + FVector2D(Inn1[Y], Y), FVector2D(9 - 2 * Inn1[Y], 1), M); if (Y > 0 && Y < 8) P.Flate(H + FVector2D(Inn1[Y] + 1, Y), FVector2D(7 - 2 * Inn1[Y], 1), C); }
	for (const double X : {2.0, 6.0}) P.Flate(H + FVector2D(X, 3), FVector2D(1, 1), M);
	P.Flate(H + FVector2D(3, Humor == 0 ? 5 : 6), FVector2D(3, 1), M); if (Humor != 1) for (const double X : {2.0, 6.0}) P.Flate(H + FVector2D(X, Humor == 0 ? 6 : 5), FVector2D(1, 1), M);
}
void Pil(UPensel& P, FVector2D H, const FLinearColor& C) { for (int32 I = 0; I < 4; ++I) P.Flate(H + FVector2D(I, I), FVector2D(1, 7 - 2 * I), C); }
void Krystall(UPensel& P, FVector2D M, const FLinearColor& C) { for (int32 I = -4; I <= 4; ++I) P.Flate(M + FVector2D(I, -4 + FMath::Abs(I)), FVector2D(1, 9 - 2 * FMath::Abs(I)), I < 0 ? C : Gang(C, FLinearColor(0.75f, 0.75f, 0.8f))); }
FString Kutt(UPensel& P, FString S, double Rom) { if (P.Bredde(S) <= Rom) return S; while (S.Len() && P.Bredde(S + TEXT("...")) > Rom) S.LeftChopInline(1); return S.TrimStartAndEnd() + TEXT("..."); }
void Brutt(UPensel& P, const FString& S, FVector2D H, double Rom, int32 Hoyst, const FLinearColor& C) // brutt mellom ordene, og høyst så mange linjer
{
	TArray<FString> Ordene, L; S.ParseIntoArray(Ordene, TEXT(" ")); for (const FString& O : Ordene) { const FString Ny = L.Num() ? L.Last() + TEXT(" ") + O : O; if (L.Num() && P.Bredde(Ny) <= Rom) L.Last() = Ny; else L.Add(O); }
	for (int32 I = 0; I < FMath::Min(Hoyst, L.Num()); ++I) P.Tekst(I == Hoyst - 1 && L.Num() > Hoyst ? Kutt(P, L[I] + TEXT(" ") + L[I + 1], Rom) : L[I], H + FVector2D(0, 13.0 * I), C);
}
}

const byoversikt::Oversikt& ASkog::Byen()
{
	if (FMath::Abs(Tid - Bysett) < GAMMEL) return Bytall;
	Bysett = Tid; const FForraad F = Forraad(); byoversikt::Forraad Q; Q.vinter = F.bVinter; Q.dager = F.Dager; Q.tilVinter = Bygd.DagerTilVinter(); Q.mat = F.Mat; Q.ved = F.Ved; Q.matPerDag = F.MatPerDag; Q.vedPerNatt = F.VedPerNatt; Q.manglerMat = F.ManglerMat; Q.manglerVed = F.ManglerVed;
	Bytall = byoversikt::Lag(Bygd, Q, !Kortrad()); return Bytall;
}

// ------------------------------------------------ hvor alt står. Tegningen og klikkene bruker de samme plassene
ASkog::FBoks ASkog::Byboks() const { const double B = Flatebredde(), L = FMath::Min(1100.0, B - 2 * MARG); return {FVector2D(FMath::RoundToDouble((B - L) * 0.5), MARG), FVector2D(L, 540.0 - 2 * MARG)}; }
ASkog::FByplass ASkog::Byplass()
{
	const byoversikt::Oversikt& O = Byen(); FByplass U; U.Boks = Byboks(); const FVector2D H = U.Boks.Sted; const double L = U.Boks.Str.X;
	const double Sp = FMath::FloorToDouble((L - 16.0 - 2 * LUFT) / 3.0); const auto X = [&](int32 I) { return H.X + 8.0 + I * (Sp + LUFT); };
	double Y = H.Y + TOPPH; U.Banner = {FVector2D(H.X + 8.0, Y), FVector2D(L - 16.0, BANNERH)}; Y += BANNERH + 6.0; U.Valg = Y; Y += 16.0;
	for (int32 I = 0; I < static_cast<int32>(O.kort.size()); ++I) U.Kort.Add({FVector2D(X(I), Y), FVector2D(Sp, KORTH)});
	if (U.Kort.Num()) Y += KORTH + LUFT;
	const double Hoy = H.Y + U.Boks.Str.Y - 8.0 - Y; U.Folk = {FVector2D(X(0), Y), FVector2D(Sp, Hoy)}; U.Vaar = {FVector2D(X(1), Y), FVector2D(Sp, VAARH)}; U.Bedre = {FVector2D(X(1), Y + VAARH + LUFT), FVector2D(Sp, Hoy - VAARH - LUFT)};
	U.Aand = {FVector2D(X(2), Y + Hoy - AANDH), FVector2D(Sp, AANDH)}; U.Naboer = {FVector2D(X(2), Y), FVector2D(Sp, Hoy - AANDH - LUFT)};
	const int32 Raadplass = FMath::FloorToInt((U.Bedre.Str.Y - 26.0) / (RAADH + 4.0)), Naboplass = FMath::FloorToInt((U.Naboer.Str.Y - 28.0) / NABOH);
	for (int32 I = 0; I < FMath::Min(Raadplass, static_cast<int32>(O.raad.size())); ++I) U.Raad.Add({U.Bedre.Sted + FVector2D(INN, 25.0 + I * (RAADH + 4.0)), FVector2D(Sp - INN - 10.0, RAADH)});
	for (int32 I = 0; I < FMath::Min(Naboplass, static_cast<int32>(O.naboer.size())); ++I) U.Byer.Add({U.Naboer.Sted + FVector2D(INN - 4.0, 26.0 + I * NABOH), FVector2D(Sp - INN - 4.0, NABOH - 4.0)});
	// det største ansiktet som gir plass til alle. Er de fortsatt for mange, stopper det ved kanten
	const double Rom = U.Folk.Str.Y - 24.0 - HUMORH, Bred = Sp - 2 * INN;
	for (const double S : HODER) { U.Hode = S; double Alt = 0.0; const int32 Rad1 = FMath::Max(1, FMath::FloorToInt((Bred + 3.0) / (S + 3.0))); for (const byoversikt::Gruppe& G : O.grupper) if (!G.folk.empty()) Alt += TITTELH + FMath::DivideAndRoundUp(static_cast<int32>(G.folk.size()), Rad1) * (S + 4.0) + 3.0; if (Alt <= Rom) break; }
	const int32 Rad1 = FMath::Max(1, FMath::FloorToInt((Bred + 3.0) / (U.Hode + 3.0))); double Gy = U.Folk.Sted.Y + 24.0; const double Slutt = U.Folk.Sted.Y + U.Folk.Str.Y - HUMORH;
	for (int32 G = 0; G < 3; ++G)
	{
		const int32 N = static_cast<int32>(O.grupper[G].folk.size()); U.Titler[G] = -1.0; if (!N || Gy + TITTELH > Slutt) continue; U.Titler[G] = Gy; Gy += TITTELH;
		for (int32 I = 0; I < N; ++I) { const FBoks K{FVector2D(U.Folk.Sted.X + INN + I % Rad1 * (U.Hode + 3.0), Gy + I / Rad1 * (U.Hode + 4.0)), FVector2D(U.Hode, U.Hode + 2.0)}; if (K.Sted.Y + K.Str.Y <= Slutt) U.Hoder.Add({O.grupper[G].folk[I].id, O.grupper[G].folk[I].humor, K}); }
		Gy += FMath::DivideAndRoundUp(N, Rad1) * (U.Hode + 4.0) + 3.0;
	}
	return U;
}

ASkog::FBoks ASkog::Kortknappen(const FBoks& K) { return {K.Sted + FVector2D(INN, K.Str.Y - 28.0), FVector2D(K.Str.X - 2 * INN, 20.0)}; }

// Alt som kan klikkes. Et kort klikkes på knappen, resten på hele raden
TArray<ASkog::FTallsted> ASkog::Byfelter()
{
	const byoversikt::Oversikt& O = Byen(); const FByplass U = Byplass(); TArray<FTallsted> Ut; Ut.Add({BYLUKK, Kryss(U.Boks)}); Ut.Append(Byfaner()); if (bKronike) { Kronikefelter(Ut); return Ut; } const auto Lenke = [&](const FBoks& M, const TCHAR* N) { const double L = P->Bredde(N) + 20.0; return FBoks{M.Sted + FVector2D(M.Str.X - L - 4.0, 3.0), FVector2D(L, 18.0)}; };
	Ut.Add({BYFOLK, Lenke(U.Folk, TEXT("Statistics"))}); Ut.Add({BYVAAR, Lenke(U.Vaar, TEXT("Forecast"))}); if (O.byer) Ut.Add({BYNABOER, Lenke(U.Naboer, TEXT("Towns"))}); if (!Bygd.utland.byer.empty()) Ut.Add({BYAAND, Lenke(U.Aand, TEXT("Send a sign"))});
	for (int32 I = 0; I < U.Kort.Num(); ++I) if (O.kort[I].gjor != Bygjor::Ingen) Ut.Add({BYKORT + I, Kortknappen(U.Kort[I])});
	for (int32 I = 0; I < U.Raad.Num(); ++I) if (O.raad[I].gjor != Bygjor::Ingen) Ut.Add({BYRAAD + I, U.Raad[I]});
	for (int32 I = 0; I < U.Byer.Num(); ++I) Ut.Add({BYNABO + I, U.Byer[I]});
	for (const FByhode& Q : U.Hoder) Ut.Add({BYPERSON + Q.Id, Q.Boks});
	return Ut;
}
int32 ASkog::ByfeltUnder(FVector2D Skjerm) { if (Apent != EPanel::Byen || bMeny || bKart) return -1; const FVector2D F = TilFlate(Skjerm); for (const FTallsted& Q : Byfelter()) if (Q.Boks.Har(F)) return Q.Nr; return -1; }

// ------------------------------------------------ hva et klikk gjør
void ASkog::Bytrykk(Bygjor Gjor, const byoversikt::Kort* K, const byoversikt::Raad* Q)
{
	switch (Gjor)
	{
	case Bygjor::Svar: if (K) ApneByer(K->ark, K->by); break;
	case Bygjor::Hogg: case Bygjor::Fisk: { if (Folkets(selvstyre::Omraade::Jobber)) break; std::vector<int> Ledige; for (const Folk& F : Bygd.folk) if (!F.barn && F.jobb == Jobb::Ingen) Ledige.push_back(F.id); int32 N = 0; for (const int Id : Ledige) if (K && N < K->antall) N += Bygd.GiJobb(Id, Gjor == Bygjor::Hogg ? Jobb::Hogg : Jobb::Fiske); Lyd->Spill(N ? ELyd::Kort : ELyd::Feil); Bysett = -1.0; break; } // siden blir stående, så man ser at det hjalp
	case Bygjor::Bygg: Apne(EPanel::Bygg); Byggfane = Q && Q->ikon == "hus" ? BOLIGER : Q && Q->ikon == "legehytte" ? VAKTBYGG : LAGRE; break;
	case Bygjor::Folk: Apne(EPanel::Folk); break;
	case Bygjor::Person: if (Q && Q->ikon == "r_oks") Kortfane = KORT_JOBB; if (Q) Byvalg(BYPERSON + Q->folk); break;
	case Bygjor::Byer: ApneByer(byskjerm::Ark::Byer); break;
	default: break;
	}
}

void ASkog::Byvalg(int32 Nr)
{
	if (Kronikevalg(Nr)) return; const byoversikt::Oversikt O = Byen(); // en kopi, for klikket kan endre den
	if (Nr == BYLUKK) Apne(EPanel::Ingen);
	else if (Nr == BYFOLK) Apnetall(TALL_FOLK);
	else if (Nr == BYVAAR) Apnetall(TALL_PROGNOSE);
	else if (Nr == BYNABOER) ApneByer(byskjerm::Ark::Byer);
	else if (Nr == BYAAND) Aapneaand();
	else if (Nr >= BYPERSON) { Velg(Nr - BYPERSON, false); if (const FVis* V = Vis.Find(Nr - BYPERSON)) Kameramal = V->Sted - FVector2D(0, 20); }
	else if (Nr >= BYNABO) { if (Nr - BYNABO < static_cast<int32>(O.naboer.size())) ApneByer(byskjerm::Ark::Byer, O.naboer[Nr - BYNABO].by); }
	else if (Nr >= BYRAAD) { if (Nr - BYRAAD < static_cast<int32>(O.raad.size())) Bytrykk(O.raad[Nr - BYRAAD].gjor, nullptr, &O.raad[Nr - BYRAAD]); }
	else if (Nr >= BYKORT && Nr - BYKORT < static_cast<int32>(O.kort.size())) Bytrykk(O.kort[Nr - BYKORT].gjor, &O.kort[Nr - BYKORT], nullptr);
}

// ------------------------------------------------ tegningen
void ASkog::TegnByen()
{
	const byoversikt::Oversikt& O = Byen(); const FByplass U = Byplass(); const int32 Over = Dra == EDra::Ingen && !MeldingUnder(Mus) ? ByfeltUnder(Mus) : -1; const FVector2D Bh = U.Banner.Sted, Bs = U.Banner.Str; const FString Navnet = Byens();
	P->Flate(FVector2D::ZeroVector, Vindu / Flateskala(), Farge(0x0a0e1e, 0.6f)); P->Panel(U.Boks.Sted, U.Boks.Str, Farge(Morkt), 3.0); if (bKronike) { TegnKroniken(Over); return; }
	const auto Felt = [&](const FBoks& K, uint32 C, const TCHAR* T, const TCHAR* Lenke, int32 Nr)
	{
		P->Panel(K.Sted, K.Str, Farge(FELT), 0.0); P->Flate(K.Sted + FVector2D(0, 1), FVector2D(4, K.Str.Y - 2), Farge(C)); P->Tekst(T, K.Sted + FVector2D(INN, 8), Farge(Gull));
		if (Lenke) { const FLinearColor T1 = Over == Nr ? FLinearColor::White : Svak; P->Tekst(Lenke, K.Sted + FVector2D(K.Str.X - 18.0, 8), T1, 1.0, 1.0); Pil(*P, K.Sted + FVector2D(K.Str.X - 13.0, 11), T1); }
	};

	// et bilde av bygda bak navnet: så mange hus som den har, opp til fire, og det første bålet
	{
		const bool bV = Sno > 0.5; const double Bunn = Bh.Y + Bs.Y; P->Flate(Bh, Bs, Farge(bV ? 0x8fa6c8 : 0x2a5a4a)); P->Flate(FVector2D(Bh.X, Bunn - 15.0), FVector2D(Bs.X, 15.0), Farge(bV ? 0xdce8f6 : 0x3a7a4e));
		const auto Sett = [&](const TCHAR* N, double X, double Sk) { FStil S; S.Skala = FVector2D(Sk, Sk); P->Figur(N, bV, FVector2D(Bh.X + X, Bunn - 5.0), S); };
		for (double X = Bs.X - 24.0, I = 0; X > Bs.X * 0.42; X -= 37.0, ++I) Sett(static_cast<int32>(I) % 2 ? TEXT("furu0") : TEXT("furu1"), X, static_cast<int32>(I) % 3 ? 0.42 : 0.36);
		P->Flate(Bh, Bs, Farge(bV ? 0x8fa6c8 : 0x1c3c40, 0.35f)); const int32 Hus = FMath::Min(4, O.hus); for (int32 I = 0; I < Hus; ++I) Sett(TEXT("hus"), Bs.X - 40.0 - I * 60.0, 0.4); Sett(TEXT("baal"), Bs.X - 40.0 - Hus * 60.0 + 8.0, 0.6);
		const double Stripe = FMath::RoundToDouble(Bs.X * 0.62 / 48.0); for (int32 I = 0; I < 48; ++I) P->Flate(Bh + FVector2D(Stripe * I, 0), FVector2D(Stripe, Bs.Y), Farge(Morkt, I < 18 ? 1.0f : 1.0f - (I - 17.0f) / 31.0f)); // teksten står på mørk bunn
		P->Flate(FVector2D(U.Boks.Sted.X + 3.0, U.Boks.Sted.Y + 2.0), FVector2D(U.Boks.Str.X - 6.0, TOPPH - 2.0), Farge(Morkt)); // tretoppene stopper under toppen
	}
	Paneltopp(U.Boks, TEXT("Overview"), Farge(Gull), FString(), TEXT("O"), 0.0); TegnByfaner(Over);
	P->Tekst(Navnet, Bh + FVector2D(12, 7), Farge(Gull), 2.0); P->Tekst(Ord8(O.tid), Bh + FVector2D(12, 30), Farge(Krem));
	const FString Reiser = O.paaReise ? FString::Printf(TEXT(" and %d away"), O.paaReise) : FString(); /* bytrinnet teller dem med */ P->Tekst(FString::Printf(TEXT("%d %s%s, %d %s, %d %s"), O.folk, O.folk == 1 ? TEXT("person") : TEXT("people"), *Reiser, O.hus, O.hus == 1 ? TEXT("house") : TEXT("houses"), O.senger, O.senger == 1 ? TEXT("bed") : TEXT("beds")), Bh + FVector2D(12, 44), Farge(BLEK));

	// sakene
	const int32 N = U.Kort.Num(); const FVector2D V(U.Boks.Sted.X + 12.0, U.Valg); P->Tekst(TEXT("Your choice"), V, Farge(Gull)); P->Tekst(N == 0 ? FString(TEXT("Nothing is waiting for you")) : N == 1 ? FString(TEXT("1 thing is waiting for you")) : FString::Printf(TEXT("%d things are waiting for you"), N), V + FVector2D(P->Bredde(TEXT("Your choice")) + 12.0, 0), Svak);
	for (int32 I = 0; I < N; ++I)
	{
		const byoversikt::Kort& K = O.kort[I]; const FBoks& M = U.Kort[I]; const double Rom = M.Str.X - INN - 48.0; P->Panel(M.Sted, M.Str, Farge(0x2a3862), 0.0); P->Flate(M.Sted + FVector2D(0, 1), FVector2D(4, M.Str.Y - 2), Farge(K.fare ? Rodt : Gull));
		if (!K.ikon.empty()) Ikon(Ord8(K.ikon), M.Sted + FVector2D(28, 20), K.ikon[0] == 'i' ? 1.0 : 0.6); else { P->Panel(M.Sted + FVector2D(20, 12), FVector2D(16, 16), Farge(K.fare ? Rodt : Gull), 0.0); P->Tekst(K.fare ? TEXT("!") : TEXT("?"), M.Sted + FVector2D(28, 15), K.fare ? FLinearColor::White : Farge(Morkt), 1.0, 0.5, false); }
		P->Tekst(Kutt(*P, Ord8(K.tittel), Rom), M.Sted + FVector2D(48, 8), Farge(Krem)); P->Tekst(Ord8(K.frist), M.Sted + FVector2D(48, 21), Farge(K.fare ? 0xff8a7c : Gull)); Brutt(*P, Ord8(K.tekst), M.Sted + FVector2D(INN, 38), M.Str.X - 2 * INN, K.knapp.empty() ? 4 : 2, Farge(BLEK));
		if (K.gjor == Bygjor::Ingen) continue;
		const FBoks Kn = Kortknappen(M); const bool bO = Over == BYKORT + I, bHjelp = K.gjor == Bygjor::Hogg || K.gjor == Bygjor::Fisk; P->Panel(Kn.Sted, Kn.Str, Farge(bHjelp ? bO ? 0xffdc7a : Gull : bO ? 0x4a62a4 : 0x3a4f86), 1.5); P->Tekst(Ord8(K.knapp), Kn.Sted + FVector2D(Kn.Str.X * 0.5, 5), bHjelp ? Farge(Morkt) : Farge(Krem), 1.0, 0.5, !bHjelp);
	}

	// folkene, med humøret som en strek under ansiktet. Den man peker på, står nederst med ord
	Felt(U.Folk, 0x4a5c92, TEXT("People"), TEXT("Statistics"), BYFOLK); P->Tekst(FString::FromInt(O.folk), U.Folk.Sted + FVector2D(INN + P->Bredde(TEXT("People")) + 8.0, 8), Farge(Krem));
	for (int32 G = 0; G < 3; ++G) if (U.Titler[G] >= 0.0) P->Tekst(FString::Printf(TEXT("%s  %d"), UTF8_TO_TCHAR(O.grupper[G].navn), static_cast<int32>(O.grupper[G].folk.size())), FVector2D(U.Folk.Sted.X + INN, U.Titler[G]), Svak);
	const FByhode* Pekt = nullptr;
	for (const FByhode& Q : U.Hoder) if (const Folk* A = Bygd.Finn(Q.Id)) { const bool bO = Over == BYPERSON + Q.Id; if (bO) { Pekt = &Q; P->Flate(Q.Boks.Sted - 1.0, Q.Boks.Str + 2.0, Farge(Krem)); } Ansikt(*A, Q.Boks.Sted, U.Hode, Farge(LYSRAD)); P->Flate(Q.Boks.Sted + FVector2D(0, U.Hode), FVector2D(U.Hode, 2), Farge(HUMORTONE[Q.Humor])); }
	{
		const FVector2D H(U.Folk.Sted.X + INN, U.Folk.Sted.Y + U.Folk.Str.Y - 36.0); const double Sp = (U.Folk.Str.X - 2 * INN) / 3.0;
		for (int32 I = 0; I < 3; ++I) { const int32 Hu = 2 - I; Fjes(*P, H + FVector2D(I * Sp, 3), Hu); P->Tekst(FString::Printf(TEXT("%d %s"), O.humor[Hu], HUMORORD[Hu]), H + FVector2D(I * Sp + 14.0, 1), Farge(HUMORTONE[Hu])); }
		const Folk* A = Pekt ? Bygd.Finn(Pekt->Id) : nullptr; const FYrke* Y = A ? Yrke(A->jobb) : nullptr;
		if (A) P->Tekst(Kutt(*P, FString::Printf(TEXT("%s, %s, %s"), *Ord8(A->navn), A->barn ? TEXT("child") : Y ? *FString(Y->Navn).ToLower() : TEXT("no job"), HUMORORD[Pekt->Humor]), U.Folk.Str.X - 2 * INN), H + FVector2D(0, 18), Farge(Krem));
	}

	// mat og ved gjennom vinteren, ett felt for hver dag
	Felt(U.Vaar, O.mat.nok && O.ved.nok ? Gront : Gull, TEXT("Until spring"), TEXT("Forecast"), BYVAAR);
	{
		const double X0 = U.Vaar.Sted.X + 48.0, L = U.Vaar.Str.X - 48.0 - INN, Y0 = U.Vaar.Sted.Y + 25.0; P->Tekst(O.forraad.vinter ? TEXT("Winter now") : *FString::Printf(TEXT("Winter in %d %s"), O.forraad.tilVinter, O.forraad.tilVinter == 1 ? TEXT("day") : TEXT("days")), FVector2D(X0, Y0), Farge(0xb8d4ff)); P->Tekst(TEXT("Spring"), FVector2D(X0 + L, Y0), Farge(0x8ff0b4), 1.0, 1.0);
		bVaarrom = true;
		for (int32 I = 0; I < 2; ++I)
		{
			const byoversikt::Lagerlinje& Q = I ? O.ved : O.mat; const double Y = Y0 + 16.0 + I * 36.0, D = L / FMath::Max(1, Q.av); Ikon(I ? TEXT("i_0") : TEXT("r_kurv"), FVector2D(U.Vaar.Sted.X + 28.0, Y + 8.0), I ? 1.0 : 0.6);
			for (int32 K = 0; K < Q.av; ++K) P->Flate(FVector2D(X0 + K * D, Y), FVector2D(FMath::Max(1.0, D - 2.0), 9), Farge(K < Q.klarer ? Q.nok ? Gront : Rodt : 0x10142c));
			// feltene over viser alt hvor lenge det varer, så i et smalt vindu holder det med hvor mye som mangler
			const FString Hel = Ord8(Q.tekst), T = P->Bredde(Hel) <= L ? Hel : Ord8(Q.kort); bVaarrom &= P->Bredde(T) <= L; P->Tekst(T, FVector2D(X0, Y + 13.0), Farge(Q.nok ? 0x8ff0b4 : 0xff8a7c));
		}
	}

	Felt(U.Bedre, 0x4a5c92, TEXT("Could be better"), nullptr, -1); if (O.raad.empty()) P->Tekst(TEXT("Everyone has a bed and something to do"), U.Bedre.Sted + FVector2D(INN, 27), Svak);
	for (int32 I = 0; I < U.Raad.Num(); ++I)
	{
		const byoversikt::Raad& Q = O.raad[I]; const FBoks& M = U.Raad[I]; const bool bKan = Q.gjor != Bygjor::Ingen, bO = Over == BYRAAD + I; const FVector2D Midt = M.Sted + FVector2D(22, M.Str.Y * 0.5); P->Panel(M.Sted, M.Str, Farge(bO ? LYSRAD : RAD), 0.0);
		if (const Folk* A = Q.folk >= 0 ? Bygd.Finn(Q.folk) : nullptr) Ansikt(*A, Midt - 13.0, 26.0, Farge(LYSRAD)); else if (Q.ikon == "hus" || Q.ikon == "legehytte") Ikon(Ord8(Q.ikon), Midt, 0.2); else Ikon(Ord8(Q.ikon), Midt, Q.ikon[0] == 'i' ? 1.0 : 0.6);
		const double Rom = M.Str.X - 44.0 - (bKan ? 18.0 : 6.0); P->Tekst(Kutt(*P, Ord8(Q.tittel), Rom), M.Sted + FVector2D(44, 8), Farge(Krem)); P->Tekst(Kutt(*P, Ord8(Q.linje), Rom), M.Sted + FVector2D(44, 21), Svak); if (bKan) Pil(*P, M.Sted + FVector2D(M.Str.X - 13.0, M.Str.Y * 0.5 - 3.5), bO ? FLinearColor::White : Svak);
	}

	Felt(U.Naboer, 0xf0a050, TEXT("Neighbours"), O.byer ? TEXT("Towns") : nullptr, BYNABOER); if (O.naboer.empty()) Brutt(*P, O.byer ? TEXT("We have not heard of any other towns yet. Explorers may find some.") : TEXT("There are no other towns in this land."), U.Naboer.Sted + FVector2D(INN, 27), U.Naboer.Str.X - 2 * INN, 3, Svak);
	for (int32 I = 0; I < U.Byer.Num(); ++I)
	{
		const byoversikt::Naboby& Q = O.naboer[I]; const FBoks& M = U.Byer[I]; const bool bO = Over == BYNABO + I; if (bO) P->Panel(M.Sted, M.Str, Farge(LYSRAD), 0.0); const double F = P->Bredde(Ord8(Q.forhold));
		P->Flate(M.Sted + FVector2D(4, 3), FVector2D(6, M.Str.Y - 6), Farge(Q.farge)); P->Tekst(Kutt(*P, Ord8(Q.navn), M.Str.X - F - 34.0), M.Sted + FVector2D(18, 4), Farge(Krem)); P->Tekst(Ord8(Q.sett), M.Sted + FVector2D(18, 17), Svak); P->Tekst(Ord8(Q.forhold), M.Sted + FVector2D(M.Str.X - 8.0, 10), Farge(Q.farge), 1.0, 1.0);
	}
	if (const int32 Flere1 = static_cast<int32>(O.naboer.size()) - U.Byer.Num(); Flere1 > 0) P->Tekst(FString::Printf(TEXT("+%d"), Flere1), U.Naboer.Sted + FVector2D(INN + P->Bredde(TEXT("Neighbours")) + 8.0, 8), Svak);

	// innflytelsen, og veien til panelet der man sender et tegn. Som fuglen i raden øverst kommer den med den første byen
	{
		const int32 Po = Bygd.aand.konto.poeng, Tak = innflytelse::TAK; Felt(U.Aand, LILLA, TEXT("Influence"), Bygd.utland.byer.empty() ? nullptr : TEXT("Send a sign"), BYAAND); const FVector2D H = U.Aand.Sted + FVector2D(INN, 0); const double L = U.Aand.Str.X - 2 * INN; P->Tekst(FString::Printf(TEXT("%d of %d"), Po, Tak), H + FVector2D(P->Bredde(TEXT("Influence")) + 8.0, 8), Farge(0xd8c8ff));
		const int32 Antall = 10; for (int32 I = 0; I < Antall; ++I) Krystall(*P, H + FVector2D(5.0 + I * 15.0, 32), Farge(Po * Antall >= (I + 1) * Tak ? LILLA : 0x3a4a78)); P->Tekst(Kutt(*P, TEXT("Grows daily when adults are happy"), L), H + FVector2D(0, 46), Svak);
	}
}
