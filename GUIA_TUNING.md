# Guía de afinación para el CTO: ajusta el juego tú mismo

## 1. Cambiar valores: `DA_Tuning`
1. Abre Unreal en modo liviano con `Abrir_MundoMagico_Liviano.bat`.
2. En el Content Browser ve a **`MundoMagico/Datos/DA_Tuning`** y ábrelo con doble clic.
3. Cambia los números o marca y desmarca las casillas. Luego **Guarda** con Ctrl+S.
4. Cierra Unreal y haz la build con `herramientas\Construir_Version.bat`. Después pruébala con `Probar.bat`.

| Valor | Qué hace | Hoy | Rango seguro |
|---|---|---|---|
| **Payaso_Activo** | Enciende o apaga las apariciones del payaso acosador | ✅ | — |
| Payaso_EsperaInicial | Segundos desde que llegas al parque hasta la primera aparición | 60 | 30–180 |
| Payaso_CadaMin / CadaMax | Segundos entre una aparición y la siguiente (al azar entre ambos) | 40 / 80 | 20–180 |
| Payaso_MaxVeces | Cuántas veces aparece por partida | 6 | 1–12 |
| Payaso_DistMin / DistMax | A qué distancia aparece, en cm (2200 cm = 22 m) | 2200 / 3200 | 1200–5000 |
| Payaso_DistHuye | Si te acercas a menos de esta distancia, desaparece | 1500 | 600–2500 |
| Payaso_MiradaSeg | Segundos mirándolo fijo antes de que desaparezca | 1,0 | 0,3–3 |
| Payaso_DuracionSeg | Segundos máximos que se queda a la vista | 20 | 5–40 |
| **Payaso_Avanza** | El payaso se acerca cuando no lo miras (estilo luz roja, luz verde) | ✅ | — |
| Payaso_PasoCm | Cuánto avanza por paso, cada 0,25 s (cm) | 110 | 40–250 |
| Payaso_DistGolpe | Distancia a la que te golpea (cm) | 230 | 150–400 |
| **Isidora_Activa** | Enciende o apaga las apariciones de Isidora | ✅ | — |
| Isidora_DistMin / DistMax | Distancia a la que aparece, en cm | 1000 / 3500 | 600–5000 |
| Isidora_DistDesaparece | Si te acercas a menos de esta distancia, se esfuma | 900 | 300–1500 |
| Latido_Alcance | Desde qué distancia de un enemigo empieza a sonar el latido, en cm | 2500 | 1000–5000 |
| Latido_VolMax | Volumen máximo del latido | 1,0 | 0,3–1,5 |
| Latido_Sombra | El latido también reacciona a la Sombra | activo | activo / apagado |
| Audio_MezclaAmbiente | Nivel del ambiente (lluvia, zumbidos) respecto a los efectos | 1,0 | 0,3–1,5 |
| **SustoTeatro_Activo** | Enciende o apaga el susto del teatro | ✅ | — |
| **SustoNoria_Activo** | Enciende o apaga el susto de la noria | ✅ | — |
| **Director_Activo** | Enciende o apaga el Director de miedo. Si está apagado, cada susto va por su cuenta | ✅ | — |
| Director_Enfriamiento | Segundos mínimos entre un susto y el siguiente | 40 | 20–120 |
| Director_Decae | Cuánto baja la tensión por segundo | 1,5 | 0,5–5 |
| **Ruido_Activo** | Los pasos hacen ruido que oye la IA | ✅ | — |
| Ruido_Metal / Madera / Charco / Baldosa / Grava / Tierra / Alfombra | Cuánto ruido hace cada suelo | 1,8 / 1,6 / 1,4 / 1,0 / 0,9 / 0,6 / 0,3 | 0,1–3 |
| Ruido_Caminar / Correr / Agachado | Cuánto ruido hace cada forma de moverse | 1,0 / 2,5 / 0,3 | 0,1–4 |
| Ruido_RadioBase | Distancia en cm a la que se oye un paso normal (×ruido) | 1500 | 500–3000 |
| **Sombra_Activa** | Enciende o apaga la Sombra con linterna | ✅ | — |
| Sombra_VistaDist / VistaAngulo | Hasta dónde ve (cm) y qué tan ancho es su cono (°) | 2200 / 22 | 1000–4000 / 10–45 |
| Sombra_OidoDist | Distancia a la que oye un paso fuerte (cm) | 1800 | 600–3000 |
| Sombra_PierdeSeg | Segundos sin verte antes de dejar de perseguir | 4 | 2–10 |
| Sombra_VelPatrulla / Alerta / Persecucion | Velocidades (cm/s); tú corres a unos 500 | 140 / 240 / 420 | 80–600 |
| Sombra_DistAtaque | Distancia a la que golpea (cm) | 150 | 100–250 |
| Sombra_RadioPatrulla | Cuánto se aleja al patrullar (cm) | 1200 | 400–3000 |
| **PostHTML_Activo** | Look del juego HTML en el hospital (LUT verdosa, viñeta, grano, aberración) | ✅ | — |
| **Vineta_Activa** | Viñeta oscura en los bordes de la pantalla mientras la linterna está encendida | ✅ | — |
| Vineta_Peso | Intensidad de esa viñeta (0 = nada, 1 = máxima) | 0,85 | 0–1 |
| PostViaje_Activo | Interruptor maestro del Modo Post-Viaje (limpieza, etapas, registro) | true | true/false |
| Viaje_LimpiezaPrevia | Collect Garbage + flush de streaming antes de viajar y al llegar | true | true/false |
| PostViaje_PoolBajo | Baja `r.Streaming.PoolSize` tras el viaje y lo restaura después | true | true/false |
| PostViaje_PoolMB | Tamaño del pool de texturas mientras dura el modo | 256 | 128–1000 |
| PostViaje_PoolSeg | Segundos con el pool reducido | 60 | 10–120 |
| PostViaje_EtapaSeg | Segundos tras el viaje hasta activar la lluvia (visual y sonido) | 25 | 0–60 |
| PostViaje_RespiroSeg | Segundos sin Sombra ni payaso acechador tras el viaje | 60 | 0–120 |
| PostViaje_Cortina | Cortina de 2,4 s con línea de historia y teclas al llegar | true | true/false |
| PostViaje_Registro | Log `[PostViaje]` a 0/15/30/60 s (dt de fotograma; `memreport` en el primero y el último) | true | true/false |
| **Linterna_SombrasParque** | La linterna proyecta sombras también en el parque (solo con GPU dedicada) | ❌ | — |
| Linterna_SombraMinCalidad | Calidad mínima para que la linterna proyecte sombras (0 Baja, 1 Media, 2 Alta) | 1 | 0–3 |
| **UI_ContadorPaginas** | El contador del HUD usa el formato de la demo ("x/15"); apagado vuelve al "/62" original | ✅ | — |
| **UI_FinalDemo** | Muestra la pantalla "FIN DE LA DEMO" al terminar (con `Demo_SinParque`) | ✅ | — |
| **TSR_SoloAlta** | TSR (antialiasing pesado) solo en calidad Alta; Baja y Media usan TAA. Imprescindible en iGPU | ✅ | — |
| **Calidad_Auto** | Las sombras de la linterna dependen solo de la calidad, no del mapa (apagado: como antes, sin sombras en el parque) | ✅ | — |
| **UI_AvisosPorDispositivo** | Los avisos muestran [□] con mando y [E] con teclado | ✅ | — |
| **Demo_SinParque** | Después del glitch y la TV la demo vuelve al menú (no carga el parque, que cierra el juego en la iGPU) | ✅ | — |
| **Novela_Texto** | Las páginas 1–15 se muestran como texto en papel (DA_NovelaData) en vez de imágenes | ✅ | — |
| **Sombra_RepeleLinterna** | Apuntar la linterna a la Sombra la ahuyenta | ✅ | — |
| Sombra_RepeleSeg / HuidaSeg | Segundos apuntando para ahuyentarla / segundos que huye | 2,5 / 5 | 1–5 / 2–10 |
| Sombra_VistaApagada | Hasta dónde te ve si tu linterna está apagada (cm) | 700 | 300–1500 |
| Bateria_GastoSeg | Gasto de batería por segundo con la linterna encendida (%) | 0,35 | 0,1–1 |
| Sombra_PausaGolpe | Segundos que la Sombra se retira después de golpearte | 3 | 1–8 |
| **Sombra_AntiAtasco** | Si la Sombra queda trabada 2,5 s, vuelve a patrullar | ✅ | — |
| **Tubos_Falla** | Los tubos fluorescentes de las salas parpadean al azar (apagado = fijos) | ✅ | — |
| **Parque_PerfilBajo** | En el parque se fuerza el perfil liviano (TAA, sin DFAO, tope de 30 FPS) aunque la calidad sea Media o Alta | ✅ | — |
| **Codigos_Teclado** | Los candados con teclado del parque (cofre de la bodega y caja fuerte). Apagado: se abren directo con E y dan su recompensa | ❌ | — |
| Interaccion_MiradaCm | Se recoge el objeto más cercano a un punto delante de tu mirada, a esta distancia en cm (0 = casi como antes) | 150 | 0–250 |
| **Pistas_Activas** | Tecla Y y pista automática según tu progreso | ✅ | — |
| Pista_AutoSeg | Segundos sin progreso para que salga la pista sola | 180 | 60–600 |
| Acto3_Persecucion | Tras la sala vuelves al hospital con el payaso | true | on/off |
| Payaso_VelFinal | Velocidad del payaso final (cm/s) | 520 | 300–700 |
| HospitalGrande_Activo | La puerta del ARCHIVO lleva al hospital grande (en construcción) | false | on/off |
| Salida_Y | Y del hospital a partir de la cual (tras el glitch) pasas al parque. El glitch te deja en -4300 | -4250 | -13000..-4000 |
| **Camara_PrimeraPorDefecto** | El juego arranca en 1ª persona (desmárcalo para volver a la 3ª) | ✅ | — |
| **Botella_Activa** | Se puede lanzar botellas (T / R2) | ✅ | — |
| **UI_BarraRuido** | Muestra la barra de ruido en el HUD | ✅ | — |
| **Agachar_Visual** | Al agacharte la malla se achica (truco de escala 0,72) | ✅ | — |
| **Casona_Cielo** | Domo de estrellas y luna visibles en la Casona | ✅ | — |
| **Negatoscopio_Activo** | La placa 0333 del Ala de Internación y la puerta cerrada que abre. Apagado: la placa desaparece y la puerta queda sin cerrojo | ✅ | — |
| **Casona_Ventanas** | Cristales cálidos de las ventanas de la Casona | ✅ | — |
| **Autoguardado_Activo** | Guarda la partida sola cada 60 s | ✅ | — |
| **Director_Musica** | Una capa de música sube con la tensión del Director y baja sola | ✅ | — |
| Director_MusicaVol | Volumen máximo de esa capa (con tensión 100) | 0,5 | 0–1 |
| **Director_EmpujeMax** | Cada X s la Sombra lejana va a investigar dónde estás (0 = apagado) | 65 | 0–120 |
| Director_EmpujeMin | Mínimo de segundos entre empujes | 40 | 5–120 |
| Subtitulos_Activo | Muestra descripciones de sonidos clave (chillidos) | true | true/false |
| Parque_Recorte | En el parque oculta decals y apaga nube y niebla volumétricas | true | true/false |
| Inercia_Activa | La linterna se retrasa un poco al girar la cámara (primera persona) | true | true/false |
| Inercia_Vel | Velocidad con que la linterna alcanza la cámara; más bajo = más retraso | 8 | 3–20 |
| Camara_FovCorrer | Grados de FOV que se suman al correr (0 = apagado) | 8 | 0–15 |
| Camara_FovVel | Velocidad del cambio de FOV | 5 | 2–12 |
| Aliento_CorrerVol | Volumen del aliento al correr (0 = apagado) | 0,35 | 0–1 |
| Audio_PausaMusica | Factor de volumen de la música al abrir la pausa (1 = no baja) | 0,25 | 0–1 |

