// De andre byene i spillet: fyller ut det Nabotegning trenger å vite om bygda, og fører klikk og nyheter mellom panelet og reglene.
// Hvordan det ser ut, står i Nabotegning.cpp. Hva som skjer med folk og varer, står i Kjerne/Naboskap.cpp
#include "Peker.h"
#include "Tegnehjelp.h"
#include "Lagring.h"
#include "Utvikler.h"
#include "Kjerne/Juks.h"

using namespace gard;
using namespace tegning;


// Et åpent sted ved bålet der de som kommer, kan slå leir. Ses på én gang om dagen, så leiren ikke flytter seg mens de står der
FIntPoint ASkog::Aapenplass(FIntPoint Ikke, int32 Fra) const // Ikke er en plass som er tatt, eller 0, 0
{
	const gard::Bygd& B = Bygd;
	if (B.Alle(Slag::Baal).empty()) return FIntPoint(0, 0);
	const Ting& T = B.ting.at(B.Alle(Slag::Baal)[0]); const auto Aapent = [&](int32 X, int32 Y) { for (int32 J = -2; J <= 2; ++J) for (int32 I = -3; I <= 3; ++I) if (B.Paa(X + I, Y + J) || !B.Fri(X + I, Y + J) || !B.Tomtegrunn(X + I, Y + J)) return false; return true; };
	for (int32 D = Fra; D < 24; ++D) for (int32 J = -D; J <= D; ++J) for (int32 I = -D; I <= D; ++I) if (FMath::Max(FMath::Abs(I), FMath::Abs(J)) == D && (Ikke == FIntPoint(0, 0) || FMath::Abs(T.x + I - Ikke.X) > 7 || FMath::Abs(T.y + J - Ikke.Y) > 5) && Aapent(T.x + I, T.y + J)) return FIntPoint(T.x + I, T.y + J);
	return Fra > 4 ? Aapenplass(Ikke) : FIntPoint(T.x, T.y + 3); // er det ikke plass lenger ute, tas det nærmeste
}

// Hvem en person fra en annen by er, og hva hen har på seg: hjemme klær etter arbeidet, og på reise farge fra byen. I et slag er vil og forer som i folkelag::Slagdrakt.
// Huskes til neste dag, eller til noen drar eller kommer
const ASkog::FByfolk& ASkog::Byfolket(const nabo::Innbygger& Q, int32 Vil, bool bForer) const
{
	const bool bVinter = Bygd.Tid() == Aarstid::Vinter, bFange = std::any_of(Bygd.fanger.begin(), Bygd.fanger.end(), [&](const nabo::Innbygger& F) { return F.fro == Q.fro && F.nr == Q.nr; }); if (!Gjestene) Gjestene = MakeShared<gjester::Gjestebok>(Bygd::Deler);
	uint32 Naa = static_cast<uint32>(Bygd.Dag()) * 2654435761u + static_cast<uint32>(Bygd.utland.byer.size()); for (const nabo::Flokk& F : Bygd.utland.flokker) Naa = Naa * 31u + static_cast<uint32>(F.id) * 7u + static_cast<uint32>(F.hvem.size());
	if (Naa != Gjestenaa || Byfolk.IsEmpty()) { Gjestenaa = Naa; Byfolk.Reset(); Gjestene->Oppdater(Bygd.utland, Bygd.Hjemsted()); }
	const FString Nokkel = FString::Printf(TEXT("%u %d %d %d %d %d"), Q.fro, Q.nr, Q.alder, (bVinter ? 1 : 0) + (bFange ? 2 : 0), Vil, bForer ? 1 : 0); if (const FByfolk* F = Byfolk.Find(Nokkel)) return *F;
	const gjester::Gjest& G = bFange ? Gjestene->Finn(Q, bVinter, gjester::Rolle::Fange, nabo::VI) : Gjestene->Finn(Q, bVinter); FByfolk N; N.Navn = UTF8_TO_TCHAR(G.navn.c_str());
	N.Figur = P->Person(Vil < 0 || bFange ? G.drakt : folkelag::Slagdrakt(*Bygd::Deler, folkelag::Innbygger(*Bygd::Deler, {Q.fro, Q.biom}, Q.nr, nabo::Levd(Q.alder)), Gjestene->Merke(G.by), bVinter, Vil, bForer)); return Byfolk.Add(Nokkel, MoveTemp(N));
}

