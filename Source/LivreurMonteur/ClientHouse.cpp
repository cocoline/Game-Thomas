#include "ClientHouse.h"
#include "LivreurData.h"
#include "LivreurStatics.h"
#include "LivreurGameMode.h"
#include "LivreurGameState.h"
#include "PlacementMarker.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"
#include "Engine/World.h"

AClientHouse::AClientHouse()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(5.f);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	NpcRoot = CreateDefaultSubobject<USceneComponent>(TEXT("NpcRoot"));
	NpcRoot->SetupAttachment(SceneRoot);
	LivreurMannequin::Create(this, NpcRoot, Npc, TEXT("Client"));
	LivreurMannequin::EnableInteractionCollision(Npc, TEXT("NPC"));

	NpcName = CreateDefaultSubobject<UTextRenderComponent>(TEXT("NpcName"));
	NpcName->SetupAttachment(NpcRoot);
	NpcName->SetRelativeLocation(FVector(0.f, 0.f, 215.f));
	LivreurStatics::SetupText(NpcName, 18.f, FColor(255, 220, 120));


	Sign = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Sign"));
	Sign->SetupAttachment(SceneRoot);
	LivreurStatics::SetupText(Sign, 34.f, FColor::White);
}

void AClientHouse::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AClientHouse, HouseIndex);
	DOREPLIFETIME(AClientHouse, ClientIndex);
}

const FHouseDef* AClientHouse::GetDef() const
{
	const TArray<FHouseDef>& Houses = LivreurData::GetHouses();
	return Houses.IsValidIndex(HouseIndex) ? &Houses[HouseIndex] : nullptr;
}

void AClientHouse::BeginPlay()
{
	Super::BeginPlay();
	BuildGeometry();
	UpdateClientVisuals();
}

void AClientHouse::OnRep_HouseIndex()
{
	BuildGeometry();
	UpdateClientVisuals();
}

void AClientHouse::OnRep_Client()
{
	UpdateClientVisuals();
}

void AClientHouse::SetClient(int32 InClientIndex)
{
	ClientIndex = InClientIndex;
	UpdateClientVisuals();
	ForceNetUpdate();
}

