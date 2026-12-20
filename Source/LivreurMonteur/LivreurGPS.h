#pragma once

#include "CoreMinimal.h"

/**
 * GPS : itinéraire le plus court par les routes des quartiers débloqués (Dijkstra sur le réseau routier),
 * et consigne de navigation (« Dans 120 m, tournez à gauche »).
 */
namespace LivreurGPS
{
	/** Remplit OutPath avec From, les points de passage sur les routes, puis To. */
	bool ComputeRoute(const FVector2D& From, const FVector2D& To, int32 Districts, TArray<FVector2D>& OutPath);

	enum class ETurn : uint8 { Straight, Left, Right, Arrived };

	/** Prochaine manœuvre le long de l'itinéraire (Path[0] = position actuelle). Distance en mètres. */
	ETurn NextManeuver(const TArray<FVector2D>& Path, float& OutDistanceMeters, float& OutTotalMeters);
}
