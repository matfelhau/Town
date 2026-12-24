// De andre byene i spillet: fyller ut det Nabotegning trenger å vite om bygda, og fører klikk og nyheter mellom panelet og reglene.
// Hvordan det ser ut, står i Nabotegning.cpp. Hva som skjer med folk og varer, står i Kjerne/Naboskap.cpp
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;

// Et åpent sted ved bålet der de som kommer, kan slå leir. Ses på én gang om dagen, så leiren ikke flytter seg mens de står der
static FIntPoint Finnleir(const Bygd& B)
{
	if (B.Alle(Slag::Baal).empty()) return FIntPoint(0, 0);
	const Ting& T = B.ting.at(B.Alle(Slag::Baal)[0]); const auto Aapent = [&](int32 X, int32 Y) { for (int32 J = -2; J <= 2; ++J) for (int32 I = -3; I <= 3; ++I) if (B.Paa(X + I, Y + J) || !B.Fri(X + I, Y + J) || !B.Tomtegrunn(X + I, Y + J)) return false; return true; };
	for (int32 D = 4; D < 24; ++D) for (int32 J = -D; J <= D; ++J) for (int32 I = -D; I <= D; ++I) if (FMath::Max(FMath::Abs(I), FMath::Abs(J)) == D && Aapent(T.x + I, T.y + J)) return FIntPoint(T.x + I, T.y + J);
	return FIntPoint(T.x, T.y + 3);
}

// Hvem en person fra en annen by er. Huskes, for det tar litt tid å regne ut
const ASkog::FByfolk& ASkog::Byfolket(const nabo::Innbygger& Q) const
{
	const bool bVinter = Bygd.Tid() == Aarstid::Vinter; const FString Nokkel = FString::Printf(TEXT("%u %d %d %d %d"), Q.fro, Q.nr, static_cast<int32>(Q.biom), Q.alder, bVinter ? 1 : 0);
	if (const FByfolk* F = Byfolk.Find(Nokkel)) return *F;
	if (Byfolk.Num() > 4000) Byfolk.Reset();
	const folkelag::Menneske M = folkelag::Innbygger(*Bygd::Deler, {Q.fro, Q.biom}, Q.nr, Q.alder); FByfolk N; N.Navn = UTF8_TO_TCHAR(M.navn.c_str());
	// arbeidet de gjør, følger nummeret, så de har klær etter det
	static const Jobb ARBEID[] = {Jobb::Ingen, Jobb::Dyrk, Jobb::Hogg, Jobb::Gruve, Jobb::Bygg, Jobb::Sank}; const Jobb Gjor = M.Barn() || M.Gammel() ? Jobb::Ingen : ARBEID[Q.nr % UE_ARRAY_COUNT(ARBEID)];
	N.Figur = P->Person(utseende::Kle(*Bygd::Deler, M.utseende, {M.kvinne, M.Barn(), M.Gammel(), static_cast<int>(Gjor), bVinter})); return Byfolk.Add(Nokkel, MoveTemp(N));
}

void ASkog::SettNabosyn()
{
	if (Leirdag != Bygd.Dag()) { Leirdag = Bygd.Dag(); Nabosyn.Leirplass = Finnleir(Bygd); }
	Nabovi = Bygd.Vi(); FNabosyn& S = Nabosyn; S.P = P; S.Verden = &Bygd.utland; S.Vi = &Nabovi; S.Dagbok = &Bygd.dagbok; S.Hjorne = FIntPoint(Bygd.HjorneX(), Bygd.HjorneY()); S.Tikk = Bygd.tikk % DOGN; for (int32 G = 0; G < nabo::GODS; ++G) S.Rom[G] = Bygd.Romfor(nabo::Gods(G)); S.Tid = Tid; S.Bredde = Flatebredde(); S.Mus = TilFlate(Mus); S.bVinter = Sno > 0.5; S.bLys = Bygd.Natt();
	if (!S.Lys)
	{
		S.Lys = [this](double X, double Y) { return Lys(X, Y); };
		S.Sikt = [this](int32 X, int32 Y) { const ESikt V = Sikt(X, Y); return V == ESikt::Ukjent ? ENabosikt::Ukjent : V == ESikt::Husket ? ENabosikt::Husket : ENabosikt::Synlig; };
		S.Fri = [this](int32 X, int32 Y) { return Bygd.Tomtegrunn(X, Y); };
		S.Navn = [this](const nabo::Innbygger& Q) { return Bygd::Deler ? Byfolket(Q).Navn : FString(TEXT("A stranger")); };
		S.Figur = [this](const nabo::Innbygger& Q, const TCHAR* Endelse) { return Bygd::Deler ? TEXT("f_") + Byfolket(Q).Figur + Endelse : FString(); };
	}
	// bare ett panel er åpent om gangen
	if (Nabotegning.Apent() && (bMeny || bKart || Valgt || Hytte || Apent != EPanel::Ingen || Dra == EDra::Bygg)) Nabotegning.Lukk();
}

