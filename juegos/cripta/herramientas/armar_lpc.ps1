# armar_lpc.ps1 - Arma el arte del juego con piezas del Liberated Pixel Cup (LPC):
# los personajes juntando capas del "Universal LPC Spritesheet Character Generator"
# y las baldosas recortando hojas de OpenGameArt. Todo de a 32 px y oscurecido.
#
#   powershell -File herramientas/armar_lpc.ps1 -lpc <generador> -atlas <terrain_atlas.png>
#              -castillo <lpc_castle_2.png> -mazmorra <dungeonex.png>
#
# De donde sale cada cosa (bajar y pasar las rutas):
#   -lpc       copia de https://github.com/LiberatedPixelCup/Universal-LPC-Spritesheet-Character-Generator
#              (alcanza con spritesheets/ y sheet_definitions/ de las piezas usadas)
#   -atlas     terrain_atlas.png de https://opengameart.org/content/lpc-tile-atlas
#   -castillo  lpc_castle_2.png de https://opengameart.org/content/lpc-castle
#   -mazmorra  dungeonex.png de https://opengameart.org/content/lpc-dungeon-elements
#
# Escribe en assets/lpc/:
#   <personaje>.png + .json   hoja y datos con el formato de Aseprite (fw_anim_load_aseprite):
#                             etiquetas caminar_N, caminar_O, caminar_S, caminar_E, quieto_*,
#                             golpe_*, estocada_*, magia_* y muerte (una sola). Los cuadros
#                             de ataque son mas grandes (armas largas): todos caen en un
#                             cuadro de 192x192 con los pies en el pivote, sin saltar.
#   baldosas.png + .json      para fw_tileset_load, con los mismos numeros de pieza que
#                             tenia la hoja de 0x72 (ver main.c, preparar_baldosas)
#   CREDITOS.txt              autores y licencias de cada pieza (lo piden las licencias)
param(
    [Parameter(Mandatory = $true)][string]$lpc,
    [Parameter(Mandatory = $true)][string]$atlas,
    [Parameter(Mandatory = $true)][string]$castillo,
    [Parameter(Mandatory = $true)][string]$mazmorra,
    [string]$salida = ""        # sin pasar: assets/lpc del juego
)
Add-Type -AssemblyName System.Drawing
if (-not $salida) { $salida = Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) "..\assets\lpc" }
$hojas = Join-Path $lpc "spritesheets"
New-Item -ItemType Directory -Force $salida | Out-Null
$Q = [char]34
$CUADRO = 192                  # el cuadro logico de todos los personajes
$PIES_X = 96; $PIES_Y = 122    # donde caen los pies en ese cuadro (en uno de 64: 32, 58)

# ---- Color: el LPC es alegre; el juego lo quiere sucio y oscuro --------------------
# oscuro: 1 = igual, menos = mas oscuro; gris: 0 = igual, 1 = blanco y negro;
# rojo, verde, azul: cuanto queda de cada canal al final (un tono frio: azul mas alto)
function Matriz($oscuro, $gris, $rojo = 1, $verde = 1, $azul = 1) {
    $lr = 0.299 * $gris; $lg = 0.587 * $gris; $lb = 0.114 * $gris
    $m = New-Object System.Drawing.Imaging.ColorMatrix
    $m.Matrix00 = ($lr + 1 - $gris) * $oscuro * $rojo; $m.Matrix01 = $lr * $oscuro * $verde
    $m.Matrix02 = $lr * $oscuro * $azul
    $m.Matrix10 = $lg * $oscuro * $rojo; $m.Matrix11 = ($lg + 1 - $gris) * $oscuro * $verde
    $m.Matrix12 = $lg * $oscuro * $azul
    $m.Matrix20 = $lb * $oscuro * $rojo; $m.Matrix21 = $lb * $oscuro * $verde
    $m.Matrix22 = ($lb + 1 - $gris) * $oscuro * $azul
    $m.Matrix33 = 1; $m.Matrix44 = 1
    $a = New-Object System.Drawing.Imaging.ImageAttributes
    $a.SetColorMatrix($m)
    return $a
}
function Lienzo($ancho, $alto) {
    $b = New-Object System.Drawing.Bitmap ([int]$ancho), ([int]$alto)
    $g = [System.Drawing.Graphics]::FromImage($b)
    $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
    $g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
    return @($b, $g)
}
# Copia un rectangulo de una imagen a otra (con colores cambiados si se pasan)
function Pegar($g, $img, $sx, $sy, $w, $h, $dx, $dy, $color = $null) {
    $destino = New-Object System.Drawing.Rectangle ([int]$dx), ([int]$dy), ([int]$w), ([int]$h)
    if ($color) {
        $g.DrawImage($img, $destino, [int]$sx, [int]$sy, [int]$w, [int]$h, [System.Drawing.GraphicsUnit]::Pixel, $color)
    } else {
        $origen = New-Object System.Drawing.Rectangle ([int]$sx), ([int]$sy), ([int]$w), ([int]$h)
        $g.DrawImage($img, $destino, $origen, [System.Drawing.GraphicsUnit]::Pixel)
    }
}
function Guardar($bmp, $nombre) {
    $bmp.Save((Join-Path $salida $nombre), [System.Drawing.Imaging.ImageFormat]::Png)
}
function Escribir($nombre, $texto) {
    [System.IO.File]::WriteAllText((Join-Path $salida $nombre), $texto, (New-Object System.Text.UTF8Encoding $false))
}

