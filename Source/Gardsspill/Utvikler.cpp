#include "Utvikler.h"
#include "Lagring.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Kjerne/Juks.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Tegnehjelp.h"
#include "UnrealClient.h"
#include <algorithm>

using namespace gard;
using namespace tegning;

namespace
{
constexpr double X0 = 12.0, Y0 = 72.0, BREDDE = 290.0, KANTEN = 8.0, RAD = 18.0; // panelet, i samme mål som resten av flaten
const TCHAR* Fanenavn[] = {TEXT("People"), TEXT("Needs"), TEXT("Mind"), TEXT("Life"), TEXT("Goods"), TEXT("Time"), TEXT("Build"), TEXT("World"), TEXT("Town"), TEXT("Test"), TEXT("Events"), TEXT("Story"), TEXT("Saved")};
const TCHAR* Saksnavn[] = {TEXT("war"), TEXT("peace"), TEXT("an alliance"), TEXT("refugees")}; static_assert(UE_ARRAY_COUNT(Saksnavn) == static_cast<int32>(gard::innflytelse::Sak::Antall));
// Navn på varene. En ny vare virker med en gang, men heter «Goods 5» til den får navn her
FString Varenavn(int32 V) { static const TCHAR* N[] = {TEXT("Wood"), TEXT("Stone"), TEXT("Fish"), TEXT("Vegetables"), TEXT("Berries"), TEXT("Iron"), TEXT("Coal"), TEXT("Crystals")}; return V < static_cast<int32>(UE_ARRAY_COUNT(N)) ? FString(N[V]) : FString::Printf(TEXT("Goods %d"), V + 1); }
FString Ord(const char* T) { return UTF8_TO_TCHAR(T); }
FString Datamappe(const ASkog& S) { FString M; return (FParse::Param(FCommandLine::Get(), TEXT("Selvtest")) && FParse::Value(FCommandLine::Get(), TEXT("Bildemappe="), M) ? M : FPaths::ProjectSavedDir()) / TEXT("Testdata"); }
}

