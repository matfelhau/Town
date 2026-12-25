#include "Meny.h"
#include "Peker.h"
#include "Tegnehjelp.h"
#include "Utvikler.h"

#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/FileManager.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "InputKeyEventArgs.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Widgets/SWidget.h"

using namespace gard;
using namespace tegning;
using arkiv::Svar;

namespace
{
constexpr int32 LENGST = 22; // bokstaver i et navn
constexpr double RADH = 62.0, RADL = 66.0, NYTTB = 440.0, NYTTL = 17.0; // NYTT: bredden på teksten og høyden på en linje i versjonshistorikken
constexpr double VALGY = 48.0, VALGH = 32.0; // den første raden i innstillingene, og avstanden til den neste
// Siden med taster. | skiller tastene, og det siste er en kort forklaring. Tester/taster.js sjekker at listen stemmer med tastene i koden
constexpr double STYREY = 114.0, STYREH = 38.0; // det første området på siden om hvem som bestemmer, og avstanden til det neste
constexpr double TASTY = 48.0, TASTH = 22.0;
const struct { const TCHAR *Hva, *Taster, *Mer; } Tastene[] = {
	{TEXT("Look around"), TEXT("W|A|S|D"), TEXT("or drag the ground")}, {TEXT("Zoom"), TEXT("Mouse wheel"), TEXT("")}, {TEXT("Go to the campfire"), TEXT("H"), TEXT("")}, {TEXT("Pause"), TEXT("Space"), TEXT("")},
	{TEXT("Go back"), TEXT("Esc"), TEXT("or right-click")}, {TEXT("Pick several people"), TEXT("Shift"), TEXT("and click them")}, {TEXT("Follow someone"), TEXT("F"), TEXT("after you click them")}, {TEXT("Show all names"), TEXT("Alt"), TEXT("hold it down")},
	{TEXT("Tools"), TEXT("1 - 8"), TEXT("")}, {TEXT("Build"), TEXT("B"), TEXT("")}, {TEXT("People"), TEXT("J"), TEXT("in a bigger town")}, {TEXT("Map"), TEXT("M"), TEXT("")}, {TEXT("Overview"), TEXT("O"), TEXT("")}, {TEXT("Statistics"), TEXT("P"), TEXT("")}, {TEXT("What happened"), TEXT("N"), TEXT("")}, {TEXT("Other towns"), TEXT("T"), TEXT("")}, {TEXT("Send a sign"), TEXT("G"), TEXT("")}};
const TCHAR* Bynavn[] = {TEXT("Mossford"), TEXT("Fernhollow"), TEXT("Alderwick"), TEXT("Pinewater"), TEXT("Emberfield"), TEXT("Brackenholt"), TEXT("Thistledown"), TEXT("Owlbridge"), TEXT("Hearthglen"), TEXT("Birchmere"), TEXT("Lanternwood"), TEXT("Foxhollow"), TEXT("Stonebrook"), TEXT("Willowend"), TEXT("Cinderbrook"), TEXT("Larkspur")};
const TCHAR* Vintre[] = {TEXT("Gentle"), TEXT("Normal"), TEXT("Hard")}; static_assert(UE_ARRAY_COUNT(Vintre) == static_cast<int32>(Vanskelighet::Antall));
const TCHAR* Aarstider[] = {TEXT("spring"), TEXT("summer"), TEXT("autumn"), TEXT("winter")};
FString Folketall(int32 N) { return N == 1 ? FString(TEXT("1 person")) : FString::Printf(TEXT("%d people"), N); }
FString Bildenokkel(const std::string& Fil) { return TEXT("lagret_") + Ord8(Fil); }
}

FMeny::FMeny(ASkog& InSkog) : S(InSkog) { S.P->Les(TEXT("forside"), FPaths::ProjectContentDir() / TEXT("Bilder/forside.png"), 3); LesNyheter(); }

// Versjonshistorikken. Den siste utgaven spilleren har sett, huskes i whatsnew_seen.txt
void FMeny::SettNyeste() { Sett = Utgaver[0].nummer; FFileHelper::SaveStringToFile(Ord8(Sett), *S.Fil(TEXT("whatsnew_seen.txt"))); }
void FMeny::LesNyheter()
{
	FString T; std::string Galt; FFileHelper::LoadFileToString(T, *(FPaths::ProjectContentDir() / TEXT("Bilder/whatsnew.txt")), FFileHelper::EHashOptions::None, FILEREAD_Silent); Utgaver = nyheter::Les(Ord8(T), Galt); if (!Galt.empty()) UE_LOG(LogTemp, Error, TEXT("whatsnew.txt, %s"), *Ord8(Galt));
	FString Q; if (FFileHelper::LoadFileToString(Q, *S.Fil(TEXT("whatsnew_seen.txt")), FFileHelper::EHashOptions::None, FILEREAD_Silent)) Sett = Ord8(Q.TrimStartAndEnd());
}

// ------------------------------------------------ åpne og lukke
void FMeny::Si(const FString& T, bool bFeil) { Sagt = T; bSagtFeil = bFeil; Sagttid = 0.0; if (bFeil) S.Lyd->Spill(ELyd::Feil); }

void FMeny::Les()
{
	for (const FLagret& L : Lagrede) S.P->Glem(Bildenokkel(L.Fil));
	Lagrede = S.Lagring->Alle(); for (const FLagret& L : Lagrede) if (const FString F = S.Lagring->Bildefil(L.Fil); IFileManager::Get().FileExists(*F)) S.P->Les(Bildenokkel(L.Fil), F);
	// de automatiske kan ikke lagres over for hånd
	Liste = Side == ESide::Lagre ? Lagrede.FilterByPredicate([](const FLagret& L) { return !L.Hode.selv && L.Fil.compare(0, 5, "auto-") != 0 && !Kopi(L); }) : Lagrede; Rull = FMath::Clamp(Rull, 0, FMath::Max(0, Liste.Num() - Synlige()));
}
bool FMeny::HarKopi(const FLagret& L) const { const std::string Linje = L.Fil.compare(0, 5, "auto-") == 0 ? L.Fil.substr(5) : L.Hode.linje; return !Linje.empty() && Lagrede.ContainsByPredicate([&](const FLagret& Q) { return Q.Kan() && Q.Fil != L.Fil && Q.Fil.compare(0, 6 + Linje.size(), "back-" + Linje + "-") == 0; }); }
const FLagret* FMeny::Nyeste() const { return Lagrede.FindByPredicate([](const FLagret& L) { return L.Kan(); }); }

