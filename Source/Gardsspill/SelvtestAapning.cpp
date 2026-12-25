// Selvtesten som kjøres med -Selvtest -Aapning. Kameraet står stille mens teksten i åpningen er framme, og er fritt når den er borte. Se Selvtest.cpp
#include "Spill.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

#include "InputKeyEventArgs.h"

using namespace gard;
using namespace tegning;

void ASkog::LagAapningstest()
{
#include "Selvtest.inl"

	const auto Tast = [this](const FKey& K) { InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.0f)); };
	const TSharedRef<FVector2D> Fra = MakeShared<FVector2D>(FVector2D(0, 0));
	const auto Stille = [this, Fra] { return FVector2D::Distance(Kameramal, *Fra) < 0.5 && FVector2D::Distance(Kamera, *Fra) < 0.5 && Zoommal == UTSIKT && Dra == EDra::Ingen && !bNede; };
	const auto Midten = [this] { Mus = Vindu * 0.5; };

	// teksten er framme: verken piltaster, hjulet eller hjemtasten flytter bildet, og de hopper ikke over den
	Vent(1.0); Steg.Add([=, this] { *Fra = Kameramal; Midten(); Mus += FVector2D(200, 100); Testpiler = FVector2D(1, 1); for (int32 I = 0; I < 3; ++I) Tast(EKeys::MouseScrollUp); Tast(EKeys::H); return true; }); Vent(0.6);
	Steg.Add([=, this] { Sjekk(TEXT("piltastene og hjulet flytter ikke bildet mens teksten er framme"), Stille() && Start > 10.0); for (int32 I = 0; I < 3; ++I) Tast(EKeys::MouseScrollDown); Sjekk(TEXT("heller ikke når hjulet går den andre veien"), Stille()); return true; }); Ta(TEXT("aa1_teksten"));
	// et klikk går videre. Knappen holdes nede og musa flyttes, også med et klikk til mens øynene åpnes
	Steg.Add([=, this] { Midten(); Trykk(); Sjekk(TEXT("et klikk går videre"), Start == 1.5); Mus += FVector2D(150, 0); return true; }); Vent(0.4);
	Steg.Add([=, this] { Sjekk(TEXT("å dra flytter ikke bildet"), Stille() && Start > 0.0); Slipp(); Midten(); Trykk(); Mus += FVector2D(150, 0); Tast(EKeys::MouseScrollUp); return true; });
	Steg.Add([this] { return Start < 0.3; }); Steg.Add([=, this] { Sjekk(TEXT("bildet står stille helt til åpningen er over"), Stille() && Start > 0.0); Testpiler = FVector2D(0, 0); return true; });
	Steg.Add([this] { return Start <= 0.0; }); Vent(0.2); Steg.Add([=, this] { Sjekk(TEXT("den som holdt knappen nede, drar ikke i kartet etterpå"), Stille()); Slipp(); return true; });

	// teksten er borte: alt virker
	Steg.Add([this] { Testpiler = FVector2D(1, 0); return true; }); Vent(0.3); Steg.Add([=, this] { Testpiler = FVector2D(0, 0); Sjekk(TEXT("piltastene virker når teksten er borte"), Kameramal.X > Fra->X + 5.0); Kameramal = *Fra; Midten(); Tast(EKeys::MouseScrollUp); Sjekk(TEXT("hjulet virker når teksten er borte"), Zoommal > UTSIKT); Zoommal = UTSIKT; Kameramal = *Fra; return true; }); Vent(0.6);
	Steg.Add([=, this] { Midten(); Trykk(); Mus += FVector2D(60, 0); return true; }); Vent(0.2); Steg.Add([=, this] { const bool bDrar = Dra == EDra::Kart; Slipp(); Sjekk(TEXT("bakken kan dras når teksten er borte"), bDrar && Kameramal.X < Fra->X - 5.0); return true; }); Ta(TEXT("aa2_fritt"));

	// mellomrom og Escape går også videre, og setter ikke spillet på pause
	for (const FKey& K : {EKeys::SpaceBar, EKeys::Escape}) Steg.Add([=, this] { Nullstill(true); const bool bFramme = Start > 10.0; Tast(K); Sjekk(K == EKeys::SpaceBar ? TEXT("mellomrom går videre") : TEXT("Escape går videre"), bFramme && Start == 1.5 && Fart == 1 && !bMeny); return true; });
}
