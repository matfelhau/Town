// Selvtesten som kjøres med -Selvtest -Lege. Se Selvtest.cpp
#include "Spill.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

void ASkog::LagLegetest()
{
#include "Selvtest.inl"
	// legehytta: bygges, får en lege, og de sårede legger seg der selv og blir stelt
	TSharedRef<int32> Hytta1 = MakeShared<int32>(0); const auto Hjemme = [this] { Mus = FVector2D(Vindu.X * 0.5, 4); };
	const auto Klikkpaa = [=, this] { const Ting& T = Bygd.ting.at(*Hytta1); Mus = Skjerm(T.x + T.b * 0.5, T.y + T.h - 1.4); Klikk(); return Hytte == T.id; };
	const auto Inne = [this] { const FBoks K = Hytteboks(); bool b = K.Sted.X >= MARG && K.Sted.Y >= MARG && K.Sted.X + K.Str.X <= Flatebredde() - MARG && K.Sted.Y + K.Str.Y <= 540.0 - MARG - KH; for (int32 I = 0; I < lege::SENGER; ++I) { const FBoks Q = Sengeboks(I); b &= K.Har(Q.Sted) && K.Har(Q.Sted + Q.Str); } return b; };
	Steg.Add([=, this] { Start = 0.0; Bygd = gard::Bygd(); Juks::Lag(Bygd, Juks::Oppsett::Stor, 4); Bygd.maalnr = 99; Bygd.fare = 0; Nullstill(false); Kamera = Kameramal = Hjem(); return true; }); Vent(1.0);
	Steg.Add([=, this] { Tilbygg(Slag::Legehytte); return Stegtid > 0.4; }); Ta(TEXT("01_meny")); Steg.Add([=, this] { Apne(EPanel::Ingen); return true; });
	Sett(Slag::Legehytte, [=] { return Plass(Slag::Legehytte); }, TEXT("02_plasser"));
	Steg.Add([=, this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Tomt && T.blir == Slag::Legehytte) *Hytta1 = Id; Juks::Ferdigstill(Bygd); const Ting& T = Bygd.ting.at(*Hytta1); Kameramal = FVector2D(T.x + 1.5, T.y) * R; Zoommal = 2.5; Hjemme(); Sjekk(TEXT("hytta er bygget"), T.slag == Slag::Legehytte); return true; }); Vent(1.2);
	Steg.Add([=, this] { Sjekk(TEXT("et klikk åpner hytta, og sengene får plass i panelet"), Klikkpaa() && Inne()); Hjemme(); return true; }); Vent(0.4); Ta(TEXT("03_tom"));
	// to lette, to dype og ett livsfarlig sår. Uten lege går ingen til hytta
	TSharedRef<TArray<int32>> Hvem = MakeShared<TArray<int32>>(); Steg.Add([=, this] { VelgHytte(0); for (Folk& F : Bygd.folk) if (!F.barn && Hvem->Num() < 6) { F.person.trekk[static_cast<int32>(person::Akse::Flid)] = 0; Hvem->Add(F.id); } const int32 Saar[] = {20, 40, 55, 65, 85}; for (int32 I = 0; I < 5; ++I) Juks::Saar(Bygd, (*Hvem)[I], Saar[I]); return true; });
	Steg.Add([=, this] { Fart = 4; if (Stegtid < 4.0) return false; Fart = 1; bool bIngen = Bygd.Pasienter(*Hytta1).empty(); int32 Hviler = 0; for (const int32 Id : *Hvem) Hviler += Bygd.Finn(Id)->plan.gjor == Gjor::Sov; Sjekk(TEXT("uten lege hviler de sårede hjemme"), bIngen && Hviler >= 3); Klikkpaa(); Hjemme(); return true; }); Vent(0.4); Ta(TEXT("04_uten_lege"));
	Steg.Add([=, this] { VelgHytte(0); for (const int32 Id : *Hvem) if (const Folk* F = Bygd.Finn(Id); F->plan.gjor == Gjor::Sov) Bygd.Finn(Id)->plan = {}; Bygd.Finn((*Hvem)[1])->syk = {65, 2, 0, 0, false}; Sjekk(TEXT("noen blir lege"), Bygd.GiJobb((*Hvem)[5], Jobb::Lege)); return true; });
	TilDet(TEXT("de sårede ligger i hytta"), 40, [=, this] { int32 N = 0; for (const int Id : Bygd.Pasienter(*Hytta1)) N += IHuset(*Bygd.Finn(Id)); return N >= 3; });
	TilDet(TEXT("legen steller den som har det verst, først"), 40, [=, this] { int32 N = 0; for (const Folk& F : Bygd.folk) N += F.stelt; return N >= 1 && Bygd.Finn((*Hvem)[4])->stelt; });
	Steg.Add([=, this] { if (!Hytte) Klikkpaa(); Peker(Sengeboks(0)); if (Stegtid <= 0.4) return false; const std::vector<int> L = Bygd.Pasienter(*Hytta1); Sjekk(TEXT("den med feber har fått seng"), std::find(L.begin(), L.end(), (*Hvem)[1]) != L.end()); return true; }); Ta(TEXT("05_stelles"));
	Steg.Add([=, this] { const std::vector<int> P1 = Bygd.Pasienter(*Hytta1); Klikk(); Sjekk(TEXT("et klikk på en seng åpner kortet til den som ligger der"), !P1.empty() && Valgt == P1[0] && !Hytte); Hjemme(); return true; }); Vent(0.4); Ta(TEXT("06_kortet"));
	TilDet(TEXT("det er natt, og noen ligger i hytta"), 40, [=, this] { return Klokke(Bygd.tikk) > 1480.0 && !Bygd.Pasienter(*Hytta1).empty(); }); Steg.Add([this] { Velg(0, false); return Stegtid > 0.6; }); Ta(TEXT("07_natt"));
	TilDet(TEXT("alle er friske etter noen dager"), 90, [=, this] { for (const int32 Id : *Hvem) if (const Folk* F = Bygd.Finn(Id); !F || F->saar.dybde) return false; return true; });
	Steg.Add([=, this] { bool bRent = true; for (int32 V = 0; V < VARER; ++V) bRent &= !Juks::Avvik(Bygd, static_cast<Vare>(V)); Sjekk(TEXT("regnskapet stemmer"), bRent); Bygd.tikk = 3 * AARSDAGER * DOGN + 700; return true; }); Vent(4.5); Ta(TEXT("08_vinter"));
}
