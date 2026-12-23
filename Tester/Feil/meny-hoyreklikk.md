# Høyreklikk fjerner jorder mens menyen er åpen

Når menyen er åpen (Esc), virker høyreklikk fortsatt på verden bak den. Et jorde eller en byggeplass under musen blir fjernet uten at spilleren ser det.

**Gjenskap**
1. Legg ut et jorde.
2. Trykk Esc så menyen vises.
3. Høyreklikk på jordet bak menyen. Jordet er borte.

**Forventet:** ingenting bak menyen kan endres.

**Årsak:** grenen for `RightMouseButton` i `ASkog::InputKey` (`Spill.cpp`) sjekker ikke `bMeny`.

**Prøvd:** med en ekstra prøve i selvtesten, som sender høyreklikket gjennom `InputKey`. Feiler på `main` (101429a) og på `klikk-paa-folk` (19a5f3d), som er slått sammen til samlegrenen. På `main` kunne man også dra folk mens menyen var åpen. Det er rettet i klikkingen.
