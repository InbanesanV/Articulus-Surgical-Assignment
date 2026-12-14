@echo off
call "D:\VisualStudio2026\Community\VC\Auxiliary\Build\vcvars32.bat" >nul
set SH=D:\Projects\Articulus Surgical Assignment\Assignment\Shared
cl /nologo /std:c++17 /O2 /EHsc /W3 /I"%SH%" %1.cpp "%SH%\Grid.cpp" "%SH%\CircleRasterizer.cpp" "%SH%\CircleFit.cpp" /Fe:%1.exe /Fo:%1_\ 2>&1
