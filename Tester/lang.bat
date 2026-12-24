@echo off
rem Bygger prøven som lar bygder gå i mange år
setlocal
cd /d "%~dp0.."
if not exist Saved\Test\lang mkdir Saved\Test\lang
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /std:c++20 /O2 /W4 /EHsc /utf-8 /FoSaved\Test\lang\ /FeSaved\Test\lang\lang_test.exe Tester\lang_test.cpp Source\Gardsspill\Kjerne\*.cpp || exit /b 1
chcp 65001 >nul
if "%1"=="bygg" exit /b 0
Saved\Test\lang\lang_test.exe
