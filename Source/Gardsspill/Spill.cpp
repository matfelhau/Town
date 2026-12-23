#include "Spill.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Widgets/SLeafWidget.h"

using namespace gard;

namespace
{
class SLerret : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SLerret) {}
		SLATE_ARGUMENT(ASkog*, Skog)
	SLATE_END_ARGS()
	void Construct(const FArguments& A) { Skog = A._Skog; SetVisibility(EVisibility::HitTestInvisible); ForceVolatile(true); }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(960.0, 540.0); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Plass, const FSlateRect&, FSlateWindowElementList& Ut, int32 Lag, const FWidgetStyle&, bool) const override { ASkog* S = Skog.Get(); return S ? S->Tegn(Plass, Ut, Lag) : Lag; }
	TWeakObjectPtr<ASkog> Skog;
};

double Slump(int32 A, int32 B) { const double N = FMath::Sin(A * 127.1 + B * 311.7) * 43758.5453; return N - FMath::FloorToDouble(N); }
FLinearColor Farge(uint32 F, float A = 1.0f) { return UPensel::Farge(F, A); }
FLinearColor Gang(const FLinearColor& A, const FLinearColor& B) { return FLinearColor(A.R * B.R, A.G * B.G, A.B * B.B, A.A * B.A); }
constexpr uint32 Morkt = 0x1c2747, Panelfarge = 0x26365c, Gull = 0xffc83d, Rodt = 0xf4554a, Gront = 0x3fbf7a, Blaatt = 0x3f9be8, Krem = 0xfff6dc;
const Slag Verktoy[] = {Slag::Aaker, Slag::Lager, Slag::Hus};
const TCHAR* Verktoynavn[] = {TEXT("Field"), TEXT("Storage"), TEXT("House")};
const TCHAR* Varefigur[] = {TEXT("i_0"), TEXT("i_1"), TEXT("i_2"), TEXT("i_3")};
constexpr double Startlengde = 15.0;
}

ASkogModus::ASkogModus() { PlayerControllerClass = ASkog::StaticClass(); DefaultPawnClass = nullptr; }
ASkog::ASkog() { bShowMouseCursor = true; PrimaryActorTick.bCanEverTick = true; Lyd = CreateDefaultSubobject<ULyd>(TEXT("Lyd")); }

void ASkog::BeginPlay()
{
	Super::BeginPlay();
	bTest = FParse::Param(FCommandLine::Get(), TEXT("Selvtest"));
	P = NewObject<UPensel>(this); const bool bBilder = P->Start(); Lyd->Start(); if (!bTest) LesLyd();
	FString Tekst; Start = Startlengde;
	if (bTest || !FFileHelper::LoadFileToString(Tekst, *Fil(TEXT("skogen.txt")), FFileHelper::EHashOptions::None, FILEREAD_Silent) || !Bygd.Last(TCHAR_TO_UTF8(*Tekst)))
	{
		if (!bTest) TaVareUlest();
		NyttSpill();
	}
	else Nullstill(false);
	if (UGameViewportClient* V = GetWorld()->GetGameViewport()) { V->bDisableWorldRendering = true; Lerret = SNew(SLerret).Skog(this); V->AddViewportWidgetContent(Lerret.ToSharedRef(), 10); }
	FInputModeGameAndUI Modus; Modus.SetHideCursorDuringCapture(false); SetInputMode(Modus);
	if (bTest) { LagTest(); Sjekk(TEXT("alle bilder finnes"), bBilder); }
}

void ASkog::EndPlay(const EEndPlayReason::Type Grunn)
{
	Lagre();
	if (UGameViewportClient* V = GetWorld()->GetGameViewport(); V && Lerret) V->RemoveViewportWidgetContent(Lerret.ToSharedRef());
	Lerret.Reset(); Super::EndPlay(Grunn);
}

// Testen slår av bTest når den er ferdig, så her spørres det om hvordan spillet ble startet: testen skal aldri skrive over spillerens bygd
FString ASkog::Fil(const TCHAR* Navn) const { return (FParse::Param(FCommandLine::Get(), TEXT("Selvtest")) ? Bildemappe : FPaths::ProjectSavedDir()) / Navn; }
void ASkog::Lagre() { FFileHelper::SaveStringToFile(UTF8_TO_TCHAR(Bygd.Lagre().c_str()), *Fil(TEXT("skogen.txt"))); }
bool ASkog::Verdt() const
{
	if (Bygd.Dag() > 1 || Bygd.laget[VED] > tall::START_VED || Bygd.laget[STEIN] > 0) return true;
	for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Aaker || T.slag == Slag::Tomt || T.slag == Slag::Hus) return true;
	return false;
}
void ASkog::TaVare() { if (Verdt()) FFileHelper::SaveStringToFile(UTF8_TO_TCHAR(Bygd.Lagre().c_str()), *Fil(TEXT("skogen_forrige.txt"))); }
void ASkog::TaVareUlest()
{
	// den blir snart skrevet over. Den får sitt eget navn, så den verken tar plassen til forrige bygd eller til en eldre ødelagt lagring
	if (!IFileManager::Get().FileExists(*Fil(TEXT("skogen.txt")))) return;
	FString Navn = Fil(TEXT("skogen_ulest.txt")); for (int32 I = 2; IFileManager::Get().FileExists(*Navn); ++I) Navn = Fil(*FString::Printf(TEXT("skogen_ulest_%d.txt"), I));
	IFileManager::Get().Copy(*Navn, *Fil(TEXT("skogen.txt")));
}
bool ASkog::Forrige() const { return IFileManager::Get().FileExists(*Fil(TEXT("skogen_forrige.txt"))); }
void ASkog::ByttBygd()
{
	FString Tekst; gard::Bygd Ny; const FString Naa = Fil(TEXT("skogen.txt")), For = Fil(TEXT("skogen_forrige.txt")), Bytte = Fil(TEXT("skogen_bytte.txt")); IFileManager& M = IFileManager::Get();
	if (!FFileHelper::LoadFileToString(Tekst, *For, FFileHelper::EHashOptions::None, FILEREAD_Silent) || !Ny.Last(TCHAR_TO_UTF8(*Tekst)) || !FFileHelper::SaveStringToFile(UTF8_TO_TCHAR(Bygd.Lagre().c_str()), *Naa)) { Lyd->Spill(ELyd::Feil); return; }
	// filene bytter navn, så begge bygdene ligger på disken hele veien
	if (!M.Move(*Bytte, *Naa)) { Lyd->Spill(ELyd::Feil); return; }
	if (!M.Move(*Naa, *For)) { M.Move(*Naa, *Bytte); Lyd->Spill(ELyd::Feil); return; }
	M.Move(*For, *Bytte); Bygd = MoveTemp(Ny); Nullstill(false);
}
void ASkog::LagreLyd() { FFileHelper::SaveStringToFile(FString::Printf(TEXT("%d %d"), FMath::RoundToInt(Lyd->Volum * 10.0f), Lyd->bStille ? 1 : 0), *Fil(TEXT("lyd.txt"))); }
void ASkog::LesLyd()
{
	FString T, V, S; if (!FFileHelper::LoadFileToString(T, *Fil(TEXT("lyd.txt")), FFileHelper::EHashOptions::None, FILEREAD_Silent) || !T.Split(TEXT(" "), &V, &S) || !V.IsNumeric()) return;
	Lyd->Volum = FMath::Clamp(FCString::Atoi(*V), 1, 10) / 10.0f; Lyd->bStille = FCString::Atoi(*S) != 0;
}

