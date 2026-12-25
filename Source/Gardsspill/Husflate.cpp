// Et hus man har klikket på. Panelet viser først hvem som bor der. Bak en knapp ligger utbyggingen, vegger, farger og pynt, og da kommer det stiplede felt rundt huset der det kan bygges ut. Reglene ligger i Kjerne/Husbygg.h
#include "Tegnehjelp.h"
#include "Husvalg.h"

using namespace gard;
using namespace tegning;
using husbygg::Del;

namespace
{
constexpr double HUSB = 212.0, HUSTOPP = 42.0, HUSRADH = 44.0, HUSFELT = 3 * HUSRADH + 8.0, FANEH = 36.0, LINJEH = 24.0, KNAPPH = 20.0; // bredden, overskriften, en rad, plass til tre av dem, fanene, linjen under og knappene
constexpr double HUSH = HUSTOPP + HUSFELT + 6.0 + FANEH + LINJEH + KNAPPH + 8.0;
constexpr double BORH = 32.0, BORANSIKT = 26.0, TOMTH = 40.0, ARBEIDH = 24.0; constexpr int32 BORLISTE = 6; // siden med beboerne: en rad, ansiktet, teksten i et tomt hus, og linjen med arbeidet. Bor det flere enn BORLISTE der, står de to og to
constexpr int32 EN_DAG = 450000; // arbeidet en vanlig person gjør på en hel dag, se Husbygg.h
constexpr uint32 Takene[] = {0xc8452f, 0x4f7fb8, 0x4f9a55, 0xe0b040, 0x8f62b8, 0xe08aa8, 0x96603a}, Dorene[] = {0x3f8f7a, 0xb8402f, 0xe0b040, 0x8f62b8, 0x4a78b8, 0xe8e8e0, 0x7a4c34};
const TCHAR* const Taknavn[] = {TEXT("Red roof"), TEXT("Blue roof"), TEXT("Green roof"), TEXT("Yellow roof"), TEXT("Purple roof"), TEXT("Pink roof"), TEXT("Brown roof")};
const TCHAR* const Dornavn[] = {TEXT("Green door"), TEXT("Red door"), TEXT("Yellow door"), TEXT("Purple door"), TEXT("Blue door"), TEXT("White door"), TEXT("Brown door")};
const TCHAR* const Pyntnavn[] = {TEXT("Flowers"), TEXT("Pennants"), TEXT("Lantern"), TEXT("Mirror the house")};
static_assert(UE_ARRAY_COUNT(Takene) == static_cast<int32>(husbygg::Tak::Antall) && UE_ARRAY_COUNT(Dorene) == static_cast<int32>(husbygg::Dor::Antall), "en farge mangler");
bool Rommet(Del D) { return D == Del::RomHoyre || D == Del::RomVenstre; }
}

// ------------------------------------------------ det eneste stedet panelet henter og endrer huset
bool ASkog::Husdata(int32 Id, FHusdata& Ut) const
{
	const auto I = Bygd.ting.find(Id); if (I == Bygd.ting.end() || I->second.slag != Slag::Hus) return false;
	const Ting& T = I->second; Ut.Hus = Bygd.Huset(Id); Ut.Varene[0] = T.varer[VED]; Ut.Varene[1] = T.varer[STEIN]; Ut.Grunn = {T.x, T.y, T.b, T.h};
	if (Husromid != Id || !(Husromhus == Ut.Hus) || FMath::Abs(Tid - Husromtid) > 0.3) { Husromid = Id; Husromhus = Ut.Hus; Husromtid = Tid; Husrommet[0] = Bygd.HindringUt(Id, Del::RomHoyre); Husrommet[1] = Bygd.HindringUt(Id, Del::RomVenstre); }
	Ut.bHoyre = Husrommet[0] == husbygg::Feil::Ingen; Ut.bVenstre = Husrommet[1] == husbygg::Feil::Ingen; Ut.bStenger = Husrommet[0] == husbygg::Feil::Stenger || Husrommet[1] == husbygg::Feil::Stenger; return true;
}
bool ASkog::Husarbeid(int32 Id, Del D) { return !Folkets(selvstyre::Omraade::Bygging) && (D == Del::Ingen ? Bygd.StansUt(Id) : Bygd.ByggUt(Id, D)); } // Ingen avbryter det som er i gang
void ASkog::Husutseende(int32 Id, const husbygg::Hus& H) { Bygd.Stell(Id, H.tak, H.dor, H.pynt, H.speilvendt); }

