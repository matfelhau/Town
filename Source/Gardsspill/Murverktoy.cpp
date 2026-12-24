// Verktøyene Wall og Gate, og riving av mur med Remove. Reglene er i Kjerne/Mur.cpp, bildene i Murbilde.cpp, og linjen med knappene i Verktoyflate.cpp
#include "Murbilde.h"
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr int32 LENGST = 60;   // ruter mur eller vei i ett drag. Reglene ser på alle sammen, så en lengre rekke ville merkes på farten
constexpr int32 RETT = 4;      // fra så mange ruter blir en liten skjevhet i draget rettet ut
constexpr const TCHAR* TRENGERPORT = TEXT("Nobody could get out. Leave room for a gate");
constexpr const TCHAR* SETTPORT = TEXT("The wall is not closed yet. Put a gate in the gap");

FString Hindret(Byggfeil B) { return B == Byggfeil::Stenger ? FString(TRENGERPORT) : FString(UTF8_TO_TCHAR(Bygd::Tekst(B))); }
Slag Muren(const Ting* T) { return !T ? Slag::Tre : T->slag == Slag::Tomt ? T->blir : T->slag; } // en byggeplass regnes som det den blir
}

bool ASkog::Murverktoy() const { return Verktoy == EVerktoy::Mur || Verktoy == EVerktoy::Port; }

// Rekken følger musa som en vinkel: først den lengste veien, så den korteste. To drag blir en ring. Ruter som alt har mur, hoppes over, så man kan begynne på en som står
std::vector<std::pair<int, int>> ASkog::Drarekke() const
{
	const FIntPoint Til = Rute(TilVerden(Mus)), Fra = Dra == EDra::Omraade ? Omraadefra : Til; int32 DX = Til.X - Fra.X, DY = Til.Y - Fra.Y;
	if (FMath::Abs(DY) == 1 && FMath::Abs(DX) >= RETT) DY = 0;
	if (FMath::Abs(DX) == 1 && FMath::Abs(DY) >= RETT) DX = 0;
	const bool bBort = FMath::Abs(DX) >= FMath::Abs(DY); const int32 Forst = bBort ? FMath::Abs(DX) : FMath::Abs(DY), Alt = FMath::Min(FMath::Abs(DX) + FMath::Abs(DY), LENGST - 1), SX = DX < 0 ? -1 : 1, SY = DY < 0 ? -1 : 1;
	std::vector<std::pair<int, int>> Ut;
	for (int32 I = 0; I <= Alt; ++I) { const int32 A = FMath::Min(I, Forst), C = I - A, X = Fra.X + SX * (bBort ? A : C), Y = Fra.Y + SY * (bBort ? C : A); Ut.push_back({X, Y}); }
	return Ut;
}
std::vector<std::pair<int, int>> ASkog::Murrekke() const { std::vector<std::pair<int, int>> Ut = Drarekke(); std::erase_if(Ut, [this](const auto& Q) { return Bygd::ErMur(Muren(Bygd.Paa(Q.first, Q.second))); }); return Ut; }

// Reglene spørres bare når rekken er en annen, ikke i hvert bilde
void ASkog::SeMur()
{
	std::vector<std::pair<int, int>> Ny = Murrekke(); if (Ny == Murruter && Murfeil.size() == Ny.size()) return;
	Murruter = std::move(Ny); Murfeil = Bygd.HindringMur(Murruter);
}

// Der porten skal stå når musa er her: den veien muren går, og helst i den. Slag er Mur når det alt står en port her
ASkog::FPortsted ASkog::Portsted() const
{
	const FIntPoint Q = Rute(TilVerden(Mus)); FPortsted Best; Best.Feil = Byggfeil::Opptatt; Best.X = Q.X; Best.Y = Q.Y; if (Muren(Bygd.Paa(Q.X, Q.Y)) == Slag::Port) { Best.bFinnes = true; return Best; }
	int32 Mest = MIN_int32; const auto Er = [&](int32 X, int32 Y) { return Bygd::ErMur(Muren(Bygd.Paa(X, Y))) ? 1 : 0; };
	for (const bool bOpp : {false, true}) for (int32 Bak = 0; Bak < 2; ++Bak)
	{
		const int32 DX = bOpp ? 0 : 1, DY = bOpp ? 1 : 0, X = Q.X - Bak * DX, Y = Q.Y - Bak * DY; const Byggfeil F = Bygd.HindringPort(X, Y, bOpp); int32 P1 = F == Byggfeil::Ingen ? 20 : 0;
		for (int32 I = 0; I < 2; ++I) P1 += 2 * Er(X + I * DX, Y + I * DY) - 4 * (Er(X + I * DX + DY, Y + I * DY + DX) + Er(X + I * DX - DY, Y + I * DY - DX)); // mur på tvers ville endt mot døra
		P1 += 3 * (Er(X - DX, Y - DY) + Er(X + 2 * DX, Y + 2 * DY)); if (P1 > Mest) { Mest = P1; Best.X = X; Best.Y = Y; Best.bOpp = bOpp; Best.Feil = F; }
	}
	return Best;
}

int32 ASkog::Portene() const { int32 N = static_cast<int32>(Bygd.Alle(Slag::Port).size()); for (const int Id : Bygd.Alle(Slag::Tomt)) N += Bygd.ting.at(Id).blir == Slag::Port; return N; } // også de som ikke er bygget ennå