void AClientHouse::BuildGeometry()
{
	const FHouseDef* Def = GetDef();
	if (!Def || bBuilt)
	{
		return;
	}
	bBuilt = true;
	using namespace LivreurStatics;

	const float D = Def->Depth;
	const float W = Def->Width;
	const float T = 20.f;
	const float H = Def->Kind == EClientKind::Entreprise ? 380.f : 330.f;
	const float DoorW = 240.f;
	const float DoorH = 260.f;
	const bool bOffice = Def->Kind == EClientKind::Entreprise;

	const FLinearColor Floor = bOffice ? LivreurData::SRGB(150, 150, 155) : LivreurData::SRGB(170, 120, 80);
	const FLinearColor Trim = LivreurData::SRGB(60, 50, 45);
	const FLinearColor Glass = LivreurData::SRGB(150, 200, 230);

	// Sol, murs, toit
	AddShape(this, SceneRoot, EShape::Cube, FVector(0, 0, 2.5f), FVector(D, W, 5), Floor);
	AddShape(this, SceneRoot, EShape::Cube, FVector(-D * 0.5f + T * 0.5f, 0, H * 0.5f), FVector(T, W, H), Def->WallColor);
	AddShape(this, SceneRoot, EShape::Cube, FVector(0, -W * 0.5f + T * 0.5f, H * 0.5f), FVector(D, T, H), Def->WallColor);
	AddShape(this, SceneRoot, EShape::Cube, FVector(0, W * 0.5f - T * 0.5f, H * 0.5f), FVector(D, T, H), Def->WallColor);
	const float SegW = (W - DoorW) * 0.5f;
	AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f - T * 0.5f, -(DoorW * 0.5f + SegW * 0.5f), H * 0.5f), FVector(T, SegW, H), Def->WallColor);
	AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f - T * 0.5f, (DoorW * 0.5f + SegW * 0.5f), H * 0.5f), FVector(T, SegW, H), Def->WallColor);
	AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f - T * 0.5f, 0, (DoorH + H) * 0.5f), FVector(T, DoorW, H - DoorH), Def->WallColor);
	AddShape(this, SceneRoot, EShape::Cube, FVector(0, 0, H + 12.f), FVector(D + 80.f, W + 80.f, 24.f), Def->RoofColor);
	if (!bOffice)
	{
		// Petit toit en pente décoratif (deux plaques inclinées)
		AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.22f, 0, H + 90.f), FVector(D * 0.6f, W + 60.f, 16.f), Def->RoofColor, true, FRotator(-18.f, 0, 0));
		AddShape(this, SceneRoot, EShape::Cube, FVector(-D * 0.22f, 0, H + 90.f), FVector(D * 0.6f, W + 60.f, 16.f), Def->RoofColor, true, FRotator(18.f, 0, 0));
	}

	// Encadrement de porte
	AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 2.f, -DoorW * 0.5f - 4.f, DoorH * 0.5f), FVector(8, 8, DoorH), Trim);
	AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 2.f, DoorW * 0.5f + 4.f, DoorH * 0.5f), FVector(8, 8, DoorH), Trim);
	AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 2.f, 0, DoorH + 4.f), FVector(8, DoorW + 16.f, 8), Trim);

	// Fenêtres (vitres légèrement en relief)
	const float WinY = DoorW * 0.5f + SegW * 0.5f;
	AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 1.f, -WinY, 170.f), FVector(3, FMath::Min(SegW - 80.f, 300.f), 110), Glass, false);
	AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 1.f, WinY, 170.f), FVector(3, FMath::Min(SegW - 80.f, 300.f), 110), Glass, false);
	AddShape(this, SceneRoot, EShape::Cube, FVector(0, -W * 0.5f - 1.f, 170.f), FVector(D * 0.5f, 3, 110), Glass, false);
	AddShape(this, SceneRoot, EShape::Cube, FVector(0, W * 0.5f + 1.f, 170.f), FVector(D * 0.5f, 3, 110), Glass, false);

	// Encadrements, appuis et jardinières fleuries des fenêtres de façade
	const float WinW = FMath::Min(SegW - 80.f, 300.f);
	const FLinearColor Frame = LivreurData::SRGB(245, 242, 235);
	const FLinearColor Planter = LivreurData::SRGB(140, 90, 55);
	static const uint8 HouseFlowers[4][3] = { { 235, 60, 80 }, { 250, 205, 45 }, { 245, 245, 250 }, { 175, 95, 210 } };
	for (float Side : { -1.f, 1.f })
	{
		const float Y = Side * WinY;
		AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 3.f, Y, 170.f), FVector(3, 6, 110), Frame, false);
		AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 3.f, Y, 170.f), FVector(3, WinW, 6), Frame, false);
		AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 3.f, Y, 228.f), FVector(6, WinW + 16.f, 8), Frame, false);
		AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 10.f, Y, 111.f), FVector(20, WinW + 20.f, 6), Frame, false);
		if (!bOffice)
		{
			AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 18.f, Y, 98.f), FVector(22, WinW, 20), Planter, false);
			const int32 NumFlowers = FMath::Max(2, FMath::FloorToInt(WinW / 32.f));
			for (int32 k = 0; k < NumFlowers; ++k)
			{
				const float FY = Y - WinW * 0.5f + (k + 0.5f) * WinW / NumFlowers;
				const uint8* C = HouseFlowers[(HouseIndex + k) % 4];
				AddShape(this, SceneRoot, EShape::Sphere, FVector(D * 0.5f + 18.f, FY, 112.f), FVector(20, 20, 14), LivreurData::SRGB(70, 135, 55), false);
				AddShape(this, SceneRoot, EShape::Sphere, FVector(D * 0.5f + 22.f, FY + 4.f, 121.f), FVector(10, 10, 10), LivreurData::SRGB(C[0], C[1], C[2]), false);
			}
		}
	}
	// Seuil de porte et paillasson
	AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 40.f, 0, 3.f), FVector(70, DoorW + 40.f, 6), LivreurData::SRGB(185, 180, 170), false);
	AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 40.f, 0, 6.5f), FVector(45, 120, 1), LivreurData::SRGB(150, 60, 45), false);
	if (!bOffice)
	{
		// Cheminée en briques sur le toit
		const FLinearColor Brick = LivreurData::SRGB(165, 75, 55);
		AddShape(this, SceneRoot, EShape::Cube, FVector(-D * 0.25f, W * 0.28f, H + 120.f), FVector(70, 70, 170), Brick, false);
		AddShape(this, SceneRoot, EShape::Cube, FVector(-D * 0.25f, W * 0.28f, H + 210.f), FVector(84, 84, 14), LivreurData::SRGB(120, 60, 45), false);
		// Buissons ronds aux coins de la façade
		for (float Side : { -1.f, 1.f })
		{
			AddShape(this, SceneRoot, EShape::Sphere, FVector(D * 0.5f + 60.f, Side * (W * 0.5f - 40.f), 40.f), FVector(110, 110, 90), LivreurData::SRGB(65, 130, 55), false);
		}
	}
	else
	{
		// Bureaux : climatiseurs et bordure de toit
		const FLinearColor Metal = LivreurData::SRGB(170, 175, 180);
		AddShape(this, SceneRoot, EShape::Cube, FVector(-D * 0.2f, -W * 0.2f, H + 60.f), FVector(160, 120, 70), Metal, false);
		AddShape(this, SceneRoot, EShape::Cube, FVector(-D * 0.2f, W * 0.15f, H + 55.f), FVector(120, 120, 60), Metal, false);
		AddShape(this, SceneRoot, EShape::Cylindre, FVector(-D * 0.2f, -W * 0.2f, H + 97.f), FVector(80, 80, 6), LivreurData::SRGB(60, 62, 70), false);
		AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 40.f, 0, H + 34.f), FVector(8, W + 80.f, 20), Trim, false);
	}

	// Allée et boîte aux lettres
	AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 450.f, 0, 1.f), FVector(900.f, 200.f, 2.f), LivreurData::SRGB(170, 165, 155), false);
	AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 700.f, -200.f, 55.f), FVector(8, 8, 110), Trim);
	AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 700.f, -200.f, 120.f), FVector(40, 26, 26), LivreurData::SRGB(240, 200, 40));

	// Panneau au-dessus de la porte
	AddShape(this, SceneRoot, EShape::Cube, FVector(D * 0.5f + 6.f, 0, DoorH + 50.f), FVector(6, FMath::Min(W - 200.f, 720.f), 70), LivreurData::SRGB(35, 40, 50));
	Sign->SetRelativeLocation(FVector(D * 0.5f + 10.f, 0, DoorH + 50.f));

	// Lumière intérieure
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(SceneRoot);
	Light->SetRelativeLocation(FVector(0, 0, H - 40.f));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(bOffice ? 600.f : 350.f);
	Light->SetAttenuationRadius(FMath::Max(D, W) * 1.1f);
	Light->SetCastShadows(false);
	Light->SetLightColor(bOffice ? FLinearColor(0.95f, 0.97f, 1.f) : FLinearColor(1.f, 0.9f, 0.75f));
	Light->RegisterComponent();
	AddInstanceComponent(Light);

	// Client devant la maison (le GPS guide jusqu'à lui)
	NpcRoot->SetRelativeLocation(FVector(D * 0.5f + 170.f, 270.f, 0.f));

	// Optimisation : les ~60 pièces de la maison sont regroupées par forme et couleur.
	LivreurStatics::MergeStaticShapes(this);
}