void FMeny::Apne(ESide Ny)
{
	if (Side == ESide::Ingen && Ny == ESide::Pause) { S.Valgt = 0; S.Apent = ASkog::EPanel::Ingen; S.Dra = ASkog::EDra::Ingen; }
	Side = Ny; S.bMeny = true; S.bNede = false; Nede = -1; Rull = 0; Spor = ESpor::Ingen; bLikevel = false; if (Ny != ESide::Pause && Ny != ESide::Hjem) Sagttid = 1e9;
	if (Ny == ESide::Hent || Ny == ESide::Lagre || Ny == ESide::Hjem) Les();
	if (Ny == ESide::Lagre) { Navn = Ord8(S.Lagring->Naa.by); bHelNavn = true; } if (Ny == ESide::Ny) { Navn = Bynavn[FMath::RandRange(0, UE_ARRAY_COUNT(Bynavn) - 1)]; bHelNavn = true; }
	if (Ny == ESide::Nytt)
	{
		static const TCHAR* M[] = {TEXT("January"), TEXT("February"), TEXT("March"), TEXT("April"), TEXT("May"), TEXT("June"), TEXT("July"), TEXT("August"), TEXT("September"), TEXT("October"), TEXT("November"), TEXT("December")}; Nyhetslinjer.Reset();
		for (const nyheter::Utgave& U : Utgaver)
		{
			if (!Nyhetslinjer.IsEmpty()) Nyhetslinjer.AddDefaulted(); FNyhetslinje H; H.Tekst = TEXT("Version ") + Ord8(U.nummer); H.Dato = FString::Printf(TEXT("%d %s %d"), U.dag, M[U.maaned - 1], U.aar); H.bNy = nyheter::Nyere(U.nummer, Sett); Nyhetslinjer.Add(H);
			for (const nyheter::Linje& L : U.linjer) { TArray<FString> Ord1; Ord8(L.tekst).ParseIntoArrayWS(Ord1); FNyhetslinje N; N.bRettet = L.rettet; N.bForste = true; for (const FString& O : Ord1) { const FString Med = N.Tekst.IsEmpty() ? O : N.Tekst + TEXT(" ") + O; if (N.Tekst.IsEmpty() || S.P->Bredde(Med) <= NYTTB) N.Tekst = Med; else { Nyhetslinjer.Add(N); N.bForste = false; N.Tekst = O; } } Nyhetslinjer.Add(N); }
		}
		if (Usett()) SettNyeste();
	}
}
void FMeny::Lukk() { Side = ESide::Ingen; bFramside = false; S.bMeny = S.bNede = false; Sagttid = 1e9; for (const FLagret& L : Lagrede) S.P->Glem(Bildenokkel(L.Fil)); Lagrede.Reset(); Liste.Reset(); }

void FMeny::TilForsiden()
{
	S.bSpiller = false; bFramside = true; Apne(ESide::Hjem); Bygd B; bool bFant = false;
	if (Sett.empty() && Lagrede.IsEmpty() && !Utgaver.empty()) SettNyeste(); // den som aldri har spilt før, har ikke gått glipp av noe
	for (const FLagret& L : Lagrede) if (L.Kan()) if (const Svar Q = S.Lagring->Hent(L.Fil, B); Q == Svar::Hel || Q == Svar::Reserve) { bFant = true; break; }
	// «Continue» åpner den nyeste som er hel. Er det ikke den aller nyeste, skal spilleren vite det
	if (!Lagrede.IsEmpty()) { const FLagret For = Lagrede[0]; Les(); if (Lagrede[0].Fil == For.Fil && !Lagrede[0].Kan()) Si(Lagrede[0].Svar == Svar::Nyere ? TEXT("Your newest save needs a newer version of the game") : bFant ? TEXT("Your newest save is damaged. Continue opens the one before it") : TEXT("Your newest save is damaged and can't be opened"), true); }
	if (bFant) S.Bygd = MoveTemp(B); else S.Bygd.NyVerden(static_cast<uint32>(FMath::RandRange(1, 9999)), 41);
	S.Nullstill(false); S.Fart = 0; S.bMeny = true; Steg(0.0); S.Kamera = S.Kameramal; S.Zoom = S.Zoommal * S.Vindu.Y / 1080.0;
	if (!S.Lagring->Varsel.IsEmpty()) { Si(S.Lagring->Varsel); S.Lagring->Varsel.Reset(); }
}

// ------------------------------------------------ hvor alt står
ASkog::FBoks FMeny::Ramme() const
{
	const FVector2D M = Side == ESide::Pause ? FVector2D(224, 336) : Side == ESide::Styre ? FVector2D(440, 484) : Side == ESide::Valg ? FVector2D(360, S.Lyd->bSnakk ? 344 + VALGH : 344) : Side == ESide::Ny ? FVector2D(340, 324) : Side == ESide::Taster ? FVector2D(360, TASTY + UE_ARRAY_COUNT(Tastene) * TASTH + 50.0) : FVector2D(560, 446);
	return {FVector2D(FMath::RoundToDouble((S.Flatebredde() - M.X) * 0.5), FMath::RoundToDouble((540.0 - M.Y) * 0.5)), M};
}
int32 FMeny::Synlige() const { return Side == ESide::Nytt ? 20 : Side == ESide::Lagre ? 4 : 5; }
ASkog::FBoks FMeny::Rad(int32 I) const { const FBoks R = Ramme(); return {R.Sted + FVector2D(16, (Side == ESide::Lagre ? 118.0 : 50.0) + (I - Rull) * RADL), FVector2D(R.Str.X - 40, RADH)}; }
bool FMeny::Skrivefelt(FBoks& B) const { const FBoks R = Ramme(); if (Side == ESide::Ny) B = {R.Sted + FVector2D(20, 74), FVector2D(196, 28)}; else if (Side == ESide::Lagre) B = {R.Sted + FVector2D(16, 66), FVector2D(300, 28)}; else return false; return true; }

