# Draws the 4x4 sheet of spray paint, notices and hand marks used by the wall decals.
Add-Type -AssemblyName System.Drawing
$cell=512;$b=[Drawing.Bitmap]::new(2048,2048,[Drawing.Imaging.PixelFormat]::Format32bppArgb);$g=[Drawing.Graphics]::FromImage($b)
$g.Clear([Drawing.Color]::FromArgb(0,255,255,255));$g.SmoothingMode='AntiAlias';$g.TextRenderingHint='AntiAlias';$r=[Random]::new(1987)
$paint=[Drawing.Color]::White
function At($k){$g.ResetTransform();$g.SetClip([Drawing.Rectangle]::new(($k%4)*$cell+6,[Math]::Floor($k/4)*$cell+6,$cell-12,$cell-12));$g.TranslateTransform(($k%4)*$cell+$cell/2,[Math]::Floor($k/4)*$cell+$cell/2)}
# A sprayed stroke: a soft halo, a solid core and the odd run of paint.
function Stroke($pts,$w){
 foreach($s in @(@(1.7,22),@(1.2,60),@(0.72,235))){$p=[Drawing.Pen]::new([Drawing.Color]::FromArgb($s[1],$paint),$w*$s[0]);$p.StartCap='Round';$p.EndCap='Round';$p.LineJoin='Round';$g.DrawLines($p,[Drawing.PointF[]]$pts);$p.Dispose()}
 foreach($q in $pts){if($r.NextDouble() -lt .3){$p=[Drawing.Pen]::new([Drawing.Color]::FromArgb(200,$paint),$w*.24);$g.DrawLine($p,[float]$q.X,[float]$q.Y,[float]$q.X,[float]($q.Y+20+$r.Next(70)));$p.Dispose()}}
}
function P([double]$x,[double]$y){[Drawing.PointF]::new($x+$r.Next(-5,5),$y+$r.Next(-5,5))}
# Letters as strokes on a 4x6 grid, so nothing looks typeset.
$L=@{A='06 20 46|13 33';B='00 06 36 45 44 33 03|33 42 41 30 00';C='41 30 10 01 05 16 36 45';D='00 06 26 44 42 20 00';E='40 00 06 46|03 33';F='40 00 06|03 33';G='41 30 10 01 05 16 36 45 43 23';H='00 06|40 46|03 43';I='20 26';K='00 06|40 03 46';L='00 06 46';M='06 00 23 40 46';N='06 00 46 40';O='10 01 05 16 36 45 41 30 10';P='06 00 30 41 42 33 03';R='06 00 30 41 42 33 03 46';S='41 30 10 01 02 13 33 44 45 36 16 05';T='00 40|20 26';U='00 05 16 36 45 40';V='00 26 40';W='00 16 22 36 40';X='00 46|40 06';Y='00 23 40|23 26';'3'='00 40 23 44 45 36 16 05';"'"='20 21'}
function Say([string]$text,[double]$y,[double]$h,[double]$wide,[double]$pen){
 $n=$text.Length;$step=$wide/$n;$x=-$wide/2
 foreach($c in $text.ToCharArray()){if("$c" -ne ' '){$dy=$r.Next(-9,9);foreach($s in $L["$c"].Split('|')){$pts=$s.Split(' ')|%{P ($x+[int]"$($_[0])"*$step*.19) ($y+$dy+[int]"$($_[1])"*$h/6)};Stroke $pts $pen}};$x+=$step}
}
At 0;Say "DON'T GO" -150 120 440 15;Say "BELOW" 30 140 430 18
At 1;Say "NO EXIT" -70 140 450 17
At 2;Stroke @((P -200 0),(P 190 0)) 26;Stroke @((P 90 -90),(P 195 0),(P 90 95)) 26
At 3;Stroke @((P -170 -170),(P 170 170)) 18;Stroke @((P 170 -170),(P -170 170)) 18;Say "3" 110 80 50 9;Say "NE" -190 70 100 9;Say "O" -40 70 50 9
At 4;for($j=0;$j -lt 3;$j++){for($i=0;$i -lt 4;$i++){for($k=0;$k -lt 4;$k++){$x=-215+$i*112+$k*20;$y=-190+$j*130;Stroke @((P $x $y),(P $x ($y+90))) 5};if(!($j -eq 2 -and $i -ge 2)){$x=-222+$i*112;Stroke @((P $x ($y+75)),(P ($x+78) ($y+12))) 5}}}
At 5;Say "GOD LEFT" -150 120 440 14;Say "FIRST" 30 130 400 17
At 6;Say "STAY LIT" -70 150 460 17
At 7;Say "HELP" -200 130 380 18;Say "3 ALIVE" -20 110 420 14;Stroke @((P -200 45),(P 200 20)) 18
# Printed notices, foxed and torn.
function Sheet($head,$body,$ink,$photo){
 $pts=@();for($i=0;$i -le 10;$i++){$pts+=[Drawing.PointF]::new(-165+$i*33,-225+$r.Next(0,7))};for($i=0;$i -le 12;$i++){$pts+=[Drawing.PointF]::new(165-$r.Next(0,8),-225+$i*37)};for($i=10;$i -ge 0;$i--){$pts+=[Drawing.PointF]::new(-165+$i*33,222-$r.Next(0,26))}
 $f=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(250,186,176,150));$g.FillPolygon($f,$pts)
 $c=[Drawing.StringFormat]::new();$c.Alignment='Center';$dark=[Drawing.SolidBrush]::new($ink)
 $g.DrawString($head,[Drawing.Font]::new('Impact',38),$dark,[Drawing.RectangleF]::new(-160,-215,320,60),$c);$y=-140
 if($photo){$g.FillRectangle([Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(255,92,88,80)),-85,-145,170,190);$g.FillEllipse([Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(255,150,140,124)),-42,-118,84,104);$g.FillPie([Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(255,60,58,54)),-75,-10,150,120,180,180);$g.FillPie([Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(255,42,38,34)),-46,-126,92,84,180,180);$y=62}
 $g.DrawString($body,[Drawing.Font]::new('Arial Narrow',19,[Drawing.FontStyle]::Bold),[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(255,40,36,32)),[Drawing.RectangleF]::new(-150,$y,300,250),$c)
}
At 8;Sheet 'MISSING' "ELLEN MARSH, 34`nLast seen by the river`nPLEASE CALL HER SISTER" ([Drawing.Color]::FromArgb(255,120,18,14)) $true
At 9;Sheet 'QUARANTINE' "THIS BUILDING IS SEALED`nBY ORDER OF THE COUNTY`n`nDo not open for any voice.`nDo not answer knocking.`nReport fever at once." ([Drawing.Color]::FromArgb(255,130,20,14)) $false
At 10;Sheet 'EVACUATION' "BUSES LEAVE 6 PM`nONE BAG PER PERSON`n`nThe sick stay behind.`n`nBuses 4 and 7 are`nCANCELLED" ([Drawing.Color]::FromArgb(255,24,38,62)) $false
At 11;$y1=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(255,196,142,24));$k1=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(255,22,20,18));$g.FillRectangle($y1,-256,-90,512,180);for($i=-4;$i -lt 5;$i++){$x=$i*120;$g.FillPolygon($k1,[Drawing.PointF[]]@([Drawing.PointF]::new($x,-90),[Drawing.PointF]::new($x+60,-90),[Drawing.PointF]::new($x-30,90),[Drawing.PointF]::new($x-90,90)))}
# Hands dragged down the wall.
At 12;foreach($h in @(@(-120,-150),@(90,-90))){$x=$h[0];$y=$h[1];$f=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(235,$paint));$g.FillEllipse($f,$x-34,$y-20,68,72);for($i=0;$i -lt 4;$i++){Stroke @((P ($x-28+$i*19) $y),(P ($x-36+$i*24) ($y-62-8*(1.5-[Math]::Abs($i-1.5))))) 11;$p=[Drawing.Pen]::new([Drawing.Color]::FromArgb(130,$paint),10);$g.DrawLine($p,[float]($x-26+$i*18),[float]($y+30),[float]($x-22+$i*18),[float]($y+130+$r.Next(120)))};Stroke @((P ($x+30) ($y+20)),(P ($x+62) ($y-12))) 11}
At 13;$p=[Drawing.Pen]::new($paint,22);$g.DrawEllipse($p,-190,-190,380,380);Stroke @((P -90 -80),(P 90 -80),(P 0 90),(P -90 -80)) 18;Stroke @((P 0 -190),(P 0 -80)) 14;Stroke @((P -140 130),(P -50 10)) 14;Stroke @((P 140 130),(P 50 10)) 14
At 14;Say "IN THE" -180 120 380 15;Say "WATER" 20 150 440 18
At 15;Say "RUN" -130 240 440 30
$g.Dispose();$b.Save("$PSScriptRoot\Textures\Marks.png",[Drawing.Imaging.ImageFormat]::Png);$b.Dispose()
