#include "Lyd.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
constexpr int32 Takt = 22050, AntallStemmer = 12, Smaastemmer = 6; // de siste stemmene er bare for viktige lyder
constexpr int32 Plukktrinnene = 10;
constexpr double Plukkpause = 0.9; // sekunder uten plukk før tonen begynner nederst igjen

enum class EForm : uint8 { Firkant, Trekant, Stoy };

struct FTone
{
	EForm Form;
	float Start, Lengde; // sekunder
	float Fra, Til; // Hz. For støy: hvor ofte støyen skifter
	float Styrke;
	float Bredde = 0.5f; // firkantens puls
};

TArray<FTone> Toner(ELyd Lyd)
{
	constexpr EForm F = EForm::Firkant, T = EForm::Trekant, S = EForm::Stoy;
	switch (Lyd)
	{
	case ELyd::Klikk: return {{F, 0, 0.03f, 880, 660, 0.25f, 0.25f}};
	case ELyd::Loft: return {{T, 0, 0.07f, 330, 494, 0.28f}};
	case ELyd::Slipp: return {{T, 0, 0.09f, 247, 131, 0.38f}, {S, 0, 0.02f, 2500, 1200, 0.07f}};
	case ELyd::Kort: return {{S, 0, 0.05f, 9000, 4000, 0.22f}, {T, 0.01f, 0.12f, 260, 110, 0.6f}, {F, 0.07f, 0.09f, 392, 587, 0.14f, 0.125f}};
	case ELyd::Feil: return {{F, 0, 0.08f, 165, 165, 0.25f}, {F, 0.10f, 0.12f, 123, 117, 0.27f}};
	case ELyd::Ildkule: return {{S, 0, 0.09f, 5200, 1400, 0.10f}, {T, 0, 0.07f, 520, 210, 0.15f}};
	case ELyd::Bolge: return {{S, 0, 0.26f, 1100, 3600, 0.09f}, {T, 0, 0.20f, 170, 310, 0.16f}};
	case ELyd::Stein: return {{T, 0, 0.08f, 150, 62, 0.34f}, {S, 0, 0.03f, 1500, 700, 0.12f}};
	case ELyd::Lyn: return {{S, 0, 0.07f, 11000, 2600, 0.13f}, {F, 0, 0.05f, 1500, 240, 0.08f, 0.125f}};
	case ELyd::Splint: return {{F, 0, 0.035f, 1500, 2300, 0.06f, 0.125f}};
	case ELyd::Eksplosjon: return {{S, 0, 0.17f, 2600, 350, 0.17f}, {T, 0, 0.13f, 125, 48, 0.32f}};
	case ELyd::Treff: return {{S, 0, 0.03f, 5000, 1800, 0.07f}, {T, 0, 0.03f, 230, 130, 0.10f}};
	case ELyd::Dod: return {{S, 0, 0.07f, 7500, 2200, 0.09f}, {F, 0, 0.06f, 340, 120, 0.07f, 0.25f}};
	case ELyd::HeltTruffet: return {{F, 0, 0.10f, 220, 110, 0.26f}, {S, 0, 0.09f, 2600, 700, 0.24f}, {T, 0, 0.16f, 110, 55, 0.5f}};
	case ELyd::Liv: return {{T, 0, 0.09f, 392, 440, 0.32f}, {T, 0.08f, 0.09f, 523, 587, 0.32f}, {T, 0.16f, 0.18f, 659, 698, 0.32f}};
	case ELyd::Pakke: return {{S, 0, 0.16f, 3000, 10000, 0.22f}, {F, 0.14f, 0.08f, 587, 587, 0.2f, 0.25f}, {F, 0.21f, 0.08f, 740, 740, 0.2f, 0.25f}, {F, 0.28f, 0.22f, 1175, 1175, 0.22f, 0.25f}};
	case ELyd::Utvikling: return {{F, 0, 0.42f, 147, 880, 0.15f, 0.25f}, {S, 0, 0.42f, 1200, 9000, 0.09f}, {F, 0.42f, 0.09f, 587, 587, 0.2f, 0.25f}, {F, 0.50f, 0.09f, 880, 880, 0.2f, 0.25f}, {F, 0.58f, 0.40f, 1175, 1175, 0.22f, 0.25f}, {T, 0.42f, 0.56f, 147, 147, 0.42f}};
	case ELyd::Samspill: return {{T, 0, 0.26f, 440, 440, 0.26f}, {T, 0.07f, 0.26f, 659, 659, 0.26f}, {F, 0.14f, 0.30f, 988, 988, 0.13f, 0.125f}, {S, 0.12f, 0.10f, 9000, 12000, 0.05f}};
	case ELyd::NyttKort: return {{F, 0, 0.06f, 784, 784, 0.15f, 0.125f}, {F, 0.06f, 0.06f, 988, 988, 0.15f, 0.125f}, {F, 0.12f, 0.22f, 1319, 1319, 0.16f, 0.125f}};
	case ELyd::Visket: return {{S, 0, 0.11f, 1900, 3600, 0.22f}, {S, 0.12f, 0.11f, 3400, 1700, 0.22f}, {S, 0.24f, 0.13f, 1900, 3400, 0.2f}, {T, 0.10f, 0.36f, 370, 92, 0.3f}};
	case ELyd::Boss: return {{F, 0, 0.30f, 98, 92, 0.32f}, {F, 0.32f, 0.30f, 92, 87, 0.32f}, {F, 0.64f, 0.55f, 73, 62, 0.36f}, {T, 0, 1.15f, 49, 41, 0.5f}, {S, 0.64f, 0.35f, 900, 300, 0.2f}};
	case ELyd::BossDod: return {{S, 0, 0.55f, 4200, 250, 0.3f}, {T, 0, 0.55f, 165, 37, 0.6f}, {F, 0.10f, 0.35f, 440, 55, 0.16f}, {F, 0.50f, 0.12f, 440, 440, 0.18f, 0.25f}, {F, 0.62f, 0.34f, 659, 659, 0.2f, 0.25f}};
	case ELyd::Soloppgang: return {{T, 0, 1.0f, 147, 147, 0.34f}, {T, 1.0f, 1.8f, 196, 196, 0.34f}, {F, 0, 0.22f, 294, 294, 0.13f, 0.25f}, {F, 0.25f, 0.22f, 440, 440, 0.13f, 0.25f}, {F, 0.50f, 0.22f, 587, 587, 0.14f, 0.25f}, {F, 0.75f, 0.24f, 740, 740, 0.14f, 0.25f},
		{F, 1.0f, 0.45f, 988, 988, 0.16f, 0.25f}, {F, 1.5f, 1.3f, 1175, 1175, 0.16f, 0.25f}, {T, 1.5f, 1.3f, 587, 587, 0.18f}};
	case ELyd::Tapt: return {{F, 0, 0.22f, 330, 330, 0.24f}, {F, 0.24f, 0.22f, 294, 294, 0.24f}, {F, 0.48f, 0.22f, 247, 247, 0.24f}, {F, 0.72f, 0.75f, 196, 110, 0.28f}, {T, 0.72f, 0.75f, 98, 55, 0.5f}};
	default: return {};
	}
}

