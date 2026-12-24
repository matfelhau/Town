#pragma once
// Kartlappen: én linje som sier hvilket kart en feil skjedde på, og hvor. Samme frø og størrelse gir samme land, så linjen er nok til å finne stedet igjen. Den husker bare landet, ikke det som har skjedd i bygda. Kjenner ikke bygda.
#include <cstdint>
#include <string>

namespace gard::kartlapp
{
constexpr int LENGST = 300; // lengre tekst enn dette er ikke en kartlapp

struct Lapp
{
	uint32_t fro = 0;    // 0: kartet har ikke noe frø, som i den faste dalen og de eldste lagringene
	int felt = 0;        // felt til hver kant. 0: som i et nytt spill
	int x = -1, y = -1;  // ruten det gjelder, eller -1
	int dag = 0;
	std::string versjon; // samme frø gir bare helt likt land i samme utgave
};

std::string Skriv(const Lapp& l);              // «seed 1234 map 341 tile 8190,8203 day 14 version 0.9»
bool Les(const std::string& tekst, Lapp& ut);  // en hel linje, også med annen tekst foran, eller bare frøet. ut røres ikke når den er false
}
