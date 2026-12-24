// Knappene til de store skjermene ved siden av varene, og lappene under dagen for saker som venter på svar. Hva som venter, regnes ut i Kjerne/Saker.h
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace { constexpr double SAKH = 32.0, SAKMELLOM = 5.0, INN = 30.0; } // høyden på en lapp, luften mellom dem, og der teksten begynner

// ------------------------------------------------ knappene
void ASkog::TegnKnapper()
{
	const int32 Over = KnappUnder(Mus);
	const auto Bunn = [&](const FBoks& K, bool bPaa, int32 Nr) { P->Panel(K.Sted, K.Str, bPaa ? Farge(Gull) : Over == Nr ? Farge(0x3a4f86) : Farge(Morkt, 0.88f), 2.0); return bPaa ? Farge(Morkt) : Over == Nr ? FLinearColor::White : Farge(Krem); };
	{ const FBoks K = Tallikon(); const FLinearColor C = Bunn(K, Apent == EPanel::Tall, 5); for (int32 I = 0; I < 3; ++I) { const double H = 5.0 + I * 4.0; P->Flate(K.Sted + FVector2D(6.0 + I * 5.0, 18.5 - H), FVector2D(3.5, H), C); } }
	{
		// et brettet kart: tre felter, det midterste litt lavere og grønt, med en rød prikk der bygda er
		const FBoks K = Kartikon(); const FLinearColor C = Bunn(K, bKart, 7);
		P->Flate(K.Sted + FVector2D(5.0, 5.5), FVector2D(5.0, 12.0), C); P->Flate(K.Sted + FVector2D(10.5, 7.5), FVector2D(5.0, 12.0), Farge(0x8ff0b4)); P->Flate(K.Sted + FVector2D(16.0, 5.5), FVector2D(5.0, 12.0), C); P->Flate(K.Sted + FVector2D(13.0, 11.0), FVector2D(3.0, 3.0), Farge(Rodt));
	}
	{ const FBoks K = Nyttikon(); const FLinearColor C = Bunn(K, Apent == EPanel::Nytt, 8); for (int32 I = 0; I < 3; ++I) { P->Flate(K.Sted + FVector2D(5.0, 6.0 + I * 5.0), FVector2D(3, 3), I || Apent == EPanel::Nytt ? C : Farge(Rodt)); P->Flate(K.Sted + FVector2D(10.0, 6.5 + I * 5.0), FVector2D(I == 1 ? 8.0 : 11.0, 2.0), C); } } // en liste
	{ // et våpenskjold med et hus i
		const FBoks K = Oversiktikon(); const FLinearColor C = Bunn(K, Apent == EPanel::Byen, 4); static const int32 Inn1[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 5}; for (int32 I = 0; I < 12; ++I) P->Flate(K.Sted + FVector2D(7.0 + Inn1[I], 6.0 + I), FVector2D(12.0 - 2 * Inn1[I], 1.0), C);
		const FLinearColor M = Apent == EPanel::Byen ? Farge(Gull) : Farge(Morkt); for (int32 I = 0; I < 4; ++I) P->Flate(K.Sted + FVector2D(12.5 - I, 8.0 + I), FVector2D(1.0 + 2 * I, 1.0), M); P->Flate(K.Sted + FVector2D(10.5, 12.0), FVector2D(5.0, 3.0), M);
	}
	if (!Bygd.utland.byer.empty()) { const FBoks K = Aandikon(); Bunn(K, Apent == EPanel::Aand, 9); FStil S; S.Skala = FVector2D(0.42, 0.42); P->Figur(TEXT("tegnfugl_hvit"), K.Sted + FVector2D(K.Str.X * 0.5, 19.5), S); } // den hvite fuglen
	if ((Over == 4 && Apent != EPanel::Byen) || (Over == 5 && Apent != EPanel::Tall) || (Over == 7 && !bKart) || (Over == 8 && Apent != EPanel::Nytt) || (Over == 9 && Apent != EPanel::Aand)) // navnet, og tasten som gjør det samme
	{
		const FBoks K = Over == 4 ? Oversiktikon() : Over == 5 ? Tallikon() : Over == 7 ? Kartikon() : Over == 8 ? Nyttikon() : Aandikon(); const double Y = MARG + TOPP + 6.0, X = Knapphint(Over == 4 ? TEXT("Overview") : Over == 5 ? TEXT("Statistics") : Over == 7 ? TEXT("Map") : Over == 8 ? TEXT("What happened") : TEXT("Send a sign"), K.Sted.X + K.Str.X * 0.5);
		P->Panel(FVector2D(X, Y + 3.0), FVector2D(14, 14), Farge(Krem), 0.0); P->Tekst(Over == 4 ? TEXT("O") : Over == 5 ? TEXT("P") : Over == 7 ? TEXT("M") : Over == 8 ? TEXT("N") : TEXT("G"), FVector2D(X + 7.0, Y + 5.0), Farge(Morkt), 1.0, 0.5, false);
	}
}