// ------------------------------------------------ husene i verden
FVector2D ASkog::Husfot(const Ting& T) const { const husbygg::Hus& H = Bygd.Huset(T.id); return FVector2D(T.x + (H.venstre || H.bygger == Del::RomVenstre ? husbygg::ROM_B : 0) + husbygg::HUS_B * 0.5, T.y + T.h) * R - FVector2D(0, 4); }
bool ASkog::Ihus(const Ting& T, FVector2D Sted) const
{
	const husbygg::Hus& H = Bygd.Huset(T.id); const FVector2D D = Sted - Husfot(T); if (D.Y > 4.0) return false;
	return (FMath::Abs(D.X) < 73.0 && D.Y > -FHusbilde::Hoyde(Husvalg::Valget(H), T.id) * HS) || ((D.X > 0.0 ? H.hoyre || H.bygger == Del::RomHoyre : H.venstre || H.bygger == Del::RomVenstre) && FMath::Abs(D.X) < 144.0 && D.Y > -96.0 * HS);
}
int32 ASkog::BoligUnder(FVector2D Skjerm) const
{
	const FVector2D V = TilVerden(Skjerm); int32 Best = 0, Fremst = -1; for (const int Id : Bygd.Alle(Slag::Hus)) if (const Ting& T = Bygd.ting.at(Id); T.y + T.h > Fremst && Ihus(T, V)) { Fremst = T.y + T.h; Best = Id; } return Best;
}
// Kroa: ilden brenner og vinduene lyser så lenge noen sitter der. Toppen av pipa er PIPE i Verktoy/kro.js
void ASkog::TegnKro(const Ting& T, bool bV, FVector2D Fot, const FLinearColor& Lyset)
{
	FStil S; S.Skala = FVector2D(HS, HS); S.Tone = Lyset; P->Figur(TEXT("kro"), bV, Fot, S); const FHusliv* L = Husliv.Find(T.id); if (!L || L->Ild < 0.02) return;
	FHusbilde::FNaa N; N.Fot = Fot; N.Id = T.id; N.Lys = Lyset; N.Tid = Tid; N.Sno = Sno; N.Ild = L->Ild; N.bGrovt = Zoom / Flateskala() < 0.9; Husene.Pipe(*P, N, Fot + FVector2D(35.0, -154.0) * HS);
	S.Tone = FLinearColor(1, 1, 1, static_cast<float>(L->Vaken * (0.9 + 0.06 * FMath::Sin(Tid * 6.1 + T.id) + 0.04 * FMath::Sin(Tid * 13.7)))); P->Figur(TEXT("kro_lys"), Fot, S);
}

// Hva som skjer inne i husene: om det brenner i ovnen, og om noen nettopp har kommet inn og har et lys tent. Begge deler kommer og går gradvis
void ASkog::Folgehus(double Dt)
{
	TMap<int32, int32> Inne; for (const Folk& F : Bygd.folk) if (F.plan.gjor == Gjor::Sov && F.bane.empty() && !F.steg) ++Inne.FindOrAdd(F.plan.maal);
	for (auto It = Husliv.CreateIterator(); It; ++It) if (!Bygd.ting.count(It.Key())) It.RemoveCurrent();
	for (const int Id : Bygd.Alle(Slag::Hus))
	{
		const int32* Q = Inne.Find(Id); const int32 N = Q ? *Q : 0; const bool bIld = Bygd.ting.at(Id).varme > 0, bNy = !Husliv.Contains(Id); FHusliv& L = Husliv.FindOrAdd(Id);
		if (N > L.Inne || Bygd.tikk < L.Kom) L.Kom = Bygd.tikk; L.Inne = N; const bool bVaken = N > 0 && Bygd.tikk - L.Kom < 90 + static_cast<int32>(240.0 * Slump(Id, 266)); // et par timer på klokka, og så slukkes lyset
		if (bNy) { L.Ild = bIld; L.Vaken = bVaken; } else { L.Ild = FMath::Clamp(L.Ild + (bIld ? Dt * 0.5 : -Dt * 0.2), 0.0, 1.0); L.Vaken = FMath::Clamp(L.Vaken + (bVaken ? Dt * 2.0 : -Dt * 3.0), 0.0, 1.0); }
	}
	for (const int Id : Bygd.Alle(Slag::Kro)) { const double Vei = Bygd.Kroa(Id) > 0 ? 1.0 : -1.0; FHusliv& L = Husliv.FindOrAdd(Id); L.Ild = FMath::Clamp(L.Ild + Vei * Dt * 0.4, 0.0, 1.0); L.Vaken = FMath::Clamp(L.Vaken + Vei * Dt * 2.0, 0.0, 1.0); }
}
void ASkog::Tegnhus(const Ting& T, const FLinearColor& Lyset)
{
	if (const FIntVector Teller(Bygd.Dag(), static_cast<int32>(Bygd.folk.size()), static_cast<int32>(Bygd.Alle(Slag::Hus).size())); Teller != Beboddnaa)
	{
		// de som ikke har familie, tar en ledig seng hvor som helst. Finnes det noen av dem, brenner lykta ved alle husene
		Beboddnaa = Teller; Bebodd.Reset(); bool bLose = false; for (const Folk& F : Bygd.folk) { const int32 Hj = Bygd.Hjem(F); if (Hj < 0) bLose = true; else Bebodd.Add(Hj); } if (bLose) for (const int Id : Bygd.Alle(Slag::Hus)) Bebodd.Add(Id);
	}
	const husbygg::Hus& H = Bygd.Huset(T.id); FHusbilde::FNaa N; N.Fot = Husfot(T) + FVector2D(0, 2); N.Id = T.id; N.Lys = Lyset; N.Tid = Tid; N.Klokke = Klokke(Bygd.tikk); N.Sno = Sno; N.bBebodd = Bebodd.Contains(T.id); N.bGrovt = Zoom < 0.8; N.Trinn = Bytrinnet.Huset(Bygd, T.id);
	if (const FHusliv* L = Husliv.Find(T.id)) { N.Ild = L->Ild; N.Vaken = L->Vaken; }
	if (Slaget) for (const herjing::Hus& A : Slaget->hus) if (A.id == T.id) { if (A.nede) { FStil K; K.Tone = Lyset; P->Figur(TEXT("branntomt"), Sno > 0.5, Husfot(T), K); return; } N.Brann = FKrigsbilde::Brann(A); N.bBrutt = A.brutt; }
	N.bValgt = (Apent == EPanel::Hus && Husid == T.id) || (Peketing == T.id && Peketing); Husvalg::Arbeidet(H, N); Husene.Tegn(*P, Husvalg::Valget(H), N);
}

