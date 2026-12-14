@echo off
rem solver_adv includes CircleFit.cpp directly, so link nothing else.
call "D:\VisualStudio2026\Community\VC\Auxiliary\Build\vcvars32.bat" >nul 2>&1
if not exist solver_adv_ mkdir solver_adv_
cl /nologo /std:c++17 /O2 /EHsc /W3 /I"%~dp0..\..\..\Assignment\Shared" solver_adv.cpp /Fe:solver_adv.exe /Fo:solver_adv_\