void ASkog::SettNabosyn()
{
	if (Leirdag != Bygd.Dag()) { Leirdag = Bygd.Dag(); Nabosyn.Leirplass = Aapenplass(FIntPoint(0, 0)); }
	Nabovi = Bygd.Vi(); FNabosyn& S = Nabosyn; S.P = P; S.Verden = &Bygd.utland; S.Vi = &Nabovi; S.Dagbok = &Bygd.dagbok; S.bFolkene = Bygd.Folkene(selvstyre::Omraade::Handel); S.Hjorne = FIntPoint(Bygd.HjorneX(), Bygd.HjorneY()); S.Tikk = Bygd.tikk % DOGN; for (int32 G = 0; G < nabo::GODS; ++G) S.Rom[G] = Bygd.Romfor(nabo::Gods(G)); S.Tid = Tid; S.Bredde = Flatebredde(); S.Mus = TilFlate(Mus); S.bVinter = Sno > 0.5; S.bLys = Bygd.Natt(); S.Paakro.clear(); if (const auto& Kroer = Bygd.Alle(Slag::Kro); !Kroer.empty() && Bygd.Klokke() >= behov::KVELD) for (const gard::Bygd::Krogjest& Q : Bygd.Overnatter(Kroer[0])) S.Paakro.push_back(*Q.hvem); S.Spor = Bygd.allianser.tilbud; S.Folges = Utvikler ? Utvikler->Folges() : 0;
	if (!Hentsaker) { Hentsaker = [this] { return saker::Venter(Bygd.utland, Bygd.Vi(), Bygd.allianser.tilbud, Bygd.allianser.frist, &Bygd.byhandel, Bygd.Reisesider(), Bygd.Bistandssak(), Bygd.Krigssak(), Bygd.Oppsigelsessak()); }; Apnesak = [this](const saker::Sak& Q) { ApneByer(Q.ark, Q.by); Nabotegning.Settmaal(Q.maal); }; } // lappene under dagen
	if (!S.Lys)
	{
		S.Lys = [this](double X, double Y) { return Lys(X, Y); };
		S.Sikt = [this](int32 X, int32 Y) { const ESikt V = Sikt(X, Y); return V == ESikt::Ukjent ? ENabosikt::Ukjent : V == ESikt::Husket ? ENabosikt::Husket : ENabosikt::Synlig; };
		S.Fri = [this](int32 X, int32 Y) { return Bygd.Tomtegrunn(X, Y); };
		S.Vann = [this](int32 X, int32 Y) { return Bygd.Vann(X, Y); }; S.Stengt = [this](int32 X, int32 Y) { return Bygd.Grunnen(X, Y) == ferdsel::Grunn::Stengt; }; S.Underveis = [this](const nabo::Flokk& F, double Dogn, double Bak) { return Bygd.Utenom(F, Nabovi, Dogn, Bak); };
		S.Pakt = [this](int32 By) { return Bygd.Pakten(By); }; S.Hjelp = [this](int32 By) { return Bygd.Hjelpen(By); }; S.Venner = [this](int32 By) { return Bygd.Byvenner(By); }; S.Handel = [this](int32 By, const byhandel::Vilkaar& V, bool bStemmer) { return Bygd.Handelssiden(By, V, bStemmer); }; S.Reisende = [this] { return Bygd.Reisesider(); };
		S.Krig = [this](int32 By, int32 Hva) { return Bygd.Krigssiden(By, Hva); }; S.Skatt = [this](int32 By) { return Bygd.Skattesiden(By); };
		S.Navn = [this](const nabo::Innbygger& Q) { return Bygd::Deler ? Byfolket(Q).Navn : FString(TEXT("A stranger")); };
		S.Figur = [this](const nabo::Innbygger& Q, const TCHAR* Endelse) { return Bygd::Deler ? TEXT("f_") + Byfolket(Q).Figur + Endelse : FString(); };
	}
	S.Slagby = -1; if (Slagute()) for (const nabo::Flokk& F : Bygd.utland.flokker) if (F.id == Bygd.uteslag.flokk) S.Slagby = F.til; S.Slaget = Slagute() ? Slaget : nullptr;
	StellFanger();
	// bare ett panel er åpent om gangen
	if (Nabotegning.Apent() && (bMeny || bKart || Valgt || Hytte || Apent != EPanel::Ingen || Dra == EDra::Bygg)) Nabotegning.Lukk();
	Lyd->Folkeliv(Nabotegning.Naer(S, Kamera / R));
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
	else if (V.hva == Svar::Tegn) { Nabotegning.Lukk(); if (V.folk == 1) Bygd.TenkPaaKrig(V.by); if (Apent != EPanel::Aand) Aapneaand(); Finnsaker(); const int32 I = Aand.Saker.IndexOfByPredicate([&V](const avgjorelse::Spm& Q) { return V.folk ? Q.slag == (V.folk == 2 ? avgjorelse::Slag::Skatt : avgjorelse::Slag::Angrep) && Q.gjelder.by == V.by : Q.slag == avgjorelse::Slag::Bistand; }); if (I >= 0 && !Aand.bSendt) { Aand.Sak = I; Aand.Regnet = -1.0; StellAand(0.0); } }
	else if (V.hva == Svar::Reisende || V.hva == Svar::Enig || V.hva == Svar::Krig || V.hva == Svar::Skatt || V.hva == Svar::Siopp || V.hva == Svar::Avslutt || V.hva == Svar::Sendt || V.hva == Svar::Byttet || V.hva == Svar::Betalt) { Bygd.Gjennomfor(V); if (Valgt && !Bygd.Finn(Valgt)) Valgt = 0; Lyd->Spill(ELyd::Kort); SettNabosyn(); return; }
	Lyd->Spill(V.hva == Svar::Lukket ? ELyd::Slipp : ELyd::Klikk);
}