> **Si algo falla en un playtest,** apágalo desmarcando su casilla y haz la build. No hace falta tocar ningún Blueprint.

## 2. Probar rápido: `Probar.bat`
Haz doble clic en **`Probar.bat`**, en la carpeta del proyecto. Abre la build más reciente y te deja elegir dónde empezar:

| Opción | Zona | Uso típico |
|---|---|---|
| 1 | Hospital, la sala del despertar | Inicio y linterna |
| 2 | Pasillo de Urgencias | Susto del pasillo, balizas y alarma |
| 3 | Entrada del parque | Llegada y payaso acosador (espera 60 s) |
| 4 | Teatro | Susto del teatro |
| 5 | Noria | Susto de la noria e Isidora |
| 6 | Bodega | Isidora de la bodega |
| 7 | Autos chocadores | Respawn y avenida |
| 8 | Juego normal | Partida completa |

- El juego arranca solo y en 2 segundos te deja en la zona elegida, con el mensaje "PRUEBA: zona".
- Arriba a la izquierda aparece el **panel de prueba**, con **fps, posición X/Y, batería, ruido del paso (×10) y tensión del Director**. Anota los fps de cada zona.
- Sin `Probar.bat` (doble clic en `MundoMagico.exe`), el juego es el normal y no muestra el panel.

