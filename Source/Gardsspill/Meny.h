// Forsiden og menyen: ny bygd, fortsett, lagre, hent og innstillinger. Når den er åpen, tar den alle taster og klikk, og tiden står (ASkog::bMeny).
// En ny side er ett valg i ESide, knappene i Legg() og det som ellers skal stå der i Tegn(). Knappene står bare ett sted, så tegning og klikk alltid stemmer.
#pragma once

#include "Lagring.h"
#include "Spill.h"
#include "Kjerne/Nyheter.h"

struct FInputKeyEventArgs;

struct FMeny
{
	enum class ESide : uint8 { Ingen, Hjem, Ny, Hent, Lagre, Valg, Pause, Nytt, Taster, Styre /* hvem som bestemmer */ };
	enum EKnapp : int32 { FORTSETT, NY, HENT, LAGRE, VALG, HJEM, AVSLUTT, TILBAKE, START, ANNETNAVN, NYLAGRING, LYD, SKJERM, NYTT, STORRELSE, AUTO, PEKER, TASTER, STYRKE = 20 /* til 59, ti for hver rad */, DEMP = 60 /* til 62 */, VINTER = 70 /* til 72 */, STYRE = 80, FILMBILDE = 90, NIVAA = 81 /* til 86 */, OMRAADE = 100 /* to for hvert område: spilleren og folkene */, RAD = 1000, SLETT = 2000, JA = 3000, NEI = 4000, UTENFOR = -2 };

	explicit FMeny(ASkog& InSkog);
	bool Framside() const { return bFramside; }
	bool Pekes() const { return Under(S.Mus) >= 0; } // musa er over noe som kan trykkes på
	void TilForsiden();                     // viser den nyeste bygda bak, uten at den er i gang
	void Apne(ESide Ny); void Lukk();
	bool Tast(const FInputKeyEventArgs& A); // sann når menyen tok imot
	void Tegnet(TCHAR C);
	void Steg(double Dt); void Tegn();
	bool bSkjermprov = false;               // selvtesten bytter bare skjermmodus når den prøver akkurat det
	bool bFoto = false;                     // det tas et bilde til en lagring, så bare verdenen skal tegnes
	void LagTest();                         // -Selvtest -Forside

private:
	using FBoks = ASkog::FBoks;
	struct FKnapp { int32 Id; FBoks B; FString Tekst, Under; bool bGull = false, bRod = false, bAv = false; };
	enum class ESpor : uint8 { Ingen, Slett, Over, Tilbake };
	void Legg();                            // knappene på siden som er åpen
	int32 Under(FVector2D Skjerm) const;
	void Trykk(int32 Id); void Tilbake();   // ett steg tilbake: Escape, høyreklikk og et klikk utenfor
	void Les();                             // listen og bildene på nytt
	const FLagret* Nyeste() const; static bool Kopi(const FLagret& L) { return L.Fil.compare(0, 5, "back-") == 0; } bool HarKopi(const FLagret& L) const; // finnes det en eldre kopi av samme bygd som kan åpnes?          // den «Continue» åpner
	void Hent(const FLagret& L); void Lagre(const std::string& Fil);
	void Forlat(TFunction<void()> Saa);     // lagrer bygda og tar et bilde av den først. Går det ikke, må spilleren klikke en gang til
	void Ta(const std::string& Fil); void TaBilde();
	void Si(const FString& T, bool bFeil = false);
	FBoks Ramme() const; int32 Synlige() const; FBoks Rad(int32 I) const;
	bool Skrivefelt(FBoks& B) const;
	double Tastrad(int32 I, bool bTegn) const; // tegner én linje på siden med taster, og sier hvor bred den er
	bool Skjult(int32 J) const;             // raden for stemmene vises ikke så lenge ULyd::bSnakk er av
	double Valgrad(int32 J) const;          // hvor langt ned i innstillingene rad J står
	ULyd::FDel& Lyddel(int32 I) const;      // 0 musikk, 1 stemmer, 2 lyder
	void Skjerm(bool bVindu, FIntPoint Str); static bool Vindu(); static FIntPoint Storre(FIntPoint Naa, FIntPoint Hele); // bytter mellom vindu og full skjerm
	int32 Lengde() const { return Side == ESide::Nytt ? Nyhetslinjer.Num() : Liste.Num(); } // hvor mye som kan rulles
	void LesNyheter(); void SettNyeste(); bool Usett() const { return !Utgaver.empty() && gard::nyheter::Nyere(Utgaver[0].nummer, Sett); } // det er kommet noe nytt siden spilleren så på listen

	ASkog& S; ESide Side = ESide::Ingen; bool bFramside = false, bFramme = false /* pausemenyen eller forsiden under */;
	TArray<FKnapp> Knapper; int32 Nede = -1, Rull = 0;
	TArray<FLagret> Lagrede, Liste; ESpor Spor = ESpor::Ingen; int32 Sporrad = -1; double Sportid = 0.0, Tid = 0.0, Sagttid = 1e9;
	gard::Vanskelighet Vinter = gard::Vanskelighet::Vanlig; // valgt for den nye bygda
	gard::selvstyre::Valg Styrevalg = gard::selvstyre::Vanlig(); // hvem som bestemmer i den nye bygda. Er en bygd i gang, er det bygdas eget valg
	bool bEget = false;                     // «Custom» er valgt, også når blandingen er lik et av de andre nivåene
	gard::selvstyre::Valg& Styret() { return bFramside ? Styrevalg : S.Bygd.selvstyre; }
	FString Navn, Sagt; bool bSagtFeil = false, bHelNavn = false /* neste bokstav erstatter hele navnet */, bLikevel = false; std::string Foto; TFunction<void()> Etter;
	struct FNyhetslinje { FString Tekst, Dato; bool bRettet = false, bForste = false, bNy = false; }; // Dato står bare i overskriftene
	std::vector<gard::nyheter::Utgave> Utgaver; std::string Sett; TArray<FNyhetslinje> Nyhetslinjer;
};
