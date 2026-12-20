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

	Beam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Beam"));
	Beam->SetupAttachment(SceneRoot);
	Beam->SetStaticMesh(LivreurStatics::GetShapeMesh(EShape::Cylindre));
	Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beam->SetCastShadow(false);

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

	// Client et balise de livraison devant la maison
	NpcRoot->SetRelativeLocation(FVector(D * 0.5f + 170.f, 270.f, 0.f));
	LivreurStatics::ConfigureShape(Beam, EShape::Cylindre, FVector(D * 0.5f + 170.f, -300.f, 1500.f), FVector(70.f, 70.f, 3000.f));
	LivreurStatics::SetColor(Beam, LivreurData::SRGB(255, 200, 30));
}

void AClientHouse::UpdateClientVisuals()
{
	const FHouseDef* Def = GetDef();
	const FClientDef* Client = LivreurData::GetClient(ClientIndex);
	const bool bHasClient = Client != nullptr;

	NpcRoot->SetVisibility(bHasClient, true);
	Npc.ForEachMesh([bHasClient](UStaticMeshComponent* C)
	{
		C->SetCollisionEnabled(bHasClient ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	});
	Beam->SetVisibility(bHasClient);

	if (bHasClient)
	{
		FLivreurAppearance A = LivreurData::MakeClientAppearance(ClientIndex);
		LivreurMannequin::Apply(Npc, A);
		NpcName->SetText(FText::FromString(Client->Name));
		Sign->SetText(FText::FromString(Client->Name));
	}
	else if (Def)
	{
		Sign->SetText(FText::FromString(Def->Address));
	}
}

void AClientHouse::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	if (ClientIndex >= 0)
	{
		// Le client trépigne d'impatience
		LivreurMannequin::Animate(Npc, Time * 3.f, 0.12f, false, false);
		Beam->SetRelativeScale3D(FVector(0.7f + 0.08f * FMath::Sin(Time * 3.f), 0.7f + 0.08f * FMath::Sin(Time * 3.f), 30.f));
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
