# Changelog — BLACKLINE: NIGHT HAUL

## 0.1.0-dev (en curso)
### 2026-11-27 — v0.1.59 (los minijuegos solo en gasolineras y casas de mision)
- **Reubicados:** los minijuegos ya no salen en el arresto ni en el auto varado. Ahora: **gasolinera** (al cargar combustible, una vez por bencinera) = Sintonia y Corte, y **circulo de entrega de ciertos encargos** (la casa de la mision) = `ContractMinigames` (por defecto C09 sintonia, C15 forcejeo, C18 pestillos) y el final de C21 = pestillos. El resultado aplica decisiones (`SABOTEAR_RADIO_*`, `FORCEJEO_*`, `PORTON_*`) y la entrega sigue normal. `bArrestStruggle` (apagado) conserva el forcejeo en el arresto.
- Verificado en la build v0.1.59 (sin pantalla) con `-minigametest`: la bencinera abre Sintonia y Corte (`SABOTEAR_RADIO_OK`) y la entrega de C18 abre Tres Pestillos en la casa (el bot no sabe apuntarlos: `PORTON_FALLO`), la entrega continua y el tiempo vuelve a 1,00.
### 2026-11-27 — v0.1.58 (-vignette=N)
- **`-vignette=0..3`** muestra la viñeta de un final (0 Ruta Libre, 1 Lobo Solitario, 2 Pacto Amargo, 3 Linea Cortada) a los 5 s, solo para revisarla. Vistas en pantalla real: Ruta Libre y Lobo Solitario (lluvia, el solo junto al furgon, luz roja lejana) se leen bien. Pacto Amargo y Linea Cortada: sin ver todavia.
### 2026-11-27 — v0.1.57 (verificacion en pantalla de minijuegos y viñeta)
- **`-showmg`**: abre los 3 minijuegos seguidos sin bot (pestillos a los 5 s, sintonia a los 14 s, forcejeo a los 23 s) para verlos en ventana. Verificado en pantalla real (iGPU, ~3 FPS, 960x540): Tres Pestillos (barra, zona verde, marcador, tiempo), Sintonia y Corte (dial, emisora, barra de interferencia), Tiron y Contrapeso (banda y marcador) y su fase GOLPE DE REMATE se dibujan bien y son legibles. Tambien la viñeta de Ruta Libre. Pendiente de ver: viñetas de los otros 3 finales y la sensacion de control con teclado.
### 2026-11-27 — v0.1.56 (prueba automatica de Sintonia y Corte y Tiron y Contrapeso)
- **`-minigametest`**: un bot interactua con los puntos de ayuda (el del informante abre Sintonia y Corte) y provoca un arresto (abre Tiron y Contrapeso), y gana ambos. Verificado en la build v0.1.56 (sin pantalla): `Minijuego sintonia: exito` + `AYUDA_INFORMANTE` + `SABOTEAR_RADIO_OK`; `Minijuego forcejeo: exito` + `FORCEJEO_OK`; arrestos=0 (te zafas); dilacion de tiempo vuelta a 1,00. Prueba el cableado y las decisiones, no el dibujo ni el manejo con teclado.
### 2026-11-27 — v0.1.53 a v0.1.55 (mapa real de la Ruta 5 en la zona 6)
- **Zona 6 con waypoints OSM:** `DT_ChileWaypoints_OSM` (354 filas, importada por linea de comandos con `Content/Python/blackline_import_osm.py`). Se activa con `bUseOsmWaypoints` (actor de ruta) o `-osm`; apagado por defecto: la zona 6 sigue con las ciudades. Verificado en la build: `zona 6 (354 waypoints, 1:1000): 3.1 km de ruta` (~2.991 km reales).
- **Bug del orden de filas:** nombres como `Z1_100` el motor los toma como `Z1` + numero y los ordena antes de `Z1_001`, lo que inflaba la ruta a 8,5 km. Los nombres ahora llevan 4 digitos (`Z1_0001`). `osm_ruta.py` ademas reparte los waypoints a distancia pareja (`--spacing 8` km).
- No se ha mirado en pantalla: falta ver como se siente conducir la zona 6 (curvas y pendientes).
### 2026-11-27 — v0.1.52 (prueba automatica del final)
- **`-finaltest`** (parametro de prueba): a los 5 s aplica las 4 ayudas, salta al final y juega solo los pestillos; el log registra `Decision ...`, `Minijuego ...` y `FINAL: ...`. Verificado en la build Development v0.1.52 (sin pantalla): 4 decisiones aplicadas (Solidaridad 4, 4 aliados), el minijuego corrio y termino, y el evaluador dio RUTA LIBRE. Sigue sin verificarse el dibujo de las viñetas y los minijuegos en pantalla.
### 2026-11-27 — v0.1.51 (viñetas de los 4 finales)
- **Viñeta ilustrada** sobre el mensaje de cada final de `EvaluateEnding`: Ruta Libre (amanecer, aliados con faroles, Pancito en el furgon), Lobo Solitario (lluvia, el solo junto al furgon), Pacto Amargo (autos negros, emisario, Pancito tras barrotes) y Linea Cortada (noche, jaula vacia, estatica de radio). Dibujadas con formas en `BlacklineMinimapWidget` (sin assets, sin Tick); son **provisionales**: se reemplazan por laminas cuando existan. Compila; sin probar en juego.
### 2026-11-27 — v0.1.50 (campaña completa de 25 encargos)
- **`bEnableFullCampaign`** (Project Settings > Blackline Contracts, apagado por defecto): la campaña recorre C01 a C25 en orden. Los encargos del arco 5 que no son el ultimo dan una prueba de vida y siguen; el final (decisiones, minijuego, 4 finales) solo se dispara en el ultimo. Apagado: campaña corta de 5, la de la demo, sin cambios. Compila; sin probar en juego.
### 2026-11-27 — v0.1.49 (minijuego Tiron y Contrapeso)
- **Forcejeo al ser arrestado** (modo `Struggle`): contrarresta el tiron con A / D para mantener la barra en la banda; al llenarse el progreso, golpe de remate con ENTER (ventana de 1,4 s). 6 s, camara lenta 0,3. Exito: te zafas (se corta la persecucion, 10 s sin arresto, Rebeldia +1, Sospecha +1). Fallo: arresto normal. Interruptor `bEnableMinigames`. Compila; sin probar en juego.
### 2026-11-27 — v0.1.48 (minijuego Sintonia y Corte)
- **Sintonia y Corte** (modo `Tune` de `UBlacklineMinigameSubsystem`): dial (A / D, flechas o cruceta) contra una emisora escondida; cortar con ENTER / Espacio / A antes de que la interferencia llegue al maximo (6 s, camara lenta 0,3; fallo = -1 s). Se juega en el punto de ayuda del informante: exito = Rebeldia +1, Sospecha -1; fallo = Sospecha +2 (el informante ayuda igual). Interruptor `bEnableMinigames`. Compila; sin probar en juego.
### 2026-11-27 — v0.1.47 (minijuego Tres Pestillos al Limite)
- **Minijuego de la jaula de Pancito** (`UBlacklineMinigameSubsystem`): antes del final de entregar la carga, un marcador que va y viene; detenerlo en la zona verde con ENTER / Espacio / A. 3 pestillos en 6 s (zona mas chica y marcador mas rapido en cada uno; cada fallo resta 1 s). Camara lenta con Time Dilation 0,3 mientras dura (se restaura siempre). Si fallas, Pancito pierde 0,25 de bienestar al evaluar el final. Se dibuja en `BlacklineMinimapWidget`, sin Tick ni assets. Interruptor `bEnableMinigames`.
- Compila (Development); sin probar en juego. Pendiente: Sintonia y Corte, Tiron y Contrapeso.
### 2026-11-27 — v0.1.46 (puntos de ayuda en la ruta)
- **4 puntos de ayuda** (`EPoiKind::Help`): mecanico, vendedora, camionero e informante, a 18 %, 42 %, 55 % y 80 % de la ruta (`HelpPointsAt01`). Auto varado, letrero y balizas; punto celeste en el minimapa. Te detienes y presionas E (Circulo): aplica la decision (`AYUDA_*`), resta segundos al plazo y suma Solidaridad y el aliado. Una vez por partida. Interruptor `bEnableDecisions`. Sin Tick nuevo.
- Compila (Development); sin probar en juego. Falta: minijuego UMG y viñetas de los finales.
### 2026-11-27 — v0.1.45 (decisiones y 4 finales, mapa OSM)
- **Sistema de decisiones** (`UBlacklineDecisionSubsystem`): `SolidaridadRuta`, `RebeldiaCofradia`, `SospechaCofradia` y aliados (Mecanico, Vendedora, Camionero, Informante), guardados en el slot `BlacklineDecisions`. `ApplyChoice("AYUDA_MECANICO")` etc. (una vez por partida; ayudar resta segundos al plazo). Interruptor `bEnableDecisions`.
- **4 finales** (`EvaluateEnding`): Ruta Libre, Lobo Solitario, Pacto Amargo y Linea Cortada. Hoy reemplazan el final de entregar la carga; el de la policia sigue igual. Falta poner en la ruta los puntos donde el jugador decide (siguiente paso) y las viñetas.
- **Mapa real:** `scripts/osm_ruta.py` genera `Content/Data/DT_ChileWaypoints_OSM.csv` (Ruta 5, 479 waypoints, ~3.094 km) desde OpenStreetMap (ODbL: citar en creditos). Aun sin importar a Unreal.
- Compila (Development); sin probar en juego.
### 2026-11-26 — v0.1.44 (apertura más lenta, audio del video, VER APERTURA)
- **El video sonaba mudo dentro del juego:** el componente que toma el audio del video (`UMediaSoundComponent`) lo hace en su Tick y con el juego en pausa no corría. Ahora `SetTickableWhenPaused(true)`. Sin verificar en la PC.
- **Pantalla de inicio con 4 opciones:** NUEVA PARTIDA, **VER APERTURA** (repite el video y vuelve al menú), CONTROLES y SALIR.
- **Apertura más lenta (37,4 s):** plano de Pancho en cámara lenta (x0,75), el rapto en negro de 1,6 s, ruta vacía con silencio, voz de El Patrón frase por frase con pausas de 1,5 a 1,7 s (subtítulos sincronizados por `voz_tiempos.json`), aviso de 4 s. Scripts reproducibles: `cinematica/hacer-clip.sh`, `hacer-voz.mjs`, `hacer-audio.mjs`.
- **Espacio para el preludio y el interludio** (Enzo y Pancho en la cabaña; Enzo buscando con linterna): arreglos `PRELUDIO` e `INTERLUDIO` en `cinematica/src/AperturaV2.tsx`, vacíos hasta tener las láminas. Prompts en `cinematica/GUION_PRELUDIO.md`.
### 2026-11-26 — v0.1.43 (pantalla de inicio)
- **Pantalla de inicio** tras la apertura (o directo si el video no se reproduce): fondo con la imagen de la cabina, título BLACKLINE / NIGHT HAUL y tres opciones: NUEVA PARTIDA, CONTROLES y SALIR. Flechas arriba/abajo (o cruceta) para elegir, ENTER (o A) para aceptar, Esc cierra CONTROLES. El juego queda en pausa hasta elegir NUEVA PARTIDA. Interruptor `bEnableStartScreen`; `-nomenu` la omite. Aparece solo al iniciar una campaña nueva (no con `-zone` ni `-contract`). Sin música por ahora. Archivos nuevos: `Content/Movies/fondo_inicio.png`.
### 2026-11-25 — v0.1.42 (ambiente cinematográfico + apertura con voz)
- **Ambiente como el video** (`SpawnCinematicLook`): un volumen de postproceso sin límites con tono frío azul-verdoso, menos saturación, más contraste, viñeta, grano fino y brillo suave. Barato (sin Lumen ni reflejos). `bEnableCinematicLook` y `LookStrength` (0 a 1, por defecto 0,8) en Project Settings > Blackline Contracts; `-nolook` lo apaga para comparar. Sin Tick.
- **Apertura con voz de El Patrón** (Sabina de Windows procesada, provisional) y sonido del rapto en capas; 24,7 s, mezclada a -16 LUFS. Sin probar dentro del juego.
### 2026-11-25 — v0.1.41 (cinemática de apertura, fase A)
- **Apertura en el juego** (`UBlacklineIntroSubsystem`): reproduce `Content/Movies/apertura.mp4` (16,7 s) al iniciar una campaña nueva; ENTER, Espacio, Esc o A del mando la saltan; el mundo queda en pausa mientras suena. Si el archivo falta, el reproductor falla o pasan 45 s, se omite sola. Interruptor `bEnableIntro` (Project Settings > Blackline Contracts). `-nointro` la omite, `-intro` la fuerza; `-zone` y `-contract` no la muestran. Usa MediaAssets y el plugin WmfMedia (H.264 de Windows). **Sin probar en la PC de 8 GB: probar con la build empaquetada.**
- **Video reeditado:** aviso de contenido al inicio, sin la lágrima, el rapto ocurre en negro (solo se oye), ruta vacía con 1,5 s de silencio, cabina animada (acercamiento lento y faros), mismo tono frío, viñeta y grano en todo. Proyecto Remotion en `cinematica/` (`npx remotion render src/index.ts AperturaV2`).
- Los efectos de sonido del rapto siguen siendo sintéticos y no hay voz de El Patrón (subtítulo).
### 2026-11-25 — v0.1.40 (pendientes de la zona 6, según captura)
- **Pendientes 10 veces más empinadas a 1:1000:** la altura se escala igual que la compresión horizontal (`ElevFactor = min(1, 100/Compresión)`); las zonas 1 a 5 no cambian. El buggy aparecía de lado en una ladera y con el estado en 26 %.
- El panel dice BUGGY / MOTO / CAMION según el perfil (antes siempre FURGON) y el nombre de la zona 6 se acortó para que no se corte.
### 2026-11-25 — v0.1.39 (Chile completo 1:1000)
- **Zona 6 «Chile completo 1:1000»:** une las zonas 1, 2 y 3 (Arica a Puerto Montt) en una sola ruta a escala 1:1000 (`ZoneCompression[6]`). Las zonas 1 a 4 y el circuito (zona 5) no cambian. Interruptor `bEnableFullChileZone`. Prueba: `-zone=6`.
### 2026-11-25 — v0.1.38 (dial de emisoras chilenas)
- **Dial de radio** (tecla T o cruceta derecha): Cooperativa, Bío-Bío, ADN, Pudahuel, Futuro, Corazón, Agricultura, Carolina y FM Dos; tras la última se apaga. Lista editable en `RadioStations`; interruptor `bEnableRadioDial`. El HUD muestra la emisora bajo el minimapa y los subtítulos de La Cofradía siguen mandando.
- **Solo nombres como etiqueta:** no se emite ni se imita programación real ni se muestran frecuencias. Antes de publicar, confirmar si el uso de marcas reales necesita permiso (ver aviso de ficción en `docs/25_release.md`).
### 2026-11-25 — v0.1.37 (moto, camión y camioneta, paso 6 de la modalidad Crazy Taxi)
- **Perfiles por nombre** (`UBlacklineVehicleProfile::CreateByName`): furgón, buggy, moto (450 kg, 9000 RPM), camión (7,5 t, 6 marchas, giro al 70 %, frenada exigente x1,6) y camioneta (2,8 t). Sin assets; `-vehicle=moto|camion|camioneta` los prueba.
- **Vehículo por encargo:** `ContractVehicles` en Project Settings > Blackline Contracts (interruptor `bEnableContractVehicle`). Por defecto C06-C07 moto, C11-C12 camión y C16-C17 camioneta; los 5 de la campaña siguen en furgón. Un encargo sin entrada deja el vehículo puesto (o vuelve al furgón si antes hubo un perfil).
- **Cambio en caliente:** `ApplyVehicleProfile` fija la masa del cuerpo físico y reaplica motor y caja. VERIFY-5.8: `UpdateEngineSetup` / `UpdateTransmissionSetup`. Todos usan la malla y las ruedas del furgón hasta tener las propias. Compila (Development); sin probar en juego.
### 2026-11-25 — v0.1.36 (circuito rectangular, paso 5 de la modalidad Crazy Taxi)
- **Zona 5 «Circuito Black Line»:** lazo cerrado de 2,5 x 1,2 km con esquinas de 150 m, generado por código en `BuildZone` (spline `SetClosedLoop`, sin waypoints ni tabla). Las zonas 1 a 4 no se tocaron. Se prueba con `-zone=5 -vehicle=buggy`; la campaña lineal no pasa por ella.
- Parámetros en la categoría `Chile|Loop` del actor de ruta: `bEnableLoopZone` (interruptor), `LoopLengthM`, `LoopWidthM`, `LoopCornerRadiusM`, `LoopDeliveryAt01`. El círculo de entrega queda a mitad de vuelta (C01 por defecto).
- Sin verificar: tráfico en contra, retén, bencinera y plazo en un lazo (usan distancia 0-1 de la ruta). Compila (Development); sin probar en juego.
### 2026-11-25 — v0.1.35 (perfil buggy, paso 4 de la modalidad Crazy Taxi)
- **Perfil con manejo:** `SteerInputScale`, `RearGripScale` y `HandbrakeRearGripScale` (cola suelta y derrape con freno de mano; se aplican en `RecomputeSurfaceFriction`, sin Tick). Valores por defecto = furgón.
- **Buggy de ejemplo en C++:** `UBlacklineVehicleProfile::CreateBuggyDefaults` (950 kg, 6500 RPM, cámara más baja y cercana). Se prueba sin asset con `-vehicle=buggy`. Sigue con la malla del furgón hasta tener la propia.
- Límite: Chaos no deja girar más que el tope de la rueda delantera; para un giro en U más cerrado hay que bajar `MaxSteerAngle` en la rueda o subirlo en `BlacklineWheelFront` (después). Compila (Development); sin probar en juego.
### 2026-11-25 — v0.1.34 (flecha, giro en U y radio, paso 3 de la modalidad Crazy Taxi)
- **Flecha en el HUD** (arriba al centro) hacia la zona de entrega, con distancia; se pone roja con **GIRO EN U** si el destino queda atrás (>120°) a más de 60 m. Interruptor `bEnableDirectionArrow`.
- **Radio de La Cofradía:** 4 voces (`EBlacklineRadioVoice`: Protocolo arco 1, Caprichoso arco 2, Capataz arcos 3-4, Comandante arco 5) y 6 eventos (inicio, entrega, velocidad baja, choque, tiempo crítico, giro en U). Subtítulo de 1 línea de 4 s bajo la flecha; enfriamiento de 10 s por evento. Textos por defecto en C++; se pueden reemplazar con una tabla `FBlacklineRadioRow` en `RadioTable`. Interruptor `bEnableRadio`. Sin Tick nuevo (el aviso de giro en U se evalúa al pintar el HUD, que ya se repintaba cada cuadro). Compila (Development); sin probar en juego.
### 2026-11-25 — v0.1.33 (reglas por encargo, paso 2 de la modalidad Crazy Taxi)
- **Nuevas columnas en `FBlacklineContractRow`** (0 = no aplica): `MinSpeedKmh`, `LowSpeedDrainScale`, `CollisionTimePenaltySec`, `DeliveryStopSpeedKmh`. El CSV no cambió: los 25 encargos conservan su comportamiento hasta que se llenen.
- **Velocidad mínima:** timer de 0,5 s en el subsistema (sin Tick); bajo el mínimo el plazo corre `LowSpeedDrainScale` veces más rápido, salvo dentro del círculo de entrega.
- **Choque:** un golpe fuerte resta `CollisionTimePenaltySec` al plazo (enfriamiento 2 s) y muestra `CHOQUE -N s`.
- **Entrega con freno:** `DeliveryZone` usa la velocidad de parada del encargo y la multiplica por `DeliveryBrakeToleranceScale` del perfil de vehículo.
- **Interruptores** en Project Settings > Blackline Contracts: `bEnableMinSpeedRule`, `bEnableCollisionTimePenalty`, `bEnableContractStopRule`. Compila (Development); sin probar en juego.
### 2026-11-25 — v0.1.32 (perfil de vehículo, paso 1 de la modalidad Crazy Taxi)
- **`UBlacklineVehicleProfile`** (data asset): masa, motor, caja, cámara y tolerancia de frenada por vehículo. El pawn lo aplica en `BeginPlay` con `ApplyVehicleProfile`. Sin perfil asignado el furgón se comporta igual que antes (valores por defecto = los del constructor). Sin código nuevo por Tick. Compila (Development); sin probar en juego.
### 2026-11-25 — v0.1.29
- **Toque chileno en la ruta** (`SpawnDecor`, interruptor `bSpawnDecor`): postes con el afiche «SE BUSCA: quiltro canela» (se gasta a lo largo de la ruta) y animitas con techo azul y velas, a ambos lados cada ~450 m. Formas básicas; cuesta unos 40 componentes por zona.

