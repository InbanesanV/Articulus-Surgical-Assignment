@echo off
rem usage: build.bat <probe-name>   (run from the probes folder; needs vcvars32 for the v145 toolset)
call "D:\VisualStudio2026\Community\VC\Auxiliary\Build\vcvars32.bat" >nul 2>&1
set SH=%~dp0..\..\..\Assignment\Shared
if not exist %1_ mkdir %1_
cl /nologo /std:c++17 /O2 /EHsc /W3 /I"%SH%" %1.cpp "%SH%\Grid.cpp" "%SH%\CircleRasterizer.cpp" "%SH%\CircleFit.cpp" /Fe:%1.exe /Fo:%1_\
