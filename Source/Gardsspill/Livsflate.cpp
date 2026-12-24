// Livshistorien til én person, som en side i slekten: hvem det er til venstre, og livet år for år på pergament til høyre.
// Alt kommer fra Kjerne/Slektsbok. Alt man kan klikke på, kommer fra Livssideknapper(), som Livsknapper() i Slektflate.cpp kaller
#include "Slekttegn.h"

using namespace gard;
using namespace gard::slekt;
using namespace tegning;
using namespace slekttegn;

namespace
{
constexpr double VENSTREB = 322.0, TOPPY = 46.0, KJENTY = 222.0, SLEKTY = 304.0, BUNNH = 28.0, TITTELH = 40.0, AARLUFT = 9.0, LKB = 46.0, LKH = 64.0; // venstre side, toppen av de tre rutene der, knappen nederst, og kortene til familien
constexpr uint32 Blekk = 0x3a2a26, Blekksvak = 0x7d684e, Blekkrod = 0x9c3830, Blekkstrek = 0x4a352c, Tidsfarge[] = {0x4a7a3c, 0x96701c, 0xa85428, 0x4a6a94};
const TCHAR* const Tidsnavn[] = {TEXT("Spring"), TEXT("Summer"), TEXT("Autumn"), TEXT("Winter")};
int32 Tiden(const Bygd& G, int32 Dag) { int32 N = 1; while (N < 4 * AARSDAGER && G.Aar(Dag + N) == G.Aar(Dag)) ++N; return N <= G.Vinterdager() ? 3 : FMath::Min((4 * AARSDAGER - N) / AARSDAGER, 2); } // årstiden på en dag, talt fra slutten av året
// Vennskap og uvennskap kommer ofte mange om gangen. De i samme årstid står på én linje, så det andre i livet synes. Resten av hendelsene står hver for seg
constexpr int32 NAVN = 3, ANSIKTER = 5; constexpr double ANSIKTB = 30.0; // så mange navn før det blir «and 4 others», så mange ansikter på linjen, og bredden på hvert
const struct { int32 Slag; const TCHAR* Ord; } Samles[] = {{person::Minne::Venn, TEXT("Became friends with ")}, {person::Minne::Fiende, TEXT("Came to hate ")}, {person::Minne::Forsont, TEXT("Made peace with ")}};
const TCHAR* Samling(int32 Slag) { for (const auto& S : Samles) if (S.Slag == Slag) return S.Ord; return nullptr; }
FString Navnene(const TArray<FString>& N)
{
	const int32 Vist = N.Num() > NAVN + 1 ? NAVN : N.Num(); FString S; for (int32 I = 0; I < Vist; ++I) S += (!I ? TEXT("") : I == N.Num() - 1 ? TEXT(" and ") : TEXT(", ")) + N[I];
	return N.Num() > Vist ? S + FString::Printf(TEXT(" and %d others"), N.Num() - Vist) : S;
}
FString Antallet(int32 N) { static const TCHAR* const T[] = {TEXT("No"), TEXT("One"), TEXT("Two"), TEXT("Three"), TEXT("Four"), TEXT("Five"), TEXT("Six"), TEXT("Seven"), TEXT("Eight"), TEXT("Nine"), TEXT("Ten")}; return N < 11 ? FString(T[N]) : FString::FromInt(N); }
}

ASkog::FBoks ASkog::Livsboken() const { const FVector2D V = Vindu / Flateskala(); return {FVector2D(SIDEKANT + VENSTREB + 8.0, TOPPY), FVector2D(V.X - SIDEKANT * 2.0 - VENSTREB - 8.0, V.Y - TOPPY - SIDEKANT)}; }

ASkog::FBoks ASkog::Ansiktet(const FBoks& Rad, int32 K) const { return {Rad.Sted + FVector2D(Rad.Str.X - 38.0 - K * ANSIKTB, 2.0), FVector2D(28.0, Rad.Str.Y - 3.0)}; } // nummer K fra høyre på en linje som gjelder flere

