// Selvtesten som kjøres med -Selvtest -Kronike: krøniken den første dagen og etter fem år, rulling, klikk og små vinduer. Se Kronikeflate.cpp og Kjerne/Byhistorie.cpp
#include "Lagring.h"
#include "Peker.h"
#include "Slekttegn.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

#include "InputKeyEventArgs.h"

using namespace gard;
using namespace tegning;

void ASkog::LagKroniketest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Tast = [this](const FKey& K) { InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.0f)); }; const auto Bort = [this] { Mus = FVector2D(4, Vindu.Y * 0.5); };
	const auto Klikker = [this](int32 Nr) { for (const FTallsted& Q : Byfelter()) if (Q.Nr == Nr) { Mus = (Q.Boks.Sted + Q.Boks.Str * 0.5) * Flateskala(); const bool b = ByfeltUnder(Mus) == Nr; Trykk(); Slipp(); return b; } return false; };
	// alt som kan klikkes, er inni siden, ingenting ligger over noe annet, og teksten stopper før ansiktene
	const auto Ryddig = [this] { const FBoks B = Byplass().Boks; const TArray<FTallsted> L = Byfelter(); for (int32 I = 0; I < L.Num(); ++I) { if (!B.Har(L[I].Boks.Sted) || !B.Har(L[I].Boks.Sted + L[I].Boks.Str - 0.5)) return false; for (int32 J = 0; J < I; ++J) if (L[I].Boks.Treffer(L[J].Boks)) return false; }
		const FKronikeplass U = Kronikeplass(); const FBoks M = U.Bok; if (U.Slekter.Str.Y < 60.0 || (U.Vei.Str.Y > 0.0 && U.Slekter.Sted.Y + U.Slekter.Str.Y > U.Vei.Sted.Y)) return false; for (const FKronikerad& R1 : Kronikerader(FMath::Min(Kronikerull, Kronikemaks()))) { if (R1.Boks.Sted.Y + R1.Boks.Str.Y > M.Sted.Y + M.Str.Y) return false; for (const FString& T : R1.Tekst) if (R1.Boks.Sted.X + 80.0 + P->Bredde(T) > M.Sted.X + M.Str.X - 14.0) return false; } return true; };

	Gjor([=, this] { Start = 0.0; Fart = 0; Bygd = gard::Bygd(); Bygd.NyVerden(6, 41); Bygd.maalnr = 99; Nullstill(false); Tall.Start(Bygd, Bygd.teller); Bort(); }); Vent(1.0);
	Gjor([=, this] { Tast(EKeys::O); Sjekk(TEXT("oversikten åpner på Now"), Apent == EPanel::Byen && !bKronike); Sjekk(TEXT("fanen åpner krøniken"), Klikker(BYKRONIKE) && bKronike && Apent == EPanel::Byen); Sjekk(TEXT("den første dagen er det ett år og ingen rulling"), Kroniken().aar.size() == 1 && Kronikemaks() == 0 && Ryddig()); Bort(); }); Vent(0.4); Ta(TEXT("120_den_forste_dagen"));
	Gjor([=, this]
	{
		Tast(EKeys::Escape); for (int32 I = 0; I < 58 * DOGN && Bygd.folk.size() > 3; ++I)
		{
			if (I % (2 * DOGN) == 0) { for (const Vare V : {KAAL, FISK, VED}) Juks::Gi(Bygd, V, 150); int32 N = 0; for (Folk& F : Bygd.folk) if (!F.barn) { static const Jobb J[] = {Jobb::Fiske, Jobb::Hogg, Jobb::Utforsk, Jobb::Fiske, Jobb::Vakt}; Bygd.GiJobb(F.id, J[N++ % 5]); } }
			if (I == 5 * DOGN) { const FIntPoint B = Rute(Hjem()); int32 Satt = 0; for (int32 A = 4; A < 24 && Satt < 7; ++A) for (int32 D = -A; D <= A && Satt < 7; D += 3) for (const FIntPoint Q : {FIntPoint(D, A), FIntPoint(D, -A)}) Satt += Satt < 7 && Juks::KanSette(Bygd, Slag::Hus, B.X + Q.X, B.Y + Q.Y) && Juks::Sett(Bygd, Slag::Hus, B.X + Q.X, B.Y + Q.Y) >= 0; }
			if (I == 30 * DOGN) for (int32 K = 0; K < 4; ++K) Juks::NyVoksen(Bygd, K % 2 != 0, false, 0, 0);
			if (I == 40 * DOGN) for (int32 K = 0; K < 3; ++K) Juks::NyttBarn(Bygd, Bygd.folk[static_cast<size_t>(K)].id, 0, 0);
			Bygd.Tikk(); Bygd.hendelser.clear(); Tall.Folg(Bygd, Bygd.teller);
		}
		int32 En = -1, To = -1; for (const Folk& F : Bygd.folk) if (!F.barn) { To = En; En = F.id; } if (To >= 0) Juks::Drep(Bygd, En, To, Juks::Drap::Kjent); Bygd.Tikk(); Bygd.hendelser.clear(); Tall.Folg(Bygd, Bygd.teller); Nullstill(false); Bort();
	});
	Vent(1.5); Gjor([=, this] { Knapp(4); Sjekk(TEXT("den husker at krøniken var åpen"), bKronike && Apent == EPanel::Byen); Kronikesett = -1.0; Kronikerull = MAX_int32; Sjekk(TEXT("fem år er ett kapittel hvert"), static_cast<int32>(Kroniken().aar.size()) == Bygd.Aar() && Bygd.Aar() == 5); Sjekk(TEXT("historien er lengre enn boken, og alt står ryddig"), Kronikemaks() > 0 && Ryddig()); }); Vent(0.5); Ta(TEXT("121_fem_aar"));
	Gjor([=, this] { Lagring->Naa.by = "My town"; Bygd.rykte.kjent = kallenavn::Ry::Tryggest; }); Vent(0.3); Ta(TEXT("124_byens_navn"));
	Gjor([=, this]
	{
		const FVector2D For = Vindu; bool bStort = true, bInni = true; for (const FVector2D& V : {FVector2D(1024, 768), FVector2D(1280, 800), FVector2D(1920, 1080)})
		{
			Vindu = V; const double Rom = Kronikeplass().Hvem.Str.X - 90.0; const auto Inni = [&](const slekttegn::FToppnavn& T) { for (const FString& L : T.Linjer) if (P->Bredde(L, T.Str) > Rom) return false; return T.Linjer.Num() <= 2 && T.Linjer.Num() * 11.0 * T.Str <= 46.0; };
			for (const TCHAR* N : {TEXT("My town the Safe"), TEXT("Thistledown the Feared"), TEXT("Our town")}) { const auto T = slekttegn::Toppnavn(*P, N, Rom); bStort &= T.Str >= 2.0; bInni &= Inni(T); }
			for (const TCHAR* N : {TEXT("Northumberlandshiretown the Feared"), TEXT("Upper Little Riverbend the Great")}) bInni &= Inni(slekttegn::Toppnavn(*P, N, Rom));
		}
		Vindu = For; Sjekk(TEXT("navnet på byen er stort i alle vinduer"), bStort); Sjekk(TEXT("lange navn går ikke utenfor feltet"), bInni);
	});
	Gjor([=, this]
	{
		const int32 Mest = Kronikemaks(); int32 Alle = 0; for (const auto& A : Kroniken().aar) Alle += 1 + static_cast<int32>(A.hendt.size()); Sjekk(TEXT("den åpner ved det siste som har hendt"), Mest + Kronikerader(Mest).Num() == Alle); const double Z = Zoommal; bool bRyddig = true; for (int32 I = 0; I < 60; ++I) { Tast(EKeys::MouseScrollUp); bRyddig &= Ryddig(); } Sjekk(TEXT("hjulet ruller til det første året, og kartet bak står stille"), Kronikerull == 0 && Kronikerader(0)[0].Linje < 0 && Zoommal == Z && bRyddig);
	});
	Vent(0.3); Ta(TEXT("122_det_forste_aaret"));
	Gjor([=, this] { for (int32 I = 0; I < 60; ++I) Tast(EKeys::MouseScrollDown); Sjekk(TEXT("og til det siste igjen"), Kronikerull == Kronikemaks()); int32 Hvem = 0; for (const FTallsted& Q : Byfelter()) if (Q.Nr >= BYPERSON && Q.Boks.Sted.X > Kronikeplass().Bok.Sted.X) Hvem = Q.Nr; Sjekk(TEXT("et ansikt i boken åpner livshistorien"), Hvem && Klikker(Hvem) && Apent == EPanel::Tall && Livssiden() && bHistorie && Tallperson == Hvem - BYPERSON); });
	Gjor([=, this] { Knapp(4); if (Kroniken().familier.empty()) return; const int32 Hvem = Kroniken().familier[0].stamfar; Sjekk(TEXT("en slekt åpner slektstreet"), Klikker(BYFAMILIE) && Apent == EPanel::Tall && Livssiden() && !bHistorie && Tallperson == Hvem); Knapp(4); });
	Gjor([=, this] { const FVector2D For = Vindu; bool bAlle = true; for (const FVector2D& V : {FVector2D(1024, 768), FVector2D(1280, 800), FVector2D(2560, 1080)}) { Vindu = V; const int32 Mest = Kronikemaks(); for (Kronikerull = 0; Kronikerull <= Mest; ++Kronikerull) bAlle &= Ryddig(); } Vindu = For; Kronikerull = MAX_int32; Sjekk(TEXT("det er ryddig i andre formater også"), bAlle); });
	Gjor([=, this] { Sjekk(TEXT("veien til neste trinn vises"), Kroniken().trinn == static_cast<int32>(Bygd.bytrinnet.trinn) && Kroniken().neste.size() == 4 && Kronikeplass().Vei.Str.Y > 0.0); const auto Foer = Bygd.bytrinnet.trinn; Bygd.bytrinnet.trinn = bytrinn::Trinn::Storby; Kronikesett = -1.0; Sjekk(TEXT("en storby har ingen vei videre"), Kronikeplass().Vei.Str.Y == 0.0 && Ryddig()); Bygd.bytrinnet.trinn = Foer; Kronikesett = -1.0; });
	Gjor([=, this] { Sjekk(TEXT("Now går tilbake"), Klikker(BYNAA) && !bKronike && Byplass().Hoder.Num() > 0); Bort(); }); Vent(0.4); Ta(TEXT("123_tilbake_til_now"));
}
