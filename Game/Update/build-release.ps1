# Package.cmd output -> signed installer, ZIP and checksums. Usage: build-release.ps1 -Tag v0.14.0
param([string]$Tag,[string]$Nsis,[string]$Go)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot;$dist="$root\Builds\Dist";$out="$root\Builds\Release-$Tag"
New-Item -ItemType Directory -Force $dist,$out|Out-Null
robocopy "$root\Builds\Windows" $dist /MIR /XF *.pdb Manifest_* /XD Saved /R:1 /W:2 |Out-Null
if($LASTEXITCODE -ge 8){throw 'Distribution copy failed'}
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
