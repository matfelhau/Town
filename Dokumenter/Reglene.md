# Reglene i bygda

Dette er reglene på samlegrenen. Den kan ligge foran utgaven du har på PC-en. [Status](Status.md) viser hva som er pakket og prøvd i Unreal.

## Mat

Regn med **3 måltider per voksen per døgn**. Barn trenger i snitt halvparten. Kål, fisk og bær teller likt. Med 4 voksne og 2 barn trenger du dermed omtrent 15 matvarer om dagen. Folk har ulik appetitt, og kulde øker behovet.

Med full porsjon kan folk spise når de blir sultne. Med halv porsjon får voksne normalt ett måltid den ene dagen og to den neste. Barn får ett om dagen. Velger du å prioritere barna, kan de spise når de er sultne. De voksne fortsetter på halv porsjon, og det barna trenger i dag, holdes av.

Uten et eneste måltid blir sulten verre neste morgen hvis personen har vært helt tom i magen i minst en tredel av døgnet. Ett måltid hindrer forverring det døgnet. Det kan fortsatt ta tid å komme seg.

[Matbehov og barn](../Source/Gardsspill/Kjerne/Bygd.cpp#L114-L118) · [Hva som teller som mat](../Source/Gardsspill/Kjerne/Bygd.h#L310) · [Porsjoner](../Source/Gardsspill/Kjerne/Rasjon.cpp#L8-L31) · [Sultgrensen](../Source/Gardsspill/Kjerne/Livslop.h#L11-L14) · [Virkningen av sult](../Source/Gardsspill/Kjerne/Livslop.cpp#L24-L38)

## Ved og hus

Et nytt, lite tømmerhus har **2 senger**. Et ekstra rom gir 2 til. Et uskadd hus bruker normalt 12 ved per vinternatt, og rommet øker behovet med 3. Fire personer under samme tak trenger altså 15 ved mot 24 i to småhus. Bedre vegger sparer ved, mens trekk gjør huset dyrere å varme opp.

Eldre hus fra lagringer før utbygging ble mulig, kan ha 4 senger og bruke 16 ved før utbygging. Bålet bruker normalt 12 ved. Folk fyrer der de sover, så et tomt hus bruker ingen ved.

[Senger, vegger og ved](../Source/Gardsspill/Kjerne/Husbygg.h#L21-L25) · [Utbygging](../Source/Gardsspill/Kjerne/Husbygg.cpp#L18-L25) · [Gamle hus og bål](../Source/Gardsspill/Kjerne/Tall.h#L23-L25) · [Fyring](../Source/Gardsspill/Kjerne/Bygd.cpp#L937-L958)

## Vinter

Året varer **12 døgn**. Vår og sommer varer 3 døgn hver. En lengre vinter tar dager fra høsten. Tabellen gjelder et helt, lite tømmerhus uten ekstra rom, med folk der hele natten.

| Vinter | Høstdøgn | Vinterdøgn | Ved per natt | Ved for hele vinteren | Fisk per fangst om vinteren |
|---|---:|---:|---:|---:|---:|
| Rolig | 4 | 2 | 12 | 24 | 2 |
| Vanlig | 3 | 3 | 12 | 36 | 2 |
| Hard | 1 | 5 | 18 | 90 | 1 |

Om vinteren tar det også lengre tid å fiske. Den som fryser i minst halve natten, får en kald natt registrert. Dagen etter blir personen dobbelt så fort sulten og arbeider i halv fart.

[Året, kulden og fangsten](../Source/Gardsspill/Kjerne/Tall.h#L6-L41) · [Når vinteren begynner](../Source/Gardsspill/Kjerne/Bygd.h#L296-L303) · [Fiske](../Source/Gardsspill/Kjerne/Bygd.cpp#L515) · [Kald natt](../Source/Gardsspill/Kjerne/Bygd.cpp#L843-L849) · [Arbeidsfart](../Source/Gardsspill/Kjerne/Bygd.cpp#L724) · [Sult](../Source/Gardsspill/Kjerne/Bygd.cpp#L980)

## Par

To ledige voksne kan bli et par når de har **10 poeng** i kjennskap. En prat uten krangel gir 2 poeng, høyst én gang per dag. Å sove i samme hus gir 1 poeng i tillegg. Spillet sjekker slektskap, også blant dem som er døde eller har dratt. Kjennskapen øker ikke mens den ene regner den andre som uvenn eller fiende.

[Kjennskap](../Source/Gardsspill/Kjerne/Familie.h#L16-L17) · [Samtaler](../Source/Gardsspill/Kjerne/Dagligliv.cpp#L259) · [Samme tak](../Source/Gardsspill/Kjerne/Bygd.cpp#L889-L899) · [Hvem som kan bli par](../Source/Gardsspill/Kjerne/Bygd.cpp#L352-L360) · [Slektskap](../Source/Gardsspill/Kjerne/Familie.cpp#L70-L74)

## Barn

Et par trenger en ledig seng og minst **6 matvarer per person** på lager. Også folk på reise tar opp sengeplass. Ingen barn blir født om vinteren. Har noen dødd av sult, kulde, alder, feber eller sår samme morgen, hopper bygda også over fødsler.

Spillet sjekker alderen på barna som fortsatt er i bygda. Ingen av foreldrene kan ha et barn under 12 dager der. Er det et barn under 2 dager i bygda, må alle par vente. Når turen kommer til et par som oppfyller kravene, er sjansen for fødsel 35 %. Spillet begynner med et tilfeldig par og stopper ved første fødsel.

Barn kan leke når de er 4 dager gamle. Fra de er 14 dager gamle, kan de gå på skole eller hjelpe til med å dyrke, bære og sanke. En lærer har plass til 8 elever. Barna blir voksne når de er 24 dager gamle.

[Fødselsvilkår](../Source/Gardsspill/Kjerne/Familie.cpp#L77-L93) · [Aldersgrenser og sjanse](../Source/Gardsspill/Kjerne/Familie.h#L10-L17) · [Rekkefølge og senger](../Source/Gardsspill/Kjerne/Bygd.cpp#L902-L931) · [Skolealder](../Source/Gardsspill/Kjerne/Skole.h#L12-L18) · [Lett arbeid og skoleplass](../Source/Gardsspill/Kjerne/Skole.cpp#L38-L70)

## Sykdom

Etter det første året kan feber bryte ut om høsten. Hver høstmorgen er sjansen **20 %** hvis ingen er syke, minst 3 voksne er til stede og noen mangler immunitet. Kalde og sultne folk er mer utsatt. Etter at en person blir frisk, varer beskyttelsen i 12 dager.

Feber sprer seg blant annet mellom folk som sover i samme hus eller arbeider tett sammen. Hvile, varme, mat og stell i legehytta hjelper. En kritisk syk person holder sengen helt til feberen er over.

[Utbrudd og immunitet](../Source/Gardsspill/Kjerne/Sykdom.h#L8-L12) · [Årslengde](../Source/Gardsspill/Kjerne/Person.h#L24) · [Smitte og behandling](../Source/Gardsspill/Kjerne/Sykdom.cpp#L21-L45) · [Hvem som blir syk](../Source/Gardsspill/Kjerne/Sykdom.cpp#L62-L85) · [Voksne i bygda](../Source/Gardsspill/Kjerne/Tall.h#L29-L30) · [Legehytta](../Source/Gardsspill/Kjerne/Livsgang.cpp#L94-L119)

## Uvennskap

Folk kan ha ulikt syn på hverandre. Fra et nøytralt forhold blir den andre en uvenn ved **−40 poeng** og en fiende ved −75. Når følelsene snur, må tallet mer enn 15 poeng tilbake over grensen før forholdet skifter igjen.

Sult og kulde kan forsterke en feide. Er de to nær hverandre når spillet sjekker feiden om morgenen, er sjansen for slagsmål 8 % ved nag og 16 % ved hat eller fare. Det kan bli høyst ett slikt slagsmål i bygda per dag. Å holde dem atskilt hjelper. En feide settes på vent mens en av dem er på reise.

[Grensene for uvennskap](../Source/Gardsspill/Kjerne/Person.h#L34-L35) · [Når forholdet skifter](../Source/Gardsspill/Kjerne/Person.cpp#L254-L260) · [Risiko](../Source/Gardsspill/Kjerne/Feide.h#L14-L23) · [Feider i bygda](../Source/Gardsspill/Kjerne/Feide.cpp#L183-L239)

## Andre byer

På store kart har nabobyene egne innbyggere, matlagre og handelsfolk. Der regnes barn som voksne allerede etter **12 dager**. I din bygd tar det dobbelt så lang tid. En reiseflokk bruker minst én dag på turen, med 600 ruter som vanlig dagsreise.

En by som mangler mat eller bærer nag, kan kreve varer. Slike krav kan tidligst komme på dag 12, og bygda må ha minst 6 innbyggere. Fristen er 2 dager. Betaler du, vil den byen vente minst 12 dager før den krever noe på nytt.

[Nabobyer på kartet](../Source/Gardsspill/Kjerne/Naboskap.cpp#L33-L39) · [Alder, reiser og frister](../Source/Gardsspill/Kjerne/Nabo.h#L19-L37) · [Reisetid](../Source/Gardsspill/Kjerne/Nabo.cpp#L40-L43) · [Krav](../Source/Gardsspill/Kjerne/Nabo.cpp#L441-L455) · [Betaling](../Source/Gardsspill/Kjerne/Nabo.cpp#L515-L519)

## Angrep

Et ubetalt krav kan føre til at en flokk legger ut når fristen går ut. En kjent, fiendtlig by kan også sende folk uten forvarsel hvis det er mer enn **6 dager** siden siste nytt derfra. Det krever at tilliten er −30 eller lavere.

Når bygda blir varslet, tør flere å forsvare den. For en vanlig voksen som selv velger å slåss, synker kravet til mot fra 55 til 40. En angriper kan bære opptil 8 varer. Flokken snur blant annet når minst en tredel av angriperne har falt.

[Overraskelsesangrep](../Source/Gardsspill/Kjerne/Nabo.cpp#L448-L454) · [Når flokken drar](../Source/Gardsspill/Kjerne/Nabo.cpp#L471-L475) · [Varsling](../Source/Gardsspill/Kjerne/Slagene.cpp#L138-L154) · [Mot og bæreevne](../Source/Gardsspill/Kjerne/Herjing.h#L12-L24) · [Hvem som slåss](../Source/Gardsspill/Kjerne/Herjing.cpp#L195) · [Når de snur](../Source/Gardsspill/Kjerne/Herjing.cpp#L239-L252)

## Regler som venter

Folk kan allerede lære på jobb og få venner og uvenner. Egne valg av jobbbonuser, en samlet mening om byen og formelt eierskap til hus venter på å bli koblet til bygda. At en familie får sove sammen i et hus, betyr derfor ikke at den eier huset.

[Jobbbonuser](../Source/Gardsspill/Kjerne/Kunnen.h) · [Mening om byen](../Source/Gardsspill/Kjerne/Mening.h) · [Eierskap](../Source/Gardsspill/Kjerne/Eie.h) · [Oppgaver for å koble inn reglene](Codexoppgaver.md#L264-L276)
