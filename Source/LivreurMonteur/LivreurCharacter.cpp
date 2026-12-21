#include "LivreurCharacter.h"
#include "LivreurAudio.h"
#include "LivreurGameState.h"
#include "LivreurPlayerController.h"
#include "LivreurPlayerState.h"
#include "LivreurInteractable.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "CarryableActor.h"
#include "DeliveryTruck.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

ALivreurCharacter::ALivreurCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(34.f, 92.f);
	BaseEyeHeight = 72.f;
	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = WalkSpeed;
	Move->JumpZVelocity = 430.f;
	Move->AirControl = 0.35f;
	Move->bOrientRotationToMovement = false;
	Move->MaxStepHeight = 50.f;

	// Le corps visible par les autres est rattaché au "Mesh" (vide) pour profiter du lissage réseau.
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -92.f));
	GetMesh()->SetRelativeRotation(FRotator::ZeroRotator);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(8.f, 0.f, 72.f));
	Camera->bUsePawnControlRotation = true;
	Camera->FieldOfView = 95.f;

	HoldPoint = CreateDefaultSubobject<USceneComponent>(TEXT("HoldPoint"));
	HoldPoint->SetupAttachment(GetCapsuleComponent());
	HoldPoint->SetRelativeLocation(FVector(38.f, 0.f, 12.f));

	FPRig = CreateDefaultSubobject<USceneComponent>(TEXT("FPRig"));
	FPRig->SetupAttachment(Camera);

	auto MakeFP = [this](const TCHAR* Name, EShape Shape, const FVector& Loc, const FVector& Size, const FRotator& Rot)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(FPRig);
		LivreurStatics::ConfigureShape(C, Shape, Loc, Size, Rot);
		C->SetOnlyOwnerSee(true);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		return C;
	};
	FPArmR = MakeFP(TEXT("FPArmR"), EShape::Cube, FVector(34.f, 21.f, -26.f), FVector(46.f, 10.f, 10.f), FRotator(10.f, -8.f, 0.f));
	FPArmL = MakeFP(TEXT("FPArmL"), EShape::Cube, FVector(34.f, -21.f, -26.f), FVector(46.f, 10.f, 10.f), FRotator(10.f, 8.f, 0.f));
	FPHandR = MakeFP(TEXT("FPHandR"), EShape::Sphere, FVector(57.f, 18.f, -21.f), FVector(11.f, 11.f, 11.f), FRotator::ZeroRotator);
	FPHandL = MakeFP(TEXT("FPHandL"), EShape::Sphere, FVector(57.f, -18.f, -21.f), FVector(11.f, 11.f, 11.f), FRotator::ZeroRotator);
	FPToolA = MakeFP(TEXT("FPToolA"), EShape::Cube, FVector(64.f, 17.f, -18.f), FVector(14.f, 3.f, 3.f), FRotator::ZeroRotator);
	FPToolB = MakeFP(TEXT("FPToolB"), EShape::Cube, FVector(73.f, 17.f, -17.5f), FVector(5.f, 1.f, 1.5f), FRotator::ZeroRotator);
	FPToolC = MakeFP(TEXT("FPToolC"), EShape::Cube, FVector(60.f, 17.f, -18.f), FVector(4.f, 4.f, 4.f), FRotator::ZeroRotator);
	FPToolD = MakeFP(TEXT("FPToolD"), EShape::Cube, FVector(60.f, 17.f, -18.f), FVector(4.f, 4.f, 4.f), FRotator::ZeroRotator);

	LivreurMannequin::Create(this, GetMesh(), Body, TEXT("Corps"));
	LivreurMannequin::SetOwnerNoSee(Body, true);

	TPTool = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TPTool"));
	TPTool->SetupAttachment(Body.HandR);
	LivreurStatics::ConfigureShape(TPTool, EShape::Cube, FVector(8.f, 0.f, -4.f), FVector(16.f, 3.f, 3.f));
	TPTool->SetOwnerNoSee(true);
	TPTool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TPToolB = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TPToolB"));
	TPToolB->SetupAttachment(Body.HandR);
	LivreurStatics::ConfigureShape(TPToolB, EShape::Cube, FVector(18.f, 0.f, -4.f), FVector(5.f, 2.f, 2.f));
	TPToolB->SetOwnerNoSee(true);
	TPToolB->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	NameTag = CreateDefaultSubobject<UTextRenderComponent>(TEXT("NameTag"));
	NameTag->SetupAttachment(GetMesh());
	NameTag->SetRelativeLocation(FVector(0.f, 0.f, 210.f));
	LivreurStatics::SetupText(NameTag, 16.f, FColor::White);
	NameTag->SetOwnerNoSee(true);
}

void ALivreurCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALivreurCharacter, Carried);
	DOREPLIFETIME(ALivreurCharacter, Seat);
	DOREPLIFETIME_CONDITION(ALivreurCharacter, CurrentTool, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(ALivreurCharacter, bSprinting, COND_SkipOwner);
}

void ALivreurCharacter::BeginPlay()
{
	Super::BeginPlay();
	RefreshAppearance();
	UpdateToolMeshes();
}

void ALivreurCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority())
	{
		if (Seat.Truck)
		{
			Server_LeaveTruck();
		}
		if (Carried)
		{
			Server_DropCarried();
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ALivreurCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	RefreshAppearance();
}

void ALivreurCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	RefreshAppearance();
}

void ALivreurCharacter::RefreshAppearance()
{
	const ALivreurPlayerState* PS = GetPlayerState<ALivreurPlayerState>();
	if (!PS)
	{
		return;
	}
	const FLivreurAppearance& A = PS->GetAppearance();
	LivreurMannequin::Apply(Body, A);
	LivreurStatics::SetColor(FPArmL, A.ShirtColor);
	LivreurStatics::SetColor(FPArmR, A.ShirtColor);
	LivreurStatics::SetColor(FPHandL, A.SkinColor);
	LivreurStatics::SetColor(FPHandR, A.SkinColor);
	LivreurStatics::SetText3D(NameTag, A.Name);
}

