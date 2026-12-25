// Selvtesten som kjøres med -Selvtest -Byen: byoversikten i en liten og en stor bygd, og hva klikkene fører til. Se Selvtest.cpp og Byflate.cpp
#include "Spill.h"
#include "Peker.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

#include "InputKeyEventArgs.h"

using namespace gard;
using namespace tegning;

void ASkog::LagByentest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Tast = [this](const FKey& K) { InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.0f)); }; const auto Bort = [this] { Mus = FVector2D(4, Vindu.Y * 0.5); };
	const auto Pa = [this](int32 Nr) { for (const FTallsted& Q : Byfelter()) if (Q.Nr == Nr) { Mus = (Q.Boks.Sted + Q.Boks.Str * 0.5) * Flateskala(); return ByfeltUnder(Mus) == Nr; } return false; };
	const auto Velger = [=, this](int32 Nr) { if (Apent != EPanel::Byen) Knapp(4); const bool b = Pa(Nr); Trykk(); Slipp(); return b; }; const auto Ledige = [this] { int32 N = 0; for (const Folk& F : Bygd.folk) N += !F.barn && F.jobb == Jobb::Ingen; return N; };
	// alt skal stå inni siden, og ingen felter skal ligge over hverandre
	const auto Ryddig = [this] { const FBoks B = Byplass().Boks; const TArray<FTallsted> L = Byfelter(); for (int32 I = 0; I < L.Num(); ++I) { if (!B.Har(L[I].Boks.Sted) || !B.Har(L[I].Boks.Sted + L[I].Boks.Str - 0.5)) return false; for (int32 J = 0; J < I; ++J) if (L[I].Boks.Treffer(L[J].Boks)) return false; } return true; };

	Gjor([=, this] { Start = 0.0; Fart = 0; Bort(); Tast(EKeys::O); Sjekk(TEXT("O åpner oversikten"), Apent == EPanel::Byen && Byen().folk == 4 && Ryddig()); }); Vent(0.4); Gjor([this] { Sjekk(TEXT("det som mangler til våren får plass i feltet"), bVaarrom); }); Ta(TEXT("97_den_forste_dagen"));
	Gjor([=, this] { const double Z = Zoommal; Tast(EKeys::MouseScrollUp); Sjekk(TEXT("hjulet zoomer ikke kartet bak"), Zoommal == Z); Mus = (Kartikon().Sted + Kartikon().Str * 0.5) * Flateskala(); Trykk(); Slipp(); Sjekk(TEXT("knappene bak får ingen klikk"), !bKart && Apent == EPanel::Byen); Tast(EKeys::Escape); Sjekk(TEXT("Esc lukker den"), Apent == EPanel::Ingen && !bMeny);
		Mus = (Oversiktikon().Sted + Oversiktikon().Str * 0.5) * Flateskala(); Trykk(); Slipp(); Sjekk(TEXT("knappen åpner den"), Apent == EPanel::Byen); Sjekk(TEXT("krysset lukker den"), Velger(BYLUKK) && Apent == EPanel::Ingen);
		Sjekk(TEXT("rådet om senger åpner boligene"), Velger(BYRAAD) && Apent == EPanel::Bygg && Byggfane == BOLIGER);
		Apne(EPanel::Ingen); Knapp(4); Kortfane = KORT_OM; Sjekk(TEXT("rådet om jobb åpner jobbene til en som ikke har noen"), Velger(BYRAAD + 1) && Bygd.Finn(Valgt) && Bygd.Finn(Valgt)->jobb == Jobb::Ingen && Kortside() == KORT_JOBB); Bort(); });
	// en beskjed står i toppen, og dekker verken fanene, krysset eller navnet på bygda
	Gjor([=, this] { Apne(EPanel::Ingen); Knapp(4); Meldinger.Reset(); { FMelding Ny{TEXT("Bo is starving"), nullptr, tegning::Farge(0xff8a7c)}; Ny.Folk = {Bygd.folk[0].id}; Ny.bIlle = true; Meld(Ny); } const TArray<FMeldeboks> M = Meldebokser(); bool bFri = M.Num() == 1; for (const FMeldeboks& Q : M) { bFri &= !Q.Boks.Treffer(Byplass().Banner); for (const FTallsted& F : Byfelter()) bFri &= !Q.Boks.Treffer(F.Boks); } Sjekk(TEXT("beskjeden dekker ikke noe i oversikten"), bFri); Mus = FVector2D(-1, -1); }); Vent(0.3); Ta(TEXT("97g_beskjed_i_toppen")); Gjor([=, this] { Meldinger.Reset(); Bort(); });
	// lite mat: kortet gir de ledige jobb, og siden blir stående
	Gjor([=, this] { Juks::Ta(Bygd, KAAL, 100000); Juks::Ta(Bygd, BAER, 100000); Juks::Ta(Bygd, FISK, 100000); Apne(EPanel::Ingen); Knapp(4); Sjekk(TEXT("uten mat er det en sak"), Byen().kort.size() == 1 && Ledige() == 4); Pa(BYKORT); }); Vent(0.3); Ta(TEXT("97b_ingen_mat"));
	Gjor([=, this] { const int32 N = Byen().kort[0].antall; Sjekk(TEXT("knappen sender så mange som trengs på fiske"), N > 0 && Velger(BYKORT) && Ledige() == 4 - N && Apent == EPanel::Byen && Bygd.folk[0].jobb == Jobb::Fiske); Bort(); });
	// en stor bygd med familier, hus, byer og innflytelse, rett før vinteren
	Gjor([=, this]
	{
		Apne(EPanel::Ingen); const FIntPoint B = Rute(Hjem()); for (int32 I = 0; I < 18; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, I % 6 == 5, 0, 0); for (int32 I = 0; I < 8; ++I) Juks::NyttBarn(Bygd, Bygd.folk[static_cast<size_t>(I)].id, 0, 0);
		for (const FIntPoint Q : {FIntPoint(-8, -5), FIntPoint(4, -5), FIntPoint(-8, 3), FIntPoint(5, 4)}) { for (int32 Y = -1; Y <= 3; ++Y) for (int32 X = -1; X <= 4; ++X) Juks::Rydd(Bygd, B.X + Q.X + X, B.Y + Q.Y + Y); Juks::Sett(Bygd, Slag::Hus, B.X + Q.X, B.Y + Q.Y); }
		int32 I = 0; for (Folk& F : Bygd.folk) { if (!F.barn) Bygd.GiJobb(F.id, I++ < 3 ? Jobb::Ingen : static_cast<Jobb>(1 + I % 5)); F.sult = tall::METT; } Juks::Til(Bygd, Aarstid::Host); Juks::Gi(Bygd, KAAL, 400); Juks::Gi(Bygd, VED, 20); Juks::Gi(Bygd, STEIN, 1000); Bygd.aand.konto.poeng = 14;
		for (size_t N = 0; N < Bygd.utland.byer.size() && N < 3; ++N) { auto& V = Bygd.utland.vet[N]; V.sett = true; V.dag = Bygd.Dag() - static_cast<int>(N) * 4; } SeEtterEndringer(); Bort();
	});
	Vent(1.5); Gjor([=, this] { Knapp(4); const byoversikt::Oversikt& O = Byen(); Sjekk(TEXT("alle er med, og hver av dem kan klikkes på"), Byplass().Hoder.Num() == static_cast<int32>(Bygd.folk.size()) && O.folk == Byplass().Hoder.Num()); Sjekk(TEXT("alt står ryddig"), Ryddig()); if (Byplass().Hoder.Num()) Pa(BYPERSON + Byplass().Hoder[9].Id); }); Vent(0.6); Ta(TEXT("97c_en_stor_bygd"));
	Gjor([=, this]
	{
		const FVector2D For = Vindu; bool bAlle = true; for (const FVector2D& V : {FVector2D(1024, 768), FVector2D(1280, 800), FVector2D(2560, 1080)}) { Vindu = V; bAlle &= Ryddig(); } Vindu = For; Sjekk(TEXT("det er ryddig i andre formater også"), bAlle);
		const int32 Hvem = Byplass().Hoder[3].Id; Sjekk(TEXT("et ansikt åpner personkortet"), Velger(BYPERSON + Hvem) && Valgt == Hvem && Apent == EPanel::Ingen); Sjekk(TEXT("People fører til tabellen over folk"), Velger(BYFOLK) && Apent == EPanel::Tall && Tallslag() == TALL_FOLK); Sjekk(TEXT("Forecast fører til prognosen"), Velger(BYVAAR) && Apent == EPanel::Tall && Tallslag() == TALL_PROGNOSE);
		if (Byen().byer) { Sjekk(TEXT("Towns åpner de andre byene"), Velger(BYNABOER) && Nabotegning.Apent() && Apent == EPanel::Ingen); if (Byen().naboer.size()) Sjekk(TEXT("en by åpner sin egen side"), Velger(BYNABO) && Nabotegning.Apent()); Nabotegning.Lukk(); Sjekk(TEXT("Send a sign åpner panelet for tegnene"), Velger(BYAAND) && Apent == EPanel::Aand); }
		Knapp(4); Bort();
	});
	// noen er hardt såret, og det er ingen lege
	Gjor([=, this] { Juks::Saar(Bygd, Bygd.folk[5].id, 60); Bysett = -1.0; Apne(EPanel::Ingen); Knapp(4); Bort(); Sjekk(TEXT("de sårede står først"), !Byen().raad.empty() && Byen().raad[0].ikon == "legehytte"); }); Vent(0.3); Ta(TEXT("97f_en_er_saaret"));
	Gjor([=, this] { Sjekk(TEXT("rådet åpner legehytta i byggemenyen"), Velger(BYRAAD) && Apent == EPanel::Bygg && Byggfane == VAKTBYGG); Knapp(4); Bort(); });
	// veldig mange: ansiktene blir mindre, og ingenting går utenfor
	Gjor([=, this] { for (int32 I = 0; I < 90; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, I % 7 == 6, 0, 0); SeEtterEndringer(); Bysett = -1.0; Sjekk(TEXT("det er plass til 120"), Ryddig() && Byplass().Hoder.Num() == static_cast<int32>(Bygd.folk.size())); }); Vent(1.5); Ta(TEXT("97d_120_folk"));
	Gjor([=, this] { Juks::Til(Bygd, Aarstid::Vinter); Sno = 1.0; Bysett = -1.0; }); Vent(1.0); Ta(TEXT("97e_om_vinteren"));
}
