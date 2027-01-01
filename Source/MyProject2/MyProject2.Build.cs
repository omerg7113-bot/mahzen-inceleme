// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;

public class MyProject2 : ModuleRules
{
	public MyProject2(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// 24.12: dosyalar tek tek derlenir. Birden cok .cpp ayni adli yardimci islev tasiyor (Yumusat, StrOku, YumusakAdim);
		// UBT bunlari ayni gruba koyunca "zaten bir govdesi var" hatasi veriyordu.
		bUseUnity = false;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "AIModule", "UMG", "NavigationSystem", "DeveloperSettings" });

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "OnlineSubsystem", "OnlineSubsystemUtils", "CoreOnline", "AudioCaptureCore", "Niagara" });

		// Mikrofon seviyesi ölçümü (SHUT UP sistemi): Windows yakalama arka ucu.
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PrivateDependencyModuleNames.Add("AudioCaptureWasapi");
		}

		// Steam yalnız paketli oyunda (Game/Client/Server) yüklenir; editörde plugin kapalı
		// (uproject TargetAllowList), böylece PIE'nin 127.0.0.1 akışı bozulmaz.
		if (Target.Type != TargetType.Editor)
		{
			DynamicallyLoadedModuleNames.Add("OnlineSubsystemSteam");
		}
	}
}
