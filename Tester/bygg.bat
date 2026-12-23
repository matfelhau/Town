@echo off
rem Bygger og kjører testene av reglene. Med tallet 1 eller 2 legges en kjent feil inn, og da SKAL testen feile
setlocal
cd /d "%~dp0.."
set F=%1
if "%F%"=="" set F=0
if not exist Saved\Test\%F% mkdir Saved\Test\%F%
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /std:c++20 /O2 /W4 /EHsc /utf-8 /DGARD_FEIL=%F% /FoSaved\Test\%F%\ /FeSaved\Test\%F%\folk_test.exe Tester\folk_test.cpp Source\Gardsspill\Kjerne\Bygd.cpp || exit /b 1
chcp 65001 >nul
Saved\Test\%F%\folk_test.exe
