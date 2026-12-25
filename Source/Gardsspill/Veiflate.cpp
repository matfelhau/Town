// Steinveier og bruer på skjermen: hvordan de ligger på bakken, verktøyet Road, og det folk ønsker seg. Reglene står i Kjerne/Veiarbeid.cpp, bildene kommer fra Verktoy/vei.js, og linjen med knappene er i Verktoyflate.cpp.
// Man drar en rekke som for muren. Der rekken krysser vann, blir det bru, så ett verktøy er nok
#include "Tegnehjelp.h"

#include <algorithm>

using namespace gard;
using namespace tegning;

namespace
{
constexpr double SER_ETTER = 4.0;      // sekunder mellom hver gang det spørres hva folk ønsker seg, når verktøyet er framme
constexpr int32 SPOR_HVER = 6;         // så mange dager går det minst mellom hver gang spillet sier fra om et ønske
constexpr float PLAN = 0.45f, SVAK = 0.38f; // hvor godt det som er bestilt, og det folk ønsker seg, synes
constexpr const TCHAR* STRAND = TEXT("Drag from shore to shore to build a bridge");
constexpr const TCHAR* HJORNE = TEXT("A bridge has to be straight");
constexpr const TCHAR* VILVEI = TEXT("People wish for a stone road here");
constexpr const TCHAR* VILBRU = TEXT("People wish for a bridge here");
constexpr double RUTEN = 32.0;         // piksler, som ASkog::R
const FIntPoint MOT[4] = {FIntPoint(0, -1), FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0)}; // nord, øst, sør, vest

FVector2D Midt(int32 X, int32 Y) { return FVector2D(X + 0.5, Y + 0.5) * RUTEN; }
// Bildene av en vei: <slag>_hel, og <slag>_k<hjørne><form> for hver kvarte rute, se Verktoy/vei.js. Slag er et tall i veinett::Slag, men aldri en bru
const FIntPoint HJ[4] = {FIntPoint(-1, -1), FIntPoint(1, -1), FIntPoint(1, 1), FIntPoint(-1, 1)}; // nordvest, nordøst, sørøst, sørvest
enum : int32 { HELT, OVER, OVER_FYLT, SIDE, SIDE_FYLT, RUNDT, SKRAATT, FYLT, OVER_SPOR, SIDE_SPOR, FORMER };
const FString& Veibilde(int32 Slag, int32 Hjorne, int32 Form, int32 X, int32 Y) // hjørne -1 er en hel rute
{
	static const TArray<FString> Navn = [] { TArray<FString> Ut; for (const TCHAR* const Hva : {TEXT("vei"), TEXT("bru"), TEXT("grus"), TEXT("gate")}) for (int32 U = 0; U < 2; ++U) { const TCHAR* const E = U ? TEXT("_1") : TEXT(""); Ut.Add(FString::Printf(TEXT("%s_hel%s"), Hva, E));
		for (int32 K = 0; K < 4; ++K) for (int32 F = 0; F < FORMER; ++F) { const bool bGrus = Hva[0] == TEXT('g') && Hva[1] == TEXT('r'); const int32 G = bGrus || F < OVER_SPOR ? F : F == OVER_SPOR ? OVER : SIDE; Ut.Add(FString::Printf(TEXT("%s_k%d%d%s"), Hva, K, G, G == HELT || G == OVER || G == SIDE || G >= OVER_SPOR ? E : TEXT(""))); } } return Ut; }();
	constexpr int32 N = 1 + 4 * FORMER; return Navn[(Slag * 2 + ((X + Y) & 1)) * N + (Hjorne < 0 ? 0 : 1 + Hjorne * FORMER + Form)];
}
const TCHAR* const BRUA[2] = {TEXT("bru0"), TEXT("bru1")};
const TCHAR* const ENDEN[4] = {TEXT("bru_ende0"), TEXT("bru_ende1"), TEXT("bru_ende2"), TEXT("bru_ende3")};
FString Antall(int32 N, const TCHAR* Hva) { return FString::Printf(TEXT("%d %s"), N, Hva); }
FString Pris(int32 Vei, int32 Bru)
{
	const auto& V = veinett::Koster(veinett::Slag::Vei); const auto& B = veinett::Koster(veinett::Slag::Bru); FString Ut; if (Vei) Ut = Antall(Vei * V.antall, TEXT("stone")); if (Bru) Ut += (Vei ? TEXT(", ") : TEXT("")) + Antall(Bru * B.antall, TEXT("wood")); return Ut;
}
}