void ASkog::NyttSpill()
{
	Bygd.NyDal(bTest ? 7u : static_cast<uint32>(FDateTime::Now().GetTicks() / 10000)); Nullstill(true);
}
void ASkog::Nullstill(bool bAapning)
{
	Vis.Reset(); Sist.Reset(); Fnugg.Reset(); Fall.Reset(); Oppsprett.Reset(); Meldinger.Reset(); Bygd.hendelser.clear(); Sno = Bygd.Tid() == Aarstid::Vinter; Skyggekart.Reset(); Skyggemal.Reset();
	Start = bAapning ? Startlengde : 0.0; Rest = 0.0; Fart = 1; Dagvist = Bygd.Dag(); bMeny = bSikker = false; Dra = EDra::Ingen; Valgt = 0;
	for (auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Baal) Kamera = Kameramal = FVector2D(T.x + 0.5, T.y + 0.8) * R;
	Zoom = bAapning ? 4.0 : UTSIKT; Zoommal = UTSIKT; SeEtterEndringer();
}

// ------------------------------------------------ hvert bilde
void ASkog::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (UGameViewportClient* V = GetWorld()->GetGameViewport()) { V->GetViewportSize(Vindu); FVector2D M; if (!bTest && V->GetMousePosition(M)) Mus = M; }
	const double Dt = FMath::Min(DeltaTime, 0.1f); if (bTest) { Bildetid.Add(DeltaTime); KjorTest(Dt); }
	Oppdater(Dt);
}

