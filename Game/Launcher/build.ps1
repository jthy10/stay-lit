# Builds the game's starter (splash, single start) into Binaries\Launcher\StayLit.exe. Usage: build.ps1 [-Vc <MSVC folder>] [-Kit <Windows Kits\10>]
param([string]$Vc='D:\VSBuildTools\VC\Tools\MSVC\14.44.35207',[string]$Kit="${env:ProgramFiles(x86)}\Windows Kits\10",[string]$Sdk='10.0.26100.0')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot;$out="$root\Binaries\Launcher";$tmp="$root\Intermediate\Launcher";New-Item -ItemType Directory -Force $out,$tmp|Out-Null
$v=(Select-String "$root\Config\DefaultGame.ini" -Pattern '^ProjectVersion=(\d+)\.(\d+)\.(\d+)').Matches[0].Groups
$t="$($v[1]).$($v[2]).$($v[3])";[IO.File]::WriteAllText("$tmp\version.h","#define LIT_VERSION `"$t`"`n#define LIT_VERSION_W L`"$t`"`n#define LIT_VERSION_N $($v[1]),$($v[2]),$($v[3]),0`n")
$inc="$Vc\include","$Kit\Include\$Sdk\ucrt","$Kit\Include\$Sdk\um","$Kit\Include\$Sdk\shared",$tmp|%{'/I',$_}
$lib="$Vc\lib\x64","$Kit\Lib\$Sdk\ucrt\x64","$Kit\Lib\$Sdk\um\x64"|%{"/LIBPATH:$_"}
Push-Location $PSScriptRoot;try{
 & "$Kit\bin\$Sdk\x64\rc.exe" /nologo /x $inc "/fo$tmp\launcher.res" launcher.rc;if($LASTEXITCODE){throw 'Launcher resources failed'}
 & "$Vc\bin\Hostx64\x64\cl.exe" /nologo /std:c++17 /O2 /MT /W3 /EHsc /utf-8 /GS /guard:cf $inc "/Fo$tmp\launcher.obj" launcher.cpp "$tmp\launcher.res" /link /nologo /SUBSYSTEM:WINDOWS /MACHINE:X64 /guard:cf /MANIFEST:NO "/OUT:$out\StayLit.exe" $lib kernel32.lib user32.lib gdi32.lib gdiplus.lib shell32.lib ole32.lib advapi32.lib
 if($LASTEXITCODE){throw 'Launcher build failed'}
}finally{Pop-Location}
Get-Item "$out\StayLit.exe"|Select-Object FullName,Length
