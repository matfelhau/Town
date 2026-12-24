// Selvtesten som kjøres med -Selvtest -Graver. Se Selvtest.cpp
#include "Spill.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

void ASkog::LagGravtest()
{
#include "Selvtest.inl"

	// en far dør og får en krans, og så to til. Man peker på graven, og et klikk åpner livshistorien. Tiden står mens man peker
	const auto Bort = [this] { Mus = FVector2D(Vindu.X * 0.5, Vindu.Y * 0.6); };
	const auto Dor = [this](const char* N, person::Dodsfall Av) { for (const Folk& F : Bygd.folk) if (F.navn == N) return Juks::Do(Bygd, F.id, Av); return false; };
	const auto Pek = [this](int32 I) { const FVector2D F = Gravfot(I) - FVector2D(0, 12); Mus = (F - Kamera) * Zoom + Vindu * 0.5; };
	Steg.Add([=, this] { Start = 0.0; Fart = 1; Bort(); return Stegtid > 0.5; });
	Steg.Add([=, this] { Fart = 0; Folk *Far = Finn("Bo"), *Ida = Finn("Ida"); Ida->far = Far->id; const bool bDod = Dor("Bo", person::Dodsfall::Alder) && Dor("Ned", person::Dodsfall::Kulde); Sjekk(TEXT("to er døde og har hver sin grav"), bDod && Bygd.graver.size() == 2 && Gravsynlig(0) && Gravsynlig(1)); Kameramal = Gravfot(0); Zoommal = 3.0; Fart = 1; return true; }); Vent(0.4); Steg.Add([this] { Fart = 0; return true; }); // boken over livene følger med når tiden går
	Vent(1.5); Ta(TEXT("g1_graver"));
	Steg.Add([=, this] { if (Stegtid < 0.1) Pek(0); return Stegtid > 0.8; });
	Steg.Add([=, this] { Sjekk(TEXT("boksen sier hvem som ligger der, og at man kan lese om livet"), GravUnder(Mus) == 0 && Peketittel == TEXT("Bo") && Pekelinjer.Num() == 2 && Pekelinjer[0].Tekst.StartsWith(TEXT("Died of old age"))); return true; }); Ta(TEXT("g2_pek"));
	Steg.Add([=, this] { Klikk(); Sjekk(TEXT("et klikk åpner livshistorien"), Apent == EPanel::Tall && Livssiden() && bHistorie && Tallperson == Bygd.graver[0].hvem.id); return true; }); Vent(0.5); Ta(TEXT("g3_livet"));
	Steg.Add([=, this] { Apne(EPanel::Ingen); Bort(); return true; });
	Steg.Add([=, this] { const livslop::Grav G = Bygd.graver[1]; const int32 Id = Bygd.NyTing(Slag::Tre, G.x, G.y, 1, 1); Sjekk(TEXT("en grav det har vokst et tre på, synes ikke"), Id > 0 && !Gravsynlig(1) && Gravsynlig(0)); Sno = 1.0; Bygd.tikk = 3 * AARSDAGER * DOGN + 900; return true; });
	Vent(0.8); Ta(TEXT("g4_vinter"));
}