void ASkog::ApneByer(byskjerm::Ark Side, int32 By)
{
	Aapnekart(false); if (Apent != EPanel::Ingen) Apne(EPanel::Ingen); Valgt = Hytte = 0; bFraListe = false; SettNabosyn(); Nabotegning.Apne(Nabosyn, Side, By); Lyd->Spill(ELyd::Klikk);
}
void ASkog::Byknapp() { if (Nabotegning.Apent()) { Nabotegning.Lukk(); Lyd->Spill(ELyd::Slipp); } else ApneByer(Nabotegning.Uro(Nabosyn) && Bygd.utland.tilbud.by >= 0 ? byskjerm::Ark::Besok : byskjerm::Ark::Byer); }

void ASkog::Byklikk()
{
	SettNabosyn(); const byskjerm::Svar V = Nabotegning.Klikk(Nabosyn); using byskjerm::Svar;
	if (V.hva == Svar::Ingen) return;
	if (V.hva == Svar::Vis) { Nabotegning.Lukk(); Kameramal = (FVector2D(V.x + Bygd.HjorneX(), V.y + Bygd.HjorneY()) + 0.5) * R; }
	else if (V.hva == Svar::Sendt || V.hva == Svar::Byttet || V.hva == Svar::Betalt) { Bygd.Gjennomfor(V); if (Valgt && !Bygd.Finn(Valgt)) Valgt = 0; Lyd->Spill(ELyd::Kort); SettNabosyn(); return; }
	Lyd->Spill(V.hva == Svar::Lukket ? ELyd::Slipp : ELyd::Klikk);
}

// Et klikk i verden på en by eller på leiren til dem som er på besøk
bool ASkog::KlikkBy(FIntPoint Q)
{
	if (Bygd.utland.byer.empty() || Ukjent(Q.X, Q.Y)) return false;
	if (Bygd.utland.tilbud.by >= 0 && FMath::Abs(Q.X - Nabosyn.Leirplass.X) <= 3 && FMath::Abs(Q.Y - Nabosyn.Leirplass.Y) <= 2) { ApneByer(byskjerm::Ark::Besok); return true; }
	for (const int I : byskjerm::Kjente(Bygd.utland, Nabovi)) { const nabo::By& B = Bygd.utland.byer[static_cast<size_t>(I)]; if (FMath::Abs(B.x + Bygd.HjorneX() - Q.X) <= 14 && FMath::Abs(B.y + Bygd.HjorneY() - Q.Y) <= 10) { ApneByer(byskjerm::Ark::Byer, I); return true; } }
	return false;
}

// Nyhetene fra byene blir beskjeder. Kommer noen med varer, åpnes tilbudet når spilleren ikke holder på med noe annet
void ASkog::LesBynytt()
{
	bool bBesok = false; Meldinger.RemoveAll([this](const FMelding& M) { return M.By.by >= 0 && !byskjerm::Gjelder(Bygd.utland, M.By); }); // de har gått, eller spilleren har svart
	for (const byskjerm::Linje& L : Bygd.bynytt) if (byskjerm::Gjelder(Bygd.utland, L)) { const bool bIlle = byskjerm::Haster(L.slag); Meld({UTF8_TO_TCHAR(L.ord.c_str()), nullptr, Farge(byskjerm::Tone(L.slag)), 0.0, bIlle, L}); if (bIlle) Lyd->Spill(ELyd::Feil, 0.5f); bBesok |= L.slag == nabo::Nyhet::Handler; }
	Bygd.bynytt.clear();
	if (bBesok && !bTest && Start <= 0.0 && Fart == 1 && !bMeny && !bKart && !Valgt && !Hytte && Apent == EPanel::Ingen && Dra == EDra::Ingen && !Nabotegning.Apent()) ApneByer(byskjerm::Ark::Besok);
}

