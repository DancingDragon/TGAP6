-- Solution
workspace "Game"
	startproject "Game"
	architecture "x64"
	objdir "Intermediate"
	configurations { "Debug", "FastDebug","Release" }
	language "C++"
	cppdialect "C++20"
	includedirs {
		"Source/Game",
        "Source/Engine",
        "Source/CommonUtilities",
		"Source/ThirdParty/nlohmann",
        "Source",
		"Intermediate/INTERNAL_Shaders"
	}
	staticruntime "off"
	debugdir "Bin"
	warnings "Extra"
	
	filter {"files:Source/ThirdParty/NoclipDeveloperConsole/noclip.h"}
    	buildoptions {"/w"}

	filter "configurations:Debug"
		runtime "Debug"
		defines { "_ANYDEBUG" }
		targetsuffix "_Debug"
	filter "configurations:FastDebug"
		runtime "Release"
		defines { "_FASTDEBUG", "_ANYDEBUG" }
		targetsuffix "_FastDebug"
	filter "configurations:Release"
		runtime "Release"
		targetsuffix "_Release"


-- Game
project "Game"
	--kind "WindowedApp"
	location "Source/Game/"
	targetdir "Bin"
	files {
		"Source/Game/**.c",
		"Source/Game/**.h",
		"Source/Game/**.cpp",
		"Source/Game/**.hpp",
		"**.rc",
		"Source/Game/**.ico"
	}
	links {
		"CommonUtilities",
		"Engine",
		"ThirdParty",
		"dxgi",
		"dxguid",
		"d3d11",
		"d3dcompiler"
	}

	filter "configurations:Debug"
		kind "ConsoleApp"
		links {
			 "Dependencies/TGAFbx_Debug",
			 "Dependencies/box3dd",
			 "Dependencies/Debug/SoundEngine-FMod"
		}
	filter "configurations:FastDebug"
		kind "ConsoleApp"
		links { 
			"Dependencies/TGAFbx_Release",
			"Dependencies/box3d",
			"Dependencies/Release/SoundEngine-FMod"
		}
	filter "configurations:Release"
		kind "WindowedApp"
		links { 
			"Dependencies/TGAFbx_Release",
			"Dependencies/box3d",
			"Dependencies/Release/SoundEngine-FMod"
		}
		filter "system:windows"
			entrypoint "mainCRTStartup" 

-- Engine
project "Engine"
	kind "StaticLib"
	location "Source/Engine/"
	targetdir "Lib"

	pchheader "Engine.pch.h"
	pchsource "Source/Engine/Engine.pch.cpp"
	files {
		"Source/Engine/**.c",
		"Source/Engine/**.h",
		"Source/Engine/**.inl",
		"Source/Engine/**.cpp",
		"Source/Engine/**.hpp",
		"Source/Engine/**.hlsl",
		"Source/Engine/**.hlsli"
	}


	shadermodel("5.0")

	shaderincludedirs { "Source/Engine/Renderer/Shaders/","Source/Engine/Renderer/Shaders/Lighting" }

   -- HLSL files that don't end with 'Extensions' will be ignored as they will be used as includes
   filter("files:**.hlsl")
     excludefrombuild ("On")
	 --I maybe only want to include internal shaders TODO put them all in a special folder? fix header include dir in that case to all hlsli's
     	shaderheaderfileoutput ("../../Intermediate/INTERNAL_Shaders/INTERNAL_%{file.basename}"..".h")
		shadervariablename("INTERNAL_%{file.basename}".."_ByteCode")
		--shaderobjectfileoutput ("../../Bin/Shaders/%{file.basename}"..".cso")
		shaderobjectfileoutput ("") -- DONT create a cso pls!
 
   filter("files:**_PS.hlsl")
     excludefrombuild ("Off")
     shadertype("Pixel")

	filter("files:**_GS.hlsl")
		excludefrombuild ("Off")
     	shadertype("Geometry")
 
   filter("files:**_VS.hlsl")
      excludefrombuild ("Off")
      shadertype("Vertex")
 
 
   -- Warnings as errors
   shaderoptions({"/WX"})

-- ThirdParty
project "ThirdParty"
	kind "StaticLib"
	location "Source/ThirdParty/"
	targetdir "Lib"
	warnings "Off"
	files {
		"Source/ThirdParty/**.c",
		"Source/ThirdParty/**.h",
		"Source/ThirdParty/**.cpp",
		"Source/ThirdParty/**.hpp"
	}


-- CommonUtilities
project "CommonUtilities"
	kind "StaticLib"
	location "Source/CommonUtilities/"
	targetdir "Lib"
	pchheader "CommonUtilities.pch.h"
	pchsource "Source/CommonUtilities/CommonUtilities.pch.cpp"
	files {
		"Source/CommonUtilities/**.c",
		"Source/CommonUtilities/**.h",
		"Source/CommonUtilities/**.cpp",
		"Source/CommonUtilities/**.hpp"
	}


