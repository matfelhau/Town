# Kontrakt mellom delene (norsk kode, engelsk spilltekst)

Spillet: 2D-pikselkunst i Unreal. Folk våkner i en skog og bygger en by. Regler i ren C++ (Kjerne/Bygd.h), bilder tegnet av Node-skript (Verktoy).

Rekkefølge, eierskap til filer og krav til hver oppgave står i [Utviklingsplan.md](Utviklingsplan.md).

## Faste rammer
- Hver oppgave har sin egen gren og pull request, og starter fra samlegrenen i utviklingsplanen.
- Ikke bruk Meshy eller andre bildetjenester. På PC-en finnes ikke Python; bruk Node og Bash.
- `Gardsspill/Saved/Sverm` på PC-en skal ikke slettes.
- Ikke kopier grafikk, navn eller figurer fra andre spill.
- Kommentarer på norsk, i samme tette stil som koden ellers. **All tekst i spillet er på engelsk**, også beskjeder, replikker, grunner, biomnavn og livshistorier som lages i `Kjerne/`. Skissene i idékontrollpanelet har norsk tekst, så oversett den.

## Nye regler (Bygd.h)
- `enum class Aarstid : int { Vaar, Sommer, Host, Vinter };`
- `constexpr int AARSDAGER = 3;` dager per årstid. Spillet starter dag 1 om våren, et år er 12 dager.
- `Aarstid Tid() const; int Aar() const; int DagerTilVinter() const;` (0 når det er vinter)
- `bool GiJobb(int id, Jobb j);` finnes allerede. `Rom()` er 150 per vare per lager.
- Folk får: `std::string figur;` (bildenavn, små bokstaver), `bool kvinne; bool gammel; int alder;` (dager), `int partner, mor, far;` (id eller -1), `bool barn;` `int kulde;` og `int sultet;`
- Innflyttere har figur = navnet i små bokstaver. Barn har figur `barn0` til `barn7`: partall er jenter, oddetall er gutter.
- Barn født i bygda beholder navnet sitt som voksne og får en voksen figur. Da er figuren ikke navnet i små bokstaver, så tegn alltid etter `figur`.
- `std::vector<Hendelse> hendelser;` med `struct Hendelse { enum Slag { Par, Fodt, Voksen, Kom, Dro, Vinter, Vaar, Kaldt, Sulten } slag; int folk; std::string navn; int x, y; };` Reglene legger til, skjermen tømmer. Lagres ikke.
- `figur` lagres aldri som tom tekst, for lagringen deles ved mellomrom.
- `int MatPerDag() const;` hvor mye bygda spiser per dag, og `int VedPerNatt() const;` hvor mye ved som brennes per vinternatt.

## Vinteren slik den er laget (R1)
- Alle tall som styrer vanskeligheten, ligger i `Kjerne/Tall.h` (`gard::tall`).
- `kulde` er kalde netter på rad, og `frost` er tikk uten varme i natt. `f.kald()` er sant i begge tilfeller; bruk den til å vise at noen fryser. `sultet` er tikk helt uten metthet, og går ett ned per tikk når personen har spist.
- `Ting::varme` er over 0 når det brenner ved i huset eller bålet.
- `Vinter` og `Vaar` har `folk` lik -1 og stedet til bålet. `Dro` har navn og sted, men personen finnes ikke lenger.
- `VedPerNatt()` er det høyeste som kan gå med, også når det ikke er vinter. `MatPerDag()` er en vanlig dag uten kulde.
- Årstidene kom i `GARD3`. Et nytt felt tas med i `Alt` bak `if (versjon >= N)`, og `VERSJON` økes. `GARD2` begynner året om våren den dagen den lastes.

## Familiene slik de er laget (R3)
- Familiene kom i `GARD4`. `int maalnr` sier hvor langt spilleren er kommet i målene; reglene bare lagrer det.
- `Hjem(f)` gir huset til familien, eller -1. `f.kjent` er hvor godt to kjenner hverandre, og bare den med lavest id har det.
- `Grunn::Leker` er grunnen til barn uten plan. Den skal ikke ha noen boble på skjermen.
- `Hendelse::Par` har id-en til den ene; den andre er `partner`. Drar en forelder med barn, kommer det en `Dro` for hver av dem.
- `GiJobb` og `GiOppgave` gir `false` for barn. `Ada` og `Edda` er de eneste gamle, og blir ikke foreldre.

## Det store kartet slik det er laget (B2)
- Lagringen er `GARD5`, og alle merker fra `GARD2` kan lastes. Gamle bygder er ren skog.
- `NyVerden(fro)` starter på 144 x 102 ruter, `NyDal(fro)` på det lille. `BiomPaa(x, y)` gir biomet, og `vad` er 1 på vadesteder, der `vann` er 0. Man kan ikke bygge på vadesteder.
- `Kjent(x, y)` sier om noen har sett ruten. Den er sann for hele kartet til U2 er inne. Tegn og klikk bare på det som er kjent.

## Voksne figurer (24)
Kvinner: ida, ada (gammel), rosa, edda (gammel), liv, una, mira, freya, noor, signe, yara, astrid
Menn: bo, ned, tor, finn, sam, jo, leo, erik, kai, omar, nils, mateo