// Én linje for hver hendelse, og nederst det som skjedde med de andre etterpå
TArray<ASkog::FLivslinje> ASkog::Livslinjer() const
{
	TArray<FLivslinje> Ut; const Blad* A = Bladet(); if (!A) return Ut; const auto Kjenner = [this](int32 Id) { return Id >= 0 && Id != Tallperson && Tall.bok.Finn(Id) ? Id : 0; };
	for (const Linje& L : A->liv)
	{
		const std::string S = Tekst(L); if (S.empty() || !slekt::Kjent(*A, L)) continue; FLivslinje N; N.Aar = FMath::Max(1, Bygd.Aar(L.dag)); N.Tid = Tiden(Bygd, L.dag); N.Slag = L.slag; N.Hvem = Kjenner(L.hvem); N.Tekst = Ord(S);
		if (const TCHAR* Foran = Samling(L.slag))
		{
			FLivslinje* Lik = Ut.FindByPredicate([&N](const FLivslinje& Q) { return Q.Slag == N.Slag && Q.Aar == N.Aar && Q.Tid == N.Tid; }); const FString Hen = Ord(L.navn);
			if (Lik) { if (!Lik->Navn.Contains(Hen)) { Lik->Navn.Add(Hen); Lik->Flere.Add(N.Hvem); Lik->Hvem = 0; Lik->Tekst = Foran + Navnene(Lik->Navn); } continue; }
			N.Navn.Add(Hen); N.Flere.Add(N.Hvem);
		}
		Ut.Add(N);
	}
	for (const Bok::Etter& E : Tall.bok.Siden(Tallperson))
	{
		FString Navn; const int32 Antall = static_cast<int32>(E.hvem.size()), Vist = Antall > 4 ? 3 : Antall; for (int32 I = 0; I < Vist; ++I) Navn += (!I ? TEXT("") : I == Antall - 1 ? TEXT(" and ") : TEXT(", ")) + Ord(Tall.bok.Finn(E.hvem[static_cast<size_t>(I)])->navn); if (Antall > Vist) Navn += FString::Printf(TEXT(" and %d others"), Antall - Vist);
		const FString Hen = Ord(A->navn); FLivslinje N; N.bEtter = true; N.Slag = E.slag; N.Hvem = Kjenner(E.hvem[0]); N.Tekst = Navn + (E.slag == person::Minne::Sverget ? TEXT(" swore to avenge ") + Hen : E.slag == person::Minne::Hevnet ? TEXT(" saw ") + Hen + TEXT(" avenged") : E.slag == person::Minne::Dode ? TEXT(" lost ") + Hen : TEXT(" said goodbye to ") + Hen); Ut.Add(N);
	}
	return Ut;
}
// Linjene som får plass fra og med Fra. Er historien kort, får de mer luft
TArray<ASkog::FLivsrad> ASkog::Livsrader(const TArray<FLivslinje>& L, int32 Fra) const
{
	TArray<FLivsrad> Ut; if (!L.Num()) return Ut; const FBoks M = Livsboken(); int32 Aar1 = 0; for (int32 I = 0; I < L.Num(); ++I) Aar1 += !I || L[I].Aar != L[I - 1].Aar || L[I].bEtter != L[I - 1].bEtter;
	const double H = FMath::FloorToDouble(FMath::Clamp((M.Str.Y - TITTELH - 6.0 - Aar1 * AARLUFT) / L.Num(), 26.0, 30.0)), Nede = M.Sted.Y + M.Str.Y - 6.0; double Y = M.Sted.Y + TITTELH;
	for (int32 I = Fra; I < L.Num(); ++I)
	{
		FLivsrad R1; R1.Nr = I; R1.bAar = I == Fra || L[I].Aar != L[I - 1].Aar || L[I].bEtter != L[I - 1].bEtter; R1.bTid = !L[I].bEtter && (R1.bAar || L[I].Tid != L[I - 1].Tid); if (R1.bAar && I > Fra) Y += AARLUFT; if (Y + H > Nede) break;
		R1.Boks = {FVector2D(M.Sted.X + 14.0, Y), FVector2D(M.Str.X - 28.0, H)}; Ut.Add(R1); Y += H;
	}
	return Ut;
}
int32 ASkog::Livsmaks() const { const TArray<FLivslinje> L = Livslinjer(); int32 Fra = 0; while (Fra < L.Num() - 1 && Livsrader(L, Fra).Last().Nr < L.Num() - 1) ++Fra; return Fra; }

