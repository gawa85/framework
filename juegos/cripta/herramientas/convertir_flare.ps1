# convertir_flare.ps1 - Pasa arte de Flare (CC-BY-SA 3.0) a lo que lee fw:
#   personajes: hoja + JSON de Aseprite (etiquetas por animacion y direccion)
#   baldosas:   hoja + JSON con una region por baldosa (id, recorte, ancla)
# Achica todo a la mitad (Flare usa baldosas de 192x96; fw las dibuja de 96x48).
# Uso:
#   convertir_flare.ps1 -modo personaje -txt zombie.txt -png zombie.png -salida assets/zombi
#     (-animaciones "stance,run,swing" convierte solo esas)
#   convertir_flare.ps1 -modo baldosas  -txt tileset_dungeon.txt -png tileset_dungeon.png -salida assets/mazmorra -ids "16-47,64-117"
param(
    [string]$modo, [string]$txt, [string]$png, [string]$salida,
    [double]$escala = 0.5, [int]$lienzo = 160, [int]$pivoteX = 80, [int]$pivoteY = 120,
    [string]$ids = "", [string]$animaciones = ""
)
Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = "Stop"
$NL = [Environment]::NewLine

$NOMBRES = @{ stance = "quieto"; run = "correr"; swing = "golpe"; cast = "conjuro"; shoot = "disparo";
              block = "bloqueo"; hit = "herido"; die = "muerte"; critdie = "muerte_fuerte"; spawn = "aparecer" }
# Flare nombra las direcciones en ejes del mapa (su "E" es el SE de la pantalla);
# aca quedan en direcciones de pantalla: 0 = oeste, 1 = noroeste ... 7 = suroeste
$DIRECCIONES = @("W", "NW", "N", "NE", "E", "SE", "S", "SW")

function Empaquetar($piezas, $ancho) {
    # estantes: de izquierda a derecha, fila nueva cuando no entra; 2 px de aire
    $x = 0; $y = 0; $alto_fila = 0
    foreach ($p in $piezas) {
        if ($x + $p.dw + 2 -gt $ancho) { $x = 0; $y += $alto_fila + 2; $alto_fila = 0 }
        $p.dx = $x; $p.dy = $y
        $x += $p.dw + 2
        if ($p.dh -gt $alto_fila) { $alto_fila = $p.dh }
    }
    return $y + $alto_fila
}