// Et klikk i verden på en by eller på leiren til dem som er på besøk
bool ASkog::ByUnder(FIntPoint Q, byskjerm::Ark& Side, int32& By) const
{
	By = -1; if (Bygd.utland.byer.empty() || Ukjent(Q.X, Q.Y)) return false;
	if (Bygd.utland.tilbud.by >= 0 && FMath::Abs(Q.X - Nabosyn.Leirplass.X) <= 3 && FMath::Abs(Q.Y - Nabosyn.Leirplass.Y) <= 2) { Side = byskjerm::Ark::Besok; return true; }
	for (const int I : byskjerm::Kjente(Bygd.utland, Nabovi)) { const nabo::By& B = Bygd.utland.byer[static_cast<size_t>(I)]; if (FMath::Abs(B.x + Bygd.HjorneX() - Q.X) <= 14 && FMath::Abs(B.y + Bygd.HjorneY() - Q.Y) <= 10) { Side = byskjerm::Ark::Byer; By = I; return true; } }
	return false;
}
bool ASkog::KlikkBy(FIntPoint Q) { byskjerm::Ark Side = byskjerm::Ark::Lukket; int32 By = -1; if (!ByUnder(Q, Side, By)) return false; ApneByer(Side, By); return true; }

// Nyhetene fra byene blir beskjeder. Kommer noen med varer, åpnes tilbudet når spilleren ikke holder på med noe annet
static constexpr int32 BYNYTT = 900; // nyhetene fra byene får egne numre, så de ikke blandes med Hendelse
static const TCHAR* const HORTFOR = TEXT("Travellers speak of ");
void ASkog::LesBynytt()
{
	if (Bygd.bynytt.empty()) return;
	SettNabosyn(); bool bBesok = false; // leirplassen må være kjent
	for (const byskjerm::Linje& L : Bygd.bynytt) if (byskjerm::Gjelder(Bygd.utland, L))
	{
		const bool bIlle = byskjerm::Haster(L); FMelding M{UTF8_TO_TCHAR(L.ord.c_str()), nullptr, Farge(byskjerm::Tone(L)), 0.0, bIlle}; M.Slag = BYNYTT + L.slag; M.Gjelder = [this, L] { return byskjerm::Gjelder(Bygd.utland, L); }; /* de har gått, eller spilleren har svart */
		if (L.slag == nabo::Nyhet::Hort && L.by >= 0) { M.Navn.Add(UTF8_TO_TCHAR(Bygd.utland.byer[static_cast<size_t>(L.by)].navn.c_str())); M.Folk.Add(0); M.Foran = HORTFOR; } // flere rykter blir til én beskjed
		if (L.slag == nabo::Nyhet::Handler) { M.Sted = (FVector2D(Nabosyn.Leirplass) + 0.5) * R; M.bPerson = false; } Meld(M); if (bIlle) Lyd->Spill(ELyd::Feil, 0.5f); bBesok |= L.slag == nabo::Nyhet::Handler;
	}
	Bygd.bynytt.clear();
	if (bBesok && !bTest && Start <= 0.0 && Fart == 1 && !bMeny && !bKart && !Valgt && !Hytte && Apent == EPanel::Ingen && Dra == EDra::Ingen && !Nabotegning.Apent()) ApneByer(byskjerm::Ark::Besok);
}

