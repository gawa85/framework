-- logica.lua - la parte del juego escrita en Lua.
-- Probar: con el ejemplo abierto, cambiar colores, cantidad o tamano, y guardar.
-- Se recarga solo (las pelotas que ya estaban siguen donde estaban).
-- Aca se puede usar cualquier fw_* y FW_*, igual que en C, Python y Pascal.

COLORES = { fw_rgb(255, 120, 90), fw_rgb(90, 200, 255), fw_rgb(250, 220, 90) }
TAMANO = 18

pelotas = pelotas or {}                  -- 'or': al recargar no se pierden
while #pelotas < 12 do
    table.insert(pelotas, { x = fw_random_float(20, 600), y = fw_random_float(40, 320),
                            vx = fw_random_float(-1, 1), vy = fw_random_float(-1, 1) })
end

-- 'velocidad' la pone el programa con fw_script_set_number
function actualizar(dt)
    for _, p in ipairs(pelotas) do
        p.x = p.x + p.vx * velocidad * dt
        p.y = p.y + p.vy * velocidad * dt
        if p.x < 0 or p.x > 640 - TAMANO then p.vx = -p.vx; fw_emit("rebote") end
        if p.y < 30 or p.y > 360 - TAMANO then p.vy = -p.vy; fw_emit("rebote") end
        p.x = fw_clamp(p.x, 0, 640 - TAMANO)
        p.y = fw_clamp(p.y, 30, 360 - TAMANO)
    end
end

function dibujar()
    for i, p in ipairs(pelotas) do
        fw_fill_circle(p.x + TAMANO / 2, p.y + TAMANO / 2, TAMANO / 2, COLORES[i % #COLORES + 1])
    end
    return #pelotas                      -- el programa lo lee con fw_script_result_number
end
