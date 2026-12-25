// Krøniken, den andre siden i byoversikten: hvem bygda er til venstre, og historien år for år på pergament til høyre.
// Hva som står der, regnes ut i Kjerne/Byhistorie.cpp av det som alt lagres. Tegningen og klikkene bruker de samme plassene, og Byflate.cpp kaller dem
#include "Lagring.h"
#include "Slekttegn.h"

using namespace gard;
using namespace tegning;
using namespace slekttegn;
using EHendt = byhistorie::Slag; // Slag er tingene i bygda

namespace
{
constexpr double TOPPEN = 32.0, ROM = 7.0, HVEMH = 118.0, KJENTH = 82.0, HODEH = 26.0, FAMH = 40.0, VEIH = 27.0, KRAVH = 20.0, TRINNY = 92.0, FJESB = 32.0, BOKTITTEL = 40.0, AARH = 34.0, ENLINJE = 27.0, TOLINJER = 37.0, SMALT = 460.0; // høydene til venstre, ansiktene til slektene, og linjene i boken
constexpr double GAMMELT = 2.0; constexpr int32 FJESENE = 4, HAKK = 3; // sekunder før den lages på nytt, så mange ansikter på en linje, og så mange linjer hjulet går
constexpr uint32 FELTET = 0x222d52, LYST = 0x33467a, PEKT = 0xb08a50;
const FSmaamerke* Hendtmerke(EHendt S)
{
	switch (S)
	{
	case EHendt::Grunnlagt: case EHendt::Kom: return &Husmerke; case EHendt::Fodt: return &Fodtmerke; case EHendt::Par: return &Hjertemerke; case EHendt::Mester: return &Mestermerke; case EHendt::Drept: case EHendt::Angrep: return &Hevnmerke;
	case EHendt::Savnet: case EHendt::Dro: return &Dratt; case EHendt::Land: case EHendt::By: return &Funnmerke; case EHendt::Vennlig: return &Vennmerke; case EHendt::Krav: case EHendt::Uvennlig: return &Uvennmerke; case EHendt::Bygd: return &Jobbmerke; default: return nullptr;
	}
}
void Smaaskjold(UPensel& P, const Skjold& S, FVector2D H) // fargene til slekten, 15 ganger 17
{
	const FLinearColor F0 = Farge(Skjoldfarge[S.farge[0]]), F1 = Farge(Skjoldfarge[S.farge[1]]); const bool bDelt = S.deling == Skjold::Loddrett || S.deling == Skjold::Kors; static const int32 Inn1[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 3, 5, 6};
	for (int32 Y = 0; Y < 17; ++Y) { const double B = 15 - 2 * Inn1[Y]; P.Flate(H + FVector2D(Inn1[Y], Y), FVector2D(B, 1), Farge(0xe0a838)); if (Y < 1 || Y > 15 || B < 3) continue; const bool bNede = Y > 8; const FLinearColor V = bDelt ? S.deling == Skjold::Kors && bNede ? F1 : F0 : bNede ? F1 : F0, Hh = bDelt ? S.deling == Skjold::Kors && bNede ? F0 : F1 : V; const double Halv = 6.5 - Inn1[Y]; P.Flate(H + FVector2D(Inn1[Y] + 1, Y), FVector2D(Halv, 1), V); P.Flate(H + FVector2D(7.5, Y), FVector2D(Halv, 1), Hh); }
}
TArray<FString> Delt(const UPensel& P, const FString& S, double Rom) // høyst to linjer
{
	if (P.Bredde(S) <= Rom) return {S}; int32 K = S.Len(); while (K > 0 && (S[K - 1] != TCHAR(' ') || P.Bredde(S.Left(K - 1)) > Rom)) --K; if (K < 2) return {S};
	FString B = S.Mid(K); if (P.Bredde(B) > Rom) { while (B.Len() && P.Bredde(B + TEXT("...")) > Rom) B.LeftChopInline(1); B += TEXT("..."); } return {S.Left(K - 1), B};
}
}

