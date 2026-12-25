#include "Lyd.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Async/ParallelFor.h"
#include "HAL/PlatformTime.h"
#include "Sound/SoundWaveProcedural.h"

#include "Kjerne/Bygd.h"
#include "Kjerne/Herjing.h"
#include "Kjerne/Klang.h"
#include "Kjerne/Miks.h"
#include "Kjerne/Farelyd.h"
#include "Kjerne/Kailyd.h"
#include "Kjerne/Stedlyd.h"

static_assert(static_cast<int32>(ELyd::Antall) == static_cast<int32>(klang::Effekt::Antall), "ELyd og klang::Effekt skal ha de samme lydene");

struct FLydbilde
{
	klang::Lydbilde Bilde{static_cast<uint32>(FPlatformTime::Cycles())};
	klang::Lytter Lytter;
	klang::Slaglytter Slaglytter;
	klang::Flokk Flokk;
	std::vector<klang::Flokk::Dyr> Dyrene;
	klang::Hverdag Hverdag;
	std::vector<klang::Hverdag::En> Dagen;
	klang::Kroliv Kroliv;
	std::vector<klang::Kroliv::Kro> Kroene;
	klang::Farelyd Farelyd;
	klang::Kailyd Kailyd;
	klang::Miks Miks;
	std::vector<klang::Lytter::Hendelse> Hendelser;
};

void ULyd::Start()
{
	UWorld* Verden = GetWorld();
	if (!Stemmer.IsEmpty() || !GetOwner() || !Verden || !Verden->GetAudioDeviceRaw()) return; // uten lydkort er alt stille
	constexpr int32 Lydene = static_cast<int32>(ELyd::Antall);
	Ferdige.SetNum(Lydene);
	ParallelFor(Lydene, [this](int32 Nr) // hver lyd har sin egen plass, så de kan regnes ut samtidig
	{
		for (int32 U = 0; U < klang::Utgaver(static_cast<klang::Effekt>(Nr)); ++U)
		{
			TArray<int16>& Ut = Ferdige[Nr].AddDefaulted_GetRef();
			for (const float V : klang::Lydeffekt(static_cast<klang::Effekt>(Nr), U)) Ut.Add(static_cast<int16>(FMath::Clamp(V, -1.0f, 1.0f) * 32000.0f));
		}
	});
	std::vector<std::vector<float>> Sekunder(Lydene);
	for (int32 Nr = 0; Nr < Lydene; ++Nr) for (const TArray<int16>& U : Ferdige[Nr]) Sekunder[Nr].push_back(static_cast<float>(U.Num()) / klang::TAKT);
	const auto LagStemme = [this](TObjectPtr<UAudioComponent>& Stemme, TObjectPtr<USoundWaveProcedural>& Bolge, int32 Kanaler)
	{
		Bolge = NewObject<USoundWaveProcedural>(this);
		Bolge->SetSampleRate(klang::TAKT);
		Bolge->NumChannels = Kanaler;
		Bolge->Duration = INDEFINITELY_LOOPING_DURATION;
		Bolge->SoundGroup = SOUNDGROUP_UI;
		Bolge->bLooping = false;
		Bolge->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;

		Stemme = NewObject<UAudioComponent>(GetOwner());
		Stemme->bAutoActivate = false;
		Stemme->bAutoDestroy = false;
		Stemme->bAllowSpatialization = false;
		Stemme->bIsUISound = true; // høres også i pause
		Stemme->SetSound(Bolge);
		Stemme->RegisterComponent();
		Stemme->Play();
	};
	Stemmer.SetNum(klang::Miks::STEMMER);
	Bolger.SetNum(klang::Miks::STEMMER);
	for (int32 Nr = 0; Nr < klang::Miks::STEMMER; ++Nr) LagStemme(Stemmer[Nr], Bolger[Nr], 1);
	LagStemme(Bakgrunnstemme, Bakgrunnbolge, 2);
	Bakgrunn = MakeShared<FLydbilde>();
	Bakgrunn->Miks = klang::Miks(MoveTemp(Sekunder));
	Bakgrunn->Lytter.forhold = [this](int A, int B) { return Forhold ? Forhold(A, B) : 0.0f; };
	Bakgrunn->Lytter.underlag = [this](int X, int Y) { return Underlag ? static_cast<klang::Lytter::Underlag>(Underlag(X, Y)) : klang::Lytter::Underlag::Mark; };
}

