@echo off

set TIMESTAMP=%DATE:~0,4%-%DATE:~5,2%-%DATE:~8,2%_%TIME:~0,2%-%TIME:~3,2%-%TIME:~6,2%

rem "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" Game.slnx /t:Build /p:Configuration=Release

set OUTDIR=../Build_%TIMESTAMP%

@MD "%OUTDIR%"

robocopy "Bin" "%OUTDIR%/Bin" /S /XF "*.idb" "*.lib" "*.pdb" "imgui.ini" "*.txt"
robocopy "Source/Engine/Renderer/Shaders" "%OUTDIR%/Bin/Shaders" /S
robocopy "Content" "%OUTDIR%/Content" "*.json" "*.dds" "*.fbx" "*.mesh" "*.anim" "*.bank" /S

pause