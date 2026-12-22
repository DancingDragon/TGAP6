@echo off

set OUTDIR=StableBin

@RD /S /Q "%OUTDIR%"
md StableBin

robocopy "Bin" "%OUTDIR%" /S /XF "*.idb" "*.lib" "*.pdb" "imgui.ini" "config.txt"
robocopy "Source/Engine/Renderer/Shaders" "%OUTDIR%/Shaders" /S