FString ALivreurCharacter::GetDisplayName() const
{
	const ALivreurPlayerState* PS = GetPlayerState<ALivreurPlayerState>();
	return PS ? PS->GetAppearance().Name : FString(TEXT("Livreur"));
}

bool ALivreurCharacter::IsDriving() const
{
	return Seat.Truck != nullptr && Seat.Seat == 0;
}

// ---------------------------------------------------------------------------
// Tick
// ---------------------------------------------------------------------------

void ALivreurCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Vitesse : sprint et poids de l'objet porté (calcul identique sur client et serveur)
	float Speed = bSprinting ? SprintSpeed : WalkSpeed;
	if (Carried)
	{
		const float Factor = Carried->GetSpeedFactor();
		Speed = (Factor < 0.9f ? WalkSpeed : Speed) * Factor;
	}
	GetCharacterMovement()->MaxWalkSpeed = Speed;

	// Animation procédurale du corps
	const float Vel = GetVelocity().Size2D();
	WalkPhase += DeltaSeconds * Vel / 28.f;
	LivreurMannequin::Animate(Body, WalkPhase, FMath::Clamp(Vel / 420.f, 0.f, 1.f), Carried != nullptr, Seat.Truck != nullptr);

	// Les outils changent de forme quand l'équipe les améliore (palier répliqué par le GameState)
	if (const ALivreurGameState* ToolGS = GetWorld()->GetGameState<ALivreurGameState>())
	{
		if (ToolGS->GetUpgrade(EUpgradeKind::Outils) != AppliedToolTier)
		{
			UpdateToolMeshes();
		}
	}

	if (IsLocallyControlled())
	{
		UpdateFocus();
		UpdateUseHold(DeltaSeconds);
		UpdateMiniGame(DeltaSeconds);
		UpdateFirstPersonVisuals(DeltaSeconds);
	}
	else if (APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		// L'étiquette du nom se tourne vers la caméra locale
		FVector Dir = Cam->GetCameraLocation() - NameTag->GetComponentLocation();
		Dir.Z = 0.f;
		if (!Dir.IsNearlyZero())
		{
			NameTag->SetWorldRotation(Dir.Rotation());
		}
	}
}

void ALivreurCharacter::UpdateFocus()
{
	InteractPrompt = FText::GetEmpty();
	UsePrompt = FText::GetEmpty();
	InfoPrompt = FText::GetEmpty();
	FocusActor.Reset();
	FocusComp.Reset();

	if (Seat.Truck)
	{
		InteractPrompt = FText::FromString(IsDriving()
			? TEXT("E : Descendre du camion    Z/S : avancer/reculer    Q/D : tourner    Espace : frein à main")
			: TEXT("E : Descendre du camion"));
		return;
	}

	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}

	const FVector Start = Camera->GetComponentLocation();
	const FVector End = Start + PC->GetControlRotation().Vector() * InteractRange;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LivreurInteract), false, this);
	if (Carried)
	{
		Params.AddIgnoredActor(Carried);
	}
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		AActor* HitActor = Hit.GetActor();
		if (HitActor && HitActor->Implements<ULivreurInteractable>())
		{
			FocusActor = HitActor;
			FocusComp = Hit.GetComponent();
		}
	}

	if (ILivreurInteractable* I = Cast<ILivreurInteractable>(FocusActor.Get()))
	{
		InteractPrompt = I->GetInteractText(this, FocusComp.Get());
		InfoPrompt = I->GetInfoText(this, FocusComp.Get());
		FText UseText;
		float Duration = 0.f;
		if (!Carried && I->GetUseInfo(this, CurrentTool, UseText, Duration) && Duration > 0.f)
		{
			UsePrompt = FText::FromString(FString::Printf(I->UsesMiniGame() ? TEXT("Clic gauche [%s] : %s") : TEXT("Clic gauche (maintenir) [%s] : %s"),
				*LivreurData::GetToolName(CurrentTool), *UseText.ToString()));
		}
	}

	if (Carried && InteractPrompt.IsEmpty())
	{
		InteractPrompt = FText::FromString(FString::Printf(TEXT("E : Poser %s    R : Pivoter"), *Carried->GetItemName()));
	}
}

void ALivreurCharacter::UpdateUseHold(float DeltaSeconds)
{
	if (!bUseHeld)
	{
		UseElapsed = 0.f;
		UseTarget.Reset();
		return;
	}
	AActor* Target = FocusActor.Get();
	ILivreurInteractable* I = Cast<ILivreurInteractable>(Target);
	FText Text;
	float Duration = 0.f;
	if (!Target || !I || Carried || Seat.Truck || !I->GetUseInfo(this, CurrentTool, Text, Duration) || Duration <= 0.f)
	{
		UseElapsed = 0.f;
		UseTarget.Reset();
		return;
	}
	if (UseTarget.Get() != Target)
	{
		UseTarget = Target;
		UseElapsed = 0.f;
		ToolSoundTimer = 0.f;
	}
	UseDuration = Duration * GetToolTimeFactor();
	UseElapsed += DeltaSeconds;

	// Bruit de l'outil pendant l'action (entendu par le joueur local)
	ToolSoundTimer -= DeltaSeconds;
	if (UseElapsed > 0.f && ToolSoundTimer <= 0.f)
	{
		ELivreurSound Sound = ELivreurSound::Hands;
		float Period = 0.35f;
		switch (CurrentTool)
		{
		case ELivreurTool::Cutter:    Sound = ELivreurSound::Cutter; Period = 0.45f; break;
		case ELivreurTool::Tournevis: Sound = ELivreurSound::Screw; Period = 0.5f; break;
		case ELivreurTool::CleAllen:  Sound = ELivreurSound::Allen; Period = 0.5f; break;
		case ELivreurTool::Marteau:   Sound = ELivreurSound::Hammer; Period = 0.45f; break;
		default: break;
		}
		ToolSoundTimer = Period;
		LivreurAudio::Play(this, Sound, Target->GetActorLocation(), false, 0.7f, FMath::FRandRange(0.95f, 1.05f));
	}
	if (I->UsesMiniGame())
	{
		// Le montage passe par un mini-jeu, pas par la jauge de maintien.
		UseElapsed = 0.f;
		return;
	}
	if (UseElapsed >= UseDuration)
	{
		ServerUse(Target, CurrentTool);
		// Petite pause pour laisser le serveur répondre avant d'enchaîner l'étape suivante.
		UseElapsed = -0.35f;
	}
}