void FMeny::Legg()
{
	Knapper.Reset(); const FBoks R = Ramme(); const auto Ny1 = [this](int32 Id, double X, double Y, double B, double H, const FString& T) -> FKnapp& { return Knapper.Add_GetRef({Id, {FVector2D(X, Y), FVector2D(B, H)}, T}); };
	const double X = R.Sted.X, Y = R.Sted.Y, Midt = X + R.Str.X * 0.5;
	switch (Side)
	{
	case ESide::Hjem:
	{
		double Q = 150.0; const FLagret* N = Nyeste(); if (N) { FKnapp& K = Ny1(FORTSETT, 86, Q, 200, 34, TEXT("Continue")); K.bGull = true; K.Under = FString::Printf(TEXT("%s, day %d, %s"), *Ord8(N->Hode.by), N->Hode.dag, *Folketall(N->Hode.folk)); Q += 44; }
		Ny1(NY, 86, Q, 200, 34, TEXT("New game")).bGull = !N; Ny1(HENT, 86, Q + 42, 200, 34, TEXT("Load game")).bAv = Lagrede.IsEmpty(); Ny1(VALG, 86, Q + 84, 200, 34, TEXT("Settings")); Ny1(AVSLUTT, 86, Q + 126, 200, 34, TEXT("Quit")); if (!Utgaver.empty()) Ny1(NYTT, 86, 506, 96, 24, TEXT("What's new")).bGull = Usett(); break;
	}
	case ESide::Pause:
	{
		const TPair<int32, const TCHAR*> K[] = {{FORTSETT, TEXT("Continue")}, {LAGRE, TEXT("Save game")}, {HENT, TEXT("Load game")}, {STYRE, TEXT("Who decides?")}, {VALG, TEXT("Settings")}, {HJEM, TEXT("Main menu")}, {AVSLUTT, TEXT("Quit game")}};
		for (int32 I = 0; I < UE_ARRAY_COUNT(K); ++I) { FKnapp& Kn = Ny1(K[I].Key, Midt - 90, Y + 60 + I * 36, 180, 30, K[I].Value); if (K[I].Key == LAGRE && S.Utvikler->Prove()) { Kn.bAv = true; Kn.Tekst = TEXT("Test town, can't be saved"); } } break;
	}
	case ESide::Valg:
		for (int32 J = 0; J < 4; ++J) if (!Skjult(J)) { for (int32 I = 0; I < 10; ++I) Ny1(STYRKE + J * 10 + I, X + 150 + I * 11, Y + Valgrad(J), 11, 24, FString()); Ny1(J ? DEMP + J - 1 : LYD, X + 280, Y + Valgrad(J), 56, 24, (J ? Lyddel(J - 1).bAv : S.Lyd->bStille) ? TEXT("Off") : TEXT("On")); }
		Ny1(SKJERM, X + 150, Y + Valgrad(4), 186, 24, Vindu() ? TEXT("In a window") : TEXT("Full screen"));
		{ FKnapp& K = Ny1(STORRELSE, X + 150, Y + Valgrad(5), 186, 24, FString::Printf(TEXT("%d x %d"), FMath::RoundToInt32(S.Vindu.X), FMath::RoundToInt32(S.Vindu.Y))); K.bAv = !Vindu(); }
		Ny1(AUTO, X + 150, Y + Valgrad(6), 186, 24, S.Autodager == 1 ? FString(TEXT("Every day")) : S.Autodager ? FString::Printf(TEXT("Every %d days"), S.Autodager) : FString(TEXT("Only when you leave")));
		Ny1(PEKER, X + 150, Y + Valgrad(7), 186, 24, S.Musepeker->Stor() ? TEXT("Large") : TEXT("Normal"));
		Ny1(TASTER, Midt - 126, Y + R.Str.Y - 38, 120, 28, TEXT("Controls")); Ny1(TILBAKE, Midt + 6, Y + R.Str.Y - 38, 120, 28, TEXT("Back")); break;
	case ESide::Ny: Ny1(ANNETNAVN, X + 224, Y + 74, 96, 28, TEXT("Another name")); for (int32 I = 0; I < UE_ARRAY_COUNT(Vintre); ++I) Ny1(VINTER + I, X + 20 + I * 102, Y + 162, 96, 26, Vintre[I]).bGull = I == static_cast<int32>(Vinter); Ny1(STYRE, X + 218, Y + 235, 102, 26, Ord8(selvstyre::Navn(bEget ? selvstyre::Nivaa::Eget : selvstyre::Nivaaet(Styrevalg)))); Ny1(TILBAKE, X + 20, Y + 278, 96, 30, TEXT("Back")); { FKnapp& K = Ny1(START, X + 200, Y + 278, 120, 30, TEXT("Start")); K.bGull = true; K.bAv = Navn.TrimStartAndEnd().IsEmpty(); } break;
	case ESide::Styre:
	{
		const selvstyre::Valg& V = Styret(); const selvstyre::Nivaa N = bEget ? selvstyre::Nivaa::Eget : selvstyre::Nivaaet(V);
		for (int32 I = 0; I < static_cast<int32>(selvstyre::Nivaa::Antall); ++I) Ny1(NIVAA + I, X + 16 + I * 69, Y + 52, 63, 26, Ord8(selvstyre::Navn(static_cast<selvstyre::Nivaa>(I)))).bGull = I == static_cast<int32>(N);
		for (int32 I = 0; I < selvstyre::OMRAADER; ++I) for (int32 F = 0; F < 2; ++F) Ny1(OMRAADE + I * 2 + F, X + 292 + F * 68, Y + STYREY + I * STYREH + 7, 62, 23, F ? TEXT("Folk") : TEXT("You")).bGull = V[static_cast<size_t>(I)] == (F == 1);
		if (N == selvstyre::Nivaa::Film) Ny1(FILMBILDE, X + 16, Y + 444, 250, 26, S.bFilm ? TEXT("The camera follows the story: On") : TEXT("The camera follows the story: Off"));
		Ny1(TILBAKE, X + 344, Y + 444, 80, 26, TEXT("Done")).bGull = true; break;
	}
	case ESide::Hent: case ESide::Lagre:
		if (Side == ESide::Lagre) { FKnapp& K = Ny1(NYLAGRING, X + 326, Y + 66, 120, 28, TEXT("Save")); K.bGull = true; K.bAv = Navn.TrimStartAndEnd().IsEmpty(); }
		for (int32 I = Rull; I < FMath::Min(Liste.Num(), Rull + Synlige()); ++I)
		{
			const FBoks Q = Rad(I); const double Hx = Q.Sted.X + Q.Str.X;
			if (Spor != ESpor::Ingen && Sporrad == I) { FKnapp& K = Ny1(JA + I, Hx - 214, Q.Sted.Y + 34, 116, 22, Spor == ESpor::Slett ? TEXT("Yes, delete") : Spor == ESpor::Over ? TEXT("Yes, save here") : TEXT("Yes, go back")); K.bRod = true; Ny1(NEI + I, Hx - 90, Q.Sted.Y + 34, 82, 22, TEXT("No, keep it")); continue; }
			Ny1(SLETT + I, Hx - 62, Q.Sted.Y + 36, 56, 20, TEXT("Delete")); Ny1(RAD + I, Q.Sted.X, Q.Sted.Y, Q.Str.X, Q.Str.Y, FString()).bAv = Side == ESide::Hent ? !Liste[I].Kan() : Liste[I].Svar == Svar::Nyere;
		}
		Ny1(TILBAKE, Midt - 60, Y + R.Str.Y - 38, 120, 28, TEXT("Back")); break;
	case ESide::Nytt: case ESide::Taster: Ny1(TILBAKE, Midt - 60, Y + R.Str.Y - 38, 120, 28, TEXT("Back")); break;
	default: break;
	}
}
bool FMeny::Skjult(int32 J) const { return J == 2 && !S.Lyd->bSnakk; }
double FMeny::Valgrad(int32 J) const { return VALGY + (J > 2 && Skjult(2) ? J - 1 : J) * VALGH; }
ULyd::FDel& FMeny::Lyddel(int32 I) const { return I == 0 ? S.Lyd->Musikk : I == 1 ? S.Lyd->Tale : S.Lyd->Effekter; }
int32 FMeny::Under(FVector2D Skjerm) const { const FVector2D F = S.TilFlate(Skjerm); for (const FKnapp& K : Knapper) if (K.B.Har(F)) return K.bAv ? -1 : K.Id; return -1; }

