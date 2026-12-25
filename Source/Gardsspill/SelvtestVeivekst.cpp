// Selvtesten som kjøres med -Selvtest -Veivekst: den samme bygda mens folk selv gjør stiene til grusvei og så steinvei, sommer og vinter, på kartet, og et hus over grusen. Se Selvtest.cpp og Kjerne/Veivekst.h
#include "Spill.h"
#include "Kjerne/Juks.h"

#include "../../Tester/storbygd.h"
#include "InputKeyEventArgs.h"

using namespace gard;

void ASkog::LagVeiveksttest()
{
	constexpr int32 BEBOERE = 24;
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Lagt = [this](veinett::Slag S) { int32 N = 0; for (const auto& [P1, Q] : Bygd.veier.lagt) N += Q == S; return N; }; const TSharedRef<bool> Sagt = MakeShared<bool>(false);
	const auto Dager = [=, this](int32 N) { for (int32 D = 0; D < N; ++D) { for (const Vare V : {KAAL, FISK, VED, STEIN}) Juks::Gi(Bygd, V, BEBOERE * 4); for (int32 I = 0; I < DOGN; ++I) { Bygd.Tikk(); for (const auto& H : Bygd.hendelser) *Sagt |= H.tekst == veivekst::TRINN[1].nytt; Bygd.hendelser.clear(); } } Tall.Start(Bygd, Bygd.teller); Meldinger.Reset(); };

	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; Mus = FVector2D(4, Vindu.Y * 0.5); Bygd = storbygd::Verden(144, 102, 144, 102, BEBOERE); Bygd.tikk = 500; Bygd.bytrinnet = {}; Vis.Reset(); Fnugg.Reset(); Fall.Reset(); Skygger.Tom(); Taaken.Tom(); Sloret.Tom(); Lysner.Reset(); FinnKjentland(); Rest = 0.0; Dagvist = Bygd.Dag();
		Dager(1); SeEtterEndringer(); Zoommal = 1.35; Kamera = Kameramal = Hjem();
	});
	Vent(1.5); Ta(TEXT("130_stier")); Gjor([=, this] { Sjekk(TEXT("den første dagen er det bare stier"), Bygd.veier.lagt.empty()); Dager(6); Sjekk(TEXT("så legger folk grus der de går mest, uten at noen bestiller det"), Lagt(veinett::Slag::Grus) >= veinett::MIN_FORSLAG && *Sagt); }); Vent(1.5); Ta(TEXT("130b_grus"));
	Gjor([=, this] { const auto& G = Bygd.veier.lagt.begin()->first; Sjekk(TEXT("skrittene høres som på stein"), Underlaget(G.first + Bygd.HjorneX(), G.second + Bygd.HjorneY()) == EUnderlag::Stein); Bygd.bytrinnet = {bytrinn::Trinn::Landsby, 0, Bygd.Dag()}; Dager(16); Sjekk(TEXT("i landsbyen blir den mest brukte grusen til stein"), Lagt(veinett::Slag::Vei) >= veinett::MIN_FORSLAG); }); Vent(1.5); Ta(TEXT("130c_stein"));
	Gjor([=, this] { Dager(24); Zoommal = 1.0; }); Vent(1.5); Ta(TEXT("130d_to_aar_senere")); Gjor([this] { Juks::Til(Bygd, Aarstid::Vinter); Sno = 1.0; Zoommal = 1.35; }); Vent(1.5); Ta(TEXT("130e_vinter")); Gjor([this] { Juks::Til(Bygd, Aarstid::Sommer); Sno = 0.0; InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::M, IE_Pressed, 1.0f)); }); Vent(0.3); Ta(TEXT("130f_kart")); Gjor([=, this] { Sjekk(TEXT("kartet viser grusen også"), bKart && Kartbilde.Veistreker() > 0); InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::M, IE_Pressed, 1.0f)); });
}