float ALivreurCharacter::GetToolTimeFactor() const
{
	const ALivreurGameState* GS = GetWorld() ? GetWorld()->GetGameState<ALivreurGameState>() : nullptr;
	return GS ? LivreurProgress::ToolTimeFactor(GS->GetUpgrade(EUpgradeKind::Outils)) : 1.f;
}

float ALivreurCharacter::GetHoldProgress() const
{
	if (!bUseHeld || !UseTarget.IsValid() || UseDuration <= 0.f)
	{
		return 0.f;
	}
	return FMath::Clamp(UseElapsed / UseDuration, 0.f, 1.f);
}

void ALivreurCharacter::UpdateFirstPersonVisuals(float DeltaSeconds)
{
	const bool bCarry = Carried != nullptr;
	const bool bSeated = Seat.Truck != nullptr;
	const bool bWorking = (bUseHeld && UseTarget.IsValid() && UseElapsed > 0.f) || IsInMiniGame();
	ToolAnimTime += DeltaSeconds * (bWorking ? 14.f : 2.f);

	FVector RigOffset = FVector::ZeroVector;
	FRotator RigRot = FRotator::ZeroRotator;
	if (bWorking)
	{
		RigOffset = FVector(FMath::Sin(ToolAnimTime) * 3.f, 0.f, FMath::Abs(FMath::Sin(ToolAnimTime)) * 2.f);
		RigRot = FRotator(FMath::Sin(ToolAnimTime) * 6.f, 0.f, CurrentTool == ELivreurTool::Tournevis ? FMath::Sin(ToolAnimTime) * 25.f : 0.f);
	}
	else if (!bSeated)
	{
		const float Bob = GetVelocity().Size2D() / SprintSpeed;
		RigOffset = FVector(0.f, FMath::Sin(WalkPhase) * 1.2f * Bob, FMath::Sin(WalkPhase * 2.f) * 1.0f * Bob);
	}
	FPRig->SetRelativeLocationAndRotation(RigOffset, RigRot);

	// Bras écartés vers l'avant quand on porte quelque chose
	if (bCarry)
	{
		FPArmR->SetRelativeLocationAndRotation(FVector(40.f, 30.f, -14.f), FRotator(0.f, -12.f, 0.f));
		FPArmL->SetRelativeLocationAndRotation(FVector(40.f, -30.f, -14.f), FRotator(0.f, 12.f, 0.f));
		FPHandR->SetRelativeLocation(FVector(63.f, 26.f, -14.f));
		FPHandL->SetRelativeLocation(FVector(63.f, -26.f, -14.f));
	}
	else
	{
		FPArmR->SetRelativeLocationAndRotation(FVector(34.f, 21.f, -26.f), FRotator(10.f, -8.f, 0.f));
		FPArmL->SetRelativeLocationAndRotation(FVector(34.f, -21.f, -26.f), FRotator(10.f, 8.f, 0.f));
		FPHandR->SetRelativeLocation(FVector(57.f, 18.f, -21.f));
		FPHandL->SetRelativeLocation(FVector(57.f, -18.f, -21.f));
	}
	const bool bShowTool = !bCarry && !bSeated && CurrentTool != ELivreurTool::Mains;
	FPToolA->SetVisibility(bShowTool && (FPToolMask & 0x1));
	FPToolB->SetVisibility(bShowTool && (FPToolMask & 0x2));
	FPToolC->SetVisibility(bShowTool && (FPToolMask & 0x4));
	FPToolD->SetVisibility(bShowTool && (FPToolMask & 0x8));
}