// ------------------------------------------------ taster og klikk
void FMeny::Tilbake() { if (Spor != ESpor::Ingen) Spor = ESpor::Ingen; else if (Side == ESide::Pause) Trykk(FORTSETT); else if (Side != ESide::Hjem) Trykk(TILBAKE); }
bool FMeny::Tast(const FInputKeyEventArgs& A)
{
	if (Side == ESide::Ingen) return false; if (Etter) return true; // på vei ut
	const bool bNed = A.Event == IE_Pressed || A.Event == IE_DoubleClick || A.Event == IE_Repeat;
	if (A.Key == EKeys::LeftMouseButton && A.Event != IE_Repeat)
	{
		if (UGameViewportClient* V = S.GetWorld()->GetGameViewport(); V && !S.bTest) { FVector2D M; if (V->GetMousePosition(M)) S.Mus = M; }
		Legg(); const int32 U = Under(S.Mus); const bool bUte = Side != ESide::Hjem && !Ramme().Har(S.TilFlate(S.Mus)); if (bNed) Nede = bUte ? UTENFOR : U; else { const int32 N = Nede; Nede = -1; if (N >= 0 && N == U) Trykk(U); else if (N == UTENFOR && bUte) Tilbake(); } return true; // et klikk utenfor lukker, som Escape
	}
	if (!bNed) return true;
	FBoks Felt; const bool bSkriver = Skrivefelt(Felt);
	if (A.Key == EKeys::Escape || A.Key == EKeys::RightMouseButton) Tilbake();
	else if (A.Key == EKeys::Enter && bSkriver && A.Event != IE_Repeat) { Legg(); if (Spor == ESpor::Ingen && !Navn.TrimStartAndEnd().IsEmpty()) Trykk(Side == ESide::Ny ? START : NYLAGRING); }
	else if (A.Key == EKeys::BackSpace && bSkriver) { if (bHelNavn) Navn.Reset(); else if (!Navn.IsEmpty()) Navn.LeftChopInline(1); bHelNavn = false; }
	else if (A.Key == EKeys::MouseScrollUp || A.Key == EKeys::MouseScrollDown) { if (Side == ESide::Hent || Side == ESide::Lagre || Side == ESide::Nytt) { const int32 For = Rull; Rull = FMath::Clamp(Rull + (A.Key == EKeys::MouseScrollUp ? -1 : 1) * (Side == ESide::Nytt ? 3 : 1), 0, FMath::Max(0, Lengde() - Synlige())); if (Rull != For) Nede = -1; } }
	else if (!bFramside && (A.Key == EKeys::F2 || A.Key == EKeys::F3)) return false; // utviklerverktøyet
	return true;
}
void FMeny::Tegnet(TCHAR C)
{
	FBoks B; if (!Skrivefelt(B) || Etter || C < 32 || C == 127 || !S.P->Har(C)) return;
	if (bHelNavn) Navn.Reset(); bHelNavn = false; if (Navn.Len() < LENGST && !(C == ' ' && Navn.IsEmpty())) Navn.AppendChar(C);
}

