// Forsiden og menyen: ny bygd, fortsett, lagre, hent og innstillinger. Når den er åpen, tar den alle taster og klikk, og tiden står (ASkog::bMeny).
// En ny side er ett valg i ESide, knappene i Legg() og det som ellers skal stå der i Tegn(). Knappene står bare ett sted, så tegning og klikk alltid stemmer.
#pragma once

#include "Lagring.h"
#include "Spill.h"

struct FInputKeyEventArgs;

struct FMeny
{
	enum class ESide : uint8 { Ingen, Hjem, Ny, Hent, Lagre, Valg, Pause };
	enum EKnapp : int32 { FORTSETT, NY, HENT, LAGRE, VALG, HJEM, AVSLUTT, TILBAKE, START, ANNETNAVN, NYLAGRING, LYD, SKJERM, STYRKE = 20 /* til 29 */, RAD = 1000, SLETT = 2000, JA = 3000, NEI = 4000 };

	explicit FMeny(ASkog& InSkog);
	bool Framside() const { return bFramside; }
	void TilForsiden();                     // viser den nyeste bygda bak, uten at den er i gang
	void Apne(ESide Ny); void Lukk();
	bool Tast(const FInputKeyEventArgs& A); // sann når menyen tok imot
	void Tegnet(TCHAR C);
	void Steg(double Dt); void Tegn();
	bool bFoto = false;                     // det tas et bilde til en lagring, så bare verdenen skal tegnes
	void LagTest();                         // -Selvtest -Forside

private:
	using FBoks = ASkog::FBoks;
	struct FKnapp { int32 Id; FBoks B; FString Tekst, Under; bool bGull = false, bRod = false, bAv = false; };
	enum class ESpor : uint8 { Ingen, Slett, Over, Tilbake };
	void Legg();                            // knappene på siden som er åpen
	int32 Under(FVector2D Skjerm) const;
	void Trykk(int32 Id);
	void Les();                             // listen og bildene på nytt
	const FLagret* Nyeste() const;          // den «Continue» åpner
	void Hent(const FLagret& L); void Lagre(const std::string& Fil);
	void Forlat(TFunction<void()> Saa);     // lagrer bygda og tar et bilde av den først. Går det ikke, må spilleren klikke en gang til
	void Ta(const std::string& Fil); void TaBilde();
	void Si(const FString& T, bool bFeil = false);
	FBoks Ramme() const; int32 Synlige() const; FBoks Rad(int32 I) const;
	bool Skrivefelt(FBoks& B) const;

	ASkog& S; ESide Side = ESide::Ingen; bool bFramside = false, bFramme = false /* pausemenyen eller forsiden under */;
	TArray<FKnapp> Knapper; int32 Nede = -1, Rull = 0;
	TArray<FLagret> Lagrede, Liste; ESpor Spor = ESpor::Ingen; int32 Sporrad = -1; double Sportid = 0.0, Tid = 0.0, Sagttid = 1e9;
	FString Navn, Sagt; bool bSagtFeil = false, bHelNavn = false /* neste bokstav erstatter hele navnet */, bLikevel = false; std::string Foto; TFunction<void()> Etter;
};
