#include "Utvikler.h"
#include "Lagring.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Kjerne/Juks.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Tegnehjelp.h"
#include "UnrealClient.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double X0 = 12.0, Y0 = 72.0, BREDDE = 290.0, KANTEN = 8.0, RAD = 18.0; // panelet, i samme mål som resten av flaten
const TCHAR* Fanenavn[] = {TEXT("People"), TEXT("Needs"), TEXT("Goods"), TEXT("Time"), TEXT("Build"), TEXT("Town"), TEXT("Test")};
// Navn på varene. En ny vare virker med en gang, men heter «Goods 5» til den får navn her
FString Varenavn(int32 V) { static const TCHAR* N[] = {TEXT("Wood"), TEXT("Stone"), TEXT("Fish"), TEXT("Vegetables"), TEXT("Berries"), TEXT("Iron"), TEXT("Coal"), TEXT("Crystals")}; return V < static_cast<int32>(UE_ARRAY_COUNT(N)) ? FString(N[V]) : FString::Printf(TEXT("Goods %d"), V + 1); }
FString Ord(const char* T) { return UTF8_TO_TCHAR(T); }
FString Datamappe(const ASkog& S) { FString M; return (FParse::Param(FCommandLine::Get(), TEXT("Selvtest")) && FParse::Value(FCommandLine::Get(), TEXT("Bildemappe="), M) ? M : FPaths::ProjectSavedDir()) / TEXT("Testdata"); }
}

FUtvikler::FUtvikler(ASkog& InSkog) : S(InSkog), Data(Datamappe(InSkog))
{
	Data.bPaa = !FParse::Param(FCommandLine::Get(), TEXT("NoTestData"));
	LagValg(); Fro = FMath::RandRange(1, 9999); FString Kjor;
	if (FParse::Value(FCommandLine::Get(), TEXT("DevRun="), Kjor, false)) Kjor.ParseIntoArray(Ko, TEXT(";"));
	bTall = FParse::Param(FCommandLine::Get(), TEXT("Perf")); bAapen = !Ko.IsEmpty() || FParse::Param(FCommandLine::Get(), TEXT("Dev"));
}

