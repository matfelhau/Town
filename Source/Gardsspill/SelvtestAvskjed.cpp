// Selvtesten som kjøres med -Selvtest -Avskjed: familien og vennene ved bålet før noen drar i krig, følget som går, og mottakelsen når de er hjemme igjen. Se Selvtest.cpp og Kjerne/Avskjed.h
#include "Spill.h"
#include "Kjerne/Juks.h"

using namespace gard;

void ASkog::LagAvskjedstest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Til = [this](int32 Klokka) { while (Bygd.Klokke() != Klokka) Bygd.Tikk(); }; const auto Morgen = [this] { do Bygd.Tikk(); while (Bygd.tikk % DOGN); };
	const auto Med = [this](samling::Slag S) { int32 N = 0; for (const Folk& F : Bygd.folk) { const samling::Samling* A = Bygd.Samlingen(F); N += A && A->slag == S; } return N; };
	const auto Meldt = [this](const char* T) { for (const Hendelse& H : Bygd.hendelser) if (H.tekst.find(T) != std::string::npos) return true; return false; };
	struct FHusk { int32 Flokk = -1, Folk = 0; std::vector<int> Drar; }; const TSharedPtr<FHusk> H = MakeShared<FHusk>();

	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; Mus = FVector2D(4, Vindu.Y * 0.5); const Ting T = Bygd.ting.at(Bygd.Alle(Slag::Baal).front());
		for (int32 I = 0; I < 8; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, false, T.x, T.y + 2);
		std::vector<int> Alle; for (const Folk& F : Bygd.folk) if (!F.barn) Alle.push_back(F.id); for (const int Id : Alle) if (Bygd.Finn(Id)->partner < 0) Juks::FinnPartner(Bygd, Id);
		for (const int Id : Alle) if (H->Drar.size() < 1 && Bygd.Finn(Id)->partner >= 0) { H->Drar.push_back(Id); Juks::NyttBarn(Bygd, Id, T.x, T.y + 1); }
		for (int32 I = 0; I < 4; ++I) if (Folk* F = Bygd.Finn(Alle[Alle.size() - 1 - I]); F && F->id != H->Drar[0]) { auto& K = F->person.kjente[H->Drar[0]]; K.nivaa = person::Forhold::Venn; K.tall = 60; }
		Juks::Mat(Bygd, 20); Juks::Ved(Bygd, 5); Morgen(); Kameramal = FVector2D(T.x + 0.5, T.y + 0.5) * R; Zoommal = 2.0; Bygd.hendelser.clear(); SeEtterEndringer();
	});
	Gjor([=, this]
	{
		H->Folk = static_cast<int32>(Bygd.folk.size()); H->Flokk = Juks::Krigsferd(Bygd, 3, H->Drar[0]); Sjekk(TEXT("tre skal dra i krig"), H->Flokk > 0); Sjekk(TEXT("de er hjemme til de har tatt farvel"), Bygd.Ute() == 0 && static_cast<int32>(Bygd.folk.size()) == H->Folk);
		Til(11); Sjekk(TEXT("familien og vennene er kommet"), Med(samling::Slag::Avreise) >= 4); Sjekk(TEXT("det kommer en beskjed"), Meldt("to see off")); SeEtterEndringer();
	});
	Vent(1.5); Ta(TEXT("99_tar_farvel"));
	Gjor([=, this] { gard::Bygd K; Sjekk(TEXT("avskjeden er den samme etter lasting"), K.Last(Bygd.Lagre()) && K.avskjeder == Bygd.avskjeder); Til(17); Sjekk(TEXT("følget er gått"), Bygd.Ute() == 3 && !Bygd.Finn(H->Drar[0]) && Med(samling::Slag::Avreise) == 0); SeEtterEndringer(); });
	Vent(1.2); Ta(TEXT("99b_folget_er_gaatt"));
	Gjor([=, this] { Sjekk(TEXT("de er på vei hjem"), Juks::Vend(Bygd, H->Flokk)); Morgen(); Sjekk(TEXT("alle tre kom hjem"), Bygd.Ute() == 0 && Bygd.Finn(H->Drar[0])); Bygd.hendelser.clear(); Til(22); Sjekk(TEXT("de blir tatt imot"), Med(samling::Slag::Hjemkomst) >= 4 && Meldt("home")); SeEtterEndringer(); });
	Vent(1.5); Ta(TEXT("99c_hjemme_igjen"));
	Gjor([=, this] { Til(26); Sjekk(TEXT("alle går til sitt etterpå"), Med(samling::Slag::Hjemkomst) == 0 && Bygd.avskjeder.Tom()); });
}