// Den nærmeste familien, i to rader. Blir det for mange, står det hvor mange til, og alle er i treet
TArray<ASkog::FLivskort> ASkog::Livskort() const
{
	TArray<FLivskort> Ut; const Tre T = Tall.bok.Slekten(Tallperson); const double Nede = Livsboken().Sted.Y + Livsboken().Str.Y - BUNNH - 6.0; double X = SIDEKANT + 10.0, Y = SLEKTY + 7.0; const double Kant = SIDEKANT + VENSTREB - 6.0;
	const struct { const TCHAR* Navn; const std::vector<int>& Hvem; int32 Mest; } Alle[] = {{TEXT("Parents"), T.foreldre, 2}, {TEXT("Siblings"), T.sosken, 3}, {T.partnere.size() > 1 ? TEXT("Partners") : TEXT("Partner"), T.partnere, 2}, {TEXT("Children"), T.barn, 6}};
	for (const auto& G : Alle)
	{
		int32 N = FMath::Min(G.Mest, static_cast<int32>(G.Hvem.size())); if (!N) continue; const double Forst = SIDEKANT + 10.0; if (X > Forst && X + N * 50.0 - 4.0 > Kant && Y + 2.0 * (LKH + 15.0) + 9.0 <= Nede) { X = Forst; Y += LKH + 24.0; }
		N = FMath::Min(N, FMath::FloorToInt((Kant + 4.0 - X) / 50.0)); if (N < 1) continue;
		for (int32 I = 0; I < N; ++I) { FLivskort K; K.Id = G.Hvem[static_cast<size_t>(I)]; K.Boks = {FVector2D(X + I * 50.0, Y + 15.0), FVector2D(LKB, LKH)}; if (!I) K.Tittel = G.Navn; if (I == N - 1) K.Flere = static_cast<int32>(G.Hvem.size()) - N; Ut.Add(K); }
		X += FMath::Max(N * 50.0 - 4.0, P->Bredde(G.Navn)) + 22.0;
	}
	return Ut;
}

void ASkog::Livssideknapper(TArray<FTallsted>& Ut) const
{
	double X = SIDEKANT + 150.0; const auto Knapp1 = [&](int32 Nr, const TCHAR* Navn) { const double B = P->Bredde(Navn) + 14.0; Ut.Add({Nr, {FVector2D(X, TOPPY + 104.0), FVector2D(B, 18.0)}}); X += B + 4.0; }; if (Personen()) { Knapp1(PERSONTALL, TEXT("In numbers")); Knapp1(VISDEM, TEXT("Show in town")); }
	const FBoks M = Livsboken(); const double Y = M.Sted.Y + M.Str.Y - BUNNH; const bool bEgen = Tall.bok.Stamfar(Tallperson) != Slektsrot(); Ut.Add({TILTREET, {FVector2D(SIDEKANT, Y), FVector2D(bEgen ? VENSTREB - 118.0 : VENSTREB, BUNNH)}}); if (bEgen) Ut.Add({EGNE, {FVector2D(SIDEKANT + VENSTREB - 112.0, Y), FVector2D(112.0, BUNNH)}});
	for (const FLivskort& K : Livskort()) Ut.Add({PERSONEN + K.Id, K.Boks}); const TArray<FLivslinje> L = Livslinjer(); for (const FLivsrad& R1 : Livsrader(L, FMath::Min(Livsrull, Livsmaks()))) {
		if (L[R1.Nr].Hvem) { Ut.Add({PERSONEN + L[R1.Nr].Hvem, {R1.Boks.Sted + FVector2D(66.0, 0.0), R1.Boks.Str - FVector2D(66.0, 0.0)}}); continue; }
		int32 K = 0; for (const int32 Id : L[R1.Nr].Flere) if (Id && K < ANSIKTER) Ut.Add({PERSONEN + Id, Ansiktet(R1.Boks, K++)});
	}
}