// ------------------------------------------------ alle knappene
void FUtvikler::LagValg()
{
	const auto Legg1 = [this](EFane F, const TCHAR* G, const FString& T, TFunction<void()> Gjor, TFunction<bool()> Paa = nullptr, bool bEndrer = true) { Valg.Add({F, G, T, MoveTemp(Gjor), MoveTemp(Paa), bEndrer}); };
	const auto Midten = [this] { return FIntPoint(FMath::Clamp(S.Rute(S.Kamera).X, 0, S.Bygd.B - 1), FMath::Clamp(S.Rute(S.Kamera).Y, 0, S.Bygd.H - 1)); };
	const auto Kom = [this](int32 Id) { const Folk* F = S.Bygd.Finn(Id); if (!F) { Si(TEXT("No room for more people"), true); return; } S.Stov(FVector2D(F->x + 0.5, F->y + 0.6) * S.R, TEXT("poff"), 8, Farge(Krem, 0.8f), 60, -10); Si(TEXT("Added ") + Ord(F->navn.c_str())); };
	// gjør det samme med den valgte eller med alle
	const auto Alle = [this](TFunction<void(int32)> Gjor, const TCHAR* Hva) { return [this, Gjor, Hva] { for (const int32 Id : Hvem()) Gjor(Id); Si(HvemTekst() + TEXT(": ") + Hva); }; };
	// det som bare gjelder én
	const auto En = [this](TFunction<void(int32)> Gjor) { return [this, Gjor] { if (S.Valgt) Gjor(S.Valgt); else Si(TEXT("Click a person first"), true); }; };
	const auto Penselvalg = [this, Legg1](EFane F, const TCHAR* G, const TCHAR* T, EPensel E) { Legg1(F, G, T, [this, E] { Pensel = Pensel == E ? EPensel::Ingen : E; Si(Pensel == EPensel::Ingen ? TEXT("Brush off") : TEXT("Click the map. Right-click to stop")); }, [this, E] { return Pensel == E; }, false); };
	const auto Bryter = [this, Legg1](EFane F, const TCHAR* G, const TCHAR* T, bool& B) { Legg1(F, G, T, [this, &B, T] { B = !B; Si(FString(T) + (B ? TEXT(": on") : TEXT(": off"))); }, [&B] { return B; }); };

	const EFane Fo = EFane::Folk;
	Legg1(Fo, TEXT("Add"), TEXT("Woman"), [=, this] { const FIntPoint M = Midten(); Kom(Juks::NyVoksen(S.Bygd, true, false, M.X, M.Y)); });
	Legg1(Fo, TEXT("Add"), TEXT("Man"), [=, this] { const FIntPoint M = Midten(); Kom(Juks::NyVoksen(S.Bygd, false, false, M.X, M.Y)); });
	Legg1(Fo, TEXT("Add"), TEXT("Old person"), [=, this] { const FIntPoint M = Midten(); Kom(Juks::NyVoksen(S.Bygd, FMath::RandBool(), true, M.X, M.Y)); });
	Legg1(Fo, TEXT("Add"), TEXT("Child"), [=, this] { const FIntPoint M = Midten(); Kom(Juks::NyttBarn(S.Bygd, -1, M.X, M.Y)); });
	Legg1(Fo, TEXT("Add"), TEXT("5 adults"), [=, this] { const FIntPoint M = Midten(); int32 N = 0; for (int32 I = 0; I < 5; ++I) N += Juks::NyVoksen(S.Bygd, I % 2 == 0, false, M.X, M.Y) >= 0; Si(FString::Printf(TEXT("Added %d adults"), N), N == 0); });
	Penselvalg(Fo, TEXT("Add where you click"), TEXT("Woman"), EPensel::Kvinne); Penselvalg(Fo, TEXT("Add where you click"), TEXT("Man"), EPensel::Mann); Penselvalg(Fo, TEXT("Add where you click"), TEXT("Child"), EPensel::Barn);
	Legg1(Fo, TEXT("Family"), TEXT("Find a partner"), En([this](int32 Id) { const int32 P = Juks::FinnPartner(S.Bygd, Id); if (P < 0) Si(TEXT("Nobody here fits"), true); else Si(S.Navn(Id) + TEXT(" and ") + S.Navn(P) + TEXT(" are a couple")); }));
	Legg1(Fo, TEXT("Family"), TEXT("Have a child"), En([=, this](int32 Id) { if (S.Barn(Id)) Si(TEXT("Pick an adult"), true); else Kom(Juks::NyttBarn(S.Bygd, Id, 0, 0)); }));
	Legg1(Fo, TEXT("Family"), TEXT("Break up"), En([this](int32 Id) { const bool bOk = Juks::Skill(S.Bygd, Id); Si(bOk ? S.Navn(Id) + TEXT(" is single") : FString(TEXT("Has no partner")), !bOk); }));
	Legg1(Fo, TEXT("Person"), TEXT("1 year older"), Alle([this](int32 Id) { Juks::Eldre(S.Bygd, Id, 4 * AARSDAGER); }, TEXT("1 year older")));
	Legg1(Fo, TEXT("Person"), TEXT("Best skills"), Alle([this](int32 Id) { Juks::Evner(S.Bygd, Id, familie::EVNE_MAKS); }, TEXT("best at every job")));
	Legg1(Fo, TEXT("Person"), TEXT("Normal skills"), Alle([this](int32 Id) { Juks::Evner(S.Bygd, Id, familie::EVNE_VANLIG); }, TEXT("normal skills")));
	Legg1(Fo, TEXT("Person"), TEXT("Remove"), En([this](int32 Id) { const FString N = S.Navn(Id); const bool bOk = Juks::Fjern(S.Bygd, Id); Si(bOk ? N + TEXT(" was removed") : FString(TEXT("The last person has to stay")), !bOk); }));
	for (int32 J = 0; J < static_cast<int32>(Jobb::Antall); ++J) Legg1(Fo, TEXT("Job"), Ord(Bygd::Tekst(static_cast<Jobb>(J))), [this, J] { int32 N = 0; for (const int32 Id : Hvem()) N += S.Bygd.GiJobb(Id, static_cast<Jobb>(J)); Si(N ? HvemTekst() + TEXT(": ") + Ord(Bygd::Tekst(static_cast<Jobb>(J))) : FString(TEXT("Children do not work")), !N); });

	const EFane Be = EFane::Behov; using B = Juks::Behov;
	const auto Behov1 = [=, this](const TCHAR* G, const TCHAR* T, B Hva) { Legg1(Be, G, T, Alle([this, Hva](int32 Id) { Juks::Sett(S.Bygd, Id, Hva); }, T)); };
	Behov1(TEXT("Food"), TEXT("Full"), B::Mett); Behov1(TEXT("Food"), TEXT("Hungry"), B::Sulten); Behov1(TEXT("Food"), TEXT("Starved for days"), B::Utsultet);
	Behov1(TEXT("Warmth"), TEXT("Warm"), B::Varm); Behov1(TEXT("Warmth"), TEXT("Cold"), B::Kald); Behov1(TEXT("Warmth"), TEXT("Frozen for nights"), B::Forfrossen);
	Legg1(Be, TEXT("Knows the others"), TEXT("Not at all"), En([this](int32 Id) { Juks::Kjenn(S.Bygd, Id, 0); Si(S.Navn(Id) + TEXT(" knows nobody")); }));
	Legg1(Be, TEXT("Knows the others"), TEXT("Almost a couple"), En([this](int32 Id) { const Folk* F = S.Bygd.Finn(Id); if (F->barn || F->partner >= 0) { Si(TEXT("Pick a single adult"), true); return; } Juks::Kjenn(S.Bygd, Id, familie::PAR_KJENT - 1); Si(S.Navn(Id) + TEXT(" is close to everyone")); }));
	Bryter(Be, TEXT("All the time"), TEXT("Never hungry"), bAldriSulten); Bryter(Be, TEXT("All the time"), TEXT("Never cold"), bAldriKald);

	const EFane Va = EFane::Varer;
	for (int32 V = 0; V < VARER; ++V)
	{
		const FString N = Varenavn(V); const auto Gi = [this, V, N](int32 A) { const int32 K = Juks::Gi(S.Bygd, static_cast<Vare>(V), A); Si(K ? FString::Printf(TEXT("%s +%d"), *N, K) : FString(TEXT("Storage is full")), !K); };
		Legg1(Va, *N, TEXT("+10"), [Gi] { Gi(10); }); Legg1(Va, *N, TEXT("+50"), [Gi] { Gi(50); }); Legg1(Va, *N, TEXT("Fill"), [Gi] { Gi(1 << 20); });
		Legg1(Va, *N, TEXT("-10"), [this, V, N] { Si(FString::Printf(TEXT("%s -%d"), *N, Juks::Ta(S.Bygd, static_cast<Vare>(V), 10))); }); Legg1(Va, *N, TEXT("Empty"), [this, V, N] { Juks::Ta(S.Bygd, static_cast<Vare>(V), 1 << 20); Si(N + TEXT(": empty")); });
	}
	Legg1(Va, TEXT("Everything"), TEXT("Fill"), [this] { for (int32 V = 0; V < VARER; ++V) Juks::Gi(S.Bygd, static_cast<Vare>(V), 1 << 20); Si(TEXT("All storage is full")); });
	Legg1(Va, TEXT("Everything"), TEXT("Empty"), [this] { for (int32 V = 0; V < VARER; ++V) Juks::Ta(S.Bygd, static_cast<Vare>(V), 1 << 20); Si(TEXT("All storage is empty")); });
	Bryter(Va, TEXT("Everything"), TEXT("Always full"), bFulltLager);

	const EFane Ti = EFane::Tid;
	for (const int32 F : {0, 1, 4}) Legg1(Ti, TEXT("Speed"), F ? FString::Printf(TEXT("%dx"), F) : FString(TEXT("Pause")), [this, F] { S.Fart = F; }, [this, F] { return S.Fart == F; }, false);
	for (const int32 F : {12, 24, 48, 100}) Legg1(Ti, TEXT("Speed"), FString::Printf(TEXT("%dx"), F), [this, F] { S.Fart = F; }, [this, F] { return S.Fart == F; });
	Legg1(Ti, TEXT("Speed"), TEXT("One step"), [this] { S.Fart = 0; S.Bygd.Tikk(); S.Tall.Folg(S.Bygd); Si(FString::Printf(TEXT("Step %d"), S.Bygd.tikk)); });
	const TCHAR* Tider[] = {TEXT("Morning"), TEXT("Noon"), TEXT("Evening"), TEXT("Night")}; const TCHAR* Aar[] = {TEXT("Spring"), TEXT("Summer"), TEXT("Autumn"), TEXT("Winter")};
	for (int32 I = 0; I < 4; ++I) Legg1(Ti, TEXT("Skip to next"), Tider[I], [this, I, T = Tider[I]] { Juks::Til(S.Bygd, static_cast<Juks::Klokke>(I)); Si(FString::Printf(TEXT("%s, day %d"), T, S.Bygd.Dag())); });
	for (int32 I = 0; I < 4; ++I) Legg1(Ti, TEXT("Skip to season"), Aar[I], [this, I, T = Aar[I]] { const bool bOk = Juks::Til(S.Bygd, static_cast<Aarstid>(I)); Si(bOk ? FString::Printf(TEXT("%s, day %d"), T, S.Bygd.Dag()) : FString(TEXT("It already is ")) + T, !bOk); });
	for (const int32 D : {1, 5}) Legg1(Ti, TEXT("Skip days"), D > 1 ? FString::Printf(TEXT("%d days"), D) : FString(TEXT("1 day")), [this, D] { Juks::Fram(S.Bygd, D); Si(FString::Printf(TEXT("Day %d"), S.Bygd.Dag())); });
	Legg1(Ti, TEXT("Play fast"), TEXT("1 day"), [this] { Spill(DOGN, TEXT("1 day")); }); Legg1(Ti, TEXT("Play fast"), TEXT("1 season"), [this] { Spill(DOGN * AARSDAGER, TEXT("1 season")); }); Legg1(Ti, TEXT("Play fast"), TEXT("1 year"), [this] { Spill(4 * DOGN * AARSDAGER, TEXT("1 year")); });
	Legg1(Ti, TEXT("Play fast"), TEXT("Next event"), [this] { Spill(4 * DOGN * AARSDAGER, TEXT("to next event")); bTilHendelse = true; });
	Legg1(Ti, TEXT("Play fast"), TEXT("Stop"), [this] { Fram = 0; Si(TEXT("Stopped")); }, nullptr, false);
	Legg1(Ti, TEXT("Danger"), TEXT("Wolves tonight"), [this] { const bool bOk = Juks::Ulver(S.Bygd); Si(bOk ? TEXT("Wolves are coming") : TEXT("Wolves found no dark way in"), !bOk); });
	const EFane Pr = EFane::Prove;
	Legg1(Pr, TEXT("Numbers on screen"), TEXT("Performance (F3)"), [this] { bTall = !bTall; Talltid = 0.0; Si(bTall ? TEXT("Showing performance") : TEXT("Performance is hidden")); }, [this] { return bTall; }, false);

	Legg1(Pr, TEXT("Show on the map"), TEXT("Where people can walk"), [this] { bRekker = !bRekker; Si(bRekker ? TEXT("Blue can be reached, red is cut off") : TEXT("Hidden")); }, [this] { return bRekker; }, false);
	Legg1(Pr, TEXT("Show on the map"), TEXT("What people do"), [this] { bGjor = !bGjor; Si(bGjor ? TEXT("Showing what everyone does, and why") : TEXT("Hidden")); }, [this] { return bGjor; }, false);
	const auto Selv = [=, this](const TCHAR* T, int32 Hver) { Legg1(Pr, TEXT("Let the computer play"), T, [this, T, Hver] { Spillerhver = Spillerhver == Hver ? 0 : Hver; Spiller = {}; Si(Spillerhver ? FString::Printf(TEXT("The computer looks after the town: %s"), *FString(T).ToLower()) : FString(TEXT("You decide again"))); }, [this, Hver] { return Spillerhver == Hver; }); };
	Selv(TEXT("Every 10 s"), 10 * TIKK); Selv(TEXT("Every minute"), 60 * TIKK); Selv(TEXT("Once a day"), DOGN);

	const EFane By = EFane::Bygg;
	Penselvalg(By, TEXT("No cost"), TEXT("House"), EPensel::Hus); Penselvalg(By, TEXT("No cost"), TEXT("Storage"), EPensel::Lager); Penselvalg(By, TEXT("No cost"), TEXT("Gatherer's hut"), EPensel::Sanker); Penselvalg(By, TEXT("No cost"), TEXT("Forester's hut"), EPensel::Skogvokter); Penselvalg(By, TEXT("No cost"), TEXT("Mine"), EPensel::Gruve); Penselvalg(By, TEXT("No cost"), TEXT("Smithy"), EPensel::Smie); Penselvalg(By, TEXT("No cost"), TEXT("Watchtower"), EPensel::Taarn); Penselvalg(By, TEXT("No cost"), TEXT("Torch"), EPensel::Fakkel); Penselvalg(By, TEXT("No cost"), TEXT("Field"), EPensel::Jorde);
	Penselvalg(By, TEXT("No cost"), TEXT("Tree"), EPensel::Tre); Penselvalg(By, TEXT("No cost"), TEXT("Rock"), EPensel::Berg); Penselvalg(By, TEXT("Clear"), TEXT("Erase"), EPensel::Rydd);
	Legg1(By, TEXT("Building sites"), TEXT("Finish all"), [this] { const int32 N = Juks::Ferdigstill(S.Bygd); Si(FString::Printf(TEXT("Finished %d"), N), !N); }); Bryter(By, TEXT("Building sites"), TEXT("Finish at once"), bFerdigMedEnGang);
	const auto Avdekk = [=, this](const TCHAR* T, int32 Langt) { Legg1(By, TEXT("Unknown land"), T, [=, this] { if (!S.Bygd.Vokser()) { Si(TEXT("Everything here is known"), true); return; } const FIntPoint M = Midten(); Juks::Avdekk(S.Bygd, M.X, M.Y, Langt); Si(TEXT("The land around here is known")); }); }; Avdekk(TEXT("Reveal here"), 40); Avdekk(TEXT("Reveal far"), 150);
	Legg1(By, TEXT("Fields"), TEXT("Ready to harvest"), [this] { const int32 N = Juks::Modne(S.Bygd); Si(N ? FString::Printf(TEXT("%d fields are ripe"), N) : FString(TEXT("There are no fields")), !N); });

	const EFane To = EFane::Bygd; using O = Juks::Oppsett;
	const auto Ferdig = [=, this](const TCHAR* T, O Hva) { Legg1(To, TEXT("Ready-made"), T, [this, T, Hva] { NyBygd([this, Hva](Bygd& N) { Juks::Lag(N, Hva, Fro); }); Si(FString::Printf(TEXT("%s, forest %u"), T, Fro)); }); };
	Ferdig(TEXT("Small town"), O::Liten); Ferdig(TEXT("Big town"), O::Stor); Ferdig(TEXT("Hard winter"), O::HardVinter);
	const auto Skog = [=, this](const TCHAR* T, TFunction<uint32()> Velg) { Legg1(To, TEXT("New forest"), T, [this, Velg] { Fro = Velg(); NyBygd([this](Bygd& N) { N.NyVerden(Fro, gard::Bygd::STOR); }); Si(FString::Printf(TEXT("Forest %u"), Fro)); }); };
	Skog(TEXT("Random"), [] { return static_cast<uint32>(FMath::RandRange(1, 9999)); }); Skog(TEXT("Same again"), [this] { return Fro; }); Skog(TEXT("Previous"), [this] { return Fro > 1 ? Fro - 1 : 1u; }); Skog(TEXT("Next"), [this] { return Fro + 1; });
	Legg1(To, TEXT("Goal"), TEXT("Skip goal"), [this] { int32 A = 0, C = 0; if (S.Mal(A, C).IsEmpty()) { Si(TEXT("No goals left"), true); return; } ++S.Bygd.maalnr; Si(TEXT("Goal skipped")); });
	Legg1(To, TEXT("Goal"), TEXT("First goal"), [this] { S.Bygd.maalnr = 0; Si(TEXT("Back to the first goal")); });
	static const TCHAR* Plasser[] = {TEXT("test_slot_1.txt"), TEXT("test_slot_2.txt"), TEXT("test_slot_3.txt")};
	for (int32 I = 0; I < 3; ++I) Legg1(To, TEXT("Save a copy"), FString::Printf(TEXT("Copy %d"), I + 1), [this, I] { const bool bOk = FFileHelper::SaveStringToFile(Ord(S.Bygd.Lagre().c_str()), *S.Fil(Plasser[I])); Si(bOk ? FString::Printf(TEXT("Saved copy %d"), I + 1) : FString(TEXT("Could not save")), !bOk); }, nullptr, false);
	for (int32 I = 0; I < 3; ++I) Legg1(To, TEXT("Load a copy"), FString::Printf(TEXT("Copy %d"), I + 1), [this, I] { Hent(Plasser[I], *FString::Printf(TEXT("copy %d"), I + 1)); }, nullptr, false);
	for (const int32 N : {30, 60, 100}) Legg1(To, TEXT("Fill the town"), FString::Printf(TEXT("%d people"), N), [=, this] { const FIntPoint M = Midten(); int32 K = 0; while (static_cast<int32>(S.Bygd.folk.size()) < N && Juks::NyVoksen(S.Bygd, K % 2 == 0, false, M.X, M.Y) >= 0) ++K; Si(FString::Printf(TEXT("Added %d adults"), K)); });
	Legg1(Pr, TEXT("Make it happen"), TEXT("Birth"), [this] { const int32 Id = Juks::Fodsel(S.Bygd, S.Valgt ? S.Valgt : -1); Si(Id >= 0 ? S.Navn(Id) + TEXT(" was born") : FString(TEXT("Needs a couple")), Id < 0); });
	Legg1(Pr, TEXT("Make it happen"), TEXT("Newcomer"), [this] { const int32 Id = Juks::Innflytter(S.Bygd); Si(Id >= 0 ? S.Navn(Id) + TEXT(" arrived") : FString(TEXT("No room for more people")), Id < 0); });
	Legg1(Pr, TEXT("Make it happen"), TEXT("Someone leaves"), [this] { const int32 Id = S.Valgt ? S.Valgt : S.Bygd.folk.back().id; const FString N = S.Navn(Id); const bool bOk = Juks::Reis(S.Bygd, Id); Si(bOk ? N + TEXT(" left") : FString(TEXT("The last person has to stay")), !bOk); });
	Legg1(Pr, TEXT("Something wrong?"), TEXT("Report bug (F2)"), [this] { Meldfeil(); }, nullptr, false);
	Legg1(Pr, TEXT("Something wrong?"), TEXT("Check this town"), [this] { const bool bOk = Hel(); Si(bOk ? TEXT("Goods add up, and it saves and loads") : TEXT("Something is wrong with this town"), !bOk); }, nullptr, false);
	Legg1(Pr, TEXT("Test data"), TEXT("Record"), [this] { Data.bPaa = !Data.bPaa; Si(Data.bPaa ? TEXT("Recording numbers on this computer") : TEXT("Recording is off")); }, [this] { return Data.bPaa; }, false);
	Legg1(Pr, TEXT("Test data"), TEXT("Open folder"), [this] { if (!S.bTest) FPlatformProcess::ExploreFolder(*FPaths::ConvertRelativePathToFull(Data.Mappe)); Si(TEXT("The numbers are in Testdata")); }, nullptr, false);
	Legg1(To, TEXT("Leave the test"), TEXT("Back to my town"), [this] { Hjem(); }, nullptr, false);
	Legg1(To, TEXT("Leave the test"), TEXT("Open last test town"), [this] { Hent(TEXT("test_skogen.txt"), TEXT("the last test town")); }, nullptr, false);
}