void FMeny::Trykk(int32 Id)
{
	S.Lyd->Spill(ELyd::Klikk); if (Id != HJEM && Id != AVSLUTT) bLikevel = false;
	if (Id >= STYRKE && Id < STYRKE + 40) { const int32 J = (Id - STYRKE) / 10; const float V = ((Id - STYRKE) % 10 + 1) / 10.0f; if (J) { Lyddel(J - 1).Volum = V; Lyddel(J - 1).bAv = false; } else { S.Lyd->Volum = V; S.Lyd->bStille = false; } S.LagreValg(); return; }
	if (Id >= DEMP && Id < DEMP + 3) { bool& B = Lyddel(Id - DEMP).bAv; B = !B; S.LagreValg(); return; }
	if (Id >= VINTER && Id < VINTER + UE_ARRAY_COUNT(Vintre)) { Vinter = static_cast<Vanskelighet>(Id - VINTER); return; }
	if (Id >= NIVAA && Id < NIVAA + static_cast<int32>(selvstyre::Nivaa::Antall)) { const selvstyre::Nivaa N = static_cast<selvstyre::Nivaa>(Id - NIVAA); bEget = N == selvstyre::Nivaa::Eget; if (!bEget) Styret() = selvstyre::Oppsett(N); return; }
	if (Id >= OMRAADE && Id < OMRAADE + 2 * selvstyre::OMRAADER) { Styret()[static_cast<size_t>((Id - OMRAADE) / 2)] = (Id - OMRAADE) % 2 == 1; bEget = false; return; } // blir blandingen et av nivåene, lyser det
	if (Id >= NEI) { Spor = ESpor::Ingen; return; }
	if (Id >= JA)
	{
		if (!Liste.IsValidIndex(Id - JA) || Tid - Sportid < 0.5) return; // et dobbeltklikk er ikke et ja
		const FLagret L = Liste[Id - JA]; const ESpor H = Spor; Spor = ESpor::Ingen;
		if (H == ESpor::Slett) { const bool bOk = S.Lagring->Slett(L.Fil); if (bFramside) { const int32 R = Rull; TilForsiden(); Apne(ESide::Hent); Rull = FMath::Clamp(R, 0, FMath::Max(0, Liste.Num() - Synlige())); } else Les(); Si(bOk ? TEXT("Deleted") : TEXT("Could not delete that save"), !bOk); }
		else if (H == ESpor::Over) Lagre(L.Fil); else if (H == ESpor::Tilbake) Hent(L);
		return;
	}
	if (Id >= SLETT) { Spor = ESpor::Slett; Sporrad = Id - SLETT; Sportid = Tid; return; }
	if (Id >= RAD)
	{
		if (!Liste.IsValidIndex(Id - RAD)) return; const FLagret L = Liste[Id - RAD]; Sporrad = Id - RAD; Sportid = Tid;
		if (Side == ESide::Lagre) { Spor = ESpor::Over; return; }
		if (S.bSpiller && !S.Utvikler->Prove() && L.Fil == S.Lagring->Autofil()) { Spor = ESpor::Tilbake; return; } // den som blir skrevet over når denne bygda lagres
		if (!S.bSpiller) Hent(L); else Forlat([this, L] { Hent(L); });
		return;
	}
	switch (Id)
	{
	case FORTSETT: if (!bFramside) Lukk(); else if (const FLagret* N = Nyeste()) { const FLagret L = *N; Hent(L); } break;
	case STYRE: if (!bFramside) bEget = false; Apne(ESide::Styre); break;
	case NY: Vinter = Vanskelighet::Vanlig; Styrevalg = selvstyre::Vanlig(); bEget = false; Apne(ESide::Ny); break;
	case HENT: Apne(ESide::Hent); break;
	case LAGRE: Apne(ESide::Lagre); break;
	case VALG: Apne(ESide::Valg); break;
	case NYTT: Apne(ESide::Nytt); break;
	case TASTER: Apne(ESide::Taster); break;
	case TILBAKE: if (Side != ESide::Hent && Side != ESide::Lagre) Sagttid = 1e9; if (Side == ESide::Styre && bFramside) { const FString N = Navn; const bool bHel = bHelNavn; Apne(ESide::Ny); Navn = N; bHelNavn = bHel; break; } /* navnet blir stående */ Apne(Side == ESide::Taster ? ESide::Valg : bFramside ? ESide::Hjem : ESide::Pause); break;
	case HJEM: Forlat([this] { S.Utvikler->Forlat(); TilForsiden(); }); break;
	case AVSLUTT: Forlat([this] { UKismetSystemLibrary::QuitGame(&S, &S, EQuitPreference::Quit, false); }); break;
	case ANNETNAVN: { const FString For = Navn; while (Navn == For) Navn = Bynavn[FMath::RandRange(0, UE_ARRAY_COUNT(Bynavn) - 1)]; bHelNavn = true; break; }
	case START: S.Lagring->NyttSpill(Navn.TrimStartAndEnd()); S.NyttSpill(Vinter); S.Bygd.selvstyre = Styrevalg; Lukk(); break;
	case NYLAGRING: Lagre(std::string()); break;
	case LYD: S.Lyd->bStille = !S.Lyd->bStille; S.LagreValg(); break;
	case SKJERM: Skjerm(!Vindu(), S.Vindusvalg); break;
	case STORRELSE: if (const UGameUserSettings* G = UGameUserSettings::GetGameUserSettings(); G && Vindu()) { S.Vindusvalg = Storre(FIntPoint(FMath::RoundToInt32(S.Vindu.X), FMath::RoundToInt32(S.Vindu.Y)), G->GetDesktopResolution()); S.LagreValg(); Skjerm(true, S.Vindusvalg); } break;
	case AUTO: S.Autodager = S.Autodager == 1 ? 3 : S.Autodager ? 0 : 1; S.LagreValg(); break;
	case FILMBILDE: S.bFilm = !S.bFilm; S.LagreValg(); break;
	case PEKER: S.Musepeker->Bytt(); break;
	default: break;
	}
}

// Den neste som er større enn vinduet nå, og ellers den minste. Alle er mindre enn skjermen, så kanten av vinduet alltid kan nås
FIntPoint FMeny::Storre(FIntPoint Naa, FIntPoint Hele)
{
	for (const FIntPoint& Q : {FIntPoint(1280, 720), FIntPoint(1600, 900), FIntPoint(1920, 1080), FIntPoint(2560, 1440), FIntPoint(3200, 1800), FIntPoint(3840, 2160)}) if (Q.X > Naa.X + 8 && Q.X < Hele.X && Q.Y < Hele.Y) return Q;
	return FIntPoint(960, 540);
}
bool FMeny::Vindu() { const UGameUserSettings* G = UGameUserSettings::GetGameUserSettings(); return G && G->GetFullscreenMode() == EWindowMode::Windowed; }
void FMeny::Skjerm(bool bVindu, FIntPoint Str)
{
	UGameUserSettings* G = UGameUserSettings::GetGameUserSettings(); if (!G || (S.bTest && !bSkjermprov)) return;
	G->SetFullscreenMode(bVindu ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen); G->SetScreenResolution(bVindu ? Str : G->GetDesktopResolution()); G->ApplyResolutionSettings(false); G->ConfirmVideoMode(); if (!S.bTest) G->SaveSettings();
}

// ------------------------------------------------ lagre og hente
void FMeny::Lagre(const std::string& Fil)
{
	if (S.Utvikler->Prove()) return;
	// et gammelt navn beholdes når det lagres over noe
	FString N = Navn.TrimStartAndEnd(); for (const FLagret& L : Liste) if (L.Fil == Fil && !L.Hode.navn.empty() && (bHelNavn || N.IsEmpty())) N = Ord8(L.Hode.navn);
	if (!S.Lagring->Lagre(Fil, N, S.Bygd)) { Si(S.Lagring->Feil, true); return; }
	IFileManager::Get().Delete(*S.Lagring->Bildefil(S.Lagring->Fillagret), false, false, true); Ta(S.Lagring->Fillagret); Apne(ESide::Pause); Si(TEXT("Saved: ") + N); S.Lyd->Spill(ELyd::Ferdig, 0.6f);
}

void FMeny::Hent(const FLagret& L)
{
	Bygd B; const Svar Q = S.Lagring->Hent(L.Fil, B);
	if (Q != Svar::Hel && Q != Svar::Reserve) { Les(); Si(Q == Svar::Nyere ? TEXT("This save is from a newer version of the game") : HarKopi(L) ? TEXT("This save is damaged. Try a backup of the same town") : TEXT("This save is damaged and can't be opened"), true); return; }
	S.Utvikler->Forlat(); S.Bygd = MoveTemp(B); S.Nullstill(false); S.LesTall(); S.bSpiller = true; Lukk();
	if (Q == Svar::Reserve) S.Meld({TEXT("The newest copy was damaged. This is the one before it"), nullptr, Farge(Gull), 0.0, true});
}

void FMeny::Forlat(TFunction<void()> Saa)
{
	if (S.bSpiller && !bLikevel && !S.Lagre()) { bLikevel = true; Si(TEXT("Could not save! Click again to leave anyway"), true); return; }
	bLikevel = false; if (S.bSpiller && !S.Utvikler->Prove()) Ta(S.Lagring->Autofil());
	Etter = MoveTemp(Saa);
}
void FMeny::Ta(const std::string& Fil) { if (IFileManager::Get().FileExists(*(S.Lagring->Mappe / Ord8(Fil) + TEXT(".town")))) Foto = Fil; }

