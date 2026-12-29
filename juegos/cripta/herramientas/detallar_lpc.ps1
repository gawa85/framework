# detallar_lpc.ps1 - Redibuja hojas LPC al doble de pixeles, mas serias.
#
# Por cada cuadro de 64x64:
#   1. Scale2x: lo agranda al doble sin borronear (las diagonales quedan redondas).
#   2. Proporciones: la cabeza se achica y el cuerpo se estira hacia arriba (menos
#      "cabezon", mas figura de persona). Las filas de cuello y tobillo se miden en la
#      hoja base (el cuerpo), asi todas las piezas de equipo quedan alineadas.
#   3. Tinta: contorno oscuro, lineas internas donde cambia el brillo y luz de arriba a
#      la izquierda.
# Cada cuadro tiene un cuarto mas de lugar arriba (para lo que se estira); si una hoja igual
# no entra (una corona alta) se estira menos, parejo en toda la hoja. Despues se recorta a lo
# dibujado y se empaqueta (el .json de Aseprite guarda donde quedo y cuanto se recorto), asi
# la memoria de video no se llena de vacio. En el juego se dibuja a escala 0.5 con
# fw_set_pixel_detail(2).
#
# Uso: detallar_lpc.ps1 -Origen carpeta -Destino carpeta -Base cuerpo.json [-Hojas a.json,b.json]
#      (sin -Hojas: todas las .json de la carpeta que tengan una .png con el mismo nombre)
param(
    [Parameter(Mandatory = $true)][string]$Origen,
    [Parameter(Mandatory = $true)][string]$Destino,
    [Parameter(Mandatory = $true)][string]$Base,
    [string[]]$Hojas = @(),
    [string]$Armas = '^(espada|hacha|maza|mayal|arco|lanza|baculo)',   # hojas sin cabeza: se estiran enteras
    [double]$Cabeza = 0.56,      # tamano de la cabeza
    [double]$Cuerpo = 1.82,      # alto del cuerpo (cuello a tobillo)
    [double]$Tinta = 0.30,       # brillo del contorno
    [double]$Linea = 0.74,       # brillo de las lineas internas
    [double]$Luz = 0.20          # cuanto brilla el lado de la luz y se apaga el otro
)
$ErrorActionPreference = 'Stop'

Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;

public static class Detallar {
    public static int[] Leer(Bitmap b) {
        var d = b.LockBits(new Rectangle(0, 0, b.Width, b.Height), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
        var p = new int[b.Width * b.Height];
        Marshal.Copy(d.Scan0, p, 0, p.Length);
        b.UnlockBits(d);
        return p;
    }
    public static Bitmap Escribir(int[] p, int w, int h) {
        var b = new Bitmap(w, h, PixelFormat.Format32bppArgb);
        var d = b.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
        Marshal.Copy(p, 0, d.Scan0, p.Length);
        b.UnlockBits(d);
        return b;
    }
    static int A(int c) { return (c >> 24) & 255; }
    static bool Igual(int a, int b) {
        bool va = A(a) < 128, vb = A(b) < 128;
        if (va || vb) return va == vb;
        int dr = ((a >> 16) & 255) - ((b >> 16) & 255), dg = ((a >> 8) & 255) - ((b >> 8) & 255), db = (a & 255) - (b & 255);
        return dr * dr + dg * dg + db * db < 300;
    }
    static double Brillo(int c) { return 0.3 * ((c >> 16) & 255) + 0.59 * ((c >> 8) & 255) + 0.11 * (c & 255); }
    static int Por(int c, double k) {
        int r = Math.Min(255, (int)(((c >> 16) & 255) * k));
        int g = Math.Min(255, (int)(((c >> 8) & 255) * k));
        int b = Math.Min(255, (int)((c & 255) * k));
        return (c & unchecked((int)0xFF000000)) | (r << 16) | (g << 8) | b;
    }

    // Un cuadro (lado n) de la hoja p (ancho w) en (x0, y0)
    static int[] Recorte(int[] p, int w, int x0, int y0, int n) {
        var q = new int[n * n];
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) q[y * n + x] = p[(y0 + y) * w + x0 + x];
        return q;
    }

