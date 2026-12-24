#pragma once
// Brannen i lageret på skjermen: røyken som varsler den, ilden om kvelden, og soten dagen etter. Reglene står i Kjerne/Vinterfarene.cpp.
// Alt følger klokka i bygda, så ilden er størst når varene brenner opp. Bare hvilket lager det var, huskes her, og det glemmes ved lasting.

#include "CoreMinimal.h"

class UPensel;
namespace gard { class Bygd; }

class FLagerbrann
{
public:
	/** Kalles hvert bilde. */
	void Stell(const gard::Bygd& G);
	void Nullstill() { *this = FLagerbrann(); }
	/** Lageret det gjelder nå, eller -1. */
	int32 Id() const { return Hvor; }
	double Ild() const { return Flamme; }  // 0 til 1
	double Royk() const { return Os; }     // 0 til 1
	double Sot() const { return Svart; }   // 0 til 1
	/** Tegnes rett etter lageret og varene. Trinn er 1 til 3, og Lys er lyset på stedet. */
	void Tegn(UPensel& P, FVector2D Fot, int32 Trinn, double Tid, FLinearColor Lys) const;

private:
	int32 Hvor = -1, Dag = -1; double Flamme = 0.0, Os = 0.0, Svart = 0.0, Hjulpet = 0.0;
};
