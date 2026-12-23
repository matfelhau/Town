@echo off
rem Bygger og kjører prøvene av lyden. Med en mappe som argument legges lydene der som WAV, så de kan høres
setlocal
cd /d "%~dp0.."
if not exist Saved\Test\lyd mkdir Saved\Test\lyd
if not "%~1"=="" if not exist "%~1" mkdir "%~1"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /std:c++20 /O2 /W4 /EHsc /utf-8 /FoSaved\Test\lyd\ /FeSaved\Test\lyd\lyd_test.exe Tester\lyd_test.cpp Source\Gardsspill\Kjerne\Klang.cpp Source\Gardsspill\Kjerne\Bygd.cpp || exit /b 1
chcp 65001 >nul
Saved\Test\lyd\lyd_test.exe %1
