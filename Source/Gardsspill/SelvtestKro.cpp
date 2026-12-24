// Selvtesten som kjøres med -Selvtest -Kro. Se Selvtest.cpp
#include "Spill.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

void ASkog::LagKrotest()
{
#include "Selvtest.inl"
	// kroa: bygges, folk går dit selv når dagen er på hell, reisende sover der, og panelet husker kvelden
	TSharedRef<int32> Kro = MakeShared<int32>(0); const auto Hjemme = [this] { Mus = FVector2D(Vindu.X * 0.5, 4); }; const auto Status = [this] { FLinearColor Tone; const Ting* T = Kroen(); return T ? Krostatus(*T, Tone) : FString(); };
	const auto Klikkpaa = [=, this] { const Ting& T = Bygd.ting.at(*Kro); Mus = Skjerm(T.x + T.b * 0.5, T.y + T.h - 3.0); Klikk(); return Hytte == T.id && Kroen(); };
	const auto Inne = [this] { const FBoks K = Kroboks(); bool b = K.Sted.X >= MARG && K.Sted.Y >= MARG && K.Sted.X + K.Str.X <= Flatebredde() - MARG && K.Sted.Y + K.Str.Y <= 540.0 - MARG - KH; for (int32 I = 0; I < vertshus::PLASSER; ++I) { const FBoks Q = Gjesteboks(I); b &= K.Har(Q.Sted) && K.Har(Q.Sted + Q.Str); } return b; };
	const auto Forsyn = [this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Lager) { if (T.varer[KAAL] < 100) Bygd.GiVarer(Id, KAAL, 100 - T.varer[KAAL]); } };
	Steg.Add([=, this] { Start = 0.0; Bygd = gard::Bygd(); Juks::Lag(Bygd, Juks::Oppsett::Stor, 4); Bygd.maalnr = 99; Bygd.fare = 0; Nullstill(false); Kamera = Kameramal = Hjem(); return true; }); Vent(1.0);
	Steg.Add([=, this] { Tilbygg(Slag::Kro); return Stegtid > 0.4; }); Ta(TEXT("01_meny")); Steg.Add([=, this] { Apne(EPanel::Ingen); return true; });
	Sett(Slag::Kro, [=] { return Plass(Slag::Kro); }, TEXT("02_plasser")); Vent(0.4); Ta(TEXT("03_tomt"));
	Steg.Add([=, this] { for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Tomt && T.blir == Slag::Kro) *Kro = Id; Juks::Ferdigstill(Bygd); const Ting& T = Bygd.ting.at(*Kro); Kameramal = FVector2D(T.x + 2.5, T.y) * R; Zoommal = 2.0; Bygd.tikk += (DOGN - Bygd.tikk % DOGN) % DOGN + NATT / 2; Hjemme(); Sjekk(TEXT("kroa er bygget"), T.slag == Slag::Kro); return true; }); Vent(1.4);
	Steg.Add([=, this] { Forsyn(); Sjekk(TEXT("et klikk på taket åpner panelet, og alt får plass i det"), Klikkpaa() && Inne()); Sjekk(TEXT("den er stengt midt på dagen"), Status() == TEXT("Opens in the evening") && Bygd.Kroa(*Kro) == 0 && Bygd.kroer.hus.empty()); Mus = (Kryss(Kroboks()).Sted + FVector2D(9, 9)) * Flateskala(); Klikk(); Sjekk(TEXT("krysset lukker panelet"), !Kroen()); Klikkpaa(); Hjemme(); return true; }); Vent(0.4); Ta(TEXT("04_om_dagen"));
	Steg.Add([=, this] { VelgHytte(0); Sjekk(TEXT("handelsfolk er i bygda"), Juks::Besok(Bygd, nabo::Aerend::Handel, 3) >= 0); return true; });
	TilDet(TEXT("folk går på kroa selv om kvelden, og de reisende er der"), 40, [=, this] { Forsyn(); return Bygd.Krogjester(*Kro).size() >= 3 && Bygd.Kroa(*Kro) > static_cast<int32>(Bygd.Krogjester(*Kro).size()); });
	Steg.Add([=, this] { Fart = 0; Klikkpaa(); Hjemme(); return true; }); Vent(1.2);
	Steg.Add([=, this] { const std::vector<int> G = Bygd.Krogjester(*Kro); bool bBorte = true; for (const int Id : G) bBorte &= Vis.Contains(Id) && Vis[Id].Bilde.IsEmpty(); Sjekk(TEXT("de som er inne, tegnes ikke ute"), bBorte && !G.empty()); SettNabosyn(); Sjekk(TEXT("de reisende på kroa står ikke i leiren"), Nabosyn.Paakro.size() == Bygd.Overnatter(*Kro).size() && !Nabosyn.Paakro.empty());
		Sjekk(TEXT("panelet sier hvor de reisende er fra"), Status().StartsWith(TEXT("Guests from "))); Sjekk(TEXT("det brenner i peisen"), Husliv.Contains(*Kro) && Husliv[*Kro].Ild > 0.3);
		const auto Handler = [](const FMelding& M) { return M.Tekst.StartsWith(TEXT("Traders from ")); }; Sjekk(TEXT("tilbudet står på lappen, ikke i en beskjed også, og huskes i What happened"), Saker.Num() > 0 && !Meldinger.ContainsByPredicate(Handler) && Siste.ContainsByPredicate(Handler)); return true; }); Ta(TEXT("05_kveld"));
	Steg.Add([=, this] { Peker(Gjesteboks(Bygd.Kroa(*Kro) - 1)); return Stegtid > 0.4; }); Ta(TEXT("06_reisende")); Steg.Add([=, this] { const int32 Nr = Hytte; Klikk(); Sjekk(TEXT("en reisende har ikke noe kort"), Hytte == Nr && !Valgt); return true; }); Steg.Add([=, this] { Peker(Gjesteboks(0)); return Stegtid > 0.4; }); Ta(TEXT("07_gjest"));
	Steg.Add([=, this] { const std::vector<int> G = Bygd.Krogjester(*Kro); Klikk(); Sjekk(TEXT("et klikk på en gjest åpner kortet"), !G.empty() && Valgt == G[0] && !Hytte); Hjemme(); return true; }); Vent(0.5); Ta(TEXT("08_kortet"));
	Steg.Add([=, this] { Velg(0, false); Fart = 1; for (const int Id : Bygd.Krogjester(*Kro)) Bygd.Finn(Id)->sult = FMath::Min(Bygd.Finn(Id)->sult, tall::METT - 2 * tall::MAALTID); return true; }); TilDet(TEXT("det er natt, og kvelden er gjort opp"), 40, [=, this] { return Bygd.Natt() && Bygd.kroer.hus.count(*Kro) && Bygd.kroer.hus.at(*Kro).sist.dag == Bygd.Dag(); });
	Steg.Add([=, this] { Fart = 0; return Stegtid > 1.5; }); Ta(TEXT("09_natt")); Steg.Add([=, this] { const vertshus::Sist& S = Bygd.kroer.hus.at(*Kro).sist; Sjekk(TEXT("kvelden har gjester, mat og en fortelling"), S.gjester >= 3 && S.reisende > 0 && S.maaltider > 0 && S.historie >= 0 && !S.forteller.empty() && !S.fra.empty()); Klikkpaa(); Hjemme(); return true; }); Vent(0.5); Ta(TEXT("10_fortellingen"));
	Steg.Add([=, this] { const std::string S = Bygd.Lagre(); gard::Bygd N; Sjekk(TEXT("lagring og lasting med kro"), N.Last(S) && N.Lagre() == S && N.kroer == Bygd.kroer); InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape, IE_Pressed, 1.0f)); Sjekk(TEXT("Escape lukker panelet og ikke mer"), !Hytte && !bMeny); Fart = 1; return true; });
	TilDet(TEXT("kroa er tom igjen neste dag"), 40, [=, this] { return !Bygd.Natt() && Bygd.Klokke() > 10 && Bygd.Klokke() < 60 && Bygd.Kroa(*Kro) == 0; }); Vent(0.5); Steg.Add([=, this] { Klikkpaa(); Hjemme(); Sjekk(TEXT("panelet viser forrige kveld"), Bygd.kroer.hus.at(*Kro).sist.dag == Bygd.Dag() - 1 && Status() == TEXT("Opens in the evening")); return true; }); Vent(0.5); Ta(TEXT("11_dagen_etter"));
	Steg.Add([=, this] { VelgHytte(0); Aapnekart(true); return Stegtid > 0.6; }); Ta(TEXT("12_kartet")); Steg.Add([=, this] { Aapnekart(false); Bygd.tikk = 3 * AARSDAGER * DOGN + 700; Forsyn(); return true; }); Vent(4.5); Ta(TEXT("13_vinter"));
}
