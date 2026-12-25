// Verktøylinjen ved byggeknappen: velg flere folk, merk trær og stein, dra ut et jorde, mur eller port, og ta bort igjen. Reglene for merkene står i Kjerne/Merker.cpp, og muren er i Murverktoy.cpp
#include "Aakertegn.h"
#include "Tegnehjelp.h"
#include "Utvikler.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr int32 ANTALL = 8; // Ingen er ikke på linjen
constexpr struct { const TCHAR *Navn, *Hva, *Hjelp; gard::Jobb Arbeid; const TCHAR* Mangler; } Verktoyene[ANTALL] =
{
	{TEXT("Select"), TEXT("Select people (1)"), TEXT("Drag around people to select them"), Jobb::Ingen, nullptr},
	{TEXT("Cut"), TEXT("Cut trees (2)"), TEXT("Drag over trees to mark them. Start on a mark to remove marks"), Jobb::Hogg, TEXT("Nobody is a woodcutter yet")},
	{TEXT("Mine"), TEXT("Mine rocks (3)"), TEXT("Drag over rocks to mark them. Start on a mark to remove marks"), Jobb::Gruve, TEXT("Nobody is a miner yet")},
	{TEXT("Field"), TEXT("Mark out a field (4)"), TEXT("Drag to mark out a field"), Jobb::Dyrk, TEXT("Nobody is a farmer yet")},
	{TEXT("Wall"), TEXT("Build a wall (5)"), TEXT("Drag to build a wall. Leave room for a gate"), Jobb::Bygg, TEXT("Nobody is a builder yet")},
	{TEXT("Gate"), TEXT("Build a gate (6)"), TEXT("Click in a wall or a gap to put a gate there"), Jobb::Bygg, TEXT("Nobody is a builder yet")},
	{TEXT("Road"), TEXT("Build a road or bridge (7)"), TEXT("Drag to lay a stone road. Across water it becomes a bridge"), Jobb::Bygg, TEXT("No builder yet, so people lay it when they have time")},
	{TEXT("Remove"), TEXT("Remove marks, fields and walls (8)"), TEXT("Drag over marks, unsown fields, walls and planned roads to remove them"), Jobb::Bygg, nullptr},
};
constexpr int32 STORST = 20; // ruter til hver kant i ett jorde. Vil man ha større, drar man ett til ved siden av
}

ASkog::FBoks ASkog::Verktoyknapp(int32 I) const { return {Byggknapp().Sted - FVector2D((ANTALL - I) * (KB + MELLOM) + MELLOM, 0.0), FVector2D(KB, KH)}; }
int32 ASkog::VerktoyUnder(FVector2D Skjerm) const { for (int32 I = 0; I < ANTALL; ++I) if (Verktoyknapp(I).Har(TilFlate(Skjerm))) return I; return -1; }

void ASkog::TaVerktoy(EVerktoy V)
{
	const bool bBort = V == Verktoy; if (Apent != EPanel::Ingen || V != EVerktoy::Velg) Valgt = 0; Apent = EPanel::Ingen; Hytte = 0; Dra = EDra::Ingen; bBaerer = false;
	Verktoy = bBort ? EVerktoy::Ingen : V; Lyd->Spill(bBort || V == EVerktoy::Ingen ? ELyd::Slipp : ELyd::Klikk);
}

// Rutene verktøyet gjelder: firkanten som dras, ellers det musa peker på. Hele kronen på et tre teller når man peker, ikke bare foten
FIntRect ASkog::Omraade() const
{
	const FIntPoint Q = Dra == EDra::Omraade ? Rute(TilVerden(Mus)) : Verktoy == EVerktoy::Jorde ? Rute(TilVerden(Mus)) : Maalrute(Mus); if (Dra != EDra::Omraade) return FIntRect(Q, Q);
	FIntPoint Til = Q; if (Verktoy == EVerktoy::Jorde) { Til.X = FMath::Clamp(Q.X, Omraadefra.X - STORST + 1, Omraadefra.X + STORST - 1); Til.Y = FMath::Clamp(Q.Y, Omraadefra.Y - STORST + 1, Omraadefra.Y + STORST - 1); }
	return FIntRect(FMath::Min(Omraadefra.X, Til.X), FMath::Min(Omraadefra.Y, Til.Y), FMath::Max(Omraadefra.X, Til.X), FMath::Max(Omraadefra.Y, Til.Y)); // begge hjørnene er med
}

