#include "LivreurGPS.h"
#include "LivreurData.h"

namespace
{
	bool GpsIsHorizontal(const FLivreurRoad& R) { return FMath::IsNearlyEqual(R.A.Y, R.B.Y); }

	FVector2D GpsProject(const FVector2D& P, const FLivreurRoad& R)
	{
		const FVector2D Min(FMath::Min(R.A.X, R.B.X), FMath::Min(R.A.Y, R.B.Y));
		const FVector2D Max(FMath::Max(R.A.X, R.B.X), FMath::Max(R.A.Y, R.B.Y));
		return FVector2D(FMath::Clamp(P.X, Min.X, Max.X), FMath::Clamp(P.Y, Min.Y, Max.Y));
	}

	float GpsParam(const FVector2D& P, const FLivreurRoad& R) { return GpsIsHorizontal(R) ? P.X : P.Y; }
}

bool LivreurGPS::ComputeRoute(const FVector2D& From, const FVector2D& To, int32 Districts, TArray<FVector2D>& OutPath)
{
	OutPath.Reset();
	TArray<const FLivreurRoad*> Roads;
	for (const FLivreurRoad& R : LivreurLayout::GetRoads())
	{
		if (R.District < Districts) { Roads.Add(&R); }
	}
	if (Roads.Num() == 0)
	{
		OutPath = { From, To };
		return false;
	}

	// Route la plus proche du départ et de l'arrivée
	auto Nearest = [&Roads](const FVector2D& P)
	{
		int32 Best = 0;
		float BestDist = TNumericLimits<float>::Max();
		for (int32 i = 0; i < Roads.Num(); ++i)
		{
			const float D = FVector2D::DistSquared(P, GpsProject(P, *Roads[i]));
			if (D < BestDist) { BestDist = D; Best = i; }
		}
		return Best;
	};
	const int32 FromRoad = Nearest(From);
	const int32 ToRoad = Nearest(To);
	const FVector2D FromProj = GpsProject(From, *Roads[FromRoad]);
	const FVector2D ToProj = GpsProject(To, *Roads[ToRoad]);

	// Noeuds : extrémités, carrefours, points de départ/arrivée (fusionnés s'ils sont confondus)
	TArray<FVector2D> Nodes;
	auto AddNode = [&Nodes](const FVector2D& P)
	{
		for (int32 i = 0; i < Nodes.Num(); ++i)
		{
			if (FVector2D::DistSquared(Nodes[i], P) < 100.f * 100.f) { return i; }
		}
		return Nodes.Add(P);
	};
	const int32 StartNode = AddNode(FromProj);
	const int32 EndNode = AddNode(ToProj);

	TArray<TArray<TPair<int32, float>>> Adj;
	const float HalfW = LivreurLayout::RoadWidth() * 0.5f;
	for (int32 i = 0; i < Roads.Num(); ++i)
	{
		const FLivreurRoad& R = *Roads[i];
		TArray<TPair<float, int32>> Points;
		Points.Add({ GpsParam(R.A, R), AddNode(R.A) });
		Points.Add({ GpsParam(R.B, R), AddNode(R.B) });
		for (int32 j = 0; j < Roads.Num(); ++j)
		{
			const FLivreurRoad& O = *Roads[j];
			if (i == j || GpsIsHorizontal(O) == GpsIsHorizontal(R)) { continue; }
			const FVector2D Cross = GpsIsHorizontal(R) ? FVector2D(O.A.X, R.A.Y) : FVector2D(R.A.X, O.A.Y);
			if (FVector2D::Distance(GpsProject(Cross, R), Cross) <= HalfW && FVector2D::Distance(GpsProject(Cross, O), Cross) <= HalfW)
			{
				const FVector2D OnR = GpsProject(Cross, R);
				Points.Add({ GpsParam(OnR, R), AddNode(OnR) });
			}
		}
		if (i == FromRoad) { Points.Add({ GpsParam(FromProj, R), StartNode }); }
		if (i == ToRoad) { Points.Add({ GpsParam(ToProj, R), EndNode }); }
		Points.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
		Adj.SetNum(Nodes.Num());
		for (int32 k = 1; k < Points.Num(); ++k)
		{
			const int32 A = Points[k - 1].Value;
			const int32 B = Points[k].Value;
			if (A == B) { continue; }
			const float D = FVector2D::Distance(Nodes[A], Nodes[B]);
			Adj[A].Add({ B, D });
			Adj[B].Add({ A, D });
		}
	}
	Adj.SetNum(Nodes.Num());

	// Dijkstra (quelques dizaines de noeuds : version simple)
	TArray<float> Dist;
	TArray<int32> Prev;
	TArray<bool> Done;
	Dist.Init(TNumericLimits<float>::Max(), Nodes.Num());
	Prev.Init(INDEX_NONE, Nodes.Num());
	Done.Init(false, Nodes.Num());
	Dist[StartNode] = 0.f;
	for (int32 Iter = 0; Iter < Nodes.Num(); ++Iter)
	{
		int32 U = INDEX_NONE;
		for (int32 i = 0; i < Nodes.Num(); ++i)
		{
			if (!Done[i] && Dist[i] < TNumericLimits<float>::Max() && (U == INDEX_NONE || Dist[i] < Dist[U])) { U = i; }
		}
		if (U == INDEX_NONE || U == EndNode) { break; }
		Done[U] = true;
		for (const TPair<int32, float>& E : Adj[U])
		{
			if (Dist[U] + E.Value < Dist[E.Key])
			{
				Dist[E.Key] = Dist[U] + E.Value;
				Prev[E.Key] = U;
			}
		}
	}

	OutPath.Add(From);
	if (Dist[EndNode] >= TNumericLimits<float>::Max())
	{
		OutPath.Add(To);
		return false;
	}
	TArray<FVector2D> Reverse;
	for (int32 N = EndNode; N != INDEX_NONE; N = Prev[N])
	{
		Reverse.Add(Nodes[N]);
	}
	for (int32 i = Reverse.Num() - 1; i >= 0; --i)
	{
		if (FVector2D::DistSquared(OutPath.Last(), Reverse[i]) > 50.f * 50.f) { OutPath.Add(Reverse[i]); }
	}
	if (FVector2D::DistSquared(OutPath.Last(), To) > 50.f * 50.f) { OutPath.Add(To); }
	return true;
}