    // Filas de arriba y de abajo con algo dibujado (-1 si esta vacio) y columnas de la
    // cabeza (las 'cabeza' filas de arriba)
    public static int[] Alto(int[] p, int w, int x0, int y0, int n, int cabeza) {
        // solo la franja del medio: en los cuadros grandes lo mas alto puede ser el arma
        int arriba = -1, abajo = -1, izq = n, der = -1;
        int desde = n / 2 - 8, hasta = n / 2 + 8;
        for (int y = 0; y < n; y++) for (int x = desde; x < hasta; x++)
            if (A(p[(y0 + y) * w + x0 + x]) >= 128) { if (arriba < 0) arriba = y; abajo = y; }
        if (arriba >= 0)
            for (int y = arriba; y < Math.Min(n, arriba + cabeza); y++) for (int x = n / 2 - 14; x < n / 2 + 14; x++)
                if (A(p[(y0 + y) * w + x0 + x]) >= 128) { izq = Math.Min(izq, x); der = Math.Max(der, x); }
        return new int[] { arriba, abajo, izq, der };
    }

    static int[] Escalar(int[] p, int n) {
        int N = n * 2;
        var q = new int[N * N];
        Func<int, int, int> en = (x, y) => (x < 0 || y < 0 || x >= n || y >= n) ? 0 : p[y * n + x];
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
            int P = en(x, y), Ar = en(x, y - 1), B = en(x + 1, y), C = en(x - 1, y), D = en(x, y + 1);
            int e0 = P, e1 = P, e2 = P, e3 = P;
            if (!Igual(Ar, D) && !Igual(C, B)) {
                if (Igual(C, Ar)) e0 = C;
                if (Igual(Ar, B)) e1 = B;
                if (Igual(D, C)) e2 = C;
                if (Igual(B, D)) e3 = B;
            }
            q[(2 * y) * N + 2 * x] = e0; q[(2 * y) * N + 2 * x + 1] = e1;
            q[(2 * y + 1) * N + 2 * x] = e2; q[(2 * y + 1) * N + 2 * x + 1] = e3;
        }
        return q;
    }

    // Cabeza (la caja de columnas izq..der arriba del cuello) achicada alrededor de su
    // centro; cuerpo (cuello a tobillo) estirado hacia arriba, y lo que asoma arriba del
    // cuello fuera de la cabeza (un arma en alto) sigue ese estiramiento; de los tobillos
    // para abajo queda igual. Lo que no entra, se corta. El cuadro mide W x H.
    static int[] Proporcion(int[] p, int W, int H, int cuello, int tobillo, int izq, int der,
                            double cabeza, double cuerpo) {
        var r = new int[W * H];
        int largo = tobillo - cuello;
        int nuevoCuello = tobillo - (int)Math.Round(largo * cuerpo);
        double centro = (izq + der + 1) / 2.0;
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            int sx = x, sy;
            if (y >= tobillo) sy = y;
            else sy = cuello + (int)Math.Floor((y - nuevoCuello) / cuerpo);
            if (y < nuevoCuello) {
                int hy = cuello - (int)Math.Ceiling((nuevoCuello - y) / cabeza);
                int hx = (int)Math.Floor(centro + (x - centro) / cabeza);
                bool enCabeza = hx >= izq && hx <= der && hy >= 0 && hy < H && hx < W && A(p[hy * W + hx]) >= 128;
                if (enCabeza) { sx = hx; sy = hy; }
                else if (x >= izq && x <= der && sy >= 0 && sy < cuello) continue;   /* la cabeza vieja no */
            }
            if (sy < 0 || sy >= H || sx < 0 || sx >= W) continue;
            r[y * W + x] = p[sy * W + sx];
        }
        return r;
    }

    static int[] Entintar(int[] q, int W, int H, double tinta, double linea, double luz) {
        var r = (int[])q.Clone();
        Func<int, int, int> en = (x, y) => (x < 0 || y < 0 || x >= W || y >= H) ? 0 : q[y * W + x];
        int[] dx = { 1, 0, -1, 0 }, dy = { 0, 1, 0, -1 };
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            int c = q[y * W + x];
            if (A(c) < 128) continue;
            bool borde = false;
            for (int i = 0; i < 4; i++) if (A(en(x + dx[i], y + dy[i])) < 128) borde = true;
            if (borde) { r[y * W + x] = Por(c, tinta); continue; }
            double k = 1, yo = Brillo(c);
            for (int i = 0; i < 4; i++) {
                int v = en(x + dx[i], y + dy[i]);
                if (A(v) >= 128 && Brillo(v) - yo > 38) { k = linea; break; }
            }
            bool luzArriba = A(en(x - 2, y - 2)) < 128 || A(en(x, y - 3)) < 128;
            bool sombraAbajo = A(en(x + 2, y + 2)) < 128 || A(en(x + 3, y)) < 128;
            if (luzArriba && !sombraAbajo) k *= 1 + luz;
            else if (sombraAbajo && !luzArriba) k *= 1 - luz * 1.6;
            r[y * W + x] = Por(c, k);
        }
        return r;
    }

    // Procesa un cuadro de lado n de la hoja p (ancho w): sale de n*2 de ancho y n*2 + extra
    // de alto ('extra' filas de mas arriba, para lo que se estira)
    public static int[] Cuadro(int[] p, int w, int x0, int y0, int n, int extra,
                               int cuello, int tobillo, int izq, int der, double cabeza, double cuerpo,
                               double tinta, double linea, double luz) {
        int N = n * 2, H = N + extra;
        int[] e = Escalar(Recorte(p, w, x0, y0, n), n);
        int[] q = new int[N * H];
        Array.Copy(e, 0, q, extra * N, e.Length);
        if (cuello > 0 && tobillo > cuello)
            q = Proporcion(q, N, H, cuello + extra, tobillo + extra, izq, der, cabeza, cuerpo);
        return Entintar(q, N, H, tinta, linea, luz);
    }

    // La caja de lo dibujado: x, y, ancho, alto (1x1 si esta vacio)
    public static int[] Caja(int[] q, int W, int H) {
        int x0 = W, y0 = H, x1 = -1, y1 = -1;
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
            if (((q[y * W + x] >> 24) & 255) > 0) {
                if (x < x0) x0 = x; if (x > x1) x1 = x;
                if (y < y0) y0 = y; if (y > y1) y1 = y;
            }
        if (x1 < 0) return new int[] { 0, 0, 1, 1 };
        return new int[] { x0, y0, x1 - x0 + 1, y1 - y0 + 1 };
    }

    public static void Pegar(int[] q, int W, int[] caja, int[] salida, int SW, int dx, int dy) {
        for (int y = 0; y < caja[3]; y++) for (int x = 0; x < caja[2]; x++)
            salida[(dy + y) * SW + dx + x] = q[(caja[1] + y) * W + caja[0] + x];
    }
}
'@