void ASkog::Oppdater(double Dt)
{
	Tid += Dt; if (Start > 0.0) Start = FMath::Max(0.0, Start - Dt);
	if (!bMeny && Start <= 0.0)
	{
		Rest += Dt * TIKK * Fart; int32 Vern = 0;
		while (Rest >= 1.0 && ++Vern < 200) { Rest -= 1.0; Bygd.Tikk(); }
		if (Vern >= 200) Rest = 0.0;
	}
	SeEtterEndringer(); LesHendelser(); StellMeldinger(Dt);
	Sno = FMath::FInterpConstantTo(Sno, Bygd.Tid() == Aarstid::Vinter ? 1.0 : 0.0, Dt, bMeny ? 0.0 : 0.25 * FMath::Min(Fart, 4)); if (Sno < 0.001) Sno = 0.0;
	if (Bygd.Dag() != Dagvist) { Dagvist = Bygd.Dag(); Lagre(); Lyd->Spill(ELyd::NyDag, 0.6f); }

	// kamera: dra i bakken, piltaster eller WASD, og hjulet for å komme nærmere
	const auto Nede = [this](const FKey& A, const FKey& B) { return IsInputKeyDown(A) || IsInputKeyDown(B) ? 1.0 : 0.0; };
	if (!bTest) Kameramal += FVector2D(Nede(EKeys::D, EKeys::Right) - Nede(EKeys::A, EKeys::Left), Nede(EKeys::S, EKeys::Down) - Nede(EKeys::W, EKeys::Up)) * (900.0 * Dt / Zoom * 1.5);
	if (Dra == EDra::Kart) { Kameramal -= (Mus - Dragsted) / Zoom; Kamera = Kameramal; Dragsted = Mus; }
	// utsnittet stopper der skogen slutter. Er vinduet bredere enn hele skogen, stopper zoomen i stedet
	const FVector2D Land(Bygd.B * R, Bygd.H * R); const double Minst = FMath::Max(Vindu.X / (Land.X + 2 * KANT * R), Vindu.Y / (Land.Y + 2 * KANT * R)), Zoomet = FMath::Max(Minst, Zoommal * Vindu.Y / 1080.0);
	const auto Innenfor = [&](FVector2D K, double Z) { const auto En = [&](double V, double L, double Halv) { const double Ut = FMath::Max(0.0, Halv - KANT * R); return Ut * 2.0 >= L ? L * 0.5 : FMath::Clamp(V, Ut, L - Ut); }; return FVector2D(En(K.X, Land.X, Vindu.X * 0.5 / Z), En(K.Y, Land.Y, Vindu.Y * 0.5 / Z)); };
	Zoom = FMath::Max(Minst, FMath::Lerp(Zoom, Zoomet, 1.0 - FMath::Exp(-(Start > 0.0 ? 0.6 : 9.0) * Dt)));
	Kameramal = Innenfor(Kameramal, Zoomet); Kamera = Innenfor(FMath::Lerp(Kamera, Kameramal, 1.0 - FMath::Exp(-10.0 * Dt)), Zoom);
	if (bNede && Dra == EDra::Ingen && FVector2D::Distance(Mus, Trykket) > 6.0 && Start <= 0.0)
	{
		Dragsted = Trykket;
		if (const int32 V = PanelUnder(Trykket) || bMeny ? -1 : VerktoyUnder(Trykket); V >= 0) { Dra = EDra::Bygg; DraSlag = Verktoy[V]; Valgt = 0; Lyd->Spill(ELyd::Loft); }
		else if (!PaaFlate(Trykket)) Dra = EDra::Kart;
	}
	Paneltid += Dt; if (Valgt && !Bygd.Finn(Valgt)) Valgt = 0;
	Maal = Valgt && !Barn(Valgt) && Dra == EDra::Ingen && !PaaFlate(Mus) && !FolkUnder(Mus) ? Maalrute(Mus) : FIntPoint(-1, -1);

	// folk glir mellom rutene, og blir litt klemt når de lander
	for (const Folk& F : Bygd.folk)
	{
		FVis& V = Vis.FindOrAdd(F.id); const double K = F.steg > 0 ? FMath::Clamp(1.0 - (F.steg - Rest) / FMath::Max(1, F.stegAlt), 0.0, 1.0) : 0.0;
		const FVector2D Ny((F.x + (F.tx - F.x) * K + 0.5) * R, (F.y + (F.ty - F.y) * K + 0.8) * R);
		if (F.steg > 0 && F.tx != F.x) V.bSpeil = F.tx < F.x;
		if (V.Figur.IsEmpty()) V.Sted = Ny; V.Figur = UTF8_TO_TCHAR(F.figur.c_str()); // barn får en ny figur når de blir voksne
		const bool bSover = F.plan.gjor == Gjor::Sov && F.bane.empty() && F.steg == 0; if (V.bSov && !bSover) V.Vaakn = 1.3 + 0.5 * Slump(F.id, 4); V.bSov = bSover; if (F.steg == 0) V.Vaakn = FMath::Max(0.0, V.Vaakn - Dt); else V.Vaakn = 0.0;
		V.Sted = Ny; V.Hopp += Dt * Fart * (F.steg > 0 ? 44.0 / FMath::Max(1, F.stegAlt) : 0.0);
		if (F.plan.gjor == Gjor::Ingenting && F.steg == 0 && F.bane.empty())
		{
			// ser på den man prater med, mot bålet, eller litt rundt seg
			if (F.fritid == Fritid::Prat) { if (const FVis* M = Vis.Find(F.med)) V.bSpeil = M->Sted.X < Ny.X; }
			else if (F.fritid == Fritid::Sitt) { for (const FLampe& L : Lamper) if (L.Radius > 200.0) V.bSpeil = L.Sted.X < Ny.X; }
			else if (F.fritid == Fritid::Staa) V.bSpeil = Slump(static_cast<int32>(Tid / 2.6 + F.id * 0.31), F.id) > 0.5;
		}
		if (F.plan.gjor == Gjor::Spis && F.plan.begynt && FMath::FRand() < Dt * 6.0) Stov(Ny - FVector2D(0, 28), TEXT("prikk"), 1, Farge(0xa8e8c0), 24, 160); V.Sprett = FMath::Max(0.0, V.Sprett - Dt * 3.0);
		if (F.antall > V.Antall) { Oppsprett.Add({Ny - FVector2D(0, 52), FString::Printf(TEXT("+%d"), F.antall - V.Antall), F.vare, 0.0}); Lyd->Spill(ELyd::Plukk, 0.5f); }
		else if (F.antall < V.Antall && F.plan.gjor != Gjor::Arbeid) Lyd->Spill(ELyd::Slipp, 0.35f);
		V.Antall = F.antall;
		// slagene i arbeidet: flis, stein, sprut og jord
		if (F.plan.gjor == Gjor::Arbeid && F.plan.begynt && Fart > 0 && !bMeny)
		{
			const double Slag1 = FMath::Fmod(Tid * 1.7 + F.id * 0.37, 1.0), Slag0 = FMath::Fmod((Tid - Dt) * 1.7 + F.id * 0.37, 1.0);
			if (Slag1 < Slag0)
			{
				auto I = Bygd.ting.find(F.plan.maal); const FVector2D M = I == Bygd.ting.end() ? Ny : FVector2D(I->second.x + I->second.b * 0.5, I->second.y + I->second.h * 0.8) * R; if (I != Bygd.ting.end() && FMath::Abs(M.X - Ny.X) > 4.0) V.bSpeil = M.X < Ny.X;
				const double Naer = FMath::Clamp(1.0 - FVector2D::Distance(Ny, Kamera) / 700.0, 0.0, 1.0);
				switch (F.plan.jobb)
				{
				case Jobb::Hogg: Stov(M - FVector2D(0, 18), TEXT("prikk"), 5, Farge(0xe8b46a), 70, 260); Stov(M - FVector2D(0, 80), TEXT("blad"), 3, Farge(0x8ccc48), 26, 26); Lyd->Spill(ELyd::Hogg, 0.5f * Naer); break;
				case Jobb::Gruve: Stov(M - FVector2D(0, 20), TEXT("prikk"), 6, Farge(0xc9d6e0), 80, 280); Lyd->Spill(ELyd::Hakke, 0.6f * Naer); break;
				case Jobb::Fiske: { auto Vann = [&](int32 X, int32 Y) { return X >= 0 && Y >= 0 && X < Bygd.B && Y < Bygd.H && Bygd.vann[Y * Bygd.B + X]; }; V.bSpeil = !Vann(F.x + 1, F.y) && Vann(F.x - 1, F.y); Stov(Ny + FVector2D(V.bSpeil ? -36 : 36, -4), TEXT("prikk"), 4, Farge(0xc8f4f0), 34, 160); Lyd->Spill(ELyd::Plask, 0.5f * Naer); break; }
				case Jobb::Dyrk: Stov(M, TEXT("prikk"), 4, Farge(0x9c6a44), 36, 200); Lyd->Spill(ELyd::Grav, 0.5f * Naer); break;
				case Jobb::Bygg: Stov(M - FVector2D(0, 10), TEXT("prikk"), 5, Farge(0xffd890), 60, 240); Lyd->Spill(ELyd::Hamre, 0.5f * Naer); break;
				default: break;
				}
			}
		}
	}
	for (FFnugg& F : Fnugg) { F.Liv -= Dt; F.Fart.Y += F.Tyngde * Dt; F.Sted += F.Fart * Dt; }
	Fnugg.RemoveAllSwap([](const FFnugg& F) { return F.Liv <= 0.0; }); for (FOppsprett& O : Oppsprett) O.Tid += Dt; Oppsprett.RemoveAll([](const FOppsprett& O) { return O.Tid > 1.3; });
	for (int32 I = Fall.Num() - 1; I >= 0; --I)
	{
		Fall[I].Tid += Dt; if (Fall[I].Tid < 1.15) continue;
		const FVector2D S = Fall[I].Sted; for (int32 K = 0; K < 5; ++K) Stov(S + FVector2D(Fall[I].Vei * (30 + K * 15), -4), TEXT("blad"), 5, K % 2 ? Farge(0x8ccc48) : Farge(0x2a8450), 70, 60); Stov(S + FVector2D(Fall[I].Vei * 60, 0), TEXT("poff"), 7, Farge(0xd8e8c8, 0.7f), 50, -10); Lyd->Spill(ELyd::Trefall, 0.8f * FMath::Clamp(1.0 - FVector2D::Distance(S, Kamera) / 700.0, 0.0, 1.0)); Fall.RemoveAt(I);
	}
	// blader som daler og ildfluer om natten
	if (FMath::FRand() < Dt * 5.0 * (1.0 - Sno)) { const FVector2D S = Kamera + FVector2D(FMath::FRandRange(-0.6, 0.6) * Vindu.X, -0.6 * Vindu.Y) / Zoom; Fnugg.Add({S, FVector2D(FMath::FRandRange(-24.0, -6.0), FMath::FRandRange(18.0, 32.0)), 14.0, 14.0, FMath::FRandRange(-90.0, 90.0), 0.0, 1.0, FMath::RandBool() ? Farge(0xfcd04a) : Farge(0x8ccc48), TEXT("blad")}); }
	for (const FLampe& L : Lamper) if (L.Radius > 200.0 && FMath::FRand() < Dt * 7.0) Fnugg.Add({L.Sted + FVector2D(FMath::FRandRange(-6.0, 6.0), -14.0), FVector2D(FMath::FRandRange(-8.0, 8.0), FMath::FRandRange(-46.0, -26.0)), 1.2, 1.2, 0.0, 0.0, 0.7, Farge(0xffb23c), TEXT("prikk")});
	// lyset slipper langsomt inn der trærne er borte
	for (int32 I = 0; I < Skyggekart.Num(); ++I) Skyggekart[I] += (Skyggemal[I] - Skyggekart[I]) * static_cast<float>(1.0 - FMath::Exp(-1.6 * Dt));
	Lamper.Reset(); const double Nattgrad = FMath::Clamp((Bygd.tikk % DOGN - NATT + 200) / 200.0, 0.0, 1.0);
	for (auto& [Id, T] : Bygd.ting)
	{
		if (T.slag == Slag::Baal && Slukket(T)) { if (FMath::FRand() < Dt * 2.0) Stov(FVector2D(T.x + 0.5, T.y + 0.4) * R, TEXT("poff"), 1, Farge(0xaab4cc, 0.45f), 10, -40); }
		else if (T.slag == Slag::Baal) Lamper.Add({FVector2D(T.x + 0.5, T.y + 0.6) * R, 300.0 + 12.0 * FMath::Sin(Tid * 9.0) + 8.0 * FMath::Sin(Tid * 23.0), 1.0f});
		if (T.slag == Slag::Hus && !Slukket(T)) Lamper.Add({FVector2D(T.x + T.b * 0.5, T.y + T.h + 0.2) * R, 150.0, static_cast<float>(0.25 + 0.65 * Nattgrad)});
	}
	if (Malpop > 0.0) Malpop = FMath::Max(0.0, Malpop - Dt); int32 A = 0, B = 0; while (Start <= 0.0 && !Mal(A, B).IsEmpty() && A >= B) { ++Bygd.maalnr; Malpop = 1.0; Lyd->Spill(ELyd::Maal, 0.7f); }
	Lyd->Folg(Bygd, Kamera / R, Dt, Fart, bMeny);
}