void AClientHouse::UpdateClientVisuals()
{
	const FHouseDef* Def = GetDef();
	const FClientDef* Client = LivreurData::GetClient(ClientIndex);
	const bool bHasClient = Client != nullptr;

	NpcRoot->SetVisibility(bHasClient, true);
	SetActorTickEnabled(bHasClient); // optimisation : sans client, rien à animer
	Npc.ForEachMesh([bHasClient](UStaticMeshComponent* C)
	{
		C->SetCollisionEnabled(bHasClient ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	});

	if (bHasClient)
	{
		FLivreurAppearance A = LivreurData::MakeClientAppearance(ClientIndex);
		LivreurMannequin::Apply(Npc, A);
		LivreurStatics::SetText3D(NpcName, Client->Name);
		LivreurStatics::SetText3D(Sign, Client->Name);
	}
	else if (Def)
	{
		LivreurStatics::SetText3D(Sign, Def->Address);
	}
}

void AClientHouse::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	if (ClientIndex >= 0 && WasRecentlyRendered(0.25f))
	{
		// Le client trépigne d'impatience (seulement s'il est à l'écran)
		LivreurMannequin::Animate(Npc, Time * 3.f, 0.12f, false, false);
	}
}

FTransform AClientHouse::GetSlotTransform(int32 Slot, const FFurnitureDef& FDef) const
{
	const FHouseDef* Def = GetDef();
	const float D = Def ? Def->Depth : 1000.f;
	const float W = Def ? Def->Width : 1200.f;
	const FVector E = FDef.HalfExtent;
	const float XMin = -D * 0.5f + 20.f;
	const float XMax = D * 0.5f - 20.f;
	const float YMin = -W * 0.5f + 20.f;
	const float YMax = W * 0.5f - 20.f;

	static const int32 Order[] = { 0, 1, 2, 3, 7, 5, 6, 4 };
	const int32 S = Order[FMath::Abs(Slot) % 8];
	FVector L(0, 0, 0);
	float Yaw = 0.f;
	switch (S)
	{
	case 0: L = FVector(XMin + E.X + 15.f, -W * 0.25f, 0); Yaw = 0.f; break;
	case 1: L = FVector(XMin + E.X + 15.f, W * 0.25f, 0); Yaw = 0.f; break;
	case 2: L = FVector(-D * 0.08f, YMin + E.X + 15.f, 0); Yaw = 90.f; break;
	case 3: L = FVector(-D * 0.08f, YMax - E.X - 15.f, 0); Yaw = -90.f; break;
	case 4: L = FVector(D * 0.12f, 0, 0); Yaw = 0.f; break;
	case 5: L = FVector(XMax - E.X - 15.f, -W * 0.33f, 0); Yaw = 180.f; break;
	case 6: L = FVector(XMax - E.X - 15.f, W * 0.33f, 0); Yaw = 180.f; break;
	default: L = FVector(-D * 0.12f, 0, 0); Yaw = 0.f; break;
	}
	L.Z = 5.f; // au-dessus du plancher
	const FTransform Local(FRotator(0.f, Yaw, 0.f), L);
	return Local * GetActorTransform();
}