$cuadroRe = '"frame":\s*\{\s*"x":\s*(\d+),\s*"y":\s*(\d+),\s*"w":\s*(\d+),\s*"h":\s*(\d+)'
function Cuadros([string]$json) {
    $texto = Get-Content -Raw -LiteralPath $json
    return @([regex]::Matches($texto, $cuadroRe) | ForEach-Object {
        , @([int]$_.Groups[1].Value, [int]$_.Groups[2].Value, [int]$_.Groups[3].Value)
    })
}

# Cuello y tobillo de cada cuadro, medidos en la hoja base (en pixeles al doble)
$baseJson = Join-Path $Origen $Base
$basePng = [IO.Path]::ChangeExtension($baseJson, '.png')
$bb = [System.Drawing.Bitmap]::FromFile((Resolve-Path $basePng))
$bp = [Detallar]::Leer($bb)
$medidas = @()
foreach ($c in (Cuadros $baseJson)) {
    $alto = [Detallar]::Alto($bp, $bb.Width, $c[0], $c[1], $c[2], 17)
    $arriba = $alto[0]; $abajo = $alto[1]
    if ($arriba -lt 0 -or ($abajo - $arriba) -lt 36) { $medidas += , @(0, 0, 0, 0, 0, 0); continue }   # tirado
    $medidas += , @((2 * ($arriba + 17)), (2 * ($abajo - 4)), (2 * $alto[2] - 12), (2 * $alto[3] + 13),
                    (2 * $arriba), ($c[2] / 2))
}
$bb.Dispose()

# Que entre lo de arriba de la cabeza (una corona, un penacho): cada cuadro nuevo tiene un cuarto
# cuadro de mas arriba; si igual se sale, se estira menos toda la hoja (parejo: la figura no
# cambia de alto)
$cuerpoHoja = $Cuerpo
foreach ($m in $medidas) {
    if ($m[0] -le 0) { continue }
    $largo = $m[1] - $m[0]
    $cabezaAlta = $m[0] - $m[4]
    $maximo = ($m[1] + $m[5] - 2 - $cabezaAlta * $Cabeza) / $largo
    if ($maximo -lt $cuerpoHoja) { $cuerpoHoja = $maximo }
}
if ($cuerpoHoja -lt $Cuerpo) { Write-Host ("{0}: cuerpo {1:N2} (no entra {2})" -f $Base, $cuerpoHoja, $Cuerpo) }