void ALivreurCharacter::UpdateToolMeshes()
{
	using namespace LivreurStatics;
	const ALivreurGameState* GS = GetWorld() ? GetWorld()->GetGameState<ALivreurGameState>() : nullptr;
	const int32 Tier = GS ? FMath::Clamp(GS->GetUpgrade(EUpgradeKind::Outils), 0, 3) : 0;
	AppliedToolTier = GS ? GS->GetUpgrade(EUpgradeKind::Outils) : -1;

	const FLinearColor Yellow = LivreurData::SRGB(250, 200, 20);
	const FLinearColor Grey = LivreurData::SRGB(160, 160, 166);
	const FLinearColor DarkGrey = LivreurData::SRGB(50, 50, 55);
	const FLinearColor Black = LivreurData::SRGB(25, 25, 28);
	const FLinearColor Red = LivreurData::SRGB(210, 30, 30);
	const FLinearColor Orange = LivreurData::SRGB(240, 120, 20);
	const FLinearColor Chrome = LivreurData::SRGB(205, 210, 222);
	const FLinearColor Carbon = LivreurData::SRGB(32, 34, 42);
	const FLinearColor Gold = LivreurData::SRGB(235, 185, 40);
	const FLinearColor Glow = LivreurData::SRGB(60, 235, 255);
	const FLinearColor Wood = LivreurData::SRGB(150, 100, 60);

	UStaticMeshComponent* FP[4] = { FPToolA, FPToolB, FPToolC, FPToolD };
	FPToolMask = 0;
	auto Part = [&](int32 Index, EShape Shape, const FVector& Loc, const FVector& Size, const FLinearColor& Color, const FRotator& Rot = FRotator::ZeroRotator)
	{
		ConfigureShape(FP[Index], Shape, Loc, Size, Rot);
		SetColor(FP[Index], Color);
		FPToolMask = (uint8)(FPToolMask | (1 << Index));
	};
	// Vue à la 3e personne : forme principale + accent
	auto Third = [&](EShape Shape, const FVector& Loc, const FVector& Size, const FLinearColor& Color, EShape ShapeB, const FVector& LocB, const FVector& SizeB, const FLinearColor& ColorB)
	{
		ConfigureShape(TPTool, Shape, Loc, Size);
		SetColor(TPTool, Color);
		ConfigureShape(TPToolB, ShapeB, LocB, SizeB);
		SetColor(TPToolB, ColorB);
	};
	const FRotator AlongX(90.f, 0.f, 0.f);  // cylindre couché dans l'axe de visée
	const FRotator Tilt(-20.f, 0.f, 0.f);   // manche de marteau

	switch (CurrentTool)
	{
	case ELivreurTool::Cutter:
		if (Tier == 0)
		{
			Part(0, EShape::Cube, FVector(64.f, 17.f, -18.f), FVector(14.f, 3.f, 3.f), Yellow);
			Part(1, EShape::Cube, FVector(73.f, 17.f, -17.5f), FVector(5.f, 0.6f, 1.6f), Grey);
		}
		else if (Tier == 1)
		{
			// Cutter ergonomique : poignée caoutchouc, lame plus longue
			Part(0, EShape::Cube, FVector(64.f, 17.f, -18.f), FVector(14.f, 3.4f, 3.4f), Orange);
			Part(1, EShape::Cube, FVector(75.f, 17.f, -17.5f), FVector(7.f, 0.6f, 1.8f), Grey);
			Part(2, EShape::Cube, FVector(59.f, 17.f, -18.f), FVector(8.f, 3.8f, 3.8f), Black);
		}
		else if (Tier == 2)
		{
			// Cutter métal à curseur
			Part(0, EShape::Cube, FVector(64.f, 17.f, -18.f), FVector(16.f, 3.2f, 3.6f), Chrome);
			Part(1, EShape::Cube, FVector(76.f, 17.f, -17.4f), FVector(8.f, 0.6f, 2.f), Grey);
			Part(2, EShape::Cube, FVector(59.f, 17.f, -18.4f), FVector(9.f, 3.6f, 3.2f), Black);
			Part(3, EShape::Cube, FVector(66.f, 17.f, -16.f), FVector(3.f, 1.6f, 1.4f), Red);
		}
		else
		{
			// Cutter "laser" : carbone, lame lumineuse, bague dorée
			Part(0, EShape::Cube, FVector(64.f, 17.f, -18.f), FVector(16.f, 3.4f, 3.8f), Carbon);
			Part(1, EShape::Cube, FVector(78.f, 17.f, -17.4f), FVector(10.f, 0.8f, 2.2f), Glow);
			Part(2, EShape::Cube, FVector(72.5f, 17.f, -18.f), FVector(1.5f, 4.f, 4.2f), Gold);
			Part(3, EShape::Cube, FVector(57.f, 17.f, -18.f), FVector(5.f, 3.6f, 3.6f), Gold);
		}
		Third(EShape::Cube, FVector(8.f, 0.f, -4.f), FVector(16.f, 3.f, 3.f), Tier >= 3 ? Carbon : (Tier == 2 ? Chrome : (Tier == 1 ? Orange : Yellow)),
			EShape::Cube, FVector(19.f, 0.f, -4.f), FVector(6.f, 1.f, 2.f), Tier >= 3 ? Glow : Grey);
		break;

	case ELivreurTool::Tournevis:
		if (Tier <= 1)
		{
			Part(0, EShape::Cylindre, FVector(62.f, 17.f, -18.f), FVector(Tier ? 4.f : 3.5f, Tier ? 4.f : 3.5f, 11.f), Red, AlongX);
			Part(1, EShape::Cylindre, FVector(Tier ? 74.f : 73.5f, 17.f, -18.f), FVector(0.9f, 0.9f, Tier ? 14.f : 12.f), Tier ? Chrome : Grey, AlongX);
			if (Tier == 1)
			{
				// Tournevis bi-matière
				Part(2, EShape::Cylindre, FVector(61.f, 17.f, -18.f), FVector(4.4f, 4.4f, 4.f), Black, AlongX);
			}
			Third(EShape::Cylindre, FVector(6.f, 0.f, -4.f), FVector(3.5f, 3.5f, 11.f), Red, EShape::Cylindre, FVector(16.f, 0.f, -4.f), FVector(1.f, 1.f, 10.f), Grey);
			// Les cylindres de la vue 3e personne sont couchés eux aussi
			TPTool->SetRelativeRotation(AlongX);
			TPToolB->SetRelativeRotation(AlongX);
		}
		else
		{
			// Visseuse électrique (palier 2) puis visseuse turbo (palier 3) : forme de pistolet
			const bool bTurbo = Tier >= 3;
			Part(0, EShape::Cube, FVector(64.f, 17.f, -13.f), bTurbo ? FVector(17.f, 4.4f, 5.4f) : FVector(16.f, 4.f, 5.f), bTurbo ? Carbon : Yellow);
			Part(1, EShape::Cylindre, FVector(bTurbo ? 77.f : 75.5f, 17.f, -13.f), FVector(1.1f, 1.1f, bTurbo ? 10.f : 8.f), bTurbo ? Gold : Chrome, AlongX);
			Part(2, EShape::Cube, FVector(60.f, 17.f, -20.f), FVector(4.f, 3.6f, 10.f), bTurbo ? Orange : Black);
			Part(3, EShape::Cube, FVector(59.f, 17.f, -26.f), FVector(7.5f, 5.f, 3.6f), bTurbo ? Glow : Black);
			Third(EShape::Cube, FVector(8.f, 0.f, 3.f), FVector(14.f, 4.f, 5.f), bTurbo ? Carbon : Yellow,
				EShape::Cube, FVector(3.f, 0.f, -3.f), FVector(4.f, 3.6f, 10.f), bTurbo ? Orange : Black);
		}
		break;

	case ELivreurTool::CleAllen:
		if (Tier == 0)
		{
			Part(0, EShape::Cube, FVector(64.f, 17.f, -18.f), FVector(12.f, 1.3f, 1.3f), DarkGrey);
			Part(1, EShape::Cube, FVector(70.f, 17.f, -15.5f), FVector(1.3f, 1.3f, 5.f), DarkGrey);
		}
		else if (Tier == 1)
		{
			// Clé à poignée en T
			Part(0, EShape::Cube, FVector(67.f, 17.f, -18.f), FVector(15.f, 1.3f, 1.3f), Chrome);
			Part(2, EShape::Cube, FVector(59.f, 17.f, -18.f), FVector(3.f, 9.f, 3.f), Red);
		}
		else if (Tier == 2)
		{
			// Jeu de clés pliant
			Part(0, EShape::Cube, FVector(62.f, 17.f, -18.f), FVector(12.f, 3.5f, 3.f), Red);
			Part(1, EShape::Cube, FVector(71.f, 17.f, -17.f), FVector(9.f, 1.2f, 1.2f), DarkGrey, FRotator(0.f, 8.f, 0.f));
			Part(2, EShape::Cube, FVector(70.f, 18.5f, -18.8f), FVector(7.f, 1.2f, 1.2f), DarkGrey, FRotator(0.f, -18.f, 0.f));
			Part(3, EShape::Cylindre, FVector(67.f, 17.f, -18.f), FVector(2.f, 2.f, 4.f), Chrome, FRotator(0.f, 0.f, 90.f));
		}
		else
		{
			// Tournevis hexagonal à cliquet
			Part(0, EShape::Cylindre, FVector(61.f, 17.f, -18.f), FVector(4.2f, 4.2f, 12.f), Carbon, AlongX);
			Part(1, EShape::Cylindre, FVector(74.f, 17.f, -18.f), FVector(1.4f, 1.4f, 12.f), Chrome, AlongX);
			Part(2, EShape::Cylindre, FVector(66.5f, 17.f, -18.f), FVector(4.8f, 4.8f, 1.6f), Gold, AlongX);
			Part(3, EShape::Sphere, FVector(68.5f, 17.f, -18.f), FVector(2.8f, 2.8f, 2.8f), Glow);
		}
		Third(EShape::Cube, FVector(8.f, 0.f, -4.f), FVector(12.f, Tier == 2 ? 3.f : 1.5f, Tier == 2 ? 3.f : 1.5f), Tier >= 3 ? Carbon : (Tier == 2 ? Red : DarkGrey),
			EShape::Cube, Tier == 1 ? FVector(1.f, 0.f, -4.f) : FVector(15.f, 0.f, -2.f), Tier == 1 ? FVector(3.f, 9.f, 3.f) : FVector(1.5f, 1.5f, 5.f), Tier == 1 ? Red : (Tier >= 3 ? Gold : DarkGrey));
		break;

	case ELivreurTool::Marteau:
		if (Tier == 0)
		{
			Part(0, EShape::Cylindre, FVector(60.f, 17.f, -13.f), FVector(3.f, 3.f, 24.f), Wood, Tilt);
			Part(1, EShape::Cube, FVector(62.f, 17.f, -1.f), FVector(13.f, 4.5f, 4.5f), DarkGrey, Tilt);
		}
		else if (Tier == 1)
		{
			// Marteau fibre de verre avec arrache-clou
			Part(0, EShape::Cylindre, FVector(60.f, 17.f, -13.f), FVector(3.f, 3.f, 24.f), Yellow, Tilt);
			Part(1, EShape::Cube, FVector(63.f, 17.f, -1.f), FVector(11.f, 4.5f, 4.5f), Grey, Tilt);
			Part(2, EShape::Cylindre, FVector(58.5f, 17.f, -17.f), FVector(3.5f, 3.5f, 9.f), Black, Tilt);
			Part(3, EShape::Cube, FVector(55.5f, 17.f, 1.f), FVector(6.f, 3.f, 2.f), Grey, FRotator(-50.f, 0.f, 0.f));
		}
		else if (Tier == 2)
		{
			// Maillet de montage en caoutchouc
			Part(0, EShape::Cylindre, FVector(60.f, 17.f, -13.f), FVector(3.2f, 3.2f, 24.f), Wood, Tilt);
			Part(1, EShape::Cylindre, FVector(62.f, 17.f, -1.f), FVector(8.5f, 8.5f, 16.f), Black, FRotator(70.f, 0.f, 0.f));
			Part(2, EShape::Cylindre, FVector(69.5f, 17.f, 1.7f), FVector(8.8f, 8.8f, 1.f), LivreurData::SRGB(235, 235, 235), FRotator(70.f, 0.f, 0.f));
		}
		else
		{
			// Marteau titane
			Part(0, EShape::Cylindre, FVector(60.f, 17.f, -13.f), FVector(3.f, 3.f, 25.f), Carbon, Tilt);
			Part(1, EShape::Cube, FVector(62.f, 17.f, -1.f), FVector(16.f, 5.2f, 5.2f), Chrome, Tilt);
			Part(2, EShape::Cylindre, FVector(58.5f, 17.f, -17.f), FVector(3.6f, 3.6f, 10.f), Orange, Tilt);
			Part(3, EShape::Cube, FVector(62.f, 17.f, -1.f), FVector(3.f, 5.6f, 5.6f), Gold, Tilt);
		}
		Third(EShape::Cube, FVector(4.f, 0.f, 2.f), FVector(3.f, 3.f, 20.f), Tier >= 3 ? Carbon : (Tier == 1 ? Yellow : Wood),
			EShape::Cube, FVector(4.f, 0.f, 13.f), Tier == 2 ? FVector(14.f, 8.f, 8.f) : FVector(13.f, 4.5f, 4.5f), Tier == 2 ? Black : (Tier >= 3 ? Chrome : DarkGrey));
		break;

	default:
		break;
	}
	if (CurrentTool != ELivreurTool::Tournevis || Tier >= 2)
	{
		TPTool->SetRelativeRotation(FRotator::ZeroRotator);
		TPToolB->SetRelativeRotation(FRotator::ZeroRotator);
	}
	const bool bHasTool = CurrentTool != ELivreurTool::Mains;
	TPTool->SetVisibility(bHasTool);
	TPToolB->SetVisibility(bHasTool);
}

