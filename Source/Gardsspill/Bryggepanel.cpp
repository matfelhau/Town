// Panelet for brygga: hvem som fisker der, handelsbåten og hva den vil bytte, og knappen som river den. Nederst er brygga fiskerne ønsker seg. Reglene står i Kjerne/Brygge.cpp
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double BRED = 204.0, BAATEN = 104.0, HOY = 212.0; // panelet, der båten begynner under de tre plassene, og hele høyden
constexpr int32 SPOR_HVER = 6, FAST = 3; constexpr double SER_ETTER = 2.0; // så mange dager går det minst mellom hver gang spillet sier fra om ønsket, så mange dager på rad må de ha ønsket seg den, og så mange sekunder mellom hver gang det ses etter mens brygga holdes
constexpr const TCHAR* VILBRYGGE = TEXT("People wish for a dock here");
const FLinearColor Svak = UPensel::Farge(0x8f9cc4);
const TCHAR* Godset(int32 G) { return G == nabo::Mat ? TEXT("food") : G == nabo::Ved ? TEXT("wood") : TEXT("stone"); }
const TCHAR* Godsbilde(int32 G) { return Varefigur[G == nabo::Mat ? FISK : G == nabo::Ved ? VED : STEIN]; }
}

FVector2D ASkog::Bryggemaal() const { return FVector2D(BRED, HOY); }
TArray<ASkog::FTallsted> ASkog::Bryggeknapper(const Ting& T) const
{
	const FBoks B = Hytteboks(); TArray<FTallsted> Ut; if (Bygd.baat.dager > 0) Ut.Add({BAATBYTT, {B.Sted + FVector2D(BRED - 64.0, BAATEN + 22.0), FVector2D(55.0, 18.0)}}); // aldri en knapp når ingen er her
	Ut.Add({BRYGGERIV, {B.Sted + FVector2D(9.0, BAATEN + 56.0), FVector2D(BRED - 18.0, 18.0)}}); return Ut;
}
bool ASkog::Bryggeknapp(int32 Nr) { if (Nr == BAATBYTT) { if (Folkets(selvstyre::Omraade::Handel)) return true; const bool bGikk = Bygd.Baathandel(1); if (bGikk) Lyd->Spill(ELyd::Handel); return bGikk; } if (Folkets(selvstyre::Omraade::Bygging)) return true; return Bygd.RivBrygge(Hytte, !Bygd.Rives(Hytte)); }

void ASkog::TegnBryggepanel(const Ting& T, FVector2D H)
{
	const handelsbaat::Baat& B = Bygd.baat; const int32 Over = HytteknappUnder(Mus), Kan = Bygd.Baatpartier(); P->Flate(H + FVector2D(10, BAATEN - 3), FVector2D(BRED - 20, 1), Farge(0x3a4a78));
	if (B.dager > 0)
	{
		const handelsbaat::Handel& V = B.handel; const int32 Om = B.last[static_cast<size_t>(V.selger)]; P->Tekst(FString::Printf(TEXT("Boat from %s, %s"), UTF8_TO_TCHAR(Bygd.utland.byer[static_cast<size_t>(B.by)].navn.c_str()), B.dager == 1 ? TEXT("leaves tomorrow") : *FString::Printf(TEXT("here %d days"), B.dager)), H + FVector2D(10, BAATEN + 4), Farge(Gull));
		double X = 10.0; const auto Post = [&](const FString& Tekst, int32 G) { const FVector2D L = H + FVector2D(X, BAATEN + 22); P->Tekst(Tekst, L + FVector2D(0, 5), Farge(Krem)); X += P->Bredde(Tekst) + 22.0; Ikon(Godsbilde(G), H + FVector2D(X - 11.0, BAATEN + 31), 0.7); };
		Post(FString::Printf(TEXT("Get %d"), V.antall), V.selger); Post(FString::Printf(TEXT("for %d"), V.pris), V.vil);
		P->Tekst(Om < V.antall ? FString(TEXT("Sold out")) : FString::Printf(TEXT("%d %s aboard"), Om, Godset(V.selger)), H + FVector2D(10, BAATEN + 42), Svak);
	}
	else P->Tekst(TEXT("Trading boats can call here"), H + FVector2D(10, BAATEN + 10), Svak);
	for (const FTallsted& K : Bryggeknapper(T))
	{
		const bool bBytt = K.Nr == BAATBYTT, bPaa = !Bygd.Folkene(bBytt ? selvstyre::Omraade::Handel : selvstyre::Omraade::Bygging) && (!bBytt || Kan > 0), bO = Over == K.Nr && bPaa; P->Panel(K.Boks.Sted, K.Boks.Str, bBytt ? Farge(bO ? Gull : bPaa ? Gront : 0x3a4a78) : Farge(bO ? 0xd84a40 : Panelfarge), 0.0);
		P->Tekst(bBytt ? TEXT("Trade") : Bygd.Rives(T.id) ? TEXT("Keep the dock") : TEXT("Take it down"), K.Boks.Sted + FVector2D(K.Boks.Str.X * 0.5, 5), bBytt && bO ? Farge(Morkt) : bPaa ? FLinearColor::White : Svak, 1.0, 0.5);
	}
}