// Bildet av bygda, uten knapper og paneler. Uten bilde virker lagringen like fint, så det er ingen feil at det ikke går
void FMeny::TaBilde()
{
	const FString Ut = S.Lagring->Bildefil(Foto); Foto.clear(); if (!S.Lerret || !FSlateApplication::IsInitialized()) return;
	bFoto = true; const FVector2D K = S.Kamera; const double Z = S.Zoom; for (const int Id : S.Bygd.Alle(Slag::Baal)) { const Ting& T = S.Bygd.ting.at(Id); S.Kamera = FVector2D(T.x + 0.5, T.y - 0.5) * S.R; } S.Zoom = 2.6 * S.Vindu.Y / 1080.0; // bygda midt i bildet, uansett hvor spilleren ser
	TArray<FColor> F; FIntVector M; const bool bOk = FSlateApplication::Get().TakeScreenshot(S.Lerret.ToSharedRef(), F, M); bFoto = false; S.Kamera = K; S.Zoom = Z;
	if (!bOk || M.X < 16 || M.Y < 16 || F.Num() < M.X * M.Y) return;
	for (FColor& C : F) C.A = 255; const int32 B = FMath::Min(M.X, M.Y * 16 / 9), H = FMath::Min(M.Y, M.X * 9 / 16), X0 = (M.X - B) / 2, Y0 = (M.Y - H) / 2;
	FImage Hel(B, H, ERawImageFormat::BGRA8, EGammaSpace::sRGB), Liten(192, 108, ERawImageFormat::BGRA8, EGammaSpace::sRGB); for (int32 Y = 0; Y < H; ++Y) FMemory::Memcpy(&Hel.AsBGRA8()[static_cast<int64>(Y) * B], &F[(Y + Y0) * M.X + X0], B * sizeof(FColor));
	FImageCore::ResizeImage(Hel, Liten); FImageUtils::SaveImageByExtension(*Ut, Liten);
}

void FMeny::Steg(double Dt)
{
	Tid += Dt; Sagttid += Dt; if (!Foto.empty()) TaBilde();
	if (Etter) { const TFunction<void()> F = MoveTemp(Etter); Etter = nullptr; F(); }
	if (!bFramside) return;
	// bålet står til høyre for menyen, og kameraet driver sakte
	S.Fart = 0; S.Zoommal = 2.0; for (const int Id : S.Bygd.Alle(Slag::Baal)) { const Ting& T = S.Bygd.ting.at(Id); S.Kameramal = FVector2D(T.x + 0.5, T.y - 0.4) * S.R + FVector2D(-0.16 * S.Vindu.X / FMath::Max(0.2, S.Zoommal * S.Vindu.Y / 1080.0) + 26.0 * FMath::Sin(Tid * 0.11), 14.0 * FMath::Sin(Tid * 0.083)); }
}