// ------------------------------------------------ når bygda blir angrepet
// Når de kommer, går spillet på vanlig fart og bildet hjem. Etterpå bestemmer spilleren begge deler selv
static const TCHAR* const BRENNER = TEXT("on fire"); // slutten på beskjeden, som også finner den forrige
void ASkog::StellKrig(double Dt)
{
	Slaget = Bygd.strid.flokk ? &Bygd.strid.slag : Bygd.uteslag.flokk ? &Bygd.uteslag.slag : nullptr; if (!Slaget) { Krigvarsel = 0; return; }
	if (Slagute()) // våre slåss i en annen by. Spillet går videre hjemme, og spilleren ser dit når hen vil
	{
		Slaghjorne = FIntPoint(Bygd.UteslagX(), Bygd.UteslagY()); if (Krigvarsel != Bygd.uteslag.flokk) { Krigvarsel = Bygd.uteslag.flokk; Fart = FMath::Min(Fart, 1); } Lyd->Angrep(*Slaget, Slaghjorne, Kamera / R, static_cast<float>(Dt)); return;
	}
	Slaghjorne = FIntPoint(Bygd.StridX(), Bygd.StridY());
	if (Krigvarsel != Bygd.strid.flokk) { Krigvarsel = Bygd.strid.flokk; Fart = FMath::Min(Fart, 1); Valgt = Folges = 0; bKart = false; Nabotegning.Lukk(); if (Apent == EPanel::Tall || Apent == EPanel::Byen) Apent = EPanel::Ingen; Kameramal = Hjem(); }
	Lyd->Angrep(*Slaget, Slaghjorne, Kamera / R, static_cast<float>(Dt));
	for (const herjing::Hendelse& H : Slaget->hendelser)
		if (H.slag == herjing::Hendelse::Tent) { int32 Brenner = 0; for (const herjing::Hus& Q : Slaget->hus) Brenner += Q.brenner; for (TArray<FMelding>* A : {&Meldinger, &Siste}) A->RemoveAll([](const FMelding& M) { return M.Tekst.EndsWith(BRENNER); }); FMelding M{Brenner > 1 ? FString::Printf(TEXT("%d houses are "), Brenner) + BRENNER : FString(TEXT("A house is ")) + BRENNER, nullptr, Farge(0xff8a7c), 0.0, true}; M.Sted = (FVector2D(Slaghjorne.X + H.x, Slaghjorne.Y + H.y) + 0.5) * R; M.bPerson = false; M.Gjelder = [this] { if (Slaget) for (const herjing::Hus& Q : Slaget->hus) if (Q.brenner) return true; return false; }; Meld(M); } // én beskjed, ikke én for hvert hus
		else if (H.slag == herjing::Hendelse::Brent) Meld({TEXT("A house burned down"), nullptr, Farge(0xff8a7c), 0.0, true});
		else if (H.slag == herjing::Hendelse::Snur) Meld({TEXT("The raiders are leaving"), nullptr, Farge(Gull)});
}

ASkog::FBoks ASkog::Krigsboks() const { const double L = 5 * 112.0 + 16.0; return {FVector2D(FMath::Max(MARG, (Flatebredde() - L) * 0.5), 540.0 - MARG - KH - 8.0 - 50.0), FVector2D(L, 50.0)}; }
ASkog::FBoks ASkog::Ordreknapp(int32 I) const { const FBoks K = Krigsboks(); return {K.Sted + FVector2D(8.0 + I * 112.0, 24.0), FVector2D(108.0, 20.0)}; }

// Står alle fiendene utenfor bildet, sier et merke ved kanten hvor de er. Et klikk flytter kameraet dit
bool ASkog::Fiendene(FBoks& Merke, FVector2D& Sted, int32& Antall) const
{
	Antall = 0; Sted = FVector2D::ZeroVector; if (!Slaget || Slagute() || bKart || Start > 0.0) return false;
	const FBoks K = Krigsboks(); const double B = Flatebredde();
	for (const herjing::Kar& Q : Slaget->folk) if (Q.angriper && Q.stand == herjing::Stand::Oppe)
	{
		const FVector2D V = (FVector2D(Slaghjorne.X + Q.x, Slaghjorne.Y + Q.y) + 0.5) * R, F = ((V - Kamera) * Zoom + Vindu * 0.5) / Flateskala();
		if (F.X > 0.0 && F.X < B && F.Y > 0.0 && F.Y < 540.0) return false; if (!Antall++ || (V - Kamera).SizeSquared() < (Sted - Kamera).SizeSquared()) Sted = V; // den nærmeste, for de kan ha delt seg
	}
	if (!Antall) return false;
	const FVector2D F = ((Sted - Kamera) * Zoom + Vindu * 0.5) / Flateskala(); Merke.Str = FVector2D(132.0, 24.0);
	Merke.Sted = FVector2D(FMath::Clamp(F.X - 66.0, MARG, B - MARG - 132.0), FMath::Clamp(F.Y - 12.0, 140.0, K.Sted.Y - 34.0)); return true; // under beskjedene og over panelet
}

