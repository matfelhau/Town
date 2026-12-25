// Farger og småting som Spill.cpp, Flate.cpp og Verden.cpp deler
#pragma once

#include "Spill.h"

namespace tegning
{
inline double Slump(int32 A, int32 B) { const double N = FMath::Sin(A * 127.1 + B * 311.7) * 43758.5453; return N - FMath::FloorToDouble(N); }
inline FLinearColor Farge(uint32 F, float A = 1.0f) { return UPensel::Farge(F, A); }
inline FLinearColor Gang(const FLinearColor& A, const FLinearColor& B) { return FLinearColor(A.R * B.R, A.G * B.G, A.B * B.B, A.A * B.A); }
inline FLinearColor Klar(FLinearColor F, float A) { F.A = A; return F; }
constexpr uint32 Morkt = 0x18213f, Panelfarge = 0x2b3d68, Gull = 0xffc83d, Rodt = 0xf4554a, Gront = 0x3fbf7a, Blaatt = 0x3f9be8, Krem = 0xfff6dc;
inline const TCHAR* const Varefigur[] = {TEXT("i_0"), TEXT("i_1"), TEXT("i_2"), TEXT("i_3"), TEXT("i_4"), TEXT("i_jern"), TEXT("i_kull"), TEXT("i_krystall")};

// Gruppene har samme farge overalt. En gruppe uten jobber vises ikke
struct FGruppe { const TCHAR* Navn; const TCHAR* Mer; uint32 Farge; };
enum EGruppe : int32 { MATEN, MATERIALER, HANDVERK, TRYGGHET };
inline const FGruppe Grupper[] = {{TEXT("Food"), nullptr, 0x3fbf7a}, {TEXT("Materials"), nullptr, 0xe0833a}, {TEXT("Building"), TEXT("& crafts"), 0xc76bd0}, {TEXT("Safety"), TEXT("& travel"), 0x4da6ee}};
inline FString Gruppenavn(int32 G) { return Grupper[G].Mer ? FString(Grupper[G].Navn) + TEXT(" ") + Grupper[G].Mer : FString(Grupper[G].Navn); }
// Alle jobbene spilleren kan gi. En ny jobb er én linje her, og kommer da i jobbpanelet, i folkelisten og på portrettene
struct FYrke { gard::Jobb Jobb; int32 Gruppe; const TCHAR* Navn; const TCHAR* Ikon; double Skala; };
inline const FYrke Yrker[] =
{
	{gard::Jobb::Fiske, MATEN, TEXT("Fisher"), TEXT("r_stang"), 0.55},
	{gard::Jobb::Dyrk, MATEN, TEXT("Farmer"), TEXT("r_kanne"), 0.55},
	{gard::Jobb::Sank, MATEN, TEXT("Gatherer"), TEXT("r_kurv"), 0.55},
	{gard::Jobb::Hogg, MATERIALER, TEXT("Woodcutter"), TEXT("r_oks"), 0.55},
	{gard::Jobb::Gruve, MATERIALER, TEXT("Miner"), TEXT("r_hakke"), 0.55},
	{gard::Jobb::Skog, MATERIALER, TEXT("Forester"), TEXT("r_plante"), 0.55},
	{gard::Jobb::Baer, MATERIALER, TEXT("Courier"), TEXT("i_0"), 0.8},
	{gard::Jobb::Bygg, HANDVERK, TEXT("Builder"), TEXT("r_hammer"), 0.55},
	{gard::Jobb::Laerer, HANDVERK, TEXT("Teacher"), TEXT("r_bok"), 0.5},
	{gard::Jobb::Smi, HANDVERK, TEXT("Smith"), TEXT("r_hammer_jern"), 0.55},
	{gard::Jobb::Vakt, TRYGGHET, TEXT("Guard"), TEXT("r_spyd"), 0.55},
	{gard::Jobb::Lege, TRYGGHET, TEXT("Healer"), TEXT("u_krukker"), 0.6},
	{gard::Jobb::Utforsk, TRYGGHET, TEXT("Explorer"), TEXT("r_kikkert"), 0.55},
};
inline const FYrke* Yrke(gard::Jobb J) { for (const FYrke& Y : Yrker) if (Y.Jobb == J) return &Y; return nullptr; } // tomt for den som er ledig
// Hvor flink noen er i en jobb, i prosent. Læreren står ikke i evne
inline int32 Dyktig(const gard::Folk& F, gard::Jobb J) { return J < gard::Jobb::Antall ? F.evne[static_cast<int32>(J)] : gard::skole::Laererevne(F.person, F.skolegang, F.gammel || F.alder >= gard::familie::ALDER_GAMMEL); }
inline const struct { uint32 operator[](int32 J) const { const FYrke* Y = Yrke(static_cast<gard::Jobb>(J)); return Y ? Grupper[Y->Gruppe].Farge : 0x6b7a9e; } } Jobbfarge; // fargen til gruppen jobben hører til
// Det folk trenger beskjed om når spilleren styrer behovene deres, og ordet på knappen
struct FNodord { const TCHAR *Hva, *Knapp; };
inline FNodord Nodord(gard::behov::Ordre O)
{
	using gard::behov::Ordre; return O == Ordre::Spis ? FNodord{TEXT("Hungry"), TEXT("Eat")} : O == Ordre::Sov ? FNodord{TEXT("Tired"), TEXT("Sleep")} : O == Ordre::Do ? FNodord{TEXT("Needs the toilet"), TEXT("Go")} : O == Ordre::Vask ? FNodord{TEXT("Dirty"), TEXT("Wash")} : O == Ordre::Prat ? FNodord{TEXT("Lonely"), TEXT("Talk")} : FNodord{TEXT("Bored"), TEXT("Relax")};
}
// Varene spilleren ser. En ny vare er én linje her og ett bilde i Varefigur, og vises når bygda har hatt den
struct FVareslag { gard::Vare Vare; int32 Gruppe; const TCHAR* Navn; };
// det som dyrkes, i rekkefølgen på panelet for jordet. Tallene står i Kjerne/Avling.h
struct FAvling { int32 Nr; const TCHAR *Navn, *Ikon, *Naar, *Hva; };
inline const FAvling Avlinger[] = {{gard::avling::KAAL, TEXT("Cabbage"), TEXT("v_kal"), TEXT("Spring to autumn"), TEXT("Ready in a day")}, {gard::avling::GULROT, TEXT("Carrots"), TEXT("v_gulrot"), TEXT("Spring, autumn"), TEXT("Ready fast")}, {gard::avling::POTET, TEXT("Potatoes"), TEXT("v_potet"), TEXT("Spring, summer"), TEXT("Need little water")}, {gard::avling::RUG, TEXT("Rye"), TEXT("v_rug"), TEXT("Spring only"), TEXT("Slow, but a big harvest")}};
inline const FAvling& Avlingen(int32 Nr) { for (const FAvling& A : Avlinger) if (A.Nr == Nr) return A; return Avlinger[0]; }
inline const FVareslag Varer[] = {{gard::FISK, MATEN, TEXT("Fish")}, {gard::KAAL, MATEN, TEXT("Crops")}, {gard::BAER, MATEN, TEXT("Berries")}, {gard::VED, MATERIALER, TEXT("Wood")}, {gard::STEIN, MATERIALER, TEXT("Stone")}, {gard::JERN, MATERIALER, TEXT("Iron")}, {gard::KULL, MATERIALER, TEXT("Coal")}, {gard::KRYSTALL, MATERIALER, TEXT("Crystals")}};
static_assert(UE_ARRAY_COUNT(Varer) == gard::VARER && UE_ARRAY_COUNT(Varefigur) == gard::VARER, "en vare mangler navn eller bilde");

// Byggemenyen. En ny bygning er én linje i Byggverk, og en fane vises når den har minst én bygning. Prisen kommer fra Bygd::Pris
struct FByggfane { const TCHAR* Navn; const TCHAR* Ikon; uint32 Farge; };
enum EByggfane : int32 { BOLIGER, MATBYGG, LAGRE, VERKSTEDER, VAKTBYGG };
inline const FByggfane Byggfaner[] = {{TEXT("Homes"), TEXT("hus"), 0xf0786a}, {TEXT("Food"), TEXT("v_kal"), 0x3fbf7a}, {TEXT("Storage"), TEXT("lager"), 0xe0833a}, {TEXT("Crafts"), TEXT("ambolt"), 0xc76bd0}, {TEXT("Safety"), TEXT("skjold"), 0x4da6ee}};
struct FByggverk { gard::Slag Slag; int32 Fane; const TCHAR* Navn; const TCHAR* Ikon; const TCHAR* Nytte; }; // uten ikon tegnes et jorde
inline const FByggverk Byggverk[] =
{
	{gard::Slag::Hus, BOLIGER, TEXT("House"), TEXT("hus"), TEXT("Beds for a family, warm in winter")},
	{gard::Slag::Skole, BOLIGER, TEXT("School"), TEXT("skole"), TEXT("Children learn here with a teacher")},
	{gard::Slag::Kro, BOLIGER, TEXT("Inn"), TEXT("kro"), TEXT("Food, company and travellers' tales")},
	{gard::Slag::Aaker, MATBYGG, TEXT("Field"), nullptr, TEXT("Six plots of crops. Needs a farmer")},
	{gard::Slag::Sankerhytte, MATBYGG, TEXT("Gatherer's Hut"), TEXT("sankerhytte"), TEXT("Berries from thick forest nearby")},
	{gard::Slag::Brygge, MATBYGG, TEXT("Dock"), TEXT("fiskekasse"), TEXT("Fishing and trading boats. At the shore")},
	{gard::Slag::Lager, LAGRE, TEXT("Storage"), TEXT("lager"), TEXT("Room for 150 more of every good")},
	{gard::Slag::Skogvokterhytte, LAGRE, TEXT("Forester's Hut"), TEXT("skogvokterhytte"), TEXT("Fells old trees and plants new ones")},
	{gard::Slag::Gruvehus, VERKSTEDER, TEXT("Mine"), TEXT("gruveinngang"), TEXT("Stone, iron, coal and crystals. Near rocks")},
	{gard::Slag::Smie, VERKSTEDER, TEXT("Smithy"), TEXT("smie"), TEXT("Turns iron and wood into good tools")},
	{gard::Slag::Vakttaarn, VAKTBYGG, TEXT("Watchtower"), TEXT("taarn"), TEXT("A guard up here sees wolves in time")},
	{gard::Slag::Legehytte, VAKTBYGG, TEXT("Healer's Hut"), TEXT("legehytte"), TEXT("Four beds where wounds heal faster")},
	{gard::Slag::Fakkel, VAKTBYGG, TEXT("Torch"), TEXT("fakkel"), TEXT("Wolves shun light. Burns 1 wood a night")},
};
inline const FByggverk* Verket(gard::Slag S) { for (const FByggverk& B : Byggverk) if (B.Slag == S) return &B; return nullptr; }
inline const TCHAR* Byggbilde(gard::Slag S) { const FByggverk* B = Verket(S); return B && B->Ikon ? B->Ikon : TEXT("lager"); }
inline FVector2D Byggmaal(gard::Slag S) { return S == gard::Slag::Smie ? FVector2D(80, 142) : S == gard::Slag::Brygge ? FVector2D(48, 96) : S == gard::Slag::Vakttaarn ? FVector2D(46, 166) : S == gard::Slag::Skole || S == gard::Slag::Kro ? FVector2D(90, 160) : FVector2D(52, 100); } // hvor langt en arbeidsplass rekker til hver side og opp fra foten
constexpr int32 KALDT = gard::VARER, FROST = KALDT + 1, HJERTE = KALDT + 2; // ikoner i boblene ved siden av varene
inline const TCHAR* Biomfunn[] = {TEXT("a deep forest"), TEXT("a wide meadow"), TEXT("rocky mountains"), TEXT("a misty bog"), TEXT("a leafy wood"), TEXT("the coast"), TEXT("the frozen tundra"), TEXT("a flower grove"), TEXT("a red canyon"), TEXT("the ashlands"), TEXT("a giant forest"), TEXT("a wide desert"), TEXT("a tropical rainforest"), TEXT("the hot springs"), TEXT("the salt flats")}; // samme rekkefølge som Biom
static_assert(UE_ARRAY_COUNT(Biomfunn) == gard::ALLE_BIOMER);
constexpr double Startlengde = 15.0;
// Tiden på dagen, uansett hvor lang dagen er: 0 om morgenen, 1400 når natten kommer og 1800 når den er over
inline double Klokke(double Tikk) { const double T = FMath::Fmod(Tikk, static_cast<double>(gard::DOGN)); return T < gard::NATT ? T * 1400.0 / gard::NATT : 1400.0 + (T - gard::NATT) * 400.0 / (gard::DOGN - gard::NATT); }
}
