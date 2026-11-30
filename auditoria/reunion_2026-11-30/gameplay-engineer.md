# @gameplay-engineer — Reunión de avance 30-11-2026
Fuentes: CONTEXTO, camino_10_10, auditoría 09-11, CHANGELOG (0.3.141), BOARD. Sin abrir Unreal ni jugar.

## Puntaje: 6,0 / 10 (sin cambio; el tope hoy es "construido", no "verificado")
| Criterio | Estado | Justificación |
|---|:-:|---|
| G1 Linterna que ahuyenta (A3) | ◐ | Construida 0.3.64; caso N2 sin ejecutar; la linterna cambió en 0.3.138 (cono, relleno, viñeta) y nadie probó la interacción con la Sombra |
| G2 Pistas Y / 180 s (A4) | ◐ | 0.3.74, caso N3 sin ejecutar |
| G3 Botella + barra de ruido (A5) | ◐ | 0.3.65; interruptores ya en `DA_Tuning` (0.3.114); botella sin probar |
| G4 Sombra justa (A7) | ◐ | 0.3.65, caso N5 sin ejecutar |
| G5 Director y autoguardado | ✔ | Cerrado por el CTO el 25-11 |
Cuenta: 1 ✔ + 4 ◐ = 6,0. Sube a 8,0 con un humo corto de G1–G4 y a 10 solo si además PostViaje se confirma jugado.

## Falta antes del 10-12 (prioridad)
| # | Tarea | Quién | Costo |
|---|---|---|---|
| 1 | Jugar `v0.3.141_dev` con ≥ 4 GB libres: hospital → TV → parque 5 min, mirar `[PostViaje]` en el log | CTO | 30 min |
| 2 | Casos N2 (linterna ahuyenta), N5 (pausa tras golpe), N3 (pista a 180 s), botella con T en Pabellón 4 | CTO | 20 min |
| 3 | Confirmar que PostViaje no rompe la Sombra: 60 s de respiro la deja ausente tras el viaje; verificar que no se sienta "mundo vacío" | CTO | en el humo 1 |
| 4 | Quitar mensajes de diagnóstico de `BP_AI_Sombra.RevisarLinterna` si N2 pasa | yo | 10 min de editor |
| 5 | Documentar teclas agacharse/correr (kit de testers) | yo | 5 min |
Nada de features nuevas: freeze 1-12.

## Riesgos top 3
| Riesgo | Prob. | Mitigación |
|---|:-:|---|
| R1: 0.3.141 sin jugar; PostViaje (GC + pool bajo + timers) puede dejar bug nuevo o no evitar el cuelgue | Alta | Humo 1 hoy; `PostViaje_Activo` = false revierte todo; si falla, demo sin parque (Plan B) |
| R2: A3/botella/Sombra nunca jugadas y la linterna cambió después; la IA es una FSM en Tick sin BT | Media | Humo 2; si N2 falla, dejar la Sombra en modo simple (sin huir) con interruptor |
| R3: BP del jugador de 11 MB con `ReceiveTick` heredado; un guardado corrupto a días del freeze | Baja/crítico | Backup del .uasset antes de tocar; sin cambios al BP tras el 1-12 |

## Qué recortar (si el humo falla o no hay tiempo)
Orden: A5 barra de ruido, botella (T), pistas por tiempo, y por último la huida de la Sombra (A3). Se conserva: linterna, Sombra con golpe justo y autoguardado.

## Decisiones para el CTO
1. ¿Jugar hoy o mañana la 0.3.141_dev con RAM libre? Sin eso no hay cómo decidir parque sí/no (límite: 2-12, antes de rc2).
2. Si el parque sigue colgándose: ¿salir con Plan B (hospital → FIN) y el parque en la versión completa? Recomiendo sí.
3. ¿Se aprueba congelar las mecánicas hoy (solo bugfix hasta el 10-12)?

## Post-demo (proyecto completo)
| Área | Falta |
|---|---|
| IA | Migrar FSM a AIController + BT/Blackboard + AIPerception (hoy variables compartidas); Casona y Parque con su propia IA y escondites |
| Jugador | Partir el BP monolítico en componentes (`AC_Linterna`, `AC_Sigilo`, `AC_Interaccion`); mover `ReceiveTick` a timer 0,1 s |
| Datos | Coordenadas literales a `BP_Marcador`; índices `Payasos[n]` por ForEach; PrintString/debug tras `bDebug` |
| Niveles 2–3 | Puertas con código, superficies sonoras, cordura, 1ª/3ª persona completa, tránsito parque → Casona sin cuelgue |
| QA | Suite de humo repetible y 3×15 min por nivel sin cierres |