void ASkog::SeEtterEndringer()
{
	bool bTraer = Skyggekart.IsEmpty(); TSet<int32> Her;
	for (auto& [Id, T] : Bygd.ting)
	{
		Her.Add(Id); int32* For = Sist.Find(Id); const int32 Na = static_cast<int32>(T.slag); const FVector2D Midt((T.x + T.b * 0.5) * R, (T.y + T.h) * R);
		if (For && *For != Na)
		{
			if (T.slag == Slag::Spire) { double Vei = 1.0; for (const Folk& F : Bygd.folk) if (FMath::Abs(F.x - T.x) < 2 && FMath::Abs(F.y - T.y) < 2) Vei = F.x > T.x ? -1.0 : 1.0; Fall.Add({FVector2D(T.x + 0.5, T.y + 0.85) * R, T.x * 131 + T.y * 17, 0.0, Vei}); bTraer = true; }
			if (T.slag == Slag::Hus || T.slag == Slag::Lager) { Stov(Midt - FVector2D(0, 20), TEXT("poff"), 16, Farge(0xfff6dc, 0.8f), 110, -20); Stov(Midt - FVector2D(0, 60), TEXT("blad"), 24, Farge(Gull), 170, 170); Lyd->Spill(ELyd::Ferdig); }
		}
		else if (!For && !Skyggekart.IsEmpty() && T.slag != Slag::Haug) Stov(Midt - FVector2D(0, 8), TEXT("poff"), 3, Farge(0xc9a77a, 0.6f), 40, -10);
		Sist.Add(Id, Na);
	}
	for (auto I = Sist.CreateIterator(); I; ++I) if (!Her.Contains(I.Key())) I.RemoveCurrent();
	if (!bTraer) return;
	// skygge: hvor tett trærne står rundt hver rute
	const int32 B = Bygd.B, H = Bygd.H; TArray<float> T; T.SetNumZeroed(B * H); for (auto& [Id, Q] : Bygd.ting) if (Q.slag == Slag::Tre) T[Q.y * B + Q.x] = 1.0f;
	Skyggemal.SetNumZeroed(B * H);
	for (int32 Y = 0; Y < H; ++Y) for (int32 X = 0; X < B; ++X)
	{
		float S = 0.0f, V = 0.0f; for (int32 J = -2; J <= 2; ++J) for (int32 I = -2; I <= 2; ++I) { const float W = 1.0f / (1 + I * I + J * J); const int32 A = X + I, C = Y + J; S += W * (A < 0 || C < 0 || A >= B || C >= H ? 0.85f : T[C * B + A]); V += W; }
		Skyggemal[Y * B + X] = S / V;
	}
	if (Skyggekart.IsEmpty()) Skyggekart = Skyggemal;
}