### 2026-11-25 — v0.1.28 (persecución y finales)
- **La persecución nunca terminaba** (causa del «llegué al final y no pasó nada»): empezaba con «el jugador es visible» en true y nada lo bajaba, así que no enfriaba, no pasaba a búsqueda y bloqueaba la entrega para siempre. Ahora la visibilidad la deciden las patrullas (cono y línea de vista) y se pierde a las patrullas escapando.
- **Las patrullas ahora sí persiguen:** avanzan con movimiento propio (74 km/h, siguiendo el suelo con un trazo) y giran hacia el furgón; antes usaban CharacterMovement sin NavMesh y no se movían.
- **El final no se pisa:** en un final se bloquean los demás avisos del HUD, se detiene la persecución (sin sirena) y se ignoran los choques con autos.

### 2026-11-25 — v0.1.27
- **Pausa** con Esc (Options en el mando).
- **Furgón congelado en los finales:** suelta acelerador, frena y deja de aceptar controles hasta la nueva partida (`FreezeForEnding`).
- Release: build Shipping y ZIP para testers con `Empaquetar_Shipping.ps1`.

### 2026-11-25 — v0.1.26 (paciencia y final)
- **Cada recarga del mapa costaba -25% de paciencia:** `StartContract` cerraba el contrato viejo como fallido. Ahora lo descarta sin castigo.
- **Choque con autos más justo:** solo cuenta si se solapan las cajas del auto y del furgón (antes se cruzar en el carril vecino contaba y bajó la paciencia 9 veces seguidas). Enfriamiento de 4 s.
- **Final visible:** los textos de final duran 38 s y dicen `[ENTER: nueva partida]`; ENTER (o Start del mando) reinicia al instante; el reinicio automático pasa a 35 s.

