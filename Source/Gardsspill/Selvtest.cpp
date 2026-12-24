// Spiller åpningen med en liksommus: klikker på folk og drar bygninger slik en spiller gjør, og tar bilder. Kjøres med -Selvtest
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

void ASkog::Sjekk(const TCHAR* Navn, bool bOk) { if (!bOk) ++Feil; UE_LOG(LogTemp, Display, TEXT("SELVTEST %s %s"), bOk ? TEXT("OK") : TEXT("FEIL"), Navn); }
void ASkog::Bilde(const TCHAR* Navn) { FScreenshotRequest::RequestScreenshot(Bildemappe / Navn + TEXT(".png"), true, false); Testpause = 0.35; }

void ASkog::LagTest()
{
	if (!FParse::Value(FCommandLine::Get(), TEXT("Bildemappe="), Bildemappe)) Bildemappe = FPaths::ProjectSavedDir() / TEXT("Bilder");
	if (FParse::Param(FCommandLine::Get(), TEXT("Utvikler"))) { Utvikler->LagTest(); return; }
	if (FParse::Param(FCommandLine::Get(), TEXT("Forside"))) { Meny->LagTest(); return; }
	const auto Skjerm = [this](double X, double Y) { return (FVector2D(X, Y) * R - Kamera) * Zoom + Vindu * 0.5; };
	const auto Finn = [this](const char* N) -> Folk* { for (Folk& F : Bygd.folk) if (F.navn == N) return &F; return nullptr; };
	const auto Naer = [this](Slag S, FVector2D Til) -> const Ting* { const Ting* Best = nullptr; double D = 1e9; for (auto& [Id, T] : Bygd.ting) { const double A = FVector2D::Distance(FVector2D(T.x, T.y), Til); if (T.slag == S && A < D) { D = A; Best = &T; } } return Best; };
	// steder ved startstedet, regnet fra bålet. Tallene er som i den gamle dalen, der bålet sto på 21, 17
	const auto Sted = [this](double X, double Y) { const FIntPoint B = Rute(Hjem()); return FVector2D(X + B.X - 21, Y + B.Y - 17); };
	const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); };
	const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	// klikker på kortet til en person, og så rett på en ting i verden
	const auto Klikk = [this] { Trykk(); Slipp(); };
	// portrettet nederst, eller ansiktet i folkelisten når bygda er stor
	const auto TilPortrett = [this](int32 Id) { if (!Kortrad() && Apent != EPanel::Folk) Folkeknapp(FOLK); FVector2D M(-1, -1); const bool bFant = Portrett(Id, M); Mus = M * Flateskala(); return bFant; };
	const auto Kort = [=, this](const char* N) { Steg.Add([=, this] { TilPortrett(Finn(N)->id); Klikk(); Sjekk(*FString::Printf(TEXT("panelet til %s er åpent"), UTF8_TO_TCHAR(N)), Valgt == Finn(N)->id); return true; }); };
	const auto Gi = [=, this](const char* N, TFunction<FVector2D()> Hvor, Jobb J, const TCHAR* Bildenavn)
	{
		Kort(N);
		Steg.Add([=, this] { const FVector2D M = Hvor(); Mus = FMath::Lerp(Mus, Skjerm(M.X, M.Y), 0.12); return Stegtid > 0.8; });
		if (Bildenavn) Ta(Bildenavn);
		Steg.Add([=, this] { const FVector2D M = Hvor(); Mus = Skjerm(M.X, M.Y); Klikk(); Sjekk(*FString::Printf(TEXT("%s fikk oppgaven %s ved klikk i verden"), UTF8_TO_TCHAR(N), UTF8_TO_TCHAR(Bygd::Tekst(J))), Finn(N)->jobb == J && !Valgt); Mus = FVector2D(Vindu.X * 0.5, 4); return true; });
	};
	// velger jobben fra ikonene i panelet
	const auto GiIkon = [=, this](const char* N, Jobb J, const TCHAR* Bildenavn)
	{
		Kort(N);
		Steg.Add([=, this] { int32 I = 0; while (Jobbvalg(I) != J) ++I; const FBoks K = Jobbknapper()[I]; Mus = FMath::Lerp(Mus, (K.Sted + K.Str * 0.5) * Flateskala(), 0.12); return Stegtid > 0.8; });
		if (Bildenavn) Ta(Bildenavn);
		Steg.Add([=, this] { Klikk(); Sjekk(*FString::Printf(TEXT("%s fikk oppgaven %s fra panelet"), UTF8_TO_TCHAR(N), UTF8_TO_TCHAR(Bygd::Tekst(J))), Finn(N)->jobb == J && !Valgt); Mus = FVector2D(Vindu.X * 0.5, 4); return true; });
	};
	// nærmeste åpne sted til bygget, så testen ikke avhenger av hvor trærne vokser
	const auto Plass = [=, this](Slag S) { int B, H; Bygd::Storrelse(S, B, H); FVector2D Best(0, 0); double D = 1e9; const FIntPoint C = Rute(Hjem()); for (int32 Y = C.Y - 24; Y < C.Y + 24; ++Y) for (int32 X = C.X - 32; X < C.X + 32; ++X) { const FVector2D M(X + B * 0.5, Y + H * 0.5); const double A = FVector2D::Distance(M, Sted(25, 17)) + (FMath::Abs(M.X - C.X - 0.5) < 3.6 && FMath::Abs(M.Y - C.Y - 0.5) < 2.6 ? 20.0 : 0.0); bool bTrangt = false; for (const int Id : Bygd.Alle(Slag::Hus)) { const Ting& T = Bygd.ting.at(Id); if (FMath::Abs(T.x - X) < 5 && FMath::Abs(T.y - Y) < 6) bTrangt = true; } // luft mellom husene
		if (A < D && !bTrangt && Bygd.KanBygge(S, X, Y)) { D = A; Best = M; } } return Best; };
	TSharedRef<FVector2D> Hus = MakeShared<FVector2D>(0, 0);
	const auto Peker = [this](const FBoks& K) { Mus = (K.Sted + K.Str * 0.5) * Flateskala(); };
	const auto Tilbygg = [=, this](Slag S) { if (Apent != EPanel::Bygg) { Peker(Byggknapp()); Klikk(); } int32 I = 0; while (Byggverk[I].Slag != S) ++I; Peker(Byggboks(BYGGFANE + Byggverk[I].Fane)); Klikk(); Peker(Byggboks(BYGGVERK + I)); return ByggUnder(Mus) == BYGGVERK + I; }; // åpner menyen på riktig fane, og peker på bygningen
	const auto Sett = [=, this](Slag S, TFunction<FVector2D()> Finnsted, const TCHAR* Bildenavn)
	{
		Steg.Add([=, this] { *Hus = Finnsted(); return true; });
		Steg.Add([=, this] { Sjekk(TEXT("bygningen ligger i byggemenyen"), Tilbygg(S)); Trykk(); return true; });
		Steg.Add([=, this] { Mus = FMath::Lerp(Mus, Skjerm(Hus->X, Hus->Y), 0.12); return Stegtid > 0.8; });
		if (Bildenavn) Ta(Bildenavn);
		Steg.Add([=, this] { const size_t For = Bygd.ting.size(); Mus = Skjerm(Hus->X, Hus->Y); Slipp(); Sjekk(*FString::Printf(TEXT("byggverk %d kom på plass"), static_cast<int32>(S)), Bygd.ting.size() > For); Mus = FVector2D(Vindu.X * 0.5, 4); return true; });
	};
	// et døgn går på sju og et halvt sekund, uansett hvor langt det er i spillet
	const auto TilDet = [=, this](const TCHAR* Navn, double Maks, TFunction<bool()> Ferdig) { Steg.Add([=, this] { Fart = 24 * DOGN / 1800; if (Ferdig()) { Sjekk(Navn, true); Fart = 1; return true; } if (Stegtid > Maks) { Sjekk(Navn, false); Fart = 1; return true; } return false; }); };
	// å dra med musa stopper der landet slutter, uansett hvor lenge man drar og hvor langt ute man er
	const auto DraUt = [=, this](const TCHAR* Nr)
	{
		for (const double Z : {4.0, 1.0}) for (const FVector2D Vei : {FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1)})
		{
			Steg.Add([this, Z] { Zoommal = Z; Kameramal = Hjem(); Dra = EDra::Ingen; return Stegtid > 1.0; });
			Steg.Add([this, Z, Vei] { Dra = EDra::Kart; Dragsted = Mus + Vei * 400.0; if (Stegtid < 1.5) return false; Dra = EDra::Ingen; const FVector2D A = TilVerden(FVector2D::ZeroVector), C = TilVerden(Vindu); Sjekk(*FString::Printf(TEXT("man kan ikke dra ut av kartet, retning %.0f %.0f, zoom %.0f"), Vei.X, Vei.Y, Z), SerKjent(Kamera, Zoom * 0.95) && A.X >= -KANT * R - 0.01 && A.Y >= -KANT * R - 0.01 && C.X <= (Bygd.B + KANT) * R + 0.01 && C.Y <= (Bygd.H + KANT) * R + 0.01); return true; });
			if (Vei.X > 0.0) Ta(*(FString(Nr) + (Z > 1.0 ? TEXT("b_dratt_naer") : TEXT("c_dratt_langt_ute"))));
		}
	};

	const auto Naermere = [this](TFunction<bool(const Folk&)> Hvem) { Steg.Add([this, Hvem] { for (const Folk& F : Bygd.folk) if (Hvem(F)) if (const FVis* V = Vis.Find(F.id)) { Kameramal = V->Sted - FVector2D(0, 20); break; } Zoommal = 4.0; return Stegtid > 0.9; }); };

	// alle biomene på det samme stedet: bakken byttes ut under trærne, og så tilbake
	const auto Biomer = [=, this](const TCHAR* Fornavn)
	{
		TSharedRef<Flis<uint8_t>> Spart = MakeShared<Flis<uint8_t>>(); Steg.Add([=, this] { *Spart = Bygd.biom; Zoommal = UTSIKT; Kameramal = Hjem() + FVector2D(13, 4) * R; return true; });
		for (int32 I = 0; I < ALLE_BIOMER; ++I) { Steg.Add([this, I] { for (int32 Y = Kjentland.Min.Y; Y < Kjentland.Max.Y; ++Y) for (int32 X = Kjentland.Min.X; X < Kjentland.Max.X; ++X) Bygd.biom[static_cast<size_t>(Y) * Bygd.B + X] = static_cast<uint8_t>(I); return Stegtid > 0.6; }); Ta(*FString::Printf(TEXT("%s_biom_%02d"), Fornavn, I)); }
		Steg.Add([=, this] { Bygd.biom = *Spart; Kameramal = Hjem(); return Stegtid > 0.6; });
	};
	if (FParse::Param(FCommandLine::Get(), TEXT("Pek")))
	{
		// boksen over hver hytte, tom og med folk, og merkene for hvert av de seks målene. Tiden står, så ingen går fra stedet
		TSharedRef<int32> Hytta = MakeShared<int32>(-1); const auto Bort = [this] { Mus = FVector2D(Vindu.X * 0.5, Vindu.Y * 0.6); };
		Steg.Add([this] { Start = 0.0; Fart = 0; return true; });
		for (const Slag S : {Slag::Sankerhytte, Slag::Skogvokterhytte})
		{
			const bool bSank = S == Slag::Sankerhytte; const FString N = bSank ? TEXT("sankerhytta") : TEXT("skogvokterhytta");
			Steg.Add([=, this] { int B, H; Bygd::Storrelse(S, B, H); const FVector2D M = Plass(S); *Hytta = Bygd.NyTing(S, FMath::RoundToInt(M.X - B * 0.5), FMath::RoundToInt(M.Y - H * 0.5), B, H); Kameramal = M * R; Valgt = 0; return true; }); Vent(1.5);
			const auto Pek = [=, this] { const Ting& T = Bygd.ting.at(*Hytta); for (int32 I = 0; I < T.b * T.h; ++I) { Mus = Skjerm(T.x + I % T.b + 0.5, T.y + I / T.b + 0.5); if (!FolkUnder(Mus)) break; } };
			Steg.Add([=, this] { if (Stegtid < 0.1) Pek(); return Stegtid > 0.8; });
			Steg.Add([=, this] { const Arbeidsplass* A = Bygd::Plassen(S); Sjekk(*(TEXT("boksen sier at ingen jobber i ") + N), Peketittel == UTF8_TO_TCHAR(A->navn) && Pekelinjer.Num() == 2 && Pekelinjer[0].Tekst == TEXT("Nobody works here yet") && Pekelinjer[1].Tekst == FString::Printf(TEXT("Room for %d more"), A->folk)); return true; }); Ta(bSank ? TEXT("p1_sanker_tom") : TEXT("p3_skogvokter_tom"));
			Steg.Add([=, this] { const Ting T = Bygd.ting.at(*Hytta); const char* Hvem = bSank ? "Ida" : "Bo"; const bool bGitt = Bygd.GiOppgave(Finn(Hvem)->id, T.x, T.y); Peketing = 0; Peketid = 0.0; Mus = FVector2D(-1, -1); Sjekk(*(TEXT("det gikk an å gi jobb i ") + N), bGitt && Bygd.Arbeidere(*Hytta).size() == 1); return true; }); Vent(0.3);
			Steg.Add([=, this] { if (Stegtid < 0.1 || Mus.X < 0.0) Pek(); return Stegtid > 0.8; }); // et tregt bilde kan hoppe over den første tidelen
			Steg.Add([=, this] { Sjekk(*(TEXT("boksen sier hvem som jobber i ") + N), Pekelinjer.Num() >= 1 && Pekelinjer[0].Tekst == (bSank ? TEXT("Ida works here") : TEXT("Bo works here"))); return true; }); Ta(bSank ? TEXT("p2_sanker_folk") : TEXT("p4_skogvokter_folk"));
		}
		for (int32 M = 0; M < 6; ++M)
		{
			Steg.Add([=, this] { for (Folk& F : Bygd.folk) F.jobb = Jobb::Ingen; if (M == 2) for (int32 I = 0; I < 6; ++I) Bygd.Bygg(Slag::Aaker, static_cast<int32>(Sted(16, 20).X) + I % 3, static_cast<int32>(Sted(16, 20).Y) + I / 3); Valgt = 0; Apent = EPanel::Ingen; Kameramal = Hjem(); Bort(); Bygd.maalnr = M; Visermal = M; return true; }); Vent(1.2);
			Steg.Add([=, this] { TArray<FMerke> Ut; Malmerker(Ut); const int32 Antall = M == 1 || M == 4 ? 1 : 2; Sjekk(*FString::Printf(TEXT("mål %d har %d merker"), M, Antall), Bygd.maalnr == M && Visermal == M && Ut.Num() == Antall); for (const FMerke& Q : Ut) UE_LOG(LogTemp, Display, TEXT("SELVTEST merke mål %d nr %d: %.0f, %.0f av %.0f"), M, Q.Nr, Q.Sted.X, Q.Sted.Y, Flatebredde()); return true; }); Ta(*FString::Printf(TEXT("m%d_maal"), M));
			// byggemålene har ett merke for hvert steg: knappen, fanen og bygningen
			if (M == 1 || M == 4) { Steg.Add([=, this] { Apne(EPanel::Bygg); Byggfane = Byggverk[0].Fane; for (const FByggverk& V : Byggverk) if (V.Slag == (M == 1 ? Slag::Aaker : Slag::Hus)) Byggfane = V.Fane; return Stegtid > 0.5; }); Steg.Add([=, this] { TArray<FMerke> Ut; Malmerker(Ut); Sjekk(*FString::Printf(TEXT("mål %d peker på bygningen i menyen"), M), Ut.Num() == 1 && Ut[0].Nr == 3); return true; }); Ta(*FString::Printf(TEXT("m%d_meny"), M)); }
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("Husbygg")))
	{
		// panelet for å bygge ut hus. Tiden står, og arbeidet gjøres ferdig med en gang av testen
		using husbygg::Del; TSharedRef<int32> Husnr = MakeShared<int32>(-1); const auto H = [=, this]() -> husbygg::Hus& { return Bygd.hus.at(*Husnr); };
		const auto Utvid = [=, this](Del D) { if (!Bygd.ByggUt(*Husnr, D)) return false; husbygg::Bygg(H(), H().igjen, Bygd.Dag()); return H().bygger == Del::Ingen; };
		const auto Trykk1 = [=, this](int32 Nr) { FHusdata D; if (!Huset(D)) return false; for (const FHusknapp& K : Husknapper(D)) if (K.Nr == Nr) { Peker(K.Boks); const bool bTraff = HusUnder(Mus) == Nr; Klikk(); return bTraff; } return false; };
		const auto Bort = [this] { Mus = FVector2D(Vindu.X * 0.3, Vindu.Y * 0.8); };
		const auto Paahus = [=, this] { const Ting& T = Bygd.ting.at(*Husnr); for (int32 I = 0; I < T.b * T.h; ++I) { Mus = Skjerm(T.x + I % T.b + 0.5, T.y + I / T.b + 0.5); if (!FolkUnder(Mus) && !PaaFlate(Mus)) break; } };
		const auto Ryddig = [this] { FHusdata D; if (!Huset(D)) return false; const TArray<FHusknapp> K = Husknapper(D); for (int32 I = 0; I < K.Num(); ++I) { if (!Husboks().Treffer(K[I].Boks) || K[I].Boks.Str.Y < 18.0) return false; for (int32 J = 0; J < I; ++J) if (K[I].Boks.Treffer(K[J].Boks)) return false; } return true; };
		Steg.Add([=, this] { Start = 0.0; Fart = 0; int B, Y; Bygd::Storrelse(Slag::Hus, B, Y); const FVector2D M = Plass(Slag::Hus); *Husnr = Bygd.NyTing(Slag::Hus, FMath::RoundToInt(M.X - B * 0.5), FMath::RoundToInt(M.Y - Y * 0.5), B, Y); Kameramal = M * R; Bygd.GiJobb(Bygd.folk[0].id, Jobb::Bygg); Valgt = 0; Apent = EPanel::Ingen; Bort(); return true; }); Vent(1.5);
		Steg.Add([=, this] { Paahus(); Klikk(); Sjekk(TEXT("et klikk på huset åpner panelet"), Apent == EPanel::Hus && Husid == *Husnr && Ryddig()); Bort(); return true; }); Vent(1.0); Ta(TEXT("h1_huset"));
		Steg.Add([=, this] { FHusdata D; Huset(D); const FBoks F = Husfelt(D, D.bVenstre ? Del::RomVenstre : Del::Etasje); Peker(F); const Del Q = HusfeltUnder(Mus); Klikk(); FHusdata E; Sjekk(TEXT("plusset ved huset velger det samme som raden, og bygger ikke med en gang"), Q != Del::Ingen && Huset(E) && Husvalgt(E) == Q && E.Hus.bygger == Del::Ingen); return true; }); Vent(0.2); Ta(TEXT("h2_felt"));
		Steg.Add([=, this] { const Del Q = Husdel; const bool bTraff = Trykk1(HUSBYGG); Sjekk(TEXT("den grønne knappen starter arbeidet"), bTraff && H().bygger == Q && Ryddig()); { Ting& T = Bygd.ting.at(*Husnr); T.varer[VED] = 20; T.varer[STEIN] = 3; } H().igjen = H().igjen * 6 / 10; Bort(); return true; }); Vent(0.2); Ta(TEXT("h3_bygges"));
		Steg.Add([=, this] { Sjekk(TEXT("Stop work avbryter"), Trykk1(HUSBYGG) && H().bygger == Del::Ingen); H().slitt = 800; Bort(); return true; }); Vent(0.2);
		Steg.Add([=, this] { FHusdata D; Huset(D); Sjekk(TEXT("er taket lekk, kommer reparasjon først"), Husrader(D).Num() == 3 && Husvalgt(D) == Del::Reparasjon && Ryddig()); return true; }); Ta(TEXT("h4_lekk"));
		Steg.Add([=, this] { const bool bTraff = Trykk1(HUSFANEN + HUSVEGGER); FHusdata D; Huset(D); Sjekk(TEXT("veggene har sin egen fane"), bTraff && Husrader(D).Num() == 2 && Ryddig()); Bort(); return true; }); Vent(0.2); Ta(TEXT("h5_vegger"));
		Steg.Add([=, this] { const bool bTraff = Trykk1(HUSFANEN + HUSTAK) && Trykk1(HUSTAKET + 4) && Trykk1(HUSDOREN + 1); Sjekk(TEXT("tak og dør får ny farge"), bTraff && H().tak == husbygg::Tak::Lilla && H().dor == husbygg::Dor::Rod && Ryddig()); return true; }); Vent(0.2); Ta(TEXT("h6_farger"));
		Steg.Add([=, this] { const bool bTraff = Trykk1(HUSFANEN + HUSPYNT) && Trykk1(HUSPYNTEN) && Trykk1(HUSPYNTEN + 3); Sjekk(TEXT("pynt slås av og på"), bTraff && H().pynt == husbygg::BLOMSTER && H().speilvendt && Trykk1(HUSPYNTEN) && H().pynt == 0 && Ryddig()); Bort(); return true; }); Vent(0.2); Ta(TEXT("h7_pynt"));
		// hver utbygging skal synes på huset, og alt av huset kan klikkes på
		Steg.Add([=, this] { H().slitt = 0; H().pynt = 0; H().speilvendt = false; Apent = EPanel::Ingen; Bort(); return true; }); Vent(0.6); Ta(TEXT("h8a_lite_hus"));
		for (const auto& [D, Bilde] : {TPair<Del, const TCHAR*>{Del::Etasje, TEXT("h8b_etasje")}, {Del::RomHoyre, TEXT("h8c_rom_hoyre")}, {Del::RomVenstre, TEXT("h8d_rom_venstre")}, {Del::Stein, TEXT("h8e_stein")}})
		{
			Steg.Add([=, this] { const FVector2D For = Husfot(Bygd.ting.at(*Husnr)); const bool bFerdig = Utvid(D); const FVector2D Fot = Husfot(Bygd.ting.at(*Husnr)); Sjekk(*FString::Printf(TEXT("%s: huset blir stående der det sto"), Bilde), bFerdig && Fot.Equals(For)); Kameramal = Fot - FVector2D(0, 60); Bort(); return true; }); Vent(0.9); Ta(Bilde);
		}
		Steg.Add([=, this] { const FVector2D F = Husfot(Bygd.ting.at(*Husnr)); bool bAlle = true; for (const FVector2D& V : {FVector2D(0, -190), FVector2D(-125, -30), FVector2D(125, -30), FVector2D(0, -20)}) bAlle &= BoligUnder(FraVerden(F + V) * Flateskala()) == *Husnr; Sjekk(TEXT("taket og begge rommene hører til huset"), bAlle && !BoligUnder(FraVerden(F + FVector2D(0, 20)) * Flateskala())); return true; });
		Steg.Add([=, this] { Paahus(); Klikk(); Husfane = 0; FHusdata D; const bool bApen = Huset(D); Sjekk(TEXT("er alt bygget, er det ingen grønn knapp"), bApen && Husrader(D).IsEmpty() && Husvalgt(D) == Del::Ingen && Husknapper(D).Num() == 4); return true; }); Vent(0.2); Ta(TEXT("h8_ferdig"));
		Steg.Add([=, this] { Sjekk(TEXT("krysset lukker huspanelet"), Trykk1(HUSLUKK) && Apent == EPanel::Ingen); return true; });
		Steg.Add([this] { Meldinger.Reset(); Bygd.hendelser.clear(); const Ting& T = Bygd.ting.at(Bygd.Alle(Slag::Hus).front()); for (const Hendelse::Slag Hva : {Hendelse::Slitt, Hendelse::Lekk, Hendelse::Utbygd}) { Hendelse E; E.slag = Hva; E.x = T.x + T.b / 2; E.y = T.y + T.h; Bygd.hendelser.push_back(E); } LesHendelser(); Sjekk(TEXT("slitt, lekk og utbygd får hver sin beskjed"), Meldinger.Num() == 3); return true; }); Vent(0.4); Ta(TEXT("h9_beskjeder"));
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("Rasjon")))
	{
		// matrasjonene midt på vinteren, med for lite mat. Tiden står. Til slutt beskjedene om liv og død
		const auto Mat = [this](int32 N) { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Lager) { T.varer[FISK] = 0; T.varer[KAAL] = N; N = 0; } };
		const auto Paa = [=, this](rasjon::Porsjon V) { const int32 I = Rasjonrader.Find(V); if (I < 0) return false; Peker(Rasjonboks(I)); return RasjonUnder(Mus) == I; };
		Steg.Add([=, this] { Start = 0.0; Fart = 0; Bygd.tikk = 3 * AARSDAGER * DOGN + 400; Mat(400); Apent = EPanel::Forraad; Kameramal = Hjem(); return Stegtid > 0.5; });
		Steg.Add([=, this] { Sjekk(TEXT("med nok mat er det ingenting å velge"), Vinterpanel() && Rasjonh == 0.0 && Rasjonrader.IsEmpty()); Mat(30); Meldinger.Reset(); return true; }); Vent(0.3);
		Steg.Add([this] { Sjekk(TEXT("er det for lite mat, kan man velge, og det kommer én beskjed"), Rasjonrader.Num() == 2 && Rasjonh > 0.0 && Meldinger.Num() == 1); Mus = FVector2D(Vindu.X * 0.5, Vindu.Y * 0.6); return true; }); Ta(TEXT("r1_velg"));
		Steg.Add([=, this] { Bygd.folk[3].barn = true; return Stegtid > 0.2; });
		Steg.Add([=, this] { Sjekk(TEXT("med barn i bygda kan barna få først"), Rasjonrader.Num() == 3 && Paa(rasjon::Porsjon::Halv)); return true; }); Vent(0.2); Ta(TEXT("r2_hjelp"));
		Steg.Add([=, this] { const int32 For = static_cast<int32>(Bygd.ting.size()); Paa(rasjon::Porsjon::Halv); Klikk(); Sjekk(TEXT("et klikk velger halv porsjon, og panelet blir stående"), Bygd.porsjon.valg == rasjon::Porsjon::Halv && Apent == EPanel::Forraad && static_cast<int32>(Bygd.ting.size()) == For); Paa(rasjon::Porsjon::Full); Klikk(); Sjekk(TEXT("valget kan ikke endres igjen samme dag"), Bygd.porsjon.valg == rasjon::Porsjon::Halv); Mus = FVector2D(Vindu.X * 0.5, Vindu.Y * 0.6); return true; }); Vent(0.2); Ta(TEXT("r3_valgt"));
		Steg.Add([=, this] { Mat(400); return Stegtid > 0.3; }); Steg.Add([=, this] { Sjekk(TEXT("det sies fra når det er nok igjen"), rasjon::Raadet(Bygd.porsjon, Matbygd) == rasjon::Raad::Nok && Rasjonh > 0.0); return true; }); Ta(TEXT("r4_nok"));
		Steg.Add([this] { Bygd.tikk += DOGN; return true; }); Vent(0.2); Steg.Add([=, this] { Paa(rasjon::Porsjon::Full); Klikk(); Sjekk(TEXT("neste dag kan man gå tilbake til full porsjon"), Bygd.porsjon.valg == rasjon::Porsjon::Full); return true; }); Vent(0.2);
		Steg.Add([this] { Sjekk(TEXT("er det nok mat, er valget borte"), Rasjonh == 0.0 && Rasjonrader.IsEmpty()); return true; });
		Steg.Add([this] { for (const Vanskelighet V : {Vanskelighet::Rolig, Vanskelighet::Hard}) { Bygd.vanskelighet = V; Bygd.tikk = (4 * AARSDAGER - Bygd.Vinterdager()) * DOGN + 400; const bool bHele = Bygd.Tid() == Aarstid::Vinter && VinterIgjen() == Bygd.Vinterdager() && Forraad().Dager == Bygd.Vinterdager(); Sjekk(TEXT("hele vinteren telles, også når den er kort eller lang"), bHele); } return true; });
		Steg.Add([this] { Apent = EPanel::Ingen; Meldinger.Reset(); Bygd.hendelser.clear(); const Hendelse::Slag Slagene[] = {Hendelse::Nytt, Hendelse::Varsel, Hendelse::Dod}; const char* Ord[] = {"Ada takes care of Leo", "Bo is starving and may die soon", "Ned died of old age"}; for (int32 I = 0; I < 3; ++I) { Hendelse H; H.slag = Slagene[I]; H.tekst = Ord[I]; Bygd.hendelser.push_back(H); }
			LesHendelser(); bool bAlle = Meldinger.Num() == 3; for (const char* O : Ord) bAlle &= Meldinger.ContainsByPredicate([O](const FMelding& M) { return M.Tekst == UTF8_TO_TCHAR(O); }); Sjekk(TEXT("varsler, dødsfall og ny verge får hver sin beskjed"), bAlle); return true; }); Vent(0.6); Ta(TEXT("r5_liv_og_dod"));
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("Familie")))
	{
		// to blir et par, får barn, og barnet blir voksent. Reglene gjør alt selv, testen gir bare hus, mat og ved, og lar tiden gå
		TSharedRef<int32> Barnet = MakeShared<int32>(0);
		const auto Fyll = [this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Lager) { if (T.varer[KAAL] < 90) Bygd.GiVarer(Id, KAAL, 50); if (T.varer[VED] < 60) Bygd.GiVarer(Id, VED, 60); break; } };
		Steg.Add([=, this] { Start = 0.0; for (int32 I = 0; I < 3; ++I) { int B, H; Bygd::Storrelse(Slag::Hus, B, H); const FVector2D M = Plass(Slag::Hus); Bygd.NyTing(Slag::Hus, FMath::RoundToInt(M.X - B * 0.5), FMath::RoundToInt(M.Y - H * 0.5), B, H); }
			Fyll(); Folk *A = Finn("Ida"), *B = Finn("Bo"); if (A->id > B->id) Swap(A, B); A->kjent[B->id] = {familie::PAR_KJENT - 1, 0}; Sjekk(TEXT("familieprøven er stilt opp"), Bygd.Last(Bygd.Lagre())); Kameramal = Hjem(); return true; }); Vent(1.0);
		TilDet(TEXT("to ble et par"), 60, [this] { return Skjedd.Contains(Hendelse::Par); }); Vent(0.4); Ta(TEXT("40_par"));
		Steg.Add([this] { Sjekk(TEXT("det meldes hvem som er par"), Meldinger.ContainsByPredicate([](const FMelding& M) { return M.Tekst.Contains(TEXT(" are a couple now")); })); return true; });
		TilDet(TEXT("dag etter paret"), 20, [this] { const int32 T = Bygd.tikk % DOGN; return T > 300 && T < 900; });
		Steg.Add([=, this] { for (const Folk& F : Bygd.folk) if (F.partner >= 0) { Velg(F.id, true); break; } return true; }); Vent(0.5); Ta(TEXT("41_par_panel")); Steg.Add([this] { Valgt = 0; return true; });
		TilDet(TEXT("et barn ble født"), 130, [=, this] { Fyll(); return Skjedd.Contains(Hendelse::Fodt); }); Vent(0.4); Ta(TEXT("42_fodt"));
		Steg.Add([=, this] { for (const Folk& F : Bygd.folk) if (F.barn) *Barnet = F.id; const FVis* V = Vis.Find(*Barnet); Sjekk(TEXT("barnet har barnefigur, og foreldrene meldes"), V && (V->Figur.StartsWith(TEXT("@")) ? V->Figur.EndsWith(TEXT("c")) : V->Figur.StartsWith(TEXT("barn"))) && Meldinger.ContainsByPredicate([](const FMelding& M) { return M.Tekst.Contains(TEXT(" had a child: ")); })); return true; });
		TilDet(TEXT("barnet leker om dagen"), 20, [this] { const int32 T = Bygd.tikk % DOGN; return T > 300 && T < 900; });
		Steg.Add([=, this] { TilPortrett(*Barnet); Klikk(); Sjekk(TEXT("klikk på barnet åpner panelet"), Valgt == *Barnet); return true; }); Vent(0.5); Ta(TEXT("43_barn_panel"));
		Steg.Add([=, this] { const FBoks K = Jobbknapper()[0]; Mus = (K.Sted + K.Str * 0.5) * Flateskala(); Klikk(); Sjekk(TEXT("et barn kan ikke få en jobb"), Valgt == *Barnet && Bygd.Finn(*Barnet)->jobb == Jobb::Ingen); Valgt = 0; Mus = FVector2D(Vindu.X * 0.5, 4); return true; });
		Naermere([](const Folk& F) { return F.barn; }); Ta(TEXT("44_barn_naer")); Steg.Add([this] { Zoommal = UTSIKT; Kameramal = Hjem(); return Stegtid > 0.8; });
		Steg.Add([=, this] { Bygd.Finn(*Barnet)->alder = familie::VOKSEN_ALDER - 1; return true; }); // hopper over oppveksten
		TilDet(TEXT("barnet ble voksent"), 30, [=, this] { Fyll(); return Skjedd.Contains(Hendelse::Voksen); }); Vent(0.5); Ta(TEXT("45_voksen"));
		Steg.Add([=, this] { const Folk* F = Bygd.Finn(*Barnet); Sjekk(TEXT("den voksne har ny figur og kan få jobb"), F && !Vis.Find(F->id)->Figur.StartsWith(TEXT("barn")) && Bygd.GiJobb(F->id, Jobb::Hogg));
			Bygd.maalnr = 5; Sjekk(TEXT("bygda kan lagres og lastes"), Bygd.Last(Bygd.Lagre())); Nullstill(false); return true; }); Vent(0.3); Steg.Add([this] { Sjekk(TEXT("nådde mål er fortsatt nådd etter lasting"), Bygd.maalnr >= 5); return true; });
		// målene før vinteren: seks folk eller høst, og så vinterlageret, som ikke blir ferdig før høsten
		Steg.Add([this] { Fart = 0; Bygd.maalnr = 6; Bygd.tikk = DOGN; int32 A = 0, B = 0; Mal(A, B); Sjekk(TEXT("om våren er målet seks folk"), B == 6 && A == FMath::Min(6, static_cast<int32>(Bygd.folk.size()))); return true; });
		Steg.Add([this] { Bygd.maalnr = 7; int32 A = 0, B = 0; Mal(A, B); Sjekk(TEXT("vinterlageret viser fremdrift om våren, men venter på høsten"), B > 6 && MalVenter()); Bygd.maalnr = 6; Bygd.tikk = 2 * AARSDAGER * DOGN; Sjekk(TEXT("om høsten kan lageret bli ferdig"), !MalVenter()); return true; });
		Vent(0.3); Steg.Add([this] { Sjekk(TEXT("om høsten går målet videre til vinterlageret"), Bygd.maalnr >= 7); return true; });
		// mye på én gang: to par, tre andre gode nyheter, og så noen som sulter og en som drar
		Steg.Add([=, this] { Fart = 0; Meldinger.Reset(); const auto Hend = [=, this](Hendelse::Slag S, const char* N, int32 Id) { Hendelse H; H.slag = S; H.navn = N; H.folk = Id; H.x = static_cast<int>(Sted(21, 20).X); H.y = static_cast<int>(Sted(21, 20).Y); Bygd.hendelser.push_back(H); };
			Hend(Hendelse::Par, "Ida", Finn("Ida")->id); Hend(Hendelse::Par, "Bo", Finn("Bo")->id); LesHendelser(); Sjekk(TEXT("hvert par får sin egen beskjed"), Meldinger.Num() == 2);
			Hend(Hendelse::Kom, "Mira", -1); Hend(Hendelse::Voksen, "Maya", -1); Hend(Hendelse::Vaar, "", -1); LesHendelser(); Hend(Hendelse::Sulten, "Ned", -1); Hend(Hendelse::Dro, "Ada", -1); LesHendelser();
			Sjekk(TEXT("ingen beskjeder forsvinner, og de røde står først i køen"), Meldinger.Num() == 7 && Meldinger[SYNLIG].bIlle && Meldinger[SYNLIG + 1].bIlle); return true; });
		Vent(3.0); Steg.Add([this] { int32 N = 0; for (int32 I = 0; I < FMath::Min(SYNLIG, Meldinger.Num()); ++I) N += Meldinger[I].bIlle; Sjekk(TEXT("de røde beskjedene vises etter kort tid"), N == 2); return true; }); Ta(TEXT("46_beskjeder"));
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("Vinter")))
	{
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
		// en gammel lagring kan åpnes: -Lagring=fil. Filen bare leses
		if (FString F, T; FParse::Value(FCommandLine::Get(), TEXT("Lagring="), F)) { Steg.Add([this, F] { FString T; gard::Bygd N; const bool b = FFileHelper::LoadFileToString(T, *F) && N.Last(TCHAR_TO_UTF8(*T)); Sjekk(TEXT("den gamle lagringen kan åpnes"), b); if (b) { Bygd = MoveTemp(N); Nullstill(false); } return true; }); Vent(1.5); Ta(TEXT("39_gammel_lagring"));
			DraUt(TEXT("g"));
			Steg.Add([this] { Fart = 24 * DOGN / 1800; return Stegtid > 8.0; }); Steg.Add([this] { Fart = 1; Sjekk(TEXT("den gamle bygda lever videre et døgn"), Bygd.folk.size() >= 2); return true; }); Ta(TEXT("39b_gammel_neste_dag")); }
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("Steder")))
	{
		// i en ny verden skal den som utforsker, finne et sjeldent sted i løpet av de fire første dagene, og det skal meldes
		Steg.Add([=, this]
		{
			gard::Bygd N; N.NyVerden(7, gard::Bygd::STOR); N.GiJobb(N.folk[0].id, Jobb::Utforsk); std::string For = N.Lagre(); bool bFant = false; int32 Dagen = 0;
			for (int32 T = 0; T < 4 * DOGN && !bFant; ++T) { if (T % 20 == 0) For = N.Lagre(); N.Tikk(); for (const Hendelse& H : N.hendelser) if (H.slag == Hendelse::Sted) { bFant = true; Dagen = N.Dag(); } N.hendelser.clear(); }
			Sjekk(*FString::Printf(TEXT("et sjeldent sted ble funnet innen dag fire, på dag %d"), Dagen), bFant); Sjekk(TEXT("bygda like før funnet kan åpnes"), Bygd.Last(For)); Nullstill(false); Start = 0.0; Fart = 1; Skjedd.Reset(); return true;
		});
		Steg.Add([=, this] { if (const FVis* V = Vis.Find(Bygd.folk[0].id)) Kameramal = V->Sted; Zoommal = UTSIKT; if (!Skjedd.Contains(Hendelse::Sted) && Stegtid < 15.0) return false; Sjekk(TEXT("funnet meldes"), Meldinger.ContainsByPredicate([](const FMelding& M) { return M.Tekst.Contains(TEXT(" found ")); })); for (const FMelding& M : Meldinger) UE_LOG(LogTemp, Display, TEXT("SELVTEST melding: %s"), *M.Tekst); return true; });
		Vent(1.0); Ta(TEXT("s1_funnet")); Vent(4.0); Ta(TEXT("s2_stedet"));
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("Hytter")))
	{
		// arbeidshyttene: fra byggemenyen, via tomta, til arbeidere, bær og et bud som henter
		TSharedRef<int32> Sanker = MakeShared<int32>(0), Skog = MakeShared<int32>(0); const auto Lagerting = [this]() -> Ting* { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Lager) return &T; return nullptr; };
		const auto Ny = [this](Slag S) { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Tomt && T.blir == S) return Id; return 0; };
		const auto Paataket = [=, this](int32 Id) { const Ting& T = Bygd.ting.at(Id); return Skjerm(T.x + T.b * 0.5, T.y + T.h - 2.6); }; // et sted på taket, over rutene hytta står på
		// stedet med flest trær i sirkelen, ikke lenger unna enn at alle står i bildet
		const auto Tett = [this](Slag S) { int B, H; Bygd::Storrelse(S, B, H); FVector2D Best(0, 0); int32 Flest = -1; const FIntPoint C = Rute(Hjem()); for (int32 Y = C.Y - 6; Y < C.Y + 8; ++Y) for (int32 X = C.X - 6; X < C.X + 14; ++X) if (Bygd.KanBygge(S, X, Y)) if (const int32 N = Bygd.Skogen(S, X, Y).gamle; N > Flest) { Flest = N; Best = FVector2D(X + B * 0.5, Y + H * 0.5); } return Best; };
		const auto Klikkhytte = [=, this](int32 Id) { Mus = Paataket(Id); Klikk(); };
		const auto Ansett = [=, this](int32 Nr, int32 Id) { const int32 Hvem = Bygd.folk[Nr].id; TilPortrett(Hvem); Klikk(); Klikkhytte(Id); return Hvem; };
		const auto Status = [this] { FLinearColor Tone; const Ting* T = Hytta(); return T ? Hyttestatus(*T, Tone) : FString(); };
		Steg.Add([=, this] { Start = 0.0; Bygd.tikk = 300; Bygd.GiVarer(Lagerting()->id, VED, 80); Bygd.GiVarer(Lagerting()->id, STEIN, 20); Bygd.GiVarer(Lagerting()->id, KAAL, 130); Kameramal = Sted(25, 17) * R; return true; }); Vent(1.0);
		Sett(Slag::Sankerhytte, [=] { return Tett(Slag::Sankerhytte); }, TEXT("70_plasser_sankerhytte")); Steg.Add([=, this] { *Sanker = Ny(Slag::Sankerhytte); Sjekk(TEXT("sankerhytta er en tomt"), *Sanker > 0); return true; });
		Sett(Slag::Skogvokterhytte, [=] { return Plass(Slag::Skogvokterhytte); }, TEXT("71_plasser_skogvokterhytte")); Steg.Add([=, this] { *Skog = Ny(Slag::Skogvokterhytte); Sjekk(TEXT("skogvokterhytta er en tomt"), *Skog > 0); for (Folk& F : Bygd.folk) Bygd.GiJobb(F.id, Jobb::Bygg); return *Skog > 0; });
		TilDet(TEXT("en hytte er halvferdig"), 60, [=, this] { for (const int32 Id : {*Sanker, *Skog}) if (const Ting& T = Bygd.ting.at(Id); T.slag == Slag::Tomt && T.arbeid > 0 && T.arbeid < tall::ARBEID_HYTTE / 2) return true; return false; }); Ta(TEXT("72_tomt"));
		TilDet(TEXT("begge hyttene er bygget"), 90, [=, this] { return Bygd.ting.at(*Sanker).slag == Slag::Sankerhytte && Bygd.ting.at(*Skog).slag == Slag::Skogvokterhytte; });
		Steg.Add([=, this] { for (Folk& F : Bygd.folk) Bygd.GiJobb(F.id, Jobb::Ingen); Klikkhytte(*Sanker); Sjekk(TEXT("et klikk på taket åpner panelet"), Hytte == *Sanker && Status() == TEXT("Click someone, then click the hut")); return true; }); Vent(0.5); Ta(TEXT("73_tom_hytte"));
		Steg.Add([=, this] { const FBoks K = Hytteboks(); bool bInne = K.Sted.X >= MARG && K.Sted.Y >= MARG && K.Sted.X + K.Str.X <= Flatebredde() - MARG && K.Sted.Y + K.Str.Y <= 540.0 - MARG; Sjekk(TEXT("panelet står inne på skjermen og over portrettene"), bInne && !K.Treffer({Kortsted(0), FVector2D(Bygd.folk.size() * (KB + MELLOM), KH)}) && !K.Treffer(Byggknapp()));
			InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape, IE_Pressed, 1.0f)); Sjekk(TEXT("Escape lukker panelet og ikke mer"), !Hytte && !bMeny); return true; });
		Steg.Add([=, this] { const int32 A = Ansett(0, *Sanker), B = Ansett(1, *Sanker); Sjekk(TEXT("to fikk jobb i hytta ved klikk"), Bygd.Finn(A)->jobb == Jobb::Sank && Bygd.Finn(B)->jobb == Jobb::Sank && Bygd.Arbeidere(*Sanker).size() == 2);
			const int32 C = Ansett(2, *Sanker); Sjekk(TEXT("den tredje får ikke plass, og panelet viser hvorfor"), Bygd.Finn(C)->jobb == Jobb::Ingen && Hytte == *Sanker && !Valgt); return true; });
		Steg.Add([=, this] { if (Hytte != *Sanker) VelgHytte(*Sanker); Mus = (Kryss(Hytteboks()).Sted + FVector2D(9, 9)) * Flateskala(); const bool bTraff = KryssUnder(Mus); Klikk(); Sjekk(TEXT("krysset lukker hyttepanelet"), bTraff && !Hytte); return true; });
		TilDet(TEXT("det kom bær i hytta"), 90, [=, this] { return Bygd.ting.at(*Sanker).varer[BAER] >= 4; }); Steg.Add([=, this] { Mus = FVector2D(Vindu.X * 0.5, 4); if (Hytte != *Sanker) VelgHytte(*Sanker); return Stegtid > 0.5; }); Ta(TEXT("74_sankere"));
		Steg.Add([=, this] { Ting& T = Bygd.ting.at(*Sanker); Bygd.GiVarer(T.id, BAER, tall::HYTTE_ROM - T.varer[BAER]); for (Folk& F : Bygd.folk) if (F.jobb == Jobb::Baer) Bygd.GiJobb(F.id, Jobb::Ingen); Sjekk(TEXT("en full hytte ber om et bud"), Bygd.VenterBud(T.id) && Status() == TEXT("Full. Give someone the job Courier")); return Stegtid > 0.0; }); Vent(0.5); Ta(TEXT("75_full"));
		Steg.Add([=, this] { Bygd.GiJobb(Bygd.folk[2].id, Jobb::Baer); Sjekk(TEXT("med et bud venter hytta bare"), Status() == TEXT("Full. Waiting for a courier")); return true; }); TilDet(TEXT("budet bar bær til lageret"), 60, [=, this] { return Lagerting()->varer[BAER] > 0 && !Bygd.VenterBud(*Sanker); });
		Steg.Add([=, this] { VelgHytte(*Sanker); const std::vector<int> De = Bygd.Arbeidere(*Sanker); Sjekk(TEXT("sankerne er her fortsatt"), De.size() == 2 && Bygd.folk.size() >= 4); const int32 Hvem = De.empty() ? -1 : De[0]; Peker(Arbeiderboks(0)); Klikk(); Sjekk(TEXT("et klikk på en arbeider åpner jobbpanelet"), Valgt == Hvem && !Hytte); return true; }); Vent(0.4); Ta(TEXT("76_arbeider")); Steg.Add([this] { Valgt = 0; return true; });
		Steg.Add([=, this] { const int32 D = Ansett(3, *Skog); Sjekk(TEXT("skogvokteren fikk jobb"), Bygd.Finn(D)->jobb == Jobb::Skog); int32 N = 0; const Ting H = Bygd.ting.at(*Skog); for (int32 Y = H.y - 5; Y < H.y + 7 && N < 6; ++Y) for (int32 X = H.x - 6; X < H.x + 9 && N < 6; ++X) { bool bRom = (X + Y) % 3 == 0; for (int32 J = -1; J < 2; ++J) for (int32 I = -1; I < 2; ++I) bRom &= Bygd.Fri(X + I, Y + J) && (!Bygd.Paa(X + I, Y + J) || Bygd.Paa(X + I, Y + J)->slag == Slag::Plante); if (!bRom || Bygd.Paa(X, Y)) continue; /* luft på alle kanter, så ingen stenges inne */ const int32 Id = Bygd.NyTing(Slag::Plante, X, Y); Bygd.ting.at(Id).mengde = N++ % 2 ? tall::TRE_VOKSER * 3 / 4 : 100; }
			Sjekk(TEXT("plantene telles i sirkelen"), N > 0 && Bygd.Skogen(H.slag, H.x, H.y).unge > 0); VelgHytte(*Skog); Mus = FVector2D(Vindu.X * 0.5, 4); return true; }); Vent(1.0); Ta(TEXT("77_skogvokter"));
		Steg.Add([this] { Zoommal = 1.0; return Stegtid > 1.2; }); Ta(TEXT("78_oversikt")); Steg.Add([=, this] { Zoommal = UTSIKT; Bygd.tikk = 3 * AARSDAGER * DOGN + 700; Bygd.GiVarer(Lagerting()->id, VED, 60); Hytte = 0; return true; }); Vent(4.5);
		Steg.Add([=, this] { if (Hytte != *Sanker) VelgHytte(*Sanker); Fart = 1; return Status() == FString(UTF8_TO_TCHAR(Bygd::Tekst(Grunn::IngenBaer))) || Stegtid > 25.0; }); /* den siste kurven bæres hjem først */ Vent(0.5); Steg.Add([=, this] { Sjekk(TEXT("om vinteren sier panelet at det ikke er noe å plukke"), Status() == FString(UTF8_TO_TCHAR(Bygd::Tekst(Grunn::IngenBaer)))); const std::string S = Bygd.Lagre(); gard::Bygd N; Sjekk(TEXT("lagring og lasting med hytter"), N.Last(S) && N.Lagre() == S); return true; }); Ta(TEXT("79_vinter"));
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("Haandverk")))
	{
		// gruven, smia, vakttårnet, faklene og ulvene: fra byggemenyen til en natt med ulver
		TSharedRef<TMap<int32, int32>> Min = MakeShared<TMap<int32, int32>>(); const auto Nr = [=](Slag S) { return Min->FindRef(static_cast<int32>(S)); };
		const auto Hjemme = [this] { Mus = FVector2D(Vindu.X * 0.5, 4); }; const auto Trykkpaa = [=, this](int32 K) { for (const FTallsted& B : Hytteknapper()) if (B.Nr == K) { Peker(B.Boks); Klikk(); return true; } return false; };
		const auto Klikkpaa = [=, this](Slag S) { const Ting& T = Bygd.ting.at(Nr(S)); Mus = Skjerm(T.x + T.b * 0.5, T.y + T.h - 2.4); Klikk(); return Hytte == T.id; };
		const auto Inne = [this] { const FBoks K = Hytteboks(); return K.Sted.X >= MARG && K.Sted.Y >= MARG && K.Sted.X + K.Str.X <= Flatebredde() - MARG && K.Sted.Y + K.Str.Y <= 540.0 - MARG - KH && !K.Treffer(Byggknapp()); };
		Steg.Add([=, this] { Start = 0.0; Bygd = gard::Bygd(); Juks::Lag(Bygd, Juks::Oppsett::Stor, 4); Bygd.maalnr = 99; for (const Vare V : {JERN, KULL, KRYSTALL}) Juks::Ta(Bygd, V, 1 << 20); Juks::Gi(Bygd, JERN, 40); Juks::Gi(Bygd, KULL, 12); Nullstill(false); Kamera = Kameramal = Hjem(); Bygd.fare = 0;
			// et par berg ved siden av bygda, så gruven alltid har et sted å stå
			const FIntPoint C = Rute(Hjem()); int32 N = 0; for (int32 D = 7; D < 20 && N < 3; ++D) if (Juks::Sett(Bygd, Slag::Berg, C.X + D, C.Y - 6) >= 0) ++N;
			// et lager med mat langt fra bålet, så ulvene har noe å gå etter
			FIntPoint Best(0, 0); double Naerm = 1e9; for (int32 Y = C.Y - 22; Y <= C.Y + 22; ++Y) for (int32 X = C.X - 26; X <= C.X + 26; ++X) if (const double D = FVector2D::Distance(FVector2D(X, Y), FVector2D(C)); D > 17.0 && D < Naerm && Bygd.KanBygge(Slag::Lager, X, Y)) { Naerm = D; Best = FIntPoint(X, Y); }
			const int32 Id = Juks::Sett(Bygd, Slag::Lager, Best.X, Best.Y); if (Id > 0) Bygd.GiVarer(Id, KAAL, 60); Sjekk(TEXT("maten langt borte ligger mørkt"), Id > 0 && Morkmaten().Contains(Id)); return true; }); Vent(1.0);
		const auto Reis = [=, this](Slag S, const TCHAR* Bildenavn) { Sett(S, [=] { return Plass(S); }, Bildenavn); Steg.Add([=, this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Tomt && T.blir == S) Min->Add(static_cast<int32>(S), Id); Sjekk(TEXT("den står som en tomt"), Nr(S) > 0); return true; }); };
		Steg.Add([=, this] { Tilbygg(Slag::Smie); return Stegtid > 0.4; }); Ta(TEXT("80_meny_crafts")); Steg.Add([=, this] { Tilbygg(Slag::Vakttaarn); return Stegtid > 0.4; }); Ta(TEXT("81_meny_safety")); Steg.Add([=, this] { Apne(EPanel::Ingen); return true; });
		Reis(Slag::Gruvehus, TEXT("82_plasser_gruve")); Reis(Slag::Smie, TEXT("82_plasser_smie")); Reis(Slag::Vakttaarn, TEXT("82_plasser_taarn")); Reis(Slag::Fakkel, TEXT("82_plasser_fakkel"));
		Steg.Add([=, this] { Fart = 0; for (auto& [S, Id] : *Min) if (Ting& T = Bygd.ting.at(Id); T.blir != Slag::Fakkel) T.arbeid = Bygd.Trengs(T).arbeid / 2; Kameramal = Hjem() + FVector2D(3, 0) * R; return true; }); Vent(0.8); Ta(TEXT("83_tomter"));
		Steg.Add([=, this] { Fart = 1; Juks::Ferdigstill(Bygd); bool bAlle = true; for (auto& [S, Id] : *Min) bAlle &= static_cast<int32>(Bygd.ting.at(Id).slag) == S; Sjekk(TEXT("alle fire er bygget"), bAlle && Min->Num() == 4); Sjekk(TEXT("et klikk åpner smia"), Klikkpaa(Slag::Smie) && Inne()); Hjemme(); return true; }); Vent(0.5); Ta(TEXT("84_tom_smie"));
		Steg.Add([=, this] { const int32 Ordre = static_cast<int32>(Bygd.verksted.ko.size()); for (int32 I = 0; I < 6; ++I) Trykkpaa(SMIDD + I); Sjekk(TEXT("hvert klikk bestiller ett verktøy"), static_cast<int32>(Bygd.verksted.ko.size()) == Ordre + 6 && Bygd.verksted.ko.back().slag == smie::Slag::Skjold && Korull == Komaks());
			InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseScrollUp, IE_Pressed, 1.0f)); Sjekk(TEXT("hjulet ruller køen"), Korull == Komaks() - 1.0); const smie::Slag Forste = Bygd.verksted.ko[1].slag; Trykkpaa(KOEN + 1); Sjekk(TEXT("krysset tar bort bestillingen"), static_cast<int32>(Bygd.verksted.ko.size()) == Ordre + 5 && Bygd.verksted.ko[1].slag != Forste); return true; }); Vent(0.3); Ta(TEXT("85_bestilt"));
		Steg.Add([=, this] { Trykkpaa(HYTTELUKK); const bool bKryss = !Hytte; Klikkpaa(Slag::Smie); InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape, IE_Pressed, 1.0f)); const bool bEsc = !Hytte && !bMeny; Klikkpaa(Slag::Smie); InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::RightMouseButton, IE_Pressed, 1.0f)); Sjekk(TEXT("krysset, Escape og høyreklikk lukker smia"), bKryss && bEsc && !Hytte);
			// smeder, gruvefolk og vakter. Resten beholder jobbene sine
			int32 I = 0; for (const Jobb J : {Jobb::Smi, Jobb::Smi, Jobb::Gruve, Jobb::Gruve, Jobb::Gruve, Jobb::Vakt, Jobb::Vakt, Jobb::Vakt}) { while (Bygd.folk[I].barn) ++I; Bygd.GiJobb(Bygd.folk[I++].id, J); } return true; });
		TilDet(TEXT("smedene arbeider i smia"), 60, [=, this] { return Arbeid.Contains(Nr(Slag::Smie)); }); Steg.Add([=, this] { Klikkpaa(Slag::Smie); Hjemme(); return Stegtid > 0.5; }); Ta(TEXT("86_smedene"));
		Steg.Add([=, this] { Klikkpaa(Slag::Gruvehus); Sjekk(TEXT("et klikk åpner gruven"), Hytte == Nr(Slag::Gruvehus) && Inne()); Trykkpaa(ONSKET + 1); Hjemme(); Sjekk(TEXT("gruven leter etter jern"), Bygd.gruver.count(Hytte) && Bygd.gruver.at(Hytte).onske == 1); return true; });
		TilDet(TEXT("det første nivået er gravd, og noe er hentet opp"), 90, [=, this] { const auto G = Bygd.gruver.find(Nr(Slag::Gruvehus)); return G != Bygd.gruver.end() && G->second.dybde > 0 && Bygd.Fylt(Bygd.ting.at(G->first)) > 0; }); Steg.Add([=, this] { if (Hytte != Nr(Slag::Gruvehus)) Klikkpaa(Slag::Gruvehus); Hjemme(); return Stegtid > 0.5; }); Ta(TEXT("87_gruven"));
		Steg.Add([=, this] { Trykkpaa(ONSKET + 1); Sjekk(TEXT("et klikk til tar ønsket bort"), Bygd.gruver.at(Hytte).onske == -1); VelgHytte(0); return true; }); TilDet(TEXT("et verktøy er ferdig, og noen bruker det"), 120, [this] { for (const smie::Redskap& V : Bygd.verksted.ting) if (V.eier >= 0) return true; return false; });
		Steg.Add([=, this] { Klikkpaa(Slag::Smie); Hjemme(); return Stegtid > 0.5; }); Ta(TEXT("88_verktoy")); Steg.Add([this] { VelgHytte(0); return true; });
		// natten: vakten i tårnet, faklene og ulvene. Først er de bare øyne i mørket
		TilDet(TEXT("fakkelen brenner, og en vakt står i tårnet"), 60, [=, this] { const auto F = Bygd.ting.find(Nr(Slag::Fakkel)); bool bVakt = false; for (const Folk& A : Bygd.folk) bVakt |= Taarnet(A) != nullptr; return bVakt && F != Bygd.ting.end() && F->second.varme > 0 && Klokke(Bygd.tikk) > 1480.0; });
		Steg.Add([=, this] { const Ting& T = Bygd.ting.at(Nr(Slag::Vakttaarn)); Kameramal = FVector2D(T.x + 1, T.y) * R; Zoommal = 2.5; Hjemme(); return Stegtid > 1.2; }); Ta(TEXT("89_vakten")); Steg.Add([=, this] { { const Ting& T = Bygd.ting.at(Nr(Slag::Vakttaarn)); Mus = Skjerm(T.x + T.b * 0.5, T.y + T.h - 1.85); Klikk(); } Sjekk(TEXT("et klikk under vaktene åpner vakttårnet"), Hytte == Nr(Slag::Vakttaarn) && Inne()); Hjemme(); return true; }); Vent(0.5); Ta(TEXT("90_taarnet")); Steg.Add([=, this] { VelgHytte(0); const Ting& T = Bygd.ting.at(Nr(Slag::Fakkel)); Kameramal = FVector2D(T.x, T.y) * R; return Stegtid > 1.2; }); Ta(TEXT("90_fakkelen"));
		TSharedRef<bool> Morke = MakeShared<bool>(false); Steg.Add([=, this] { VelgHytte(0); Zoommal = UTSIKT; Bygd.fare = 100; Sjekk(TEXT("ulvene kommer"), Juks::Ulver(Bygd)); return true; });
		TilDet(TEXT("en ulv kom så nær at den kan ses"), 40, [=, this] { for (const ulv::Ulv& U : Bygd.ulver.ulver) if (const FUlv* V = Ulvesteder.Find(U.id); V && Sikt(U.x, U.y) == ESikt::Synlig) { *Morke = !Bygd.ulver.varslet; Kameramal = V->Sted; return true; } return false; }); Steg.Add([this] { Fart = 0; return Stegtid > 1.2; }); Ta(TEXT("91_oyne")); Steg.Add([=, this] { Sjekk(TEXT("ulvene er ute før noen har sett dem"), *Morke); return true; });
		TilDet(TEXT("noen så ulvene, og det meldes"), 40, [this] { return Bygd.ulver.varslet || !Bygd.ulver.ute; }); Steg.Add([=, this] { Fart = 1; for (const ulv::Ulv& U : Bygd.ulver.ulver) if (const FUlv* V = Ulvesteder.Find(U.id)) { Kameramal = V->Sted; break; } Zoommal = 2.5; return Stegtid > 1.0; }); Ta(TEXT("92_ulvene"));
		TilDet(TEXT("natten er over"), 40, [this] { return !Bygd.ulver.ute && !Bygd.Natt(); }); Steg.Add([this] { Kameramal = Hjem(); bool bRent = Ulvesteder.IsEmpty(); for (int32 V = 0; V < VARER; ++V) bRent &= !Juks::Avvik(Bygd, static_cast<Vare>(V)); Sjekk(TEXT("regnskapet stemmer etter natten"), bRent);
			const ulv::Rapport Foer = Bygd.ulver.rapport; for (const int Tatt : {0, 6}) { Meldinger.Reset(); Bygd.ulver.rapport = {}; Bygd.ulver.rapport.kom = 2; Bygd.ulver.rapport.tatt = Tatt; Hendelse H; H.slag = Hendelse::Ulver; H.hva = ulv::Hendelse::Slutt; H.tekst = "Wolves came in the night"; Bygd.hendelser.push_back(H); LesHendelser(); Sjekk(Tatt ? TEXT("en natt der ulvene tok mat, meldes som ille") : TEXT("en natt uten tap meldes som bra"), Meldinger.Num() == 1 && Meldinger[0].bIlle == (Tatt > 0)); } Meldinger.Reset(); Bygd.ulver.rapport = Foer; const std::string S = Bygd.Lagre(); gard::Bygd N; Sjekk(TEXT("lagring og lasting med håndverk"), N.Last(S) && N.Lagre() == S); return true; });
		Steg.Add([this] { Bygd.tikk = 3 * AARSDAGER * DOGN + 700; Zoommal = 1.35; return true; }); Vent(4.5); Ta(TEXT("93_vinter")); return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("Ekstra")))
	{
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
		Steg.Add([=, this] { const FVector2D For = Vindu; const int32 Hvem = Valgt; Valgt = 0; Apent = EPanel::Folk; for (const FVector2D& V : {FVector2D(1280, 720), FVector2D(1920, 1080)}) { Vindu = V; for (int32 Hva = 0; Hva < 4; ++Hva) { bFamilier = Hva == 1; TArray<FBoks> A = {{FVector2D(MARG, MARG), Venstre}, Dagsted(), {Vintersted(), FVector2D(VB, VH)}, Byggknapp(), Folkeliste().Boks}; if (Hva >= 2) A.Last() = Hva == 2 ? Byggmeny() : Varemeny(); for (const FFelt& F : Folkefelt()) A.Add(F.Boks); bool bFritt = true; for (int32 I = 0; I < A.Num(); ++I) for (int32 K = 0; K < I; ++K) bFritt &= !A[I].Treffer(A[K]); Sjekk(*FString::Printf(TEXT("panelene står fritt i %.0f x %.0f, %s"), V.X, V.Y, Hva == 0 ? TEXT("jobber") : Hva == 1 ? TEXT("familier") : Hva == 2 ? TEXT("byggemenyen") : TEXT("varene")), bFritt); } }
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
			const TArray<FStille> S = Stillefolk(); Sjekk(TEXT("de som står stille, samles etter grunnen"), S.Num() == 2 && S[0].Hvem.Num() == 1 && S[1].Hvem.Num() == 2 && Felt(STILLE) && Apent == EPanel::Stille); Sjekk(TEXT("listen over dem som står stille, dekker ikke andre paneler"), !Stilleboks().Treffer({FVector2D(MARG, MARG), Venstre}) && !Stilleboks().Treffer(Byggknapp()) && !Stilleboks().Treffer({Vintersted(), FVector2D(VB, VH)})); return true;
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
		return;
	}
	Vent(3.2); Ta(TEXT("01_mork")); Steg.Add([this] { return Start < 4.7; }); Ta(TEXT("02_vaakner")); Steg.Add([this] { return Start <= 0.0; }); Vent(0.8); Ta(TEXT("03_lysningen"));
	// målet viser først Bo, så et tre
	Steg.Add([=, this] { Mus = FVector2D(MARG + 20, MARG + TOPP + 8) * Flateskala(); Klikk(); TArray<FMerke> M; Malmerker(M); Sjekk(TEXT("det første målet viser Bo og et tre"), Visermal == 0 && M.Num() == 2 && M[0].Nr == 1 && M[1].Nr == 2); Mus = FVector2D(Vindu.X * 0.5, 4); return true; }); Vent(0.3); Ta(TEXT("03b_maalet_viser")); Steg.Add([this] { Visermal = -1; return true; });
	const auto Gjor1 = [](Fritid S) { return [S](const Folk& F) { return (F.plan.gjor == Gjor::Ingenting || F.plan.gjor == Gjor::Dekk) && F.fritid == S && F.steg == 0 && F.bane.empty(); }; };
	const auto Fritid1 = [=, this](const TCHAR* Navn, Fritid S, const TCHAR* Bilde1) { Steg.Add([=, this] { Fart = 4; bool b = false; for (const Folk& F : Bygd.folk) b |= Gjor1(S)(F) && F.friTid > 40; if (b || Stegtid > 25) { Fart = 1; Sjekk(Navn, b); return true; } return false; }); Naermere(Gjor1(S)); Ta(Bilde1); };
	Fritid1(TEXT("noen satte seg ved bålet"), Fritid::Sitt, TEXT("03b_sitter")); Fritid1(TEXT("to begynte å prate"), Fritid::Prat, TEXT("03c_prater"));
	// boblene sier hva samtalen endte med
	const auto Endte = [=, this](const TCHAR* Navn, Hendelse::Slag S, const TCHAR* Bilde1) { Steg.Add([=, this] { Fart = 0; for (Folk& F : Bygd.folk) if (Gjor1(Fritid::Prat)(F) && F.med >= 0) F.utfall = {static_cast<int>(S), F.med, Bygd.tikk}; Praten.Nullstill(); return true; }); Vent(0.4); Steg.Add([=, this] { bool b = false; for (const Folk& F : Bygd.folk) if (const Folk* M = replikk::Snakker(Bygd, F)) for (const FBoble& O : Bobler) b |= replikk::Saker(Bygd, F, *M)[0].vekt == 100 && O.Ord.Len() > 4; Sjekk(Navn, b); return true; }); Ta(Bilde1); };
	Endte(TEXT("krangelen høres i boblene"), Hendelse::Krangel, TEXT("03c_krangler")); Endte(TEXT("forsoningen høres i boblene"), Hendelse::Forsonet, TEXT("03c_forsones")); Steg.Add([this] { Fart = 1; return true; });
	Steg.Add([this] { Zoommal = UTSIKT; Kameramal = Hjem(); return Stegtid > 0.9; });
	// klikk på en person i verden åpner panelet, klikk på bar bakke lukker det uten å endre noe, og å dra i en person flytter bare kartet
	Steg.Add([=, this] { Mus = Skjerm(0, 0) + (Vis.Find(Finn("Bo")->id)->Sted - FVector2D(0, 18)) * Zoom; Klikk(); Sjekk(TEXT("klikk på en person åpner panelet"), Valgt != 0); return true; }); Vent(0.4); Ta(TEXT("03d_panel_ved_person"));
	Steg.Add([=, this] { const FIntPoint C = Rute(Hjem()) - FIntPoint(21, 17); for (int32 Y = C.Y + 12; Y < C.Y + 24; ++Y) for (int32 X = C.X + 14; X < C.X + 30; ++X) { Mus = Skjerm(X + 0.5, Y + 0.5); const FIntPoint Q = Maalrute(Mus); if (!PaaFlate(Mus) && !FolkUnder(Mus) && Bygd.JobbPaa(Q.X, Q.Y) == Jobb::Ingen) { Klikk(); bool bUendret = !Valgt; for (const Folk& F : Bygd.folk) bUendret &= F.jobb == Jobb::Ingen; Sjekk(TEXT("klikk på bar bakke lukker panelet"), bUendret); return true; } } Sjekk(TEXT("fant bar bakke"), false); return true; });
	Steg.Add([=, this] { Mus = Skjerm(0, 0) + (Vis.Find(Finn("Bo")->id)->Sted - FVector2D(0, 18)) * Zoom; Trykk(); Mus += FVector2D(40, 0); return true; }); Vent(0.2); Steg.Add([=, this] { const bool bDrar = Dra == EDra::Kart; Slipp(); Sjekk(TEXT("folk kan ikke dras"), bDrar && !Valgt); Kameramal = Hjem(); Mus = FVector2D(Vindu.X * 0.5, 4); return true; }); Vent(0.9);
	Gi("Bo", [=] { const Ting* T = Naer(Slag::Tre, Sted(27, 18)); return FVector2D(T->x + 0.5, T->y + 0.5); }, Jobb::Hogg, TEXT("04_klikk_tre"));
	Sett(Slag::Aaker, [=] { return Sted(17.5, 21); }, TEXT("05_dra_jorde")); Gi("Ned", [=] { return Sted(17.5, 20.5); }, Jobb::Dyrk, nullptr); GiIkon("Ada", Jobb::Gruve, TEXT("05b_jobbpanel"));
	Vent(5.0); Naermere([](const Folk& F) { return F.navn == "Bo"; }); Ta(TEXT("06_arbeid")); Steg.Add([this] { Zoommal = UTSIKT; Kameramal = Hjem(); return true; }); Steg.Add([this] { Fart = 1; return !Fall.IsEmpty() && Fall[0].Tid > 0.55; }); Ta(TEXT("07_treet_faller"));
	TilDet(TEXT("Bo skaffet ved"), 20, [this] { return Bygd.laget[VED] >= 22; });
	Sett(Slag::Hus, [=] { return Plass(Slag::Hus); }, TEXT("08_dra_hus")); Gi("Ida", [Hus] { return *Hus; }, Jobb::Bygg, nullptr);
	TilDet(TEXT("byggingen kom i gang"), 40, [this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Tomt && T.arbeid < 24000) return true; return false; }); Ta(TEXT("09_bygger"));
	TilDet(TEXT("huset ble ferdig"), 30, [this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Hus) return true; return false; }); Vent(0.5); Ta(TEXT("10_huset_ferdig"));
	TilDet(TEXT("det ble natt"), 30, [this] { return Bygd.tikk % DOGN > NATT + 170; }); Vent(1.0); Ta(TEXT("11_natt"));
	TilDet(TEXT("ny dag"), 20, [this] { return Bygd.tikk % DOGN < 300 && Bygd.Dag() > 1; });
	Sett(Slag::Hus, [=] { return Plass(Slag::Hus); }, nullptr); GiIkon("Ida", Jobb::Bygg, nullptr);
	TilDet(TEXT("grønnsakene ble høstet"), 60, [this] { return Bygd.laget[KAAL] >= 16 + 18; }); TilDet(TEXT("hus nummer to"), 90, [this] { int32 N = 0; for (auto& [Id, T] : Bygd.ting) N += T.slag == Slag::Hus; return N > 1; });
	GiIkon("Ada", Jobb::Hogg, nullptr);
	Steg.Add([this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Lager) { Bygd.GiVarer(Id, KAAL, 40); break; } return true; }); // hvor lett det er å skaffe maten, prøves i vinter_test
	// to små hus har bare senger til de fire, så det trengs en etasje før noen flytter inn
	Steg.Add([this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Lager) { Bygd.GiVarer(Id, VED, 40); Bygd.GiVarer(Id, STEIN, 20); break; } Sjekk(TEXT("et hus kan få en etasje"), Bygd.ByggUt(Bygd.Alle(Slag::Hus)[0], husbygg::Del::Etasje)); return true; });
	TilDet(TEXT("etasjen ga to senger til"), 90, [this] { return Bygd.Sengene() == 6; });
	TilDet(TEXT("det kom en ny person"), 60, [this] { return Bygd.folk.size() > 4; });
	TilDet(TEXT("dag"), 30, [this] { const int32 T = Bygd.tikk % DOGN; return T > 500 && T < 900; }); Vent(0.5); Ta(TEXT("12_bygda")); Musepeker->LagTest(); Steg.Add([this] { Mus = (Kortsted(1) + FVector2D(KB, KH) * 0.5) * Flateskala(); return Stegtid > 0.4; }); Ta(TEXT("12b_peker_paa_bo")); Steg.Add([=, this] { Tilbygg(Slag::Hus); return Stegtid > 0.4; }); Ta(TEXT("12c_peker_paa_hus"));
	// menyen: hver bygning ligger i en fane, klikk i den gjør ikke noe i bygda, og Esc lukker den før pausemenyen
	Steg.Add([=, this]
	{
		const auto Esc = [this] { InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape, IE_Pressed, 1.0f)); }; const size_t For = Bygd.ting.size(); const int32 ForsteNye = Bygd.ting.rbegin()->first + 1; bool bAlle = true; for (const FByggverk& B : Byggverk) bAlle &= Tilbygg(B.Slag) && Byggfane == B.Fane; Sjekk(TEXT("alle bygningene kan nås i menyen"), bAlle);
		Mus = (Byggmeny().Sted + FVector2D(3, 60)) * Flateskala(); Klikk(); Sjekk(TEXT("klikk i menyen gjør ikke noe i bygda"), Apent == EPanel::Bygg && PaaFlate(Mus) && Bygd.ting.size() == For && !Valgt);
		Esc(); Sjekk(TEXT("Esc lukker byggemenyen først"), Apent == EPanel::Ingen && !bMeny); const int32 Fane1 = Byggfane; Peker(Byggknapp()); Klikk(); const bool bApnet = Apent == EPanel::Bygg && Byggfane == Fane1; Klikk(); Sjekk(TEXT("Build åpner på den forrige fanen, og lukker igjen"), bApnet && Apent == EPanel::Ingen);
		// et klikk løfter bygningen, og Esc, høyreklikk eller et klikk på en knapp legger den fra seg
		Tilbygg(Slag::Lager); Klikk(); const bool bLoftet = Dra == EDra::Bygg && DraSlag == Slag::Lager && Apent == EPanel::Ingen; Esc(); const bool bEsc = Dra == EDra::Ingen && !bMeny; Tilbygg(Slag::Lager); Klikk(); InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::RightMouseButton, IE_Pressed, 1.0f)); const bool bHoyre = Dra == EDra::Ingen; Tilbygg(Slag::Lager); Klikk(); Peker(Byggknapp()); Klikk(); const bool bKnapp = Dra == EDra::Ingen && Apent == EPanel::Bygg; Esc();
		Sjekk(TEXT("et klikk løfter bygningen, og den kan legges fra seg"), bLoftet && bEsc && bHoyre && bKnapp && Bygd.ting.size() == For);
		// med Shift settes to jorder etter hverandre uten å åpne menyen igjen
		{ TArray<int32> Nye; bTestshift = true; Tilbygg(Slag::Aaker); Klikk(); bool bIgjen = true; for (int32 I = 0; I < 2; ++I) { TSet<int32> Var; for (auto& [Id, T] : Bygd.ting) Var.Add(Id); for (int32 Y = Rute(Hjem()).Y - 5; Y < Rute(Hjem()).Y + 9 && Nye.Num() == I; ++Y) for (int32 X = Rute(Hjem()).X - 9; X < Rute(Hjem()).X + 11 && Nye.Num() == I; ++X) { Mus = Skjerm(X + 0.5, Y + 0.5); const FIntPoint Q = Byggested(Slag::Aaker, Mus); if (PaaFlate(Mus) || !Bygd.KanBygge(Slag::Aaker, Q.X, Q.Y)) continue; Klikk(); for (auto& [Id, T] : Bygd.ting) if (!Var.Contains(Id)) { Nye.Add(Id); break; } } bIgjen &= Dra == EDra::Bygg; } bTestshift = false; Esc(); Sjekk(TEXT("Shift setter ned flere etter hverandre"), Nye.Num() == 2 && bIgjen && Dra == EDra::Ingen && !bMeny); }
		TArray<int32> Tomme; for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Aaker && Id >= ForsteNye) Tomme.Add(Id); bool bBorte = Tomme.Num() >= 2; for (const int32 Id : Tomme) bBorte &= Bygd.Fjern(Id);
		Sjekk(TEXT("prøvejordene er fjernet igjen"), bBorte); Tilbygg(Slag::Lager); Klikk(); *Hus = Plass(Slag::Lager); return true;
	});
	Steg.Add([=, this] { Mus = FMath::Lerp(Mus, Skjerm(Hus->X, Hus->Y), 0.12); return Stegtid > 0.8; }); Ta(TEXT("12d_klikk_lager"));
	Steg.Add([=, this]
	{
		// der det alt står noe, blir den værende i hånden
		const size_t For = Bygd.ting.size(); for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Baal) Mus = Skjerm(T.x + 0.5, T.y + 0.5); if (!PaaFlate(Mus)) { Klikk(); Sjekk(TEXT("på et opptatt sted blir bygningen i hånden"), Dra == EDra::Bygg && Bygd.ting.size() == For); }
		Mus = Skjerm(Hus->X, Hus->Y); Klikk(); Sjekk(TEXT("neste klikk setter bygningen ned"), Dra == EDra::Ingen && Bygd.ting.size() > For); Mus = FVector2D(Vindu.X * 0.5, 4); return true;
	});
	// musa: den zoomer mot det den peker på, og boksen sier hva det er
	{
		TSharedRef<FVector2D> Festet = MakeShared<FVector2D>(0, 0); Steg.Add([=, this] { Kameramal = Hjem(); return Stegtid > 1.2; }); Steg.Add([=, this] { Mus = Vindu * FVector2D(0.7, 0.4); *Festet = TilVerden(Mus); Zoomtil(2.5); return true; }); Vent(1.8);
		Steg.Add([=, this] { Sjekk(TEXT("det musa peker på, blir stående når man zoomer"), FVector2D::Distance(TilVerden(Mus), *Festet) < 6.0); Mus = Vindu * 0.5; Zoomtil(UTSIKT); return true; }); Vent(1.5);
		Steg.Add([=, this] { const Ting& T = Bygd.ting.at(Bygd.Alle(Slag::Lager)[0]); Kameramal = FVector2D(T.x + 1.5, T.y + 1.0) * R; return Stegtid > 1.0; });
		Steg.Add([=, this] { const Ting& T = Bygd.ting.at(Bygd.Alle(Slag::Lager)[0]); if (Stegtid < 0.1 || FolkUnder(Mus)) for (int32 I = 0; I < T.b * T.h; ++I) { Mus = Skjerm(T.x + I % T.b + 0.5, T.y + I / T.b + 0.5); if (!FolkUnder(Mus)) break; } return Stegtid > 0.8; });
		Steg.Add([=, this] { Sjekk(TEXT("boksen forteller om lageret"), Peketittel == TEXT("Storage") && Pekelinjer.Num() >= 2 && Peketid > 0.3);
			const TArray<FBoks> Foer = Meldeboks; const double B = Flatebredde(); const FVector2D Str(190, 96); bool bFri = true; Meldeboks = {{FVector2D(B * 0.5 - 90, 70), FVector2D(180, 22)}, {FVector2D(B * 0.5 - 60, 96), FVector2D(120, 22)}};
			for (double Y = 8.0; Y < 540.0; Y += 13.0) for (double X = 8.0; X < B; X += 17.0) { const FBoks K{Pekested(FVector2D(X, Y), Str), Str}; bFri &= K.Sted.X >= 0.0 && K.Sted.Y >= 0.0 && K.Sted.X + Str.X <= B && K.Sted.Y + Str.Y <= 540.0 && !K.Treffer(Dagsted()) && !K.Treffer({FVector2D(MARG, MARG), Venstre}); for (const FBoks& M : Meldeboks) bFri &= !K.Treffer(M); }
			Meldeboks = Foer; Sjekk(TEXT("boksen dekker aldri tallene, dagen eller en melding"), bFri); return true; }); Ta(TEXT("12f_peker_paa_lager"));
		Steg.Add([=, this] { for (const int Id : Bygd.Alle(Slag::Aaker)) if (Bygd.ting.at(Id).saadd) { const Ting& T = Bygd.ting.at(Id); Kameramal = FVector2D(T.x, T.y) * R; Mus = Skjerm(T.x + 0.5, T.y + 0.5); break; } return Stegtid > 1.8; }); Ta(TEXT("12g_peker_paa_jorde"));
		Steg.Add([=, this] { Mus = FVector2D(Vindu.X * 0.5, 4); bTestalt = true; return Stegtid > 0.3; }); Ta(TEXT("12h_navn_med_alt"));
		Steg.Add([=, this] { bTestalt = false; Velg(Finn("Bo")->id, true); { TArray<FBoks> K = Jobbknapper(); K.Add(Folgknapp()); K.Add(Tallsnarvei()); K.Add(Slektsnarvei()); for (const FKortknapp& Q : Kortknapper()) K.Add(Q.Boks); bool bFri = true; const auto Over = [](const FBoks& A, const FBoks& B) { return A.Sted.X < B.Sted.X + B.Str.X && B.Sted.X < A.Sted.X + A.Str.X && A.Sted.Y < B.Sted.Y + B.Str.Y && B.Sted.Y < A.Sted.Y + A.Str.Y; }; for (int32 I = 0; I < K.Num(); ++I) for (int32 J = I + 1; J < K.Num(); ++J) bFri &= !Over(K[I], K[J]); Sjekk(TEXT("ingen knapper i jobbpanelet ligger oppå hverandre"), bFri); } Peker(Folgknapp()); const int32 Bo = Finn("Bo")->id; Klikk(); Sjekk(TEXT("Follow følger personen"), Folges == Bo && !Valgt); return true; }); Vent(1.5);
		Steg.Add([=, this] { Sjekk(TEXT("bildet holder seg på den man følger"), Folges && FVector2D::Distance(Kamera, Vis.Find(Folges)->Sted - FVector2D(0, 20)) < 24.0); return true; }); Ta(TEXT("12i_folger_bo"));
		Steg.Add([=, this] { InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape, IE_Pressed, 1.0f)); Sjekk(TEXT("Esc slutter å følge"), !Folges && !bMeny); return true; });
		// målet: de seks første har merker, og et klikk på målet viser og skjuler dem
		Steg.Add([=, this] { const int32 For = Bygd.maalnr; bool bAlle = true; for (int32 I = 0; I < 10; ++I) { Bygd.maalnr = I; TArray<FMerke> M; bAlle &= Malmerker(M) == (I < 6); } Bygd.maalnr = For; Sjekk(TEXT("målene som er ett klikk, har merker"), bAlle);
			TArray<FMerke> M; const bool bKan = Malmerker(M); Mus = (FVector2D(MARG + 20, MARG + TOPP + 8)) * Flateskala(); Klikk(); const bool bPaa = Visermal >= 0; Klikk(); Sjekk(TEXT("et klikk på målet viser merkene, og et til skjuler dem"), bPaa == bKan && Visermal < 0); return true; });
	}
	// varene: tallene øverst åpner alle varene, og bare det bygda har hatt, vises
	Steg.Add([=, this]
	{
		Peker(Vareknapp()); Klikk(); const size_t For = Bygd.ting.size(); bool bAlle = Apent == EPanel::Varer; Peker(Varemeny()); Klikk(); bAlle &= Apent == EPanel::Varer && Bygd.ting.size() == For; Sjekk(TEXT("varene åpnes, og klikk i dem gjør ikke noe i bygda"), bAlle);
		// her er det hogd, hugget stein og høstet, men ingen har fisket ennå
		const auto Fisk = Bygd.laget[FISK]; const bool bSkjult = !Kjent(FISK); Bygd.laget[FISK] = 1; const bool bVises = Kjent(FISK); Bygd.laget[FISK] = Fisk; Sjekk(TEXT("en vare vises først når bygda har hatt den"), bSkjult && bVises && Kjent(VED) && Kjent(STEIN) && Kjent(KAAL));
		Sjekk(TEXT("streken viser hvor fullt lageret er"), Fullt(VED) > 0.0 && Fullt(VED) <= 1.0 && Fullt(FISK) == 0.0); return true;
	});
	Vent(0.3); Ta(TEXT("12e_varer"));
	Steg.Add([=, this] { InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape, IE_Pressed, 1.0f)); const bool bEsc = Apent == EPanel::Ingen && !bMeny; Peker(Vareknapp()); Klikk(); Klikk(); Sjekk(TEXT("Esc og et nytt klikk lukker varene"), bEsc && Apent == EPanel::Ingen); return true; });
	Steg.Add([this] { Mus = (Fartsted(0) + FVector2D(KNAPP, TOPP) * 0.5) * Flateskala(); Trykk(); Slipp(); Sjekk(TEXT("pauseknappen virker"), Fart == 0); Mus = (Fartsted(1) + FVector2D(KNAPP, TOPP) * 0.5) * Flateskala(); Trykk(); Slipp(); Sjekk(TEXT("spillknappen virker"), Fart == 1); Mus = (Fartsted(2) + FVector2D(KNAPP, TOPP) * 0.5) * Flateskala(); return true; }); Vent(0.3); Ta(TEXT("12j_fart_forklart"));
	Steg.Add([this] { Mus = FVector2D(Vindu.X * 0.5, 4); return true; });
	Steg.Add([this] { Zoommal = 1.0; Bildetid.Reset(); return true; }); Vent(2.5); Ta(TEXT("13_oversikt"));
	// i alle fire hjørnene, langt ute og nær, skal utsnittet holde seg innenfor skogen
	for (const double Z : {4.0, 1.0}) for (int32 I = 0; I < 4; ++I)
	{
		Steg.Add([this, Z, I] { Zoommal = Z; Kameramal = FVector2D(I % 2 ? 1e5 : -1e5, I / 2 ? 1e5 : -1e5); return Stegtid > 1.2; });
		Steg.Add([this, Z, I] { const FVector2D A = TilVerden(FVector2D::ZeroVector), C = TilVerden(Vindu); Sjekk(*FString::Printf(TEXT("ingen svart kant i hjørne %d, zoom %.0f"), I, Z), A.X >= -KANT * R - 0.01 && A.Y >= -KANT * R - 0.01 && C.X <= (Bygd.B + KANT) * R + 0.01 && C.Y <= (Bygd.H + KANT) * R + 0.01); Sjekk(*FString::Printf(TEXT("kjent land er fortsatt i bildet i hjørne %d, zoom %.0f"), I, Z), SerKjent(Kamera, Zoom * 0.95)); return true; });
		if (Z == 1.0 && I % 3 == 0) Ta(I ? TEXT("15_hjorne_nede") : TEXT("14_hjorne_oppe"));
	}
	DraUt(TEXT("15"));
	Steg.Add([this] { Kameramal = Hjem(); for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Lager) { Bygd.GiVarer(Id, VED, FMath::Max(0, 146 - T.varer[VED])); Bygd.GiVarer(Id, STEIN, FMath::Max(0, 100 - T.varer[STEIN])); break; } return true; }); Vent(0.3); Ta(TEXT("16_lagerstrek"));
	// oversiktskartet: et klikk flytter kameraet, verden bak får det ikke, og H går hjem
	const auto Tast = [this](FKey K) { InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.0f)); };
	// kartknappen, og lappene for saker som venter. Byene er ikke koblet inn her, så prøven lager to saker selv
	const auto Midtpaa = [this](const FBoks& K) { Mus = (K.Sted + K.Str * 0.5) * Flateskala(); };
	Steg.Add([=, this] { Midtpaa(Kartikon()); return Stegtid > 0.3; }); Ta(TEXT("16b_kartknapp"));
	Steg.Add([=, this] { const bool bPaa = PaaFlate(Mus) && KnappUnder(Mus) == 7; Klikk(); const bool bAapen = bKart; Klikk(); Sjekk(TEXT("kartknappen åpner og lukker kartet"), bPaa && bAapen && !bKart); Sjekk(TEXT("knappene ved varene dekker ikke hverandre eller dagen"), !Kartikon().Treffer(Tallikon()) && !Kartikon().Treffer(Dagsted()) && !Kartikon().Treffer({FVector2D(MARG, MARG), Venstre})); return true; });
	TSharedRef<nabo::Verden> Byer = MakeShared<nabo::Verden>(); TSharedRef<int32> Apnet = MakeShared<int32>(0);
	Steg.Add([=, this]
	{
		Byer->byer.resize(2); Byer->vet.resize(2); Byer->byer[0].navn = "Oakrest"; Byer->byer[1].navn = "Bloomstead"; Byer->tilbud = {1, nabo::Stein, 18, nabo::Mat, 22, 21}; Byer->krav.by = 0; Byer->krav.frist = 22; Byer->krav.gods[nabo::Mat] = 40; Byer->krav.gods[nabo::Ved] = 28; Byer->krav.gods[nabo::Stein] = 9;
		Sjekk(TEXT("ingen lapper når byene ikke er koblet inn"), Saker.IsEmpty()); Hentsaker = [Byer] { nabo::Bygda Vi; Vi.dag = 20; return saker::Venter(*Byer, Vi); }; Apnesak = [Byer, Apnet](const saker::Sak& S) { *Apnet = static_cast<int32>(S.ark); if (S.fare) nabo::Nekt(*Byer); }; Mus = FVector2D(Vindu.X * 0.5, 4); Zoommal = UTSIKT; Kameramal = Hjem(); return true;
	});
	Vent(1.0); Ta(TEXT("16c_saker"));
	Steg.Add([=, this]
	{
		Sjekk(TEXT("to saker vises, og faren står først"), Saker.Num() == 2 && Saker[0].fare); const auto Fri = [this] { bool bFri = Saker.Num() == 2; for (int32 I = 0; I < Saker.Num(); ++I) { const FBoks K = Sakboks(I); bFri &= K.Sted.X >= MARG && K.Sted.Y + K.Str.Y <= 540.0 - MARG && !K.Treffer(Dagsted()) && !K.Treffer(Byggknapp()) && !K.Treffer(Kartikon()) && (Apent != EPanel::Bygg || !K.Treffer(Byggmeny())) && (!Vinterpanel() || !K.Treffer({Vintersted(), FVector2D(VB, VH + Rasjonh)})) && (!I || !K.Treffer(Sakboks(I - 1))); } return bFri; };
		bool bAlle = Fri(); const double For = Rasjonh; for (const EPanel E : {EPanel::Forraad, EPanel::Bygg}) for (const double H : {0.0, 136.0}) { Apent = E; Rasjonh = H; bAlle &= Fri(); } Rasjonh = For; Apent = EPanel::Ingen; Sjekk(TEXT("lappene dekker ikke dagen, forrådet eller byggemenyen"), bAlle);
		Apent = EPanel::Forraad; return true;
	});
	Vent(0.3); Ta(TEXT("16d_saker_og_forraad"));
	Steg.Add([=, this] { Apent = EPanel::Ingen; const size_t Ting = Bygd.ting.size(); Midtpaa(Sakboks(0)); const bool bPaa = PaaFlate(Mus); Klikk(); StellSaker(); Sjekk(TEXT("et klikk på lappen åpner saken, og den er borte etter svaret"), bPaa && *Apnet == static_cast<int32>(byskjerm::Ark::Krav) && Saker.Num() == 1 && !Saker[0].fare && Bygd.ting.size() == Ting); Midtpaa(Sakboks(0)); Klikk(); Sjekk(TEXT("lappen fra handelsfolkene åpner besøket"), *Apnet == static_cast<int32>(byskjerm::Ark::Besok)); Hentsaker = nullptr; Apnesak = nullptr; StellSaker(); return true; });
	// beskjedene: like slås sammen, de ligger over panelene og kartet, og et klikk går dit det skjedde
	const auto Hender = [this](Hendelse::Slag S, const Folk* F, const char* Tekst = "", FIntPoint Q = FIntPoint(0, 0)) { Hendelse H; H.slag = S; H.tekst = Tekst; H.x = Q.X; H.y = Q.Y; if (F) { H.folk = F->id; H.navn = F->navn; H.x = F->x; H.y = F->y; } Bygd.hendelser.push_back(H); LesHendelser(); };
	const auto Paamelding = [=, this](int32 I) { const TArray<FMeldeboks> B = Meldebokser(); if (B.IsValidIndex(I)) Midtpaa(B[I].Boks); return B.IsValidIndex(I); };
	Steg.Add([=, this]
	{
		Fart = 0; Meldinger.Reset(); Siste.Reset(); for (int32 I = 0; I < 3; ++I) Hender(Hendelse::Sulten, &Bygd.folk[I]); const FString Ventet = FString(UTF8_TO_TCHAR(Bygd.folk[0].navn.c_str())) + TEXT(" and 2 others are starving");
		Hender(Hendelse::Sulten, &Bygd.folk[0]); Sjekk(TEXT("sulter flere etter hverandre, blir det én beskjed"), Meldinger.Num() == 1 && Meldinger[0].Tekst == Ventet && Meldinger[0].bIlle && Siste.Num() == 1);
		Hender(Hendelse::Varsel, &Bygd.folk[0], (Bygd.folk[0].navn + " is starving and may die soon").c_str()); Hender(Hendelse::Varsel, &Bygd.folk[1], (Bygd.folk[1].navn + " is starving and may die soon").c_str()); Sjekk(TEXT("like varsler slås sammen med riktig tekst"), Meldinger.Num() == 2 && Meldinger[1].Tekst.EndsWith(TEXT(" are starving and may die soon")));
		Hender(Hendelse::Dod, nullptr, "Ned died of old age", FIntPoint(5, 6)); Hender(Hendelse::Dod, nullptr, "Ada died of old age", FIntPoint(7, 6)); Sjekk(TEXT("hvert dødsfall får sin egen beskjed"), Meldinger.Num() == 4);
		Hender(Hendelse::Vaar, nullptr); Hender(Hendelse::Kom, &Bygd.folk[3]); Hender(Hendelse::Dod, nullptr, "Bo died of old age", FIntPoint(8, 6)); Sjekk(TEXT("dødsfall går foran gode nyheter i køen"), Meldinger.Num() == 7 && Meldinger[4].Tekst.StartsWith(TEXT("Bo died")));
		Apne(EPanel::Tall); Mus = FVector2D(4, Vindu.Y * 0.5); return true;
	});
	Vent(0.5); Ta(TEXT("16e_beskjed_over_statistikk"));
	Steg.Add([=, this]
	{
		const TArray<FMeldeboks> B = Meldebokser(); bool bFri = B.Num() >= 1; for (const FMeldeboks& M : B) bFri &= !M.Boks.Treffer(Tallboks()) && !M.Boks.Treffer(Dagsted()) && !M.Boks.Treffer(Sisteknapp()); Sjekk(TEXT("beskjedene synes over statistikken, og dekker verken faner, dagen eller knappene"), bFri);
		Apne(EPanel::Ingen); Aapnekart(true); Meldinger.SetNum(1); return true;
	});
	Vent(0.3); Ta(TEXT("16f_beskjed_over_kartet"));
	Steg.Add([=, this]
	{
		TArray<int32> Sett; bool bDit = true; for (int32 I = 0; I < 3; ++I) { bDit &= Paamelding(0) && PaaFlate(Mus); Klikk(); const FVis* V = Vis.Find(Valgt); bDit &= !bKart && V && FVector2D::Distance(Kameramal, V->Sted - FVector2D(0, 20)) < 1.0; Sett.AddUnique(Valgt); }
		Sjekk(TEXT("klikk på en beskjed går til hver av dem den gjelder, og åpner personkortet"), bDit && Sett.Num() == 3 && !Sett.Contains(0)); Sjekk(TEXT("beskjeden er borte når alle er sett, men står i listen"), Meldinger.IsEmpty() && Siste.Num() == 7); Valgt = 0; return true;
	});
	Steg.Add([=, this] { Meldinger.Reset(); Hender(Hendelse::Dod, nullptr, "Ned died of old age", Rute(Hjem()) + FIntPoint(4, 3)); Paamelding(0); Klikk(); Sjekk(TEXT("er personen borte, går klikket til stedet"), !Valgt && FVector2D::Distance(Kameramal, (FVector2D(Rute(Hjem()) + FIntPoint(4, 3)) + 0.5) * R) < 1.0); Hender(Hendelse::Sulten, &Bygd.folk[1]); Kameramal = Vis.FindChecked(Bygd.folk[1].id).Sted - FVector2D(1400, 60); Mus = FVector2D(4, Vindu.Y * 0.5); return true; }); Vent(1.5); Ta(TEXT("16g_pil_i_kanten"));
	Steg.Add([=, this] { const TArray<FKantpil> K = Kantpiler(); const bool bEn = K.Num() == 1 && K[0].Folk == Bygd.folk[1].id && K[0].Retning == 1; if (bEn) { Midtpaa(K[0].Boks); Klikk(); } Sjekk(TEXT("den som trenger hjelp utenfor bildet, får et ansikt i kanten, og et klikk går dit"), bEn && Valgt == Bygd.folk[1].id && Kantpiler().IsEmpty()); Valgt = 0; Hender(Hendelse::Land, &Bygd.folk[2]); Meldinger.Reset(); Tast(EKeys::N); const bool bTast = Apent == EPanel::Nytt; Tast(EKeys::N); Midtpaa(Nyttikon()); Klikk(); Sjekk(TEXT("N og knappen åpner det som har skjedd"), bTast && Apent == EPanel::Nytt); Midtpaa(Nyttrad(1)); return true; });
	Vent(0.3); Ta(TEXT("16h_det_som_har_skjedd"));
	Steg.Add([=, this] { const size_t Ting = Bygd.ting.size(); Sjekk(TEXT("listen viser det siste, med det nyeste øverst"), Siste.Num() == 10 && Siste.Last().Slag == Hendelse::Land && NyttUnder(Mus) == 1 && !Nyttboks().Treffer(Dagsted())); Klikk(); Sjekk(TEXT("et klikk i listen går dit"), Valgt == Bygd.folk[1].id && Apent == EPanel::Ingen && Bygd.ting.size() == Ting); Valgt = 0; Meldinger.Reset(); Siste.Reset(); Skjedd.Remove(Hendelse::Land); return true; });
	// sak 174: det folk sier, skal kunne leses under beskjedene. Og en beskjed om noe som er over, tas bort
	Steg.Add([=, this] { Zoommal = 4.0; Hender(Hendelse::Kaldt, &Bygd.folk[1]); Hender(Hendelse::Sulten, &Bygd.folk[1]); Hender(Hendelse::Dod, nullptr, "Ned died of old age", FIntPoint(5, 6)); Bygd.folk[1].kulde = 2; return true; });
	Steg.Add([=, this] { for (FMelding& M : Meldinger) M.Tid = 1.0; Kameramal = Vis.FindChecked(Bygd.folk[1].id).Sted + FVector2D(0, 60); return Stegtid > 1.5; }); Ta(TEXT("16i_boble_under_beskjed"));
	Steg.Add([=, this] { bool bFri = Meldebokser().Num() == 3, bEn = false; for (const FBoble& O : Bobler) { const FVector2D A = FraVerden(O.Over - FVector2D(8, 18)), B = FraVerden(O.Over + FVector2D(8, 0)); bEn |= O.Ikon == KALDT; for (const FMeldeboks& M : Meldebokser()) bFri &= !M.Boks.Treffer({A, B - A}); } Sjekk(TEXT("det folk sier, dekkes ikke av beskjedene"), bFri && bEn);
		Bygd.folk[1].kulde = 0; Meldinger.Reset(); TSharedRef<bool> Paa = MakeShared<bool>(true); FMelding M{TEXT("Strangers are on their way"), nullptr, Farge(Gull)}; M.Slag = 999; M.Gjelder = [Paa] { return *Paa; }; Meld(M); StellMeldinger(0.0); const bool bVar = Meldinger.Num() == 1; *Paa = false; StellMeldinger(0.0); Sjekk(TEXT("en beskjed om noe som er over, tas bort, men står i listen"), bVar && Meldinger.IsEmpty() && Siste.Last().Slag == 999);
		Siste.Reset(); Zoommal = UTSIKT; Mus = FVector2D(Vindu.X * 0.5, 4); Fart = 1; return true; });
	Steg.Add([=, this] { Zoommal = UTSIKT; Kameramal = Hjem(); return Stegtid > 1.0; }); Steg.Add([=, this] { Tast(EKeys::M); Sjekk(TEXT("M åpner kartet"), bKart); return true; }); Vent(0.3); Ta(TEXT("17_kart"));
	Steg.Add([=, this] { FVector2D H, S; Kartflate(H, S); Mus = (H + S * FVector2D(0.7, 0.3)) * Flateskala(); Klikk(); const FVector2D V = FVector2D(Kjentland.Min) * R + FVector2D(Kjentland.Size()) * R * FVector2D(0.7, 0.3); Sjekk(TEXT("et klikk på kartet flytter kameraet dit og lukker kartet"), !bKart && !Valgt && FVector2D::Distance(Kameramal, V) < R); Mus = FVector2D(Vindu.X * 0.5, 4); return true; });
	Vent(1.0); Ta(TEXT("18_fra_kartet")); Steg.Add([=, this] { Tast(EKeys::H); return true; }); Steg.Add([=, this] { if (Stegtid < 1.0) return false; Sjekk(TEXT("H går hjem"), FVector2D::Distance(Kamera, Hjem()) < R); return true; });
	// et klikk i tåken sender noen dit, og nytt land lages, vises og meldes
	TSharedRef<int32> Dit = MakeShared<int32>(0); TSharedRef<int32> Stort = MakeShared<int32>(0);
	Steg.Add([this] { Zoommal = 1.0; Mus = FVector2D(Vindu.X * 0.5, 4); return Stegtid > 1.0; }); Ta(TEXT("18c_taake")); TilDet(TEXT("det ble morgen"), 60, [this] { const int32 T = Bygd.tikk % DOGN; return T > 60 && T < 300; });
	Steg.Add([=, this] { *Stort = Kjentland.Area(); const FIntPoint B = Rute(Hjem()); FIntPoint Q = B; while (Bygd.Kjent(Q.X, Q.Y)) --Q.X; Kameramal = FVector2D(Q) * R; *Dit = Bygd.folk[0].id; if (Stegtid < 1.0) return false;
		Valgt = *Dit; Mus = Skjerm(Q.X - 5.5, Q.Y + 0.5); return Stegtid > 1.4; }); Ta(TEXT("18d_klikk_i_taaken"));
	Steg.Add([=, this] { const FIntPoint Q = Rute(TilVerden(Mus)); Klikk(); const Folk* F = Bygd.Finn(*Dit); Sjekk(TEXT("et klikk i tåken gir jobben som utforsker, og målet er der det ble klikket"), F && F->jobb == Jobb::Utforsk && F->gaaDit && F->ox == Q.X && F->oy == Q.Y); for (int32 I = 1; I < 3; ++I) Bygd.GiJobb(Bygd.folk[I].id, Jobb::Utforsk); return true; });
	TilDet(TEXT("noen fant et nytt biom"), 400, [this] { return Skjedd.Contains(Hendelse::Land); });
	Steg.Add([=, this] { Fart = 1; Sjekk(TEXT("det nye landet meldes"), Meldinger.ContainsByPredicate([](const FMelding& M) { return M.Tekst.Contains(TEXT(" found ")); })); Sjekk(TEXT("det kjente landet har vokst"), Kjentland.Area() > *Stort); if (const FVis* V = Vis.Find(Bygd.folk[0].id)) Kameramal = V->Sted; return true; }); Vent(1.0); Ta(TEXT("18e_nytt_land"));
	Steg.Add([=, this] { Aapnekart(true); return true; }); Vent(0.4); Ta(TEXT("18f_kart")); Steg.Add([=, this] { Aapnekart(false); Zoommal = UTSIKT; Kameramal = Hjem(); return Stegtid > 1.0; });
	// land som er sett før: kjent, men uten noen i nærheten
	Steg.Add([=, this] { FIntPoint Best(-1, -1); double Naer = 1e9; const FIntPoint B = Rute(Hjem()); for (int32 Y = Kjentland.Min.Y; Y < Kjentland.Max.Y; ++Y) for (int32 X = Kjentland.Min.X; X < Kjentland.Max.X; ++X) if (Sikt(X, Y) == ESikt::Husket) if (const double D = FVector2D::Distance(FVector2D(X, Y), FVector2D(B)); D < Naer) { Naer = D; Best = FIntPoint(X, Y); }
		if (Best.X < 0 && Stegtid < 60.0) { Fart = 24; return false; } Fart = 1; Sjekk(TEXT("noe land er sett før, men ikke nå"), Best.X >= 0); if (Best.X >= 0) Kameramal = FVector2D(Best) * R; return true; }); Vent(2.5); Ta(TEXT("18b_husket_land"));
	Steg.Add([=, this] { const FIntRect For = Kjentland; const double T0 = FPlatformTime::Seconds(); FinnKjentland(); const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0; Sjekk(*FString::Printf(TEXT("det kjente landet finnes igjen på %.1f ms, %d x %d ruter av %d"), Ms, Kjentland.Width(), Kjentland.Height(), Bygd.B), Ms < 50.0 && FMath::Abs(For.Width() - Kjentland.Width()) < 12 && FMath::Abs(For.Height() - Kjentland.Height()) < 12); return true; });
	// statistikken: alle fanene, en linje som skjules, folk i tabellen, og at den følger med i lagringen
	Steg.Add([=, this]
	{
		const std::string For = Bygd.Lagre(); const auto Pa = [this](int32 Nr) { for (const FTallsted& K : Tallknapper()) if (K.Nr == Nr) { Mus = (K.Boks.Sted + K.Boks.Str * 0.5) * Flateskala(); return TallUnder(Mus) == Nr && PaaFlate(Mus); } return false; };
		Tast(EKeys::P); const bool bP = Apent == EPanel::Tall; Tast(EKeys::P); const bool bIgjen = Apent == EPanel::Ingen; Mus = (Tallikon().Sted + Tallikon().Str * 0.5) * Flateskala(); Klikk(); Sjekk(TEXT("P og knappen åpner statistikken"), bP && bIgjen && Apent == EPanel::Tall);
		bool bAlle = true; for (int32 I = 4; I >= 0; --I) { bAlle &= Pa(FANEN + I); Klikk(); bAlle &= Tallfane == I && Apent == EPanel::Tall; } Sjekk(TEXT("alle fanene i statistikken kan åpnes"), bAlle);
		Tallknapp(FANEN + 1); const bool bVenner = Pa(SIDEN + 3); Klikk(); Sjekk(TEXT("sidene i en fane kan byttes"), bVenner && Tallside == 3 && Tallruter()[0].Kort == gard::stat::Kort::Forhold); Tallknapp(FANEN);
		const FTallsted Rad = Tallruter()[0].Rader[0]; const bool bVist = Vises(Rad.Nr); Mus = (Rad.Boks.Sted + Rad.Boks.Str * 0.5) * Flateskala(); Klikk(); const bool bSkjult = Vises(Rad.Nr) != bVist; Klikk(); Sjekk(TEXT("en linje kan skjules og vises igjen"), bSkjult && Vises(Rad.Nr) == bVist);
		const std::string T = Tall.Lagre(); Tall.Start(Bygd); Tall.Last(T, Bygd); Sjekk(TEXT("statistikken er lik etter lagring og lasting"), Tall.Lagre() == T && T.size() > 1000); Sjekk(TEXT("statistikken endrer ikke bygda"), Bygd.Lagre() == For);
		Pa(ROMMET + 1); Klikk(); return true;
	});
	Vent(0.3); Ta(TEXT("19s_statistikk"));
	for (int32 I = 1; const int32 Side : {1, 10, 11, 12, 13, 15, 20, 21, 30, 33, 40}) { Steg.Add([this, Side] { Tallknapp(FANEN + Side / 10); Tallknapp(SIDEN + Side % 10); return true; }); Vent(0.2); Ta(*FString::Printf(TEXT("19s_statistikk_%d"), I++)); } // fanen, og plassen til siden i den
	// siden til en person, fra tabellen og fra jobbpanelet
	Steg.Add([=, this]
	{
		const auto Pa = [this](int32 Nr) { for (const FTallsted& K : Tallknapper()) if (K.Nr == Nr) { Mus = (K.Boks.Sted + K.Boks.Str * 0.5) * Flateskala(); return TallUnder(Mus) == Nr; } return false; };
		Tallknapp(FANEN + 1); const bool bFolkene = Pa(SIDEN + 5); Klikk(); Mus = (Tallboks().Sted + FVector2D(60, 96)) * Flateskala(); Klikk(); const int32 En = Tallperson; Sjekk(TEXT("et klikk i tabellen åpner siden til personen"), bFolkene && En == Bygd.folk[0].id && Personen()); const bool bNeste = Pa(NESTE); Klikk(); const bool bByttet = Tallperson != En; Pa(FORRIGE); Klikk(); Sjekk(TEXT("man kan bla mellom personene"), bNeste && bByttet && Tallperson == En); const bool bSteg = Pa(DAGTALLET + 1); Klikk(); Sjekk(TEXT("dagboken kan vise noe annet"), bSteg && Tallvalg == 1); return true;
	});
	Vent(0.3); Ta(TEXT("19s_statistikk_person"));
	Steg.Add([=, this]
	{
		const int32 En = Tallperson; Tallknapp(VISDEM); const bool bPanel = Valgt == En && Apent == EPanel::Ingen; Mus = (Tallsnarvei().Sted + Tallsnarvei().Str * 0.5) * Flateskala(); Klikk(); Sjekk(TEXT("jobbpanelet og statistikken åpner hverandre"), bPanel && !Valgt && Apent == EPanel::Tall && Tallperson == En); Tallknapp(TILBAKE); Sjekk(TEXT("tilbake til alle"), !Tallperson && Apent == EPanel::Tall); return true;
	});
	// slektstreet: fire ledd, der én er død og én har dratt, og bygda settes tilbake etterpå
	const TSharedRef<FString> Bygdafoer = MakeShared<FString>(), Boken = MakeShared<FString>();
	Steg.Add([=, this]
	{
		*Bygdafoer = UTF8_TO_TCHAR(Bygd.Lagre().c_str()); *Boken = UTF8_TO_TCHAR(Tall.Lagre().c_str()); const auto Ny = [this](bool bKvinne, bool bGammel, int32 Alder) { const int Id = gard::Juks::NyVoksen(Bygd, bKvinne, bGammel, 12, 12); Bygd.Finn(Id)->alder = Alder; return Id; }; const auto Gift = [this](int A, int B) { for (const auto& [Q, W] : {std::pair(A, B), std::pair(B, A)}) { Folk& F = *Bygd.Finn(Q); F.partner = W; person::Husk(F.person, person::Minne::Par, Bygd.Dag(), Bygd.Finn(W)->navn); } Tall.Folg(Bygd); };
		const auto Barnet = [this](int Mor, int32 Alder) { const int Id = gard::Juks::NyttBarn(Bygd, Mor, 12, 12); Folk& F = *Bygd.Finn(Id); for (const int V : {F.mor, F.far}) if (Folk* Q = Bygd.Finn(V)) person::Husk(Q->person, person::Minne::Barn, Bygd.Dag(), F.navn); F.alder = Alder; if (Alder >= familie::VOKSEN_ALDER) { F.barn = false; F.figur = F.kvinne ? "ida" : "tor"; } Tall.Folg(Bygd); return Id; };
		const auto Fram = [this](int32 N) { gard::Juks::Fram(Bygd, N); Tall.Folg(Bygd); };
		// døden finnes i reglene når gravene gjør det. Før det drar alle
		const auto Dod = [](auto& G, int Id) { if constexpr (requires { G.graver; }) { Folk& F = *G.Finn(Id); person::Avslutt(F.person, person::Dodsfall::Alder, G.Dag()); typename decltype(G.graver)::value_type Gr; Gr.hvem.id = Id; Gr.hvem.navn = F.navn; Gr.dag = G.Dag(); Gr.aar = G.Aar(); Gr.historie = F.person.historie; const std::string Navn1 = F.navn; std::erase_if(G.folk, [Id](const Folk& Q) { return Q.id == Id; }); for (Folk& Q : G.folk) { if (Q.partner == Id || Q.far == Id) person::Dode(Q.person, Id, Navn1, Q.partner == Id ? person::Baand::Partner : person::Baand::Familie, person::Dodsfall::Alder, G.Dag()); if (Q.partner == Id) Q.partner = -1; } G.graver.push_back(Gr); } else gard::Juks::Reis(G, Id); };
		const int M1 = Ny(true, true, 96), F1 = Ny(false, true, 101), M2 = Ny(true, true, 88), F2 = Ny(false, true, 92); Gift(M1, F1); Gift(M2, F2); const int A = Barnet(M1, 24), S1 = Barnet(M1, 18), S2 = Barnet(M1, 13), B = Barnet(M2, 21); Bygd.Finn(A)->jobb = Jobb::Hogg; Tall.Folg(Bygd); Fram(1); Tall.Folg(Bygd); Gift(A, B); Fram(8); Bygd.Finn(A)->jobb = Jobb::Dyrk; Tall.Folg(Bygd); Fram(1); const int C = Barnet(A, 14); Barnet(A, 9); Barnet(A, 3); const int D = Ny(true, false, 25); person::Husk(Bygd.Finn(A)->person, person::Minne::Mester, Bygd.Dag(), "", 4); Dod(Bygd, F1); Tall.Folg(Bygd); Fram(9); Gift(C, D); Barnet(C, 2); Barnet(C, 1);
		person::Husk(Bygd.Finn(A)->person, person::Minne::Fiende, Bygd.Dag(), Bygd.folk[0].navn, 2); gard::Juks::Reis(Bygd, S2); Tall.Folg(Bygd); (void)S1;
		Tallknapp(TILBAKE); bPersontall = false; Tallknapp(PERSONEN + A); const TArray<FSlektskort> K = Slektskort(); int32 Ledd[4] = {}; for (const FSlektskort& Q : K) if (Q.Ledd < 4) ++Ledd[Q.Ledd]; Sjekk(TEXT("slekten har én rad for hvert ledd, også med dem som er borte"), Slekta().ledd == 4 && Ledd[0] == 2 && Ledd[1] == 4 && Ledd[2] == 4 && Ledd[3] == 2 && Slektsrot() == M1);
		const FBoks R1 = Treflate(); bool bFritt = !bHistorie; for (int32 I = 0; I < K.Num(); ++I) { bFritt &= K[I].Boks.Sted.X >= R1.Sted.X && K[I].Boks.Sted.Y >= R1.Sted.Y && K[I].Boks.Sted.X + K[I].Boks.Str.X <= R1.Sted.X + R1.Str.X && K[I].Boks.Sted.Y + K[I].Boks.Str.Y <= R1.Sted.Y + R1.Str.Y; for (int32 Q = 0; Q < I; ++Q) bFritt &= !K[I].Boks.Treffer(K[Q].Boks); } Sjekk(TEXT("ansiktene i slekten står fritt"), bFritt); Sjekk(TEXT("den som er mester, står øverst"), Kjente().Num() == 1 && Kjente()[0].Id == A); Mus = FVector2D(4, Vindu.Y - 4); return true;
	});
	Vent(0.5); Ta(TEXT("19t_slekt"));
	Steg.Add([this] { Trezoom = 4; Mus = (Treflate().Sted + FVector2D(100, 200)) * Flateskala(); Trykk(); Mus -= FVector2D(80, 30) * Flateskala(); return true; }); Vent(0.2); Steg.Add([this] { const bool bDrar = Dra == EDra::Tre; const int32 Hvem = Tallperson; Slipp(); Sjekk(TEXT("treet kan dras uten at noe blir valgt"), bDrar && Tallperson == Hvem && Apent == EPanel::Tall && !bHistorie); Flytttre(FVector2D(-9000, -9000)); const FBoks Fl = Treflate(); bool bSer = false; for (const FSlektskort& K : Slektskort()) bSer |= K.bSynes; Sjekk(TEXT("treet kan ikke dras bort"), bSer); return Fl.Str.X > 100.0; });
	Steg.Add([=, this]
	{
		const auto Pa = [this](int32 Nr) { for (const FTallsted& K : Tallknapper()) if (K.Nr == Nr) { Mus = (K.Boks.Sted + K.Boks.Str * 0.5) * Flateskala(); return TallUnder(Mus) == Nr; } return false; };
				const bool bMidt = Pa(MIDTEN); Klikk(); Sjekk(TEXT("treet kan settes midt på igjen"), bMidt && Trezoom < 4 && !bHistorie); const bool bHist = Pa(HISTORIEN); Klikk(); const TArray<FLivslinje> L = Livslinjer(); Livsrull = Livsmaks(); const TArray<FLivsrad> R1 = Livsrader(L, Livsrull); Sjekk(TEXT("livshistorien kan åpnes, og hele kan leses"), bHist && bHistorie && L.Num() > 8 && R1.Num() && R1.Last().Nr == L.Num() - 1); Livsrull = 0; bool bPlass = Livskort().Num() > 4; for (const FLivskort& K : Livskort()) for (const FLivskort& Q : Livskort()) bPlass &= K.Id == Q.Id || !K.Boks.Treffer(Q.Boks); Sjekk(TEXT("familien får plass ved siden av historien"), bPlass);
		// knapper og folk som ligger bak, skal ikke få klikkene
		const int32 Hvem = Tallperson; for (const FVector2D& Q : {FVector2D(40, 520), FVector2D(480, 534), FVector2D(6, 30), FVector2D(900, 532)}) { Mus = Q * Flateskala(); Klikk(); } Sjekk(TEXT("det som er bak slekten, får ingen klikk"), Apent == EPanel::Tall && Tallperson == Hvem && !Valgt && Dra == EDra::Ingen); Mus = FVector2D(4, Vindu.Y - 4); return true;
	});
	Vent(0.3); Ta(TEXT("19t_slekt_historie")); Steg.Add([this] { Tallknapp(MIDTEN); Trezoom = 0; return !bHistorie; }); Vent(0.3); Ta(TEXT("19t_slekt_langt")); Steg.Add([this] { Trezoom = 4; return true; }); Vent(0.3); Ta(TEXT("19t_slekt_naer")); Steg.Add([this] { Tallknapp(MIDTEN); return true; });
	Steg.Add([=, this]
	{
		const auto Pa = [this](int32 Nr) { for (const FTallsted& K : Tallknapper()) if (K.Nr == Nr) { Mus = (K.Boks.Sted + K.Boks.Str * 0.5) * Flateskala(); return TallUnder(Mus) == Nr; } return false; };
		const int32 En = Tallperson, Rot = Slektsrot(); int32 Barn1 = 0, Borte1 = 0, Gift1 = 0; for (const FSlektskort& K : Slektskort()) { if (K.Ledd == 2 && !Barn1) Barn1 = K.Id; if (K.Ledd == 0 && !Bygd.Finn(K.Id)) Borte1 = K.Id; if (K.Ledd == 1 && K.Make >= 0) Gift1 = K.Id; }
		const bool bTil = Pa(PERSONEN + Barn1); Klikk(); Sjekk(TEXT("et klikk på et ansikt åpner livshistorien, og slekten blir stående"), bTil && Barn1 && Tallperson == Barn1 && bHistorie && Slektsrot() == Rot && Treflate().Har(Treselv()));
		bool bAlle = true; for (const FSlektskort& K : Slektskort()) { Tallknapp(MIDTEN); Tallknapp(PERSONEN + K.Id); bAlle &= Tallperson == K.Id && bHistorie && Bladet() && Treflate().Har(Treselv()); } Sjekk(TEXT("hvert ansikt har en livshistorie"), bAlle);
		Tallknapp(PERSONEN + Borte1); Sjekk(TEXT("den som er borte, har fortsatt en slekt og en historie"), Borte1 && Livssiden() && !Personen() && Livslinjer().Num() > 0 && Livslinjer().Last().bEtter); const bool bTilbake = Pa(TILTREET); Klikk(); Sjekk(TEXT("knappen under fører tilbake til treet"), bTilbake && !bHistorie && Slektsrot() == Rot); Tallknapp(PERSONEN + Gift1); const bool bEgen = Pa(EGNE); Klikk(); Sjekk(TEXT("den som er giftet inn, har sin egen slekt"), bEgen && Tallperson == Gift1 && Slektsrot() != Rot && Slekta().Finn(Gift1) >= 0); const slekt::Skjold V1 = slekt::Vaapen(*Tall.bok.Finn(Rot)), V2 = slekt::Vaapen(*Tall.bok.Finn(Slektsrot())); Sjekk(TEXT("to slekter har hvert sitt skjold"), !(V1 == V2) && V1 == slekt::Vaapen(*Tall.bok.Finn(Rot)));
		Tallknapp(PERSONEN + Borte1); Mus = FVector2D(4, Vindu.Y - 4); return En != 0;
	});
	Vent(0.4); Ta(TEXT("19t_slekt_borte")); Steg.Add([this] { Tallknapp(TILBAKE); return true; });
	Steg.Add([this] // en stor slekt: seks ledd, der de fleste gifter seg og får flere barn
	{
		std::vector<int> Ledd1; Ledd1.push_back(gard::Juks::NyVoksen(Bygd, true, true, 12, 12)); Bygd.Finn(Ledd1[0])->alder = 400; const int32 Forst = Ledd1[0]; for (int32 L = 0; L < 5; ++L)
		{
			std::vector<int> Neste1; for (size_t I = 0; I < Ledd1.size() && Neste1.size() < 26; ++I)
			{
				if (L && I % 4 == 3) continue; const int En = Ledd1[I], To = gard::Juks::NyVoksen(Bygd, !Bygd.Finn(En)->kvinne, L < 2, 12, 12); Folk &A = *Bygd.Finn(En), &B = *Bygd.Finn(To); A.partner = To; B.partner = En; B.alder = A.alder; const int Mor = A.kvinne ? En : To;
				for (size_t K = 0; K < 2 + (I + static_cast<size_t>(L)) % 2; ++K) { const int Id = gard::Juks::NyttBarn(Bygd, Mor, 12, 12); if (Id < 0) continue; Folk& F = *Bygd.Finn(Id); if (L < 4) { F.barn = false; F.figur = F.kvinne ? "ida" : "tor"; } F.alder = L < 4 ? 320 - 60 * L : 8 + static_cast<int>(K) * 6; Neste1.push_back(Id); }
			}
			Tall.Folg(Bygd); Ledd1 = Neste1;
		}
		for (size_t I = 0; I < Ledd1.size(); I += 9) gard::Juks::Reis(Bygd, Ledd1[I]); Tall.Folg(Bygd); bPersontall = false; bHistorie = false; Tallknapp(PERSONEN + Forst); bHistorie = false; Sentrer();
		const slekt::Dynasti& D = Slekta(); int32 Feil1 = 0; for (const FSlektskort& K : Slektskort()) { Tallknapp(PERSONEN + K.Id); Feil1 += Tallperson != K.Id || !Treflate().Har(Treselv()) || Slektsrot() != Forst; } Sjekk(TEXT("en stor slekt får plass, og alle kan velges"), D.ledd == 6 && D.folk.size() > 60 && !Feil1);
		Tallknapp(MIDTEN); const FBoks Fl = Treflate(); Treflytt = FVector2D(0.0, 3.0 * 79.0); Flytttre(FVector2D::ZeroVector); Mus = (Fl.Sted + Fl.Str * 0.5) * Flateskala(); const FVector2D For = Treutsnitt(); Tallhjul(-1); const bool bNaer = Trezoom == 3 && (Treutsnitt() - For).Size() < 1.0; Tallhjul(1); Sjekk(TEXT("hjulet zoomer der musa er"), bNaer && Trezoom == 2 && (Treutsnitt() - For).Size() < 1.0);
		Tallknapp(PERSONEN + Ledd1.back()); Tallknapp(MIDTEN); Mus = FVector2D(4, Vindu.Y - 4); return true;
	});
	Vent(0.5); Ta(TEXT("19t_slekt_stor")); Steg.Add([this] { Trezoom = 0; Treflytt = FVector2D::ZeroVector; return true; }); Vent(0.4); Ta(TEXT("19t_slekt_stor_langt")); Steg.Add([this] { for (const FSlektskort& K : Slektskort()) if (K.Ledd == 1) { Tallknapp(PERSONEN + K.Id); break; } Folk& F = *Bygd.Finn(Tallperson); for (int32 I = 0; I < 30; ++I) { person::Husk(F.person, I % 3 ? person::Minne::Venn : person::Minne::Fiende, Bygd.Dag(), Bygd.folk[static_cast<size_t>(I)].navn, 2); Tall.Folg(Bygd); } Mus = (Livsboken().Sted + FVector2D(200, 200)) * Flateskala(); for (int32 I = 0; I < 40; ++I) Tallhjul(1); const int32 Nederst = Livsrull; Tallhjul(-1); Sjekk(TEXT("en lang livshistorie kan rulles"), Nederst > 5 && Nederst == Livsmaks() && Livsrull < Nederst); Mus = FVector2D(4, Vindu.Y - 4); return true; }); Vent(0.4); Ta(TEXT("19t_slekt_lang_historie")); Steg.Add([this] { Tallknapp(TILBAKE); Tallknapp(FANEN + 1); Tallknapp(SIDEN + 6); Sjekk(TEXT("de som er borte, har sin egen liste"), Tallslag() == TALL_MINNER && Tallrader().Num() >= 2); return true; }); Vent(0.3); Ta(TEXT("19t_borte"));
	Steg.Add([=, this] { Tallknapp(FANEN); bPersontall = true; Bygd.Last(TCHAR_TO_UTF8(**Bygdafoer)); Tall.Last(TCHAR_TO_UTF8(**Boken), Bygd); Velg(Bygd.folk[0].id, true); const int32 Hvem = Valgt; Mus = (Slektsnarvei().Sted + Slektsnarvei().Str * 0.5) * Flateskala(); return Hvem != 0; }); Vent(0.3); Ta(TEXT("19t_knappen")); Steg.Add([=, this] { const int32 Hvem = Valgt; Klikk(); Sjekk(TEXT("knappen i jobbpanelet åpner familien"), Hvem && Tallperson == Hvem && Livssiden() && !bHistorie); Mus = FVector2D(4, Vindu.Y - 4); return true; }); Vent(0.3); Ta(TEXT("19t_slekt_liten")); Steg.Add([this] { Tallknapp(TILBAKE); bPersontall = true; return true; });
	Steg.Add([=, this] { Tast(EKeys::Escape); Sjekk(TEXT("Esc lukker statistikken"), Apent == EPanel::Ingen && !bMeny); Tallfane = Tallrom = 0; return true; });
	Biomer(TEXT("19"));
	Steg.Add([this] { Bildetid.Sort(); const double M = Bildetid[Bildetid.Num() / 2]; UE_LOG(LogTemp, Display, TEXT("SELVTEST TALL %.1f ms per bilde med hele skogen, dag %d, ved %lld, stein %lld, mat %lld, folk %d"), M * 1000.0, Bygd.Dag(), Bygd.laget[VED], Bygd.laget[STEIN], Bygd.laget[KAAL], static_cast<int32>(Bygd.folk.size())); Sjekk(TEXT("under 17 ms per bilde"), M < 0.017);
		TSet<FString> Slag1; for (const FString& B : Brukt) Slag1.Add(B.Right(2)); Sjekk(*FString::Printf(TEXT("animasjoner i bruk: %d bilder"), Brukt.Num()), Slag1.Contains(TEXT("_1")) && Slag1.Contains(TEXT("_2")) && Slag1.Contains(TEXT("_b")) && Slag1.Contains(TEXT("_m")) && Slag1.Contains(TEXT("_f")) && Slag1.Contains(TEXT("_o")) && Slag1.Contains(TEXT("_s")));
		const std::string S = Bygd.Lagre(); gard::Bygd N; Sjekk(TEXT("lagring og lasting gir samme bygd"), N.Last(S) && N.Lagre() == S); return true; });
}

void ASkog::KjorTest(double Dt)
{
	Stegtid += Dt; if (Testpause > 0.0) { Testpause -= Dt; return; }
	if (Stegnr < Steg.Num()) { if (Steg[Stegnr]()) { ++Stegnr; Stegtid = 0.0; } return; }
	UE_LOG(LogTemp, Display, TEXT("SELVTEST FERDIG %d feil"), Feil); FPlatformMisc::RequestExitWithStatus(false, Feil ? 1 : 0); bTest = Stegnr == 0; Steg.Reset(); Stegnr = 0;
}
