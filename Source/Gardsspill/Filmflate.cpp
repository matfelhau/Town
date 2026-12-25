// Bildet som følger historien når folkene styrer alt selv («Film»). Hva som vises og hvor lenge, bestemmes i Kjerne/Klipper* og Klipperkobling; her er bevegelsen, linjen nederst, og at spilleren tar over med en gang.
#include "Spill.h"
#include "Tegnehjelp.h"
#include "Kjerne/Klipperkobling.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double HVILE = 10.0, MUS = 4.0; // sekunder uten mus og taster før filmen går videre, og så langt musa må flyttes for å telle
constexpr double GLIR = 1.0, MORKNER = 0.45, FRITT = 14.0; // hvor rolig bildet glir, hvor lenge det mørkner før et langt hopp, og så mye en person kan gå fram og tilbake uten at bildet følger med
constexpr double SAMMEN = 5.0; // ruter to kan stå fra hverandre og begge være midt i bildet
}

bool ASkog::Filmen() const { return bFilm && (!bTest || bFilmprov) && selvstyre::Nivaaet(Bygd.selvstyre) == selvstyre::Nivaa::Film; }
bool ASkog::Filmfri() const { return Filmen() && Start <= 0.0 && !bMeny && !bKart && !Valgt && !Folges && !Hytte && Apent == EPanel::Ingen && Dra == EDra::Ingen && Verktoy == EVerktoy::Ingen && !Nabotegning.Apent(); } // spilleren holder ikke på med noe

// Musa eller en tast: bildet stopper der det er
void ASkog::Filmstopp()
{
	if (!Filmen()) return; Filmhvile = HVILE; if (!Klipp.Naa()) return;
	Klipp.Slipp(); Kameramal = Kamera; Filmfart = FVector2D::ZeroVector; bFilmbytt = false;
}

// Stedet en scene er. Usann når ingen av dem er å se, og da blir bildet der det var
bool ASkog::Filmsted(const klipper::Scene& S, FVector2D& Ut) const
{
	const auto Hvor = [this](int32 Id) -> const FVis* { return klipper::Synlig(Bygd, Id) ? Vis.Find(Id) : nullptr; };
	if (const FVis* A = S.folk.empty() ? nullptr : Hvor(S.folk[0])) { const FVis* B = S.folk.size() > 1 ? Hvor(S.folk[1]) : nullptr; Ut = (B && FVector2D::Distance(A->Sted, B->Sted) < SAMMEN * R ? (A->Sted + B->Sted) * 0.5 : A->Sted) - FVector2D(0, 20); return true; }
	if (S.x < 0) return false; Ut = (FVector2D(S.x, S.y) + 0.5) * R; return true;
}

void ASkog::StellFilm(double Dt)
{
	if (!Filmen()) { if (Klipp.Nummer()) Klipp.Nullstill(); Filmmorke = 0.0; bFilmbytt = false; Filmmus = Mus; return; }
	if (Bygd.Dag() != Filmdag) { Filmdag = Bygd.Dag(); if (!Bygd.film.Tom()) { const FString N = Navn(Bygd.film.folk[0]); if (!klipper::Stell(Bygd, Bygd.film)) Meld({N.IsEmpty() ? FString(TEXT("The camera follows the whole town again")) : FString::Printf(TEXT("A year with %s is over. The camera follows the whole town again"), *N), nullptr, Farge(Krem)}); } }
	if (FVector2D::Distance(Mus, Filmmus) > MUS) { Filmmus = Mus; Filmstopp(); }
	const bool bFri = Filmfri(); if (!bMeny) Filmhvile = FMath::Max(0.0, Filmhvile - Dt);
	if (!bFri || Filmhvile > 0.0) { if (Klipp.Naa()) { Klipp.Slipp(); Kameramal = Kamera; Filmfart = FVector2D::ZeroVector; } bFilmbytt = false; Filmmorke = FMath::Max(0.0, Filmmorke - Dt * 6.0); return; }

	const bool bNytt = klipper::Steg(Bygd, Klipp, Fart ? Dt : 0.0); const klipper::Scene* S = Klipp.Naa(); if (!S) return;
	FVector2D Til = Filmmaal; const bool bSer = Filmsted(*S, Til);
	if (bNytt && bSer)
	{
		// er det nye stedet nesten i bildet, glir det dit. Ellers mørkner det, og er der når det lysner, så skogen ikke farer forbi
		const FVector2D D = (Til - Kameramal) * Zoom; bFilmbytt = FMath::Abs(D.X) > Vindu.X * 0.6 || FMath::Abs(D.Y) > Vindu.Y * 0.6; Filmmaal = bFilmbytt ? Kameramal : Til;
	}
	if (bFilmbytt)
	{
		Filmmorke = FMath::Min(1.0, Filmmorke + Dt / MORKNER);
		if (Filmmorke >= 1.0) { bFilmbytt = false; Filmmaal = Kameramal = Kamera = Til; Filmfart = FVector2D::ZeroVector; }
	}
	else
	{
		Filmmorke = FMath::Max(0.0, Filmmorke - Dt / MORKNER); const FVector2D D = Til - Filmmaal; if (const double L = D.Size(); L > FRITT) Filmmaal += D * (1.0 - FRITT / L);
	}
	klipper::Glid(Kameramal.X, Filmfart.X, Filmmaal.X, Dt, GLIR); klipper::Glid(Kameramal.Y, Filmfart.Y, Filmmaal.Y, Dt, GLIR);
}

