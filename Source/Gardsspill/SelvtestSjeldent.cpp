// Selvtesten som kjøres med -Selvtest -Sjeldent: det en vanlig prøve ikke kommer til. En hard vinter, et angrep der ingen dør, og en bygd med 300 folk. Se Selvtest.cpp
#include "Spill.h"
extern bool EkteKlokke;
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

#include "../../Tester/storbygd.h"

using namespace gard;
using namespace tegning;

void ASkog::LagSjeldentest()
{
	constexpr int32 MANGE = 300, FORSOK = 40;
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Frem = [this](int32 Hoyst, TFunction<bool()> Ferdig) { for (int32 I = 0; I < Hoyst && !Ferdig(); ++I) { Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); } return Ferdig(); };
	const auto Regnskap = [this] { bool bRett = true; for (int32 V = 0; V < VARER; ++V) bRett &= Juks::Avvik(Bygd, static_cast<Vare>(V)) == 0; return bRett; };
	const auto Bort = [this] { Mus = FVector2D(4, Vindu.Y * 0.5); }; const TSharedRef<std::string> For = MakeShared<std::string>();
	const auto Hus = [this] { const FIntPoint B = Rute(Hjem()); for (const FIntPoint Q : {FIntPoint(-8, -5), FIntPoint(4, -5), FIntPoint(-8, 3), FIntPoint(5, 4)}) { for (int32 Y = -1; Y <= 3; ++Y) for (int32 X = -1; X <= 4; ++X) Juks::Rydd(Bygd, B.X + Q.X + X, B.Y + Q.Y + Y); Juks::Sett(Bygd, Slag::Hus, B.X + Q.X, B.Y + Q.Y); }
		for (int32 Y = 4; Y <= 7; ++Y) for (int32 X = -3; X <= 1; ++X) Juks::Rydd(Bygd, B.X + X, B.Y + Y); Sjekk(TEXT("det er plass til et lager"), Juks::Sett(Bygd, Slag::Lager, B.X - 2, B.Y + 5) >= 0); }; // det første lageret kan ha stått der husene kom

	// en hard vinter: fem dager, mer ved og mindre fisk
	Gjor([=, this]
	{
		*For = Bygd.Lagre(); Start = 0.0; Fart = 0; Bort(); Bygd.vanskelighet = Vanskelighet::Hard; Hus(); for (int32 I = 0; I < 8; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, I == 5, 0, 0); for (const Vare V : {VED, KAAL}) Juks::Gi(Bygd, V, 60);
		Juks::Til(Bygd, Aarstid::Vinter); Juks::Til(Bygd, Juks::Klokke::Middag); Sno = 1.0; Zoommal = UTSIKT; Kameramal = Hjem(); Apne(EPanel::Forraad); Sjekk(TEXT("en hard vinter varer i fem dager, og kan lagres"), Bygd.Vinterdager() == 5 && [this] { gard::Bygd N; return N.Last(Bygd.Lagre()) && N.Vinterdager() == 5; }());
	});
	Vent(2.0); Ta(TEXT("110_hard_vinter")); Gjor([=, this] { Apne(EPanel::Ingen); Knapp(4); Bort(); }); Vent(0.6); Ta(TEXT("110b_hard_oversikt"));
	Gjor([=, this] { Apne(EPanel::Ingen); Juks::Til(Bygd, Juks::Klokke::Natt); }); Vent(1.5); Ta(TEXT("110c_hard_natt"));
	Gjor([=, this] { Sjekk(TEXT("den fjerde dagen er fortsatt vinter"), Frem(4 * DOGN, [this, D = Bygd.Dag()] { return Bygd.Dag() >= D + 3; }) && Bygd.Tid() == Aarstid::Vinter); Sjekk(TEXT("varene stemmer etter tre dager med hard vinter"), Regnskap()); Juks::Til(Bygd, Juks::Klokke::Middag); }); Vent(1.5); Ta(TEXT("110d_fjerde_dagen"));

	// et angrep bygda slår tilbake uten at noen dør. Tilfeldighetene avgjør, så det prøves fra litt forskjellige tidspunkter
	Gjor([=, this]
	{
		Bygd.Last(*For); Meldinger.Reset(); Apne(EPanel::Ingen); Sno = 0.0; Hus(); for (int32 I = 0; I < 16; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, false, 0, 0); for (const Vare V : {VED, KAAL, FISK, STEIN}) Juks::Gi(Bygd, V, 60); const std::string Klar = Bygd.Lagre(); FString Ord; bool bUtenDod = false;
		for (int32 N = 0; N < FORSOK && !bUtenDod; ++N)
		{
			Bygd.Last(Klar); for (int32 I = 0; I < N * 7; ++I) Bygd.Tikk(); const size_t Antall = Bygd.folk.size(); if (Juks::Angrep(Bygd, 3 - N / 10 % 3, true) < 0 || !Frem(2 * DOGN, [this] { return Bygd.strid.flokk > 0; })) continue;
			Bygd.strid.slag.ordre = herjing::Ordre::Kjemp; if (!Frem(DOGN, [this] { return Bygd.strid.flokk == 0; })) continue;
			for (const byskjerm::Linje& L : Bygd.dagbok.linjer) if (L.slag == nabo::Nyhet::Angrepet) Ord = UTF8_TO_TCHAR(L.ord.c_str()); bUtenDod = Bygd.folk.size() == Antall && Ord.StartsWith(TEXT("We drove off")) && !Ord.Contains(TEXT("died"));
		}
		UE_LOG(LogTemp, Display, TEXT("SELVTEST TALL angrepet uten døde: %s"), *Ord); Sjekk(TEXT("et angrep kan slås tilbake uten at noen dør"), bUtenDod); Sjekk(TEXT("varene stemmer etterpå"), Regnskap()); Zoommal = UTSIKT; Kameramal = Hjem(); Fart = 0;
	});
	Vent(1.5); Ta(TEXT("111_ingen_dode")); Gjor([this] { ApneByer(byskjerm::Ark::Nytt); }); Vent(0.6); Ta(TEXT("111b_nyheten")); Gjor([this] { Nabotegning.Lukk(); });

	// 300 folk, nært og langt unna
	Gjor([=, this]
	{
		Bygd = storbygd::Verden(432, 306, 432, 306, MANGE); Bygd.tikk = 500; Vis.Reset(); Fnugg.Reset(); Fall.Reset(); Skygger.Tom(); Taaken.Tom(); Sloret.Tom(); Lysner.Reset(); Meldinger.Reset(); FinnKjentland(); Rest = 0.0; Fart = 1; Dagvist = Bygd.Dag(); Tall.Start(Bygd, Bygd.teller); SeEtterEndringer(); Bort(); Kamera = Kameramal = Hjem(); Sjekk(TEXT("alle 300 er her"), static_cast<int32>(Bygd.folk.size()) == MANGE);
	});
	struct FSyn { const TCHAR* Navn; double Zoom, Sno; }; for (const FSyn& U : {FSyn{TEXT("112_300_naer"), 3.0, 0.0}, FSyn{TEXT("112b_300_vanlig"), UTSIKT, 0.0}, FSyn{TEXT("112c_300_langt_ute"), 1.0, 0.0}, FSyn{TEXT("112d_300_vinter"), 1.0, 1.0}})
	{
		Steg.Add([this, U] { Zoommal = U.Zoom; Sno = U.Sno; if (Stegtid < 2.0) return false; Bildetid.Reset(); return true; }); Steg.Add([this, U] { Sno = U.Sno; return Stegtid > 2.0; });
		Gjor([this, U] { Bildetid.Sort(); UE_LOG(LogTemp, Display, TEXT("SELVTEST TALL %s: %.1f ms per bilde"), U.Navn, Bildetid.IsEmpty() ? 0.0 : Bildetid[Bildetid.Num() / 2] * 1000.0); }); Ta(U.Navn);
	}
	Gjor([=, this] { Sno = 0.0; Fart = 0; Zoommal = UTSIKT; Knapp(4); Bort(); const FBoks B = Byplass().Boks; bool bInni = Byplass().Hoder.Num() == MANGE; for (const FTallsted& Q : Byfelter()) bInni &= B.Har(Q.Boks.Sted) && B.Har(Q.Boks.Sted + Q.Boks.Str - 0.5); Sjekk(TEXT("alle 300 har plass i byoversikten"), bInni); }); Vent(0.6); Ta(TEXT("112e_300_oversikt"));
	Gjor([this] { Apne(EPanel::Folk); }); Vent(0.6); Ta(TEXT("112f_300_jobber")); Gjor([this] { Apne(EPanel::Ingen); });

	// kartet står åpent mens landet vokser. Det som alt er der, skal stå på samme punkt, og det nye skal komme fram uten at noe bilde tar lang tid
	Gjor([=, this]
	{
		gard::Bygd N; N.NyVerden(7, gard::Bygd::STOR); const FIntPoint Baal(N.ting.at(N.Alle(Slag::Baal)[0]).x, N.ting.at(N.Alle(Slag::Baal)[0]).y); for (int32 Y = -3; Y <= 3; ++Y) for (int32 X = -3; X <= 3; ++X) Juks::Avdekk(N, Baal.X + X * FELTB, Baal.Y + Y * FELTH, 30);
		Bygd = MoveTemp(N); Vis.Reset(); Fnugg.Reset(); Fall.Reset(); Skygger.Tom(); Taaken.Tom(); Sloret.Tom(); Lysner.Reset(); Meldinger.Reset(); FinnKjentland(); Rest = 0.0; Fart = 0; Dagvist = Bygd.Dag(); Tall.Start(Bygd, Bygd.teller); SeEtterEndringer(); Bort(); Kamera = Kameramal = Hjem(); Aapnekart(true);
	});
	Vent(0.6); Ta(TEXT("113_kart_foer"));
	Gjor([this]
	{
		const FVector2D Hjemme = Hjem() / R; const auto Punkt = [&] { FVector2D H, S; Kartflate(H, S); const FBox2D Q = Kartsyn(); return H + (Hjemme - Q.Min) / (Q.Max - Q.Min) * S; };
		const FVector2D Forst = Punkt(); const FIntRect Land = Kjentland; const int32 Y = FMath::RoundToInt32(Hjemme.Y); double Verst = 0.0, Lengst = 0.0, Sum = 0.0; int32 Antall = 0; FIntPoint Ny = Land.Max;
		EkteKlokke = true; TArray<double> Alle;
		for (int32 I = 0; I < 600; ++I)
		{
			if (I % 20 == 0) { Ny = FIntPoint(Land.Max.X + I / 20, Y); Juks::Avdekk(Bygd, Ny.X, Ny.Y, 6); Kjentland.Include(Ny + FIntPoint(6, 1)); }
			const double T0 = FPlatformTime::Seconds(); LagKartbilde(false); const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0; Verst = FMath::Max(Verst, Ms); Alle.Add(Ms); Sum += Ms; ++Antall; Lengst = FMath::Max(Lengst, FVector2D::Distance(Forst, Punkt()));
		}
		EkteKlokke = false; Alle.Sort(); UE_LOG(LogTemp, Display, TEXT("SELVTEST TALL kart ekte klokke: midten %.2f, 95 %.2f, 99 %.2f, verst %.2f ms"), Alle[300], Alle[570], Alle[594], Alle[599]);
		UE_LOG(LogTemp, Display, TEXT("SELVTEST TALL kartet mens landet vokser: %.2f ms i snitt og %.2f på det verste, og bålet flyttet seg %.2f punkter"), Sum / Antall, Verst, Lengst);
		Sjekk(TEXT("kartet står stille mens landet vokser"), Lengst < 0.01); Sjekk(*FString::Printf(TEXT("kartet tar aldri lang tid når det står åpent: %.1f ms"), Verst), Verst < 8.0);
		for (int32 I = 0; I < 2000; ++I) LagKartbilde(false); Sjekk(TEXT("det nye landet er kommet på kartet, på plassen sin"), Kartbilde.Kjent(Ny - FIntPoint(2, 0)));
	});
	Vent(0.3); Ta(TEXT("113b_kart_etter"));
	Gjor([this] { const FBox2D Forst = Kartsyn(); Karthjul(-1); const FBox2D Etter = Kartsyn(); Sjekk(TEXT("et hakk til ut tar med alt det kjente landet"), Etter.Max.X >= Kjentland.Max.X && Etter.Max.X - Etter.Min.X >= Forst.Max.X - Forst.Min.X); Aapnekart(false); });
}
