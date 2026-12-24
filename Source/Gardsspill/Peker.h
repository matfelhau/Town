// Musepekeren: hvilken figur den har, og figurene selv. Den tegnes av Windows, ikke av spillet, så den følger musa uten forsinkelse og virker på forsiden, i menyene og på pause.
// En ny figur er ett valg i EPeker, en tegning i Verktoy/pekere.js og en linje i tabellen i Peker.cpp. Hva den skal vises over, står i Velg().
#pragma once

#include "Spill.h"

enum class EPeker : uint8 { Pil, Haand, Oks, Hakke, Stang, Hammer, Kryss, Kikkert, Grep, Antall }; // samme rekkefølge som i pekere.png

struct FPeker
{
	explicit FPeker(ASkog& InSkog);
	~FPeker();                      // gir Windows de vanlige figurene tilbake
	void Steg();                    // én gang per bilde
	EPeker Naa() const { return Vist; }
	int32 Skala() const { return Ganger; }
	bool Klar() const { return Bilder.Num() > 0; }
	// Omtrent halvannen gang den vanlige pekeren i Windows, uansett hvor stort vinduet og grensesnittet er. Bare skaleringen Windows selv oppgir, teller, og bare i hele tall, så pikslene er like store
	static int32 Storrelse(double Skalering, bool bStorre) { return FMath::Clamp(FMath::FloorToInt(Skalering + 0.25) + (bStorre ? 1 : 0), 1, 4); }
	bool Stor() const { return bStor; }
	void Bytt();                    // «Pointer size» i innstillingene. Huskes i pointer.txt
	void Hent();
	void LagTest();                 // en del av -Selvtest

private:
	EPeker Velg();
	bool Knapp() const;             // noe på flaten som svarer på et klikk
	bool KanFaa() const;            // er en voksen valgt, så et klikk på kartet gir jobben?
	bool Gaar();                    // kan bygningen man holder, stå her?
	void Sett(bool bAlle);          // gir figurene til Windows
	ASkog& S; FString Sti;
	TArray<FColor> Bilder;          // de ni figurene etter hverandre
	void* Haandtak[5][static_cast<int32>(EPeker::Antall)] = {}; // lages én gang for hver størrelse
	EPeker Vist = EPeker::Pil; int32 Ganger = 0, Teller = 0; double Skalering = 1.0; bool bInne = false, bStor = false;
	FIntPoint Sistsett = FIntPoint(-1, -1); gard::Slag Sistslag = gard::Slag::Hus; long long Sisttikk = -1; bool bGikk = false; // svaret fra Gaar(), til musa eller tiden flytter seg
};