// ------------------------------------------------ prøvebygda
// Den vanlige bygda lagres og leses tilbake før noe endres. Stemmer ikke filen, blir ingenting endret
bool FUtvikler::TilProve()
{
	if (bProve) return true;
	const std::string Naa = S.Bygd.Lagre(); Bygd N; if (!S.Lagre() || !N.Last(Naa)) { Si(TEXT("Could not save your town, so nothing was changed"), true); return false; } // lagringen leses alltid tilbake, se Arkiv.h
	Egen = Naa; Egentall = S.Tall.Lagre(); bProve = true; return true;
}

void FUtvikler::Hjem()
{
	if (!bProve) { Si(TEXT("This is your own town"), true); return; }
	Bygd N; if (!N.Last(Egen)) { Si(TEXT("Could not open your town. The file is untouched"), true); return; }
	const std::string Tallene = Egentall; Forlat();
	S.Bygd = MoveTemp(N); S.Nullstill(false); S.Tall.Last(Tallene, S.Bygd); Si(TEXT("Back in your own town"));
}

void FUtvikler::Forlat()
{
	if (bProve) S.Lagre(); bProve = false; Egen.clear(); Egentall.clear(); bAldriSulten = bAldriKald = bFulltLager = bFerdigMedEnGang = false; Spillerhver = 0; Fram = 0; Pensel = EPensel::Ingen; Data.NyBygd();
}

void FUtvikler::Hent(const TCHAR* Fil, const TCHAR* Navn)
{
	FString T; Bygd N; if (!FFileHelper::LoadFileToString(T, *S.Fil(Fil), FFileHelper::EHashOptions::None, FILEREAD_Silent) || !N.Last(TCHAR_TO_UTF8(*T))) { Si(TEXT("Nothing saved there"), true); return; }
	if (!TilProve()) return;
	Fram = 0; Spiller = {}; S.Bygd = MoveTemp(N); S.Nullstill(false); Data.NyBygd(); Si(FString(TEXT("Opened ")) + Navn);
}

void FUtvikler::NyBygd(TFunctionRef<void(Bygd&)> Lag) { Bygd N; Lag(N); Fram = 0; Spiller = {}; S.Bygd = MoveTemp(N); S.Nullstill(false); Data.NyBygd(); }

// ------------------------------------------------ hjelp
void FUtvikler::Si(const FString& Tekst, bool bFeil) { Sagt = Tekst; bSagtFeil = bFeil; Sagttid = 0.0; if (bFeil) S.Lyd->Spill(ELyd::Feil, 0.5f); }
TArray<int32> FUtvikler::Hvem() const { TArray<int32> U; if (S.Valgt) U.Add(S.Valgt); else for (const Folk& F : S.Bygd.folk) U.Add(F.id); return U; }
FString FUtvikler::HvemTekst() const { return S.Valgt ? S.Navn(S.Valgt) : FString(TEXT("Everyone")); }

void FUtvikler::Hold()
{
	if (Spillerhver) Spiller.Tikk(S.Bygd, Spillerhver);
	if (bAldriSulten) for (Folk& F : S.Bygd.folk) Juks::Sett(S.Bygd, F.id, Juks::Behov::Mett);
	if (bAldriKald) for (Folk& F : S.Bygd.folk) Juks::Sett(S.Bygd, F.id, Juks::Behov::Varm);
	if (bFulltLager) for (int32 V = 0; V < VARER; ++V) Juks::Gi(S.Bygd, static_cast<Vare>(V), 1 << 20);
	if (bFerdigMedEnGang) Juks::Ferdigstill(S.Bygd);
}