bool ASkog::PaaMerke() const { const FIntPoint Q = Maalrute(Mus); const Ting* T = Bygd.Paa(Q.X, Q.Y); if (Verktoy == EVerktoy::Fjern) return T && Bygd.Rives(T->id); return T && T->slag == (Verktoy == EVerktoy::Hogg ? Slag::Tre : Slag::Berg) && Bygd.Markert(T->id); }

// Det verktøyet vil gjøre noe med
std::vector<int> ASkog::Utpekt(bool bFjerner) const
{
	const FIntRect O = Omraade(); const auto Alle = [&](Slag S) { return Bygd.IFirkant(S, O.Min.X, O.Min.Y, O.Max.X, O.Max.Y); };
	if (Verktoy == EVerktoy::Fjern) { std::vector<int> Ut = Murene(O, !bFjerner); if (bFjerner) for (const Slag S : {Slag::Tre, Slag::Berg, Slag::Aaker}) for (const int Id : Alle(S)) if (S == Slag::Aaker ? !Bygd.ting.at(Id).saadd : Bygd.Markert(Id)) Ut.push_back(Id); return Ut; }
	std::vector<int> Ut = Alle(Verktoy == EVerktoy::Hogg ? Slag::Tre : Slag::Berg); std::erase_if(Ut, [&](int Id) { return Bygd.Markert(Id) != bFjerner; }); return Ut;
}

void ASkog::BrukVerktoy()
{
	if ((Verktoy == EVerktoy::Jorde && Folkets(selvstyre::Omraade::Mat)) || ((Murverktoy() || Veiverktoy()) && Folkets(selvstyre::Omraade::Bygging))) return;
	const FIntRect O = Omraade(); int32 N = 0;
	if (Verktoy == EVerktoy::Fjern) // merkene på trær og stein er alltid spillerens
	{
		const std::vector<int> Hvem = Utpekt(!bMerkebort); bool bMat = false, bBygg = !bMerkebort && !Bestiltvei(O).empty(); for (const int Id : Hvem) { const Ting& T = Bygd.ting.at(Id); bMat |= T.slag == Slag::Aaker; bBygg |= Bygd::ErMur(T.slag == Slag::Tomt ? T.blir : T.slag); }
		if ((bMat && Folkets(selvstyre::Omraade::Mat)) || (bBygg && Folkets(selvstyre::Omraade::Bygging))) return;
	}
	if (Verktoy == EVerktoy::Jorde) { for (int32 Y = O.Min.Y; Y <= O.Max.Y; ++Y) for (int32 X = O.Min.X; X <= O.Max.X; ++X) N += Bygd.Bygg(Slag::Aaker, X, Y) >= 0; if (N && Utvikler) Utvikler->Bygde(Slag::Aaker); }
	else if (Murverktoy()) N = BrukMur();
	else if (Veiverktoy()) N = BrukVei();
	else if (Verktoy == EVerktoy::Fjern && bMerkebort) N = Riv(Utpekt(false), false);
	else if (Verktoy == EVerktoy::Fjern) { const std::vector<int> Hvem = Utpekt(true); N = Bygd.Marker(Hvem, false) + Riv(Hvem, true) + Angrevei(O); for (const int Id : Hvem) if (const auto T = Bygd.ting.find(Id); T != Bygd.ting.end() && T->second.slag == Slag::Aaker) N += Bygd.Fjern(Id); }
	else N = Bygd.Marker(Utpekt(bMerkebort), !bMerkebort);
	Lyd->Spill(!N ? ELyd::Feil : Verktoy == EVerktoy::Fjern || (bMerkebort && Verktoy != EVerktoy::Jorde) ? ELyd::Slipp : ELyd::Kort);
	// står arbeidet uten noen til å gjøre det, sier spillet fra med en gang
	const auto& V = Verktoyene[static_cast<int32>(Verktoy) - 1]; if (!N || !V.Mangler || (bMerkebort && Verktoy != EVerktoy::Jorde)) return;
	for (const Folk& F : Bygd.folk) if (!F.barn && F.jobb == V.Arbeid) return;
	for (const FMelding& M : Meldinger) if (M.Tekst == V.Mangler) return;
	Meld({V.Mangler, Yrke(V.Arbeid)->Ikon, Farge(Gull)});
}