// Setter ned det som er vist. Sier hvor mange det ble
int32 ASkog::BrukMur()
{
	if (Verktoy == EVerktoy::Port) { const FPortsted S = Portsted(); return Bygd.ByggPort(S.X, S.Y, S.bOpp) >= 0 ? 1 : 0; }
	const std::vector<std::pair<int, int>> L = Murrekke(); const std::vector<Byggfeil> F = Bygd.HindringMur(L); const int32 N = Bygd.ByggMur(L); Murruter.clear(); Murfeil.clear();
	if (std::find(F.begin(), F.end(), Byggfeil::Stenger) != F.end()) { bool bSagt = false; for (const FMelding& M : Meldinger) bSagt |= M.Tekst == SETTPORT; if (!bSagt) { FMelding M; M.Tekst = SETTPORT; M.Ikon = TEXT("r_hammer"); M.Tone = Farge(Gull); M.Gjelder = [this, Har = Portene()] { return Portene() == Har; }; Meld(MoveTemp(M)); } }
	return N;
}

// Mur og port i firkanten som skal rives, eller som er merket og skal få stå likevel
std::vector<int> ASkog::Murene(const FIntRect& O, bool bMerket) const
{
	std::vector<int> Ut; for (int32 Y = O.Min.Y; Y <= O.Max.Y; ++Y) for (int32 X = O.Min.X; X <= O.Max.X; ++X) if (const Ting* T = Bygd.Paa(X, Y); T && Bygd::ErMur(Muren(T)) && Bygd.Kjent(X, Y) && Bygd.Rives(T->id) == bMerket && std::find(Ut.begin(), Ut.end(), T->id) == Ut.end()) Ut.push_back(T->id);
	return Ut;
}
int32 ASkog::Riv(const std::vector<int>& Hvem, bool bPaa)
{
	std::vector<std::pair<int, int>> L; for (const int Id : Hvem) if (const auto T = Bygd.ting.find(Id); T != Bygd.ting.end() && Bygd::ErMur(Muren(&T->second))) L.push_back({T->second.x, T->second.y}); return Bygd.RivMur(L, bPaa);
}

void ASkog::TegnMurverktoy() // i verden, over tingene
{
	const bool bV = Sno > 0.5; int V = 0, St = 0; const auto Rod = [this](int32 X, int32 Y) { P->Flate(FVector2D(X, Y) * R + 1.0, FVector2D(R - 2, R - 2), Farge(Rodt, 0.5f)); }; const auto Tone = [](bool bOk) { return bOk ? FLinearColor(0.8f, 1.0f, 0.8f, 0.85f) : FLinearColor(1.0f, 0.4f, 0.4f, 0.6f); };
	if (Verktoy == EVerktoy::Port)
	{
		const FPortsted S = Portsted(); if (S.bFinnes) return; const bool bOk = S.Feil == Byggfeil::Ingen; if (!bOk) for (int32 I = 0; I < 2; ++I) Rod(S.X + (S.bOpp ? 0 : I), S.Y + (S.bOpp ? I : 0));
		FStil K; K.Tone = Tone(bOk); for (int32 Del = S.bOpp ? 0 : 1; Del < 2; ++Del) FMurbilde::Port(*P, S.X, S.Y, S.bOpp, Del, FMurbilde::EPort::Aapen, bV, K);
		Bygd::Pris(Slag::Port, V, St); Omraadetekst = bOk ? FString::Printf(TEXT("Gate: %d wood"), V) : Hindret(S.Feil); Skilt(Omraadetekst, FVector2D(S.X + (S.bOpp ? 0.5 : 1.0), S.Y - 1.6) * R, Farge(bOk ? Gront : Rodt)); return;
	}
	SeMur(); if (Murruter.empty()) return;
	const auto Staar = [this](int32 X, int32 Y) { if (Bygd::ErMur(Muren(Bygd.Paa(X, Y)))) return true; for (size_t I = 0; I < Murruter.size(); ++I) if (Murruter[I] == std::pair<int, int>(X, Y)) return Murfeil[I] == Byggfeil::Ingen; return false; };
	std::vector<size_t> Nord(Murruter.size()); for (size_t I = 0; I < Nord.size(); ++I) Nord[I] = I; std::sort(Nord.begin(), Nord.end(), [this](size_t A, size_t B) { return Murruter[A].second < Murruter[B].second; }); // de nordligste først, så stokkene dekker riktig
	int32 Er = 0; Byggfeil Feil1 = Byggfeil::Ingen;
	for (const size_t I : Nord)
	{
		const auto [X, Y] = Murruter[I]; const Byggfeil F = Murfeil[I]; if (F == Byggfeil::Ingen) { ++Er; FStil K; K.Tone = Tone(true); FMurbilde::Mur(*P, X, Y, FMurbilde::Maske(X, Y, Staar), 1.0, bV, K); continue; }
		if (Feil1 == Byggfeil::Ingen || F == Byggfeil::Stenger) Feil1 = F; // det viktigste å si er at det trengs en port
		if (F != Byggfeil::Stenger) Rod(X, Y);
	}
	for (size_t I = 0; I < Murruter.size(); ++I) if (Murfeil[I] == Byggfeil::Stenger) P->Flate(FVector2D(Murruter[I].first, Murruter[I].second) * R + 1.0, FVector2D(R - 2, R - 2), Farge(Gull, 0.75f + 0.2f * static_cast<float>(FMath::Sin(Tid * 6.0)))); // sist, så muren ved siden av ikke dekker den
	Bygd::Pris(Slag::Mur, V, St); Omraadetekst = Er ? FString::Printf(TEXT("Wall, %d long: %d wood"), Er, Er * V) : Hindret(Feil1); if (Er && Feil1 == Byggfeil::Stenger) Omraadetekst += FString(TEXT(". ")) + TRENGERPORT;
	Skilt(Omraadetekst, FVector2D(Murruter.back().first + 0.5, Murruter.back().second - 1.1) * R, Farge(!Er ? Rodt : Feil1 == Byggfeil::Stenger ? Gull : Gront));
}