// ------------------------------------------------ hva som vises, og hvor
bool ASkog::Huset(FHusdata& Ut) const { return Apent == EPanel::Hus && Husdata(Husid, Ut); }
ASkog::FBoks ASkog::Husboks() const
{
	double Hoyde = HUSH; if (FHusdata D; !bHusbygg && Husdata(Husid, D)) Hoyde = HUSTOPP + Husbunn(D) + KNAPPH + 8.0; return {FVector2D(Flatebredde() - MARG - HUSB, MARG + DAGH + 8.0), FVector2D(HUSB, Hoyde)};
}
// Å spørre om hjemmet er tungt, så det gjøres to ganger i sekundet
void ASkog::Folgebor()
{
	if (Husborid == Husid && Tid - Hussett <= 0.5 && Tid >= Hussett) return;
	Husborid = Husid; Hussett = Tid; Husbor.Reset(); Husgjester.Reset(); TArray<int32> Barna;
	for (const Folk& F : Bygd.folk) if (const int32 Hj = Bygd.Hjem(F); Hj == Husid) (F.barn ? Barna : Husbor).Add(F.id); else if (Hj < 0 && F.plan.gjor == Gjor::Sov && F.plan.maal == Husid) Husgjester.Add(F.id);
	Husbor.Append(Barna); // de voksne først
}
ASkog::FBoks ASkog::Husbeboer(int32 I) const
{
	const FVector2D A = Husboks().Sted + FVector2D(8.0, HUSTOPP); const double Br = HUSB - 16.0; if (Husbor.Num() + Husgjester.Num() <= BORLISTE) return {A + FVector2D(0, I * BORH), FVector2D(Br, BORH - 2.0)};
	return {A + FVector2D(I % 2 * (Br + 3.0) * 0.5, I / 2 * BORH), FVector2D((Br - 3.0) * 0.5, BORH - 2.0)};
}
double ASkog::Husbunn(const FHusdata& D) const
{
	const int32 N = Husbor.Num() + Husgjester.Num(); return (N ? (N <= BORLISTE ? N : (N + 1) / 2) * BORH : TOMTH) + (D.Hus.bygger != Del::Ingen ? ARBEIDH : 0.0) + 4.0;
}
bool ASkog::HuspanelUnder(FVector2D Skjerm) const { FHusdata D; return Huset(D) && Husboks().Har(TilFlate(Skjerm)); }

TArray<ASkog::FHusrad> ASkog::Husrader(const FHusdata& D) const
{
	TArray<FHusrad> Ut; const husbygg::Hus& H = D.Hus; if (H.bygger != Del::Ingen || Husfane > HUSVEGGER) return Ut;
	const auto Rad = [&](Del Q, const FString& Gir, bool bKan) { FHusrad N{Q, FString(UTF8_TO_TCHAR(husbygg::Tekst(Q))), Gir, bKan, TEXT("hus"), 0.22, husbygg::Koster(H, Q), Farge(0x8ff0b4)}; if (Q == Del::Reparasjon) { N.Bilde = TEXT("r_hammer"); N.Skala = 0.9; N.Tone = Farge(Gull); } else if (Q == Del::Stein) { N.Bilde = TEXT("i_1"); N.Skala = 1.3; } return N; };
	const auto Kan = [&](Del Q) { return husbygg::Hindring(H, Q) == husbygg::Feil::Ingen; };
	if (Husfane == HUSVEGGER)
	{
		const auto Veg = [&](Del Q, husbygg::Vegg V, const TCHAR* Ord) { if (Kan(Q)) { husbygg::Hus Ny = H; Ny.vegg = V; const int32 Spart = Bygd.Vinterved(husbygg::VedPerNatt(H)) - Bygd.Vinterved(husbygg::VedPerNatt(Ny)); Ut.Add(Rad(Q, Spart > 0 ? FString::Printf(TEXT("Saves %d wood a night"), Spart) : FString(Ord), true)); } };
		Veg(Del::Puss, husbygg::Vegg::Puss, TEXT("Wears more slowly")); Veg(Del::Stein, husbygg::Vegg::Stein, TEXT("Lasts the longest")); return Ut;
	}
	if (Kan(Del::Reparasjon)) Ut.Add(Rad(Del::Reparasjon, husbygg::Standen(H) == husbygg::Stand::Lekk ? TEXT("The roof leaks") : TEXT("The house is worn"), true));
	const bool bHoyre = Kan(Del::RomHoyre) && D.bHoyre, bVenstre = Kan(Del::RomVenstre) && D.bVenstre;
	if (Kan(Del::RomHoyre) || Kan(Del::RomVenstre)) Ut.Add(Rad(bVenstre && (!bHoyre || Husdel == Del::RomVenstre) ? Del::RomVenstre : Del::RomHoyre, bHoyre || bVenstre ? FString::Printf(TEXT("+%d beds"), husbygg::SENGER_ROM) : FString(D.bStenger ? TEXT("It would block the way") : TEXT("No space beside it")), bHoyre || bVenstre));
	if (Kan(Del::Etasje)) Ut.Add(Rad(Del::Etasje, FString::Printf(TEXT("+%d beds"), husbygg::SENGER_ETASJE), true));
	return Ut;
}
Del ASkog::Husvalgt(const FHusdata& D) const // det knappen nederst bygger: det man har valgt, eller det første som går an
{
	const TArray<FHusrad> Rd = Husrader(D); for (const FHusrad& Q : Rd) if (Q.bKan && Q.Slag == Husdel) return Husdel;
	for (const FHusrad& Q : Rd) if (Q.bKan) return Q.Slag; return Del::Ingen;
}

