// Selvtesten som kjøres med -Selvtest -Styre. Se Selvtest.cpp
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

void ASkog::LagStyretest()
{
#include "Selvtest.inl"

	const auto Midt = [this](const FBoks& K) { Mus = (K.Sted + K.Str * 0.5) * Flateskala(); Trykket = Mus; };
	const auto Settvalg = [this](selvstyre::Nivaa N) { Bygd.selvstyre = selvstyre::Oppsett(N); };
	// spilleren styrer behovene: listen, knappene på kortet og beskjeden før noen sulter
	Steg.Add([=, this] { Start = 0.0; Fart = 0; Bygd.tikk = 900; Settvalg(selvstyre::Nivaa::Av); Meldinger.Reset(); for (Folk& F : Bygd.folk) { F.sult = tall::METT; F.behov = behov::Behov(); } Bygd.folk[0].sult = tall::METT / 20; Bygd.folk[1].sult = tall::METT / 5; Bygd.folk[2].behov.tall[1] = behov::Prosent(20); Bygd.folk[3].behov.tall[3] = behov::Prosent(5); Kameramal = Hjem(); return true; }); Vent(1.2);
	Steg.Add([=, this] { Sjekk(TEXT("den som er i ferd med å sulte, gir én beskjed"), Meldinger.ContainsByPredicate([](const FMelding& M) { return M.Tekst.Contains(TEXT("must eat soon")); })); const TArray<FFelt> F = Folkefelt(); Sjekk(TEXT("knappen nederst heter Help"), F.Num() && F.Last().Slag == STILLE && FString(F.Last().Navn) == TEXT("Help") && F.Last().Hvem.Num() == 4); Folkeknapp(STILLE); const TArray<FStille> S = Stillefolk(); Sjekk(TEXT("de som trenger noe, samles etter hva som hjelper, og maten først"), S.Num() >= 3 && S[0].Ordre == behov::Ordre::Spis && S[0].Hvem.Num() == 2 && S[0].bHaster); Mus = FVector2D(Vindu.X * 0.5, Vindu.Y * 0.6); return true; }); Vent(0.4); Ta(TEXT("s1_trenger_hjelp"));
	Steg.Add([=, this] { const int32 A = Bygd.folk[0].id, B = Bygd.folk[1].id; Midt(Stilleknapp(0)); Klikk(); const auto Spiser = [this](int32 Id) { const Folk* F = Bygd.Finn(Id); return F && (F->ordre == behov::Ordre::Spis || F->plan.gjor == Gjor::Spis); }; Sjekk(TEXT("ett klikk gir den samme ordren til alle på linjen"), Spiser(A) && Spiser(B) && Stillefolk()[0].Ordre != behov::Ordre::Spis && Apent == EPanel::Stille); Apent = EPanel::Ingen; Velg(Bygd.folk[2].id, true); Kortfane = KORT_BEHOV; return true; }); Vent(0.4);
	Steg.Add([=, this] { const TArray<FKortknapp> K = Kortknapper(); int32 N = 0; for (const FKortknapp& Q : K) N += Q.Slag == KORT_ORDRE; Sjekk(TEXT("kortet har en knapp for hvert behov"), N == behov::SLAG); Mus = FVector2D(Vindu.X * 0.5, 4); return true; }); Ta(TEXT("s2_kortet"));
	Steg.Add([=, this] { for (const FKortknapp& Q : Kortknapper()) if (Q.Slag == KORT_ORDRE && Q.Tekst == TEXT("Sleep")) { Midt(Q.Boks); Klikk(); break; } Sjekk(TEXT("knappen på kortet gir ordren, og kortet blir stående"), Bygd.folk[2].ordre == behov::Ordre::Sov && Valgt == Bygd.folk[2].id); return true; }); Vent(0.3); Ta(TEXT("s2b_ordren_er_gitt"));
	Steg.Add([=, this] { Settvalg(selvstyre::Nivaa::Vanlig); int32 N = 0; for (const FKortknapp& Q : Kortknapper()) N += Q.Slag == KORT_ORDRE; bool bHjelp = false; for (const FStille& S : Stillefolk()) bHjelp |= S.Hinder < 0; Sjekk(TEXT("på Normal er knappene og listen borte"), !N && !bHjelp); Valgt = 0; return true; });
	// folkene styrer byen: spilleren får vite det, og ingenting skjer
	Steg.Add([=, this] { Settvalg(selvstyre::Nivaa::Film); Meldinger.Reset(); const Jobb J = Bygd.folk[0].jobb; const size_t N = Bygd.ting.size(); const auto Fikk = [this] { const bool b = Meldinger.Num() == 1 && Meldinger[0].Tekst.Contains(TEXT("Folk decide this now")); Meldinger.Reset(); return b; };
		bool bAlle = true; Folkeknapp(PLUSS); bAlle &= Fikk(); Loft(BYGGVERK); bAlle &= Fikk() && Dra == EDra::Ingen; bAlle &= !Husarbeid(1, husbygg::Del::RomHoyre) && Fikk(); Verktoy = EVerktoy::Jorde; BrukVerktoy(); bAlle &= Fikk(); Verktoy = EVerktoy::Vei; BrukVerktoy(); bAlle &= Fikk(); Verktoy = EVerktoy::Ingen;
		Sjekk(TEXT("det folkene bestemmer, kan ikke spilleren endre, og det står hvorfor"), bAlle && Bygd.folk[0].jobb == J && Bygd.ting.size() == N); Folkeknapp(PLUSS); return true; }); Vent(0.4); Ta(TEXT("s3_folkene_bestemmer"));
	Steg.Add([=, this] { Meldinger.Reset(); for (int32 I = 0; I < 6 * DOGN; ++I) { Bygd.Tikk(); if (I < 6 * DOGN - 2 * DOGN) Bygd.hendelser.clear(); } while (Bygd.tikk % DOGN != 1500) { Bygd.Tikk(); } LesHendelser(); SeEtterEndringer(); Kameramal = Kamera = Hjem(); bool bJobb = true; for (const Folk& F : Bygd.folk) bJobb &= F.barn || F.jobb != Jobb::Ingen; Sjekk(TEXT("byen styrer seg selv i en uke"), Bygd.folk.size() >= 4 && !Bygd.Alle(Slag::Hus).empty() && !Bygd.Alle(Slag::Aaker).empty() && bJobb); return true; }); Vent(1.0); Ta(TEXT("s4_byen_selv"));
}
