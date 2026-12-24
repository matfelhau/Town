// Fast ytelsesprøve av selve spillet: store, utforskede verdener med mange folk, sett fra flere avstander. Kjøres med -Selvtest -Ytelse
// Skriver tid per bilde og hvor tiden går. Loggen har linjer som begynner med YTELSE. Se Verktoy/ytelse.sh og Dokumenter/Ytelse.md
#include "Spill.h"
#include "Lagring.h"
#include "Kjerne/Juks.h"

#if !UE_BUILD_SHIPPING

#include "Containers/Ticker.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "Misc/CommandLine.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/Parse.h"
#include "RHIStats.h"
#include "RenderTimer.h"

#include "../../Tester/storbygd.h"

using namespace gard;

struct FYtelse
{
	struct FTall { TArray<double> V; void Add(double A) { V.Add(A); } double Snitt() const { double S = 0.0; for (double A : V) S += A; return V.IsEmpty() ? 0.0 : S / V.Num(); } double Del(double Q) { V.Sort(); return V.IsEmpty() ? 0.0 : V[FMath::Min(V.Num() - 1, static_cast<int32>(V.Num() * Q))]; } };
	static double Tid(TFunctionRef<void()> F) { const double A = FPlatformTime::Seconds(); F(); return (FPlatformTime::Seconds() - A) * 1000.0; }

	// en ekte, stor verden der landet rundt bålet er utforsket
	static void Stor(ASkog& S, int32 Rundt, int32 Folkene)
	{
		Bygd N; N.NyVerden(7, Bygd::STOR); const Ting Baal = N.ting.at(N.Alle(Slag::Baal)[0]); for (int32 Y = -Rundt; Y <= Rundt; ++Y) for (int32 X = -Rundt; X <= Rundt; ++X) Juks::Avdekk(N, Baal.x + X * FELTB, Baal.y + Y * FELTH, 30);
		for (int32 I = 0; static_cast<int32>(N.folk.size()) < Folkene && I < Folkene * 3; ++I) Juks::NyVoksen(N, I % 2 == 0, false, Baal.x, Baal.y + 2);
		constexpr Jobb J[] = {Jobb::Hogg, Jobb::Dyrk, Jobb::Fiske, Jobb::Gruve, Jobb::Utforsk, Jobb::Baer}; if (Folkene > 4) for (size_t I = 0; I < N.folk.size(); ++I) N.GiJobb(N.folk[I].id, J[I % 6]); S.Bygd = std::move(N);
	}

	// det nærmeste stedet der det er mest rennende vann, ellers der kameraet står fra før
	static FVector2D Elven(const ASkog& S)
	{
		const FIntPoint H(FMath::FloorToInt32(S.Hjem().X / ASkog::R), FMath::FloorToInt32(S.Hjem().Y / ASkog::R)); FIntPoint Best = H; double Mest = 0.0;
		for (int32 Y = -60; Y <= 60; Y += 3) for (int32 X = -60; X <= 60; X += 3)
		{
			int32 N = 0; for (int32 J = -6; J <= 6; J += 2) for (int32 I = -10; I <= 10; I += 2) if (const int32 A = H.X + X + I, B = H.Y + Y + J; (S.Landet(A, B) & (FLand::VANN | FLand::UKJENT)) == FLand::VANN && S.Stromen(A, B).Size() > 0.5) ++N;
			if (const double V = N - 0.05 * FMath::Sqrt(static_cast<double>(X * X + Y * Y)); N && V > Mest) { Mest = V; Best = H + FIntPoint(X, Y); }
		}
		return (FVector2D(Best) + 0.5) * ASkog::R;
	}