// ---------------------------------------------------------------------------
// Entrées
// ---------------------------------------------------------------------------

void ALivreurCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	ALivreurPlayerController* PC = Cast<ALivreurPlayerController>(GetController());
	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!PC || !EIC)
	{
		return;
	}
	PC->EnsureInputCreated();
	PC->AddInputMapping();

	EIC->BindAction(PC->IA_Move, ETriggerEvent::Triggered, this, &ALivreurCharacter::Input_Move);
	EIC->BindAction(PC->IA_Move, ETriggerEvent::Completed, this, &ALivreurCharacter::Input_MoveStop);
	EIC->BindAction(PC->IA_Look, ETriggerEvent::Triggered, this, &ALivreurCharacter::Input_Look);
	EIC->BindAction(PC->IA_LookStick, ETriggerEvent::Triggered, this, &ALivreurCharacter::Input_LookStick);
	EIC->BindAction(PC->IA_Jump, ETriggerEvent::Started, this, &ALivreurCharacter::Input_JumpStart);
	EIC->BindAction(PC->IA_Jump, ETriggerEvent::Completed, this, &ALivreurCharacter::Input_JumpStop);
	EIC->BindAction(PC->IA_Sprint, ETriggerEvent::Started, this, &ALivreurCharacter::Input_SprintStart);
	EIC->BindAction(PC->IA_Sprint, ETriggerEvent::Completed, this, &ALivreurCharacter::Input_SprintStop);
	EIC->BindAction(PC->IA_Interact, ETriggerEvent::Started, this, &ALivreurCharacter::Input_Interact);
	EIC->BindAction(PC->IA_Use, ETriggerEvent::Started, this, &ALivreurCharacter::Input_UseStart);
	EIC->BindAction(PC->IA_Use, ETriggerEvent::Completed, this, &ALivreurCharacter::Input_UseStop);
	EIC->BindAction(PC->IA_Rotate, ETriggerEvent::Started, this, &ALivreurCharacter::Input_Rotate);
	EIC->BindAction(PC->IA_Tool1, ETriggerEvent::Started, this, &ALivreurCharacter::Input_Tool1);
	EIC->BindAction(PC->IA_Tool2, ETriggerEvent::Started, this, &ALivreurCharacter::Input_Tool2);
	EIC->BindAction(PC->IA_Tool3, ETriggerEvent::Started, this, &ALivreurCharacter::Input_Tool3);
	EIC->BindAction(PC->IA_Tool4, ETriggerEvent::Started, this, &ALivreurCharacter::Input_Tool4);
	EIC->BindAction(PC->IA_Tool5, ETriggerEvent::Started, this, &ALivreurCharacter::Input_Tool5);
	EIC->BindAction(PC->IA_ToolNext, ETriggerEvent::Started, this, &ALivreurCharacter::Input_ToolNext);
	EIC->BindAction(PC->IA_ToolPrev, ETriggerEvent::Started, this, &ALivreurCharacter::Input_ToolPrev);
}