void ASkog::Stov(FVector2D Sted, const TCHAR* Figur, int32 Antall, FLinearColor Tone, double Fartt, double Tyngde)
{
	if (Fnugg.Num() > 900) return;
	for (int32 I = 0; I < Antall; ++I) { const double V = FMath::FRandRange(0.0, 2.0 * UE_DOUBLE_PI), F = Fartt * FMath::FRandRange(0.4, 1.0), L = FMath::FRandRange(0.4, 0.9); Fnugg.Add({Sted + FVector2D(FMath::FRandRange(-8.0, 8.0), FMath::FRandRange(-6.0, 6.0)), FVector2D(FMath::Cos(V) * F, FMath::Sin(V) * F - Tyngde * 0.25), L, L, FMath::FRandRange(-300.0, 300.0), Tyngde, FMath::FRandRange(0.7, 1.3), Tone, Figur}); }
}

// ------------------------------------------------ mus og taster. Flaten er 540 høy uansett vindu
int32 ASkog::FolkUnder(FVector2D Skjerm) const
{
	const FVector2D V = TilVerden(Skjerm); int32 Best = 0; double D = -1e9;
	for (const Folk& F : Bygd.folk) if (const FVis* S = Vis.Find(F.id)) if (FMath::Abs(V.X - S->Sted.X) < 17.0 && V.Y < S->Sted.Y + 6.0 && V.Y > S->Sted.Y - 52.0 && S->Sted.Y > D) { D = S->Sted.Y; Best = F.id; }
	return Best;
}
int32 ASkog::Pekt() const { if (PanelUnder(Mus)) return 0; if (const int32 K = KortUnder(Mus)) return K; return PaaFlate(Mus) ? 0 : FolkUnder(Mus); }
bool ASkog::PanelUnder(FVector2D Skjerm) const { const FVector2D D = TilFlate(Skjerm) - Panelsted; return Valgt && D.X >= 0.0 && D.Y >= 0.0 && D.X < PB && D.Y < PH; }
int32 ASkog::JobbUnder(FVector2D Skjerm) const
{
	if (Valgt && !Barn(Valgt)) for (int32 I = 0; I < 7; ++I) { const FVector2D D = TilFlate(Skjerm) - Jobbsted(I); if (D.X >= 0.0 && D.Y >= 0.0 && D.X < JB && D.Y < JH) return I; }
	return -1;
}
bool ASkog::PaaFlate(FVector2D Skjerm) const
{
	const FVector2D F = TilFlate(Skjerm); if (bMeny || PanelUnder(Skjerm) || KortUnder(Skjerm) || VerktoyUnder(Skjerm) >= 0 || KnappUnder(Skjerm) >= 0) return true;
	return (F.X < MARG + Venstre.X && F.Y < MARG + Venstre.Y) || (F.X > Flatebredde() - MARG - Hoyre && F.Y < MARG + TOPP) || (Vinterpanel() && F.X > Vintersted().X && F.Y < Vintersted().Y + VH);
}
FVector2D ASkog::Trefot(const Ting& T) { const int32 Fro = T.x * 131 + T.y * 17; return FVector2D((T.x + 0.5) * R + (Slump(Fro, 5) - 0.5) * 12.0, (T.y + 0.85) * R + (Slump(Fro, 6) - 0.5) * 8.0); }
FIntPoint ASkog::Maalrute(FVector2D Skjerm) const
{
	const FVector2D V = TilVerden(Skjerm); const FIntPoint Q = Rute(V); const Ting* Her = Bygd.Paa(Q.X, Q.Y); const Jobb J = Bygd.JobbPaa(Q.X, Q.Y);
	if (J != Jobb::Ingen && J != Jobb::Hogg) return Q; // jorder, tomter, stein og vann er flate og går foran trærne
	FIntPoint Best = Q; double Fremst = Her && Her->slag == Slag::Tre ? -1e8 : -1e9;
	for (auto& [Id, T] : Bygd.ting)
	{
		if (T.slag == Slag::Tre)
		{
			const FVector2D F = Trefot(T), D = V - F; const double S = 1.0 + 0.3 * Slump(T.x * 131 + T.y * 17, 3);
			if (D.Y < 4.0 && D.Y > -112.0 * S && FMath::Abs(D.X) < (D.Y > -36.0 * S ? 12.0 : 32.0) * S && F.Y > Fremst) { Fremst = F.Y; Best = FIntPoint(T.x, T.y); }
		}
		else if (T.slag == Slag::Berg)
		{
			const FVector2D D = V - FVector2D(T.x + 0.5, T.y + 1.0) * R; if (D.Y < 0.0 && D.Y > -42.0 && FMath::Abs(D.X) < 20.0 && (T.y + 0.92) * R > Fremst) { Fremst = (T.y + 0.92) * R; Best = FIntPoint(T.x, T.y); }
		}
	}
	return Best;
}
int32 ASkog::KortUnder(FVector2D Skjerm) const
{
	const FVector2D F = TilFlate(Skjerm); const int32 N = static_cast<int32>(Bygd.folk.size()); for (int32 I = 0; I < N; ++I) { const FVector2D D = F - Kortsted(I); if (D.X >= 0.0 && D.Y >= -4.0 && D.X < (I == N - 1 ? KB + MELLOM : Kortsteg()) && D.Y < KH + MARG) return Bygd.folk[I].id; }
	return 0;
}
int32 ASkog::VerktoyUnder(FVector2D Skjerm) const
{
	const FVector2D F = TilFlate(Skjerm); for (int32 I = 0; I < 3; ++I) { const FVector2D D = F - Verktoysted(I); if (D.X >= 0.0 && D.Y >= -4.0 && D.X < KB + MELLOM && D.Y < KH + MARG) return I; }
	return -1;
}
int32 ASkog::KnappUnder(FVector2D Skjerm) const // 0 pause, 1 vanlig, 2 fort. I menyen: 10 fortsett, 11 ny skog, 12 avslutt, 13 lyd av og på, 14 forrige bygd, 20 til 29 lydstyrke
{
	const FVector2D F = TilFlate(Skjerm); const double B = Vindu.X / Flateskala();
	if (bMeny) { for (int32 I = 0; I < 4; ++I) if (FMath::Abs(F.X - B * 0.5) < 80.0 && FMath::Abs(F.Y - (232.0 + I * 40.0)) < 16.0) return MENY[I]; if (FMath::Abs(F.Y - 391.0) < 12.0) { const double X = F.X - B * 0.5; if (X >= 44.0 && X < 82.0) return 13; if (X >= -40.0 && X < 40.0) return 20 + FMath::FloorToInt((X + 40.0) / 8.0); } return -1; }
	for (int32 I = 0; I < 3; ++I) { const FVector2D D = F - Fartsted(I); if (D.X >= 0.0 && D.X < KNAPP && D.Y >= -4.0 && D.Y < TOPP + 4.0) return I; }
	return -1;
}
void ASkog::Knapp(int32 Nr)
{
	if (Nr == 13) Lyd->bStille = !Lyd->bStille; else if (Nr >= 20) { Lyd->Volum = (Nr - 19) / 10.0f; Lyd->bStille = false; } if (Nr == 13 || Nr >= 20) LagreLyd();
	Lyd->Spill(ELyd::Klikk); if (Nr != 11) bSikker = false;
	if (Nr < 3) Fart = Nr == 0 ? 0 : Nr == 1 ? 1 : 4;
	else if (Nr == 10) bMeny = false; else if (Nr == 11) { if (!bSikker) { bSikker = true; Sikkertid = Tid; } else if (Tid - Sikkertid > 0.5) { TaVare(); NyttSpill(); } } /* et dobbeltklikk er ikke et ja */ else if (Nr == 14) { if (Forrige()) ByttBygd(); } else if (Nr == 12) UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
FIntPoint ASkog::Byggested(Slag S, FVector2D Skjerm) const
{
	int B, H; Bygd::Storrelse(S, B, H); if (S == Slag::Aaker) { B = 3; H = 2; }
	const FVector2D V = TilVerden(Skjerm) / R; return FIntPoint(FMath::RoundToInt(V.X - B * 0.5), FMath::RoundToInt(V.Y - H * 0.5));
}
void ASkog::Trykk()
{
	bNede = true; Trykket = Mus; Dra = EDra::Ingen;
	if (Start > 1.5) { Start = 1.5; bNede = false; return; } // hopp over åpningen
}
void ASkog::Velg(int32 Id, bool bFraKort)
{
	Valgt = Id; Paneltid = 0.0; Lyd->Spill(ELyd::Klikk); const double Nederst = 540.0 - MARG - KH - 8.0 - PH; FVector2D S(0, Nederst);
	if (bFraKort) { for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I) if (Bygd.folk[I].id == Id) S.X = Kortsted(I).X + KB * 0.5; }
	else if (const FVis* V = Vis.Find(Id))
	{
		// over hodet, eller under føttene når det ikke er plass
		const FVector2D Fot = ((V->Sted - Kamera) * Zoom + Vindu * 0.5) / Flateskala(); const double Hode = 58.0 * Zoom / Flateskala(); S = FVector2D(Fot.X, Fot.Y - Hode - PH); if (S.Y < MARG + TOPP + 32.0) S.Y = Fot.Y + 12.0;
	}
	Panelsted = FVector2D(FMath::Clamp(S.X - PB * 0.5, MARG, FMath::Max(MARG, Flatebredde() - MARG - PB)), FMath::Min(S.Y, Nederst));
}
void ASkog::Kvitter(int32 Id, FVector2D Sted)
{
	FVis& V = Vis.FindOrAdd(Id); V.Sprett = 1.0; Stov(Sted, TEXT("prikk"), 10, Farge(Gull), 90, 100); if (const Folk* F = Bygd.Finn(Id)) Oppsprett.Add({V.Sted - FVector2D(0, 58), FString(Bygd::Tekst(F->jobb)) + TEXT("!"), -1, 0.0});
	Lyd->Spill(ELyd::Kort); Valgt = 0;
}
void ASkog::Slipp()
{
	if (!bNede) return;
	bNede = false; const EDra D = Dra; Dra = EDra::Ingen;
	if (D == EDra::Ingen)
	{
		// trykket ned ett sted og sluppet et annet er ikke et klikk
		if (KnappUnder(Trykket) != KnappUnder(Mus) || JobbUnder(Trykket) != JobbUnder(Mus) || PanelUnder(Trykket) != PanelUnder(Mus) || KortUnder(Trykket) != KortUnder(Mus)) return;
		if (JobbUnder(Mus) < 0 && !PanelUnder(Mus)) if (const int32 K = KnappUnder(Mus); K >= 0) { Knapp(K); return; }
		if (bMeny) return;
		if (const int32 J = JobbUnder(Mus); J >= 0) { const int32 Hvem = Valgt; if (Bygd.GiJobb(Hvem, JOBBVALG[J])) Kvitter(Hvem, Vis.FindOrAdd(Hvem).Sted); return; }
		if (PanelUnder(Mus)) return;
		if (const int32 F = KortUnder(Mus)) { if (F != Valgt) Velg(F, true); else if (const FVis* V = Vis.Find(F)) { Kameramal = V->Sted - FVector2D(0, 20); Lyd->Spill(ELyd::Klikk); } return; } // klikk en gang til for å se personen
		if (PaaFlate(Mus)) return;
		if (const int32 F = FolkUnder(Mus)) { if (F != Valgt) Velg(F, false); else { Valgt = 0; Lyd->Spill(ELyd::Slipp); } return; }
		if (!Valgt) return;
		// snarveien: rett på et tre, en stein, et jorde, vannet, en tomt eller et lager
		const FIntPoint Q = Maalrute(Mus); const int32 Hvem = Valgt;
		if (Bygd.JobbPaa(Q.X, Q.Y) != Jobb::Ingen && Bygd.GiOppgave(Hvem, Q.X, Q.Y)) Kvitter(Hvem, TilVerden(Mus)); else { Valgt = 0; Lyd->Spill(ELyd::Slipp); }
		return;
	}
	if (D == EDra::Kart) return;
	const bool bFlate = TilFlate(Mus).Y > 450.0 && (KortUnder(Mus) || VerktoyUnder(Mus) >= 0);
	if (D == EDra::Bygg && !bFlate)
	{
		const FIntPoint Q = Byggested(DraSlag, Mus); bool bGikk = false;
		if (DraSlag == Slag::Aaker) { for (int32 I = 0; I < 6; ++I) bGikk |= Bygd.Bygg(DraSlag, Q.X + I % 3, Q.Y + I / 3) >= 0; } else bGikk = Bygd.Bygg(DraSlag, Q.X, Q.Y) >= 0;
		Lyd->Spill(bGikk ? ELyd::Kort : ELyd::Feil);
	}
}

