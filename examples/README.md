# Ejemplos

> Todas las funciones, con el ejemplo donde aparece cada una: [docs/REFERENCIA.md](../docs/REFERENCIA.md).

Cada carpeta es un paso del framework. El mismo programa está en los 3 lenguajes
(`main.c`, `main.py`, `main.pas`) para comparar. Los ejemplos viejos no se borran.
Están escritos para leerlos de arriba a abajo; las reglas están en [ESTILO.md](ESTILO.md).

| # | Ejemplo | Qué muestra |
|---|---|---|
| 01 | [bucle_basico](01_bucle_basico) | `fw_init` / `fw_frame` / `fw_shutdown`, tiempo y FPS (sin ventana) |
| 02 | [ventana_y_figuras](02_ventana_y_figuras) | Ventana SDL3, rectángulos, círculos, líneas, triángulos, píxeles, colores, texto debug |
| 03 | [objeto_en_movimiento](03_objeto_en_movimiento) | Pelota que rebota: movimiento con `fw_delta`, resolución lógica 400x300 escalada |
| 04 | [mover_con_teclado](04_mover_con_teclado) | Teclado (flechas/WASD, Shift, Espacio, Esc), mouse (click) y gamepad con `fw_axis_x/y` |
| 08 | [guardar_record](08_guardar_record) | Mini juego de reflejos con el récord guardado en la carpeta del usuario (`fw_save_path`, leer/escribir texto) |
| 09 | [isometrico](09_isometrico) | Mapa isométrico: el juego usa casillas y fw calcula posiciones, orden de dibujo y casilla bajo el mouse (`fw_iso_*`, `fw_move_towards_x/y`, `fw_camera_follow`) |
| 10 | [caminos_y_mapas](10_caminos_y_mapas) | Nivel en `assets/mapa.txt` (editable, R recarga); click = ir esquivando obstáculos (A*) y un slime que te persigue (`fw_grid_*`, `fw_grid_find_path`) |
| 11 | [escenas_y_particulas](11_escenas_y_particulas) | Mini juego completo: menú → juego → pausa (encima del juego congelado, `fw_scene_below`) → fin con fundidos (`fw_scene_*`) y partículas: nieve, fuego, humo, explosiones, brillos (`fw_emitter_*`) |
| 12 | [tweens](12_tweens) | Menú que entra animado (cae, rebota, se desliza) y todas las curvas lado a lado (`fw_tween_*`, `fw_ease`) |
| 13 | [plataformas](13_plataformas) | Plataformas con un nivel de **Tiled** más grande que la pantalla: scroll con límites, paralaje, gravedad, saltos y plataformas que se atraviesan (`fw_tilemap_*`, `fw_body_*`, `fw_camera_set_bounds`) |
| 14 | [isometrico_tiled](14_isometrico_tiled) | Mapa **isométrico de Tiled** de 40×40 con scroll: árboles ordenados con el héroe, click = caminar esquivando agua y árboles (`fw_tilemap_layer_to_grid`) |
| 15 | [acciones_y_animaciones](15_acciones_y_animaciones) | Acciones con nombre (teclado + joystick, cambiar la tecla en vivo), animaciones con nombre, ayudas de salto (coyote, buffer, salto corto) y panel de depuración F1 (`fw_action_*`, `fw_anim_*`, `fw_body_jump`, `fw_debug_is_enabled`) |
| 16 | [choques_entre_cuerpos](16_choques_entre_cuerpos) | Nivel hecho solo con cuerpos: sólidos, cajas que se apilan, plataformas móviles que te llevan, ascensor de un solo lado, monedas y enemigo por contacto, capas (`fw_body_set_solid`, `fw_body_set_layers`, `fw_body_contact_*`, `fw_body_ground`) |
| 17 | [interfaz](17_interfaz) | Menú, opciones y pausa con botones, casillas, deslizadores, opciones, texto, barra y columnas; mouse, teclado o joystick (`fw_ui_*`) |
| 18 | [sonido_avanzado](18_sonido_avanzado) | Grupos de volumen en vivo, pasos con variación y límite de voces, abeja que suena donde está, campanas donde hacés clic y música que cruza entre dos zonas (`fw_audio_set_group_volume`, `fw_sound_play_at`, `fw_voice_set_position`, `fw_music_crossfade`) |
| 19 | [entidades_y_tiempo_fijo](19_entidades_y_tiempo_fijo) | 150 unidades: selección con recuadro, órdenes en formación, separación entre vecinas y lógica a 30 pasos fijos por segundo con dibujo suavizado (`fw_entity_*`, `fw_set_fixed_step`, `fw_fixed_update`) |
| 20 | [datos_y_profundidad](20_datos_y_profundidad) | El mundo sale de `assets/mundo.json` (R lo recarga), F5/F9 guardan y cargan la partida en JSON, y el personaje pasa por delante o detrás de árboles y casas según sus pies (`fw_data_*`, `fw_sort_begin/depth/end`) |
| 21 | [hexagonos_y_niebla](21_hexagonos_y_niebla) | Mapa de texto con casillas hexagonales, dos exploradores que van por A* en 6 direcciones y niebla de guerra (oculto / explorado / visible, bosques y montañas tapan la vista) (`fw_grid_set_shape`, `fw_grid_mouse_col/row`, `fw_grid_draw_cell`, `fw_fog_*`) |
| 22 | [mapa_generado_y_alcance](22_mapa_generado_y_alcance) | Mapa hexagonal generado con semilla (N: otro, C: cuevas), movimiento por turnos con costos de terreno, alcance pintado, camino más barato con su costo y minimapa con niebla (`fw_grid_generate`, `fw_grid_cave`, `fw_grid_set_cost`, `fw_grid_reach`, `fw_minimap_*`) |
| 23 | [estrategia_tiempo_real](23_estrategia_tiempo_real) | 40 unidades que arrancan en formación (`fw_formation_x/y`): selección con click, recuadro, Shift y grupos Ctrl+1..9; órdenes con un campo de flujo por destino; construir cuarteles con vista previa; cámara con el borde, la rueda o el minimapa (`fw_select_*`, `fw_flow_*`, `fw_camera_edge_scroll`, `fw_grid_area_is`) |
| 24 | [luces_y_sombras](24_luces_y_sombras) | Cueva a oscuras: antorcha que titila, linterna en cono hacia el mouse, braseros de colores, paredes que tiran sombra y fantasmas que te persiguen si estás iluminado (`fw_light_*`, `fw_light_level`) |
| 25 | [ocho_direcciones](25_ocho_direcciones) | Héroe con hoja de 8 filas (una por dirección) que camina con click y ataca hacia el mouse; esqueletos con hoja de 5 filas cuyo lado derecho se espeja solo (`fw_anim_set_directions`, `fw_anim_add_directional`, `fw_anim_face`). Las hojas salen de `generar_sprites.py` |
| 26 | [danio_e_inventario](26_danio_e_inventario) | Click a esqueletos: el daño sale flotando y los críticos grandes (`fw_popup_add`, `fw_popup_add_ex`). Inventario por casillas estilo Diablo: objetos de distinto tamaño, mochila, ranuras de equipo que solo aceptan su tipo, cambiar al soltar sobre otro, levantar y tirar al piso (`fw_inv_*`, `fw_item_*`). Iconos de `generar_iconos.py` |
| 27 | [interfaz_completa](27_interfaz_completa) | Ventanas que se arrastran y se cierran (`fw_ui_window_begin`), lista con scroll (`fw_ui_list`), texto en varios renglones (`fw_ui_paragraph`), botones con icono (`fw_ui_button_image`), registro con scroll (`fw_ui_scroll_begin`), carteles (`fw_ui_tooltip`, `fw_tooltip`) marco de madera nine-slice (`fw_ui_set_image`), imagen suelta con la última compra (`fw_ui_image`) y un cartel en el mundo (`fw_draw_nine_slice`, `fw_draw_text_wrapped`) |
| 28 | [plataformas_extra](28_plataformas_extra) | Rampas, escalera, plataforma y agua animada definidas en el tileset de Tiled (propiedad `shape`, animaciones), con la forma del tile que se pisa (`FW_TILE_*`, `fw_tilemap_tile_shape`, `fw_tilemap_get_at`); propiedades propias del mapa y de objetos (`fw_tilemap_*_property`, `fw_parse_number`); trepar (`fw_body_set_climbing`), dash (`fw_body_dash`), zona muerta y temblor de cámara |
| 29 | [red](29_red) | Abrirlo dos veces: el primero se vuelve servidor y el resto se conecta; cada uno mueve su cuadrado y ve a los demás (`fw_net_host`, `fw_net_connect`, `fw_net_poll`, `fw_net_send`, `fw_net_broadcast`, `fw_random_randomize`) |
| 30 | [scripting](30_scripting) | La lógica de las pelotas está en `assets/logica.lua`: editarlo y guardarlo con el ejemplo abierto lo recarga solo. Desde Lua se usa cualquier `fw_*` (`fw_script_load`, `fw_script_watch`, `fw_script_call`, `fw_script_set_number`, `fw_script_poll`) |
| 31 | [partidas](31_partidas) | F5 guarda y F9 carga: el mapa, la niebla descubierta, las entidades (con sus etiquetas y valores) y el estado del azar en un JSON. Cada módulo se guarda solo (`fw_grid_to_data`, `fw_fog_to_data`, `fw_entity_to_data`, `fw_inv_to_data`, `*_from_data`, `fw_random_state`); se escribe a un `.tmp` y se renombra, así un corte no rompe la partida |
| 32 | [mapas_grandes](32_mapas_grandes) | Un mapa de 1024x1024: click y el viajero va por el camino más corto, buscado en 1-2 ms con `fw_grid_find_path_fast` (A* jerárquico, preparado con `fw_grid_prepare_paths`). Muestra lo que tarda dibujar con `fw_profile_begin`/`fw_profile_end`/`fw_profile_ms`; F1 muestra el tiempo de cada parte del motor |
| 33 | [mazmorra](33_mazmorra) | Acción y rol en una mazmorra isométrica hecha al azar (`fw_grid_dungeon`, `fw_room_*`): click para caminar (A* sobre una grilla `FW_GRID_ISO`) o para pegarle a un monstruo. Los monstruos persiguen solo si te ven (`fw_grid_can_see`), sueltan oro o pociones con pesos (`fw_random_pick`), el orbe de vida se llena recortado con `fw_clip_set` y todo se dibuja con cajas de color ordenadas (`fw_iso_draw_box`). La escalera baja al nivel siguiente |
| 34 | [duelo](34_duelo) | Combate de acción contra un jefe en una cripta isométrica, con `fw_combat`: cada movimiento tiene preparación, fase activa y recuperación (`fw_move_set`), cuesta aguante o maná y se puede encadenar (buffer). Guardia que gasta aguante y se rompe, desvío (parry) que aturde, rodar invulnerable, saltar los barridos, bola de fuego, golpe especial que rompe el equilibrio, punto débil en la espalda y golpes críticos al aturdido (`fw_fighter_hit`). El jefe gira de a poco (`fw_rotate_towards`) y avisa con colores qué ataque prepara |
| 35 | [equipo_y_habilidades](35_equipo_y_habilidades) | Oleadas de esqueletos en una arena isométrica. Lo que sueltan se equipa y cambia las estadísticas del héroe con `fw_stats` (fuerza, armadura, velocidad: base + equipo + mejoras con duración). Cuatro habilidades con tiempo de recarga (`fw_move_set_cooldown`): torbellino que empuja (`fw_move_set_knockback`), embestida y dos mejoras temporales. Los golpes fuertes congelan el juego un instante (`fw_time_freeze`) |
| 36 | [pueblo](36_pueblo) | Un pueblo con cuatro vecinos y dos misiones. Las charlas salen de `assets/dialogos.json` con `fw_dialog`: opciones que dependen de lo que ya pasó (oro, espada, estado de las misiones), acciones que lo cambian y eventos para el juego (`emit abrir_puente`). Las misiones (`fw_quest`) comparten las variables con las charlas en un solo `FwData`, avisan cuando cambian y se ven en un diario. La caja por defecto escribe el texto de a poco y se maneja con teclado o mouse |
| 37 | [zonas](37_zonas) | Un pueblo, una casa y una cueva unidos por puertas, con `fw_world`: las zonas y sus pasajes salen de `assets/zonas.json`, el cambio es con fundido y cada zona recuerda lo que pasó (monedas juntadas, el cofre abierto, la reja levantada por una palanca). F5 guarda y F9 carga todas las zonas a la vez (`fw_world_store`, `fw_data_copy`, `fw_world_restore`) |
| 38 | [aseprite](38_aseprite) | Un caballero en una sala isométrica con antorchas, todo con hojas exportadas de Aseprite (`fw_anim_load_aseprite`): etiquetas con tiempos por cuadro, cinco direcciones con el resto espejado, cuadros recortados y un slice "golpe" en la punta de la espada que dice cuándo y dónde lastima. Las antorchas son copias que comparten la hoja (`fw_anim_copy`). `assets/generar_assets.py` dibuja las hojas en el mismo formato |
| 39 | [tilesets](39_tilesets) | Una isla generada al azar dibujada con `fw_tileset`: el agua (animada) con su orilla y el pasto con su borde de arena se acomodan solos según las vecinas (autotiling de 16 y de 47 tiles), con variantes para que no se repita. Los árboles y montañas son tiles altos. Se pinta con el mouse y Tab cambia entre vista cuadrada e isométrica con las mismas reglas |
| 40 | [unidades](40_unidades) | Tropas de dos tamaños y una caravana en un campo con un río y dos puentes, movidas con `fw_crowd`: se esquivan antes de chocar, se turnan en los puentes, se deslizan por la orilla y al llegar se juntan alrededor del destino. G planta a las elegidas (nadie las empuja) y D muestra radios y rumbos |
| 41 | [edificios](41_edificios) | Una base con `fw_production`: se colocan cuarteles, minas y fábricas viendo en verde o rojo dónde entran, las minas dan oro, la fábrica pide cuartel y mina antes, y cada edificio tiene su cola con barra de progreso. Las unidades salen por la puerta al lugar libre más cercano; cancelar devuelve el oro |
| 42 | [turnos](42_turnos) | Dos jugadores se turnan en un mapa de hexágonos con `fw_turns`: cada pieza tiene puntos por turno, el bosque y la montaña cuestan más, se ve hasta dónde llega y qué parte del camino queda para el turno siguiente. Esperar, fortificar y terminar el turno |
| 43 | [ciudades](43_ciudades) | Ciudades sobre hexágonos con `fw_territory`: cada una reclama las casillas de alrededor y trabaja tantas como habitantes tiene. La comida la hace crecer, las fronteras se agrandan turno a turno contra las del vecino azul y un click elige qué casillas se trabajan |
| 44 | [capas_y_paredes](44_capas_y_paredes) | Un caballero armado con 4 capas de arte de Flare (piernas, pecho, cabeza, espada) que se mueven juntas con `fw_anim_sync`, en una cripta cargada con `fw_tileset_load` (baldosas de distintos tamaños). Las paredes delante del personaje se aclaran solas (`fw_iso_set_reveal`); T cambia el tinte y +/- la escala |
| 45 | [grabar_partidas](45_grabar_partidas) | Juntar monedas y grabar la partida para verla otra vez idéntica (la semilla del azar también se graba), o dejar jugar a un piloto que aprieta las flechas con `fw_input_simulate_key`. `FW_RECORD` / `FW_REPLAY` graban y repiten cualquier juego sin tocarlo |
| 46 | [pixel_y_retoque](46_pixel_y_retoque) | Un caballero con una espada que gira, en un lienzo de 320x180: con `FW_SCALE_PIXEL` el giro y la luz quedan en píxeles gruesos (P compara). El retoque (`fw_post_*`) suma viñeta tramada, grano, tinte y destellos |
| 47 | [sangre_y_mouse](47_sangre_y_mouse) | Cada golpe deja su marca para siempre (`fw_decal_*`): manchas de píxeles, cuerpos tirados y sangre en una columna. Todo con el mouse y acciones con tiempos: tocar, mantener (golpe cargado), doble click, Shift+click, rueda y botón del costado |
| 48 | [clima_y_agua](48_clima_y_agua) | Un patio de noche con charcos y barro: el caballero se refleja ondulado en el agua y deja ondas o huellas (`fw_water_*`). Lluvia con viento, niebla en bancos y tormenta con relámpagos que cambian de a poco (`fw_weather_*`) |
| 49 | [sonido_ambiente](49_sonido_ambiente) | Afuera llueve; en la cripta hay zumbido, gotas de un lado o del otro y eco; en el estanque todo suena apagado. Cada lugar se funde con el siguiente (`fw_ambience_*`, `fw_audio_set_reverb`, `_muffle`) y no hay archivos: los sonidos salen de recetas (`fw_sound_synth`) |
| 50 | [sigilo](50_sigilo) | Llegar al cofre sin que te atrapen: cada guardia ve en un cono que las paredes tapan, oye pasos y piedras (`fw_senses_*`) y decide con un cerebro de estados escrito en texto: patrulla, sospecha, persigue, busca (`fw_brain_*`) |
| 51 | [idiomas](51_idiomas) | Un menú en castellano, inglés y portugués sacado de un `.json`: idioma del sistema, respaldo cuando falta una frase, plurales y huecos `{nombre}` (`fw_lang_*`, `fw_tr*`) |
| 52 | [partidas](52_partidas) | Tres ranuras para guardar y cargar, cada una con su ficha (nombre, fecha, tiempo jugado); al abrir sigue desde la más nueva (`fw_savegame_*`) |
| 53 | [recarga](53_recarga) | Editar un PNG o un `.json` con el ejemplo abierto y verlo cambiar al guardar: las texturas se recargan solas en el mismo handle y los datos del juego avisan (`fw_hotreload_*`, `fw_watch_*`) |
| 54 | [paquete](54_paquete) | Arma `datos.pak` con la carpeta `assets/` y carga imagen, fuente, sonido y datos desde ahí con las rutas de siempre; anda aunque se borre `assets/` (`fw_pack_*`) |
| 55 | [cinematica](55_cinematica) | La intro con guion en `assets/intro.txt`: franjas, cámara, subtítulos, temblor y fundidos; el rey camina cuando la escena lo pide (eventos) y ella espera a que llegue (señales); se saltea (`fw_cutscene_*`) |
| 56 | [pantalla_dividida](56_pantalla_dividida) | Dos jugadores, cada uno con su mitad de pantalla y su cámara, más un mapa con el mundo entero; un click pone una bandera en el mundo de la vista que tocó (`fw_view_*`) |
| 57 | [shaders](57_shaders) | Shaders HLSL propios con la GPU: el lago ondula, el caballero se pone rojo con el golpe y la pantalla entera parece un televisor viejo; sin GPU se ve normal (`FW_INIT_SHADERS`, `fw_shader_*`, `tools/shaders.py`) |
| 58 | [pantalla_de_carga](58_pantalla_de_carga) | Los recursos y la generación del mapa se cargan de a poco mientras se ve una barra; lo que falta queda anotado (`fw_loader_*`) |
| 59 | [opciones](59_opciones) | El menú de opciones del motor: volumen, pantalla completa, idioma y cambiar teclas; se guarda y se aplica solo (`fw_options_*`, `fw_action_listen`, `fw_key_name`) |
| 60 | [logros](60_logros) | Cazar slimes: contadores entre partidas, récords, mejor tiempo, logros solos o a mano, uno oculto, avisos en la esquina y la lista (`fw_counter_*`, `fw_achievement_*`) |
| 61 | [atlas](61_atlas) | Miles de sprites de imágenes mezcladas, sueltas o en un atlas, con los cuadros por segundo y la página a la vista (`fw_atlas_*`, `fw_texture_page`) |
| 62 | [mundo sin fin](62_mundo_sin_fin) | Un mundo sin borde que se genera de a pedazos al caminar, con los pedazos a la vista y lo talado guardado (`fw_chunks_*`, `fw_grid_noise`) |
| 63 | [lockstep](63_lockstep) | Estrategia en red: solo viajan las órdenes, las dos máquinas simulan lo mismo con enteros y comparan un resumen; solo contra un bot o servidor/cliente (`fw_lockstep_*`) |
| 64 | [editor](64_editor) | Editor de niveles dentro del juego: F2 abre paleta, lápiz, rectángulo, balde, gotero, deshacer y guardar sobre el mismo mapa (`fw_editor_*`, `fw_tileset_draw_value`, `fw_grid_save`) |
| 65 | [ldtk](65_ldtk) | Niveles hechos en LDtk: capas de tiles, IntGrid para chocar y entidades con sus campos; Tab cambia de nivel (`fw_tilemap_load_ldtk`) |
| 66 | [huesos](66_huesos) | Animación por huesos: un caballero de DragonBones (caminar, atacar, cambiar arma, mirar al mouse) y un tentáculo armado en código (`fw_skeleton_*`) |
| 67 | [video](67_video) | Videos MPEG-1: intro a pantalla completa que se puede saltear y el mismo video en una tele con pausa, saltos y repetición (`fw_video_*`, `fw_texture_update`) |
| 68 | [mods](68_mods) | Mods: activar, ordenar y aplicar mods (carpetas y paquetes) que tapan archivos del juego o suman niveles; se ve de dónde sale cada cosa (`fw_mods_*`, `fw_pack_source`, `fw_pack_list`) |
| 69 | [regresion](69_regresion) | Pruebas visuales: guardar cómo se ve la pantalla y comparar después (pixeles distintos, zona, tolerancia, imagen de diferencias); base de `tools/pruebas_visuales.py` (`fw_snapshot_*`, `FW_COMPARE`) |
| 70 | [textos_del_mundo](70_textos_del_mundo) | Árabe y hebreo de derecha a izquierda (con números y nombres en latín), alineación de inicio/fin y una fuente japonesa de respaldo (`fw_font_add_fallback`, `fw_font_set_direction`, `FW_ALIGN_START`) |
| 71 | [fisica](71_fisica) | Física con rotación: pirámide de cajas, auto con motor, puente que se rompe, cadena, cañón y arrastrar con el mouse (`fw_rigid_*`, `fw_joint_*`) |
| 72 | [efectos](72_efectos) | Efectos de pantalla listos, sin escribir shaders: golpe, veneno, poca vida, muerte y transición (`fw_effects_*`, `FW_EFFECT_*`) |
| 73 | [red_accion](73_red_accion) | Abrirlo varias veces: se buscan en la red local, sala de espera con "listo" y arena con predicción e interpolación; L/P simulan lag y pérdida (`fw_link_*`, `fw_lobby_*`, `fw_replica_*`) |
| 74 | [punto_fijo](74_punto_fijo) | La misma simulación con punto fijo y con float: el resumen de la primera es idéntico en C, Python y Pascal; el de la segunda no (`fw_fx_*`) |
| 75 | [interfaz](75_interfaz) | Mochila: arrastrar objetos a la barra rápida, descripciones con colores, iconos y letras que ondulan, y la interfaz se reacomoda al cambiar el tamaño (`fw_rich_*`, `fw_layout_*`, `fw_drag_*`) |
| 76 | [mundo_procedural](76_mundo_procedural) | Semilla con nombre: continente con biomas, ciudades repartidas con nombres inventados y un pueblo que copia el estilo de una muestra (`fw_rng_*`, `fw_scatter_*`, `fw_grid_biomes`, `fw_grid_synthesize`, `fw_names_*`) |
| 77 | [multitud](77_multitud) | 600 unidades: vecinos con grilla espacial (B compara con fuerza bruta) y 600 caminos por clic calculados en otros hilos (H con o sin hilos) (`fw_space_*`, `fw_path_request`, `fw_job_*`, `fw_jobs_*`) |
| 78 | [accesibilidad](78_accesibilidad) | Corregir o simular daltonismo, letra más grande, subtítulos, carteles de sonidos con el lado de donde vienen, menos temblor y menos destellos (`fw_access_*`, `fw_subtitle*`, `fw_sound_set_caption`) |
| 79 | [musica_adaptativa](79_musica_adaptativa) | Música en capas que entran según el peligro, pulso y compás para el juego, golpes que esperan el compás y melodías escritas con notas (`fw_score_*`, `fw_sound_sequence`) |
| 80 | [relieve](80_relieve) | Luces con relieve: mapas de normales sacados del brillo de una textura, altura de las luces y cuánto se marca (`fw_light_normals_*`, `fw_texture_normal_map`, `fw_light_set_height`) |
| 81 | [rollback](81_rollback) | Red con rollback: se adivinan los botones del otro y se corrige el pasado al llegar, estado guardado en el motor, demora simulada (`fw_rollback_*`) |
| 82 | [iconos_mando](82_iconos_mando) | Carteles con el botón que corresponde: teclado y mouse o mando, con los colores y símbolos de Xbox, PlayStation y Nintendo (`fw_prompt_*`, `fw_input_device`) |
| 83 | [voz](83_voz) | Lectura en voz alta con las voces de Windows: menús, diálogos y subtítulos se leen solos, y el juego puede decir lo que quiera (`fw_speech_*`) |
| 84 | [caja negra](84_caja_negra) | Caja negra: si el juego se cae o se cuelga, deja un informe (pila, log, notas) y la partida para repetirla, y lo muestra la próxima vez (`fw_blackbox_*`) |
| 85 | [consola](85_consola) | Consola de comandos y variables ajustables en vivo, que se guardan solas (`fw_console_*`, `fw_cvar_*`) |
| 86 | [rebobinar](86_rebobinar) | Volver el tiempo atrás (con el azar incluido) y ver de nuevo la jugada (`fw_rewind_*`) |
| 87 | [sonido en vivo](87_sonido_en_vivo) | Aturdido tras una explosión, música que baja cuando hablan, voces por radio o detrás de una pared, cámara lenta (`fw_audio_stun`, `fw_audio_set_ducking`, `fw_voice_set_radio`...) |
| 88 | [golpe a tiempo](88_golpe_a_tiempo) | Un caballero con arte LPC: tres golpes de distinta duración sobre la misma animación y su reflejo en un charco (`fw_anim_set_progress`, `fw_water_reflect_anim`...) |
| 89 | [mazmorra viva](89_mazmorra_viva) | Una mazmorra de 160x120 con salas dibujadas a mano adentro y 300 muertos: solo piensan los de cerca, el cazador piensa siempre (`fw_dungeon_reserve`, `fw_grid_stamp`, `fw_wake`...) |
| 90 | [vestir al portador](90_vestir_al_portador) | El portador por capas: cada pieza (yelmos, cotas, coraza, capa, armas) se pega al cuerpo, se gasta con los golpes, se oscurece, se rompe y se repara (`fw_anim_attach`, `fw_item_wear`, `fw_item_repair`...) |
| 91 | [cuánta lluvia y qué tan fuerte](91_cuanta_lluvia_y_que_tan_fuerte) | La cantidad de lluvia y su intensidad por separado: garúa espesa, llovizna, aguacero y el aguacero que empieza (`fw_weather_set_rain_intensity`) |
| 92 | [más pixeles por pixel](92_mas_pixeles_por_pixel) | El juego mide 320x180 pero cada pixel lógico tiene 1 a 4 pixeles de verdad: lo dibujado a medio pixel se ve; ventana y resolución en el menú de opciones (`fw_set_pixel_detail`) |
| 93 | [nadar, trepar, agacharse](93_nadar_trepar_agacharse) | El terreno decide la postura (agua honda, enredadera) y cada postura qué deja hacer: nadando no va el mandoble ni el arco; agachado tras un murete, la flecha no pega (`fw_stance_at`) |
| 94 | [materia](94_materia) | Materiales con propiedades y cosas con estados (mojada, oxidada, ardiendo, envenenada, confundida): el hierro se oxida bajo la lluvia y brilla menos, el cuero prende y el acero quema de caliente, el rayo electrocuta mas con placas; el agua, la tierra y el antidoto remedian (`fw_matter_add_nature`) |
| 95 | [fuego por casilla](95_fuego_por_casilla) | Cada casilla es de un material: el fuego pasa al pasto de al lado, la piedra y el rio lo cortan, el viento lo empuja segun su fuerza, lo quemado se vuelve ceniza y el puente se cae al agua; la lluvia segun su intensidad moja y apaga; el rayo recorre el rio y se debilita (`fw_matter_attach`, `fw_matter_add_spread`, `fw_matter_hit_connected`) |
| 96 | [romper](96_romper) | Que se rompe sale de los materiales: el filo corta lo blando y se mella en la piedra, la maza rompe lo quebradizo, el puno rompe el vidrio pero sangra; la fuerza del golpe sale de los atributos y el veneno los baja (`fw_matter_strike`, `fw_matter_apply_stats`) |
| 97 | [mapa_encima](97_mapa_encima) | El mapa como en Diablo: traslucido encima del juego y centrado en el heroe, con solo lo explorado (los bordes de las paredes como rayitas, el agua y el barro con su color); se va descubriendo al caminar (`fw_minimap_draw_overlay`) |
| 98 | [tienda](98_tienda) | Comprar, vender y recomprar como en Diablo: precios segun el valor, las tasas de la tienda y lo gastado; cada tienda compra solo ciertos tipos; un descuento (fe, fama) y la recompra al mismo precio (`fw_shop`) |
| 99 | [forja](99_forja) | Una forja como minijuego: calentar con el fuelle, martillar al rojo justo (frio se agrieta, blanco se quema) y templar; lo que gana o pierde el arma queda en ella con nombre propio (`fw_item_set_prop`, `fw_item_set_name`) |
| 100 | [nieve_y_nubes](100_nieve_y_nubes) | Nieve que cae lenta y se mece, y sombras de nubes que el viento arrastra por el suelo; todo llega de a poco (`fw_weather_set_snow`, `fw_weather_set_clouds`) |
| 07 | [texto_y_menu](07_texto_y_menu) | Fuentes TTF, texto centrado, menú con teclado y mouse, escribir el nombre (UTF-8), estados |
| 06 | [sonido](06_sonido) | Efectos con tono al azar y paneo, música en loop con fundido, pausa y volumen general |
| 05 | [sprites](05_sprites) | Imágenes PNG, baldosas, animación por cuadros, rotación/escala/tinte, colisiones: mini juego de juntar monedas |

