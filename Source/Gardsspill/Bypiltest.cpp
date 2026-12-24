// Kjøres med -Selvtest -Bypil: byene på kartet. En by i kjent land har hus der den står på kartet, og en som ligger lenger unna, er en pil ved kanten
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

void ASkog::LagBypiltest()
{
	constexpr uint32 FRO = 3131835183u;
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto By = [this] { return Juks::NaermesteBy(Bygd); };
	const auto Midt = [this, By] { const nabo::By& B = Bygd.utland.byer[By()]; return FIntPoint(B.x + Bygd.HjorneX(), B.y + Bygd.HjorneY()); };
	const auto Hus = [this, By] { int32 N = 0; const byplan::Plan P1 = byplan::Lag(byplan::Fra(Bygd.utland.byer[By()], Bygd.Dag()), [this](int X, int Y) { return Bygd.Tomtegrunn(X + Bygd.HjorneX(), Y + Bygd.HjorneY()); }); for (const byplan::Sted& T : P1.steder) N += T.slag == byplan::Slag::Hus && Bygd.Synlig(T.x + T.b / 2 + Bygd.HjorneX(), T.y + T.h - 1 + Bygd.HjorneY()); return N; }; // de noen ser nå
	const auto Folk1 = [this](FIntPoint Q) { Juks::Avdekk(Bygd, Q.X, Q.Y, 30); int32 N = 0; for (int32 I = 0; I < 3; ++I) N += Juks::NyVoksen(Bygd, I % 2 == 0, false, Q.X, Q.Y) >= 0; for (int32 I = 0; I < 41; ++I) Bygd.Tikk(); FinnKjentland(); SettNabosyn(); return N; };
	Gjor([=, this]
	{
		Bygd.NyVerden(FRO, gard::Bygd::STOR); Nullstill(true); Start = 0.0; Fart = 0; Mus = FVector2D(2, 200) * Flateskala(); for (nabo::Vet& V : Bygd.utland.vet) V.dag = FMath::Max(V.dag, 0); // som om alle er hørt om
		FinnKjentland(); SettNabosyn(); Aapnekart(true);
	});
	Vent(1.0); Ta(TEXT("130_kart_lengre_unna"));
	Gjor([=, this]
	{
		// et klikk på kartet like ved prikken, og folk satt ut der
		FVector2D H, S; Kartflate(H, S); const FBox2D Syn = Kartsyn(); const FVector2D M(Midt()), Q(FMath::Clamp(M.X, Syn.Min.X + 6, Syn.Max.X - 6), FMath::Clamp(M.Y, Syn.Min.Y + 6, Syn.Max.Y - 6)); Aapnekart(false);
		const FIntPoint Der(FMath::FloorToInt32(Q.X), FMath::FloorToInt32(Q.Y)); const double Langt = (M - Q).Size(); Sjekk(*FString::Printf(TEXT("byen ligger %d ruter fra prikken ved kanten"), FMath::RoundToInt32(Langt)), Langt > 60.0);
		Sjekk(TEXT("folk satt ut ved prikken ser ingen hus"), Folk1(Der) == 3 && Hus() == 0); Kameramal = Kamera = (FVector2D(Der) + 0.5) * R; Zoommal = 1.2;
	});
	Vent(1.6); Ta(TEXT("131_ved_prikken"));
	Gjor([=, this] { const int32 N = Folk1(Midt()); Sjekk(TEXT("folk satt ut der byen er, ser husene"), N == 3 && Hus() > 0 && Bygd.utland.vet[By()].sett); Kameramal = Kamera = (FVector2D(Midt()) + 0.5) * R; Zoommal = 1.2; });
	Vent(1.6); Ta(TEXT("132_i_byen")); Gjor([this] { Aapnekart(true); }); Vent(1.0); Ta(TEXT("133_kart_med_byen"));
	Gjor([=, this] { const TArray<FBox2D>& K = Nabotegning.Kartnavn(); bool bFri = K.Num() > 6; for (int32 I = 1; I < K.Num(); ++I) bFri &= !K[0].Intersect(K[I]); Sjekk(TEXT("ingen by ligger oppå navnet på bygda vår"), bFri); }); // den første er vår egen
	// en kort beskjed står over kartet, og en som ikke får plass der, øverst på det. Topplinja er alltid fri
	const auto Fri = [this] { FVector2D H, S; Kartflate(H, S); const TArray<FMeldeboks> B = Meldebokser(); return bKart && B.Num() == 1 && !B[0].Boks.Treffer({H - FVector2D(0, 22), FVector2D(S.X, 20)}); };
	Gjor([=, this] { Meldinger.Reset(); Meld({TEXT("Ned died of old age"), nullptr, Farge(Krem)}); Meld({TEXT("Ada died of old age"), nullptr, Farge(Krem)}); Sjekk(TEXT("beskjeden dekker ikke topplinja på kartet"), Fri()); }); Vent(0.5); Ta(TEXT("134_beskjed_over_kartet"));
	Gjor([=, this] { Meldinger.Reset(); Meld({TEXT("Ned, who built the first house here and never left it, died of old age in the night"), nullptr, Farge(Krem)}); Sjekk(TEXT("en lang beskjed dekker heller ikke topplinja"), Fri());
		const TArray<FMeldeboks> B = Meldebokser(); Sjekk(TEXT("og ingen by, pil eller navn"), B.Num() == 1 && !Nabotegning.Kartnavn().ContainsByPredicate([&](const FBox2D& K) { return B[0].Boks.Treffer({K.Min, K.Max - K.Min}); })); }); Vent(0.5); Ta(TEXT("135_lang_beskjed"));
}
