// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;
using System;
using System.IO;
using System.Linq;

public class SoulGame : ModuleRules
{
	public SoulGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Niagara", "GameplayAbilities", "GameplayTasks", "GameplayTags", "ReplicationGraph", "UMG", "CommonUI", "LoadingScreen", "CommonUIExtension", "DeveloperSettings" });
		PrivateDependencyModuleNames.AddRange(new string[] {"AdvancedSessions", "OnlineSubsystem", "CommonUIExtension", "RenderCore"});
		
		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
		SetupSteamRuntimeDependenciesForWindows();
	}

	private void SetupSteamRuntimeDependenciesForWindows()
	{
		if (Target.Platform != UnrealTargetPlatform.Win64 || Target.Type == TargetType.Editor)
		{
			return;
		}

		string steamProductName = GetSteamProductName(Target);
		string projectDir = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", ".."));
		string steamRuntimeDir = Path.Combine(projectDir, "Intermediate", "SteamRuntime", Target.Name);
		Directory.CreateDirectory(steamRuntimeDir);

		string steamAppIdSource = Path.Combine(steamRuntimeDir, "steam_appid.txt");
		File.WriteAllText(steamAppIdSource, steamProductName);
		RuntimeDependencies.Add("$(TargetOutputDir)/steam_appid.txt", steamAppIdSource, StagedFileType.NonUFS);

		if (Target.Type != TargetType.Server)
		{
			return;
		}

		string engineDir = Path.GetFullPath(Target.RelativeEnginePath);
		string steamApiRoot = Path.Combine(engineDir, "Binaries", "ThirdParty", "Steamworks");
		RuntimeDependencies.Add(
			"$(TargetOutputDir)/steam_api64.dll",
			FindRequiredFile(new[] { steamApiRoot }, "steam_api64.dll"),
			StagedFileType.NonUFS);

		string[] steamRoots = new[]
		{
			Environment.GetEnvironmentVariable("STEAM_DIR"),
			Environment.GetEnvironmentVariable("SteamPath"),
			Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86), "Steam"),
			Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles), "Steam")
		};

		foreach (string steamDll in new[] { "steamclient64.dll", "tier0_s64.dll", "vstdlib_s64.dll" })
		{
			RuntimeDependencies.Add(
				"$(TargetOutputDir)/" + steamDll,
				FindRequiredFile(steamRoots, steamDll),
				StagedFileType.NonUFS);
		}
	}

	private static string GetSteamProductName(ReadOnlyTargetRules Target)
	{
		const string definitionPrefix = "UE_PROJECT_STEAMPRODUCTNAME=";
		string definition = Target.GlobalDefinitions.FirstOrDefault(value => value.StartsWith(definitionPrefix, StringComparison.Ordinal));
		if (definition == null)
		{
			throw new BuildException("Missing UE_PROJECT_STEAMPRODUCTNAME in target GlobalDefinitions.");
		}

		return definition.Substring(definitionPrefix.Length).Trim('"');
	}

	private static string FindRequiredFile(string[] roots, string fileName)
	{
		foreach (string root in roots.Where(value => !String.IsNullOrWhiteSpace(value)).Distinct())
		{
			if (!Directory.Exists(root))
			{
				continue;
			}

			string directPath = Path.Combine(root, fileName);
			if (File.Exists(directPath))
			{
				return directPath;
			}

			string foundPath = Directory.EnumerateFiles(root, fileName, SearchOption.AllDirectories).FirstOrDefault();
			if (foundPath != null)
			{
				return foundPath;
			}
		}

		throw new BuildException($"Unable to find {fileName}. Install Steam in the default location or set STEAM_DIR to the Steam install directory.");
	}
}