if ($Hojas.Count -eq 0) {
    $Hojas = Get-ChildItem -LiteralPath $Origen -Filter *.json | Where-Object {
        Test-Path ([IO.Path]::ChangeExtension($_.FullName, '.png'))
    } | ForEach-Object { $_.Name }
}
New-Item -ItemType Directory -Force $Destino | Out-Null

foreach ($hoja in $Hojas) {
    $json = Join-Path $Origen $hoja
    $png = [IO.Path]::ChangeExtension($json, '.png')
    $b = [System.Drawing.Bitmap]::FromFile((Resolve-Path $png))
    $p = [Detallar]::Leer($b)
    $cuadros = Cuadros $json

    # Cada cuadro, procesado y recortado a lo dibujado
    $hechos = @()
    $i = 0
    foreach ($c in $cuadros) {
        $m = if ($i -lt $medidas.Count) { $medidas[$i] } else { @(0, 0, 0, 0, 0, 0) }
        $izq = $m[2]; $der = $m[3]
        if ($hoja -match $Armas) { $izq = -1; $der = -2 }   # caja de cabeza vacia
        $extra = [int]($c[2] / 2)
        $q = [Detallar]::Cuadro($p, $b.Width, $c[0], $c[1], $c[2], $extra,
                                $m[0], $m[1], $izq, $der, $Cabeza, $cuerpoHoja, $Tinta, $Linea, $Luz)
        $hechos += , @{ q = $q; ancho = 2 * $c[2]; extra = $extra; caja = [Detallar]::Caja($q, 2 * $c[2], 2 * $c[2] + $extra) }
        $i++
    }
    $b.Dispose()

    # Empaquetados en estantes, los mas altos primero
    $ANCHO_HOJA = 2048
    $orden = 0..($hechos.Count - 1) | Sort-Object { - $hechos[$_].caja[3] }, { $_ }
    $x = 0; $y = 0; $altoEstante = 0
    foreach ($k in $orden) {
        $caja = $hechos[$k].caja
        if ($x + $caja[2] + 1 -gt $ANCHO_HOJA) { $x = 0; $y += $altoEstante + 1; $altoEstante = 0 }
        $hechos[$k].donde = @($x, $y)
        $x += $caja[2] + 1
        if ($caja[3] -gt $altoEstante) { $altoEstante = $caja[3] }
    }
    $altoHoja = $y + $altoEstante
    $salida = New-Object int[] ($ANCHO_HOJA * $altoHoja)
    foreach ($hecho in $hechos) {
        [Detallar]::Pegar($hecho.q, $hecho.ancho, $hecho.caja, $salida, $ANCHO_HOJA, $hecho.donde[0], $hecho.donde[1])
    }
    $n = [Detallar]::Escribir($salida, $ANCHO_HOJA, $altoHoja)
    $n.Save((Join-Path $Destino ([IO.Path]::GetFileName($png))), [System.Drawing.Imaging.ImageFormat]::Png)
    $n.Dispose()

    # el .json: cada cuadro donde quedo; su lugar en el lienzo, al doble y corrido lo que se
    # recorto (y lo que crecio para arriba)
    $script:k = 0
    $texto = Get-Content -Raw -LiteralPath $json
    $texto = [regex]::Replace($texto, '"frame":\s*\{([^}]*)\},\s*"spriteSourceSize":\s*\{([^}]*)\}', {
        param($m)
        $s = @([regex]::Matches($m.Groups[2].Value, '-?\d+') | ForEach-Object { [int]$_.Value })
        $hecho = $hechos[$script:k]
        $script:k++
        $caja = $hecho.caja
        '"frame": {{ "x": {0}, "y": {1}, "w": {2}, "h": {3} }}, "spriteSourceSize": {{ "x": {4}, "y": {5}, "w": {2}, "h": {3} }}' -f `
            $hecho.donde[0], $hecho.donde[1], $caja[2], $caja[3], (2 * $s[0] + $caja[0]), (2 * $s[1] - $hecho.extra + $caja[1])
    })
    $texto = [regex]::Replace($texto, '"(sourceSize|bounds|pivot)":\s*\{[^}]*\}', {
        param($m)
        [regex]::Replace($m.Value, '(":\s*)(\d+)', { param($x) $x.Groups[1].Value + (2 * [int]$x.Groups[2].Value) })
    })
    [IO.File]::WriteAllText((Join-Path $Destino $hoja), $texto)
    Write-Host "$hoja listo"
}
