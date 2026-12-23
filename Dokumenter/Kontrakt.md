# Kontrakt mellom delene (norsk kode, engelsk spilltekst)

Spillet: 2D-pikselkunst i Unreal. Folk våkner i en skog og bygger en by. Regler i ren C++ (Kjerne/Bygd.h), bilder tegnet av Node-skript (Verktoy).

## Faste rammer
- Arbeid BARE i din egen mappe under Saved/Sverm. Ikke rør noe annet i Beta. Ikke bruk git. Ikke last ned eller installer noe. Ikke bruk Meshy eller andre bildetjenester.
- Python finnes ikke. Bruk Node og Bash. Stopp bare programmer du selv har startet.
- Ikke kopier grafikk, navn eller figurer fra andre spill.
- Kommentarer på norsk, i samme tette stil som koden ellers. All tekst spilleren ser, er på engelsk.

## Nye regler (Bygd.h)
- `enum class Aarstid : int { Vaar, Sommer, Host, Vinter };`
- `constexpr int AARSDAGER = 3;` dager per årstid. Spillet starter dag 1 om våren, et år er 12 dager.
- `Aarstid Tid() const; int Aar() const; int DagerTilVinter() const;` (0 når det er vinter)
- `bool GiJobb(int id, Jobb j);` finnes allerede. `Rom()` er 150 per vare per lager.
- Folk får: `std::string figur;` (bildenavn, små bokstaver), `bool kvinne; bool gammel; int alder;` (dager), `int partner, mor, far;` (id eller -1), `bool barn;` `int kulde;` og `int sultet;`
- Voksne har figur = navnet i små bokstaver. Barn har figur `barn0` til `barn7`.
- `std::vector<Hendelse> hendelser;` med `struct Hendelse { enum Slag { Par, Fodt, Voksen, Kom, Dro, Vinter, Vaar, Kaldt, Sulten } slag; int folk; std::string navn; int x, y; };` Reglene legger til, skjermen tømmer. Lagres ikke.
- `int MatPerDag() const;` hvor mye bygda spiser per dag, og `int VedPerNatt() const;` hvor mye ved som brennes per vinternatt.

## Voksne figurer (24)
Kvinner: ida, ada (gammel), rosa, edda (gammel), liv, una, mira, freya, noor, signe, yara, astrid
Menn: bo, ned, tor, finn, sam, jo, leo, erik, kai, omar, nils, mateo

## Hvor langt dette er kommet (23. desember 2026)
- Arbeidet ble satt på pause før noen kode for vinter, mat, par, barn eller nye figurer var skrevet. Kopiene i `Saved/Sverm` er like koden på `main`, så begynn fra `main`.
- `GiJobb` og 150 plasser per vare ligger alt på `main`. Jobbpanelet som bruker dem, kommer på grenen `klikk-paa-folk`.
- «Bare i din egen mappe under Saved/Sverm» gjaldt den gamle arbeidsmåten. Nå jobber hver utvikler på sin egen gren.
- `Skjermbilder/figurer-na.png` viser de tolv figurene slik de er i dag, med alle stillingene.
