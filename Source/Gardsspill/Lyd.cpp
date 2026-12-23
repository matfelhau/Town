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

static_assert(static_cast<int32>(ELyd::Antall) == static_cast<int32>(klang::Effekt::Antall), "ELyd og klang::Effekt skal ha de samme lydene");

namespace
{
constexpr int32 AntallStemmer = 12, Smaastemmer = 7; // de siste stemmene er bare for viktige lyder
constexpr double Plukkpause = 0.9; // sekunder uten plukk før tonen begynner nederst igjen

/** Sekunder det minst går mellom to like lyder. De som kommer ofte, får god avstand, så de ikke hoper seg opp. 0 for de andre. */
double Avstand(ELyd Lyd)
{
	switch (Lyd)
	{
	case ELyd::Hogg: case ELyd::Hakke: case ELyd::Hamre: case ELyd::Plask: case ELyd::Grav: return 0.10;
	case ELyd::Kurv: case ELyd::Planting: case ELyd::Gruvehakke: case ELyd::Ambolt: return 0.10;
	case ELyd::Klinge: return 0.16;
	case ELyd::Stoet: case ELyd::Falt: return 0.14;
	case ELyd::Ramme: case ELyd::Boette: return 0.30;
	case ELyd::Hov: return 0.05;
	case ELyd::Hone: case ELyd::Sau: case ELyd::Lam: case ELyd::Geit: case ELyd::Rotte: return 0.25;
	case ELyd::Fottrinn: return 0.09;
	case ELyd::Spis: return 0.12;
	case ELyd::Slipp: case ELyd::Plukk: return 0.055;
	default: return 0.0;
	}
}
}

struct FLydbilde
{
	klang::Lydbilde Bilde{static_cast<uint32>(FPlatformTime::Cycles())};
	klang::Lytter Lytter;
	klang::Slaglytter Slaglytter;
	klang::Flokk Flokk;
	std::vector<klang::Flokk::Dyr> Dyrene;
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
	SistSpilt.Init(-10.0, Lydene);
	Sistutgave.Init(0, Lydene);
	Ledig.Init(0.0, AntallStemmer);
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
	Stemmer.SetNum(AntallStemmer);
	Bolger.SetNum(AntallStemmer);
	for (int32 Nr = 0; Nr < AntallStemmer; ++Nr) LagStemme(Stemmer[Nr], Bolger[Nr], 1);
	LagStemme(Bakgrunnstemme, Bakgrunnbolge, 2);
	Bakgrunn = MakeShared<FLydbilde>();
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
	for (const klang::Lytter::Hendelse& H : L.Hendelser) Spill(static_cast<ELyd>(H.lyd), H.styrke);
	if (!bStille && !bMeny) for (const klang::Lytter::Replikk& Q : L.Lytter.Replikker())
	{
		int32 Opptatt = 0; const int32 Valgt = LedigStemme(AntallStemmer, Opptatt);
		if (Valgt == INDEX_NONE) break;
		TArray<int16> Prover;
		for (const float V : klang::Snakk(Q.stemme, Q.sliten, Q.fro)) Prover.Add(static_cast<int16>(FMath::Clamp(V, -1.0f, 1.0f) * 32000.0f));
		Legg(Valgt, MoveTemp(Prover), Q.styrke);
	}
	klang::Omgivelser Rundt = L.Lytter.Rundt();
	Rundt.regn = Regn;
	Rundt.storm = Storm;
	if (bSlag) Rundt.brann = L.Slaglytter.Brann();
	Sorgtid = FMath::Max(0.0f, Sorgtid - Dt);
	// I rask fart er natten for kort til en egen melodi, så da går dagens melodi videre
	const klang::Stykke Stykke = bSlag && L.Slaglytter.Fare() ? klang::Stykke::Fare : Sorgtid > 0.0f ? klang::Stykke::Sorg : Fart <= 1 && Bygd.Natt() ? klang::Stykke::Natt : klang::Stykke::Dag;
	bSlag = false;
	L.Bilde.Sett(Rundt, bMeny ? 0.35f : 0.85f, bMeny ? 0.35f : 0.65f, Stykke);
	Fyll();
}

