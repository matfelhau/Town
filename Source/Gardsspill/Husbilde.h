// Et hus satt sammen av delene i Verktoy/husdeler.js og husformer.js: rom, etasje, vegger, tak, dør og pynt, med snø, lys, byggeplass, slitasje og brann.
// Bare tegning. Hvordan huset er, kommer fra reglene. Rekkefølgen på delene er den samme som i deler() i husformer.js
#pragma once

#include "CoreMinimal.h"
#include "Pensel.h"

struct FHusbilde
{
	static constexpr int32 VEGGER = 3, TAK = 7, DORER = 7; // tømmer, puss og stein. Rødt, blått, grønt, gult, lilla, rosa og brunt. Grønn, rød, gul, lilla, blå, hvit og brun
	enum class EArbeid : uint8 { Ingen, Venstre, Hoyre, Etasje, Vegger, Reparasjon };
	struct FValg { bool bVenstre = false, bHoyre = false, bEtasje = false; uint8 Vegg = 0, Tak = 0, Dor = 0; bool bBlomster = false, bVimpler = false, bLykt = false, bSpeil = false; }; // bSpeil: selve huset er speilvendt. Venstre og høyre rom står der de står
	// Det som gjør at to like store hus ikke ser like ut. Trekkes av id-en, så huset ser likt ut hver gang, og passer til veggene og fargene som er valgt
	struct FPreg { int32 Form = 0, Kledning = 0, Tekke = 0, Pipe = 0, Skodder = -1, Ting[2] = {-1, -1}, Side[2] = {0, 0}; bool bBue = false, bGardin = false, bSval = false, bLeir = false; int32 Trapp = -1, Dortak = -1; }; // tabellene står i Husbilde.cpp. -1 er ingen. Side: rom, rom med gavl og tårn, venstre først
	/** Trinn er bytrinnet huset er stelt for: 0 leir, 1 landsby, 2 by og 3 storby, og -1 er som før trinnene fantes. I en leir er huset av tømmer med tak av halm, torv eller spon, uansett hvilken farge taket har. */
	static FPreg Preg(const FValg& V, int32 Id, int32 Trinn = -1);
	struct FNaa // slik huset har det i dette bildet
	{
		FVector2D Fot; int32 Id = 0; FLinearColor Lys = FLinearColor::White; double Tid = 0.0, Klokke = 700.0, Sno = 0.0;
		bool bBebodd = true;                 // noen bor her, så lykta ved døra tennes om kvelden
		double Ild = 0.0, Vaken = 0.0;       // fra 0 til 1. Ild: det brenner ved i ovnen, så det ryker fra pipa og skinner i rommet. Vaken: noen har et stearinlys tent. Ellers er vinduene mørke
		int32 Trinn = -1;                    // se Preg. La husene skifte på hver sin dag når bygda når et nytt trinn
		int32 Slitasje = 0, Brann = 0;       // 0 er nytt, fra 40 er huset slitt, og fra 75 er det lekk. Brann: 0 til 3
		EArbeid Arbeid = EArbeid::Ingen; double Gjort = 0.0; uint8 NyVegg = 0; // Gjort: fra 0 til 1
		bool bBrutt = false;                 // døra er slått inn av fienden
		bool bValgt = false, bGrovt = false; // bGrovt: kameraet er langt unna, så småtingene sløyfes
	};
	void Tegn(UPensel& P, const FValg& V, const FNaa& N);
	static FValg Eget(int32 Id); // et hus ingen har valgt noe for, får sin egen farge på tak og dør
	static double Hoyde(const FValg& V, int32 Id); // fra føttene til mønet, før skalering
	static double Bredde(const FValg& V, bool bHoyre) { return (bHoyre ? V.bHoyre : V.bVenstre) ? 132.0 : 74.0; } // fra midten til siden

	void Pipe(UPensel& P, const FNaa& N, FVector2D Ut) { if (Bilder.IsEmpty()) Hent(P); Royken(P, N, Ut); } // bare røyken, for hus med eget bilde
	static const TCHAR* Lager(int32 Id, int32 Trinn); // bildet av et lager på trinn 1 til 3. Hvert trinn har tre utseender

private:
	TArray<FFigur> Bilder, Vinter; void Hent(UPensel& P); void Royken(UPensel& P, const FNaa& N, FVector2D Ut) const;
};
