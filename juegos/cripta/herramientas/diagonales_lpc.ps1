# diagonales_lpc.ps1 - Agrega las 4 direcciones diagonales a hojas LPC (que traen solo 4).
#
# LPC dibuja cada animacion de frente (S), de espaldas (N) y de costado (E, O). Las
# diagonales salen de las que hay, con la misma cuenta para el cuerpo y para cada pieza
# de equipo (asi siguen alineadas):
#
# GIRAR (caminar, quieto, magia...): la vista de frente o de espaldas se gira hacia el
#   costado. El centro de la figura (cara, pecho) se corre hacia ese lado con una curva
#   suave y la figura se angosta un poco; los bordes (brazos, armas colgando) casi no se
#   mueven. Es una curva y no un cilindro entero para no estirar la ropa de atras.
#   caminar_S -> caminar_SE y caminar_SO; caminar_N -> caminar_NE y caminar_NO (de
#   espaldas, girar al este corre la espalda al oeste: se gira al reves)
#
# DOBLAR (los golpes: -Golpes): el golpe de costado (E u O), con el arco del arma doblado
#   hacia abajo (SE, SO) o hacia arriba (NE, NO). Solo se mueve lo que esta afuera del
#   cuerpo (el arma y su arco), cada columna entera: el cuerpo y las manos no se tocan,
#   asi el arma sigue en la mano y el tajo sale en diagonal.
#
# Los cuadros nuevos se agregan abajo de la hoja (.png) y al .json de Aseprite, con sus
# etiquetas. Si la hoja ya tenia diagonales, primero se sacan (se pueden rehacer).
#
# Uso: diagonales_lpc.ps1 -Carpeta assets/lpc2 [-Radio 24] [-Corrimiento 0.3]
#      [-Angosto 0.94] [-Doblez 32] [-Golpes '^(golpe|estocada)$']
#      (todas las .json de la carpeta que tengan una .png con el mismo nombre)
param(
    [Parameter(Mandatory = $true)][string]$Carpeta,
    [double]$Radio = 24,          # medio ancho del cuerpo, en pixeles de la hoja
    [double]$Corrimiento = 0.3,   # cuanto se corre el centro, en radios
    [double]$Angosto = 0.94,      # de costado se ve un poco mas angosto
    [double]$Doblez = 32,         # grados que se dobla el arco del arma en los golpes
    [string]$Golpes = '^(golpe|estocada)$'
)
$ErrorActionPreference = 'Stop'

Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;

