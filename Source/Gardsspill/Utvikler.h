// Utviklerverktøyet: et panel som åpnes med F1 og endrer bygda, så spillet er lettere å prøve.
// Den første endringen lager en prøvebygd. Den vanlige bygda er da lagret slik den var, og røres ikke før man går tilbake til den.
// Ny knapp: én linje i LagValg() i Utvikler.cpp. Startvalg: -Dev åpner panelet, F2 lager en feilrapport. -Perf viser tallene for bildetid, og -DevRun="Ready-made: Big town;Play fast: 1 day" trykker på knappene i tur og orden.
#pragma once

#include "Spill.h"
#include "Kjerne/Provespiller.h"
#include "Testdata.h"

struct FInputKeyEventArgs;

struct FUtvikler
{
	explicit FUtvikler(ASkog& InSkog);
	bool Tast(const FInputKeyEventArgs& A); // sann når verktøyet tok imot tasten eller klikket
	bool Tegnet(TCHAR C);                   // en bokstav til navnefeltet. Sann når feltet tok den
	void Steg(double Dt);                   // hvert bilde, etter at bygda har gått
	void Tegn();
	bool Prove() const { return bProve; }   // bygda er en prøvebygd, som lagres for seg selv
	void Forlat();                          // spilleren går til en annen bygd eller forsiden. Prøvebygda legges igjen i test_skogen.txt
	FMaaler Maaler;                         // hvor tiden går, fylles av FTidtaker der det måles
	bool Pekes() const { return KnappUnder(S.Mus) != MIN_int32; } // musa er over noe som kan trykkes på
	bool Over(FVector2D Skjerm) const;      // over panelet, så klikket ikke gjelder verden
	FString Filnavn(const TCHAR* Navn) const { return bProve && FCString::Strncmp(Navn, TEXT("skogen"), 6) == 0 ? FString(TEXT("test_")) + Navn : FString(Navn); }
	int32 Folges() const { return bProve ? Fulgt : 0; } // flokken «Find the travellers» viste sist, se FNabosyn
	void Bygde(gard::Slag Hva);             // spilleren plasserte noe
	void Slutt() { Data.Slutt(S.Bygd); }    // når spillet lukkes
	void Kortplass(); void LagTest();                         // -Selvtest -Utvikler

private:
	enum class EFane : uint8 { Folk, Behov, Sinn, Liv, Varer, Tid, Bygg, Verden, Bygd, Prove, Hendelser, Saker, Lagret, Antall };
	enum class EPensel : uint8 { Ingen, Kvinne, Mann, Barn, Hus, Lager, Sanker, Skogvokter, Gruve, Smie, Taarn, Lege, Fakkel, Jorde, Tre, Berg, Rydd };
	struct FValg { EFane Fane; FString Gruppe, Tekst; TFunction<void()> Gjor; TFunction<bool()> Paa; bool bEndrer = true; }; // Paa: knappen lyser. bEndrer: lager en prøvebygd først
	struct FKnapp { int32 Valg; FVector2D Sted, Storrelse; }; // Valg under 0 er en fane eller krysset
	struct FSituasjon { FString Navn, Fil; FDateTime Naar; bool bFeil = false; }; // bFeil: bygda fra en feilrapport
	static constexpr int32 FELT = 100000, NYERE = 100001, ELDRE = 100002, RAPPORT = 100003, APNE = 110000, SLETT = 120000, RADER = 8; // det i fanen Saved som ikke er vanlige knapper
	struct FTittel { FString Tekst; double Y; };