void ULyd::Angrep(const gard::herjing::Slag& Slaget, FIntPoint Hjorne, FVector2D Kamera, float Dt)
{
	if (!Bakgrunn) return;
	FLydbilde& L = *Bakgrunn;
	L.Hendelser.clear();
	L.Slaglytter.Folg(Slaget, Kamera.X - Hjorne.X, Kamera.Y - Hjorne.Y, Dt, L.Hendelser);
	for (const klang::Lytter::Hendelse& H : L.Hendelser) Spill(static_cast<ELyd>(H.lyd), H.styrke);
	bSlag = true;
}

void ULyd::Dyr(int32 Id, ELyd Lyd, FVector2D Sted, bool bUro)
{
	if (Bakgrunn) Bakgrunn->Dyrene.push_back({Id, static_cast<klang::Effekt>(Lyd), Sted.X, Sted.Y, bUro});
}

void ULyd::Forside()
{
	if (!Bakgrunn) return;
	klang::Omgivelser Skogen;
	Skogen.skog = 0.8f;
	Skogen.baal = 0.35f;
	Bakgrunn->Bilde.Sett(Skogen, 0.45f, 0.8f, klang::Stykke::Forside);
	Fyll();
}

void ULyd::Sorg(float Sekunder)
{
	Spill(ELyd::Sorgklokke);
	Sorgtid = Sekunder;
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
	if (bStille || Stemmer.IsEmpty() || !Ferdige.IsValidIndex(Nr) || Ferdige[Nr].IsEmpty() || !(Styrke > 0.0f)) return;

	const double Naa = FPlatformTime::Seconds(), Siden = Naa - SistSpilt[Nr], Minst = Avstand(Lyd);
	if (Siden < FMath::Max(Minst, 0.03)) return;
	const bool bOfte = Minst > 0.0;
	const int32 Utgavene = Ferdige[Nr].Num();
	int32 Utgave = 0;
	if (Lyd == ELyd::Plukk) Utgave = Siden > Plukkpause ? 0 : FMath::Min(Sistutgave[Nr] + 1, Utgavene - 1);
	else if (Utgavene > 1) Utgave = (Sistutgave[Nr] + FMath::RandRange(1, Utgavene - 1)) % Utgavene; // aldri den samme to ganger på rad
	if (bOfte && Lyd != ELyd::Plukk && Siden < Minst * 3.0) Styrke *= 0.7f; // en jevn strøm dempes

	// Lydene som kommer ofte, får ikke bruke de siste stemmene, og blir svakere jo flere som alt spiller
	const int32 Antall = bOfte ? Smaastemmer : AntallStemmer;
	int32 Opptatt = 0; const int32 Valgt = LedigStemme(Antall, Opptatt);
	if (Valgt == INDEX_NONE) return;
	if (bOfte) Styrke *= 1.0f - 0.07f * Opptatt;

	Legg(Valgt, Ferdige[Nr][Utgave], Styrke);
	SistSpilt[Nr] = Naa;
	Sistutgave[Nr] = Utgave;
}

int32 ULyd::LedigStemme(int32 Antall, int32& Opptatt) const
{
	const double Naa = FPlatformTime::Seconds();
	int32 Valgt = INDEX_NONE;
	Opptatt = 0;
	for (int32 S = 0; S < FMath::Min(Antall, Stemmer.Num()); ++S)
	{
		if (Ledig[S] > Naa) ++Opptatt;
		else if (Valgt == INDEX_NONE && Stemmer[S] && Bolger[S]) Valgt = S;
	}
	return Valgt;
}

void ULyd::Legg(int32 Stemme, TArray<int16> Prover, float Styrke)
{
	if (Prover.IsEmpty()) return;
	const float Ganger = FMath::Min(Styrke, 1.5f) * Volum;
	for (int16& P : Prover) P = static_cast<int16>(FMath::Clamp(P * Ganger, -32767.0f, 32767.0f));
	if (!Stemmer[Stemme]->IsPlaying()) Stemmer[Stemme]->Play();
	Bolger[Stemme]->QueueAudio(reinterpret_cast<const uint8*>(Prover.GetData()), Prover.Num() * static_cast<int32>(sizeof(int16)));
	Ledig[Stemme] = FPlatformTime::Seconds() + static_cast<double>(Prover.Num()) / klang::TAKT + 0.05;
}
