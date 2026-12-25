#pragma once
// Hva i bygda som er verdt å vise på «Film», og hva linjen under sier. Leser bare det spilleren kan se eller har fått vite: hendelsene som blir til beskjeder eller står på personkortet,
// og det folk gjør nå. Spør aldri Bygd::savnede eller Bygd::uvenner, så bildet røper ikke et skjult drap. Endrer ingenting i bygda.
#include "Bygd.h"
#include "Klipper.h"

namespace gard::klipper
{
enum Stund : int { Arbeid = 1000, Lek, Prat, Kveld, Takene, Annet, Samles, Strid }; // de rolige slagene, og det som pågår

Scene Fra(const Bygd& g, const Hendelse& h);                 // vekt 0 når det ikke er noe å vise
std::vector<Scene> Paagaar(const Bygd& g);                   // samlinger og angrep akkurat nå
Scene Stille(const Bygd& g, const Film& f, const Familie& fam = {}); // en rolig stund, helst med noen som ikke nettopp er vist
bool Lever(const Bygd& g, const Scene& s);                   // er det fortsatt noe å se
void Oppfrisk(const Bygd& g, Scene& s);                      // linjen i en rolig stund følger det de gjør
const Folk* Synlig(const Bygd& g, int id);                   // nullptr for den som er borte eller ute og reiser
std::string Innsats(const Bygd& g, const Folk& f);           // det som står på spill for en person, eller tomt

void Les(const Bygd& g, Film& f);                            // det som nettopp hendte. Før skjermen tømmer Bygd::hendelser
bool Steg(const Bygd& g, Film& f, double dt);                // ett bilde på skjermen. Sann når bildet skal bytte

Familie Velg(const Bygd& g, int id);                         // personen, partneren, barna, og for et barn foreldrene og søsknene, i ett år fra nå
bool Stell(const Bygd& g, Familie& f);                       // nye barn blir med, og de som er borte går ut. Usann når året er over eller ingen er igjen
}