TArray<FTone> Plukktone(int32 Trinn)
{
	// Femtoneskalaen fra d, så alle trinn passer sammen og til musikken
	constexpr int32 Skala[5] = {0, 3, 5, 7, 10};
	const float Hz = 587.33f * FMath::Pow(2.0f, (Skala[Trinn % 5] + 12 * (Trinn / 5)) / 12.0f);
	return {{EForm::Trekant, 0, 0.07f, Hz, Hz * 1.02f, 0.17f}, {EForm::Firkant, 0, 0.03f, Hz * 2, Hz * 2, 0.03f, 0.125f}};
}

/** Sekunder det minst går mellom to like lyder. De som kommer ofte, får god avstand, så de ikke hoper seg opp. 0 for de andre. */
double Avstand(ELyd Lyd)
{
	switch (Lyd)
	{
	case ELyd::Treff: return 0.11;
	case ELyd::Dod: return 0.09;
	case ELyd::Ildkule: return 0.13;
	case ELyd::Bolge: return 0.25;
	case ELyd::Stein: return 0.12;
	case ELyd::Lyn: return 0.12;
	case ELyd::Splint: return 0.10;
	case ELyd::Eksplosjon: return 0.14;
	case ELyd::Plukk: return 0.055;
	default: return 0.0;
	}
}

