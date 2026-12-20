#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LivreurTypes.h"
#include "LivreurAudio.generated.h"

class UAudioComponent;
class USoundWaveProcedural;

/**
 * Sons et musiques du jeu, entièrement synthétisés par code (aucun fichier audio) :
 * les échantillons PCM sont calculés une fois puis joués via USoundWaveProcedural.
 */
namespace LivreurAudio
{
	constexpr int32 SampleRate = 22050;

	/** Joue un effet chez ce joueur uniquement (3D à Location, ou 2D). */
	void Play(const UObject* WorldContext, ELivreurSound Sound, const FVector& Location, bool b2D = false, float Volume = 1.f, float Pitch = 1.f);

	/** Serveur : joue l'effet chez tous les joueurs (multicast). Ailleurs : joue localement. */
	void PlayAll(const UObject* WorldContext, ELivreurSound Sound, const FVector& Location, bool b2D = false);

	/** Son d'interface (clic des menus). */
	void PlayUI(ELivreurSound Sound);

	/** 0 : musique de la partie, 1 : musique du menu. Boucle sans coupure. */
	const TArray<int16>& GetMusic(int32 Track);
	/** Ronronnement du moteur du camion (1 seconde, bouclable). */
	const TArray<int16>& GetEngineLoop();

	void SetVolumes(float Music, float Sfx);
	float GetMusicVolume();
	float GetSfxVolume();
}

/**
 * Joue un tampon PCM en boucle (musique, moteur) en alimentant un USoundWaveProcedural au fil de l'eau.
 */
UCLASS()
class LIVREURMONTEUR_API ULivreurLoopSound : public UActorComponent
{
	GENERATED_BODY()

public:
	ULivreurLoopSound();

	/** bMusic : volume réglé par le curseur Musique (sinon Effets). b2D : son non spatialisé. */
	void Start(const TArray<int16>* InBuffer, bool bInMusic, bool b2D, float InVolume);
	void Stop();
	void SetVolume(float InVolume) { BaseVolume = InVolume; }
	void SetPitch(float InPitch);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	void Feed();

	UPROPERTY(Transient) TObjectPtr<UAudioComponent> Audio;
	UPROPERTY(Transient) TObjectPtr<USoundWaveProcedural> Wave;

	const TArray<int16>* Buffer = nullptr;
	int32 ReadPos = 0;
	bool bMusic = false;
	float BaseVolume = 1.f;
	float AppliedVolume = -1.f;
};
