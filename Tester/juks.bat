@echo off
rem Bygger og kjører prøven av utviklerverktøyets endringer
setlocal
cd /d "%~dp0.."
if not exist Saved\Test\juks mkdir Saved\Test\juks
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /std:c++20 /O2 /W4 /EHsc /utf-8 /FoSaved\Test\juks\ /FeSaved\Test\juks\juks_test.exe Tester\juks_test.cpp Source\Gardsspill\Kjerne\*.cpp || exit /b 1
chcp 65001 >nul
if "%1"=="bygg" exit /b 0
Saved\Test\juks\juks_test.exe