# =====================================================================================
# Personajes
# =====================================================================================

# Las animaciones: nombre en el juego, en LPC, filas, ms por cuadro, se repite,
# primera columna (caminar empieza en 1: la 0 es parado, que sirve de "quieto")
$animaciones = @(
    @("caminar", "walk", 4, 90, $true, 1), @("quieto", "idle", 4, 450, $true, 0),
    @("golpe", "slash", 4, 70, $false, 0), @("estocada", "thrust", 4, 70, $false, 0),
    @("magia", "spellcast", 4, 90, $false, 0), @("muerte", "hurt", 1, 110, $false, 0)
)
$DIRECCIONES = @("N", "O", "S", "E")     # el orden de las filas en LPC

# Una capa: z (profundidad, la de LPC), d = carpeta con <anim>.png o <anim>/<algo>.png
# (v elige <algo>), o f = archivo fijo por animacion (las armas, que cambian de tamano).
# Tenida: la misma capa con sus colores cambiados (Matriz), antes del color general.
function Capa($z, $d, $v) { @{ z = $z; d = $d; v = $v; f = @{}; color = $null } }
function Fija($z, $archivos) { @{ z = $z; d = $null; v = $null; f = $archivos; color = $null } }
function Tenida($capa, $color) { $otra = $capa.Clone(); $otra.color = $color; return $otra }
$trapo = Matriz 0.42 0.75 1.0 0.92 0.82          # ropa blanca de base: trapo gris pardo
$ahogada = Matriz 0.85 0.45 0.88 1.0 0.94        # piel de ahogado: verdosa y lavada
$oro_viejo = Matriz 0.62 0.55                     # la corona, sin brillo
$invisible = New-Object System.Drawing.Imaging.ImageAttributes   # da la medida, no se ve
$invisible.SetColorMatrix((New-Object System.Drawing.Imaging.ColorMatrix -Property @{ Matrix33 = 0 }))

$espada_larga = @(
    (Capa 9 "weapon/sword/longsword/universal_behind"),
    (Capa 140 "weapon/sword/longsword"),
    (Fija -1 @{ golpe = "weapon/sword/longsword/attack_slash/behind/longsword.png";
                estocada = "weapon/sword/longsword/attack_thrust/behind/longsword.png" }),
    (Fija 150 @{ golpe = "weapon/sword/longsword/attack_slash/longsword.png";
                 estocada = "weapon/sword/longsword/attack_thrust/longsword.png" })
)
$hacha = @(
    (Capa 9 "weapon/blunt/waraxe/behind"),
    (Capa 140 "weapon/blunt/waraxe"),
    (Fija 8 @{ golpe = "weapon/blunt/waraxe/attack_slash/behind/waraxe.png" }),
    (Fija 150 @{ golpe = "weapon/blunt/waraxe/attack_slash/waraxe.png" })
)
$espada_vieja = @(
    (Capa 9 "weapon/sword/arming/universal/bg" "iron"),
    (Capa 140 "weapon/sword/arming/universal/fg" "iron"),
    (Fija 8 @{ golpe = "weapon/sword/arming/attack_slash/bg/iron.png" }),
    (Fija 150 @{ golpe = "weapon/sword/arming/attack_slash/fg/iron.png" })
)
$maza = @(
    (Capa 9 "weapon/blunt/mace/universal_behind"),
    (Capa 140 "weapon/blunt/mace"),
    (Fija 8 @{ golpe = "weapon/blunt/mace/attack_slash/behind/mace.png" }),
    (Fija 150 @{ golpe = "weapon/blunt/mace/attack_slash/mace.png";
                 estocada = "weapon/blunt/mace/thrust/mace.png" })
)
$mayal = @(
    (Capa 9 "weapon/blunt/flail/behind"),
    (Capa 140 "weapon/blunt/flail"),
    (Fija 8 @{ golpe = "weapon/blunt/flail/attack_slash/behind/flail.png" }),
    (Fija 150 @{ golpe = "weapon/blunt/flail/attack_slash/flail.png" })
)
$armadura = @(
    (Capa 15 "feet/armour/plate/male"), (Capa 20 "legs/armour/plate/male"),
    (Capa 60 "torso/armour/plate/male"), (Capa 60 "arms/armour/plate/male")
)
$sombra = Capa 0 "shadow/adult"

