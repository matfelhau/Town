# Kompilerer Kjerne/*.cpp med MSVC og de samme kravene som Unreal, uten Unreal. Bygger ikke noe program.
# Fanger kode som er grønn på Linux, men som stopper byggingen på PC-en. Kjør: powershell -ExecutionPolicy Bypass -File Tester\unreal.ps1
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { Write-Host 'Fant ikke Visual Studio med C++.'; exit 1 }

$flagg = @(
	'/nologo', '/c', '/MP', '/std:c++20', '/utf-8', '/permissive-', '/Zc:__cplusplus', '/Zc:strictStrings-', '/O2',
	'/GR-', '/D_HAS_EXCEPTIONS=0',             # Unreal bygger spillkode uten unntak og RTTI
	'/W4', '/WX',                              # alle advarsler på nivå 4 er feil
	'/we4456', '/we4457', '/we4458', '/we4459', # et lokalt navn som skjuler et annet, en parameter, et medlem eller noe globalt
	'/we4800'                                  # et tall eller en peker som blir bool uten sammenligning. Av fra før, også på nivå 4
)
$ut = Join-Path ([IO.Path]::GetTempPath()) "gard-unreal-$PID"
New-Item -ItemType Directory $ut | Out-Null
try
{
	$linje = "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul && cl $($flagg -join ' ') `"/Fo$ut\\`" Source\Gardsspill\Kjerne\*.cpp"
	$bat = Join-Path $ut 'bygg.bat'
	Set-Content $bat "@$linje" -Encoding ascii
	& cmd /c $bat
	$status = $LASTEXITCODE
}
finally { Remove-Item -Recurse -Force $ut }
if ($status) { Write-Host 'Dette stopper trolig byggingen i Unreal. Se feilene over.'; exit 1 }
Write-Host 'Kjerne bygger med MSVC og advarslene til Unreal.'
