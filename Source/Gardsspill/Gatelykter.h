#pragma once
// Lyktene langs de brolagte gatene. Det er et stearinlys i hver, og de lyser bare om kvelden og natten. De er bare til pynt: de koster ingenting, stenger ikke for noen og lagres ikke.
// Stedene regnes ut fra gatene, så den samme byen har alltid lyktene på de samme stedene.

#include "CoreMinimal.h"
#include "Pensel.h"
#include "Kjerne/Bygd.h"

class FGatelykter
{
public:
	/** Kalles hvert bilde. Ledig sier om det kan stå noe i ruten når reglene ikke har noe imot det: ikke vann, ikke på plassen, og ikke der folk går. */
	void Stell(const gard::Bygd& G, double Tid, TFunctionRef<bool(int32, int32)> Ledig);
	void Nullstill() { *this = FGatelykter(); }
	/** Foten til hver lykt. */
	const TArray<FVector2D>& Steder() const { return Staar; }
	static void Tegn(UPensel& P, FVector2D Fot, bool bVinter, double Natt, double Tid, const FLinearColor& Lys);
	/** Skjæret på bakken: hvor langt og hvor sterkt. */
	static constexpr double RADIUS = 136.0; static constexpr double STYRKE = 0.85;

private:
	TArray<FVector2D> Staar; double Neste = 0.0; size_t Ting = 0, Veier = 0; int32 Dag = -1;
};