// ------------------------------------------------ tegningen
// Et lite rundt merke i fargen til gruppen, med redskapet i. Det som skal bort, får et rødt
void ASkog::TegnMerke(FVector2D Midt, Slag S, float Dekning, bool bBort)
{
	for (const auto& [D, C] : {TPair<double, FLinearColor>(21.0, Farge(Morkt, Dekning)), TPair<double, FLinearColor>(17.0, Farge(bBort ? Rodt : Jobbfarge[static_cast<int32>(Jobb::Hogg)], Dekning))}) P->Panel(Midt - D * 0.5, FVector2D(D, D), C, 0.0);
	if (S != Slag::Aaker) Ikon(S == Slag::Tre ? TEXT("r_oks") : S == Slag::Berg ? TEXT("r_hakke") : TEXT("r_hammer"), Midt, 0.5, Dekning);
	else for (int32 I = -3; I <= 3; ++I) for (const int32 J : {I, -I}) P->Flate(Midt + FVector2D(I, J) - 1.0, FVector2D(2, 2), Farge(Krem, Dekning));
}
FVector2D ASkog::Merkested(const Ting& T) const { return T.slag == Slag::Tre ? Trefot(T) - FVector2D(0.0, 11.0) : (FVector2D(T.x, T.y) + FVector2D(0.5, 0.35)) * R; }

void ASkog::TegnOmraade() // i verden, over tingene
{
	for (const int Id : Merkene) if (const auto T = Bygd.ting.find(Id); T != Bygd.ting.end()) TegnMerke(Merkested(T->second), T->second.slag, 1.0f, false);
	Merketegnet = static_cast<int32>(Merkene.size()); Merkene.clear(); if (!Murverktoy()) { Murruter.clear(); Murfeil.clear(); } if (Verktoy == EVerktoy::Ingen || Verktoy == EVerktoy::Velg || bMeny) return; if (Veiverktoy()) { TegnVeiverktoy(); return; } if ((Dra != EDra::Omraade && (Dra != EDra::Ingen || PaaFlate(Mus) || Mus.X < 0.0))) return;
	if (Murverktoy()) { TegnMurverktoy(); return; }
	const FIntRect O = Omraade(); const double X0 = O.Min.X * R; int32 Er = 0; Byggfeil Galt = Byggfeil::Ingen;
	if (Verktoy == EVerktoy::Jorde)
	{
		for (int32 Y = O.Min.Y; Y <= O.Max.Y; ++Y) for (int32 X = O.Min.X; X <= O.Max.X; ++X) { const Byggfeil Her = Bygd.Hindring(Slag::Aaker, X, Y); const bool bOk = Her == Byggfeil::Ingen; if (Her == Byggfeil::Grav || Her == Byggfeil::Vei) Galt = Her; Er += bOk; FStil K; K.Tone = bOk ? FLinearColor(0.8f, 1.0f, 0.8f, 0.9f) : FLinearColor(1.0f, 0.3f, 0.3f, 0.5f); aaker::Rute(*P, X, Y, aaker::EJord::Ny, Sno > 0.5, K); if (!bOk) P->Flate(FVector2D(X, Y) * R + 1.0, FVector2D(R - 2, R - 2), Farge(Rodt, 0.45f)); }
		Omraadetekst = Er ? FString::Printf(TEXT("Field %d x %d"), O.Max.X - O.Min.X + 1, O.Max.Y - O.Min.Y + 1) : Galt == Byggfeil::Grav || Galt == Byggfeil::Vei ? FString(UTF8_TO_TCHAR(Bygd::Tekst(Galt))) : FString(TEXT("Needs open ground")); Omraadetone = Farge(Er ? Gront : Rodt);
	}
	else
	{
		const bool bLa = Verktoy == EVerktoy::Fjern && (Dra == EDra::Omraade ? bMerkebort : PaaMerke()), bBort = !bLa && (Verktoy == EVerktoy::Fjern || (Dra == EDra::Omraade ? bMerkebort : PaaMerke())); const std::vector<int> Hvem = Utpekt(bBort); Er = static_cast<int32>(Hvem.size()); if (bBort && Verktoy == EVerktoy::Fjern) for (const auto& [X, Y] : Bestiltvei(O)) { ++Er; P->Flate(FVector2D(X, Y) * R + 1.0, FVector2D(R - 2, R - 2), Farge(Rodt, 0.4f)); } const float Puls = 0.85f + 0.15f * static_cast<float>(FMath::Sin(Tid * 6.0));
		for (const int Id : Hvem) { const Ting& T = Bygd.ting.at(Id); TegnMerke(Merkested(T), T.slag, bBort ? 1.0f : Puls, bBort); }
		const bool bEn = Er == 1; const int32 Gir = Bygd.Gevinst(Hvem);
		if (bLa) Omraadetekst = FString::Printf(TEXT("Keep %d"), Er); else if (bBort) Omraadetekst = FString::Printf(TEXT("Remove %d"), Er); else if (Verktoy == EVerktoy::Hogg) Omraadetekst = FString::Printf(TEXT("Cut %d %s: +%d wood"), Er, bEn ? TEXT("tree") : TEXT("trees"), Gir); else Omraadetekst = FString::Printf(TEXT("Mine %d %s: +%d stone"), Er, bEn ? TEXT("rock") : TEXT("rocks"), Gir);
		Omraadetone = Farge(!Er ? 0x4a5c90 : bBort ? Rodt : Gull); if (!Er && Dra != EDra::Omraade) return; // peker på noe verktøyet ikke gjelder
	}
	// en stiplet ramme rundt rutene, og et skilt over
	const FVector2D Fra(X0, O.Min.Y * R), Str((O.Max.X - O.Min.X + 1) * R, (O.Max.Y - O.Min.Y + 1) * R); const FLinearColor C = Farge(Gull);
	if (Dra == EDra::Omraade || Verktoy == EVerktoy::Jorde)
	{
		for (double X = 0.0; X < Str.X; X += 16.0) for (const double Y : {0.0, Str.Y - 2.0}) P->Flate(Fra + FVector2D(X, Y), FVector2D(FMath::Min(10.0, Str.X - X), 2.0), C);
		for (double Y = 0.0; Y < Str.Y; Y += 16.0) for (const double X : {0.0, Str.X - 2.0}) P->Flate(Fra + FVector2D(X, Y), FVector2D(2.0, FMath::Min(10.0, Str.Y - Y)), C);
		if (Verktoy != EVerktoy::Jorde) P->Flate(Fra, Str, Farge(Gull, 0.08f));
	}
	Skilt(Omraadetekst, FVector2D(Fra.X + Str.X * 0.5, Dra == EDra::Omraade || Verktoy == EVerktoy::Jorde ? Fra.Y - 4.0 : Fra.Y - 34.0), Omraadetone);
}