// Knappen ved siden av statistikken: to hus, og et rødt tall når noen venter på svar
void ASkog::TegnByknapp()
{
	if (Bygd.utland.byer.empty()) return;
	const FBoks K = Byikon(); const bool bPaa = Nabotegning.Apent(), bO = KnappUnder(Mus) == 6; const FLinearColor C = bPaa ? Farge(Morkt) : bO ? FLinearColor::White : Farge(Krem);
	P->Panel(K.Sted, K.Str, bPaa ? Farge(Gull) : bO ? Farge(0x3a4f86) : Farge(Morkt, 0.88f), 2.0);
	for (int32 H = 0; H < 2; ++H) { const double X = K.Sted.X + 4.0 + H * 9.0, Y = K.Sted.Y + (H ? 9.0 : 6.0); for (int32 I = 0; I < 4; ++I) P->Flate(FVector2D(X + 3.0 - I, Y + I), FVector2D(2.0 + 2 * I, 1.0), C); P->Flate(FVector2D(X + 1.0, Y + 4.0), FVector2D(2.0, K.Sted.Y + 18.0 - Y - 4.0), C); P->Flate(FVector2D(X + 5.0, Y + 4.0), FVector2D(2.0, K.Sted.Y + 18.0 - Y - 4.0), C); P->Flate(FVector2D(X + 3.0, Y + 4.0), FVector2D(2.0, 2.0), C); }
	if (const int32 N = Nabotegning.Uro(Nabosyn)) { P->Flate(K.Sted + FVector2D(K.Str.X - 7.0, -4.0), FVector2D(11, 11), Farge(Rodt)); P->Tekst(FString::FromInt(N), K.Sted + FVector2D(K.Str.X - 1.0, -3.0), FLinearColor::White, 1.0, 0.5); }
	if (bO && !bPaa) Hint(TEXT("Other towns (T)"), K.Sted.X + K.Str.X * 0.5, 0.0, MARG + TOPP + 6.0);
}