void FUtvikler::Spill(int32 Tikk, const TCHAR* Navn) { bTilHendelse = false; Fram = Framalt = Tikk; Framnavn = Navn; Framtid = 0.0; Si(FString(TEXT("Playing ")) + Navn); }

Slag FUtvikler::Penselslag(EPensel E) { return E == EPensel::Hus ? Slag::Hus : E == EPensel::Lager ? Slag::Lager : E == EPensel::Sanker ? Slag::Sankerhytte : E == EPensel::Skogvokter ? Slag::Skogvokterhytte : E == EPensel::Gruve ? Slag::Gruvehus : E == EPensel::Smie ? Slag::Smie : E == EPensel::Taarn ? Slag::Vakttaarn : E == EPensel::Fakkel ? Slag::Fakkel : E == EPensel::Jorde ? Slag::Aaker : E == EPensel::Berg ? Slag::Berg : Slag::Tre; }
FIntPoint FUtvikler::Penselrute() const { return Bygning() ? S.Byggested(Penselslag(Pensel), S.Mus) : S.Rute(S.TilVerden(S.Mus)); }
bool FUtvikler::Mal(FIntPoint Q, bool bBareSe)
{
	if (Q.X < 0 || Q.Y < 0 || Q.X >= S.Bygd.B || Q.Y >= S.Bygd.H) return false;
	if (Pensel == EPensel::Rydd) { const Ting* T = S.Bygd.Paa(Q.X, Q.Y); return bBareSe ? T && T->slag != Slag::Baal : Juks::Rydd(S.Bygd, Q.X, Q.Y); }
	if (Pensel >= EPensel::Hus) return bBareSe ? Juks::KanSette(S.Bygd, Penselslag(Pensel), Q.X, Q.Y) : Juks::Sett(S.Bygd, Penselslag(Pensel), Q.X, Q.Y) >= 0;
	if (bBareSe) return S.Bygd.Fri(Q.X, Q.Y);
	const int32 Id = Pensel == EPensel::Barn ? Juks::NyttBarn(S.Bygd, -1, Q.X, Q.Y) : Juks::NyVoksen(S.Bygd, Pensel == EPensel::Kvinne, false, Q.X, Q.Y); if (Id >= 0) Si(TEXT("Added ") + S.Navn(Id)); return Id >= 0;
}

// ------------------------------------------------ hvert bilde
void FUtvikler::Steg(double Dt)
{
	Maaler.Nytt(); Sagttid += Dt; Bildetid = FMath::Lerp(Bildetid, FMath::Max(1e-4, Dt), 0.05); if (S.Start > 0.0 && Ko.IsEmpty()) return;
	if (!Data.Varsel.IsEmpty()) { Si(Data.Varsel, true); Data.Varsel.Reset(); }
	const TCHAR* Modus = bProve ? TEXT("dev") : S.bTest ? TEXT("selftest") : TEXT("normal"); if (S.Start <= 0.0 && !S.bMeny) Data.Bilde(S.Bygd, Maaler.Siste, Modus, S.Fart);
	if (!S.bMeny)
	{
		if (bProve) Hold();
		if (Fram > 0)
		{
			// spiller så mye som får plass i hvert bilde, så spillet fortsatt svarer
			const double Fra = FPlatformTime::Seconds(); double Naa = Fra;
			const size_t Kjent = S.Bygd.hendelser.size(); do { S.Bygd.Tikk(); S.Tall.Folg(S.Bygd); if (bTilHendelse && S.Bygd.hendelser.size() > Kjent) { Framalt -= Fram - 1; Fram = 1; Framnavn = TEXT("until something happened"); } Hold(); Data.Tikket(S.Bygd); --Fram; Naa = FPlatformTime::Seconds(); } while (Fram > 0 && Naa - Fra < 0.010);
			Maaler.Del[static_cast<int32>(EDel::Regler)] += (Naa - Fra) * 1000.0; Framtid += Naa - Fra; if (!Fram) Si(FString::Printf(TEXT("Played %s, %.2f ms per step"), *Framnavn, Framtid * 1000.0 / FMath::Max(1, Framalt)));
		}
	}
	if (bMaler && Pensel != EPensel::Ingen && !S.PaaFlate(S.Mus)) if (const FIntPoint Q = Penselrute(); Q != Sistmalt) { Sistmalt = Q; if (Mal(Q, true) && TilProve() && Mal(Q, false)) S.Lyd->Spill(ELyd::Klikk, 0.4f); }
	Kovent = FMath::Max(0.0, Kovent - Dt); if (Ko.IsEmpty() || Fram > 0 || Kovent > 0.0) return;
	// -DevRun: «gruppe: knapp», eller «@navn» for å velge en person
	S.Start = 0.0; Kovent = 0.2; const FString N = Ko[0].TrimStartAndEnd(); Ko.RemoveAt(0); bool bFant = false;
	if (N.StartsWith(TEXT("@"))) { S.Valgt = 0; for (const Folk& F : S.Bygd.folk) if (N.Mid(1).Equals(Ord(F.navn.c_str()), ESearchCase::IgnoreCase)) { S.Valgt = F.id; bFant = true; } }
	else for (int32 I = 0; I < Valg.Num() && !bFant; ++I) if (N.Equals(Valg[I].Gruppe + TEXT(": ") + Valg[I].Tekst, ESearchCase::IgnoreCase)) { bFant = true; Fane = Valg[I].Fane; Trykk(I); bFant = !bSagtFeil; }
	UE_LOG(LogTemp, Display, TEXT("DEVRUN %s %s"), bFant ? TEXT("OK") : TEXT("FEIL"), *N);
}

// ------------------------------------------------ mus og taster
bool FUtvikler::Over(FVector2D Skjerm) const { const FVector2D D = S.TilFlate(Skjerm) - FVector2D(X0, Y0); return bAapen && D.X >= 0.0 && D.Y >= 0.0 && D.X < BREDDE && D.Y < Hoyde; }
int32 FUtvikler::KnappUnder(FVector2D Skjerm) const { const FVector2D F = S.TilFlate(Skjerm); if (bAapen) for (const FKnapp& K : Knapper) { const FVector2D D = F - K.Sted; if (D.X >= 0.0 && D.Y >= 0.0 && D.X < K.Storrelse.X && D.Y < K.Storrelse.Y) return K.Valg; } return MIN_int32; }

void FUtvikler::Trykk(int32 Nr)
{
	bSagtFeil = false;
	if (Nr == -1) { bAapen = false; Pensel = EPensel::Ingen; S.Lyd->Spill(ELyd::Slipp); return; }
	S.Lyd->Spill(ELyd::Klikk); if (Nr < -1) { Fane = static_cast<EFane>(-Nr - 2); return; }
	if (!Valg.IsValidIndex(Nr) || (Valg[Nr].bEndrer && !TilProve())) return;
	Valg[Nr].Gjor(); if (Valg[Nr].bEndrer) Data.Skriv(S.Bygd, TEXT("dev"), S.Valgt ? S.Navn(S.Valgt) : FString(), Valg[Nr].Gruppe + TEXT(": ") + Valg[Nr].Tekst + (Sagttid <= 0.0 ? TEXT(" (") + Sagt + TEXT(")") : FString()));
}

bool FUtvikler::Tast(const FInputKeyEventArgs& A)
{
	const bool bNed = A.Event == IE_Pressed || A.Event == IE_DoubleClick;
	if (A.Key == EKeys::F1) { if (bNed) { bAapen = !bAapen; Pensel = EPensel::Ingen; bNede = bMaler = false; if (S.Start > 1.5) S.Start = 1.5; S.Lyd->Spill(ELyd::Klikk); } return true; }
	if (A.Key == EKeys::F2) { if (bNed) Meldfeil(); return true; }
	if (A.Key == EKeys::F3) { if (bNed) { bTall = !bTall; Talltid = 0.0; S.Lyd->Spill(ELyd::Klikk); } return true; }
	if (!bAapen || S.bMeny || S.Start > 0.0) { if (A.Event == IE_Released) bNede = bMaler = false; return false; }
	if (A.Key == EKeys::LeftMouseButton)
	{
		if (UGameViewportClient* V = S.GetWorld()->GetGameViewport(); V && !S.bTest) { FVector2D M; if (V->GetMousePosition(M)) S.Mus = M; }
		if (bNed && S.PanelUnder(S.Mus) && !Over(S.Mus)) return false;
		if (bNed && Over(S.Mus)) { bNede = true; Trykket = KnappUnder(S.Mus); return true; }
		if (bNed && Pensel != EPensel::Ingen && !S.PaaFlate(S.Mus))
		{
			bMaler = true; Sistmalt = Penselrute(); if (!Mal(Sistmalt, true)) Si(TEXT("Not possible there"), true); else if (TilProve() && Mal(Sistmalt, false)) S.Lyd->Spill(ELyd::Kort);
			if (Pensel < EPensel::Jorde) bMaler = false; // folk og hus kommer én om gangen
			bNede = true; Trykket = MIN_int32; return true;
		}
		if (A.Event == IE_Released && bNede) { bNede = bMaler = false; const int32 K = KnappUnder(S.Mus); if (K == Trykket && K != MIN_int32) Trykk(K); return true; }
		return false;
	}
	if (bNed && Pensel != EPensel::Ingen && (A.Key == EKeys::RightMouseButton || A.Key == EKeys::Escape)) { Pensel = EPensel::Ingen; bMaler = false; Si(TEXT("Brush off")); return true; }
	return bNed && A.Key == EKeys::RightMouseButton && Over(S.Mus);
}

