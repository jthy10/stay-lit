param([Parameter(Mandatory=$true)][string]$PineSource,[Parameter(Mandatory=$true)][string]$Output)
Add-Type -AssemblyName System.Drawing
$diff=[Drawing.Bitmap]::new((Get-ChildItem $PineSource -Recurse -Filter '*twig_diff*' | Select-Object -First 1).FullName)
$mask=[Drawing.Bitmap]::new((Get-ChildItem $PineSource -Recurse -Filter '*twig_alpha*' | Select-Object -First 1).FullName)
$rgba=[Drawing.Bitmap]::new($diff.Width,$diff.Height,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
try {
    for($y=0;$y -lt $diff.Height;$y++){
        for($x=0;$x -lt $diff.Width;$x++){
            $c=$diff.GetPixel($x,$y)
            $rgba.SetPixel($x,$y,[Drawing.Color]::FromArgb($mask.GetPixel($x,$y).R,$c.R,$c.G,$c.B))
        }
    }
    $rgba.Save($Output,[Drawing.Imaging.ImageFormat]::Png)
} finally {$diff.Dispose();$mask.Dispose();$rgba.Dispose()}