bool ASkog::InputKey(const FInputKeyEventArgs& A)
{
	const bool bNed = A.Event == IE_Pressed || A.Event == IE_DoubleClick;
	if (A.Key == EKeys::LeftMouseButton && (bNed || A.Event == IE_Released))
	{
		if (UGameViewportClient* V = GetWorld()->GetGameViewport(); V && !bTest) { FVector2D M; if (V->GetMousePosition(M)) Mus = M; }
		if (bNed) Trykk(); else Slipp(); return true;
	}
	if (bNed && A.Key == EKeys::RightMouseButton)
	{
		if (Dra != EDra::Ingen) { Dra = EDra::Ingen; bNede = false; } // angre
		else if (Valgt) { Valgt = 0; Lyd->Spill(ELyd::Slipp); }
		else if (!bMeny) { const FIntPoint Q = Rute(TilVerden(Mus)); if (const Ting* T = Bygd.Paa(Q.X, Q.Y)) if (Bygd.Fjern(T->id)) Lyd->Spill(ELyd::Slipp); }
		return true;
	}
	if (bNed && A.Key == EKeys::Escape) { if (Dra != EDra::Ingen) { Dra = EDra::Ingen; bNede = false; } else if (Start > 0.0) Start = FMath::Min(Start, 1.5); else if (Valgt) Valgt = 0; else { bMeny = !bMeny; bSikker = false; } return true; }
	if (bNed && A.Key == EKeys::SpaceBar) { if (Start > 0.0) Start = FMath::Min(Start, 1.5); else Knapp(Fart == 0 ? 1 : 0); return true; }
	if (bNed && (A.Key == EKeys::MouseScrollUp || A.Key == EKeys::MouseScrollDown)) { const double T[] = {1.0, 1.35, UTSIKT, 2.5, 4.0}; int32 I = 2; for (int32 K = 0; K < 5; ++K) if (FMath::Abs(T[K] - Zoommal) < 0.01) I = K; Zoommal = T[FMath::Clamp(I + (A.Key == EKeys::MouseScrollUp ? 1 : -1), 0, 4)]; return true; }
	return Super::InputKey(A);
}

