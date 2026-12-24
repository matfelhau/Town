#include "Bytrinnkobling.h"
#include "Bygd.h"

namespace gard::bytrinnkobling
{
bytrinn::By Tell(const Bygd& g)
{
	const auto mat = g.Matbod();
	return {int(g.folk.size()), g.Sengene(), int(g.Alle(Slag::Hus).size()),
		g.folk.empty() ? 0 : rasjon::DagerMat(rasjon::Porsjon::Full, mat)};
}
bool Morgen(bytrinn::Tilstand& s, const Bygd& g) { return bytrinn::Morgen(s, Tell(g), g.Dag()); }
}
