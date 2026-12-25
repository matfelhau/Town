// Kjøres med -Selvtest -Hjelp: allierte kommer før angrepet, venter i bygda og slåss sammen med våre
#include "Tegnehjelp.h"
#include "Kjerne/Hjelpere.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

void ASkog::LagHjelptest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Frem = [this](TFunction<bool()> Ferdig) { for (int32 I = 0; I < 8 * DOGN && !Ferdig(); ++I) { if (Bygd.tikk % DOGN == 0) for (const Vare V : {VED, KAAL, FISK}) Juks::Gi(Bygd, V, 20); Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); } return Ferdig(); };
	const auto Flokken = [this]() -> const nabo::Flokk* { for (const nabo::Flokk& F : Bygd.utland.flokker) if (F.aerend == nabo::Aerend::Vern && F.til == nabo::VI && !F.hjem) return &F; return nullptr; };
	const auto Meldt = [this](const TCHAR* Ord) { return std::any_of(Bygd.dagbok.linjer.begin(), Bygd.dagbok.linjer.end(), [Ord](const byskjerm::Linje& L) { return FString(UTF8_TO_TCHAR(L.ord.c_str())).Contains(Ord); }); };
	const TSharedRef<int32> A = MakeShared<int32>(-1);

	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; for (int32 I = 0; I < 8; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, false, 0, 0); const FIntPoint M = Rute(Hjem()); int32 Hus = 0; for (int32 Y = -8; Y < 10 && Hus < 5; Y += 5) for (int32 X = -9; X < 10 && Hus < 5; X += 6) if (Juks::Sett(Bygd, Slag::Hus, M.X + X, M.Y + Y) >= 0) ++Hus; for (const Vare V : {VED, KAAL, FISK, STEIN}) Juks::Gi(Bygd, V, 60);
		const int32 Fiende = Juks::Angrep(Bygd, 8, true); Sjekk(TEXT("noen vil angripe"), Fiende >= 0); if (Fiende < 0) return; Bygd.utland.flokker.back().framme += 6;
		const auto Vei = [this](int32 I) { return nabo::Reise(Bygd.utland, I, nabo::VI, Bygd.Vi()); }; for (int32 I = 0; I < static_cast<int32>(Bygd.utland.byer.size()); ++I) if (I != Fiende && Bygd.utland.byer[I].lever && Bygd.utland.byer[I].Voksne() >= 14 && (*A < 0 || Vei(I) < Vei(*A))) *A = I;
		Sjekk(TEXT("en by som kan hjelpe"), *A >= 0); if (*A < 0) return; nabo::Se(Bygd.utland, *A, Bygd.Dag()); nabo::By& B = Bygd.utland.byer[*A]; B.tillit = 90; B.syk = B.sult = 0; B.lager[nabo::Mat] = 600; Bygd.utland.Venn(*A, Fiende) = -30; allianse::Inngaa(Bygd.allianser, Bygd.utland, *A, Bygd.Dag()); nabo::Se(Bygd.utland, *A, Bygd.Dag());
		Sjekk(TEXT("de sender folk, og det blir meldt"), Frem([=] { return Flokken() != nullptr; }) && Meldt(TEXT("to help us against"))); Sjekk(TEXT("de er framme før angrepet"), Frem([=] { return Flokken() && Flokken()->vist; }) && !Bygd.strid.flokk);
		LesBynytt(); SettNabosyn(); Zoommal = 2.2; Kameramal = Kamera = (FVector2D(Nabosyn.Leirplass) + 0.5) * R; Mus = FVector2D(2, 200) * Flateskala();
	});
	Vent(1.2); Ta(TEXT("140_de_er_her")); Gjor([=, this] { ApneByer(byskjerm::Ark::Byer, *A); }); Vent(0.6); Ta(TEXT("141_siden_om_byen"));
	Gjor([=, this]
	{
		Nabotegning.Lukk(); Sjekk(TEXT("så kommer angrepet"), Frem([this] { return Bygd.strid.flokk > 0; })); int32 N = 0; for (const herjing::Kar& K : Bygd.strid.slag.folk) N += K.id >= herjing::GJEST && !K.angriper; Sjekk(TEXT("de står sammen med våre"), N > 0 && Flokken() && N == static_cast<int32>(Flokken()->hvem.size()));
		FVector2D Midt = FVector2D::ZeroVector; int32 Slaass = 0; for (int32 I = 0; I < 3000 && Bygd.strid.flokk && Slaass < 2; ++I) { Bygd.Tikk(); Slaass = 0; Midt = FVector2D::ZeroVector; for (const herjing::Kar& K : Bygd.strid.slag.folk) if (K.id >= herjing::GJEST && K.gjor == herjing::Gjor::Slaass && K.stand == herjing::Stand::Oppe) { Midt += FVector2D(Bygd.StridX() + K.x, Bygd.StridY() + K.y); ++Slaass; } }
		Sjekk(TEXT("de slåss"), Slaass > 0); if (Slaass) Kameramal = Kamera = (Midt / Slaass + 0.5) * R; Zoommal = 2.6; Sjekk(TEXT("slaget kan lagres"), [this] { const std::string L = Bygd.Lagre(); gard::Bygd Ny; return Ny.Last(L) && Ny.Lagre() == L; }());
	});
	Vent(0.9); Ta(TEXT("142_sammen_i_slaget"));
	Gjor([=, this] { Sjekk(TEXT("slaget tar slutt"), Frem([this] { return !Bygd.strid.flokk; })); Sjekk(TEXT("og så går de hjem"), Frem([=] { return !Flokken(); })); bool bRett = true; for (int32 V = 0; V < VARER; ++V) bRett &= Juks::Avvik(Bygd, static_cast<Vare>(V)) == 0; Sjekk(TEXT("varene stemmer"), bRett); });
}