// Alt man kan klikke på i panelet. Tegningen, musa og selvtesten bruker den samme listen
TArray<ASkog::FHusknapp> ASkog::Husknapper(const FHusdata& D) const
{
	TArray<FHusknapp> Ut; const FVector2D H = Husboks().Sted + FVector2D(8.0, HUSTOPP); const double Br = HUSB - 16.0; Ut.Add({HUSLUKK, Kryss(Husboks())});
	if (!bHusbygg) { for (int32 I = 0; I < Husbor.Num() + Husgjester.Num(); ++I) Ut.Add({HUSBEBOER + I, Husbeboer(I)}); Ut.Add({HUSENDRE, {H + FVector2D(0, Husbunn(D)), FVector2D(Br, KNAPPH)}}); return Ut; }
	Ut.Add({HUSTILBAKE, {Husboks().Sted + FVector2D(7.0, 5.0), FVector2D(18.0, 18.0)}});
	const TArray<FHusrad> Rd = Husrader(D); for (int32 I = 0; I < Rd.Num(); ++I) if (Rd[I].bKan) Ut.Add({HUSRAD + I, {H + FVector2D(0, I * (HUSRADH + 4.0)), FVector2D(Br, HUSRADH)}});
	if (Husfane == HUSTAK) { for (int32 I = 0; I < FHusbilde::TAK; ++I) Ut.Add({HUSTAKET + I, {H + FVector2D(I * 28.0, 16.0), FVector2D(26.0, 30.0)}}); for (int32 I = 0; I < FHusbilde::DORER; ++I) Ut.Add({HUSDOREN + I, {H + FVector2D(I * 28.0, 74.0), FVector2D(26.0, 30.0)}}); }
	if (Husfane == HUSPYNT) for (int32 I = 0; I < 4; ++I) Ut.Add({HUSPYNTEN + I, {H + FVector2D(0, I * 26.0), FVector2D(Br, 22.0)}});
	for (int32 I = 0; I < 3; ++I) Ut.Add({HUSFANEN + HUSVEGGER + I, {H + FVector2D(I * (Br + 4.0) / 3.0, HUSFELT + 6.0), FVector2D((Br - 8.0) / 3.0, FANEH)}});
	const double Y = HUSFELT + 6.0 + FANEH + LINJEH; if (D.Hus.bygger != Del::Ingen || Husvalgt(D) != Del::Ingen) Ut.Add({HUSBYGG, {H + FVector2D(0, Y), FVector2D(Br, KNAPPH)}});
	return Ut;
}
int32 ASkog::HusUnder(FVector2D Skjerm) const { FHusdata D; if (Huset(D)) for (const FHusknapp& K : Husknapper(D)) if (K.Boks.Har(TilFlate(Skjerm))) return K.Nr; return -1; }

// Feltet på bakken eller over taket. Tomt når delen ikke kan bygges nå
ASkog::FBoks ASkog::Husfelt(const FHusdata& D, Del Q) const
{
	if (!bHusbygg || Husfane != 0 || D.Hus.bygger != Del::Ingen || husbygg::Hindring(D.Hus, Q) != husbygg::Feil::Ingen || (Q == Del::RomHoyre && !D.bHoyre) || (Q == Del::RomVenstre && !D.bVenstre)) return {};
	const husbygg::Rute G = D.Grunn, F = husbygg::Plass(D.Hus, Q, G.x, G.y); FVector2D A(F.x, F.y), B(F.x + F.b, F.y + F.h);
	if (Q == Del::Etasje) { const double Midt = G.x + D.Hus.venstre * husbygg::ROM_B + husbygg::HUS_B * 0.5, Monet = G.y + G.h - 138.0 * HS / R; A = FVector2D(Midt - 2.0, Monet - 1.8); B = FVector2D(Midt + 2.0, Monet - 0.1); } else if (!Rommet(Q)) return {};
	const FVector2D Fra = FraVerden(A * R); return {Fra, FraVerden(B * R) - Fra};
}
Del ASkog::HusfeltUnder(FVector2D Skjerm) const
{
	FHusdata D; if (!Huset(D) || PaaFlate(Skjerm)) return Del::Ingen;
	for (const Del Q : {Del::RomHoyre, Del::RomVenstre, Del::Etasje}) if (Husfelt(D, Q).Har(TilFlate(Skjerm))) return Q; return Del::Ingen;
}