function Dibujar($piezas, $ancho, $alto, $archivo) {
    $origen = [System.Drawing.Image]::FromFile((Resolve-Path $png))
    $hoja = New-Object System.Drawing.Bitmap $ancho, $alto, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($hoja)
    $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $g.CompositingMode = [System.Drawing.Drawing2D.CompositingMode]::SourceCopy
    $attr = New-Object System.Drawing.Imaging.ImageAttributes
    $attr.SetWrapMode([System.Drawing.Drawing2D.WrapMode]::TileFlipXY)   # sin sangrado de los vecinos
    foreach ($p in $piezas) {
        $dst = New-Object System.Drawing.Rectangle $p.dx, $p.dy, $p.dw, $p.dh
        $g.DrawImage($origen, $dst, $p.x, $p.y, $p.w, $p.h, [System.Drawing.GraphicsUnit]::Pixel, $attr)
    }
    $hoja.Save($archivo, [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $hoja.Dispose(); $origen.Dispose()
}

$nombre_png = [System.IO.Path]::GetFileName($salida) + ".png"
$dir = [System.IO.Path]::GetDirectoryName($salida)
if ($dir -and -not (Test-Path $dir)) { New-Item -ItemType Directory $dir | Out-Null }

if ($modo -eq "personaje") {
    $anims = New-Object System.Collections.ArrayList
    $actual = $null
    foreach ($l in Get-Content $txt) {
        if ($l -match '^\[(\w+)\]') { $actual = @{ nombre = $matches[1]; cuadros = 1; ms = 100; tipo = "looped"; lista = @() }; [void]$anims.Add($actual) }
        elseif ($actual -and $l -match '^frames=(\d+)') { $actual.cuadros = [int]$matches[1] }
        elseif ($actual -and $l -match '^duration=(\d+)ms') { $actual.ms = [int]$matches[1] }
        elseif ($actual -and $l -match '^type=(\w+)') { $actual.tipo = $matches[1] }
        elseif ($actual -and $l -match '^frame=(-?\d+),(-?\d+),(-?\d+),(-?\d+),(-?\d+),(-?\d+),(-?\d+),(-?\d+)') {
            $actual.lista += ,@([int]$matches[1], [int]$matches[2], [int]$matches[3], [int]$matches[4], [int]$matches[5], [int]$matches[6], [int]$matches[7], [int]$matches[8])
        }
    }
    $piezas = New-Object System.Collections.ArrayList
    $etiquetas = @()
    $elegidas = @($animaciones -split ',' | Where-Object { $_ })
    foreach ($a in $anims) {
        if ($elegidas.Count -gt 0 -and $elegidas -notcontains $a.nombre) { continue }   # solo las pedidas
        $nombre = $NOMBRES[$a.nombre]; if (-not $nombre) { $nombre = $a.nombre }
        $por_cuadro = [math]::Max(16, [int]($a.ms / $a.cuadros))
        for ($d = 0; $d -lt 8; $d++) {
            $desde = $piezas.Count
            for ($i = 0; $i -lt $a.cuadros; $i++) {
                $f = $a.lista | Where-Object { $_[0] -eq $i -and $_[1] -eq $d } | Select-Object -First 1
                if (-not $f) { continue }
                $p = [pscustomobject]@{ x = $f[2]; y = $f[3]; w = $f[4]; h = $f[5];
                    dw = [math]::Max(1, [int][math]::Ceiling($f[4] * $escala)); dh = [math]::Max(1, [int][math]::Ceiling($f[5] * $escala));
                    ox = [int][math]::Round($pivoteX - $f[6] * $escala); oy = [int][math]::Round($pivoteY - $f[7] * $escala);
                    ms = $por_cuadro; dx = 0; dy = 0 }
                [void]$piezas.Add($p)
            }
            if ($piezas.Count -gt $desde) {
                $sentido = "forward"; if ($a.tipo -eq "back_forth") { $sentido = "pingpong" }
                $repetir = ""; if ($a.tipo -eq "play_once") { $repetir = ', "repeat": "1"' }
                $etiquetas += "    { ""name"": ""$($nombre)_$($DIRECCIONES[$d])"", ""from"": $desde, ""to"": $($piezas.Count - 1), ""direction"": ""$sentido""$repetir }"
            }
        }
    }
    $ancho = 1024
    $alto = Empaquetar $piezas $ancho
    Dibujar $piezas $ancho $alto ($salida + ".png")
    $cuadros = @()
    foreach ($p in $piezas) {
        $cuadros += "    { ""frame"": { ""x"": $($p.dx), ""y"": $($p.dy), ""w"": $($p.dw), ""h"": $($p.dh) }, ""spriteSourceSize"": { ""x"": $($p.ox), ""y"": $($p.oy), ""w"": $($p.dw), ""h"": $($p.dh) }, ""sourceSize"": { ""w"": $lienzo, ""h"": $lienzo }, ""trimmed"": true, ""duration"": $($p.ms) }"
    }
    $pie = "  ""slices"": [ { ""name"": ""pies"", ""keys"": [ { ""frame"": 0, ""bounds"": { ""x"": 0, ""y"": 0, ""w"": $lienzo, ""h"": $lienzo }, ""pivot"": { ""x"": $pivoteX, ""y"": $pivoteY } } ] } ]"
    $json = "{ ""frames"": [" + $NL + ($cuadros -join ("," + $NL)) + $NL + "  ]," + $NL +
            "  ""meta"": { ""image"": ""$nombre_png"", ""size"": { ""w"": $ancho, ""h"": $alto }," + $NL +
            "  ""frameTags"": [" + $NL + ($etiquetas -join ("," + $NL)) + $NL + "  ]," + $NL + $pie + $NL + "  } }" + $NL
    [System.IO.File]::WriteAllText($salida + ".json", $json)
    Write-Output "$($piezas.Count) cuadros, $($etiquetas.Count) etiquetas, hoja $ancho x $alto"
}
elseif ($modo -eq "baldosas") {
    $quiero = @{}
    foreach ($r in $ids.Split(",")) { $ab = $r.Split("-"); $hasta = $ab[-1]; for ($i = [int]$ab[0]; $i -le [int]$hasta; $i++) { $quiero[$i] = $true } }
    $piezas = New-Object System.Collections.ArrayList
    foreach ($l in Get-Content $txt) {
        if ($l -match '^tile=(\d+),(\d+),(\d+),(\d+),(\d+),(-?\d+),(-?\d+)' -and $quiero[[int]$matches[1]]) {
            $w = [int]$matches[4]; $h = [int]$matches[5]
            [void]$piezas.Add([pscustomobject]@{ id = [int]$matches[1]; x = [int]$matches[2]; y = [int]$matches[3]; w = $w; h = $h;
                dw = [int][math]::Ceiling($w * $escala); dh = [int][math]::Ceiling($h * $escala);
                ox = [int][math]::Round([int]$matches[6] * $escala); oy = [int][math]::Round([int]$matches[7] * $escala); dx = 0; dy = 0 })
        }
    }
    $ancho = 1024
    $alto = Empaquetar $piezas $ancho
    Dibujar $piezas $ancho $alto ($salida + ".png")
    $lineas = @()
    foreach ($p in $piezas) { $lineas += "    { ""id"": $($p.id), ""x"": $($p.dx), ""y"": $($p.dy), ""w"": $($p.dw), ""h"": $($p.dh), ""ox"": $($p.ox), ""oy"": $($p.oy) }" }
    $json = "{ ""image"": ""$nombre_png"", ""tile_w"": $([int](192 * $escala)), ""tile_h"": $([int](96 * $escala))," + $NL +
            "  ""tiles"": [" + $NL + ($lineas -join ("," + $NL)) + $NL + "  ] }" + $NL
    [System.IO.File]::WriteAllText($salida + ".json", $json)
    Write-Output "$($piezas.Count) baldosas, hoja $ancho x $alto"
}
else { throw "modo: personaje o baldosas" }
