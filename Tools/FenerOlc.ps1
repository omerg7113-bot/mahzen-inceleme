# Fener parlaklik olcumu. Girdi: PNG/JPG klasoru VEYA bir ekran kaydi (mp4). Python gerekmez (Windows PowerShell 5.1 + WPF).
# Kullanim:
#   powershell -STA -File Tools\FenerOlc.ps1 -Girdi "C:\...\kayit.mp4" -Kare 24 -Etiket once
#   powershell -STA -File Tools\FenerOlc.ps1 -Girdi "C:\...\kareler" -Etiket sonra
# Cikti: kare basina ortalama parlaklik (0-255, Rec.709 luma), %<10, %<30, sag-alt kose (x .70-.78, y .85-.97) tepe/ortalama,
#        ve ozet satiri. Sonuclar Saved\FenerOlc\<etiket>.csv dosyasina da yazilir (Saved git disinda).
param(
    [Parameter(Mandatory)][string]$Girdi,
    [int]$Kare = 24,            # videodan kac kare ornekle (esit aralikli)
    [string]$Etiket = "olcum",
    [string]$KareKlasoru = "",   # doluysa orneklenen kareleri PNG olarak buraya yazar

    [double]$Bas = 0.05, [double]$Son = 0.95   # videonun yuzde kaci arasindan ornekle
)
Add-Type -AssemblyName PresentationCore, PresentationFramework, WindowsBase, System.Drawing

function Olc([System.Drawing.Bitmap]$B) {
    $w = $B.Width; $h = $B.Height
    $r = New-Object System.Drawing.Rectangle 0, 0, $w, $h
    $d = $B.LockBits($r, 'ReadOnly', 'Format32bppArgb')
    $n = [Math]::Abs($d.Stride) * $h; $buf = New-Object byte[] $n
    [Runtime.InteropServices.Marshal]::Copy($d.Scan0, $buf, 0, $n); $B.UnlockBits($d)
    $st = [Math]::Abs($d.Stride)
    $sum = 0.0; $c10 = 0; $c30 = 0; $cnt = 0
    $kx0 = [int]($w * 0.70); $kx1 = [int]($w * 0.78); $ky0 = [int]($h * 0.85); $ky1 = [int]($h * 0.97)
    $ksum = 0.0; $kn = 0; $kmax = 0.0
    for ($y = 0; $y -lt $h; $y += 2) {
        for ($x = 0; $x -lt $w; $x += 2) {
            $i = $y * $st + $x * 4
            $L = 0.0722 * $buf[$i] + 0.7152 * $buf[$i + 1] + 0.2126 * $buf[$i + 2]
            $sum += $L; $cnt++
            if ($L -lt 10) { $c10++ }; if ($L -lt 30) { $c30++ }
            if ($x -ge $kx0 -and $x -lt $kx1 -and $y -ge $ky0 -and $y -lt $ky1) { $ksum += $L; $kn++; if ($L -gt $kmax) { $kmax = $L } }
        }
    }
    [pscustomobject]@{ Ort = [math]::Round($sum / $cnt, 1); Alti10 = [math]::Round(100.0 * $c10 / $cnt, 1); Alti30 = [math]::Round(100.0 * $c30 / $cnt, 1)
        KoseOrt = [math]::Round($ksum / [Math]::Max(1, $kn), 1); KoseTepe = [math]::Round($kmax, 0) }
}

function Pompa([int]$ms) {   # WPF olay kuyrugunu isle (MediaPlayer kare guncellemesi icin sart)
    $bit = (Get-Date).AddMilliseconds($ms)
    while ((Get-Date) -lt $bit) {
        $f = New-Object System.Windows.Threading.DispatcherFrame
        [void][System.Windows.Threading.Dispatcher]::CurrentDispatcher.BeginInvoke([System.Windows.Threading.DispatcherPriority]::Background, [Action]{ $f.Continue = $false })
        [System.Windows.Threading.Dispatcher]::PushFrame($f); Start-Sleep -Milliseconds 15
    }
}
$sonuc = @()
if (Test-Path $Girdi -PathType Container) {
    foreach ($f in Get-ChildItem $Girdi -Include *.png, *.jpg -Recurse) {
        $b = New-Object System.Drawing.Bitmap $f.FullName
        $o = Olc $b; $b.Dispose(); $o | Add-Member Kare $f.Name; $sonuc += $o
    }
} else {
    $mp = New-Object System.Windows.Media.MediaPlayer
    $mp.ScrubbingEnabled = $true; $mp.Volume = 0
    $mp.Open([Uri]$Girdi)
    $mp.Pause(); Pompa 1500
    $sure = $mp.NaturalDuration.TimeSpan.TotalSeconds
    $W = $mp.NaturalVideoWidth; $H = $mp.NaturalVideoHeight
    for ($k = 0; $k -lt $Kare; $k++) {
        $t = $sure * ($Bas + ($Son - $Bas) * $k / [Math]::Max(1, $Kare - 1))
        $mp.Position = [TimeSpan]::FromSeconds($t); Pompa 500
        $dv = New-Object System.Windows.Media.DrawingVisual
        $dc = $dv.RenderOpen(); $dc.DrawVideo($mp, (New-Object System.Windows.Rect 0, 0, $W, $H)); $dc.Close()
        $rtb = New-Object System.Windows.Media.Imaging.RenderTargetBitmap $W, $H, 96, 96, ([System.Windows.Media.PixelFormats]::Pbgra32)
        $rtb.Render($dv)
        $enc = New-Object System.Windows.Media.Imaging.PngBitmapEncoder
        $enc.Frames.Add([System.Windows.Media.Imaging.BitmapFrame]::Create($rtb))
        $ms = New-Object IO.MemoryStream; $enc.Save($ms); $ms.Position = 0
        $b = New-Object System.Drawing.Bitmap $ms
        if ($KareKlasoru) { New-Item -ItemType Directory -Force $KareKlasoru | Out-Null; $b.Save((Join-Path $KareKlasoru ("{0}_{1:00}.png" -f $Etiket,$k)), [System.Drawing.Imaging.ImageFormat]::Png) }
        $o = Olc $b; $b.Dispose(); $ms.Dispose()
        $o | Add-Member Kare ("{0:N1}s" -f $t); $sonuc += $o
    }
    $mp.Close()
}
$sonuc | ft Kare, Ort, Alti10, Alti30, KoseOrt, KoseTepe -auto
$ort = ($sonuc | measure Ort -Average).Average; $a10 = ($sonuc | measure Alti10 -Average).Average; $a30 = ($sonuc | measure Alti30 -Average).Average
$kt = ($sonuc | measure KoseTepe -Maximum).Maximum
"OZET [$Etiket]: ort=$([math]::Round($ort,1))/255  <10=%$([math]::Round($a10,1))  <30=%$([math]::Round($a30,1))  koseTepeMax=$kt  (n=$($sonuc.Count))"
$cikis = Join-Path (Split-Path $PSScriptRoot) "Saved\FenerOlc"; New-Item -ItemType Directory -Force $cikis | Out-Null
$sonuc | Export-Csv (Join-Path $cikis "$Etiket.csv") -NoTypeInformation