### 2026-11-25 — v0.1.25 (corrección del volcado)
- **Causa del furgón atascado tras volcar (confirmada en el log):** el teletransporte del actor no movía el cuerpo físico simulado (z se quedaba en -79 mientras el log decía «repuesto en Z=3350»). Ahora `TeleportVan` mueve el cuerpo físico (`SetAllPhysicsPosition/Rotation`) y lo deja quieto. También lo usa el arresto. Prueba automática: `-teleporttest` manda el furgón al 30% de la ruta a los 8 s y el log muestra la posición final.
- **Caída bajo el mundo:** cada 1 s se revisa si el furgón está 30 m bajo la ruta; si es así, se devuelve a la carretera.
- **Lanzamiento a 300 km/h:** lo causaba el choque con los autos en contra (cajas físicas movidas a saltos por timer). Ahora esos autos no tienen colisión física; el choque lo detecta la ruta: frena el furgón al 25%, -5% de paciencia y mensaje CHOQUE.

### 2026-11-25 — v0.1.23 y v0.1.24
- **Campaña lineal** (v0.1.23, compilada): C01, C09, C15, C18, C21; tras la prueba de vida se viaja al siguiente contrato y su zona (`-zone` / `-contract` la desactivan).
- **Menú de contratos mínimo** (v0.1.24): F5 / F6 elige el contrato anterior / siguiente y recarga la zona. `ShiftCampaign` en el subsistema.
- **Nueva partida:** tras cualquier final (rescate, con costo o malo) y en campaña, a los 25 s se reinicia desde C01 (`ResetCampaign`). Un encargo fallido se repite a los 10 s.
- **Lluvia visible** (`UBlacklineRainComponent`): rayas que acompañan al furgón, solo con clima de lluvia; timer, sin Tick. **Asfalto mojado:** la calzada y la berma se oscurecen según la humedad del clima del contrato.
- **Cabina propia** (`UBlacklineCabinComponent`): tablero, volante, collar rojo colgado del espejo, pelota en el copiloto y foto de Pancito. Formas básicas; se ven con la cámara de cabina (V). Posiciones a ajustar tras verlas.
- **Guardia y barrera con modelo** (`ABlacklineGuardPost`): caseta, guardia con chaleco y barrera roja y blanca; sube con el veredicto de paso limpio.
- **Decisión final:** al llegar al último contrato, 15 s para avisar a la policía (P / Círculo) o entregar a La Cofradía. Nuevo **final de la ley** (dos variantes según la paciencia).
- **Menú de contratos en el HUD:** línea CAMPAÑA con el contrato actual resaltado (F5 / F6).
- **Release:** aviso de ficción y contenido, `docs/25_release.md`, versión del proyecto 0.1.24.
- **Modo ayuda:** H oculta o muestra el recordatorio de controles (decisión 6 del acta).
- El arco 3 usa **C15 Fósil del Desierto** (antes el BOARD decía C12).
### 2026-11-25 — v0.1.21 y v0.1.22
- Barras en el panel: **FURGON** (daño) y **LA COFRADIA - paciencia** (antes la barra del perro). Pancito aparece solo en los mensajes.
- **Audio procedural** (`UBlacklineProceduralAudio`, sin assets): motor segun RPM, lluvia segun el clima, viento segun la velocidad y sirena en persecucion.
- **Arresto:** < 10 km/h con 2+ patrullas a menos de 20 m durante 4 s: pierde la carga, 25% de los viaticos y paciencia; vuelve al inicio; al 3er antecedente, final malo.
- Reunion de los 5 superagentes: `docs/reunion_2026-11-25/ACTA.md`.

