// Matrasjonene i vinterpanelet: hvor mye folk spiser, hvor lenge maten da varer, og hjelp til det musa peker på. Reglene ligger i Kjerne/Rasjon.h
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace { constexpr double RADH = 18.0, HJELPH = 52.0, OVER = 18.0; } // en rad, feltet for hjelp under, og overskriften

// Det eneste stedet skjermen henter rasjonen fra. Bygd har den ikke ennå, så bare selvtesten ser panelet. Når F1 kobler den inn, svares det med bygdas egen her og i Velgrasjon
const rasjon::Rasjon* ASkog::Rasjonen() const { return bProverasjon ? &Proverasjon : nullptr; }

// Regnes ut én gang per bilde, så musa og tegningen er enige
void ASkog::StellRasjoner()
{
	Rasjonrader.Reset(); Rasjonh = 0.0; const rasjon::Rasjon* Ra = Rasjonen(); if (!Ra) return;
	Matbygd = rasjon::Bygda(); for (const Folk& F : Bygd.folk) ++(F.barn ? Matbygd.barn : Matbygd.voksne); Matbygd.mat = Bygd.Mat(); Matbygd.dag = Bygd.Dag(); Matbygd.tilVaar = VinterIgjen();
	const bool bSpar = rasjon::Raadet(*Ra, Matbygd) == rasjon::Raad::Spar; if (bSpar && !bSparte && Matbygd.tilVaar) Meld({TEXT("The food will not last until spring"), TEXT("i_3"), Farge(0xffd9a0)}); bSparte = bSpar;
	if (!bSpar && Ra->valg == rasjon::Porsjon::Full) return; // det er nok mat, og ingenting å velge
	Rasjonrader.Add(rasjon::Porsjon::Full); if (Matbygd.barn || Ra->valg == rasjon::Porsjon::BarnaForst) Rasjonrader.Add(rasjon::Porsjon::BarnaForst); Rasjonrader.Add(rasjon::Porsjon::Halv);
	Rasjonh = OVER + Rasjonrader.Num() * (RADH + MELLOM) + HJELPH;
}

ASkog::FBoks ASkog::Rasjonboks(int32 I) const { return {Vintersted() + FVector2D(8.0, VH + OVER + I * (RADH + MELLOM)), FVector2D(VB - 16.0, RADH)}; }
int32 ASkog::RasjonUnder(FVector2D Skjerm) const
{
	if (Rasjonh <= 0.0 || !Vinterpanel() || PanelUnder(Skjerm)) return -1; const FVector2D F = TilFlate(Skjerm);
	for (int32 I = 0; I < Rasjonrader.Num(); ++I) if (Rasjonboks(I).Har(F)) return I; return -1;
}
void ASkog::Velgrasjon(int32 I)
{
	if (!Rasjonrader.IsValidIndex(I) || !Rasjonen() || Rasjonen()->valg == Rasjonrader[I]) return;
	Lyd->Spill(rasjon::Velg(Proverasjon, Rasjonrader[I], Bygd.Dag()) ? ELyd::Kort : ELyd::Feil);
}

void ASkog::TegnRasjoner()
{
	const rasjon::Rasjon* Ra = Rasjonen(); if (Rasjonh <= 0.0 || !Ra) return;
	const FVector2D H = Vintersted() + FVector2D(10.0, VH); const double Br = VB - 20.0; const int32 Over = Dra == EDra::Ingen ? RasjonUnder(Mus) : -1; const FLinearColor Svak = Farge(0x8f9cc4);
	P->Flate(H, FVector2D(Br, 1), Farge(0x3a4a78, 0.7f)); P->Tekst(TEXT("Meals"), H + FVector2D(0, 6), Farge(Gull)); P->Tekst(TEXT("Food lasts"), H + FVector2D(Br, 6), Svak, 1.0, 1.0);
	bool bLaast = false; const int32 Trengs = FMath::Max(Matbygd.tilVaar, rasjon::LITE);
	for (int32 I = 0; I < Rasjonrader.Num(); ++I)
	{
		const rasjon::Porsjon V = Rasjonrader[I]; const bool bValgt = V == Ra->valg, bKan = bValgt || rasjon::KanVelge(*Ra, V, Matbygd.dag); bLaast |= !bKan;
		const FBoks K = Rasjonboks(I); const int32 N = rasjon::DagerMat(V, Matbygd); const FString Dager = N ? FString::Printf(TEXT("%d %s"), N, N == 1 ? TEXT("day") : TEXT("days")) : FString(TEXT("under 1 day"));
		P->Panel(K.Sted, K.Str, bValgt ? Farge(Gull) : Farge(Over == I && bKan ? 0x3a4f86 : Panelfarge, bKan ? 1.0f : 0.45f), 0.0);
		P->Tekst(UTF8_TO_TCHAR(rasjon::Navn(V)), K.Sted + FVector2D(8, 5), bValgt ? Farge(Morkt) : bKan ? Farge(Krem) : Svak, 1.0, 0.0, !bValgt);
		P->Tekst(Dager, K.Sted + FVector2D(K.Str.X - 8, 5), bValgt ? Farge(Morkt) : N >= Trengs ? Farge(0x8ff0b4) : Farge(0xff8a7c), 1.0, 1.0, !bValgt);
	}
	// feltet under: hjelp til raden musa er over, og ellers det som er lurt å vite nå
	const bool bNok = rasjon::Raadet(*Ra, Matbygd) == rasjon::Raad::Nok;
	const FString T = Over >= 0 ? FString(UTF8_TO_TCHAR(rasjon::Hjelp(Rasjonrader[Over]))) : bNok ? FString(TEXT("There is enough for full meals again")) : bLaast ? FString(TEXT("You can change this again tomorrow")) : Matbygd.tilVaar ? FString::Printf(TEXT("%d %s until spring"), Matbygd.tilVaar, Matbygd.tilVaar == 1 ? TEXT("day") : TEXT("days")) : FString(TEXT("Eat less now, and the food lasts longer"));
	TArray<FString> Ordene; T.ParseIntoArray(Ordene, TEXT(" ")); FString L; double Y = VH + Rasjonh - HJELPH + 3.0; const auto Skriv = [&] { P->Tekst(L, Vintersted() + FVector2D(10.0, Y), Over < 0 && bNok ? Farge(0x8ff0b4) : Svak); Y += 12.0; };
	for (const FString& O : Ordene) { const FString Ny = L.IsEmpty() ? O : L + TEXT(" ") + O; if (!L.IsEmpty() && P->Bredde(Ny) > Br) { Skriv(); L = O; } else L = Ny; } if (!L.IsEmpty()) Skriv();
}
