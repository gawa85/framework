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

# ---- Personajes: los cuadros seguidos en una fila -----------------------------------
function Fila($archivo, $nombres) {
    $imgs = @($nombres | ForEach-Object { Abrir $_ })
    $w = $imgs[0].Width; $h = $imgs[0].Height
    $b = New-Object System.Drawing.Bitmap ($w * $imgs.Count), $h
    $g = [System.Drawing.Graphics]::FromImage($b)
    for ($i = 0; $i -lt $imgs.Count; $i++) { $g.DrawImage($imgs[$i], $i * $w, 0, $w, $h); $imgs[$i].Dispose() }
    $g.Dispose(); $b.Save((Join-Path $salida $archivo)); $b.Dispose()
    "$archivo  $($nombres.Count) cuadros de $w x $h"
}
function Anim($base, $n) { 0..($n - 1) | ForEach-Object { "$($base)_f$_" } }
Fila "heroe.png" (@(Anim "knight_m_idle_anim" 4) + @(Anim "knight_m_run_anim" 4) + @("knight_m_hit_anim_f0"))
Fila "esqueleto.png" (@(Anim "skelet_idle_anim" 4) + @(Anim "skelet_run_anim" 4))
Fila "zombi.png" @(Anim "zombie_anim" 4)
Fila "guardian.png" (@(Anim "big_zombie_idle_anim" 4) + @(Anim "big_zombie_run_anim" 4))

# ---- Armas y objetos: en fila, arriba de todo ----------------------------------------
$sueltos = @("weapon_rusty_sword", "weapon_knife", "weapon_big_hammer", "flask_big_red", "skull")
$b = New-Object System.Drawing.Bitmap 64, 40
$g = [System.Drawing.Graphics]::FromImage($b)
$x = 0
foreach ($n in $sueltos) {
    $i = Abrir $n
    $g.DrawImage($i, $x, 0, $i.Width, $i.Height)
    "armas.png  $n  x=$x  $($i.Width) x $($i.Height)"
    $x += $i.Width; $i.Dispose()
}
$g.Dispose(); $b.Save((Join-Path $salida "armas.png")); $b.Dispose()
