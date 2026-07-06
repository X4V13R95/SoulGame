// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;
using System.Collections.Generic;

public class SoulGameClientTarget : TargetRules
{
	public SoulGameClientTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Client;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		const string steamProductName = "480";

		ExtraModuleNames.AddRange( new string[] { "SoulGame", "LoadingScreen", "TimedSubtitles" } );
		
		GlobalDefinitions.Add($"UE_PROJECT_STEAMPRODUCTNAME=\"{steamProductName}\"");
		GlobalDefinitions.Add("UE_PROJECT_STEAMGAMEDIR=\"SoulGame\"");
		GlobalDefinitions.Add("UE_PROJECT_STEAMGAMEDESC=\"SoulGame Dedicated Server\"");
		
		PreBuildSteps.Add(
			@"python ""$(ProjectDir)\Scripts\UpdateBuildId.py"""
		);
	}
	
}