### 2026-11-25 — nombres
- El protagonista pasa a llamarse **Enzo** (antes Mateo) y su perro **Pancito** (antes Chuño), por decision del CTO. Las entradas anteriores de este changelog usan los nombres nuevos por consistencia.

### 2026-11-25 (noche) — v0.1.15 a v0.1.20
- Historia nueva (docs/24): Enzo Salinas, su perro Pancito y La Cofradia. Briefings de los 25 contratos, bienestar de Pancito (+10% a tiempo, -15% plazo vencido, -25% carga perdida, -10% al ser descubierto), plazo por encargo, pruebas de vida y finales.
- Suelo: sin triangulos duplicados (manchas negras), desnivel terreno-calzada de 5 cm, faros sin sombras.
- Furgon: curva de torque en RPM reales (Chaos no la normaliza), 800 Nm, llega a ~165 km/h; combustible; recuperacion al volcar (3 s, vuelve al inicio de la ruta; `bRespawnAtRouteStart`).
- Ruta: bencinera y restaurante (E / Circulo), 6 autos en contra, minimapa, reten con manifiesto automatico y veredictos, contrato automatico por zona (`-contract=C09` para forzar uno).
- Patrullas con persecucion propia (sin NavMesh). Teclas: L luces, I motor, J inhibidor, R volver a la carretera (mando: cruceta y Select).