// ------------------------------------------------ klikk
bool ASkog::Apnehus(FVector2D Skjerm)
{
	const FIntPoint Q = Maalrute(Skjerm); const Ting* T = Bygd.Paa(Q.X, Q.Y); FHusdata D; if (!T || (Apent == EPanel::Hus && Husid == T->id) || !Husdata(T->id, D)) return false;
	Husid = T->id; Husdel = Del::Ingen; Husfane = 0; bHusbygg = false; Husborid = 0; Folgebor(); Apne(EPanel::Hus);
	const double Over = FraVerden(FVector2D(D.Grunn.x + D.Grunn.b + husbygg::ROM_B, 0) * R).X + 8.0 - Husboks().Sted.X; if (Over > 0.0) { Folges = 0; Kameramal.X += Over * Flateskala() / Zoom; } // huset skal ikke gjemme seg bak panelet
	return true;
}
void ASkog::Husklikk(int32 Nr)
{
	FHusdata D; if (!Huset(D)) return; husbygg::Hus Ny = D.Hus;
	if (Nr == HUSLUKK) { Apne(EPanel::Ingen); return; }
	if (Nr == HUSENDRE || Nr == HUSTILBAKE) { bHusbygg = Nr == HUSENDRE; Husdel = Del::Ingen; Husfane = 0; Lyd->Spill(ELyd::Klikk); return; }
	if (Nr >= HUSBEBOER) { const int32 I = Nr - HUSBEBOER; const int32 Id = I < Husbor.Num() ? Husbor[I] : Husgjester.IsValidIndex(I - Husbor.Num()) ? Husgjester[I - Husbor.Num()] : 0; if (!Bygd.Finn(Id)) return; Velg(Id, false); if (const FVis* V = Vis.Find(Id)) Kameramal = V->Sted - FVector2D(0, 20); return; }
	if (Nr == HUSBYGG)
	{
		const bool bOk = Husarbeid(Husid, D.Hus.bygger != Del::Ingen ? Del::Ingen : Husvalgt(D)); Lyd->Spill(!bOk ? ELyd::Feil : D.Hus.bygger != Del::Ingen ? ELyd::Slipp : ELyd::Kort); if (bOk) { Husdel = Del::Ingen; Husfane = 0; } return;
	}
	if (Nr >= HUSPYNTEN) { if (Nr - HUSPYNTEN < 3) Ny.pynt ^= 1 << (Nr - HUSPYNTEN); else Ny.speilvendt = !Ny.speilvendt; }
	else if (Nr >= HUSDOREN) Ny.dor = static_cast<husbygg::Dor>(Nr - HUSDOREN); else if (Nr >= HUSTAKET) Ny.tak = static_cast<husbygg::Tak>(Nr - HUSTAKET);
	else if (Nr >= HUSFANEN) { Husfane = Husfane == Nr - HUSFANEN ? 0 : Nr - HUSFANEN; Husdel = Del::Ingen; } // et klikk til går tilbake til rom og etasje
	else if (const TArray<FHusrad> Rd = Husrader(D); Rd.IsValidIndex(Nr)) Husdel = Rd[Nr].Slag;
	if (Nr >= HUSTAKET) Husutseende(Husid, Ny); Lyd->Spill(ELyd::Klikk);
}

