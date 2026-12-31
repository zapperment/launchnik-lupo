# Draws Lupo's stand-in panel graphics into GUI2D: the front and back
# panels, folded and unfolded, the meters and the transparent click areas. They only
# have to do until the real artwork is ready; the buttons, knobs, jacks and
# routing icons are copies of Rec'n'Run's and the SDK's (see GUI2D).
#
# Usage, from the repository: powershell -File tools\make-panels.ps1
#
# Sizes and positions are the panel's own pixels (3770 wide, 345 per rack
# unit), and must match GUI2D/device_2D.lua.

Add-Type -AssemblyName System.Drawing
$out = Join-Path (Split-Path $PSScriptRoot -Parent) "GUI2D"

function New-Canvas([int]$w, [int]$h) {
	$bmp = New-Object System.Drawing.Bitmap $w, $h
	$g = [System.Drawing.Graphics]::FromImage($bmp)
	$g.SmoothingMode = "AntiAlias"
	$g.TextRenderingHint = "AntiAliasGridFit"
	return @($bmp, $g)
}
function Save-Canvas($bmp, $g, [string]$name) {
	$g.Dispose()
	$bmp.Save((Join-Path $out $name), [System.Drawing.Imaging.ImageFormat]::Png)
	$bmp.Dispose()
}
function Color([int]$r, [int]$gr, [int]$b, [int]$a = 255) { [System.Drawing.Color]::FromArgb($a, $r, $gr, $b) }
function Fill-Panel($g, [int]$w, [int]$h, $top, $bottom) {
	$rect = New-Object System.Drawing.Rectangle 0, 0, $w, $h
	$brush = New-Object System.Drawing.Drawing2D.LinearGradientBrush $rect, $top, $bottom, 90
	$g.FillRectangle($brush, $rect)
	$brush.Dispose()
	# Rack ears with screw holes, as on every Reason panel.
	$ear = New-Object System.Drawing.SolidBrush (Color 30 32 34)
	$g.FillRectangle($ear, 0, 0, 25, $h); $g.FillRectangle($ear, $w - 25, 0, 25, $h)
	$ear.Dispose()
}
function Draw-Text($g, [string]$text, [float]$size, $color, [float]$x, [float]$y, [string]$align = "Center", [string]$style = "Bold") {
	$font = New-Object System.Drawing.Font "Segoe UI", $size, ([System.Drawing.FontStyle]::$style), ([System.Drawing.GraphicsUnit]::Pixel)
	$brush = New-Object System.Drawing.SolidBrush $color
	$fmt = New-Object System.Drawing.StringFormat
	$fmt.Alignment = [System.Drawing.StringAlignment]::$align
	$g.DrawString($text, $font, $brush, $x, $y, $fmt)
	$font.Dispose(); $brush.Dispose(); $fmt.Dispose()
}
function Draw-Box($g, [float]$x, [float]$y, [float]$w, [float]$h, [string]$title, $color) {
	$pen = New-Object System.Drawing.Pen $color, 6
	$path = New-Object System.Drawing.Drawing2D.GraphicsPath
	$r = 40
	$path.AddArc($x, $y, $r, $r, 180, 90); $path.AddArc($x + $w - $r, $y, $r, $r, 270, 90)
	$path.AddArc($x + $w - $r, $y + $h - $r, $r, $r, 0, 90); $path.AddArc($x, $y + $h - $r, $r, $r, 90, 90)
	$path.CloseFigure()
	$g.DrawPath($pen, $path)
	$pen.Dispose(); $path.Dispose()
	if ($title) { Draw-Text $g $title 70 $color ($x + $w / 2) ($y + 30) }
}

$red = Color 229 57 45
$ink = Color 205 210 214
$muted = Color 140 148 154

# Front, 6 U.
$c = New-Canvas 3770 2070; $bmp = $c[0]; $g = $c[1]
Fill-Panel $g 3770 2070 (Color 40 43 46) (Color 24 26 28)
Draw-Text $g "LOOP" 44 $muted 2653 236
Draw-Text $g "INPUT" 56 $ink 240 470
Draw-Text $g "LOOP LEVEL" 56 $ink 240 1130
Draw-Text $g "THRU" 56 $ink 3530 470
Draw-Text $g "GRID" 56 $ink 3530 1130
# A plain stand-in for the logo, until the real one is drawn.
Draw-Text $g "LUPO" 170 $red 3370 20
Draw-Text $g "LAUNCHNIK" 44 $muted 3370 225
Save-Canvas $bmp $g "Panel_Front_6U.png"

