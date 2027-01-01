# Package.cmd output -> signed installer, signed ZIP, the signed list the updater reads, and checksums. Usage: build-release.ps1 -Tag v0.14.0
# In two steps, so that exactly what was tried is signed: -Only ends with the finished folder Builds\Dist, -Sign goes on from it and stops if a byte has changed.
param([string]$Tag,[string]$Nsis,[string]$Go,[switch]$Only,[switch]$Sign,[int]$MostMB=2100)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot;$dist="$root\Builds\Dist";$out="$root\Builds\Release-$Tag"
New-Item -ItemType Directory -Force $dist,$out|Out-Null
$number=$Tag.TrimStart('v')
foreach($file in 'Update\main.go','Update\blackwood-cinema.nsi','Config\DefaultGame.ini','PLAY.txt'){if(-not(Select-String -Path "$root\$file" -SimpleMatch $number -Quiet)){throw "$file does not say $number"}}
function Sums{Get-ChildItem $dist -Recurse -File -Force|Sort-Object FullName|%{(Get-FileHash -LiteralPath $_.FullName).Hash+' '+$_.FullName.Substring($dist.Length+1)}}
if(-not $Sign){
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
# A viewer for graphics dumps that the engine adds for developers. Vulkan, the D3D12 debug layer, DirectML and onnxruntime stay in, as in every release before: the engine looks for onnxruntime at each start and writes an error when it is not there.
if(Test-Path "$dist\Engine\Extras"){Remove-Item "$dist\Engine\Extras" -Recurse -Force}
foreach($must in 'StayLit.exe','StayLit\Binaries\Win64\StayLit.exe','StayLit\Binaries\Win64\Tools\StayUpdate.exe','StayLit\Content\Paks\StayLit-Windows.pak','StayLit\Content\Paks\StayLit-Windows.ucas','StayLit\Content\Paks\StayLit-Windows.utoc','StayLit\Content\Paks\global.ucas'){if(-not(Test-Path "$dist\$must")){throw "$must is missing"}}
if(Get-ChildItem $dist -Recurse -Force|?{$_.Name -match '^(Saved|\.update|next_.*)$' -or $_.Extension -in '.pdb','.lib','.exp'}){throw 'Something in the package does not belong to a release'}
Get-ChildItem "$root\Tools" -File|%{if((Get-FileHash $_.FullName).Hash -ne (Get-FileHash "$dist\StayLit\Binaries\Win64\Tools\$($_.Name)").Hash){throw "$($_.Name) in the package is out of date"}}
if((Get-FileHash $launcher).Hash -ne (Get-FileHash "$dist\StayLit.exe").Hash){throw 'The launcher in the package is out of date'}
if((& "$dist\StayLit\Binaries\Win64\Tools\StayUpdate.exe" -version|Out-String).Trim() -ne $Tag){throw 'The updater does not know its own number'}
Sums|Set-Content "$root\Builds\Dist-$Tag.txt" -Encoding utf8
if($Only){'PACKED, not signed';return}
}elseif(Compare-Object @(Get-Content "$root\Builds\Dist-$Tag.txt" -Encoding utf8) @(Sums)){throw 'Builds\Dist is not what was packed and tried'}
$all=Get-ChildItem $dist -Recurse -File -Force
$installer="$out\Stay-Lit-Pine-Setup.exe"
$need=[int](($all|Measure-Object Length -Sum).Sum/1KB)+300000   # room the installer asks for before it touches anything
& $Nsis /V2 "/DRELEASE_DIR=$out" "/DPACKAGE_DIR=$dist" "/DNEED_KB=$need" "/DSIZE_KB=$($need-300000)" "$PSScriptRoot\blackwood-cinema.nsi"
if($LASTEXITCODE){throw 'Installer build failed'}
& "$PSScriptRoot\sign.ps1" -File $installer -Tag $Tag
$zip="$out\Stay-Lit-Blackridge-Windows.zip"
$env:CGO_ENABLED='0';$env:GO111MODULE='off';Push-Location $PSScriptRoot;try{& $Go run pack/pack.go $dist $zip}finally{Pop-Location}
if($LASTEXITCODE){throw 'ZIP failed'}
& "$PSScriptRoot\sign.ps1" -File $zip -Tag $Tag
# The list: every part to load and every file in it, with size and hash. Signed like the rest; the updater since v0.33.0 starts from it.
$parts=@(@{name=(Split-Path $zip -Leaf);size=(Get-Item $zip).Length;sha256=(Get-FileHash $zip).Hash.ToLowerInvariant()})
$files=@($all|%{[ordered]@{path=$_.FullName.Substring($dist.Length+1).Replace('\','/');size=$_.Length;sha256=(Get-FileHash -LiteralPath $_.FullName).Hash.ToLowerInvariant();part=0}})
$list="$out\Stay-Lit-Update.json";[IO.File]::WriteAllText($list,([ordered]@{format=1;version=$Tag;parts=$parts;files=$files}|ConvertTo-Json -Depth 4 -Compress))
& "$PSScriptRoot\sign.ps1" -File $list -Tag $Tag
foreach($f in $installer,$zip){if((Get-Item $f).Length -gt $MostMB*1e6){throw "$(Split-Path $f -Leaf) is over $MostMB MB: GitHub and the updater of v0.32.2 end at 2147"}}
$env:STAYLIT_RELEASE_DIR=$out;$env:GO111MODULE='off'
Push-Location $PSScriptRoot;try{& $Go test -count=1 .;if($LASTEXITCODE){throw 'Release test failed'}}finally{Pop-Location;$env:STAYLIT_RELEASE_DIR=''}
$installer,"$installer.sig",$zip,"$zip.sig",$list,"$list.sig"|%{(Get-FileHash $_).Hash.ToLowerInvariant()+'  '+(Split-Path $_ -Leaf)}|Set-Content "$out\SHA256SUMS.txt" -Encoding ascii
Get-ChildItem $out|Select-Object Name,Length