FUtvikler::FUtvikler(ASkog& InSkog) : S(InSkog), Data(Datamappe(InSkog))
{
	Data.bPaa = !FParse::Param(FCommandLine::Get(), TEXT("NoTestData"));
	LagValg(); Fro = FMath::RandRange(1, 9999); Utgave = FTestdata::Versjon(); FString Kjor;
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
	for (int32 I = static_cast<int32>(behov::Slag::Sovn); I < behov::SLAG; ++I) Legg1(Be, TEXT("Other needs"), Ord(behov::Navn(static_cast<behov::Slag>(I))), [this, I] { Behovvalg = static_cast<behov::Slag>(I); }, [this, I] { return Behovvalg == static_cast<behov::Slag>(I); }, false);
	for (const int32 N : {100, 50, 25, 5, 0}) Legg1(Be, TEXT("Set it to"), FString::Printf(TEXT("%d%%"), N), [this, N] { for (const int32 Id : Hvem()) Juks::Behovet(S.Bygd, Id, Behovvalg, N); Si(FString::Printf(TEXT("%s: %s %d%%"), *HvemTekst(), *Ord(behov::Navn(Behovvalg)), N)); });
	const auto Helse1 = [=, this](const TCHAR* T, int32 N) { Legg1(Be, TEXT("Health and age"), T, Alle([this, N](int32 Id) { Juks::Helse(S.Bygd, Id, N); }, T)); }; Helse1(TEXT("Healthy"), 100); Helse1(TEXT("Weak"), person::SVAK - 5); Helse1(TEXT("Very ill"), person::KRITISK - 5);
	const auto Saar1 = [=, this](const TCHAR* T, int32 N) { Legg1(EFane::Liv, TEXT("Wounds"), T, Alle([this, N](int32 Id) { Juks::Saar(S.Bygd, Id, N); }, T)); }; Saar1(TEXT("No wound"), 0); Saar1(TEXT("Light wound"), 20); Saar1(TEXT("Deep wound"), 45); Saar1(TEXT("Badly wounded"), 80);
	Legg1(Be, TEXT("Health and age"), TEXT("Nearly next age"), En([this](int32 Id) { const int32 N = Juks::Nesten(S.Bygd, Id); Si(N < 0 ? FString(TEXT("Already as old as it gets")) : FString::Printf(TEXT("%s is %d days old"), *S.Navn(Id), N), N < 0); }));
	Bryter(Be, TEXT("All the time"), TEXT("Never hungry"), bAldriSulten); Bryter(Be, TEXT("All the time"), TEXT("Never cold"), bAldriKald);

	const EFane Si1 = EFane::Sinn; using KJ = Juks::Kjensle;
	const auto Humor1 = [=, this](const TCHAR* T, int32 N) { Legg1(Si1, TEXT("Mood"), T, [this, N] { int32 Sum = 0; const TArray<int32> H = Hvem(); for (const int32 Id : H) Sum += Juks::Humor(S.Bygd, Id, N); Si(FString::Printf(TEXT("%s: mood is %d now"), *HvemTekst(), Sum / FMath::Max(1, H.Num()))); }); };
	Humor1(TEXT("As good as it gets"), 100); Humor1(TEXT("Normal"), 50); Humor1(TEXT("Low"), 25); Humor1(TEXT("Terrible"), 5);
	const auto Foler1 = [=, this](const TCHAR* T, KJ Hva) { Legg1(Si1, TEXT("Feelings, both ways"), T, En([this, T, Hva](int32 Id) { const int32 N = Juks::Foler(S.Bygd, Id, Mot(), Hva); Si(N ? S.Navn(Id) + TEXT(" and ") + (Mot() < 0 ? FString(TEXT("everyone")) : S.Navn(Mot())) + TEXT(": ") + FString(T).ToLower() : FString(TEXT("Parents and children always care")), !N); })); };
	const auto Plukk = [this] { if (S.Bygd.Finn(Andre) || !S.Valgt) { const bool bVar = S.Bygd.Finn(Andre) != nullptr; Andre = 0; Si(bVar ? TEXT("Feelings are about everyone") : TEXT("Click a person first"), !bVar); return; } Andre = S.Valgt; Si(S.Navn(Andre) + TEXT(" is picked. Now click another person")); };
	Legg1(Si1, TEXT("Feelings, both ways"), TEXT("Pick the other person"), Plukk, [this] { return S.Bygd.Finn(Andre) != nullptr; }, false);
	Foler1(TEXT("Strangers"), KJ::Fremmed); Foler1(TEXT("Friends"), KJ::Venn); Foler1(TEXT("Close friends"), KJ::NaerVenn); Foler1(TEXT("Rivals"), KJ::Uvenn); Foler1(TEXT("Enemies"), KJ::Fiende); Foler1(TEXT("Dangerous hatred"), KJ::Dodsfiende);
	Legg1(Si1, TEXT("Knows the others"), TEXT("Not at all"), En([this](int32 Id) { Juks::Kjenn(S.Bygd, Id, 0); Si(S.Navn(Id) + TEXT(" knows nobody")); }));
	Legg1(Si1, TEXT("Knows the others"), TEXT("Almost a couple"), En([this](int32 Id) { const Folk* F = S.Bygd.Finn(Id); if (F->barn || F->partner >= 0) { Si(TEXT("Pick a single adult"), true); return; } Juks::Kjenn(S.Bygd, Id, familie::PAR_KJENT - 1); Si(S.Navn(Id) + TEXT(" is close to everyone")); }));

	const EFane Li = EFane::Liv; using D1 = person::Dodsfall;
	const auto Do1 = [=, this](const TCHAR* T, D1 Av) { Legg1(Li, TEXT("Dies now"), T, En([this, Av](int32 Id) { const FString N = S.Navn(Id); const bool bOk = Juks::Do(S.Bygd, Id, Av); if (bOk) S.Valgt = 0; Si(bOk ? N + TEXT(" died") : FString(TEXT("The last person has to stay")), !bOk); })); };
	Do1(TEXT("Of old age"), D1::Alder); Do1(TEXT("Of hunger"), D1::Sult); Do1(TEXT("Of cold"), D1::Kulde); Do1(TEXT("Of illness"), D1::Sykdom); Do1(TEXT("In an attack"), D1::Angrep); Do1(TEXT("Murdered"), D1::Drap);
	const auto Fare1 = [=, this](const TCHAR* G, const TCHAR* T, D1 Av, int32 Trinn) { Legg1(Li, G, T, [=, this] { int32 N = 0; for (const int32 Id : Hvem()) N += Juks::Fare(S.Bygd, Id, Av, Trinn); Si(N ? HvemTekst() + TEXT(": ") + FString(G).ToLower() + TEXT(", ") + FString(T).ToLower() : FString(TEXT("Children do not die of old age")), !N); }); };
	Fare1(TEXT("Hunger"), TEXT("Safe"), D1::Sult, 0); Fare1(TEXT("Hunger"), TEXT("First warning"), D1::Sult, livslop::VARSLET); Fare1(TEXT("Hunger"), TEXT("Last day"), D1::Sult, livslop::KRITISK);
	Fare1(TEXT("Cold"), TEXT("Safe"), D1::Kulde, 0); Fare1(TEXT("Cold"), TEXT("First warning"), D1::Kulde, livslop::VARSLET); Fare1(TEXT("Cold"), TEXT("Last day"), D1::Kulde, livslop::KRITISK);
	Fare1(TEXT("Old age"), TEXT("Safe"), D1::Alder, 0); Fare1(TEXT("Old age"), TEXT("Frail"), D1::Alder, livslop::VARSLET); Fare1(TEXT("Old age"), TEXT("Any day now"), D1::Alder, livslop::KRITISK);
	for (int32 I = 0; I < static_cast<int32>(rasjon::Porsjon::Antall); ++I) { const rasjon::Porsjon V = static_cast<rasjon::Porsjon>(I); Legg1(Li, TEXT("Meals for everyone"), Ord(rasjon::Navn(V)), [this, V] { Juks::Porsjon(S.Bygd, V); Si(Ord(rasjon::Navn(V))); }, [this, V] { return S.Bygd.porsjon.valg == V; }); }
	Legg1(Li, TEXT("Graves"), TEXT("Go to the newest"), [this] { if (S.Bygd.graver.empty()) { Si(TEXT("Nobody has died here"), true); return; } const auto& G = S.Bygd.graver.back(); GaaTil(FIntPoint(G.x, G.y)); Si(Ord(livslop::Tekst(G).c_str())); }, nullptr, false);
	for (const int32 N : {5, 40}) Legg1(Li, TEXT("Graves"), FString::Printf(TEXT("Add %d"), N), [this, N] { int32 K = 0; for (int32 I = 0; I < 5; ++I) K += Juks::Graver(S.Bygd, N / 5, static_cast<D1>(I)); Si(K ? FString::Printf(TEXT("%d new graves. Nobody here died"), K) : FString(TEXT("The town is full")), !K); });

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
	const auto Mat1 = [=, this](const TCHAR* T, int32 N) { Legg1(Va, TEXT("In storage, exactly"), T, [this, N] { const int32 K = Juks::Mat(S.Bygd, N); Si(FString::Printf(TEXT("%d food. The town eats %d a day"), K, S.Bygd.MatPerDag())); }); }; Mat1(TEXT("No food"), 0); Mat1(TEXT("Food for 1 day"), 1); Mat1(TEXT("5 days"), 5);
	const auto Ved1 = [=, this](const TCHAR* T, int32 N) { Legg1(Va, TEXT("In storage, exactly"), T, [this, N] { const int32 K = Juks::Ved(S.Bygd, N); Si(FString::Printf(TEXT("%d wood. A winter night takes %d"), K, S.Bygd.VedPerNatt())); }); }; Ved1(TEXT("No wood"), 0); Ved1(TEXT("Wood for 1 night"), 1); Ved1(TEXT("5 nights"), 5);

	const EFane Ti = EFane::Tid;
	for (const int32 F : {0, 1, 4}) Legg1(Ti, TEXT("Speed"), F ? FString::Printf(TEXT("%dx"), F) : FString(TEXT("Pause")), [this, F] { S.Fart = F; }, [this, F] { return S.Fart == F; }, false);
	for (const int32 F : {12, 24, 48, 100}) Legg1(Ti, TEXT("Speed"), FString::Printf(TEXT("%dx"), F), [this, F] { S.Fart = F; }, [this, F] { return S.Fart == F; });
	Legg1(Ti, TEXT("Speed"), TEXT("One step"), [this] { S.Fart = 0; S.Bygd.Tikk(); S.Tall.Folg(S.Bygd, S.Bygd.teller); Si(FString::Printf(TEXT("Step %d"), S.Bygd.tikk)); });
	const TCHAR* Tider[] = {TEXT("Morning"), TEXT("Noon"), TEXT("Evening"), TEXT("Night")}; const TCHAR* Aar[] = {TEXT("Spring"), TEXT("Summer"), TEXT("Autumn"), TEXT("Winter")};
	for (int32 I = 0; I < 4; ++I) Legg1(Ti, TEXT("Skip to next"), Tider[I], [this, I, T = Tider[I]] { Juks::Til(S.Bygd, static_cast<Juks::Klokke>(I)); Si(FString::Printf(TEXT("%s, day %d"), T, S.Bygd.Dag())); });
	for (int32 I = 0; I < 4; ++I) Legg1(Ti, TEXT("Skip to season"), Aar[I], [this, I, T = Aar[I]] { const bool bOk = Juks::Til(S.Bygd, static_cast<Aarstid>(I)); Si(bOk ? FString::Printf(TEXT("%s, day %d"), T, S.Bygd.Dag()) : FString(TEXT("It already is ")) + T, !bOk); });
	for (const int32 D : {1, 5}) Legg1(Ti, TEXT("Skip days"), D > 1 ? FString::Printf(TEXT("%d days"), D) : FString(TEXT("1 day")), [this, D] { Juks::Fram(S.Bygd, D); Si(FString::Printf(TEXT("Day %d"), S.Bygd.Dag())); });
	for (const int32 A : {1, 5, 20}) Legg1(Ti, TEXT("Skip years"), A > 1 ? FString::Printf(TEXT("%d years"), A) : FString(TEXT("1 year")), [this, A] { Juks::Fram(S.Bygd, A * 4 * AARSDAGER); Si(FString::Printf(TEXT("Year %d, day %d. Nobody got older"), S.Bygd.Aar(), S.Bygd.Dag())); });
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
	Penselvalg(By, TEXT("No cost"), TEXT("House"), EPensel::Hus); Penselvalg(By, TEXT("No cost"), TEXT("Storage"), EPensel::Lager); Penselvalg(By, TEXT("No cost"), TEXT("Gatherer's hut"), EPensel::Sanker); Penselvalg(By, TEXT("No cost"), TEXT("Forester's hut"), EPensel::Skogvokter); Penselvalg(By, TEXT("No cost"), TEXT("Mine"), EPensel::Gruve); Penselvalg(By, TEXT("No cost"), TEXT("Smithy"), EPensel::Smie); Penselvalg(By, TEXT("No cost"), TEXT("Watchtower"), EPensel::Taarn); Penselvalg(By, TEXT("No cost"), TEXT("Healer's hut"), EPensel::Lege); Penselvalg(By, TEXT("No cost"), TEXT("Torch"), EPensel::Fakkel); Penselvalg(By, TEXT("No cost"), TEXT("Field"), EPensel::Jorde);
	Penselvalg(By, TEXT("No cost"), TEXT("Tree"), EPensel::Tre); Penselvalg(By, TEXT("No cost"), TEXT("Rock"), EPensel::Berg); Penselvalg(By, TEXT("Clear"), TEXT("Erase"), EPensel::Rydd);
	Legg1(By, TEXT("Building sites"), TEXT("Finish all"), [this] { const int32 N = Juks::Ferdigstill(S.Bygd); Si(FString::Printf(TEXT("Finished %d"), N), !N); }); Bryter(By, TEXT("Building sites"), TEXT("Finish at once"), bFerdigMedEnGang);
	Legg1(By, TEXT("Fields"), TEXT("Ready to harvest"), [this] { const int32 N = Juks::Modne(S.Bygd); Si(N ? FString::Printf(TEXT("%d fields are ripe"), N) : FString(TEXT("There are no fields")), !N); });

	const EFane Ve = EFane::Verden;
	const auto Avdekk = [=, this](const TCHAR* T, int32 Langt) { Legg1(Ve, TEXT("Unknown land"), T, [=, this] { if (!S.Bygd.Vokser()) { Si(TEXT("Everything here is known"), true); return; } const FIntPoint M = Midten(); Juks::Avdekk(S.Bygd, M.X, M.Y, Langt); Si(TEXT("The land around here is known")); }); }; Avdekk(TEXT("Reveal here"), 40); Avdekk(TEXT("Reveal far"), 150);
	static const TCHAR* Biomene[] = {TEXT("Forest"), TEXT("Meadow"), TEXT("Mountains"), TEXT("Bog"), TEXT("Leafy wood"), TEXT("Coast"), TEXT("Tundra"), TEXT("Flower grove"), TEXT("Canyon"), TEXT("Ashlands"), TEXT("Giant forest"), TEXT("Desert"), TEXT("Rainforest"), TEXT("Hot springs"), TEXT("Salt flats")}; static_assert(UE_ARRAY_COUNT(Biomene) == ALLE_BIOMER);
	for (int32 I = 0; I < static_cast<int32>(steder::Slag::Drivgods); ++I) Legg1(Ve, TEXT("Find the nearest rare place"), Ord(steder::Navn(static_cast<steder::Slag>(I))), [this, I]
	{
		const FIntPoint M = S.Rute(S.Kamera); const int32 R = Juks::Finn(S.Bygd, static_cast<steder::Slag>(I), M.X, M.Y); if (R < 0) { Si(TEXT("There are no more of them"), true); return; }
		GaaTil(FIntPoint(R % S.Bygd.B, R / S.Bygd.B)); Si(TEXT("Found ") + Ord(steder::Funnet(static_cast<steder::Slag>(I))));
	});
	for (int32 I = 0; I < ALLE_BIOMER; ++I) Legg1(Ve, TEXT("Go to the nearest"), Biomene[I], [=, this, T = Biomene[I]]
	{
		if (!S.Bygd.Vokser()) { Si(TEXT("This land has an end. Make a new forest"), true); return; }
		const FIntPoint M = Midten(); const int32 R1 = Juks::Finn(S.Bygd, static_cast<Biom>(I), M.X, M.Y); if (R1 < 0) { Si(FString(T) + TEXT(": none within reach"), true); return; }
		const FIntPoint Q(R1 % S.Bygd.B, R1 / S.Bygd.B); GaaTil(Q); Si(FString::Printf(TEXT("%s, %d squares away. Click again for the next"), T, FMath::RoundToInt32((FVector2D(Q) - FVector2D(M)).Size())));
	});
	Legg1(Ve, TEXT("Move the camera to"), TEXT("The campfire"), [this] { GaaTil(S.Rute(S.Hjem())); Si(TEXT("At the campfire")); }, nullptr, false);
	Legg1(Ve, TEXT("Move the camera to"), TEXT("The selected person"), En([this](int32 Id) { const Folk* F = S.Bygd.Finn(Id); GaaTil(FIntPoint(F->x, F->y)); Si(S.Navn(Id)); }), nullptr, false);
	Legg1(Ve, TEXT("Bring to the middle of the screen"), TEXT("The selected person"), En([=, this](int32 Id) { const FIntPoint M = Midten(); const bool bOk = Juks::Flytt(S.Bygd, Id, M.X, M.Y); S.Vis.Remove(Id); Si(bOk ? S.Navn(Id) + TEXT(" is here now") : FString(TEXT("No free ground here")), !bOk); }));

	const EFane To = EFane::Bygd; using O = Juks::Oppsett;
	const auto Ferdig = [=, this](const TCHAR* T, O Hva) { Legg1(To, TEXT("Ready-made"), T, [this, T, Hva] { NyBygd([this, Hva](Bygd& N) { Juks::Lag(N, Hva, Fro); }); Si(FString::Printf(TEXT("%s, forest %u"), T, Fro)); }); };
	Ferdig(TEXT("Small town"), O::Liten); Ferdig(TEXT("Big town"), O::Stor); Ferdig(TEXT("Hard winter"), O::HardVinter);
	const auto Skog = [=, this](const TCHAR* T, TFunction<uint32()> Velg) { Legg1(To, TEXT("New forest"), T, [this, Velg] { Fro = Velg(); NyBygd([this](Bygd& N) { N.NyVerden(Fro, gard::Bygd::STOR); }); Si(FString::Printf(TEXT("Forest %u"), Fro)); }); };
	Skog(TEXT("Random"), [] { return static_cast<uint32>(FMath::RandRange(1, 9999)); }); Skog(TEXT("Same again"), [this] { return Fro; }); Skog(TEXT("Previous"), [this] { return Fro > 1 ? Fro - 1 : 1u; }); Skog(TEXT("Next"), [this] { return Fro + 1; });
	Legg1(To, TEXT("Map seed"), TEXT("Copy map line"), [this] { Kopier(Inne(Merket) ? Merket : S.Rute(S.Kamera)); }, nullptr, false);
	Legg1(To, TEXT("Map seed"), TEXT("Open copied line"), [this] { FString T = Klipp; if (!S.bTest) FPlatformApplicationMisc::ClipboardPaste(T); ApneLapp(T); }, nullptr, false);
	Legg1(To, TEXT("Goal"), TEXT("Skip goal"), [this] { int32 A = 0, C = 0; if (S.Mal(A, C).IsEmpty()) { Si(TEXT("No goals left"), true); return; } ++S.Bygd.maalnr; Si(TEXT("Goal skipped")); });
	Legg1(To, TEXT("Goal"), TEXT("First goal"), [this] { S.Bygd.maalnr = 0; Si(TEXT("Back to the first goal")); });
	for (const int32 N : {30, 60, 100}) Legg1(To, TEXT("Fill the town"), FString::Printf(TEXT("%d people"), N), [=, this] { const FIntPoint M = Midten(); int32 K = 0; while (static_cast<int32>(S.Bygd.folk.size()) < N && Juks::NyVoksen(S.Bygd, K % 2 == 0, false, M.X, M.Y) >= 0) ++K; Si(FString::Printf(TEXT("Added %d adults"), K)); });
	Legg1(Pr, TEXT("Make it happen"), TEXT("Birth"), [this] { const int32 Id = Juks::Fodsel(S.Bygd, S.Valgt ? S.Valgt : -1); Si(Id >= 0 ? S.Navn(Id) + TEXT(" was born") : FString(TEXT("Needs a couple")), Id < 0); });
	Legg1(Pr, TEXT("Make it happen"), TEXT("Newcomer"), [this] { const int32 Id = Juks::Innflytter(S.Bygd); Si(Id >= 0 ? S.Navn(Id) + TEXT(" arrived") : FString(TEXT("No room for more people")), Id < 0); });
	Legg1(Pr, TEXT("Make it happen"), TEXT("Someone leaves"), [this] { const int32 Id = S.Valgt ? S.Valgt : S.Bygd.folk.back().id; const FString N = S.Navn(Id); const bool bOk = Juks::Reis(S.Bygd, Id); Si(bOk ? N + TEXT(" left") : FString(TEXT("The last person has to stay")), !bOk); });
	Legg1(Pr, TEXT("Something wrong?"), TEXT("Report bug (F2)"), [this] { Meldfeil(); }, nullptr, false);
	Legg1(Pr, TEXT("Something wrong?"), TEXT("Check this town"), [this] { const bool bOk = Hel(); Si(bOk ? TEXT("Goods add up, and it saves and loads") : TEXT("Something is wrong with this town"), !bOk); }, nullptr, false);
	Legg1(Pr, TEXT("Test data"), TEXT("Record"), [this] { Data.bPaa = !Data.bPaa; Si(Data.bPaa ? TEXT("Recording numbers on this computer") : TEXT("Recording is off")); }, [this] { return Data.bPaa; }, false);
	Legg1(Pr, TEXT("Test data"), TEXT("Open folder"), [this] { if (!S.bTest) FPlatformProcess::ExploreFolder(*FPaths::ConvertRelativePathToFull(Data.Mappe)); Si(TEXT("The numbers are in Testdata")); }, nullptr, false);

	// det som ellers kommer av seg selv etter mange dager: folk fra andre byer, og brann
	const EFane He = EFane::Hendelser; const auto Navnet = [this](int32 By1) { return Ord(S.Bygd.utland.byer[By1].navn.c_str()); };
	const auto Ingen = [this] { Si(S.Bygd.strid.flokk ? TEXT("The attack is not over yet") : Juks::NaermesteBy(S.Bygd) < 0 ? TEXT("There are no other towns in this land") : TEXT("No town can send that many now"), true); };
	for (const int32 N : {3, 10}) Legg1(He, TEXT("Attack on the town"), FString::Printf(TEXT("%d now"), N), [=, this] { const int32 B1 = Juks::Besok(S.Bygd, nabo::Aerend::Angrep, N); if (B1 < 0) { Ingen(); return; } Si(FString::Printf(TEXT("%d from %s attack"), N, *Navnet(B1))); });
	for (const bool bSett : {false, true}) Legg1(He, TEXT("Attack on the town"), bSett ? TEXT("10 tomorrow, seen") : TEXT("10 tomorrow"), [=, this] { const int32 B1 = Juks::Angrep(S.Bygd, 10, bSett); if (B1 < 0) { Ingen(); return; } Si(FString::Printf(TEXT("10 from %s come in the morning"), *Navnet(B1))); });
	Legg1(He, TEXT("Attack on the town"), TEXT("Play it to the end"), [this] { const bool bOk = Juks::Avslutt(S.Bygd); Si(bOk ? TEXT("The attack is over") : TEXT("Nobody is attacking"), !bOk); });
	Legg1(He, TEXT("Visitors"), TEXT("Traders now"), [=, this]
	{
		if (S.Bygd.utland.tilbud.by >= 0) { Si(TEXT("Traders are already here"), true); return; }
		const int32 B1 = Juks::Besok(S.Bygd, nabo::Aerend::Handel, 3); if (B1 < 0) { Ingen(); return; } Si(TEXT("Traders from ") + Navnet(B1) + (S.Bygd.utland.tilbud.by >= 0 ? TEXT(" have an offer") : TEXT(" found nothing to buy")));
	});
	Legg1(He, TEXT("Visitors"), TEXT("Traders on their way"), [=, this]
	{
		if (S.Bygd.utland.tilbud.by >= 0) { Si(TEXT("Traders are already here"), true); return; }
		const int32 B1 = Juks::Besok(S.Bygd, nabo::Aerend::Handel, 6, true); if (B1 < 0) { Ingen(); return; } TilFlokk(); Si(TEXT("Traders leave ") + Navnet(B1) + TEXT(" now"));
	});
	Legg1(He, TEXT("Visitors"), TEXT("Find the travellers"), [this] { const bool bOk = TilFlokk(); Si(bOk ? TEXT("Here they are") : TEXT("Nobody is on the road"), !bOk); });
	Legg1(He, TEXT("Visitors"), TEXT("Help with food now"), [=, this] { const int32 B1 = Juks::Besok(S.Bygd, nabo::Aerend::Hjelp, 3); if (B1 < 0) { Ingen(); return; } Si(TEXT("Food came from ") + Navnet(B1)); });
	Legg1(He, TEXT("The nearest town"), TEXT("Go there"), [=, this] { const int32 R1 = Juks::FinnBy(S.Bygd); if (R1 < 0) { Ingen(); return; } GaaTil(FIntPoint(R1 % S.Bygd.B, R1 / S.Bygd.B)); Si(TEXT("This is ") + Navnet(Juks::NaermesteBy(S.Bygd))); });
	const auto Synes = [=, this](const TCHAR* T, int32 N) { Legg1(He, TEXT("The nearest town"), T, [=, this] { const int32 B1 = Juks::Tillit(S.Bygd, N); if (B1 < 0) { Ingen(); return; } Si(Navnet(B1) + TEXT(": ") + FString(T).ToLower()); }); }; Synes(TEXT("Friends"), 80); Synes(TEXT("Strangers"), 0); Synes(TEXT("Enemies"), -80);
	const auto Hus1 = [=, this](const TCHAR* T, const TCHAR* Gikk, const TCHAR* Ikke, TFunction<bool(int32)> F) { Legg1(He, TEXT("The house nearest the middle"), T, [=, this] { const FIntPoint M = Midten(); const int32 Id = Juks::NaermesteHus(S.Bygd, M.X, M.Y); const bool bOk = Id >= 0 && F(Id); Si(Id < 0 ? TEXT("There are no houses") : bOk ? Gikk : Ikke, !bOk); }); };
	Hus1(TEXT("Set on fire"), TEXT("It is burning"), TEXT("Fires only start during an attack"), [this](int32 Id) { return Juks::Tenn(S.Bygd, Id); }); Hus1(TEXT("Burned down"), TEXT("The house is gone"), TEXT("The house is gone already"), [this](int32 Id) { return Juks::Brenn(S.Bygd, Id); });
	Hus1(TEXT("Worn out"), TEXT("The house needs repairs"), TEXT("It is being repaired already"), [this](int32 Id) { return Juks::Slit(S.Bygd, Id, 100); }); Hus1(TEXT("Like new"), TEXT("The house is like new"), TEXT("It is being repaired already"), [this](int32 Id) { return Juks::Slit(S.Bygd, Id, 0); });

	// feber, drap, allianser, fanger og byens ånd
	const EFane Sa = EFane::Saker; using T1 = sykdom::Trinn; using DR = Juks::Drap;
	const auto Feber1 = [=, this](const TCHAR* T, T1 Trinn1, bool bImmun) { Legg1(Sa, TEXT("Fever"), T, Alle([this, Trinn1, bImmun](int32 Id) { Juks::Feber(S.Bygd, Id, Trinn1, bImmun); }, T)); };
	Feber1(TEXT("Fever"), T1::Feber, false); Feber1(TEXT("Very ill"), T1::Verre, false); Feber1(TEXT("Dying"), T1::Kritisk, false); Feber1(TEXT("Well"), T1::Frisk, false); Feber1(TEXT("Immune"), T1::Frisk, true);
	for (const sykdom::Valg V : {sykdom::Valg::Hjemme, sykdom::Valg::Arbeid}) Legg1(Sa, TEXT("Fever"), Ord(sykdom::Navn(V)), [this, V] { S.Bygd.sykvalg = V; Si(Ord(sykdom::Navn(V))); }, [this, V] { return S.Bygd.sykvalg == V; });
	Legg1(Sa, TEXT("Murder"), TEXT("Pick the victim"), Plukk, [this] { return S.Bygd.Finn(Andre) != nullptr; }, false);
	const auto Drap1 = [=, this](const TCHAR* T, const TCHAR* Gikk, TFunction<bool(int32, int32)> F) { Legg1(Sa, TEXT("Murder"), T, En([=, this](int32 Id)
	{
		const int32 B1 = Mot() >= 0 ? Mot() : Juks::Offer(S.Bygd, Id); const FString Hvem1 = S.Navn(Id) + Gikk + S.Navn(B1); const bool bOk = B1 >= 0 && F(Id, B1);
		Si(bOk ? Hvem1 : FString(!S.Bygd.uvenner.saker.empty() ? TEXT("They are still looking for a killer") : TEXT("Needs two adults who are not family, in a bigger town")), !bOk);
	})); };
	Drap1(TEXT("Could do it tonight"), TEXT(" could kill "), [this](int32 A, int32 B1) { return Juks::Farlig(S.Bygd, A, B1); });
	Drap1(TEXT("Seen by others"), TEXT(" killed "), [this](int32 A, int32 B1) { return Juks::Drep(S.Bygd, A, B1, DR::Kjent); }); Drap1(TEXT("Nobody saw it"), TEXT(" killed "), [this](int32 A, int32 B1) { return Juks::Drep(S.Bygd, A, B1, DR::Ukjent); });
	Drap1(TEXT("Not found yet"), TEXT(" killed "), [this](int32 A, int32 B1) { return Juks::Drep(S.Bygd, A, B1, DR::Skjult); }); Drap1(TEXT("Victim lives"), TEXT(" attacked "), [this](int32 A, int32 B1) { return Juks::Drep(S.Bygd, A, B1, DR::Overlever); });
	const auto Pakt1 = [=, this](const TCHAR* T, const TCHAR* Ikke, TFunction<bool(int32)> F) { Legg1(Sa, TEXT("Alliance with the nearest town"), T, [=, this] { const int32 B1 = Juks::NaermesteBy(S.Bygd); if (B1 < 0) { Ingen(); return; } const bool bOk = F(B1); Si(bOk ? Navnet(B1) + TEXT(": ") + FString(T).ToLower() : FString(Ikke), !bOk); }); };
	Pakt1(TEXT("Allied"), TEXT("Already allies"), [this](int32 B1) { return Juks::Allier(S.Bygd, B1); }); Pakt1(TEXT("They ask us"), TEXT("Already allies, or someone is waiting for an answer"), [this](int32 B1) { return Juks::Spor(S.Bygd, B1); }); Pakt1(TEXT("It ends"), TEXT("We are not allies"), [this](int32 B1) { return Juks::Bryt(S.Bygd, B1); });
	const auto Fange1 = [=, this](const TCHAR* T, int32 Helse, int32 Trives, bool bHjulpet) { Legg1(Sa, TEXT("New prisoner"), T, [=, this] { const int32 B1 = Juks::NaermesteBy(S.Bygd); const bool bOk = B1 >= 0 && Juks::Fange(S.Bygd, B1, Helse, Trives, bHjulpet); if (!bOk) { Ingen(); return; } Si(TEXT("A prisoner from ") + Navnet(B1)); }); };
	Fange1(TEXT("Healthy"), 100, 40, true); Fange1(TEXT("Wounded"), 30, 30, false); Fange1(TEXT("In care"), 50, 30, true); Fange1(TEXT("Happy here"), 100, 90, true);
	Legg1(Sa, TEXT("Signs from the spirit"), TEXT("Full influence"), [this] { S.Bygd.aand.konto.poeng = innflytelse::TAK; Si(FString::Printf(TEXT("%d influence"), innflytelse::TAK)); }); Legg1(Sa, TEXT("Signs from the spirit"), TEXT("None"), [this] { S.Bygd.aand.konto.poeng = 0; Si(TEXT("No influence")); });
	Legg1(Sa, TEXT("Signs from the spirit"), TEXT("Next topic"), [this] { Tegnsak = static_cast<innflytelse::Sak>((static_cast<int32>(Tegnsak) + 1) % static_cast<int32>(innflytelse::Sak::Antall)); Si(FString(TEXT("Signs are about ")) + Saksnavn[static_cast<int32>(Tegnsak)]); }, nullptr, false);
	const auto Tegn1 = [=, this](const TCHAR* T, aand::Tegn Slag1) { Legg1(Sa, TEXT("Signs from the spirit"), T, [this, Slag1] { const aand::Svar V = S.Bygd.SendTegn(Slag1, Tegnsak); Si(V.nei == aand::Nei::Ingen ? FString::Printf(TEXT("%d saw it. Weight %d"), static_cast<int32>(V.saa.size()), V.vekt) : Ord(aand::Tekst(V.nei)), V.nei != aand::Nei::Ingen); }); };
	Tegn1(TEXT("Bird"), aand::Tegn::Fugl); Tegn1(TEXT("Dream"), aand::Tegn::Drom); Tegn1(TEXT("Flames"), aand::Tegn::Baal);

	const EFane La = EFane::Lagret;
	Legg1(La, TEXT("Go back"), TEXT("Undo last change"), [this] { Angre(); }, nullptr, false);
	Legg1(La, TEXT("Save this moment"), TEXT("Save"), [this] { LagreSituasjon(Skrevet); }, nullptr, false);
	Legg1(La, TEXT("Open"), TEXT("Saved moments"), [this] { bFeilene = false; Side = 0; FinnSituasjoner(); }, [this] { return !bFeilene; }, false);
	Legg1(La, TEXT("Open"), TEXT("Bug reports"), [this] { bFeilene = true; Side = 0; FinnSituasjoner(); }, [this] { return bFeilene; }, false);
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
	S.Bygd = MoveTemp(N); S.Nullstill(false); S.Tall.Last(Tallene, S.Bygd, S.Bygd.teller); Si(TEXT("Back in your own town"));
}

