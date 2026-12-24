// People → Relationships: et rutenett der hver rute er to mennesker, og de sterkeste vennskapene og uvennskapene ved siden av. Hvem som er hva for hverandre, kommer fra Kjerne/Nettverk.
// Alt man kan klikke på, kommer fra Nettknapper(), så det som tegnes og det musa treffer, alltid er det samme
#include "Tegnehjelp.h"

using namespace gard;
using namespace gard::nett;
using namespace tegning;

namespace
{
constexpr double TOPPEN = 58.0, NETTB = 440.0, NAVNB = 74.0, RADEN = 20.0, RUTEMAKS = 30.0; constexpr int32 PLASS = 18, RADER = 6; // bredden på rutenettet og navnene i det, høyden på en rad i listene, den største ruten, hvor mange som får plass, og rader i hver liste
constexpr uint32 Bunnen = 0x1f2a4e, Tom = 0x2a3763;
const FLinearColor Svak = Farge(0x8f9cc4);
// Fargen bak tegnet i ruten, i samme rekkefølge som Slags. Tegnene er ulike, så fargen er aldri det eneste som skiller dem
constexpr uint32 Rutefarge[] = {0x46567f, 0x8a3560, 0x2f9a5c, 0x28604f, 0x7a3f3a, 0xc0392f}; static_assert(UE_ARRAY_COUNT(Rutefarge) == static_cast<int32>(Slags::Antall));
FString Ord(const std::string& S) { return UTF8_TO_TCHAR(S.c_str()); }
}

const Nett& ASkog::Nettet() const // regnes ut på nytt ti ganger i døgnet, og når noen kommer eller går
{
	const FIntVector N(Bygd.tikk / (DOGN / 10), static_cast<int32>(Bygd.folk.size()), static_cast<int32>(Bygd.ferder.size())); if (N != Nettnokkel) { Nettnokkel = N; Nettbilde = Nettverket(Bygd, PLASS); } return Nettbilde;
}

// Stedet til ruten der raden og kolonnen møtes. -1 er ansiktene utenfor kanten
ASkog::FBoks ASkog::Nettrute(int32 Rad, int32 Kolonne) const
{
	const FBoks M = Tallboks(); const double H = M.Str.Y - TOPPEN - 8.0, R1 = FMath::FloorToDouble(FMath::Min3(RUTEMAKS, (H - 62.0) / (static_cast<double>(Nettet().folk.size()) + 1.0), (NETTB - NAVNB - 16.0) / (static_cast<double>(Nettet().folk.size()) + 1.0)));
	return {M.Sted + FVector2D(8.0 + 8.0 + NAVNB + (Kolonne + 1) * R1, TOPPEN + 26.0 + (Rad + 1) * R1), FVector2D(R1, R1)};
}

TArray<ASkog::FNettrad> ASkog::Nettrader() const // radene i de to listene, med plassen til hvert ansikt og navn
{
	TArray<FNettrad> Ut; const FBoks M = Tallboks(); const double Hy = (M.Str.Y - TOPPEN - 8.0 - 8.0) * 0.5; for (int32 L = 0; L < 2; ++L)
	{
		const std::vector<Baand>& Q = L ? Nettet().uvennskap : Nettet().vennskap; for (int32 I = 0; I < FMath::Min(RADER, static_cast<int32>(Q.size())); ++I) { const FVector2D S = M.Sted + FVector2D(8.0 + NETTB + 8.0 + 8.0, TOPPEN + L * (Hy + 8.0) + 26.0 + I * RADEN); Ut.Add({Q[static_cast<size_t>(I)], {S, FVector2D(84.0, RADEN - 1.0)}, {S + FVector2D(106.0, 0), FVector2D(84.0, RADEN - 1.0)}}); }
	}
	return Ut;
}

void ASkog::Nettknapper(TArray<FTallsted>& Ut) const
{
	const std::vector<int>& L = Nettet().folk; for (int32 I = 0; I < static_cast<int32>(L.size()); ++I) { const FBoks K = Nettrute(I, -1); Ut.Add({PERSONEN + L[static_cast<size_t>(I)], {K.Sted - FVector2D(NAVNB, 0), K.Str + FVector2D(NAVNB, 0)}}); Ut.Add({PERSONEN + L[static_cast<size_t>(I)], Nettrute(-1, I)}); }
	for (const FNettrad& Rd : Nettrader()) { Ut.Add({PERSONEN + Rd.Q.a, Rd.A}); Ut.Add({PERSONEN + Rd.Q.b, Rd.B}); }
}

