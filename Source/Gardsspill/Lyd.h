#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include <vector>

#include "Lyd.generated.h"

class UAudioComponent;
class USoundWaveProcedural;
namespace gard { class Bygd; struct Folk; namespace herjing { struct Slag; } }

/** Samme rekkefølge som klang::Effekt i Kjerne/Klang.h, som forklarer lydene. */
enum class ELyd : uint8
{
	Klikk, Loft, Slipp, Kort, Feil,
	Hogg, Hakke, Hamre, Plask, Grav,
	Knak, Trefall, Plukk, Spis, Fottrinn,
	Maal, Ferdig, NyDag, Kveld, Velkommen,
	Kurv, Planting, Gruvehakke, Ambolt, Blasebelg, Smidd, Brakk,
	Horn, Klinge, Stoet, Ramme, Gjennom, Falt, Trygt,
	Tent, Boette, Raser, Farvel, Sorgklokke, Ulvehyl, Knurr, Klynk, Varsko,
	Torden, Lynnedslag,
	Hone, Hane, Sau, Lam, Geit, Ku, Hest, Hov, Hund, Katt, Rotte, Gaas, Orn, Bjorn, And, Frosk, Kvitter, Vinger, Rev,
	Snork, Gjesp, Skje, Vask, Doer, Vinsj, Uhell, Venner, Uvenner,
	Klokker, Jubel, Frieri, Spedbarn, Handel, Vogn, Reisende,
	TegnFugl, TegnDrom, TegnIld, Tolket,
	Allianse, Brutt, Sendebud, PortOpp, PortIgjen, Murbrudd, Morter, Frisk,
	Skaal, Krus, Benk, SkrittStein, SkrittPlanke, Brostein,
	Gnag, Hjelpere,
	Avmarsj,
	Skvulp, Baatklokke, Fortoyd, Seil, Avslag, Stillehjem,
	Leder, Styreform, Stemt, Protest, Oppror,
	Krigstale, Fjernkamp,
	Antall
};

/** Samme rekkefølge som klang::Hverdag::Gjor. */
enum class EHverdag : uint8 { Spiser, Vasker, Do, Bronn };

/** Hva folk går på. Samme rekkefølge som klang::Lytter::Underlag. */
enum class EUnderlag : uint8 { Mark, Stein, Planke };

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
	/** Et angrep på kartet: alarm, slag, brann og egen musikk. Kalles hvert bilde slaget varer, rett før Folg. Hjorne er ruten på kartet der utsnittet til slaget begynner. bUte: våre angriper en annen by, og det høres bare der. */
	void Angrep(const gard::herjing::Slag& Slaget, FIntPoint Hjorne, FVector2D Kamera, float Dt, bool bUte = false);
	/** Glemmer bygda som var: fest, sorg, vær, dyr og alt som ventet på å høres. Kalles når skjermen gjøres klar for en annen bygd. Styrken og Forhold blir stående. */
	void Nullstill();
	/** Forsidens musikk, med litt skog bak. Kalles hvert bilde i stedet for Folg. */
	void Forside();
	/** Begravelse: klokken slår, og bygda får en stille melodi en stund. Kalles én gang. */
	void Sorg(float Sekunder = 48.0f);
	/** Bryllup eller fest: folk jubler, og bygda danser til fela en stund. Med klokker når noen gifter seg. Kalles én gang. */
	void Fest(bool bBryllup, float Sekunder = 90.0f);
	/** Hvor nær kameraet er en annen by, fra 0 til 1. Gir et sorl av folk. Holder seg til det settes på nytt. */
	void Folkeliv(float Naer) { Byliv = Naer; }
	/** Hvor mye det brenner i et lager nær kameraet, fra 0 til 1. */
	void Brann(float Naer) { Lagerild = Naer; }
	/** Været, fra 0 til 1. Holder seg til det settes på nytt. Snø har ingen lyd, så da er Regn 0. Torden spilles for seg, når lynet vises. */
	void Vaer(float NyttRegn, float NyStorm) { Regn = NyttRegn; Storm = NyStorm; }
	/** Ett dyr som er der nå. Kalles hvert bilde for hvert dyr, før Folg, som bestemmer når det sier noe. Sted er i ruter. bUro: redd, sulten eller varsler. */
	void Dyr(int32 Id, ELyd Lyd, FVector2D Sted, bool bUro = false);
	/** Én som dekker et behov et bestemt sted akkurat nå. Kalles hvert bilde så lenge det varer, før Folg. Sted er i ruter. Søvn og vanlig spising høres uten kall. */
	void Hverdag(int32 Id, EHverdag Gjor, FVector2D Sted);
	/** En kro på kartet. Kalles hvert bilde for hver kro nær kameraet, også når den er tom, før Folg. Gjester er de som sitter der nå, og Sted er midten, i ruter. Krus, skål, benker og peis kommer av seg selv. */
	void Kro(int32 Id, int32 Gjester, FVector2D Sted);
	/** Et kort ja eller nei fra den som får en ordre, med sin egen stemme. */
	void Svar(const gard::Folk& Hvem, bool bJa);
	/** Hva to id-er er for hverandre, fra -1 (uvenner) til 1 (nære venner). Gir tonen når de prater. Settes én gang. */
	TFunction<float(int32, int32)> Forhold;
	/** Hva som ligger på en rute: steinvei, planker på ei bru, eller vanlig mark. Gir lyden av skrittene. Settes én gang. */
	TFunction<EUnderlag(int32, int32)> Underlag;
	bool bSnakk = false; // stemmene er slått av til Mathias har valgt nye: verken prat, svar på ordre eller tonen fra Forhold høres, uansett styrken i menyen
	bool bStille = false;
	float Volum = 1.0f; // hovedstyrken fra menyen, 0 til 1. Gjelder både lydene og bakgrunnen
	/** Styrken til hver del, 0 til 1, og ganges med hovedstyrken. En del som er av, husker styrken sin. */
	struct FDel { float Volum = 1.0f; bool bAv = false; float Styrke() const { return bAv ? 0.0f : Volum; } };
	FDel Musikk, Tale, Effekter; // Effekter er naturen og alle de korte lydene

private:
	void Fyll();
	bool Si(const std::vector<float>& Replikk, float Styrke); // false når ingen stemme er ledig
	void Legg(int32 Stemme, TArray<int16> Prover, float Styrke);
	// Faste stemmer som går hele tiden og får lydene lagt i kø
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Stemmer;
	UPROPERTY() TArray<TObjectPtr<USoundWaveProcedural>> Bolger;
	UPROPERTY() TObjectPtr<UAudioComponent> Bakgrunnstemme;
	UPROPERTY() TObjectPtr<USoundWaveProcedural> Bakgrunnbolge;
	TSharedPtr<FLydbilde> Bakgrunn;
	float Regn = 0.0f, Storm = 0.0f, Sorgtid = 0.0f, Festtid = 0.0f, Byliv = 0.0f, Lagerild = 0.0f; bool bSlag = false; // bSlag: Angrep er kalt siden forrige Folg
	TArray<TArray<TArray<int16>>> Ferdige; // utgavene av hver lyd
};
