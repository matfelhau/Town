// Slekten til én person: våpenskjoldet, én rad for hvert ledd, livshistorien ved siden av, og listen over dem som er borte. Ligger i statistikken, og alt kommer fra Kjerne/Slektsbok.
// Alt man kan klikke på, kommer fra Livsknapper(), så det som tegnes og det musa treffer, alltid er det samme
#include "Tegnehjelp.h"
#include <set>
#include <string_view>

using namespace gard;
using namespace gard::slekt;
using namespace tegning;

namespace
{
constexpr double KORTB = 52.0, KORTH = 65.0, RADH = 79.0, FJES = 46.0, FLATEX = 128.0, FLATEY = 124.0, SIDEKANT = 20.0, HISTORIEB = 300.0, LINJEH = 14.0, AARB = 44.0, HISTORIEY = 74.0; // målene i vanlig zoom. FLATEX er bredden på navnene på leddene, FLATEY toppen av den første raden, og HISTORIEY der linjene i livshistorien begynner
constexpr double Treskala[] = {0.5, 0.75, 1.0, 1.5, 2.0}; constexpr int32 VANLIG = 2; // hjulet går ett hakk om gangen
constexpr uint32 Bunnen = 0x1f2a4e, Radfarge = 0x202b4f, Stamme = 0xe8c050, Rosa = 0xff9ab8, Bra = 0x8ff0b4, Ille = 0xff8a7c;
const FLinearColor Svak = Farge(0x8f9cc4);
constexpr uint32 Grenfarge[] = {0xf09a4a, 0x4da6ee, 0xb58af0, 0x3fc9a0, 0xf0788a}; // én for hver gren av slekten
uint32 Grenen(int32 G) { return G ? Grenfarge[(G - 1) % UE_ARRAY_COUNT(Grenfarge)] : Stamme; }

// Små merker, tegnet piksel for piksel. X er omrisset, a hovedfargen og b den andre
struct FSmaamerke { const char* Rad[9]; uint32 X, A, B; };
const FSmaamerke Dodsmerke = {{"..XXX..", "..XaX..", "XXXaXXX", "XaaaaaX", "XXXaXXX", "..XaX..", "..XaX..", "..XaX..", "..XXX.."}, 0x10142a, 0xb4bfd2, 0}, Dratt = {{"...XX...", "...XaX..", "XXXXaaX.", "XaaaaaaX", "XXXXaaX.", "...XaX..", "...XX..."}, 0x10142a, 0xd8a878, 0};
const FSmaamerke Mestermerke = {{"....X....", "...XaX...", "XXXXaXXXX", "XaaaaaaaX", ".XaaaaaX.", "..XaaaX..", ".XaaXaaX.", ".XaXXXaX.", ".XX...XX."}, 0x2a1a10, 0xffd24a, 0}, Husmerke = {{"....X....", "...XaX...", "..XaaaX..", ".XaaaaaX.", "XXaaaaaXX", ".XabbbaX.", ".XabXbaX.", ".XabXbaX.", ".XXXXXXX."}, 0x2a1a10, 0xe8c050, 0x8a5a2c};
// det som kan stå på et våpenskjold, i samme rekkefølge som Skjold::Tegnet
const FSmaamerke Skjoldmerker[] =
{
	{{".........", "...XXX..X", ".XXaaaXXa", "XaXaaaaaa", "XaaaabaXa", ".XXaaaXXa", "...XXX..X"}, 0x10142a, 0xfff0c8, 0xd8b878},
	{{"...XXX...", "..XaaaX..", ".XaaaaaX.", ".XaaabaX.", "XaabaaaaX", "XaaaaabaX", ".XXXbXXX.", "...XbX...", "...XXX..."}, 0x10142a, 0xfff0c8, 0xd8b878},
	{{"..XXXXX..", ".XaaaabX.", "XaaaaabX.", "XaaaXXbX.", ".XXX.XbX.", ".....XbX.", ".....XbX.", ".....XbX.", ".....XXX."}, 0x10142a, 0xfff0c8, 0xd8b878},
	{{"XXXXXXXXX", "XaaaaaaaX", "XaaaaaaaX", "XXXXbXXXX", "...XbX...", "...XbX...", "...XbX...", "...XbX...", "...XXX..."}, 0x10142a, 0xfff0c8, 0xd8b878},
	{{"....X....", ".X.XaX.X.", "XaXXaXXaX", ".XaXbXaX.", "XaXXbXXaX", ".XaXbXaX.", "..XXbXX..", "...XbX...", "...XXX..."}, 0x10142a, 0xfff0c8, 0xd8b878},
	{{"...XaX...", ".XX.X.XX.", ".XXaaaXX.", "X.aabaa.X", "aXabbbaXa", "X.aabaa.X", ".XXaaaXX.", ".XX.X.XX.", "...XaX..."}, 0x10142a, 0xfff0c8, 0xd8b878},
	{{"..XXXX...", ".XaaX....", "XaaX.....", "XaaX.....", "XaaaX..XX", "XaaaaXXaX", ".XaaaaaX.", "..XXaXX..", "....X...."}, 0x10142a, 0xfff0c8, 0xd8b878},
	{{"....X....", "...XaX...", "...XaX...", "..XaaaX..", ".XXabaXX.", ".XabbbaX.", "XabbbbbaX", "XbbbbbbbX", "XXXXXXXXX"}, 0x10142a, 0xfff0c8, 0xd8b878},
};
static_assert(UE_ARRAY_COUNT(Skjoldmerker) == Skjold::TEGN); static_assert(Dynasti::KORT == 100);
constexpr uint32 Skjoldfarge[] = {0xa03a4c, 0x2f66a0, 0x2f8058, 0x7e4aa6, 0xb07a24, 0x1f8a94, 0x262b40, 0xb8552e}; static_assert(UE_ARRAY_COUNT(Skjoldfarge) == Skjold::FARGER);
void Tegnmerke(UPensel& P, const FSmaamerke& M, FVector2D Midt, double St = 1.0)
{
	int32 H = 0, B = 0; for (const char* Rad : M.Rad) if (Rad) { ++H; B = FMath::Max(B, static_cast<int32>(std::string_view(Rad).size())); }
	const FVector2D S(FMath::RoundToDouble(Midt.X - B * St * 0.5), FMath::RoundToDouble(Midt.Y - H * St * 0.5));
	for (int32 Y = 0; Y < H; ++Y) for (int32 X = 0; M.Rad[Y][X];) { const char C = M.Rad[Y][X]; int32 L = 1; while (M.Rad[Y][X + L] == C) ++L; if (C != '.') P.Flate(S + FVector2D(X, Y) * St, FVector2D(L, 1) * St, Farge(C == 'X' ? M.X : C == 'a' ? M.A : M.B)); X += L; }
}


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

bool ASkog::Stortre() const { return Apent == EPanel::Tall && !bMeny && Livssiden(); }

// Slekten som vises. Klikker man på noen i den, blir den stående. Ellers er det slekten til den man åpnet
int32 ASkog::Slektsrot() const { return Slektrot && Tall.bok.Finn(Slektrot) ? Slektrot : Tall.bok.Stamfar(Tallperson); }
const Dynasti& ASkog::Slekta() const { const FIntVector N(Slektsrot(), static_cast<int32>(Bygd.tikk), static_cast<int32>(Tall.bok.Alle().size())); if (N != Slektsnokkel) { Slektsnokkel = N; Slektsbilde = Tall.bok.Slekta(N.X); } return Slektsbilde; }

// Radene har hele bredden, eller det som er igjen når livshistorien er åpen
ASkog::FBoks ASkog::Treflate() const { const FVector2D V = Vindu / Flateskala(); return {FVector2D(FLATEX, FLATEY), FVector2D(V.X - FLATEX - SIDEKANT - (bHistorie ? HISTORIEB + 8.0 : 0.0), V.Y - FLATEY - SIDEKANT)}; }
ASkog::FBoks ASkog::Livsboks() const { const FBoks F = Treflate(); return {FVector2D(F.Sted.X + F.Str.X + 8.0, F.Sted.Y), FVector2D(HISTORIEB, F.Str.Y)}; }

// Stedet i treet som er midt på flaten. Får treet plass, står det midt på og øverst. Ellers stopper det ved kantene
FVector2D ASkog::Treutsnitt() const
{
	const Dynasti& D = Slekta(); const FVector2D Halv = Treflate().Str * (0.5 / Treskala[Trezoom]); const double En = KORTB / Dynasti::KORT, V = D.venstre * En - 10.0, H = D.hoyre * En + 10.0, N = D.ledd * RADH;
	return FVector2D(H - V <= Halv.X * 2.0 ? (V + H) * 0.5 : FMath::Clamp(Treflytt.X, V + Halv.X, H - Halv.X), N <= Halv.Y * 2.0 + 2.0 ? Halv.Y : FMath::Clamp(Treflytt.Y, Halv.Y, N - Halv.Y));
}

// Hvor hvert ansikt i slekten står, også dem som er utenfor flaten nå. Er slekten stor, drar man treet i stedet for at det krymper
TArray<ASkog::FSlektskort> ASkog::Slektskort() const
{
	TArray<FSlektskort> Ut; if (!Livssiden()) return Ut; const FBoks Fl = Treflate(); const double Z = Treskala[Trezoom]; const FVector2D Fra = Fl.Sted + Fl.Str * 0.5 - Treutsnitt() * Z;
	for (const Dynasti::Plass& Q : Slekta().folk) { FSlektskort K; K.Id = Q.id; K.Ledd = Q.ledd; K.Gren = Q.gren; K.Make = Q.make; const FVector2D S = Fra + FVector2D(Q.x * KORTB / Dynasti::KORT - KORTB * 0.5, Q.ledd * RADH + 4.0) * Z; K.Boks = {FVector2D(FMath::RoundToDouble(S.X), FMath::RoundToDouble(S.Y)), FVector2D(KORTB, KORTH) * Z}; K.bSynes = K.Boks.Treffer(Fl); Ut.Add(K); }
	return Ut;
}
bool ASkog::Treet(FVector2D Skjerm) const { return Stortre() && Treflate().Har(TilFlate(Skjerm)); } // kan man dra her?
FVector2D ASkog::Treselv() const { for (const FSlektskort& K : Slektskort()) if (K.Id == Tallperson) return K.Boks.Sted; return FVector2D::ZeroVector; }
void ASkog::Flytttre(FVector2D Vei) { Treflytt = Treutsnitt() - Vei / Treskala[Trezoom]; Treflytt = Treutsnitt(); } // det som er utenfor kanten, huskes ikke
void ASkog::Trehjul(int32 Vei) // det man peker på, blir stående under musa
{
	const int32 Ny = FMath::Clamp(Trezoom - Vei, 0, static_cast<int32>(UE_ARRAY_COUNT(Treskala)) - 1); const FBoks Fl = Treflate(); const FVector2D Pek = TilFlate(Mus) - Fl.Sted - Fl.Str * 0.5, Her = Treutsnitt() + Pek / Treskala[Trezoom]; Trezoom = Ny; Treflytt = Her - Pek / Treskala[Ny]; Treflytt = Treutsnitt();
}
void ASkog::Sentrer() // en liten slekt vises større, og i en stor står den det gjelder midt på
{
	const Dynasti& D = Slekta(); const FVector2D Fl = Treflate().Str; Trezoom = VANLIG; for (int32 I = VANLIG + 1; I < static_cast<int32>(UE_ARRAY_COUNT(Treskala)); ++I) if (((D.hoyre - D.venstre) * KORTB / Dynasti::KORT + 20.0) * Treskala[I] <= Fl.X && D.ledd * RADH * Treskala[I] <= Fl.Y + 2.0) Trezoom = I;
	if (const int32 I = D.Finn(Tallperson); I >= 0) Treflytt = FVector2D(D.folk[static_cast<size_t>(I)].x * KORTB / Dynasti::KORT, (D.folk[static_cast<size_t>(I)].ledd + 0.5) * RADH);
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
int32 ASkog::Livsplass() const { return FMath::FloorToInt((Livsboks().Str.Y - HISTORIEY - 4.0) / LINJEH); }
int32 ASkog::Livsfra(int32 Antall) const { return FMath::Clamp(Antall - Livsplass() - Livsrull, 0, FMath::Max(0, Antall - Livsplass())); } // Livsrull er hvor langt man har rullet opp fra slutten

// Det slekten er kjent for. Bare det boken vet, og de levende først
TArray<ASkog::FKjent> ASkog::Kjente() const
{
	struct FEn { int32 Id; bool bHer; int32 Antall; FString Tekst; }; TArray<FEn> Alle; for (const Dynasti::Plass& Q : Slekta().folk)
	{
		if (Alle.ContainsByPredicate([&](const FEn& E) { return E.Id == Q.id; })) continue; const Blad& A = *Tall.bok.Finn(Q.id); int32 Antall = 0; const Linje* Siste = nullptr; for (const Linje& L : A.liv) if (L.slag == person::Minne::Mester) { ++Antall; Siste = &L; } if (!Siste) continue;
		const FYrke* Yr = Yrke(static_cast<Jobb>(Siste->tall)); Alle.Add(FEn{Q.id, A.skjebne == Skjebne::Her, Antall, Yr ? TEXT("Master ") + FString(Yr->Navn).ToLower() : Ord(Tekst(*Siste))});
	}
	Alle.StableSort([](const FEn& A, const FEn& B) { return A.bHer != B.bHer ? A.bHer : A.Antall > B.Antall; }); TArray<FKjent> Ut; const int32 Plass = FMath::Min(4, FMath::FloorToInt((Flatebredde() - 424.0 - SIDEKANT - 8.0) / 126.0)); for (int32 I = 0; I < FMath::Min(Plass, Alle.Num()); ++I) Ut.Add(FKjent{Alle[I].Id, Alle[I].Tekst}); return Ut;
}
ASkog::FBoks ASkog::Kjentboks(int32 I) const { return {FVector2D(Flatebredde() - SIDEKANT - 4.0 - (Kjente().Num() - I) * 126.0, 52.0), FVector2D(124.0, 56.0)}; }

void ASkog::Livsknapper(TArray<FTallsted>& Ut) const
{
	double X = 24.0 + P->Bredde(TEXT("Family")) + 18.0; const auto Knapp1 = [&](int32 Nr, const TCHAR* Navn) { const double B = P->Bredde(Navn) + 20.0; Ut.Add({Nr, {FVector2D(X, 20.0), FVector2D(B, 18.0)}}); X += B + 4.0; };
	Knapp1(MIDTEN, TEXT("Tree")); Knapp1(HISTORIEN, TEXT("Life story")); if (!Tall.bok.Borte().empty()) Knapp1(MINNET, TEXT("Remembered")); Knapp1(TILBAKE, TEXT("All people")); Ut.Add({LUKK, {FVector2D(Flatebredde() - 38.0, 20.0), FVector2D(18.0, 18.0)}});
	{ const int32 N = Kjente().Num(); const TArray<FKjent> Q = Kjente(); for (int32 I = 0; I < N; ++I) Ut.Add({PERSONEN + Q[I].Id, Kjentboks(I)}); }
	if (bHistorie)
	{
		const FBoks R1 = Livsboks(); double Kx = R1.Sted.X + 8.0; const auto Knapp2 = [&](int32 Nr, const TCHAR* Navn) { const double B = P->Bredde(Navn) + 14.0; Ut.Add({Nr, {FVector2D(Kx, R1.Sted.Y + 46.0), FVector2D(B, 18.0)}}); Kx += B + 4.0; };
		if (Personen()) { Knapp2(PERSONTALL, TEXT("In numbers")); Knapp2(VISDEM, TEXT("Show in town")); } if (Tall.bok.Stamfar(Tallperson) != Slektsrot()) Knapp2(EGNE, TEXT("Own family"));
		const TArray<FLivslinje> L = Livslinjer(); const int32 Fra = Livsfra(L.Num()); for (int32 I = Fra; I < FMath::Min(L.Num(), Fra + Livsplass()); ++I) if (L[I].Hvem && L[I].Hvem != Tallperson) Ut.Add({PERSONEN + L[I].Hvem, {R1.Sted + FVector2D(4.0, HISTORIEY + (I - Fra) * LINJEH), FVector2D(HISTORIEB - 12.0, LINJEH)}});
	}
	// bare den delen av kortet som synes, kan klikkes
	const FBoks Fl = Treflate(); for (const FSlektskort& K : Slektskort()) if (K.bSynes) { const FVector2D A(FMath::Max(K.Boks.Sted.X, Fl.Sted.X), FMath::Max(K.Boks.Sted.Y, Fl.Sted.Y)), B(FMath::Min(K.Boks.Sted.X + K.Boks.Str.X, Fl.Sted.X + Fl.Str.X), FMath::Min(K.Boks.Sted.Y + K.Boks.Str.Y, Fl.Sted.Y + Fl.Str.Y)); Ut.Add({PERSONEN + K.Id, {A, B - A}}); }
}
void ASkog::Livsklikk(int32 Nr)
{
	if (Nr == HISTORIEN) { const FVector2D For = Treselv(); bHistorie = true; if (!Treflate().Har(For + FVector2D(KORTB, KORTH) * 0.5 * Treskala[Trezoom])) Sentrer(); } else if (Nr == MIDTEN) { bHistorie = false; Sentrer(); } else if (Nr == EGNE) { Slektrot = Tall.bok.Stamfar(Tallperson); Sentrer(); }
	else if (Nr == MINNET) { Tallperson = 0; for (int32 F = 0; F < 5; ++F) for (int32 I = 0; I < 12; ++I) if (Tallslag() != TALL_MINNER) { Tallfane = F; Tallside = I; } }
}
void ASkog::Visperson(int32 Id)
{
	const bool bSamme = Livssiden() && Slekta().Finn(Id) >= 0; Slektrot = bSamme ? Slektsrot() : Tall.bok.Stamfar(Id); Tallperson = Id; Livsrull = 0; if (!bSamme) { Sentrer(); return; }
	// er den man klikket på, delvis utenfor eller bak livshistorien, flyttes treet akkurat så langt som det trengs
	const FBoks Fl = Treflate(), K{Treselv(), FVector2D(KORTB, KORTH) * Treskala[Trezoom]}; const auto Inn = [](double A, double L, double F, double N) { return A < F + 6.0 ? F + 6.0 - A : A + L > F + N - 6.0 ? F + N - 6.0 - A - L : 0.0; }; Flytttre(FVector2D(Inn(K.Sted.X, K.Str.X, Fl.Sted.X, Fl.Str.X), Inn(K.Sted.Y, K.Str.Y, Fl.Sted.Y, Fl.Str.Y)));
}

// Den som bor her, ser ut som i bygda. De andre har det de hadde på seg som seg selv, dempet
void ASkog::Slektsansikt(int32 Id, FVector2D H, double St, bool bBunn)
{
	const Blad* A = Tall.bok.Finn(Id); if (!A) return; const FVis* V = Bygd.Finn(Id) ? Vis.Find(Id) : nullptr; const bool bHer = A->skjebne == Skjebne::Her; if (bBunn) P->Panel(H, FVector2D(St, St), Farge(bHer ? 0x3f5590 : 0x34406a), 1.0);
	const FString Figur = V && !V->Figur.IsEmpty() ? V->Figur : Bygd::Deler ? P->Person(utseende::Kle(*Bygd::Deler, A->utseende, {A->kvinne, A->barn, A->gammel, 0, false, "", -1, A->Alder(Bygd.Dag())})) : Ord(A->figur); if (Figur.IsEmpty()) return;
	FFigur F = P->Finn(TEXT("f_") + Figur); F.Hjorne.X += F.Fot.X - 24.0f; F.Fot.X = 24.0f; F.Storrelse.X = 48.0f; const double Sk = St / 46.0; FStil S; S.Skala = FVector2D(Sk, Sk); if (!bHer) S.Tone = FLinearColor(0.42f, 0.46f, 0.58f); S.Topp = A->barn ? 0.12f : 0.0f; S.Bunn = S.Topp + (bBunn ? 0.46f : 0.6f); // uten bunn er det plass til skuldrene også
	 P->Figur(F, H + FVector2D(St * 0.5, St - 1.0 + (F.Fot.Y - F.Storrelse.Y * S.Bunn) * Sk), S);
}

FString ASkog::Livslengde(const Blad& A) const { const FString N = Alderen(A.Alder(Bygd.Dag())); return A.skjebne == Skjebne::Her ? N + TEXT(" old") : A.skjebne == Skjebne::Dod ? TEXT("Lived ") + N : TEXT("Left at ") + N + TEXT(" old"); }

// Skjoldet: gullkant, to farger delt på en av fire måter, to tegn, og huset øverst for dem som grunnla bygda. Topp er midt på øverst
void ASkog::Skjoldet(const Skjold& S, FVector2D Topp)
{
	constexpr double B = 56.0, H = 66.0; const auto Lag = [&](double Inn, const auto& Tegn) // én rad om gangen, der like rader slås sammen
	{
		const auto Halv = [&](double Y) { const double V = (Y - Inn + 0.25) / (H - 2.0 * Inn); return FMath::RoundToDouble((B * 0.5 - Inn) * (V < 0.45 ? 1.0 : FMath::Sqrt(FMath::Max(0.0, 1.0 - (V - 0.45) * (V - 0.45) / 0.3025))) * 2.0) * 0.5; };
		for (double Y = Inn; Y < H - Inn;) { const double L = Halv(Y); double N = 0.5; while (Y + N < H - Inn && Halv(Y + N) == L) N += 0.5; if (L > 0.0) Tegn(Y, N, L); Y += N; }
	};
	const auto Ett = [&](double Inn, uint32 F) { Lag(Inn, [&](double Y, double N, double L) { P->Flate(Topp + FVector2D(-L, Y), FVector2D(L * 2.0, N), Farge(F)); }); };
	Ett(0.0, 0x0e1022); Ett(1.0, 0xe0a838); Ett(4.0, 0x0e1022); const FLinearColor F0 = Farge(Skjoldfarge[S.farge[0]]), F1 = Farge(Skjoldfarge[S.farge[1]]); const double Oppe = S.topp ? 21.0 : 5.0, Midt = S.topp ? 40.0 : 33.0;
	const auto Bit = [&](double Y0, double Y1, double X0, double X1, const FLinearColor& F) { if (Y1 > Y0 && X1 > X0) P->Flate(Topp + FVector2D(X0, Y0), FVector2D(X1 - X0, Y1 - Y0), F); };
	Lag(5.0, [&](double Y, double N, double L)
	{
		if (S.deling == Skjold::Skraa) { for (double Q = Y; Q < Y + N; Q += 1.0) { const double Yn = FMath::Min(Q + 1.0, Y + N), X = FMath::Clamp((Midt - Q) * 1.1, -L, L); Bit(Q, Yn, -L, X, F0); Bit(Q, Yn, X, L, F1); } return; }
		if (S.deling == Skjold::Loddrett) { Bit(Y, Y + N, -L, 0.0, F0); Bit(Y, Y + N, 0.0, L, F1); return; }
		const double Deler = FMath::Clamp(Midt, Y, Y + N); const bool bKors = S.deling == Skjold::Kors; Bit(Y, Deler, -L, bKors ? 0.0 : L, F0); Bit(Deler, Y + N, -L, bKors ? 0.0 : L, F1); if (bKors) { Bit(Y, Deler, 0.0, L, F1); Bit(Deler, Y + N, 0.0, L, F0); }
	});
	if (S.topp) { P->Flate(Topp + FVector2D(-23, 5), FVector2D(46, 15), Farge(0xf4e6c0)); P->Flate(Topp + FVector2D(-23, 20), FVector2D(46, 1), Farge(0x0e1022)); Tegnmerke(*P, Husmerke, Topp + FVector2D(0, 12.5)); }
	const FSmaamerke &A = Skjoldmerker[S.tegn[0]], &C = Skjoldmerker[S.tegn[1]]; const double Y0 = (Oppe + Midt) * 0.5, St = S.topp ? 1.0 : 2.0; // uten huset er det plass til store tegn
	if (S.deling == Skjold::Loddrett) { Tegnmerke(*P, A, Topp + FVector2D(-11.5, Midt - 5.0), 2.0); Tegnmerke(*P, C, Topp + FVector2D(11.5, Midt - 5.0), 2.0); } else if (S.deling == Skjold::Vannrett) { Tegnmerke(*P, A, Topp + FVector2D(0, Y0), St); Tegnmerke(*P, C, Topp + FVector2D(0, Midt + 5.0 + 5.0 * St), St); }
	else if (S.deling == Skjold::Skraa) { Tegnmerke(*P, A, Topp + FVector2D(-13.0, Y0 + 2.0), St); Tegnmerke(*P, C, Topp + FVector2D(8.0, Midt + 7.0), St); } else { Tegnmerke(*P, A, Topp + FVector2D(-11.5, Y0 + 1.0)); Tegnmerke(*P, C, Topp + FVector2D(11.5, Y0 + 1.0)); Tegnmerke(*P, C, Topp + FVector2D(-9.5, Midt + 8.0)); Tegnmerke(*P, A, Topp + FVector2D(9.5, Midt + 8.0)); }
}

// Hele skjermen: radene og kortene først, så det som ligger over kantene av dem
void ASkog::TegnLiv(int32 Over)
{
	const Dynasti& D = Slekta(); const Blad &A = *Bladet(), &Rot = *Tall.bok.Finn(D.stamfar); const FBoks Fl = Treflate(); const FVector2D Alt = Vindu / Flateskala(), Pek = TilFlate(Mus); const double Z = Treskala[Trezoom], Kanten = Fl.Sted.X + Fl.Str.X, Nede = Fl.Sted.Y + Fl.Str.Y, Rad0 = Fl.Sted.Y + Fl.Str.Y * 0.5 - Treutsnitt().Y * Z; const int32 Skrift = FMath::Max(1, FMath::FloorToInt(Z));
	const TArray<FSlektskort> Kort = Slektskort(); const auto Midt = [](const FSlektskort& K) { return K.Boks.Sted.X + K.Boks.Str.X * 0.5; }; const auto Rad = [&](int32 I) { return FMath::RoundToDouble(Rad0 + I * RADH * Z); };
	P->Flate(FVector2D::ZeroVector, Alt, Farge(Morkt)); for (int32 I = 0; I < D.ledd; ++I) if (Rad(I) < Nede && Rad(I + 1) > Fl.Sted.Y) P->Flate(FVector2D(SIDEKANT, Rad(I)), FVector2D(Kanten - SIDEKANT, Rad(I + 1) - Rad(I) - 3.0), Farge(Radfarge));

	// strekene: ned fra midt mellom foreldrene, bortover rett over neste rad, og ned til hvert barn
	const auto Strek = [&](double X0, double Y0, double X1, double Y1, uint32 F) { const double A0 = FMath::Max(X0, Fl.Sted.X), B0 = FMath::Max(Y0, Fl.Sted.Y), A1 = FMath::Min(X1, Kanten), B1 = FMath::Min(Y1, Nede); if (A1 > A0 && B1 > B0) P->Flate(FVector2D(A0, B0), FVector2D(A1 - A0, B1 - B0), Farge(F)); }; const double Tykk = Z < 1.0 ? 1.0 : 1.5;
	for (size_t I = 0; I < D.barn.size();)
	{
		size_t Til = I; while (Til < D.barn.size() && D.barn[Til].fra == D.barn[I].fra && D.barn[Til].med == D.barn[I].med) ++Til; if (Til == I) ++Til; const FSlektskort& F = Kort[D.barn[I].fra]; const int32 Nr = D.barn[I].med < 0 ? 0 : D.barn[I].med - D.barn[I].fra - 1; const uint32 C = Grenen(F.Gren);
		const double X = D.barn[I].med < 0 ? Midt(F) : Kort[D.barn[I].med].Boks.Sted.X - (Dynasti::PAR - Dynasti::KORT) * 0.005 * KORTB * Z, Bunn = F.Boks.Sted.Y + F.Boks.Str.Y - Z, Topp = Kort[D.barn[I].til].Boks.Sted.Y, Y = Topp - (4.0 + Nr % 3 * 3.0) * Z; double X0 = X, X1 = X;
		if (Topp >= Fl.Sted.Y && Bunn <= Nede) { for (size_t Q = I; Q < Til; ++Q) { const double M = Midt(Kort[D.barn[Q].til]); X0 = FMath::Min(X0, M); X1 = FMath::Max(X1, M); Strek(M - Tykk * 0.5, Y, M + Tykk * 0.5, Topp + 1.0, C); } Strek(X - Tykk * 0.5, Bunn, X + Tykk * 0.5, Y, C); Strek(X0 - Tykk * 0.5, Y - Tykk * 0.5, X1 + Tykk * 0.5, Y + Tykk * 0.5, C); } I = Til;
	}

	const auto Kantet = [&](FVector2D H, FVector2D St, const FLinearColor& F) { P->Flate(H + FVector2D(1, 0), St - FVector2D(2, 0), F); P->Flate(H + FVector2D(0, 1), St - FVector2D(0, 2), F); }; // hjørnene er tatt av
	int32 Pekt1 = 0; for (const FSlektskort& K : Kort) if (K.bSynes)
	{
		const FVector2D S = K.Boks.Sted, St = K.Boks.Str; const Blad& B = *Tall.bok.Finn(K.Id); const bool bSelv = K.Id == Tallperson, bO = Over == PERSONEN + K.Id && K.Boks.Har(Pek), bHer = B.skjebne == Skjebne::Her; if (bO) Pekt1 = K.Id;
		if (bSelv || bO) Kantet(S - FVector2D(2, 2), St + FVector2D(4, 4), Farge(bSelv ? Gull : 0x8f9cc4)); Kantet(S, St, Farge(0x10142c)); P->Flate(S + FVector2D(1, 1) * Z, FVector2D(St.X - 2.0 * Z, 48.0 * Z), Farge(bHer ? 0x33467a : 0x2a3252));
		Slektsansikt(K.Id, S + FVector2D((KORTB - FJES) * 0.5, 3.0) * Z, FJES * Z, false); P->Flate(S + FVector2D(1.0, 49.0) * Z, FVector2D(St.X - 2.0 * Z, 1.5 * Z), Farge(bHer ? Grenen(K.Gren) : 0x5a668c)); if (Z < 0.7) continue; // så langt unna står navnet bare der man peker
		FString Navn = Ord(B.navn); while (Navn.Len() > 3 && P->Bredde(Navn, Skrift) > St.X - 4.0) Navn = Navn.LeftChop(1); P->Tekst(Navn, FVector2D(Midt(K), S.Y + 57.5 * Z - 5.0 * Skrift), bSelv ? Farge(Gull) : bHer || bO ? FLinearColor::White : Svak, Skrift, 0.5);
	}
	// merkene står over kortene ved siden av
	const auto Merket = [&](const FSmaamerke& M, FVector2D S) { P->Panel(S - FVector2D(7, 7), FVector2D(14, 14), Farge(0x10142c), 0.0); Tegnmerke(*P, M, S); };
	for (const FSlektskort& K : Kort) if (K.bSynes)
	{
		const FVector2D S = K.Boks.Sted; const Blad& B = *Tall.bok.Finn(K.Id); if (K.Make >= 0 && Tall.bok.Hva(Kort[K.Make].Id, K.Id) == Baand::Partner) Hjerte(S + FVector2D(-(Dynasti::PAR - Dynasti::KORT) * 0.005 * KORTB, 48.0) * Z, FMath::Max(1.0, 1.2 * Z)); if (Z < 0.7) continue;
		if (std::any_of(B.liv.begin(), B.liv.end(), [](const Linje& L) { return L.slag == person::Minne::Mester; })) Merket(Mestermerke, S + FVector2D(5, 5)); else if (Grunnla(B)) Merket(Husmerke, S + FVector2D(5, 5));
		if (B.skjebne != Skjebne::Her) Merket(B.skjebne == Skjebne::Dod ? Dodsmerke : Dratt, S + FVector2D(K.Boks.Str.X - 5.0, 5));
	}

	// det som er utenfor flaten, dekkes. Navnene på leddene står alltid til venstre
	P->Flate(FVector2D(0, 0), FVector2D(FLATEX, Alt.Y), Farge(Morkt)); static const TCHAR* const Leddnavn[] = {TEXT("Eldest"), TEXT("Children"), TEXT("Grandchildren"), TEXT("Great-grandkids")};
	for (int32 I = 0; I < D.ledd; ++I) if (Rad(I) < Nede && Rad(I + 1) > Fl.Sted.Y)
	{
		const double Y = Rad(I), Hr = Rad(I + 1) - Y - 3.0; P->Flate(FVector2D(SIDEKANT, Y), FVector2D(FLATEX - SIDEKANT, Hr), Farge(Radfarge)); P->Flate(FVector2D(SIDEKANT, Y), FVector2D(4, Hr), Farge(I ? 0x4a5c92 : Stamme)); const bool bTo = Hr > 60.0;
		P->Tekst(FString::FromInt(I + 1), FVector2D(bTo ? 36.0 : 29.0, Y + (bTo ? 14.0 : 10.0)), Farge(Krem), 2.0); if (const TCHAR* N = !I && Grunnla(Rot) ? TEXT("Founders") : I < 4 ? Leddnavn[I] : I == D.ledd - 1 ? TEXT("Youngest") : nullptr) P->Tekst(N, FVector2D(bTo ? 36.0 : 45.0, Y + (bTo ? 40.0 : 16.0)), Svak);
	}
	P->Flate(FVector2D(0, 0), FVector2D(Alt.X, FLATEY), Farge(Morkt)); P->Flate(FVector2D(Kanten, 0), FVector2D(Alt.X - Kanten, Alt.Y), Farge(Morkt)); P->Flate(FVector2D(0, Nede), FVector2D(Alt.X, Alt.Y - Nede), Farge(Morkt));

	// øverst: knappene, skjoldet, navnet, tallene og det slekten er kjent for
	P->Tekst(TEXT("Family"), FVector2D(24, 25), Farge(Gull)); for (const auto& [Nr, K] : Tallknapper())
	{
		if (Nr >= PERSONEN || Nr == PERSONTALL || Nr == VISDEM || Nr == EGNE) continue; /* de siste ligger på livshistorien */ const bool bPaa = Nr == (bHistorie ? HISTORIEN : MIDTEN), bO = Over == Nr; P->Panel(K.Sted, K.Str, Farge(bPaa ? Gull : bO ? 0x3a4f86 : Panelfarge), 0.0);
		P->Tekst(Nr == LUKK ? TEXT("x") : Nr == MIDTEN ? TEXT("Tree") : Nr == HISTORIEN ? TEXT("Life story") : Nr == MINNET ? TEXT("Remembered") : TEXT("All people"), K.Sted + FVector2D(K.Str.X * 0.5, 4.0), bPaa ? Farge(Morkt) : bO ? FLinearColor::White : Farge(Krem), 1.0, 0.5, !bPaa);
	}
	const FVector2D Tast1(Alt.X - 59.0, 22.0); P->Panel(Tast1, FVector2D(15, 16), Farge(Krem), 0.0); P->Tekst(TEXT("P"), Tast1 + FVector2D(7.5, 3), Farge(Morkt), 1.0, 0.5, false);
	Skjoldet(Vaapen(Rot), FVector2D(50, 48)); P->Tekst(Ord(Rot.navn) + TEXT("'s family"), FVector2D(88, 52), Farge(Gull), 2.0); const bool bBarn = !D.barn.empty();
	FString Om = Grunnla(Rot) ? FString(TEXT("Founded the town in Year 1.")) : FString::Printf(TEXT("%s Year %d."), Rot.mor >= 0 || Rot.fodt == Rot.kom ? TEXT("Born here in") : TEXT("Came to town in"), FMath::Max(1, Bygd.Aar(Rot.kom))); if (bBarn) { Om += TEXT(" All from ") + Ord(Rot.navn); if (!Rot.partnere.empty()) if (const Blad* M = Tall.bok.Finn(Rot.partnere.back())) Om += TEXT(" and ") + Ord(M->navn); Om += TEXT("."); } else if (D.folk.size() == 1) Om += TEXT(" No known family here yet."); P->Tekst(Om, FVector2D(88, 76), Svak);
	{
		std::set<int> Sett; int32 Antall[3] = {}; for (const Dynasti::Plass& Q : D.folk) if (Sett.insert(Q.id).second) ++Antall[static_cast<int32>(Tall.bok.Finn(Q.id)->skjebne)]; double X = 88.0;
		const struct { int32 N; const TCHAR* En; const TCHAR* Flere1; } T[] = {{Antall[static_cast<int32>(Skjebne::Her)], TEXT("living"), TEXT("living")}, {D.ledd, TEXT("generation"), TEXT("generations")}, {Antall[static_cast<int32>(Skjebne::Dod)], TEXT("dead"), TEXT("dead")}, {Antall[static_cast<int32>(Skjebne::Dro)], TEXT("left"), TEXT("left")}};
		for (int32 I = 0; I < 4; ++I) if (T[I].N || I < 2) { const FString Tall1 = FString::FromInt(T[I].N), Ord1 = T[I].N == 1 ? T[I].En : T[I].Flere1; P->Tekst(Tall1, FVector2D(X, 94), I < 2 ? Farge(Krem) : Svak, 2.0); X += P->Bredde(Tall1, 2.0) + 5.0; P->Tekst(Ord1, FVector2D(X, 100), Svak); X += P->Bredde(Ord1) + 18.0; }
	}
	const TArray<FKjent> Kj = Kjente(); if (Kj.Num()) { const double X = Kjentboks(0).Sted.X - 4.0; P->Panel(FVector2D(X, 48), FVector2D(Alt.X - SIDEKANT - X, 64), Farge(Radfarge), 0.0); }
	for (int32 I = 0; I < Kj.Num(); ++I) { const FBoks K = Kjentboks(I); const Blad& B = *Tall.bok.Finn(Kj[I].Id); if (Over == PERSONEN + Kj[I].Id && K.Har(Pek)) P->Panel(K.Sted, K.Str, Farge(0x3a4f86), 0.0); Slektsansikt(Kj[I].Id, K.Sted + FVector2D(4, 5), FJES, false); const FString N = Ord(B.navn); P->Tekst(N, K.Sted + FVector2D(52, 14), B.skjebne == Skjebne::Her ? FLinearColor::White : Svak); Tegnmerke(*P, Mestermerke, K.Sted + FVector2D(60.0 + P->Bredde(N), 18.5)); P->Tekst(Kj[I].Tekst, K.Sted + FVector2D(52, 29), Svak); }

	if (Pekt1) { const Blad& B = *Tall.bok.Finn(Pekt1); FString T = Ord(B.navn) + TEXT(", "); const Baand Q = Tall.bok.Hva(Tallperson, Pekt1); if (Pekt1 != Tallperson && Q != Baand::Ingen) T += Ord(A.navn) + TEXT("'s ") + Ord(Slektsnavn(Q, B.kvinne)).ToLower() + TEXT(". "); T += Livslengde(B) + (B.skjebne == Skjebne::Her ? FString() : TEXT(". ") + Ord(Skjebnen(B, Bygd.Aar(B.slutt)))); const FVector2D S(Fl.Sted.X + 4.0, Nede + 1.0); P->Tekst(T, S, FLinearColor::White); }
	else if (Kanten - Fl.Sted.X < (D.hoyre - D.venstre) * KORTB / Dynasti::KORT * Z || D.ledd * RADH * Z > Fl.Str.Y + 2.0) P->Tekst(TEXT("Drag to look around, scroll to zoom"), FVector2D(Fl.Sted.X + 4.0, Nede + 1.0), Svak);
	if (!bHistorie) return;

	// livshistorien, det siste nederst
	const FBoks Lb = Livsboks(); const FVector2D R1 = Lb.Sted; P->Panel(R1, Lb.Str, Farge(Bunnen), 0.0); TegnPersontopp(R1 + FVector2D(2, 4)); for (const auto& [Nr, K] : Tallknapper()) if (Nr == PERSONTALL || Nr == VISDEM || Nr == EGNE) { P->Panel(K.Sted, K.Str, Farge(Over == Nr ? 0x3a4f86 : Panelfarge), 0.0); P->Tekst(Nr == PERSONTALL ? TEXT("In numbers") : Nr == VISDEM ? TEXT("Show in town") : TEXT("Own family"), K.Sted + FVector2D(K.Str.X * 0.5, 4.0), Over == Nr ? FLinearColor::White : Farge(Krem), 1.0, 0.5); }
	const TArray<FLivslinje> L = Livslinjer(); const int32 Plass = Livsplass(), Fra = Livsfra(L.Num()); if (!L.Num()) P->Tekst(TEXT("Nothing has happened yet"), R1 + FVector2D(8, HISTORIEY + 2.0), Svak);
	int32 Forrige = 0; for (int32 I = Fra; I < FMath::Min(L.Num(), Fra + Plass); ++I)
	{
		const FLivslinje& Q = L[I]; const FVector2D S = R1 + FVector2D(4, HISTORIEY + (I - Fra) * LINJEH); const bool bO = Q.Hvem && Over == PERSONEN + Q.Hvem && FBoks{S, FVector2D(HISTORIEB - 12.0, LINJEH)}.Har(Pek); if (bO) P->Panel(S, FVector2D(HISTORIEB - 12.0, LINJEH), Farge(0x3a4f86), 0.0);
		if (Q.bForst && Q.Aar != Forrige) { P->Tekst(FString::Printf(TEXT("Year %d"), Q.Aar), S + FVector2D(4, 2), Svak); Forrige = Q.Aar; } if (Q.bForst) P->Flate(S + FVector2D(AARB + 4, 5), FVector2D(4, 4), Farge(static_cast<uint32>(Q.Farge))); P->Tekst(Q.Tekst, S + FVector2D(AARB + 13, 2), FLinearColor::White);
	}
	if (L.Num() > Plass) { const double Hh = Plass * LINJEH; P->Flate(R1 + FVector2D(HISTORIEB - 5, HISTORIEY), FVector2D(2, Hh), Farge(0x3a4a78)); P->Flate(R1 + FVector2D(HISTORIEB - 5, HISTORIEY + Hh * Fra / L.Num()), FVector2D(2, Hh * Plass / L.Num()), Svak); }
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
