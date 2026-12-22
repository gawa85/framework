# empaquetar_0x72.ps1 - Arma las hojas del juego con los cuadros sueltos del
# pack "16x16 DungeonTileset II" de 0x72 (CC0, https://0x72.itch.io/dungeontileset-ii).
#
#   powershell -File herramientas/empaquetar_0x72.ps1 -cuadros <carpeta frames del pack>
#
# Escribe en assets/:
#   mazmorra.png + mazmorra.json   baldosas para fw_tileset_load (cada una con su ancla)
#   heroe.png, esqueleto.png, zombi.png, guardian.png   cuadros seguidos, del mismo tamano
#   armas.png                      armas y objetos sueltos (posiciones fijas, ver main.c)
param(
    [Parameter(Mandatory = $true)][string]$cuadros,
    [string]$salida = (Join-Path $PSScriptRoot "..\assets")
)
Add-Type -AssemblyName System.Drawing
$NL = [char]10
$Q = [char]34

function Abrir($nombre) {
    $ruta = Join-Path $cuadros "$nombre.png"
    if (-not (Test-Path $ruta)) { $ruta = Join-Path $cuadros (($nombre -replace '_f0$', '_f10') + ".png") }   # algunas copias
    [System.Drawing.Image]::FromFile($ruta)
}

# ---- Baldosas: van en fila, cada una con su recorte y su ancla ---------------------
# id, piezas (de arriba a abajo, se apilan; "a+b" = b dibujada encima de a), ancla x, ancla y
$baldosas = @(
    @(0,  @("floor_1"), 8, 8), @(1, @("floor_2"), 8, 8), @(2, @("floor_3"), 8, 8),
    @(3,  @("floor_4"), 8, 8), @(4, @("floor_5"), 8, 8), @(5, @("floor_6"), 8, 8),
    @(6,  @("floor_7"), 8, 8), @(7, @("floor_8"), 8, 8),
    @(8,  @("wall_top_mid", "wall_mid"), 8, 24),        # pared con piso abajo: el frente y su borde
    @(9,  @("wall_outer_mid_left"), 8, 8),               # piso a la derecha
    @(10, @("wall_outer_mid_right"), 8, 8),              # piso a la izquierda
    @(11, @("wall_top_mid", "wall_mid"), 8, 20),        # piso arriba: el borde arriba, el frente afuera
    @(12, @("skull"), 8, 8),
    @(13, @("floor_ladder"), 8, 8),
    @(14, @("column"), 8, 40),
    @(15, @("wall_fountain_basin_blue_anim_f0"), 8, 8),
    @(16, @("wall_fountain_basin_blue_anim_f1"), 8, 8),
    @(17, @("wall_fountain_basin_blue_anim_f2"), 8, 8),
    @(18, @("crate"), 8, 16),
    @(19, @("wall_top_mid", "wall_mid+wall_hole_1"), 8, 24),        # frentes con algo encima
    @(20, @("wall_top_mid", "wall_mid+wall_banner_red"), 8, 24),
    @(21, @("floor_spikes_anim_f0"), 8, 8), @(22, @("floor_spikes_anim_f1"), 8, 8),
    @(23, @("floor_spikes_anim_f2"), 8, 8), @(24, @("floor_spikes_anim_f3"), 8, 8)
)
$hoja = New-Object System.Drawing.Bitmap 512, 64
$g = [System.Drawing.Graphics]::FromImage($hoja)
$x = 0
$json = @()
foreach ($b in $baldosas) {
    $ancho = 0; $alto = 0; $y = 0
    foreach ($pieza in $b[1]) {
        $capas = @($pieza -split '[+]' | ForEach-Object { Abrir $_ })
        foreach ($i in $capas) { $g.DrawImage($i, $x, $y, $i.Width, $i.Height) }
        $ancho = [math]::Max($ancho, $capas[0].Width)
        $y += $capas[0].Height
        foreach ($i in $capas) { $i.Dispose() }
    }
    $alto = $y
    $json += "    { " + $Q + "id" + $Q + ": " + $b[0] + ", " + $Q + "x" + $Q + ": " + $x + ", " + $Q + "y" + $Q +
             ": 0, " + $Q + "w" + $Q + ": " + $ancho + ", " + $Q + "h" + $Q + ": " + $alto + ", " + $Q + "ox" + $Q +
             ": " + $b[2] + ", " + $Q + "oy" + $Q + ": " + $b[3] + " }"
    $x += $ancho
}
$g.Dispose()
$hoja.Save((Join-Path $salida "mazmorra.png")); $hoja.Dispose()
$texto = "{" + $NL + "  " + $Q + "image" + $Q + ": " + $Q + "mazmorra.png" + $Q + ", " + $Q + "tile_w" + $Q + ": 16, " +
         $Q + "tile_h" + $Q + ": 16," + $NL + "  " + $Q + "tiles" + $Q + ": [" + $NL + ($json -join ("," + $NL)) +
         $NL + "  ]" + $NL + "}" + $NL
[System.IO.File]::WriteAllText((Join-Path $salida "mazmorra.json"), $texto)

