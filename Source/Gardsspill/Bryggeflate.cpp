#include "Bryggeflate.h"
#include "Bryggebilde.h"
#include "Kjerne/Bygd.h"

using namespace gard;

namespace brygga
{
constexpr double RUTA = 32.0;
constexpr int32 FISK_FOERST = 60;            // så mye fisk bygda må ha tatt før noen legger ut planker
constexpr int32 HVER = 50, NOK = 6;          // tikk mellom hver gang det ses etter, og hvor mange ganger noen må være sett samme sted
constexpr int32 SLITT = 60, GRODD = 15;     // så slitt må ruten være for en ny brygge, og så lite før den blir borte igjen. Målt i fem bygder: de faste fiskeplassene ligger fra 60 til 200 etter en uke
constexpr int32 LANG = 2, VEKT = 10;         // gangen ut fra land, før hodet på tre ruter. Vekt: hvor mye det teller å bli sett, mot slitasjen
constexpr double SEKUNDER = 0.9;             // så lenge det tar å gå ut
const FIntPoint VEIER[] = {FIntPoint(0, 1), FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, -1)}; // mot sør først, for der synes den best
bool Aapent(const Bygd& G, int32 X, int32 Y) { return G.Fiskevann(X, Y) && G.Kjent(X, Y) && !G.Vad(X, Y) && !G.Paa(X, Y) && !G.Veien(X, Y) && !G.veier.bestilt.count({X - G.HjorneX(), Y - G.HjorneY()}); }
}
using namespace brygga;

int32 FBryggeflate::Nummeret(const Folk& F) { return F.id; }

TArray<FIntPoint> FBryggeflate::Plass(const Bygd& G, FIntPoint Fra, FIntPoint Retning) const
{
	const FIntPoint Side(Retning.Y, Retning.X); const auto Er = [&](int32 Ut, int32 Bort) { const FIntPoint Q = Fra + Hjorne + Retning * Ut + Side * Bort; return Aapent(G, Q.X, Q.Y); };
	if (const FIntPoint L = Fra + Hjorne; !G.Fri(L.X, L.Y) || !G.Kjent(L.X, L.Y)) return {};
	for (int32 I = 1; I <= LANG + 2; ++I) for (int32 B = -1; B <= 1; ++B) if ((I > LANG || !B) && !Er(I, B)) return {}; // og en rute med åpent vann utenfor
	TArray<FIntPoint> Ut; for (int32 I = 1; I <= LANG; ++I) Ut.Add(Fra + Retning * I); for (int32 B = -1; B <= 1; ++B) Ut.Add(Fra + Retning * (LANG + 1) + Side * B); return Ut;
}

void FBryggeflate::Velg(const Bygd& G)
{
	// den som ligger der, blir liggende til noe er i veien, ingen går dit lenger, eller alle fisker et annet sted.
	// Rett etter lasting er ingen sett ennå, og da avgjør slitasjen alene
	int32 Mest = 0; for (const auto& Q : Fisket) Mest = FMath::Max(Mest, Q.Value); const int32* Her = Fisket.Find(Rot); const bool bFeilsted = !Her && Mest >= 4 * NOK;
	if (Finnes() && !bFeilsted && G.stier.Slitt(Rot.X, Rot.Y) >= GRODD && Plass(G, Rot, Vei).Num()) return;
	Ruter.Reset(); Staar.Reset(); Hvem = 0; Myk = 0.0; if (G.laget[FISK] < FISK_FOERST) return;
	int32 Best = 0; G.stier.HverSlitt([&](int X, int Y, int Slitasje)
	{
		if (Slitasje < SLITT) return; const FIntPoint L(X, Y); const int32* S = Fisket.Find(L); if (Mest >= NOK && (!S || *S < NOK)) return; const int32 Verdi = Slitasje + (S ? VEKT * *S : 0); if (Verdi <= Best) return;
		for (const FIntPoint& D : VEIER) if (TArray<FIntPoint> Q = Plass(G, L, D); Q.Num()) { Best = Verdi; Rot = L; Vei = D; Ruter = MoveTemp(Q); break; }
	});
	if (!Finnes()) return;
	const FVector2D Ytterst = (FVector2D(Rot + Vei * (LANG + 1)) + FVector2D(0.5, 0.5)) * RUTA, Side(Vei.Y ? 1.0 : 0.0, Vei.Y ? 0.0 : 1.0);
	Staar.Add({Ytterst + Side * 36.0 + FVector2D(Vei.X * 6.0, 10.0), TEXT("brygge_lykt")}); Staar.Add({Ytterst - Side * 32.0 + FVector2D(0.0, 6.0), TEXT("fiskekasse")});
}

void FBryggeflate::Stell(const Bygd& G, double Dt)
{
	const FIntPoint Naa(G.HjorneX(), G.HjorneY()); const bool bFlyttet = Naa != Hjorne; Hjorne = Naa;
	if (const int32 T = static_cast<int32>(G.tikk / HVER); T != Sett || bFlyttet)
	{
		Sett = T; for (const Folk& F : G.folk) if (F.plan.gjor == Gjor::Arbeid && F.plan.jobb == Jobb::Fiske && F.plan.begynt) ++Fisket.FindOrAdd(FIntPoint(F.x, F.y) - Hjorne);
		if (Dag != G.Dag()) { Dag = G.Dag(); for (auto I = Fisket.CreateIterator(); I; ++I) if ((I->Value = I->Value * 3 / 4) <= 0) I.RemoveCurrent(); }
		Velg(G);
	}
	// den som fisker fra ruten på land, går ut til enden, og inn igjen når hen er ferdig
	const Folk* Ute = nullptr; if (Finnes()) for (const Folk& F : G.folk) if (F.plan.gjor == Gjor::Arbeid && F.plan.jobb == Jobb::Fiske && F.plan.begynt && !F.steg && FIntPoint(F.x, F.y) == Land()) { Ute = &F; break; }
	if (Ute && Myk <= 0.0) Hvem = Ute->id;
	const bool bUt = Ute && Ute->id == Hvem; Myk = FMath::Clamp(Myk + (bUt ? 1.0 : -1.0) * Dt / SEKUNDER, 0.0, 1.0); if (Myk <= 0.0 && !bUt) Hvem = 0;
}

void FBryggeflate::TegnDekk(UPensel& P, bool bVinter, TFunctionRef<FLinearColor(double, double)> Lys) const
{
	const auto Er = [this](int32 X, int32 Y) { return Paa(X, Y) || FIntPoint(X, Y) == Land(); };
	for (int32 Gang = 0; Gang < 2; ++Gang) for (int32 I = 0; I < Ruter.Num(); ++I)
	{
		const FIntPoint Q = Ruter[I] + Hjorne; const bool bStaaende = (I >= LANG) == (Vei.Y != 0); FStil S; S.Tone = Lys((Q.X + 0.5) * RUTA, (Q.Y + 0.5) * RUTA);
		if (!Gang) FBryggebilde::Dekk(P, Q.X, Q.Y, bStaaende, bVinter, S); else FBryggebilde::Kant(P, Q.X, Q.Y, FBryggebilde::Maske(Q.X, Q.Y, Er), bStaaende, bVinter, S);
	}
}