// Navnet på byen så stort det får plass: på én linje, ellers på to som er så jevne som mulig
FToppnavn slekttegn::Toppnavn(const UPensel& P, const FString& N, double Rom)
{
	for (const double St : {3.0, 2.0}) if (P.Bredde(N, St) <= Rom) return {{N}, St};
	int32 Skille = 0; double Minst = P.Bredde(N); for (int32 I = 1; I < N.Len() - 1; ++I) if (N[I] == TCHAR(' ')) if (const double B = FMath::Max(P.Bredde(N.Left(I)), P.Bredde(N.Mid(I + 1))); B < Minst) { Minst = B; Skille = I; }
	const double St = Minst * 2.0 <= Rom ? 2.0 : Minst * 1.5 <= Rom ? 1.5 : 1.0; if (Skille) return {{N.Left(Skille), N.Mid(Skille + 1)}, St}; return {{N}, St};
}
FString ASkog::Byens() const { const FString N = Bynavnet(); return N.IsEmpty() ? FString(TEXT("Our town")) : N; }
const byhistorie::Historie& ASkog::Kroniken() { if (Kronikesett < 0.0 || FMath::Abs(Tid - Kronikesett) >= GAMMELT) { Kronikesett = Tid; Kronikebok = byhistorie::Lag(Bygd, Tall); } return Kronikebok; }

// ------------------------------------------------ hvor alt står
ASkog::FKronikeplass ASkog::Kronikeplass()
{
	FKronikeplass U; const FBoks M = Byplass().Boks; const double B = FMath::Min(322.0, FMath::FloorToDouble(M.Str.X * 0.36)), X = M.Sted.X + 8.0, Y = M.Sted.Y + TOPPEN, H = M.Str.Y - TOPPEN - 8.0;
	U.Hvem = {FVector2D(X, Y), FVector2D(B, HVEMH)}; U.Kjent = {FVector2D(X, Y + HVEMH + ROM), FVector2D(B, KJENTH)}; const double Ys = HVEMH + KJENTH + 2.0 * ROM; const int32 Krav = static_cast<int32>(Kroniken().neste.size()); const double Vh = Krav ? VEIH + Krav * KRAVH : 0.0;
	U.Slekter = {FVector2D(X, Y + Ys), FVector2D(B, H - Ys - (Krav ? Vh + ROM : 0.0))}; U.Vei = {FVector2D(X, Y + H - Vh), FVector2D(B, Vh)}; U.Bok = {FVector2D(X + B + ROM, Y), FVector2D(M.Str.X - 16.0 - B - ROM, H)};
	const int32 N = FMath::Min(static_cast<int32>(Kroniken().familier.size()), FMath::FloorToInt((U.Slekter.Str.Y - HODEH - 4.0) / FAMH)); for (int32 I = 0; I < N; ++I) U.Familier.Add({U.Slekter.Sted + FVector2D(6.0, HODEH + I * FAMH), FVector2D(B - 12.0, FAMH - 3.0)});
	return U;
}

// Linjene som får plass fra og med nummer Fra. Overskriftene er også linjer
TArray<ASkog::FKronikerad> ASkog::Kronikerader(int32 Fra)
{
	TArray<FKronikerad> Ut; const auto& H = Kroniken(); const FBoks M = Kronikeplass().Bok; const double Nede = M.Sted.Y + M.Str.Y - 8.0, Inn = M.Str.X < SMALT ? 0.0 : 52.0; double Y = M.Sted.Y + BOKTITTEL; int32 Nr = 0;
	for (int32 A = 0; A < static_cast<int32>(H.aar.size()); ++A)
	{
		const auto& Hendt = H.aar[static_cast<size_t>(A)].hendt; const int32 N = static_cast<int32>(Hendt.size()); if (Nr + N < Fra) { Nr += N + 1; continue; }
		for (int32 L = -1; L < N; ++L, ++Nr)
		{
			if (Nr < Fra) continue; FKronikerad Q; Q.Aar = A; Q.Linje = L; double Hoy = AARH;
			if (L >= 0) { const auto& E = Hendt[static_cast<size_t>(L)]; const int32 F = FMath::Min(FJESENE, static_cast<int32>(E.hvem.size())); Q.Tekst = Delt(*P, Ord(E.tekst), M.Str.X - 28.0 - Inn - 80.0 - (F ? 14.0 + F * 30.0 : 6.0)); Hoy = Q.Tekst.Num() > 1 ? TOLINJER : ENLINJE; }
			else if (Ut.Num()) Y += 6.0;
			if (Y + Hoy > Nede) return Ut; Q.Boks = {FVector2D(M.Sted.X + 14.0 + Inn, Y), FVector2D(M.Str.X - 28.0 - Inn, Hoy)}; Ut.Add(Q); Y += Hoy;
		}
	}
	return Ut;
}
int32 ASkog::Kronikemaks() // der den siste linjen så vidt er med
{
	int32 Alle = 0; for (const auto& A : Kroniken().aar) Alle += 1 + static_cast<int32>(A.hendt.size());
	int32 Lav = 0, Hoy = FMath::Max(0, Alle - 1); while (Lav < Hoy) { const int32 K = (Lav + Hoy) / 2; if (K + Kronikerader(K).Num() >= Alle) Hoy = K; else Lav = K + 1; } return Lav;
}