// ------------------------------------------------ på bakken
// Det som ligger i ruten, eller skal ligge der når det bestilte er ferdig. Ingen er -1
int32 ASkog::Veislag(int32 X, int32 Y, bool bBestilt) const
{
	if (bBestilt && !Bygd.veier.bestilt.empty()) if (const auto I = Bygd.veier.bestilt.find({X - Bygd.HjorneX(), Y - Bygd.HjorneY()}); I != Bygd.veier.bestilt.end()) return static_cast<int32>(I->second.slag); // stein som er bestilt over grus
	const veinett::Slag* S = Bygd.Veien(X, Y); return S ? static_cast<int32>(*S) : -1;
}

// Går brua oppover? Den går den veien den når land i begge ender. Paa sier hva som ligger i en rute
bool ASkog::Bruopp(int32 X, int32 Y, TFunctionRef<int32(int32, int32)> Paa) const
{
	constexpr int32 BRU = static_cast<int32>(veinett::Slag::Bru); int32 Lengde[2] = {0, 0}, Ender[2] = {0, 0};
	for (int32 I = 0; I < 4; ++I) { int32 N = 1; while (N <= veinett::MAKS_BRU && Paa(X + MOT[I].X * N, Y + MOT[I].Y * N) == BRU) ++N; const int32 A = X + MOT[I].X * N, B = Y + MOT[I].Y * N; Lengde[!(I & 1)] += N; Ender[!(I & 1)] += !Bygd.Vann(A, B) && !Bygd.Vad(A, B); }
	return Ender[1] != Ender[0] ? Ender[1] > Ender[0] : Lengde[1] > Lengde[0];
}

// Én rute, slik den ser ut sammen med det Paa sier ligger rundt. Selv er det som ligger i den, når det er noe annet enn det Paa sier
void ASkog::TegnVeirute(int32 X, int32 Y, TFunctionRef<int32(int32, int32)> Paa, const FStil& Stil, int32 Selv)
{
	constexpr int32 BRU = static_cast<int32>(veinett::Slag::Bru); const bool bV = Sno > 0.5; const int32 Her = Selv >= 0 ? Selv : Paa(X, Y); if (Her < 0) return; const FVector2D M = Midt(X, Y);
	if (Her == BRU) { P->Figur(BRUA[Bruopp(X, Y, Paa)], bV, M, Stil); return; }
	// Hjørnet i en rute uten vei fylles når det er vei på begge sidene av det, så en vei på skrå får en rett kant. Ikke ute i vannet og ikke på jordene
	const auto Er = [&](int32 A, int32 B) { return Paa(A, B) >= 0; };
	const auto Fyll = [&](int32 A, int32 B, int32 DX, int32 DY) { if (Er(A, B)) return false; const int32 S = Paa(A + DX, B), T = Paa(A, B + DY); if (S < 0 || T < 0 || S == BRU || T == BRU || Bygd.Vann(A, B) || Bygd.Vad(A, B)) return false; const Ting* Q = Bygd.Paa(A, B); return !Q || Q->slag != Slag::Aaker; };
	bool Nabo[4]; for (int32 I = 0; I < 4; ++I) Nabo[I] = Er(X + MOT[I].X, Y + MOT[I].Y); const bool bOpp = Nabo[0] && Nabo[2] && !Nabo[1] && !Nabo[3], bBort = Nabo[1] && Nabo[3] && !Nabo[0] && !Nabo[2];
	if (Nabo[0] && Nabo[1] && Nabo[2] && Nabo[3]) { P->Figur(*Veibilde(Her, -1, HELT, X, Y), bV, M, Stil); return; }
	for (int32 K = 0; K < 4; ++K)
	{
		const int32 A = HJ[K].X, B = HJ[K].Y; const bool bOver = Nabo[B < 0 ? 0 : 2], bSide = Nabo[A < 0 ? 3 : 1]; const FVector2D Kvart = FVector2D(A, B) * (RUTEN * 0.25);
		const int32 Form = bOver && bSide ? HELT : bSide ? (Fyll(X, Y + B, A, -B) ? OVER_FYLT : bBort ? OVER_SPOR : OVER) : bOver ? (Fyll(X + A, Y, -A, B) ? SIDE_FYLT : bOpp ? SIDE_SPOR : SIDE) : Fyll(X, Y + B, -A, -B) || Fyll(X + A, Y, -A, -B) ? SKRAATT : RUNDT;
		P->Figur(*Veibilde(Her, K, Form, X, Y), bV, M + Kvart, Stil);
		if (!bOver && Fyll(X, Y + B, A, -B)) P->Figur(*Veibilde(Her, B < 0 ? (A < 0 ? 3 : 2) : (A < 0 ? 0 : 1), FYLT, X, Y + B), bV, Midt(X, Y + B) + FVector2D(A, -B) * (RUTEN * 0.25), Stil); // hvert fylte hjørne har én vei rett over eller under seg, og den tegner det
	}
}
// Plankene på land, der ei bru i ruten slutter. Tegnes etter veien, så de ligger oppå den
void ASkog::TegnBruender(int32 X, int32 Y, TFunctionRef<int32(int32, int32)> Paa, const FStil& Stil)
{
	if (Paa(X, Y) != static_cast<int32>(veinett::Slag::Bru)) return; const bool bOpp = Bruopp(X, Y, Paa);
	for (int32 I = bOpp ? 0 : 1; I < 4; I += 2) if (const int32 A = X + MOT[I].X, B = Y + MOT[I].Y; Paa(A, B) != static_cast<int32>(veinett::Slag::Bru) && !Bygd.Vann(A, B) && !Bygd.Vad(A, B)) P->Figur(ENDEN[I], Sno > 0.5, Midt(A, B), Stil);
}