	void LagValg();
	void Legg();                            // regner ut hvor alt i panelet står
	int32 KnappUnder(FVector2D Skjerm) const;
	void Trykk(int32 Valg);
	FIntPoint Flokksted(const gard::nabo::Flokk& F) const; // ruten en flokk på vei tegnes på nå
	bool TilFlokk();                        // viser den nyeste flokken fra en annen by som er på vei, med landet rundt den
	void GaaTil(FIntPoint Rute);            // kameraet flytter seg dit med en gang
	FString Kartlinje(FIntPoint Rute) const; // frøet, ruten, dagen og utgaven på én linje, se Kjerne/Kartlapp.h. Tom når kartet ikke har noe frø
	bool Inne(FIntPoint Q) const { return Q.X >= 0 && Q.Y >= 0 && Q.X < S.Bygd.B && Q.Y < S.Bygd.H; }
	void Kopier(FIntPoint Rute);            // legger linjen på utklippstavlen
	bool ApneLapp(const FString& Tekst);    // nytt kart fra en linje eller bare et frø, i en prøvebygd
	void Meldfeil();                        // samler alt som trengs for å finne en feil, i én mappe
	bool Hel() const;                       // regnskapet går opp, og bygda er lik etter lagring og lasting
	void TegnRekker();                      // rutene folk kan gå til
	void TegnGjor();                        // hva alle holder på med, over hodene
	FString Hvorfor(const gard::Folk& F) const;
	std::string Situasjon() const;          // bygda, statistikken, hvem som er valgt og hvor kameraet er
	bool Apne(const std::string& Tekst);    // går over i en prøvebygd, og setter spillet på pause
	void FinnSituasjoner();
	void LagreSituasjon(FString Navn);
	bool ApneSituasjon(int32 Nr);
	static bool Tillatt(TCHAR C);           // tegn som kan stå i navnet på en fil
	void Angre();
	int32 Mot() const { return Andre != S.Valgt && S.Bygd.Finn(Andre) ? Andre : -1; } // den følelsene gjelder, eller -1 for alle
	void TegnRad(const FKnapp& K, bool bO); // navnefeltet og radene i fanen Saved
	void TegnTall();                        // feltet med bildetid, slås av og på med F3
	bool TilProve();                        // sann når det er trygt å endre bygda
	void Hjem();                            // tilbake til den vanlige bygda
	void Hent(const TCHAR* Fil, const TCHAR* Navn);
	void NyBygd(TFunctionRef<void(gard::Bygd&)> Lag);
	void Si(const FString& Tekst, bool bFeil = false);
	TArray<int32> Hvem() const;             // den som er valgt, ellers alle
	FString HvemTekst() const;
	void Hold();                            // det som er slått på hele tiden
	void Spill(int32 Tikk, const TCHAR* Navn);
	bool Mal(FIntPoint Rute, bool bBareSe); // det penselen gjør på en rute
	FIntPoint Penselrute() const;
	static gard::Slag Penselslag(EPensel E);
	bool Bygning() const { return Pensel >= EPensel::Hus && Pensel < EPensel::Jorde; } // penselen setter en hel bygning om gangen

	friend struct FMeny; // selvtesten av menyen lager en prøvebygd
	ASkog& S; FTestdata Data;
	TArray<FValg> Valg; TArray<FKnapp> Knapper; TArray<FTittel> Titler; TArray<FString> Linjer; TArray<FString> Ko;
	EFane Fane = EFane::Folk; EPensel Pensel = EPensel::Ingen;
	bool bAapen = false, bProve = false, bNede = false, bMaler = false, bSagtFeil = false;
	bool bAldriSulten = false, bAldriKald = false, bFulltLager = false, bFerdigMedEnGang = false, bTilHendelse = false;
	TArray<FSituasjon> Situasjoner; FString Skrevet, Angretekst; std::string Angret; bool bRapport = false, bSkriver = false, bFeilene = false; int32 Side = 0, Slettes = -1; // Angret: bygda før siste endring
	gard::behov::Slag Behovvalg = gard::behov::Slag::Sovn; int32 Andre = 0; gard::innflytelse::Sak Tegnsak = gard::innflytelse::Sak::Krig;
	bool bRekker = false, bGjor = false; gard::Provespiller Spiller; int32 Spillerhver = 0; // tikk mellom hver gang den tenkte spilleren ser til bygda, 0 når den er av
	bool bTall = false; double Talltid = 0.0; TArray<TPair<FString, FString>> Tall;
	int32 Fulgt = 0, Trykket = MIN_int32, Fram = 0, Framalt = 0; uint32 Fro = 1;
	double Hoyde = 0.0, Bunnlinje = 0.0, Sagttid = 1e9, Framtid = 0.0, Kovent = 0.0, Bildetid = 0.016;
	std::string Egen, Egentall; // den vanlige bygda og statistikken dens, mens en prøvebygd er åpen
	FString Sagt, Framnavn, Feilmappe; FIntPoint Sistmalt = FIntPoint(-1, -1), Merket = FIntPoint(-1, -1); // Merket: ruten som sist ble klikket på
	FString Utgave, Klipp; // Klipp: det selvtesten kopierte, så den ikke rører utklippstavlen
};
