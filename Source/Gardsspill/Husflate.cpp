// Et hus man har klikket på: stiplede felt rundt huset der det kan bygges ut, og et panel med det samme, vegger, farger og pynt. Reglene ligger i Kjerne/Husbygg.h
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;
using husbygg::Del;

namespace
{
constexpr double HUSB = 212.0, HUSTOPP = 42.0, HUSRADH = 44.0, HUSFELT = 3 * HUSRADH + 8.0, FANEH = 36.0, LINJEH = 24.0, KNAPPH = 20.0; // bredden, overskriften, en rad, plass til tre av dem, fanene, linjen under og knappene
constexpr double HUSH = HUSTOPP + HUSFELT + 6.0 + FANEH + LINJEH + KNAPPH + 8.0;
constexpr int32 EN_DAG = 450000; // arbeidet en vanlig person gjør på en hel dag, se Husbygg.h
constexpr uint32 Takene[] = {0xc8452f, 0x4f7fb8, 0x4f9a55, 0xe0b040, 0x8f62b8, 0xe08aa8}, Dorene[] = {0x3f8f7a, 0xb8402f, 0xe0b040, 0x8f62b8};
const TCHAR* const Taknavn[] = {TEXT("Red roof"), TEXT("Blue roof"), TEXT("Green roof"), TEXT("Yellow roof"), TEXT("Purple roof"), TEXT("Pink roof")};
const TCHAR* const Dornavn[] = {TEXT("Green door"), TEXT("Red door"), TEXT("Yellow door"), TEXT("Purple door")};
const TCHAR* const Pyntnavn[] = {TEXT("Flowers"), TEXT("Pennants"), TEXT("Lantern"), TEXT("Mirror the house")};
static_assert(UE_ARRAY_COUNT(Takene) == static_cast<int32>(husbygg::Tak::Antall) && UE_ARRAY_COUNT(Dorene) == static_cast<int32>(husbygg::Dor::Antall), "en farge mangler");
bool Rommet(Del D) { return D == Del::RomHoyre || D == Del::RomVenstre; }
}

// ------------------------------------------------ det eneste stedet skjermen henter og endrer huset. Bygd har det ikke ennå, så bare selvtesten ser panelet. Når H1 er koblet inn, svares det herfra med det bygda har
bool ASkog::Husdata(int32 Id, FHusdata& Ut) const
{
	const FHusdata* D = Provehus.Find(Id); const auto I = Bygd.ting.find(Id); if (!D || I == Bygd.ting.end()) return false;
	Ut = *D; Ut.Grunn = husbygg::Grunn(D->Hus, I->second.x, I->second.y);
	const auto Ledig = [&](Del Q) { const husbygg::Rute P1 = husbygg::Plass(Ut.Hus, Q, Ut.Grunn.x, Ut.Grunn.y); for (int32 Y = 0; Y < P1.h; ++Y) for (int32 X = 0; X < P1.b; ++X) if (!Bygd.Fri(P1.x + X, P1.y + Y) || Bygd.Paa(P1.x + X, P1.y + Y)) return false; return true; };
	Ut.bHoyre = Ledig(Del::RomHoyre); Ut.bVenstre = Ledig(Del::RomVenstre); return true;
}
bool ASkog::Husarbeid(int32 Id, Del D) { FHusdata* Q = Provehus.Find(Id); return Q && (D == Del::Ingen ? husbygg::Stans(Q->Hus) : husbygg::Start(Q->Hus, D)); } // Ingen avbryter det som er i gang
void ASkog::Husutseende(int32 Id, const husbygg::Hus& H) { if (FHusdata* Q = Provehus.Find(Id)) { Q->Hus.tak = H.tak; Q->Hus.dor = H.dor; Q->Hus.pynt = H.pynt; Q->Hus.speilvendt = H.speilvendt; } }