// ------------------------------------------------ sakene
void ASkog::StellSaker()
{
	Saker.Reset(); if (!Hentsaker) return;
	std::vector<saker::Sak> S = Hentsaker(); saker::Ordne(S); for (saker::Sak& Q : S) Saker.Add(MoveTemp(Q));
}

ASkog::FBoks ASkog::Sakboks(int32 I) const
{
	double B = 180.0; for (const saker::Sak& S : Saker) B = FMath::Max3(B, INN + P->Bredde(UTF8_TO_TCHAR(S.tittel.c_str())) + 10.0 + P->Bredde(UTF8_TO_TCHAR(S.frist.c_str())) + 9.0, INN + P->Bredde(UTF8_TO_TCHAR(S.linje.c_str())) + 9.0);
	const double Alle = Saker.Num() * (SAKH + SAKMELLOM); FVector2D H(Flatebredde() - MARG - B, MARG + DAGH + 6.0);
	// under forrådet når det vises, eller ved siden av når det ikke er plass over byggemenyen
	if (Apent == EPanel::Aand) H = FVector2D(Aandboks().Sted.X - 6.0 - B, Aandboks().Sted.Y); // tegnene fra ånden står der
	if (Vinterpanel()) { const double Under = Vintersted().Y + VH + Rasjonh + 6.0; if (Under + Alle <= (Apent == EPanel::Bygg ? Byggmeny() : Byggknapp()).Sted.Y) H.Y = Under; else H = FVector2D(Vintersted().X - 6.0 - B, Vintersted().Y); }
	return {H + FVector2D(0, I * (SAKH + SAKMELLOM)), FVector2D(B, SAKH)};
}

// Statistikken ligger over lappene. En lapp som havner bak den, tegnes ikke, så den ikke stikker fram ved kanten
bool ASkog::Sakskjult(int32 I) const { return Apent == EPanel::Tall && Sakboks(I).Treffer(Tallboks()); }

int32 ASkog::SakUnder(FVector2D Skjerm) const // -1 når det ikke er noen lapp der, eller når noe annet ligger over
{
	const FVector2D F = TilFlate(Skjerm); if (Saker.IsEmpty() || Nabotegning.Midt() || bMeny || bKart || Start > 0.0 || PanelUnder(Skjerm) || HyttepanelUnder(Skjerm) || SkolepanelUnder(Skjerm) || KropanelUnder(Skjerm) || AakerpanelUnder(Skjerm) || ListeUnder(Skjerm) || ByggmenyUnder(Skjerm) || VaremenyUnder(Skjerm) || PlassUnder(Skjerm) || (Apent == EPanel::Nytt && Nyttboks().Har(F)) || (Apent == EPanel::Stille && Stilleboks().Har(F))) return -1;
	for (int32 I = 0; I < Saker.Num(); ++I) if (!Sakskjult(I) && Sakboks(I).Har(F)) return I;
	return -1;
}

void ASkog::Sakklikk(int32 I)
{
	if (!Saker.IsValidIndex(I)) return;
	const saker::Sak S = Saker[I]; Apne(EPanel::Ingen); Lyd->Spill(ELyd::Klikk); if (Apnesak) Apnesak(S);
}

void ASkog::TegnSaker()
{
	if (Nabotegning.Midt()) return; // panelet for andre byer rekker inn under dem, og viser selv hvem som venter
	const int32 Over = Dra == EDra::Ingen ? SakUnder(Mus) : -1;
	for (int32 I = 0; I < Saker.Num(); ++I)
	{
		if (Sakskjult(I)) continue; const saker::Sak& S = Saker[I]; const FBoks K = Sakboks(I); const FLinearColor Kant = Farge(S.fare ? Rodt : 0x9fd4ff), Tone = Farge(S.fare ? 0xff8a7c : 0x9fd4ff); const FVector2D H = K.Sted;
		P->Panel(H - FVector2D(1.5, 1.5), K.Str + FVector2D(3, 3), Kant, 2.0); P->Panel(H, K.Str, Farge(Over == I ? Panelfarge : Morkt), 0.0);
		if (S.fare) { P->Panel(H + FVector2D(9, 9), FVector2D(14, 14), Farge(Rodt), 0.0); P->Tekst(TEXT("!"), H + FVector2D(16, 11), FLinearColor::White, 1.0, 0.5); } else if (S.ikon.empty()) { P->Panel(H + FVector2D(9, 9), FVector2D(14, 14), Farge(0x9fd4ff), 0.0); P->Tekst(TEXT("?"), H + FVector2D(16, 11), Farge(Morkt), 1.0, 0.5, false); } else Ikon(UTF8_TO_TCHAR(S.ikon.c_str()), H + FVector2D(16, 16), 0.9);
		P->Tekst(UTF8_TO_TCHAR(S.tittel.c_str()), H + FVector2D(INN, 5), Tone); P->Tekst(UTF8_TO_TCHAR(S.frist.c_str()), H + FVector2D(K.Str.X - 9.0, 5), S.dager <= 1 ? Farge(Gull) : FLinearColor::White, 1.0, 1.0); P->Tekst(UTF8_TO_TCHAR(S.linje.c_str()), H + FVector2D(INN, 18), Farge(0x8f9cc4));
	}
}
