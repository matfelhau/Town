@echo off
rem Bygger og kjører ytelsesprøven av reglene. Valg: kort eller krav, se Tester\ytelse_test.cpp
setlocal
cd /d "%~dp0.."
if not exist Saved\Test\ytelse mkdir Saved\Test\ytelse
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /std:c++20 /O2 /W4 /EHsc /utf-8 /FoSaved\Test\ytelse\ /FeSaved\Test\ytelse\ytelse_test.exe Tester\ytelse_test.cpp Source\Gardsspill\Kjerne\*.cpp || exit /b 1
chcp 65001 >nul
Saved\Test\ytelse\ytelse_test.exe %1