void ALivreurCharacter::Input_Move(const FInputActionValue& Value)
{
	const FVector2D V = Value.Get<FVector2D>();
	if (IsInMiniGame())
	{
		MiniGameMove(V);
		return;
	}
	if (Seat.Truck)
	{
		if (IsDriving())
		{
			Seat.Truck->SetDriverInput(V.Y, V.X);
		}
		return;
	}
	if (Controller)
	{
		const FRotator YawRot(0.f, Controller->GetControlRotation().Yaw, 0.f);
		AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::X), V.Y);
		AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y), V.X);
	}
}

void ALivreurCharacter::Input_MoveStop(const FInputActionValue& Value)
{
	Mini.bMoveLatched = false;
	if (IsDriving())
	{
		Seat.Truck->SetDriverInput(0.f, 0.f);
	}
}

void ALivreurCharacter::Input_Look(const FInputActionValue& Value)
{
	const FVector2D V = Value.Get<FVector2D>();
	if (IsInMiniGame())
	{
		// La vue reste fixée sur le meuble pendant l'exercice
		MiniGameRotate(V);
		return;
	}
	AddControllerYawInput(V.X);
	AddControllerPitchInput(V.Y);
}

void ALivreurCharacter::Input_LookStick(const FInputActionValue& Value)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}
	if (IsInMiniGame())
	{
		MiniGameRotate(Value.Get<FVector2D>());
		return;
	}
	// Vitesse en degrés par seconde, indépendante des images/seconde.
	// La limite haut/bas de la vue est appliquée ensuite par le PlayerCameraManager.
	const FVector2D V = Value.Get<FVector2D>();
	const float Dt = GetWorld()->GetDeltaSeconds();
	// Courbe progressive : précis au centre, rapide en bout de course.
	const float X = (float)V.X;
	const float Y = (float)V.Y;
	const float CurveX = FMath::Sign(X) * X * X;
	const float CurveY = FMath::Sign(Y) * Y * Y;
	FRotator R = PC->GetControlRotation();
	R.Yaw += CurveX * StickYawRate * Dt;
	R.Pitch = FMath::ClampAngle(R.Pitch - (double)(CurveY * StickPitchRate * Dt), -85.0, 85.0);
	PC->SetControlRotation(R);
}

void ALivreurCharacter::Input_JumpStart()
{
	if (IsDriving())
	{
		Seat.Truck->SetHandbrake(true);
		return;
	}
	if (!Seat.Truck)
	{
		Jump();
	}
}

void ALivreurCharacter::Input_JumpStop()
{
	if (IsDriving())
	{
		Seat.Truck->SetHandbrake(false);
	}
	StopJumping();
}

void ALivreurCharacter::Input_SprintStart()
{
	bSprinting = true;
	if (!HasAuthority())
	{
		ServerSetSprint(true);
	}
}

void ALivreurCharacter::Input_SprintStop()
{
	bSprinting = false;
	if (!HasAuthority())
	{
		ServerSetSprint(false);
	}
}

void ALivreurCharacter::Input_Interact()
{
	if (IsInMiniGame())
	{
		EndMiniGame(false); // E : abandonner l'exercice en cours
		return;
	}
	if (Seat.Truck)
	{
		ServerInteract(nullptr, nullptr);
		return;
	}
	AActor* Target = FocusActor.Get();
	ILivreurInteractable* I = Cast<ILivreurInteractable>(Target);
	if (I && !I->GetInteractText(this, FocusComp.Get()).IsEmpty())
	{
		ServerInteract(Target, FocusComp.Get());
	}
	else if (Carried)
	{
		ServerInteract(nullptr, nullptr);
	}
}

