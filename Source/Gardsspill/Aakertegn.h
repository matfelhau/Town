// Åkeren på skjermen: hvilke biter fra Verktoy/aker.js som skal ligge i hver rute. Naborutene avgjør, så jorder i alle former og størrelser henger sammen.
#pragma once

#include "CoreMinimal.h"
#include "Pensel.h"

namespace aaker
{
// rekkefølgen betyr noe: den våteste jorda kommer sist, og siger inn over kanten til naboer som kommer før den
enum class EJord : uint8 { Ingen, Torr, Ny, Vaat };
/** bBrukt: noe vokser her, eller ble høstet eller frøs etter forrige såing. Ellers er jorda nypløyd. */
inline EJord Jorda(bool bVaat, bool bBrukt) { return bVaat ? EJord::Vaat : bBrukt ? EJord::Torr : EJord::Ny; }
constexpr int32 STUBB = 6, VISSEN = 7; // det som står igjen etter innhøstingen, og etter frosten
/** Hvor langt en plante er kommet, fra 1 (sådd) til 5 (moden). Grodd er fra 0 til 1. */
inline int32 Stadium(double Grodd) { return Grodd >= 1.0 ? 5 : Grodd > 0.62 ? 4 : Grodd > 0.35 ? 3 : Grodd > 0.1 ? 2 : 1; }

/** Jorda i rutene, og kanten mot gresset rundt. Paa sier hva som ligger i en rute, også utenfor utsnittet. */
void Jord(UPensel& P, const TArray<FIntPoint>& Ruter, bool bVinter, TFunctionRef<EJord(int32, int32)> Paa, TFunctionRef<FLinearColor(double, double)> Lys);
/** Én rute uten kanter, for eksempel når spilleren skal sette ned et jorde. */
void Rute(UPensel& P, int32 X, int32 Y, EJord Slag, bool bVinter, const FStil& Stil);
/** Planten i en rute. Avling er nummeret i avling::SLAG, og Trinn er fra Stadium, eller STUBB eller VISSEN når ingenting vokser der. Fot er midt på planten nederst. */
void Plante(UPensel& P, int32 X, int32 Y, int32 Trinn, bool bVinter, FVector2D Fot, FStil Stil, int32 Avling = 0);
}