// ------------------------------------------------ hva som vises, og hvor
bool ASkog::Huset(FHusdata& Ut) const { return Apent == EPanel::Hus && Husdata(Husid, Ut); }
ASkog::FBoks ASkog::Husboks() const { return {FVector2D(Flatebredde() - MARG - HUSB, MARG + DAGH + 8.0), FVector2D(HUSB, HUSH)}; }
bool ASkog::HuspanelUnder(FVector2D Skjerm) const { FHusdata D; return Huset(D) && Husboks().Har(TilFlate(Skjerm)); }

TArray<ASkog::FHusrad> ASkog::Husrader(const FHusdata& D) const
{
	TArray<FHusrad> Ut; const husbygg::Hus& H = D.Hus; if (H.bygger != Del::Ingen || Husfane > HUSVEGGER) return Ut;
	const auto Kan = [&](Del Q) { return husbygg::Hindring(H, Q) == husbygg::Feil::Ingen; };
	if (Husfane == HUSVEGGER)
	{
		const auto Veg = [&](Del Q, husbygg::Vegg V, const TCHAR* Ord) { if (Kan(Q)) { husbygg::Hus Ny = H; Ny.vegg = V; const int32 Spart = husbygg::VedPerNatt(H) - husbygg::VedPerNatt(Ny); Ut.Add({Q, Spart > 0 ? FString::Printf(TEXT("Saves %d wood a night"), Spart) : FString(Ord), true}); } };
		Veg(Del::Puss, husbygg::Vegg::Puss, TEXT("Wears more slowly")); Veg(Del::Stein, husbygg::Vegg::Stein, TEXT("Lasts the longest")); return Ut;
	}
	if (Kan(Del::Reparasjon)) Ut.Add({Del::Reparasjon, husbygg::Standen(H) == husbygg::Stand::Lekk ? TEXT("The roof leaks") : TEXT("The house is worn"), true});
	const bool bHoyre = Kan(Del::RomHoyre) && D.bHoyre, bVenstre = Kan(Del::RomVenstre) && D.bVenstre;
	if (Kan(Del::RomHoyre) || Kan(Del::RomVenstre)) Ut.Add({bVenstre && (!bHoyre || Husdel == Del::RomVenstre) ? Del::RomVenstre : Del::RomHoyre, bHoyre || bVenstre ? FString::Printf(TEXT("+%d beds"), husbygg::SENGER_ROM) : FString(TEXT("No space beside it")), bHoyre || bVenstre});
	if (Kan(Del::Etasje)) Ut.Add({Del::Etasje, FString::Printf(TEXT("+%d beds"), husbygg::SENGER_ETASJE), true});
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
	TArray<FHusknapp> Ut; const FVector2D H = Husboks().Sted + FVector2D(8.0, HUSTOPP); const double Br = HUSB - 16.0;
	const TArray<FHusrad> Rd = Husrader(D); for (int32 I = 0; I < Rd.Num(); ++I) if (Rd[I].bKan) Ut.Add({HUSRAD + I, {H + FVector2D(0, I * (HUSRADH + 4.0)), FVector2D(Br, HUSRADH)}});
	if (Husfane == HUSTAK) { for (int32 I = 0; I < 6; ++I) Ut.Add({HUSTAKET + I, {H + FVector2D(I * 33.0, 16.0), FVector2D(30.0, 30.0)}}); for (int32 I = 0; I < 4; ++I) Ut.Add({HUSDOREN + I, {H + FVector2D(I * 33.0, 74.0), FVector2D(30.0, 30.0)}}); }
	if (Husfane == HUSPYNT) for (int32 I = 0; I < 4; ++I) Ut.Add({HUSPYNTEN + I, {H + FVector2D(0, I * 26.0), FVector2D(Br, 22.0)}});
	for (int32 I = 0; I < 3; ++I) Ut.Add({HUSFANEN + HUSVEGGER + I, {H + FVector2D(I * (Br + 4.0) / 3.0, HUSFELT + 6.0), FVector2D((Br - 8.0) / 3.0, FANEH)}});
	const double Y = HUSFELT + 6.0 + FANEH + LINJEH; Ut.Add({HUSLUKK, {H + FVector2D(0, Y), FVector2D(58.0, KNAPPH)}}); if (D.Hus.bygger != Del::Ingen || Husvalgt(D) != Del::Ingen) Ut.Add({HUSBYGG, {H + FVector2D(Br - 96.0, Y), FVector2D(96.0, KNAPPH)}});
	return Ut;
}
int32 ASkog::HusUnder(FVector2D Skjerm) const { FHusdata D; if (Huset(D)) for (const FHusknapp& K : Husknapper(D)) if (K.Boks.Har(TilFlate(Skjerm))) return K.Nr; return -1; }

