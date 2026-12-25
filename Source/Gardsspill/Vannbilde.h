#pragma once
// Vannet som renner. Strømmen er fire mønstre av støy, dratt ut i den retningen vannet går, som glir bortover rute for rute.
// Hver piksel husker på forhånd hvilken strøm den ligger i, hvor dypt det er og hvor langt det er til land. Et nytt bilde er derfor bare oppslag i tabeller.

#include "CoreMinimal.h"

struct FVannpiksel
{
	uint16 Plass;    // y * 256 + x i biten
	uint8 Retning;   // 0 til 15, der 0 er østover og 4 er sørover
	uint8 Blanding;  // hvor mye av neste retning, 0 til 255
	uint8 Slag;      // FVannbilde::ESlag
	uint8 Lys;       // hvor lyst vannet er i ro: grunt vann er lyst, og dypt er mørkt
	uint8 Kant;      // avstanden til bredden i fjerdedels piksler, 255 er langt ute
	uint8 Klart;     // på et vadested: hvor godt bunnen synes, 0 til 255
	uint8 Bolge;     // bare i havet: avstanden til land i 16-deler av en rute
};

class FVannbilde
{
public:
	enum ESlag : uint8 { Stille, Elv, Stryk, Hav, ANTALL };
	static constexpr int32 SIDE = 256; // piksler i en bit, like grove som land
	FVannbilde();
	/** Tegner vannet i en bit slik det er ved tiden Tid. Ut er SIDE x SIDE, og det som ikke er vann, blir gjennomsiktig. Hx og Hy er bitens hjørne på hele kartet, i piksler. */
	void Tegn(const TArray<FVannpiksel>& Vann, int32 Hx, int32 Hy, double Tid, bool bVinter, FColor* Ut) const;

private:
	static constexpr int32 N = 128, RETNINGER = 16; // mønstrene gjentas hver N piksler
	TArray<uint8> Grov[RETNINGER / 2], Fin[RETNINGER / 2];
	FColor Trapp[2][256][16]; // farge for lysstyrke og plass i rutemønsteret
};
