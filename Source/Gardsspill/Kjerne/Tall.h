#pragma once
// Alle tall som styrer hvor vanskelig spillet er. Endre dem her og ingen andre steder.
// Begrunnelsen står i balansenotatet. Arbeid telles i poeng: en vanlig person gjør 100 per tikk.
namespace gard
{
constexpr int DOGN = 1800, NATT = 1400, TIKK = 10; // et døgn er 180 sekunder med 10 tikk i sekundet

namespace tall
{
// Året
constexpr int AARSDAGER = 3;           // dager per årstid, fire årstider i året

// Mat og sult. Metthet går fra 10000 til 0
constexpr int METT = 10000, START_METT = 9000;
constexpr int SULT_DAG = 6, SULT_NATT = 2; // metthet som forsvinner per tikk
constexpr int MAALTID = 4000;          // metthet per måltid, som er én vare
constexpr int SULT_SPISER = 3500;      // går og spiser når det er mindre igjen enn dette
constexpr int SULT_SVAK = 800;         // jobber i halv fart under dette
constexpr int SULT_DRAR = 1800;        // tikk helt uten metthet før noen kan dra. Går like sakte tilbake når de får mat. Varselet kommer ved det første

// Ved og kulde
constexpr int VED_BAAL = 12, VED_HUS = 16; // ved per vinternatt for bålet, og for hvert hus der noen sover
constexpr int KALD_NATT = 200;         // tikk uten varme som gjør natten til en kald natt
constexpr int KULDE_DRAR = 2;          // kalde netter på rad før noen kan dra. Varselet kommer etter den første
constexpr int KULDE_SULT = 2;          // den som er kald, blir sulten så mange ganger fortere

// Folk som sulter eller fryser, drar til det bare er så mange igjen
constexpr int MINST_FOLK = 2;

// Jord og fiske
constexpr int MODEN = 2400;            // tikk på vannet jord før en plante kan høstes
constexpr int ARBEID_JORD = 6000;      // å så, vanne eller høste én rute
constexpr int ARBEID_FISK = 28000, ARBEID_FISK_VINTER = 44000;
constexpr int ARBEID_TRE = 7000, ARBEID_BERG = 7000;
constexpr int GIR_VED = 4, GIR_STEIN = 2, GIR_FISK = 2, GIR_KAAL = 3;

// Lager og bygg
constexpr int ROM = 150, SENGER = 4;   // plass til hver vare per lager, og senger per hus
constexpr int HUS_VED = 16, HUS_STEIN = 6, LAGER_VED = 8;
constexpr int START_VED = 10, START_KAAL = 16;

// Arbeidsplasser: arbeid, det de gir, plass til varer og folk, og hvor langt de rekker
constexpr int HYTTE_VED = 12, HYTTE_STEIN = 2, HYTTE_FOLK = 2, HYTTE_SIRKEL = 8;
constexpr int SANK_ROM = 30, SKOG_ROM = 60;
constexpr int ARBEID_BAER = 24000, GIR_BAER = 2; // når skogen er tett. Færre trær gir tilsvarende mer leting
constexpr int SANK_SKOG = 40, SANK_MINST = 4;    // trær i sirkelen som er tett skog, og så få at det ikke er noe å finne
constexpr int ARBEID_PLANTE = 4000, TRE_VOKSER = 6 * DOGN; // et plantet tre vokser ikke om vinteren
constexpr int SKOG_MAAL = 60;          // så mange trær holder skogvokteren i sirkelen, hvis det er plass
constexpr int BUD_MINST = 4;           // et bud går ikke etter mindre enn dette mens noen jobber i hytta

// Nye innbyggere: ledig seng, nok mat, og aldri om vinteren
constexpr int NY_DAGER = 2;            // minst så mange dager mellom hver
constexpr int NY_MAT = 4;              // mat på lager per person som alt bor her

static_assert(SULT_DRAR >= DOGN && KULDE_DRAR >= 2, "noen kan dra mindre enn én dag etter varselet");
static_assert(VED_BAAL > 0 && VED_HUS >= VED_BAAL && VED_HUS <= DOGN - NATT, "VedPerNatt regner med dette");
}
}