// Slaget i en annen by: hvordan det står til, og en knapp dit og hjem igjen. Der ute bestemmer de selv
FVector2D ASkog::Slagmidt() const { return (FVector2D(Slaghjorne.X + Slaget->B * 0.5, Slaghjorne.Y + Slaget->H * 0.5)) * R; }
bool ASkog::Serslaget() const { const FVector2D D = Kamera - Slagmidt(); return FMath::Abs(D.X) < Slaget->B * 0.5 * R && FMath::Abs(D.Y) < Slaget->H * 0.5 * R; }
void ASkog::TegnKrigute(int32 Dem, int32 Vaare)
{
	FString By; for (const nabo::Flokk& F : Bygd.utland.flokker) if (F.id == Bygd.uteslag.flokk && F.til >= 0) By = UTF8_TO_TCHAR(Bygd.utland.byer[static_cast<size_t>(F.til)].navn.c_str());
	int32 Brenner = 0; for (const herjing::Hus& H : Slaget->hus) Brenner += H.brenner; const FBoks K = Krigsboks(), B = Ordreknapp(4); const bool bPekt = KnappUnder(Mus) == 14;
	P->Panel(K.Sted, K.Str, Farge(Morkt, 0.93f), 2.0); P->Flate(K.Sted, FVector2D(K.Str.X, 2.0), Farge(Rodt)); P->Tekst((Slaget->snur ? TEXT("Our people are leaving ") : TEXT("Our people are fighting in ")) + By, K.Sted + FVector2D(8.0, 7.0), Farge(0xff8a7c));
	P->Tekst(FString::Printf(TEXT("%d of us, %d of them can fight"), Vaare, Dem), K.Sted + FVector2D(K.Str.X - 8.0, 7.0), Farge(Krem), 1.0, 1.0);
	P->Tekst((Brenner ? FString::Printf(TEXT("%d %s on fire. "), Brenner, Brenner == 1 ? TEXT("house is") : TEXT("houses are")) : FString()) + TEXT("They decide themselves when to turn back"), K.Sted + FVector2D(8.0, 28.0), Farge(0xb8c4e4));
	P->Panel(B.Sted, B.Str, Farge(bPekt ? 0x3a4f86 : 0x2a3a63), 0.0); P->Tekst(Serslaget() ? TEXT("Back home") : TEXT("Go and see"), B.Sted + FVector2D(B.Str.X * 0.5, 4.0), Farge(Krem), 1.0, 0.5);
}

