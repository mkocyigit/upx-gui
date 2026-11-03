Add-Type -AssemblyName System.Drawing
$sizes = @(16,20,24,32,48,64,128,256)
$pngs = @()
foreach ($s in $sizes) {
    $bmp = New-Object System.Drawing.Bitmap($s, $s, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'
    $g.TextRenderingHint = 'AntiAliasGridFit'
    $g.Clear([System.Drawing.Color]::Transparent)

    $pad = [Math]::Max(1, [int]($s * 0.06))
    $rad = [Math]::Max(2, [int]($s * 0.22))
    $rect = New-Object System.Drawing.Rectangle($pad, $pad, ($s - 2*$pad), ($s - 2*$pad))
    $path = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = $rad * 2
    $path.AddArc($rect.X, $rect.Y, $d, $d, 180, 90)
    $path.AddArc($rect.Right - $d, $rect.Y, $d, $d, 270, 90)
    $path.AddArc($rect.Right - $d, $rect.Bottom - $d, $d, $d, 0, 90)
    $path.AddArc($rect.X, $rect.Bottom - $d, $d, $d, 90, 90)
    $path.CloseFigure()

    $br = New-Object System.Drawing.Drawing2D.LinearGradientBrush(
        $rect, [System.Drawing.Color]::FromArgb(255,86,166,250),
               [System.Drawing.Color]::FromArgb(255,38,108,200), 60.0)
    $g.FillPath($br, $path)

    # asagi ok (sikistirma) + taban cizgisi
    $w = $s - 2*$pad
    $cx = $s / 2.0
    $pen = New-Object System.Drawing.Pen([System.Drawing.Color]::White, [single]([Math]::Max(1.2, $w*0.11)))
    $pen.StartCap = 'Round'; $pen.EndCap = 'Round'
    $top = $pad + $w*0.22
    $bot = $pad + $w*0.60
    $g.DrawLine($pen, [single]$cx, [single]$top, [single]$cx, [single]$bot)
    $pts = New-Object 'System.Drawing.PointF[]' 3
    $pts[0] = New-Object System.Drawing.PointF([single]($cx - $w*0.20), [single]($bot - $w*0.18))
    $pts[1] = New-Object System.Drawing.PointF([single]$cx,             [single]$bot)
    $pts[2] = New-Object System.Drawing.PointF([single]($cx + $w*0.20), [single]($bot - $w*0.18))
    $g.DrawLines($pen, $pts)
    $g.DrawLine($pen, [single]($cx - $w*0.24), [single]($pad + $w*0.80),
                      [single]($cx + $w*0.24), [single]($pad + $w*0.80))
    $g.Dispose()

    $ms = New-Object System.IO.MemoryStream
    $bmp.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
    $pngs += ,$ms.ToArray()
    $bmp.Dispose()
}

$out = New-Object System.IO.MemoryStream
$bw = New-Object System.IO.BinaryWriter($out)
$bw.Write([UInt16]0); $bw.Write([UInt16]1); $bw.Write([UInt16]$sizes.Count)
$offset = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) {
    $s = $sizes[$i]
    $bw.Write([Byte]($(if ($s -ge 256) { 0 } else { $s })))
    $bw.Write([Byte]($(if ($s -ge 256) { 0 } else { $s })))
    $bw.Write([Byte]0); $bw.Write([Byte]0)
    $bw.Write([UInt16]1); $bw.Write([UInt16]32)
    $bw.Write([UInt32]$pngs[$i].Length)
    $bw.Write([UInt32]$offset)
    $offset += $pngs[$i].Length
}
foreach ($p in $pngs) { $bw.Write($p) }
$bw.Flush()
[System.IO.File]::WriteAllBytes((Join-Path $PSScriptRoot 'app.ico'), $out.ToArray())
Write-Output ("app.ico yazildi: " + $out.Length + " bayt")