TArray<ASkog::FTallsted> ASkog::Byfaner() const
{
	TArray<FTallsted> Ut; const FBoks M = Byboks(); double X = M.Sted.X + 12.0 + P->Bredde(TEXT("Overview")) + 14.0;
	const auto Fane = [&](int32 Nr, const TCHAR* T) { const double B = P->Bredde(T) + 18.0; Ut.Add({Nr, {FVector2D(X, M.Sted.Y + 5.0), FVector2D(B, 20.0)}}); X += B + 4.0; }; Fane(BYNAA, TEXT("Now")); if (Raadsreglene()) Fane(BYRAADET, TEXT("Council")); Fane(BYKRONIKE, TEXT("Chronicle")); return Ut;
}
void ASkog::Kronikefelter(TArray<FTallsted>& Ut)
{
	const FKronikeplass U = Kronikeplass(); const auto& H = Kroniken(); const double L = P->Bredde(TEXT("Family")) + 20.0; if (!H.familier.empty()) Ut.Add({BYSLEKT, {U.Slekter.Sted + FVector2D(U.Slekter.Str.X - L - 4.0, 3.0), FVector2D(L, 18.0)}});
	for (int32 I = 0; I < U.Familier.Num(); ++I)
	{
		const FBoks& M = U.Familier[I]; const auto& Her = H.familier[static_cast<size_t>(I)].her; const int32 N = FMath::Min(3, static_cast<int32>(Her.size())); const double Til = M.Str.X - 4.0 - N * (FJESB + 3.0);
		for (int32 K = 0; K < N; ++K) Ut.Add({BYPERSON + Her[static_cast<size_t>(K)], {M.Sted + FVector2D(Til + K * (FJESB + 3.0), 2.0), FVector2D(FJESB, FJESB)}}); Ut.Add({BYFAMILIE + I, {M.Sted, FVector2D(Til - 1.0, M.Str.Y)}});
	}
	for (const FKronikerad& R1 : Kronikerader(FMath::Min(Kronikerull, Kronikemaks()))) if (R1.Linje >= 0)
	{
		const auto& Hvem = H.aar[static_cast<size_t>(R1.Aar)].hendt[static_cast<size_t>(R1.Linje)].hvem; const int32 N = FMath::Min(FJESENE, static_cast<int32>(Hvem.size())); for (int32 K = 0; K < N; ++K) Ut.Add({BYPERSON + Hvem[static_cast<size_t>(K)], Ansiktet(R1.Boks, N - 1 - K)});
	}
}

// ------------------------------------------------ hva et klikk og hjulet gjør
void ASkog::Apneliv(int32 Id, bool bLivet) { if (!Tall.bok.Finn(Id)) return; bPersontall = false; Apne(EPanel::Tall); Tallfane = Tallside = 0; Tallknapp(PERSONEN + Id); bHistorie = bLivet; }
bool ASkog::Kronikevalg(int32 Nr)
{
	if (Nr == BYNAA || Nr == BYKRONIKE) { if (Nr == BYKRONIKE && !bKronike) { Kronikesett = -1.0; Kronikerull = MAX_int32; } bKronike = Nr == BYKRONIKE; return true; } // den åpner ved det siste som har hendt
	if (!bKronike || Nr == BYLUKK) return false; const auto& F = Kroniken().familier;
	if (Nr >= BYPERSON) Apneliv(Nr - BYPERSON, true); else if (Nr == BYSLEKT && !F.empty()) Apneliv(F[0].stamfar, false); else if (Nr >= BYFAMILIE && Nr - BYFAMILIE < static_cast<int32>(F.size())) Apneliv(F[static_cast<size_t>(Nr - BYFAMILIE)].stamfar, false);
	return true;
}
void ASkog::Kronikehjul(int32 Vei) { if (!bKronike) return; const int32 Mest = Kronikemaks(); Kronikerull = FMath::Clamp(FMath::Min(Kronikerull, Mest) + Vei * HAKK, 0, Mest); }

