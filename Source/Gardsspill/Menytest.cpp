// Prøver forsiden, menyen og lagringene med en liksommus, slik en spiller klikker. Kjøres med -Selvtest -Forside, og bruker bare filer i bildemappen sin
// Med -Gammel=<mappe> hentes også gamle lagringer derfra, så en kopi av en ekte bygd kan prøves
#include "Meny.h"
#include "Peker.h"
#include "Utvikler.h"

#include "GameFramework/GameUserSettings.h"
#include "HAL/PlatformProcess.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

using namespace gard;
using arkiv::Svar;

void FMeny::LagTest()
{
	using FI = FInputKeyEventArgs; using FFiler = TMap<FString, TArray<uint8>>;
	const auto Steg1 = [this](TFunction<void()> F) { S.Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double T) { S.Steg.Add([this, T] { return S.Stegtid > T; }); };
	const auto Ta1 = [=, this](const TCHAR* N) { Vent(0.35); S.Steg.Add([this, N] { S.Bilde(N); return true; }); };
	const auto Sjekk = [this](const TCHAR* N, bool b) { S.Sjekk(N, b); };
	const auto Tast1 = [this](const FKey& K) { S.InputKey(FI::CreateSimulated(K, IE_Pressed, 1.0f)); S.InputKey(FI::CreateSimulated(K, IE_Released, 0.0f)); };
	const auto Klikk = [=, this](FVector2D M) { S.Mus = M; Tast1(EKeys::LeftMouseButton); };
	// klikker midt på en knapp. Den må finnes, være på skjermen og ligge øverst der det klikkes
	const auto Paa = [=, this](int32 Id) { Legg(); for (const FKnapp& K : Knapper) if (K.Id == Id) { const FVector2D M = K.B.Sted + (Id >= RAD && Id < SLETT ? FVector2D(50, 20) : K.B.Str * 0.5), E = K.B.Sted + K.B.Str; if (K.B.Sted.X < 0 || K.B.Sted.Y < 0 || E.X > S.Flatebredde() || E.Y > 540.0 || Under(M * S.Flateskala()) != Id) return false; Klikk(M * S.Flateskala()); return true; } return false; };
	const auto Finnes = [this](int32 Id, bool bPaa) { Legg(); for (const FKnapp& K : Knapper) if (K.Id == Id) return K.bAv != bPaa; return false; };
	const auto Skriv = [this](const TCHAR* T) { for (; *T; ++T) S.Tegnet(*T); };
	const auto Naa = [this] { return S.Bygd.Lagre(); };
	const auto Sti = [this](const std::string& F, const TCHAR* E = TEXT(".town")) { return S.Lagring->Mappe / Ord8(F) + E; };
	const auto Innhold = [](const FString& F) { TArray<uint8> A; FFileHelper::LoadFileToArray(A, *F, FILEREAD_Silent); return A; };
	const auto Filer = [=, this](const std::string& Uten = std::string()) { FFiler U; TArray<FString> A; IFileManager::Get().FindFiles(A, *(S.Lagring->Mappe / TEXT("*.*")), true, false); for (const FString& N : A) if (Uten.empty() || !N.StartsWith(Ord8(Uten) + TEXT("."))) U.Add(N, Innhold(S.Lagring->Mappe / N)); return U; };
	const auto Like = [](const FFiler& A, const FFiler& B) { if (A.Num() != B.Num()) return false; for (const auto& [N, I] : A) if (const TArray<uint8>* J = B.Find(N); !J || *J != I) return false; return true; };
	const auto Bygden = [this](const std::string& F) { arkiv::Fil U; TArray<uint8> A; FFileHelper::LoadFileToArray(A, *(S.Lagring->Mappe / Ord8(F) + TEXT(".town")), FILEREAD_Silent); return arkiv::Pakkut(std::string(reinterpret_cast<const char*>(A.GetData()), A.Num()), U) == Svar::Hel ? U.deler["bygd"] : std::string(); };
	const auto Nr = [this](const std::string& F) { return Liste.IndexOfByPredicate([&](const FLagret& L) { return L.Fil == F; }); };
	const auto Gaa = [this](int32 Dager) { S.Start = 0.0; S.Fart = 0; const int32 Til = S.Bygd.Dag() + Dager; while (S.Bygd.Dag() < Til) { S.Bygd.Tikk(); S.Tall.Folg(S.Bygd, S.Bygd.teller); } };
	// bygda er den som ble lagret, og har bare gått videre de tikkene som er gått siden den ble åpnet
	const auto Fortsatt = [=, this](const std::string& Fra) { Bygd N; if (!N.Last(Fra) || S.Bygd.tikk - N.tikk > 300) return false; while (N.tikk < S.Bygd.tikk) N.Tikk(); return N.Lagre() == Naa(); };
	// det som huskes fra steg til steg
	struct FHusk { std::string En, To, A, B, C, Tall; FFiler F; int32 I = 0, Tikk = 0; }; const TSharedRef<FHusk> H = MakeShared<FHusk>();

	// ------------------------------------------------ forsiden uten lagringer
	Ta1(TEXT("70_forside_tom"));
	Steg1([=, this] { Sjekk(TEXT("spillet starter på forsiden, uten at en bygd er i gang"), Side == ESide::Hjem && bFramside && S.bMeny && !S.bSpiller); Sjekk(TEXT("spillet tar imot bokstaver fra tastaturet"), Cast<USkogvindu>(S.GetWorld()->GetGameViewport()) != nullptr);
		Sjekk(TEXT("uten lagringer er det ingen «Continue», og «Load game» er av"), !Finnes(FORTSETT, true) && Finnes(HENT, false) && Finnes(NY, true) && Finnes(VALG, true) && Finnes(AVSLUTT, true)); H->Tikk = S.Bygd.tikk; Paa(HENT); Sjekk(TEXT("en knapp som er av, gjør ingenting"), Side == ESide::Hjem); Tast1(EKeys::Escape); Sjekk(TEXT("Escape lukker ikke forsiden"), Side == ESide::Hjem); });
	Vent(0.5); Steg1([=, this] { Sjekk(TEXT("bygda bak forsiden står stille og lagres aldri"), S.Bygd.tikk == H->Tikk && S.Lagre() && Filer().IsEmpty()); });
	// innstillingene
	Steg1([=, this] { Sjekk(TEXT("«Settings» åpnes"), Paa(VALG) && Side == ESide::Valg); Sjekk(TEXT("lydstyrken kan endres"), Paa(STYRKE + 3) && FMath::IsNearlyEqual(S.Lyd->Volum, 0.4f) && !S.Lyd->bStille); Sjekk(TEXT("lyden kan slås av"), Paa(LYD) && S.Lyd->bStille); S.Lyd->Volum = 1.0f; S.Lyd->bStille = false; S.LesValg(); Sjekk(TEXT("lydvalget huskes"), FMath::IsNearlyEqual(S.Lyd->Volum, 0.4f) && S.Lyd->bStille); Sjekk(TEXT("skjermvalget kan trykkes"), Paa(SKJERM)); }); Ta1(TEXT("71_innstillinger"));
	Steg1([=, this] { Paa(LYD); Paa(STYRKE + 9); Sjekk(TEXT("lyden er på igjen"), !S.Lyd->bStille && FMath::IsNearlyEqual(S.Lyd->Volum, 1.0f)); Tast1(EKeys::Escape); Sjekk(TEXT("Escape går tilbake til forsiden"), Side == ESide::Hjem); });

	// styrken til hver del, autolagringen og det som huskes
	Steg1([=, this] { Paa(VALG); const bool bSnakk = S.Lyd->bSnakk; if (!bSnakk) Sjekk(TEXT("raden for stemmene er skjult mens de er av"), !Finnes(STYRKE + 20, true) && !Finnes(STYRKE + 20, false) && !Finnes(DEMP + 1, true) && !Finnes(DEMP + 1, false) && Finnes(STYRKE + 30, true)); S.Lyd->bSnakk = true; bool bHver = true; for (int32 J = 0; J < 3; ++J) { bHver &= Paa(STYRKE + 10 + J * 10 + 2 + J) && FMath::IsNearlyEqual(Lyddel(J).Volum, 0.3f + 0.1f * J) && !Lyddel(J).bAv; bHver &= Paa(DEMP + J) && Lyddel(J).bAv && Lyddel(J).Styrke() == 0.0f && FMath::IsNearlyEqual(Lyddel(J).Volum, 0.3f + 0.1f * J); } Sjekk(TEXT("musikk, stemmer og lyder har hver sin styrke, og kan slås av hver for seg"), bHver && FMath::IsNearlyEqual(S.Lyd->Volum, 1.0f) && !S.Lyd->bStille); Paa(DEMP + 1); S.Lyd->bSnakk = bSnakk;
		Sjekk(TEXT("autolagringen kan endres"), S.Autodager == 1 && Paa(AUTO) && S.Autodager == 3 && Paa(AUTO) && S.Autodager == 0); S.Vindusvalg = FIntPoint(1600, 900); S.LagreValg(); for (int32 J = 0; J < 3; ++J) Lyddel(J) = ULyd::FDel(); S.Autodager = 1; S.Vindusvalg = FIntPoint(1280, 720); S.LesValg();
		Sjekk(TEXT("alle valgene huskes"), Lyddel(0).bAv && !Lyddel(1).bAv && Lyddel(2).bAv && FMath::IsNearlyEqual(Lyddel(0).Volum, 0.3f) && FMath::IsNearlyEqual(Lyddel(1).Volum, 0.4f) && FMath::IsNearlyEqual(Lyddel(2).Volum, 0.5f) && S.Autodager == 0 && S.Vindusvalg == FIntPoint(1600, 900)); }); Ta1(TEXT("89_flere_innstillinger"));
	Steg1([=, this] { TArray<int32> B; FIntPoint N(960, 540); for (int32 I = 0; I < 5; ++I) { N = Storre(N, FIntPoint(2560, 1440)); B.Add(N.X); } Sjekk(TEXT("størrelsene på vinduet går i ring, og alle er mindre enn skjermen"), B == TArray<int32>({1280, 1600, 1920, 960, 1280}) && Storre(FIntPoint(1000, 600), FIntPoint(1366, 768)) == FIntPoint(1280, 720) && Storre(FIntPoint(1280, 720), FIntPoint(1366, 768)) == FIntPoint(960, 540)); });
	Steg1([=, this] { FFileHelper::SaveStringToFile(TEXT("7 1"), *S.Fil(TEXT("lyd.txt"))); S.LesValg(); Sjekk(TEXT("lydvalget fra forrige utgave gjelder fortsatt"), FMath::IsNearlyEqual(S.Lyd->Volum, 0.7f) && S.Lyd->bStille && S.Autodager == 1 && !Lyddel(0).bAv && FMath::IsNearlyEqual(Lyddel(0).Volum, 1.0f)); FFileHelper::SaveStringToFile(TEXT("tull -5 x 99"), *S.Fil(TEXT("lyd.txt"))); S.LesValg(); Sjekk(TEXT("en ødelagt fil gir vanlige valg"), FMath::IsNearlyEqual(S.Lyd->Volum, 1.0f) && S.Autodager == 1 && S.Vindusvalg == FIntPoint(1280, 720)); S.Lyd->bStille = false; S.LagreValg(); Tast1(EKeys::Escape); });

	Steg1([=, this] { Paa(VALG); const bool bFor = S.Musepeker->Stor(); const bool bByttet = Paa(PEKER) && S.Musepeker->Stor() != bFor; S.Musepeker->Hent(); Sjekk(TEXT("størrelsen på musepekeren kan endres, og huskes"), !bFor && bByttet && S.Musepeker->Stor()); }); Vent(0.2);
	Steg1([=, this] { const int32 Stor1 = S.Musepeker->Skala(); Paa(PEKER); S.Musepeker->Steg(); Sjekk(TEXT("musepekeren blir større, og liten igjen"), Stor1 == S.Musepeker->Skala() + 1 && !S.Musepeker->Stor()); Tast1(EKeys::Escape); });

	// siden med taster
	Steg1([=, this] { Paa(VALG); bool bPlass = true; const bool bApnet = Paa(TASTER) && Side == ESide::Taster; int32 N = 0; for (; Ramme().Str.Y - 50.0 > Valgrad(0) + N * 22.0; ++N) bPlass &= Tastrad(N, false) <= Ramme().Str.X - 40.0; Sjekk(TEXT("«Controls» åpnes fra innstillingene, og alle tastene får plass"), bApnet && bPlass && N == 17); }); Ta1(TEXT("90_taster"));
	Steg1([=, this] { Tast1(EKeys::Escape); const bool bValg = Side == ESide::Valg; Tast1(EKeys::Escape); Sjekk(TEXT("Escape går tilbake til innstillingene, og så til forsiden"), bValg && Side == ESide::Hjem); });

	// versjonshistorikken. Den som aldri har spilt før, får ikke beskjed om noe nytt
	Steg1([=, this] { Sjekk(TEXT("versjonshistorikken er lest, og alt i den kan vises"), !Utgaver.empty()); bool bTegn = true; for (const auto& U : Utgaver) for (const auto& L : U.linjer) for (const TCHAR C : Ord8(L.tekst)) bTegn &= C == ' ' || S.P->Har(C); Sjekk(TEXT("skriften har alle tegnene i den"), bTegn); Sjekk(TEXT("første gang er ingenting merket som nytt"), !Usett() && Finnes(NYTT, true)); Sett = "0.1"; Sjekk(TEXT("er det kommet en ny utgave, er knappen merket"), Usett()); }); Ta1(TEXT("87_noe_nytt"));
	Steg1([=, this] { Sjekk(TEXT("«What's new» åpnes, med den nyeste øverst"), Paa(NYTT) && Side == ESide::Nytt && Nyhetslinjer.Num() > 3 && Nyhetslinjer[0].Tekst == TEXT("Version ") + Ord8(Utgaver[0].nummer) && !Nyhetslinjer[0].Dato.IsEmpty()); int32 Nye = 0, Tittel = 0; bool bPlass = true; for (const FNyhetslinje& L : Nyhetslinjer) { Tittel += !L.Dato.IsEmpty(); Nye += L.bNy; bPlass &= S.P->Bredde(L.Tekst) <= 440.0; } Sjekk(TEXT("alle utgavene er med, og bare de usette er merket"), Tittel == static_cast<int32>(Utgaver.size()) && Nye == Tittel - 1); Sjekk(TEXT("linjene får plass"), bPlass); }); Ta1(TEXT("88_nyheter"));
	Steg1([=, this] { for (int32 I = 0; I < 200; ++I) Tast1(EKeys::MouseScrollDown); Sjekk(TEXT("listen ruller til slutten og stopper der"), Rull == FMath::Max(0, Nyhetslinjer.Num() - Synlige())); Tast1(EKeys::Escape); Sjekk(TEXT("etterpå er merket borte"), Side == ESide::Hjem && !Usett()); Sett = "0.1"; LesNyheter(); Sjekk(TEXT("det huskes til neste gang"), !Usett() && Sett == Utgaver[0].nummer); });

	// ------------------------------------------------ nytt spill med eget navn
	Steg1([=, this] { Sjekk(TEXT("«New game» spør om et navn, og foreslår ett"), Paa(NY) && Side == ESide::Ny && !Navn.IsEmpty()); const FString For = Navn; Sjekk(TEXT("«Another name» gir et annet"), Paa(ANNETNAVN) && Navn != For); }); Ta1(TEXT("72_nytt_spill"));
	Steg1([=, this] { Skriv(TEXT(" Blåbærøya")); Sjekk(TEXT("det første tegnet erstatter forslaget, og æ, ø og å virker"), Navn == TEXT("Blåbærøya")); Tast1(EKeys::BackSpace); Sjekk(TEXT("slettetasten tar én bokstav"), Navn == TEXT("Blåbærøy")); S.Tegnet(TCHAR(0x4e00)); S.Tegnet(TCHAR(10)); Sjekk(TEXT("tegn skriften ikke har, slippes ikke inn"), Navn == TEXT("Blåbærøy"));
		Skriv(TEXT("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaa")); Sjekk(TEXT("navnet stopper før det blir for langt til feltet"), Navn.Len() == 22 && S.P->Bredde(Navn) < 180.0); while (!Navn.IsEmpty()) Tast1(EKeys::BackSpace); Tast1(EKeys::Enter); Sjekk(TEXT("uten navn går det ikke an å starte"), Finnes(START, false) && !S.bSpiller && Side == ESide::Ny); Skriv(TEXT("Blåbærøya")); });
	Ta1(TEXT("73_navn_skrevet"));
	Steg1([=, this] { Sjekk(TEXT("vinteren er vanlig når ingenting er valgt"), Vinter == Vanskelighet::Vanlig); bool bAlle = true; for (int32 I = 0; I < 3; ++I) bAlle &= Paa(VINTER + I) && static_cast<int32>(Vinter) == I && Navn == TEXT("Blåbærøya"); Sjekk(TEXT("vinteren kan velges, og navnet blir stående"), bAlle); Paa(TILBAKE); Paa(NY); Sjekk(TEXT("valget begynner på nytt når siden åpnes igjen"), Vinter == Vanskelighet::Vanlig); Skriv(TEXT("Blåbærøya")); Paa(VINTER + 2); }); Ta1(TEXT("92_hard_vinter"));
	Steg1([=, this] { Sjekk(TEXT("bygda får vinteren som er valgt, og den lagres"), [&] { Bygd A, L; A.NyVerden(7, 41); A.vanskelighet = Vinter; return A.Vinterdager() == tall::VINTERDAGER[2] && L.Last(A.Lagre()) && L.vanskelighet == Vanskelighet::Hard; }()); Paa(VINTER + 1); });
	// hvem som bestemmer: nivåene, ett og ett område, og at valget følger med inn i bygda
	Steg1([=, this] { const auto Lyser = [this](int32 Id) { Legg(); const FKnapp* K = Knapper.FindByPredicate([Id](const FKnapp& Q) { return Q.Id == Id; }); return K && K->bGull; }; Sjekk(TEXT("«Who decides?» åpnes, og Normal er valgt"), Paa(STYRE) && Side == ESide::Styre && Lyser(NIVAA + 2) && Styrevalg == selvstyre::Vanlig());
		bool bAlle = true; for (int32 I = 0; I < 5; ++I) bAlle &= Paa(NIVAA + I) && Styrevalg == selvstyre::Oppsett(static_cast<selvstyre::Nivaa>(I)) && Lyser(NIVAA + I); Sjekk(TEXT("nivåene setter alle områdene"), bAlle); Paa(NIVAA + 2); });
	Vent(0.2); Ta1(TEXT("93_hvem_bestemmer"));
	Steg1([=, this] { Sjekk(TEXT("ett område kan byttes for seg, og da er blandingen din egen"), Paa(OMRAADE + 5) && Paa(OMRAADE + 9) && Styrevalg[2] && Styrevalg[4] && selvstyre::Nivaaet(Styrevalg) == selvstyre::Nivaa::Eget); }); Vent(0.2); Ta1(TEXT("93b_egen_blanding"));
	Steg1([=, this] { Sjekk(TEXT("«Done» går tilbake, og navnet står der fortsatt"), Paa(TILBAKE) && Side == ESide::Ny && Navn == TEXT("Blåbærøya")); }); Vent(0.2); Ta1(TEXT("93c_nytt_spill"));
	Steg1([=, this] { Sjekk(TEXT("«Start» lager bygda"), Paa(START) && S.bSpiller && !S.bMeny && Side == ESide::Ingen && !bFramside && S.Bygd.folk.size() == 4 && S.Start > 0.0 && Ord8(S.Lagring->Naa.by) == TEXT("Blåbærøya")); Sjekk(TEXT("bygda fikk blandingen som ble valgt"), S.Bygd.selvstyre == Styrevalg && S.Bygd.selvstyre[2] && !S.Bygd.selvstyre[3]); Apne(ESide::Pause); Sjekk(TEXT("valget kan endres fra pausemenyen"), Paa(STYRE) && Paa(NIVAA + 2) && S.Bygd.selvstyre == selvstyre::Vanlig()); Tast1(EKeys::Escape); Sjekk(TEXT("Escape går tilbake til pausemenyen"), Side == ESide::Pause); Lukk(); S.Start = 1.0; S.Lyd->bStille = true; });

	// ------------------------------------------------ automatisk lagring, og lagre for hånd
	Steg1([=, this] { S.Start = 0.0; S.Zoom = S.Zoommal = S.UTSIKT; Gaa(1); }); Vent(0.2);
	Steg1([=, this] { Sjekk(TEXT("bygda lagres av seg selv hver nye dag"), S.Lagring->Lesauto() == Naa() && Filer().Num() == 1); Tast1(EKeys::Escape); Sjekk(TEXT("Escape åpner menyen"), Side == ESide::Pause && S.bMeny); S.Fart = 4; H->Tikk = S.Bygd.tikk; }); Ta1(TEXT("74_pause"));
	Steg1([=, this] { Sjekk(TEXT("tiden står mens menyen er åpen"), S.Bygd.tikk == H->Tikk); S.Fart = 0; Sjekk(TEXT("«Save game» åpnes, og viser ikke den automatiske"), Paa(LAGRE) && Side == ESide::Lagre && Liste.IsEmpty() && Navn == TEXT("Blåbærøya")); Skriv(TEXT("Before winter")); }); Ta1(TEXT("75_lagre_tom"));
	Steg1([=, this] { Sjekk(TEXT("bygda lagres med et eget navn"), Paa(NYLAGRING) && Side == ESide::Pause && !bSagtFeil); H->En = S.Lagring->Fillagret; H->A = Naa(); Sjekk(TEXT("det som ligger på disken, er bygda"), Bygden(H->En) == H->A && H->En != S.Lagring->Autofil()); }); Ta1(TEXT("76_lagret"));
	Steg1([=, this] { Sjekk(TEXT("lagringen fikk et bilde"), IFileManager::Get().FileSize(*S.Lagring->Bildefil(H->En)) > 1000); Tast1(EKeys::Escape); Sjekk(TEXT("Escape lukker menyen, og bygda er urørt"), Side == ESide::Ingen && !S.bMeny && Naa() == H->A); Gaa(3); }); Vent(1.2);
	Steg1([=, this] { Tast1(EKeys::Escape); Paa(LAGRE); Skriv(TEXT("Second")); Tast1(EKeys::Enter); H->To = S.Lagring->Fillagret; H->B = Naa(); Sjekk(TEXT("Enter lagrer også, i en ny fil"), H->To != H->En && Bygden(H->To) == H->B && Bygden(H->En) == H->A && H->A != H->B); }); Vent(0.3);

	// ------------------------------------------------ lagre over: spør først, og bare den valgte endres
	Steg1([=, this] { Gaa(1); }); Vent(0.2); Steg1([=, this] { H->C = Naa(); H->F = Filer(); Paa(LAGRE);
		{
			// tre lagringer rett etter hverandre, og så den første en gang til. De fleste havner i samme sekund
			const FString M = FPaths::ProjectSavedDir() / TEXT("Testdata/samme_sekund"); IFileManager::Get().DeleteDirectory(*M, false, true); FLagring L(M); std::string Fil[3]; for (std::string& N : Fil) { L.Lagre("", TEXT("A"), S.Bygd); N = L.Fillagret; FPlatformProcess::Sleep(0.02f); } L.Lagre(Fil[0], TEXT("A"), S.Bygd);
			const TArray<FLagret> A = L.Alle(); Sjekk(TEXT("lagringer i samme sekund står i riktig rekkefølge"), A.Num() == 3 && A[0].Fil == Fil[0] && A[1].Fil == Fil[2] && A[2].Fil == Fil[1]); IFileManager::Get().DeleteDirectory(*M, false, true);
		}
		Sjekk(TEXT("den nyeste står øverst"), Liste.Num() == 2 && Nr(H->To) == 0 && Nr(H->En) == 1); const int32 I = Nr(H->En); Sjekk(TEXT("et klikk på en lagring spør først"), Paa(RAD + I) && Spor == ESpor::Over && Sporrad == I); Paa(JA + I); Klikk(S.Mus); Sjekk(TEXT("et dobbeltklikk er ikke et ja, og ingenting er endret"), Spor == ESpor::Over && Like(H->F, Filer())); }); Ta1(TEXT("77_lagre_over"));
	Steg1([=, this] { const int32 I = Nr(H->En); Sjekk(TEXT("«No» lar den være"), Paa(NEI + I) && Spor == ESpor::Ingen && Like(H->F, Filer())); Paa(RAD + I); }); Vent(0.6);
	Steg1([=, this] { const FFiler For = Filer(H->En); const int32 Antall = Liste.Num(); Sjekk(TEXT("«Yes» lagrer over"), Paa(JA + Nr(H->En)) && Bygden(H->En) == H->C); Sjekk(TEXT("alle de andre er like som før"), Like(For, Filer(H->En)) && Antall == 2); }); Vent(0.4);
	Steg1([=, this] { Paa(LAGRE); const int32 I = Nr(H->En); Sjekk(TEXT("navnet ble beholdt, og den er nå øverst"), I == 0 && Liste[I].Hode.navn == "Before winter" && Liste[I].Hode.dag == S.Bygd.Dag() && Liste[I].Hode.folk == static_cast<int32>(S.Bygd.folk.size())); Tast1(EKeys::Escape); Sjekk(TEXT("Escape går tilbake til menyen"), Side == ESide::Pause); });

	// ------------------------------------------------ hente
	Steg1([=, this] { Tast1(EKeys::Escape); Gaa(1); }); Vent(1.2);
	Steg1([=, this] { H->C = Naa(); H->A = S.Lagring->Autofil(); Tast1(EKeys::Escape); Sjekk(TEXT("«Load game» viser alle, også den automatiske"), Paa(HENT) && Side == ESide::Hent && Liste.FilterByPredicate([](const FLagret& L) { return !Kopi(L); }).Num() == 3 && Nr(H->A) == 0); Sjekk(TEXT("den eldre kopien er med når bygda er gammel nok, og aldri øverst"), Liste.FilterByPredicate([](const FLagret& L) { return Kopi(L); }).Num() == (S.Bygd.Dag() >= arkiv::KOPIDAGER ? 1 : 0)); }); Ta1(TEXT("78_hente"));
	Steg1([=, this] { Paa(RAD + Nr(H->To)); }); Vent(0.4);
	Steg1([=, this] { Sjekk(TEXT("en eldre lagring åpnes, helt lik"), Side == ESide::Ingen && S.bSpiller && Fortsatt(H->B)); S.Fart = 0; Gaa(1); S.Lagre(); Sjekk(TEXT("den automatiske lagringen som var kommet lengst, ligger urørt"), S.Lagring->Autofil() != H->A && Bygden(H->A) == H->C && S.Lagring->Lesauto() == Naa()); }); Vent(0.2);
	Steg1([=, this] { H->A = S.Lagring->Autofil(); H->B = S.Lagring->Lesauto(); for (int32 I = 0; I < 40; ++I) S.Bygd.Tikk(); H->C = Naa(); Tast1(EKeys::Escape); Paa(HENT); const int32 I = Nr(H->A); Sjekk(TEXT("å gå tilbake til den automatiske lagringen av samme bygd spør først"), Paa(RAD + I) && Spor == ESpor::Tilbake && Naa() == H->C && H->C != H->B); }); Ta1(TEXT("79_gaa_tilbake"));
	Vent(0.3); Steg1([=, this] { Sjekk(TEXT("«Yes, go back» åpner den"), Paa(JA + Nr(H->A)) && Naa() == H->B && Side == ESide::Ingen); S.Fart = 0; });

	// ------------------------------------------------ slette
	Steg1([=, this] { Tast1(EKeys::Escape); Paa(HENT); H->F = Filer(); const int32 I = Nr(H->To); Sjekk(TEXT("«Delete» spør først"), Paa(SLETT + I) && Spor == ESpor::Slett); Paa(JA + I); Klikk(S.Mus); Sjekk(TEXT("et dobbeltklikk sletter ikke"), Like(H->F, Filer())); }); Ta1(TEXT("80_slette"));
	Steg1([=, this] { Tast1(EKeys::Escape); Sjekk(TEXT("Escape svarer nei"), Spor == ESpor::Ingen && Side == ESide::Hent && Like(H->F, Filer())); Klikk(FVector2D(4, 4)); Sjekk(TEXT("et klikk utenfor går ett steg tilbake"), Side == ESide::Pause); Klikk(FVector2D(4, 4)); Sjekk(TEXT("og så lukkes menyen"), Side == ESide::Ingen && !S.bMeny); Tast1(EKeys::Escape); Paa(HENT); Tast1(EKeys::RightMouseButton); Sjekk(TEXT("høyreklikk går også tilbake"), Side == ESide::Pause); Paa(HENT); Paa(SLETT + Nr(H->To)); }); Vent(0.6);
	Steg1([=, this] { const FFiler For = Filer(H->To); Sjekk(TEXT("«Yes, delete» sletter"), Paa(JA + Nr(H->To)) && Nr(H->To) == INDEX_NONE); Sjekk(TEXT("bare den valgte er borte, med bildet sitt"), Like(For, Filer()) && Filer().Num() < H->F.Num()); Tast1(EKeys::Escape); });

	// ------------------------------------------------ til forsiden, nytt spill, og fortsett
	Steg1([=, this] { Tast1(EKeys::Escape); for (int32 I = 0; I < 30; ++I) S.Bygd.Tikk(); }); Vent(1.2);
	Steg1([=, this] { H->C = Naa(); H->A = S.Lagring->Autofil(); Tast1(EKeys::Escape); Sjekk(TEXT("«Main menu» kan trykkes"), Paa(HJEM)); }); Vent(0.4);
	Steg1([=, this] { Sjekk(TEXT("bygda ble lagret på vei til forsiden, og ligger bak den"), bFramside && Side == ESide::Hjem && !S.bSpiller && Bygden(H->A) == H->C && Naa() == H->C); Sjekk(TEXT("«Continue» er øverst"), Finnes(FORTSETT, true) && Finnes(HENT, true)); Sjekk(TEXT("den automatiske lagringen fikk et bilde"), IFileManager::Get().FileSize(*S.Lagring->Bildefil(H->A)) > 1000); }); Vent(1.0); Ta1(TEXT("81_forside"));
	Steg1([=, this] { H->F = Filer(); Paa(NY); Paa(VINTER + 2); Skriv(TEXT("Foxhollow")); Tast1(EKeys::Enter); Sjekk(TEXT("Foxhollow får hard vinter, og første vinter kommer den dagen menyen sa"), S.Bygd.vanskelighet == Vanskelighet::Hard && S.Bygd.DagerTilVinter() == 4 * AARSDAGER - tall::VINTERDAGER[2]); Gaa(1); S.Lagre(); const std::string A = S.Lagring->Autofil(); Sjekk(TEXT("et nytt spill lar alle de andre bygdene ligge"), A != H->A && Like(H->F, Filer(A)) && Bygden(A) == Naa()); }); Vent(1.2);
	Steg1([=, this] { S.Bygd.Tikk(); S.Tall.Folg(S.Bygd, S.Bygd.teller); H->C = Naa(); H->Tall = S.Tall.Lagre(); Tast1(EKeys::Escape); Paa(HJEM); }); Vent(0.4); Steg1([=, this] { Sjekk(TEXT("«Continue» åpner den siste bygda, helt lik"), Paa(FORTSETT) && S.bSpiller && !S.bMeny && Naa() == H->C && Ord8(S.Lagring->Naa.by) == TEXT("Foxhollow")); Sjekk(TEXT("statistikken følger med bygda"), S.Tall.Lagre() == H->Tall && H->Tall.size() > 1000); S.Fart = 0; });

	// ------------------------------------------------ prøvebygda fra utviklerverktøyet
	Steg1([=, this] { S.Lagre(); H->F = Filer(); Sjekk(TEXT("prøvebygda ble laget"), S.Utvikler->TilProve()); S.Bygd.folk.resize(2); S.Lagre(); Tast1(EKeys::Escape); Sjekk(TEXT("en prøvebygd kan ikke lagres som en vanlig"), Finnes(LAGRE, false) && !Paa(LAGRE) && Side == ESide::Pause); Lagre(std::string()); Sjekk(TEXT("prøvebygda har ikke rørt de vanlige lagringene"), Like(H->F, Filer())); }); Ta1(TEXT("82_provebygd"));
	Steg1([=, this] { Paa(HENT); Paa(RAD + Nr(S.Lagring->Autofil())); }); Vent(0.4); Steg1([=, this] { Sjekk(TEXT("fra prøvebygda kommer man rett til sin egen"), S.bSpiller && !S.Utvikler->Prove() && Fortsatt(H->C) && Like(H->F, Filer())); S.Fart = 0; });

	// ------------------------------------------------ disken svikter: mappen kan ikke skrives til
	Steg1([=, this] { S.Bygd.Tikk(); H->F = Filer(); const FString F = S.Bildemappe / TEXT("ikke_en_mappe"); FFileHelper::SaveStringToFile(TEXT("x"), *F); const TSharedPtr<FLagring> Ekte = S.Lagring; S.Lagring = MakeShared<FLagring>(F / TEXT("Saves")); H->C = Naa();
		Tast1(EKeys::Escape); Paa(LAGRE); Sjekk(TEXT("går det ikke å lagre, sier spillet fra og blir stående"), Paa(NYLAGRING) && Side == ESide::Lagre && bSagtFeil && Sagt.StartsWith(TEXT("Could not save")) && Naa() == H->C); Tast1(EKeys::Escape);
		Sjekk(TEXT("spillet går ikke til forsiden uten å ha lagret"), Paa(HJEM) && !Etter && Side == ESide::Pause && S.bSpiller && bLikevel && Naa() == H->C); S.Lagring = Ekte; bLikevel = false; }); Ta1(TEXT("83_kan_ikke_lagre"));
	Steg1([=, this] { Sjekk(TEXT("de ekte lagringene er urørt"), Like(H->F, Filer())); Tast1(EKeys::Escape); });

	// ------------------------------------------------ ødelagte filer, og filer fra en nyere utgave
	Steg1([=, this] {
		S.Lagre(); const FString M = S.Lagring->Mappe; const auto Legg1 = [&](const TCHAR* N, const std::string& T) { FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(T.data()), static_cast<int32>(T.size())), *(M / N)); };
		arkiv::Fil F; F.hode = S.Lagring->Naa; F.hode.selv = false; F.hode.naar = FDateTime::UtcNow().ToUnixTimestamp() - 3000; F.hode.dag = 9; F.hode.folk = 6; F.deler["bygd"] = Naa();
		F.hode.navn = "Half a file"; const std::string Hel = arkiv::Pakk(F); Legg1(TEXT("save-t1.town"), Hel.substr(0, Hel.size() / 2)); F.hode.navn = "From the future"; std::string Ny = arkiv::Pakk(F); Ny.replace(0, 10, "TOWNSAVE 2"); Legg1(TEXT("save-t2.town"), Ny);
		F.hode.navn = "Newer rules"; arkiv::Fil G = F; G.deler["bygd"] = "GARD99 1 2 3"; Legg1(TEXT("save-t3.town"), arkiv::Pakk(G)); F.hode.navn = "Has a spare"; Legg1(TEXT("save-t4.town.old"), arkiv::Pakk(F)); Legg1(TEXT("save-t4.town"), "nonsense"); G = F; G.hode.navn = "Broken town"; G.deler["bygd"] = "GARD1 tull"; Legg1(TEXT("save-t5.town"), arkiv::Pakk(G)); G.hode.navn = "Broken, with a spare"; Legg1(TEXT("save-t6.town"), arkiv::Pakk(G)); Legg1(TEXT("save-t6.town.old"), arkiv::Pakk(F)); Bygd Q6; const bool bT6 = S.Lagring->Hent("save-t6", Q6) == Svar::Reserve && Q6.Lagre() == F.deler["bygd"]; S.Lagring->Hent(S.Lagring->Autofil(), Q6); Sjekk(TEXT("er filen hel, men bygda i den ødelagt, brukes reserven"), bT6);
		H->C = Naa(); H->F = Filer(); Tast1(EKeys::Escape); Paa(HENT); const auto Er = [=, this](const char* N, Svar Q) { const int32 I = Nr(N); return I >= 0 && Liste[I].Svar == Q; };
		Sjekk(TEXT("ødelagte og nyere filer vises som det de er"), Er("save-t1", Svar::Odelagt) && Er("save-t2", Svar::Nyere) && Er("save-t3", Svar::Nyere) && Er("save-t4", Svar::Reserve));
		for (const char* N : {"save-t1", "save-t2", "save-t3"}) { Rull = FMath::Clamp(Nr(N), 0, FMath::Max(0, Liste.Num() - Synlige())); Sjekk(TEXT("den kan ikke åpnes, og ingenting skjer"), Finnes(RAD + Nr(N), false) && !Paa(RAD + Nr(N)) && Side == ESide::Hent && Naa() == H->C); }
		FLagret L; for (const auto& [N, T] : {TPair<const char*, const TCHAR*>("save-t1", TEXT("damaged")), TPair<const char*, const TCHAR*>("save-t2", TEXT("newer")), TPair<const char*, const TCHAR*>("save-t3", TEXT("newer")), TPair<const char*, const TCHAR*>("save-t5", TEXT("damaged"))}) { L.Fil = N; Hent(L); Sjekk(TEXT("spillet sier hva som er galt, og bygda er urørt"), bSagtFeil && Sagt.Contains(T) && Naa() == H->C && Side == ESide::Hent); }
		Sjekk(TEXT("ingen av filene ble endret"), Like(H->F, Filer())); Rull = FMath::Max(0, Liste.Num() - Synlige()); });
	Ta1(TEXT("84_odelagte")); Steg1([=, this] { Tast1(EKeys::Escape); Paa(LAGRE); const int32 I = Nr("save-t2"); Rull = FMath::Clamp(I, 0, FMath::Max(0, Liste.Num() - Synlige())); Sjekk(TEXT("det går ikke å lagre over en fil fra en nyere utgave"), I >= 0 && Finnes(RAD + I, false)); Lagre("save-t2"); Sjekk(TEXT("heller ikke om spillet prøver"), bSagtFeil && Like(H->F, Filer())); Tast1(EKeys::Escape); Paa(HENT); Rull = FMath::Clamp(Nr("save-t4"), 0, FMath::Max(0, Liste.Num() - Synlige())); Paa(RAD + Nr("save-t4")); }); Vent(0.4);
	Steg1([=, this] { Sjekk(TEXT("er den nyeste kopien ødelagt, åpnes den forrige, og spillet sier fra"), S.bSpiller && Side == ESide::Ingen && Fortsatt(H->C) && S.Meldinger.ContainsByPredicate([](const auto& M) { return M.Tekst.Contains(TEXT("damaged")); })); S.Fart = 0; }); Ta1(TEXT("85_reserve"));

	// ------------------------------------------------ mange lagringer: listen ruller
	Steg1([=, this] { while (S.Lagring->Alle().Num() < 14) S.Lagring->Lagre(std::string(), FString::Printf(TEXT("WWWWWWWWWWWWWWWWWWWWW%d"), S.Lagring->Alle().Num() % 10), S.Bygd); Tast1(EKeys::Escape); Paa(HENT); const int32 N = Liste.Num(); for (int32 I = 0; I < 30; ++I) Tast1(EKeys::MouseScrollDown); Sjekk(TEXT("hjulet ruller til den siste og stopper der"), N >= 14 && Rull == N - Synlige() && Finnes(SLETT + N - 1, true)); for (int32 I = 0; I < 30; ++I) Tast1(EKeys::MouseScrollUp); Sjekk(TEXT("og tilbake til den første"), Rull == 0); Tast1(EKeys::MouseScrollDown); }); Ta1(TEXT("86_mange"));
	Steg1([=, this] { bool bInne = true; for (const ESide Q : {ESide::Hent, ESide::Lagre, ESide::Pause, ESide::Valg, ESide::Ny, ESide::Nytt, ESide::Taster, ESide::Styre}) { Apne(Q); Legg(); const FBoks R = Ramme(); for (const FKnapp& K : Knapper) bInne &= R.Har(K.B.Sted) && R.Har(K.B.Sted + K.B.Str - 1.0) && S.P->Bredde(K.Tekst) <= K.B.Str.X - 4.0; bInne &= R.Sted.X >= 0.0 && R.Sted.Y >= 0.0; } Sjekk(TEXT("alle knapper og tekster holder seg inne i panelene"), bInne); Lukk(); });

	// ------------------------------------------------ autolagring sjeldnere enn hver dag
	Steg1([=, this] { S.Lagre(); S.Lagretdag = S.Dagvist = S.Bygd.Dag(); S.Autodager = 0; H->A = S.Lagring->Lesauto(); Gaa(1); }); Vent(0.2); Steg1([=, this] { Sjekk(TEXT("«Only when you leave» lagrer ikke underveis"), S.Lagring->Lesauto() == H->A); S.Autodager = 3; Gaa(1); }); Vent(0.2); Steg1([=, this] { Sjekk(TEXT("«Every 3 days» venter til den tredje dagen"), S.Lagring->Lesauto() == H->A); Gaa(1); }); Vent(0.2);
	Steg1([=, this] { Sjekk(TEXT("og lagrer da"), S.Lagring->Lesauto() == Naa() && Naa() != H->A); S.Autodager = 0; Gaa(1); H->B = Naa(); Tast1(EKeys::Escape); Paa(HJEM); }); Vent(0.4); Steg1([=, this] { Sjekk(TEXT("bygda lagres alltid når spilleren går ut"), bFramside && S.Lagring->Lesauto() == H->B); S.Autodager = 1; Sjekk(TEXT("«Continue» åpner den igjen"), Paa(FORTSETT) && S.bSpiller && Fortsatt(H->B)); S.Fart = 0; });

	// ------------------------------------------------ når det går galt: disken svarer ikke, bygda er ødelagt, og den nyeste lagringen er borte
	// en mappe med samme navn som filen gjør at den ikke kan skrives, slik en full disk gjør
	Steg1([=, this] { S.Lagre(); H->A = S.Lagring->Lesauto(); IFileManager::Get().MakeDirectory(*Sti(S.Lagring->Autofil(), TEXT(".town.new"))); S.Meldinger.Reset(); Gaa(1); }); Vent(0.6); Steg1([=, this] { S.Lagring->Vent(); }); Vent(0.1); // på en travel maskin tar lagringen i bakgrunnen lengre tid, og beskjeden kommer i bildet etter
	Steg1([=, this] { Sjekk(TEXT("kan ikke bygda lagres, sier spillet fra, og den forrige lagringen er hel"), S.Lagring->Lesauto() == H->A && Naa() != H->A && S.Meldinger.ContainsByPredicate([](const auto& M) { return M.Tekst.Contains(TEXT("Could not save")); })); }); Ta1(TEXT("93_ikke_lagret"));
	Steg1([=, this] { Tast1(EKeys::Escape); Sjekk(TEXT("spillet går ikke ut uten å spørre når bygda ikke er lagret"), Paa(HJEM) && bLikevel && bSagtFeil && Side == ESide::Pause && S.bSpiller); Paa(FORTSETT); IFileManager::Get().DeleteDirectory(*Sti(S.Lagring->Autofil(), TEXT(".town.new")), false, true); Gaa(1); }); Vent(0.4);
	Steg1([=, this] { Sjekk(TEXT("neste dag prøver spillet igjen, og da går det"), S.Lagring->Lesauto() == Naa() && !S.Lagring->Feilet());
		Bygd B; B.Last(Naa()); B.folk[0].partner = 999999; const std::string For = S.Lagring->Lesauto(); Sjekk(TEXT("en bygd som ikke kan åpnes igjen, skrives aldri over en hel"), !S.Lagring->Selv(B) && S.Lagring->Lesauto() == For && S.Lagring->Feil.Contains(TEXT("Something is wrong"))); S.Lagring->Selvbak(B); Sjekk(TEXT("heller ikke i bakgrunnen"), S.Lagring->Lesauto() == For && S.Lagring->Feilet() && !S.Lagring->Feilet());
		// noen dager til, så det finnes en eldre kopi. Så ødelegges både den nyeste og reserven
		while (S.Bygd.Dag() % arkiv::KOPIDAGER) Gaa(1); S.Lagre(); H->A = Naa(); H->En = arkiv::Kopinavn(S.Lagring->Naa.linje, S.Bygd.Dag()); Sjekk(TEXT("det finnes en eldre kopi av bygda"), Bygden(H->En) == H->A); Gaa(1); S.Lagre(); H->To = S.Lagring->Autofil(); Sjekk(TEXT("kopien blir liggende når bygda lagres igjen"), Bygden(H->En) == H->A && Bygden(H->To) == Naa());
		Tast1(EKeys::Escape); Paa(HJEM); }); Vent(0.4);
	Steg1([=, this] { for (const TCHAR* Q : {TEXT(".town"), TEXT(".town.old")}) FFileHelper::SaveStringToFile(TEXT("tull"), *Sti(H->To, Q)); H->C.clear(); for (const FLagret& L : S.Lagring->Alle()) if (L.Fil != H->To && L.Fil != H->En && L.Hode.naar >= FDateTime::UtcNow().ToUnixTimestamp() - 600) { S.Lagring->Slett(L.Fil); }
		TilForsiden(); Sjekk(TEXT("forsiden sier at den nyeste er ødelagt"), bSagtFeil && Sagt.Contains(TEXT("damaged")) && Finnes(FORTSETT, true)); Paa(HENT); const int32 I = Nr(H->To), K = Nr(H->En); Sjekk(TEXT("listen viser den ødelagte og kopien"), I >= 0 && K >= 0 && !Liste[I].Kan() && Liste[K].Kan() && Kopi(Liste[K]) && HarKopi(Liste[I])); }); Ta1(TEXT("94_kopi"));
	Steg1([=, this] { Tast1(EKeys::Escape); Sjekk(TEXT("«Continue» åpner kopien"), Paa(FORTSETT) && S.bSpiller && Fortsatt(H->A)); S.Fart = 0; Gaa(1); S.Lagre(); Sjekk(TEXT("spillet fortsetter i en egen lagring, og kopien ligger urørt"), S.Lagring->Autofil() != H->To && Bygden(H->En) == H->A && S.Lagring->Lesauto() == Naa()); });

	// ------------------------------------------------ lagringer fra før denne menyen
	Steg1([=, this] {
		const FString G = S.Bildemappe / TEXT("Gamle"); IFileManager::Get().DeleteDirectory(*G, false, true); TArray<FString> Navnene; std::vector<std::string> Bygder; const TCHAR* N[] = {TEXT("skogen.txt"), TEXT("skogen_bytte.txt"), TEXT("skogen_forrige.txt"), TEXT("skogen_forrige_2.txt"), TEXT("skogen_forrige_5.txt")};
		for (const TCHAR* F : N) { S.Bygd.Tikk(); Bygder.push_back(Naa()); FFileHelper::SaveStringToFile(Ord8(Bygder.back()), *(G / F)); } FFileHelper::SaveStringToFile(TEXT("tull"), *(G / TEXT("skogen_forrige_3.txt")));
		FLagring L(G / TEXT("Saves")); const int32 Antall = L.HentGamle(G); const TArray<FLagret> A = L.Alle(); int32 Hele = 0; for (const std::string& B : Bygder) for (const FLagret& Q : A) { Bygd T; if (L.Hent(Q.Fil, T) == Svar::Hel && T.Lagre() == B) ++Hele; }
		Sjekk(TEXT("alle de gamle bygdene er med i listen, også en fra et avbrutt bytte, og de er helt like"), Antall == 5 && A.Num() == 5 && Hele == 5); Sjekk(TEXT("den som ikke kunne leses, nevnes og blir liggende"), L.Varsel.Contains(TEXT("could not be opened")) && Innhold(G / TEXT("skogen_forrige_3.txt")).Num() == 4);
		bool bUrort = true; for (int32 I = 0; I < 5; ++I) { FString T; FFileHelper::LoadFileToString(T, *(G / N[I])); bUrort &= Ord8(T) == Bygder[I]; } Sjekk(TEXT("de gamle filene er urørt"), bUrort); Sjekk(TEXT("de hentes bare én gang"), L.HentGamle(G) == 0 && L.Alle().Num() == 5); L.Slett(A[0].Fil); FLagring L2(G / TEXT("Saves")); Sjekk(TEXT("en som er slettet i menyen, kommer ikke tilbake"), L2.HentGamle(G) == 0 && L2.Alle().Num() == 4); });
	if (FString Gammel; FParse::Value(FCommandLine::Get(), TEXT("Gammel="), Gammel)) Steg1([=, this] { FString T; FFileHelper::LoadFileToString(T, *(Gammel / TEXT("skogen.txt"))); const int32 N = S.Lagring->HentGamle(Gammel); Bygd B; bool bLik = false; for (const FLagret& L : S.Lagring->Alle()) if (L.Hode.navn == "My town" && S.Lagring->Hent(L.Fil, B) == Svar::Hel) bLik = Bygden(L.Fil) == Ord8(T); Sjekk(TEXT("den ekte gamle bygda er med og kan åpnes"), N > 0 && bLik && !B.folk.empty()); UE_LOG(LogTemp, Display, TEXT("SELVTEST gammel bygd: %d folk, dag %d"), static_cast<int32>(B.folk.size()), B.Dag()); });
	Steg1([=, this] { S.Bygd.Tikk(); const double T0 = FPlatformTime::Seconds(); S.Lagring->Selv(S.Bygd); const double T1 = FPlatformTime::Seconds(); const int32 N = S.Lagring->Alle().Num(); UE_LOG(LogTemp, Display, TEXT("SELVTEST tid: lagre %.1f ms, lese listen med %d lagringer %.1f ms"), (T1 - T0) * 1000.0, N, (FPlatformTime::Seconds() - T1) * 1000.0);
		Bygd V; V.NyVerden(7); FLagring L(S.Bildemappe / TEXT("Stor")); const double T2 = FPlatformTime::Seconds(); const std::string Tekst = V.Lagre(); const double T3 = FPlatformTime::Seconds(); const bool bOk = L.Selv(V); const double T4 = FPlatformTime::Seconds(); Bygd W; Sjekk(TEXT("det store kartet lagres og åpnes helt likt"), bOk && L.Hent(L.Autofil(), W) == Svar::Hel && W.Lagre() == Tekst); UE_LOG(LogTemp, Display, TEXT("SELVTEST tid: stort kart, %d kB. Lage teksten %.1f ms, alt sammen %.1f ms"), static_cast<int32>(Tekst.size() / 1024), (T3 - T2) * 1000.0, (T4 - T3) * 1000.0); });
	// ------------------------------------------------ vindu og full skjerm, med -Skjermbytte. Innstillingene i Unreal lagres ikke
	if (FParse::Param(FCommandLine::Get(), TEXT("Skjermbytte")))
	{
		const auto Str = [=, this](const TCHAR* N, FIntPoint V) { Sjekk(N, FMath::Abs(S.Vindu.X - V.X) < 2.0 && FMath::Abs(S.Vindu.Y - V.Y) < 2.0); UE_LOG(LogTemp, Display, TEXT("SELVTEST TALL %s: %d x %d"), N, FMath::RoundToInt32(S.Vindu.X), FMath::RoundToInt32(S.Vindu.Y)); };
		Steg1([=, this] { if (Side == ESide::Ingen) Tast1(EKeys::Escape); Paa(VALG); bSkjermprov = true; S.Vindusvalg = FIntPoint(1280, 720); Skjerm(true, S.Vindusvalg); }); Vent(1.0); Steg1([=, this] { Str(TEXT("spillet går over i et vindu"), FIntPoint(1280, 720)); Sjekk(TEXT("menyen vet at det er et vindu"), Vindu() && Finnes(STORRELSE, true)); }); Ta1(TEXT("90_vindu"));
		Steg1([=, this] { Sjekk(TEXT("«Window size» kan trykkes i det lille vinduet"), Paa(STORRELSE)); H->I = S.Vindusvalg.X; H->Tikk = S.Vindusvalg.Y; }); Vent(1.0); Steg1([=, this] { Str(TEXT("vinduet får størrelsen som er valgt"), FIntPoint(H->I, H->Tikk)); Sjekk(TEXT("og den er en annen"), H->I != 1280); Paa(SKJERM); }); Vent(1.0);
		Steg1([=, this] { const FIntPoint D = UGameUserSettings::GetGameUserSettings()->GetDesktopResolution(); Str(TEXT("full skjerm bruker hele skjermen"), D); // uten synlig vindu er «skjermen» like stor som det siste vinduet, så dette må også prøves på en ekte skjerm
		 Sjekk(TEXT("da er størrelsen av"), !Vindu() && Finnes(STORRELSE, false)); }); Ta1(TEXT("91_full_skjerm")); Steg1([=, this] { Paa(SKJERM); }); Vent(1.0); Steg1([=, this] { Str(TEXT("tilbake i vinduet, med den samme størrelsen"), FIntPoint(H->I, H->Tikk)); Skjerm(true, FIntPoint(1920, 1080)); bSkjermprov = false; }); Vent(1.0);
	}
}