# Folded front, 1/3 U high like every folded panel.
$c = New-Canvas 3770 150; $bmp = $c[0]; $g = $c[1]
Fill-Panel $g 3770 150 (Color 40 43 46) (Color 24 26 28)
Draw-Text $g "LUPO" 90 $red 3500 15
Save-Canvas $bmp $g "Panel_Front_Folded.png"

# Back, 6 U.
$c = New-Canvas 3770 2070; $bmp = $c[0]; $g = $c[1]
Fill-Panel $g 3770 2070 (Color 120 122 124) (Color 98 100 102)
Draw-Box $g 550 700 600 450 "AUDIO IN" $ink
Draw-Text $g "LEFT (MONO)" 44 $ink 747 1030
Draw-Text $g "RIGHT" 44 $ink 997 1030
Draw-Box $g 1300 700 600 450 "AUDIO OUT" $ink
Draw-Text $g "LEFT" 44 $ink 1497 1030
Draw-Text $g "RIGHT" 44 $ink 1747 1030
Draw-Box $g 2300 520 1250 100 "" $ink
Draw-Text $g "FROM LAUNCHNIK" 64 $ink 2925 535
Draw-Box $g 2300 700 600 450 "CONTROL" $ink
Draw-Text $g "POLY" 40 $ink 2600 1030
Draw-Box $g 2950 700 600 450 "CV IN" $ink
Draw-Text $g "PATTERN SELECT" 40 $ink 3250 1030
Draw-Text $g "(LOOP 1-8)" 36 $ink 3250 1080 "Center" "Regular"
$foot = New-Object System.Drawing.SolidBrush (Color 60 62 64)
$g.FillRectangle($foot, 25, 1960, 3720, 110); $foot.Dispose()
Draw-Text $g "LAUNCHNIK LUPO" 48 $ink 120 1985 "Near"
Draw-Text $g "BY ZAPPERMENT" 48 $ink 3650 1985 "Far"
Save-Canvas $bmp $g "Panel_Back_6U.png"

# Folded back, with the hole the cables come out of.
$c = New-Canvas 3770 150; $bmp = $c[0]; $g = $c[1]
Fill-Panel $g 3770 150 (Color 120 122 124) (Color 98 100 102)
$hole = New-Object System.Drawing.SolidBrush (Color 12 12 12)
$g.FillRectangle($hole, 600, 40, 1000, 70); $hole.Dispose()
Save-Canvas $bmp $g "Panel_Back_Folded.png"

# Transparent click areas for the momentary buttons: two frames each.
foreach ($spec in @(@("Click_Button_2frames.png", 210, 215), @("Click_Loop_2frames.png", 100, 180), @("Click_Lane_2frames.png", 100, 405), @("Click_Lane_Button_2frames.png", 500, 115), @("Click_Lane_Half_2frames.png", 245, 115), @("Click_Lane_Reverse_2frames.png", 150, 115), @("Click_Lane_Moonwalk_2frames.png", 340, 115))) {
	$c = New-Canvas $spec[1] ($spec[2] * 2); $bmp = $c[0]; $g = $c[1]
	$g.Clear([System.Drawing.Color]::Transparent)
	Save-Canvas $bmp $g $spec[0]
}

# A meter, thin, beside its knob: twelve lights from the bottom up, green, then yellow, red for
# clipping; frame n has n lit (Lupo.cpp, kMeterLevels). RE2DRender wants frames in multiples of 5,
# so they are padded on the right and at the bottom.
$lights = 12; $lw = 36; $lh = 18; $gap = 8; $fw = 40; $fh = 305
$c = New-Canvas $fw ($fh * ($lights + 1)); $bmp = $c[0]; $g = $c[1]
$g.Clear([System.Drawing.Color]::Transparent)
for ($frame = 0; $frame -le $lights; $frame++) {
	for ($light = 0; $light -lt $lights; $light++) {
		if ($light -ge 11) { $on = Color 255 60 45; $off = Color 70 24 20 }
		elseif ($light -ge 9) { $on = Color 250 205 40; $off = Color 62 54 18 }
		else { $on = Color 80 235 95; $off = Color 22 56 28 }
		$brush = New-Object System.Drawing.SolidBrush ($(if ($light -lt $frame) { $on } else { $off }))
		$y = $frame * $fh + ($lights - 1 - $light) * ($lh + $gap)
		$g.FillRectangle($brush, 0, $y, $lw, $lh); $brush.Dispose()
	}
}
Save-Canvas $bmp $g "Meter_13frames.png"