// Kjøres med -Selvtest -Byer: venter på de første handelsfolkene, bytter med dem, og går til den nærmeste byen
void ASkog::LagBytest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Klikk = [this](FVector2D Flate) { Mus = Flate * Flateskala(); Trykk(); Slipp(); }; const auto IVerden = [this](FIntPoint Q) { return (((FVector2D(Q) + 0.5) * R - Kamera) * Zoom + Vindu * 0.5) / Flateskala(); };
	const auto Tast = [this](const FKey& K) { FInputKeyEventArgs A; A.Key = K; A.Event = IE_Pressed; InputKey(A); }; const auto Frem = [this](TFunction<bool()> Ferdig) { for (int32 I = 0; I < 14 * DOGN && !Ferdig(); ++I) { if (Bygd.tikk % DOGN == 0) for (const Vare V : {VED, KAAL, STEIN}) Juks::Gi(Bygd, V, 12); Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); } return Ferdig(); };
	const auto By = [this] { int32 Best = -1; double D = 1e18; for (int32 I = 0; I < static_cast<int32>(Bygd.utland.byer.size()); ++I) { const nabo::By& B = Bygd.utland.byer[I]; const double A = FVector2D::Distance(FVector2D(B.x, B.y), FVector2D(Nabovi.x, Nabovi.y)); if (B.lever && A < D) { D = A; Best = I; } } return Best; };
	const TSharedRef<int32> Naermest = MakeShared<int32>(-1); const auto Midt = [=, this] { const nabo::By& B = Bygd.utland.byer[*Naermest]; return FIntPoint(B.x + Bygd.HjorneX(), B.y + Bygd.HjorneY()); };

	Gjor([=, this] { Start = 0.0; Fart = 0; SettNabosyn(); *Naermest = By(); Sjekk(TEXT("det finnes andre byer"), *Naermest >= 0); const bool bKom = Frem([this] { return Bygd.utland.tilbud.by >= 0; }); Sjekk(TEXT("handelsfolk kom de første dagene"), bKom && Bygd.Dag() <= 9); Frem([this] { return Bygd.tikk % DOGN == 700; }); LesBynytt(); Sjekk(TEXT("det kom en beskjed"), Meldinger.Num() > 0); SettNabosyn(); Kameramal = Kamera = FVector2D(Nabosyn.Leirplass) * R; });
	Vent(1.2); Gjor([this] { Sjekk(TEXT("knappen viser at noen venter"), Nabotegning.Uro(Nabosyn) == 1); }); Ta(TEXT("80_leir"));
	Gjor([=, this] { Klikk(IVerden(Nabosyn.Leirplass)); Sjekk(TEXT("et klikk på leiren åpner tilbudet"), Nabotegning.Apent()); Mus = FVector2D(2, 200) * Flateskala(); }); Vent(0.6); Ta(TEXT("81_tilbud"));
	Gjor([=, this] { const nabo::Tilbud T = Bygd.utland.tilbud; const long long For = Bygd.teller.handler; const int32 Fikk = Nabovi.lager[T.faar]; Klikk(FVector2D(Flatebredde() - 215.0, 303.0)); Sjekk(TEXT("byttet ble gjort, og varene er på lageret"), Bygd.utland.tilbud.by < 0 && Bygd.teller.handler == For + 1 && Bygd.Vi().lager[T.faar] > Fikk); bool bRett = true; for (int32 V = 0; V < VARER; ++V) bRett &= Juks::Avvik(Bygd, Vare(V)) == 0; Sjekk(TEXT("regnskapet stemmer"), bRett); Nabotegning.Lukk(); });
	Gjor([=, this] { Tast(EKeys::T); Sjekk(TEXT("T åpner listen over byer"), Nabotegning.Apent()); }); Vent(0.6); Ta(TEXT("82_byer")); Gjor([=, this] { Tast(EKeys::P); }); Vent(0.2); Gjor([=, this] { Sjekk(TEXT("bare ett panel er åpent"), !Nabotegning.Apent() && Apent == EPanel::Tall); Tast(EKeys::P); Klikk(Byikon().Sted + Byikon().Str * 0.5); Sjekk(TEXT("knappen åpner det samme"), Nabotegning.Apent()); Tast(EKeys::Escape); Sjekk(TEXT("Esc lukker det"), !Nabotegning.Apent() && !bMeny); });
	// noen går til byen
	Gjor([=, this] { const FIntPoint M = Midt(); Juks::Avdekk(Bygd, M.X, M.Y, 60); for (int32 D = 0; D < 20; ++D) if (Bygd.Fri(M.X + D, M.Y + 2)) { Folk& F = Bygd.folk[0]; Bygd.GiJobb(F.id, Jobb::Ingen); F.plan = {}; F.bane.clear(); F.steg = 0; F.x = F.tx = M.X + D; F.y = F.ty = M.Y + 2; break; } for (int32 I = 0; I < 41; ++I) Bygd.Tikk(); FinnKjentland(); Sjekk(TEXT("byen er funnet"), Bygd.utland.vet[*Naermest].sett); LesBynytt(); Kameramal = Kamera = FVector2D(M) * R; }); Vent(1.5); Ta(TEXT("83_by"));
	Gjor([this] { Zoommal = 1.0; }); Vent(1.5); Ta(TEXT("84_by_oversikt")); Gjor([=, this] { Klikk(IVerden(Midt() + FIntPoint(0, -6))); Sjekk(TEXT("et klikk på byen åpner siden dens"), Nabotegning.Apent()); Mus = FVector2D(2, 200) * Flateskala(); }); Vent(0.6); Ta(TEXT("85_by_side"));
	Gjor([=, this] { Tast(EKeys::M); }); Vent(0.6); Ta(TEXT("86_kart")); Gjor([=, this] { Sjekk(TEXT("kartet lukket panelet"), bKart && !Nabotegning.Apent()); Tast(EKeys::M); Bygd.tikk += 4700 - Bygd.tikk % DOGN; Zoommal = UTSIKT; }); Vent(1.5); Ta(TEXT("87_by_natt"));
	Gjor([=, this] { Sjekk(TEXT("bygda kan lagres og lastes med byene"), [this] { const std::string L = Bygd.Lagre(); gard::Bygd N; return N.Last(L) && N.Lagre() == L; }()); });
	Gjor([=, this] { Bygd.tikk = (3 * AARSDAGER + 12) * DOGN + 1200; Dagvist = Bygd.Dag(); Sno = 1.0; Tall.Start(Bygd, Bygd.teller); }); Vent(1.5); Ta(TEXT("88_by_vinter"));
	Gjor([this] { const FIntPoint B = Rute(Hjem()); Folk& F = Bygd.folk[0]; F.plan = {}; F.bane.clear(); F.steg = 0; F.x = F.tx = B.X + 1; F.y = F.ty = B.Y + 1; Bygd.Tikk(); SettNabosyn(); Zoommal = 1.0; }); Vent(1.5); Ta(TEXT("89_by_husket")); // ingen er der lenger, så skiltet sier hvor gammelt bildet er
}