TArray<int16> LagLyd(const TArray<FTone>& Tonene)
{
	float Slutt = 0;
	for (const FTone& T : Tonene) Slutt = FMath::Max(Slutt, T.Start + T.Lengde);
	TArray<float> Sum;
	Sum.SetNumZeroed(FMath::CeilToInt32(Slutt * Takt));
	for (const FTone& T : Tonene)
	{
		const int32 Forste = FMath::RoundToInt32(T.Start * Takt), Antall = FMath::RoundToInt32(T.Lengde * Takt);
		double Fase = 0;
		uint32 Register = 0x7FFF; // støy fra et skiftregister, som i gamle spillmaskiner
		float Stoy = 1;
		for (int32 N = 0; N < Antall && Forste + N < Sum.Num(); ++N)
		{
			const float Del = static_cast<float>(N) / Antall;
			Fase += FMath::Lerp(T.Fra, T.Til, Del) / Takt;
			if (Fase >= 1.0)
			{
				Fase -= FMath::FloorToDouble(Fase);
				const uint32 Bit = (Register ^ (Register >> 1)) & 1u;
				Register = (Register >> 1) | (Bit << 14);
				Stoy = (Register & 1u) ? 1.0f : -1.0f;
			}
			const float P = static_cast<float>(Fase);
			float Verdi = Stoy;
			if (T.Form == EForm::Firkant) Verdi = P < T.Bredde ? 1.0f : -1.0f;
			else if (T.Form == EForm::Trekant) Verdi = FMath::RoundToFloat((4.0f * FMath::Abs(P - 0.5f) - 1.0f) * 7.5f) / 7.5f;
			// Styrken faller i 16 trinn. Et par millisekunder opp og ned hindrer knepp
			const float Fall = FMath::CeilToFloat((1.0f - Del * Del) * 15.0f) / 15.0f;
			const float Kant = FMath::Min3(1.0f, N / 40.0f, (Antall - 1 - N) / 60.0f);
			Sum[Forste + N] += Verdi * T.Styrke * Fall * Kant;
		}
	}
	TArray<int16> Ut;
	Ut.Reserve(Sum.Num());
	for (const float Verdi : Sum) Ut.Add(static_cast<int16>(FMath::Clamp(Verdi, -1.0f, 1.0f) * 20000.0f));
	return Ut;
}
}

/**
 * Nattens melodi: en spilledåse i d-moll over seksten takter, med ekko. Den regnes ut litt etter litt mens den spilles.
 * Trykket legger på lag: først bare melodi og bass, så brutte akkorder, så en dempet klokketikking, til slutt en dyp puls.
 */
struct FMusikk
{
	static constexpr int32 Takter = 16, Steg = 8; // åttedeler i takten
	static constexpr int32 Steglengde = Takt * 60 / (74 * 2); // 74 slag i minuttet
	static constexpr int32 Ekkolengde = Steglengde * 3; // punktert fjerdedel
	static constexpr int32 MaksToner = 24;

	struct FNote { double Fase = 0, Skritt = 0; float Styrke = 0, Fall = 0, Alder = 0; int32 Klang = 0; };

	FNote Noter[MaksToner];
	TArray<float> Ekko;
	int32 Prove = 0, Stegnr = 0, Ekkoplass = 0;
	float Styrke = 0, Trykk = 0, OnsketStyrke = 0, OnsketTrykk = 0, Mykt = 0;
	uint32 Register = 0x1ACE;
	float Tikk = 0;

	FMusikk() { Ekko.SetNumZeroed(Ekkolengde); }

	void Spill(int32 Midi, float Hvor, float Sekunder, int32 Klang)
	{
		// Den svakeste tonen gir plass
		FNote* Valgt = &Noter[0];
		for (FNote& N : Noter) if (N.Styrke < Valgt->Styrke) Valgt = &N;
		*Valgt = FNote();
		Valgt->Skritt = 440.0 * FMath::Pow(2.0, (Midi - 69) / 12.0) / Takt;
		Valgt->Styrke = Hvor;
		Valgt->Fall = FMath::Exp(-1.0f / (Sekunder * Takt));
		Valgt->Klang = Klang;
	}

