# Engelsk tekst i spillet

Jeg gikk gjennom alle 1 899 linjene fra `node Tester/spilltekst.js` mot `Dokumenter/Sprak.md`. Filene under ligger i `Source/Gardsspill/`. De første forslagene gjelder mål som kan være umulige å følge, alvorlige hendelser og valg med konsekvenser. Flere av dem står også på ventelisten i Sprak.md.

«Lengre» betyr flere tegn i minst én variant. Navn må også prøves med lange verdier. Tegnbredde er ikke målt. Lagrede nøkler, testdata og egennavn er utelatt fra rettelisten.

| Sted | Nå | Forslag | Plass | Hvorfor |
| --- | --- | --- | --- | --- |
| Flate.cpp:207,209,211,212 | Click Bo / Click Ned / click Ida / let Ada fish | Click %s / Click %s / click %s / let %s fish | Lengre | Bruk navnet til en tilgjengelig voksen. Navnet kan bli lengre. Bruk «someone» når det ikke finnes en aktuell person |
| Flate.cpp:177 | froze last night | was cold last night | Lengre | Kulde kan leses som dødsfall. Bruk «were cold last night» i flertall |
| Meny.cpp:296 | Go back to this? What happened since is lost. | Load this save? Later progress will be lost | – | Gjør konsekvensen tydelig før valget |
| Kjerne/Byskjerm.cpp:87 | Keep one kind of goods to ask for | Ask for something you aren't sending | Lengre | Vises når varen allerede er med i tilbudet |
| Flate.cpp:216 | Grow into a town | Grow to 12 people | Lengre | Oppgi måltallet fra regelen |
| Hytteflate.cpp:45 | Full. Give someone the job Courier | Full. Assign a courier | – | Kortere beskjed om hva som løser problemet |
| Tegnehjelp.h:51 | Room for 150 more of every good | Stores 150 more of each kind | – | Kapasiteten gjelder hver vare for seg |
| Meny.cpp:299 | Damaged. This file can't be opened | This save is damaged and can't be opened | Lengre | Samme ord som i feilmeldingen |
| Meny.cpp:237 | Could not save! Click again to leave anyway | Could not save. Click again to leave anyway | – | Rolig beskjed |
| Meny.cpp:276 | Save by itself | Autosave | – | Bruk ordet fra lagringslisten |
| Kjerne/Sykdom.cpp:117 | Rest, a doctor and herbs can still help! | Rest, a doctor and herbs can still help | – | Fjern utrop ved livsfare |
| Kjerne/Nabo.cpp:653 | are here! | are here | – | Samme ved angrep |
| Kjerne/Krigsfolk.cpp:265 | died of the wounds | died of their wounds | Lengre | Vis hvem det gjelder |
| Kjerne/Person.cpp:378 | Walks faster, and good at fishing and foraging | Walks faster and is good at fishing and gathering | Lengre | Mangler verb. Følg Gatherer |
| Kjerne/Person.cpp:378 | Carries more, and good at heavy work, but eats more | Carries more and is good at heavy work but eats more | Lengre | Mangler verb |
| Kjerne/Sykdom.cpp:109 | Sick stay home / Sick keep working | The sick rest / The sick work | – | Gjør det tydelig hvem valget gjelder |
| Folkeflate.cpp:201 | Click a face to change the job | Click a face to change their job | Lengre | Knytt jobben til personen |
| Byggflate.cpp:52 | right click to cancel | right-click to cancel | – | Bindestrek i verbet |
| Flate.cpp:22 | under 1 | less than 1 | Lengre | Samme formulering som i panelet |
| Flate.cpp:208,211 | Build a Field / Place a House | Build a field / Build a house | – | Liten forbokstav og samme verb |
| Tegnehjelp.h:50,52 | Gatherer's Hut / Forester's Hut | Gatherer's hut / Forester's hut | – | Som i Arbeidsplass.cpp |
| Utvikler.cpp:25,54,286 | Vegetables / Old person / squares | Cabbage / Elder / tiles | – | Ordlisten gjelder også testpanelet |
| Utvikler.cpp:58,71 | Nobody here fits / knows nobody | No one here fits / knows no one | – | Bruk «no one» |