// ------------------------------------------------ brygga fiskerne ønsker seg
// Kalles i hvert steg. Holdes en brygge over kartet, er ønsket ferskt. Ellers spørres det én gang om dagen, og sies fra når lageret har det som trengs
void ASkog::StellBryggeonske()
{
	if (Dra == EDra::Bygg && DraSlag == Slag::Brygge) { if (Tid >= Bryggetid || Bryggetid - Tid > SER_ETTER) { Bryggetid = Tid + SER_ETTER; Bryggeonske = Bygd.Bryggeforslag(); } return; }
	Bryggetid = 0.0; const int32 Dag = Bygd.Dag(); if (Bryggedag < 0) Bryggedag = Dag + 1; if (Dag < Bryggedag || Bygd.strid.flokk || Start > 0.0) return; if (Bygd.Folkene(selvstyre::Omraade::Bygging)) { Bryggeonske = {}; Bryggerad = 0; return; } // da bygger de den selv
	Bryggedag = Dag + 1; Bryggeonske = Bygd.Bryggeforslag(); Bryggerad = Bryggeonske.fiskere ? Bryggerad + 1 : 0; if (Bryggerad < FAST) return; // målt i 72 bygder: bygges den før fisket er fast, koster den mer mat enn den gir
	int Ved, Stein; Bygd::Pris(Slag::Brygge, Ved, Stein); if (Bygd.Antall(VED) < Ved + Bygd.VedPerNatt() * 2) return;
	FMelding M; M.Tekst = VILBRYGGE; M.Ikon = TEXT("r_hammer"); M.Tone = Farge(Gull); M.Sted = FVector2D(Bryggeonske.x + 1.5, Bryggeonske.y + 1.5) * R; M.bPerson = false; M.Gjelder = [this, X = Bryggeonske.x, Y = Bryggeonske.y] { return Bygd.Bryggeside(X, Y) != 0; }; Meld(MoveTemp(M)); Bryggedag = Dag + SPOR_HVER; // står det noe der, er saken over
}

void ASkog::TegnBryggeonske(FIntPoint Peker)
{
	if (!Bryggeonske.fiskere) return; const FIntPoint O(Bryggeonske.x, Bryggeonske.y);
	if (Peker != O) { FStil K; K.Tone = FLinearColor(1.0f, 0.95f, 0.7f, static_cast<float>(0.62 + 0.12 * FMath::Sin(Tid * 3.0))); FBryggeflate::TegnOmriss(*P, O.X, O.Y, Bygd.Bryggeside(O.X, O.Y), K); }
	Skilt(VILBRYGGE, FVector2D(O.X + 1.5, O.Y) * R - FVector2D(0, 20), Farge(Gull));
}
