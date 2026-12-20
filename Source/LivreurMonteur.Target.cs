using UnrealBuildTool;
using System.Collections.Generic;

public class LivreurMonteurTarget : TargetRules
{
	public LivreurMonteurTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("LivreurMonteur");
	}
}
