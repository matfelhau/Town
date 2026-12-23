# Kompilerer Kjerne/*.cpp med MSVC og de samme kravene som Unreal, uten Unreal. Bygger ikke noe program.
# Fanger kode som er grønn på Linux, men som stopper byggingen på PC-en. Kjør: powershell -ExecutionPolicy Bypass -File Tester\unreal.ps1
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { Write-Host 'Fant ikke Visual Studio med C++.'; exit 1 }

# Flaggene er lest av det Unreal 5.9 selv brukte på en av disse filene, med MSVC 14.44. Se etter på nytt når Unreal byttes ut
$flagg = '/nologo /TP /c /MP /std:c++20 /permissive- /GR- /EHsc /MD /utf-8 /bigobj /fp:precise /Zp8 /Od',
	'/Zc:strictStrings- /Zc:__cplusplus /Zc:inline /Zc:preprocessor /diagnostics:caret',
	'/W4 /WX /external:anglebrackets /external:W0',
	'/we4191 /we4456 /we4458 /we4459 /we4668 /we4702', # blant dem et lokalt navn som skjuler et annet, et medlem eller noe globalt
	'/we4800'                                          # et tall eller en peker som blir bool uten sammenligning. Av ved /W4, men Unreal slår den på
# Disse er av i Unreal, eller bare advarsler der
$av = 4063, 4100, 4121, 4127, 4180, 4189, 4200, 4201, 4217, 4244, 4245, 4251, 4267, 4275, 4291, 4305, 4307, 4315, 4316, 4324, 4345, 4347, 4351, 4355, 4366, 4373, 4389, 4457, 4464, 4482, 4505, 4511, 4512, 4514, 4577,
	4592, 4599, 4605, 4623, 4625, 4626, 4640, 4699, 4710, 4711, 4714, 4746, 4748, 4768, 4799, 4819, 4828, 4838, 4868, 4917, 4946, 4984, 5054, 5105
$flagg += $av | ForEach-Object { "/wd$_" }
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