## Cómo correrlos

Desde la raíz del repo, en cualquier terminal (PowerShell, cmd, Git Bash o MSYS2): si no estás en **MSYS2 UCRT64**, el Makefile se vuelve a llamar solo ahí, donde están gcc, cmake y SDL3 (MSYS2 en otra carpeta: `make ... MSYS2_ROOT=D:/msys64`):

```sh
make                # compila todo: libreria + ejemplos C + bindings Python/Pascal
make c              # solo C
make python         # solo Python
make pascal         # solo Pascal (si fpc esta instalado; si no, se omite con un aviso)
make test           # tests del nucleo
make run EJ=01      # corre el ejemplo 01 en los 3 lenguajes, uno tras otro
make run-c EJ=01    # idem, solo C   (tambien run-py y run-pas)
```

Si `make` no encuentra Python: `export MSYS2_PATH_TYPE=inherit` antes de abrir la terminal,
o `make PYTHON=/c/ruta/a/python.exe`.

Los ejemplos se ejecutan **desde su propia carpeta** (así encuentran `assets/`); `make run` lo hace solo.

Sin make:
- **C:** `build/01_bucle_basico.exe`
- **Python:** `python examples/01_bucle_basico/main.py` (encuentra `build/fw.dll` solo)
- **Pascal:** `fpc -Px86_64 -Fubindings/pascal -FUbuild/pas_units -obuild/01_bucle_basico_pas.exe examples/01_bucle_basico/main.pas`
  (`-Px86_64` porque `fw.dll` es de 64 bits; el .exe va a `build/` para tener `fw.dll` y `SDL3.dll` al lado).
  El Makefile encuentra solo el FPC instalado en `C:\FPC\<version>`.

## Llevar un juego a otra PC

```sh
make dist EJ=05     # arma dist/05_sprites/{c,pascal,python}
make dist-all       # todos los ejemplos
```

Cada carpeta se copia tal cual a cualquier Windows de 64 bits:
- **c/** y **pascal/**: doble click en el `.exe`. No hace falta instalar nada.
- **python/**: doble click en `jugar.bat` (necesita Python 3.8+ de 64 bits).

Incluye el programa, `fw.dll` con todas sus DLL (detectadas con `objdump`; los códecs como OGG o JPG
se suman solos si hay archivos así en `assets/`), los assets y las licencias de cada biblioteca.
Para tu propio juego: armalo como un ejemplo más en `examples/NN_mi_juego/` y usá `make dist EJ=NN`.

## Pruebas automáticas

Cualquier ejemplo se puede correr sin intervención:

```sh
FW_MAX_FRAMES=120 FW_SCREENSHOT=captura.bmp make run EJ=03   # sale solo a los 120 frames y guarda una captura
FW_BACKEND=null make run EJ=02                               # sin ventana (backend null)
```