void ULyd::Folg(const gard::Bygd& Bygd, FVector2D Kamera, float Dt, int32 Fart, bool bMeny, double Tid)
{
	if (!Bakgrunn) return;
	FLydbilde& L = *Bakgrunn;
	L.Hendelser.clear();
	L.Lytter.Folg(Bygd, Kamera.X, Kamera.Y, Dt, Tid, L.Hendelser);
	for (const klang::Lytter::Hendelse& H : L.Hendelser) Spill(static_cast<ELyd>(H.lyd), H.styrke);
	L.Hendelser.clear();
	if (Fart > 0 && !bMeny) L.Flokk.Folg(L.Dyrene, Kamera.X, Kamera.Y, Dt, Bygd.Natt(), L.Hendelser);
	L.Dyrene.clear();
	if (Fart > 0 && !bMeny) L.Hverdag.Folg(L.Dagen, Kamera.X, Kamera.Y, Dt, L.Hendelser);
	L.Dagen.clear();
	if (Fart > 0 && !bMeny) L.Kroliv.Folg(L.Kroene, Kamera.X, Kamera.Y, Dt, L.Hendelser);
	L.Kroene.clear();
	if (Fart > 0 && !bMeny) { L.Farelyd.Folg(Bygd, Kamera.X, Kamera.Y, Dt, L.Hendelser); L.Kailyd.Folg(Bygd, Kamera.X, Kamera.Y, Dt, L.Hendelser); }
	for (const klang::Lytter::Hendelse& H : L.Hendelser) Spill(static_cast<ELyd>(H.lyd), H.styrke);
	if (bSnakk && !bMeny) for (const klang::Lytter::Replikk& Q : L.Lytter.Replikker())
	{
		if (!Si(klang::Snakk(Q.stemme, Q.sliten, Q.fro, Q.varme), Q.styrke)) break;
	}
	klang::Omgivelser Rundt = L.Lytter.Rundt();
	Rundt.regn = Regn;
	Rundt.storm = FMath::Max(Storm, L.Farelyd.Storm());
	Rundt.folkeliv = Byliv;
	Rundt.baal = FMath::Max(Rundt.baal, L.Kroliv.Ild());
	Rundt.brann = FMath::Max(Lagerild, bSlag ? L.Slaglytter.Brann() : 0.0f);
	Sorgtid = FMath::Max(0.0f, Sorgtid - Dt);
	Festtid = FMath::Max(0.0f, Festtid - Dt);
	// I rask fart er natten for kort til en egen melodi, så da går dagens melodi videre
	const klang::Stykke Stykke = bSlag && L.Slaglytter.Fare() ? klang::Stykke::Fare : Sorgtid > 0.0f || L.Lytter.Avskjed() > 0.3f ? klang::Stykke::Sorg : Festtid > 0.0f ? klang::Stykke::Fest : Fart <= 1 && Bygd.Natt() ? klang::Stykke::Natt : klang::Stykke::Dag;
	bSlag = false;
	const float Vik = L.Miks.Bakgrunn(FPlatformTime::Seconds()); // naturen og musikken viker for varsler
	L.Bilde.Sett(Rundt, (bMeny ? 0.35f : 0.85f) * Vik * Effekter.Styrke(), (bMeny ? 0.35f : 0.65f) * Vik * Musikk.Styrke(), Stykke);
	Fyll();
}

void ULyd::Angrep(const gard::herjing::Slag& Slaget, FIntPoint Hjorne, FVector2D Kamera, float Dt, bool bUte)
{
	if (!Bakgrunn) return;
	FLydbilde& L = *Bakgrunn;
	L.Hendelser.clear();
	L.Slaglytter.Folg(Slaget, Kamera.X - Hjorne.X, Kamera.Y - Hjorne.Y, Dt, L.Hendelser, bUte);
	for (const klang::Lytter::Hendelse& H : L.Hendelser) Spill(static_cast<ELyd>(H.lyd), H.styrke);
	bSlag = true;
}

void ULyd::Dyr(int32 Id, ELyd Lyd, FVector2D Sted, bool bUro)
{
	if (Bakgrunn) Bakgrunn->Dyrene.push_back({Id, static_cast<klang::Effekt>(Lyd), Sted.X, Sted.Y, bUro});
}

void ULyd::Hverdag(int32 Id, EHverdag Gjor, FVector2D Sted)
{
	if (Bakgrunn) Bakgrunn->Dagen.push_back({Id, static_cast<klang::Hverdag::Gjor>(Gjor), Sted.X, Sted.Y});
}

void ULyd::Kro(int32 Id, int32 Gjester, FVector2D Sted)
{
	if (Bakgrunn) Bakgrunn->Kroene.push_back({Id, Gjester, Sted.X, Sted.Y});
}

void ULyd::Svar(const gard::Folk& Hvem, bool bJa)
{
	if (bSnakk) Si(klang::Svar(klang::StemmeTil(Hvem), bJa), 0.9f);
}

