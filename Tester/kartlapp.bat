@echo off
rem Bygger og kjører prøven av kartlappen
setlocal
cd /d "%~dp0.."
if not exist Saved\Test\kartlapp mkdir Saved\Test\kartlapp
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /std:c++20 /O2 /W4 /EHsc /utf-8 /FoSaved\Test\kartlapp\ /FeSaved\Test\kartlapp\kartlapp_test.exe Tester\kartlapp_test.cpp Source\Gardsspill\Kjerne\*.cpp || exit /b 1
chcp 65001 >nul
if "%1"=="bygg" exit /b 0
Saved\Test\kartlapp\kartlapp_test.exe
