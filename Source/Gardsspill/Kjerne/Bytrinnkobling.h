#pragma once
#include "Bytrinn.h"

namespace gard { class Bygd; }
namespace gard::bytrinnkobling
{
// Tell ferdige hus og hele dager på full porsjon. Å kutte porsjonen skal ikke gi opprykk.
bytrinn::By Tell(const Bygd& g);
bool Morgen(bytrinn::Tilstand& s, const Bygd& g);
}
