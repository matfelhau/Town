# Kompilerer Kjerne/*.cpp med MSVC og de samme kravene som Unreal, uten Unreal, lenker og kjører én regelprøve med hele Kjerne, og så skjermfilene mot den uekte motoren i Tester/uekte/.
# Hva den ikke kan finne, står i Dokumenter/Uekte-unreal.md.
# Fanger kode som er grønn på Linux, men som stopper byggingen på PC-en. Kjør: powershell -ExecutionPolicy Bypass -File Tester\unreal.ps1
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { Write-Host 'Fant ikke Visual Studio med C++.'; exit 1 }

# Flaggene er lest av det Unreal 5.9 selv brukte på en av disse filene, med MSVC 14.44. Se etter på nytt når Unreal byttes ut
$flagg = '/nologo /TP /c /MP /std:c++20 /permissive- /GR- /EHsc /MD /utf-8 /bigobj /fp:precise /Zp8 /Od',
	'/Zc:strictStrings- /Zc:__cplusplus /Zc:inline /Zc:preprocessor /diagnostics:caret',
	'/W4 /WX /external:anglebrackets /external:W0',
	'/we4191 /we4456 /we4458 /we4459 /we4668', # blant dem et lokalt navn som skjuler et annet, et medlem eller noe globalt
	'/we4800'                                          # et tall eller en peker som blir bool uten sammenligning. Av ved /W4, men Unreal slår den på
# Disse er av i Unreal, eller bare advarsler der. 4702, kode som aldri nås, er vår egen: 14.44 melder den for en løkke som alltid ender med break, men Unreal bygger den samme koden
$av = 4702, 4063, 4100, 4121, 4127, 4180, 4189, 4200, 4201, 4217, 4244, 4245, 4251, 4267, 4275, 4291, 4305, 4307, 4315, 4316, 4324, 4345, 4347, 4351, 4355, 4366, 4373, 4389, 4457, 4464, 4482, 4505, 4511, 4512, 4514, 4577,
	4592, 4599, 4605, 4623, 4625, 4626, 4640, 4699, 4710, 4711, 4714, 4746, 4748, 4768, 4799, 4819, 4828, 4838, 4868, 4917, 4946, 4984, 5054, 5105