void ALivreurCharacter::Input_UseStart()
{
	if (IsInMiniGame())
	{
		MiniGameClick();
		return;
	}
	// Clic gauche : action d'outil si la cible en propose une (ouvrir, monter),
	// sinon il fait la même chose que E (prendre, poser, charger, tableau, client...).
	if (!Seat.Truck && !Carried)
	{
		if (ILivreurInteractable* I = Cast<ILivreurInteractable>(FocusActor.Get()))
		{
			FText UseText;
			float Duration = 0.f;
			if (I->GetUseInfo(this, CurrentTool, UseText, Duration) && Duration > 0.f)
			{
				if (I->UsesMiniGame())
				{
					StartMiniGame(FocusActor.Get(), UseText.ToString());
					return;
				}
				bUseHeld = true;
				UseElapsed = 0.f;
				return;
			}
		}
	}
	bUseHeld = false;
	UseElapsed = 0.f;
	if (!Seat.Truck)
	{
		Input_Interact();
	}
}

void ALivreurCharacter::Input_UseStop()
{
	Mini.bHold = false;
	bUseHeld = false;
	UseElapsed = 0.f;
	UseTarget.Reset();
}

void ALivreurCharacter::Input_Rotate()
{
	if (Carried)
	{
		ServerRotateCarried(15.f);
	}
}

void ALivreurCharacter::Input_Tool1() { SelectTool(ELivreurTool::Mains); }
void ALivreurCharacter::Input_Tool2() { SelectTool(ELivreurTool::Cutter); }
void ALivreurCharacter::Input_Tool3() { SelectTool(ELivreurTool::Tournevis); }
void ALivreurCharacter::Input_Tool4() { SelectTool(ELivreurTool::CleAllen); }
void ALivreurCharacter::Input_Tool5() { SelectTool(ELivreurTool::Marteau); }

void ALivreurCharacter::Input_ToolNext()
{
	const int32 N = (int32)ELivreurTool::Count;
	SelectTool((ELivreurTool)(((int32)CurrentTool + 1) % N));
}

void ALivreurCharacter::Input_ToolPrev()
{
	const int32 N = (int32)ELivreurTool::Count;
	SelectTool((ELivreurTool)(((int32)CurrentTool + N - 1) % N));
}

void ALivreurCharacter::SelectTool(ELivreurTool Tool)
{
	if (Tool == CurrentTool)
	{
		return;
	}
	CurrentTool = Tool;
	UseElapsed = 0.f;
	if (IsInMiniGame())
	{
		EndMiniGame(false); // changer d'outil interrompt l'exercice
	}
	UpdateToolMeshes();
	if (!HasAuthority())
	{
		ServerSetTool(Tool);
	}
}

void ALivreurCharacter::OnRep_Tool()
{
	UpdateToolMeshes();
}

void ALivreurCharacter::OnRep_Carried()
{
	UseElapsed = 0.f;
	// Transparence de l'objet porté (joueur local uniquement)
	ACarryableActor* Old = LastCarriedVisual.Get();
	LastCarriedVisual = Carried.Get();
	if (Old && Old != Carried)
	{
		Old->RefreshCarryVisual();
	}
	if (Carried)
	{
		Carried->RefreshCarryVisual();
	}
}

// ---------------------------------------------------------------------------
// RPC serveur
// ---------------------------------------------------------------------------

void ALivreurCharacter::ServerInteract_Implementation(AActor* Target, UPrimitiveComponent* Comp)
{
	if (Seat.Truck)
	{
		Server_LeaveTruck();
		return;
	}
	if (Target && FVector::Dist(Target->GetActorLocation(), GetActorLocation()) < 1500.f)
	{
		if (ILivreurInteractable* I = Cast<ILivreurInteractable>(Target))
		{
			if (!I->GetInteractText(this, Comp).IsEmpty())
			{
				I->Interact(this, Comp);
				return;
			}
		}
	}
	if (Carried)
	{
		Server_DropCarried();
	}
}

void ALivreurCharacter::ServerUse_Implementation(AActor* Target, ELivreurTool Tool)
{
	if (!Target || Carried || Seat.Truck || FVector::Dist(Target->GetActorLocation(), GetActorLocation()) > 800.f)
	{
		return;
	}
	if (ILivreurInteractable* I = Cast<ILivreurInteractable>(Target))
	{
		FText Text;
		float Duration = 0.f;
		if (I->GetUseInfo(this, Tool, Text, Duration) && Duration > 0.f)
		{
			I->Use(this, Tool);
		}
	}
}

void ALivreurCharacter::ServerSetTool_Implementation(ELivreurTool Tool)
{
	CurrentTool = Tool;
	UpdateToolMeshes();
}

void ALivreurCharacter::ServerSetSprint_Implementation(bool bNewSprint)
{
	bSprinting = bNewSprint;
}

void ALivreurCharacter::ServerRotateCarried_Implementation(float DeltaYaw)
{
	if (Carried)
	{
		Carried->PlaceYaw = FRotator::NormalizeAxis(Carried->PlaceYaw + DeltaYaw);
		Carried->SetActorRelativeRotation(FRotator(0.f, Carried->PlaceYaw, 0.f));
	}
}

void ALivreurCharacter::ServerSyncTruck_Implementation(ADeliveryTruck* Truck, FVector_NetQuantize10 Location, float Yaw, float Speed)
{
	if (Truck && Truck->GetDriver() == this)
	{
		Truck->ServerApplySync(Location, Yaw, Speed);
	}
}

void ALivreurCharacter::ServerTruckImpact_Implementation(ADeliveryTruck* Truck, float ImpactSpeed)
{
	if (Truck && Truck->GetDriver() == this)
	{
		Truck->ServerApplyImpact(ImpactSpeed);
	}
}

void ALivreurCharacter::ClientSnapTo_Implementation(FVector Location, FRotator Rotation)
{
	PendingSnapLocation = Location;
	PendingSnapRotation = Rotation;
	bHasPendingSnap = true;
	if (!AppliedTruck.IsValid())
	{
		ApplyPendingSnap();
	}
}

void ALivreurCharacter::ApplyPendingSnap()
{
	if (!bHasPendingSnap)
	{
		return;
	}
	bHasPendingSnap = false;
	SetActorLocation(PendingSnapLocation, false, nullptr, ETeleportType::TeleportPhysics);
	if (Controller)
	{
		Controller->SetControlRotation(FRotator(0.f, PendingSnapRotation.Yaw, 0.f));
	}
}