### 2026-11-25
- **Chile comprimido 1:100:** `FChileWaypointRow`, `DT_ChileWaypoints` (26 waypoints de ciudades reales en 4 zonas: Norte, Centro, Sur, Cordillera; ~29 km), `AChileRouteActor` (ruta en spline, calzada con lineas, terreno procedural por bioma) y mapa `L_ChileRoute` (mapa de inicio). Zona con `ZoneId` o `-zone=N`.
- Perfil grafico liviano (DX11, sin Lumen/VSM/RT, sg.*=0, resolucion 50%) aplicado a Blackline.
- Furgon: simulacion de fisica forzada, curva de torque y caja por defecto, motor encendido, camara de tercera persona sin colision del brazo, carroceria y neumaticos visuales, telemetria en el log.
- Input: IMC con modificadores correctos y mapeo de mando PS4 (R2/L2, stick, Cuadrado, Triangulo, Circulo, L1).
- Fix: el furgon caia a traves del suelo por teletransportarlo despues de aparecer; ahora el `PlayerStart` se mueve al inicio de la ruta antes de que aparezca el jugador. Losas de colision de cubos bajo la calzada (1744 en la zona 2).
- **Extras de la ruta:** bencinera y restaurante (`ARoadsidePOI`, E/Circulo), 6 autos en sentido contrario (`ATrafficCar`), minimapa con velocidad, combustible y mensajes (`UBlacklineMinimapWidget`), combustible en el furgon.
- Velocidad: par 800 Nm, marcha final 3.5, cambio 0.2 s (llega a ~165 km/h). Faros sin sombras (sin manchas negras). Material del terreno con brillo minimo propio.
- Scripts: `Rebuild_And_Package.ps1`, `Package_And_Probe.ps1`, `blackline_build_chile_map.py`, `blackline_chile_route.py`.

