// Selvtesten som kjøres med -Selvtest -Marked: bodene på markedsdagen, de som selger, og de som kommer for å se. Se Selvtest.cpp og Bytrinnbilde.h
#include "Spill.h"
#include "Kjerne/Juks.h"

using namespace gard;

void ASkog::LagMarkedstest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Til = [this](int32 Klokka) { while (Bygd.Klokke() != Klokka) Bygd.Tikk(); };
	const auto Bak = [this] { int32 N = 0; for (const gard::Bygd::Utsalg& U : Bygd.Boder()) if (const Folk* F = Bygd.Finn(U.hvem)) N += F->tx == U.x && F->ty == U.y - 1; return N; };
	const auto Foran = [this] { int32 N = 0; for (const Folk& F : Bygd.folk) for (const gard::Bygd::Utsalg& U : Bygd.Boder()) N += F.ty == U.y + 1 && FMath::Abs(F.tx - U.x) <= 1; return N; };

	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; Mus = FVector2D(4, Vindu.Y * 0.5); const Ting T = Bygd.ting.at(Bygd.Alle(Slag::Baal).front());
		for (int32 Y = -8; Y <= 8; ++Y) for (int32 X = -13; X <= 13; ++X) if (const Ting* Q = Bygd.Paa(T.x + X, T.y + Y); !Q || Q->slag != Slag::Lager) Juks::Rydd(Bygd, T.x + X, T.y + Y);
		for (const FIntPoint Q : {FIntPoint(-12, -6), FIntPoint(-7, -7), FIntPoint(8, -6), FIntPoint(-12, 1), FIntPoint(8, 1), FIntPoint(-12, 5), FIntPoint(8, 5)}) Juks::Sett(Bygd, Slag::Hus, T.x + Q.X, T.y + Q.Y);
		for (int32 I = 0; I < 16; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, false, T.x, T.y + 2);
		std::vector<int> Alle; for (const Folk& F : Bygd.folk) if (!F.barn) Alle.push_back(F.id); for (const int Id : Alle) if (Bygd.Finn(Id)->partner < 0) Juks::FinnPartner(Bygd, Id);
		Juks::Gi(Bygd, KAAL, 400); Juks::Gi(Bygd, VED, 200); Kameramal = FVector2D(T.x + 0.5, T.y + 0.5) * R; Zoommal = 1.6; SeEtterEndringer();
	});
	Gjor([=, this] { Sjekk(TEXT("det er ingen boder på en vanlig dag"), Bygd.Boder().empty()); for (int32 I = 0; I < 20 && (Bygd.Dag() < 7 || !Bygd.Markedsdag() || Bygd.Selgere().size() < 3); ++I) { Juks::Mat(Bygd, 20); Juks::Fram(Bygd, 1); } Sjekk(TEXT("flere husstander kommer på markedsdagen"), Bygd.Markedsdag() && Bygd.Selgere().size() >= 3); Bygd.bytrinnet = {}; Bygd.bytrinnet.trinn = bytrinn::Trinn::By; Bygd.bytrinnet.dag = Bygd.Dag(); Til(19); SeEtterEndringer(); });
	Vent(1.2); Ta(TEXT("99_bodene_er_satt_opp"));
	Gjor([=, this] { const std::vector<gard::Bygd::Utsalg> B = Bygd.Boder(); bool bLedig = B.size() >= 2; for (const gard::Bygd::Utsalg& U : B) for (int32 X = -1; X <= 1; ++X) bLedig &= Bygd.Fri(U.x + X, U.y); Sjekk(TEXT("bodene står der det er ledig"), bLedig); Til(38); SeEtterEndringer(); });
	Vent(1.5); Gjor([=, this] { Sjekk(TEXT("noen står bak minst to av bordene"), Bak() >= 2); Sjekk(TEXT("andre står foran bordene"), Foran() >= 2); Sjekk(TEXT("skjermen viser de samme bodene"), Bytrinnet.Boder().Num() == static_cast<int32>(Bygd.Boder().size()) && Bytrinnet.Oppe() == 1.0f); }); Ta(TEXT("99b_markedet"));
	Gjor([=, this] { const gard::Bygd::Utsalg U = Bygd.Boder().front(); Zoommal = 2.6; Kameramal = FVector2D(U.x + 0.5, U.y - 0.5) * R; }); Vent(1.2); Ta(TEXT("99c_en_bod"));
	Gjor([=, this] { gard::Bygd K; Sjekk(TEXT("markedet er det samme etter lasting"), K.Last(Bygd.Lagre()) && K.Boder().size() == Bygd.Boder().size()); Til(52); }); Vent(1.0); Gjor([=, this] { Sjekk(TEXT("bodene er borte etterpå"), Bygd.Boder().empty() && !Bytrinnet.Boder().Num()); });
}