# Los personajes: el primero de la lista es el cuerpo (sin el, no hay animacion)
$personajes = [ordered]@{
    heroe = @((Capa 10 "body/bodies/male")) + @($sombra, (Capa 5 "cape/tattered/bg"),
        (Capa 85 "cape/tattered/fg"), (Capa 100 "head/heads/human/male"),
        (Capa 55 "torso/chainmail/male"), (Capa 130 "hat/helmet/greathelm/male")) + $armadura +
        $espada_larga
    ahogado = @((Tenida (Capa 10 "body/bodies/zombie") $ahogada)) + @($sombra,
        (Tenida (Capa 20 "legs/pants/male") $trapo), (Tenida (Capa 100 "head/heads/zombie/adult") $ahogada),
        (Tenida (Capa 130 "hat/cloth/hood/adult") $trapo))
    hueco = @((Capa 10 "body/bodies/skeleton")) + @($sombra, (Capa 100 "head/heads/skeleton/adult"),
        (Capa 130 "hat/helmet/kettle/adult")) + $espada_vieja
    peste = @((Tenida (Capa 10 "body/bodies/zombie") $ahogada)) + @($sombra,
        (Tenida (Capa 20 "legs/pants/male") $trapo), (Tenida (Capa 100 "head/heads/zombie/adult") $ahogada),
        (Capa 130 "hat/cloth/hood_sack/adult"))
    carcelero = @((Capa 10 "body/bodies/male")) + @($sombra, (Capa 100 "head/heads/human/male_gaunt"),
        (Capa 55 "torso/chainmail/male"), (Capa 130 "hat/helmet/close/male")) + $armadura + $hacha
    penitente = @((Tenida (Capa 10 "body/bodies/zombie") $ahogada)) + @($sombra,
        (Tenida (Capa 20 "legs/pants/male") $trapo), (Tenida (Capa 100 "head/heads/zombie/adult") $ahogada),
        (Capa 130 "hat/cloth/hood_sack/adult"), (Tenida (Capa 55 "torso/chainmail/male") $trapo)) + $mayal
    maceador = @((Capa 10 "body/bodies/skeleton")) + @($sombra, (Capa 100 "head/heads/skeleton/adult"),
        (Capa 55 "torso/chainmail/male"), (Capa 130 "hat/helmet/barbuta/male")) + $maza
    caballero_hueco = @((Capa 10 "body/bodies/skeleton")) + @($sombra, (Capa 100 "head/heads/skeleton/adult"),
        (Capa 130 "hat/helmet/greathelm/male"), (Capa 5 "cape/tattered/bg"),
        (Capa 85 "cape/tattered/fg")) + $armadura + $espada_larga
    cazador = @((Capa 10 "body/bodies/male")) + @($sombra, (Capa 100 "head/heads/human/male_gaunt"),
        (Tenida (Capa 20 "legs/pants/male") $trapo), (Capa 60 "torso/armour/leather/male"),
        (Tenida (Capa 130 "hat/cloth/hood/adult") $trapo)) + $espada_vieja
    osario = @((Capa 10 "body/bodies/skeleton")) + @($sombra, (Capa 100 "head/heads/skeleton/adult"),
        (Tenida (Capa 130 "hat/formal/crown/adult") $oro_viejo), (Capa 5 "cape/tattered/bg"),
        (Capa 85 "cape/tattered/fg")) + $armadura + $hacha
    rey = @((Tenida (Capa 10 "body/bodies/zombie") $ahogada)) + @($sombra, (Capa 5 "cape/tattered/bg"),
        (Capa 85 "cape/tattered/fg"), (Tenida (Capa 100 "head/heads/zombie/adult") $ahogada),
        (Tenida (Capa 130 "hat/formal/crown/adult") $oro_viejo)) + $armadura + $espada_larga
}

