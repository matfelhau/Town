#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "Lyd.generated.h"

class UAudioComponent;
class USoundWaveProcedural;
namespace gard { class Bygd; namespace herjing { struct Slag; } }

/** Samme rekkefølge som klang::Effekt i Kjerne/Klang.h, som forklarer lydene. */
enum class ELyd : uint8
{
	Klikk, Loft, Slipp, Kort, Feil,
	Hogg, Hakke, Hamre, Plask, Grav,
	Knak, Trefall, Plukk, Spis, Fottrinn,
	Maal, Ferdig, NyDag, Kveld, Velkommen,
	Kurv, Planting, Gruvehakke, Ambolt, Blasebelg,
	Horn, Klinge, Stoet, Ramme, Gjennom, Falt, Trygt,
	Tent, Boette, Raser, Farvel, Sorgklokke, Ulvehyl,
	Torden, Lynnedslag,
	Hone, Hane, Sau, Lam, Geit, Ku, Hest, Hov, Hund, Katt, Rotte, Gaas, Orn, Bjorn,
	Antall
};

struct FLydbilde;

/** Spiller lydene, naturen og musikken fra Kjerne/Klang. Alt regnes ut her, uten lydfiler. */
UCLASS()
class ULyd : public UActorComponent
{
	GENERATED_BODY()

public:
	void Start();
	void Spill(ELyd Lyd, float Styrke = 1.0f);
	/** Alt som følger bygda av seg selv: natur, døgn, musikk, fottrinn, spising, stemmer og trær som faller. Kalles hvert bilde. Kamera er i ruter, og Tid er klokka som også styrer munnen til dem som prater. */
	void Folg(const gard::Bygd& Bygd, FVector2D Kamera, float Dt, int32 Fart, bool bMeny, double Tid);
	/** Et angrep på kartet: alarm, slag, brann og egen musikk. Kalles hvert bilde slaget varer, rett før Folg. Hjorne er ruten på kartet der utsnittet til slaget begynner. */
	void Angrep(const gard::herjing::Slag& Slaget, FIntPoint Hjorne, FVector2D Kamera, float Dt);
	/** Forsidens musikk, med litt skog bak. Kalles hvert bilde i stedet for Folg. */
	void Forside();
	/** Begravelse: klokken slår, og bygda får en stille melodi en stund. Kalles én gang. */
	void Sorg(float Sekunder = 48.0f);
	/** Været, fra 0 til 1. Holder seg til det settes på nytt. Snø har ingen lyd, så da er Regn 0. Torden spilles for seg, når lynet vises. */
	void Vaer(float NyttRegn, float NyStorm) { Regn = NyttRegn; Storm = NyStorm; }
	/** Ett dyr som er der nå. Kalles hvert bilde for hvert dyr, før Folg, som bestemmer når det sier noe. Sted er i ruter. bUro: redd, sulten eller varsler. */
	void Dyr(int32 Id, ELyd Lyd, FVector2D Sted, bool bUro = false);
	bool bStille = false;
	float Volum = 1.0f; // hovedstyrken fra menyen, 0 til 1. Gjelder både lydene og bakgrunnen

private:
	void Fyll();
	int32 LedigStemme(int32 Antall, int32& Opptatt) const; // blant de første, eller INDEX_NONE
	void Legg(int32 Stemme, TArray<int16> Prover, float Styrke);
	// Faste stemmer som går hele tiden og får lydene lagt i kø
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Stemmer;
	UPROPERTY() TArray<TObjectPtr<USoundWaveProcedural>> Bolger;
	UPROPERTY() TObjectPtr<UAudioComponent> Bakgrunnstemme;
	UPROPERTY() TObjectPtr<USoundWaveProcedural> Bakgrunnbolge;
	TSharedPtr<FLydbilde> Bakgrunn;
	float Regn = 0.0f, Storm = 0.0f, Sorgtid = 0.0f; bool bSlag = false; // bSlag: Angrep er kalt siden forrige Folg
	TArray<double> Ledig; // når hver stemme er ferdig
	TArray<TArray<TArray<int16>>> Ferdige; // utgavene av hver lyd
	TArray<double> SistSpilt;
	TArray<int32> Sistutgave;
};
