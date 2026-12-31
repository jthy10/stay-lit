# Package.cmd output -> signed installer, ZIP and checksums. Usage: build-release.ps1 -Tag v0.14.0
param([string]$Tag,[string]$Nsis,[string]$Go)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot;$dist="$root\Builds\Dist";$out="$root\Builds\Release-$Tag"
New-Item -ItemType Directory -Force $dist,$out|Out-Null
$number=$Tag.TrimStart('v')
foreach($file in 'Update\main.go','Update\blackwood-cinema.nsi','Config\DefaultGame.ini','PLAY.txt'){if(-not(Select-String -Path "$root\$file" -SimpleMatch $number -Quiet)){throw "$file does not say $number"}}
# Cooking leaves old helper programs in the package. An old updater reinstalls the game forever, so build
# it here and put the current helpers in before anything is packed.
$tools="$root\Builds\Windows\StayLit\Binaries\Win64\Tools"
$env:CGO_ENABLED='0';$env:GO111MODULE='off'
Push-Location $PSScriptRoot;try{& $Go build -trimpath '-ldflags=-s -w -H windowsgui' -o "$root\Tools\StayUpdate.exe" main.go;if($LASTEXITCODE){throw 'Updater build failed'}}finally{Pop-Location}
robocopy "$root\Tools" $tools /E /IS /IT /R:1 /W:2 |Out-Null
if($LASTEXITCODE -ge 8){throw 'Tools copy failed'}
# The program in the root is ours (splash, one start at a time), not Unreal's small starter that cooking puts there.
& "$root\Launcher\build.ps1"|Out-Null
$launcher="$root\Binaries\Launcher\StayLit.exe"
if((Get-Item $launcher).VersionInfo.FileVersion -ne $number){throw "The launcher does not say $number"}
Copy-Item $launcher "$root\Builds\Windows\StayLit.exe" -Force
'PLAY.txt','CREDITS.txt','NOTICES.txt'|%{Copy-Item "$root\$_" "$root\Builds\Windows\$_" -Force}
robocopy "$root\Builds\Windows" $dist /MIR /XF *.pdb Manifest_* /XD Saved /R:1 /W:2 |Out-Null
if($LASTEXITCODE -ge 8){throw 'Distribution copy failed'}
Get-ChildItem "$root\Tools" -File|%{if((Get-FileHash $_.FullName).Hash -ne (Get-FileHash "$dist\StayLit\Binaries\Win64\Tools\$($_.Name)").Hash){throw "$($_.Name) in the package is out of date"}}
if((Get-FileHash $launcher).Hash -ne (Get-FileHash "$dist\StayLit.exe").Hash){throw 'The launcher in the package is out of date'}
$installer="$out\Stay-Lit-Pine-Setup.exe"
& $Nsis /V2 "/DRELEASE_DIR=$out" "/DPACKAGE_DIR=$dist" "$PSScriptRoot\blackwood-cinema.nsi"
if($LASTEXITCODE){throw 'Installer build failed'}
& "$PSScriptRoot\sign.ps1" -File $installer -Tag $Tag
$env:STAYLIT_RELEASE_INSTALLER=$installer;$env:GO111MODULE='off'
Push-Location $PSScriptRoot;try{& $Go test .;if($LASTEXITCODE){throw 'Signature test failed'}}finally{Pop-Location}
$zip="$out\Stay-Lit-Blackridge-Windows.zip"
& "$env:SystemRoot\System32\tar.exe" -a -cf $zip -C $dist .
if($LASTEXITCODE){throw 'ZIP failed'}
& "$PSScriptRoot\sign.ps1" -File $zip -Tag $Tag
$installer,"$installer.sig",$zip,"$zip.sig"|%{(Get-FileHash $_).Hash.ToLowerInvariant()+'  '+(Split-Path $_ -Leaf)}|Set-Content "$out\SHA256SUMS.txt" -Encoding ascii
Get-ChildItem $out|Select-Object Name,Length