// Det som er lagt, og svakere det som er bestilt. Rett over bakken, så folk, trær og skygger kommer oppå
void ASkog::TegnVeier(const FIntRect& O)
{
	if (Bygd.veier.Tom()) return; const int32 HX = Bygd.HjorneX(), HY = Bygd.HjorneY();
	const bool bTorg = Bytrinnet.HarBunn() && Bytrinnet.Trinn() >= static_cast<int32>(bytrinn::Trinn::By); // plassen i en by er en del av torget, så det er ingen kantstein mot den
	const auto Alle = [this, bTorg](int32 X, int32 Y) { const int32 S = Veislag(X, Y, true); return S < 0 && bTorg && Bytrinnet.Dekker(Midt(X, Y)) ? static_cast<int32>(veinett::Slag::Gate) : S; };
	const auto Hver = [&](const auto& Kart, auto Gjor) { for (int32 X = O.Min.X; X <= O.Max.X; ++X) for (auto I = Kart.lower_bound({X - HX, O.Min.Y - HY}); I != Kart.end() && I->first.first == X - HX && I->first.second <= O.Max.Y - HY; ++I) Gjor(X, I->first.second + HY, I->second); }; // kartene er sortert etter kolonne
	const auto Stil = [this](int32 X, int32 Y) { FStil S; const FVector2D M = Midt(X, Y); S.Tone = Lys(M.X, M.Y); return S; };
	const auto Plan = [&](int32 X, int32 Y, const veinett::Post& Q) { FStil S = Stil(X, Y); S.Tone.A *= PLAN + 0.4f * (1.0f - static_cast<float>(Q.igjen) / veinett::Koster(Q.slag).arbeid); return S; };
	Hver(Bygd.veier.lagt, [&](int32 X, int32 Y, veinett::Slag S) { TegnVeirute(X, Y, Alle, Stil(X, Y), static_cast<int32>(S)); });
	Hver(Bygd.veier.bestilt, [&](int32 X, int32 Y, const veinett::Post& Q) { TegnVeirute(X, Y, Alle, Plan(X, Y, Q)); });
	Hver(Bygd.veier.lagt, [&](int32 X, int32 Y, veinett::Slag) { TegnBruender(X, Y, Alle, Stil(X, Y)); });
	Hver(Bygd.veier.bestilt, [&](int32 X, int32 Y, const veinett::Post& Q) { TegnBruender(X, Y, Alle, Plan(X, Y, Q)); });
}

// ------------------------------------------------ det folk ønsker seg
// Lyden: hva skrittene går på, og om den som bygger, legger en stein i en vei. Bruer hamres som alt annet
EUnderlag ASkog::Underlaget(int32 X, int32 Y) const { const veinett::Slag* S = Bygd.veier.lagt.empty() ? nullptr : Bygd.Veien(X, Y); return !S ? EUnderlag::Mark : *S == veinett::Slag::Bru ? EUnderlag::Planke : EUnderlag::Stein; }
bool ASkog::LeggerStein(const Folk& F) const
{
	if (F.plan.gjor != Gjor::Arbeid || F.plan.jobb != Jobb::Bygg || F.plan.sted < 0) return false;
	const auto I = Bygd.veier.bestilt.find({F.plan.sted % Bygd.B - Bygd.HjorneX(), F.plan.sted / Bygd.B - Bygd.HjorneY()}); return I != Bygd.veier.bestilt.end() && I->second.slag != veinett::Slag::Bru;
}

