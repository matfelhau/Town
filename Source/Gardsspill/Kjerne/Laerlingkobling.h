#pragma once
#include "Bygd.h"
#include "Laerling.h"

namespace gard::laerling
{
// Kall Borte straks en innbygger forlater bygda. Skriv og Les tar vare på avtalene.
bool Soker(const Folk& f);
void Morgen(Laeretid& tid, const Bygd& g);
// Hele økningen ved øvelse, før bygda har lagt til de vanlige poengene.
int Framgang(const Laeretid& tid, const Bygd& g, const Folk& elev, Fag fag, int vanlig);
}
