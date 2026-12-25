// Selvtesten som kjøres med -Selvtest -Brygge: brygga bygges ved vannet, folk fisker fra den, handelsbåten kommer og byttes med, og brygga rives. Se Bryggeflate.cpp og Bryggepanel.cpp
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

void ASkog::LagBryggetest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Klikk = [this] { Trykk(); Slipp(); }; const auto Skjerm = [this](double X, double Y) { return (FVector2D(X, Y) * R - Kamera) * Zoom + Vindu * 0.5; };
	TSharedRef<int32> Id = MakeShared<int32>(0); TSharedRef<std::string> Spar = MakeShared<std::string>(); TSharedRef<FIntPoint> Sted = MakeShared<FIntPoint>(0, 0); const auto Hjemme = [this] { Mus = FVector2D(Vindu.X * 0.5, 4); };
	const auto Ute = [=, this] { int32 N = 0; for (const Folk& F : Bygd.folk) if (const FVis* V = Vis.Find(F.id)) N += F.plan.jobb == Jobb::Fiske && F.plan.maal == *Id && Brygga.Paa(FMath::FloorToInt32(V->Sted.X / R), FMath::FloorToInt32(V->Sted.Y / R)); return N; };
	const auto Trykkpaa = [=, this](int32 Nr) { for (const FTallsted& K : Hytteknapper()) if (K.Nr == Nr) { Mus = (K.Boks.Sted + K.Boks.Str * 0.5) * Flateskala(); Klikk(); return true; } return false; };
	const auto Inne = [this] { const FBoks K = Hytteboks(); bool b = K.Sted.X >= MARG && K.Sted.Y >= MARG && K.Sted.X + K.Str.X <= Flatebredde() - MARG && K.Sted.Y + K.Str.Y <= 540.0 - MARG - KH; for (const FTallsted& Q : Hytteknapper()) b &= K.Har(Q.Boks.Sted) && K.Har(Q.Boks.Sted + Q.Boks.Str); return b; };

	Gjor([=, this]
	{
		Bygd = gard::Bygd(); Bygd.NyVerden(6, 41); Bygd.maalnr = 99; Bygd.fare = 0; Nullstill(false); Start = 0.0; Fart = 0; Juks::Gi(Bygd, KAAL, 100); Juks::Gi(Bygd, VED, 80); Bygd.tikk = 900; const FIntPoint H = Rute(Hjem()); bool bFant = false;
		for (int32 A = 4; A < 45 && !bFant; ++A) for (int32 Y = -A; Y <= A && !bFant; ++Y) for (int32 X = -A; X <= A && !bFant; ++X) if (FMath::Max(FMath::Abs(X), FMath::Abs(Y)) == A && Bygd.Bryggeside(H.X + X, H.Y + Y) == Bygd::NORD && Bygd.KanBygge(Slag::Brygge, H.X + X, H.Y + Y)) { *Sted = H + FIntPoint(X, Y); bFant = true; }
		Sjekk(TEXT("det er en strand i nærheten"), bFant); Sjekk(TEXT("en ny bygd har ingen brygge"), !Brygga.Finnes()); Kamera = Kameramal = (FVector2D(*Sted) + FVector2D(1.5, 1.0)) * R; Zoom = Zoommal = 2.4; Byggfane = MATBYGG; Apne(EPanel::Bygg); Hjemme();
	});
	Vent(0.5); Ta(TEXT("160_meny"));
	Gjor([=, this] { for (int32 I = 0; I < UE_ARRAY_COUNT(Byggverk); ++I) if (Byggverk[I].Slag == Slag::Brygge) { Mus = (Byggboks(BYGGVERK + I).Sted + Byggboks(BYGGVERK + I).Str * 0.5) * Flateskala(); Klikk(); } Sjekk(TEXT("brygga løftes fra menyen"), Dra == EDra::Bygg && DraSlag == Slag::Brygge); Mus = Skjerm(Sted->X + 2.4, Sted->Y - 5.0); }); Vent(0.4); Ta(TEXT("161_paa_land"));
	Gjor([=, this] { Sjekk(TEXT("på land kan den ikke stå"), Byggested(Slag::Brygge, Mus) != *Sted); Mus = Skjerm(Sted->X + 1.5, Sted->Y + 0.6); }); Vent(0.4); Ta(TEXT("162_plasser"));
	Gjor([=, this] { Sjekk(TEXT("den finner stranda når musa er i nærheten"), Bygd.KanBygge(Slag::Brygge, Byggested(Slag::Brygge, Mus).X, Byggested(Slag::Brygge, Mus).Y)); Mus = Skjerm(Sted->X + 1.5, Sted->Y + 1.5); Klikk(); for (auto& [Nr, T] : Bygd.ting) if (T.slag == Slag::Tomt && T.blir == Slag::Brygge) *Id = Nr; Sjekk(TEXT("et klikk setter den ned"), *Id > 0); if (*Id) { Ting& T = Bygd.ting.at(*Id); T.arbeid = Bygd::Arbeid(Slag::Brygge) / 2; } Hjemme(); }); Vent(0.4); Ta(TEXT("163_bygges"));
	Gjor([=, this]
	{
		*Spar = Bygd.Lagre(); Bygd.Fjern(*Id); int32 N = 0; for (const Folk& F : Bygd.folk) if (!F.barn && N < 2) { ++N; Bygd.GiOppgave(F.id, Sted->X + 1, Sted->Y + 1); } Meldinger.Reset(); Bryggedag = Bygd.Dag(); Bryggerad = 0; Juks::Gi(Bygd, VED, 40); StellBryggeonske(); Sjekk(TEXT("den første dagen sier spillet ingenting"), Bryggeonske.fiskere == 2 && Meldinger.IsEmpty()); Bryggerad = 2; Bryggedag = Bygd.Dag(); StellBryggeonske();
		Sjekk(TEXT("to som fisker, ønsker seg en brygge, og spillet sier fra én gang"), Bryggeonske.fiskere == 2 && Meldinger.Num() == 1 && Bryggedag > Bygd.Dag()); Dra = EDra::Bygg; DraSlag = Slag::Brygge; bBaerer = true; Kamera = Kameramal = (FVector2D(Bryggeonske.x, Bryggeonske.y) + FVector2D(1.5, 1.0)) * R; Mus = Skjerm(Bryggeonske.x + 1.5, Bryggeonske.y + 6.0);
	});
	Vent(0.4); Ta(TEXT("163b_onsket")); Gjor([=, this] { const FIntPoint O(Bryggeonske.x, Bryggeonske.y); Mus = Skjerm(O.X + 2.3, O.Y + 1.0); Sjekk(TEXT("den som peker nær ønsket, får det"), Byggested(Slag::Brygge, Mus) == O); Klikk(); int32 N = 0; for (auto& [Nr, T] : Bygd.ting) N += T.slag == Slag::Tomt && T.x == O.X && T.y == O.Y; Sjekk(TEXT("et klikk sier ja"), N == 1); });
	Vent(0.3); Gjor([=, this] { Sjekk(TEXT("beskjeden er borte når brygga er bestilt"), Meldinger.IsEmpty()); Sjekk(TEXT("bygda er som før"), Bygd.Last(*Spar)); Nullstill(false); Start = 0.0; Fart = 0; Kamera = Kameramal = (FVector2D(*Sted) + FVector2D(1.5, 1.0)) * R; Zoom = Zoommal = 2.4; });
	Gjor([=, this] { Juks::Ferdigstill(Bygd); int32 N = 0; for (const Folk& F : Bygd.folk) if (!F.barn && N < 3) { ++N; Bygd.GiOppgave(F.id, Sted->X + 1, Sted->Y + 1); } Sjekk(TEXT("den er ferdig, og har fiskere"), Bygd.ting.at(*Id).slag == Slag::Brygge && static_cast<int32>(Bygd.Arbeidere(*Id).size()) == N && N > 0); Fart = 1; });
	Steg.Add([=, this] { int32 N = 0; for (const Folk& F : Bygd.folk) N += F.plan.maal == *Id && F.plan.begynt; if (N < 2 && Stegtid < 60.0) return false; Sjekk(TEXT("flere fisker derfra samtidig"), N >= 2); return true; }); Vent(3.0);
	Gjor([=, this] { Sjekk(TEXT("de som fisker, står ute på brygga"), Ute() >= 2); Fart = 0; Kamera = Kameramal = (FVector2D(*Sted) + FVector2D(1.5, 1.5)) * R; }); Vent(0.4); Ta(TEXT("164_fiskere"));
	Gjor([=, this]
	{
		for (nabo::By& B : Bygd.utland.byer) { B.kjenner = true; B.tillit = 20; } for (nabo::Vet& V : Bygd.utland.vet) V.dag = 0;
		Sjekk(TEXT("en handelsbåt legger til"), Juks::Baat(Bygd)); Fart = 1;
	});
	Vent(1.0); Gjor([=, this] { Sjekk(TEXT("båten seiler inn"), Brygga.Baat() && Brygga.Seiler()); }); Vent(8.0); Gjor([=, this] { Sjekk(TEXT("båten ligger ved kaia"), Brygga.Baat() && !Brygga.Seiler()); Fart = 0; Juks::Gi(Bygd, VED, 40); Juks::Gi(Bygd, STEIN, 40); Mus = Skjerm(Sted->X + 0.4, Sted->Y + 2.8); }); Vent(0.4);
	Gjor([=, this] { Klikk(); Sjekk(TEXT("et klikk på brygga åpner panelet, og alt får plass i det"), Hytte == *Id && Inne()); Hjemme(); }); Vent(0.6); Ta(TEXT("165_baaten"));
	Gjor([=, this] // bestemmer folkene, gjør knappene ingenting, og spilleren får vite hvorfor
	{
		Bygd.selvstyre = selvstyre::Oppsett(selvstyre::Nivaa::Film); const std::string S = Bygd.Lagre(); const auto Fikk = [this] { const bool b = Meldinger.Num() == 1 && Meldinger[0].Tekst.Contains(TEXT("Folk decide this now")); Meldinger.Reset(); return b; };
		Meldinger.Reset(); Trykkpaa(BAATBYTT); bool bAlle = Fikk(); Trykkpaa(BRYGGERIV); bAlle &= Fikk(); Bryggedag = Bygd.Dag(); Bryggerad = 9; StellBryggeonske(); Sjekk(TEXT("på Film kan spilleren verken bytte med båten eller rive brygga, og ingen spør om en ny"), bAlle && Bygd.Lagre() == S && Meldinger.IsEmpty() && !Bryggeonske.fiskere); Trykkpaa(BAATBYTT); Hjemme();
	});
	Vent(0.4); Ta(TEXT("165b_folkene_bytter")); Gjor([=, this] { Bygd.selvstyre = selvstyre::Vanlig(); Meldinger.Reset(); });
	Gjor([=, this] { const int32 For = Bygd.baat.last[static_cast<size_t>(Bygd.baat.handel.selger)], Kan = Bygd.Baatpartier(); Sjekk(TEXT("bygda har noe å bytte med"), Kan > 0); Sjekk(TEXT("knappen bytter ett parti"), Trykkpaa(BAATBYTT) && Bygd.baat.last[static_cast<size_t>(Bygd.baat.handel.selger)] == For - (Kan > 0 ? Bygd.baat.handel.antall : 0)); const std::string S = Bygd.Lagre(); gard::Bygd N; Sjekk(TEXT("brygga og båten blir med i lagringen"), N.Last(S) && N.Lagre() == S && N.baat == Bygd.baat); });
	Gjor([=, this] { VelgHytte(0); Bygd.tikk += 4700 - Bygd.tikk % DOGN; Hjemme(); }); Vent(1.0); Ta(TEXT("166_natt")); Gjor([=, this] { Juks::Til(Bygd, Aarstid::Vinter); Bygd.tikk += 2000 - Bygd.tikk % DOGN; Sno = 1.0; }); Vent(1.0); Ta(TEXT("167_vinter"));
	Gjor([=, this] { VelgHytte(*Id); Sjekk(TEXT("den kan rives fra panelet"), Trykkpaa(BRYGGERIV) && Bygd.Rives(*Id)); Sjekk(TEXT("og det kan angres"), Trykkpaa(BRYGGERIV) && !Bygd.Rives(*Id)); VelgHytte(0); const Ting T = Bygd.ting.at(*Id); Juks::Rydd(Bygd, T.x, T.y); }); Vent(0.4);
	Gjor([=, this] { Sjekk(TEXT("når den er borte, er det bare vann igjen"), !Brygga.Finnes() && Bygd.Vann(Sted->X + 1, Sted->Y + 1)); Bygd = gard::Bygd(); Bygd.NyVerden(7, 41); Nullstill(false); Sjekk(TEXT("en ny bygd begynner uten brygge"), !Brygga.Finnes() && !Brygga.Baat()); });
}