void FUtvikler::Forlat()
{
	if (bProve) S.Lagre(); bProve = false; Egen.clear(); Egentall.clear(); bAldriSulten = bAldriKald = bFulltLager = bFerdigMedEnGang = false; Spillerhver = 0; Fram = 0; Pensel = EPensel::Ingen; Angret.clear(); Andre = 0; bSkriver = false; Data.NyBygd();
}

void FUtvikler::Hent(const TCHAR* Fil, const TCHAR* Navn)
{
	FString T; Bygd N; if (!FFileHelper::LoadFileToString(T, *S.Fil(Fil), FFileHelper::EHashOptions::None, FILEREAD_Silent) || !N.Last(TCHAR_TO_UTF8(*T))) { Si(TEXT("Nothing saved there"), true); return; }
	if (!TilProve()) return;
	Fram = 0; Spiller = {}; S.Bygd = MoveTemp(N); S.Nullstill(false); Data.NyBygd(); Si(FString(TEXT("Opened ")) + Navn);
}

void FUtvikler::NyBygd(TFunctionRef<void(Bygd&)> Lag) { Bygd N; Lag(N); Fram = 0; Spiller = {}; S.Bygd = MoveTemp(N); S.Nullstill(false); Data.NyBygd(); }

// ------------------------------------------------ øyeblikk med navn
// Filen er en vanlig lagring med statistikken bak, og én linje til som bare verktøyet leser. Bygda har tilfeldighetene sine med seg, så det samme skjer hver gang den åpnes
static const char* const OYEBLIKK = "\nMOMENT ";
std::string FUtvikler::Situasjon() const { return S.Bygd.Lagre() + S.Tall.Lagre() + OYEBLIKK + TCHAR_TO_UTF8(*FString::Printf(TEXT("%d %.1f %.1f %.3f %u"), S.Valgt, S.Kamera.X, S.Kamera.Y, S.Zoommal, Fro)); }

bool FUtvikler::Apne(const std::string& Tekst)
{
	Bygd N; if (!N.Last(Tekst)) { Si(TEXT("This can't be opened"), true); return false; }
	if (!TilProve()) return false;
	Fram = 0; Spiller = {}; S.Bygd = MoveTemp(N); S.Nullstill(false); S.Fart = 0; Data.NyBygd(); const size_t M = Tekst.rfind(OYEBLIKK); S.Tall.Last(Tekst.substr(0, M), S.Bygd); if (M == std::string::npos) return true;
	TArray<FString> D; Ord(Tekst.c_str() + M + 8).ParseIntoArray(D, TEXT(" ")); if (D.Num() < 5) return true;
	const int32 Id = FCString::Atoi(*D[0]); S.Valgt = S.Bygd.Finn(Id) ? Id : 0; S.Kamera = S.Kameramal = FVector2D(FCString::Atod(*D[1]), FCString::Atod(*D[2])); S.Zoom = S.Zoommal = FMath::Clamp(FCString::Atod(*D[3]), 1.0, 4.0); Fro = static_cast<uint32>(FMath::Clamp<int64>(FCString::Atoi64(*D[4]), 1, MAX_uint32)); return true;
}

FString FUtvikler::Kartlinje(FIntPoint Rute) const { const kartlapp::Lapp L = Juks::Lapp(S.Bygd, Rute.X, Rute.Y, TCHAR_TO_UTF8(*Utgave)); return L.fro ? Ord(kartlapp::Skriv(L).c_str()) : FString(); }
void FUtvikler::Kopier(FIntPoint Rute)
{
	const FString T = Kartlinje(Rute); if (T.IsEmpty()) { Si(TEXT("This old map has no seed"), true); return; }
	if (S.bTest) Klipp = T; else FPlatformApplicationMisc::ClipboardCopy(*T);
	Si(FString::Printf(TEXT("Copied the seed and %d, %d"), Rute.X, Rute.Y));
}
bool FUtvikler::ApneLapp(const FString& Tekst)
{
	kartlapp::Lapp L; Bygd N; if (!kartlapp::Les(TCHAR_TO_UTF8(*Tekst), L)) { Si(TEXT("Copy a map line or a seed first"), true); return false; }
	if (!Juks::FraLapp(N, L)) { Si(TEXT("That map can't be made"), true); return false; }
	if (!TilProve()) return false;
	Angret = Situasjon(); Angretekst = TEXT("opening a map"); NyBygd([&N](Bygd& G) { G = MoveTemp(N); }); Fro = L.fro; if (L.x >= 0 && L.y >= 0) { Merket = FIntPoint(L.x, L.y); GaaTil(Merket); }
	Data.Skriv(S.Bygd, TEXT("dev"), FString(), TEXT("Map: ") + Ord(kartlapp::Skriv(L).c_str())); Si(FString::Printf(TEXT("Map %u"), Fro) + (L.dag ? FString::Printf(TEXT(". It was day %d there"), L.dag) : FString())); return true;
}

void FUtvikler::Angre()
{
	if (!bProve || Angret.empty()) { Si(TEXT("Nothing to undo"), true); return; }
	const std::string T = Angret; if (Apne(T)) { Angret.clear(); Si(TEXT("Undone: ") + Angretekst); }
}

void FUtvikler::FinnSituasjoner()
{
	Situasjoner.Reset(); Slettes = -1; IFileManager& F = IFileManager::Get(); TArray<FString> A;
	if (bFeilene) { const FString M = FPaths::GetPath(Data.Mappe) / TEXT("BugReports"); F.FindFiles(A, *(M / TEXT("*")), false, true); for (const FString& N : A) if (const FString Fil = M / N / TEXT("town.txt"); F.FileExists(*Fil)) Situasjoner.Add({N, Fil, F.GetTimeStamp(*Fil), true}); }
	else
	{
		const FString M = S.Fil(TEXT("Moments")); F.FindFiles(A, *(M / TEXT("*.txt")), true, false); for (const FString& N : A) Situasjoner.Add({FPaths::GetBaseFilename(N), M / N, F.GetTimeStamp(*(M / N))});
		for (int32 I = 1; I < 4; ++I) if (const FString Fil = S.Fil(*FString::Printf(TEXT("test_slot_%d.txt"), I)); F.FileExists(*Fil)) Situasjoner.Add({FString::Printf(TEXT("Copy %d"), I), Fil, F.GetTimeStamp(*Fil)}); // fra den gangen det bare var tre plasser
	}
	Situasjoner.Sort([](const FSituasjon& A1, const FSituasjon& B1) { return A1.Naar == B1.Naar ? A1.Navn < B1.Navn : A1.Naar > B1.Naar; });
	Side = FMath::Clamp(Side, 0, FMath::Max(0, (Situasjoner.Num() - 1) / RADER));
}

