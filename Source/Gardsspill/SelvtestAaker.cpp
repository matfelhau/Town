// Selvtesten som kjøres med -Selvtest -Aaker. Se Selvtest.cpp
#include "Spill.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"
#include "Utvikler.h"
#include "Meny.h"
#include "Peker.h"

#include "HAL/FileManager.h"
#include "HighResScreenshot.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

using namespace gard;
using namespace tegning;
void ASkog::LagAakertest()
{
#include "Selvtest.inl"

	const auto Midt = [this](const FBoks& K) { Mus = (K.Sted + K.Str * 0.5) * Flateskala(); Trykket = Mus; }; const auto Pek = [=, this](const Ting& T) { Mus = Skjerm(T.x + 0.5, T.y + 0.5); Trykket = Mus; };
	TSharedRef<TArray<int32>> Jorde = MakeShared<TArray<int32>>();
	// et jorde med fire rader der folk har valgt, og alle stadiene fra sådd til moden
	Steg.Add([=, this] {
		Start = 0.0; Fart = 0; Bygd.tikk = 1200; Juks::Gi(Bygd, KAAL, 100); const FIntPoint C = Rute(Hjem()); FIntPoint Best(0, 0); int32 Flest = -1; for (int32 Y = C.Y - 8; Y < C.Y + 8; ++Y) for (int32 X = C.X - 14; X < C.X + 10; ++X) { int32 N = 0; for (int32 J = 0; J < 4; ++J) for (int32 I = 0; I < 6; ++I) N += Bygd.KanBygge(Slag::Aaker, X + I, Y + J); if (N > Flest) { Flest = N; Best = FIntPoint(X, Y); } }
		for (int32 J = 0; J < 4; ++J) for (int32 I = 0; I < 6; ++I) if (const int32 Id = Bygd.Bygg(Slag::Aaker, Best.X + I, Best.Y + J); Id >= 0) Jorde->Add(Id); Sjekk(TEXT("jordet fikk plass"), Jorde->Num() >= 18 && static_cast<int32>(Bygd.Jordet((*Jorde)[0]).size()) == Jorde->Num());
		for (const int32 Id : *Jorde) { Ting& T = Bygd.ting.at(Id); T.avling = Bygd.Saavalg(T); T.saadd = 1; T.vaat = 1; T.mengde = Bygd::Moden(T) * (T.x - Best.X) / 5; } Zoommal = 2.0; Kameramal = FVector2D(Best.X + 5, Best.Y + 2) * R; Mus = FVector2D(Vindu.X * 0.5, 4); return true; }); Vent(1.5); Ta(TEXT("a1_avlingene"));
	Steg.Add([=, this] { TSet<int32> S; for (const int32 Id : *Jorde) S.Add(Bygd.ting.at(Id).avling); Sjekk(TEXT("folk sår fire avlinger om våren"), S.Num() == 4); Pek(Bygd.ting.at((*Jorde)[1])); return true; }); Vent(0.8); Ta(TEXT("a2_peker"));
	Steg.Add([=, this] { Klikk(); Sjekk(TEXT("et klikk åpner panelet for jordet"), Aakeren() && !Valgt); const FBoks B = Aakerboks(); Sjekk(TEXT("panelet er på skjermen"), B.Sted.X >= 0 && B.Sted.Y >= 0 && B.Sted.X + B.Str.X <= Flatebredde() && B.Sted.Y + B.Str.Y <= 540.0); return true; }); Vent(0.4); Ta(TEXT("a3_folk_velger"));
	Steg.Add([=, this] { Midt(Avlingsboks(4)); Klikk(); bool bAlle = true; for (const int32 Id : *Jorde) bAlle &= Bygd.ting.at(Id).onske == avling::RUG; Sjekk(TEXT("ett klikk velger rug for hele jordet, og det som vokser, blir stående"), bAlle && Aakeren() && Bygd.ting.at((*Jorde)[1]).saadd); return true; }); Vent(0.3); Ta(TEXT("a4_rug"));
	Steg.Add([=, this] { for (const int32 Id : *Jorde) { Ting& T = Bygd.ting.at(Id); T.saadd = 0; Sjekk(TEXT("bonden sår det spilleren valgte"), Bygd.Saavalg(T) == avling::RUG); T.avling = avling::RUG; T.saadd = 1; T.mengde = Bygd::Moden(T); break; } Bygd.tikk = 7 * DOGN + 1200; FLinearColor Tone; Sjekk(TEXT("om høsten står det at rugen må vente"), Aakerstatus(*Aakeren(), Tone).Contains(TEXT("Not in season"))); return true; }); Vent(0.3); Ta(TEXT("a5_utenom_tiden"));
	Steg.Add([=, this] { Midt(Avlingsboks(0)); Klikk(); Sjekk(TEXT("folk får velge igjen"), Bygd.ting.at((*Jorde)[0]).onske == -1); Pek(Bygd.ting.at((*Jorde)[7])); if (!PaaFlate(Mus)) { Klikk(); Sjekk(TEXT("et klikk til på det samme jordet lukker panelet"), !Hytte); } VelgHytte((*Jorde)[0]); Midt(Kryss(Aakerboks())); Klikk(); Sjekk(TEXT("krysset lukker panelet"), !Hytte); return true; });
	Steg.Add([=, this] { for (const int32 Id : *Jorde) { Ting& T = Bygd.ting.at(Id); T.saadd = 1; T.mengde = T.x % 2 ? Bygd::Moden(T) : Bygd::Moden(T) / 2; } for (const int32 Id : *Jorde) { Ting& T = Bygd.ting.at(Id); if (T.x % 3 == 0) { T.saadd = T.vaat = 0; T.mengde = T.y % 2 ? Bygd::STUBB : Bygd::VISNET; } } Mus = FVector2D(Vindu.X * 0.5, 4); return true; }); Vent(0.5); Ta(TEXT("a6_stubb_og_frost"));
	Steg.Add([=, this] { const std::string L = Bygd.Lagre(); const int32 S = Bygd.ting.at((*Jorde).Last()).avling; Sjekk(TEXT("avlingene er med i lagringen"), S > 0 && Bygd.Last(L) && Bygd.ting.at((*Jorde).Last()).avling == S); return true; });
}