LivreurGPS::ETurn LivreurGPS::NextManeuver(const TArray<FVector2D>& Path, float& OutDistanceMeters, float& OutTotalMeters)
{
	OutDistanceMeters = 0.f;
	OutTotalMeters = 0.f;
	for (int32 i = 1; i < Path.Num(); ++i)
	{
		OutTotalMeters += FVector2D::Distance(Path[i - 1], Path[i]) / 100.f;
	}
	if (Path.Num() < 2 || OutTotalMeters < 15.f)
	{
		OutDistanceMeters = OutTotalMeters;
		return ETurn::Arrived;
	}
	float Along = 0.f;
	for (int32 i = 1; i + 1 < Path.Num(); ++i)
	{
		Along += FVector2D::Distance(Path[i - 1], Path[i]) / 100.f;
		const FVector2D D1 = (Path[i] - Path[i - 1]).GetSafeNormal();
		const FVector2D D2 = (Path[i + 1] - Path[i]).GetSafeNormal();
		if (D1.IsNearlyZero() || D2.IsNearlyZero()) { continue; }
		const float Cos = FVector2D::DotProduct(D1, D2);
		if (Cos < 0.82f) // plus de ~35° : c'est un virage
		{
			OutDistanceMeters = Along;
			// Repère Unreal : X devant, Y à droite. Produit vectoriel positif = virage à droite.
			return (D1.X * D2.Y - D1.Y * D2.X) > 0.f ? ETurn::Right : ETurn::Left;
		}
	}
	OutDistanceMeters = OutTotalMeters;
	return ETurn::Straight;
}