> **Ojo:** al saltar se carga la partida guardada, si existe. Para una prueba "en limpio", borra la partida en el menú con **Retroceso** antes de usar `Probar.bat`.

## 3. Lo que se ajusta en el editor sin `DA_Tuning`
Se cambia en el panel **Details** de cada actor del mapa:
- **Luces** (`PointLight`, `SpotLight`): cambia solo Intensity, Attenuation Radius y Light Color. **Cast Shadows** siempre apagado, porque la iGPU no aguanta las sombras.
- **Post-proceso** (`PostProcessVolume`):
  - Exposure: Min = Max, entre −0,5 y +0,5.
  - Vignette: 0,4–0,6.
  - Grain: 0,2–0,3.
  - Saturation: 0,85.
- **Mover objetos:** usa **End** para apoyarlos en el suelo.
- Antes de cambiar algo, toma una captura de cómo estaba.

## 4. Lo que todavía pide a Claude
- La batería de la linterna, por ahora 0,22 % por segundo, sigue dentro del Blueprint del jugador. Pasa a `DA_Tuning` en la próxima fase.
- Cualquier lógica nueva: sustos, IA o mecánicas.

## 5. Puertas con llave (arrástralas tú)
1. En el Content Browser, ve a `MundoMagico/Mundo/`.
2. Arrastra **`BP_DoorLocked`** a una puerta del mapa y **`BP_LlaveFlag`** a donde quieras esconder la llave.
3. Para cada una, en el panel **Details → Actor → Tags**, agrega **el mismo nombre** como primera etiqueta (por ejemplo `LlaveMorgue`).
4. Guarda y haz la build. La llave con ese nombre abre la puerta con ese nombre.
5. Las llaves recogidas **se guardan con la partida**: si sales y vuelves con Continuar, siguen ahí. Con **Iniciar juego** se borran.

## 6. Escondites (arrástralos tú)
1. En el Content Browser, ve a `MundoMagico/Mundo/` y arrastra **`BP_HideSpot`** al mapa, contra una pared y con el frente despejado.
2. Apóyalo con **End**. El jugador entra y sale con **E**. Adentro, la Sombra no lo ve. Si mantiene Shift, contiene la respiración.
3. Pon 2–3 en el pasillo de la Sombra (cerca de `ENE_Sombra_Pasillo`).
4. Guarda y haz la build.
