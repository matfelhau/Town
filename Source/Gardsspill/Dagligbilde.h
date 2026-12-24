// Folk som tar seg av seg selv og hverandre: spiser sammen, vasker seg, går på do, varmer seg, prater, krangler og gjør opp.
// Leser Bygd og endrer den aldri. Ingenting lagres. TegnFolk spør Finn: er svaret Ingen, tegnes personen som før.
#pragma once

#include "CoreMinimal.h"
#include "Kjerne/Bygd.h"
#include "Pensel.h"

struct FDagligbilde
{
	enum class EGjor : uint8 { Ingen, Spiser, VaskerElv, VaskerBotte /* ved bål, brønn eller vaskeplass */, Bader, DoSkog, Inne /* utedo og badehus */, Varmer, Benk, Bord, Prater, Krangler, Forsones };
	struct FHvem // én person i dette bildet
	{
		FVector2D Fot = FVector2D::ZeroVector, Mot = FVector2D::ZeroVector; // Mot: den andre, bålet, vannet eller treet
		int32 Id = 0, Andre = 0; EGjor Gjor = EGjor::Ingen; const TCHAR* Vare = nullptr; double Igjen = 1.0; // Igjen: fra 1 til 0, for maten
		bool bSpeil = false, bBarn = false, bSelskap = false, bKald = false, bPekt = false; // bSelskap: noen spiser ved siden av. bPekt: musa er over
	};
	struct FNaa { UPensel* P = nullptr; const gard::Bygd* Bygd = nullptr; double Tid = 0.0; bool bVinter = false; TFunction<FLinearColor(double, double)> Lys; TFunction<const FVector2D*(int32 Id)> Sted; /* der en person er på skjermen, FVis::Sted */ };
	struct FKropp { FString Bilde; FVector2D Sted; FStil Stil; }; // slik kroppen ble tegnet, til omrisset bak hus

	void Hendt(const gard::Hendelse& H, double Tid);  // hver hendelse, før listen tømmes
	FHvem Finn(const FNaa& N, const gard::Folk& F, bool bSpeil) const; // hva personen gjør, eller Ingen
	static FKropp Tegn(const FNaa& N, const FHvem& H, const FString& Figur);        // Figur er FVis::Figur. Tomt Bilde når personen er inne
	bool Opptatt(int32 Id) const; // har nettopp kranglet eller gjort opp, så andre merker over hodet venter
	void Over(const FNaa& N);                        // merker mellom to som er blitt venner eller uvenner, etter at alt som står, er tegnet

private:
	struct FMote { int32 A = 0, B = 0; gard::Hendelse::Slag Slag = gard::Hendelse::Krangel; double Fra = 0.0; };
	TArray<FMote> Moter;
};
