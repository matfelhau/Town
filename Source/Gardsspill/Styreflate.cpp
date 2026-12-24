// Det spilleren møter når folkene bestemmer selv, og selvtesten for siden «Who decides?». Selve siden er en side i menyen, se Meny.cpp, og reglene står i Kjerne/Selvstyre.h
#include "Spill.h"
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

bool ASkog::Folkets(selvstyre::Omraade O)
{
	if (!Bygd.Folkene(O)) return false;
	const FString T = TEXT("Folk decide this now. Press Esc and pick Who decides?"); Lyd->Spill(ELyd::Feil); Meldinger.RemoveAll([&](const FMelding& M) { return M.Tekst == T; }); Meld({T, nullptr, Farge(Krem)}); return true;
}