public static class Diagonal {
    static int[] Leer(Bitmap hoja, Rectangle r) {
        var d = hoja.LockBits(r, ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
        var p = new int[r.Width * r.Height];
        for (int j = 0; j < r.Height; j++)
            Marshal.Copy(IntPtr.Add(d.Scan0, j * d.Stride), p, j * r.Width, r.Width);
        hoja.UnlockBits(d);
        return p;
    }

    static Bitmap Escribir(int[] p, int w, int h) {
        var b = new Bitmap(Math.Max(1, w), Math.Max(1, h), PixelFormat.Format32bppArgb);
        var d = b.LockBits(new Rectangle(0, 0, b.Width, b.Height), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
        for (int j = 0; j < h; j++)
            Marshal.Copy(p, j * w, IntPtr.Add(d.Scan0, j * d.Stride), w);
        b.UnlockBits(d);
        return b;
    }

    /* Recorta las columnas y filas vacias de un cuadro de ancho x alto */
    static Bitmap Recortar(int[] p, int ancho, int alto, ref int x, ref int y) {
        int x0 = ancho, x1 = -1, y0 = alto, y1 = -1;
        for (int j = 0; j < alto; j++)
            for (int i = 0; i < ancho; i++)
                if (((p[j * ancho + i] >> 24) & 255) != 0) {
                    x0 = Math.Min(x0, i); x1 = Math.Max(x1, i);
                    y0 = Math.Min(y0, j); y1 = Math.Max(y1, j);
                }
        if (x1 < 0) { x0 = 0; x1 = 0; y0 = 0; y1 = 0; }
        int w = x1 - x0 + 1, h = y1 - y0 + 1;
        var q = new int[w * h];
        for (int j = 0; j < h; j++)
            Array.Copy(p, (y0 + j) * ancho + x0, q, j * w, w);
        x += x0;
        y += y0;
        return Escribir(q, w, h);
    }

    /* GIRAR: la columna u (relativa al centro) del cuadro nuevo muestra la columna
     * u / angosto - corrimiento * campana(u) del original */
    public static Bitmap Girar(Bitmap hoja, Rectangle cuadro, int x0, int y0, int centro,
                               double r, double corrimiento, double angosto,
                               out int nuevo_x, out int nuevo_y) {
        var p = Leer(hoja, cuadro);
        int margen = (int)Math.Ceiling(r);
        int ancho = cuadro.Width + 2 * margen;
        var salida = new int[ancho * cuadro.Height];
        double campana = 1.5 * r;
        for (int i = 0; i < ancho; i++) {
            double u = x0 - margen + i + 0.5 - centro;
            double w = Math.Abs(u) < campana ? Math.Pow(Math.Cos(Math.PI * u / (2 * campana)), 2) : 0;
            double fuente = u / angosto - corrimiento * w;
            int origen = (int)Math.Floor(fuente + centro) - x0;
            if (origen < 0 || origen >= cuadro.Width) continue;
            for (int j = 0; j < cuadro.Height; j++)
                salida[j * ancho + i] = p[j * cuadro.Width + origen];
        }
        nuevo_x = x0 - margen;
        nuevo_y = y0;
        return Recortar(salida, ancho, cuadro.Height, ref nuevo_x, ref nuevo_y);
    }

    /* DOBLAR: cada columna afuera del cuerpo (|u| > r) baja (o sube) segun lo lejos que
     * esta: el arco del arma gira alrededor del borde del cuerpo */
    public static Bitmap Doblar(Bitmap hoja, Rectangle cuadro, int x0, int y0, int centro,
                                double r, double pendiente, out int nuevo_x, out int nuevo_y) {
        var p = Leer(hoja, cuadro);
        int max = (int)Math.Ceiling(Math.Abs(pendiente) * (cuadro.Width + Math.Abs(x0 - centro)));
        int alto = cuadro.Height + 2 * max;
        var salida = new int[cuadro.Width * alto];
        for (int i = 0; i < cuadro.Width; i++) {
            double u = x0 + i + 0.5 - centro;
            double afuera = u > r ? u - r : (u < -r ? u + r : 0);
            int baja = (int)Math.Round(pendiente * afuera) + max;
            for (int j = 0; j < cuadro.Height; j++) {
                int c = p[j * cuadro.Width + i];
                if (((c >> 24) & 255) != 0) salida[(j + baja) * cuadro.Width + i] = c;
            }
        }
        nuevo_x = x0;
        nuevo_y = y0 - max;
        return Recortar(salida, cuadro.Width, alto, ref nuevo_x, ref nuevo_y);
    }
}
'@

$pendiente = [Math]::Tan($Doblez * [Math]::PI / 180)
# Desde que vista sale cada diagonal, y hacia donde: girando (+ al este) o doblando
# (+ baja lo que esta a la derecha)
$diagonales = @(
    @{ Hacia = 'SE'; Gira = 'S'; Sentido = 1;  Dobla = 'E'; Pendiente = $pendiente },
    @{ Hacia = 'SO'; Gira = 'S'; Sentido = -1; Dobla = 'O'; Pendiente = -$pendiente },
    @{ Hacia = 'NE'; Gira = 'N'; Sentido = -1; Dobla = 'E'; Pendiente = -$pendiente },
    @{ Hacia = 'NO'; Gira = 'N'; Sentido = 1;  Dobla = 'O'; Pendiente = $pendiente }
)

foreach ($json in Get-ChildItem -Path $Carpeta -Filter *.json) {
    $png = [IO.Path]::ChangeExtension($json.FullName, '.png')
    if (-not (Test-Path $png)) { continue }
    $datos = Get-Content -Raw -Encoding UTF8 $json.FullName | ConvertFrom-Json
    $todas = @($datos.meta.frameTags)
    $viejas = @($todas | Where-Object { $_.name -match '_(SE|SO|NE|NO)$' })
    $etiquetas = @($todas | Where-Object { $_.name -notmatch '_(SE|SO|NE|NO)$' })
    $cuadros = [Collections.ArrayList]@($datos.frames)
    $original = New-Object System.Drawing.Bitmap $png
    $alto_hoja = $original.Height
    if ($viejas.Count -gt 0) {          # las diagonales de antes estan al final: afuera
        $primero = ($viejas | Measure-Object -Property from -Minimum).Minimum
        $cuadros.RemoveRange($primero, $cuadros.Count - $primero)
        $alto_hoja = ($cuadros | ForEach-Object { $_.frame.y + $_.frame.h } | Measure-Object -Maximum).Maximum
    }
    $hoja = $original.Clone((New-Object System.Drawing.Rectangle 0, 0, $original.Width, $alto_hoja), $original.PixelFormat)
    $original.Dispose()
    $porNombre = @{}
    foreach ($e in $etiquetas) { $porNombre[$e.name] = $e }
    $nuevos = @()
    $nuevas_etiquetas = @()
    $bases = $etiquetas | ForEach-Object { if ($_.name -match '^(.*)_(S|N|E|O)$') { $Matches[1] } } | Sort-Object -Unique
    foreach ($nombre in $bases) {
        foreach ($d in $diagonales) {
            $golpe = $nombre -match $Golpes
            $desde_etiqueta = if ($golpe) { $porNombre["$($nombre)_$($d.Dobla)"] } else { $porNombre["$($nombre)_$($d.Gira)"] }
            if (-not $desde_etiqueta) { continue }
            $desde = $cuadros.Count + $nuevos.Count
            for ($k = $desde_etiqueta.from; $k -le $desde_etiqueta.to; $k++) {
                $c = $cuadros[$k]
                $rect = New-Object System.Drawing.Rectangle $c.frame.x, $c.frame.y, $c.frame.w, $c.frame.h
                $centro = [int]($c.sourceSize.w / 2)
                $x = 0; $y = 0
                if ($golpe) {
                    $img = [Diagonal]::Doblar($hoja, $rect, $c.spriteSourceSize.x, $c.spriteSourceSize.y,
                                              $centro, $Radio, $d.Pendiente, [ref]$x, [ref]$y)
                } else {
                    $img = [Diagonal]::Girar($hoja, $rect, $c.spriteSourceSize.x, $c.spriteSourceSize.y,
                                             $centro, $Radio, $d.Sentido * $Corrimiento * $Radio,
                                             $Angosto, [ref]$x, [ref]$y)
                }
                $nuevos += @{ Imagen = $img; X = $x; Y = $y; Base = $c }
            }
            $nuevas_etiquetas += [pscustomobject]@{
                name = "$($nombre)_$($d.Hacia)"; from = $desde
                to = $desde + ($desde_etiqueta.to - $desde_etiqueta.from); direction = $desde_etiqueta.direction
            }
        }
    }
    # Los cuadros nuevos, en filas debajo de la hoja
    $ancho = $hoja.Width
    $x = 0; $y = $hoja.Height; $alto_fila = 0
    foreach ($n in $nuevos) {
        if ($x + $n.Imagen.Width + 1 -gt $ancho) { $x = 0; $y += $alto_fila + 1; $alto_fila = 0 }
        $n.Lugar = New-Object System.Drawing.Point $x, $y
        $x += $n.Imagen.Width + 1
        $alto_fila = [Math]::Max($alto_fila, $n.Imagen.Height)
    }
    $final = New-Object System.Drawing.Bitmap $ancho, ($y + $alto_fila + 1), ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($final)
    $g.CompositingMode = [System.Drawing.Drawing2D.CompositingMode]::SourceCopy
    $g.DrawImage($hoja, 0, 0, $hoja.Width, $hoja.Height)
    foreach ($n in $nuevos) {
        $g.DrawImage($n.Imagen, $n.Lugar.X, $n.Lugar.Y, $n.Imagen.Width, $n.Imagen.Height)
        [void]$cuadros.Add([pscustomobject]@{
            frame = [pscustomobject]@{ x = $n.Lugar.X; y = $n.Lugar.Y; w = $n.Imagen.Width; h = $n.Imagen.Height }
            spriteSourceSize = [pscustomobject]@{ x = $n.X; y = $n.Y; w = $n.Imagen.Width; h = $n.Imagen.Height }
            sourceSize = $n.Base.sourceSize
            duration = $n.Base.duration
        })
        $n.Imagen.Dispose()
    }
    $g.Dispose()
    $hoja.Dispose()
    $final.Save($png, [System.Drawing.Imaging.ImageFormat]::Png)
    $final.Dispose()
    $datos.frames = $cuadros.ToArray()
    $datos.meta.frameTags = $etiquetas + $nuevas_etiquetas
    $texto = $datos | ConvertTo-Json -Depth 12 -Compress
    [IO.File]::WriteAllText($json.FullName, $texto, (New-Object System.Text.UTF8Encoding $false))
    Write-Host "$($json.Name): $($nuevos.Count) cuadros diagonales"
}