bool FUtvikler::Tillatt(TCHAR C) { return FChar::IsAlnum(C) || C == ' ' || C == '-'; }
void FUtvikler::LagreSituasjon(FString Navn)
{
	for (int32 I = Navn.Len() - 1; I >= 0; --I) if (!Tillatt(Navn[I])) Navn.RemoveAt(I);
	Navn = Navn.Left(28).TrimStartAndEnd(); static const TCHAR* Aar[] = {TEXT("spring"), TEXT("summer"), TEXT("autumn"), TEXT("winter")}; if (Navn.IsEmpty()) Navn = FString::Printf(TEXT("Year %d %s day %d"), S.Bygd.Aar(), Aar[static_cast<int32>(S.Bygd.Tid())], S.Bygd.Dag());
	// et navn som er brukt, får et tall bak, så ingenting skrives over
	const FString M = S.Fil(TEXT("Moments")); FString N = Navn; for (int32 I = 2; IFileManager::Get().FileExists(*(M / N + TEXT(".txt"))); ++I) N = FString::Printf(TEXT("%s %d"), *Navn, I);
	const std::string T = Situasjon(); FString Igjen; const FString Fil = M / N + TEXT(".txt"); const bool bOk = FFileHelper::SaveStringToFile(Ord(T.c_str()), *Fil) && FFileHelper::LoadFileToString(Igjen, *Fil) && T == TCHAR_TO_UTF8(*Igjen);
	if (bOk) Skrevet.Reset(); bSkriver = bFeilene = false; Side = 0; FinnSituasjoner(); Si(bOk ? TEXT("Saved: ") + N : FString(TEXT("Could not save")), !bOk);
}

bool FUtvikler::ApneSituasjon(int32 Nr)
{
	if (!Situasjoner.IsValidIndex(Nr)) return false;
	const FSituasjon V = Situasjoner[Nr]; FString T; if (!FFileHelper::LoadFileToString(T, *V.Fil)) { Si(TEXT("Could not read the file"), true); return false; }
	const std::string For = bProve ? Situasjon() : std::string(); if (!Apne(TCHAR_TO_UTF8(*T))) return false;
	Angret = For; Angretekst = TEXT("opening ") + V.Navn; Data.Skriv(S.Bygd, TEXT("dev"), FString(), TEXT("Open: ") + V.Navn); Si(TEXT("Paused at: ") + V.Navn); return true;
}

// ------------------------------------------------ hjelp
void FUtvikler::Si(const FString& Tekst, bool bFeil) { Sagt = Tekst; bSagtFeil = bFeil; Sagttid = 0.0; if (bFeil) S.Lyd->Spill(ELyd::Feil, 0.5f); }
TArray<int32> FUtvikler::Hvem() const { TArray<int32> U; if (S.Valgt) U.Add(S.Valgt); else for (const Folk& F : S.Bygd.folk) U.Add(F.id); return U; }
FString FUtvikler::HvemTekst() const { return S.Valgt ? S.Navn(S.Valgt) : FString(TEXT("Everyone")); }

FIntPoint FUtvikler::Flokksted(const nabo::Flokk& F) const { const ferdsel::Punkt Q = S.Bygd.Utenom(F, S.Bygd.Vi(), static_cast<double>(S.Bygd.tikk % DOGN) / DOGN); return FIntPoint(FMath::FloorToInt32(Q.x + 0.5) + S.Bygd.HjorneX(), FMath::FloorToInt32(Q.y + 0.5) + S.Bygd.HjorneY()); }
bool FUtvikler::TilFlokk()
{
	const auto& Alle = S.Bygd.utland.flokker; const auto F = std::find_if(Alle.rbegin(), Alle.rend(), [](const nabo::Flokk& Q) { return Q.fra != nabo::VI && !Q.hvem.empty() && !Q.slaass && !Q.vist; }); if (F == Alle.rend()) return false;
	const int32 Id = F->id; const FIntPoint Q = Flokksted(*F); if (!Inne(Q)) return false;
	Fulgt = Id; nabo::SeFlokk(S.Bygd.utland, Id); Juks::Avdekk(S.Bygd, Q.X, Q.Y, 40); GaaTil(Flokksted(*F)); return true; // bare flokker noen har sett, tegnes, og bare der noen ser nå. Fulgt gjør at denne tegnes uansett. Veien kan bli litt annerledes når landet er kjent, så stedet leses på nytt
}
void FUtvikler::GaaTil(FIntPoint Rute) { S.Kamera = S.Kameramal = FVector2D(Rute.X + 0.5, Rute.Y + 0.5) * S.R; }

void FUtvikler::Hold()
{
	if (Spillerhver) Spiller.Tikk(S.Bygd, Spillerhver);
	if (bAldriSulten) for (Folk& F : S.Bygd.folk) Juks::Sett(S.Bygd, F.id, Juks::Behov::Mett);
	if (bAldriKald) for (Folk& F : S.Bygd.folk) Juks::Sett(S.Bygd, F.id, Juks::Behov::Varm);
	if (bFulltLager) for (int32 V = 0; V < VARER; ++V) Juks::Gi(S.Bygd, static_cast<Vare>(V), 1 << 20);
	if (bFerdigMedEnGang) Juks::Ferdigstill(S.Bygd);
}

void FUtvikler::Spill(int32 Tikk, const TCHAR* Navn) { bTilHendelse = false; Fram = Framalt = Tikk; Framnavn = Navn; Framtid = 0.0; Si(FString(TEXT("Playing ")) + Navn); }

Slag FUtvikler::Penselslag(EPensel E) { return E == EPensel::Hus ? Slag::Hus : E == EPensel::Lager ? Slag::Lager : E == EPensel::Sanker ? Slag::Sankerhytte : E == EPensel::Skogvokter ? Slag::Skogvokterhytte : E == EPensel::Gruve ? Slag::Gruvehus : E == EPensel::Smie ? Slag::Smie : E == EPensel::Taarn ? Slag::Vakttaarn : E == EPensel::Lege ? Slag::Legehytte : E == EPensel::Fakkel ? Slag::Fakkel : E == EPensel::Jorde ? Slag::Aaker : E == EPensel::Berg ? Slag::Berg : Slag::Tre; }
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
			const size_t Kjent = S.Bygd.hendelser.size(); do { S.Bygd.Tikk(); S.Tall.Folg(S.Bygd, S.Bygd.teller); if (bTilHendelse && S.Bygd.hendelser.size() > Kjent) { Framalt -= Fram - 1; Fram = 1; Framnavn = TEXT("until something happened"); } Hold(); Data.Tikket(S.Bygd); --Fram; Naa = FPlatformTime::Seconds(); } while (Fram > 0 && Naa - Fra < 0.010);
			Maaler.Del[static_cast<int32>(EDel::Regler)] += (Naa - Fra) * 1000.0; Framtid += Naa - Fra; if (!Fram) Si(FString::Printf(TEXT("Played %s, %.2f ms per step"), *Framnavn, Framtid * 1000.0 / FMath::Max(1, Framalt)));
		}
	}
	if (bMaler && Pensel != EPensel::Ingen && !S.PaaFlate(S.Mus)) if (const FIntPoint Q = Penselrute(); Q != Sistmalt) { Sistmalt = Q; if (Mal(Q, true) && TilProve() && Mal(Q, false)) S.Lyd->Spill(ELyd::Klikk, 0.4f); }
	Kovent = FMath::Max(0.0, Kovent - Dt); if (Ko.IsEmpty() || Fram > 0 || Kovent > 0.0) return;
	// -DevRun: «gruppe: knapp», «@navn» for å velge en person, «Map: linjen» for et kart, «Save: navn», og «Open: navn» for et øyeblikk eller en feilrapport
	S.Start = 0.0; Kovent = 0.2; const FString N = Ko[0].TrimStartAndEnd(); Ko.RemoveAt(0); bool bFant = false;
	if (N.StartsWith(TEXT("@"))) { S.Valgt = 0; for (const Folk& F : S.Bygd.folk) if (N.Mid(1).Equals(Ord(F.navn.c_str()), ESearchCase::IgnoreCase)) { S.Valgt = F.id; bFant = true; } }
	else if (N.StartsWith(TEXT("Save:"))) { bSagtFeil = false; LagreSituasjon(N.Mid(5)); bFant = !bSagtFeil; }
	else if (N.StartsWith(TEXT("Map:"))) bFant = ApneLapp(N.Mid(4));
	else if (N.StartsWith(TEXT("Open:")) && !Valg.ContainsByPredicate([&N](const FValg& V) { return N.Equals(V.Gruppe + TEXT(": ") + V.Tekst, ESearchCase::IgnoreCase); }))
	{
		const FString Hva = N.Mid(5).TrimStartAndEnd(); Fane = EFane::Lagret;
		for (const bool bF : {false, true}) if (!bFant) { bFeilene = bF; FinnSituasjoner(); for (int32 I = 0; I < Situasjoner.Num() && !bFant; ++I) if (Situasjoner[I].Navn.Equals(Hva, ESearchCase::IgnoreCase)) bFant = ApneSituasjon(I); }
	}
	else for (int32 I = 0; I < Valg.Num() && !bFant; ++I) if (N.Equals(Valg[I].Gruppe + TEXT(": ") + Valg[I].Tekst, ESearchCase::IgnoreCase)) { bFant = true; Fane = Valg[I].Fane; Trykk(I); bFant = !bSagtFeil; }
	UE_LOG(LogTemp, Display, TEXT("DEVRUN %s %s"), bFant ? TEXT("OK") : TEXT("FEIL"), *N);
}

// ------------------------------------------------ mus og taster
bool FUtvikler::Over(FVector2D Skjerm) const { const FVector2D D = S.TilFlate(Skjerm) - FVector2D(X0, Y0); return bAapen && D.X >= 0.0 && D.Y >= 0.0 && D.X < BREDDE && D.Y < Hoyde; }
int32 FUtvikler::KnappUnder(FVector2D Skjerm) const { const FVector2D F = S.TilFlate(Skjerm); if (bAapen) for (const FKnapp& K : Knapper) { const FVector2D D = F - K.Sted; if (D.X >= 0.0 && D.Y >= 0.0 && D.X < K.Storrelse.X && D.Y < K.Storrelse.Y) return K.Valg; } return MIN_int32; }

void FUtvikler::Trykk(int32 Nr)
{
	bSagtFeil = false; const bool bSlett = Slettes >= 0 && Nr == SLETT + Slettes; bSkriver = Nr == FELT; if (!bSlett) Slettes = -1;
	if (Nr == -1) { bAapen = false; Pensel = EPensel::Ingen; S.Lyd->Spill(ELyd::Slipp); return; }
	S.Lyd->Spill(ELyd::Klikk); if (Nr < -1) { Fane = static_cast<EFane>(-Nr - 2); if (Fane == EFane::Lagret) FinnSituasjoner(); return; }
	if (Nr == RAPPORT) { Meldfeil(); return; }
	if (Nr == NYERE || Nr == ELDRE) { Side = FMath::Clamp(Side + (Nr == ELDRE ? 1 : -1), 0, FMath::Max(0, (Situasjoner.Num() - 1) / RADER)); return; }
	if (Nr >= SLETT)
	{
		// å slette kan ikke angres, så det trengs to klikk på samme kryss
		const int32 I = Nr - SLETT; if (!Situasjoner.IsValidIndex(I) || Situasjoner[I].bFeil) return;
		if (!bSlett) { Slettes = I; Si(TEXT("Click x again to delete ") + Situasjoner[I].Navn); return; }
		const FString N = Situasjoner[I].Navn; const bool bOk = IFileManager::Get().Delete(*Situasjoner[I].Fil); FinnSituasjoner(); Si(bOk ? TEXT("Deleted: ") + N : FString(TEXT("Could not delete it")), !bOk); return;
	}
	if (Nr >= APNE) { ApneSituasjon(Nr - APNE); return; }
	if (!Valg.IsValidIndex(Nr) || (Valg[Nr].bEndrer && !TilProve())) return;
	if (Valg[Nr].bEndrer) { Angret = Situasjon(); Angretekst = Valg[Nr].Gruppe + TEXT(", ") + Valg[Nr].Tekst; }
	Valg[Nr].Gjor(); if (Valg[Nr].bEndrer) Data.Skriv(S.Bygd, TEXT("dev"), S.Valgt ? S.Navn(S.Valgt) : FString(), Valg[Nr].Gruppe + TEXT(": ") + Valg[Nr].Tekst + (Sagttid <= 0.0 ? TEXT(" (") + Sagt + TEXT(")") : FString()));
}

bool FUtvikler::Tegnet(TCHAR C)
{
	if (!bSkriver || !bAapen || S.bMeny) return false;
	if (Tillatt(C) && S.P->Har(C) && Skrevet.Len() < 28 && !(C == ' ' && Skrevet.IsEmpty())) Skrevet.AppendChar(C); return true;
}