// F på en person mens filmen går: bildet følger familien i et år
bool ASkog::Filmfamilie(int32 Id)
{
	if (!Filmen()) return false;
	Valgt = Folges = 0; Flere.Reset(); Apent = EPanel::Ingen; bFraListe = false; Filmhvile = 0.0; Filmmus = Mus; Klipp.Slipp();
	if (!Id) { Bygd.film = {}; Lyd->Spill(ELyd::Slipp); Meld({TEXT("The camera follows the whole town again"), nullptr, Farge(Krem)}); return true; }
	Bygd.film = klipper::Velg(Bygd, Id); Lyd->Spill(ELyd::Klikk); if (Bygd.film.Tom()) return true;
	Meld({TEXT("The camera follows ") + Navn(Id) + (Bygd.film.folk.size() > 1 ? TEXT(" and the family for a year") : TEXT(" for a year")), TEXT("hjerte"), Farge(Krem)}); return true;
}

void ASkog::TegnFilmmorke() { if (Filmmorke > 0.0) P->Flate(FVector2D::ZeroVector, FVector2D(Flatebredde(), 540.0), Farge(0x050712, static_cast<float>(FMath::SmoothStep(0.0, 1.0, Filmmorke)))); }

// Linjen nederst: hvem man ser, og hva som står på spill
void ASkog::TegnFilmlinje()
{
	const klipper::Scene* S = Klipp.Naa(); if (!S || bFilmbytt || !Filmfri() || Slaget) return; // i krig står det alt nederst hvem som kommer
	const FString N = UTF8_TO_TCHAR(S->navn.c_str()), T = UTF8_TO_TCHAR(S->tekst.c_str()), G = Bygd.film.Tom() ? FString() : FString::Printf(TEXT("With %s for %d more days"), *Navn(Bygd.film.folk[0]), FMath::Max(1, Bygd.film.til - Bygd.Dag()));
	const float Klar = static_cast<float>(FMath::Clamp(Klipp.Vist() * 2.5, 0.0, 1.0)); const double Nb = N.IsEmpty() ? 0.0 : P->Bredde(N) + 10.0, Br = Nb + P->Bredde(T) + 20.0; const FVector2D H((Flatebredde() - Br) * 0.5, 540.0 - MARG - KH - 53.0);
	P->Panel(H, FVector2D(Br, 22), Farge(Morkt, 0.88f * Klar), 2.0); if (Nb > 0.0) P->Tekst(N, H + FVector2D(10, 7), Farge(Gull, Klar)); P->Tekst(T, H + FVector2D(10 + Nb, 7), Farge(Krem, Klar));
	if (G.IsEmpty()) return;
	const double Gb = P->Bredde(G) + 74.0; const FVector2D Q((Flatebredde() - Gb) * 0.5, H.Y - 22.0); P->Panel(Q, FVector2D(Gb, 20), Farge(Morkt, 0.8f), 2.0); P->Tekst(G, Q + FVector2D(9, 6), Farge(0x8f9cc4)); P->Panel(Q + FVector2D(Gb - 54, 2), FVector2D(16, 16), Farge(Krem), 0.0); P->Tekst(TEXT("F"), Q + FVector2D(Gb - 46, 6), Farge(Morkt), 1.0, 0.5, false); P->Tekst(TEXT("stop"), Q + FVector2D(Gb - 9, 6), Farge(0x8f9cc4), 1.0, 1.0);
}
