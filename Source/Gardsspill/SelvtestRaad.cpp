// Selvtesten som kjøres med -Selvtest -Raad: fanen «Council» med saker, lover og alle styreformene, i en bygd som ellers er ekte. Se Raadsflate.cpp og Kjerne/Raadsside.cpp
// Styret og lovene er de bygda selv har. Prøven gjør opp morgenen for dem alene, så bygda ellers står stille
#include "Spill.h"
#include "Peker.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

#include "InputKeyEventArgs.h"

using namespace gard;
using namespace tegning;

void ASkog::LagRaadstest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Tast = [this](const FKey& K) { InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.0f)); }; const auto Bort = [this] { Mus = FVector2D(4, Vindu.Y * 0.5); };
	const auto Pek = [this](int32 Nr) { for (const FTallsted& Q : Byfelter()) if (Q.Nr == Nr) { Mus = (Q.Boks.Sted + Q.Boks.Str * 0.5) * Flateskala(); return ByfeltUnder(Mus) == Nr; } return false; };
	const auto Klikker = [this, Pek](int32 Nr) { const bool b = Pek(Nr); if (b) { Trykk(); Slipp(); } return b; };
	// alt som kan klikkes, er inni siden, og ingenting ligger over noe annet
	const auto Ryddig = [this] { const FBoks B = Byplass().Boks; const TArray<FTallsted> L = Byfelter(); for (int32 I = 0; I < L.Num(); ++I) { if (!B.Har(L[I].Boks.Sted) || !B.Har(L[I].Boks.Sted + L[I].Boks.Str - 0.5)) return false; for (int32 J = 0; J < I; ++J) if (L[I].Boks.Treffer(L[J].Boks)) return false; } return true; };
	const auto Morgen = [this](int32 Dag) // Bygda står stille, og bare dagen i reglene går
	{
		raadsside::Grunnlag G = raadsside::Les(Bygd); G.dag = Dag;
		styre::Morgen(Bygd.styret, G.borgere, G.byen, Dag, static_cast<uint32_t>(Dag) * 2654435761u); lov::NyMorgen(Bygd.lovbok, Bygd.vedtatt, G.velgere, *G.minner, G.sted, raadsside::Styret(Raadsreglene(), G), Dag); Raadsett = -1.0;
	};
	const auto Styre = [this, Morgen](styre::Form F) { Bygd.styret = styre::Tilstand(); Bygd.styret.form = F; Bygd.styret.mest = 60; Bygd.lovbok.saker.clear(); for (int& N : Bygd.lovbok.stemt) N = 0; Raadvist = Raadvelger = -1; Morgen(Bygd.Dag()); };

	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; Bygd = gard::Bygd(); Bygd.NyVerden(6, 41); Bygd.maalnr = 99; for (int32 I = 0; I < 6 * DOGN; ++I) { if (I == 2 * DOGN) for (int32 K = 0; K < 20; ++K) Juks::NyVoksen(Bygd, K % 2 != 0, K % 4 == 0, 0, 0); if (I % DOGN == 0) for (const Vare V : {KAAL, FISK, VED}) Juks::Gi(Bygd, V, 150); Bygd.Tikk(); Bygd.hendelser.clear(); }
		// folk som har bodd sammen lenge, kjenner hverandre
		int32 A = 0; for (Folk& F : Bygd.folk) if (!F.barn) { int32 B = 0; ++A; for (const Folk& Q : Bygd.folk) if (!Q.barn && Q.id != F.id) { auto& K = F.person.kjente[Q.id]; K.tall = 18 + (A * 37 + ++B * 53) % 70 - (B % 5 == 0 ? 60 : 0); K.nivaa = K.tall > 55 ? person::Forhold::Venn : person::Forhold::Bekjent; } }
		for (int32 I = 0; I < 4; ++I) for (const Vare V : {KAAL, FISK, VED}) Juks::Gi(Bygd, V, 150); Bygd.aand.konto.poeng = 13;
		minner::Hendelse H; H.slag = minner::Slag::Sultevinter; H.dag = Bygd.Dag() - 1; std::vector<minner::Vitne> V; for (const Folk& F : Bygd.folk) { minner::Vitne W; W.id = F.id; W.kilde = minner::Kilde::Rammet; V.push_back(W); } minner::Skjedde(Bygd.minnebok, H, V);
		Nullstill(false); Tall.Start(Bygd, Bygd.teller); Bort();
	});
	Vent(1.0); Gjor([=, this] { Tast(EKeys::O); Sjekk(TEXT("fanen står mellom Now og Chronicle"), Apent == EPanel::Byen && Byfaner().Num() == 3 && Byfaner()[1].Nr == BYRAADET && !Raadet() && Klikker(BYRAADET) && Raadet() && !bKronike);
		Sjekk(TEXT("den viser lederen bygda selv har"), !Bygd.styret.ledere.empty() && Raadstall().leder.hvem == Bygd.styret.ledere && Raadsplass().Ledere.Num() == static_cast<int32>(Bygd.styret.ledere.size())); Sjekk(TEXT("uten noen sak vises lovene bygda selv har"), Raadside() == LOVENE && !Raadsak() && static_cast<int32>(Raadstall().lover.size()) == lov::LOVER && Ryddig());
		int32 Prikker = 0; for (const auto& F : Raadstall().akser[0].felt) Prikker += static_cast<int32>(F.size()); Sjekk(TEXT("og alle de voksne har et syn"), Prikker == Raadstall().voksne);
		Bygd.selvstyre = selvstyre::Oppsett(selvstyre::Nivaa::Av); Raadsett = -1.0; bool bIngen = true; for (const raadsside::Lovkort& K : Raadstall().lover) { bIngen &= !K.hvorfor.empty(); for (const raadsside::Lovvalg& V : K.valg) bIngen &= !V.kan; } Sjekk(TEXT("det spilleren bestemmer selv, kan ikke bli en lov"), bIngen && Raadsplass().Gjor[1].Nr < 0 && Ryddig()); Bort(); });
	Vent(0.4); Ta(TEXT("124_spilleren_bestemmer"));
	Gjor([=, this] { Bygd.selvstyre = selvstyre::Oppsett(selvstyre::Nivaa::Film); Raadsett = -1.0; Sjekk(TEXT("lederen viser styreformene"), Klikker(RAADSIDE + FORMENE) && Raadside() == FORMENE); });
	Gjor([=, this]
	{
		int32 Ny = -1; for (const raadsside::Formkort& F : Raadstall().former) if (F.kan) Ny = static_cast<int32>(F.form); Sjekk(TEXT("et forslag når det ekte styret"), Ny >= 0 && Klikker(RAADFORM + Ny) && static_cast<int32>(Bygd.styret.forslag.til) == Ny && Raadside() == STYRESAK && Raadsak() && Ryddig());
		const FVector2D For = Vindu; bool bAlle = true; for (const FVector2D& V : {FVector2D(1024, 768), FVector2D(1280, 800), FVector2D(2560, 1080)}) { Vindu = V; for (const int32 S : {STYRESAK + 0, FORMENE + 0}) { Raadvist = S; bAlle &= Ryddig(); } } Vindu = For; Raadvist = STYRESAK; Sjekk(TEXT("forslaget er ryddig i andre formater også"), bAlle); Bort();
	});
	Vent(0.4); Ta(TEXT("124b_et_forslag"));
	Gjor([=, this] { Styre(styre::Form::Eldste); });
	Gjor([=, this] { const int32 Nr = RAADLOV + static_cast<int32>(lov::Lov::Mat) * avgjorelse::VALG + lov::MAT_BARNA; Sjekk(TEXT("den nye loven kan foreslås"), Pek(Nr)); }); Vent(0.4); Ta(TEXT("125_lovene"));
	Gjor([=, this] { Sjekk(TEXT("å foreslå en lov gir en sak"), Klikker(RAADLOV + static_cast<int32>(lov::Lov::Mat) * avgjorelse::VALG + lov::MAT_BARNA) && Bygd.lovbok.saker.size() == 1 && Raadside() == RAADSSAK && Raadsak() && Ryddig()); Bort(); }); Vent(0.4); Ta(TEXT("126_de_eldste_avgjor"));
	Gjor([=, this]
	{
		// den som er usikker, kan spørres én gang. Er alle sikre, lages en som ikke er det
		if (Raadsvalgt() < 0) { const int32 Id = Raadsak()->stemmer[0].id; auto& Naa = Bygd.lovbok.syn[Id].naa[static_cast<size_t>(holdning::Slag::Deling)]; for (Naa = -100; Naa <= 100; Naa += 2) { Raadsett = -1.0; if (Raadsvalgt() == Id) break; } }
		const int32 Hvem = Raadsvalgt(); Sjekk(TEXT("noen er usikker, og kan spørres"), Hvem >= 0 && Ryddig()); Bort();
	});
	Vent(0.4); Ta(TEXT("127_en_er_usikker"));
	Gjor([=, this] { const int32 Hvem = Raadsvalgt(); Sjekk(TEXT("spørsmålet når fram"), Klikker(RAADJA) && Bygd.lovbok.saker[0].hvisket == Hvem && Raadsak()->hvisket == Hvem); Sjekk(TEXT("men bare én gang for hver sak"), Raadsvalgt() < 0 && !Klikker(RAADJA) && !Klikker(RAADNEI)); const bool bJa = Raadsak()->ja; Morgen(Bygd.Dag() + lov::FRIST); Sjekk(TEXT("det går slik siden sa"), Bygd.lovbok.saker.empty() && (lov::Gjelder(Bygd.vedtatt, lov::Lov::Mat) == lov::MAT_BARNA) == bJa); });
	Gjor([=, this] { Styre(styre::Form::Ordforer); lov::Lov L = lov::Lov::Krig; Sjekk(TEXT("i et demokrati stemmer alle"), Klikker(RAADLOV + static_cast<int32>(L) * avgjorelse::VALG + lov::KRIG_HJEM) && static_cast<int32>(Raadsak()->stemmer.size()) == Raadstall().voksne && Raadstall().voksne > 20 && Ryddig()); const FRaadplass U = Raadsplass(); for (const FRaadstemme& K : U.Stemmer) if (!K.bKort) { Mus = (K.Boks.Sted + K.Boks.Str * 0.5) * Flateskala(); break; } }); Vent(0.4); Ta(TEXT("128_byen_stemmer"));
	Gjor([=, this] { Styre(styre::Form::Raad); Sjekk(TEXT("rådet har flere medlemmer"), Raadstall().leder.hvem.size() > 1 && Raadsplass().Ledere.Num() > 1 && Raadsplass().Andre.Num() == raadsside::ANDRE && Ryddig()); Sjekk(TEXT("knappen under lederen viser styreformene"), Klikker(RAADSIDE + FORMENE) && Raadside() == FORMENE && Ryddig()); Bort(); }); Vent(0.4); Ta(TEXT("129_styreformene"));
	Gjor([=, this] { Sjekk(TEXT("en annen styreform kan foreslås"), Klikker(RAADFORM + static_cast<int32>(styre::Form::Krone)) && Raadside() == STYRESAK && Raadsak() && Raadsak()->styreform && Ryddig()); Bort(); }); Vent(0.4); Ta(TEXT("130_en_ny_styreform"));
	Gjor([=, this] { bool bAlle = true; int32 Hvem = -1; for (const auto& F : Raadstall().akser[0].felt) for (const int Id : F) Hvem = Id; for (const FTallsted& Q : Byfelter()) if (Q.Nr == BYPERSON + Hvem && Q.Boks.Str.X < 8.0) { Mus = (Q.Boks.Sted + Q.Boks.Str * 0.5) * Flateskala(); bAlle = ByfeltUnder(Mus) == BYPERSON + Hvem; break; } Sjekk(TEXT("en prikk er en voksen man kan peke på"), Hvem >= 0 && bAlle); }); Vent(0.4); Ta(TEXT("131_en_prikk"));
	Gjor([=, this]
	{
		const FVector2D For = Vindu; bool bAlle = true; for (const FVector2D& V : {FVector2D(1024, 768), FVector2D(1280, 800), FVector2D(2560, 1080)}) { Vindu = V; for (int32 F = 0; F < styre::FORMER; ++F) { Styre(static_cast<styre::Form>(F)); for (const int32 S : {int32(LOVENE), int32(FORMENE)}) { Raadvist = S; bAlle &= Ryddig(); } lov::Foreslaa(Bygd.lovbok, Bygd.vedtatt, lov::Lov::Ekteskap, lov::Gjelder(Bygd.vedtatt, lov::Lov::Ekteskap) ? 0 : 1, {}, Bygd.Dag()); Raadsett = -1.0; Raadvist = -1; bAlle &= Raadside() == RAADSSAK && Ryddig(); } } Vindu = For; Raadsett = -1.0;
		Sjekk(TEXT("det er ryddig under alle styreformene og i andre formater"), bAlle); Sjekk(TEXT("et ansikt åpner personen"), Klikker(BYPERSON + Raadstall().leder.hvem[0]) && Valgt == Raadstall().leder.hvem[0]); Apne(EPanel::Byen); Sjekk(TEXT("fanen Chronicle virker fortsatt"), Klikker(BYKRONIKE) && bKronike && !Raadet() && Klikker(BYRAADET) && Raadet() && Klikker(BYNAA) && !Raadet() && !bKronike);
	});
}
