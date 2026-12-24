#pragma once
// Alle tall som styrer hvor vanskelig spillet er. Endre dem her og ingen andre steder.
// Begrunnelsen står i balansenotatet. Arbeid telles i poeng: en vanlig person gjør 100 per tikk.
namespace gard
{
constexpr int DOGN = 5400, NATT = 4500, TIKK = 10; // et døgn er 9 minutter med 10 tikk i sekundet, og natten er halvannet av dem. Lagringer regnes om når tallene endres

namespace tall
{
// Året
constexpr int AARSDAGER = 3;           // dager per årstid, fire årstider i året. Et år er 108 minutter, og 27 på raskeste fart
constexpr int VINTERDAGER[] = {2, 3, 5}; // rolig, vanlig og hard vinter. Året er like langt, så høsten blir lengre eller kortere

// Mat og sult. Metthet går fra 20000 til 0
constexpr int METT = 20000, START_METT = 18000;
constexpr int SULT_DAG = 6, SULT_NATT = 2; // metthet som forsvinner per tikk. Delt på to for barn, så begge må være partall
constexpr int MAALTID = 9600;          // metthet per måltid, som er én vare. En voksen spiser tre om dagen
constexpr int SULT_SPISER = 7000;      // går og spiser når det er mindre igjen enn dette
constexpr int SULT_SVAK = 1600;        // jobber i halv fart under dette
constexpr int SULT_DRAR = 5400;        // tikk helt uten metthet før noen kan dra. Går like sakte tilbake når de får mat. Varselet kommer ved det første

// Ved og kulde
constexpr int VINTERVED[] = {100, 100, 150}; // prosent ved på rolig, vanlig og hard vinter, så den også merkes av dem som planlegger
constexpr int VED_BAAL = 12, VED_HUS = 16; // ved per vinternatt for bålet, og for hvert hus der noen sover
constexpr int KALD_NATT = 450;         // tikk uten varme som gjør natten til en kald natt
constexpr int KULDE_DRAR = 2;          // kalde netter på rad før noen kan dra. Varselet kommer etter den første
constexpr int KULDE_SULT = 2;          // den som er kald, blir sulten så mange ganger fortere

// Folk som sulter eller fryser, drar til det bare er så mange igjen
constexpr int MINST_FOLK = 2;

// Jord og fiske
constexpr int MODEN = 4000;            // tikk på vannet jord før en plante kan høstes
constexpr int ARBEID_JORD = 10000;     // å så, vanne eller høste én rute
constexpr int ARBEID_FISK = 60000, ARBEID_FISK_VINTER = 88000; // må bli ferdig, med veien fram og tilbake, før en som er mett nok til å begynne, går tom
constexpr int SYN = 11, SYN_BAAL = 24;  // hvor langt folk og bygninger ser, og hvor langt bålet lyser opp, i ruter
constexpr int ARBEID_SE = 1500;         // å se seg om på et nytt sted
constexpr int UTFORSK_LUFT = 60;       // tikk til gode når den som utforsker, må snu for å være hjemme før natten
constexpr int ARBEID_TRE = 14000, ARBEID_BERG = 14000;
constexpr int GIR_VED = 4, GIR_STEIN = 2, GIR_FISK = 2, GIR_KAAL = 2;
constexpr int VINTERFISK[] = {GIR_FISK, GIR_FISK, 1}; // fisk i hver fangst om vinteren, på rolig, vanlig og hard

// Lager og bygg
constexpr int ROM = 150, SENGER = 4;   // plass til hver vare per lager, og senger per hus
constexpr int ARBEID_HUS = 80000, ARBEID_LAGER = 24000;
constexpr int OVELSE = 120;           // tikk mellom hver gang den som arbeider, blir litt flinkere
constexpr int HUS_VED = 16, HUS_STEIN = 6, LAGER_VED = 8;
constexpr int START_VED = 24, START_KAAL = 28; // mat til litt over to dager for fire, og nesten nok ved til det første huset. Med mindre gikk mange flere bygder tomme før huset sto

// Arbeidsplasser. Tallene er foreslått av balanseteamet for dager på 5400 tikk
constexpr int HYTTE_VED = 12, HYTTE_STEIN = 2, ARBEID_HYTTE = 40000;
constexpr int HYTTE_FOLK = 2, HYTTE_SIRKEL = 8, HYTTE_ROM = 40; // arbeidere, ruter den rekker, og varer den har plass til
// En rute mur er noen få stokker, og en port er to ruter bred. Rives den, kan halvparten av veden brukes igjen
constexpr int MUR_VED = 2, PORT_VED = 6, ARBEID_MUR = 12000, ARBEID_PORT = 24000, ARBEID_RIV = 3000;
constexpr int MUR_HEL = 300, MUR_LAPP = 40; // så mye tåler en rute, og arbeidet det tar å lappe ett poeng av den
constexpr int MUR_LAG = 8, PORTVAKT = 10;   // så mange ruter mur er arbeid nok til én hjelper, og så nær må en våken voksen være for å rekke å lukke porten
constexpr int ARBEID_BAER = 45000, GIR_BAER = 2; // når skogen er tett. Færre trær gir tilsvarende mer leting
constexpr int SANK_SKOG = 80, SANK_MINST = 15;   // trær i sirkelen som er tett skog, og så få at det ikke er noe å finne
constexpr int ARBEID_PLANTE = 20000, TRE_VOKSER = 9 * DOGN; // et plantet tre vokser ikke om vinteren
constexpr int SKOG_TETT = 75, SKOG_MODEN = 40;   // prosent av rutene i sirkelen skogvokteren vil ha trær på, og av dem som må være store før det hogges
constexpr int BUD_MINST = 4;           // et bud går ikke etter mindre enn dette mens noen jobber i hytta

// Gruven og smien. Resten av tallene deres står øverst i Smie.h
constexpr int GRUVE_FOLK = 3, GRUVE_SIRKEL = 5;  // gruven må ligge så nær et berg
constexpr int GRUVE_STEIN = 24;        // mer stein enn dette blir ikke liggende i gruven, for da ble det ikke plass til malmen. Resten kastes på berghalden
constexpr int GRUVE_VED = 14, GRUVE_VEDEN = 4, GRUVE_STEINEN = 4; // veden og steinen den koster, og ved til fakler som skal ligge der
constexpr int SMIE_FOLK = 2, SMIE_VED = 16, SMIE_STEIN = 14, ARBEID_SMIE = 80000;
constexpr int SMIE_JERN = 10, SMIE_KULL = 6, SMIE_VEDEN = 8; // det smedene vil ha liggende

// Vakt og fakler. Resten av tallene for ulvene står øverst i Ulv.h
constexpr int TAARN_FOLK = 2, TAARN_VED = 14, TAARN_STEIN = 6, ARBEID_TAARN = 50000;
constexpr int LEGE_FOLK = 2, LEGE_VED = 14, LEGE_STEIN = 6, ARBEID_LEGE = 50000, ARBEID_STELL = 30000; // det siste er å stelle én pasient
constexpr int ULVEFARE[] = {60, 100, 150}; // prosent av sjansen for ulver en natt, på rolig, vanlig og hard. Bygd::fare ganges med dette
constexpr int FAKKEL_VEDEN = 2, ARBEID_FAKKEL = 3000; // å sette den opp. Den brenner Ulv.h sin FAKKEL_VED hver natt
constexpr int VAKT_SOVER = 1500;       // tikk en vakt sover om morgenen, etter å ha vært våken hele natten

// Ledige som hjelper til av seg selv, se Paafunn.cpp. De skal hindre at bygda går tom, ikke samle vinterlageret for spilleren
constexpr int HJELP_FART = 50;         // prosent av vanlig fart
constexpr int HJELP_MATDAGER = 1;      // de begynner når det er mat til færre dager enn dette. Ved hogger de aldri, så kulden merkes for den som ikke tenker på den
constexpr int HJELP_MER = 1;           // er noen alt i gang, fortsetter de til det er så mange dager til

// Nye innbyggere: ledig seng, nok mat, og aldri om vinteren
constexpr int NY_DAGER = 1;            // minst så mange dager mellom hver
constexpr int NY_MAT = 4;              // mat på lager per person som alt bor her

static_assert(SULT_DRAR >= DOGN && KULDE_DRAR >= 2, "noen kan dra mindre enn én dag etter varselet");
static_assert(VINTERDAGER[1] == AARSDAGER && VINTERDAGER[0] > 0 && VINTERDAGER[0] < VINTERDAGER[1] && VINTERDAGER[1] < VINTERDAGER[2] && VINTERDAGER[2] < 2 * AARSDAGER, "vanlig vinter er som før, og det skal alltid være minst én høstdag");
static_assert(SULT_DAG % 2 == 0 && SULT_NATT % 2 == 0, "barn skal bli halvparten så fort sultne, også om natten");
static_assert(VED_BAAL > 0 && VED_HUS >= VED_BAAL && VED_HUS * VINTERVED[2] / 100 <= DOGN - NATT, "VedPerNatt regner med dette");
}
}
