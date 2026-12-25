// Selvtesten som kjøres med -Selvtest -Gater: den samme byen før og etter at folk har lagt torg og brolagte gater selv, med lykter, dag og natt, sommer og vinter. Se Selvtest.cpp, Kjerne/Veivekst.h og Gatelykter.h
#include "Spill.h"
#include "Kjerne/Juks.h"

#include "../../Tester/storbygd.h"

using namespace gard;

void ASkog::LagGatetest()
{
	constexpr int32 BEBOERE = 48;
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Gater = [this] { int32 N = 0; for (const auto& [P1, Q] : Bygd.veier.lagt) N += Q == veinett::Slag::Gate; return N; }; const TSharedRef<int32> Sagt = MakeShared<int32>(0), Lys = MakeShared<int32>(0);
	const auto Dager = [=, this](int32 N) { for (int32 D = 0; D < N; ++D) { for (const Vare V : {KAAL, FISK, VED, STEIN}) Juks::Gi(Bygd, V, BEBOERE * 4); for (int32 I = 0; I < DOGN; ++I) { Bygd.Tikk(); for (const auto& H : Bygd.hendelser) *Sagt |= (H.tekst == veivekst::TORGNYTT) | (H.tekst == veivekst::TRINN[0].nytt) << 1; Bygd.hendelser.clear(); } } Tall.Start(Bygd, Bygd.teller); Meldinger.Reset(); };
	const auto Klokka = [this](int32 T) { Bygd.tikk += (T - Bygd.tikk % DOGN + DOGN) % DOGN; };
	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; Mus = FVector2D(4, Vindu.Y * 0.5); Bygd = storbygd::Verden(144, 102, 144, 102, BEBOERE, 7, veivekst::TORG_B + 2); Bygd.tikk = 500; Bygd.bytrinnet = {bytrinn::Trinn::Landsby, 0, Bygd.Dag()}; Vis.Reset(); Fnugg.Reset(); Fall.Reset(); Skygger.Tom(); Taaken.Tom(); Sloret.Tom(); Lysner.Reset(); FinnKjentland(); Rest = 0.0; Dagvist = Bygd.Dag();
		for (int32 D = 0; D < 26; ++D) { Bygd.bytrinnet = {bytrinn::Trinn::Landsby, 0, Bygd.Dag()}; Dager(1); }
		Bygd.bytrinnet = {bytrinn::Trinn::By, 0, Bygd.Dag()}; Klokka(500); SeEtterEndringer(); Zoommal = 1.35; Kamera = Kameramal = Hjem();
	});
	Vent(1.5); Ta(TEXT("131_by_foer")); Gjor([=, this] { Sjekk(TEXT("en landsby har verken gater eller lykter"), !Gater() && Gatelykter.Steder().IsEmpty()); });
	Gjor([=, this] { Dager(40); Klokka(500); }); Vent(1.5); Ta(TEXT("131b_by_etter"));
	Gjor([=, this]
	{
		Sjekk(TEXT("folk har brolagt torget og gater, og sagt fra om det"), Gater() > 60 && (*Sagt & 1)); const TArray<FVector2D>& L = Gatelykter.Steder(); bool bFrie = true, bSpredt = true;
		for (int32 I = 0; I < L.Num(); ++I) { const int32 X = FMath::FloorToInt32(L[I].X / 32.0), Y = FMath::FloorToInt32(L[I].Y / 32.0); bFrie &= Bygd.Fri(X, Y) && !Bygd.Paa(X, Y) && !Bygd.Veien(X, Y); for (int32 J = 0; J < I; ++J) bSpredt &= FVector2D::Distance(L[I], L[J]) > 96.0; }
		Sjekk(TEXT("det står lykter langs gatene"), L.Num() >= 4); Sjekk(TEXT("ingen lykt står i et hus eller i gata, og aldri to tett sammen"), bFrie && bSpredt); Sjekk(TEXT("tingene på plassen står fortsatt på torget"), Bytrinnet.Tingene().Num() >= 2); *Lys = Lamper.Num();
	});
	Gjor([=, this] { Klokka(DOGN - 40); }); Vent(1.5); Ta(TEXT("131c_natt")); Gjor([=, this] { Sjekk(TEXT("lyktene lyser om natten"), Lamper.Num() >= *Lys + 4); Zoommal = 1.0; }); Vent(1.5); Ta(TEXT("131d_natt_langt_fra"));
	Gjor([=, this] { Klokka(500); Juks::Til(Bygd, Aarstid::Vinter); Sno = 1.0; Zoommal = 1.35; }); Vent(1.5); Ta(TEXT("131e_vinter"));
}
