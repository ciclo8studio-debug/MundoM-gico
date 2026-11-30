# Acta — Reunión completa de los 5 super-agentes (30-11-2026)

Informes: `tech-lead.md`, `gameplay-engineer.md`, `world-builder.md`, `ux-toolsmith.md`, `qa-publisher.md` (esta carpeta).

## Puntajes
| Departamento | 26-11 | Hoy | Por qué |
|---|:-:|:-:|---|
| 🛡️ @tech-lead | 6,0 | **5,5** | 8 versiones (0.3.134 a 0.3.141) sin jugar; cuelgue de GPU sin causa confirmada |
| 🕹️ @gameplay-engineer | 6,0 | **6,0** | G5 ✔; G1–G4 construidos, nunca jugados; la linterna cambió en 0.3.138 |
| 🏚️ @world-builder | 7,0 | **6,5** | criterios dan 7,0, bajo 0,5 por parque colgado el 27-11 y 0.3.141 sin jugar |
| 🎨 @ux-toolsmith | 7,0 | **6,5** | U1, U2, U5 sin humo; teclas de agacharse y correr sin documentar |
| 🧪 @qa-publisher | 6,0 | **5,5** | humo Q1 sin ejecutar; ZIP y butler sin probar; a los testers no les llegó nada el 26-11 |

## Consenso (los 5 coinciden)
1. **Lo que falta no es construir, es jugar.** Un solo humo de la `v0.3.141_dev` con ≥ 4 GB libres (~60 min) mueve los 5 puntajes.
2. **Congelar mecánicas y cosméticos desde hoy**; freeze duro el 1-12. Sin segunda ronda de parches.
3. **Plan B listo:** si el viaje al parque cuelga, la demo sale sin parque (`Demo_SinParque`) y la Casona queda fuera.
4. **Respaldo:** `git push` de los dos repos hoy (~40 commits sin subir).

## Calendario propuesto
| Fecha | Quién | Qué |
|---|---|---|
| 30-11 | CTO | humo de 60 min con la `v0.3.141_dev` (RAM libre ≥ 4 GB); `git push` |
| 30-11 | Claude | quitar mensajes de diagnóstico de la Sombra; tarjeta de controles y aviso de fotosensibilidad (solo si el humo pasa) |
| 1-12 | CTO + Claude | decisión parque sí/no según el humo; freeze; claves a testers |
| 2-12 | CTO | butler probado con una subida privada |
| 3-12 | todos | rc2 + FPS en Shipping |
| 8-12 / 10-12 | — | gold / pública |

## Decisiones para el CTO
1. ¿El humo único es hoy o mañana temprano? (sin él no hay decisión del parque)
2. Si hay un cierre de GPU: ¿Plan B (Hospital + Acto 3) el 10-12, o mover la fecha al 17-12?
3. Casona: fuera de la demo (recomendado por world-builder y tech-lead).
4. Testers: build `_dev` o Shipping.
5. Demo solo en español, con teclas y requisitos de RAM en la página de itch.io (ES y EN).
6. Tarjeta de controles y aviso de fotosensibilidad antes del freeze: sí/no.

## Post-demo (proyecto completo)
IA con BT/Perception, partir el BP del jugador (10 MB), marcadores en vez de coordenadas, Casona completa, luz y ritmo del parque, `ReceiveTick`, Perfil A (solo con OK del CTO), niveles 2–3, inglés, ducking y normalización de audio.

## Recorte si falta tiempo
ruido → botella → pistas → huida de la Sombra → Casona → parque.
