// Kjøres med -Selvtest -Krigstog: innbyggerne foreslår en krig, og alle sier hva de mener. Våre går dit, slåss på kartet og kommer hjem med nytt
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

void ASkog::LagKrigstogtest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const TSharedRef<int32> A = MakeShared<int32>(-1);
	const auto Frem = [this](TFunction<bool()> Ferdig, int32 Dager) { for (int32 I = 0; I < Dager * DOGN && !Ferdig(); ++I) { if (Bygd.tikk % DOGN == 0) for (const Vare V : {VED, KAAL, FISK}) Juks::Gi(Bygd, V, 20); Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); } return Ferdig(); };
	const auto Meldt = [this](const TCHAR* Ord) { return std::any_of(Bygd.dagbok.linjer.begin(), Bygd.dagbok.linjer.end(), [Ord](const byskjerm::Linje& L) { return FString(UTF8_TO_TCHAR(L.ord.c_str())).Contains(Ord); }); };

	Gjor([=, this]
	{
		Bygd.NyVerden(3131835183u, gard::Bygd::STOR); Nullstill(true); Start = 0.0; Fart = 0; for (int32 I = 0; I < 14; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, false, 0, 0); for (const Vare V : {VED, KAAL, FISK, STEIN}) Juks::Gi(Bygd, V, 60);
		for (int32 I = 0, D = 1 << 30; I < static_cast<int32>(Bygd.utland.byer.size()); ++I) if (const nabo::By& B = Bygd.utland.byer[I]; B.lever && B.Voksne() >= 8) if (const int32 L = FMath::Max(FMath::Abs(B.x - Bygd.Vi().x), FMath::Abs(B.y - Bygd.Vi().y)); L < D) { D = L; *A = I; }
		Sjekk(TEXT("en by å gå til"), *A >= 0); if (*A < 0) return; nabo::Se(Bygd.utland, *A, Bygd.Dag()); int32 N = 0; for (const Folk& F : Bygd.folk) if (!F.barn) Bygd.hevner.folk[F.id].by[*A] = 10 + 20 * (N++ % 5); // de fleste er sinte nok, men ikke alle
		Sjekk(TEXT("innbyggerne foreslår krig"), Frem([this] { return Bygd.Krigssak().by >= 0; }, 2) && Bygd.Krigssak().by == *A && Meldt(TEXT("want to go to war"))); LesBynytt(); SettNabosyn(); Mus = FVector2D(2, 200) * Flateskala();
	});
	Vent(0.8); Ta(TEXT("160_lappen"));
	Gjor([=, this] { const auto L = Hentsaker(); const auto S = std::find_if(L.begin(), L.end(), [](const saker::Sak& Q) { return Q.ark == byskjerm::Ark::Krig; }); Sjekk(TEXT("lappen under dagen"), S != L.end()); if (S != L.end()) Apnesak(*S); Sjekk(TEXT("siden er åpen"), Nabotegning.Apent()); });
	Vent(0.6); Ta(TEXT("161_skal_vi_i_krig"));
	Gjor([=, this]
	{
		Mus = FVector2D(Flatebredde() * 0.5 - 290.0 + 14.0 + 76.0 + 45.0, 96.0 + 320.0 - 21.0) * Flateskala(); Trykk(); Slipp(); // «Send a sign»
		Sjekk(TEXT("tegnene er åpne på denne saken"), Apent == EPanel::Aand && !Nabotegning.Apent() && Aand.Saker.IsValidIndex(Aand.Sak) && Aand.Saker[Aand.Sak].slag == avgjorelse::Slag::Angrep); Apne(EPanel::Ingen); ApneByer(byskjerm::Ark::Krig, *A);
	});
	Vent(0.6);
	Gjor([=, this]
	{
		Mus = FVector2D(Flatebredde() * 0.5 + 290.0 - 64.0, 96.0 + 320.0 - 21.0) * Flateskala(); Trykk(); Slipp(); Mus = FVector2D(2, 200) * Flateskala(); // «Go to war»
		Sjekk(TEXT("de går når flertallet vil"), Bygd.krigsbok.tog.size() == 1 && !Nabotegning.Apent()); Sjekk(TEXT("de kommer fram og slåss"), Frem([this] { return Bygd.uteslag.flokk != 0; }, 8)); LesBynytt(); SettNabosyn();
	});
	Vent(0.6); Ta(TEXT("162_hjemme_mens_de_slaass"));
	Gjor([=, this]
	{
		if (!Slaget) return; Kameramal = Kamera = Slagmidt(); int32 Best = 0, Naar = 0; FVector2D Sted = FVector2D::ZeroVector; herjing::Slag Prov = Bygd.uteslag.slag; // der og da det skjer mest på én gang
		for (int32 I = 1; I < 1600; ++I)
		{
			herjing::Tikk(Prov); if (I % 5) continue; const auto Ved = [&Prov](FVector2D M) { int32 N = 0, Brann = 0; for (const herjing::Kar& K : Prov.folk) if (K.stand == herjing::Stand::Oppe && K.inne < 0 && FMath::Abs(K.x - M.X) < 13.0 && FMath::Abs(K.y - M.Y) < 5.0) N += K.gjor == herjing::Gjor::Slaass ? 3 : 1; for (const herjing::Hus& H : Prov.hus) Brann += H.brenner && H.brann > 170 && FMath::Abs(H.x + 2 - M.X) < 10.0 && FMath::Abs(H.y + 1 - M.Y) < 4.5; return N + 9 * FMath::Min(Brann, 2); };
			for (const herjing::Kar& K : Prov.folk) if (K.gjor == herjing::Gjor::Slaass && K.stand == herjing::Stand::Oppe) for (int32 Dy = -4; Dy < 5; Dy += 2) if (const FVector2D M(K.x, K.y + Dy); Ved(M) > Best) { Best = Ved(M); Naar = I; Sted = M; }
		}
		for (int32 I = 0; I < Naar; ++I) herjing::Tikk(Bygd.uteslag.slag); Krig.Nullstill(); // de står der de er kommet til, for tiden står stille på bildet
		Sjekk(TEXT("det slåss folk der ute"), Best > 1); Kameramal = Kamera = (Sted + FVector2D(Slaghjorne) + FVector2D(0.5, 1.5)) * R; Zoommal = Zoom = 1.6;
	});
	Vent(2.0); Ta(TEXT("163_slaget_i_byen"));
	Gjor([=, this]
	{
		Sjekk(TEXT("spillet kan lagres midt i slaget"), [this] { const std::string L = Bygd.Lagre(); gard::Bygd Ny; return Ny.Last(L) && Ny.Lagre() == L; }()); Sjekk(TEXT("de kommer hjem og forteller hvordan det gikk"), Frem([this] { return Bygd.krigsbok.tog.empty(); }, 14) && Meldt(TEXT("back from")) && Bygd.Ute() == 0);
		bool bRett = true; for (int32 V = 0; V < VARER; ++V) bRett &= Juks::Avvik(Bygd, static_cast<Vare>(V)) == 0; Sjekk(TEXT("varene stemmer"), bRett); LesBynytt(); ApneByer(byskjerm::Ark::Nytt);
	});
	Vent(0.8); Ta(TEXT("164_nytt_fra_krigen"));
}
