# diagonales_lpc.ps1 - Agrega las 4 direcciones diagonales a hojas LPC (que traen solo 4).
#
# LPC dibuja cada animacion de frente (S), de espaldas (N) y de costado (E, O). Las
# diagonales salen de girar la de frente o la de espaldas: la figura se piensa envuelta
# en un cilindro vertical (de radio -Radio) que gira -Grados hacia el costado. Lo de
# adelante se corre hacia ese lado y se angosta, lo de atras se ensancha, y lo que sale
# del cilindro (brazos, armas) se mueve con su borde. Solo cambian las columnas: los pies
# y las alturas quedan donde estaban, asi el cuerpo y cada pieza de equipo (que pasan por
# la misma cuenta) siguen alineados.
#
#   caminar_S -> caminar_SE (gira hacia el este) y caminar_SO (hacia el oeste)
#   caminar_N -> caminar_NE y caminar_NO (de espaldas, girar al este corre la espalda al
#                oeste: se gira al reves)
#
# Los cuadros nuevos se agregan abajo de la hoja (.png) y al .json de Aseprite, con sus
# etiquetas. Una hoja que ya tiene diagonales se deja como esta.
#
# Uso: diagonales_lpc.ps1 -Carpeta assets/lpc2 [-Radio 24] [-Grados 35]
#      (todas las .json de la carpeta que tengan una .png con el mismo nombre)
param(
    [Parameter(Mandatory = $true)][string]$Carpeta,
    [double]$Radio = 24,
    [double]$Grados = 35
)
$ErrorActionPreference = 'Stop'

Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;

public static class Diagonal {
    /* La columna de origen (relativa al centro) de la columna u del cuadro girado */
    static double Origen(double u, double r, double t) {
        if (t < 0) return -Origen(-u, r, -t);
        double borde = r * Math.Cos(t);
        if (u < -borde || u > r) return u - (r - borde);
        double s = Math.Max(-1, Math.Min(1, u / r));
        return r * Math.Sin(Math.Asin(s) - t);
    }

    /* Gira un cuadro recortado. x0: donde empieza en el lienzo; centro: el eje de la
     * figura en el lienzo. Devuelve el cuadro nuevo (recortado) y su x en el lienzo. */
    public static Bitmap Girar(Bitmap hoja, Rectangle cuadro, int x0, int centro, double r,
                               double t, out int nuevo_x) {
        int margen = (int)Math.Ceiling(r);
        int ancho = cuadro.Width + 2 * margen;
        int alto = cuadro.Height;
        var salida = new int[ancho * alto];
        int primera = ancho, ultima = -1;
        for (int i = 0; i < ancho; i++) {
            int x = x0 - margen + i;                     /* columna en el lienzo */
            double u = x + 0.5 - centro;
            int origen = (int)Math.Floor(Origen(u, r, t) + centro) - x0;
            if (origen < 0 || origen >= cuadro.Width) continue;
            bool algo = false;
            for (int j = 0; j < alto; j++) {
                Color c = hoja.GetPixel(cuadro.X + origen, cuadro.Y + j);
                if (c.A == 0) continue;
                salida[j * ancho + i] = c.ToArgb();
                algo = true;
            }
            if (algo) { primera = Math.Min(primera, i); ultima = Math.Max(ultima, i); }
        }
        if (ultima < 0) { primera = 0; ultima = 0; }
        int w = ultima - primera + 1;
        var b = new Bitmap(w, alto, PixelFormat.Format32bppArgb);
        for (int j = 0; j < alto; j++)
            for (int i = 0; i < w; i++)
                b.SetPixel(i, j, Color.FromArgb(salida[j * ancho + primera + i]));
        nuevo_x = x0 - margen + primera;
        return b;
    }
}
'@

$rad = $Grados * [Math]::PI / 180
$giros = @(
    @{ Desde = 'S'; Hacia = 'SE'; Angulo = $rad },
    @{ Desde = 'S'; Hacia = 'SO'; Angulo = -$rad },
    @{ Desde = 'N'; Hacia = 'NE'; Angulo = -$rad },
    @{ Desde = 'N'; Hacia = 'NO'; Angulo = $rad }
)

foreach ($json in Get-ChildItem -Path $Carpeta -Filter *.json) {
    $png = [IO.Path]::ChangeExtension($json.FullName, '.png')
    if (-not (Test-Path $png)) { continue }
    $datos = Get-Content -Raw -Encoding UTF8 $json.FullName | ConvertFrom-Json
    $etiquetas = @($datos.meta.frameTags)
    if ($etiquetas | Where-Object { $_.name -match '_(SE|SO|NE|NO)$' }) {
        Write-Host "ya tiene diagonales: $($json.Name)"
        continue
    }
    $cuadros = [Collections.ArrayList]@($datos.frames)
    $hoja = New-Object System.Drawing.Bitmap $png
    $nuevos = @()                       # @{ Imagen; X; Y; Base } por cuadro nuevo
    $nuevas_etiquetas = @()
    foreach ($etiqueta in $etiquetas) {
        if ($etiqueta.name -notmatch '^(.*)_(S|N)$') { continue }
        $nombre = $Matches[1]
        $lado = $Matches[2]
        foreach ($giro in $giros | Where-Object { $_.Desde -eq $lado }) {
            $desde = $cuadros.Count + $nuevos.Count
            for ($k = $etiqueta.from; $k -le $etiqueta.to; $k++) {
                $c = $cuadros[$k]
                $rect = New-Object System.Drawing.Rectangle $c.frame.x, $c.frame.y, $c.frame.w, $c.frame.h
                $centro = [int]($c.sourceSize.w / 2)
                $x = 0
                $img = [Diagonal]::Girar($hoja, $rect, $c.spriteSourceSize.x, $centro, $Radio,
                                         $giro.Angulo, [ref]$x)
                $nuevos += @{ Imagen = $img; X = $x; Y = $c.spriteSourceSize.y; Base = $c }
            }
            $nuevas_etiquetas += [pscustomobject]@{
                name = "$($nombre)_$($giro.Hacia)"; from = $desde
                to = $desde + ($etiqueta.to - $etiqueta.from); direction = $etiqueta.direction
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
    Write-Host "$($json.Name): $($nuevos.Count) cuadros nuevos"
}