	void NyttSteg()
	{
		static constexpr int32 Melodi[Takter][Steg] = {
			{69, 0, 0, 65, 0, 0, 64, 0}, {62, 0, 0, 0, 65, 0, 0, 0}, {72, 0, 0, 69, 0, 0, 67, 0}, {64, 0, 0, 0, 0, 0, 67, 0},
			{70, 0, 0, 69, 0, 0, 67, 0}, {65, 0, 0, 0, 64, 0, 62, 0}, {64, 0, 0, 0, 69, 0, 0, 0}, {61, 0, 0, 0, 0, 0, 0, 0},
			{74, 0, 0, 0, 72, 0, 70, 0}, {69, 0, 0, 0, 0, 0, 72, 0}, {74, 0, 72, 0, 70, 0, 0, 0}, {69, 0, 0, 0, 0, 0, 0, 0},
			{65, 0, 67, 0, 69, 0, 0, 0}, {67, 0, 0, 0, 64, 0, 0, 0}, {65, 0, 64, 0, 62, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0}};
		static constexpr int32 Akkord[Takter][4] = { // grunntonen, og tre toner til de brutte akkordene
			{38, 57, 62, 65}, {34, 58, 62, 65}, {41, 57, 60, 65}, {36, 55, 60, 64}, {43, 58, 62, 67}, {38, 57, 62, 65}, {45, 57, 62, 64}, {45, 57, 61, 64},
			{34, 58, 62, 65}, {41, 57, 60, 65}, {43, 58, 62, 67}, {38, 57, 62, 65}, {34, 58, 62, 65}, {36, 55, 60, 64}, {38, 57, 62, 65}, {33, 57, 61, 64}};
		const int32 Nr = Stegnr / Steg % Takter, S = Stegnr % Steg, Runde = Stegnr / (Steg * Takter);
		if (Melodi[Nr][S]) Spill(Melodi[Nr][S] + 12, 0.17f, 0.9f, 0);
		// Annenhver runde svarer en stemme under melodien
		if (Runde % 2 == 1 && S == 4 && Nr % 2 == 1) Spill(Akkord[Nr][2] + 12, 0.07f, 0.8f, 0);
		if (S == 0 || (S == 4 && Trykk > 0.3f) || (S == 3 && Trykk > 0.75f)) Spill(Akkord[Nr][0], S == 0 ? 0.20f : 0.13f, 0.8f, 1);
		if (Trykk > 0.2f && (Trykk > 0.55f || S % 2 == 0))
		{
			static constexpr int32 Rekke[Steg] = {1, 2, 3, 2, 1, 3, 2, 3};
			Spill(Akkord[Nr][Rekke[S]], 0.035f + 0.05f * Trykk, 0.22f, 2);
		}
		if (Trykk > 0.45f && S % 2 == 0) Tikk = (S % 4 == 0 ? 0.03f : 0.05f) * Trykk;
		if (Trykk > 0.7f && S % 4 == 0) Spill(26, 0.22f * Trykk, 0.12f, 1);
		++Stegnr;
	}

	void Fyll(int16* Ut, int32 Antall)
	{
		for (int32 N = 0; N < Antall; ++N)
		{
			Styrke += (OnsketStyrke - Styrke) * (1.0f / (0.6f * Takt));
			Trykk += (OnsketTrykk - Trykk) * (1.0f / (2.0f * Takt));
			if (Prove == 0) NyttSteg();
			Prove = (Prove + 1) % Steglengde;

			float Sum = 0;
			for (FNote& T : Noter)
			{
				if (T.Styrke < 0.0004f) { T.Styrke = 0; continue; }
				T.Fase += T.Skritt;
				if (T.Fase >= 1.0) T.Fase -= 1.0;
				T.Styrke *= T.Fall;
				T.Alder += 1.0f;
				const float P = static_cast<float>(T.Fase), Inn = FMath::Min(1.0f, T.Alder / 90.0f);
				const float Trekant = 4.0f * FMath::Abs(P - 0.5f) - 1.0f;
				float V = Trekant;
				if (T.Klang == 0) V = 0.75f * FMath::Sin(P * UE_TWO_PI) + 0.25f * FMath::Sin(P * 4.0f * UE_TWO_PI) * FMath::Exp(-T.Alder / 1500.0f); // spilledåse
				else if (T.Klang == 2) V = (P < 0.25f ? 0.75f : -0.25f);
				Sum += V * T.Styrke * Inn;
			}
			if (Tikk > 0.0004f)
			{
				const uint32 Bit = (Register ^ (Register >> 2) ^ (Register >> 3) ^ (Register >> 5)) & 1u;
				Register = (Register >> 1) | (Bit << 15);
				Sum += (Register & 1u ? Tikk : -Tikk);
				Tikk *= 0.994f;
			}
			float& E = Ekko[Ekkoplass];
			const float Vaat = E;
			E = Sum * 0.35f + Vaat * 0.38f;
			Ekkoplass = (Ekkoplass + 1) % Ekkolengde;
			Mykt += (Sum + Vaat - Mykt) * 0.45f; // tar det skarpeste
			Ut[N] = static_cast<int16>(FMath::Clamp(Mykt * Styrke, -1.0f, 1.0f) * 13000.0f);
		}
	}
};