function Archivo($capa, $juego, $lpc_anim) {
    if ($capa.f.ContainsKey($juego)) { return Join-Path $hojas $capa.f[$juego] }
    if (-not $capa.d) { return $null }
    $carpeta = Join-Path $hojas $capa.d
    $directo = Join-Path $carpeta "$lpc_anim.png"
    if (Test-Path $directo) { return $directo }
    $sub = Join-Path $carpeta $lpc_anim
    if (-not (Test-Path $sub -PathType Container)) { return $null }
    if ($capa.v) {
        $elegido = Join-Path $sub "$($capa.v).png"
        if (Test-Path $elegido) { return $elegido }
    }
    $primero = Get-ChildItem $sub -Filter *.png -File | Sort-Object Name | Select-Object -First 1
    if ($primero) { return $primero.FullName } else { return $null }
}

# Una animacion: todas sus capas en orden, en una hoja de $filas x $cuadros.
# Cuantos cuadros tiene la manda el cuerpo (la primera capa de la lista). Una capa
# sin "quieto" usa el primer cuadro de caminar (si no, la espada desaparece al parar).
function Animacion($capas, $juego, $lpc_anim, $filas) {
    $medida = [System.Drawing.Image]::FromFile((Archivo $capas[0] $juego $lpc_anim))
    $cuadros = [int]($medida.Width / [int]($medida.Height / $filas))
    $medida.Dispose()
    $partes = @()
    foreach ($c in ($capas | Sort-Object { $_.z })) {
        $ruta = Archivo $c $juego $lpc_anim
        $quieta = $false
        if (-not $ruta -and $juego -eq "quieto") {
            $ruta = Archivo $c "caminar" "walk"
            $quieta = $true
        }
        if (-not $ruta) { continue }
        $img = [System.Drawing.Image]::FromFile($ruta)
        $lado = [int]($img.Height / $filas)
        $partes += @{ img = $img; lado = $lado; cuadros = [int]($img.Width / $lado); color = $c.color;
                      quieta = $quieta }
        $script:usadas[$ruta.Substring($hojas.Length + 1).Replace('\', '/')] = $true
    }
    $lado = [int]($partes | ForEach-Object { $_.lado } | Measure-Object -Maximum).Maximum
    $l = Lienzo ($lado * $cuadros) ($lado * $filas)
    foreach ($p in $partes) {
        $borde = [int](($lado - $p.lado) / 2)                         # centrado en el cuadro
        for ($fila = 0; $fila -lt $filas; $fila++) {
            $hasta = if ($p.quieta) { $cuadros } else { [math]::Min($cuadros, $p.cuadros) }
            for ($i = 0; $i -lt $hasta; $i++) {
                $columna = if ($p.quieta) { 0 } else { $i }
                Pegar $l[1] $p.img ($columna * $p.lado) ($fila * $p.lado) $p.lado $p.lado `
                      ($i * $lado + $borde) ($fila * $lado + $borde) $p.color
            }
        }
        $p.img.Dispose()
    }
    $l[1].Dispose()
    return @{ hoja = $l[0]; lado = $lado; cuadros = $cuadros; filas = $filas }
}

# Un cuadro en el formato de Aseprite: su lugar en la hoja y donde cae en el cuadro logico
function Cuadro($x, $y, $lado, $borde, $ms) {
    function C($n) { $Q + $n + $Q + ": " }
    "    { " + (C "frame") + "{ " + (C "x") + $x + ", " + (C "y") + $y + ", " + (C "w") + $lado + ", " +
    (C "h") + $lado + " }, " + (C "spriteSourceSize") + "{ " + (C "x") + $borde + ", " + (C "y") + $borde +
    ", " + (C "w") + $lado + ", " + (C "h") + $lado + " }, " + (C "sourceSize") + "{ " + (C "w") + $CUADRO +
    ", " + (C "h") + $CUADRO + " }, " + (C "duration") + $ms + " }"
}

$color_personajes = Matriz 0.74 0.58 0.96 0.98 1.06     # apagados y frios
$script:usadas = @{}
# Una hoja con todas las animaciones que tiene el cuerpo (la primera capa).
# nombre puede llevar carpeta ("equipo/yelmo"): la imagen va al lado del json.
function HacerHoja($nombre, $capas) {
    $hechas = @()
    foreach ($a in $animaciones) {
        if (-not (Archivo $capas[0] $a[0] $a[1])) { continue }      # el cuerpo no la tiene
        $r = Animacion $capas $a[0] $a[1] $a[2]
        $r.juego = $a[0]; $r.ms = $a[3]; $r.repite = $a[4]; $r.desde = $a[5]
        $hechas += $r
    }
    # Todas en una hoja, una fila de cuadros abajo de la otra
    $ancho = ($hechas | ForEach-Object { $_.lado * $_.cuadros } | Measure-Object -Maximum).Maximum
    $alto = ($hechas | ForEach-Object { $_.lado * $_.filas } | Measure-Object -Sum).Sum
    $l = Lienzo $ancho $alto
    $cuadros = @(); $etiquetas = @(); $y = 0; $caminar = @{}
    foreach ($r in $hechas) {
        Pegar $l[1] $r.hoja 0 0 $r.hoja.Width $r.hoja.Height 0 $y $color_personajes
        $borde = [int](($CUADRO - $r.lado) / 2)
        for ($fila = 0; $fila -lt $r.filas; $fila++) {
            $primero = $cuadros.Count
            for ($i = 0; $i -lt $r.cuadros; $i++) {
                $cuadros += Cuadro ($i * $r.lado) ($y + $fila * $r.lado) $r.lado $borde $r.ms
            }
            $etiqueta = if ($r.filas -eq 1) { $r.juego } else { $r.juego + "_" + $DIRECCIONES[$fila] }
            if ($r.juego -eq "caminar") { $caminar[$DIRECCIONES[$fila]] = $primero }
            $etiquetas += @{ n = $etiqueta; desde = $primero + $r.desde; hasta = $primero + $r.cuadros - 1;
                             repite = $r.repite }
        }
        $y += $r.lado * $r.filas
        $r.hoja.Dispose()
    }
    if (-not ($hechas | Where-Object { $_.juego -eq "quieto" })) {       # sin "quieto": parado
        foreach ($d in $DIRECCIONES) {
            $etiquetas += @{ n = "quieto_$d"; desde = $caminar[$d]; hasta = $caminar[$d]; repite = $true }
        }
    }
    $l[1].Dispose()
    Guardar $l[0] "$nombre.png"
    $l[0].Dispose()
    $textos = $etiquetas | ForEach-Object {
        $r = if ($_.repite) { "" } else { ", " + $Q + "repeat" + $Q + ": " + $Q + "1" + $Q }
        "      { " + $Q + "name" + $Q + ": " + $Q + $_.n + $Q + ", " + $Q + "from" + $Q + ": " + $_.desde + ", " +
        $Q + "to" + $Q + ": " + $_.hasta + ", " + $Q + "direction" + $Q + ": " + $Q + "forward" + $Q + $r + " }"
    }
    $pivote = "      { " + $Q + "name" + $Q + ": " + $Q + "pies" + $Q + ", " + $Q + "keys" + $Q + ": [ { " + $Q +
              "frame" + $Q + ": 0, " + $Q + "bounds" + $Q + ": { " + $Q + "x" + $Q + ": 0, " + $Q + "y" + $Q +
              ": 0, " + $Q + "w" + $Q + ": $CUADRO, " + $Q + "h" + $Q + ": $CUADRO }, " + $Q + "pivot" + $Q +
              ": { " + $Q + "x" + $Q + ": $PIES_X, " + $Q + "y" + $Q + ": $PIES_Y } } ] }"
    $json = "{`n  " + $Q + "frames" + $Q + ": [`n" + ($cuadros -join ",`n") + "`n  ],`n  " + $Q + "meta" + $Q +
            ": {`n    " + $Q + "image" + $Q + ": " + $Q + (Split-Path -Leaf "$nombre.png") + $Q + ",`n    " + $Q + "frameTags" + $Q +
            ": [`n" + ($textos -join ",`n") + "`n    ],`n    " + $Q + "slices" + $Q + ": [`n" + $pivote +
            "`n    ]`n  }`n}`n"
    Escribir "$nombre.json" $json
    Write-Output ("{0,-10} {1} cuadros, {2} animaciones, hoja de {3}x{4}" -f $nombre, $cuadros.Count,
                  $etiquetas.Count, $ancho, $alto)
}

foreach ($nombre in $personajes.Keys) { HacerHoja $nombre $personajes[$nombre] }

# =====================================================================================
# Equipo: el portador desnudo (cuerpo, cabeza y calzas) y cada pieza en su hoja, con
# los mismos cuadros, para pegarlas con fw_anim_attach. Lo que en LPC va detras del
# cuerpo (z < 10: la capa, la parte de atras del arma) sale en otra hoja "_atras".
# equipo/indice.json dice que hojas tiene cada pieza y a que profundidad van.
# =====================================================================================
$cuerpo_base = Capa 10 "body/bodies/male"
$equipo = [ordered]@{
    capucha    = @((Tenida (Capa 130 "hat/cloth/hood/adult") $trapo))
    capacete   = @((Capa 130 "hat/helmet/kettle/adult"))
    yelmo      = @((Capa 130 "hat/helmet/close/male"))
    gran_yelmo = @((Capa 130 "hat/helmet/greathelm/male"))
    cuero      = @((Capa 60 "torso/armour/leather/male"))
    cota       = @((Capa 55 "torso/chainmail/male"))
    coraza     = @((Capa 60 "torso/armour/plate/male"), (Capa 60 "arms/armour/plate/male"))
    grebas     = @((Capa 15 "feet/armour/plate/male"), (Capa 20 "legs/armour/plate/male"))
    capa       = @((Capa 5 "cape/tattered/bg"), (Capa 85 "cape/tattered/fg"))
    espada_larga = $espada_larga
    espada_vieja = $espada_vieja
    hacha      = $hacha
    maza       = $maza
    mayal      = $mayal
}
New-Item -ItemType Directory -Force (Join-Path $salida "equipo") | Out-Null
HacerHoja "equipo/cuerpo" (@($cuerpo_base, $sombra, (Capa 100 "head/heads/human/male"),
                            (Tenida (Capa 20 "legs/pants/male") $trapo)))
$indice = @()
foreach ($pieza in $equipo.Keys) {
    $medida = Tenida $cuerpo_base $invisible               # da los cuadros, no se ve
    $atras = @($equipo[$pieza] | Where-Object { $_.z -lt 10 })
    $adelante = @($equipo[$pieza] | Where-Object { $_.z -ge 10 })
    $hojas_pieza = @()
    if ($adelante.Count) {
        HacerHoja "equipo/$pieza" (@($medida) + $adelante)
        $z = ($adelante | ForEach-Object { $_.z } | Measure-Object -Minimum).Minimum
        $hojas_pieza += "{ " + $Q + "hoja" + $Q + ": " + $Q + "$pieza.json" + $Q + ", " + $Q + "profundidad" + $Q + ": $z }"
    }
    if ($atras.Count) {
        HacerHoja "equipo/${pieza}_atras" (@($medida) + $atras)
        $z = ($atras | ForEach-Object { $_.z } | Measure-Object -Minimum).Minimum - 10
        $hojas_pieza += "{ " + $Q + "hoja" + $Q + ": " + $Q + "${pieza}_atras.json" + $Q + ", " + $Q + "profundidad" + $Q + ": $z }"
    }
    $indice += "    { " + $Q + "nombre" + $Q + ": " + $Q + $pieza + $Q + ", " + $Q + "hojas" + $Q + ": [ " +
               ($hojas_pieza -join ", ") + " ] }"
}
Escribir "equipo/indice.json" ("{`n  " + $Q + "piezas" + $Q + ": [`n" + ($indice -join ",`n") + "`n  ]`n}`n")

# =====================================================================================
# Baldosas (32 px). Los numeros son los mismos de la hoja anterior:
#   0-7 piso, 8-11 pared (segun que lado da al piso), 12 huesos, 13 escalera de salida,
#   14 columna, 15-17 pila del altar (animada), 19-20 frentes con ventana o estandarte
# Cada una: x en la hoja, ancho, alto y ancla (el centro de su casilla).
# =====================================================================================
$img_atlas = [System.Drawing.Image]::FromFile($atlas)
$img_castillo = [System.Drawing.Image]::FromFile($castillo)
$img_mazmorra = [System.Drawing.Image]::FromFile($mazmorra)
$l = Lienzo 1024 128
$g = $l[1]
$piezas = @()
$x = 0
function Pieza($id, $ancho, $alto, $ax, $ay) {
    $script:piezas += @{ id = $id; x = $script:x; w = $ancho; h = $alto; ox = $ax; oy = $ay }
    $script:x += $ancho
    return ($script:x - $ancho)
}
# losas de castillo (juntas finas, se repiten sin que se note la grilla); las ultimas, rotas
$piso = @(@(928, 352), @(928, 320), @(960, 320), @(960, 352), @(960, 416), @(992, 416), @(960, 448), @(992, 480))
for ($i = 0; $i -lt 8; $i++) {
    $px = Pieza $i 32 32 16 16
    Pegar $g $img_atlas $piso[$i][0] $piso[$i][1] 32 32 $px 0
}
# La pared: arriba, solo el borde de piedra (lo de adentro queda oscuro); abajo, el frente
# de ladrillos. El borde sale de la muralla del castillo (castle 160,16: 32x12).
function Borde_arriba($dx, $dy) { Pegar $g $img_castillo 160 16 32 12 $dx $dy }
function Frente($dx, $dy) { Pegar $g $img_castillo 256 256 32 32 $dx $dy }
$px = Pieza 8 32 64 16 48                       # piso abajo: borde y frente
Borde_arriba $px 20; Frente $px 32
# Bordes a los costados: el mismo borde, girado
$tira = New-Object System.Drawing.Bitmap 32, 12
$gt = [System.Drawing.Graphics]::FromImage($tira)
Pegar $gt $img_castillo 160 16 32 12 0 0
$gt.Dispose()
$der = $tira.Clone(); $der.RotateFlip([System.Drawing.RotateFlipType]::Rotate90FlipNone)
$izq = $tira.Clone(); $izq.RotateFlip([System.Drawing.RotateFlipType]::Rotate270FlipNone)
$px = Pieza 9 32 32 16 16; $g.DrawImage($der, $px + 20, 0, 12, 32)      # piso a la derecha
$px = Pieza 10 32 32 16 16; $g.DrawImage($izq, $px, 0, 12, 32)          # piso a la izquierda
$px = Pieza 11 32 32 16 16; Borde_arriba $px 0                          # piso arriba
$px = Pieza 12 32 32 16 16; Pegar $g $img_mazmorra 64 288 32 32 $px 0   # huesos
$px = Pieza 13 32 32 16 16; Pegar $g $img_atlas 864 256 32 32 $px 0     # escalera que baja
$px = Pieza 14 32 128 16 112; Pegar $g $img_atlas 448 384 32 128 $px 0  # columna
for ($i = 15; $i -le 17; $i++) {                                         # pila del altar
    $px = Pieza $i 32 64 16 48
    Pegar $g $img_atlas 544 384 32 64 $px 0
    $brillo = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(40 + ($i - 15) * 30, 120, 170, 255))
    $g.FillEllipse($brillo, $px + 8, 6 + ($i - 15), 16, 6)                # el agua de la pila
    $brillo.Dispose()
}
$px = Pieza 19 32 64 16 48                      # frente con una ventana con reja
Borde_arriba $px 20; Frente $px 32; Pegar $g $img_castillo 164 84 24 26 ($px + 4) 36
$px = Pieza 20 32 64 16 48                      # frente con un estandarte
Borde_arriba $px 20; Frente $px 32; Pegar $g $img_castillo 416 96 32 64 $px 14
$g.Dispose()
$img_atlas.Dispose(); $img_castillo.Dispose(); $img_mazmorra.Dispose(); $tira.Dispose(); $der.Dispose(); $izq.Dispose()

$ancho = $x
$m = Lienzo $ancho 128
Pegar $m[1] $l[0] 0 0 $ancho 128 0 0 (Matriz 0.56 0.72 1.0 1.0 1.05)
$m[1].Dispose(); $l[0].Dispose()
Guardar $m[0] "baldosas.png"
$m[0].Dispose()
$lineas = $piezas | ForEach-Object {
    "    { " + $Q + "id" + $Q + ": " + $_.id + ", " + $Q + "x" + $Q + ": " + $_.x + ", " + $Q + "y" + $Q + ": 0, " +
    $Q + "w" + $Q + ": " + $_.w + ", " + $Q + "h" + $Q + ": " + $_.h + ", " + $Q + "ox" + $Q + ": " + $_.ox + ", " +
    $Q + "oy" + $Q + ": " + $_.oy + " }"
}
Escribir "baldosas.json" ("{`n  " + $Q + "image" + $Q + ": " + $Q + "baldosas.png" + $Q + ", " + $Q + "tile_w" + $Q +
    ": 32, " + $Q + "tile_h" + $Q + ": 32,`n  " + $Q + "tiles" + $Q + ": [`n" + ($lineas -join ",`n") + "`n  ]`n}`n")
Write-Output ("baldosas   {0} piezas, hoja de {1}x128" -f $piezas.Count, $ancho)

# =====================================================================================
# Creditos: los de sheet_definitions de cada pieza de personaje usada, y los de las hojas
# =====================================================================================
$creditos = @{}
Get-ChildItem (Join-Path $lpc "sheet_definitions") -Recurse -Filter *.json | ForEach-Object {
    try { $def = Get-Content $_.FullName -Raw -Encoding UTF8 | ConvertFrom-Json } catch { return }
    foreach ($c in @($def.credits)) {
        if (-not $c.file) { continue }
        foreach ($u in $script:usadas.Keys) {
            if ($u.StartsWith($c.file + "/") -and -not $creditos.ContainsKey($c.file)) { $creditos[$c.file] = $c }
        }
    }
}
$texto = @(
    "Arte del juego: Liberated Pixel Cup (LPC) y sus continuaciones, armado con",
    "herramientas/armar_lpc.ps1 (los colores estan oscurecidos por el script).",
    "Cada pieza se puede usar bajo cualquiera de las licencias que lista; las que",
    "piden compartir igual (CC-BY-SA, GPL) alcanzan al arte, no al codigo del juego.",
    "",
    "== Baldosas ==",
    "- terrain_atlas.png (LPC Tile Atlas, https://opengameart.org/content/lpc-tile-atlas)",
    "  Autores: Lanea Zimmerman (Sharm), Stephen Challener (Redshrike), Charles Sanchez",
    "  (CharlesGabriel), Manuel Riecke (MrBeast), Daniel Armstrong (HughSpectrum), Casper",
    "  Nilsson, Daniel Eddeland, Johann Charlot, Skyler Robert Colladay (el detalle de que",
    "  hizo cada uno esta en ATRIBUCION_ATLAS.txt, copia del que trae el paquete)",
    "  Licencias: CC-BY-SA 3.0, GPL 3.0",
    "- lpc_castle_2.png (LPC Castle, https://opengameart.org/content/lpc-castle)",
    "  Autora: Lanea Zimmerman (Sharm). Licencia: CC-BY 3.0",
    "- dungeonex.png (LPC Dungeon Elements, https://opengameart.org/content/lpc-dungeon-elements)",
    "  Arte: Lanea Zimmerman (Sharm); encargado por William Thompson (William.Thompsonj).",
    "  Licencias: CC-BY 3.0, CC-BY 4.0",
    "",
    "== Personajes (Universal LPC Spritesheet Character Generator,",
    "   https://github.com/LiberatedPixelCup/Universal-LPC-Spritesheet-Character-Generator) =="
)
foreach ($f in ($creditos.Keys | Sort-Object)) {
    $c = $creditos[$f]
    $texto += "- $f"
    $texto += "  Autores: " + (@($c.authors) -join ", ")
    $texto += "  Licencias: " + (@($c.licenses) -join ", ")
    foreach ($u in @($c.urls)) { $texto += "  $u" }
}
$sin = @($script:usadas.Keys | Where-Object { $u = $_; -not ($creditos.Keys | Where-Object { $u.StartsWith($_ + "/") }) })
if ($sin.Count) { $texto += ""; $texto += "Sin credito encontrado (revisar):"; $texto += $sin | Sort-Object }
Escribir "CREDITOS.txt" (($texto -join "`n") + "`n")
$atribucion = Join-Path (Split-Path $atlas) "Attribution.txt"
if (Test-Path $atribucion) { Copy-Item $atribucion (Join-Path $salida "ATRIBUCION_ATLAS.txt") }
Write-Output ("creditos   {0} piezas de personajes, {1} con credito" -f $script:usadas.Count, $creditos.Count)