void ASkog::TegnVerktoyflate()
{
	const int32 O = Dra == EDra::Ingen && !PanelUnder(Mus) ? VerktoyUnder(Mus) : -1;
	for (int32 I = 0; I < ANTALL; ++I)
	{
		const FBoks K = Verktoyknapp(I); const bool bPaa = static_cast<int32>(Verktoy) == I + 1; const FVector2D H = K.Sted - FVector2D(0, O == I && !bPaa ? 3 : 0), M = H + FVector2D(20, 15); const FLinearColor C = bPaa ? Farge(Morkt) : Farge(Krem);
		P->Panel(H, K.Str, bPaa ? Farge(Gull) : O == I ? Farge(0x3a4f86) : Farge(Panelfarge, 0.97f), 2.0); P->Tekst(Verktoyene[I].Navn, H + FVector2D(20, 29.5), C, 1.0, 0.5, !bPaa);
		switch (static_cast<EVerktoy>(I + 1))
		{
		case EVerktoy::Velg: for (int32 X = 0; X < 3; ++X) for (const double Y : {-8.0, 6.5}) P->Flate(M + FVector2D(-10.0 + X * 7.5, Y), FVector2D(5, 1.5), C); for (int32 Y = 0; Y < 2; ++Y) for (const double X : {-10.0, 8.5}) P->Flate(M + FVector2D(X, -5.0 + Y * 6.5), FVector2D(1.5, 4), C); break;
		case EVerktoy::Hogg: Ikon(TEXT("r_oks"), M, 0.6); break;
		case EVerktoy::Gruve: Ikon(TEXT("r_hakke"), M, 0.6); break;
		case EVerktoy::Jorde: Ikon(TEXT("v_kal"), M, 0.6); break;
		case EVerktoy::Mur: Ikon(TEXT("mur_10"), M + FVector2D(0, 1), 0.42); break;
		case EVerktoy::Port: Ikon(TEXT("port"), M + FVector2D(0, 1), 0.34); break;
		case EVerktoy::Vei: Ikon(TEXT("vei_10"), M + FVector2D(0, 1), 0.7); break;
		default: for (int32 X = -6; X <= 6; ++X) for (const int32 Y : {X, -X}) P->Flate(M + FVector2D(X, Y) - 1.5, FVector2D(3, 3), bPaa ? C : Farge(0xff8a7c)); break;
		}
	}
	if (O >= 0) Hint(Verktoyene[O].Hva, Verktoyknapp(O).Sted.X + KB * 0.5);
	else if (Verktoy != EVerktoy::Ingen && Apent != EPanel::Bygg) Hint(FString(Verktoyene[static_cast<int32>(Verktoy) - 1].Hjelp) + TEXT(". Right click to stop"), Flatebredde() * 0.5);
}
