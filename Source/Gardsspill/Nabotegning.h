// Andre byer på skjermen: husene og folkene når man kommer fram, flokker på veien, handelsfolk på besøk, og panelet på T.
// Hvor alt står, regnes ut i Kjerne/Byplan.* og Kjerne/Byskjerm.*. Her tegnes det bare, og tast og mus sendes videre.
// Kobles inn med ett kall hvert sted, se Dokumenter/Kontrakt.md. Kjenner ikke Bygd: den som kobler inn, fyller ut FNabosyn hvert bilde.
#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

#include "Kjerne/Byplan.h"
#include "Kjerne/Byskjerm.h"
#include "Kjerne/Herjing.h"

class UPensel;

enum class ENabosikt : uint8 { Ukjent, Husket, Synlig }; // som ASkog::ESikt

/** Det tegningen trenger å vite om spillet akkurat nå. */
struct FNabosyn
{
	UPensel* P = nullptr;
	gard::nabo::Verden* Verden = nullptr;
	const gard::nabo::Bygda* Vi = nullptr;
	const gard::byskjerm::Dagbok* Dagbok = nullptr;
	bool bFolkene = false;                // folkene bestemmer over handelen, se Selvstyre.h
	FIntPoint Hjorne = FIntPoint(0, 0);   // ruten på skjermens kart der rute 0, 0 i Verden er
	FIntPoint Leirplass = FIntPoint(0, 0); // et åpent sted i bygda der besøkende kan stå, i ruter på skjermens kart
	FIntPoint Fangeplass = FIntPoint(0, 0); std::vector<gard::byplan::Figur> Fanger; // de som er fanger i bygda, i ruter på skjermens kart
	std::vector<gard::nabo::Innbygger> Paakro; // de reisende som sitter eller sover på kroa, og ikke står i leiren
	int32 Tikk = 0;                       // av døgnet
	double Tid = 0.0;                     // sekunder, til bevegelsene
	double Bredde = 960.0;                // Flatebredde()
	FVector2D Mus = FVector2D(-1.0, -1.0); // på flaten, TilFlate(Mus)
	int32 Rom[gard::nabo::GODS] = {};     // ledig plass i lagrene
	int32 Utstyr = 0;                     // våpen og klær bygda kan gi med, i prosent ekstra styrke
	bool bVinter = false, bLys = false;   // snø, og lys i vinduene
	TFunction<FLinearColor(double, double)> Lys; // ASkog::Lys
	TFunction<ENabosikt(int32, int32)> Sikt;     // ASkog::Sikt, i ruter på skjermens kart
	TFunction<bool(int32, int32)> Fri;           // tørt land, i ruter på skjermens kart. Ikke trær
	TFunction<bool(int32, int32)> Stengt;        // trær, stein og vegger, i ruter på skjermens kart
	TFunction<bool(int32, int32)> Vann;          // dypt vann, i ruter på skjermens kart
	TFunction<gard::ferdsel::Punkt(const gard::nabo::Flokk&, double, double)> Underveis; // Bygd::Utenom
	TFunction<gard::byskjerm::Paktside(int32)> Pakt; // Bygd::Pakten
	TFunction<gard::byskjerm::Hjelpside(int32)> Hjelp; // Bygd::Hjelpen
	TFunction<gard::byskjerm::Krigsside(int32, int32)> Krig; TFunction<gard::byskjerm::Skatteside(int32)> Skatt;
	int32 Slagby = -1; const gard::herjing::Slag* Slaget = nullptr; // byen våre slåss i nå. Folkene der tegnes av Krigsbilde
	TFunction<std::vector<gard::byskjerm::Byvenn>(int32)> Venner; // Bygd::Byvenner
	TFunction<gard::byskjerm::Handelsside(int32, const gard::byhandel::Vilkaar&, bool)> Handel; // Bygd::Handelssiden
	TFunction<std::vector<gard::reisende::Side>()> Reisende; // Bygd::Reisesider
	int32 Folges = 0;                     // flokken testpanelet følger, eller 0. Den tegnes også der ingen i bygda ser akkurat nå
	int32 Spor = -1;                      // byen som har bedt om en allianse og venter på svar
	TFunction<FString(const gard::nabo::Innbygger&)> Navn;     // fra Folkelag
	TFunction<FString(const gard::nabo::Innbygger&, const TCHAR*)> Figur; // navnet på bildet for en person og en endelse, som «_b». Tomt: en av de faste figurene
};