// Hvem som står igjen, og det spilleren ber folk om. De gjør det hvis de tør
void ASkog::TegnKrig()
{
	if (!Slaget || bKart || Start > 0.0) return;
	static const TCHAR* const NAVN[] = {TEXT("Let them decide"), TEXT("Everyone fight"), TEXT("Save the houses"), TEXT("Hide"), TEXT("Give up the food")};
	static const TCHAR* const RAAD[] = {TEXT("The brave fight, others put out fires or hide"), TEXT("Protects the storage, but more people may die"), TEXT("Fewer houses burn, but they take more"), TEXT("Saves lives. Houses and storage are left alone with them"), TEXT("They take what they can carry and leave")};
	FVector2D Sted; int32 Antall = 0; FString By; for (const nabo::Flokk& F : Bygd.utland.flokker) if (F.id == Bygd.strid.flokk && F.fra >= 0) By = UTF8_TO_TCHAR(Bygd.utland.byer[static_cast<size_t>(F.fra)].navn.c_str());
	int32 Vaare = 0, Dem = 0; for (const herjing::Kar& K : Slaget->folk) if (K.stand == herjing::Stand::Oppe && K.rolle <= herjing::Rolle::Voksen) ++(K.angriper ? Dem : Vaare);
	if (FBoks M; Fiendene(M, Sted, Antall))
	{
		static const TCHAR* const VEI[] = {TEXT("east"), TEXT("south-east"), TEXT("south"), TEXT("south-west"), TEXT("west"), TEXT("north-west"), TEXT("north"), TEXT("north-east")};
		const FVector2D D = Sted - Kamera; const int32 V = (FMath::RoundToInt32(FMath::Atan2(D.Y, D.X) / (UE_DOUBLE_PI * 0.25)) + 8) % 8;
		P->Panel(M.Sted, M.Str, KnappUnder(Mus) == 15 ? Farge(0x8e3340) : Farge(0x6a2233, 0.95f), 2.0); P->Tekst(FString::Printf(TEXT("%d raiders, %s"), Antall, VEI[V]), M.Sted + FVector2D(M.Str.X * 0.5, 7.0), Farge(Krem), 1.0, 0.5);
	}
	if (Slagute()) { TegnKrigute(Vaare, Dem); return; }
	const FBoks K = Krigsboks(); P->Panel(K.Sted, K.Str, Farge(Morkt, 0.93f), 2.0); P->Flate(K.Sted, FVector2D(K.Str.X, 2.0), Farge(Rodt));
	// rådet står i samme linje når man peker på en ordre, så linjen er lav og slaget synes
	const int32 O = KnappUnder(Mus), Naa = static_cast<int32>(Slaget->ordre); if (O >= 10 && O < 15) P->Tekst(RAAD[O - 10], K.Sted + FVector2D(8.0, 7.0), Farge(Krem)); else P->Tekst(Slaget->snur ? FString::Printf(TEXT("The raiders from %s are leaving"), *By) : FString::Printf(TEXT("Raiders from %s are attacking"), *By), K.Sted + FVector2D(8.0, 7.0), Farge(0xff8a7c));
	P->Tekst(FString::Printf(TEXT("%d of them, %d of us can fight"), Dem, Vaare), K.Sted + FVector2D(K.Str.X - 8.0, 7.0), Farge(Krem), 1.0, 1.0);
	for (int32 I = 0; I < 5; ++I) { const FBoks B = Ordreknapp(I); const bool bPaa = I == Naa; P->Panel(B.Sted, B.Str, bPaa ? Farge(Gull) : O == 10 + I ? Farge(0x3a4f86) : Farge(0x2a3a63), 0.0); P->Tekst(NAVN[I], B.Sted + FVector2D(B.Str.X * 0.5, 4.0), bPaa ? Farge(Morkt) : Farge(Krem), 1.0, 0.5); }
}