bool AClientHouse::IsInside(const FVector& WorldLocation) const
{
	const FHouseDef* Def = GetDef();
	if (!Def)
	{
		return false;
	}
	const FVector L = GetActorTransform().InverseTransformPosition(WorldLocation);
	return L.X > -Def->Depth * 0.5f - 50.f && L.X < Def->Depth * 0.5f + 500.f
		&& FMath::Abs(L.Y) < Def->Width * 0.5f + 150.f && L.Z < 600.f && L.Z > -100.f;
}

FVector AClientHouse::GetDeliveryPoint() const
{
	const FHouseDef* Def = GetDef();
	return GetActorTransform().TransformPosition(FVector((Def ? Def->Depth : 1000.f) * 0.5f + 300.f, 0.f, 0.f));
}

bool AClientHouse::IsActiveDeliveryComplete() const
{
	const ALivreurGameState* GS = GetWorld()->GetGameState<ALivreurGameState>();
	if (!GS || !GS->Active.IsValid() || GS->Active.HouseIndex != HouseIndex)
	{
		return false;
	}
	int32 Count = 0;
	for (TActorIterator<APlacementMarker> It(GetWorld()); It; ++It)
	{
		if (It->GetContractId() == GS->Active.Id)
		{
			++Count;
			if (!It->IsFilled())
			{
				return false;
			}
		}
	}
	return Count > 0;
}

FText AClientHouse::GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	const FClientDef* Client = LivreurData::GetClient(ClientIndex);
	if (!Client || !Comp || !Comp->ComponentHasTag(TEXT("NPC")))
	{
		return FText::GetEmpty();
	}
	if (IsActiveDeliveryComplete())
	{
		return FText::FromString(FString::Printf(TEXT("E : Faire signer le bon de livraison à %s"), *Client->Name));
	}
	return FText::FromString(FString::Printf(TEXT("E : Parler à %s"), *Client->Name));
}

FText AClientHouse::GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	const FClientDef* Client = LivreurData::GetClient(ClientIndex);
	if (!Client || !Comp || !Comp->ComponentHasTag(TEXT("NPC")))
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FString::Printf(TEXT("%s (%s) — exigences : %s"), *Client->Name,
		Client->Kind == EClientKind::Entreprise ? TEXT("entreprise") : TEXT("particulier"), *LivreurData::DescribeDemands(Client->Demands)));
}

void AClientHouse::Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp)
{
	if (ALivreurGameMode* GM = GetWorld()->GetAuthGameMode<ALivreurGameMode>())
	{
		GM->TalkToClient(this, By);
	}
}
