@echo off
rem Bygger og kjører én regelprøve, for eksempel: en.bat vinter. Et tall til slutt legger inn en kjent feil, og da SKAL folk feile
setlocal
cd /d "%~dp0.."
set F=%2
if "%F%"=="" set F=0
set M=Saved\Test\%1_%F%
if not exist %M% mkdir %M%
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
chcp 65001 >nul
cl /nologo /std:c++20 /O2 /W4 /EHsc /utf-8 /DGARD_FEIL=%F% /Fo%M%\ /Fe%M%\%1_test.exe Tester\%1_test.cpp Source\Gardsspill\Kjerne\*.cpp >%M%\bygg.log 2>&1 || (type %M%\bygg.log & exit /b 2)
%M%\%1_test.exe
