@echo off
if not exist Bin mkdir Bin
copy Dependencies\dll\* Bin\
call Premake\premake5 vs2026
pause