class FNabotegning
{
public:
	// verdenen. Bakke tegner tråkk og jorder, rett etter bakken i spillet. Samle legger det som står, i den samme sorterte listen som trærne, og Tegn tegner nummer Nr
	void Gater(const FNabosyn& S, TFunctionRef<void(int32, int32, int32)> Legg) const; // rutene med gate i byene i nærheten. Tegnes sammen med bakken, se Tun.h
	void Bakke(const FNabosyn& S);
	void Finn(const FNabosyn& S) { FinnByer(S); } // byene i utsnittet, uten å tegne noe
	FVector2D Tettest(int32 By, FVector2D Str) const; // midten av den delen av byen, Str ruter stor, som viser flest hus, regnet fra byens egen rute
	void Samle(const FNabosyn& S, TFunctionRef<void(double Y, int32 Nr)> Legg);
	void Tegn(const FNabosyn& S, int32 Nr);
	int32 Fulgte() const { return Folget; } // hvor mange fra FNabosyn::Folges som ble tegnet i det siste bildet
	int32 Kart(const FNabosyn& S, FVector2D Hjorne, FVector2D Storrelse, const TArray<FBox2D>& Eget, TFunctionRef<FVector2D(double X, double Y)> Til); // på oversiktskartet. Eget er der navnet på bygda vår og husene under det står, om det vises. Til gjør ruter på skjermens kart om til et punkt på flaten
	const TArray<FBox2D>& Kartnavn() const { return Navnene; } // der bygda vår, byene, pilene og navnene sto da kartet sist ble tegnet
	bool Ryddet(int32 X, int32 Y) const;  // i ruter på skjermens kart, for byene i bildet. Her tegnes verken trær eller småplanter

	// flaten
	void Merker(const FNabosyn& S, TFunctionRef<FVector2D(FVector2D Verden)> Til); // under knappene. Til gjør et sted i verden om til et punkt på flaten
	void Flate(const FNabosyn& S);
	int32 Bildet(FVector2D& Hjorne, FVector2D& Storrelse) const { Hjorne = Bildested; Storrelse = Bildestr; return Apent() ? Bildeby : -1; } // byen det er plass til et bilde av i panelet, eller -1. Tegnes av Bybilde.cpp
	bool Apent() const { return Valg.side != gard::byskjerm::Ark::Lukket; }
	bool Midt() const { return Apent() && Valg.side != gard::byskjerm::Ark::Besok && Valg.side != gard::byskjerm::Ark::Krav && Valg.side != gard::byskjerm::Ark::Reisende; } // et panel midt på skjermen, der beskjedene ellers står
	bool Over(const FNabosyn& S) const;   // over panelet, så klikket ikke gjelder verden
	bool Pekes() const { return Apent() && bPekes; } // over en knapp som virker, så musepekeren blir en hånd
	float Naer(const FNabosyn& S, FVector2D Kamera) const; // hvor sterkt livet i en by høres, fra 0 til 1. Bare byer noen ser nå. Kamera er i ruter
	gard::byskjerm::Svar Klikk(const FNabosyn& S);
	bool Tast(const FNabosyn& S, const FKey& Knapp); // T, Esc og hjulet. Sann når panelet tok imot den
	void Apne(const FNabosyn& S, gard::byskjerm::Ark Side_, int32 By = -1); void Settmaal(int32 M) { Valg.maal = M; } // det en krig gjelder
	void Lukk() { Valg.side = gard::byskjerm::Ark::Lukket; }
	int32 Uro(const FNabosyn& S) const;   // tallet på knappen: krav og tilbud som venter på svar

private:
	TArray<FBox2D> Navnene; // se Kartnavn
	struct FSynligby { int32 By = -1; bool bSer = false; gard::byplan::Plan Plan; };
	struct FTing { enum ESlag : uint8 { Sted, Person, Vogn, Flagg } Slag = Sted; int32 A = 0, B = 0; gard::byplan::Figur Hvem; FVector2D Fot = FVector2D::ZeroVector; bool bFull = false; };
	void FinnByer(const FNabosyn& S);
	gard::byskjerm::Omgivelser Om(const FNabosyn& S) const;
	void Hus(const FNabosyn& S, const FSynligby& B, const gard::byplan::Sted& T, FVector2D Fot);
	void Person(const FNabosyn& S, const gard::byplan::Figur& F, FVector2D Fot);
	void Liggende(const FNabosyn& S, const gard::byplan::Figur& F, FVector2D Fot, const FLinearColor& L);
	FString Bilde(const FNabosyn& S, const gard::nabo::Innbygger& Q, const TCHAR* Endelse) const;

	TArray<FSynligby> Byer; TArray<FTing> Ting; int32 Folget = 0; FIntPoint Flyttet = FIntPoint(0, 0); // det siste er FNabosyn::Hjorne fra dette bildet
	gard::byskjerm::Valg Valg; bool bPekes = false; int32 Bildeby = -1; FVector2D Bildested = FVector2D::ZeroVector, Bildestr = FVector2D::ZeroVector;
};