// ------------------------------------------------ tegningen
void ASkog::TegnByfaner(int32 Over)
{
	for (const auto& [Nr, K] : Byfaner()) { const bool bPaa = Nr == (Raadet() ? BYRAADET : bKronike ? BYKRONIKE : BYNAA), bO = Over == Nr; P->Panel(K.Sted, K.Str, Farge(bPaa ? Gull : bO ? 0x3a4f86 : Panelfarge), 0.0); P->Tekst(Nr == BYNAA ? TEXT("Now") : Nr == BYRAADET ? TEXT("Council") : TEXT("Chronicle"), K.Sted + FVector2D(K.Str.X * 0.5, 5), bPaa ? Farge(Morkt) : Farge(Krem), 1.0, 0.5, !bPaa); }
}

void ASkog::TegnKroniken(int32 Over)
{
	const auto& H = Kroniken(); const FKronikeplass U = Kronikeplass(); const FVector2D Pek = TilFlate(Mus); const FString Navnet = Byens(); Paneltopp(Byplass().Boks, TEXT("Overview"), Farge(Gull), FString(), TEXT("O"), 0.0); TegnByfaner(Over);
	const auto Felt = [&](const FBoks& K, const TCHAR* T) { P->Panel(K.Sted, K.Str, Farge(FELTET), 0.0); if (T) P->Tekst(T, K.Sted + FVector2D(10, 8), Farge(Gull)); };

	// hvem bygda er
	Felt(U.Hvem, nullptr); Skjoldet(H.vaapen, U.Hvem.Sted + FVector2D(40, 13));
	{
		const double X = 82.0, Rom = U.Hvem.Str.X - X - 8.0; const FToppnavn T1 = Toppnavn(*P, Navnet, Rom); const FVector2D S = U.Hvem.Sted + FVector2D(X, 0); const double Y1 = T1.Linjer.Num() > 1 ? 18.0 - 5.0 * T1.Str : 30.0 - 5.0 * T1.Str; for (int32 I = 0; I < T1.Linjer.Num(); ++I) P->Tekst(T1.Linjer[I], S + FVector2D(0, Y1 + I * 11.0 * T1.Str), Farge(Gull), T1.Str); const double Y2 = T1.Linjer.Num() > 1 ? 55.0 : 52.0;
		int32 Her = 0; for (const Folk* F : Bosatte(Bygd)) Her += F != nullptr; P->Tekst(Dager(H.dager) + TEXT(" old"), S + FVector2D(0, Y2), Farge(Krem)); P->Tekst(FString::Printf(TEXT("%d %s"), Her, Her == 1 ? TEXT("person") : TEXT("people")), S + FVector2D(0, Y2 + 14.0), Svak);
		double Tx = U.Hvem.Sted.X + 10.0; for (int32 I = 0; I < static_cast<int32>(bytrinn::Trinn::Antall); ++I) // trinnene fra leir til storby
		{
			const FString T = Ord(bytrinn::Navn(static_cast<bytrinn::Trinn>(I))); const double B = P->Bredde(T) + 16.0; const FVector2D H1(Tx, U.Hvem.Sted.Y + TRINNY); P->Panel(H1, FVector2D(B, 18), Farge(I == H.trinn ? Gull : I < H.trinn ? 0x3a4f86 : 0x1a2342), 0.0); P->Tekst(T, H1 + FVector2D(B * 0.5, 4), I == H.trinn ? Farge(Morkt) : I < H.trinn ? Farge(Krem) : Farge(0x5a668c), 1.0, 0.5, I != H.trinn); Tx += B + 5.0;
		}
	}
	Felt(U.Kjent, TEXT("Known for")); if (H.kjent.empty()) P->Tekst(TEXT("Nothing yet"), U.Kjent.Sted + FVector2D(30, 27), Svak);
	for (int32 I = 0; I < static_cast<int32>(H.kjent.size()); ++I) { const auto& K = H.kjent[static_cast<size_t>(I)]; const FVector2D S = U.Kjent.Sted + FVector2D(17, 32.0 + I * 17.0); if (const FSmaamerke* Tegnet = Hendtmerke(K.slag)) Tegnmerke(*P, *Tegnet, S); P->Tekst(Ord(K.tekst), S + FVector2D(13, -5), K.slag == EHendt::Drept ? Farge(Ille) : Farge(Krem)); }

	// slektene, med de tre eldste som bor her
	Felt(U.Slekter, TEXT("Families")); if (H.familier.empty()) P->Tekst(TEXT("No families yet"), U.Slekter.Sted + FVector2D(10, 28), Svak); else { const FLinearColor C = Over == BYSLEKT ? FLinearColor::White : Svak; const FVector2D S = U.Slekter.Sted + FVector2D(U.Slekter.Str.X - 18.0, 8); P->Tekst(TEXT("Family"), S, C, 1.0, 1.0); for (int32 I = 0; I < 4; ++I) P->Flate(S + FVector2D(5 + I, 3 + I), FVector2D(1, 7 - 2 * I), C); }
	for (int32 I = 0; I < U.Familier.Num(); ++I)
	{
		const auto& F = H.familier[static_cast<size_t>(I)]; const FBoks& M = U.Familier[I]; if (Over == BYFAMILIE + I) P->Panel(M.Sted, M.Str, Farge(LYST), 0.0); if (const Blad* A = Tall.bok.Finn(F.stamfar)) Smaaskjold(*P, Vaapen(*A), M.Sted + FVector2D(6, 10));
		const int32 N = static_cast<int32>(F.her.size()); P->Tekst(Ord(F.navn) + TEXT("'s family"), M.Sted + FVector2D(30, 7), Farge(Krem)); P->Tekst(FString::Printf(TEXT("%d people"), N), M.Sted + FVector2D(30, 20), Svak);
	}
	const TArray<FTallsted> Steder = Byfelter(); for (const auto& [Nr, K] : Steder) if (Nr >= BYPERSON && K.Sted.X < U.Bok.Sted.X) { if (Over == Nr && K.Har(Pek)) P->Flate(K.Sted - 1.0, K.Str + 2.0, Farge(Krem)); Slektsansikt(Nr - BYPERSON, K.Sted, FJESB); }

	// veien til neste trinn
	if (!H.neste.empty())
	{
		Felt(U.Vei, nullptr); const FString Nytt = Ord(bytrinn::Navn(static_cast<bytrinn::Trinn>(H.trinn + 1))); P->Tekst(TEXT("To become a ") + Nytt, U.Vei.Sted + FVector2D(10, 8), Farge(Gull)); if (H.morgener) P->Tekst(FString::Printf(TEXT("%d more %s"), H.morgener, H.morgener == 1 ? TEXT("morning") : TEXT("mornings")), U.Vei.Sted + FVector2D(U.Vei.Str.X - 10.0, 8), Farge(0x8ff0b4), 1.0, 1.0);
		for (int32 I = 0; I < static_cast<int32>(H.neste.size()); ++I)
		{
			const auto& K = H.neste[static_cast<size_t>(I)]; const FVector2D S = U.Vei.Sted + FVector2D(10, VEIH - 3.0 + I * KRAVH); const double L = U.Vei.Str.X - 20.0; const bool bNok = K.har >= K.av; P->Tekst(Ord(K.navn), S, Farge(Krem));
			P->Tekst(bNok ? FString(TEXT("Done")) : FString::Printf(TEXT("%d of %d"), K.har, K.av), S + FVector2D(L, 0), bNok ? Farge(0x8ff0b4) : Farge(Krem), 1.0, 1.0); P->Flate(S + FVector2D(0, 12), FVector2D(L, 4), Farge(0x10142c)); P->Flate(S + FVector2D(0, 12), FVector2D(L * K.har / K.av, 4), Farge(bNok ? Gront : Gull));
		}
	}

	// historien
	const FBoks& M = U.Bok; const double Inn = M.Str.X < SMALT ? 0.0 : 52.0; Pergament(*P, M.Sted, M.Str); { const FString T = TEXT("The story of ") + Navnet; P->Tekst(T, M.Sted + FVector2D(18, P->Bredde(T, 2.0) > M.Str.X - 36.0 ? 16 : 12), Farge(Blekk), P->Bredde(T, 2.0) > M.Str.X - 36.0 ? 1.0 : 2.0, 0.0, false); }
	const int32 Mest = Kronikemaks(), Fra = FMath::Min(Kronikerull, Mest); const TArray<FKronikerad> Linjene = Kronikerader(Fra);
	for (int32 I = 0; I < Linjene.Num(); ++I)
	{
		const FKronikerad& R1 = Linjene[I]; const auto& A = H.aar[static_cast<size_t>(R1.Aar)]; const FVector2D S = R1.Boks.Sted, Stor = R1.Boks.Str; const bool bHode = R1.Linje < 0; if (!I || bHode) { if (I || bHode) P->Flate(FVector2D(M.Sted.X + 14.0, S.Y - 1.0), FVector2D(M.Str.X - 28.0, 1), Farge(Blekkstrek, 0.6f)); if (Inn > 0.0 || bHode) P->Tekst(FString::Printf(TEXT("Year %d"), A.aar), FVector2D(M.Sted.X + 16.0, S.Y + (bHode ? 13.0 : 8.0)), Farge(Blekkrod), 1.0, 0.0, false); }
		if (bHode) { P->Tekst(Ord(A.tittel), FVector2D(S.X + (Inn > 0.0 ? 0.0 : 52.0), S.Y + 7.0), Farge(Blekkrod), 2.0, 0.0, false); continue; }
		const auto& E = A.hendt[static_cast<size_t>(R1.Linje)]; const double Y = S.Y + Stor.Y * 0.5; const bool bTid = !I || Linjene[I - 1].Linje < 0 || A.hendt[static_cast<size_t>(R1.Linje - 1)].tid != E.tid; if (I && Linjene[I - 1].Linje >= 0) P->Flate(S, FVector2D(Stor.X, 0.5), Farge(Blekksvak, 0.4f));
		if (bTid) P->Tekst(Tidsnavn[E.tid], FVector2D(S.X, Y - 5.0), Farge(Tidsfarge[E.tid]), 1.0, 0.0, false);
		const FVector2D Midt(S.X + 63.0, Y); if (E.slag == EHendt::Dod) Blekkors(*P, Midt); else if (const FSmaamerke* Tegnet = Hendtmerke(E.slag)) Tegnmerke(*P, *Tegnet, Midt); else P->Flate(Midt - 1.5, FVector2D(3, 3), Farge(Blekksvak));
		const bool bTo = R1.Tekst.Num() > 1; for (int32 K = 0; K < R1.Tekst.Num(); ++K) P->Tekst(R1.Tekst[K], FVector2D(S.X + 80.0, Y - (bTo ? 11.5 : 5.0) + K * 12.0), Farge(E.slag == EHendt::Drept ? Blekkrod : Blekk), 1.0, 0.0, false);
	}
	for (const auto& [Nr, K] : Steder) if (Nr >= BYPERSON && K.Sted.X > U.Bok.Sted.X) { if (Over == Nr && K.Har(Pek)) P->Flate(K.Sted, K.Str, Farge(PEKT, 0.35f)); Slektsfigur(Nr - BYPERSON, K, 1.0, 4.0); }
	if (Mest) { int32 Alle = 0; for (const auto& A : H.aar) Alle += 1 + static_cast<int32>(A.hendt.size()); const double Hr = M.Str.Y - BOKTITTEL - 12.0, Del = static_cast<double>(Linjene.Num()) / Alle; const FVector2D S = M.Sted + FVector2D(M.Str.X - 9.0, BOKTITTEL); P->Flate(S, FVector2D(2, Hr), Farge(Blekksvak, 0.35f)); P->Flate(S + FVector2D(0, (Hr - Hr * Del) * Fra / Mest), FVector2D(2, Hr * Del), Farge(Blekkstrek, 0.8f)); }
}