int32 ASkog::FVeiplan::Bruruter() const { int32 N = 0; for (const Bygd::Brusted& B : Bruer) N += FMath::Abs(B.x1 - B.x0) + FMath::Abs(B.y1 - B.y0) - 1; return N; }
int32 ASkog::FVeiplan::Paa(int32 X, int32 Y) const
{
	for (const auto& Q : Vei) if (Q.first == X && Q.second == Y) return static_cast<int32>(veinett::Slag::Vei);
	for (const Bygd::Brusted& B : Bruer) if (B.x0 == B.x1 ? X == B.x0 && Y > FMath::Min(B.y0, B.y1) && Y < FMath::Max(B.y0, B.y1) : Y == B.y0 && X > FMath::Min(B.x0, B.x1) && X < FMath::Max(B.x0, B.x1)) return static_cast<int32>(veinett::Slag::Bru);
	return -1;
}

void ASkog::SeVeionsker() { Onsketid = Tid + SER_ETTER; Vegonske = {Bygd.Veiforslag(), {}, {}, nullptr}; Bruonske = {}; if (const Bygd::Brusted B = Bygd.Bruforslag(); B.spart) Bruonske.Bruer.push_back(B); }

// Kalles i hvert steg. Er verktøyet framme, holdes ønskene ferske. Ellers spørres det én gang om dagen, og sies fra om ei bru når lageret har det som trengs. Veiene legger de selv, se Kjerne/Veivekst.cpp
void ASkog::StellVeionsker()
{
	if (Veiverktoy()) { if (Tid >= Onsketid || Onsketid - Tid > SER_ETTER) SeVeionsker(); return; }
	const int32 Dag = Bygd.Dag(); if (Veidag < 0) Veidag = Dag + 1; if (Dag < Veidag || Bygd.strid.flokk || Start > 0.0) return;
	Veidag = Dag + 1; if (!Bygd.veier.bestilt.empty()) return; SeVeionsker(); // de har nok å gjøre med det som alt er bestilt
	const int32 Bru = Bruonske.Bruruter(); if (!Bru || Bygd.Antall(VED) < Bru * veinett::Koster(veinett::Slag::Bru).antall + Bygd.VedPerNatt() * 2) return;
	const Bygd::Brusted B = Bruonske.Bruer[0];
	FMelding M; M.Tekst = VILBRU; M.Ikon = TEXT("r_hammer"); M.Tone = Farge(Gull); M.Sted = Midt((B.x0 + B.x1) / 2, (B.y0 + B.y1) / 2); M.bPerson = false; M.Gjelder = [this] { return Bygd.veier.bestilt.empty(); }; Meld(MoveTemp(M)); Veidag = Dag + SPOR_HVER;
}
// Ønsket i ruten, eller ingenting
const ASkog::FVeiplan* ASkog::Onsket(int32 X, int32 Y) const { for (const FVeiplan* O : {&Bruonske, &Vegonske}) if (O->Paa(X, Y) >= 0) return O; return nullptr; }

