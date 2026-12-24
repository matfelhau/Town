// Selvtesten som kjøres med -Selvtest -Haandverk. Se Selvtest.cpp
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

void ASkog::LagHaandverktest()
{
#include "Selvtest.inl"
	// gruven, smia, vakttårnet, faklene og ulvene: fra byggemenyen til en natt med ulver
	TSharedRef<TMap<int32, int32>> Min = MakeShared<TMap<int32, int32>>(); const auto Nr = [=](Slag S) { return Min->FindRef(static_cast<int32>(S)); };
	const auto Hjemme = [this] { Mus = FVector2D(Vindu.X * 0.5, 4); }; const auto Trykkpaa = [=, this](int32 K) { for (const FTallsted& B : Hytteknapper()) if (B.Nr == K) { Peker(B.Boks); Klikk(); return true; } return false; };
	const auto Klikkpaa = [=, this](Slag S) { const Ting& T = Bygd.ting.at(Nr(S)); const FVector2D M(T.x + T.b * 0.5, T.y + T.h - 2.4); Mus = Skjerm(M.X, M.Y); if (Mus.X < 0.0 || Mus.Y < 0.0 || Mus.X > Vindu.X || Mus.Y > Vindu.Y || PaaFlate(Mus)) { VelgHytte(0); Kamera = Kameramal = M * R; Mus = Skjerm(M.X, M.Y); } /* utenfor bildet, eller bak en beskjed */ Klikk(); return Hytte == T.id; };
	const auto Inne = [this] { const FBoks K = Hytteboks(); return K.Sted.X >= MARG && K.Sted.Y >= MARG && K.Sted.X + K.Str.X <= Flatebredde() - MARG && K.Sted.Y + K.Str.Y <= 540.0 - MARG - KH && !K.Treffer(Byggknapp()); };
	Steg.Add([=, this] { Start = 0.0; Bygd = gard::Bygd(); Juks::Lag(Bygd, Juks::Oppsett::Stor, 4); Bygd.maalnr = 99; for (const Vare V : {JERN, KULL, KRYSTALL}) Juks::Ta(Bygd, V, 1 << 20); Juks::Gi(Bygd, JERN, 40); Juks::Gi(Bygd, KULL, 12); Nullstill(false); Kamera = Kameramal = Hjem(); Bygd.fare = 0;
		// et par berg ved siden av bygda, så gruven alltid har et sted å stå
		const FIntPoint C = Rute(Hjem()); int32 N = 0; for (int32 D = 7; D < 20 && N < 3; ++D) if (Juks::Sett(Bygd, Slag::Berg, C.X + D, C.Y - 6) >= 0) ++N;
		// et lager med mat langt fra bålet, så ulvene har noe å gå etter
		FIntPoint Best(0, 0); double Naerm = 1e9; for (int32 Y = C.Y - 22; Y <= C.Y + 22; ++Y) for (int32 X = C.X - 26; X <= C.X + 26; ++X) if (const double D = FVector2D::Distance(FVector2D(X, Y), FVector2D(C)); D > 17.0 && D < Naerm && Bygd.KanBygge(Slag::Lager, X, Y)) { Naerm = D; Best = FIntPoint(X, Y); }
		const int32 Id = Juks::Sett(Bygd, Slag::Lager, Best.X, Best.Y); if (Id > 0) Bygd.GiVarer(Id, KAAL, 60); Sjekk(TEXT("maten langt borte ligger mørkt"), Id > 0 && Morkmaten().Contains(Id)); return true; }); Vent(1.0);
	const auto Reis = [=, this](Slag S, const TCHAR* Bildenavn) { Sett(S, [=] { return Plass(S); }, Bildenavn); Steg.Add([=, this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Tomt && T.blir == S) Min->Add(static_cast<int32>(S), Id); Sjekk(TEXT("den står som en tomt"), Nr(S) > 0); return true; }); };
	Steg.Add([=, this] { Tilbygg(Slag::Smie); return Stegtid > 0.4; }); Ta(TEXT("80_meny_crafts")); Steg.Add([=, this] { Tilbygg(Slag::Vakttaarn); return Stegtid > 0.4; }); Ta(TEXT("81_meny_safety")); Steg.Add([=, this] { Apne(EPanel::Ingen); return true; });
	Reis(Slag::Gruvehus, TEXT("82_plasser_gruve")); Reis(Slag::Smie, TEXT("82_plasser_smie")); Reis(Slag::Vakttaarn, TEXT("82_plasser_taarn")); Reis(Slag::Fakkel, TEXT("82_plasser_fakkel"));
	Steg.Add([=, this] { Fart = 0; for (auto& [S, Id] : *Min) if (Ting& T = Bygd.ting.at(Id); T.blir != Slag::Fakkel) T.arbeid = Bygd.Trengs(T).arbeid / 2; Kameramal = Hjem() + FVector2D(3, 0) * R; return true; }); Vent(0.8); Ta(TEXT("83_tomter"));
	Steg.Add([=, this] { Fart = 1; Juks::Ferdigstill(Bygd); bool bAlle = true; for (auto& [S, Id] : *Min) bAlle &= static_cast<int32>(Bygd.ting.at(Id).slag) == S; Sjekk(TEXT("alle fire er bygget"), bAlle && Min->Num() == 4); Sjekk(TEXT("et klikk åpner smia"), Klikkpaa(Slag::Smie) && Inne()); Hjemme(); return true; }); Vent(0.5); Ta(TEXT("84_tom_smie"));
	Steg.Add([=, this] // musepekeren over knappene, og over bygningene med og uten en voksen valgt
	{
		const auto Er = [this](EPeker Vil) { Musepeker->Steg(); return Musepeker->Naa() == Vil; }; const int32 Smia = Hytte; bool bKnapp = false; for (const FTallsted& B : Hytteknapper()) if (B.Nr == SMIDD) { Peker(B.Boks); bKnapp = Er(EPeker::Haand); }
		const auto Over = [&](Slag S) { const Ting& T = Bygd.ting.at(Nr(S)); Mus = Skjerm(T.x + T.b * 0.5, T.y + T.h - 2.4); }; int32 Voksen = 0; for (const Folk& F : Bygd.folk) if (!F.barn) Voksen = F.id;
		VelgHytte(0); Over(Slag::Gruvehus); const bool bUten = Er(EPeker::Haand); Valgt = Voksen; Over(Slag::Gruvehus); const bool bGruve = Er(EPeker::Hakke); Over(Slag::Smie); const bool bSmie = Er(EPeker::Hammer); Valgt = 0; VelgHytte(Smia); Hjemme();
		Sjekk(TEXT("musepekeren er hånd over knappene i smia"), bKnapp); Sjekk(TEXT("musepekeren er hakke over gruven og hammer over smia når en voksen er valgt"), bUten && bGruve && bSmie); return true;
	});
	Steg.Add([=, this] { const int32 Ordre = static_cast<int32>(Bygd.verksted.ko.size()); for (int32 I = 0; I < 6; ++I) Trykkpaa(SMIDD + I); Sjekk(TEXT("hvert klikk bestiller ett verktøy"), static_cast<int32>(Bygd.verksted.ko.size()) == Ordre + 6 && Bygd.verksted.ko.back().slag == smie::Slag::Skjold && Korull == Komaks());
		InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseScrollUp, IE_Pressed, 1.0f)); Sjekk(TEXT("hjulet ruller køen"), Korull == Komaks() - 1.0); const smie::Slag Forste = Bygd.verksted.ko[1].slag; Trykkpaa(KOEN + 1); Sjekk(TEXT("krysset tar bort bestillingen"), static_cast<int32>(Bygd.verksted.ko.size()) == Ordre + 5 && Bygd.verksted.ko[1].slag != Forste); return true; }); Vent(0.3); Ta(TEXT("85_bestilt"));
	Steg.Add([=, this] { Trykkpaa(HYTTELUKK); const bool bKryss = !Hytte; Klikkpaa(Slag::Smie); InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape, IE_Pressed, 1.0f)); const bool bEsc = !Hytte && !bMeny; Klikkpaa(Slag::Smie); InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::RightMouseButton, IE_Pressed, 1.0f)); Sjekk(TEXT("krysset, Escape og høyreklikk lukker smia"), bKryss && bEsc && !Hytte);
		// smeder, gruvefolk og vakter. Resten beholder jobbene sine
		int32 I = 0; for (const Jobb J : {Jobb::Smi, Jobb::Smi, Jobb::Gruve, Jobb::Gruve, Jobb::Gruve, Jobb::Vakt, Jobb::Vakt, Jobb::Vakt}) { while (Bygd.folk[I].barn) ++I; Bygd.GiJobb(Bygd.folk[I++].id, J); } return true; });
	TilDet(TEXT("smedene arbeider i smia"), 60, [=, this] { return Arbeid.Contains(Nr(Slag::Smie)); }); Steg.Add([=, this] { if (Hytte != Nr(Slag::Smie)) Klikkpaa(Slag::Smie); Hjemme(); return Stegtid > 0.5; }); Ta(TEXT("86_smedene"));
	Steg.Add([=, this] { Klikkpaa(Slag::Gruvehus); Sjekk(TEXT("et klikk åpner gruven"), Hytte == Nr(Slag::Gruvehus) && Inne()); Trykkpaa(ONSKET + 1); Hjemme(); Sjekk(TEXT("gruven leter etter jern"), Bygd.gruver.count(Hytte) && Bygd.gruver.at(Hytte).onske == 1); return true; });
	TilDet(TEXT("det første nivået er gravd, og noe er hentet opp"), 90, [=, this] { const auto G = Bygd.gruver.find(Nr(Slag::Gruvehus)); return G != Bygd.gruver.end() && G->second.dybde > 0 && Bygd.Fylt(Bygd.ting.at(G->first)) > 0; }); Steg.Add([=, this] { if (Hytte != Nr(Slag::Gruvehus)) Klikkpaa(Slag::Gruvehus); Hjemme(); if (Stegtid <= 0.5) return false; Sjekk(TEXT("alle i gruven står på én rad, over tallene"), Bygd.Folkeplass(Hytte) == 3 && Arbeiderboks(2).Sted.Y == Arbeiderboks(0).Sted.Y && Hytteboks().Har(Arbeiderboks(2).Sted + Arbeiderboks(2).Str)); return true; }); Ta(TEXT("87_gruven"));
	Steg.Add([=, this] { Trykkpaa(ONSKET + 1); Sjekk(TEXT("et klikk til tar ønsket bort"), Bygd.gruver.at(Hytte).onske == -1); VelgHytte(0); return true; }); TilDet(TEXT("et verktøy er ferdig, og noen bruker det"), 120, [this] { for (const smie::Redskap& V : Bygd.verksted.ting) if (V.eier >= 0) return true; return false; });
	Steg.Add([=, this] { if (Hytte != Nr(Slag::Smie)) Klikkpaa(Slag::Smie); Hjemme(); return Stegtid > 0.5; }); Ta(TEXT("88_verktoy")); Steg.Add([=, this] { bool bFri = Hytta() != nullptr; for (const FMeldeboks& M : Meldebokser()) bFri &= !M.Boks.Treffer(Hytteboks()); bFri &= Meldebokser().Num() == FMath::Min(Maksmeldinger(), Meldinger.Num()); /* og ingen av dem er borte */ Sjekk(TEXT("beskjedene dekker ikke smiepanelet"), bFri); VelgHytte(0); return true; });
	// natten: vakten i tårnet, faklene og ulvene. Først er de bare øyne i mørket
	TilDet(TEXT("fakkelen brenner, og en vakt står i tårnet"), 60, [=, this] { const auto F = Bygd.ting.find(Nr(Slag::Fakkel)); bool bVakt = false; for (const Folk& A : Bygd.folk) bVakt |= Taarnet(A) != nullptr; return bVakt && F != Bygd.ting.end() && F->second.varme > 0 && Klokke(Bygd.tikk) > 1480.0; });
	Steg.Add([=, this] { const Ting& T = Bygd.ting.at(Nr(Slag::Vakttaarn)); Kameramal = FVector2D(T.x + 1, T.y) * R; Zoommal = 2.5; Hjemme(); return Stegtid > 1.2; }); Ta(TEXT("89_vakten")); Steg.Add([=, this] { { const Ting& T = Bygd.ting.at(Nr(Slag::Vakttaarn)); Mus = Skjerm(T.x + T.b * 0.5, T.y + T.h - 1.85); Klikk(); } Sjekk(TEXT("et klikk under vaktene åpner vakttårnet"), Hytte == Nr(Slag::Vakttaarn) && Inne()); Hjemme(); return true; }); Vent(0.5); Ta(TEXT("90_taarnet")); Steg.Add([=, this] { VelgHytte(0); const Ting& T = Bygd.ting.at(Nr(Slag::Fakkel)); Kameramal = FVector2D(T.x, T.y) * R; return Stegtid > 1.2; }); Ta(TEXT("90_fakkelen"));
	TSharedRef<bool> Morke = MakeShared<bool>(false); Steg.Add([=, this] { VelgHytte(0); Zoommal = UTSIKT; Bygd.fare = 100; Sjekk(TEXT("ulvene kommer"), Juks::Ulver(Bygd)); return true; });
	TilDet(TEXT("en ulv kom så nær at den kan ses"), 40, [=, this] { for (const ulv::Ulv& U : Bygd.ulver.ulver) if (const FUlv* V = Ulvesteder.Find(U.id); V && Sikt(U.x, U.y) == ESikt::Synlig) { *Morke = !Bygd.ulver.varslet; Kameramal = V->Sted; return true; } return false; }); Steg.Add([this] { Fart = 0; return Stegtid > 1.2; }); Ta(TEXT("91_oyne")); Steg.Add([=, this] { Sjekk(TEXT("ulvene er ute før noen har sett dem"), *Morke); return true; });
	TilDet(TEXT("noen så ulvene, og det meldes"), 40, [this] { return Bygd.ulver.varslet || !Bygd.ulver.ute; });
	// kameraet følger en ulv som er i syne, så bildet alltid har den med
	TilDet(TEXT("ulvene synes når noen har sett dem"), 40, [=, this] { Zoommal = 2.5; for (const ulv::Ulv& U : Bygd.ulver.ulver) if (const FUlv* V = Ulvesteder.Find(U.id); V && Sikt(U.x, U.y) == ESikt::Synlig) { Fart = 1; Kameramal = V->Sted; return FVector2D::Distance(Kamera, V->Sted) < 1.5 * R; } return false; }); Ta(TEXT("92_ulvene"));
	TilDet(TEXT("natten er over"), 40, [this] { return !Bygd.ulver.ute && !Bygd.Natt(); }); Steg.Add([this] { Kameramal = Hjem(); bool bRent = Ulvesteder.IsEmpty(); for (int32 V = 0; V < VARER; ++V) bRent &= !Juks::Avvik(Bygd, static_cast<Vare>(V)); Sjekk(TEXT("regnskapet stemmer etter natten"), bRent);
		const ulv::Rapport Foer = Bygd.ulver.rapport; for (const int Tatt : {0, 6}) { Meldinger.Reset(); Bygd.ulver.rapport = {}; Bygd.ulver.rapport.kom = 2; Bygd.ulver.rapport.tatt = Tatt; Hendelse H; H.slag = Hendelse::Ulver; H.hva = ulv::Hendelse::Slutt; H.tekst = "Wolves came in the night"; Bygd.hendelser.push_back(H); LesHendelser(); Sjekk(Tatt ? TEXT("en natt der ulvene tok mat, meldes som ille") : TEXT("en natt uten tap meldes som bra"), Meldinger.Num() == 1 && Meldinger[0].bIlle == (Tatt > 0)); } Meldinger.Reset(); Bygd.ulver.rapport = Foer; const std::string S = Bygd.Lagre(); gard::Bygd N; Sjekk(TEXT("lagring og lasting med håndverk"), N.Last(S) && N.Lagre() == S); return true; });
	Steg.Add([this] { Bygd.tikk = 3 * AARSDAGER * DOGN + 700; Zoommal = 1.35; return true; }); Vent(4.5); Ta(TEXT("93_vinter"));
}