// Feltet på bakken eller over taket. Tomt når delen ikke kan bygges nå
ASkog::FBoks ASkog::Husfelt(const FHusdata& D, Del Q) const
{
	if (Husfane != 0 || D.Hus.bygger != Del::Ingen || husbygg::Hindring(D.Hus, Q) != husbygg::Feil::Ingen || (Q == Del::RomHoyre && !D.bHoyre) || (Q == Del::RomVenstre && !D.bVenstre)) return {};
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
	Husid = T->id; Husdel = Del::Ingen; Husfane = 0; Apne(EPanel::Hus);
	const double Over = FraVerden(FVector2D(D.Grunn.x + D.Grunn.b + husbygg::ROM_B, 0) * R).X + 8.0 - Husboks().Sted.X; if (Over > 0.0) { Folges = 0; Kameramal.X += Over * Flateskala() / Zoom; } // huset skal ikke gjemme seg bak panelet
	return true;
}
void ASkog::Husklikk(int32 Nr)
{
	FHusdata D; if (!Huset(D)) return; husbygg::Hus Ny = D.Hus;
	if (Nr == HUSLUKK) { Apne(EPanel::Ingen); return; }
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
void ASkog::TegnHuspanel()
{
	FHusdata D; if (!Huset(D)) return;
	const husbygg::Hus& H = D.Hus; const FBoks B = Husboks(); const FVector2D A = B.Sted + FVector2D(8.0, HUSTOPP); const double Br = HUSB - 16.0; const FLinearColor Svak = Farge(0x8f9cc4); const Del Valget = Husvalgt(D);
	const int32 Over = Dra == EDra::Ingen ? HusUnder(Mus) : -1; const Del Feltet = Dra == EDra::Ingen ? HusfeltUnder(Mus) : Del::Ingen; const bool bBygges = H.bygger != Del::Ingen;
	const auto Pris = [&](const husbygg::Kost& K, FVector2D Q) { const int32 Tall[2] = {K.ved, K.stein}; double X = 0.0; for (int32 V = 0; V < 2; ++V) if (Tall[V]) { const FString N = FString::FromInt(Tall[V]); Ikon(Varefigur[V], Q + FVector2D(X + 8, 4), 0.7); P->Tekst(N, Q + FVector2D(X + 19, 0), Bygd.Antall(static_cast<Vare>(V)) < Tall[V] ? Farge(0xff8a7c) : FLinearColor::White); X += 19.0 + P->Bredde(N) + 10.0; } }; // rødt når bygda ikke har nok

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
	if (Husborid != Husid || Tid - Hussett > 0.5) { Husborid = Husid; Hussett = Tid; Husbor.Reset(); for (const Folk& F : Bygd.folk) if (Bygd.Hjem(F) == Husid) Husbor.Add(F.id); } // å spørre om hjemmet er tungt, så det gjøres to ganger i sekundet
	TArray<FString> Navnene; const int32 Bor = Husbor.Num(); for (const int32 Id : Husbor) if (const Folk* F = Bygd.Finn(Id); F && !F->barn) Navnene.Add(UTF8_TO_TCHAR(F->navn.c_str()));
	P->Panel(B.Sted, B.Str, Farge(Morkt, 0.94f), 2.0); FString Tittel = Navnene.IsEmpty() ? FString(TEXT("Empty house")) : Navnene[0] + (Navnene.Num() > 1 ? TEXT(" and ") + Navnene[1] : FString()) + TEXT("'s house"); if (P->Bredde(Tittel) > Br) Tittel = Navnene[0] + TEXT("'s house");
	P->Tekst(Tittel, B.Sted + FVector2D(10, 9), Farge(Gull)); const husbygg::Stand St = husbygg::Standen(H);
	P->Tekst(FString::Printf(TEXT("Beds %d/%d"), Bor, husbygg::Senger(H)), B.Sted + FVector2D(10, 25), Bor > husbygg::Senger(H) ? Farge(0xff8a7c) : Svak); P->Tekst(FString::Printf(TEXT("%d wood a night"), husbygg::VedPerNatt(H)), B.Sted + FVector2D(66, 25), Svak);
	if (St != husbygg::Stand::Helt) P->Tekst(UTF8_TO_TCHAR(husbygg::Tekst(St)), B.Sted + FVector2D(HUSB - 10, 25), St == husbygg::Stand::Lekk ? Farge(0xff8a7c) : Farge(Gull), 1.0, 1.0);

	// det man kan bygge
	const TArray<FHusrad> Rd = Husrader(D);
	for (int32 I = 0; I < Rd.Num(); ++I)
	{
		const FHusrad& Q = Rd[I]; const FVector2D K = A + FVector2D(0, I * (HUSRADH + 4.0)); const bool bValgt = Q.bKan && Q.Slag == Valget, bO = Q.bKan && (Over == HUSRAD + I || Feltet == Q.Slag);
		P->Panel(K, FVector2D(Br, HUSRADH), Farge(bValgt || bO ? 0x3a4f86 : Panelfarge, Q.bKan ? 1.0f : 0.45f), 0.0); if (bValgt) P->Flate(K, FVector2D(3, HUSRADH), Farge(Gull));
		if (Q.Slag == Del::Reparasjon) Ikon(TEXT("r_hammer"), K + FVector2D(28, 22), 0.9); else if (Q.Slag == Del::Stein) Ikon(TEXT("i_1"), K + FVector2D(28, 22), 1.3); else Ikon(TEXT("hus"), K + FVector2D(28, 22), 0.22);
		P->Tekst(UTF8_TO_TCHAR(husbygg::Tekst(Q.Slag)), K + FVector2D(56, 5), Q.bKan ? FLinearColor::White : Svak); P->Tekst(Q.Gir, K + FVector2D(56, 17), !Q.bKan ? Svak : Q.Slag == Del::Reparasjon ? Farge(Gull) : Farge(0x8ff0b4)); if (Q.bKan) Pris(husbygg::Koster(H, Q.Slag), K + FVector2D(56, 30));
	}
	if (bBygges && Husfane <= HUSVEGGER)
	{
		// arbeidet som er i gang: varene som er kommet, og hvor langt de er
		const husbygg::Kost K = husbygg::Koster(H, H.bygger); const int32 Trengs1[2] = {K.ved, K.stein}; P->Tekst(UTF8_TO_TCHAR(husbygg::Tekst(H.bygger)), A + FVector2D(2, 4), FLinearColor::White); double Y = 22.0;
		const auto Strek = [&](double Del1, const FLinearColor& C) { P->Flate(A + FVector2D(25, Y + 14), FVector2D(Br - 27, 2), Farge(0x3a4a78)); P->Flate(A + FVector2D(25, Y + 14), FVector2D((Br - 27) * FMath::Clamp(Del1, 0.0, 1.0), 2), C); Y += 24.0; };
		for (int32 V = 0; V < 2; ++V) if (Trengs1[V]) { const int32 Har = FMath::Min(D.Varene[V], Trengs1[V]); const FLinearColor C = Farge(Har == Trengs1[V] ? 0x8ff0b4 : Gull); Ikon(Varefigur[V], A + FVector2D(10, Y + 8), 0.8); P->Tekst(V ? TEXT("Stone") : TEXT("Wood"), A + FVector2D(25, Y + 2), Farge(Krem)); P->Tekst(FString::Printf(TEXT("%d / %d"), Har, Trengs1[V]), A + FVector2D(Br - 2, Y + 2), C, 1.0, 1.0); Strek(static_cast<double>(Har) / Trengs1[V], C); }
		const double Gjort = K.arbeid > 0 ? 1.0 - static_cast<double>(H.igjen) / K.arbeid : 0.0; Ikon(TEXT("r_hammer"), A + FVector2D(10, Y + 8), 0.55); P->Tekst(TEXT("Work"), A + FVector2D(25, Y + 2), Farge(Krem)); P->Tekst(FString::Printf(TEXT("%d%%"), static_cast<int32>(Gjort * 100.0)), A + FVector2D(Br - 2, Y + 2), Farge(Gull), 1.0, 1.0); Strek(Gjort, Farge(Gull));
	}
	else if (Rd.IsEmpty() && Husfane <= HUSVEGGER) P->Tekst(Husfane ? TEXT("These are the best walls") : TEXT("This house is as big as it gets"), A + FVector2D(Br * 0.5, HUSFELT * 0.5 - 4), Svak, 1.0, 0.5);
	if (Husfane == HUSTAK) { P->Tekst(TEXT("Roof"), A + FVector2D(2, 2), Svak); P->Tekst(TEXT("Door"), A + FVector2D(2, 60), Svak); }

	// farger, pynt, faner og knapper
	FString Hjelp; const TCHAR* const Fanene[] = {TEXT("Walls"), TEXT("Colors"), TEXT("Decor")}; const TCHAR* const Fanebilde[] = {TEXT("i_1"), TEXT("hus"), TEXT("r_plante")}; const double Fanestr[] = {0.8, 0.1, 0.55};
	for (const FHusknapp& K : Husknapper(D))
	{
		const FVector2D Q = K.Boks.Sted, Sr = K.Boks.Str; const bool bO = Over == K.Nr;
		if (K.Nr == HUSLUKK) { P->Panel(Q, Sr, Farge(bO ? 0x3a4f86 : Panelfarge), 0.0); P->Tekst(TEXT("Close"), Q + FVector2D(Sr.X * 0.5, 6), FLinearColor::White, 1.0, 0.5); }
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
		TArray<FString> Byggerne; for (const Folk& F : Bygd.folk) if (!F.barn && F.jobb == Jobb::Bygg) Byggerne.Add(UTF8_TO_TCHAR(F.navn.c_str())); const int32 N = FMath::Min(Byggerne.Num(), husbygg::BYGGERE);
		if (!N) { Hjelp = TEXT("Nobody is a builder yet"); Tone = Farge(0xff8a7c); }
		else
		{
			const double Dager = (bBygges ? H.igjen : husbygg::Koster(H, Valget).arbeid) * 100.0 / (static_cast<double>(EN_DAG) * N * husbygg::Fart(N)); const int32 Hele = FMath::Max(1, FMath::RoundToInt(Dager));
			Hjelp = (N == 1 ? Byggerne[0] + TEXT(" builds it. ") : FString::Printf(TEXT("%d builders. "), N)) + (Dager < 0.75 ? FString(TEXT("Under a day")) : FString::Printf(TEXT("About %d %s"), Hele, Hele == 1 ? TEXT("day") : TEXT("days")));
		}
	}
	P->Tekst(Hjelp, A + FVector2D(2, HUSFELT + 6.0 + FANEH + 9.0), Tone);
}
