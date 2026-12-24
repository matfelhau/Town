// Mur av stokker og port på kartet. Naborutene avgjør bildet, så hjørner, ender og kryss henger sammen. Bildene kommer fra Verktoy/mur.js.
// Kjenner ingen regler: den som kaller, sier hva som står i rutene, hvor hel muren er, og om porten er åpen. Ingenting lagres.
#pragma once

#include "CoreMinimal.h"
#include "Pensel.h"

struct FMurbilde
{
	enum class EPort : uint8 { Lukket, Aapen, Brutt };

	/** Hvilke naboer som også er mur eller port: nord 1, øst 2, sør 4, vest 8. En mur som er revet ned, regnes ikke med, så enden på det som står, får en stolpe. */
	static int32 Maske(int32 X, int32 Y, TFunctionRef<bool(int32, int32)> Paa);
	/** Én rute mur. Hel er fra 1 (ny) til 0 (revet ned). Sorter den etter Midt(X, Y).Y. */
	static void Mur(UPensel& P, int32 X, int32 Y, int32 Maske, double Hel, bool bVinter, const FStil& Stil = FStil());
	static void Skade(UPensel& P, int32 X, int32 Y, int32 Maske, double Hel, const FStil& Stil); // bare hoggene. Ruten sør for en skadet rute dekker dem, så den tegner dem en gang til etter seg selv
	/** Mens muren bygges. Ferdig er fra 0 til 1. */
	static void Bygges(UPensel& P, int32 X, int32 Y, int32 Maske, double Ferdig, bool bVinter, const FStil& Stil = FStil());
	/** Porten er to ruter: X, Y er den vestligste, eller den nordligste når muren går oppover (bOpp). Del 0 og 1 er de to rutene, og tegnes hver for seg, så den som går gjennom, kommer riktig. */
	static void Port(UPensel& P, int32 X, int32 Y, bool bOpp, int32 Del, EPort Stand, bool bVinter, const FStil& Stil = FStil());
	/** Går muren oppover her, så porten må stå den veien? */
	static bool Oppover(int32 Maske) { return (Maske & 5) != 0 && (Maske & 10) == 0; }
	static FVector2D Midt(int32 X, int32 Y) { return FVector2D((X + 0.5) * 32.0, (Y + 0.5) * 32.0); }
};