// ------------------------------------------------ verktøyet
// Det draget blir til: rutene med vei, bruene, og rutene der det ikke går. Et klikk på noe folk ønsker seg, gir hele ønsket
ASkog::FVeiplan ASkog::Veiplan(const std::vector<std::pair<int, int>>& Rekke) const
{
	if (Rekke.size() == 1) if (const FVeiplan* O = Onsket(Rekke[0].first, Rekke[0].second))
	{
		FVeiplan Ut; Ut.bOnske = true; for (const auto& Q : O->Vei) if (Bygd.HindringVei(Q.first, Q.second) == Byggfeil::Ingen) Ut.Vei.push_back(Q);
		for (const Bygd::Brusted& B : O->Bruer) if (Bygd.HindringBru(B.x0, B.y0, B.x1, B.y1) == Byggfeil::Ingen) Ut.Bruer.push_back(B); if (!Ut.Vei.empty() || !Ut.Bruer.empty()) return Ut;
	}
	FVeiplan Ut; const int32 N = static_cast<int32>(Rekke.size()); const auto Vaat = [&](int32 I) { return Bygd.Vann(Rekke[I].first, Rekke[I].second) || Bygd.Vad(Rekke[I].first, Rekke[I].second); }; const auto Er = [&](int32 I) { const int32 S = Veislag(Rekke[I].first, Rekke[I].second, true); return S >= 0 && (S != static_cast<int32>(veinett::Slag::Grus) || !Bygd.Veien(Rekke[I].first, Rekke[I].second)); }; // en grusvei kan få stein
	const auto Galt = [&](int32 I, const TCHAR* Hvorfor) { Ut.Galt.push_back(Rekke[I]); if (!Ut.Feil) Ut.Feil = Hvorfor; }; std::vector<bool> Broet(static_cast<size_t>(N) + 1, false); // ruter på land som ei ny bru når
	for (int32 I = 0; I < N; ++I)
	{
		if (!Vaat(I) || Er(I)) continue; int32 J = I; while (J + 1 < N && Vaat(J + 1) && !Er(J + 1)) ++J;
		const auto Feil1 = [&](const TCHAR* Hvorfor) { for (int32 K = I; K <= J; ++K) Galt(K, Hvorfor); };
		if (!I || J == N - 1 || Vaat(I - 1) || Vaat(J + 1)) Feil1(STRAND);
		else
		{
			const auto [X0, Y0] = Rekke[I - 1]; const auto [X1, Y1] = Rekke[J + 1]; static const FString Lang = FString::Printf(TEXT("Too wide for a bridge. It can cross %d tiles"), veinett::MAKS_BRU);
			if (X0 != X1 && Y0 != Y1) Feil1(HJORNE); else if (J - I + 1 > veinett::MAKS_BRU) Feil1(*Lang);
			else if (const Byggfeil F = Bygd.HindringBru(X0, Y0, X1, Y1); F != Byggfeil::Ingen) Feil1(Grunnen(F)); else { Ut.Bruer.push_back({X0, Y0, X1, Y1, 0}); Broet[I - 1] = Broet[J + 1] = true; }
		}
		I = J;
	}
	// landet på den andre siden av ei bru i draget kan nås når den er ferdig
	for (int32 I = 1; I < N; ++I) if (Broet[I - 1] && !Vaat(I - 1) && !Vaat(I)) Broet[I] = true;
	for (int32 I = N - 2; I >= 0; --I) if (Broet[I + 1] && !Vaat(I + 1) && !Vaat(I)) Broet[I] = true;
	for (int32 I = 0; I < N; ++I) if (!Vaat(I) && !Er(I)) { const Byggfeil F = Bygd.HindringVei(Rekke[I].first, Rekke[I].second); if (F == Byggfeil::Ingen || (F == Byggfeil::IngenVei && Broet[I])) Ut.Vei.push_back(Rekke[I]); else Galt(I, Grunnen(F)); }
	return Ut;
}
const TCHAR* ASkog::Grunnen(Byggfeil F) { static TMap<int32, FString> Ord; FString& S = Ord.FindOrAdd(static_cast<int32>(F)); if (S.IsEmpty()) S = UTF8_TO_TCHAR(Bygd::Tekst(F)); return *S; }

// Reglene spørres bare når rekken er en annen eller noe er lagt, ikke i hvert bilde
void ASkog::SeVei() { std::vector<std::pair<int, int>> Ny = Drarekke(); const size_t Alt = Bygd.veier.lagt.size() * 1000 + Bygd.veier.bestilt.size(); if (Ny == Veiruter && Alt == Veitall && Tid < Veifersk) return; Veiruter = std::move(Ny); Veitall = Alt; Veifersk = Tid + 0.5; Veiplanen = Veiplan(Veiruter); }

int32 ASkog::BrukVei()
{
	const FVeiplan V = Veiplan(Drarekke()); int32 N = 0; for (const Bygd::Brusted& B : V.Bruer) if (Bygd.LeggBru(B.x0, B.y0, B.x1, B.y1)) N += FMath::Abs(B.x1 - B.x0) + FMath::Abs(B.y1 - B.y0) - 1; // bruene først, for de åpner den andre siden
	N += Bygd.LeggVei(V.Vei); Veiruter.clear(); Onsketid = 0.0; return N;
}

