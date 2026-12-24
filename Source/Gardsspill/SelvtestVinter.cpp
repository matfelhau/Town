// Selvtesten som kjøres med -Selvtest -Vinter. Se Selvtest.cpp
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

void ASkog::LagVintertest()
{
#include "Selvtest.inl"

	for (const double Z : {ASkog::UTSIKT, 1.0}) for (const double Langt : {1500.0, 4000.0, 12000.0})
	{
		const TSharedRef<TArray<int32>> Biter1 = MakeShared<TArray<int32>>();
		Steg.Add([=, this] { Start = 0.0; Fart = 0; Juks::Avdekk(Bygd, Rute(Hjem()).X, Rute(Hjem()).Y, 420); FinnKjentland(); Zoommal = Z; Kameramal = Hjem(); return true; }); Vent(3.0);
		Steg.Add([=, this] { Kameramal = Hjem() + FVector2D(Langt, 0.0); return true; });
		Steg.Add([=, this] { Biter1->Add(P->Grunnen().Nye()); if (Stegtid < 1.5) return false; int32 Sum = 0, Mest = 0, Mange = 0; FString Rad; for (const int32 N : *Biter1) { Sum += N; Mest = FMath::Max(Mest, N); Mange += N >= 6; if (N) Rad += FString::Printf(TEXT("%d "), N); } UE_LOG(LogTemp, Display, TEXT("SELVTEST TALL hopp %.0f zoom %.2f: %d biter, mest %d, bilder med 6 eller flere %d: %s"), Langt, Z, Sum, Mest, Mange, *Rad); return true; });
	}
	if (Bygd.B > 0) { Steg.Add([this] { return true; }); return; }


	// fra siste høstdag til våren: først med nok ved, så en natt uten, og så ved igjen
	const auto Lagerting = [this]() -> Ting* { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Lager) return &T; return nullptr; };
	const auto Til = [this](Aarstid A, int32 T) { return [this, A, T] { return Bygd.Tid() == A && Bygd.tikk % DOGN >= T; }; };
	Steg.Add([=, this] { Start = 0.0; Bygd.tikk = (3 * AARSDAGER - 1) * DOGN + 400; int B, H; Bygd::Storrelse(Slag::Hus, B, H); const FVector2D M = Plass(Slag::Hus); Bygd.NyTing(Slag::Hus, FMath::RoundToInt(M.X - B * 0.5), FMath::RoundToInt(M.Y - H * 0.5), B, H);
		for (int32 I = 0; I < 6; ++I) if (const int32 Id = Bygd.Bygg(Slag::Aaker, static_cast<int32>(Sted(16, 20).X) + I % 3, static_cast<int32>(Sted(16, 20).Y) + I / 3); Id >= 0) { Ting& T = Bygd.ting[Id]; T.saadd = 1; T.mengde = I * 600; T.vaat = I % 2; }
		Bygd.GiVarer(Lagerting()->id, KAAL, 60); Sjekk(TEXT("høsten er stilt opp"), Bygd.Last(Bygd.Lagre()) && Bygd.DagerTilVinter() == 1); Kameramal = Hjem(); return true; }); Vent(1.0);
	Steg.Add([=, this] { Mus = (Dagsted().Sted + FVector2D(60, TOPP + 10)) * Flateskala(); const bool bFor = Vinterpanel(); Klikk(); const bool bApnet = Apent == EPanel::Forraad && Vinterpanel(); Klikk(); const bool bLukket = Apent == EPanel::Ingen && Vinterpanel() == bFor; Klikk(); Mus = FVector2D(Vindu.X * 0.5, 4); Sjekk(TEXT("et klikk på mat og ved åpner forrådet, og et til lukker det"), bApnet && bLukket);
		const Ting L = *Lagerting(); Apent = EPanel::Ingen; for (int32& V : Lagerting()->varer) V = 0; const bool bHaster = Vinterpanel(); *Lagerting() = L; Apent = EPanel::Forraad; Sjekk(TEXT("forrådet åpner seg selv når det er tomt"), bHaster); return true; });
	Steg.Add([=, this]
	{
		const auto Lukk1 = [=, this](const FBoks& M) { Mus = (Kryss(M).Sted + Kryss(M).Str * 0.5) * Flateskala(); const bool bTraff = KryssUnder(Mus); Klikk(); return bTraff; }; const Ting L = *Lagerting(); Apent = EPanel::Varer; const bool bVarer = Lukk1(Varemeny()) && Apent == EPanel::Ingen;
		Apent = EPanel::Forraad; for (int32& V : Lagerting()->varer) V = 0; const bool bBort = Lukk1(Vinterboks()) && Apent == EPanel::Ingen && !Vinterpanel(); *Lagerting() = L; StellRasjoner(); const bool bHusker = bForraadbort == Forraadhaster(); bForraadbort = false; Apent = EPanel::Forraad; Mus = FVector2D(Vindu.X * 0.5, 4);
		Sjekk(TEXT("krysset lukker varene og forrådet, også når det haster"), bVarer && bBort && bHusker); return true;
	});
	Steg.Add([this] { const FForraad F = Forraad(); Sjekk(TEXT("om høsten rådes det til å samle det som mangler"), Vinterpanel() && !F.bVinter && F.ManglerVed > 0 && Raad(F) == FString::Printf(TEXT("Store %d more wood by winter"), F.ManglerVed)); return true; }); Ta(TEXT("30_host"));
	Steg.Add([=, this] { Bygd.GiVarer(Lagerting()->id, VED, 60); return true; });
	TilDet(TEXT("vinteren kom"), 30, Til(Aarstid::Vinter, 500)); Vent(4.5); Steg.Add([this] { const FForraad F = Forraad(); Sjekk(TEXT("vinteren sees og meldes"), Sno > 0.99 && Skjedd.Contains(Hendelse::Vinter) && F.bVinter && F.Dager == AARSDAGER && !F.ManglerVed); return true; }); Ta(TEXT("31_vinter"));
	Steg.Add([this] { Zoommal = 1.0; return Stegtid > 1.2; }); Ta(TEXT("32_vinter_oversikt")); Biomer(TEXT("38"));
	// brannen i lageret: røyk, ild og sot. Bygda legges tilbake etterpå
	TSharedRef<std::string> Forbrann = MakeShared<std::string>(); TSharedRef<int32> Brant = MakeShared<int32>(-1); const auto Klokka = [this](int32 T) { Bygd.tikk += T - Bygd.tikk % DOGN; };
	Steg.Add([=, this] { *Forbrann = Bygd.Lagre(); Zoommal = 4.0; Bygd.GiVarer(Lagerting()->id, VED, 60); Bygd.GiVarer(Lagerting()->id, KAAL, 40); for (Folk& F : Bygd.folk) if (F.jobb == Jobb::Baer || F.jobb == Jobb::Vakt) F.jobb = Jobb::Ingen; vinterfare::Fare& F = Bygd.farer.f[static_cast<int32>(vinterfare::Slag::Brann)]; F.fra = F.til = Bygd.Dag(); *Brant = Bygd.Brannlager(); const Ting& T = Bygd.ting.at(*Brant); Kameramal = FVector2D(T.x + T.b * 0.5, T.y) * R; Klokka(vinterfare::ROYK + 350); return true; });
	Vent(1.0); Steg.Add([=, this] { Sjekk(TEXT("det ryker av lageret før det brenner"), Lagerbrann.Id() == *Brant && Lagerbrann.Royk() > 0.2 && Lagerbrann.Ild() == 0.0); return true; }); Ta(TEXT("32b_lageret_ryker"));
	Steg.Add([=, this] { Klokka(vinterfare::ROYK + 950); return true; }); Vent(0.6); Steg.Add([=, this] { Sjekk(TEXT("det har tatt fyr"), Lagerbrann.Ild() > 0.1 && Lagerbrann.Ild() < 0.7); return true; }); Ta(TEXT("32c_det_brenner"));
	Steg.Add([=, this] { Klokka(vinterfare::SKJER - 5); return true; }); TilDet(TEXT("varene brant"), 20, [=, this] { return Bygd.tikk % DOGN > vinterfare::SKJER + 60; });
	Steg.Add([=, this] { const double Stor = Lagerbrann.Ild(); const Jobb J = Bygd.folk[0].jobb; Bygd.folk[0].jobb = Jobb::Vakt; const int32 T = Bygd.tikk % DOGN; Klokka(vinterfare::SKJER - 1); Lagerbrann.Stell(Bygd); Klokka(T); Lagerbrann.Stell(Bygd); const double Hjulpet = Lagerbrann.Ild(); Bygd.folk[0].jobb = J; Klokka(vinterfare::SKJER - 1); Lagerbrann.Stell(Bygd); Klokka(T); Lagerbrann.Stell(Bygd); Sjekk(TEXT("ilden er størst når varene brenner, og mindre når en vakt slukker"), Lagerbrann.Id() == *Brant && Stor > 0.9 && Hjulpet < Stor - 0.3 && Lagerbrann.Ild() == Stor); return true; }); Ta(TEXT("32d_stor_brann"));
	Steg.Add([=, this] { Bygd.tikk += DOGN; Klokka(500); return true; }); Vent(0.6); Steg.Add([=, this] { Sjekk(TEXT("dagen etter er det sot igjen, og ingen ild"), Lagerbrann.Id() == *Brant && Lagerbrann.Sot() > 0.5 && Lagerbrann.Ild() == 0.0); return true; }); Ta(TEXT("32e_sot"));
	Steg.Add([=, this] { const bool b = Bygd.Last(*Forbrann); Nullstill(false); Zoommal = UTSIKT; Kameramal = Hjem(); Sjekk(TEXT("bygda er som før brannen"), b && Lagerbrann.Id() < 0); return true; }); Vent(0.3);
	TilDet(TEXT("første vinternatt"), 30, Til(Aarstid::Vinter, NATT + 250)); Vent(1.0); Ta(TEXT("33_vinternatt"));
	TilDet(TEXT("dagen etter"), 30, [this] { return VinterIgjen() == AARSDAGER - 1 && Bygd.tikk % DOGN > 300; });
	Steg.Add([=, this] { bool bVarme = true; for (const Folk& F : Bygd.folk) bVarme &= !F.kald(); Sjekk(TEXT("ingen frøs med ved på lager"), bVarme && !Skjedd.Contains(Hendelse::Kaldt)); Ting* L = Lagerting(); Bygd.brukt[VED] += L->varer[VED]; L->varer[VED] = 0; Sjekk(TEXT("uten ved rådes det til å hogge"), Raad(Forraad()) == FString::Printf(TEXT("Chop %d more wood today"), Forraad().VedPerNatt)); return true; });
	TilDet(TEXT("det ble en natt uten ved"), 30, Til(Aarstid::Vinter, DOGN - 100)); Steg.Add([this] { bool bKald = false; for (const Folk& F : Bygd.folk) bKald |= F.kald(); Sjekk(TEXT("noen fryser"), bKald); bool bUte = false; for (auto& [Id, T] : Bygd.ting) bUte |= T.slag == Slag::Baal && Slukket(T); Sjekk(TEXT("bålet er slukket uten ved"), bUte); return true; }); Vent(0.5); Ta(TEXT("34_natt_uten_ved"));
	TilDet(TEXT("morgenen etter kulden"), 30, [this] { return VinterIgjen() == 1 && Bygd.tikk % DOGN > 250; }); Steg.Add([this] { Sjekk(TEXT("det meldes at noen frøs"), Skjedd.Contains(Hendelse::Kaldt)); return true; }); Vent(0.6); Ta(TEXT("35_kalde_folk"));
	Steg.Add([this] { Zoommal = 4.0; for (const Folk& F : Bygd.folk) if (const FVis* V = Vis.Find(F.id); V && F.kald()) Kameramal = V->Sted - FVector2D(0, 20); return Stegtid > 1.0; }); Ta(TEXT("36_kald_naer")); Steg.Add([=, this] { Zoommal = UTSIKT; Kameramal = Hjem(); Bygd.GiVarer(Lagerting()->id, VED, 60); return true; });
	TilDet(TEXT("våren kom"), 40, Til(Aarstid::Vaar, 300)); Vent(4.5); Steg.Add([this] { Sjekk(TEXT("snøen er borte, og bygda klarte vinteren"), Sno == 0.0 && Skjedd.Contains(Hendelse::Vaar) && Bygd.Aar() == 2 && Bygd.folk.size() >= 4); const std::string S = Bygd.Lagre(); gard::Bygd N; Sjekk(TEXT("lagring og lasting etter vinteren"), N.Last(S) && N.Lagre() == S); return true; }); Ta(TEXT("37_vaar"));
	// lyset gjennom et helt døgn. Klokke går fra 0 til 1800, uansett hvor langt døgnet er
	const auto Kl = [=, this](double Fra, const TCHAR* Bilde) { TilDet(TEXT("klokka gikk til neste bilde"), 30, [this, Fra] { const double K = tegning::Klokke(Bygd.tikk); return K >= Fra && K < Fra + 60.0; }); Vent(0.3); Ta(Bilde); };
	Kl(20, TEXT("38a_morgen")); Kl(700, TEXT("38b_dag")); Kl(1220, TEXT("38c_kveld")); Kl(1380, TEXT("38d_skumring")); Kl(1600, TEXT("38e_natt"));
	// når snøen kommer, og når den går, er bakken laget på forhånd, så spillet ikke hakker. Helt ute er det flest biter
	for (const bool bKommer : {true, false})
	{
		const TSharedRef<int32> Flest = MakeShared<int32>(0);
		Steg.Add([=, this] { int32 D = Bygd.Dag(); while ((Bygd.Tid(D) == Aarstid::Vinter) == bKommer) ++D; while ((Bygd.Tid(D) == Aarstid::Vinter) != bKommer) ++D; Bygd.tikk = (D - 1) * DOGN - DOGN / 9 - 20; Dagvist = Bygd.Dag(); Sno = bKommer ? 0.0 : 1.0; Zoommal = 1.0; Kameramal = Hjem(); Fart = 0; return true; }); Vent(2.0);
		TilDet(bKommer ? TEXT("snøen kom") : TEXT("snøen gikk"), 60, [=, this] { Fart = 4; if (Stegtid > 0.5) *Flest = FMath::Max(*Flest, P->Grunnen().Nye()); return Sno == (bKommer ? 1.0 : 0.0); });
		Steg.Add([=, this] { Fart = 1; UE_LOG(LogTemp, Display, TEXT("SELVTEST TALL %s: høyst %d nye biter i ett bilde"), bKommer ? TEXT("snøen kom") : TEXT("snøen gikk"), *Flest); Sjekk(TEXT("bakken var laget før snøen kom eller gikk"), *Flest <= 2); return true; }); Ta(bKommer ? TEXT("38f_snoen_kom") : TEXT("38g_snoen_gikk"));
	}
	Steg.Add([this] { Zoommal = UTSIKT; return true; });
	// en gammel lagring kan åpnes: -Lagring=fil. Filen bare leses
	if (FString F, T; FParse::Value(FCommandLine::Get(), TEXT("Lagring="), F)) { Steg.Add([this, F] { FString T; gard::Bygd N; const bool b = FFileHelper::LoadFileToString(T, *F) && N.Last(TCHAR_TO_UTF8(*T)); Sjekk(TEXT("den gamle lagringen kan åpnes"), b); if (b) { Bygd = MoveTemp(N); Nullstill(false); } return true; }); Vent(1.5); Ta(TEXT("39_gammel_lagring"));
		DraUt(TEXT("g"));
		Steg.Add([this] { Fart = 24 * DOGN / 1800; return Stegtid > 8.0; }); Steg.Add([this] { Fart = 1; Sjekk(TEXT("den gamle bygda lever videre et døgn"), Bygd.folk.size() >= 2); return true; }); Ta(TEXT("39b_gammel_neste_dag")); }
}
