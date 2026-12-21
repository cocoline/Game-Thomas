using UnrealBuildTool;

public class LivreurMonteur : ModuleRules
{
	public LivreurMonteur(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Les sources sont à plat dans ce dossier : on l'ajoute explicitement aux chemins d'inclusion.
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"Slate",
			"SlateCore",
			"NetCore",
			"OnlineSubsystem",
			"OnlineSubsystemUtils",
			// Génération à l'exécution des formes "low poly" (sphère, cylindre et cône à facettes)
			"MeshDescription",
			"StaticMeshDescription"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "EngineSettings", "Sockets" });
	}
}