	// et døgn i en kopi av bygda der minst hver sjette voksne er utforsker, og resten har det arbeidet de hadde
	static void Leting(ASkog& S, const TCHAR* Navn, int32 Folkene)
	{
		Bygd N; if (!N.Last(S.Bygd.Lagre())) { S.Sjekk(TEXT("bygda kan kopieres til letingen"), false); return; }
		int32 Ute = 0; std::vector<int> Alle; for (const Folk& F : N.folk) if (!F.barn) Alle.push_back(F.id); for (size_t I = 0; I < Alle.size(); I += 6) N.GiJobb(Alle[I], Jobb::Utforsk); for (const Folk& F : N.folk) Ute += F.jobb == Jobb::Utforsk;
		extern bool EkteKlokke; EkteKlokke = true; const int64 For = N.Sett(); FTall Tikk; for (int32 I = 0; I < DOGN; ++I) { Tikk.Add(Tid([&N] { N.Tikk(); })); N.hendelser.clear(); }
		UE_LOG(LogTemp, Display, TEXT("YTELSE %s, %d folk, leting: %d utforskere, ett tikk %.3f ms (99%% %.2f, verst %.1f), %lld nye ruter sett på et døgn"), Navn, Folkene, Ute, Tikk.Snitt(), Tikk.Del(0.99), Tikk.Del(1.0), static_cast<int64>(N.Sett()) - For);
		EkteKlokke = false;
		if (FParse::Param(FCommandLine::Get(), TEXT("Krav"))) S.Sjekk(*FString::Printf(TEXT("%s, %d folk, leting: under 1 ms per tikk, 99%% under 4"), Navn, Folkene), Ute > 0 && Tikk.Snitt() < 1.0 && Tikk.Del(0.99) < 4.0);
	}

