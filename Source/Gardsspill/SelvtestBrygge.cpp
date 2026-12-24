// Selvtesten som kjøres med -Selvtest -Brygge: brygga kommer der folk fisker, viker for en bru, og endrer ingen regler. Se Bryggeflate.cpp
#include "Spill.h"
#include "Kjerne/Juks.h"

using namespace gard;

void ASkog::LagBryggetest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Dit = [this] { Kameramal = (FVector2D(Brygga.Land()) + 0.5) * R; Zoommal = 2.4; Mus = FVector2D(Vindu.X * 0.5, 4); };
	const auto Fisker = [this] { for (const Folk& F : Bygd.folk) if (F.plan.gjor == Gjor::Arbeid && F.plan.jobb == Jobb::Fiske && F.plan.begynt && FIntPoint(F.x, F.y) == Brygga.Land()) return &F; return static_cast<const Folk*>(nullptr); };

	Gjor([=, this] { Bygd = gard::Bygd(); Bygd.NyVerden(6, 41); Bygd.maalnr = 99; Nullstill(false); Start = 0.0; Fart = 0; Tall.Start(Bygd, Bygd.teller); }); Vent(0.3);
	Gjor([=, this]
	{
		Sjekk(TEXT("det er ingen brygge før noen fisker"), !Brygga.Finnes());
		const auto Ferdig = [&] { const int32 T = Bygd.tikk % DOGN; return Brygga.Finnes() && T > 1000 && T < 3000 && Fisker(); };
		for (int32 I = 0; I < 8 * DOGN && !Ferdig(); ++I) { if (I % DOGN == 0) { Juks::Gi(Bygd, KAAL, 60); Juks::Gi(Bygd, VED, 60); for (const Folk& F : Bygd.folk) if (!F.barn) Bygd.GiJobb(F.id, Jobb::Fiske); } Bygd.Tikk(); Bygd.hendelser.clear(); Tall.Folg(Bygd, Bygd.teller); Brygga.Stell(Bygd, 0.0); }
		Sjekk(TEXT("brygga kommer der folk fisker"), Brygga.Finnes()); bool bVann = Brygga.Alle().Num() == 5; for (const FIntPoint& Q : Brygga.Alle()) bVann &= Bygd.Fiskevann(Q.X, Q.Y) && !Bygd.Veien(Q.X, Q.Y) && !Bygd.Paa(Q.X, Q.Y); Sjekk(TEXT("den ligger bare i åpent vann, og begynner på land folk kan gå på"), bVann && Bygd.Fri(Brygga.Land().X, Brygga.Land().Y)); Dit(); Kamera = Kameramal;
	});
	Vent(1.6); Gjor([=, this] { const Folk* F = Fisker(); Fart = 1; Sjekk(TEXT("noen fisker fra brygga"), F != nullptr); }); Vent(1.3);
	Gjor([=, this] { const Folk* F = Fisker(); const FVis* V = F ? Vis.Find(F->id) : nullptr; Sjekk(TEXT("den som fisker, står ytterst på brygga"), V && Brygga.Paa(FMath::FloorToInt32(V->Sted.X / R), FMath::FloorToInt32(V->Sted.Y / R))); Fart = 0; }); Vent(0.2); Ta(TEXT("160_brygga"));
	Gjor([=, this] { const FIntPoint For = Brygga.Land(); const std::string S = Bygd.Lagre(); FBryggeflate Ny; Ny.Stell(Bygd, 0.0); Sjekk(TEXT("brygga endrer ikke bygda, og finnes igjen etter lasting"), Bygd.Lagre() == S && Ny.Finnes()); Sjekk(TEXT("den blir liggende"), Brygga.Land() == For); Bygd.tikk += 4700 - Bygd.tikk % DOGN; }); Vent(1.0); Ta(TEXT("161_natt"));
	Gjor([=, this] { Juks::Til(Bygd, Aarstid::Vinter); Bygd.tikk += 2000 - Bygd.tikk % DOGN; Sno = 1.0; }); Vent(1.0); Ta(TEXT("162_vinter"));
	Gjor([=, this] { const FIntPoint Q = Brygga.Alle()[0]; Bygd.veier.Bestill({Q.X - Bygd.HjorneX(), Q.Y - Bygd.HjorneY()}, veinett::Slag::Bru); Bygd.tikk += 50; Brygga.Stell(Bygd, 0.0); Sjekk(TEXT("brygga viker når det bestilles ei bru der"), !Brygga.Paa(Q.X, Q.Y)); });
	Gjor([=, this] { Bygd = gard::Bygd(); Bygd.NyVerden(7, 41); Nullstill(false); Brygga.Stell(Bygd, 0.0); Sjekk(TEXT("en ny bygd begynner uten brygge"), !Brygga.Finnes()); });
}
