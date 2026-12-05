# Renders the Plasma Burster series cover template over two real game captures.
#Requires -Version 7.4
using namespace System.Drawing
using namespace System.Drawing.Drawing2D

param(
    [Parameter(Mandatory)][string]$Stock,
    [Parameter(Mandatory)][string]$Optimized,
    [Parameter(Mandatory)][string]$Output,
    [Parameter(Mandatory)][ValidateNotNullOrEmpty()][string]$Title,
    [Parameter(Mandatory)][ValidateRange(0, 999)][int]$StockFps,
    [Parameter(Mandatory)][ValidateRange(0, 999)][int]$OptimizedFps,
    [ValidateRange(0.0, 1.0)][float]$FocusX,
    [string]$Subtitle
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

# Sets the 16:9 export size shared by the screenshot crops and the layout.
$width = 1920
$height = 1080

# Preserve the reference's split direction and type proportions.
$splitTop = 1030
$splitBottom = 805
$titleTop = 61
$titleHeight = 95
# Optional scope line fits between the title and the divider.
$subtitleTop = 178
$subtitleHeight = 54
$subtitleDividerGap = 8
$hasSubtitle = ![string]::IsNullOrWhiteSpace($Subtitle)
$usePanelCrops = $PSBoundParameters.ContainsKey('FocusX')

# Returns a color with the requested opacity.
function Ink([string]$Hex, [int]$Alpha = 255) {
    [Color]::FromArgb($Alpha, [ColorTranslator]::FromHtml($Hex))
}

# Creates a vector glyph outline sized by visible ink height.
function Glyphs([string]$Text, [string]$Family, [float]$InkHeight) {
    $font = [FontFamily]::new($Family)
    $path = [GraphicsPath]::new()
    $matrix = [Matrix]::new()
    try {
        $path.AddString($Text, $font, [int][FontStyle]::Regular, 100, [PointF]::new(0, 0), [StringFormat]::GenericTypographic)
        $ratio = $InkHeight / $path.GetBounds().Height
        $matrix.Scale($ratio, $ratio)
        $path.Transform($matrix)
        $path
    } finally {
        $matrix.Dispose()
        $font.Dispose()
    }
}

# Puts the path's visible top-left corner at an exact canvas position.
function Place([GraphicsPath]$Path, [float]$X, [float]$Y) {
    $bounds = $Path.GetBounds()
    $matrix = [Matrix]::new()
    try {
        $matrix.Translate($X - $bounds.X, $Y - $bounds.Y)
        $Path.Transform($matrix)
    } finally { $matrix.Dispose() }
}

# Paints a path with a dark outline and a linear color ramp.
function Paint-Type([Graphics]$Graphics, [GraphicsPath]$Path, [Color]$Start, [Color]$End, [float]$Stroke = 5,
    [LinearGradientMode]$Direction = [LinearGradientMode]::Vertical) {
    $bounds = $Path.GetBounds()
    $gradient = [LinearGradientBrush]::new($bounds, $Start, $End, $Direction)
    $outline = [Pen]::new((Ink '#100b19' 230), $Stroke)
    $outline.LineJoin = [LineJoin]::Round
    try {
        $Graphics.DrawPath($outline, $Path)
        $Graphics.FillPath($gradient, $Path)
    } finally {
        $outline.Dispose()
        $gradient.Dispose()
    }
}

# Draws an FPS value with its unit on the same baseline.
function Paint-Metric([Graphics]$Graphics, [string]$Value, [float]$Center, [string]$TopColor, [string]$BottomColor) {
    $number = Glyphs $Value 'Impact' 168
    # The original cover keeps the enlarged FPS unit at the original numeral anchor.
    $unitHeight = 96
    $unit = Glyphs 'FPS' 'Impact' $unitHeight
    try {
        $numberWidth = $number.GetBounds().Width
        $gap = 18
        # Keep the original numeral anchors when enlarging the unit.
        $left = $Center - ($numberWidth + $gap + $unit.GetBounds().Width / 2) / 2
        Place $number $left 790
        Place $unit ($left + $numberWidth + $gap) (953 - $unitHeight)
        Paint-Type $Graphics $number (Ink $TopColor) (Ink $BottomColor) 9
        Paint-Type $Graphics $unit (Ink '#fff5f0') (Ink '#d7d7e4') 6
    } finally {
        $number.Dispose()
        $unit.Dispose()
    }
}

# Adds a neutral gradient so both captures get the same treatment under the lettering.
function Paint-Veil([Graphics]$Graphics, [Rectangle]$Area, [Color[]]$Colors, [float[]]$Stops) {
    $gradient = [LinearGradientBrush]::new($Area, $Colors[0], $Colors[-1], [LinearGradientMode]::Vertical)
    try {
        $blend = [ColorBlend]::new()
        $blend.Colors = $Colors
        $blend.Positions = $Stops
        $gradient.InterpolationColors = $blend
        $Graphics.FillRectangle($gradient, $Area)
    } finally { $gradient.Dispose() }
}

# Fills the panel while keeping the same source focus in both captures.
function Paint-Capture([Graphics]$Graphics, [Image]$Capture, [Rectangle]$Panel, [float]$CenterX) {
    $scale = [Math]::Max($Panel.Width / $Capture.Width, $Panel.Height / $Capture.Height)
    $sourceWidth = [float]($Panel.Width / $scale)
    $sourceHeight = [float]($Panel.Height / $scale)
    $left = [float][Math]::Clamp($CenterX * $Capture.Width - $sourceWidth / 2, 0, $Capture.Width - $sourceWidth)
    $top = [float](($Capture.Height - $sourceHeight) / 2)
    $Graphics.DrawImage($Capture, $Panel, $left, $top, $sourceWidth, $sourceHeight, [GraphicsUnit]::Pixel)
}

$before = [Image]::FromFile((Resolve-Path -LiteralPath $Stock).Path)
$after = [Image]::FromFile((Resolve-Path -LiteralPath $Optimized).Path)
$canvas = [Bitmap]::new($width, $height, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
$graphics = [Graphics]::FromImage($canvas)
try {
    $graphics.SmoothingMode = [SmoothingMode]::AntiAlias
    $graphics.InterpolationMode = [InterpolationMode]::HighQualityBicubic
    $graphics.PixelOffsetMode = [PixelOffsetMode]::HighQuality
    $graphics.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
    $frame = [Rectangle]::new(0, 0, $width, $height)
    if ($usePanelCrops) {
        Paint-Capture $graphics $before ([Rectangle]::new(0, 0, $splitTop, $height)) $FocusX
    } else {
        $graphics.DrawImage($before, $frame)
    }

    # Match the divider even when two separately framed panels are used.
    $afterSide = [GraphicsPath]::new()
    try {
        $afterSide.AddPolygon([Point[]]@([Point]::new($splitTop, 0), [Point]::new($width, 0),
            [Point]::new($width, $height), [Point]::new($splitBottom, $height)))
        $graphics.SetClip($afterSide)
        if ($usePanelCrops) {
            Paint-Capture $graphics $after ([Rectangle]::new($splitBottom, 0, ($width - $splitBottom), $height)) $FocusX
        } else {
            $graphics.DrawImage($after, $frame)
        }
        $graphics.ResetClip()
    } finally { $afterSide.Dispose() }

    $topColors = @((Ink '#100c18' 224), (Ink '#130e1b' 148), (Ink '#130e1b' 0))
    $bottomColors = @((Ink '#0c0a13' 0), (Ink '#0c0a13' 205), (Ink '#0c0a13' 249))
    Paint-Veil $graphics ([Rectangle]::new(0, 0, $width, 380)) $topColors @(0, 0.37, 1)
    Paint-Veil $graphics ([Rectangle]::new(0, 650, $width, 430)) $bottomColors @(0, 0.47, 1)

    # Fade in below the headline so the divider does not cut through the words.
    $lineStart = $titleTop + $titleHeight
    if ($hasSubtitle) { $lineStart = $subtitleTop + $subtitleHeight + $subtitleDividerGap }
    $lineEnd = 775
    $startX = [float]($splitTop + ($splitBottom - $splitTop) * $lineStart / $height)
    $endX = [float]($splitTop + ($splitBottom - $splitTop) * $lineEnd / $height)
    $lineArea = [Rectangle]::new(0, $lineStart, $width, ($lineEnd - $lineStart))
    $highlight = [LinearGradientBrush]::new($lineArea, (Ink '#ffda83'), (Ink '#ffda83' 0), [LinearGradientMode]::Vertical)
    $edge = [LinearGradientBrush]::new($lineArea, (Ink '#100c18' 220), (Ink '#100c18' 0), [LinearGradientMode]::Vertical)
    try {
        $lineStops = @(0, 0.10, 0.70, 1)
        $fillStops = [ColorBlend]::new()
        $fillStops.Colors = @((Ink '#ffda83' 0), (Ink '#ffda83'), (Ink '#fff1c1'), (Ink '#ffda83' 0))
        $fillStops.Positions = $lineStops
        $highlight.InterpolationColors = $fillStops
        $edgeStops = [ColorBlend]::new()
        $edgeStops.Colors = @((Ink '#100c18' 0), (Ink '#100c18' 220), (Ink '#100c18' 220), (Ink '#100c18' 0))
        $edgeStops.Positions = $lineStops
        $edge.InterpolationColors = $edgeStops
        $keyline = [Pen]::new($edge, 15)
        $seam = [Pen]::new($highlight, 7)
        try {
            $graphics.DrawLine($keyline, $startX, [float]$lineStart, $endX, [float]$lineEnd)
            $graphics.DrawLine($seam, $startX, [float]$lineStart, $endX, [float]$lineEnd)
        } finally {
            $keyline.Dispose()
            $seam.Dispose()
        }
    } finally {
        $edge.Dispose()
        $highlight.Dispose()
    }

    $titlePath = Glyphs ($Title.ToUpperInvariant()) 'Impact' $titleHeight
    try {
        # Keep the reference height and fit names that exceed the safe width.
        $maxTitleWidth = $width - 144
        $titleWidth = $titlePath.GetBounds().Width
        if ($titleWidth -gt $maxTitleWidth) {
            $fit = [Matrix]::new()
            try {
                $fit.Scale($maxTitleWidth / $titleWidth, 1)
                $titlePath.Transform($fit)
            } finally { $fit.Dispose() }
        }
        Place $titlePath (($width - $titlePath.GetBounds().Width) * 0.5) $titleTop
        Paint-Type $graphics $titlePath (Ink '#ff7b78') (Ink '#76f58c') 6 ([LinearGradientMode]::Horizontal)
    } finally {
        $titlePath.Dispose()
    }

    if ($hasSubtitle) {
        $subtitlePath = Glyphs ($Subtitle.ToUpperInvariant()) 'Impact' $subtitleHeight
        try {
            Place $subtitlePath (($width - $subtitlePath.GetBounds().Width) * 0.5) $subtitleTop
            Paint-Type $graphics $subtitlePath (Ink '#fff1dc') (Ink '#fff1dc') 3.5
        } finally {
            $subtitlePath.Dispose()
        }
    }

    Paint-Metric $graphics ([string]$StockFps) 550 '#ff9c94' '#ff4e56'
    Paint-Metric $graphics ([string]$OptimizedFps) 1370 '#c7ffa9' '#67ed95'
    $arrow = [GraphicsPath]::new()
    try {
        $arrow.AddPolygon([Point[]]@([Point]::new(870, 869), [Point]::new(986, 869), [Point]::new(986, 845),
            [Point]::new(1057, 891), [Point]::new(986, 937), [Point]::new(986, 913), [Point]::new(870, 913)))
        Paint-Type $graphics $arrow (Ink '#fff1c0') (Ink '#ffad50') 7
    } finally { $arrow.Dispose() }

    $canvas.Save($Output, [System.Drawing.Imaging.ImageFormat]::Png)
} finally {
    $graphics.Dispose()
    $canvas.Dispose()
    $before.Dispose()
    $after.Dispose()
}