// ------------------------------------------------ på skjermen
void FUtvikler::Legg()
{
	Knapper.Reset(); Titler.Reset(); Linjer.Reset(); double X = X0 + KANTEN, Y = Y0 + 22.0; const double Hoyre = X0 + BREDDE - KANTEN;
	Knapper.Add({-1, FVector2D(X0 + BREDDE - 20.0, Y0 + 3.0), FVector2D(16, 16)});
	const double Fb = (BREDDE - 2 * KANTEN + 2.0) / static_cast<int32>(EFane::Antall); for (int32 I = 0; I < static_cast<int32>(EFane::Antall); ++I) Knapper.Add({-2 - I, FVector2D(X + I * Fb, Y), FVector2D(Fb - 2.0, RAD)});
	Y += RAD + 6.0; if (Fane == EFane::Folk || Fane == EFane::Behov) { Titler.Add({S.Valgt ? TEXT("Changes ") + S.Navn(S.Valgt) : FString(TEXT("Changes everyone. Click a person to pick one")), Y}); Y += 14.0; }
	FString G; for (int32 I = 0; I < Valg.Num(); ++I)
	{
		const FValg& V = Valg[I]; if (V.Fane != Fane) continue;
		const double B = S.P->Bredde(V.Tekst) + 14.0;
		if (V.Gruppe != G)
		{
			if (!G.IsEmpty()) Y += RAD + 4.0; G = V.Gruppe; X = X0 + KANTEN; FString T = G;
			if (Fane == EFane::Varer) for (int32 K = 0; K < VARER; ++K) if (G == Varenavn(K)) T += FString::Printf(TEXT(": %d in storage"), S.Bygd.Antall(static_cast<Vare>(K)));
			if (Fane == EFane::Bygd && G == TEXT("New forest")) T += FString::Printf(TEXT(" (number %u)"), Fro);
			Titler.Add({T, Y}); Y += 12.0;
		}
		else if (X + B > Hoyre) { X = X0 + KANTEN; Y += RAD + 2.0; }
		Knapper.Add({I, FVector2D(X, Y), FVector2D(B, RAD)}); X += B + 3.0;
	}
	Y += RAD + 7.0; Bunnlinje = Y;
	// det reglene vet om den som er valgt
	if (const Folk* F = S.Valgt && (Fane == EFane::Folk || Fane == EFane::Behov) ? S.Bygd.Finn(S.Valgt) : nullptr)
	{
		Linjer.Add(FString::Printf(TEXT("%s, %d days old, number %d"), F->barn ? TEXT("Child") : F->gammel ? TEXT("Old") : TEXT("Adult"), F->alder, F->id));
		Linjer.Add(FString::Printf(TEXT("Food %d%%, cold nights %d, carries %d of %d"), F->sult * 100 / tall::METT, F->kulde, F->antall, F->plass));
		if (Fane == EFane::Folk)
		{
			// hva personen er på vei til, og hvorfor den eventuelt står
			Linjer.Add(TEXT("Now: ") + Ord(S.Bygd.Gjoremaal(*F).c_str())); const auto T = S.Bygd.ting.find(F->plan.maal); if (T != S.Bygd.ting.end()) Linjer.Add(FString::Printf(TEXT("Target %d at %d, %d. %d squares to walk"), T->first, T->second.x, T->second.y, static_cast<int32>(F->bane.size())));
			if (const FString G1 = Hvorfor(*F); !G1.IsEmpty()) Linjer.Add(TEXT("Why: ") + G1);
		}
		if (Fane == EFane::Behov) Linjer.Add(FString::Printf(TEXT("Without food for %d steps, without heat for %d"), F->sultet, F->frost));
		// ferdighetene i prosent, på så mange linjer som trengs
		FString E; if (!F->barn) for (int32 J = 1; J < static_cast<int32>(Jobb::Antall); ++J) { const FString N = FString::Printf(TEXT("%s %d"), *Ord(Bygd::Tekst(static_cast<Jobb>(J))), F->evne[J]); if (!E.IsEmpty() && S.P->Bredde(E + TEXT(", ") + N) > BREDDE - 2 * KANTEN) { Linjer.Add(E); E.Reset(); } E += (E.IsEmpty() ? TEXT("") : TEXT(", ")) + N; }
		if (!E.IsEmpty()) Linjer.Add(E);
	}
	if (Fane == EFane::Prove && Spillerhver) Linjer.Add(TEXT("Computer: ") + (Spiller.siste.empty() ? FString(TEXT("nothing yet")) : Ord(Spiller.siste.c_str())));
	Hoyde = Y + Linjer.Num() * 12.0 + 32.0 - Y0;
}

void FUtvikler::Tegn()
{
	UPensel& P = *S.P; const double B = S.Flatebredde();
	if (bProve && S.Start <= 0.0)
	{
		const FString T = TEXT("Test town. Your own town is safe"); const double L = P.Bredde(T) + 20.0, X = FMath::RoundToDouble((B - L) * 0.5); P.Panel(FVector2D(X, 12), FVector2D(L, 20), Farge(0x7d4cc0, 0.95f), 2.0); P.Tekst(T, FVector2D(X + 10, 17), FLinearColor::White);
	}
	if (S.Start <= 0.0 && !S.bMeny) { if (bRekker) TegnRekker(); if (bGjor) TegnGjor(); }
	if (bTall && S.Start <= 0.0) TegnTall();
	if (!bAapen || S.bMeny || S.Start > 0.0) return;
	Legg(); const FLinearColor Svak = Farge(0x8f9cc4);
	if (Pensel != EPensel::Ingen && !S.PaaFlate(S.Mus))
	{
		// ruten under musen: grønn når det går, rød når det ikke går
		const FIntPoint Q = Penselrute(); int Nb = 1, Nh = 1; if (Bygning()) Bygd::Storrelse(Penselslag(Pensel), Nb, Nh);
		const auto Paa = [this](double X, double Y) { return ((FVector2D(X, Y) * S.R - S.Kamera) * S.Zoom + S.Vindu * 0.5) / S.Flateskala(); }; const FVector2D H = Paa(Q.X, Q.Y), M = Paa(Q.X + Nb, Q.Y + Nh) - H; const uint32 C = Mal(Q, true) ? Gront : Rodt;
		P.Flate(H, M, Farge(C, 0.28f)); P.Flate(H, FVector2D(M.X, 1.5), Farge(C)); P.Flate(H + FVector2D(0, M.Y - 1.5), FVector2D(M.X, 1.5), Farge(C)); P.Flate(H, FVector2D(1.5, M.Y), Farge(C)); P.Flate(H + FVector2D(M.X - 1.5, 0), FVector2D(1.5, M.Y), Farge(C));
	}
	const int32 O = KnappUnder(S.Mus); P.Panel(FVector2D(X0 - 1.5, Y0 - 1.5), FVector2D(BREDDE + 3, Hoyde + 3), Farge(0x7d4cc0), 2.0); P.Panel(FVector2D(X0, Y0), FVector2D(BREDDE, Hoyde), Farge(Morkt, 0.97f), 0.0);
	P.Tekst(TEXT("Dev tools"), FVector2D(X0 + KANTEN, Y0 + 7), Farge(Gull)); P.Tekst(TEXT("F1"), FVector2D(X0 + BREDDE - 26, Y0 + 7), Svak, 1.0, 1.0);
	for (const FTittel& T : Titler) P.Tekst(T.Tekst, FVector2D(X0 + KANTEN, T.Y), Svak);
	for (const FKnapp& K : Knapper)
	{
		const bool bO = K.Valg == O, bFane = K.Valg < -1, bPaa = bFane ? static_cast<int32>(Fane) == -K.Valg - 2 : K.Valg >= 0 && Valg[K.Valg].Paa && Valg[K.Valg].Paa(); const FVector2D H = K.Sted - FVector2D(0, bO && !bNede ? 1 : 0);
		P.Panel(H, K.Storrelse, bPaa ? Farge(bFane ? Gull : 0x2f9a60) : bO ? Farge(0x3a4f86) : Farge(Panelfarge), 1.0); P.Tekst(K.Valg == -1 ? FString(TEXT("x")) : bFane ? FString(Fanenavn[-K.Valg - 2]) : Valg[K.Valg].Tekst, H + FVector2D(K.Storrelse.X * 0.5, 5), bFane && bPaa ? Farge(Morkt) : Farge(Krem), 1.0, 0.5);
	}
	P.Flate(FVector2D(X0 + KANTEN, Bunnlinje - 1), FVector2D(BREDDE - 2 * KANTEN, 1), Farge(0x3a4a78)); double Y = Bunnlinje + 4.0;
	for (const FString& L : Linjer) { P.Tekst(L, FVector2D(X0 + KANTEN, Y), Farge(Krem)); Y += 12.0; }
	const FString T = Fram > 0 ? FString::Printf(TEXT("Playing %s: %d%%"), *Framnavn, 100 - static_cast<int32>(100LL * Fram / FMath::Max(1, Framalt))) : Sagttid < 6.0 ? Sagt : FString(); P.Tekst(T, FVector2D(X0 + KANTEN, Y), bSagtFeil ? Farge(0xff8a7c) : Farge(0x8ff0b4));
	P.Tekst(FString::Printf(TEXT("%d people, step %d, %d frames a second"), static_cast<int32>(S.Bygd.folk.size()), S.Bygd.tikk, FMath::RoundToInt32(1.0 / Bildetid)), FVector2D(X0 + KANTEN, Y + 13), Svak);
}