bool ULyd::Si(const std::vector<float>& Replikk, float Styrke)
{
	if (!bSnakk || bStille || !Bakgrunn || !(Tale.Styrke() > 0.0f)) return false;
	const klang::Miks::Valg Valgt = Bakgrunn->Miks.Prat(static_cast<float>(Replikk.size()) / klang::TAKT, Styrke, FPlatformTime::Seconds());
	if (Valgt.stemme < 0) return false;
	TArray<int16> Prover;
	for (const float V : Replikk) Prover.Add(static_cast<int16>(FMath::Clamp(V, -1.0f, 1.0f) * 32000.0f));
	Legg(Valgt.stemme, MoveTemp(Prover), Valgt.styrke * Tale.Styrke());
	return true;
}

void ULyd::Nullstill()
{
	Regn = Storm = Sorgtid = Festtid = Byliv = Lagerild = 0.0f;
	bSlag = false;
	if (!Bakgrunn) return;
	FLydbilde& L = *Bakgrunn;
	const auto Beholdt = L.Lytter.forhold;
	const auto Grunnen = L.Lytter.underlag;
	L.Lytter = klang::Lytter();
	L.Lytter.forhold = Beholdt;
	L.Lytter.underlag = Grunnen;
	L.Slaglytter = klang::Slaglytter();
	L.Flokk = klang::Flokk();
	L.Hverdag = klang::Hverdag();
	L.Kroliv = klang::Kroliv();
	L.Farelyd = klang::Farelyd();
	L.Kailyd = klang::Kailyd();
	L.Dyrene.clear();
	L.Dagen.clear();
	L.Kroene.clear();
}

void ULyd::Forside()
{
	if (!Bakgrunn) return;
	klang::Omgivelser Skogen;
	Skogen.skog = 0.8f;
	Skogen.baal = 0.35f;
	Bakgrunn->Bilde.Sett(Skogen, 0.45f * Effekter.Styrke(), 0.8f * Musikk.Styrke(), klang::Stykke::Forside);
	Fyll();
}

void ULyd::Sorg(float Sekunder)
{
	Spill(ELyd::Sorgklokke);
	Sorgtid = Sekunder;
}

void ULyd::Fest(bool bBryllup, float Sekunder)
{
	if (bBryllup) Spill(ELyd::Klokker);
	Spill(ELyd::Jubel);
	Festtid = Sekunder;
}

void ULyd::Fyll()
{
	if (!Bakgrunnstemme || !Bakgrunnbolge) return;
	if (bStille) { if (Bakgrunnbolge->GetAvailableAudioByteCount() > 0) Bakgrunnbolge->ResetAudio(); return; } // stille med en gang. Melodien venter der den var
	if (!Bakgrunnstemme->IsPlaying()) Bakgrunnstemme->Play();
	// Holder et kvart sekund klart, så et tregt bilde ikke gir hull
	constexpr int32 Bit = 512, Klart = klang::TAKT / 4;
	float Lyden[Bit * 2]; int16 Prover[Bit * 2];
	for (int32 Igjen = Klart - Bakgrunnbolge->GetAvailableAudioByteCount() / static_cast<int32>(2 * sizeof(int16)); Igjen > 0; Igjen -= Bit)
	{
		Bakgrunn->Bilde.Fyll(Lyden, Bit);
		for (int32 N = 0; N < Bit * 2; ++N) Prover[N] = static_cast<int16>(FMath::Clamp(Lyden[N], -1.0f, 1.0f) * 32000.0f * Volum);
		Bakgrunnbolge->QueueAudio(reinterpret_cast<const uint8*>(Prover), sizeof(Prover));
	}
}

void ULyd::Spill(ELyd Lyd, float Styrke)
{
	const int32 Nr = static_cast<int32>(Lyd);
	if (bStille || !Bakgrunn || !Ferdige.IsValidIndex(Nr) || !(Effekter.Styrke() > 0.0f)) return;
	const klang::Miks::Valg Valgt = Bakgrunn->Miks.Spill(static_cast<klang::Effekt>(Nr), Styrke, FPlatformTime::Seconds());
	if (Valgt.stemme >= 0) Legg(Valgt.stemme, Ferdige[Nr][Valgt.utgave], Valgt.styrke * Effekter.Styrke());
}

void ULyd::Legg(int32 Stemme, TArray<int16> Prover, float Styrke)
{
	if (Prover.IsEmpty()) return;
	const float Ganger = FMath::Min(Styrke, 1.5f) * Volum;
	for (int16& P : Prover) P = static_cast<int16>(FMath::Clamp(P * Ganger, -32767.0f, 32767.0f));
	if (!Stemmer[Stemme]->IsPlaying()) Stemmer[Stemme]->Play();
	Bolger[Stemme]->QueueAudio(reinterpret_cast<const uint8*>(Prover.GetData()), Prover.Num() * static_cast<int32>(sizeof(int16)));
}