// ------------------------------------------------ tegningen
void ASkog::Tegnrad(const FHusrad& Q, const FBoks& B, bool bValgt, bool bLys)
{
	const FVector2D K = B.Sted; const FLinearColor Svak = Farge(0x8f9cc4); P->Panel(K, B.Str, Farge(bValgt || bLys ? 0x3a4f86 : Panelfarge, Q.bKan ? 1.0f : 0.45f), 0.0); if (bValgt) P->Flate(K, FVector2D(3, B.Str.Y), Farge(Gull));
	Ikon(Q.Bilde, K + FVector2D(28, 22), Q.Skala); P->Tekst(Q.Navn, K + FVector2D(56, 5), Q.bKan ? FLinearColor::White : Svak); P->Tekst(Q.Gir, K + FVector2D(56, 17), Q.bKan ? Q.Tone : Svak); if (!Q.bKan) return;
	// prisen, rød for det bygda ikke har nok av
	const int32 Trengs[2] = {Q.Pris.ved, Q.Pris.stein}; double X = 0.0; for (int32 V = 0; V < 2; ++V) if (Trengs[V]) { const FString N = FString::FromInt(Trengs[V]); Ikon(Varefigur[V], K + FVector2D(64 + X, 34), 0.7); P->Tekst(N, K + FVector2D(75 + X, 30), Bygd.Antall(static_cast<Vare>(V)) < Trengs[V] ? Farge(0xff8a7c) : FLinearColor::White); X += 29.0 + P->Bredde(N); }
}
void ASkog::Tegnframdrift(const FString& Navnet, const husbygg::Kost& K, const int32 (&Kommet)[2], int32 Igjen, FVector2D A, double Br)
{
	const int32 Trengs[2] = {K.ved, K.stein}; P->Tekst(Navnet, A + FVector2D(2, 4), FLinearColor::White); double Y = 22.0;
	const auto Rad = [&](const TCHAR* Bilde, double Skala, const TCHAR* Ord, const FString& Naa, double Andel, const FLinearColor& C)
	{
		Ikon(Bilde, A + FVector2D(10, Y + 8), Skala); P->Tekst(Ord, A + FVector2D(25, Y + 2), Farge(Krem)); P->Tekst(Naa, A + FVector2D(Br - 2, Y + 2), C, 1.0, 1.0); P->Flate(A + FVector2D(25, Y + 14), FVector2D(Br - 27, 2), Farge(0x3a4a78)); P->Flate(A + FVector2D(25, Y + 14), FVector2D((Br - 27) * FMath::Clamp(Andel, 0.0, 1.0), 2), C); Y += 24.0;
	};
	for (int32 V = 0; V < 2; ++V) if (Trengs[V]) { const int32 Har = FMath::Min(Kommet[V], Trengs[V]); Rad(Varefigur[V], 0.8, V ? TEXT("Stone") : TEXT("Wood"), FString::Printf(TEXT("%d / %d"), Har, Trengs[V]), static_cast<double>(Har) / Trengs[V], Farge(Har == Trengs[V] ? 0x8ff0b4 : Gull)); }
	const double Gjort = K.arbeid > 0 ? 1.0 - static_cast<double>(Igjen) / K.arbeid : 0.0; Rad(TEXT("r_hammer"), 0.55, TEXT("Work"), FString::Printf(TEXT("%d%%"), static_cast<int32>(Gjort * 100.0)), Gjort, Farge(Gull));
}
FString ASkog::Byggetid(int32 Igjen, FLinearColor& Tone) const
{
	TArray<FString> Byggerne; for (const Folk& F : Bygd.folk) if (!F.barn && F.jobb == Jobb::Bygg) Byggerne.Add(UTF8_TO_TCHAR(F.navn.c_str())); const int32 N = FMath::Min(Byggerne.Num(), husbygg::BYGGERE);
	if (!N) { Tone = Farge(0xff8a7c); return TEXT("Nobody is a builder yet"); }
	const double Dager = Igjen * 100.0 / (static_cast<double>(EN_DAG) * N * husbygg::Fart(N)); const int32 Hele = FMath::Max(1, FMath::RoundToInt(Dager));
	return (N == 1 ? Byggerne[0] + TEXT(" builds it. ") : FString::Printf(TEXT("%d builders. "), N)) + (Dager < 0.75 ? FString(TEXT("Under a day")) : FString::Printf(TEXT("About %d %s"), Hele, Hele == 1 ? TEXT("day") : TEXT("days")));
}
void ASkog::TegnHuspanel()
{
	FHusdata D; if (!Huset(D)) return; Folgebor();
	const husbygg::Hus& H = D.Hus; const FBoks B = Husboks(); const FVector2D A = B.Sted + FVector2D(8.0, HUSTOPP); const double Br = HUSB - 16.0; const FLinearColor Svak = Farge(0x8f9cc4); const Del Valget = Husvalgt(D);
	const int32 Over = Dra == EDra::Ingen ? HusUnder(Mus) : -1; const Del Feltet = Dra == EDra::Ingen ? HusfeltUnder(Mus) : Del::Ingen; const bool bBygges = H.bygger != Del::Ingen;

	// feltene rundt huset
	for (const Del Q : {Del::RomHoyre, Del::RomVenstre, Del::Etasje})
	{
		const FBoks F = Husfelt(D, Q); if (F.Str.X <= 0.0) continue; const bool bLys = Feltet == Q || Valget == Q; const FLinearColor C = Farge(Krem);
		P->Flate(F.Sted, F.Str, Farge(0xffffff, Feltet == Q ? 0.24f : 0.14f));
		for (double X = 0.0; X < F.Str.X; X += 10.0) for (const double Y : {0.0, F.Str.Y - 2.0}) P->Flate(F.Sted + FVector2D(X, Y), FVector2D(FMath::Min(6.0, F.Str.X - X), 2), C);
		for (double Y = 0.0; Y < F.Str.Y; Y += 10.0) for (const double X : {0.0, F.Str.X - 2.0}) P->Flate(F.Sted + FVector2D(X, Y), FVector2D(2, FMath::Min(6.0, F.Str.Y - Y)), C);
		const FVector2D M = F.Sted + F.Str * 0.5; P->Panel(M - FVector2D(12, 12), FVector2D(24, 24), bLys ? Farge(Gull) : C, 1.0); P->Flate(M - FVector2D(6, 1), FVector2D(12, 3), Farge(Morkt)); P->Flate(M - FVector2D(1, 6), FVector2D(3, 12), Farge(Morkt)); // plusset
		const FString N(UTF8_TO_TCHAR(husbygg::Tekst(Q))); const double L = P->Bredde(N) + 12.0; P->Panel(M + FVector2D(-L * 0.5, -31), FVector2D(L, 16), Farge(Morkt, 0.94f), 0.0); P->Tekst(N, M + FVector2D(0, -27), FLinearColor::White, 1.0, 0.5);
	}

	// overskriften: hvem som bor der, senger, ved og hvordan huset har det
	TArray<FString> Navnene; const int32 Bor = Husbor.Num(); for (const int32 Id : Husbor) if (const Folk* F = Bygd.Finn(Id); F && !F->barn) Navnene.Add(UTF8_TO_TCHAR(F->navn.c_str()));
	P->Panel(B.Sted, B.Str, Farge(Morkt, 0.94f), 2.0); FString Tittel = Navnene.IsEmpty() ? FString(TEXT("House")) : Navnene[0] + (Navnene.Num() > 1 ? TEXT(" and ") + Navnene[1] : FString()) + TEXT("'s house"); if (P->Bredde(Tittel) > Br - 22.0 - (bHusbygg ? 20.0 : 0.0)) Tittel = Navnene[0] + TEXT("'s house");
	P->Tekst(Tittel, B.Sted + FVector2D(bHusbygg ? 31 : 10, 9), Farge(Gull)); const husbygg::Stand St = husbygg::Standen(H);
	const FString Senger = FString::Printf(TEXT("Beds %d/%d"), Bor, husbygg::Senger(H)); P->Tekst(Senger, B.Sted + FVector2D(10, 25), Bor > husbygg::Senger(H) ? Farge(0xff8a7c) : Svak); P->Tekst(FString::Printf(TEXT("%d wood a night"), Bygd.Vinterved(husbygg::VedPerNatt(H))), B.Sted + FVector2D(22.0 + P->Bredde(Senger), 25), Svak);
	if (St != husbygg::Stand::Helt) P->Tekst(UTF8_TO_TCHAR(husbygg::Tekst(St)), B.Sted + FVector2D(HUSB - 10, 25), St == husbygg::Stand::Lekk ? Farge(0xff8a7c) : Farge(Gull), 1.0, 1.0);

	// de som bor der. Tar noen uten hjem en ledig seng i natt, står de nederst
	if (!bHusbygg)
	{
		const int32 N = Bor + Husgjester.Num(); const double Y = (N ? (N <= BORLISTE ? N : (N + 1) / 2) * BORH : TOMTH) + 2.0; const bool bSmalt = N > BORLISTE;
		if (!N) { P->Tekst(TEXT("No one lives here yet"), A + FVector2D(Br * 0.5, 8), Farge(Krem), 1.0, 0.5); P->Tekst(TEXT("Anyone can take a free bed"), A + FVector2D(Br * 0.5, 22), Svak, 1.0, 0.5); }
		for (int32 I = 0; I < N; ++I) if (const Folk* F = Bygd.Finn(I < Bor ? Husbor[I] : Husgjester[I - Bor]))
		{
			const FBoks K = Husbeboer(I); const bool bO = Over == HUSBEBOER + I; const FVector2D T = K.Sted + FVector2D(BORANSIKT + 9.0, bSmalt ? 10.0 : 4.0); const double Plass = K.Str.X - BORANSIKT - 13.0; const auto Kort = [&](FString S) { while (S.Len() > 3 && P->Bredde(S) > Plass) S.LeftChopInline(1); return S; };
			P->Panel(K.Sted, K.Str, Farge(bO ? 0x3a4f86 : Panelfarge, bO ? 1.0f : 0.7f), 0.0); if (Trenger(*F)) P->Panel(K.Sted + FVector2D(0.5, 0.5), FVector2D(BORANSIKT + 3, BORANSIKT + 3), F->sult < SULTEN ? Farge(Rodt) : Farge(0x9fd4ff), 0.0); Ansikt(*F, K.Sted + FVector2D(2, 2), BORANSIKT, Farge(0x3f5590)); const FString Nv = Kort(Navn(F->id)); P->Tekst(Nv, T, bO ? Farge(Gull) : FLinearColor::White);
			if (I < Bor && F->partner >= 0 && Husbor.Contains(F->partner)) Hjerte(T + FVector2D(8 + P->Bredde(Nv), 5), 1.0);
			if (!bSmalt) P->Tekst(Kort(I < Bor ? FString(UTF8_TO_TCHAR(Bygd.Gjoremaal(*F).c_str())) : FString(TEXT("Has no home, took a free bed"))), T + FVector2D(0, 12), Svak);
		}
		if (bBygges) { const int32 Alt = husbygg::Koster(H, H.bygger).arbeid; const double Gjort = Alt > 0 ? FMath::Clamp(1.0 - static_cast<double>(H.igjen) / Alt, 0.0, 1.0) : 0.0; Ikon(TEXT("r_hammer"), A + FVector2D(9, Y + 9), 0.55); P->Tekst(Rommet(H.bygger) ? TEXT("Adding a room") : H.bygger == Del::Etasje ? TEXT("Adding a floor") : H.bygger == Del::Reparasjon ? TEXT("Repairing the house") : TEXT("Building new walls"), A + FVector2D(22, Y + 3), Farge(Krem)); P->Tekst(FString::Printf(TEXT("%d%%"), static_cast<int32>(Gjort * 100.0)), A + FVector2D(Br - 2, Y + 3), Farge(Gull), 1.0, 1.0); P->Flate(A + FVector2D(22, Y + 16), FVector2D(Br - 24, 2), Farge(0x3a4a78)); P->Flate(A + FVector2D(22, Y + 16), FVector2D((Br - 24) * Gjort, 2), Farge(Gull)); }
		for (const FHusknapp& K : Husknapper(D)) if (K.Nr == HUSLUKK) Tegnkryss(K.Boks); else if (K.Nr == HUSENDRE) { const bool bO = Over == HUSENDRE; P->Panel(K.Boks.Sted, K.Boks.Str, Farge(bO ? 0x3a4f86 : 0x3f5590), 0.0); P->Tekst(TEXT("Build and decorate"), K.Boks.Sted + FVector2D(Br * 0.5, 6), bO ? Farge(Gull) : FLinearColor::White, 1.0, 0.5); }
		return;
	}

	// det man kan bygge
	const TArray<FHusrad> Rd = Husrader(D);
	for (int32 I = 0; I < Rd.Num(); ++I) Tegnrad(Rd[I], {A + FVector2D(0, I * (HUSRADH + 4.0)), FVector2D(Br, HUSRADH)}, Rd[I].bKan && Rd[I].Slag == Valget, Rd[I].bKan && (Over == HUSRAD + I || Feltet == Rd[I].Slag));
	if (bBygges && Husfane <= HUSVEGGER) Tegnframdrift(UTF8_TO_TCHAR(husbygg::Tekst(H.bygger)), husbygg::Koster(H, H.bygger), D.Varene, H.igjen, A, Br);
	else if (Rd.IsEmpty() && Husfane <= HUSVEGGER) P->Tekst(Husfane ? TEXT("These are the best walls") : TEXT("This house is as big as it gets"), A + FVector2D(Br * 0.5, HUSFELT * 0.5 - 4), Svak, 1.0, 0.5);
	if (Husfane == HUSTAK) { P->Tekst(TEXT("Roof"), A + FVector2D(2, 2), Svak); P->Tekst(TEXT("Door"), A + FVector2D(2, 60), Svak); }

	// farger, pynt, faner og knapper
	FString Hjelp; const TCHAR* const Fanene[] = {TEXT("Walls"), TEXT("Colors"), TEXT("Decor")}; const TCHAR* const Fanebilde[] = {TEXT("i_1"), TEXT("hus"), TEXT("r_plante")}; const double Fanestr[] = {0.8, 0.1, 0.55};
	for (const FHusknapp& K : Husknapper(D))
	{
		const FVector2D Q = K.Boks.Sted, Sr = K.Boks.Str; const bool bO = Over == K.Nr;
		if (K.Nr == HUSLUKK) Tegnkryss(K.Boks);
		else if (K.Nr == HUSTILBAKE) { P->Panel(Q, Sr, Farge(bO ? 0x3a4f86 : Panelfarge), 0.0); for (int32 I = 0; I < 5; ++I) P->Flate(Q + FVector2D(6 + I, 8 - I), FVector2D(2, 2 + 2 * I), bO ? Farge(Gull) : FLinearColor::White); } // en pil tilbake til dem som bor der
		else if (K.Nr == HUSBYGG)
		{
			P->Panel(Q, Sr, bBygges ? Farge(bO ? 0xd84a40 : 0xb23a34) : Farge(bO ? 0x4fd08c : Gront), 0.0);
			P->Tekst(bBygges ? TEXT("Stop work") : Rommet(Valget) ? TEXT("Build room") : Valget == Del::Etasje ? TEXT("Build floor") : Valget == Del::Reparasjon ? TEXT("Repair") : TEXT("Build walls"), Q + FVector2D(Sr.X * 0.5, 6), FLinearColor::White, 1.0, 0.5);
		}
		else if (K.Nr >= HUSPYNTEN)
		{
			const int32 I = K.Nr - HUSPYNTEN; const bool bPaa = I < 3 ? (H.pynt & (1 << I)) != 0 : H.speilvendt; P->Panel(Q, Sr, bPaa ? Farge(Gull) : Farge(bO ? 0x3a4f86 : Panelfarge), 0.0); P->Tekst(Pyntnavn[I], Q + FVector2D(10, 7), bPaa ? Farge(Morkt) : Farge(Krem), 1.0, 0.0, !bPaa); if (bPaa) P->Tekst(TEXT("On"), Q + FVector2D(Sr.X - 10, 7), Farge(Morkt), 1.0, 1.0, false);
		}
		else if (K.Nr >= HUSTAKET)
		{
			const bool bTak = K.Nr < HUSDOREN; const int32 I = K.Nr - (bTak ? HUSTAKET : HUSDOREN); const bool bPaa = I == (bTak ? static_cast<int32>(H.tak) : static_cast<int32>(H.dor)); if (bPaa || bO) P->Flate(Q - FVector2D(2, 2), Sr + FVector2D(4, 4), bPaa ? Farge(Gull) : FLinearColor::White); P->Flate(Q, Sr, Farge(bTak ? Takene[I] : Dorene[I])); if (bO) Hjelp = bTak ? Taknavn[I] : Dornavn[I];
		}
		else if (K.Nr >= HUSFANEN)
		{
			const int32 F = K.Nr - HUSFANEN, I = F - HUSVEGGER; const bool bPaa = Husfane == F; P->Panel(Q, Sr, bPaa ? Farge(Gull) : Farge(bO ? 0x3a4f86 : Panelfarge), 0.0); Ikon(Fanebilde[I], Q + FVector2D(Sr.X * 0.5, 13), Fanestr[I]); P->Tekst(Fanene[I], Q + FVector2D(Sr.X * 0.5, 24), bPaa ? Farge(Morkt) : Farge(Krem), 1.0, 0.5, !bPaa);
		}
	}

	// linjen over knappene: hvem som bygger, og hvor lenge det tar
	FLinearColor Tone = Svak;
	if (Hjelp.IsEmpty() && Husfane > HUSVEGGER) Hjelp = TEXT("Free. Change it any time");
	else if (Hjelp.IsEmpty() && (bBygges || Valget != Del::Ingen))
	{
		Hjelp = Byggetid(bBygges ? H.igjen : husbygg::Koster(H, Valget).arbeid, Tone);
	}
	P->Tekst(Hjelp, A + FVector2D(2, HUSFELT + 6.0 + FANEH + 9.0), Tone);
}