// ------------------------------------------------ vinteren
int32 ASkog::VinterIgjen()
{
	const int32 For = Bygd.tikk; int32 N = 0; for (; N < AARSDAGER && Bygd.Tid() == Aarstid::Vinter; ++N) Bygd.tikk += DOGN; // spør reglene om dagene framover
	Bygd.tikk = For; return N;
}
ASkog::FForraad ASkog::Forraad()
{
	const int32 Igjen = VinterIgjen(), T = Bygd.tikk % DOGN; FForraad F; F.bVinter = Igjen > 0; F.Dager = F.bVinter ? Igjen : AARSDAGER;
	F.Mat = Bygd.Antall(FISK) + Bygd.Antall(KAAL); F.Ved = Bygd.Antall(VED); F.MatPerDag = FMath::Max(1, Bygd.MatPerDag()); F.VedPerNatt = FMath::Max(1, Bygd.VedPerNatt());
	// det som alt er gått av dagen og natten, trengs det ikke noe til
	const double D = F.Dager - (F.bVinter ? static_cast<double>(T) / DOGN : 0.0), N = F.Dager - (F.bVinter ? FMath::Max(0.0, static_cast<double>(T - NATT) / (DOGN - NATT)) : 0.0);
	F.ManglerMat = FMath::Max(0, FMath::CeilToInt(D * F.MatPerDag) - F.Mat); F.ManglerVed = FMath::Max(0, FMath::CeilToInt(N * F.VedPerNatt) - F.Ved); return F;
}
bool ASkog::Slukket(const Ting& T) const { return Bygd.Tid() == Aarstid::Vinter && T.varme <= 0 && Bygd.Antall(VED) == 0; }
FString ASkog::Raad(const FForraad& F)
{
	if (!F.bVinter && F.Mat < F.MatPerDag) return FString::Printf(TEXT("Fish or harvest %d food today"), F.MatPerDag - F.Mat);
	// det som rekker kortest, kommer først
	if (F.ManglerVed && (!F.ManglerMat || F.Ved * F.MatPerDag <= F.Mat * F.VedPerNatt))
		return !F.bVinter ? FString::Printf(TEXT("Store %d more wood by winter"), F.ManglerVed) : F.Ved < F.VedPerNatt && !Bygd.Natt() ? FString::Printf(TEXT("Chop %d more wood today"), F.VedPerNatt - F.Ved) : FString::Printf(TEXT("Chop %d more wood"), F.ManglerVed);
	if (F.ManglerMat) return F.bVinter ? FString::Printf(TEXT("Catch %d more fish"), F.ManglerMat) : FString::Printf(TEXT("Store %d more food by winter"), F.ManglerMat);
	for (const Folk& A : Bygd.folk) if (A.grunn == Grunn::ForKaldt) return FString::Printf(TEXT("Give %s a winter job"), UTF8_TO_TCHAR(A.navn.c_str()));
	return F.bVinter ? TEXT("Enough to last the winter") : TEXT("Ready for winter");
}
bool ASkog::Barn(int32 Id) const { for (const Folk& F : Bygd.folk) if (F.id == Id) return F.barn; return false; }
FString ASkog::Navn(int32 Id) const { for (const Folk& F : Bygd.folk) if (F.id == Id) return UTF8_TO_TCHAR(F.navn.c_str()); return FString(); }
void ASkog::Feire(int32 X, int32 Y, FLinearColor Tone) { const FVector2D S = FVector2D(X + 0.5, Y + 0.3) * R; Stov(S - FVector2D(0, 20), TEXT("prikk"), 36, Tone, 120, 90); Stov(S - FVector2D(0, 20), TEXT("blad"), 14, Tone, 90, 60); Lyd->Spill(ELyd::Maal, 0.6f); }
bool ASkog::Vinterpanel() const
{
	const FVector2D F = TilFlate(Mus); if (F.Y >= 0.0 && F.Y < MARG + TOPP && F.X > Flatebredde() - MARG - Hoyre && F.X < Flatebredde()) return true;
	return Bygd.DagerTilVinter() <= AARSDAGER || Bygd.Antall(FISK) + Bygd.Antall(KAAL) < Bygd.MatPerDag();
}
void ASkog::LesHendelser()
{
	// flere av samme slag på én gang blir til én beskjed
	TMap<int32, TArray<FString>> Hvem; for (const Hendelse& H : Bygd.hendelser)
	{
		Skjedd.Add(H.slag); const FString N = UTF8_TO_TCHAR(H.navn.c_str()); const Folk* F = Bygd.Finn(H.folk); const FLinearColor Rosa = Farge(0xff9ab8);
		if (H.slag == Hendelse::Par || H.slag == Hendelse::Fodt || H.slag == Hendelse::Voksen) { Feire(H.x, H.y, H.slag == Hendelse::Par ? Rosa : Farge(Gull)); if (F) Vis.FindOrAdd(F->id).Sprett = 1.0; }
		// par og fødsler har to navn hver, og får alltid sin egen beskjed
		if (const FString M = F && H.slag == Hendelse::Par ? Navn(F->partner) : FString(); !M.IsEmpty()) Meld({N + TEXT(" and ") + M + TEXT(" are a couple now"), TEXT("hjerte"), Rosa});
		else if (const FString A = F && H.slag == Hendelse::Fodt ? Navn(F->mor) : FString(), C = F ? Navn(F->far) : FString(); !A.IsEmpty() && !C.IsEmpty()) Meld({A + TEXT(" and ") + C + TEXT(" had a child: ") + N, TEXT("hjerte"), Rosa});
		else Hvem.FindOrAdd(H.slag).Add(N);
	}
	Bygd.hendelser.clear();
	for (const auto& [S, N] : Hvem)
	{
		const bool bFlere = N.Num() > 1; const FString Navn = !bFlere ? N[0] : N.Num() == 2 ? N[0] + TEXT(" and ") + N[1] : FString::Printf(TEXT("%s and %d others"), *N[0], N.Num() - 1); const FLinearColor God = Farge(0x8ff0b4), Ille = Farge(0xff8a7c); FMelding M{FString(), nullptr, God};
		switch (S)
		{
		case Hendelse::Par: M.Tekst = Navn + TEXT(" fell in love"); break;
		case Hendelse::Fodt: M.Tekst = Navn + (bFlere ? TEXT(" were born") : TEXT(" was born")); break;
		case Hendelse::Voksen: M.Tekst = Navn + (bFlere ? TEXT(" are all grown up") : TEXT(" is all grown up")); break;
		case Hendelse::Kom: M.Tekst = Navn + TEXT(" moved in"); break;
		case Hendelse::Dro: M = {Navn + TEXT(" gave up and left"), nullptr, Ille}; break;
		case Hendelse::Vinter: M = {TEXT("Winter is here. Nothing grows now"), TEXT("t_vinter"), Farge(0xcfe6ff)}; break;
		case Hendelse::Vaar: M = {TEXT("Spring! Time to plant again"), TEXT("t_vaar"), God}; break;
		case Hendelse::Kaldt: M = {Navn + TEXT(" froze last night"), TEXT("t_kald"), Ille}; break;
		case Hendelse::Sulten: M = {Navn + (bFlere ? TEXT(" are starving") : TEXT(" is starving")), nullptr, Ille}; break;
		}
		M.bIlle = M.Tone == Ille; Meld(M); if (M.bIlle) Lyd->Spill(ELyd::Feil, 0.5f);
	}
}
void ASkog::Meld(FMelding M)
{
	int32 I = Meldinger.Num(); if (M.bIlle) while (I > SYNLIG && !Meldinger[I - 1].bIlle) --I;
	Meldinger.Insert(M, I);
	// blir køen lang, for eksempel når tiden går fort, ryker de eldste gode nyhetene som venter
	while (Meldinger.Num() > 16) { int32 K = SYNLIG; while (K < Meldinger.Num() - 1 && Meldinger[K].bIlle) ++K; Meldinger.RemoveAt(K); }
}
void ASkog::StellMeldinger(double Dt)
{
	for (int32 I = 0; I < FMath::Min(SYNLIG, Meldinger.Num()); ++I) Meldinger[I].Tid += Dt;
	Meldinger.RemoveAll([](const FMelding& M) { return M.Tid > 7.0; });
	// venter det en rød beskjed, gir en god nyhet som har stått en stund, fra seg plassen
	if (Meldinger.Num() > SYNLIG && Meldinger[SYNLIG].bIlle) for (int32 I = 0; I < SYNLIG; ++I) if (!Meldinger[I].bIlle && Meldinger[I].Tid > 2.0) { Meldinger.RemoveAt(I); break; }
}

