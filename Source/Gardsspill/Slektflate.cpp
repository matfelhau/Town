// Livet til én person: slektstreet, livshistorien ved siden av, og listen over dem som er borte. Ligger i statistikken, og alt kommer fra Kjerne/Slektsbok.
// Alt man kan klikke på, kommer fra Livsknapper(), så det som tegnes og det musa treffer, alltid er det samme
#include "Tegnehjelp.h"

using namespace gard;
using namespace gard::slekt;
using namespace tegning;

namespace
{
constexpr double KORTB = 66.0, KORTH = 52.0, KORTLUFT = 4.0, LEDD = 60.0, TRETOPP = 24.0, HISTORIEB = 300.0, LINJEH = 14.0, AARB = 44.0, INNE = 80.0; // INNE: toppen av rutene, under linjen med navnet
constexpr uint32 Bunnen = 0x1f2a4e, Strek = 0x5f6e9a, Rosa = 0xff9ab8, Bra = 0x8ff0b4, Ille = 0xff8a7c;
const FLinearColor Svak = Farge(0x8f9cc4);

FString Ord(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
FString Dager(int32 N) { return FString::Printf(TEXT("%d %s"), N, N == 1 ? TEXT("day") : TEXT("days")); }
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

// Hvor hvert ansikt i treet står. Leddene uten noen i får ingen plass
TArray<ASkog::FSlektskort> ASkog::Slektskort() const
{
	TArray<FSlektskort> Ut; if (!Livssiden()) return Ut;
	const FBoks M = Tallboks(); const FVector2D H = M.Sted + FVector2D(8.0, INNE); const FVector2D Str(M.Str.X - HISTORIEB - 24.0, M.Str.Y - INNE - 8.0); const int32 Plass = FMath::Max(4, FMath::FloorToInt((Str.X - 8.0) / (KORTB + KORTLUFT)));
	const Tre T = Tall.bok.Slekten(Tallperson); TArray<TArray<int32>> Rader; Rader.SetNum(5);
	// er det for mange på en rad, vises noen om gangen, og det siste kortet blar til de neste. Tallet på det er lagret som minus antallet som ikke vises
	const auto Vindu1 = [&](const std::vector<int>& Alle, int32 Rad, int32 Hoyst) { TArray<int32> L; const int32 N = static_cast<int32>(Alle.size()); if (N <= Hoyst) { for (const int Id : Alle) L.Add(Id); return L; } const int32 Vises1 = Hoyst - 1; for (int32 I = 0; I < Vises1; ++I) L.Add(Alle[static_cast<size_t>((Slektrull[Rad] + I) % N)]); L.Add(-(N - Vises1)); return L; };
	const int32 Gift = FMath::Min(2, static_cast<int32>(T.partnere.size())); Rader[0] = Vindu1(T.besteforeldre, 0, Plass); Rader[1] = Vindu1(T.foreldre, 1, Plass); Rader[2] = Vindu1(T.sosken, 2, Plass - 1 - Gift); Rader[2].Add(Tallperson); for (int32 I = 0; I < Gift; ++I) Rader[2].Add(T.partnere[static_cast<size_t>(I)]); Rader[3] = Vindu1(T.barn, 3, Plass); Rader[4] = Vindu1(T.barnebarn, 4, Plass);
	int32 Ledd1 = 0; for (const TArray<int32>& R1 : Rader) Ledd1 += R1.Num() > 0; const double Fritt = Str.Y - TRETOPP - KORTH - (Ledd1 - 1) * LEDD, Ekstra = Ledd1 > 1 ? FMath::Min(16.0, Fritt / Ledd1) : 0.0; double Y = H.Y + TRETOPP + (Fritt - Ekstra * (Ledd1 - 1)) * 0.5;
	for (int32 Rad = 0; Rad < 5; ++Rad)
	{
		const TArray<int32>& L = Rader[Rad]; if (!L.Num()) continue; const double B = L.Num() * (KORTB + KORTLUFT) - KORTLUFT; double X = H.X + (Str.X - B) * 0.5;
		for (const int32 Id : L) { FSlektskort K; K.Id = Id; K.Ledd = Rad; K.Boks = {FVector2D(FMath::RoundToDouble(X), FMath::RoundToDouble(Y)), FVector2D(KORTB, KORTH)}; Ut.Add(K); X += KORTB + KORTLUFT; } Y += LEDD + Ekstra;
	}
	return Ut;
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
	for (const FSlektskort& K : Slektskort()) if (K.Id < 0) Ut.Add({SLEKTSBLA + K.Ledd, K.Boks}); else if (K.Id != Tallperson) Ut.Add({PERSONEN + K.Id, K.Boks});
	const TArray<FLivslinje> L = Livslinjer(); const FBoks M = Tallboks(); const int32 Fra = Livsfra(L.Num()); for (int32 I = Fra; I < FMath::Min(L.Num(), Fra + Livsplass()); ++I) if (L[I].Hvem && L[I].Hvem != Tallperson) Ut.Add({PERSONEN + L[I].Hvem, {M.Sted + FVector2D(M.Str.X - 8.0 - HISTORIEB + 4.0, INNE + 24.0 + (I - Fra) * LINJEH), FVector2D(HISTORIEB - 12.0, LINJEH)}});
}
void ASkog::Livsklikk(int32 Nr) // et ledd med flere enn det er plass til
{
	const int32 Rad = FMath::Clamp(Nr - SLEKTSBLA, 0, 4); const Tre T = Tall.bok.Slekten(Tallperson); const std::vector<int>* L[] = {&T.besteforeldre, &T.foreldre, &T.sosken, &T.barn, &T.barnebarn}; int32 Vist = 0; for (const FSlektskort& K : Slektskort()) Vist += K.Ledd == Rad && K.Id >= 0;
	if (Rad == 2) Vist -= 1 + FMath::Min(2, static_cast<int32>(T.partnere.size())); if (const int32 N = static_cast<int32>(L[Rad]->size())) Slektrull[Rad] = (Slektrull[Rad] + FMath::Max(1, Vist)) % N;
}
void ASkog::Visperson(int32 Id) { Tallperson = Id; Livsrull = 0; for (int32& N : Slektrull) N = 0; }

// Den som bor her, ser ut som i bygda. De andre har det de hadde på seg som seg selv, dempet
void ASkog::Slektsansikt(int32 Id, FVector2D H, double St)
{
	const Blad* A = Tall.bok.Finn(Id); if (!A) return; const Folk* Her = Bygd.Finn(Id); if (Her && Vis.Contains(Id)) { Ansikt(*Her, H, St, Farge(0x3f5590)); return; }
	P->Panel(H, FVector2D(St, St), Farge(0x34406a), 1.0); const FString Figur = Bygd::Deler ? P->Person(utseende::Kle(*Bygd::Deler, A->utseende, {A->kvinne, A->barn, A->gammel, 0, false, "", -1, A->Alder(Bygd.Dag())})) : Ord(A->figur); if (Figur.IsEmpty()) return;
	FFigur F = P->Finn(TEXT("f_") + Figur); F.Hjorne.X += F.Fot.X - 24.0f; F.Fot.X = 24.0f; F.Storrelse.X = 48.0f; const double Sk = St / 46.0; FStil S; S.Skala = FVector2D(Sk, Sk); S.Tone = FLinearColor(0.6f, 0.64f, 0.76f); S.Topp = A->barn ? 0.12f : 0.0f; S.Bunn = S.Topp + 0.46f; P->Figur(F, H + FVector2D(St * 0.5, St - 1.0 + (F.Fot.Y - F.Storrelse.Y * S.Bunn) * Sk), S);
}

FString ASkog::Livslengde(const Blad& A) const { return A.skjebne == Skjebne::Her ? Dager(A.Alder(Bygd.Dag())) + TEXT(" old") : (A.skjebne == Skjebne::Dod ? TEXT("Lived ") : TEXT("Left at ")) + Dager(A.Alder(Bygd.Dag())) + (A.skjebne == Skjebne::Dod ? TEXT("") : TEXT(" old")); }

void ASkog::TegnLiv(int32 Over)
{
	const Blad& A = *Bladet(); const FBoks M = Tallboks(); const FVector2D H = M.Sted + FVector2D(8.0, INNE), Str(M.Str.X - HISTORIEB - 24.0, M.Str.Y - INNE - 8.0); P->Panel(H, Str, Farge(Bunnen), 0.0); P->Tekst(TEXT("Family"), H + FVector2D(8, 7), Farge(Gull));
	const TArray<FSlektskort> Kort = Slektskort(); const auto Finn = [&](int32 Id, int32 Ledd1) -> const FSlektskort* { for (const FSlektskort& K : Kort) if (K.Id == Id && Id >= 0 && K.Ledd == Ledd1) return &K; return nullptr; }; const auto Midt = [](const FSlektskort& K) { return K.Boks.Sted.X + KORTB * 0.5; };

	// strekene: ned fra foreldrene, bortover, og ned til hvert barn. Har flere i samme ledd barn, ligger strekene i ulik høyde
	const auto Loddrett = [&](double X, double Y0, double Y1) { P->Flate(FVector2D(X - 0.75, Y0), FVector2D(1.5, Y1 - Y0), Farge(Strek)); };
	const auto Greiner = [&](double Fra, double Bunn, int32 Ledd1, const TArray<int32>& Hvem, int32 Nr) { double A0 = Fra, B0 = Fra, Topp = -1.0; for (const int32 Id : Hvem) if (const FSlektskort* K = Finn(Id, Ledd1)) { A0 = FMath::Min(A0, Midt(*K)); B0 = FMath::Max(B0, Midt(*K)); Topp = K->Boks.Sted.Y; } if (Topp < 0.0) return; const double Y = Bunn + (Topp - Bunn) * (Nr % 3 == 0 ? 0.5 : Nr % 3 == 1 ? 0.25 : 0.75); Loddrett(Fra, Bunn, Y); P->Flate(FVector2D(A0 - 0.75, Y - 0.75), FVector2D(B0 - A0 + 1.5, 1.5), Farge(Strek)); for (const int32 Id : Hvem) if (const FSlektskort* K = Finn(Id, Ledd1)) Loddrett(Midt(*K), Y, Topp); };
	const auto Foreldrene = [&](int32 Barn1, int32 Ledd1, const TArray<int32>& Hvem, int32 Nr) { const Blad* B = Tall.bok.Finn(Barn1); if (!B) return; const FSlektskort *Mo = Finn(B->mor, Ledd1), *Fa = Finn(B->far, Ledd1); if (!Mo && !Fa) return; const FSlektskort& En = Mo ? *Mo : *Fa; const bool bTo = Mo && Fa; const double X = bTo ? (Midt(*Mo) + Midt(*Fa)) * 0.5 : Midt(En), Bunn = En.Boks.Sted.Y + KORTH; if (bTo) { const double Y = En.Boks.Sted.Y + 16.0; P->Flate(FVector2D(FMath::Min(Midt(*Mo), Midt(*Fa)), Y - 0.75), FVector2D(FMath::Abs(Midt(*Mo) - Midt(*Fa)), 1.5), Farge(Strek)); Loddrett(X, Y, Bunn); } Greiner(X, Bunn, Ledd1 + 1, Hvem, Nr); };
	TArray<int32> Egen; for (const FSlektskort& K : Kort) if (K.Ledd == 2 && K.Id >= 0) { const Baand B = Tall.bok.Hva(Tallperson, K.Id); if (B == Baand::Selv || B == Baand::Sosken || B == Baand::Halvsosken) Egen.Add(K.Id); }
	Foreldrene(Tallperson, 1, Egen, 0); if (A.mor >= 0) Foreldrene(A.mor, 0, {A.mor}, 0); if (A.far >= 0) Foreldrene(A.far, 0, {A.far}, 0);
	int32 Nr1 = 0; for (const FSlektskort& K : Kort) if (K.Id >= 0 && (K.Id == Tallperson || K.Ledd == 3)) { TArray<int32> Barna; for (const FSlektskort& Q : Kort) if (Q.Ledd == K.Ledd + 1 && Q.Id >= 0) if (const Blad* B = Tall.bok.Finn(Q.Id); B && (B->mor == K.Id || B->far == K.Id)) Barna.Add(Q.Id); if (Barna.Num()) Greiner(Midt(K), K.Boks.Sted.Y + KORTH, K.Ledd + 1, Barna, K.Ledd == 3 ? Nr1++ : 0); }

	int32 Pekt1 = 0; for (const FSlektskort& K : Kort)
	{
		const FVector2D S = K.Boks.Sted; if (K.Id < 0) { P->Panel(S + FVector2D(12, 12), FVector2D(KORTB - 24, 28), Farge(Over == SLEKTSBLA + K.Ledd ? 0x3a4f86 : Panelfarge), 0.0); P->Tekst(FString::Printf(TEXT("+%d"), -K.Id), S + FVector2D(KORTB * 0.5, 21), Farge(Krem), 1.0, 0.5); continue; }
		const Blad& B = *Tall.bok.Finn(K.Id); const bool bSelv = K.Id == Tallperson, bO = Over == PERSONEN + K.Id && K.Boks.Har(TilFlate(Mus)), bHer = B.skjebne == Skjebne::Her; if (bO) Pekt1 = K.Id;
		if (bSelv) P->Panel(S - FVector2D(1.5, 1.5), K.Boks.Str + FVector2D(3, 3), Farge(Gull), 0.0); P->Panel(S, K.Boks.Str, bO ? Farge(0x3a4f86) : bSelv ? Farge(0x33457a) : Farge(bHer ? Panelfarge : 0x273255), 0.0);
		Slektsansikt(K.Id, S + FVector2D((KORTB - 26.0) * 0.5, 2), 26.0); P->Tekst(Ord(B.navn), S + FVector2D(KORTB * 0.5, 29), bSelv ? Farge(Gull) : bHer ? FLinearColor::White : Svak, 1.0, 0.5);
		P->Tekst(bHer ? Dager(B.Alder(Bygd.Dag())) : FString::Printf(TEXT("%s year %d"), B.skjebne == Skjebne::Dod ? TEXT("Died") : TEXT("Left"), Bygd.Aar(B.slutt)), S + FVector2D(KORTB * 0.5, 39), bHer ? Farge(Krem) : B.skjebne == Skjebne::Dod ? Farge(0xc98f8a) : Svak, 1.0, 0.5);
		if (K.Ledd == 2 && Tall.bok.Hva(Tallperson, K.Id) == Baand::Partner) Hjerte(S + FVector2D(-KORTLUFT * 0.5, 16), 1.2);
	}
	FString T = Tall.bok.Slekten(Tallperson).Alene() ? Ord(A.navn) + TEXT(" has no known family here") : FString(TEXT("Click a face to see that family")); if (Pekt1) { const Blad& B = *Tall.bok.Finn(Pekt1); T = Ord(B.navn) + TEXT(", ") + Ord(Slektsnavn(Tall.bok.Hva(Tallperson, Pekt1), B.kvinne)).ToLower() + TEXT(". ") + Livslengde(B) + (B.skjebne == Skjebne::Her ? FString() : TEXT(". ") + Ord(Skjebnen(B, Bygd.Aar(B.slutt)))); }
	P->Tekst(T, H + FVector2D(Str.X - 8, 7), Pekt1 ? FLinearColor::White : Svak, 1.0, 1.0);

	// livshistorien, det siste nederst
	const FVector2D R1(H.X + Str.X + 8.0, H.Y); P->Panel(R1, FVector2D(HISTORIEB, Str.Y), Farge(Bunnen), 0.0); P->Tekst(TEXT("Life story"), R1 + FVector2D(8, 7), Farge(Gull)); const TArray<FLivslinje> L = Livslinjer(); const int32 Plass = Livsplass(), Fra = Livsfra(L.Num()); if (!L.Num()) P->Tekst(TEXT("Nothing has happened yet"), R1 + FVector2D(8, 26), Svak);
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