### 2026-11-22 (noche)
- `UBlacklineQualityGovernor` (subsistema de mundo, sin Tick, timer de 1 s): resolucion adaptativa por FPS medidos, ajusta `r.ScreenPercentage` 60-90 % en pasos de 5 con histeresis (baja al tiro, sube tras 5 mediciones con holgura). Interruptor y limites en Project Settings > Game > Blackline Quality. Compila (Development); sin probar en juego.
### 2026-11-22 (tarde)
- `ABlacklinePatrolCar` (patrulla placeholder con sirena, AIController), `ADeliveryZone` (cierra el contrato al detenerse; bloquea con persecución activa), `AWeatherDirector` (clima por contrato: lluvia, mojado, nieve, niebla), `UContractTabletWidget` (base C++ de la tablet).
- Tests de Automation `Blackline.*` (tabla de 25 contratos, nivel de manifiesto, carga de contrato). Ejecutados: 3/3 pasan (`Automation RunTests Blackline.`).
- `Config/DefaultGame.ini`: 3 niveles de persecución con la patrulla en C++ y ruta de la tabla de contratos.
- Script del mapa: NavMesh, zona de entrega a 1.5 km y director de clima; ahora regenera el mapa aunque el editor lo tenga abierto.

### 2026-11-22
- Contratos: 25 encargos en `DT_BlacklineContracts.csv`, `FBlacklineContractRow`, `UBlacklineContractSubsystem` y ajustes de proyecto.
- Carga: `LoadContract`/`LoadContractFromTable`, evento `OnCargoDestroyed`.
- Retén: nivel de documento exigido por contrato (`ApplyContract`).
- Furgón: `GetEngineRpm`, `GetEngineRpm01`, `GetStealth01`, estado de luces e inhibidor.
- Mapa plano `L_FlatRoad_Chile` (ruta estilo chileno), `BP_BlacklineVan`, inputs y `GM_Blackline` generados por `blackline_build_map.py`.
- Fix: `UpdateDifferentialSetup` no existe en 5.8; ahora `SetDifferentialFrontRearSplit`.
- Fix: `.gitignore` raíz ignoraba todo el C++; excepción añadida en `BLACKLINE_NightHaul/.gitignore`.
- Compila el target `Blackline Win64 Development` y `BlacklineEditor` (hasta el commit del 22-11 antes de los contratos).

### 2026-11-21
- Primera versión del proyecto: contrato de interfaces, módulo C++ (tipos, datos, carga, retén, persecución, terreno, ruedas, furgón, HUD) y 25 documentos de diseño, arte, QA y release por los 31 agentes del estudio.
