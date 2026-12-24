// Selvtesten som kjøres med -Selvtest -Omraader. Se Selvtest.cpp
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

void ASkog::LagOmraadertest()
{
#include "Selvtest.inl"

	// verktøyene: merk trær og stein med en firkant, dra ut et jorde, og ta bort merkene igjen
	const auto Trykk1 = [this](const FKey& K) { InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.0f)); }; TSharedRef<FIntRect> Der = MakeShared<FIntRect>(0, 0, 0, 0); const auto Bort = [this] { Mus = FVector2D(Vindu.X * 0.5, 4); };
	// det stedet i nærheten der det er mest av dette, og kameraet dit
	const auto Tettest = [=, this](Slag S, int32 B, int32 H) { const FIntPoint C = Rute(Hjem()); size_t Best = 0; for (int32 Y = C.Y - 16; Y < C.Y + 14; ++Y) for (int32 X = C.X - 22; X < C.X + 18; ++X) if (const size_t N = Bygd.IFirkant(S, X, Y, X + B - 1, Y + H - 1).size(); N > Best) { Best = N; *Der = FIntRect(X, Y, X + B - 1, Y + H - 1); } Kameramal = FVector2D(Der->Min.X + Der->Max.X + 1, Der->Min.Y + Der->Max.Y + 1) * (R * 0.5); };
	const auto Dra1 = [=, this](const TCHAR* Bilde1) { Steg.Add([=, this] { Mus = Skjerm(Der->Min.X + 0.3, Der->Min.Y + 0.2); Trykk(); return true; }); Steg.Add([=, this] { const FVector2D M = Skjerm(Der->Max.X + 0.6, Der->Max.Y + 0.6); Mus = FMath::Lerp(Mus, M, 0.12); if (Stegtid > 0.8) { Mus = M; return true; } return false; }); Vent(0.1); if (Bilde1) Ta(Bilde1); };
	const auto Merket = [this](Slag S) { int32 N = 0; for (const int Id : Bygd.Markerte()) N += Bygd.ting.at(Id).slag == S; return N; }; TSharedRef<int32> Husk = MakeShared<int32>(0);
	Steg.Add([=, this] { Start = 0.0; Fart = 0; Tettest(Slag::Tre, 7, 5); Bort(); return Stegtid > 1.2; }); Steg.Add([=, this] { Mus = (Verktoyknapp(1).Sted + FVector2D(KB, KH) * 0.5) * Flateskala(); return Stegtid > 0.3; }); Ta(TEXT("60_peker_paa_cut"));
	Steg.Add([=, this] { Klikk(); Sjekk(TEXT("knappen tar øksa"), Verktoy == EVerktoy::Hogg); return true; }); Dra1(TEXT("61_merker_traer"));
	Steg.Add([=, this] { *Husk = static_cast<int32>(Bygd.IFirkant(Slag::Tre, Der->Min.X, Der->Min.Y, Der->Max.X, Der->Max.Y).size()); const bool bDrar = Dra == EDra::Omraade; Slipp(); Sjekk(TEXT("alle trærne i firkanten er merket"), bDrar && *Husk > 5 && Merket(Slag::Tre) == *Husk && Dra == EDra::Ingen && Verktoy == EVerktoy::Hogg); Sjekk(TEXT("spillet sier fra når ingen hogger"), Meldinger.Num() == 1); Bort(); return true; }); Vent(0.4); Steg.Add([=, this] { Sjekk(TEXT("merkene blir stående på trærne"), Merketegnet == *Husk); return true; }); Ta(TEXT("62_merkede_traer"));
	// et klikk på et merket tre tar bort det ene merket, og en firkant fra et merke tar bort alle i den
	Steg.Add([=, this] { bool bPaa = false; for (const int Id : Bygd.Markerte()) { const Ting& T1 = Bygd.ting.at(Id); Mus = Skjerm(T1.x + 0.5, T1.y + 0.5); if (PaaMerke()) { bPaa = true; break; } } Klikk(); Sjekk(TEXT("et klikk på et merke tar det bort"), bPaa && Merket(Slag::Tre) == *Husk - 1); Klikk(); Sjekk(TEXT("og et klikk til setter det på igjen"), Merket(Slag::Tre) == *Husk); return true; });
	Steg.Add([=, this] { const std::string For = Bygd.Lagre(); Sjekk(TEXT("merkene er med i lagringen"), Bygd.Last(For) && Merket(Slag::Tre) == *Husk); SeEtterEndringer(); Trykk1(EKeys::Escape); Sjekk(TEXT("Esc legger bort verktøyet før menyen"), Verktoy == EVerktoy::Ingen && !bMeny); return true; });
	// stein, med tasten
	Steg.Add([=, this] { Tettest(Slag::Berg, 5, 4); Bort(); return Stegtid > 1.2; }); Steg.Add([=, this] { Trykk1(EKeys::Three); Sjekk(TEXT("3 tar hakka"), Verktoy == EVerktoy::Gruve); return true; }); Dra1(TEXT("63_merker_stein"));
	Steg.Add([=, this] { Slipp(); Sjekk(TEXT("steinen er merket, og trærne er det fortsatt"), Merket(Slag::Berg) > 0 && Merket(Slag::Tre) == *Husk); Trykk1(EKeys::RightMouseButton); Sjekk(TEXT("høyreklikk legger bort verktøyet"), Verktoy == EVerktoy::Ingen); return true; });
	TSharedRef<std::vector<int>> Trer = MakeShared<std::vector<int>>(); Steg.Add([=, this] { for (const int Id : Bygd.Markerte()) if (Bygd.ting.at(Id).slag == Slag::Tre) Trer->push_back(Id); Bygd.Marker(*Trer, false); Bort(); return true; }); Vent(0.3);
	Steg.Add([=, this] { Sjekk(TEXT("merkene synes også på knausene"), Merketegnet > 0 && Merketegnet == Merket(Slag::Berg)); Bygd.Marker(*Trer, true); return true; });
	// de som har jobben, tar det som er merket
	Steg.Add([=, this] { Tettest(Slag::Tre, 7, 5); int32 I = 0; for (Folk& F : Bygd.folk) { Bygd.GiJobb(F.id, I++ % 2 ? Jobb::Gruve : Jobb::Hogg); F.sult = tall::METT; } return true; }); TilDet(TEXT("de merkede trærne blir hogd"), 30, [=, this] { return Merket(Slag::Tre) <= *Husk - 3; }); Vent(0.5); Ta(TEXT("64_hogger_de_merkede"));
	// et jorde: rutene der det ikke går, er røde, og størrelsen står på skiltet
	Steg.Add([=, this] { Fart = 0; const FIntPoint C = Rute(Hjem()); int32 Best = -1; for (int32 Y = C.Y - 9; Y < C.Y + 8; ++Y) for (int32 X = C.X - 14; X < C.X + 10; ++X) { int32 N = 0; for (int32 J = 0; J < 4; ++J) for (int32 K = 0; K < 7; ++K) N += Bygd.KanBygge(Slag::Aaker, X + K, Y + J); if (N < 28 && N > Best) { Best = N; *Der = FIntRect(X, Y, X + 6, Y + 3); } } *Husk = Best; Kameramal = FVector2D(Der->Min.X + 3.5, Der->Min.Y + 2.0) * R; Bort(); return Stegtid > 1.2; });
	Steg.Add([=, this] { Trykk1(EKeys::Four); return true; }); Dra1(TEXT("65_drar_ut_jorde"));
	Steg.Add([=, this] { const size_t For = Bygd.Alle(Slag::Aaker).size(); Sjekk(TEXT("skiltet viser størrelsen"), Omraadetekst == TEXT("Field 7 x 4")); Slipp(); Sjekk(TEXT("jordet er like stort som firkanten"), Bygd.Alle(Slag::Aaker).size() == For + static_cast<size_t>(*Husk) && *Husk > 6); Bort(); return true; }); Vent(0.4); Ta(TEXT("66_jordet"));
	// Remove tar det som ikke er sådd, og lar resten stå
	Steg.Add([=, this] { Bygd.ting.at(Bygd.Alle(Slag::Aaker).front()).saadd = 1; Trykk1(EKeys::Seven); return true; }); Dra1(TEXT("67_tar_bort"));
	Steg.Add([=, this] { Slipp(); Sjekk(TEXT("Remove tar bort jordet, men ikke det som er sådd"), Bygd.Alle(Slag::Aaker).size() == 1); return true; });
	// Select drar en firkant rundt folk uten Shift, og et panel legger bort verktøyet
	Steg.Add([=, this] { Trykk1(EKeys::Seven); Trykk1(EKeys::One); Kameramal = Hjem(); Bort(); const FVector2D H = Hjem(); int32 I = 0; for (Folk& F : Bygd.folk) if (FVis* V = Vis.Find(F.id)) { F.x = F.tx = Rute(H).X - 2 + I++; F.y = F.ty = Rute(H).Y + 2; F.steg = 0; V->Sted = FVector2D(F.x + 0.5, F.y + 0.8) * R; } return Stegtid > 1.0; });
	Steg.Add([=, this] { const FIntPoint C = Rute(Hjem()); Mus = Skjerm(C.X - 3, C.Y + 0.5); Trykk(); return true; }); Steg.Add([=, this] { const FIntPoint C = Rute(Hjem()); Mus = FMath::Lerp(Mus, Skjerm(C.X + 4, C.Y + 3.4), 0.12); return Stegtid > 0.8; }); Ta(TEXT("68_velger_folk"));
	Steg.Add([=, this] { const bool bDrar = Dra == EDra::Velg; Slipp(); Sjekk(TEXT("Select velger flere uten Shift"), bDrar && Flere.Num() > 1 && Verktoy == EVerktoy::Ingen); Valgt = 0; Trykk1(EKeys::Two); Apne(EPanel::Bygg); Sjekk(TEXT("et panel legger bort verktøyet"), Verktoy == EVerktoy::Ingen); Trykk1(EKeys::Two); Sjekk(TEXT("og verktøyet lukker panelet"), Verktoy == EVerktoy::Hogg && Apent == EPanel::Ingen); Trykk1(EKeys::Two); Sjekk(TEXT("samme tast legger det bort"), Verktoy == EVerktoy::Ingen); return true; });
}