// Knappen ved siden av statistikken: to hus, og et rødt tall når noen venter på svar
void ASkog::TegnByknapp()
{
	if (Bygd.utland.byer.empty()) return;
	const FBoks K = Byikon(); const bool bPaa = Nabotegning.Apent(), bO = KnappUnder(Mus) == 6; const FLinearColor C = bPaa ? Farge(Morkt) : bO ? FLinearColor::White : Farge(Krem);
	P->Panel(K.Sted, K.Str, bPaa ? Farge(Gull) : bO ? Farge(0x3a4f86) : Farge(Morkt, 0.88f), 2.0);
	for (int32 H = 0; H < 2; ++H) { const double X = K.Sted.X + 4.0 + H * 9.0, Y = K.Sted.Y + (H ? 9.0 : 6.0); for (int32 I = 0; I < 4; ++I) P->Flate(FVector2D(X + 3.0 - I, Y + I), FVector2D(2.0 + 2 * I, 1.0), C); P->Flate(FVector2D(X + 1.0, Y + 4.0), FVector2D(2.0, K.Sted.Y + 18.0 - Y - 4.0), C); P->Flate(FVector2D(X + 5.0, Y + 4.0), FVector2D(2.0, K.Sted.Y + 18.0 - Y - 4.0), C); P->Flate(FVector2D(X + 3.0, Y + 4.0), FVector2D(2.0, 2.0), C); }
	if (const int32 N = Nabotegning.Uro(Nabosyn)) { P->Flate(K.Sted + FVector2D(K.Str.X - 7.0, -4.0), FVector2D(11, 11), Farge(Rodt)); P->Tekst(FString::FromInt(N), K.Sted + FVector2D(K.Str.X - 1.0, -3.0), FLinearColor::White, 1.0, 0.5); }
	if (bO && !bPaa) { const double Y = MARG + TOPP + 6.0, X = Knapphint(TEXT("Other towns"), K.Sted.X + K.Str.X * 0.5); P->Panel(FVector2D(X, Y + 3.0), FVector2D(14, 14), Farge(Krem), 0.0); P->Tekst(TEXT("T"), FVector2D(X + 7.0, Y + 5.0), Farge(Morkt), 1.0, 0.5, false); } // som i TegnKnapper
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
	Gjor([this] { Zoommal = 1.0; }); Vent(1.5); Ta(TEXT("84_by_oversikt")); Gjor([=, this] { Mus = IVerden(Midt() + FIntPoint(0, -6)) * Flateskala(); }); Vent(0.2); Gjor([=, this] { Sjekk(TEXT("livet i byen høres når den er i bildet, og ikke langt unna"), Nabotegning.Naer(Nabosyn, Kamera / R) > 0.2f && Nabotegning.Naer(Nabosyn, Kamera / R + FVector2D(90, 0)) == 0.0f); Sjekk(TEXT("musepekeren er hånd over byen"), Musepeker->Naa() == EPeker::Haand); Klikk(IVerden(Midt() + FIntPoint(0, -6))); Sjekk(TEXT("et klikk på byen åpner siden dens"), Nabotegning.Apent()); { FVector2D H1, S1; Nabotegning.Flate(Nabosyn); Sjekk(TEXT("siden har et bilde av byen"), Nabotegning.Bildet(H1, S1) == *Naermest && S1.Y >= 64.0); } Mus = FVector2D(2, 200) * Flateskala(); }); Vent(0.6); Ta(TEXT("85_by_side"));
	Gjor([=, this] { Tast(EKeys::M); }); Vent(0.6); Ta(TEXT("86_kart")); Gjor([=, this] { Sjekk(TEXT("kartet lukket panelet"), bKart && !Nabotegning.Apent()); const std::string Eget = Lagring->Naa.by; const kallenavn::Ry Ry1 = Bygd.rykte.kjent; Lagring->Naa.by = "Oakrest"; Bygd.rykte.kjent = kallenavn::Ry::Ingen; const bool bBare = Bynavnet() == TEXT("Oakrest"); Bygd.rykte.kjent = kallenavn::Ry::Tryggest; Sjekk(TEXT("byen får kallenavnet sitt"), bBare && Bynavnet() == TEXT("Oakrest the Safe")); Lagring->Naa.by.clear(); Sjekk(TEXT("uten navn, uten kallenavn"), Bynavnet().IsEmpty()); Lagring->Naa.by = Eget; Bygd.rykte.kjent = Ry1; Tast(EKeys::M); Bygd.tikk += 4700 - Bygd.tikk % DOGN; Zoommal = UTSIKT; }); Vent(1.5); Ta(TEXT("87_by_natt"));
	Gjor([=, this] { Sjekk(TEXT("bygda kan lagres og lastes med byene"), [this] { const std::string L = Bygd.Lagre(); gard::Bygd N; return N.Last(L) && N.Lagre() == L; }()); });
	Gjor([=, this] { Bygd.tikk = (3 * AARSDAGER + 12) * DOGN + 1200; Dagvist = Bygd.Dag(); Sno = 1.0; Tall.Start(Bygd, Bygd.teller); }); Vent(1.5); Ta(TEXT("88_by_vinter"));
	Gjor([this] { const FIntPoint B = Rute(Hjem()); Folk& F = Bygd.folk[0]; F.plan = {}; F.bane.clear(); F.steg = 0; F.x = F.tx = B.X + 1; F.y = F.ty = B.Y + 1; Bygd.Tikk(); SettNabosyn(); Zoommal = 1.0; }); Vent(1.5); Ta(TEXT("89_by_husket")); Gjor([this] { Sjekk(TEXT("en by ingen ser lenger, er stille"), Nabotegning.Naer(Nabosyn, Kamera / R) == 0.0f); }); // ingen er der lenger, så skiltet sier hvor gammelt bildet er
}