void ASkog::TegnLivet(int32 Over)
{
	const Blad &A = *Bladet(), &Rot = *Tall.bok.Finn(Slektsrot()); const FVector2D Alt = Vindu / Flateskala(), Pek = TilFlate(Mus); const bool bHer = A.skjebne == Skjebne::Her; P->Flate(FVector2D::ZeroVector, Alt, Farge(Morkt)); int32 Gren = 0, Ledd1 = 0; if (const int32 I = Slekta().Finn(Tallperson); I >= 0) { Gren = Slekta().folk[static_cast<size_t>(I)].gren; Ledd1 = Slekta().folk[static_cast<size_t>(I)].ledd; }
	const auto Rute = [&](double Y, double H) { P->Panel(FVector2D(SIDEKANT, Y), FVector2D(VENSTREB, H), Farge(Radfarge), 0.0); }; const FBoks M = Livsboken(); const double Knappy = M.Sted.Y + M.Str.Y - BUNNH;

	// hvem det er
	Rute(TOPPY, 170.0); const FVector2D H(SIDEKANT + 8.0, TOPPY + 8.0); P->Flate(H, FVector2D(130, 154), bHer ? Farge(Gull) : Farge(Kortstrek)); P->Flate(H + FVector2D(2, 2), FVector2D(126, 150), Farge(bHer ? Kortbunn : Kortborte)); Slektsfigur(Tallperson, {H + FVector2D(2, 5), FVector2D(126, 144)}, 3.0); P->Flate(H + FVector2D(2, 149), FVector2D(126, 3), Farge(bHer ? Grenen(Gren) : Kortstrek));
	const FString Navn = Ord(A.navn); const int32 St = P->Bredde(Navn, 3.0) <= 104.0 ? 3 : P->Bredde(Navn, 2.0) <= 104.0 ? 2 : 1; const double X = SIDEKANT + 150.0; P->Tekst(Navn, FVector2D(X, TOPPY + 28.0 - 5.0 * St), bHer ? Farge(Gull) : Farge(Krem), St); P->Tekst(Livslengde(A), FVector2D(X, TOPPY + 50.0), Farge(Krem));
	const int32 N = Ledd1 + 1; P->Tekst(Ord(Rot.navn) + TEXT("'s family"), FVector2D(X, TOPPY + 72.0), Svak); P->Tekst(FString::FromInt(N) + (N % 10 == 1 && N % 100 != 11 ? TEXT("st") : N % 10 == 2 && N % 100 != 12 ? TEXT("nd") : N % 10 == 3 && N % 100 != 13 ? TEXT("rd") : TEXT("th")) + TEXT(" generation"), FVector2D(X, TOPPY + 86.0), Svak); Skjoldet(Vaapen(Rot), FVector2D(SIDEKANT + VENSTREB - 36.0, TOPPY + 8.0));
	{
		const Folk* F = Bygd.Finn(Tallperson); const Linje* Mester1 = nullptr; for (const Linje& L : A.liv) if (L.slag == person::Minne::Mester) Mester1 = &L; const FYrke* Yr = Mester1 ? Yrke(static_cast<Jobb>(Mester1->tall)) : F ? Yrke(F->jobb) : nullptr; const FSmaamerke* Tegnet = !bHer ? A.skjebne == Skjebne::Dod ? &Dodsmerke : &Dratt : Mester1 ? &Mestermerke : nullptr;
		const FString T = !bHer ? Ord(Skjebnen(A, Bygd.Aar(A.slutt))) : Mester1 ? Yr ? TEXT("Master ") + FString(Yr->Navn).ToLower() : Ord(Tekst(*Mester1)) : A.barn ? FString(A.kvinne ? TEXT("Girl") : TEXT("Boy")) : Yr ? FString(Yr->Navn) : FString(TEXT("Free")); const double Inn = Tegnet ? 22.0 : 10.0; const FVector2D S(X, TOPPY + 132.0);
		P->Panel(S, FVector2D(P->Bredde(T) + Inn + 10.0, 24), Farge(Kortkant), 0.0); if (Tegnet) Tegnmerke(*P, *Tegnet, S + FVector2D(12, 12)); P->Tekst(T, S + FVector2D(Inn, 7), !bHer ? Farge(A.skjebne == Skjebne::Dod ? Ille : Krem) : Mester1 ? Farge(Gull) : Farge(Krem));
	}

	// det man er kjent for: bragdene først, så den man er sammen med, og barna
	Rute(KJENTY, 76.0); P->Tekst(TEXT("Known for"), FVector2D(SIDEKANT + 10.0, KJENTY + 7.0), Farge(Gull)); struct FGrunn { const FSmaamerke* Merke; FString Tekst; }; TArray<FGrunn> Grunner; const Tre T = Tall.bok.Slekten(Tallperson);
	if (const Folk* F = Bygd.Finn(Tallperson); F && F->partner >= 0 && Tall.bok.Finn(F->partner)) { const Linje* Par1 = nullptr; for (const Linje& L : A.liv) if (L.slag == person::Minne::Par && L.hvem == F->partner) Par1 = &L; const FString Hen = Ord(Tall.bok.Finn(F->partner)->navn); Grunner.Add(FGrunn{&Hjertemerke, Par1 ? FString::Printf(TEXT("With %s since year %d"), *Hen, FMath::Max(1, Bygd.Aar(Par1->dag))) : TEXT("With ") + Hen}); }
	if (const int32 Barn1 = static_cast<int32>(T.barn.size())) Grunner.Add(FGrunn{&Fodtmerke, Antallet(Barn1) + (Barn1 == 1 ? TEXT(" child") : TEXT(" children"))});
	{ const std::vector<Linje> B = Tall.bok.Bragder(Tallperson); const int32 Antall = FMath::Min(3 - Grunner.Num(), static_cast<int32>(B.size())); for (int32 I = 0; I < Antall; ++I) Grunner.Insert(FGrunn{Merkefor(B[static_cast<size_t>(I)].slag), Ord(Tekst(B[static_cast<size_t>(I)]))}, I); }
	if (!Grunner.Num()) P->Tekst(TEXT("Nothing yet"), FVector2D(SIDEKANT + 30.0, KJENTY + 24.0), Svak); for (int32 I = 0; I < Grunner.Num(); ++I) { const double Y = KJENTY + 28.0 + I * 16.5; if (Grunner[I].Merke) Tegnmerke(*P, *Grunner[I].Merke, FVector2D(SIDEKANT + 17.0, Y)); P->Tekst(Grunner[I].Tekst, FVector2D(SIDEKANT + 30.0, Y - 5.0), Farge(Krem)); }

	// familien
	Rute(SLEKTY, Knappy - 6.0 - SLEKTY); if (T.Alene()) P->Tekst(TEXT("No known family here yet"), FVector2D(SIDEKANT + 10.0, SLEKTY + 7.0), Svak);
	for (const FLivskort& K : Livskort())
	{
		const Blad& B = *Tall.bok.Finn(K.Id); const FVector2D S = K.Boks.Sted; const bool bLever = B.skjebne == Skjebne::Her, bO = Over == PERSONEN + K.Id && K.Boks.Har(Pek); if (K.Tittel) P->Tekst(K.Tittel, S - FVector2D(0, 15), Svak); if (bO) P->Flate(S - FVector2D(1, 1), K.Boks.Str + FVector2D(2, 2), Farge(Gull)); P->Flate(S, K.Boks.Str, Farge(Kortkant));
		P->Flate(S + FVector2D(1, 1), FVector2D(LKB - 2.0, LKH - 17.0), Farge(bLever ? Kortbunn : Kortborte)); Slektsfigur(K.Id, {S + FVector2D(2, 2), FVector2D(LKB - 4.0, LKH - 18.0)}, 1.0); P->Flate(S + FVector2D(1, LKH - 16.0), FVector2D(LKB - 2.0, 1.5), Farge(bLever ? Grenen(Gren) : Kortstrek)); FString Navn1 = Ord(B.navn); while (Navn1.Len() > 3 && P->Bredde(Navn1) > LKB - 2.0) Navn1 = Navn1.LeftChop(1); P->Tekst(Navn1, S + FVector2D(LKB * 0.5, LKH - 11.5), bLever || bO ? FLinearColor::White : Svak, 1.0, 0.5);
		if (!bLever) { P->Panel(S + FVector2D(LKB - 10.0, -3), FVector2D(14, 14), Farge(Kortkant), 0.0); Tegnmerke(*P, B.skjebne == Skjebne::Dod ? Dodsmerke : Dratt, S + FVector2D(LKB - 3.0, 4)); } if (K.Flere) P->Tekst(FString::Printf(TEXT("+%d"), K.Flere), S + FVector2D(LKB + 4.0, 26), Svak);
	}
	for (const auto& [Nr, K] : Tallknapper()) if (Nr == PERSONTALL || Nr == VISDEM || Nr == EGNE || Nr == TILTREET) { const bool bO = Over == Nr; P->Panel(K.Sted, K.Str, Farge(bO ? 0x3a4f86 : Panelfarge), 0.0); P->Tekst(Nr == PERSONTALL ? TEXT("In numbers") : Nr == VISDEM ? TEXT("Show in town") : Nr == EGNE ? TEXT("Own family") : TEXT("Back to the tree"), K.Sted + FVector2D(K.Str.X * 0.5, K.Str.Y * 0.5 - 5.0), bO ? FLinearColor::White : Nr == TILTREET ? Farge(Gull) : Farge(Krem), 1.0, 0.5); }

	// pergamentet: lyst på midten, mørkere og mer slitt mot kantene, med korn som alltid er det samme
	P->Flate(M.Sted + FVector2D(-1, 3), M.Str + FVector2D(2, 0), Farge(0x0a0e1e, 0.6f)); P->Flate(M.Sted, M.Str, Farge(0x8a7450)); P->Flate(M.Sted + FVector2D(1, 1), M.Str - FVector2D(2, 2), Farge(0xd2be94));
	for (int32 I = 0; I < 260; ++I) { const FVector2D S(Slump(I, 1) * (M.Str.X - 16.0) + 4.0, Slump(I, 2) * (M.Str.Y - 8.0) + 3.0); P->Flate(M.Sted + FVector2D(FMath::RoundToDouble(S.X), FMath::RoundToDouble(S.Y)), FVector2D(1.0 + FMath::FloorToDouble(Slump(I, 3) * 8.0), 1), Farge(I % 2 ? 0xe6d6b0 : 0xb49c70, 0.28f)); }
	for (int32 I = 0; I < 12; ++I) { const double D = 1.0 + I; const FLinearColor C = Farge(0x6e5530, 0.24f * static_cast<float>(FMath::Exp(-I / 4.5))); const FVector2D S = M.Sted + FVector2D(D, D), B = M.Str - FVector2D(D, D) * 2.0; P->Flate(S, FVector2D(B.X, 1), C); P->Flate(S + FVector2D(0, B.Y - 1.0), FVector2D(B.X, 1), C); P->Flate(S + FVector2D(0, 1), FVector2D(1, B.Y - 2.0), C); P->Flate(S + FVector2D(B.X - 1.0, 1), FVector2D(1, B.Y - 2.0), C); }
	P->Tekst(TEXT("The life of ") + Navn, M.Sted + FVector2D(20, 12), Farge(Blekk), 2.0, 0.0, false); const TArray<FLivslinje> L = Livslinjer(); const int32 Mest = Livsmaks(), Fra = FMath::Min(Livsrull, Mest); const TArray<FLivsrad> Rader = Livsrader(L, Fra); const bool bSmal = M.Str.X < 460.0; const double Tx = bSmal ? 90.0 : 154.0, Ix = bSmal ? 78.0 : 135.0; // på en smal skjerm står ikke årstiden der
	if (!L.Num()) P->Tekst(TEXT("Nothing has happened yet"), M.Sted + FVector2D(20, 50), Farge(Blekksvak), 1.0, 0.0, false);
	for (const FLivsrad& R1 : Rader)
	{
		const FLivslinje& Q = L[R1.Nr]; const FVector2D S = R1.Boks.Sted; const double B = R1.Boks.Str.X, Hh = R1.Boks.Str.Y, Y = S.Y + Hh * 0.5; const bool bO = Q.Hvem && Over == PERSONEN + Q.Hvem && R1.Boks.Har(Pek); if (bO) P->Flate(S + FVector2D(66, 1), FVector2D(B - 66.0, Hh - 1.0), Farge(0xb08a50, 0.35f));
		if (R1.bAar) { P->Flate(FVector2D(S.X, S.Y - 4.0), FVector2D(B, 1), Farge(Blekkstrek, 0.6f)); if (Q.bEtter) { P->Tekst(TEXT("Since"), FVector2D(S.X + 4.0, Y - 8.0), Farge(Blekksvak), 1.0, 0.0, false); P->Tekst(TEXT("then"), FVector2D(S.X + 4.0, Y + 3.0), Farge(Blekksvak), 1.0, 0.0, false); } else { P->Tekst(TEXT("Year"), FVector2D(S.X + 4.0, Y - 5.0), Farge(Blekkrod), 1.0, 0.0, false); P->Tekst(FString::FromInt(Q.Aar), FVector2D(S.X + 32.0, Y - 11.0), Farge(Blekkrod), 2.0, 0.0, false); } }
		else P->Flate(FVector2D(S.X + 66.0, S.Y), FVector2D(B - 66.0, 0.5), Farge(Blekksvak, 0.4f));
		if (R1.bTid && !bSmal) P->Tekst(Tidsnavn[Q.Tid], FVector2D(S.X + 72.0, Y - 5.0), Farge(Tidsfarge[Q.Tid]), 1.0, 0.0, false); const bool bDod = Q.Slag == person::Minne::Dod;
		if (Q.Slag == person::Minne::Dode || bDod) { P->Flate(FVector2D(S.X + Ix - 1.0, Y - 6.0), FVector2D(1.5, 12), Farge(Blekkstrek)); P->Flate(FVector2D(S.X + Ix - 4.0, Y - 3.0), FVector2D(7.5, 1.5), Farge(Blekkstrek)); } else if (const FSmaamerke* Tegnet = Merkefor(Q.Slag)) Tegnmerke(*P, *Tegnet, FVector2D(S.X + Ix, Y)); else P->Flate(FVector2D(S.X + Ix - 1.5, Y - 1.5), FVector2D(3, 3), Farge(Blekksvak));
		int32 Fjes = Q.Hvem ? 1 : 0; for (const int32 Id : Q.Flere) Fjes += !Q.Hvem && Id && Fjes < ANSIKTER; const double Rom = B - Tx - (Fjes ? 12.0 + Fjes * ANSIKTB : 6.0); FString T1 = Q.Tekst, T2; // aldri under ansiktene: er linjen for lang, deles den i to
		if (P->Bredde(T1) > Rom) { int32 Del = T1.Len(); while (Del > 0 && (T1[Del - 1] != TCHAR(' ') || P->Bredde(T1.Left(Del - 1)) > Rom)) --Del; if (Del > 1) { T2 = T1.Mid(Del); T1 = T1.Left(Del - 1); } }
		const FLinearColor Skrift = Farge(bDod ? Blekkrod : Q.bEtter ? Blekksvak : Blekk); P->Tekst(T1, FVector2D(S.X + Tx, Y - (T2.IsEmpty() ? 5.0 : 11.0)), Skrift, 1.0, 0.0, false); if (!T2.IsEmpty()) P->Tekst(T2, FVector2D(S.X + Tx, Y), Skrift, 1.0, 0.0, false); if (Q.Hvem) Slektsfigur(Q.Hvem, {FVector2D(S.X + B - 38.0, S.Y + 2.0), FVector2D(28, Hh - 3.0)}, 1.0, 4.0);
		else { int32 K = 0; for (const int32 Id : Q.Flere) if (Id && K < ANSIKTER) { const FBoks F = Ansiktet(R1.Boks, K++); if (F.Har(Pek)) P->Flate(F.Sted, F.Str, Farge(0xb08a50, 0.35f)); Slektsfigur(Id, F, 1.0, 4.0); } }
	}
	if (Mest) { const double Hr = M.Str.Y - TITTELH - 12.0, Del = static_cast<double>(Rader.Num()) / L.Num(); const FVector2D S = M.Sted + FVector2D(M.Str.X - 9.0, TITTELH); P->Flate(S, FVector2D(2, Hr), Farge(Blekksvak, 0.35f)); P->Flate(S + FVector2D(0, (Hr - Hr * Del) * Fra / Mest), FVector2D(2, Hr * Del), Farge(Blekkstrek, 0.8f)); }
}