FString FUtvikler::Hvorfor(const Folk& F) const
{
	if (F.plan.gjor == Gjor::Spis) return FString::Printf(TEXT("Food %d%%"), F.sult * 100 / tall::METT);
	if (F.plan.gjor == Gjor::Sov) return F.kulde ? FString::Printf(TEXT("Night, %d cold before"), F.kulde) : FString(TEXT("Night"));
	if (const FString G = Ord(Bygd::Tekst(F.grunn)); !G.IsEmpty() && F.plan.gjor != Gjor::Ingenting) return G;
	return F.jobb == Jobb::Ingen ? FString(F.barn ? TEXT("Child") : TEXT("Has no job")) : TEXT("Job: ") + Ord(Bygd::Tekst(F.jobb));
}

void FUtvikler::TegnRekker()
{
	const double K = S.Zoom / S.Flateskala(); const FIntPoint A = S.Rute(S.TilVerden(FVector2D::ZeroVector)), C = S.Rute(S.TilVerden(S.Vindu)); const int32 B = C.X - A.X + 1; if (B < 1) return;
	const std::vector<uint8_t> R = Juks::Rekker(S.Bygd, S.Valgt ? S.Valgt : -1, A.X, A.Y, C.X, C.Y); const FVector2D H = ((FVector2D(A.X, A.Y) * S.R - S.Kamera) * S.Zoom + S.Vindu * 0.5) / S.Flateskala();
	// like ruter etter hverandre tegnes som én stripe
	for (int32 Y = 0; Y <= C.Y - A.Y; ++Y) for (int32 X = 0, N; X < B; X = N) { const uint8 V = R[Y * B + X]; for (N = X + 1; N < B && R[Y * B + N] == V;) ++N; if (V) S.P->Flate(H + FVector2D(X, Y) * S.R * K, FVector2D(N - X, 1.0) * S.R * K, Farge(V == 1 ? 0x4da6ee : Rodt, V == 1 ? 0.3f : 0.45f)); }
}

void FUtvikler::TegnGjor()
{
	UPensel& P = *S.P; TArray<FBox2D> Opptatt; const double Bredden = S.Flatebredde();
	for (const Folk& F : S.Bygd.folk)
	{
		const auto* V = S.Vis.Find(F.id); const FString Hva = Ord(S.Bygd.Gjoremaal(F).c_str()), T = Ord(F.navn.c_str()) + TEXT(": ") + (Hva.IsEmpty() ? FString(TEXT("Between tasks")) : Hva), G = Hvorfor(F); const double B = FMath::Max(P.Bredde(T), P.Bredde(G)) + 8.0;
		const FVector2D M = (((V ? V->Sted : FVector2D(F.x + 0.5, F.y + 1.0) * S.R) - S.Kamera) * S.Zoom + S.Vindu * 0.5) / S.Flateskala(); if (M.X < 0.0 || M.Y < 62.0 /* under linjene øverst */ || M.X > Bredden || M.Y > 560.0) continue;
		FVector2D H(FMath::RoundToDouble(M.X - B * 0.5), FMath::RoundToDouble(M.Y + 3.0)); FBox2D Q; // under føttene, og lenger ned når det står noe der fra før
		for (int32 I = 0; I < 40; ++I) { Q = FBox2D(H, H + FVector2D(B, 24)); const FBox2D* I1 = Opptatt.FindByPredicate([&](const FBox2D& O) { return O.Min.X < Q.Max.X && Q.Min.X < O.Max.X && O.Min.Y < Q.Max.Y && Q.Min.Y < O.Max.Y; }); if (!I1) break; H.Y = I1->Max.Y + 1.0; }
		Opptatt.Add(Q); P.Flate(H, FVector2D(B, 24), Farge(Morkt, 0.85f)); P.Tekst(T, H + FVector2D(4, 2), Farge(F.id == S.Valgt ? Gull : Krem)); P.Tekst(G, H + FVector2D(4, 13), Farge(0x8f9cc4));
	}
}

void FUtvikler::Bygde(Slag Hva) { Data.Valgte(S.Bygd, TEXT("build"), FString(), Hva == Slag::Hus ? TEXT("House") : Hva == Slag::Lager ? TEXT("Storage") : TEXT("Field")); }
bool FUtvikler::Hel() const { for (int32 V = 0; V < VARER; ++V) if (Juks::Avvik(S.Bygd, static_cast<Vare>(V))) return false; const std::string L = S.Bygd.Lagre(); Bygd N; return N.Last(L) && N.Lagre() == L; }