// Kjøres med -Selvtest -Krig: åtte fra den nærmeste byen angriper, og spilleren ber folk redde husene
void ASkog::LagKrigstest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Frem = [this](int32 Hoyst, TFunction<bool()> Ferdig) { for (int32 I = 0; I < Hoyst && !Ferdig(); ++I) { Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); } return Ferdig(); };
	const TSharedRef<bool> Meldt = MakeShared<bool>(false); const auto Beskjed = [this] { return Meldinger.ContainsByPredicate([](const FMelding& M) { return M.Slag == BYNYTT + nabo::Nyhet::Angriper; }); };
	const auto Ber = [this](int32 I) { const FBoks K = Ordreknapp(I); Mus = (K.Sted + K.Str * 0.5) * Flateskala(); Trykk(); Slipp(); };
	const auto Regnskap = [this] { bool bRett = true; for (int32 V = 0; V < VARER; ++V) bRett &= Juks::Avvik(Bygd, static_cast<Vare>(V)) == 0; return bRett; };

	Gjor([=, this]
	{
		Start = 0.0; Fart = 0; for (int32 I = 0; I < 8; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, false, 0, 0); const FIntPoint B = Rute(Hjem()); int32 Hus = 0; for (int32 Y = -8; Y < 10 && Hus < 5; Y += 5) for (int32 X = -9; X < 10 && Hus < 5; X += 6) if (Juks::Sett(Bygd, Slag::Hus, B.X + X, B.Y + Y) >= 0) ++Hus; for (const Vare V : {VED, KAAL, FISK, STEIN}) Juks::Gi(Bygd, V, 60);
		Sjekk(TEXT("noen vil angripe"), Juks::Angrep(Bygd, 8, false) >= 0); Sjekk(TEXT("de kommer om morgenen, og ingen så dem"), Frem(2 * DOGN, [this] { return Bygd.strid.flokk > 0; }) && !Bygd.strid.slag.varslet); Fart = 4;
	});
	Vent(0.3); Gjor([this] { Sjekk(TEXT("spillet går på vanlig fart når de kommer"), Fart == 1 && Slaget); FBoks M; FVector2D Q; int32 N = 0; Sjekk(TEXT("et merke viser hvor de kommer fra"), Fiendene(M, Q, N) && N == 8); }); Vent(1.2); Ta(TEXT("90_de_kommer"));
	Gjor([=, this] { Ber(1); Sjekk(TEXT("et klikk ber alle slåss"), Bygd.strid.slag.ordre == herjing::Ordre::Kjemp); Ber(2); Sjekk(TEXT("og et annet ber dem redde husene"), Bygd.strid.slag.ordre == herjing::Ordre::Slukk); Mus = FVector2D(4, 4) * Flateskala(); });
	// først nær de som slåss, så hele bygda når det brenner
	Gjor([=, this]
	{
		const auto Slaass = [this](FVector2D& Midt) { int32 N = 0; Midt = FVector2D::ZeroVector; for (const herjing::Kar& K : Bygd.strid.slag.folk) if (K.gjor == herjing::Gjor::Slaass && K.stand == herjing::Stand::Oppe && K.inne < 0) { Midt += FVector2D(Bygd.StridX() + K.x, Bygd.StridY() + K.y); ++N; } if (N) Midt = Midt / N; return N; };
		FVector2D Midt; Frem(3000, [&] { return Slaass(Midt) >= 5 || Bygd.strid.flokk == 0; }); *Meldt = Beskjed(); Sjekk(TEXT("slaget er i gang, og varene stemmer"), Bygd.strid.flokk && Regnskap()); Slaass(Midt); Zoommal = 2.6; Kameramal = (Midt + 0.5) * R;
	});
	Vent(0.9); Ta(TEXT("91_slaget_naer"));
	Gjor([this] { Sjekk(TEXT("et slag kan lagres"), [this] { const std::string L = Bygd.Lagre(); gard::Bygd N; return N.Last(L) && N.Lagre() == L; }()); Zoommal = UTSIKT; Kameramal = Hjem(); });
	Gjor([=, this] { Frem(3000, [this] { for (const herjing::Hus& H : Bygd.strid.slag.hus) if (H.brann > 260) return true; return Bygd.strid.flokk == 0; }); }); Vent(1.5); Ta(TEXT("92_det_brenner"));
	Gjor([=, this] { Zoommal = UTSIKT; Kameramal = Hjem(); Sjekk(TEXT("det tar slutt samme dag"), Frem(DOGN, [this] { return Bygd.strid.flokk == 0; })); Sjekk(TEXT("varene stemmer etterpå"), Regnskap()); }); Vent(1.5); Gjor([=, this] { Sjekk(TEXT("beskjeden om at de er her, er borte"), *Meldt && !Beskjed()); }); Ta(TEXT("93_etterpaa"));
	Gjor([this] { ApneByer(byskjerm::Ark::Byer); Sjekk(TEXT("slaget står i dagboken"), !Bygd.dagbok.linjer.empty()); Sjekk(TEXT("byen som angrep, er kjent"), std::any_of(Bygd.utland.vet.begin(), Bygd.utland.vet.end(), [](const nabo::Vet& Q) { return Q.dag >= 0; })); }); Vent(0.6); Ta(TEXT("94_byene_etterpaa"));
}