$flagg += $av | ForEach-Object { "/wd$_" }
# Unreal på PC-en bruker 14.44. Nyere utgaver svarer ikke likt, så bruk den når den finnes
$ver = if (Test-Path "$vs\VC\Tools\MSVC\14.44*") { ' -vcvars_ver=14.44' } else { '' }
$ut = Join-Path ([IO.Path]::GetTempPath()) "gard-unreal-$PID"
New-Item -ItemType Directory $ut | Out-Null
$bat = Join-Path $ut 'bygg.bat'
function Kjor($hva) { Set-Content $bat "@call `"$vs\VC\Auxiliary\Build\vcvars64.bat`"$ver >nul && $hva" -Encoding ascii; & cmd /c $bat }
function Kompiler($filer, $til = $ut) { Kjor "cl $($flagg -join ' ') `"/Fo$til\\`" $filer" }
# Lenker alle objektene i mappen til ett program. Hele Kjerne er med, så et navn ingen har laget, stopper her og ikke først i Unreal
$abi = '/nologo /TP /c /std:c++20 /permissive- /EHsc /MD /utf-8 /bigobj /Zp8 /Od' # prøvene er ikke skrevet for advarslene over
function Lenk($prove, $mappe, $program)
{
	$liste = "$program.rsp"; Set-Content $liste (Get-ChildItem $mappe -Filter *.obj | ForEach-Object { "`"$($_.FullName)`"" }) -Encoding ascii
	Kjor "cl $abi `"/Fo$program.obj`" `"$prove`" && link /nologo `"/OUT:$program`" `"$program.obj`" `"@$liste`""
}
try
{
	Kjor 'call echo MSVC %%VCToolsVersion%%'
	if ($LASTEXITCODE) { Write-Host 'Fikk ikke startet MSVC.'; exit 1 }
	# Først to feil som skal oppdages, så vi vet at advarslene er på
	$feil = @{
		C4458 = 'struct A { int tall = 0; int F() { int tall = 1; return tall; } }; int G() { A a; return a.F(); }'
		C4800 = 'struct A { int tall = 0; }; const A* Finn(int id); bool G() { const bool her = Finn(1); return her; }'
	}
	foreach ($nr in $feil.Keys)
	{
		$fil = Join-Path $ut "$nr.cpp"; Set-Content $fil $feil[$nr] -Encoding ascii
		$svar = (Kompiler "`"$fil`"") -join "`n"
		if (-not $LASTEXITCODE -or $svar -notmatch "error $nr") { Write-Host "Prøven oppdaget ikke $nr. Svaret var:`n$svar"; exit 1 }
	}
	# En funksjon meldt inne i en annen: MSVC leter utenfor navnerommet. Den kompilerer, men skal ikke la seg lenke
	$lenkfeil = Join-Path $ut 'lenkfeil'; New-Item -ItemType Directory $lenkfeil | Out-Null
	Set-Content "$ut\lager.cpp" 'namespace gard { int Ved() { return 1; } }' -Encoding ascii
	Set-Content "$ut\bruker.cpp" 'namespace gard { int Raad() { int Ved(); return Ved(); } } int main() { return gard::Raad(); }' -Encoding ascii
	Kompiler "`"$ut\lager.cpp`"" $lenkfeil
	$svar = (Lenk "$ut\bruker.cpp" $lenkfeil "$ut\lenkfeil.exe") -join "`n"
	if (-not $LASTEXITCODE -or $svar -notmatch 'LNK2019') { Write-Host "Prøven oppdaget ikke LNK2019. Svaret var:`n$svar"; exit 1 }

	$kjerne = Join-Path $ut 'kjerne'; New-Item -ItemType Directory $kjerne | Out-Null
	Kompiler 'Source\Gardsspill\Kjerne\*.cpp' $kjerne
	$galt = $LASTEXITCODE -ne 0
	if (-not $galt)
	{
		Lenk 'Tester\sanne_meldinger_test.cpp' $kjerne "$ut\regler.exe"
		if ($LASTEXITCODE) { Write-Host 'Kjerne kompilerer, men lar seg ikke lenke. Det stopper også i Unreal.'; $galt = $true }
		else { & "$ut\regler.exe"; if ($LASTEXITCODE) { Write-Host 'sanne_meldinger_test feiler når den er bygget med MSVC.'; $galt = $true } }
	}

	# Skjermfilene. Overskriftene til Unreal er våre egne etterligninger, og de regnes som eksterne
	$uekte = Join-Path $ut 'uekte'
	$filer = node Tester/uekte.js $uekte
	if ($LASTEXITCODE) { Write-Host 'Tester/uekte.js fant feil i overskriftene. Se over.'; exit 1 }
	$flagg += "/external:I `"$uekte`"", '/ISource\Gardsspill'
	foreach ($nr in 0..8) # 0 er riktig kode. Resten er feil som skal oppdages
	{
		$svar = (Kompiler "/DFEIL=$nr Tester\uekte\feil.cpp") -join "`n"
		if (($LASTEXITCODE -ne 0) -ne ($nr -gt 0)) { Write-Host "Tester/uekte/feil.cpp med FEIL=$nr ga ikke det den skulle. Svaret var:`n$svar"; exit 1 }
	}
	Kompiler ($filer -join ' ')
	if ($galt -or $LASTEXITCODE) { Write-Host 'Dette stopper trolig byggingen i Unreal. Se feilene over.'; exit 1 }
}
finally { Remove-Item -Recurse -Force $ut }
Write-Host 'Kjerne og skjermfilene bygger med MSVC og kravene til Unreal, Kjerne lar seg lenke, og alle de innlagte feilene ble oppdaget. Skjermen må fortsatt bygges og prøves i Unreal.'