// Remove tar bort det som er bestilt og ikke lagt. Ei bru går bort hel
std::vector<std::pair<int, int>> ASkog::Bestiltvei(const FIntRect& O) const
{
	std::vector<std::pair<int, int>> Ut; if (Bygd.veier.bestilt.empty()) return Ut; const int32 HX = Bygd.HjorneX(), HY = Bygd.HjorneY();
	for (const auto& [Q, B] : Bygd.veier.bestilt) if (const int32 X = Q.first + HX, Y = Q.second + HY; X >= O.Min.X && X <= O.Max.X && Y >= O.Min.Y && Y <= O.Max.Y) Ut.push_back({X, Y}); return Ut;
}
int32 ASkog::Angrevei(const FIntRect& O) { int32 N = 0; for (const auto& [X, Y] : Bestiltvei(O)) N += Bygd.AngreVei(X, Y); return N; }

void ASkog::TegnVeiverktoy() // i verden, over tingene
{
	// ønskene er svake, og blir sterkere når musa er over
	const float Puls = SVAK + 0.08f * static_cast<float>(FMath::Sin(Tid * 3.0)); SeVei(); const bool bPeker = !PaaFlate(Mus) && Mus.X >= 0.0;
	const auto Tegn = [this](const FVeiplan& V, const FLinearColor& Tone)
	{
		const auto Paa = [&](int32 X, int32 Y) { const int32 Q = V.Paa(X, Y); return Q >= 0 ? Q : Veislag(X, Y, true); }; FStil S; S.Tone = Tone; std::vector<std::pair<int, int>> Bru;
		for (const Bygd::Brusted& B : V.Bruer) { const int32 L = FMath::Abs(B.x1 - B.x0) + FMath::Abs(B.y1 - B.y0), DX = (B.x1 - B.x0) / L, DY = (B.y1 - B.y0) / L; for (int32 I = 1; I < L; ++I) Bru.push_back({B.x0 + I * DX, B.y0 + I * DY}); }
		for (const std::vector<std::pair<int, int>>* A : {&V.Vei, static_cast<const std::vector<std::pair<int, int>>*>(&Bru)}) for (const auto& [X, Y] : *A) TegnVeirute(X, Y, Paa, S); for (const auto& [X, Y] : Bru) TegnBruender(X, Y, Paa, S);
	};
	if (!Veiplanen.bOnske || !bPeker) for (const FVeiplan* O : {&Vegonske, &Bruonske}) { Tegn(*O, FLinearColor(1.0f, 0.95f, 0.7f, Puls)); for (const auto& [X, Y] : O->Vei) P->Flate(Midt(X, Y) - 2.0, FVector2D(4, 4), Farge(Gull, 0.9f)); for (const Bygd::Brusted& B : O->Bruer) { const FVector2D A = Midt(B.x0, B.y0), D = Midt(B.x1, B.y1); const int32 L = FMath::Abs(B.x1 - B.x0) + FMath::Abs(B.y1 - B.y0); for (int32 I = 1; I < L; ++I) P->Flate(FMath::Lerp(A, D, static_cast<double>(I) / L) - 2.0, FVector2D(4, 4), Farge(Gull, 0.9f)); } }
	if ((Dra != EDra::Omraade && (Dra != EDra::Ingen || !bPeker)) || Veiruter.empty()) return;
	const FVeiplan& V = Veiplanen; const int32 Vei = static_cast<int32>(V.Vei.size()), Bru = V.Bruruter(); Tegn(V, V.bOnske ? FLinearColor(1.0f, 0.95f, 0.7f, 0.9f) : FLinearColor(0.8f, 1.0f, 0.8f, 0.85f)); for (const auto& [X, Y] : V.Galt) P->Flate(FVector2D(X, Y) * R + 1.0, FVector2D(R - 2, R - 2), Farge(Rodt, 0.5f));
	if (Vei || Bru) { Omraadetekst = V.bOnske ? FString(Bru ? VILBRU : VILVEI) + TEXT(". Click to say yes: ") : Bru && Vei ? FString::Printf(TEXT("Road and bridge, %d long: "), Vei + Bru) : FString::Printf(TEXT("%s, %d long: "), Bru ? TEXT("Bridge") : TEXT("Road"), Vei + Bru); Omraadetekst += Pris(Vei, Bru); }
	else if (V.Feil) Omraadetekst = V.Feil; else return; // alt er lagt fra før
	if ((Vei || Bru) && V.Feil && !V.bOnske) Omraadetekst += FString(TEXT(". ")) + V.Feil; // noe av draget går ikke, og da skal det stå hvorfor
	Skilt(Omraadetekst, Midt(Veiruter.back().first, Veiruter.back().second) - FVector2D(0, 34), Farge(!Vei && !Bru ? Rodt : V.Feil || V.bOnske ? Gull : Gront));
}