void ASkog::Nettegn(const Baand& Q, FVector2D Midt, double St)
{
	const double S = St / 24.0; if (Q.slag == Slags::Par) Hjerte(Midt, S * 1.6); else if (Q.Godt()) Ikon(TEXT("venn"), Midt, S, Q.slag == Slags::NaerVenn ? 1.0f : 0.75f); else if (Q.Vondt()) Ikon(TEXT("uvenn"), Midt, S, Q.slag == Slags::Fiende ? 1.0f : 0.75f); else P->Flate(Midt - FVector2D(St, St) * 0.12, FVector2D(St, St) * 0.24, Farge(Krem));
}

void ASkog::TegnNettet(int32 Over)
{
	const Nett& N = Nettet(); const FBoks M = Tallboks(); const FVector2D S = M.Sted + FVector2D(8, TOPPEN), Pek = TilFlate(Mus); const double H = M.Str.Y - TOPPEN - 8.0; const int32 Antall = static_cast<int32>(N.folk.size()); const auto Navn = [this](int32 Id) { const slekt::Blad* A = Tall.bok.Finn(Id); return A ? Ord(A->navn) : FString(); };
	// peker man på et navn, lyser raden og kolonnen til den personen
	const int32 Lys = Over >= PERSONEN ? Over - PERSONEN : 0; const Baand* Under = nullptr; int32 Pa = -1, Pb = -1;

	P->Panel(S, FVector2D(NETTB, H), Farge(Bunnen), 0.0); P->Tekst(TEXT("Who feels what for whom"), S + FVector2D(8, 9), Farge(Gull)); if (N.utelatt) P->Tekst(FString::Printf(TEXT("%d of %d people"), Antall, Antall + N.utelatt), S + FVector2D(NETTB - 10, 9), Svak, 1.0, 1.0);
	if (Dra == EDra::Ingen) for (int32 I = 0; I < Antall; ++I) for (int32 J = 0; J < Antall; ++J) if (I != J && Nettrute(I, J).Har(Pek)) { Pa = I; Pb = J; Under = N.Mellom(N.folk[static_cast<size_t>(I)], N.folk[static_cast<size_t>(J)]); }
	for (int32 I = 0; I < Antall; ++I)
	{
		const int32 Id = N.folk[static_cast<size_t>(I)]; const FBoks V = Nettrute(I, -1), T = Nettrute(-1, I); const bool bLys = Lys == Id || Pa == I || Pb == I; if (Lys == Id) { P->Flate(V.Sted, FVector2D(V.Str.X * (Antall + 1), V.Str.Y - 1.0), Farge(Krem, 0.12f)); P->Flate(T.Sted, FVector2D(T.Str.X - 1.0, T.Str.Y * (Antall + 1)), Farge(Krem, 0.12f)); }
		const double St = FMath::Min(20.0, V.Str.Y - 1.0); Slektsansikt(Id, V.Sted + (V.Str - FVector2D(St, St)) * 0.5, St); Slektsansikt(Id, T.Sted + (T.Str - FVector2D(St, St)) * 0.5, St); P->Tekst(Navn(Id), V.Sted + FVector2D(-5.0, V.Str.Y * 0.5 - 5.0), bLys ? Farge(Gull) : FLinearColor::White, 1.0, 1.0);
		for (int32 J = 0; J < Antall; ++J)
		{
			const FBoks K = Nettrute(I, J); const FVector2D Str = K.Str - FVector2D(1, 1); if (I == J) continue; const Baand* Q = N.Mellom(Id, N.folk[static_cast<size_t>(J)]); P->Flate(K.Sted, Str, Q ? Farge(Rutefarge[static_cast<int32>(Q->slag)]) : Farge(Tom, 0.55f)); if (Q) Nettegn(*Q, K.Sted + Str * 0.5, Str.X); if (Pa == I && Pb == J) Sylen({K.Sted - FVector2D(1, 1), K.Str + FVector2D(1, 1)}, Farge(Krem));
		}
	}
	// nederst: hva tegnene betyr, eller hva de to man peker på, er for hverandre
	const FVector2D B = S + FVector2D(8, H - 18);
	if (Pa >= 0)
	{
		const int32 A1 = N.folk[static_cast<size_t>(Pa)], B1 = N.folk[static_cast<size_t>(Pb)]; FString T = Navn(A1) + TEXT(" and ") + Navn(B1) + TEXT(": "); T += Under ? FString(Slagnavn(Under->slag)).ToLower() : FString(TEXT("nothing special")); if (Under && Under->slekt && Under->slag != Slags::Slekt) T += TEXT(", and family"); if (Under && Under->par && Under->slag != Slags::Par) T += TEXT(", but still a couple");
		if (Under) if (const FString W = Ord(Hvorfor(*Under)); !W.IsEmpty()) T += TEXT(". ") + W; if (Under && Under->bare) T += TEXT(". Only ") + Navn(Under->bare) + TEXT(" feels this way"); P->Tekst(T, B, Farge(Krem));
	}
	else { double X = 0.0; for (const Slags Q : {Slags::Par, Slags::NaerVenn, Slags::Venn, Slags::Uvenn, Slags::Fiende, Slags::Slekt}) { P->Flate(B + FVector2D(X, -2), FVector2D(14, 14), Farge(Rutefarge[static_cast<int32>(Q)])); Baand Vis1; Vis1.slag = Q; Nettegn(Vis1, B + FVector2D(X + 7, 5), 14.0); const FString T = Q == Slags::Par ? FString(TEXT("Couple")) : FString(Slagnavn(Q)); P->Tekst(T, B + FVector2D(X + 18, 0), Svak); X += 18.0 + P->Bredde(T) + 12.0; } }

	// til høyre: de sterkeste båndene i hele bygda, også mellom dem som ikke fikk plass i rutenettet
	const double Hb = M.Str.X - 16.0 - NETTB - 8.0, Hy = (H - 8.0) * 0.5; for (int32 L = 0; L < 2; ++L)
	{
		const FVector2D S1 = S + FVector2D(NETTB + 8.0, L * (Hy + 8.0)); const int32 Alle1 = static_cast<int32>((L ? N.uvennskap : N.vennskap).size()); P->Panel(S1, FVector2D(Hb, Hy), Farge(Bunnen), 0.0); P->Tekst(L ? TEXT("Worst rivalries") : TEXT("Strongest friendships"), S1 + FVector2D(8, 9), Farge(Gull)); if (Alle1 > RADER) P->Tekst(FString::Printf(TEXT("%d of %d"), RADER, Alle1), S1 + FVector2D(Hb - 10, 9), Svak, 1.0, 1.0);
		if (!Alle1) P->Tekst(L ? TEXT("Nobody here has anything against anyone") : TEXT("Nobody has made friends yet"), S1 + FVector2D(8, 30), Svak);
		if (!L && !N.alene.empty()) { FString T = TEXT("No friends yet: "); const int32 Vist = FMath::Min(4, static_cast<int32>(N.alene.size())); for (int32 I = 0; I < Vist; ++I) T += (I ? TEXT(", ") : TEXT("")) + Navn(N.alene[static_cast<size_t>(I)]); if (const int32 Igjen = static_cast<int32>(N.alene.size()) - Vist) T += FString::Printf(TEXT(" and %d more"), Igjen); P->Tekst(T, S1 + FVector2D(8, Hy - 14), Svak); }
	}
	for (const FNettrad& Rd : Nettrader())
	{
		for (const auto& [Id, K] : {TPair<int32, FBoks>(Rd.Q.a, Rd.A), TPair<int32, FBoks>(Rd.Q.b, Rd.B)}) { const bool bO = Over == PERSONEN + Id && K.Har(Pek); if (bO) P->Panel(K.Sted, K.Str, Farge(0x3a4f86), 0.0); Slektsansikt(Id, K.Sted + FVector2D(1, 1), 18.0); P->Tekst(Navn(Id), K.Sted + FVector2D(23, 5), FLinearColor::White); }
		Nettegn(Rd.Q, FVector2D((Rd.A.Sted.X + Rd.A.Str.X + Rd.B.Sted.X) * 0.5, Rd.A.Sted.Y + 10.0), 18.0); const FString W = Rd.Q.par ? FString(TEXT("Still a couple")) : Rd.Q.slekt && Rd.Q.Godt() ? FString(TEXT("Family")) : Ord(Hvorfor(Rd.Q)); P->Tekst(W, Rd.B.Sted + FVector2D(Rd.B.Str.X + 10.0, 5), Svak);
	}
}