bool FUtvikler::Tast(const FInputKeyEventArgs& A)
{
	const bool bNed = A.Event == IE_Pressed || A.Event == IE_DoubleClick;
	if (A.Key == EKeys::F1) { if (bNed) { bAapen = !bAapen; Pensel = EPensel::Ingen; bNede = bMaler = false; if (S.Start > 1.5) S.Start = 1.5; S.Lyd->Spill(ELyd::Klikk); } return true; }
	if (A.Key == EKeys::F2) { if (bNed) Meldfeil(); return true; }
	if (A.Key == EKeys::F3) { if (bNed) { bTall = !bTall; Talltid = 0.0; S.Lyd->Spill(ELyd::Klikk); } return true; }
	if (A.Key == EKeys::F4 && bAapen && !S.bMeny && S.Start <= 0.0) { if (bNed) { const FIntPoint Q = S.Rute(S.TilVerden(S.Mus)); if (Over(S.Mus) || S.PaaFlate(S.Mus) || !Inne(Q)) Si(TEXT("Point at the map first"), true); else { Merket = Q; Kopier(Q); } } return true; }
	if (!bAapen || S.bMeny || S.Start > 0.0) { bSkriver = false; if (A.Event == IE_Released) bNede = bMaler = false; return false; }
	if (bSkriver && A.Key != EKeys::LeftMouseButton && A.Key != EKeys::RightMouseButton && A.Key != EKeys::MouseScrollUp && A.Key != EKeys::MouseScrollDown)
	{
		// mens man skriver et navn, skal ikke bokstavene styre spillet
		if (A.Key == EKeys::Enter && bNed) LagreSituasjon(Skrevet); else if (A.Key == EKeys::Escape && bNed) bSkriver = false; else if (A.Key == EKeys::BackSpace && A.Event != IE_Released && !Skrevet.IsEmpty()) Skrevet.LeftChopInline(1);
		return true;
	}
	if (bNed && !Over(S.Mus)) bSkriver = false;
	if (A.Key == EKeys::LeftMouseButton)
	{
		if (UGameViewportClient* V = S.GetWorld()->GetGameViewport(); V && !S.bTest) { FVector2D M; if (V->GetMousePosition(M)) S.Mus = M; }
		if (bNed && S.PanelUnder(S.Mus) && !Over(S.Mus)) return false;
		if (bNed && Over(S.Mus)) { bNede = true; Trykket = KnappUnder(S.Mus); return true; }
		if (bNed && !S.PaaFlate(S.Mus)) Merket = S.Rute(S.TilVerden(S.Mus));
		if (bNed && Pensel != EPensel::Ingen && !S.PaaFlate(S.Mus))
		{
			bMaler = true; Sistmalt = Penselrute(); if (!Mal(Sistmalt, true)) Si(TEXT("Not possible there"), true); else if (TilProve()) { Angret = Situasjon(); Angretekst = TEXT("the brush"); if (Mal(Sistmalt, false)) S.Lyd->Spill(ELyd::Kort); }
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
	Knapper.Add({-1, FVector2D(X0 + BREDDE - 21.0, Y0 + 2.0), FVector2D(RAD, RAD)}); Knapper.Add({RAPPORT, FVector2D(X0 + BREDDE - 122.0, Y0 + 2.0), FVector2D(98, RAD)});
	constexpr int32 PER = 6; const double Fb = (BREDDE - 2 * KANTEN + 2.0) / PER; constexpr int32 SISTE = static_cast<int32>(EFane::Lagret); static_assert(SISTE <= 2 * PER, "det er plass til to rader med faner");
	for (int32 I = 0; I < SISTE; ++I) Knapper.Add({-2 - I, FVector2D(X + I % PER * Fb, Y + I / PER * (RAD + 2.0)), FVector2D(Fb - 2.0, RAD)}); Knapper.Add({-2 - SISTE, FVector2D(X0 + BREDDE - 122.0 - Fb, Y0 + 2.0), FVector2D(Fb - 2.0, RAD)}); // Saved står øverst
	Y += 2 * RAD + 8.0; const bool bEn = Fane == EFane::Folk || Fane == EFane::Behov || Fane == EFane::Sinn; if (bEn) { Titler.Add({S.Valgt ? TEXT("Changes ") + S.Navn(S.Valgt) : FString(TEXT("Changes everyone. Click a person to pick one")), Y}); Y += 14.0; }
	FString G; for (int32 I = 0; I < Valg.Num(); ++I)
	{
		const FValg& V = Valg[I]; if (V.Fane != Fane) continue;
		const double B = S.P->Bredde(V.Tekst) + 12.0;
		if (V.Gruppe != G)
		{
			if (!G.IsEmpty()) Y += RAD + 4.0; G = V.Gruppe; X = X0 + KANTEN; FString T = G;
			bool bVare = false; if (Fane == EFane::Varer) for (int32 K = 0; K < VARER; ++K) if (G == Varenavn(K)) { bVare = true; T += FString::Printf(TEXT(": %d"), S.Bygd.Antall(static_cast<Vare>(K))); }
			if (Fane == EFane::Bygd && G == TEXT("New forest")) T += FString::Printf(TEXT(" (number %u)"), Fro);
			if (Fane == EFane::Bygd && G == TEXT("Map seed")) { const uint32 L = Juks::Lapp(S.Bygd, 0, 0, "").fro; T += L ? FString::Printf(TEXT(": %u"), L) : FString(TEXT(": none on this old map")); }
			if (Fane == EFane::Sinn && G == TEXT("Feelings, both ways")) T += Mot() < 0 ? FString(TEXT(": everyone")) : TEXT(": ") + S.Navn(Mot());
			if (bVare) { Titler.Add({T, Y + 5.0}); X += 96.0; } // navnet står på linje med knappene, så alle varene får plass
			else { Titler.Add({T, Y}); Y += 12.0; }
			if (Fane == EFane::Lagret && G == TEXT("Save this moment")) { Knapper.Add({FELT, FVector2D(X, Y), FVector2D(200.0, RAD)}); X += 203.0; }
		}
		else if (X + B > Hoyre) { X = X0 + KANTEN; Y += RAD + 2.0; }
		Knapper.Add({I, FVector2D(X, Y), FVector2D(B, RAD)}); X += B + 3.0;
	}
	if (Fane == EFane::Lagret)
	{
		Y += RAD + 5.0; const int32 Forst = Side * RADER, Siste = FMath::Min(Situasjoner.Num(), Forst + RADER); X = X0 + KANTEN;
		for (int32 I = Forst; I < Siste; ++I) { const double Kryss = Situasjoner[I].bFeil ? 0.0 : 21.0; Knapper.Add({APNE + I, FVector2D(X, Y), FVector2D(Hoyre - X - Kryss, RAD)}); if (Kryss > 0.0) Knapper.Add({SLETT + I, FVector2D(Hoyre - 18.0, Y), FVector2D(18.0, RAD)}); Y += RAD + 2.0; }
		if (Situasjoner.IsEmpty()) { Titler.Add({bFeilene ? TEXT("No bug reports yet. F2 makes one") : TEXT("Nothing saved yet"), Y + 4.0}); Y += RAD; }
		if (Situasjoner.Num() > RADER) { Knapper.Add({NYERE, FVector2D(X, Y), FVector2D(60.0, RAD)}); Knapper.Add({ELDRE, FVector2D(X + 63.0, Y), FVector2D(60.0, RAD)}); Titler.Add({FString::Printf(TEXT("            %d to %d of %d"), Forst + 1, Siste, Situasjoner.Num()), Y + 5.0}); Y += RAD; }
		Y -= RAD;
	}
	Y += RAD + 7.0; Bunnlinje = Y;
	// setter sammen biter til så mange linjer som trengs
	const auto Biter = [this](const TArray<FString>& A) { FString E; for (const FString& N : A) { if (!E.IsEmpty() && S.P->Bredde(E + TEXT(", ") + N) > BREDDE - 2 * KANTEN) { Linjer.Add(E); E.Reset(); } E += (E.IsEmpty() ? TEXT("") : TEXT(", ")) + N; } if (!E.IsEmpty()) Linjer.Add(E); };
	// det reglene vet om den som er valgt
	if (const Folk* F = S.Valgt && bEn ? S.Bygd.Finn(S.Valgt) : nullptr)
	{
		Linjer.Add(FString::Printf(TEXT("%s, %d days old, number %d"), F->barn ? TEXT("Child") : F->gammel ? TEXT("Old") : TEXT("Adult"), F->alder, F->id));
		if (Fane != EFane::Sinn) Linjer.Add(FString::Printf(TEXT("Food %d%%, cold nights %d, carries %d of %d"), F->sult * 100 / tall::METT, F->kulde, F->antall, F->plass));
		if (Fane == EFane::Folk)
		{
			// hva personen er på vei til, og hvorfor den eventuelt står
			Linjer.Add(TEXT("Now: ") + Ord(S.Bygd.Gjoremaal(*F).c_str())); const auto T = S.Bygd.ting.find(F->plan.maal); if (T != S.Bygd.ting.end()) Linjer.Add(FString::Printf(TEXT("Target %d at %d, %d. %d squares to walk"), T->first, T->second.x, T->second.y, static_cast<int32>(F->bane.size())));
			if (const FString G1 = Hvorfor(*F); !G1.IsEmpty()) Linjer.Add(TEXT("Why: ") + G1);
		}
		if (Fane == EFane::Liv) { Linjer.Add(FString::Printf(TEXT("Bad days in a row: hunger %d, cold %d"), F->liv.sult, F->liv.kulde)); Linjer.Add(FString::Printf(TEXT("Frail for %d days. Health %d%%. Ate %d meals today"), F->liv.skropelig, F->person.helse, F->doegn.maaltider)); }
		if (Fane == EFane::Behov) Linjer.Add(FString::Printf(TEXT("Without food for %d steps, without heat for %d"), F->sultet, F->frost));
		TArray<FString> D; if (Fane == EFane::Behov) { for (int32 I = static_cast<int32>(behov::Slag::Sovn); I < behov::SLAG; ++I) D.Add(FString::Printf(TEXT("%s %d%%"), *Ord(behov::Navn(static_cast<behov::Slag>(I))), behov::Verdi(F->behov, static_cast<behov::Slag>(I), F->sult))); D.Add(FString::Printf(TEXT("Health %d%%"), F->person.helse)); }
		if (Fane == EFane::Sinn)
		{
			const auto G2 = S.Bygd.Grunner(*F); const int32 H = person::Humor(G2); Linjer.Add(FString::Printf(TEXT("Mood %d: %s"), H, *Ord(person::Humornavn(H)))); for (size_t I = 0; I < G2.size() && I < 5; ++I) D.Add(FString::Printf(TEXT("%s %+d"), *Ord(G2[I].tekst.c_str()), G2[I].poeng));
			if (const auto T = F->person.kjente.find(Mot()); T != F->person.kjente.end()) { const FString R = Ord(person::Trusseltekst(person::Trusselen(F->person, T->first, H))); D.Add(FString::Printf(TEXT("%s: %s %d"), *S.Navn(T->first), *Ord(person::Forholdnavn(T->second.nivaa)), T->second.tall) + (R.IsEmpty() ? FString() : TEXT(", ") + R)); } else D.Add(FString::Printf(TEXT("%d friends, %d rivals"), person::Venner(F->person), person::Uvenner(F->person)));
		}
		// ferdighetene i prosent
		if (Fane == EFane::Folk && !F->barn) for (int32 J = 1; J < static_cast<int32>(Jobb::Antall); ++J) D.Add(FString::Printf(TEXT("%s %d"), *Ord(Bygd::Tekst(static_cast<Jobb>(J))), F->evne[J]));
		Biter(D);
	}
	if (Fane == EFane::Liv) { const auto& N = S.Bygd.dode; Linjer.Add(FString::Printf(TEXT("%d graves. Died of age %d, hunger %d, cold %d"), static_cast<int32>(S.Bygd.graver.size()), static_cast<int32>(N[0]), static_cast<int32>(N[1]), static_cast<int32>(N[2]))); const auto M = S.Bygd.Matbod(); Linjer.Add(Ord(rasjon::Varer(S.Bygd.porsjon, M).c_str())); }
	if (Fane == EFane::Bygd)
	{
		const FIntPoint Q = S.Rute(S.TilVerden(S.Mus)); Linjer.Add((Over(S.Mus) ? Inne(Merket) ? FString::Printf(TEXT("Last click at %d, %d"), Merket.X, Merket.Y) : FString(TEXT("Click the map to pick a spot")) : FString::Printf(TEXT("Pointing at %d, %d"), Q.X, Q.Y)) + FString::Printf(TEXT(". Day %d"), S.Bygd.Dag()));
		Linjer.Add(TEXT("F4 copies the spot you point at")); FString V = TEXT("Version ") + Utgave; while (V.Len() > 8 && S.P->Bredde(V) > BREDDE - 2 * KANTEN) V.LeftChopInline(1); Linjer.Add(V);
	}
	if (Fane == EFane::Verden) { const FIntPoint M = S.Rute(S.Kamera), H = S.Rute(S.Hjem()); Linjer.Add(FString::Printf(TEXT("At %d, %d. The fire is %d squares away"), M.X, M.Y, FMath::RoundToInt32((FVector2D(M) - FVector2D(H)).Size()))); }
	if (Fane == EFane::Hendelser)
	{
		const nabo::Verden& V = S.Bygd.utland; const int32 B1 = Juks::NaermesteBy(S.Bygd); int32 Paavei = 0; for (const nabo::Flokk& F1 : V.flokker) Paavei += F1.til == nabo::VI && !F1.hjem;
		if (B1 >= 0) { const nabo::By& Q = V.byer[B1]; Linjer.Add(FString::Printf(TEXT("%s: %d people, trust %d"), *Ord(Q.navn.c_str()), Q.Folk(), Q.tillit)); }
		if (S.Bygd.strid.flokk) { int32 Dem = 0, Brann = 0; for (const herjing::Kar& Q : S.Bygd.strid.slag.folk) Dem += Q.angriper && Q.stand == herjing::Stand::Oppe; for (const herjing::Hus& Q : S.Bygd.strid.slag.hus) Brann += Q.brenner; Linjer.Add(FString::Printf(TEXT("Under attack by %d. %d houses burn"), Dem, Brann)); }
		else Linjer.Add(FString::Printf(TEXT("Groups on their way here or visiting: %d"), Paavei));
	}
	if (Fane == EFane::Saker)
	{
		int32 Syke = 0; for (const Folk& F1 : S.Bygd.folk) Syke += sykdom::Trinnet(F1.syk) != sykdom::Trinn::Frisk; if (const Folk* F1 = S.Bygd.Finn(S.Valgt); F1 && !S.Bygd.Feber(*F1).empty()) Linjer.Add(Ord(S.Bygd.Feber(*F1).c_str()));
		Linjer.Add(FString::Printf(TEXT("Sick: %d. Allies: %d. Prisoners: %d"), Syke, static_cast<int32>(S.Bygd.allianser.pakter.size()), static_cast<int32>(S.Bygd.fanger.size())));
		if (!S.Bygd.uvenner.saker.empty()) { const feide::Sak& Q = S.Bygd.uvenner.saker[0]; Linjer.Add(FString::Printf(TEXT("%s killed %s%s"), *Ord(Q.skyldigNavn.c_str()), *Ord(Q.navn.c_str()), Q.skjult ? TEXT(". Not found") : Q.avslort ? TEXT(". They know") : TEXT(". Not solved"))); }
		Linjer.Add(FString::Printf(TEXT("Influence %d. Signs are about %s"), S.Bygd.aand.konto.poeng, Saksnavn[static_cast<int32>(Tegnsak)]));
	}
	if (Fane == EFane::Prove && Spillerhver) Linjer.Add(TEXT("Computer: ") + (Spiller.siste.empty() ? FString(TEXT("nothing yet")) : Ord(Spiller.siste.c_str())));
	Hoyde = Y + Linjer.Num() * 12.0 + 32.0 - Y0;
}

void FUtvikler::Tegn()
{
	UPensel& P = *S.P; const double B = S.Flatebredde();
	if (bProve && S.Start <= 0.0)
	{
		const FString T = TEXT("Test town. Your own town is safe"); const double L = P.Bredde(T) + 20.0, X = FMath::RoundToDouble((B - L) * 0.5); constexpr double HOY = 12.0; static_assert(HOY <= ASkog::MARG, "beskjedene øverst begynner ved margen, og merket skal ikke dekke dem");
		P.Flate(FVector2D(X, 0), FVector2D(L, HOY), Farge(0x7d4cc0, 0.95f)); P.Tekst(T, FVector2D(X + 10, 0), FLinearColor::White); // helt øverst, over alt annet på skjermen
	}
	if (bRapport && !bAapen && S.Start <= 0.0 && Sagttid > 0.5) // etter at skjermbildet er tatt
	{
		if (Sagttid > 5.0) bRapport = false; else { const double L = P.Bredde(Sagt) + 20.0, X = FMath::RoundToDouble((B - L) * 0.5); P.Panel(FVector2D(X, 36), FVector2D(L, 20), Farge(Morkt, 0.95f), 2.0); P.Tekst(Sagt, FVector2D(X + 10, 41), Farge(bSagtFeil ? 0xff8a7c : 0x8ff0b4)); }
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
	P.Tekst(TEXT("Dev tools"), FVector2D(X0 + KANTEN, Y0 + 7), Farge(Gull));
	for (const FTittel& T : Titler) P.Tekst(T.Tekst, FVector2D(X0 + KANTEN, T.Y), Svak);
	for (const FKnapp& K : Knapper)
	{
		const bool bO = K.Valg == O, bFane = K.Valg < -1, bPaa = bFane ? static_cast<int32>(Fane) == -K.Valg - 2 : Valg.IsValidIndex(K.Valg) && Valg[K.Valg].Paa && Valg[K.Valg].Paa(); if (K.Valg >= FELT) { TegnRad(K, bO); continue; } const FVector2D H = K.Sted - FVector2D(0, bO && !bNede ? 1 : 0);
		P.Panel(H, K.Storrelse, bPaa ? Farge(bFane ? Gull : 0x2f9a60) : bO ? Farge(0x3a4f86) : Farge(Panelfarge), 1.0); P.Tekst(K.Valg == -1 ? FString(TEXT("x")) : bFane ? FString(Fanenavn[-K.Valg - 2]) : Valg[K.Valg].Tekst, H + FVector2D(K.Storrelse.X * 0.5, 5), bFane && bPaa ? Farge(Morkt) : Farge(Krem), 1.0, 0.5);
	}
	P.Flate(FVector2D(X0 + KANTEN, Bunnlinje - 1), FVector2D(BREDDE - 2 * KANTEN, 1), Farge(0x3a4a78)); double Y = Bunnlinje + 4.0;
	for (const FString& L : Linjer) { P.Tekst(L, FVector2D(X0 + KANTEN, Y), Farge(Krem)); Y += 12.0; }
	const FString T = Fram > 0 ? FString::Printf(TEXT("Playing %s: %d%%"), *Framnavn, 100 - static_cast<int32>(100LL * Fram / FMath::Max(1, Framalt))) : Sagttid < 6.0 ? Sagt : FString(); P.Tekst(T, FVector2D(X0 + KANTEN, Y), bSagtFeil ? Farge(0xff8a7c) : Farge(0x8ff0b4));
	P.Tekst(FString::Printf(TEXT("%d people, step %d, %d frames a second"), static_cast<int32>(S.Bygd.folk.size()), S.Bygd.tikk, FMath::RoundToInt32(1.0 / Bildetid)), FVector2D(X0 + KANTEN, Y + 13), Svak);
}

// Navnefeltet, og det som er lagret
void FUtvikler::TegnRad(const FKnapp& K, bool bO)
{
	UPensel& P = *S.P; const FVector2D T = K.Sted + FVector2D(6, 5); const FLinearColor Svak = Farge(0x8f9cc4);
	if (K.Valg == FELT)
	{
		P.Panel(K.Sted, K.Storrelse, Farge(bSkriver ? Gull : 0x3a4a78), 1.0); P.Panel(K.Sted + FVector2D(1, 1), K.Storrelse - FVector2D(2, 2), Farge(Morkt), 0.0);
		P.Tekst(Skrevet.IsEmpty() && !bSkriver ? FString(TEXT("Click to give it a name")) : Skrevet, T, Skrevet.IsEmpty() ? Svak : Farge(Krem)); if (bSkriver && FMath::Fmod(FPlatformTime::Seconds(), 1.0) < 0.6) P.Flate(T + FVector2D(P.Bredde(Skrevet) + 1.0, -1.0), FVector2D(1, 10), Farge(Gull)); return;
	}
	const int32 Rad = K.Valg >= SLETT ? K.Valg - SLETT : K.Valg - APNE; const bool bSikker = K.Valg >= SLETT && Slettes == Rad;
	P.Panel(K.Sted, K.Storrelse, bSikker ? Farge(Rodt) : bO ? Farge(0x3a4f86) : Farge(Panelfarge), 1.0);
	if (K.Valg < APNE || K.Valg >= SLETT) { P.Tekst(K.Valg == RAPPORT ? TEXT("Report bug (F2)") : K.Valg == NYERE ? TEXT("Newer") : K.Valg == ELDRE ? TEXT("Older") : TEXT("x"), K.Sted + FVector2D(K.Storrelse.X * 0.5, 5), Farge(Krem), 1.0, 0.5); return; }
	if (!Situasjoner.IsValidIndex(Rad)) return; const FSituasjon& V = Situasjoner[Rad]; P.Tekst(V.Navn, T, Farge(Krem)); if (!V.bFeil) P.Tekst(FLagring::Naar(V.Naar.ToUnixTimestamp()), K.Sted + FVector2D(K.Storrelse.X - 6.0, 5), Svak, 1.0, 1.0);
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
		FVector2D H(FMath::RoundToDouble(M.X - B * 0.5), FMath::RoundToDouble(M.Y + 3.0)); FBox2D Q(H, H); // under føttene, og lenger ned når det står noe der fra før
		for (int32 I = 0; I < 40; ++I) { Q = FBox2D(H, H + FVector2D(B, 24)); const FBox2D* I1 = Opptatt.FindByPredicate([&](const FBox2D& O) { return O.Min.X < Q.Max.X && Q.Min.X < O.Max.X && O.Min.Y < Q.Max.Y && Q.Min.Y < O.Max.Y; }); if (!I1) break; H.Y = I1->Max.Y + 1.0; }
		Opptatt.Add(Q); P.Flate(H, FVector2D(B, 24), Farge(Morkt, 0.85f)); P.Tekst(T, H + FVector2D(4, 2), Farge(F.id == S.Valgt ? Gull : Krem)); P.Tekst(G, H + FVector2D(4, 13), Farge(0x8f9cc4));
	}
}

void FUtvikler::Bygde(Slag Hva) { Data.Valgte(S.Bygd, TEXT("build"), FString(), Hva == Slag::Hus ? TEXT("House") : Hva == Slag::Lager ? TEXT("Storage") : TEXT("Field")); }
bool FUtvikler::Hel() const { for (int32 V = 0; V < VARER; ++V) if (Juks::Avvik(S.Bygd, static_cast<Vare>(V))) return false; const std::string L = S.Bygd.Lagre(); Bygd N; return N.Last(L) && N.Lagre() == L; }

void FUtvikler::Meldfeil()
{
	const FMaaler::FSum T = FMaaler::Regn(Maaler.Bilder); IFileManager& F = IFileManager::Get(); const FString Naar = FPaths::GetPath(Data.Mappe) / TEXT("BugReports") / FDateTime::Now().ToString(TEXT("%Y-%m-%d_%H%M%S"));
	FString M = Naar; for (int32 I = 2; F.DirectoryExists(*M); ++I) M = FString::Printf(TEXT("%s_%d"), *Naar, I); // to rapporter i samme sekund får hver sin mappe
	 Data.Naa(S.Bygd);
	FString I = FString::Printf(TEXT("Version: %s\nTown: %s\nDay %d, step %d, map %d x %d, %d people\nSpeed: %d\nMenu open: %d\nWindow: %.0f x %.0f, zoom %.2f, camera %.0f, %.0f\n"), *FTestdata::Versjon(), bProve ? TEXT("test town, changed with the dev tools") : TEXT("normal town"), S.Bygd.Dag(), S.Bygd.tikk, S.Bygd.B, S.Bygd.H, static_cast<int32>(S.Bygd.folk.size()), S.Fart, S.bMeny ? 1 : 0, S.Vindu.X, S.Vindu.Y, S.Zoom, S.Kamera.X, S.Kamera.Y);
	if (const FString K = Kartlinje(S.Rute(S.Kamera)); !K.IsEmpty()) I += TEXT("Map line: ") + K + TEXT("\n");
	I += FString::Printf(TEXT("Goods add up, and the town saves and loads: %s\nFrame: %.1f ms average, %.1f ms slowest 1%%, %.1f ms slowest\nMemory: %.0f MB\n"), Hel() ? TEXT("yes") : TEXT("NO"), T.Snitt.Ms, T.Tregeste, T.Verst.Ms, FMaaler::Minne());
	for (const Folk& P : S.Bygd.folk) I += FString::Printf(TEXT("%s%s (%d) at %d, %d: %s, %s. %s\n"), P.id == S.Valgt ? TEXT("[selected] ") : TEXT(""), *Ord(P.navn.c_str()), P.id, P.x, P.y, *Ord(Bygd::Tekst(P.jobb)), *Ord(S.Bygd.Gjoremaal(P).c_str()), *Ord(Bygd::Tekst(P.grunn)));
	const bool bOk = FFileHelper::SaveStringToFile(Ord(Situasjon().c_str()), *(M / TEXT("town.txt"))) && FFileHelper::SaveStringToFile(I, *(M / TEXT("info.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	for (const FString& Fil : {Data.Maalfil, Data.Hendelsesfil, Data.Dagfil}) if (F.FileExists(*Fil)) F.Copy(*(M / FPaths::GetCleanFilename(Fil)), *Fil);
	if (bOk) { FScreenshotRequest::RequestScreenshot(M / TEXT("screen.png"), true, false); Feilmappe = M; Data.Skriv(S.Bygd, TEXT("bug_report"), FString(), FPaths::GetCleanFilename(M)); }
	bRapport = true; Si(bOk ? TEXT("Bug report saved. Open it with F1, Saved") : TEXT("Could not save the report"), !bOk); S.Lyd->Spill(bOk ? ELyd::Kort : ELyd::Feil);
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
// Selvtesten setter personkortet ved siden av verktøyet, så hele kortet er over knappene nederst
void FUtvikler::Kortplass() { S.Panelsted = FVector2D(560.0, FMath::Min(330.0, 540.0 - S.MARG - S.KH - 8.0 - S.Panelmaal().Y)); }

void FUtvikler::LagTest()
{
	using FI = FInputKeyEventArgs; const auto Klikk = [this](FVector2D M) { S.Mus = M; S.InputKey(FI::CreateSimulated(EKeys::LeftMouseButton, IE_Pressed, 1.0f)); S.InputKey(FI::CreateSimulated(EKeys::LeftMouseButton, IE_Released, 0.0f)); };
	const auto Les = [this](const TCHAR* N) { FString T; if (!FCString::Strcmp(N, TEXT("skogen.txt"))) return Ord(S.Lagring->Lesauto().c_str()); // den vanlige bygda, slik den ligger på disken
		FFileHelper::LoadFileToString(T, *(S.Bildemappe / N)); return T; };
	const auto Finn = [this](const TCHAR* G, const TCHAR* T) { for (int32 I = 0; I < Valg.Num(); ++I) if (Valg[I].Gruppe == G && Valg[I].Tekst == T) return I; return -99; };
	// klikker midt på en knapp. Panelet må ha den på skjermen, og den må være inne i vinduet
	const auto Paa = [=, this](int32 Nr) { if (Valg.IsValidIndex(Nr)) Fane = Valg[Nr].Fane; Legg(); for (const FKnapp& K : Knapper) if (K.Valg == Nr) { const FVector2D M = K.Sted + K.Storrelse * 0.5; if (!Over(M * S.Flateskala()) || M.Y > 528.0 || K.Sted.X + K.Storrelse.X > X0 + BREDDE) return false; Klikk(M * S.Flateskala()); return true; } return false; };
	const auto Gjor = [=, this](const TCHAR* G, const TCHAR* T) { const bool bOk = Paa(Finn(G, T)); S.Sjekk(*FString::Printf(TEXT("%s: %s finnes og kan trykkes"), G, T), bOk); };
	const auto Steg1 = [this](TFunction<void()> F) { S.Steg.Add([F] { F(); return true; }); }; const auto Ta = [this](const TCHAR* N) { S.Steg.Add([this] { return S.Stegtid > 0.35; }); S.Steg.Add([this, N] { S.Bilde(N); return true; }); };
	const auto Til = [this](FIntPoint Q) { return (FVector2D(Q.X + 0.5, Q.Y + 0.5) * S.R - S.Kamera) * S.Zoom + S.Vindu * 0.5; };
	TSharedRef<FString> Vanlig = MakeShared<FString>();

	Steg1([=, this] { S.Start = 0.0; S.Fart = 0; S.Zoom = S.Zoommal = S.UTSIKT; S.Lagring->Selv(S.Bygd); *Vanlig = Les(TEXT("skogen.txt")); S.InputKey(FI::CreateSimulated(EKeys::F1, IE_Pressed, 1.0f)); S.Sjekk(TEXT("F1 åpner verktøyet"), bAapen); });
	Ta(TEXT("60_folk"));
	Steg1([=, this] { for (int32 I = 0; I < static_cast<int32>(EFane::Antall); ++I) S.Sjekk(*FString::Printf(TEXT("fanen %s åpnes"), Fanenavn[I]), Paa(-2 - I) && static_cast<int32>(Fane) == I); S.Sjekk(TEXT("å se seg rundt lager ingen prøvebygd"), !bProve && Ord(S.Bygd.Lagre().c_str()) == *Vanlig); });
	Steg1([=, this] { const size_t For = S.Bygd.folk.size(); Gjor(TEXT("Add"), TEXT("Woman")); S.Sjekk(TEXT("en ny person kom, i en prøvebygd"), S.Bygd.folk.size() == For + 1 && bProve); });
	Ta(TEXT("61_ny_person"));
	Steg1([=, this] { S.Valgt = S.Bygd.folk[1].id; Kortplass(); Fane = EFane::Behov; }); Ta(TEXT("62_behov"));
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
	// den store verdenen: et sjeldent biom langt unna, med en person der
	Steg1([=, this] { S.Valgt = 0; Fro = 4; Gjor(TEXT("New forest"), TEXT("Same again")); S.Fart = 0; const FIntPoint H = S.Rute(S.Hjem()); Gjor(TEXT("Go to the nearest"), TEXT("Giant forest")); const FIntPoint M = S.Rute(S.Kamera); S.Sjekk(TEXT("kameraet er ved kjempetrærne, langt fra bålet"), S.Bygd.BiomPaa(M.X, M.Y) == Biom::Kjempe && S.Bygd.Kjent(M.X, M.Y) && (FVector2D(M) - FVector2D(H)).Size() > 100.0);
		S.Valgt = S.Bygd.folk[0].id; Gjor(TEXT("Bring to the middle of the screen"), TEXT("The selected person")); const Folk& F = S.Bygd.folk[0]; S.Sjekk(TEXT("personen er der"), FMath::Abs(F.x - M.X) + FMath::Abs(F.y - M.Y) < 30 && Hel()); }); S.Steg.Add([this] { return S.Stegtid > 1.0; }); Ta(TEXT("75_verden"));
	Steg1([=, this] { Gjor(TEXT("Find the nearest rare place"), *Ord(steder::Navn(steder::Slag::Krystaller))); const FIntPoint M = S.Rute(S.Kamera); bool bDer = false; for (int32 Y = M.Y - 3; Y <= M.Y + 1; ++Y) { const Ting* T = S.Bygd.Paa(M.X, Y); bDer |= T && T->slag == Slag::Sted; } S.Sjekk(TEXT("kameraet er ved et sjeldent sted"), bDer && Hel()); }); S.Steg.Add([this] { return S.Stegtid > 1.0; }); Ta(TEXT("78_sted"));
	Steg1([=, this] { Gjor(TEXT("Move the camera to"), TEXT("The campfire")); S.Sjekk(TEXT("kameraet er hjemme"), S.Rute(S.Kamera) == S.Rute(S.Hjem())); S.Valgt = 0; Gjor(TEXT("Ready-made"), TEXT("Big town")); S.Fart = 0; });
	// øyeblikk med navn: lagres, åpnes, spilles likt hver gang, og slettes. Så angre
	Steg1([=, this] { S.Valgt = S.Bygd.folk[2].id; const int32 Id = S.Valgt; Gjor(TEXT("Mood"), TEXT("Terrible")); S.Sjekk(TEXT("humøret ble elendig"), S.Bygd.Humor(*S.Bygd.Finn(Id)) == 5); Gjor(TEXT("Feelings, both ways"), TEXT("Pick the other person")); S.Valgt = S.Bygd.folk[5].id; Gjor(TEXT("Feelings, both ways"), TEXT("Dangerous hatred")); S.Sjekk(TEXT("de to er farlige for hverandre, og ingen andre"), person::Til(S.Bygd.Finn(S.Valgt)->person, Id) == person::Forhold::Fiende && person::Uvenner(S.Bygd.Finn(S.Valgt)->person) == 1); Kortplass(); }); Ta(TEXT("72_sinn"));
	Steg1([=, this] { Gjor(TEXT("Feelings, both ways"), TEXT("Pick the other person")); S.Sjekk(TEXT("følelsene gjelder alle igjen"), Mot() < 0); Gjor(TEXT("Other needs"), TEXT("Sleep")); Gjor(TEXT("Set it to"), TEXT("5%")); S.Sjekk(TEXT("bare den valgte ble trøtt"), behov::Verdi(S.Bygd.Finn(S.Valgt)->behov, behov::Slag::Sovn, 0) == 5 && behov::Verdi(S.Bygd.folk[0].behov, behov::Slag::Sovn, 0) > 5); }); Ta(TEXT("73_behov"));
	// liv og død: varselet, graven og matrasjonene
	Steg1([=, this] { S.Valgt = S.Bygd.folk[3].id; const int32 Id = S.Valgt; Gjor(TEXT("Hunger"), TEXT("Last day")); S.Sjekk(TEXT("én er i ferd med å sulte i hjel, og ingen andre"), livslop::Trinn(S.Bygd.Finn(Id)->liv, person::Dodsfall::Sult) == livslop::KRITISK && !S.Bygd.folk[0].liv.sult); Gjor(TEXT("Meals for everyone"), TEXT("Half rations")); S.Sjekk(TEXT("alle er på halv porsjon"), S.Bygd.porsjon.valg == rasjon::Porsjon::Halv); }); Ta(TEXT("76_liv"));
	Steg1([=, this] { const size_t N = S.Bygd.folk.size(), G = S.Bygd.graver.size(); const int32 Id = S.Valgt; Gjor(TEXT("Dies now"), TEXT("Of hunger")); S.Sjekk(TEXT("personen er død og har fått en grav"), !S.Bygd.Finn(Id) && S.Bygd.folk.size() + 1 == N && S.Bygd.graver.size() == G + 1 && !S.Valgt && Hel()); Gjor(TEXT("Graves"), TEXT("Go to the newest")); Gjor(TEXT("Meals for everyone"), TEXT("Full meals")); }); Ta(TEXT("77_grav")); Steg1([this] { S.Valgt = S.Bygd.folk[5].id; });
	// andre byer: et tilbud, et angrep med brann, og et hus som er brent ned
	Steg1([=, this] { S.Valgt = 0; Gjor(TEXT("Ready-made"), TEXT("Big town")); S.Fart = 0; Gjor(TEXT("Visitors"), TEXT("Traders now")); S.Sjekk(TEXT("handelsfolkene har et tilbud"), S.Bygd.utland.tilbud.by >= 0 && Hel()); }); Ta(TEXT("79_handel"));
	// de samme på vei: de går hjemmefra, og kameraet finner dem igjen etter en stund
	TSharedRef<FIntPoint> Forst = MakeShared<FIntPoint>(0, 0); const auto Handelsflokk = [this]() -> const nabo::Flokk* { for (const nabo::Flokk& F : S.Bygd.utland.flokker) if (F.aerend == nabo::Aerend::Handel && F.til == nabo::VI && !F.hjem) return &F; return nullptr; };
	Steg1([=, this] { Gjor(TEXT("Ready-made"), TEXT("Big town")); S.Fart = 0; Gjor(TEXT("Visitors"), TEXT("Traders on their way")); const nabo::Flokk* F = Handelsflokk(); S.Sjekk(TEXT("handelsfolkene er på vei, uten tilbud ennå"), F && F->sett && S.Bygd.utland.tilbud.by < 0 && Hel()); if (F) { *Forst = Flokksted(*F); S.Sjekk(TEXT("kameraet er der de er, i kjent land"), S.Rute(S.Kamera) == *Forst && S.Bygd.Kjent(Forst->X, Forst->Y)); } });
	Steg1([=, this] { for (int32 I = 0; I < DOGN / 4 && Handelsflokk(); ++I) S.Bygd.Tikk(); Gjor(TEXT("Visitors"), TEXT("Find the travellers")); const nabo::Flokk* F = Handelsflokk(); S.Sjekk(TEXT("de har gått et stykke, og kameraet finner dem igjen"), F && Flokksted(*F) != *Forst && S.Rute(S.Kamera) == Flokksted(*F) && Hel()); }); Ta(TEXT("90_handelsreise"));
	Steg1([=, this] { S.Sjekk(TEXT("handelsfolkene synes der kameraet er, selv om ingen i bygda ser dit"), S.Nabotegning.Fulgte() > 0 && !S.Bygd.Synlig(S.Rute(S.Kamera).X, S.Rute(S.Kamera).Y)); });
	Steg1([=, this] { Gjor(TEXT("Ready-made"), TEXT("Big town")); S.Fart = 0; Gjor(TEXT("Visitors"), TEXT("Traders now")); });
	Steg1([=, this] { Gjor(TEXT("Attack on the town"), TEXT("10 now")); S.Sjekk(TEXT("slaget er i gang med en gang"), S.Bygd.strid.flokk != 0 && Hel()); Gjor(TEXT("The house nearest the middle"), TEXT("Set on fire")); bool bBrenner = false; for (const herjing::Hus& Q : S.Bygd.strid.slag.hus) bBrenner |= Q.brenner; S.Sjekk(TEXT("et hus brenner"), bBrenner && Hel()); for (int32 I = 0; I < 250; ++I) S.Bygd.Tikk(); }); S.Steg.Add([this] { return S.Stegtid > 1.0; }); Ta(TEXT("80_angrep"));
	Steg1([=, this] { Gjor(TEXT("Attack on the town"), TEXT("Play it to the end")); S.Sjekk(TEXT("slaget er over"), !S.Bygd.strid.flokk && Hel()); const size_t N = S.Bygd.Alle(Slag::Hus).size(), T = S.Bygd.branntomter.size(); Gjor(TEXT("The house nearest the middle"), TEXT("Burned down")); S.Sjekk(TEXT("ett hus er borte, og tomten er svart"), S.Bygd.Alle(Slag::Hus).size() + 1 == N && S.Bygd.branntomter.size() == T + 1 && Hel()); }); Ta(TEXT("81_brent"));
	Steg1([=, this] { const size_t N = S.Bygd.folk.size(), G = S.Bygd.graver.size(); Gjor(TEXT("Graves"), TEXT("Add 40")); S.Sjekk(TEXT("40 graver, og ingen i bygda ble borte"), S.Bygd.graver.size() == G + 40 && S.Bygd.folk.size() == N && Hel()); Gjor(TEXT("Graves"), TEXT("Go to the newest")); }); S.Steg.Add([this] { return S.Stegtid > 1.0; }); Ta(TEXT("82_graver"));
	Steg1([=, this] { Gjor(TEXT("The nearest town"), TEXT("Go there")); const FIntPoint M = S.Rute(S.Kamera); S.Sjekk(TEXT("kameraet er i en by som er sett"), S.Bygd.Kjent(M.X, M.Y) && S.Bygd.utland.vet[Juks::NaermesteBy(S.Bygd)].sett); }); S.Steg.Add([this] { return S.Stegtid > 1.5; }); Ta(TEXT("83_by"));
	// feber, drap, allianse, fange og tegn
	Steg1([=, this] { Gjor(TEXT("Ready-made"), TEXT("Big town")); S.Fart = 0; S.Valgt = S.Bygd.folk[4].id; Gjor(TEXT("Fever"), TEXT("Very ill")); int32 Syke = 0; for (const Folk& F : S.Bygd.folk) Syke += F.syk.tyngde > 0; S.Sjekk(TEXT("bare den valgte ble syk"), Syke == 1 && !S.Bygd.Feber(*S.Bygd.Finn(S.Valgt)).empty() && Hel()); Kortplass(); }); Ta(TEXT("84_feber"));
	Steg1([=, this] { const size_t N = S.Bygd.folk.size(), G = S.Bygd.graver.size(); S.Valgt = Juks::Offer(S.Bygd, S.Bygd.folk[0].id); Gjor(TEXT("Murder"), TEXT("Nobody saw it")); S.Sjekk(TEXT("en ble drept, og ingen vet av hvem"), S.Bygd.folk.size() + 1 == N && S.Bygd.graver.size() == G + 1 && S.Bygd.uvenner.saker.size() == 1 && !S.Bygd.uvenner.saker[0].avslort && Hel()); S.Valgt = 0; }); Ta(TEXT("85_drap"));
	Steg1([=, this] { Gjor(TEXT("Alliance with the nearest town"), TEXT("Allied")); S.Sjekk(TEXT("byen er en alliert"), allianse::Gjelder(S.Bygd.allianser, Juks::NaermesteBy(S.Bygd)) && Hel()); Gjor(TEXT("New prisoner"), TEXT("Wounded")); S.Sjekk(TEXT("bygda har en fange"), S.Bygd.fanger.size() == 1 && Hel()); Gjor(TEXT("Signs from the spirit"), TEXT("Full influence")); Gjor(TEXT("Signs from the spirit"), TEXT("Bird")); S.Sjekk(TEXT("noen så fuglen"), !S.Bygd.aand.sendt.empty() && S.Bygd.aand.konto.poeng < innflytelse::TAK && Hel()); }); S.Steg.Add([this] { return S.Stegtid > 1.0; }); Ta(TEXT("86_allianse_og_fange"));
	// alt på en gang: et slag mens alle har feber, med en fange, en alliert og en drapssak
	Steg1([=, this] { S.Valgt = 0; Gjor(TEXT("Fever"), TEXT("Very ill")); Gjor(TEXT("Attack on the town"), TEXT("10 now")); S.Sjekk(TEXT("slaget begynner selv om alle er syke"), S.Bygd.strid.flokk != 0 && S.Bygd.fanger.size() == 1 && S.Bygd.uvenner.saker.size() == 1 && Hel()); for (int32 I = 0; I < 200; ++I) S.Bygd.Tikk(); }); S.Steg.Add([this] { return S.Stegtid > 1.0; }); Ta(TEXT("87_alt_samtidig"));
	Steg1([=, this] { Gjor(TEXT("Attack on the town"), TEXT("Play it to the end")); S.Sjekk(TEXT("slaget er over, og bygda er hel"), !S.Bygd.strid.flokk && Hel()); }); Ta(TEXT("88_etter_slaget"));
	Steg1([=, this] { Gjor(TEXT("Alliance with the nearest town"), TEXT("It ends")); S.Sjekk(TEXT("alliansen er slutt"), S.Bygd.allianser.pakter.empty() && Hel()); });
	// kartlinjen: F4 kopierer ruten musa peker på, og linjen gir samme land på samme sted
	Steg1([=, this]
	{
		Fro = 4; S.Valgt = 0; Gjor(TEXT("New forest"), TEXT("Same again")); S.Fart = 0; S.Kamera = S.Kameramal = S.Hjem(); const FIntPoint Q = S.Rute(S.Hjem()) + FIntPoint(6, 4); const Biom Bi = S.Bygd.BiomPaa(Q.X, Q.Y); const int32 Bredden = S.Bygd.B;
		Gjor(TEXT("Map seed"), TEXT("Copy map line")); S.Mus = Til(Q); S.InputKey(FI::CreateSimulated(EKeys::F4, IE_Pressed, 1.0f)); S.Sjekk(TEXT("F4 kopierer frøet, ruten, dagen og utgaven"), Klipp.StartsWith(FString::Printf(TEXT("seed 4 map %d tile %d,%d day %d version "), gard::Bygd::STOR, Q.X, Q.Y, S.Bygd.Dag())));
		const FString Linje = Klipp; Gjor(TEXT("New forest"), TEXT("Next")); Klipp = TEXT("something else"); const std::string Naa = S.Bygd.Lagre(); Gjor(TEXT("Map seed"), TEXT("Open copied line")); S.Sjekk(TEXT("annen tekst gir en beskjed og rører ikke bygda"), bSagtFeil && S.Bygd.Lagre() == Naa);
		Klipp = Linje; Gjor(TEXT("Map seed"), TEXT("Open copied line")); S.Fart = 0; S.Sjekk(TEXT("linjen gir samme kart, med kameraet på stedet"), !bSagtFeil && Fro == 4 && S.Bygd.B == Bredden && S.Rute(S.Kamera) == Q && S.Bygd.BiomPaa(Q.X, Q.Y) == Bi && Hel() && Kartlinje(Q) == Linje);
		Gjor(TEXT("Go back"), TEXT("Undo last change")); S.Sjekk(TEXT("det kan angres"), S.Bygd.Lagre() == Naa); Klipp = Linje; Gjor(TEXT("Map seed"), TEXT("Open copied line")); S.Fart = 0; Fane = EFane::Bygd; S.Mus = Til(Q);
	}); Ta(TEXT("89_kartlinje"));
	Steg1([=, this] { Gjor(TEXT("Ready-made"), TEXT("Big town")); S.Fart = 0; S.Valgt = S.Bygd.folk[5].id; });
	TSharedRef<std::string> For = MakeShared<std::string>(), Etter = MakeShared<std::string>(); TSharedRef<int32> Hvemvar = MakeShared<int32>(0);
	Steg1([=, this] { IFileManager::Get().DeleteDirectory(*S.Fil(TEXT("Moments")), false, true); for (int32 I = 1; I < 4; ++I) IFileManager::Get().Delete(*S.Fil(*FString::Printf(TEXT("test_slot_%d.txt"), I)), false, false, true); Paa(-2 - static_cast<int32>(EFane::Lagret)); S.Sjekk(TEXT("ingenting er lagret ennå"), Situasjoner.IsEmpty()); Paa(FELT); for (const TCHAR* T = TEXT("Test 1/ ab"); *T; ++T) S.Tegnet(*T); S.InputKey(FI::CreateSimulated(EKeys::BackSpace, IE_Pressed, 1.0f)); S.Sjekk(TEXT("navnet kan skrives, uten tegn en fil ikke tåler"), bSkriver && Skrevet == TEXT("Test 1 a"));
		const int32 F = S.Fart; for (const FKey& T : {EKeys::SpaceBar, EKeys::One, EKeys::Two}) S.InputKey(FI::CreateSimulated(T, IE_Pressed, 1.0f)); S.Sjekk(TEXT("bokstavene styrer ikke spillet"), S.Fart == F); *For = S.Bygd.Lagre(); *Hvemvar = S.Valgt; S.InputKey(FI::CreateSimulated(EKeys::Enter, IE_Pressed, 1.0f)); S.Sjekk(TEXT("øyeblikket ble lagret"), !bSkriver && Situasjoner.Num() == 1 && Situasjoner[0].Navn == TEXT("Test 1 a")); Gjor(TEXT("Save this moment"), TEXT("Save")); S.Sjekk(TEXT("uten navn får det dagen som navn"), Situasjoner.Num() == 2 && Situasjoner.ContainsByPredicate([](const FSituasjon& V) { return V.Navn.StartsWith(TEXT("Year ")); })); }); Ta(TEXT("74_lagret"));
	const auto Nr1 = [this] { return Situasjoner.IndexOfByPredicate([](const FSituasjon& V) { return V.Navn == TEXT("Test 1 a"); }); };
	Steg1([=, this] { for (int32 I = 0; I < 600; ++I) S.Bygd.Tikk(); *Etter = S.Bygd.Lagre(); S.Valgt = 0; S.Sjekk(TEXT("øyeblikket kan åpnes"), Paa(APNE + Nr1())); S.Sjekk(TEXT("alt er som da det ble lagret, på pause"), S.Bygd.Lagre() == *For && S.Valgt == *Hvemvar && S.Fart == 0 && bProve); for (int32 I = 0; I < 600; ++I) S.Bygd.Tikk(); S.Sjekk(TEXT("det samme skjer på nytt"), S.Bygd.Lagre() == *Etter); });
	Steg1([=, this] { Paa(SLETT + Nr1()); S.Sjekk(TEXT("ett klikk sletter ikke"), Situasjoner.Num() == 2); Paa(SLETT + Nr1()); S.Sjekk(TEXT("to klikk sletter"), Situasjoner.Num() == 1 && Nr1() == INDEX_NONE); *For = S.Bygd.Lagre(); Gjor(TEXT("Skip years"), TEXT("5 years")); Gjor(TEXT("Go back"), TEXT("Undo last change")); S.Sjekk(TEXT("det siste ble angret"), S.Bygd.Lagre() == *For); Gjor(TEXT("Go back"), TEXT("Undo last change")); S.Sjekk(TEXT("det er ikke mer å angre"), bSagtFeil && S.Bygd.Lagre() == *For); S.Valgt = 0; });
	// så alle knappene, først uten og så med en valgt person. Bygda skal kunne lagres og lastes etter hver
	for (int32 Runde = 0; Runde < 2; ++Runde) for (int32 I = 0; I < Valg.Num(); ++I)
	{
		S.Steg.Add([=, this] { if (Valg[I].Tekst == TEXT("Back to my town")) return true; if (Runde) S.Valgt = S.Bygd.folk[S.Bygd.folk.size() / 2].id; else S.Valgt = 0; Kortplass(); const bool bOk = Paa(I); S.Sjekk(*FString::Printf(TEXT("%s: %s, %s"), *Valg[I].Gruppe, *Valg[I].Tekst, Runde ? TEXT("en valgt") : TEXT("alle")), bOk && Hel() && bProve && S.Bygd.folk.size() > 0 && Les(TEXT("skogen.txt")) == *Vanlig); return true; });
		S.Steg.Add([this] { Fram = FMath::Min(Fram, 200); return Fram == 0; });
	}
	Steg1([=, this] { for (int32 V = 0; V < 2; ++V) for (int32 I = 0; I < static_cast<int32>(EFane::Antall); ++I) { S.Valgt = V ? 0 : S.Bygd.folk[0].id; Fane = static_cast<EFane>(I); Legg(); bool bSmal = true; for (const FString& L : Linjer) bSmal &= S.P->Bredde(L) <= BREDDE - 2 * KANTEN; for (const FTittel& T : Titler) bSmal &= S.P->Bredde(T.Tekst) <= BREDDE - 2 * KANTEN; bool bFritt = true; for (int32 A = 0; A < Knapper.Num(); ++A) { const FKnapp& K = Knapper[A]; for (int32 B = 0; B < A; ++B) { const FKnapp& Q = Knapper[B]; bFritt &= K.Sted.X >= Q.Sted.X + Q.Storrelse.X || Q.Sted.X >= K.Sted.X + K.Storrelse.X || K.Sted.Y >= Q.Sted.Y + Q.Storrelse.Y || Q.Sted.Y >= K.Sted.Y + K.Storrelse.Y; } if (K.Valg < 0) for (const FTittel& T : Titler) bFritt &= K.Sted.Y + K.Storrelse.Y <= T.Y; }
		S.Sjekk(*FString::Printf(TEXT("ingenting ligger oppå hverandre i fanen %s"), Fanenavn[I]), bFritt); S.Sjekk(*FString::Printf(TEXT("fanen %s får plass"), Fanenavn[I]), bSmal && Y0 + Hoyde < 540.0 - S.MARG - S.KH - 3.0); } S.Sjekk(TEXT("Check this town finner ingen feil"), Hel()); ++S.Bygd.laget[VED]; S.Sjekk(TEXT("Check this town finner et galt regnskap"), !Hel()); --S.Bygd.laget[VED]; S.Fart = 0; *For = S.Bygd.Lagre(); Meldfeil(); const FString Forste = Feilmappe; Meldfeil(); S.Sjekk(TEXT("to feilrapporter på rad får hver sin mappe"), Forste != Feilmappe && FPaths::FileExists(Forste / TEXT("town.txt")) && FPaths::FileExists(Feilmappe / TEXT("town.txt"))); S.Valgt = S.Bygd.folk[0].id; Fane = EFane::Prove; }); Ta(TEXT("70_prove")); Steg1([=, this] { S.Sjekk(TEXT("feilrapporten har bygda, tallene og et bilde"), FPaths::FileExists(Feilmappe / TEXT("town.txt")) && FPaths::FileExists(Feilmappe / TEXT("info.txt")) && FPaths::FileExists(Feilmappe / TEXT("screen.png")) && FPaths::FileExists(Feilmappe / FPaths::GetCleanFilename(Data.Maalfil))); Gjor(TEXT("Open"), TEXT("Bug reports")); const int32 R = Situasjoner.IndexOfByPredicate([this](const FSituasjon& V) { return V.Navn == FPaths::GetCleanFilename(Feilmappe); }); S.Bygd.Tikk(); S.Sjekk(TEXT("feilrapporten kan åpnes i spillet"), R >= 0 && R < RADER && Paa(APNE + R) && S.Bygd.Lagre() == *For); S.Valgt = 0; Fane = EFane::Bygd; }); Ta(TEXT("67_bygd"));
	Steg1([=, this] { Gjor(TEXT("Leave the test"), TEXT("Back to my town")); S.Sjekk(TEXT("den vanlige bygda er tilbake, helt lik"), !bProve && Ord(S.Bygd.Lagre().c_str()) == *Vanlig && Les(TEXT("skogen.txt")) == *Vanlig); S.Sjekk(TEXT("prøvebygda er tatt vare på"), !Les(TEXT("test_skogen.txt")).IsEmpty()); S.Fart = 0; }); Ta(TEXT("68_tilbake"));
	// testdataene: samme antall kolonner i hver rad, begge slags bygder merket, og tiden folk bruker går opp i hundre
	S.Steg.Add([this] { return S.Stegtid > 1.5; });
	Steg1([=, this] { Data.Slutt(S.Bygd); TArray<FString> M, H, K, D; FFileHelper::LoadFileToStringArray(M, *Data.Maalfil); FFileHelper::LoadFileToStringArray(H, *Data.Hendelsesfil); if (M.Num()) M[0].ParseIntoArray(K, TEXT(","), false); bool bLike = K.Num() > 30, bEgen = false, bDev = false, bHundre = true; int32 Spilt = 0;
		for (int32 I = 1; I < M.Num(); ++I) { M[I].ParseIntoArray(D, TEXT(","), false); if (D.Num() != K.Num()) { bLike = false; continue; } bEgen |= D[1] == TEXT("selftest"); bDev |= D[1] == TEXT("dev"); double Sum = 0.0; for (int32 N = 0; N < K.Num(); ++N) if (K[N].StartsWith(TEXT("time_"))) Sum += FCString::Atod(*D[N]); if (Sum > 0.0) { ++Spilt; bHundre &= FMath::Abs(Sum - 100.0) < 1.0; } }
		TArray<FString> G; FFileHelper::LoadFileToStringArray(G, *Data.Dagfil); int32 Kol = 0; bool bDager = G.Num() > 1; for (const FString& L : G) { int32 N = 1; bool bInni = false; for (const TCHAR C : L) { bInni ^= C == '"'; N += C == ',' && !bInni; } if (!Kol) Kol = N; bDager &= N == Kol; } S.Sjekk(*FString::Printf(TEXT("testdata: %d døgn, %d kolonner"), G.Num() - 1, Kol), bDager);
		bool bKnapp = false; for (const FString& L : H) bKnapp |= L.Contains(TEXT(",dev,")) && L.Contains(TEXT("Ready-made: Big town")); S.Sjekk(*FString::Printf(TEXT("testdata: %d rader, %d kolonner, %d hendelser"), M.Num(), K.Num(), H.Num()), bLike && bEgen && bDev && bKnapp); S.Sjekk(TEXT("testdata: tiden går opp"), bHundre && Spilt > 5); });
	Steg1([=, this] { S.InputKey(FI::CreateSimulated(EKeys::F1, IE_Pressed, 1.0f)); S.Sjekk(TEXT("F1 lukker verktøyet"), !bAapen && !Over(FVector2D(100, 200))); });
}