// ---------------------------------------------------------------------------
// Actions serveur
// ---------------------------------------------------------------------------

void ALivreurCharacter::NotifyOwner(const FString& Message, const FLinearColor& Color)
{
	if (ALivreurPlayerController* PC = Cast<ALivreurPlayerController>(GetController()))
	{
		PC->ClientNotify(Message, Color);
	}
}

void ALivreurCharacter::Server_PickUp(ACarryableActor* Item)
{
	if (!HasAuthority() || Carried || Seat.Truck || !Item || !Item->CanPickUp(this))
	{
		return;
	}
	if (Item->InTruck)
	{
		Item->InTruck->RemoveCargo(Item);
	}
	Item->OnPickedUp(this);
	Item->Carrier = this;
	Item->PlaceYaw = 0.f;
	Item->SetItemState(EItemState::Porte);
	Item->AttachToComponent(HoldPoint, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	const FVector Ext = Item->GetHalfExtent();
	Item->SetActorRelativeLocation(FVector(Ext.X + 12.f, 0.f, -Ext.Z));
	Item->SetActorRelativeRotation(FRotator::ZeroRotator);
	Carried = Item;
	OnRep_Carried();
	LivreurAudio::PlayAll(this, ELivreurSound::PickUp, Item->GetActorLocation());
}

ACarryableActor* ALivreurCharacter::Server_ReleaseCarried()
{
	ACarryableActor* Item = Carried;
	if (!HasAuthority() || !Item)
	{
		return nullptr;
	}
	Item->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Item->Carrier = nullptr;
	Carried = nullptr;
	OnRep_Carried();
	return Item;
}

void ALivreurCharacter::Server_DropCarried()
{
	ACarryableActor* Item = Carried;
	if (!HasAuthority() || !Item)
	{
		return;
	}
	const FVector Ext = Item->GetHalfExtent();
	const FVector Forward = FRotator(0.f, GetActorRotation().Yaw, 0.f).Vector();
	const FVector Origin = GetActorLocation();
	FVector Target = Origin + Forward * (Ext.X + 45.f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(LivreurDrop), false, this);
	Params.AddIgnoredActor(Item);

	// Ne pas poser l'objet à travers un mur
	FHitResult WallHit;
	if (GetWorld()->LineTraceSingleByChannel(WallHit, Origin, Target, ECC_Visibility, Params))
	{
		const float Dist = FMath::Max(10.f, WallHit.Distance - (float)Ext.X - 5.f);
		Target = Origin + Forward * Dist;
	}

	// Trouver le sol (ou le dessus d'un autre objet : on peut empiler)
	float FloorZ = Origin.Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	FHitResult FloorHit;
	if (GetWorld()->LineTraceSingleByChannel(FloorHit, Target + FVector(0.f, 0.f, 120.f), Target - FVector(0.f, 0.f, 400.f), ECC_Visibility, Params))
	{
		FloorZ = FloorHit.ImpactPoint.Z;
	}

	Server_ReleaseCarried();
	Item->SetActorLocationAndRotation(FVector(Target.X, Target.Y, FloorZ), FRotator(0.f, GetActorRotation().Yaw + Item->PlaceYaw, 0.f));
	Item->SetItemState(EItemState::Libre);
	LivreurAudio::PlayAll(this, ELivreurSound::Drop, Item->GetActorLocation());
	Item->OnDropped(this);
}

void ALivreurCharacter::Server_SitInTruck(ADeliveryTruck* Truck, int32 SeatIndex)
{
	if (!HasAuthority() || !Truck || Seat.Truck)
	{
		return;
	}
	if (Carried)
	{
		NotifyOwner(TEXT("Posez d'abord ce que vous portez !"), FLinearColor(1.f, 0.6f, 0.1f));
		return;
	}
	Seat.Truck = Truck;
	Seat.Seat = SeatIndex;
	bUseHeld = false;
	ApplySeatState();
	ForceNetUpdate();
}

void ALivreurCharacter::Server_LeaveTruck()
{
	ADeliveryTruck* Truck = Seat.Truck;
	if (!HasAuthority() || !Truck)
	{
		return;
	}
	const int32 OldSeat = Seat.Seat;
	LivreurAudio::PlayAll(this, ELivreurSound::Door, GetActorLocation());
	Truck->OnSeatLeft(this, OldSeat);
	const FVector ExitLocation = Truck->GetExitLocation(OldSeat);
	const FRotator ExitRotation(0.f, Truck->GetActorRotation().Yaw, 0.f);
	Seat = FLivreurSeatInfo();
	ApplySeatState();
	TeleportTo(ExitLocation, ExitRotation, false, false);
	ForceNetUpdate();
	ClientSnapTo(GetActorLocation(), ExitRotation);
}

void ALivreurCharacter::OnRep_Seat()
{
	ApplySeatState();
}

void ALivreurCharacter::ApplySeatState()
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (Seat.Truck)
	{
		if (AppliedTruck.Get() == Seat.Truck.Get())
		{
			return;
		}
		Move->StopMovementImmediately();
		Move->DisableMovement();
		Move->SetComponentTickEnabled(false);
		SetActorEnableCollision(false);
		AttachToComponent(Seat.Truck->GetRootComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		SetActorRelativeLocation(Seat.Truck->GetSeatLocation(Seat.Seat));
		SetActorRelativeRotation(FRotator::ZeroRotator);
		AppliedTruck = Seat.Truck.Get();
		if (Controller && IsLocallyControlled())
		{
			Controller->SetControlRotation(FRotator(0.f, Seat.Truck->GetActorRotation().Yaw, 0.f));
		}
	}
	else if (AppliedTruck.IsValid())
	{
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		SetActorRotation(FRotator(0.f, GetActorRotation().Yaw, 0.f));
		SetActorEnableCollision(true);
		Move->SetComponentTickEnabled(true);
		Move->SetMovementMode(MOVE_Walking);
		AppliedTruck.Reset();
		ApplyPendingSnap();
	}
}
