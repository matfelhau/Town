#pragma once
// Slitt bakke på skjermen: stiene folk har tråkket, tunet foran dørene og rundt bålet, og gatene i de andre byene.
// Reglene i Kjerne/Sti teller stegene. Her blir de til ett tall per rute, som FBakke tegner og TegnVerden bruker til å holde plantene unna.

#include "CoreMinimal.h"
#include "Kjerne/Sti.h"

namespace gard { class Bygd; }

class FTun
{
public:
	/** Regner ut på nytt et par ganger i sekundet. Svarer ja når det er gjort, og da skal gatene i byene legges til igjen. */
	bool Stell(const gard::Bygd& G, double Tid);
	/** Slitt bakke i en annen by, som legges til etter Stell. */
	void Gate(int32 X, int32 Y, int32 Mye) { Legg(Ruter, X, Y, Mye); }
	/** Hvor slitt en rute er: 0 er urørt, 255 er bar jord. */
	uint8 Paa(int32 X, int32 Y) const;
	/** Hvor mye av plantene som får stå i en rute, fra 0 til 1. Det er åpnere ved siden av en sti enn ute i enga. */
	double Planter(int32 X, int32 Y) const;

private:
	static void Legg(TMap<FIntPoint, uint8>& Hvor, int32 X, int32 Y, int32 Mye) { uint8& Q = Hvor.FindOrAdd(FIntPoint(X, Y)); Q = FMath::Max<uint8>(Q, static_cast<uint8>(Mye)); }
	TMap<FIntPoint, uint8> Ruter; double Neste = 0.0;
	std::vector<gard::sti::Sted> Stier; std::set<gard::sti::Rute> Stifast; uint64 Stisum = 0; // stiene som synes, og det de ble regnet ut fra
};
