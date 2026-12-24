// Plassen rundt bålet i de fire trinnene: leir, landsby, by og storby. Bildene kommer fra Verktoy/plassen.js.
// Kjenner ingen regler: den som kaller, sier hvilket trinn bygda er på, og hvilke av tingene det er plass til. Ingenting lagres.
#pragma once

#include "CoreMinimal.h"
#include "Pensel.h"

struct FPlassbilde
{
	static constexpr int32 TRINN = 4;
	/** En ting på plassen. X og Y er foten i ruter fra midten av bålet, og B x H er rutene den dekker, regnet oppover fra foten og like langt til hver side. */
	struct FTing { const TCHAR* Navn; double X, Y; int32 B, H; double Flamme; /* hvor høyt over foten det brenner, eller 0 */ };

	/** Bakken. Tegnes før alt som sorteres. Baal er midten av ruten bålet står i. */
	static void Bunn(UPensel& P, FVector2D Baal, int32 Trinn, bool bVinter, TFunctionRef<FLinearColor(double, double)> Lys);
	/** Er det tråkket eller lagt stein her? Da vokser det verken gress eller blomster. Ytterst på jorda i en leir og en landsby får de stå. */
	static bool Dekker(FVector2D Baal, FVector2D Sted, int32 Trinn);
	static TArrayView<const FTing> Tingene(int32 Trinn);
	static FVector2D Fot(const FTing& T, FVector2D Baal) { return Baal + FVector2D(T.X * 32.0, T.Y * 32.0 + 8.0); }
	/** Én ting. Sorter den etter Fot(T, Baal).Y. Natt er fra 0 til 1: fakler, gryte og lykter lyser i mørket, og bare av ild. */
	static void Ting(UPensel& P, const FTing& T, FVector2D Baal, bool bVinter, double Natt, double Tid, const FStil& Stil = FStil());
	/** I storbyen ligger bålet i et fat av stein. Tegn det i stedet for steinene rundt bålet, og flammene fra Ildsted(). */
	static bool Ildfat(int32 Trinn) { return Trinn >= 3; }
	static void TegnIldfat(UPensel& P, FVector2D Baal, bool bVinter, const FStil& Stil = FStil());
	static FVector2D Ildsted(FVector2D Baal, int32 Trinn) { return Baal + FVector2D(0.0, Ildfat(Trinn) ? 2.0 : 8.0); }
};
