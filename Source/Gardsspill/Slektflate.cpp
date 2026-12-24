// Livet til én person: slektstreet, livshistorien ved siden av, og listen over dem som er borte. Ligger i statistikken, og alt kommer fra Kjerne/Slektsbok.
// Alt man kan klikke på, kommer fra Livsknapper(), så det som tegnes og det musa treffer, alltid er det samme
#include "Tegnehjelp.h"

using namespace gard;
using namespace gard::slekt;
using namespace tegning;

namespace
{
constexpr double KORTB = 70.0, KORTH = 58.0, FJES = 36.0, SOSKEN = 20.0, PARLUFT = 2.0, FAMILIER = 46.0, HISTORIEB = 300.0, LINJEH = 14.0, AARB = 44.0, INNE = 80.0; // luften mellom søsken, mellom to som er et par, og mellom to familier i samme ledd. INNE: toppen av treet, under linjen med navnet
constexpr double Treskala[] = {0.5, 0.75, 1.0, 1.5, 2.0}; constexpr int32 VANLIG = 2; // hjulet går ett hakk om gangen
constexpr uint32 Bunnen = 0x1f2a4e, Strek = 0x5f6e9a, Rosa = 0xff9ab8, Bra = 0x8ff0b4, Ille = 0xff8a7c;
const FLinearColor Svak = Farge(0x8f9cc4);

FString Ord(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
FString Dager(int32 N) { return FString::Printf(TEXT("%d %s"), N, N == 1 ? TEXT("day") : TEXT("days")); }
FString Alderen(int32 N) { const int32 A = N / (4 * AARSDAGER); return A < 1 ? Dager(N) : FString::Printf(TEXT("%d %s"), A, A == 1 ? TEXT("year") : TEXT("years")); } // en på under et år er så mange dager
uint32 Linjefarge(int32 S)
{
	using person::Minne;
	switch (S)
	{
	case Minne::Par: case Minne::Barn: case Minne::Fodt: return Rosa;
	case Minne::Venn: case Minne::Forsont: case Minne::Meglet: return Bra;
	case Minne::Uvenn: case Minne::Fiende: case Minne::Dode: case Minne::Dod: case Minne::Drepte: case Minne::Dom: case Minne::Skam: case Minne::Sverget: case Minne::Angret: return Ille;
	case Linje::Jobb: return 0x4da6ee;
	case Minne::Mester: case Minne::Talent: case Linje::Land: case Linje::Laget: case Linje::Felt: case Linje::Plantet: case Linje::Levert: return Gull;
	default: return 0x8f9cc4;
	}
}
}

const Blad* ASkog::Bladet() const { const int32 S = Tallslag(); return Tallperson && (S == TALL_FOLK || S == TALL_MINNER) ? Tall.bok.Finn(Tallperson) : nullptr; }
bool ASkog::Livssiden() const { return Bladet() && (!bPersontall || !Personen()); } // en som er borte, har ingen tall lenger

// Treet har hele flaten, eller det som er igjen når livshistorien er åpen
ASkog::FBoks ASkog::Treflate() const { const FBoks M = Tallboks(); return {M.Sted + FVector2D(8.0, INNE), FVector2D(M.Str.X - 16.0 - (bHistorie ? HISTORIEB + 8.0 : 0.0), M.Str.Y - INNE - 8.0)}; }

// Hvor hvert ansikt i treet står, også dem som er utenfor flaten nå. Leddene uten noen i får ingen plass, og er slekten stor, drar man treet i stedet for at det krymper
TArray<ASkog::FSlektskort> ASkog::Slektskort() const
{
	TArray<FSlektskort> Ut; if (!Livssiden()) return Ut;
	const Tre T = Tall.bok.Slekten(Tallperson); TArray<TArray<int32>> Rader; Rader.SetNum(5); const auto Alle = [](TArray<int32>& L, const std::vector<int>& V) { for (const int Id : V) L.Add(Id); }; const int32 Gift = static_cast<int32>(T.partnere.size());
	Alle(Rader[0], T.besteforeldre); Alle(Rader[1], T.foreldre); Alle(Rader[2], T.sosken); if (Gift > 1) Rader[2].Add(T.partnere[1]); Rader[2].Add(Tallperson); if (Gift) Rader[2].Add(T.partnere[0]); Alle(Rader[3], T.barn); Alle(Rader[4], T.barnebarn);
	const auto Luft = [&](int32 A, int32 B) // mellom to som står ved siden av hverandre
	{
		const Blad &X = *Tall.bok.Finn(A), &Y = *Tall.bok.Finn(B); if (std::find(X.partnere.begin(), X.partnere.end(), B) != X.partnere.end() || std::any_of(T.foreldre.begin(), T.foreldre.end(), [&](int Id) { const Blad& F = *Tall.bok.Finn(Id); return (F.mor == A && F.far == B) || (F.mor == B && F.far == A); })) return PARLUFT;
		return (X.mor >= 0 && X.mor == Y.mor) || (X.far >= 0 && X.far == Y.far) ? SOSKEN : FAMILIER;
	};
	const FBoks Fl = Treflate(); const FVector2D Midten = Fl.Sted + Fl.Str * 0.5; const double Z = Treskala[Trezoom]; int32 Ledd1 = 0; for (const TArray<int32>& L : Rader) Ledd1 += L.Num() > 0;
	const double Steg1 = Ledd1 > 1 ? FMath::Clamp((Fl.Str.Y - KORTH - 6.0) / (Ledd1 - 1), KORTH + 8.0, KORTH + 34.0) : 0.0, Hoyde = (Ledd1 - 1) * Steg1 + KORTH; double Y = -Hoyde * 0.5, Bredest = 0.0; FVector2D Selv = FVector2D::ZeroVector;
	for (int32 Rad = 0; Rad < 5; ++Rad)
	{
		const TArray<int32>& L = Rader[Rad]; if (!L.Num()) continue; double B = KORTB; for (int32 I = 1; I < L.Num(); ++I) B += KORTB + Luft(L[I - 1], L[I]); Bredest = FMath::Max(Bredest, B); double X = -B * 0.5;
		for (int32 I = 0; I < L.Num(); ++I) { if (I) X += KORTB + Luft(L[I - 1], L[I]); if (L[I] == Tallperson && Rad == 2) Selv = FVector2D(X + KORTB * 0.5, Y + KORTH * 0.5); FSlektskort K; K.Id = L[I]; K.Ledd = Rad; K.Boks = {FVector2D(X, Y), FVector2D(KORTB, KORTH)}; Ut.Add(K); } Y += Steg1;
	}
	// får treet plass, står det midt på. Ellers står den det gjelder midt på. Man kan dra til kanten av treet kommer midt på
	const FVector2D Fra(Bredest * Z > Fl.Str.X ? Selv.X * Z : 0.0, Hoyde * Z > Fl.Str.Y ? Selv.Y * Z : 0.0), Flyttet(FMath::Clamp(Treflytt.X - Fra.X, -Bredest * 0.5 * Z, Bredest * 0.5 * Z), FMath::Clamp(Treflytt.Y - Fra.Y, -Hoyde * 0.5 * Z, Hoyde * 0.5 * Z));
	for (FSlektskort& K : Ut) { const FVector2D S = Midten + Flyttet + K.Boks.Sted * Z; K.Boks = {FVector2D(FMath::RoundToDouble(S.X), FMath::RoundToDouble(S.Y)), K.Boks.Str * Z}; K.bSynes = K.Boks.Sted.X >= Fl.Sted.X && K.Boks.Sted.Y >= Fl.Sted.Y && K.Boks.Sted.X + K.Boks.Str.X <= Fl.Sted.X + Fl.Str.X && K.Boks.Sted.Y + K.Boks.Str.Y <= Fl.Sted.Y + Fl.Str.Y; }
	return Ut;
}
bool ASkog::Treet(FVector2D Skjerm) const { return Apent == EPanel::Tall && !bMeny && Livssiden() && Treflate().Har(TilFlate(Skjerm)); } // kan man dra her?
FVector2D ASkog::Treselv() const { for (const FSlektskort& K : Slektskort()) if (K.Id == Tallperson && K.Ledd == 2) return K.Boks.Sted; return FVector2D::ZeroVector; }
void ASkog::Flytttre(FVector2D Til) { const FVector2D Vei = Til - Treselv(); Treflytt += Vei; Treflytt += Treselv() - Til; } // Til er der den det gjelder skal stå. Det som er utenfor kanten, huskes ikke
void ASkog::Trehjul(int32 Vei) // det man peker på, blir stående under musa
{
	const int32 Ny = FMath::Clamp(Trezoom - Vei, 0, static_cast<int32>(UE_ARRAY_COUNT(Treskala)) - 1); if (Ny == Trezoom) return;
	const FVector2D Pek = TilFlate(Mus), Til = Pek + (Treselv() - Pek) * (Treskala[Ny] / Treskala[Trezoom]); Trezoom = Ny; Flytttre(Til);
}

// Livshistorien, delt i linjer som får plass i ruten. Linjene er de samme uansett hvor langt den er rullet
TArray<ASkog::FLivslinje> ASkog::Livslinjer() const
{
	TArray<FLivslinje> Ut; const Blad* A = Bladet(); if (!A) return Ut;
	for (const Linje& L : A->liv)
	{
		const std::string S = Tekst(L); if (S.empty()) continue; FLivslinje N; N.Aar = FMath::Max(1, Bygd.Aar(L.dag)); N.Farge = static_cast<int32>(Linjefarge(L.slag)); N.Hvem = L.hvem >= 0 && Tall.bok.Finn(L.hvem) ? L.hvem : 0; N.bForst = true;
		TArray<FString> Ordene; Ord(S).ParseIntoArray(Ordene, TEXT(" ")); FString T; for (const FString& O : Ordene) { const FString Ny = T.IsEmpty() ? O : T + TEXT(" ") + O; if (T.IsEmpty() || P->Bredde(Ny) <= HISTORIEB - AARB - 40.0) { T = Ny; continue; } N.Tekst = T; Ut.Add(N); N.bForst = false; T = O; } N.Tekst = T; Ut.Add(N);
	}
	return Ut;
}
int32 ASkog::Livsplass() const { return FMath::FloorToInt((Tallboks().Str.Y - INNE - 8.0 - 28.0) / LINJEH); }
int32 ASkog::Livsfra(int32 Antall) const { return FMath::Clamp(Antall - Livsplass() - Livsrull, 0, FMath::Max(0, Antall - Livsplass())); } // Livsrull er hvor langt man har rullet opp fra slutten

void ASkog::Livsknapper(TArray<FTallsted>& Ut) const
{
	const FBoks M = Tallboks(); Ut.Add({HISTORIEN, {M.Sted + FVector2D(M.Str.X - 16.0 - (bHistorie ? 40.0 : 74.0), INNE + 3.0), FVector2D(bHistorie ? 40.0 : 74.0, 18.0)}}); if (Trezoom != VANLIG || Treflytt.Size() > 1.0) Ut.Add({MIDTEN, {Treflate().Sted + FVector2D(4.0, 3.0), FVector2D(54.0, 18.0)}});
	for (const FSlektskort& K : Slektskort()) if (K.bSynes && K.Id != Tallperson) Ut.Add({PERSONEN + K.Id, K.Boks}); if (!bHistorie) return;
	const TArray<FLivslinje> L = Livslinjer(); const int32 Fra = Livsfra(L.Num()); for (int32 I = Fra; I < FMath::Min(L.Num(), Fra + Livsplass()); ++I) if (L[I].Hvem && L[I].Hvem != Tallperson) Ut.Add({PERSONEN + L[I].Hvem, {M.Sted + FVector2D(M.Str.X - 8.0 - HISTORIEB + 4.0, INNE + 24.0 + (I - Fra) * LINJEH), FVector2D(HISTORIEB - 12.0, LINJEH)}});
}
void ASkog::Livsklikk(int32 Nr) { if (Nr == HISTORIEN) bHistorie = !bHistorie; else if (Nr == MIDTEN) { Trezoom = VANLIG; Treflytt = FVector2D::ZeroVector; } }
void ASkog::Visperson(int32 Id) { Tallperson = Id; Livsrull = 0; Treflytt = FVector2D::ZeroVector; }

// Den som bor her, ser ut som i bygda. De andre har det de hadde på seg som seg selv, dempet
void ASkog::Slektsansikt(int32 Id, FVector2D H, double St)
{
	const Blad* A = Tall.bok.Finn(Id); if (!A) return; const Folk* Her = Bygd.Finn(Id); if (Her && Vis.Contains(Id)) { Ansikt(*Her, H, St, Farge(0x3f5590)); return; }
	P->Panel(H, FVector2D(St, St), Farge(0x34406a), 1.0); const FString Figur = Bygd::Deler ? P->Person(utseende::Kle(*Bygd::Deler, A->utseende, {A->kvinne, A->barn, A->gammel, 0, false, "", -1, A->Alder(Bygd.Dag())})) : Ord(A->figur); if (Figur.IsEmpty()) return;
	FFigur F = P->Finn(TEXT("f_") + Figur); F.Hjorne.X += F.Fot.X - 24.0f; F.Fot.X = 24.0f; F.Storrelse.X = 48.0f; const double Sk = St / 46.0; FStil S; S.Skala = FVector2D(Sk, Sk); S.Tone = FLinearColor(0.6f, 0.64f, 0.76f); S.Topp = A->barn ? 0.12f : 0.0f; S.Bunn = S.Topp + 0.46f; P->Figur(F, H + FVector2D(St * 0.5, St - 1.0 + (F.Fot.Y - F.Storrelse.Y * S.Bunn) * Sk), S);
}

FString ASkog::Livslengde(const Blad& A) const { const FString N = Alderen(A.Alder(Bygd.Dag())); return A.skjebne == Skjebne::Her ? N + TEXT(" old") : A.skjebne == Skjebne::Dod ? TEXT("Lived ") + N : TEXT("Left at ") + N + TEXT(" old"); }

void ASkog::TegnLiv(int32 Over)
{
	const Blad& A = *Bladet(); const FBoks M = Tallboks(), Fl = Treflate(); const double Z = Treskala[Trezoom], Fjes = FMath::RoundToDouble(FJES * Z); const int32 Skrift = FMath::Max(1, FMath::FloorToInt(Z));
	const TArray<FSlektskort> Kort = Slektskort(); const auto Finn = [&](int32 Id, int32 Ledd1) -> const FSlektskort* { for (const FSlektskort& K : Kort) if (K.Id == Id && K.Ledd == Ledd1) return &K; return nullptr; }; const auto Midt = [](const FSlektskort& K) { return K.Boks.Sted.X + K.Boks.Str.X * 0.5; }; const auto Bunn = [&](const FSlektskort& K) { return K.Boks.Sted.Y + (Z < 0.7 ? Fjes : K.Boks.Str.Y + 2.0); };

	// strekene: ned fra midt mellom foreldrene, bortover, og ned til hvert barn. De stopper ved kanten av flaten
	const auto Rett = [&](double X0, double Y0, double X1, double Y1) { const double A0 = FMath::Max(X0, Fl.Sted.X), B0 = FMath::Max(Y0, Fl.Sted.Y), A1 = FMath::Min(X1, Fl.Sted.X + Fl.Str.X), B1 = FMath::Min(Y1, Fl.Sted.Y + Fl.Str.Y); if (A1 > A0 && B1 > B0) P->Flate(FVector2D(A0, B0), FVector2D(A1 - A0, B1 - B0), Farge(Strek, 0.7f)); };
	const auto Loddrett = [&](double X, double Y0, double Y1) { Rett(X - 0.5, Y0, X + 0.5, Y1); }; const auto Vannrett = [&](double Y, double X0, double X1) { Rett(X0 - 0.5, Y - 0.5, X1 + 0.5, Y + 0.5); };
	const auto Greiner = [&](double X, double Fra, double Nede, int32 Ledd1, const TArray<int32>& Hvem, int32 Nr) // Fra er der streken begynner, og Nede er under navnene i leddet
	{
		double A0 = X, B0 = X, Topp = 0.0; for (const int32 Id : Hvem) if (const FSlektskort* K = Finn(Id, Ledd1)) { A0 = FMath::Min(A0, Midt(*K)); B0 = FMath::Max(B0, Midt(*K)); Topp = K->Boks.Sted.Y; } if (Topp == 0.0) return;
		const double Y = Nede + (Topp - Nede) * (Nr % 3 == 0 ? 0.5 : Nr % 3 == 1 ? 0.25 : 0.75); Loddrett(X, Fra, Y); Vannrett(Y, A0, B0); for (const int32 Id : Hvem) if (const FSlektskort* K = Finn(Id, Ledd1)) Loddrett(Midt(*K), Y, Topp);
	};
	const auto Barna = [&](int32 En, int32 To, int32 Ledd1) { TArray<int32> Ut; for (const FSlektskort& Q : Kort) if (Q.Ledd == Ledd1) if (const Blad& B = *Tall.bok.Finn(Q.Id); (B.mor == En && (To < 0 || B.far == To)) || (B.far == En && (To < 0 || B.mor == To))) Ut.Add(Q.Id); return Ut; };
	const auto Paret = [&](const FSlektskort& K, const FSlektskort& Q, const TArray<int32>& Hvem, int32 Nr) { const double Y = K.Boks.Sted.Y + Fjes * 0.5, X = (Midt(K) + Midt(Q)) * 0.5; Vannrett(Y, FMath::Min(Midt(K), Midt(Q)), FMath::Max(Midt(K), Midt(Q))); Greiner(X, Y, Bunn(K), K.Ledd + 1, Hvem, Nr); };
	TArray<FVector2D> Hjerter; int32 Nr1 = 0; for (int32 I = 0; I < Kort.Num(); ++I)
	{
		const FSlektskort& K = Kort[I]; const FSlektskort* Neste = I + 1 < Kort.Num() && Kort[I + 1].Ledd == K.Ledd ? &Kort[I + 1] : nullptr; const bool bPar = Neste && Neste->Boks.Sted.X - K.Boks.Sted.X < (KORTB + SOSKEN * 0.5) * Z;
		if (bPar) { Paret(K, *Neste, Barna(K.Id, Neste->Id, K.Ledd + 1), 0); if (K.bSynes && Neste->bSynes && Tall.bok.Hva(K.Id, Neste->Id) == Baand::Partner) Hjerter.Add(FVector2D((Midt(K) + Midt(*Neste)) * 0.5, K.Boks.Sted.Y + Fjes * 0.5)); }
		const bool bForrige = I && Kort[I - 1].Ledd == K.Ledd && K.Boks.Sted.X - Kort[I - 1].Boks.Sted.X < (KORTB + SOSKEN * 0.5) * Z; TArray<int32> Alene = Barna(K.Id, -1, K.Ledd + 1); if (bPar) for (const int32 Id : Barna(K.Id, Neste->Id, K.Ledd + 1)) Alene.Remove(Id); if (bForrige) for (const int32 Id : Barna(K.Id, Kort[I - 1].Id, K.Ledd + 1)) Alene.Remove(Id);
		if (Alene.Num()) Greiner(Midt(K), Bunn(K), Bunn(K), K.Ledd + 1, Alene, K.Ledd == 3 ? Nr1++ : 0); // den andre forelderen står ikke i treet
	}

	int32 Pekt1 = 0; for (const FSlektskort& K : Kort) if (K.bSynes)
	{
		const FVector2D S = K.Boks.Sted, F(Midt(K) - Fjes * 0.5, S.Y); const Blad& B = *Tall.bok.Finn(K.Id); const bool bSelv = K.Id == Tallperson, bO = Over == PERSONEN + K.Id && K.Boks.Har(TilFlate(Mus)), bHer = B.skjebne == Skjebne::Her; if (bO) Pekt1 = K.Id;
		if (bSelv || bO) P->Panel(F - FVector2D(2, 2), FVector2D(Fjes + 4, Fjes + 4), Farge(bSelv ? Gull : 0x8f9cc4), 0.0); Slektsansikt(K.Id, F, Fjes); if (Z < 0.7) continue; // så langt unna står navnet bare der man peker
		P->Tekst(Ord(B.navn), FVector2D(Midt(K), S.Y + Fjes + 3.0 * Z), bSelv ? Farge(Gull) : bHer || bO ? FLinearColor::White : Svak, Skrift, 0.5); if (Z < 1.0) continue;
		P->Tekst(bHer ? Alderen(B.Alder(Bygd.Dag())) : FString::Printf(TEXT("%s year %d"), B.skjebne == Skjebne::Dod ? TEXT("Died") : TEXT("Left"), Bygd.Aar(B.slutt)), FVector2D(Midt(K), S.Y + Fjes + 13.0 * Z), B.skjebne == Skjebne::Dod ? Farge(0xc98f8a) : Svak, Skrift, 0.5);
	}
	for (const FVector2D& S : Hjerter) Hjerte(S, FMath::Max(1.0, 1.2 * Z));
	for (const auto& [Nr, K] : Tallknapper()) if (Nr == HISTORIEN || Nr == MIDTEN) if (Nr != HISTORIEN || !bHistorie) { P->Panel(K.Sted, K.Str, Farge(Over == Nr ? 0x3a4f86 : Panelfarge), 0.0); P->Tekst(Nr == MIDTEN ? TEXT("Center") : TEXT("Life story"), K.Sted + FVector2D(K.Str.X * 0.5, 4), Over == Nr ? FLinearColor::White : Farge(Krem), 1.0, 0.5); }
	FString T; if (Tall.bok.Slekten(Tallperson).Alene()) T = Ord(A.navn) + TEXT(" has no known family here"); if (Pekt1) { const Blad& B = *Tall.bok.Finn(Pekt1); T = Ord(B.navn) + TEXT(", ") + Ord(Slektsnavn(Tall.bok.Hva(Tallperson, Pekt1), B.kvinne)).ToLower() + TEXT(". ") + Livslengde(B) + (B.skjebne == Skjebne::Her ? FString() : TEXT(". ") + Ord(Skjebnen(B, Bygd.Aar(B.slutt)))); }
	if (!T.IsEmpty()) { const FVector2D S = Fl.Sted + FVector2D(4.0, Fl.Str.Y - 18.0); P->Panel(S, FVector2D(P->Bredde(T) + 16.0, 18), Farge(Panelfarge), 0.0); P->Tekst(T, S + FVector2D(8, 4), Pekt1 ? FLinearColor::White : Svak); } if (!bHistorie) return;

	// livshistorien, det siste nederst
	const FVector2D R1(Fl.Sted.X + Fl.Str.X + 8.0, Fl.Sted.Y); P->Panel(R1, FVector2D(HISTORIEB, Fl.Str.Y), Farge(Bunnen), 0.0); P->Tekst(TEXT("Life story"), R1 + FVector2D(8, 7), Farge(Gull)); const TArray<FLivslinje> L = Livslinjer(); const int32 Plass = Livsplass(), Fra = Livsfra(L.Num()); P->Tekst(TEXT("Hide"), R1 + FVector2D(HISTORIEB - 10, 7), Over == HISTORIEN ? FLinearColor::White : Svak, 1.0, 1.0); if (!L.Num()) P->Tekst(TEXT("Nothing has happened yet"), R1 + FVector2D(8, 26), Svak);
	const FVector2D Pek = TilFlate(Mus); int32 Forrige = 0; for (int32 I = Fra; I < FMath::Min(L.Num(), Fra + Plass); ++I)
	{
		const FLivslinje& Q = L[I]; const FVector2D S = R1 + FVector2D(4, 24.0 + (I - Fra) * LINJEH); const bool bO = Q.Hvem && Over == PERSONEN + Q.Hvem && FBoks{S, FVector2D(HISTORIEB - 12.0, LINJEH)}.Har(Pek); if (bO) P->Panel(S, FVector2D(HISTORIEB - 12.0, LINJEH), Farge(0x3a4f86), 0.0);
		if (Q.bForst && Q.Aar != Forrige) { P->Tekst(FString::Printf(TEXT("Year %d"), Q.Aar), S + FVector2D(4, 2), Svak); Forrige = Q.Aar; } if (Q.bForst) P->Flate(S + FVector2D(AARB + 4, 5), FVector2D(4, 4), Farge(static_cast<uint32>(Q.Farge))); P->Tekst(Q.Tekst, S + FVector2D(AARB + 13, 2), FLinearColor::White);
	}
	if (L.Num() > Plass) { const double Hh = Plass * LINJEH; P->Flate(R1 + FVector2D(HISTORIEB - 5, 24), FVector2D(2, Hh), Farge(0x3a4a78)); P->Flate(R1 + FVector2D(HISTORIEB - 5, 24 + Hh * Fra / L.Num()), FVector2D(2, Hh * Plass / L.Num()), Svak); }
}

// Alle som er døde eller har dratt, den siste øverst
void ASkog::TegnMinner(int32 Over)
{
	const FBoks M = Tallboks(); const FVector2D H = M.Sted + FVector2D(8, 58); const double L = M.Str.X - 16.0, Radh = 24.0; const TArray<FTallrad> Rader = Tallrader(); const struct { const TCHAR* Navn; double X; } K[] = {{TEXT("Name"), 8.0}, {TEXT("What happened"), 170.0}, {TEXT("Life"), 440.0}, {TEXT("Children"), 640.0}};
	P->Panel(H, FVector2D(L, 22), Farge(Bunnen), 0.0); for (const auto& Q : K) P->Tekst(Q.Navn, H + FVector2D(Q.X, 6), Svak);
	const int32 Synes = FMath::FloorToInt((M.Str.Y - 58.0 - 34.0) / Radh), Fra = FMath::Clamp(FMath::RoundToInt(Rull / Radh), 0, FMath::Max(0, Rader.Num() - Synes));
	for (int32 I = Fra; I < FMath::Min(Rader.Num(), Fra + Synes); ++I)
	{
		const int32 Id = Rader[I].Folk; const Blad& A = *Tall.bok.Finn(Id); const FVector2D S = H + FVector2D(0, 26.0 + (I - Fra) * Radh); P->Panel(S, FVector2D(L, Radh - 2), Over == PERSONEN + Id ? Farge(0x3a4f86) : Farge(Panelfarge, I % 2 ? 0.45f : 0.7f), 0.0); Slektsansikt(Id, S + FVector2D(4, 1), 20.0);
		P->Tekst(Rader[I].Navn, S + FVector2D(30, 6), FLinearColor::White); P->Tekst(Ord(Skjebnen(A, Bygd.Aar(A.slutt))), S + FVector2D(K[1].X, 6), A.skjebne == Skjebne::Dod ? Farge(Ille) : Farge(Krem)); P->Tekst(Livslengde(A), S + FVector2D(K[2].X, 6), Farge(Krem)); if (const int32 N = static_cast<int32>(Tall.bok.Slekten(Id).barn.size())) P->Tekst(FString::FromInt(N), S + FVector2D(K[3].X, 6), FLinearColor::White);
	}
	if (Rader.Num() > Synes) { const double Hh = Synes * Radh - 2.0; P->Flate(H + FVector2D(L + 2, 26), FVector2D(2, Hh), Farge(0x3a4a78)); P->Flate(H + FVector2D(L + 2, 26 + Hh * Fra / Rader.Num()), FVector2D(2, Hh * Synes / Rader.Num()), Svak); }
}

// tegnet for familien: én øverst, og to under
void ASkog::Slektstegn(const FBoks& K, FLinearColor C) { const FVector2D S = K.Sted; P->Flate(S + FVector2D(8, 4), FVector2D(4, 4), C); P->Flate(S + FVector2D(9.5, 8), FVector2D(1, 3), C); P->Flate(S + FVector2D(5.5, 10.5), FVector2D(9, 1), C); for (const double X : {4.0, 12.0}) { P->Flate(S + FVector2D(X + 1.5, 10.5), FVector2D(1, 2), C); P->Flate(S + FVector2D(X, 12), FVector2D(4, 4), C); } }