void ULyd::Start()
{
	UWorld* Verden = GetWorld();
	if (!Stemmer.IsEmpty() || !GetOwner() || !Verden || !Verden->GetAudioDeviceRaw()) return; // uten lydkort er alt stille
	for (int32 Nr = 0; Nr < static_cast<int32>(ELyd::Antall); ++Nr) Ferdige.Add(LagLyd(Toner(static_cast<ELyd>(Nr))));
	for (int32 Nr = 0; Nr < Plukktrinnene; ++Nr) Ferdige.Add(LagLyd(Plukktone(Nr)));
	SistSpilt.Init(-10.0, static_cast<int32>(ELyd::Antall));
	Ledig.Init(0.0, AntallStemmer);
	const auto LagStemme = [this](TObjectPtr<UAudioComponent>& Stemme, TObjectPtr<USoundWaveProcedural>& Bolge)
	{
		Bolge = NewObject<USoundWaveProcedural>(this);
		Bolge->SetSampleRate(Takt);
		Bolge->NumChannels = 1;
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
	for (int32 Nr = 0; Nr < AntallStemmer; ++Nr) LagStemme(Stemmer[Nr], Bolger[Nr]);
	LagStemme(Musikkstemme, Musikkbolge);
	Musikken = MakeShared<FMusikk>();
}

void ULyd::Musikk(float Styrke, float Trykk)
{
	if (!Musikken || !Musikkstemme || !Musikkbolge) return;
	FMusikk& M = *Musikken;
	M.OnsketStyrke = bStille ? 0.0f : FMath::Clamp(Styrke, 0.0f, 1.0f);
	M.OnsketTrykk = FMath::Clamp(Trykk, 0.0f, 1.0f);
	if (bStille && M.Styrke > 0.0f)
	{
		Musikkbolge->ResetAudio(); // stille med en gang. Melodien venter der den var
		M.Styrke = 0.0f;
	}
	if (M.OnsketStyrke <= 0.0f && M.Styrke < 0.001f) return;

	if (!Musikkstemme->IsPlaying()) Musikkstemme->Play();
	// Holder et kvart sekund klart, så et tregt bilde ikke gir hull
	constexpr int32 Bit = 1024, Klart = Takt / 4;
	int16 Prover[Bit];
	for (int32 Igjen = Klart - Musikkbolge->GetAvailableAudioByteCount() / static_cast<int32>(sizeof(int16)); Igjen > 0; Igjen -= Bit)
	{
		M.Fyll(Prover, Bit);
		Musikkbolge->QueueAudio(reinterpret_cast<const uint8*>(Prover), sizeof(Prover));
	}
}

void ULyd::Spill(ELyd Lyd, float Styrke)
{
	const int32 Nr = static_cast<int32>(Lyd);
	if (bStille || Stemmer.IsEmpty() || !SistSpilt.IsValidIndex(Nr) || !(Styrke > 0.0f)) return;

	const double Naa = FPlatformTime::Seconds(), Siden = Naa - SistSpilt[Nr], Minst = Avstand(Lyd);
	if (Siden < FMath::Max(Minst, 0.03)) return;
	const bool bOfte = Minst > 0.0;
	int32 Prove = Nr;
	if (Lyd == ELyd::Plukk)
	{
		Plukktrinn = Siden > Plukkpause ? 0 : FMath::Min(Plukktrinn + 1, Plukktrinnene - 1);
		Prove = static_cast<int32>(ELyd::Antall) + Plukktrinn;
	}
	else if (bOfte && Siden < Minst * 3.0) Styrke *= 0.7f; // en jevn strøm dempes

	// Lydene som kommer ofte, får ikke bruke de siste stemmene, og blir svakere jo flere som alt spiller
	const int32 Antall = bOfte ? Smaastemmer : AntallStemmer;
	int32 Valgt = INDEX_NONE, Opptatt = 0;
	for (int32 S = 0; S < Antall; ++S)
	{
		if (Ledig[S] > Naa) ++Opptatt;
		else if (Valgt == INDEX_NONE && Stemmer[S] && Bolger[S]) Valgt = S;
	}
	if (Valgt == INDEX_NONE) return;
	if (bOfte) Styrke *= 1.0f - 0.09f * Opptatt;

	TArray<int16> Prover = Ferdige[Prove];
	if (Prover.IsEmpty()) return;
	const float Volum = FMath::Min(Styrke, 1.5f);
	for (int16& P : Prover) P = static_cast<int16>(FMath::Clamp(P * Volum, -32767.0f, 32767.0f));
	if (!Stemmer[Valgt]->IsPlaying()) Stemmer[Valgt]->Play();
	Bolger[Valgt]->QueueAudio(reinterpret_cast<const uint8*>(Prover.GetData()), Prover.Num() * static_cast<int32>(sizeof(int16)));
	Ledig[Valgt] = Naa + static_cast<double>(Prover.Num()) / Takt + 0.05;
	SistSpilt[Nr] = Naa;
}
