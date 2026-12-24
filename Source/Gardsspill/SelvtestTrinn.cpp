// Selvtesten som kjøres med -Selvtest -Trinn: husene og plassen rundt bålet i en leir, en landsby, en by og en storby. Se Selvtest.cpp og Bytrinnbilde.h
#include "Spill.h"
#include "Kjerne/Juks.h"

using namespace gard;

void ASkog::LagTrinntest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Paa = [this](bytrinn::Trinn T) { int32 N = 0; for (const int Id : Bygd.Alle(Slag::Hus)) N += Bytrinnet.Huset(Bygd, Id) == static_cast<int32>(T); return N; };
	const auto Blir = [this](bytrinn::Trinn T) { Bygd.bytrinnet = {}; Bygd.bytrinnet.trinn = T; Bygd.bytrinnet.dag = Bygd.Dag(); };
	const auto Fritt = [this] { for (const FPlassbilde::FTing* Q : Bytrinnet.Tingene()) { const FVector2D F = FPlassbilde::Fot(*Q, Bytrinnet.Midt()) / R; if (!Bygd.Fri(FMath::FloorToInt32(F.X), FMath::FloorToInt32(F.Y - 0.1))) return false; } return true; };

	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; Mus = FVector2D(4, Vindu.Y * 0.5); const Ting T = Bygd.ting.at(Bygd.Alle(Slag::Baal).front());
		for (int32 Y = -8; Y <= 8; ++Y) for (int32 X = -13; X <= 13; ++X) if (Bygd.Alle(Slag::Lager).empty() || !Bygd.Paa(T.x + X, T.y + Y) || Bygd.Paa(T.x + X, T.y + Y)->slag != Slag::Lager) Juks::Rydd(Bygd, T.x + X, T.y + Y);
		for (const FIntPoint Q : {FIntPoint(-12, -6), FIntPoint(-7, -7), FIntPoint(8, -6), FIntPoint(-12, 1), FIntPoint(8, 1), FIntPoint(-7, 4), FIntPoint(3, 4)}) Juks::Sett(Bygd, Slag::Hus, T.x + Q.X, T.y + Q.Y);
		for (int32 I = 0; I < 8; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, I % 4 == 3, T.x, T.y + 2);
		Juks::Gi(Bygd, KAAL, 200); Juks::Gi(Bygd, VED, 200);
		Kameramal = FVector2D(T.x + 0.5, T.y + 0.5) * R; Zoommal = 1.6; SeEtterEndringer(); Bytrinnet.Nullstill();
	});
	Vent(1.5); Gjor([=, this] { Sjekk(TEXT("i en leir er alle husene enkle"), Bygd.Alle(Slag::Hus).size() >= 6 && Paa(bytrinn::Trinn::Leir) == static_cast<int32>(Bygd.Alle(Slag::Hus).size())); Sjekk(TEXT("teltene står bare der det er ledig"), Bytrinnet.Tingene().Num() > 2 && Fritt() && !Bytrinnet.HarBunn()); }); Ta(TEXT("98_leir"));
	Gjor([=, this] { const int Id = Bygd.Alle(Slag::Hus).front(); Bygd.Stell(Id, husbygg::Tak::Bla, husbygg::Dor::Rod, 0, false); Sjekk(TEXT("et hus spilleren har pyntet, beholder fargene"), Bytrinnet.Huset(Bygd, Id) == -1); });
	// opprykk: plassen med en gang, og husene ett og ett
	Gjor([=, this] { Blir(bytrinn::Trinn::Landsby); }); Vent(0.6); Gjor([=, this] { Sjekk(TEXT("plassen skifter samme dag"), Bytrinnet.Trinn() == 1 && Bytrinnet.HarBunn()); Sjekk(TEXT("husene er ikke ferdige samme dag"), Paa(bytrinn::Trinn::Landsby) == 0); });
	Gjor([=, this] { Juks::Fram(Bygd, 3); const int32 N = Paa(bytrinn::Trinn::Landsby); Sjekk(TEXT("noen hus er ferdige etter tre dager"), N > 0 && N < static_cast<int32>(Bygd.Alle(Slag::Hus).size())); Juks::Fram(Bygd, 3); Sjekk(TEXT("alle er ferdige etter seks dager"), Paa(bytrinn::Trinn::Landsby) == static_cast<int32>(Bygd.Alle(Slag::Hus).size())); });
	Gjor([=, this] { gard::Bygd K; Sjekk(TEXT("bygda kan lagres og lastes med valgene"), K.Last(Bygd.Lagre()) && K.stelt.size() == 1 && K.bytrinnet == Bygd.bytrinnet); });
	Vent(1.0); Ta(TEXT("98b_landsby"));
	Gjor([=, this] { Blir(bytrinn::Trinn::By); Bytrinnet.Nullstill(); }); Vent(1.0); Gjor([=, this] { Sjekk(TEXT("byen har plass og bare ting der det er ledig"), Bytrinnet.HarBunn() && Bytrinnet.Tingene().Num() > 2 && Fritt()); }); Ta(TEXT("98c_by"));
	Gjor([=, this] { Blir(bytrinn::Trinn::Storby); Bytrinnet.Nullstill(); }); Vent(1.0); Ta(TEXT("98d_storby"));
	Gjor([=, this] { const int32 N = Bytrinnet.Tingene().Num(); const FPlassbilde::FTing* Q = Bytrinnet.Tingene()[N - 1]; const FVector2D F = FPlassbilde::Fot(*Q, Bytrinnet.Midt()) / R; Juks::Sett(Bygd, Slag::Tre, FMath::FloorToInt32(F.X), FMath::FloorToInt32(F.Y - 0.1)); SeEtterEndringer(); });
	Vent(1.0); Gjor([=, this] { Sjekk(TEXT("tingen viker når noe settes der"), Fritt()); }); Gjor([this] { Juks::Til(Bygd, Juks::Klokke::Natt); }); Vent(1.5); Ta(TEXT("98e_storby_natt"));
	Gjor([this] { Juks::Til(Bygd, Aarstid::Vinter); Sno = 1.0; }); Vent(1.5); Ta(TEXT("98f_storby_vinter"));
	Gjor([=, this] { Blir(bytrinn::Trinn::Leir); Bytrinnet.Nullstill(); }); Vent(1.0); Ta(TEXT("98g_leir_vinter"));
}