// ------------------------------------------------ tegning
double FMeny::Tastrad(int32 I, bool bTegn) const
{
	UPensel* P = S.P; const auto& T = Tastene[I]; const FVector2D Q = Ramme().Sted + FVector2D(24, TASTY + I * TASTH); double X = 134.0; TArray<FString> Alle; FString(T.Taster).ParseIntoArray(Alle, TEXT("|"));
	if (bTegn) P->Tekst(T.Hva, Q + FVector2D(0, 4), Farge(Krem));
	for (const FString& K : Alle) { const double L = FMath::Max(16.0, P->Bredde(K) + 10.0); if (bTegn) { P->Panel(Q + FVector2D(X, 0), FVector2D(L, 16), Farge(0x34487a), 2.0); P->Tekst(K, Q + FVector2D(X + L * 0.5, 2), FLinearColor::White, 1.0, 0.5); } X += L + 4.0; }
	if (*T.Mer) { if (bTegn) P->Tekst(T.Mer, Q + FVector2D(X + 3, 4), Farge(0x8f9cc4)); X += 3.0 + P->Bredde(T.Mer); }
	return X;
}
void FMeny::Tegn()
{
	if (Side == ESide::Ingen) return;
	UPensel* P = S.P; Legg(); const double B = P->Vindu.X / (P->Vindu.Y / 540.0); const int32 O = Etter ? -1 : Under(S.Mus); const FLinearColor Svak = Farge(0x8f9cc4), Ille = Farge(0xff8a7c); const FBoks R = Ramme(); const FVector2D H = R.Sted; const double Midt = H.X + R.Str.X * 0.5;
	if (Side == ESide::Hjem) { for (int32 I = 0; I < 40; ++I) P->Flate(FVector2D(I * 14, 0), FVector2D(14, 540), Farge(0x0a1028, 0.74f * FMath::Square(1.0f - I / 40.0f))); P->Bilde(TEXT("forside"), FVector2D(40, 8 + 1.2 * FMath::Sin(Tid * 0.9)), P->Maal(TEXT("forside"))); if (!Utgaver.empty()) P->Tekst(TEXT("Version ") + Ord8(Utgaver[0].nummer), FVector2D(194, 512), Svak); }
	else { P->Flate(FVector2D(0, 0), FVector2D(B, 540), Farge(0x0a1028, 0.6f)); P->Panel(H, R.Str, Farge(Morkt), 5.0); }

	const TCHAR* Titler[] = {TEXT(""), TEXT(""), TEXT("New game"), TEXT("Load game"), TEXT("Save game"), TEXT("Settings"), TEXT("Paused"), TEXT("What's new"), TEXT("Controls"), TEXT("Who decides?")}; if (Side != ESide::Hjem) P->Tekst(Titler[static_cast<int32>(Side)], FVector2D(Midt, H.Y + 14), Farge(Gull), 2.0, 0.5);
	if (Side == ESide::Pause) P->Tekst(FString::Printf(TEXT("%s, day %d%s"), S.Utvikler->Prove() ? TEXT("Test town") : *Ord8(S.Lagring->Naa.by), S.Bygd.Dag(), S.Bygd.vanskelighet == Vanskelighet::Rolig ? TEXT(", gentle winters") : S.Bygd.vanskelighet == Vanskelighet::Hard ? TEXT(", hard winters") : TEXT("")), FVector2D(Midt, H.Y + 41), Svak, 1.0, 0.5);
	if (Side == ESide::Ny) { P->Tekst(TEXT("What is your town called?"), H + FVector2D(20, 54), Farge(Krem)); P->Tekst(TEXT("Your other towns are kept"), H + FVector2D(20, 112), Svak);
		const int32 V = tall::VINTERDAGER[static_cast<int32>(Vinter)]; P->Tekst(TEXT("How hard should winter be?"), H + FVector2D(20, 142), Farge(Krem)); P->Tekst(FString::Printf(TEXT("The first winter starts on day %d and lasts %d days"), 4 * AARSDAGER - V + 1, V), H + FVector2D(20, 198), Farge(Krem)); P->Tekst(Vinter == Vanskelighet::Hard ? TEXT("More firewood, fewer fish. You can't change this later") : TEXT("You can't change this later"), H + FVector2D(20, 214), Svak);
		P->Tekst(TEXT("Who decides?"), H + FVector2D(20, 236), Farge(Krem)); P->Tekst(TEXT("You, or the folk themselves"), H + FVector2D(20, 251), Svak); }
	if (Side == ESide::Styre)
	{
		const selvstyre::Valg& V = Styret(); P->Tekst(Ord8(selvstyre::Hva(bEget ? selvstyre::Nivaa::Eget : selvstyre::Nivaaet(V))), H + FVector2D(16, 89), Farge(Krem));
		for (int32 I = 0; I < selvstyre::OMRAADER; ++I) { const FVector2D Q = H + FVector2D(16, STYREY + I * STYREH); P->Flate(Q, FVector2D(408, 1), Farge(0x2a3a6c)); P->Tekst(Ord8(selvstyre::Navn(static_cast<selvstyre::Omraade>(I))), Q + FVector2D(0, 5), Farge(Krem)); P->Tekst(Ord8(selvstyre::Hva(static_cast<selvstyre::Omraade>(I))), Q + FVector2D(0, 20), Svak); }
		const char* T = selvstyre::Raad(V, bFramside ? 0 : static_cast<int32>(S.Bygd.folk.size())); if (bEget || selvstyre::Nivaaet(V) != selvstyre::Nivaa::Film) P->Tekst(T ? Ord8(T) : FString(TEXT("You can change this at any time")), H + FVector2D(16, 450), T ? Farge(Gull) : Svak);
	}
	if (Side == ESide::Valg) { 
		const TCHAR* Navnene[] = {TEXT("All sound"), TEXT("Music"), TEXT("Voices"), TEXT("Nature and work"), TEXT("Screen"), TEXT("Window size"), TEXT("Save by itself"), TEXT("Mouse pointer")}; for (int32 J = 0; J < 8; ++J) if (!Skjult(J)) P->Tekst(Navnene[J], H + FVector2D(24, Valgrad(J) + 7), Farge(Krem));
		for (int32 J = 0; J < 4; ++J) if (!Skjult(J)) { const int32 Na = FMath::RoundToInt((J ? Lyddel(J - 1).Volum : S.Lyd->Volum) * 10.0f), Forst = STYRKE + J * 10; const bool bPaa = !S.Lyd->bStille && !(J && Lyddel(J - 1).bAv); for (int32 I = 0; I < 10; ++I) { const double Hy = 6.0 + I * 1.5; P->Flate(H + FVector2D(151 + I * 11, Valgrad(J) + 22 - Hy), FVector2D(8, Hy), I < Na && bPaa ? Farge(Gull) : O >= Forst && O < Forst + 10 && I <= O - Forst ? Svak : Farge(0x3a4a78)); } }
		P->Tekst(TEXT("Your town is always saved when you leave it."), FVector2D(Midt, H.Y + Valgrad(8) + 3), Svak, 1.0, 0.5);
	}
	if (Side == ESide::Taster) for (int32 I = 0; I < UE_ARRAY_COUNT(Tastene); ++I) Tastrad(I, true);
	if (Side == ESide::Lagre) P->Tekst(TEXT("New save"), H + FVector2D(16, 48), Farge(Krem)); if (Side == ESide::Lagre && !Liste.IsEmpty()) P->Tekst(TEXT("Or click a save to replace it"), H + FVector2D(16, 101), Svak);
	if (FBoks F; Skrivefelt(F))
	{
		P->Panel(F.Sted - 1.0, F.Str + 2.0, Farge(0x4a5c90), 0.0); P->Panel(F.Sted, F.Str, Farge(0x0c1226), 0.0); const double L = P->Bredde(Navn);
		if (bHelNavn && !Navn.IsEmpty()) P->Flate(F.Sted + FVector2D(7, 6), FVector2D(L + 4, 16), Farge(0x3a5aa0)); P->Tekst(Navn, F.Sted + FVector2D(9, 8), FLinearColor::White); if (!bHelNavn && FMath::Fmod(Tid, 1.0) < 0.55) P->Flate(F.Sted + FVector2D(10 + L, 7), FVector2D(1, 14), Farge(Gull));
	}

	if (Side == ESide::Hent || Side == ESide::Lagre)
	{
		if (Liste.IsEmpty()) P->Tekst(Side == ESide::Hent ? TEXT("No saved games yet") : TEXT("Your saves will show up here"), FVector2D(Midt, H.Y + 220), Svak, 1.0, 0.5);
		for (int32 I = Rull; I < FMath::Min(Liste.Num(), Rull + Synlige()); ++I)
		{
			const FLagret& L = Liste[I]; const FBoks Q = Rad(I); const bool bSpor = Spor != ESpor::Ingen && Sporrad == I, bKan = Side == ESide::Hent ? L.Kan() : L.Svar != Svar::Nyere; const FVector2D T = Q.Sted + FVector2D(112, 0);
			P->Panel(Q.Sted, Q.Str, bSpor ? Farge(0x4a2c3c) : O == RAD + I ? Farge(0x3a4f86) : Farge(Panelfarge, bKan ? 1.0f : 0.5f), 2.0); P->Flate(Q.Sted + FVector2D(4, 4), FVector2D(96, 54), Farge(0x0c1226));
			if (const FString N = Bildenokkel(L.Fil); P->Maal(N).X > 0.0) P->Bilde(N, Q.Sted + FVector2D(4, 4), FVector2D(96, 54), bKan ? FLinearColor::White : FLinearColor(0.4f, 0.4f, 0.4f)); else { FStil St; St.Skala = FVector2D(0.3, 0.3); if (!bKan) St.Tone.A = 0.4f; P->Figur(TEXT("hus"), Q.Sted + FVector2D(52, 53), St); }
			P->Tekst(L.Hode.navn.empty() ? FString(TEXT("Unknown save")) : Ord8(L.Hode.navn), T + FVector2D(0, 7), bKan ? FLinearColor::White : Svak);
			if (bSpor) { P->Tekst(Spor == ESpor::Slett ? TEXT("Delete this for good?") : Spor == ESpor::Over ? TEXT("Save over this one?") : TEXT("Go back to this? What happened since is lost."), FVector2D(Q.Sted.X + Q.Str.X - 8, Q.Sted.Y + (Spor == ESpor::Tilbake ? 21 : 7)), Farge(Krem), 1.0, 1.0); continue; }
			if (L.Hode.selv || Kopi(L)) P->Tekst(Kopi(L) ? TEXT("Backup") : TEXT("Autosave"), FVector2D(Q.Sted.X + Q.Str.X - 8, Q.Sted.Y + 7), Kopi(L) ? Svak : Farge(Gull), 1.0, 1.0);
			const FString By = L.Hode.by == L.Hode.navn || L.Hode.by.empty() ? FString() : Ord8(L.Hode.by) + TEXT(", ");
			if (L.Svar == Svar::Nyere) P->Tekst(TEXT("Made by a newer version of the game"), T + FVector2D(0, 23), Ille); else if (L.Svar == Svar::Odelagt) P->Tekst(HarKopi(L) ? TEXT("Damaged. Try a backup of this town") : TEXT("Damaged. This file can't be opened"), T + FVector2D(0, 23), Ille);
			else P->Tekst((By.IsEmpty() ? FString(TEXT("D")) : By + TEXT("d")) + FString::Printf(TEXT("ay %d, %s of year %d, %s"), L.Hode.dag, Aarstider[FMath::Clamp(L.Hode.tid, 0, 3)], L.Hode.aar, *Folketall(L.Hode.folk)), T + FVector2D(0, 23), Farge(Krem));
			P->Tekst(FLagring::Naar(L.Hode.naar) + (L.Svar == Svar::Reserve ? TEXT(". Newest copy damaged, this is the one before") : TEXT("")), T + FVector2D(0, 40), L.Svar == Svar::Reserve ? Farge(Gull) : Svak);
		}
		if (const int32 N = Synlige(); Liste.Num() > N) { const double Hy = N * RADL - 4.0, L = Hy * N / Liste.Num(); const FVector2D Q(H.X + R.Str.X - 16, Rad(Rull).Sted.Y); P->Flate(Q, FVector2D(4, Hy), Farge(0x0c1226)); P->Flate(Q + FVector2D(0, (Hy - L) * Rull / (Liste.Num() - N)), FVector2D(4, L), Farge(0x4a5c90)); }
	}

	if (Side == ESide::Nytt)
	{
		const int32 N = Synlige(), Alt = Nyhetslinjer.Num();
		for (int32 I = Rull; I < FMath::Min(Alt, Rull + N); ++I)
		{
			const FNyhetslinje& L = Nyhetslinjer[I]; const FVector2D T = H + FVector2D(24, 52 + (I - Rull) * NYTTL); if (!L.Dato.IsEmpty()) { P->Tekst(L.Tekst, T, Farge(Gull)); const double Bx = P->Bredde(L.Tekst) + 10.0; if (L.bNy) { P->Panel(T + FVector2D(Bx, -3), FVector2D(P->Bredde(TEXT("New")) + 10, 16), Farge(Gull), 0.0); P->Tekst(TEXT("New"), T + FVector2D(Bx + 5, 0), Farge(Morkt), 1.0, 0.0, false); } P->Tekst(L.Dato, H + FVector2D(R.Str.X - 34, 52 + (I - Rull) * NYTTL), Svak, 1.0, 1.0); continue; }
			if (L.bForste) P->Tekst(L.bRettet ? TEXT("Fixed") : TEXT("New"), T + FVector2D(4, 0), L.bRettet ? Farge(0x8ff0b4) : Farge(0x8fc4ff)); P->Tekst(L.Tekst, T + FVector2D(52, 0), Farge(Krem));
		}
		if (Alt > N) { const double Hy = N * NYTTL, L = Hy * N / Alt; const FVector2D Q(H.X + R.Str.X - 16, H.Y + 50); P->Flate(Q, FVector2D(4, Hy), Farge(0x0c1226)); P->Flate(Q + FVector2D(0, (Hy - L) * Rull / (Alt - N)), FVector2D(4, L), Farge(0x4a5c90)); }
	}

	for (const FKnapp& K : Knapper)
	{
		if (K.Tekst.IsEmpty()) continue; const bool bO = O == K.Id, bInn = bO && Nede == K.Id; const double L = bO && !bInn ? 1.0 : 0.0; const FVector2D Q = K.B.Sted - FVector2D(0, L);
		P->Panel(Q, K.B.Str, K.bAv ? Farge(Panelfarge, 0.45f) : K.bRod ? Farge(bO ? 0xd84a40 : 0xb23a34) : K.bGull ? Farge(bO ? 0xffd968 : Gull) : bO ? Farge(0x3a4f86) : Farge(K.Id >= SLETT || K.Id == TILBAKE ? 0x34487a : Panelfarge), K.bAv ? 0.0 : 3.0);
		const FLinearColor C = K.bAv ? Farge(0x5f6e9a) : K.bGull ? Farge(Morkt) : FLinearColor::White; const FVector2D M = Q + K.B.Str * 0.5; const bool bSk = !K.bGull && !K.bAv;
		P->Tekst(K.Tekst, FVector2D(M.X, M.Y - (K.Under.IsEmpty() ? 6 : 13)), C, 1.0, 0.5, bSk); if (!K.Under.IsEmpty()) P->Tekst(K.Under, FVector2D(M.X, M.Y + 1), Farge(0x6d4632), 1.0, 0.5, false);
	}
	// en knapp som er av, sier hvorfor
	FString Melding = Sagttid < 6.0 ? Sagt : FString(); bool bIlle = bSagtFeil; for (const FKnapp& K : Knapper) if (K.bAv && !K.Tekst.IsEmpty() && K.B.Har(S.TilFlate(S.Mus))) { Melding = K.Id == HENT ? TEXT("There are no saved games yet") : K.Id == STORRELSE ? TEXT("Full screen always uses the whole screen") : K.Id == LAGRE ? TEXT("Go back to your own town to save") : TEXT("Type a name first"); bIlle = false; }
	if (!Melding.IsEmpty()) { const double L = P->Bredde(Melding) + 20.0, X = Side == ESide::Hjem ? 186.0 : Midt, Y = Side == ESide::Hjem ? 480.0 : FMath::Min(512.0, H.Y + R.Str.Y + 10.0); P->Panel(FVector2D(FMath::Max(8.0, X - L * 0.5), Y), FVector2D(L, 22), Farge(Morkt, 0.95f), 2.0); P->Tekst(Melding, FVector2D(FMath::Max(8.0, X - L * 0.5) + 10, Y + 6), bIlle ? Ille : Sagttid < 6.0 ? Farge(0x8ff0b4) : Farge(Krem)); }
}
