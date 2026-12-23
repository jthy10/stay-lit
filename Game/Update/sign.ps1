param([string]$Installer,[string]$Tag)
$ErrorActionPreference='Stop'
$p=[Security.Cryptography.CspParameters]::new(24)
$p.KeyContainerName='StayLit-Release-v1'
$p.Flags=[Security.Cryptography.CspProviderFlags]::UseExistingKey
$r=[Security.Cryptography.RSACryptoServiceProvider]::new($p)
try{
 if([Convert]::ToBase64String($r.ExportParameters($false).Modulus) -cne (Get-Content "$PSScriptRoot/modulus.txt" -Raw).Trim()){throw "Wrong update key"}
 $hash=(Get-FileHash -LiteralPath $Installer).Hash.ToLowerInvariant()
 $msg=[Text.Encoding]::ASCII.GetBytes("$Tag $hash Stay-Lit-Pine-Setup.exe")
 $sig=$r.SignData($msg,'SHA256')
 if(!$r.VerifyData($msg,'SHA256',$sig)){throw "Signature failed"}
 [IO.File]::WriteAllBytes((Resolve-Path $Installer).Path+'.sig',$sig)
}finally{$r.Dispose()}
