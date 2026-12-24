// Selvtesten som kjøres med -Selvtest -Skole. Se Selvtest.cpp
#include "Spill.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

void ASkog::LagSkoletest()
{
#include "Selvtest.inl"

	// skolen: fra byggemenyen, via tomta, til en lærer spilleren velger i panelet, og barn som sitter i klassen
	TSharedRef<int32> Skole = MakeShared<int32>(0), Laerer = MakeShared<int32>(0); const auto Forsyn = [this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Lager) { for (const Vare V : {KAAL, VED, STEIN}) if (T.varer[V] < 100) Bygd.GiVarer(Id, V, 100 - T.varer[V]); break; } for (Folk& F : Bygd.folk) F.sult = tall::METT; };
	const auto Takk = [=, this] { const Ting& T = Bygd.ting.at(*Skole); return Skjerm(T.x + T.b * 0.5, T.y + T.h - 3.0); }; const auto Status = [this] { FLinearColor Tone; const Ting* T = Skolen(); return T ? Skolestatus(*T, Tone) : FString(); };
	const auto TilTiden = [=, this](int32 Naar) { Steg.Add([=, this] { while (Bygd.tikk % DOGN != Naar) { if (Bygd.tikk % 500 == 0) Forsyn(); Bygd.Tikk(); } return true; }); };
	Steg.Add([=, this] { Start = 0.0; Bygd.tikk = 300; Forsyn(); Kameramal = Sted(25, 17) * R; return true; }); Vent(1.0);
	Sett(Slag::Skole, [=] { return Plass(Slag::Skole); }, TEXT("130_plasser_skolen")); Steg.Add([=, this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Tomt && T.blir == Slag::Skole) *Skole = Id; Sjekk(TEXT("skolen er en tomt"), *Skole > 0); for (Folk& F : Bygd.folk) Bygd.GiJobb(F.id, Jobb::Bygg); return *Skole > 0; });
	TilDet(TEXT("skolen er halvferdig"), 60, [=, this] { const Ting& T = Bygd.ting.at(*Skole); return T.slag == Slag::Tomt && T.arbeid > 0 && T.arbeid < skole::ARBEID_SKOLE / 2; }); Ta(TEXT("131_tomt")); TilDet(TEXT("skolen er bygget"), 90, [=, this] { return Bygd.ting.at(*Skole).slag == Slag::Skole; });
	Steg.Add([=, this] { for (Folk& F : Bygd.folk) Bygd.GiJobb(F.id, F.id % 2 ? Jobb::Hogg : Jobb::Fiske); const FIntPoint C = Rute(Hjem()); for (int32 I = 0; I < 6; ++I) if (const int32 Id = Juks::NyttBarn(Bygd, Bygd.folk[0].id, C.X, C.Y + 1); Id >= 0) { Bygd.Finn(Id)->alder = skole::SKOLE_FRA - 3 + I; Bygd.Finn(Id)->skolegang.dager = FMath::Max(0, I - 3); Bygd.VelgDag(Id, skole::Vil::Skole); } Forsyn();
		Mus = Takk(); Klikk(); Sjekk(TEXT("et klikk på taket åpner panelet"), Hytte == *Skole && Skolen() && Status() == TEXT("The children need a teacher")); Bygd.GiJobb(Bygd.folk[3].id, Jobb::Ingen); Sjekk(TEXT("pluss i jobblisten gir en lærer, og minus tar den bort"), Mangler(Jobb::Laerer) == 1 && Endre(Jobb::Laerer, true) && Mangler(Jobb::Laerer) == 0 && Endre(Jobb::Laerer, false)); Bygd.GiJobb(Bygd.folk[3].id, Jobb::Fiske); return true; }); Vent(0.5); Ta(TEXT("132_uten_laerer"));
	Steg.Add([=, this] { const FBoks K = Skoleboks(); Sjekk(TEXT("panelet står inne på skjermen og over portrettene"), K.Sted.X >= MARG && K.Sted.Y >= MARG && K.Sted.X + K.Str.X <= Flatebredde() - MARG && !K.Treffer(Byggknapp()) && K.Sted.Y + K.Str.Y <= 540.0 - MARG - KH); Peker(Laererboks()); Klikk(); Sjekk(TEXT("man kan velge en lærer"), bVelgLaerer && Kandidater().Num() == 4); Peker(Kandidatboks(1)); return true; }); Vent(0.4); Ta(TEXT("133_velg_laerer"));
	Steg.Add([=, this] { *Laerer = Kandidater()[1]; Klikk(); const Folk* L = Bygd.Laereren(*Skole); Sjekk(TEXT("den man klikker på, blir lærer"), L && L->id == *Laerer && !bVelgLaerer); if (Hytte != *Skole) VelgHytte(*Skole); return true; });
	TilTiden(0); TilTiden(NATT * 35 / 100); Steg.Add([=, this] { Mus = FVector2D(Vindu.X * 0.5, 4); if (Hytte != *Skole) VelgHytte(*Skole); return Stegtid > 0.6; });
	Steg.Add([=, this] { const std::vector<int> E = Bygd.Elever(*Skole); int32 Inne = 0; for (const int Id : E) Inne += Bygd::IKlassen(*Bygd.Finn(Id)); Sjekk(TEXT("barna er i klassen, og panelet teller dem"), E.size() >= 3 && Inne > 0 && Status().StartsWith(TEXT("In class: "))); bool bBorte = true; for (const Folk& F : Bygd.folk) if (Bygd::IKlassen(F)) bBorte &= Vis.Contains(F.id) && Vis[F.id].Bilde.IsEmpty(); Sjekk(TEXT("de som er inne, tegnes ikke ute"), bBorte); return true; }); Ta(TEXT("134_i_klassen"));
	Steg.Add([=, this] { Peker(Elevboks(0)); return Stegtid > 0.3; }); Ta(TEXT("135_elev")); Steg.Add([=, this] { const std::vector<int> E = Bygd.Elever(*Skole); Klikk(); Sjekk(TEXT("et klikk på en elev åpner kortet til barnet"), !E.empty() && Valgt == E[0] && !Hytte); return true; }); Vent(0.4); Ta(TEXT("136_barnets_kort"));
	// barnet kan sendes i lett arbeid og tilbake på skolen fra kortet, og kortet blir stående
	Steg.Add([=, this] { const FBoks B{Panelsted, Panelmaal()}; bool bInne = Barneknapper().Num() == 5; for (const FBoks& K : Barneknapper()) bInne &= K.Sted.X >= B.Sted.X && K.Sted.X + K.Str.X <= B.Sted.X + B.Str.X && K.Sted.Y + K.Str.Y <= B.Sted.Y + B.Str.Y; Sjekk(TEXT("kortet har fem valg, og alle er inne på det"), bInne); Peker(Barneknapper()[4]); Klikk(); const Folk* F = Bygd.Finn(Valgt); Sjekk(TEXT("barnet bærer når man velger det"), F && F->barn && F->jobb == Jobb::Baer && F->skoledag.vil == skole::Vil::Arbeid && !Bygd::IKlassen(*F)); return true; }); Vent(0.5); Ta(TEXT("136b_barn_i_arbeid"));
	Steg.Add([=, this] { Peker(Barneknapper()[1]); Klikk(); const Folk* F = Bygd.Finn(Valgt); Sjekk(TEXT("og går på skolen igjen"), F && F->jobb == Jobb::Ingen && F->skoledag.gjor == skole::Gjor::Skole); Peker(Barneknapper()[0]); Klikk(); Sjekk(TEXT("og kan velge selv"), Bygd.Finn(Valgt)->skoledag.vil == skole::Vil::Selv); return true; });
	Steg.Add([=, this] { VelgHytte(*Skole); InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape, IE_Pressed, 1.0f)); Sjekk(TEXT("Escape lukker panelet og ikke mer"), !Hytte && !bMeny); VelgHytte(*Skole); Peker(Kryss(Skoleboks())); Klikk(); Sjekk(TEXT("krysset lukker skolepanelet"), !Hytte && !Skolen()); TilPortrett(*Laerer); Klikk(); return true; }); Vent(0.4); Ta(TEXT("137_laereren"));
	Steg.Add([=, this] { Valgt = 0; const std::string S = Bygd.Lagre(); gard::Bygd N; Sjekk(TEXT("lagring og lasting med skole"), N.Last(S) && N.Lagre() == S); Bygd.tikk = 3 * AARSDAGER * DOGN + 700; Forsyn(); return true; }); Vent(4.5); Steg.Add([=, this] { VelgHytte(*Skole); return Stegtid > 0.4; }); Ta(TEXT("138_vinter"));
}