void FUtvikler::Meldfeil()
{
	const FString M = FPaths::GetPath(Data.Mappe) / TEXT("BugReports") / FDateTime::Now().ToString(TEXT("%Y-%m-%d_%H%M%S")); const FMaaler::FSum T = FMaaler::Regn(Maaler.Bilder); IFileManager& F = IFileManager::Get(); Data.Naa(S.Bygd);
	FString I = FString::Printf(TEXT("Version: %s\nTown: %s\nDay %d, step %d, map %d x %d, %d people\nSpeed: %d\nMenu open: %d\nWindow: %.0f x %.0f, zoom %.2f, camera %.0f, %.0f\n"), *FTestdata::Versjon(), bProve ? TEXT("test town, changed with the dev tools") : TEXT("normal town"), S.Bygd.Dag(), S.Bygd.tikk, S.Bygd.B, S.Bygd.H, static_cast<int32>(S.Bygd.folk.size()), S.Fart, S.bMeny ? 1 : 0, S.Vindu.X, S.Vindu.Y, S.Zoom, S.Kamera.X, S.Kamera.Y);
	I += FString::Printf(TEXT("Goods add up, and the town saves and loads: %s\nFrame: %.1f ms average, %.1f ms slowest 1%%, %.1f ms slowest\nMemory: %.0f MB\n"), Hel() ? TEXT("yes") : TEXT("NO"), T.Snitt.Ms, T.Tregeste, T.Verst.Ms, FMaaler::Minne());
	for (const Folk& P : S.Bygd.folk) I += FString::Printf(TEXT("%s%s (%d) at %d, %d: %s, %s. %s\n"), P.id == S.Valgt ? TEXT("[selected] ") : TEXT(""), *Ord(P.navn.c_str()), P.id, P.x, P.y, *Ord(Bygd::Tekst(P.jobb)), *Ord(S.Bygd.Gjoremaal(P).c_str()), *Ord(Bygd::Tekst(P.grunn)));
	const bool bOk = FFileHelper::SaveStringToFile(Ord(S.Bygd.Lagre().c_str()), *(M / TEXT("town.txt"))) && FFileHelper::SaveStringToFile(I, *(M / TEXT("info.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	for (const FString& Fil : {Data.Maalfil, Data.Hendelsesfil, Data.Dagfil}) if (F.FileExists(*Fil)) F.Copy(*(M / FPaths::GetCleanFilename(Fil)), *Fil);
	if (bOk) { FScreenshotRequest::RequestScreenshot(M / TEXT("screen.png"), true, false); Feilmappe = M; Data.Skriv(S.Bygd, TEXT("bug_report"), FString(), FPaths::GetCleanFilename(M)); }
	Si(bOk ? TEXT("Saved in BugReports") : TEXT("Could not save the report"), !bOk); S.Lyd->Spill(bOk ? ELyd::Kort : ELyd::Feil);
}

// Tallene regnes ut to ganger i sekundet, så de kan leses. Søylene er de siste bildene, og streken er 60 bilder i sekundet
void FUtvikler::TegnTall()
{
	UPensel& P = *S.P; if (const double Naa = FPlatformTime::Seconds(); Naa - Talltid > 0.5)
	{
		Talltid = Naa; Tall.Reset(); const FMaaler::FSum M = FMaaler::Regn(Maaler.Bilder); const auto Ny = [this](const TCHAR* N, const FString& V) { Tall.Emplace(N, V); }; const auto Ms = [](double V) { return FString::Printf(TEXT("%.1f ms"), V); };
		const auto Del = [&](const TCHAR* N, EDel D) { const int32 I = static_cast<int32>(D); Ny(N, FString::Printf(TEXT("%.2f / %.1f ms"), M.Snitt.Del[I], M.Verst.Del[I])); };
		Ny(TEXT("Frames a second"), FString::Printf(TEXT("%.0f"), M.Snitt.Ms > 0.0f ? 1000.0 / M.Snitt.Ms : 0.0)); Ny(TEXT("Frame, average"), Ms(M.Snitt.Ms)); Ny(TEXT("Slowest 1%"), Ms(M.Tregeste)); Ny(TEXT("Slowest"), Ms(M.Verst.Ms));
		Ny(TEXT(""), TEXT("average / slowest")); Del(TEXT("Rules"), EDel::Regler); Del(TEXT("Map changes"), EDel::Endringer); Del(TEXT("Draw world"), EDel::Verden); Del(TEXT("Draw buttons"), EDel::Flate); Del(TEXT("Dev tools"), EDel::Verktoy);
		Ny(TEXT("Game thread"), Ms(M.Snitt.Spilltraad)); Ny(TEXT("Draw thread"), Ms(M.Snitt.Tegnetraad)); Ny(TEXT("Graphics card"), Ms(M.Snitt.Kort)); Ny(TEXT("Memory"), FString::Printf(TEXT("%.0f MB"), FMaaler::Minne()));
		Ny(TEXT("People"), FString::Printf(TEXT("%d"), static_cast<int32>(S.Bygd.folk.size()))); Ny(TEXT("Map"), FString::Printf(TEXT("%d x %d"), S.Bygd.B, S.Bygd.H)); Ny(TEXT("Things on the map"), FString::Printf(TEXT("%d"), static_cast<int32>(S.Bygd.ting.size())));
	}
	constexpr double B = 158.0, GRAF = 30.0; constexpr int32 SOYLER = 142; const double H = Tall.Num() * 11.0 + GRAF + 14.0, X = S.Flatebredde() - S.MARG - B, Y = 540.0 - S.MARG - S.KH - 10.0 - H;
	P.Panel(FVector2D(X, Y), FVector2D(B, H), Farge(Morkt, 0.9f), 0.0); double L = Y + 5.0;
	for (const TPair<FString, FString>& T : Tall) { P.Tekst(T.Key, FVector2D(X + 8, L), Farge(0x8f9cc4)); P.Tekst(T.Value, FVector2D(X + B - 8, L), Farge(T.Key.IsEmpty() ? 0x8f9cc4 : Krem), 1.0, 1.0); L += 11.0; }
	const double Bunn = Y + H - 5.0; const int32 N = Maaler.Bilder.Num(); for (int32 I = 0; I < FMath::Min(N, SOYLER); ++I) { const double Ms = Maaler.Bilder[(Maaler.Plass - 1 - I + 2 * FMaaler::HUSK) % FMaaler::HUSK].Ms, S1 = FMath::Clamp(Ms / 33.3, 0.03, 1.0) * GRAF; P.Flate(FVector2D(X + B - 9 - I, Bunn - S1), FVector2D(1, S1), Farge(Ms > 33.4 ? Rodt : Ms > 17.0 ? Gull : Gront)); }
	P.Flate(FVector2D(X + 8, Bunn - GRAF * 0.5), FVector2D(SOYLER, 0.5), Farge(Krem, 0.4f));
}

// ------------------------------------------------ selvtest: trykker på hver knapp med musen
void FUtvikler::LagTest()
{
	using FI = FInputKeyEventArgs; const auto Klikk = [this](FVector2D M) { S.Mus = M; S.InputKey(FI::CreateSimulated(EKeys::LeftMouseButton, IE_Pressed, 1.0f)); S.InputKey(FI::CreateSimulated(EKeys::LeftMouseButton, IE_Released, 0.0f)); };
	const auto Les = [this](const TCHAR* N) { FString T; if (!FCString::Strcmp(N, TEXT("skogen.txt"))) return Ord(S.Lagring->Lesauto().c_str()); // den vanlige bygda, slik den ligger på disken
		FFileHelper::LoadFileToString(T, *(S.Bildemappe / N)); return T; };
	const auto Finn = [this](const TCHAR* G, const TCHAR* T) { for (int32 I = 0; I < Valg.Num(); ++I) if (Valg[I].Gruppe == G && Valg[I].Tekst == T) return I; return -99; };
	// klikker midt på en knapp. Panelet må ha den på skjermen, og den må være inne i vinduet
	const auto Paa = [=, this](int32 Nr) { if (Nr >= 0) Fane = Valg[Nr].Fane; Legg(); for (const FKnapp& K : Knapper) if (K.Valg == Nr) { const FVector2D M = K.Sted + K.Storrelse * 0.5; if (!Over(M * S.Flateskala()) || M.Y > 528.0 || K.Sted.X + K.Storrelse.X > X0 + BREDDE) return false; Klikk(M * S.Flateskala()); return true; } return false; };
	const auto Gjor = [=, this](const TCHAR* G, const TCHAR* T) { const bool bOk = Paa(Finn(G, T)); S.Sjekk(*FString::Printf(TEXT("%s: %s finnes og kan trykkes"), G, T), bOk); };
	const auto Steg1 = [this](TFunction<void()> F) { S.Steg.Add([F] { F(); return true; }); }; const auto Ta = [this](const TCHAR* N) { S.Steg.Add([this] { return S.Stegtid > 0.35; }); S.Steg.Add([this, N] { S.Bilde(N); return true; }); };
	const auto Til = [this](FIntPoint Q) { return (FVector2D(Q.X + 0.5, Q.Y + 0.5) * S.R - S.Kamera) * S.Zoom + S.Vindu * 0.5; };
	TSharedRef<FString> Vanlig = MakeShared<FString>();

	Steg1([=, this] { S.Start = 0.0; S.Fart = 0; S.Zoom = S.Zoommal = S.UTSIKT; S.Lagring->Selv(S.Bygd); *Vanlig = Les(TEXT("skogen.txt")); S.InputKey(FI::CreateSimulated(EKeys::F1, IE_Pressed, 1.0f)); S.Sjekk(TEXT("F1 åpner verktøyet"), bAapen); });
	Ta(TEXT("60_folk"));
	Steg1([=, this] { for (int32 I = 0; I < static_cast<int32>(EFane::Antall); ++I) S.Sjekk(*FString::Printf(TEXT("fanen %s åpnes"), Fanenavn[I]), Paa(-2 - I) && static_cast<int32>(Fane) == I); S.Sjekk(TEXT("å se seg rundt lager ingen prøvebygd"), !bProve && Ord(S.Bygd.Lagre().c_str()) == *Vanlig); });
	Steg1([=, this] { const size_t For = S.Bygd.folk.size(); Gjor(TEXT("Add"), TEXT("Woman")); S.Sjekk(TEXT("en ny person kom, i en prøvebygd"), S.Bygd.folk.size() == For + 1 && bProve); });
	Ta(TEXT("61_ny_person"));
	Steg1([=, this] { S.Valgt = S.Bygd.folk[1].id; S.Panelsted = FVector2D(560, 330); Fane = EFane::Behov; }); Ta(TEXT("62_behov"));
	Steg1([=, this] { Folk& F = S.Bygd.folk[1]; const int32 Id = F.id; Gjor(TEXT("Food"), TEXT("Hungry")); S.Sjekk(TEXT("bare den valgte ble sulten"), S.Valgt == Id && F.sult < tall::SULT_SPISER && S.Bygd.folk[0].sult >= tall::SULT_SPISER); S.Valgt = 0; Gjor(TEXT("Food"), TEXT("Full")); S.Sjekk(TEXT("alle ble mette"), F.sult == tall::METT); });
	Steg1([=, this] { S.InputKey(FI::CreateSimulated(EKeys::F3, IE_Pressed, 1.0f)); S.Sjekk(TEXT("F3 viser tallene"), bTall); S.Fart = 4; }); S.Steg.Add([this] { return S.Stegtid > 1.5; }); Ta(TEXT("69_tall"));
	Steg1([=, this] { const FMaaler::FSum M = FMaaler::Regn(Maaler.Bilder); bool bAlle = M.Antall > 20 && M.Snitt.Ms > 0.0f && M.Tregeste >= M.Snitt.Ms && M.Verst.Ms >= M.Tregeste - 0.01 && FMaaler::Minne() > 50.0; for (const float D : M.Snitt.Del) bAlle &= D > 0.0f && D < M.Snitt.Ms; bool bSmal = Tall.Num() == 17; for (const auto& T : Tall) bSmal &= S.P->Bredde(T.Key) + S.P->Bredde(T.Value) < 138.0; S.Sjekk(TEXT("hver del av bildet er målt"), bAlle); S.Sjekk(TEXT("tallene får plass"), bSmal); S.InputKey(FI::CreateSimulated(EKeys::F3, IE_Pressed, 1.0f)); S.Sjekk(TEXT("F3 skjuler tallene"), !bTall); S.Fart = 0; });
	Steg1([=, this] { S.Bygd.Tikk(); Gjor(TEXT("Wood"), TEXT("Fill")); S.Sjekk(TEXT("lageret er fullt av ved"), S.Bygd.Antall(VED) == Bygd::Rom()); }); Ta(TEXT("63_varer"));
	Steg1([=, this] { Gjor(TEXT("Skip to season"), TEXT("Winter")); S.Sjekk(TEXT("det ble vinter"), S.Bygd.Tid() == Aarstid::Vinter); S.Sno = 1.0; }); Ta(TEXT("64_tid"));
	// penselen: et hus på nærmeste ledige sted, og så vekk igjen
	Steg1([=, this] { S.Kamera = S.Kameramal = S.Hjem(); const FIntPoint C = S.Rute(S.Hjem()) - FIntPoint(21, 17); Gjor(TEXT("No cost"), TEXT("House")); FIntPoint Best(-1, -1); for (int32 Y = C.Y + 8; Y < C.Y + 26; ++Y) for (int32 X = C.X + 18; X < C.X + 34; ++X) if (Best.X < 0 && S.Bygd.KanBygge(Slag::Hus, X, Y)) Best = FIntPoint(X, Y); Sistmalt = Best; S.Sjekk(TEXT("det er plass til et hus"), Best.X >= 0); S.Mus = Til(Best + FIntPoint(2, 1)); }); Ta(TEXT("65_pensel"));
	Steg1([=, this] { const FIntPoint Q = Sistmalt; Klikk(Til(Q + FIntPoint(2, 1)) - FVector2D(S.R * S.Zoom * 0.5, 0.0) + FVector2D(1, 1)); const Ting* T = S.Bygd.Paa(Q.X + 1, Q.Y + 1); S.Sjekk(TEXT("huset ble satt der musen pekte"), T && T->slag == Slag::Hus); Gjor(TEXT("Clear"), TEXT("Erase")); Klikk(Til(Q + FIntPoint(1, 1))); S.Sjekk(TEXT("huset ble fjernet"), !S.Bygd.Paa(Q.X + 1, Q.Y + 1)); S.InputKey(FI::CreateSimulated(EKeys::RightMouseButton, IE_Pressed, 1.0f)); S.Sjekk(TEXT("høyreklikk legger bort penselen"), Pensel == EPensel::Ingen); });
	Steg1([=, this] { Gjor(TEXT("Ready-made"), TEXT("Big town")); S.Fart = 0; S.Sjekk(TEXT("den store bygda har mange folk"), S.Bygd.folk.size() >= 24); }); S.Steg.Add([this] { S.Zoommal = 1.35; return S.Stegtid > 1.2; }); Ta(TEXT("66_stor_bygd"));
	Steg1([=, this] { Gjor(TEXT("Play fast"), TEXT("1 day")); }); S.Steg.Add([this] { if (Fram > 0 && S.Stegtid < 60.0) return false; S.Sjekk(TEXT("et døgn ble spilt fort"), Fram == 0); UE_LOG(LogTemp, Display, TEXT("SELVTEST TALL %s"), *Sagt); return true; });
	// den tenkte spilleren skal komme i gang av seg selv i en ny skog
	Steg1([=, this] { Fro = 4; S.Valgt = 0; Gjor(TEXT("New forest"), TEXT("Same again")); Gjor(TEXT("Let the computer play"), TEXT("Every 10 s")); S.Fart = 0; Spill(2 * DOGN, TEXT("2 days")); });
	S.Steg.Add([=, this] { if (Fram > 0 && S.Stegtid < 60.0) return false; int32 N = 0; for (const Folk& F : S.Bygd.folk) N += F.jobb != Jobb::Ingen; S.Sjekk(TEXT("den tenkte spilleren har kommet i gang"), Fram == 0 && Spiller.mal >= 2 && N >= 2 && !S.Bygd.Alle(Slag::Aaker).empty() && Hel()); Gjor(TEXT("Show on the map"), TEXT("Where people can walk")); Gjor(TEXT("Show on the map"), TEXT("What people do")); S.Kamera = S.Kameramal = S.Hjem(); return true; }); Ta(TEXT("71_spiller"));
	Steg1([=, this] { Gjor(TEXT("Let the computer play"), TEXT("Every 10 s")); Gjor(TEXT("Show on the map"), TEXT("Where people can walk")); Gjor(TEXT("Show on the map"), TEXT("What people do")); S.Sjekk(TEXT("spilleren og kartet er slått av igjen"), !Spillerhver && !bRekker && !bGjor); Gjor(TEXT("Ready-made"), TEXT("Big town")); S.Fart = 0; });
	// så alle knappene, først uten og så med en valgt person. Bygda skal kunne lagres og lastes etter hver
	for (int32 Runde = 0; Runde < 2; ++Runde) for (int32 I = 0; I < Valg.Num(); ++I)
	{
		S.Steg.Add([=, this] { if (Valg[I].Tekst == TEXT("Back to my town")) return true; if (Runde) S.Valgt = S.Bygd.folk[S.Bygd.folk.size() / 2].id; else S.Valgt = 0; S.Panelsted = FVector2D(560, 330); const bool bOk = Paa(I); S.Sjekk(*FString::Printf(TEXT("%s: %s, %s"), *Valg[I].Gruppe, *Valg[I].Tekst, Runde ? TEXT("en valgt") : TEXT("alle")), bOk && Hel() && bProve && S.Bygd.folk.size() > 0 && Les(TEXT("skogen.txt")) == *Vanlig); return true; });
		S.Steg.Add([this] { Fram = FMath::Min(Fram, 200); return Fram == 0; });
	}
	Steg1([=, this] { for (int32 V = 0; V < 2; ++V) for (int32 I = 0; I < static_cast<int32>(EFane::Antall); ++I) { S.Valgt = V ? 0 : S.Bygd.folk[0].id; Fane = static_cast<EFane>(I); Legg(); bool bSmal = true; for (const FString& L : Linjer) bSmal &= S.P->Bredde(L) <= BREDDE - 2 * KANTEN; for (const FTittel& T : Titler) bSmal &= S.P->Bredde(T.Tekst) <= BREDDE - 2 * KANTEN; S.Sjekk(*FString::Printf(TEXT("fanen %s får plass: %.0f"), Fanenavn[I], Y0 + Hoyde), bSmal && Y0 + Hoyde < 540.0 - S.MARG - S.KH - 3.0); } S.Sjekk(TEXT("Check this town finner ingen feil"), Hel()); ++S.Bygd.laget[VED]; S.Sjekk(TEXT("Check this town finner et galt regnskap"), !Hel()); --S.Bygd.laget[VED]; Meldfeil(); S.Valgt = S.Bygd.folk[0].id; Fane = EFane::Prove; }); Ta(TEXT("70_prove")); Steg1([=, this] { S.Sjekk(TEXT("feilrapporten har bygda, tallene og et bilde"), FPaths::FileExists(Feilmappe / TEXT("town.txt")) && FPaths::FileExists(Feilmappe / TEXT("info.txt")) && FPaths::FileExists(Feilmappe / TEXT("screen.png")) && FPaths::FileExists(Feilmappe / FPaths::GetCleanFilename(Data.Maalfil))); S.Valgt = 0; Fane = EFane::Bygd; }); Ta(TEXT("67_bygd"));
	Steg1([=, this] { Gjor(TEXT("Leave the test"), TEXT("Back to my town")); S.Sjekk(TEXT("den vanlige bygda er tilbake, helt lik"), !bProve && Ord(S.Bygd.Lagre().c_str()) == *Vanlig && Les(TEXT("skogen.txt")) == *Vanlig); S.Sjekk(TEXT("prøvebygda er tatt vare på"), !Les(TEXT("test_skogen.txt")).IsEmpty()); S.Fart = 0; }); Ta(TEXT("68_tilbake"));
	// testdataene: samme antall kolonner i hver rad, begge slags bygder merket, og tiden folk bruker går opp i hundre
	S.Steg.Add([this] { return S.Stegtid > 1.5; });
	Steg1([=, this] { Data.Slutt(S.Bygd); TArray<FString> M, H, K, D; FFileHelper::LoadFileToStringArray(M, *Data.Maalfil); FFileHelper::LoadFileToStringArray(H, *Data.Hendelsesfil); if (M.Num()) M[0].ParseIntoArray(K, TEXT(","), false); bool bLike = K.Num() > 30, bEgen = false, bDev = false, bHundre = true; int32 Spilt = 0;
		for (int32 I = 1; I < M.Num(); ++I) { M[I].ParseIntoArray(D, TEXT(","), false); if (D.Num() != K.Num()) { bLike = false; continue; } bEgen |= D[1] == TEXT("selftest"); bDev |= D[1] == TEXT("dev"); double Sum = 0.0; for (int32 N = 0; N < K.Num(); ++N) if (K[N].StartsWith(TEXT("time_"))) Sum += FCString::Atod(*D[N]); if (Sum > 0.0) { ++Spilt; bHundre &= FMath::Abs(Sum - 100.0) < 1.0; } }
		TArray<FString> G; FFileHelper::LoadFileToStringArray(G, *Data.Dagfil); int32 Kol = 0; bool bDager = G.Num() > 1; for (const FString& L : G) { int32 N = 1; bool bInni = false; for (const TCHAR C : L) { bInni ^= C == '"'; N += C == ',' && !bInni; } if (!Kol) Kol = N; bDager &= N == Kol; } S.Sjekk(*FString::Printf(TEXT("testdata: %d døgn, %d kolonner"), G.Num() - 1, Kol), bDager);
		bool bKnapp = false; for (const FString& L : H) bKnapp |= L.Contains(TEXT(",dev,")) && L.Contains(TEXT("Ready-made: Big town")); S.Sjekk(*FString::Printf(TEXT("testdata: %d rader, %d kolonner, %d hendelser"), M.Num(), K.Num(), H.Num()), bLike && bEgen && bDev && bKnapp); S.Sjekk(TEXT("testdata: tiden går opp"), bHundre && Spilt > 5); });
	Steg1([=, this] { S.InputKey(FI::CreateSimulated(EKeys::F1, IE_Pressed, 1.0f)); S.Sjekk(TEXT("F1 lukker verktøyet"), !bAapen && !Over(FVector2D(100, 200))); });
}
