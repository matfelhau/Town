// Selvtesten som kjøres med -Selvtest -Ekstra. Se Selvtest.cpp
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

void ASkog::LagEkstratest()
{
#include "Selvtest.inl"

	// fiske ved elven, og menyen: når den er åpen, skal ingenting bak den kunne endres
	TSharedRef<FVector2D> Elv = MakeShared<FVector2D>(0, 0); // nærmeste vann, og et åpent tråkk dit
	Steg.Add([=, this] { Start = 0.0; const FVector2D Fra = Hjem() / R; double Best = 1e9; for (int32 Y = Rute(Hjem()).Y - 60; Y < Rute(Hjem()).Y + 60; ++Y) for (int32 X = Rute(Hjem()).X - 60; X < Rute(Hjem()).X + 60; ++X) if (Bygd.Vann(X, Y)) if (const double D = FVector2D::Distance(Fra, FVector2D(X + 0.5, Y + 0.5)); D < Best) { Best = D; *Elv = FVector2D(X + 0.5, Y + 0.5); }
		std::erase_if(Bygd.ting, [&](auto& Q) { const FVector2D V(Q.second.x + 0.5, Q.second.y + 0.5), E = *Elv - Fra; const double L = FMath::Clamp(((V - Fra) | E) / FMath::Max(1.0, E.SizeSquared()), 0.0, 1.0); return (Q.second.slag == Slag::Tre || Q.second.slag == Slag::Berg) && FVector2D::Distance(V, Fra + E * L) < 1.8; }); Sjekk(TEXT("veien til elven er ryddet"), Bygd.Last(Bygd.Lagre())); Kameramal = FMath::Lerp(Fra, *Elv, 0.75) * R; return true; }); Vent(1.0);
	Gi("Ada", [Elv] { return *Elv; }, Jobb::Fiske, TEXT("20_dra_ada_til_elven"));
	TilDet(TEXT("Ada begynte å fiske"), 30, [Finn] { const Folk* F = Finn("Ada"); return F->plan.jobb == Jobb::Fiske && F->plan.begynt; }); Steg.Add([this] { Zoommal = 4.0; for (const Folk& F : Bygd.folk) if (F.navn == "Ada") Kameramal = FVector2D(F.x + 0.5, F.y - 0.3) * R; return Stegtid > 1.0; }); Ta(TEXT("21_fisker"));
	Steg.Add([=, this] { Zoommal = UTSIKT; Kameramal = Sted(27, 17) * R; return true; }); TilDet(TEXT("fisken kom på lager"), 100, [this] { return Bygd.Antall(FISK) >= 6; }); Ta(TEXT("22_fisk_paa_lager"));
	// den som står bak huset, vises med omriss, og 40 folk får plass i folkelisten
	Steg.Add([=, this] { int B, H; Bygd::Storrelse(Slag::Hus, B, H); const FVector2D M = Plass(Slag::Hus); const int32 X = FMath::RoundToInt(M.X - B * 0.5), Y = FMath::RoundToInt(M.Y - H * 0.5); Bygd.NyTing(Slag::Hus, X, Y, B, H); Sjekk(TEXT("huset ble satt opp"), Bygd.Last(Bygd.Lagre()));
		Folk& F = *Finn("Bo"); F.x = F.tx = X + 1; F.y = F.ty = Y - 1; F.steg = 0; F.bane.clear(); F.plan = Plan(); F.fritid = Fritid::Staa; Fart = 0; Kameramal = M * R; return true; }); Vent(1.0);
	Steg.Add([=, this] { Sjekk(TEXT("den bak huset vises med omriss"), Skjult(Vis.Find(Finn("Bo")->id)->Sted) && Bakhus > 0); return true; }); Ta(TEXT("22b_bak_huset"));
	// et hus som ville stengt veien: en stripe land med Ned på den andre siden. Rutene er røde, og boblen sier hvorfor
	TSharedRef<std::string> Spart = MakeShared<std::string>(); Steg.Add([=, this] { *Spart = Bygd.Lagre(); Bygd.Start(60, 40); for (int32 I = 0; I < 60 * 40; ++I) Bygd.vann[I] = I / 60 < 18 || I / 60 > 20; Bygd.NyTing(Slag::Baal, 18, 19); Bygd.NyTing(Slag::Lager, 21, 18, 3, 2); Bygd.NyFolk("Bo", 20, 20); Bygd.NyFolk("Ned", 38, 19); Nullstill(false); Fart = 0; Kamera = Kameramal = FVector2D(30, 19) * R; Dra = EDra::Bygg; DraSlag = Slag::Hus; return true; });
	Steg.Add([=, this] { Mus = Skjerm(30, 19.5); return Stegtid > 1.0; }); Ta(TEXT("22d_stenger_veien"));
	Steg.Add([=, this] { const FIntPoint Q = Byggested(Slag::Hus, Mus); Sjekk(TEXT("huset ville stengt veien"), Bygd.Hindring(Slag::Hus, Q.X, Q.Y) == Byggfeil::Stenger); const size_t For = Bygd.ting.size(); Slipp(); Sjekk(TEXT("huset blir ikke satt opp"), Bygd.ting.size() == For);
		for (int32 Y = 18; Y < 21; ++Y) Bygd.NyTing(Slag::Tre, 26, Y); Dra = EDra::Bygg; DraSlag = Slag::Lager; return true; }); // samme stripe med trær over: ingen kommer fram til den andre siden
	Steg.Add([=, this] { Mus = Skjerm(32, 19.5); return Stegtid > 1.0; }); Ta(TEXT("22e_ingen_vei_dit"));
	Steg.Add([=, this] { const FIntPoint Q = Byggested(Slag::Lager, Mus); const size_t For = Bygd.ting.size(); Slipp(); Sjekk(TEXT("det bygges ikke der ingen kommer fram"), Bygd.Hindring(Slag::Lager, Q.X, Q.Y) == Byggfeil::IngenVei && Bygd.ting.size() == For); const bool bLastet = Bygd.Last(*Spart); Nullstill(false); Fart = 0; Sjekk(TEXT("bygda er tilbake"), bLastet); return true; });
	Steg.Add([=, this] { bool bAlle = true; for (int32 J = 1; J < static_cast<int32>(Jobb::Antall); ++J) bAlle &= Yrke(static_cast<Jobb>(J)) != nullptr; Sjekk(TEXT("alle jobbene i reglene står i jobbpanelet"), bAlle); TSet<Jobb> Sette; for (const FYrke& Y : Yrker) Sette.Add(Y.Jobb); Sjekk(TEXT("ingen jobb har to knapper"), Sette.Num() == UE_ARRAY_COUNT(Yrker)); bAlle = Kortrad() && !Folkefelt().ContainsByPredicate([](const FFelt& F) { return F.Slag != STILLE; }); for (const Folk& F : Bygd.folk) { TilPortrett(F.id); bAlle &= KortUnder(Mus) == F.id; } Sjekk(TEXT("fire folk har hvert sitt portrett"), bAlle); return true; });
	Steg.Add([=, this] { static const char* N[] = {"Rosa", "Tor", "Edda", "Finn", "Liv", "Sam", "Una", "Jo", "Leo", "Kai", "Nils", "Mira", "Freya", "Noor", "Signe", "Yara", "Astrid", "Erik", "Omar", "Mateo"}; int32 Nr = 0;
		const FIntPoint Fra = Rute(Hjem()) - FIntPoint(21, 17); for (int32 Y = Fra.Y + 12; Y < Fra.Y + 24; ++Y) for (int32 X = Fra.X + 14; X < Fra.X + 30; ++X) if (Bygd.folk.size() < 40 && (X + Y) % 3 == 0 && Bygd.Fri(X, Y) && !Bygd.Paa(X, Y)) { const int32 Id = Bygd.NyFolk(N[Nr % 20], X, Y); if (Nr % 7) Bygd.Finn(Id)->jobb = Jobbvalg(Nr % UE_ARRAY_COUNT(Yrker)); ++Nr; }
		// tre familier med barn, og en som sulter
		for (int32 K = 0; K < 3; ++K) { Folk &A = Bygd.folk[4 + K * 4], &C = Bygd.folk[5 + K * 4]; A.partner = C.id; C.partner = A.id; for (int32 I = 0; I <= K && I < 2; ++I) { Folk& Q = Bygd.folk[6 + K * 4 + I]; Q.barn = true; Q.jobb = Jobb::Ingen; Q.alder = 3; Q.mor = A.id; Q.far = C.id; Q.figur = "barn" + std::to_string(K + I); } }
		Bygd.folk[1].sult = 800; Sjekk(TEXT("40 folk er på plass"), Bygd.folk.size() == 40 && !Kortrad()); return true; }); Vent(0.4); Ta(TEXT("22c_mange_folk"));
	const auto Midt = [this](const FBoks& K) { Mus = (K.Sted + K.Str * 0.5) * Flateskala(); };
	const auto Felt = [=, this](int32 S) { for (const FFelt& F : Folkefelt()) if (F.Slag == S) { Midt(F.Boks); Klikk(); return true; } return false; };
	const auto AlleSynes = [=, this] { int32 Feilet = 0; for (const Folk& F : Bygd.folk) { FVector2D M; if (!Portrett(F.id, M) || KortUnder(M * Flateskala()) != F.id) ++Feilet; } return Feilet == 0; };
	Steg.Add([=, this] { Sjekk(TEXT("People åpner folkelisten"), Felt(FOLK) && Apent == EPanel::Folk); Sjekk(TEXT("hvert av de 40 ansiktene kan klikkes på"), AlleSynes()); TilPortrett(Bygd.folk[20].id); return true; }); Vent(0.4); Ta(TEXT("22d_folkeliste"));
	Steg.Add([=, this]
	{
		const auto Tast = [this](const FKey& K) { InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.0f)); }; const EPanel For = Apent; Apent = EPanel::Ingen; bool bAlle = true;
		for (const auto& [K, Hva] : {TPair<FKey, EPanel>{EKeys::J, EPanel::Folk}, {EKeys::B, EPanel::Bygg}}) { Tast(K); bAlle &= Apent == Hva; Tast(K); bAlle &= Apent == EPanel::Ingen; Tast(K); Midt(Kryss(Hva == EPanel::Folk ? Folkeliste().Boks : Byggmeny())); const bool bTraff = KryssUnder(Mus); Klikk(); bAlle &= bTraff && Apent == EPanel::Ingen; }
		Sjekk(TEXT("J og B åpner og lukker, og krysset lukker"), bAlle); Apent = For; return true;
	});
	Steg.Add([=, this] { Midt(Fane(Folkeliste().Boks.Sted, 1)); Klikk(); Sjekk(TEXT("Families viser de samme folkene"), bFamilier && AlleSynes()); Mus = FVector2D(Vindu.X * 0.5, 4); return true; }); Vent(0.4); Ta(TEXT("22e_familier"));
	Steg.Add([=, this] { Midt(Fane(Folkeliste().Boks.Sted, 0)); Klikk(); const auto Bygdnaa = [this] { return Bygd.Lagre(); }; const std::string For = Bygdnaa(); const FListe L = Folkeliste(); for (double Y = 2; Y < L.Boks.Str.Y; Y += 9) for (double X = 2; X < 100; X += 14) { Mus = (L.Boks.Sted + FVector2D(X, Y)) * Flateskala(); if (FolkeknappUnder(Mus) < 0 && !KortUnder(Mus)) Klikk(); } Sjekk(TEXT("klikk i listen gjør ingenting i bygda"), Apent == EPanel::Folk && !Valgt && Bygdnaa() == For);
		const auto Tast = [this](const FKey& K) { InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.0f)); }; Tast(EKeys::Escape); Sjekk(TEXT("Esc lukker listen før menyen åpnes"), Apent == EPanel::Ingen && !bMeny); Tast(EKeys::Escape); Sjekk(TEXT("Esc en gang til åpner menyen"), bMeny); Tast(EKeys::Escape); return !bMeny; });
	// hver jobb kan gis fra listen, og listen kommer tilbake etterpå
	Steg.Add([=, this] { bool bAlle = true; const int32 Id = Bygd.folk[20].id; for (int32 I = 0; I <= UE_ARRAY_COUNT(Yrker); ++I) { TilPortrett(Id); Klikk(); bAlle &= Valgt == Id && Apent == EPanel::Ingen; Midt(Jobbknapper()[I]); Klikk(); bAlle &= !Valgt && Apent == EPanel::Folk && Bygd.Finn(Id)->jobb == Jobbvalg(I); } Sjekk(TEXT("hver jobb kan gis fra panelet"), bAlle);
		Felt(FOLK); Sjekk(TEXT("People lukker listen igjen"), Apent == EPanel::Ingen); return true; });
	Steg.Add([=, this] { const bool bA = Felt(LEDIGE); const int32 En = Valgt; Valgt = 0; const bool bB = Felt(LEDIGE); Sjekk(TEXT("Free viser en ny ledig for hvert klikk"), bA && bB && En && Valgt && En != Valgt && Bygd.Finn(En)->jobb == Jobb::Ingen && Bygd.Finn(Valgt)->jobb == Jobb::Ingen); Valgt = 0; Sjekk(TEXT("det røde feltet går til den som sulter"), Felt(NOD) && Valgt == Bygd.folk[1].id); return Stegtid > 0.0; }); Vent(0.9); Ta(TEXT("22f_sulten"));
	Steg.Add([=, this] { Valgt = 0; for (const Folk& F : Bygd.folk) if (F.jobb == Jobb::Gruve) { if (const FVis* V = Vis.Find(F.id)) Kameramal = V->Sted; Sistvist = F.id; break; } return Stegtid > 0.9; }); Steg.Add([this] { bool bFri = Vinterpanel() && Rasjonh > 0.0; const FBoks Vinteren{Vintersted(), FVector2D(VB, VH + Rasjonh)}; for (const Folk& F : Bygd.folk) { Velg(F.id, false); bFri &= !Vinteren.Treffer({Panelsted, Panelmaal()}); } Sjekk(TEXT("personkortet dekker aldri mat, ved og måltider"), bFri); Velg(Sistvist, false); return true; }); Vent(0.4); Ta(TEXT("22g_jobbpanel"));
	// ingen paneler dekker hverandre i de to vanligste størrelsene
	// personkortet: behov, venner og livshistorie
	const auto Kortvalg = [=, this](EKortslag Hva, int32 Id) { const TArray<FKortknapp> K = Kortknapper(); for (const FKortknapp& Q : K) if (Q.Slag == Hva && (Id < 0 || Q.Id == Id)) { Mus = (Q.Boks.Sted + Q.Boks.Str * 0.5) * Flateskala(); Klikk(); return true; } return false; };
	Steg.Add([=, this] { Folk& F = *Bygd.Finn(Valgt); F.behov.tall[static_cast<int32>(behov::Slag::Vask)] = behov::Prosent(20); const bool bA = Kortvalg(KORT_FANE, KORT_BEHOV) && Kortside() == KORT_BEHOV; Sjekk(TEXT("fanen Needs åpnes fra personkortet, og jobben beholdes"), bA && Bygd.Finn(Valgt)->jobb == Jobb::Gruve); Mus = FVector2D(Vindu.X * 0.5, 4); return true; }); Vent(0.4); Ta(TEXT("22o_behov"));
	Steg.Add([=, this] { const int32 A = Valgt, B = Bygd.folk[Bygd.folk[0].id == A ? 1 : 0].id; Bygd.Finn(A)->person.kjente[B].tall = 60; Bygd.Finn(A)->person.kjente[B].nivaa = person::Forhold::Venn; Kortvalg(KORT_FANE, KORT_VENNER); const bool bTil = Kortvalg(KORT_ANSIKT, B) && Valgt == B; Valgt = A; Sjekk(TEXT("et klikk på en venn åpner kortet til vennen"), bTil); Mus = FVector2D(Vindu.X * 0.5, 4); return true; }); Vent(0.4); Ta(TEXT("22p_venner"));
	Steg.Add([=, this] { Kortvalg(KORT_FANE, KORT_OM); Mus = FVector2D(Vindu.X * 0.5, 4); return true; }); Vent(0.3); Ta(TEXT("22q_om")); Steg.Add([this] { Kortfane = KORT_JOBB; return true; });
	Steg.Add([=, this] { const FVector2D For = Vindu; const int32 Hvem = Valgt; Valgt = 0; Apent = EPanel::Folk; for (const FVector2D& V : {FVector2D(1280, 720), FVector2D(1920, 1080)}) { Vindu = V; for (int32 Hva = 0; Hva < 4; ++Hva) { bFamilier = Hva == 1; TArray<FBoks> A = {{FVector2D(MARG, MARG), Venstre}, Dagsted(), {Vintersted(), FVector2D(VB, VH)}, Byggknapp(), Folkeliste().Boks}; for (int32 K = 0; K < 5; ++K) A.Insert(Verktoyknapp(K), 0); if (Hva >= 2) A.Last() = Hva == 2 ? Byggmeny() : Varemeny(); for (const FFelt& F : Folkefelt()) A.Add(F.Boks); bool bFritt = true; for (int32 I = 0; I < A.Num(); ++I) for (int32 K = 0; K < I; ++K) bFritt &= !A[I].Treffer(A[K]); Sjekk(*FString::Printf(TEXT("panelene står fritt i %.0f x %.0f, %s"), V.X, V.Y, Hva == 0 ? TEXT("jobber") : Hva == 1 ? TEXT("familier") : Hva == 2 ? TEXT("byggemenyen") : TEXT("varene")), bFritt); } }
		Vindu = For; bFamilier = false; Apent = EPanel::Ingen; Valgt = Hvem; Valgt = 0; return true; });
	// pluss gir jobben til den ledige som er best, og minus gjør den svakeste ledig
	Steg.Add([=, this]
	{
		const auto Med = [this](Jobb J) { int32 N = 0; for (const Folk& F : Bygd.folk) N += !F.barn && F.jobb == J; return N; }; int32 Best = 0; for (Folk& F : Bygd.folk) if (!F.barn && F.jobb == Jobb::Ingen) { if (!Best) Best = F.id; else F.evne[static_cast<int32>(Jobb::Gruve)] = 100; } Bygd.Finn(Best)->evne[static_cast<int32>(Jobb::Gruve)] = 180;
		Apent = EPanel::Folk; bFamilier = false; Rull = 0; const int32 For = Med(Jobb::Gruve), Ledige = Med(Jobb::Ingen); const auto Trykkpaa = [=, this](bool bPluss) { for (const FListerad& Q : Folkeliste().Rader) if (Q.Yrke >= 0 && Yrker[Q.Yrke].Jobb == Jobb::Gruve) { Midt(Trinn(Q, bPluss)); Klikk(); return; } };
		Trykkpaa(true); Sjekk(TEXT("pluss gir jobben til den ledige som er best"), Med(Jobb::Gruve) == For + 1 && Med(Jobb::Ingen) == Ledige - 1 && Bygd.Finn(Best)->jobb == Jobb::Gruve && Apent == EPanel::Folk && !Valgt);
		Trykkpaa(false); Sjekk(TEXT("minus gjør den svakeste ledig"), Med(Jobb::Gruve) == For && Med(Jobb::Ingen) == Ledige && Bygd.Finn(Best)->jobb == Jobb::Gruve); return true;
	}); Vent(0.4); Ta(TEXT("22h_pluss_og_minus"));
	// Shift og klikk i listen velger flere, og barn blir ikke med
	Steg.Add([=, this] { bTestshift = true; TArray<int32> Hvem; for (const Folk& F : Bygd.folk) if (!F.barn && F.jobb != Jobb::Fiske && Hvem.Num() < 3) { TilPortrett(F.id); Klikk(); Hvem.Add(F.id); } for (const Folk& F : Bygd.folk) if (F.barn) { TilPortrett(F.id); Klikk(); break; } Sjekk(TEXT("Shift velger flere i listen"), Flere == Hvem && Hvem.Num() == 3 && Apent == EPanel::Folk); Kortfane = KORT_VENNER; Sjekk(TEXT("med flere valgt er fanene borte, og jobbene står der"), Kortknapper().IsEmpty() && Kortside() == KORT_JOBB); Kortfane = KORT_JOBB; return true; }); Vent(0.4); Ta(TEXT("22i_flere_i_listen"));
	Steg.Add([=, this] { const TArray<int32> Hvem = Flere; bTestshift = false; int32 I = 0; while (Jobbvalg(I) != Jobb::Fiske) ++I; Midt(Jobbknapper()[I]); Klikk(); bool bAlle = Hvem.Num() == 3; for (const int32 Id : Hvem) bAlle &= Bygd.Finn(Id)->jobb == Jobb::Fiske; Sjekk(TEXT("alle de valgte får jobben"), bAlle && !Valgt && Flere.IsEmpty() && Apent == EPanel::Folk); Apent = EPanel::Ingen; Kameramal = Hjem(); return true; }); Vent(0.9);
	// med Shift dras det en firkant rundt folk
	Steg.Add([=, this] { bTestshift = true; Mus = Vindu * FVector2D(0.34, 0.36); Trykk(); return true; }); Steg.Add([=, this] { Mus = FMath::Lerp(Mus, Vindu * FVector2D(0.62, 0.66), 0.12); return Stegtid > 0.8; }); Ta(TEXT("22j_firkant"));
	Steg.Add([=, this] { const bool bDrar = Dra == EDra::Velg; Slipp(); bTestshift = false; bool bBarn = false; for (const int32 Id : Flere) bBarn |= Barn(Id); Sjekk(TEXT("firkanten velger folkene i den"), bDrar && Flere.Num() > 1 && Valgt && !bBarn); Mus = FVector2D(Vindu.X * 0.5, 4); return true; }); Vent(0.4); Ta(TEXT("22k_flere_valgt"));
	// de som står stille, samles med grunnen, og knappen hjelper
	Steg.Add([=, this]
	{
		Valgt = 0; Flere.Reset(); for (Folk& F : Bygd.folk) if (F.plan.gjor == Gjor::Ingenting && F.jobb != Jobb::Ingen) F.grunn = Grunn::Ingen; int32 Nr = 0; for (Folk& F : Bygd.folk) if (!F.barn && F.id != Bygd.folk[1].id && Nr < 3) { F.plan = Plan(); F.jobb = Nr < 2 ? Jobb::Fiske : Jobb::Hogg; F.grunn = Nr < 2 ? Grunn::IngenVann : Grunn::FulltLager; F.vare = Nr < 2 ? -1 : static_cast<int32>(VED); F.antall = Nr++ < 2 ? 0 : 1; }
		const TArray<FStille> S = Stillefolk(); Sjekk(TEXT("de som står stille, samles etter grunnen"), S.Num() == 2 && S[0].Hvem.Num() == 1 && S[1].Hvem.Num() == 2 && Felt(STILLE) && Apent == EPanel::Stille); Sjekk(TEXT("listen over dem som står stille, dekker ikke andre paneler"), !Stilleboks().Treffer({FVector2D(MARG, MARG), Venstre}) && !Stilleboks().Treffer(Byggknapp()) && !Stilleboks().Treffer({Vintersted(), FVector2D(VB, VH)}));
		Stillemeldt.Reset(); Meldinger.Reset(); for (int32 I = 0; I < 30; ++I) { Stillesett = Tid - 2.0; MeldStille(); } Sjekk(TEXT("to som står stille av samme grunn, gir én beskjed om dagen, og én alene gir ingen"), Meldinger.Num() == 1 && Meldinger[0].Tekst.Contains(TEXT("No path to the water"))); Meldinger.Reset(); return true;
	}); Vent(0.4); Ta(TEXT("22l_staar_stille"));
	Steg.Add([=, this] { const int32 Forste = Stillefolk()[1].Hvem[0]; Midt(Stilleknapp(0)); Klikk(); Sjekk(TEXT("fullt lager åpner byggemenyen på Storage"), Apent == EPanel::Bygg && Byggfane == LAGRE); Sistvist = 0; Apne(EPanel::Stille); Midt(Stilleknapp(1)); Klikk(); Sjekk(TEXT("Show viser den som står stille"), Valgt == Forste && Apent == EPanel::Ingen); Valgt = 0;
		for (Folk& F : Bygd.folk) if (F.vare == VED && F.grunn == Grunn::FulltLager) { F.vare = -1; F.antall = 0; } return true; });
	// en byggeplass viser hva som mangler, og et jorde der noe vokser, må høyreklikkes to ganger
	TSharedRef<int32> Tomta = MakeShared<int32>(-1); Steg.Add([=, this] { int B, H; Bygd::Storrelse(Slag::Hus, B, H); const FVector2D M = Plass(Slag::Hus); *Tomta = Bygd.Bygg(Slag::Hus, FMath::RoundToInt(M.X - B * 0.5), FMath::RoundToInt(M.Y - H * 0.5)); Sjekk(TEXT("tomten er satt av"), *Tomta >= 0); Kameramal = M * R; Folk& F = Bygd.folk[5]; F.plan = Plan(); F.tilTomt = *Tomta; F.vare = STEIN; F.antall = 1; return true; }); Vent(1.0);
	Steg.Add([=, this] { const Ting& T = Bygd.ting.at(*Tomta); for (int32 I = 0; I < T.b * T.h; ++I) { Mus = Skjerm(T.x + I % T.b + 0.5, T.y + I / T.b + 0.5); if (!FolkUnder(Mus) && !PaaFlate(Mus)) break; } Klikk(); Sjekk(TEXT("byggeplassen åpner panelet sitt"), Apent == EPanel::Plass && Plassvalgt == *Tomta && Paavei(T).Num() == 1); return true; }); Vent(0.4); Ta(TEXT("22m_byggeplass"));
	Steg.Add([=, this] { Folk& F = Bygd.folk[5]; F.tilTomt = -1; F.vare = -1; F.antall = 0; Midt(Plassknapp()); Klikk(); Sjekk(TEXT("Remove tar bort tomten"), !Bygd.ting.count(*Tomta) && Apent == EPanel::Ingen); const FVector2D M = Plass(Slag::Aaker); *Tomta = Bygd.Bygg(Slag::Aaker, FMath::FloorToInt(M.X), FMath::FloorToInt(M.Y)); if (*Tomta < 0) { Sjekk(TEXT("jordet er satt av"), false); return true; } Ting& T = Bygd.ting.at(*Tomta); T.saadd = 1; T.mengde = Bygd::Moden(); Kameramal = M * R; return true; }); Vent(1.0);
	const auto Hoyreklikk = [this] { InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::RightMouseButton, IE_Pressed, 1.0f)); };
	Steg.Add([=, this] { const auto I = Bygd.ting.find(*Tomta); if (I == Bygd.ting.end()) return true; Mus = Skjerm(I->second.x + 0.5, I->second.y + 0.5); Hoyreklikk(); Sjekk(TEXT("ett høyreklikk fjerner ikke det som vokser"), Bygd.ting.count(*Tomta) == 1 && Fjernes == *Tomta); return true; }); Vent(0.3); Ta(TEXT("22n_trygg_fjerning"));
	Steg.Add([=, this] { if (!Bygd.ting.count(*Tomta)) return true; Bygd.ting.at(*Tomta).saadd = 0; const Ting T = Bygd.ting.at(*Tomta); const FVector2D For = Kamera; Mus = (Byggknapp().Sted + Byggknapp().Str * 0.5) * Flateskala(); Kamera += FVector2D(T.x + 0.5, T.y + 0.5) * R - TilVerden(Mus); const bool bBak = Rute(TilVerden(Mus)) == FIntPoint(T.x, T.y); Hoyreklikk(); Sjekk(TEXT("høyreklikk på en knapp fjerner ikke jordet bak"), bBak && Bygd.ting.count(*Tomta) == 1); Kamera = For; if (Ting* Q = Bygd.ting.count(*Tomta) ? &Bygd.ting.at(*Tomta) : nullptr) { Q->saadd = 1; Q->mengde = Bygd::Moden(); } Mus = Skjerm(T.x + 0.5, T.y + 0.5); return true; });
	Steg.Add([=, this] { Hoyreklikk(); Sjekk(TEXT("et høyreklikk til fjerner det"), !Bygd.ting.count(*Tomta)); for (int32 I = 0; I < 4; ++I) Bygd.GiJobb(Bygd.folk[I].id, Jobb::Ingen); return true; });
	// blir listen for høy, rulles den, og alle kan fortsatt nås
	Steg.Add([=, this] { Bygd.folk[0].kulde = 0; const size_t Antall = Bygd.folk.size(); for (int32 I = 0; I < 160; ++I) { Folk F = Bygd.folk[20]; F.id = 100000 + I; F.partner = 100000 + (I ^ 1); F.barn = false; Bygd.folk.push_back(F); } Apent = EPanel::Folk; bFamilier = true; Rull = 0; TSet<int32> Sett; const double Maks = Folkeliste().Maks; for (;;) { for (const FListerad& Q : Folkeliste().Rader) Sett.Append(Q.Hvem); if (Rull >= Maks) break; Mus = (Folkeliste().Boks.Sted + FVector2D(20, 60)) * Flateskala(); const double Z = Zoommal, Foer = Rull; InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseScrollDown, IE_Pressed, 1.0f)); if (Rull <= Foer || Z != Zoommal) break; } Sjekk(TEXT("en lang liste kan rulles til alle er vist"), Maks > 0 && Sett.Num() == 200); Bygd.folk.resize(Antall); Apent = EPanel::Ingen; bFamilier = false; Rull = 0; return true; });
	Steg.Add([=, this] { Bygd.folk.resize(4); Valgt = 0; Fart = 1; Mus = FVector2D(Vindu.X * 0.5, 4); Kameramal = Sted(27, 17) * R; return Stegtid > 1.0; });
	Steg.Add([this] { if (!bMeny) Meny->Apne(FMeny::ESide::Pause); return Stegtid > 0.3; }); Ta(TEXT("23_meny"));
	Steg.Add([=, this] { Mus = (Kortsted(1) + FVector2D(KB, KH) * 0.5) * Flateskala(); Trykk(); return true; }); Steg.Add([=, this] { Mus = FMath::Lerp(Mus, Skjerm(Sted(27.5, 14.5).X, Sted(27.5, 14.5).Y), 0.12); return Stegtid > 0.8; }); Ta(TEXT("24_drar_mens_menyen_er_oppe"));
	Steg.Add([=, this] { Mus = Skjerm(Sted(27.5, 14.5).X, Sted(27.5, 14.5).Y); Slipp(); Sjekk(TEXT("menyen stopper at folk får oppgaver"), Finn("Bo")->jobb == Jobb::Ingen); Meny->Lukk(); return true; });
	Steg.Add([=, this] { const int32 Id = Bygd.Bygg(Slag::Aaker, static_cast<int32>(Sted(20, 20).X), static_cast<int32>(Sted(20, 20).Y)); Mus = Skjerm(Sted(20.5, 20.5).X, Sted(20.5, 20.5).Y); Meny->Apne(FMeny::ESide::Pause); InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::RightMouseButton, IE_Pressed, 1.0f)); Sjekk(TEXT("menyen stopper høyreklikk som fjerner jorder"), Id >= 0 && Bygd.ting.count(Id) > 0); Meny->Lukk(); return true; });
}
