# «New forest» sletter bygda uten å spørre

«New forest» i menyen starter en ny skog med en gang, uten å spørre. Knappen ligger mellom «Continue» og «Save and quit», så det er lett å bomme. Neste gang spillet lagrer (ny dag eller avslutning), blir den gamle bygda skrevet over i `skogen.txt`, og da er den borte.

**Gjenskap**
1. Spill til du har en bygd.
2. Trykk Esc og klikk «New forest».
3. Avslutt. Den gamle bygda finnes ikke lenger.

**Forslag:** et ekstra klikk for å bekrefte («Sure? Your town will be gone»), eller behold den gamle filen som en kopi.

**Grunnlag:** lest i `ASkog::Knapp`, `NyttSpill` og `Lagre` i `Spill.cpp`. Ikke klikket gjennom i spillet.
