// Selvtesten som kjøres med -Selvtest -Vei: steinvei og bru med musa, det folk ønsker seg, og å angre det. Se Selvtest.cpp og Veiflate.cpp
#include "Spill.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

#include "InputKeyEventArgs.h"

using namespace gard;

void ASkog::LagVeitest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Tast = [this](const FKey& K) { InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.0f)); }; const auto Paa = [this](FIntPoint Q) { Mus = (FVector2D(Q.X + 0.5, Q.Y + 0.5) * R - Kamera) * Zoom + Vindu * 0.5; }; const auto Bort = [this] { Mus = FVector2D(Vindu.X * 0.5, 4); };
	struct FHer { FIntPoint Fra, Til, Inn; int32 Bru = 0; }; TSharedRef<FHer> Q = MakeShared<FHer>(); TSharedRef<int32> Husk = MakeShared<int32>(0); // brua: land, land, og hvor langt draget går videre
	const auto Drar = [=, this](TFunction<FIntPoint()> Fra, TFunction<FIntPoint()> Til) { Steg.Add([=, this] { Paa(Fra()); Trykk(); return true; }); Steg.Add([=, this] { const FVector2D For = Mus; Paa(Til()); if (Stegtid > 0.8) return true; Mus = FMath::Lerp(For, Mus, 0.12); return false; }); Vent(0.1); };
	const auto Ved = [this](int32 X, int32 Y) { return [this, X, Y] { return Rute(Hjem()) + FIntPoint(X, Y); }; }; const auto Bestilt = [this](veinett::Slag S) { int32 N = 0; for (const auto& [P1, B] : Bygd.veier.bestilt) N += B.slag == S; return N; };
	constexpr int32 BREDT = 9, NED = 6; const int32 Rutepris = veinett::Koster(veinett::Slag::Vei).antall;

	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; const FIntPoint B = Rute(Hjem()); for (int32 Y = -NED; Y <= NED + 1; ++Y) for (int32 X = -BREDT - 1; X <= BREDT + 1; ++X) if (FMath::Abs(Y) > 3) Juks::Rydd(Bygd, B.X + X, B.Y + Y);
		for (const Vare V : {VED, STEIN, KAAL, FISK}) Juks::Gi(Bygd, V, 100); for (Folk& F : Bygd.folk) Bygd.GiJobb(F.id, Jobb::Ingen);
		for (int32 D = 0; D < 12; ++D, Bygd.stier.Morgen()) for (int32 X = -BREDT; X <= BREDT; ++X) for (int32 I = 0; I < 60; ++I) Bygd.stier.Gikk(B.X + X - Bygd.HjorneX(), B.Y + NED - Bygd.HjorneY()); Kameramal = Hjem(); Zoommal = 1.35; Bort();
	});
	// ønskene
	Vent(1.0); Gjor([=, this] { Meldinger.Reset(); Veidag = Bygd.Dag(); StellVeionsker(); bool bVei = false; for (const FMelding& M : Meldinger) bVei |= M.Tekst.Contains(TEXT("road")); Sjekk(TEXT("spillet spør ikke om vei, for den legger de selv"), !bVei && !Vegonske.Vei.empty() && Veidag > Bygd.Dag()); Meldinger.Reset(); StellVeionsker(); Sjekk(TEXT("og ser ikke etter igjen samme dag"), Meldinger.IsEmpty()); });
	Gjor([=, this] { Tast(EKeys::Seven); Sjekk(TEXT("7 tar veien"), Verktoy == EVerktoy::Vei); }); Vent(0.6); Gjor([=, this] { Sjekk(TEXT("folk ønsker seg vei der de går mest"), Vegonske.Vei.size() >= 8 && Bygd.veier.Tom()); }); Ta(TEXT("97_onske"));
	Gjor([=, this] { Paa(FIntPoint(Vegonske.Vei[2].first, Vegonske.Vei[2].second)); }); Vent(0.2); Gjor([=, this] { Sjekk(TEXT("skiltet sier hva det koster å si ja"), Veiplanen.bOnske && Omraadetekst.Contains(TEXT("Click to say yes")) && Omraadetekst.Contains(FString::Printf(TEXT("%d stone"), static_cast<int32>(Vegonske.Vei.size()) * Rutepris))); }); Ta(TEXT("97b_peker_paa_onsket"));
	Gjor([=, this] { *Husk = static_cast<int32>(Vegonske.Vei.size()); Trykk(); Slipp(); Sjekk(TEXT("ett klikk bestiller hele ønsket"), Bestilt(veinett::Slag::Vei) == *Husk); Sjekk(TEXT("spillet sier fra når ingen bygger"), Meldinger.Num() == 1); });
	// draget
	Gjor([=, this] { Sisteskilt = {}; }); Drar(Ved(-BREDT, -NED), Ved(BREDT, -4)); Ta(TEXT("97c_drar_vei")); Gjor([=, this] { Sjekk(TEXT("skiltet er like stort som annen tekst, og inne i bildet"), Sisteskilt.Str.X > 0.0 && Sisteskilt.Sted.X >= MARG && Sisteskilt.Sted.X + Sisteskilt.Str.X <= Flatebredde() - MARG); });
	Gjor([=, this] { const int32 Alle = 2 * BREDT + 1 + NED - 4; Sjekk(TEXT("skiltet viser lengden og prisen"), Omraadetekst == FString::Printf(TEXT("Road, %d long: %d stone"), Alle, Alle * Rutepris)); Slipp(); Sjekk(TEXT("veien er bestilt slik den ble vist"), Bestilt(veinett::Slag::Vei) == *Husk + Alle && Verktoy == EVerktoy::Vei); });
	// angre noe av den
	Gjor([=, this] { *Husk = Bestilt(veinett::Slag::Vei); Tast(EKeys::Eight); }); Drar(Ved(-BREDT, -NED), Ved(-BREDT + 4, -NED)); Gjor([=, this] { Sjekk(TEXT("Remove viser hvor mange som tas bort"), Omraadetekst == TEXT("Remove 5")); Slipp(); Sjekk(TEXT("det som er bestilt, kan angres"), Bestilt(veinett::Slag::Vei) == *Husk - 5); Tast(EKeys::Seven); });
	// på en smal skjerm dekker ikke verktøyene de som bor her
	Gjor([=, this] { const FVector2D For = Vindu; const size_t N = Bygd.folk.size(); bool bPlass = true; for (int32 I = 0; I < 8; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, false, Rute(Hjem()).X, Rute(Hjem()).Y + 3); for (const FVector2D& V : {FVector2D(1024, 768), FVector2D(1280, 960), FVector2D(1920, 1080)}) for (size_t I = N; I <= Bygd.folk.size(); ++I) { Vindu = V; std::vector<Folk> Alle = Bygd.folk; Bygd.folk.resize(I); bPlass &= !Kortrad() || Kortsted(static_cast<int32>(I)).X + MELLOM + STILLEB <= Verktoyknapp(0).Sted.X; Bygd.folk = std::move(Alle); } Bygd.folk.resize(N); Vindu = For; Sjekk(TEXT("verktøylinjen dekker ikke folkene, heller ikke på 4:3"), bPlass); });
	// ei bru: den nærmeste elva, fra strand til strand og litt videre
	Gjor([=, this]
	{
		const FIntPoint B = Rute(Hjem()); int32 Best = MAX_int32; for (int32 Y = 6; Y < Bygd.H - 6; ++Y) for (int32 X = 6; X < Bygd.B - 6; ++X) for (const FIntPoint D : {FIntPoint(1, 0), FIntPoint(0, 1)})
		{
			const int32 L = FMath::Square(X - B.X) + FMath::Square(Y - B.Y); if (L >= Best || Bygd.Vann(X, Y) || !Bygd.Vann(X + D.X, Y + D.Y)) continue; int32 N = 1; while (N <= veinett::MAKS_BRU && Bygd.Vann(X + N * D.X, Y + N * D.Y)) ++N; if (N < 4 || N > veinett::MAKS_BRU) continue;
			bool bLand = true; for (int32 I = 1; I < 4; ++I) bLand &= !Bygd.Vann(X - I * D.X, Y - I * D.Y) && !Bygd.Vann(X + (N + I) * D.X, Y + (N + I) * D.Y); if (bLand && Bygd.HindringBru(X, Y, X + N * D.X, Y + N * D.Y) == Byggfeil::Ingen) { Best = L; Q->Fra = FIntPoint(X, Y); Q->Til = Q->Fra + D * N; Q->Inn = D * 3; Q->Bru = N - 1; }
		}
		Sjekk(TEXT("det finnes et sted for ei bru"), Q->Bru > 0); for (int32 I = 0; I < 4; ++I) for (const FIntPoint P1 : {Q->Fra - Q->Inn / 3 * I, Q->Til + Q->Inn / 3 * I}) Juks::Rydd(Bygd, P1.X, P1.Y); for (int32 I = 0; I < 4; ++I) for (const FIntPoint P1 : {Q->Fra - Q->Inn / 3 * I, Q->Til + Q->Inn / 3 * I}) Bygd.AngreVei(P1.X, P1.Y); *Husk = Bestilt(veinett::Slag::Vei); Kameramal = FVector2D(Q->Fra + Q->Til) * 0.5 * R; Meldinger.Reset(); Bort();
	});
	Vent(1.4); Drar([=] { return Q->Fra - Q->Inn; }, [=] { return Q->Fra + Q->Inn / 3 * 2; }); Ta(TEXT("97d_stopper_i_vannet")); Gjor([=, this] { Sjekk(TEXT("stopper draget i vannet, står det hvorfor"), Veiplanen.Bruer.empty() && !Veiplanen.Galt.empty() && Omraadetekst.Contains(TEXT("shore to shore"))); Dra = EDra::Ingen; bNede = false; });
	Drar([=] { return Q->Fra - Q->Inn; }, [=] { return Q->Til + Q->Inn; }); Ta(TEXT("97e_drar_bru"));
	Gjor([=, this] { const auto& V = veinett::Koster(veinett::Slag::Bru); Sjekk(TEXT("over vannet blir det bru, og skiltet viser begge prisene"), Omraadetekst == FString::Printf(TEXT("Road and bridge, %d long: %d stone, %d wood"), 8 + Q->Bru, 8 * Rutepris, Q->Bru * V.antall)); Slipp(); Sjekk(TEXT("brua og veien på begge sider er bestilt"), Bestilt(veinett::Slag::Bru) == Q->Bru && Bestilt(veinett::Slag::Vei) == *Husk + 8); Bort(); }); Vent(0.3); Ta(TEXT("97f_bestilt"));
	Gjor([=, this] { Tast(EKeys::Eight); Paa(Q->Fra + Q->Inn / 3); }); Vent(0.1); Gjor([=, this] { Trykk(); Slipp(); Sjekk(TEXT("Remove på én rute tar bort hele brua"), !Bestilt(veinett::Slag::Bru)); Tast(EKeys::Seven); }); Drar([=] { return Q->Fra; }, [=] { return Q->Til; }); Gjor([=, this] { Sjekk(TEXT("bare brua, når veien alt er bestilt"), Omraadetekst.Contains(TEXT("Bridge, "))); Slipp(); Tast(EKeys::Seven); Sjekk(TEXT("samme tast legger verktøyet bort"), Verktoy == EVerktoy::Ingen && Bestilt(veinett::Slag::Bru) == Q->Bru); Bort(); });
	// lyden av arbeidet og skrittene
	Gjor([=, this] { Folk F; F.plan.gjor = Gjor::Arbeid; F.plan.jobb = Jobb::Bygg; const auto Ved1 = [&](veinett::Slag S) { for (const auto& [P1, B] : Bygd.veier.bestilt) if (B.slag == S) F.plan.sted = (P1.second + Bygd.HjorneY()) * Bygd.B + P1.first + Bygd.HjorneX(); return LeggerStein(F); }; Sjekk(TEXT("en vei høres som stein, og ei bru som hamring"), !LeggerStein(F) && Ved1(veinett::Slag::Vei) && !Ved1(veinett::Slag::Bru)); });
	// ferdig, sommer og vinter
	Gjor([=, this] { Juks::Veiene(Bygd); { const FIntPoint A = Q->Fra + Q->Inn / 3; int32 Stein = 0; for (const auto& [P1, S] : Bygd.veier.lagt) Stein += Lyd->Underlag(P1.first + Bygd.HjorneX(), P1.second + Bygd.HjorneY()) == EUnderlag::Stein; Sjekk(TEXT("skrittene følger veien og brua"), Lyd->Underlag(A.X, A.Y) == EUnderlag::Planke && Stein > 8 && Lyd->Underlag(0, 0) == EUnderlag::Mark); } const FIntPoint M = Q->Fra + Q->Inn / 3; Sjekk(TEXT("alt er lagt, og brua kan gås på"), Bygd.veier.bestilt.empty() && Bygd.Fri(M.X, M.Y)); Sjekk(TEXT("vannet synes fortsatt under brua"), (Landet(M.X, M.Y) & FLand::VANN) && !(Landet(M.X, M.Y) & FLand::VAD)); bool bRett = true; for (int32 V = 0; V < VARER; ++V) bRett &= Juks::Avvik(Bygd, static_cast<Vare>(V)) == 0; Sjekk(TEXT("varene stemmer"), bRett); const std::string For = Bygd.Lagre(); Sjekk(TEXT("veiene er med i lagringen"), Bygd.Last(For) && Bygd.Veien(M.X, M.Y)); });
	Vent(0.6); Ta(TEXT("97g_brua_ferdig")); Gjor([=, this] { Kameramal = Hjem(); }); Vent(1.4); Ta(TEXT("97h_veiene_ferdig")); Gjor([=, this] { Juks::Til(Bygd, Aarstid::Vinter); Sno = 1.0; }); Vent(1.0); Ta(TEXT("97i_vinter")); Gjor([=, this] { Kameramal = FVector2D(Q->Fra + Q->Til) * 0.5 * R; }); Vent(1.4); Ta(TEXT("97j_brua_vinter"));
	// på kartet, vinter og sommer
	Gjor([=, this] { Tast(EKeys::M); Sjekk(TEXT("kartet viser veiene og bruene"), bKart && Kartbilde.Veistreker() > Q->Bru); }); Vent(0.3); Ta(TEXT("97k_kart_vinter")); Gjor([=, this] { Tast(EKeys::M); Juks::Til(Bygd, Aarstid::Sommer); Sno = 0.0; Tast(EKeys::M); }); Vent(0.3); Ta(TEXT("97l_kart")); Gjor([=, this] { Tast(EKeys::M); });
}