// Målene leder spilleren gjennom starten. De ser bare på hva som faktisk er gjort
FString ASkog::Mal(int32& Ferdig, int32& Trengs)
{
	int32 Aakre = 0, Hus = 0, Saadd = 0; for (auto& [Id, T] : Bygd.ting) { Aakre += T.slag == Slag::Aaker; Saadd += T.slag == Slag::Aaker && T.saadd; Hus += T.slag == Slag::Hus; }
	const auto Gi = [&](int64 A, int32 B, const TCHAR* S) { Ferdig = static_cast<int32>(FMath::Min<int64>(A, B)); Trengs = B; return FString(S); };
	switch (Bygd.maalnr)
	{
	case 0: return Gi(Bygd.laget[VED] - 10, 12, TEXT("Click Bo, then click a tree"));
	case 1: return Gi(Aakre, 6, TEXT("Drag a Field onto open ground"));
	case 2: return Gi(FMath::Max<int64>(Saadd, (Bygd.laget[KAAL] - 16)), 6, TEXT("Click Ned, then the field"));
	case 3: return Gi(Bygd.laget[STEIN], 6, TEXT("Click someone, then a rock"));
	case 4: return Gi(Hus, 1, TEXT("Place a House, then click Ida and the site"));
	case 5: return Gi(Bygd.laget[FISK], 6, TEXT("Clear a path east, then let Ada fish"));
	case 6: { const FForraad F = Forraad(); const int32 M = F.Dager * F.MatPerDag, V = F.Dager * F.VedPerNatt; return Gi(F.bVinter || Bygd.Aar() > 1 ? M + V : FMath::Min(F.Mat, M) + FMath::Min(F.Ved, V), M + V, TEXT("Store food and wood for winter")); }
	case 7: return Gi(Bygd.Aar() > 1 ? AARSDAGER : Bygd.Tid() == Aarstid::Vinter ? AARSDAGER - VinterIgjen() : 0, AARSDAGER, TEXT("Survive the winter"));
	case 8: return Gi(static_cast<int32>(Bygd.folk.size()), 6, TEXT("Spare beds and food bring new people"));
	case 9: return Gi(static_cast<int32>(Bygd.folk.size()), 12, TEXT("Grow into a town"));
	default: Ferdig = 0; Trengs = 1; return FString();
	}
}
