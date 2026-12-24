// Et hus satt sammen av delene i Verktoy/husdeler.js: rom, etasje, vegger, tak, dør og pynt, med snø, lys, byggeplass, slitasje og brann.
// Bare tegning. Hvordan huset er, kommer fra reglene. Rekkefølgen på delene er den samme som i deler() i husdeler.js
#pragma once

#include "CoreMinimal.h"
#include "Pensel.h"

struct FHusbilde
{
	static constexpr int32 VEGGER = 3, TAK = 6, DORER = 4; // tømmer, puss og stein. Rødt, blått, grønt, gult, lilla og rosa. Grønn, rød, gul og lilla
	enum class EArbeid : uint8 { Ingen, Venstre, Hoyre, Etasje, Vegger, Reparasjon };
	struct FValg { bool bVenstre = false, bHoyre = false, bEtasje = false; uint8 Vegg = 0, Tak = 0, Dor = 0; bool bBlomster = false, bVimpler = false, bLykt = false, bSpeil = false; }; // bSpeil: selve huset er speilvendt. Venstre og høyre rom står der de står
	struct FNaa // slik huset har det i dette bildet
	{
		FVector2D Fot; int32 Id = 0; FLinearColor Lys = FLinearColor::White; double Tid = 0.0, Klokke = 700.0, Sno = 0.0;
		bool bVarmt = true;                  // noen bor her, og det er ved i ovnen. Ellers er vinduene mørke, og det kommer ingen røyk
		int32 Slitasje = 0, Brann = 0;       // 0 er nytt, fra 40 er huset slitt, og fra 75 er det lekk. Brann: 0 til 3
		EArbeid Arbeid = EArbeid::Ingen; double Gjort = 0.0; uint8 NyVegg = 0; // Gjort: fra 0 til 1
		bool bBrutt = false;                 // døra er slått inn av fienden
		bool bValgt = false, bGrovt = false; // bGrovt: kameraet er langt unna, så småtingene sløyfes
	};
	void Tegn(UPensel& P, const FValg& V, const FNaa& N);
	static FValg Eget(int32 Id); // et hus ingen har valgt noe for, får sin egen farge på tak og dør
	static double Hoyde(const FValg& V) { return V.bEtasje ? 184.0 : 138.0; } // fra føttene til mønet, før skalering
	static double Bredde(const FValg& V, bool bHoyre) { return (bHoyre ? V.bHoyre : V.bVenstre) ? 132.0 : 74.0; } // fra midten til siden

private:
	TArray<FFigur> Bilder, Vinter;
};
