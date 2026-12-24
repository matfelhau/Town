// Selvtesten som kjøres med -Selvtest -Tegnmur: en ring av mur med musa, porten der den lukkes, og riving. Se Selvtest.cpp og Murverktoy.cpp
#include "Spill.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

#include "InputKeyEventArgs.h"

using namespace gard;

void ASkog::LagTegnmurtest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Tast = [this](const FKey& K) { InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.0f)); }; const auto Paa = [this](int32 X, int32 Y) { const FIntPoint B = Rute(Hjem()); Mus = (FVector2D(B.X + X + 0.5, B.Y + Y + 0.5) * R - Kamera) * Zoom + Vindu * 0.5; }; const auto Bort = [this] { Mus = FVector2D(Vindu.X * 0.5, 4); };
	const auto Drar = [=, this](FIntPoint Fra, FIntPoint Til) { Steg.Add([=, this] { Paa(Fra.X, Fra.Y); Trykk(); return true; }); Steg.Add([=, this] { const FVector2D For = Mus; Paa(Til.X, Til.Y); if (Stegtid > 0.8) return true; Mus = FMath::Lerp(For, Mus, 0.12); return false; }); Vent(0.1); };
	const auto Tomter = [this](Slag S) { int32 N = 0; for (const int Id : Bygd.Alle(Slag::Tomt)) N += Bygd.ting.at(Id).blir == S; return N; }; const auto Klikker = [this] { Trykk(); Slipp(); };
	constexpr int32 BREDT = 9, HOYT = 6;

	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; const FIntPoint B = Rute(Hjem()); for (int32 Y = -HOYT - 1; Y <= HOYT + 2; ++Y) for (int32 X = -BREDT - 1; X <= BREDT + 1; ++X) if (FMath::Abs(X) >= BREDT - 1 || FMath::Abs(Y) >= HOYT - 1) Juks::Rydd(Bygd, B.X + X, B.Y + Y);
		for (const Vare V : {VED, KAAL, FISK, STEIN}) Juks::Gi(Bygd, V, 60); for (Folk& F : Bygd.folk) Bygd.GiJobb(F.id, Jobb::Ingen); Kameramal = Hjem(); Zoommal = 1.35; Bort();
	});
	Vent(1.2); Gjor([=, this] { Tast(EKeys::Five); Sjekk(TEXT("5 tar muren"), Verktoy == EVerktoy::Mur); });
	// to sider i ett drag
	Drar(FIntPoint(-BREDT, -HOYT), FIntPoint(BREDT, HOYT)); Ta(TEXT("96_drar_mur"));
	Gjor([=, this] { const int32 Alle = 2 * BREDT + 2 * HOYT + 1; Sjekk(TEXT("skiltet viser lengden og prisen"), Omraadetekst == FString::Printf(TEXT("Wall, %d long: %d wood"), Alle, Alle * tall::MUR_VED)); Sjekk(TEXT("skiltet er i bildet og dekker ikke dagen"), Sisteskilt.Sted.X >= MARG && Sisteskilt.Sted.X + Sisteskilt.Str.X <= Flatebredde() - MARG && Sisteskilt.Sted.Y + Sisteskilt.Str.Y < 540.0 && !Sisteskilt.Treffer(Dagsted())); Slipp(); Sjekk(TEXT("muren er satt ned slik den ble vist"), Tomter(Slag::Mur) == Alle && Dra == EDra::Ingen && Verktoy == EVerktoy::Mur); Sjekk(TEXT("spillet sier fra når ingen bygger"), Meldinger.Num() == 1); Bort(); });
	// et lite skjevt drag blir rett, og en rekke som begynner på mur, fortsetter den
	Drar(FIntPoint(BREDT, HOYT), FIntPoint(-3, HOYT + 1)); Gjor([=, this] { bool bRett = !Murruter.empty(); const int32 Y = Rute(Hjem()).Y + HOYT; for (const auto& Q : Murruter) bRett &= Q.second == Y; Sjekk(TEXT("et litt skjevt drag blir rett, og går videre fra muren"), bRett && Murruter.size() == size_t(BREDT + 3)); Dra = EDra::Ingen; bNede = false; });
	// resten av ringen: den siste ruten blir ikke satt ned
	Drar(FIntPoint(BREDT, HOYT), FIntPoint(-BREDT, -HOYT)); Ta(TEXT("96b_ringen_lukkes"));
	Gjor([=, this] { Sjekk(TEXT("skiltet sier at det trengs en port"), Omraadetekst.Contains(TEXT("Leave room for a gate"))); const int32 For = Tomter(Slag::Mur); Slipp(); Sjekk(TEXT("alt utenom den ene ruten settes ned"), Tomter(Slag::Mur) == For + 2 * BREDT + 2 * HOYT - 2); bool bSagt = false; for (const FMelding& M : Meldinger) bSagt |= M.Tekst.Contains(TEXT("Put a gate")); Sjekk(TEXT("og beskjeden forklarer hva som mangler"), bSagt); });
	// porten midt i den sørlige muren, og en i siden, som snur seg selv
	Gjor([=, this] { Tast(EKeys::Six); Paa(0, HOYT); }); Vent(0.3); Ta(TEXT("96c_porten")); Gjor([=, this] { const FPortsted S = Portsted(); Klikker(); Sjekk(TEXT("et klikk i muren gir en port"), !S.bOpp && Tomter(Slag::Port) == 1 && Portene() == 1); Paa(BREDT, 0); const FPortsted T = Portsted(); Klikker(); Sjekk(TEXT("i siden snur porten seg"), T.bOpp && Tomter(Slag::Port) == 2); Sjekk(TEXT("over en port vises ingen ny"), Portsted().bFinnes); });
	Gjor([=, this] { Tast(EKeys::Five); const FIntPoint B = Rute(Hjem()); FIntPoint Hull(0, 0); int32 N = 0; for (int32 Y = -HOYT; Y <= HOYT; ++Y) for (int32 X = -BREDT; X <= BREDT; ++X) if ((FMath::Abs(X) == BREDT || FMath::Abs(Y) == HOYT) && !Bygd.Paa(B.X + X, B.Y + Y)) { ++N; Hull = FIntPoint(X, Y); } Paa(Hull.X, Hull.Y); const FPortsted S = Portsted(); Sjekk(TEXT("en port passer i åpningen, enda den er bare en rute"), S.Feil == Byggfeil::Ingen && S.bOpp == (FMath::Abs(Hull.X) == BREDT)); Klikker(); Sjekk(TEXT("med en port kan ringen lukkes"), N == 1 && Bygd.Paa(B.X + Hull.X, B.Y + Hull.Y) != nullptr); Bort(); }); Vent(0.4); Ta(TEXT("96d_satt_ned"));
	Gjor([=, this] { bool bRett = true; Juks::Ferdigstill(Bygd); for (int32 V = 0; V < VARER; ++V) bRett &= Juks::Avvik(Bygd, static_cast<Vare>(V)) == 0; Sjekk(TEXT("varene stemmer"), bRett); Sjekk(TEXT("ringen står med to porter"), Bygd.Alle(Slag::Port).size() == 2 && Bygd.Alle(Slag::Tomt).empty()); }); Vent(0.6); Ta(TEXT("96e_ferdig"));
	// riving, og å angre den
	TSharedRef<size_t> Mur1 = MakeShared<size_t>(0); const auto Rives1 = [this] { int32 N = 0; for (const int Id : Bygd.Alle(Slag::Mur)) N += Bygd.Rives(Id); return N; };
	Gjor([=, this] { Tast(EKeys::Seven); *Mur1 = Bygd.Alle(Slag::Mur).size(); }); Drar(FIntPoint(-7, -HOYT), FIntPoint(-3, -HOYT)); Ta(TEXT("96f_river"));
	Gjor([=, this] { Slipp(); Sjekk(TEXT("det i firkanten skal rives, og står til noen gjør det"), Rives1() == 5 && Bygd.Alle(Slag::Mur).size() == *Mur1); }); Drar(FIntPoint(-7, -HOYT), FIntPoint(-6, -HOYT)); Gjor([=, this] { Sjekk(TEXT("fra en som skal rives, får de stå"), Omraadetekst == TEXT("Keep 2")); Slipp(); Sjekk(TEXT("to av dem får stå likevel"), Rives1() == 3); Tast(EKeys::Seven); Sjekk(TEXT("samme tast legger verktøyet bort"), Verktoy == EVerktoy::Ingen); });
	Gjor([=, this] { for (Folk& F : Bygd.folk) Bygd.GiJobb(F.id, Jobb::Bygg); for (int32 I = 0; I < 2 * DOGN && Rives1(); ++I) { Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); } Sjekk(TEXT("de som bygger, river den"), !Rives1() && Bygd.Alle(Slag::Mur).size() == *Mur1 - 3); Bort(); }); Vent(0.6); Ta(TEXT("96g_revet"));
}
