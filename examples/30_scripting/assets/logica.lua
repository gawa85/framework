-- logica.lua - la parte del juego escrita en Lua.
-- Probar: con el ejemplo abierto, cambiar colores, cantidad o tamano, y guardar.
-- Se recarga solo (las pelotas que ya estaban siguen donde estaban).
-- Aca se puede usar cualquier fw_* y FW_*, igual que en C, Python y Pascal.

COLORES = { fw_rgb(255, 120, 90), fw_rgb(90, 200, 255), fw_rgb(250, 220, 90) }
CANTIDAD = 12
TAMANO = 18           -- diametro de cada pelota, en pixeles
ANCHO = 640           -- de la ventana
ALTO = 360
ARRIBA = 30           -- las pelotas no suben hasta el texto del programa

-- 'or': al recargar, la lista vieja sigue y no se pierden las pelotas
pelotas = pelotas or {}
while #pelotas < CANTIDAD do
    local pelota = {
        x = fw_random_float(20, 600),
        y = fw_random_float(40, 320),
        vx = fw_random_float(-1, 1),     -- direccion: se multiplica por la velocidad
        vy = fw_random_float(-1, 1),
    }
    table.insert(pelotas, pelota)
end

-- 'velocidad' la pone el programa con fw_script_set_number
function actualizar(dt)
    for _, pelota in ipairs(pelotas) do
        pelota.x = pelota.x + pelota.vx * velocidad * dt
        pelota.y = pelota.y + pelota.vy * velocidad * dt

        if pelota.x < 0 or pelota.x > ANCHO - TAMANO then
            pelota.vx = -pelota.vx
            fw_emit("rebote")
        end
        if pelota.y < ARRIBA or pelota.y > ALTO - TAMANO then
            pelota.vy = -pelota.vy
            fw_emit("rebote")
        end

        pelota.x = fw_clamp(pelota.x, 0, ANCHO - TAMANO)
        pelota.y = fw_clamp(pelota.y, ARRIBA, ALTO - TAMANO)
    end
end

function dibujar()
    local radio = TAMANO / 2
    for i, pelota in ipairs(pelotas) do
        local color = COLORES[i % #COLORES + 1]
        fw_fill_circle(pelota.x + radio, pelota.y + radio, radio, color)
    end
    return #pelotas      -- el programa lo lee con fw_script_result_number
end
