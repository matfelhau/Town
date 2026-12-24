// Selvtesten som kjøres med -Selvtest -Virketall: sidene Health, Workplaces, Smithy og Wolves i statistikken. Se Statistikkflate.cpp og Kjerne/Virketall.cpp
#include "Spill.h"
#include "Peker.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

void ASkog::LagVirketalltest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Har = [this](int32 Fane, gard::stat::Kort K) { for (int32 I = 0; I < 12; ++I) { Tallknapp(FANEN + Fane); for (const FTallsted& Q : Tallknapper()) if (Q.Nr == SIDEN + I) { Tallknapp(Q.Nr); const TArray<FTallrute> L = Tallruter(); if (L.Num() && L[0].Kort == K) return true; break; } } return false; }; // åpner siden når den finnes
	const auto Rader = [this] { int32 N = 0; for (const FTallrute& T : Tallruter()) N += T.Rader.Num(); return N; };
	const auto Tikk = [this](int32 N) { for (int32 I = 0; I < N; ++I) { Bygd.Tikk(); Bygd.hendelser.clear(); Tall.Folg(Bygd, Bygd.teller); } };
	const auto Innenfor = [this] { const FBoks M = Tallboks(); for (const FTallsted& Q : Tallknapper()) if (Q.Boks.Sted.X < M.Sted.X || Q.Boks.Sted.X + Q.Boks.Str.X > M.Sted.X + M.Str.X) return false; return true; };

	Gjor([=, this] { Start = 0.0; Fart = 0; Mus = FVector2D(4, Vindu.Y * 0.5); Bygd = gard::Bygd(); Juks::Lag(Bygd, Juks::Oppsett::Stor, 4); Bygd.maalnr = 99; Bygd.fare = 0; Nullstill(false); Tall.Start(Bygd, Bygd.teller); }); Vent(1.0);
	Gjor([=, this] { Apne(EPanel::Tall); Sjekk(TEXT("sidene er borte til det er noe å vise"), !Har(1, gard::stat::Kort::Syke) && !Har(2, gard::stat::Kort::Smidd) && !Har(3, gard::stat::Kort::Ulver)); });
	Gjor([=, this]
	{
		// gruve, smie og legehytte, folk som arbeider der, og litt av hvert som går galt
		const FIntPoint B = Rute(Hjem()); int32 N = 0; int32 Bygget[3] = {}; for (const Slag S : {Slag::Gruvehus, Slag::Smie, Slag::Legehytte}) { for (int32 A = 6; A < 24 && Bygget[N] <= 0; ++A) for (int32 D = -A; D <= A && Bygget[N] <= 0; ++D) for (const FIntPoint Q : {FIntPoint(D, A), FIntPoint(A, D), FIntPoint(-A, D)}) if (Bygget[N] <= 0) Bygget[N] = Juks::Sett(Bygd, S, B.X + Q.X, B.Y + Q.Y); ++N; }
		Sjekk(TEXT("bygningene fikk plass"), Bygget[0] > 0 && Bygget[1] > 0 && Bygget[2] > 0); for (const Vare V : {VED, JERN, KULL, KAAL}) Juks::Gi(Bygd, V, 60);
		int32 I = 0; for (Folk& F : Bygd.folk) if (!F.barn) { const int32 Hvor = I < 3 ? 0 : I == 3 ? 1 : I == 4 ? 2 : -1; if (Hvor >= 0) if (const Ting& T = Bygd.ting.at(Bygget[Hvor]); true) Bygd.GiOppgave(F.id, T.x, T.y); ++I; }
		int32 S = 0; for (int32 K = static_cast<int32>(Bygd.folk.size()) - 1; K >= 0 && S < 4; --K) if (Folk& F = Bygd.folk[static_cast<size_t>(K)]; !F.barn && F.jobb != Jobb::Smi && F.jobb != Jobb::Lege) { if (S < 3) Juks::Saar(Bygd, F.id, 25 + 20 * S); else F.syk.tyngde = 40; ++S; }
		for (int32 D = 0; D < 6; ++D) { Tikk(DOGN / 2); if (D == 1 || D == 3) { Juks::Ulver(Bygd); Tall.Folg(Bygd, Bygd.teller); } Tikk(DOGN / 2); }
	});
	Gjor([=, this] { Tallrom = gard::stat::AARSTIDEN; Sjekk(TEXT("helsen har sin side"), Har(1, gard::stat::Kort::Syke) && Rader() >= 5 && Innenfor());
		// en sak som venter, skal ikke stikke fram bak panelet, og den kommer tilbake når panelet lukkes
		const auto For = Hentsaker; Hentsaker = [] { gard::saker::Sak S; S.tittel = "They want an alliance"; S.linje = "Larkfield"; S.frist = "1 day"; S.dager = 1; return std::vector<gard::saker::Sak>{S}; }; StellSaker(); const FVector2D Kant = Sakboks(0).Sted + FVector2D(Sakboks(0).Str.X - 3.0, 8.0);
		Sjekk(TEXT("lappen bak panelet er borte"), Saker.Num() == 1 && Sakskjult(0) && SakUnder(Kant * Flateskala()) < 0); Apent = EPanel::Ingen; Sjekk(TEXT("og er tilbake uten panelet"), !Sakskjult(0) && SakUnder(Kant * Flateskala()) == 0); Apent = EPanel::Tall; Hentsaker = For; StellSaker(); }); Vent(0.5); Ta(TEXT("98_health"));
	Gjor([=, this] { Sjekk(TEXT("smia har sin side"), Har(2, gard::stat::Kort::Smidd) && Rader() >= 3 && Innenfor()); }); Vent(0.5); Ta(TEXT("98b_smithy"));
	Gjor([=, this] { Sjekk(TEXT("gruva står på siden for arbeidsplassene"), Har(2, gard::stat::Kort::Hyttene) && Tall.Alt(gard::stat::R_GRUVEUT) > 0); }); Vent(0.5); Ta(TEXT("98c_workplaces"));
	// en skole med lærer og barn i alle aldre, noen dager
	Gjor([=, this]
	{
		const FIntPoint B = Rute(Hjem()); int32 Skole = -1; for (int32 A = 6; A < 26 && Skole <= 0; ++A) for (int32 D = -A; D <= A && Skole <= 0; ++D) for (const FIntPoint Q : {FIntPoint(D, A), FIntPoint(A, D), FIntPoint(D, -A), FIntPoint(-A, D)}) if (Skole <= 0) Skole = Juks::Sett(Bygd, Slag::Skole, B.X + Q.X, B.Y + Q.Y);
		int32 L = -1; for (const Folk& F : Bygd.folk) if (!F.barn && F.jobb == Jobb::Hogg && !Bygd.Sengeliggende(F)) L = F.id; if (L < 0) for (const Folk& F : Bygd.folk) if (!F.barn && !Bygd.Sengeliggende(F)) { L = F.id; break; }
		for (int32 I = 0; I < 6; ++I) if (const int32 Id = Juks::NyttBarn(Bygd, Bygd.folk[0].id, B.X, B.Y + 1); Id >= 0) { Bygd.Finn(Id)->alder = 5 + I; Bygd.VelgDag(Id, I % 3 == 2 ? skole::Vil::Arbeid : skole::Vil::Skole, Jobb::Baer); }
		Sjekk(TEXT("skolen fikk plass og lærer"), Skole > 0 && Bygd.VelgLaerer(Skole, L)); for (int32 D = 0; D < 8; ++D) { for (Folk& F : Bygd.folk) F.sult = tall::METT; Tikk(DOGN); }
		Sjekk(TEXT("skoledagene telles"), Tall.Alt(gard::stat::R_SKOLEDAGER) > 0);
	});
	Gjor([=, this] { Sjekk(TEXT("skolen har sin side"), Har(1, gard::stat::Kort::Skolen) && Rader() >= 3 && Innenfor()); }); Vent(0.5); Ta(TEXT("98e_school"));
	Gjor([=, this] { Sjekk(TEXT("ulvene har sin side"), Har(3, gard::stat::Kort::Ulver) && Tall.Alt(gard::stat::R_ULVENETTER) == 2 && Innenfor()); }); Vent(0.5); Ta(TEXT("98d_wolves"));
}
