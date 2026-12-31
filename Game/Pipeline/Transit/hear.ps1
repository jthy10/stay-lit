# What does the Windows speech recogniser make of these files?
param([string]$dir,[string]$filter='*.wav')
Add-Type -AssemblyName System.Speech
$e=New-Object System.Speech.Recognition.SpeechRecognitionEngine([Globalization.CultureInfo]'en-US')
# do not let it learn this voice from run to run, or later runs look better than they are
try{$e.UpdateRecognizerSetting('AdaptationOn',0)}catch{'adaptation: '+$_.Exception.Message}
$e.LoadGrammar((New-Object System.Speech.Recognition.DictationGrammar))
foreach($f in Get-ChildItem $dir -Filter $filter){ $e.SetInputToWaveFile($f.FullName); $t=@(); try{ while($true){ $r=$e.Recognize([TimeSpan]::FromSeconds(20)); if($null -eq $r){break}; $t+=('{0} ({1:n2})' -f $r.Text,$r.Confidence) } }catch{}; "$($f.BaseName): $($t -join ' / ')" }
