// Panelet for brygga: hvem som fisker der, handelsbåten og hva den vil bytte, og knappen som river den. Reglene står i Kjerne/Brygge.cpp
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double BRED = 204.0, BAATEN = 104.0, HOY = 212.0; // panelet, der båten begynner under de tre plassene, og hele høyden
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
bool ASkog::Bryggeknapp(int32 Nr) { if (Nr == BAATBYTT) { const bool bGikk = Bygd.Baathandel(1); if (bGikk) Lyd->Spill(ELyd::Kort); return bGikk; } return Bygd.RivBrygge(Hytte, !Bygd.Rives(Hytte)); }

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
		const bool bBytt = K.Nr == BAATBYTT, bPaa = !bBytt || Kan > 0, bO = Over == K.Nr && bPaa; P->Panel(K.Boks.Sted, K.Boks.Str, bBytt ? Farge(bO ? Gull : bPaa ? Gront : 0x3a4a78) : Farge(bO ? 0xd84a40 : Panelfarge), 0.0);
		P->Tekst(bBytt ? TEXT("Trade") : Bygd.Rives(T.id) ? TEXT("Keep the dock") : TEXT("Take it down"), K.Boks.Sted + FVector2D(K.Boks.Str.X * 0.5, 5), bBytt && bO ? Farge(Morkt) : bPaa ? FLinearColor::White : Svak, 1.0, 0.5);
	}
}
