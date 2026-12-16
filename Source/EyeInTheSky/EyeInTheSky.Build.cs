// EYE IN THE SKY - dipendenze del modulo di gioco
using UnrealBuildTool;

public class EyeInTheSky : ModuleRules
{
	public EyeInTheSky(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
			"AIModule", "GameplayTasks", "NavigationSystem", "PhysicsCore",
			"UMG", "Slate", "SlateCore", "Niagara", "ProceduralMeshComponent", "MediaAssets", "Media", "AudioMixer", "Sockets", "Networking"
		});

		// Moduli del gioco (vedi ARCHITETTURA.md):
		//   Core      - personaggio, game mode, input
		//   Combat    - FPS + 3 poteri, nemici, IA
		//   Flight    - nave, volo spaziale
		//   World     - pianeti procedurali, stelle, cattedrali, ballerini
		//   Transition- abbordaggio / atterraggio  (futuro)
		//   Roguelite - permadeath + Discount      (futuro)
		PublicIncludePaths.Add(ModuleDirectory);
	}
}