	static void Lag(ASkog& S)
	{
		S.Steg.Reset(); S.Stegnr = 0; S.Stegtid = 0.0; S.Bildetid.Reset();
		for (const TCHAR* N : {TEXT("r.VSync"), TEXT("t.MaxFPS")}) if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(N)) C->Set(0);
		struct FVerden { int32 B, H, Folk; const TCHAR* Navn; int32 Rundt = 0; }; // Rundt: så mange felt er utforsket hver vei fra bålet i den store verdenen
		for (const FVerden& W : {FVerden{144, 102, 12, TEXT("9 felt")}, FVerden{432, 306, 30, TEXT("81 felt")}, FVerden{432, 306, 100, TEXT("81 felt")}, FVerden{0, 0, 4, TEXT("stor verden"), 4}, FVerden{0, 0, 100, TEXT("stor verden"), 4}, FVerden{0, 0, 100, TEXT("stor verden, 441 felt"), 10}})
		{
			S.Steg.Add([&S, W] {
				if (W.B) S.Bygd = storbygd::Verden(W.B, W.H, W.B, W.H, W.Folk); else Stor(S, W.Rundt, W.Folk);
				S.Bygd.tikk = 500; S.Vis.Reset(); S.Fnugg.Reset(); S.Fall.Reset(); S.Skygger.Tom(); S.Taaken.Tom(); S.Sloret.Tom(); S.Lysner.Reset(); S.FinnKjentland(); S.Start = 0.0; S.Rest = 0.0; S.Fart = 1; S.Sno = 0.0; S.Dagvist = S.Bygd.Dag(); S.Mus = FVector2D(S.Vindu.X * 0.5, 4);
				S.Kamera = S.Kameramal = S.Hjem();
				const double Forste = Tid([&S] { S.SeEtterEndringer(); }); std::string Fil; const double Lagre = Tid([&] { Fil = S.Bygd.Lagre(); }); bool bHel = false; const double Laste = Tid([&] { Bygd K; bHel = K.Last(Fil); }); S.Sjekk(TEXT("bygda kan lastes"), bHel);
				UE_LOG(LogTemp, Display, TEXT("YTELSE VERDEN %s, %d folk, %d ting, %lld ruter sett: lagre %.0f ms og %.1f MB, laste %.0f ms, første gang %.1f ms, minne %.0f MB"), W.Navn, static_cast<int32>(S.Bygd.folk.size()), static_cast<int32>(S.Bygd.ting.size()), S.Bygd.Sett(), Lagre, Fil.size() / 1048576.0, Laste, Forste, FPlatformMemory::GetStats().UsedPhysical / 1048576.0); return true; });
			struct FUtsikt { const TCHAR* Navn; double Zoom; int32 Klokke; double Sno; bool bElv = false; };
			for (const FUtsikt& U : {FUtsikt{TEXT("nær"), 4.0, 500, 0.0}, FUtsikt{TEXT("vanlig"), ASkog::UTSIKT, 500, 0.0}, FUtsikt{TEXT("rennende elv"), ASkog::UTSIKT, 500, 0.0, true}, FUtsikt{TEXT("langt ute"), 1.0, 500, 0.0}, FUtsikt{TEXT("langt ute, natt"), 1.0, 1500, 0.0}, FUtsikt{TEXT("langt ute, vinter"), 1.0, 500, 1.0}})
			{
				S.Steg.Add([&S, U] { S.Kameramal = U.bElv ? Elven(S) : S.Hjem(); return true; }); S.Steg.Add([&S, U] { S.Zoommal = U.Zoom; S.Bygd.tikk = S.Bygd.tikk / DOGN * DOGN + (U.Klokke < 1400 ? U.Klokke * NATT / 1400 : NATT + (U.Klokke - 1400) * (DOGN - NATT) / 400); if (S.Stegtid <= 1.0) return false; S.Tall.Start(S.Bygd, S.Bygd.teller); return true; }); // klokka er flyttet, så statistikken begynner på nytt før målingen
				TSharedRef<FTall> Bilde = MakeShared<FTall>(), Spilltraad = MakeShared<FTall>(), Tegnetraad = MakeShared<FTall>(), Kort = MakeShared<FTall>(), Styring = MakeShared<FTall>(), Endringer = MakeShared<FTall>(), Verden = MakeShared<FTall>(), Flate = MakeShared<FTall>(), Tikk = MakeShared<FTall>();
				S.Steg.Add([=, &S] {
					// hele bilder først, så hver del for seg, så målingen av delene ikke gjør bildene tregere
					const auto Ms = [](uint32 C) { return static_cast<double>(FPlatformTime::ToMilliseconds(C)); }; S.Sno = U.Sno;
					if (S.Stegtid < 3.0) { if (!S.Bildetid.IsEmpty()) { const double M = S.Bildetid.Last() * 1000.0; Bilde->Add(M); if (M > 15.0) UE_LOG(LogTemp, Display, TEXT("YTELSE   tregt bilde nå: %.1f ms, %d nye biter, spilltråd %.1f, tegnetråd %.1f"), M, S.P->Grunnen().Nye(), Ms(GGameThreadTime), Ms(GRenderThreadTime)); } Spilltraad->Add(Ms(GGameThreadTime)); Tegnetraad->Add(Ms(GRenderThreadTime)); Kort->Add(Ms(RHIGetGPUFrameCycles())); return false; }
					if (Verden->V.Num() < 60)
					{
						const double K = S.P->Vindu.Y / FMath::Max(1.0, S.Vindu.Y); S.P->Kamera(S.Kamera, S.Zoom * K); Verden->Add(Tid([&S] { S.TegnVerden(); })); S.P->Kamera(S.P->Vindu * 0.5 / (S.Flateskala() * K), S.Flateskala() * K); Flate->Add(Tid([&S] { S.TegnFlate(); }));
						Endringer->Add(Tid([&S] { S.SeEtterEndringer(); })); const double R1 = S.Rest; S.Rest = 0.0; Styring->Add(Tid([&S] { S.Oppdater(0.0); })); S.Rest = R1; Tikk->Add(Tid([&S] { S.Bygd.Tikk(); S.Tall.Folg(S.Bygd, S.Bygd.teller); })); return false;
					}
					UE_LOG(LogTemp, Display, TEXT("YTELSE %s, %d folk, %s: bilde %.1f ms (99%% %.1f, verst %.1f) | spilltråd %.1f, tegnetråd %.1f, skjermkort %.1f | verden %.1f, flate %.1f, styring %.1f (av det endringer %.1f), ett tikk %.2f"), W.Navn, W.Folk, U.Navn, Bilde->Snitt(), Bilde->Del(0.99), Bilde->Del(1.0), Spilltraad->Snitt(), Tegnetraad->Snitt(), Kort->Snitt(), Verden->Del(0.5), Flate->Del(0.5), Styring->Del(0.5), Endringer->Del(0.5), Tikk->Snitt());
					if (FParse::Param(FCommandLine::Get(), TEXT("Krav"))) { const double M = U.Zoom > 1.0 ? 8.3 : 16.7; S.Sjekk(*FString::Printf(TEXT("%s, %d folk, %s: under %.1f ms per bilde, 99%% under %.1f"), W.Navn, W.Folk, U.Navn, M, M * 2.0), Bilde->Snitt() < M && Bilde->Del(0.99) < M * 2.0); }
					return true; });
				if (W.Folk == 30 && U.Klokke == 500) S.Steg.Add([&S, U] { S.Bilde(*FString::Printf(TEXT("ytelse_%.0f_%d%s"), U.Zoom * 100.0, U.Sno > 0.0, U.bElv ? TEXT("_elv") : TEXT(""))); return true; });
			}
			if (W.Folk >= 30) S.Steg.Add([&S, W] { Leting(S, W.Navn, W.Folk); return true; });
			// statistikken åpen, med noen dagers historie. Musa står på en graf eller en rad, for det koster mest
			if (W.Folk == 100)
			{
				S.Steg.Add([&S] { S.Sno = 0.0; S.Zoommal = ASkog::UTSIKT; S.Tall.Start(S.Bygd); for (int32 I = 0; I < 4 * DOGN; ++I) { S.Bygd.Tikk(); S.Tall.Folg(S.Bygd); } S.Dagvist = S.Bygd.Dag(); S.SeEtterEndringer(); S.Bygd.hendelser.clear(); S.Apne(ASkog::EPanel::Tall); return true; });
				struct FFane { const TCHAR* Navn; int32 Nr; double Rull; bool bPerson; };
				for (const FFane& Q : {FFane{TEXT("Goods"), 0, 0.0, false}, FFane{TEXT("Work"), 4, 0.0, false}, FFane{TEXT("Everyone"), 7, 0.0, false}, FFane{TEXT("Everyone, nederst"), 7, 1.0, false}, FFane{TEXT("en person"), 7, 0.0, true}, FFane{TEXT("Records"), 9, 0.0, false}})
				{
					S.Steg.Add([&S, Q] { if (S.Stegtid <= 0.0) return false; S.Tallknapp(Q.Nr); S.Tallknapp(ASkog::ROMMET + 1); if (Q.bPerson) S.Tallknapp(ASkog::PERSONEN + S.Bygd.folk[50].id); S.Rull = Q.Rull * S.Tallmaks(); S.Mus = S.Vindu * FVector2D(0.3, 0.45); return true; });
					TSharedRef<FTall> Bilde = MakeShared<FTall>(), Flate = MakeShared<FTall>(); S.Steg.Add([=, &S] {
						if (S.Stegtid < 0.3) return false; if (S.Stegtid < 2.5) { if (!S.Bildetid.IsEmpty()) Bilde->Add(S.Bildetid.Last() * 1000.0); return false; }
						if (Flate->V.Num() < 60) { const double K = S.P->Vindu.Y / FMath::Max(1.0, S.Vindu.Y); S.P->Kamera(S.P->Vindu * 0.5 / (S.Flateskala() * K), S.Flateskala() * K); Flate->Add(Tid([&S] { S.TegnFlate(); })); return false; }
						UE_LOG(LogTemp, Display, TEXT("YTELSE %s, %d folk, statistikken, %s: bilde %.1f ms (99%% %.1f, verst %.1f) | flate %.2f"), W.Navn, W.Folk, Q.Navn, Bilde->Snitt(), Bilde->Del(0.99), Bilde->Del(1.0), Flate->Del(0.5));
						if (FParse::Param(FCommandLine::Get(), TEXT("Krav"))) S.Sjekk(*FString::Printf(TEXT("statistikken, %s: under 8.3 ms per bilde, 99%% under 16.7"), Q.Navn), Bilde->Snitt() < 8.3 && Bilde->Del(0.99) < 16.7);
						S.Bilde(*FString::Printf(TEXT("ytelse_tall_%d_%d_%d"), Q.Nr, Q.Rull > 0.0, Q.bPerson)); return true; });
				}
				S.Steg.Add([&S] { S.Apne(ASkog::EPanel::Ingen); return true; });
				// lagringen, med fire dagers statistikk: hvor lenge spillet står, hvor lenge disken arbeider, og hvor lang tid det tar å åpne den igjen
				S.Steg.Add([&S, W] {
					FTall Staar, Hele, Aapne, Liste; for (int32 I = 0; I < 10; ++I) { S.Bygd.Tikk(); S.Tall.Folg(S.Bygd); const double A = FPlatformTime::Seconds(); S.Lagring->Selvbak(S.Bygd); Staar.Add((FPlatformTime::Seconds() - A) * 1000.0); S.Lagring->Vent(); Hele.Add((FPlatformTime::Seconds() - A) * 1000.0); Bygd B; Aapne.Add(Tid([&] { S.Lagring->Hent(S.Lagring->Autofil(), B); })); Liste.Add(Tid([&S] { S.Lagring->Alle(); })); }
					S.Sjekk(TEXT("den store bygda ble lagret og kan åpnes"), !S.Lagring->Feilet() && S.Lagring->Lesauto() == S.Bygd.Lagre());
					UE_LOG(LogTemp, Display, TEXT("YTELSE %s, %d folk, lagring: spillet står %.1f ms (verst %.1f), ferdig på disken etter %.1f (verst %.1f), åpne %.1f, listen %.1f, bygda er %.0f kB og statistikken %.0f"), W.Navn, W.Folk, Staar.Snitt(), Staar.Del(1.0), Hele.Snitt(), Hele.Del(1.0), Aapne.Snitt(), Liste.Snitt(), S.Bygd.Lagre().size() / 1024.0, S.Tall.Lagre().size() / 1024.0); return true; });
			}
			// en lang, jevn tur med kameraet, like fort som med piltastene: fram og tilbake over hele landet
			if (W.Folk == 30) for (const double Z : {ASkog::UTSIKT, 1.0})
			{
				S.Steg.Add([&S, Z] { S.Sno = 0.0; S.Zoommal = Z; S.Kameramal = FVector2D(0.0, S.Hjem().Y); return S.Stegtid > 1.5; });
				TSharedRef<FTall> Tur = MakeShared<FTall>(); struct FTregt { double Ms, Naar; int32 Nye, Tikk; float Spill, Tegn; }; TSharedRef<TArray<FTregt>> Trege = MakeShared<TArray<FTregt>>(); S.Steg.Add([=, &S] {
					if (!S.Bildetid.IsEmpty()) { const double M = S.Bildetid.Last() * 1000.0; Tur->Add(M); if (M > 15.0) UE_LOG(LogTemp, Display, TEXT("YTELSE   tregt bilde nå: %.1f ms"), M); if (M > 6.0) Trege->Add({M, S.Stegtid, S.P->Grunnen().Nye(), S.Bygd.tikk, FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime)}); } const double Vei = S.Stegtid * 1350.0 / Z, Hele = S.Bygd.B * ASkog::R, F = FMath::Fmod(Vei, 2.0 * Hele); S.Kameramal = S.Kamera = FVector2D(F < Hele ? F : 2.0 * Hele - F, S.Hjem().Y); if (S.Stegtid < 20.0) return false;
					UE_LOG(LogTemp, Display, TEXT("YTELSE %s, %d folk, kjører kameraet, zoom %.2f: bilde %.1f ms (99%% %.1f, verst %.1f)"), W.Navn, W.Folk, Z, Tur->Snitt(), Tur->Del(0.99), Tur->Del(1.0));
					// de tregeste bildene: når på turen, og hvor mange bakkebiter som ble laget
					Trege->Sort([](const FTregt& A, const FTregt& C) { return A.Ms > C.Ms; }); for (int32 I = 0; I < FMath::Min(6, Trege->Num()); ++I) { const FTregt& T = (*Trege)[I]; UE_LOG(LogTemp, Display, TEXT("YTELSE   tregt bilde: %.1f ms etter %.2f s, %d nye biter, tikk %d, spilltråd %.1f, tegnetråd %.1f"), T.Ms, T.Naar, T.Nye, T.Tikk, T.Spill, T.Tegn); }
					if (FParse::Param(FCommandLine::Get(), TEXT("Krav"))) S.Sjekk(*FString::Printf(TEXT("kameraet går jevnt, zoom %.2f: 99%% under 16.7 ms"), Z), Tur->Del(0.99) < 16.7); return true; });
			}
		}
	}

	static bool Let(float)
	{
		for (const FWorldContext& C : GEngine->GetWorldContexts()) if (UWorld* W = C.World(); W && W->IsGameWorld()) for (TActorIterator<ASkog> I(W); I; ++I) if (I->bTest && !I->Steg.IsEmpty()) { Lag(**I); return false; }
		return true;
	}
};

static FDelayedAutoRegisterHelper Ytelsesprove(EDelayedRegisterRunPhase::EndOfEngineInit, [] { if (FParse::Param(FCommandLine::Get(), TEXT("Selvtest")) && FParse::Param(FCommandLine::Get(), TEXT("Ytelse"))) FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&FYtelse::Let)); });
#endif