# ---- Tono: el pack es colorido; el juego lo quiere sucio y oscuro ------------------
# Cada regla cambia los colores de un rango de tono (0..360) que tengan algo de color:
# (una sola regla va con coma: @(, @(...)), si no PowerShell la desarma)
#   @(desde, hasta, tono nuevo (-1 = igual), saturacion nueva (-1 = igual), brillo x)
# Despues todo pierde color (saturacion x) y se oscurece (brillo x).
function Tenir($bmp, $reglas, $saturacion, $brillo) {
    for ($y = 0; $y -lt $bmp.Height; $y++) {
        for ($x = 0; $x -lt $bmp.Width; $x++) {
            $c = $bmp.GetPixel($x, $y)
            if ($c.A -eq 0) { continue }
            $h = $c.GetHue(); $s = $c.GetSaturation(); $l = $c.GetBrightness()
            foreach ($r in $reglas) {
                $dentro = if ($r[0] -le $r[1]) { $h -ge $r[0] -and $h -le $r[1] } else { $h -ge $r[0] -or $h -le $r[1] }
                if ($dentro -and $s -gt 0.12) {
                    if ($r[2] -ge 0) { $h = $r[2] }
                    if ($r[3] -ge 0) { $s = $r[3] }
                    $l = $l * $r[4]
                    break
                }
            }
            $s = [math]::Min(1.0, [double]($s * $saturacion)); $l = [math]::Min(1.0, [double]($l * $brillo))
            # de HSL a RGB
            $q2 = if ($l -lt 0.5) { $l * (1 + $s) } else { $l + $s - $l * $s }
            $p2 = 2 * $l - $q2
            $tonos = @(($h / 360 + 1 / 3), ($h / 360), ($h / 360 - 1 / 3))
            $rgb = @(0, 0, 0)
            for ($k = 0; $k -lt 3; $k++) {
                $t = [double]$tonos[$k]
                if ($t -lt 0) { $t += 1 }
                if ($t -gt 1) { $t -= 1 }
                if ($t -lt 1 / 6) { $v = $p2 + ($q2 - $p2) * 6 * $t }
                elseif ($t -lt 0.5) { $v = $q2 }
                elseif ($t -lt 2 / 3) { $v = $p2 + ($q2 - $p2) * (2 / 3 - $t) * 6 }
                else { $v = $p2 }
                $rgb[$k] = [int][math]::Round([math]::Max(0.0, [math]::Min(1.0, [double]$v)) * 255)
            }
            $bmp.SetPixel($x, $y, [System.Drawing.Color]::FromArgb($c.A, $rgb[0], $rgb[1], $rgb[2]))
        }
    }
}

# ---- Personajes: los cuadros seguidos en una fila -----------------------------------
function Fila($archivo, $nombres, $reglas = @(), $saturacion = 1, $brillo = 1) {
    $imgs = @($nombres | ForEach-Object { Abrir $_ })
    $w = $imgs[0].Width; $h = $imgs[0].Height
    $b = New-Object System.Drawing.Bitmap ($w * $imgs.Count), $h
    $g = [System.Drawing.Graphics]::FromImage($b)
    for ($i = 0; $i -lt $imgs.Count; $i++) { $g.DrawImage($imgs[$i], $i * $w, 0, $w, $h); $imgs[$i].Dispose() }
    $g.Dispose()
    Tenir $b $reglas $saturacion $brillo
    $b.Save((Join-Path $salida $archivo)); $b.Dispose()
    "$archivo  $($nombres.Count) cuadros de $w x $h"
}
function Anim($base, $n) { 0..($n - 1) | ForEach-Object { "$($base)_f$_" } }
# el portador: hierro negro y un penacho de sangre seca
Fila "heroe.png" (@(Anim "knight_m_idle_anim" 4) + @(Anim "knight_m_run_anim" 4) + @("knight_m_hit_anim_f0")) `
     @(@(150, 230, 215, 0.10, 0.62), @(0, 60, 356, 0.75, 0.55)) 0.9 0.95
# el ahogado: piel azulada y lavada
Fila "zombi.png" @(Anim "zombie_anim" 4) @(, @(40, 170, 190, 0.22, 0.95)) 0.8 0.9
# el hueco: huesos amarillentos y sucios
Fila "esqueleto.png" (@(Anim "skelet_idle_anim" 4) + @(Anim "skelet_run_anim" 4)) @() 1 0.82
# el carcelero: sin el brote verde, todo mas apagado
Fila "guardian.png" (@(Anim "big_zombie_idle_anim" 4) + @(Anim "big_zombie_run_anim" 4)) `
     @(, @(60, 170, 25, 0.35, 0.45)) 0.6 0.85
# el medico de la peste
Fila "peste.png" (@(Anim "doc_idle_anim" 4) + @(Anim "doc_run_anim" 4)) @() 0.7 0.85
# el rey ahogado: un demonio verdoso, como podrido bajo el agua
Fila "rey.png" (@(Anim "big_demon_idle_anim" 4) + @(Anim "big_demon_run_anim" 4)) `
     @(, @(320, 30, 165, 0.35, 0.7)) 0.8 0.85

# ---- Armas y objetos: en fila, arriba de todo ----------------------------------------
$sueltos = @("weapon_rusty_sword", "weapon_knife", "weapon_big_hammer", "flask_big_red", "skull",
             "weapon_anime_sword", "weapon_cleaver", "weapon_waraxe")
$b = New-Object System.Drawing.Bitmap 96, 40
$g = [System.Drawing.Graphics]::FromImage($b)
$x = 0
foreach ($n in $sueltos) {
    $i = Abrir $n
    $g.DrawImage($i, $x, 0, $i.Width, $i.Height)
    "armas.png  $n  x=$x  $($i.Width) x $($i.Height)"
    $x += $i.Width; $i.Dispose()
}
$g.Dispose()
Tenir $b @() 0.55 0.9                              # hierro gastado
$b.Save((Join-Path $salida "armas.png")); $b.Dispose()
