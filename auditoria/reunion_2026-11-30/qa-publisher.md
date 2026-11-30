# @qa-publisher · Reunión 30-11-2026 (demo itch.io 10-12)

## 1. Puntaje: 5,5 / 10 (el 26-11 figuraba 6,0)
| Q | Estado | Por qué |
|---|:-:|---|
| Q1 humo | ✘ | Nadie jugó la RC1 (rc1_final_2026-11-27). Sin humo no hay nada verificado |
| Q2 kit | ◐ | Mensaje listo con teclas (Shift, C por confirmar); faltan `[LINK]`, `[CLAVE]` y probar el ZIP en limpio |
| Q3 página | ◐ | Reescrita al Plan B; sin capturas ni butler |
| Q4 builds | ✔ | 6 builds, ZIP 0.3.140 de 1,21 GB |
| Q5 log | ✔ | Solo medido en Casona y viaje al parque; hospital sin medir |
Fórmula = 6,0; resto 0,5 porque el 26-11 no salió nada a testers y la subida con butler nunca se probó.

## 2. Calendario (C = CTO, Cl = Claude)
| Día | Quién | Qué |
|---|---|---|
| 30-11 | C | Cerrar Claude/Edge/Epic; humo de 60 min con `v0.3.141_dev` (hospital, FPS, log) y confirmar C agacha |
| 30-11 | C | Instalar butler, `butler login`, subir ZIP a canal privado `windows-rc1` |
| 30-11 | Cl | Leer el log del humo, triage 🔴🟠🟡, completar teclas en kit y página |
| 1-12 | C | Freeze: decidir qué build es RC1; generar 3-5 claves de descarga y enviarlas por su cuenta (2 con iGPU) |
| 1-12 | Cl | Dejar `[LINK]`/`[CLAVE]` rellenos y el mensaje listo; probar ZIP en carpeta limpia |
| 2-12 | C | Tomar 5 capturas (Win+Alt+PrtSc) jugando; Cl: subir texto de la página a itch.io en Draft si el CTO da acceso |
| 2-12 | Cl | Recoger respuestas y logs de testers; corregir solo 🔴 |
| 3-12 | C+Cl | RC2 con arreglos 🔴 (una build, un editor); humo corto de 20 min |
| 4-5-12 | C | Sesiones de 15 min x3 sin cierres (T1); reportes de testers |
| 6-7-12 | Cl | Solo regresión de 🔴; sin features nuevas; CHANGELOG y patch notes |
| 8-12 | C | Gold: butler push a canal `windows-demo` en Draft/Restricted; descargar y jugar 10 min como tester |
| 9-12 | C | Revisar página (View page), SmartScreen en la descripción; no publicar si hay cierre |
| 10-12 | C | Visibility: Public; compartir enlace. Plan B: publicar 0.3.87 si RC falla |

## 3. Riesgos top 3
| # | Riesgo | Mitigación |
|---|---|---|
| 1 | Cuelgue de GPU en iGPU de testers (un solo cierre detiene la publicación) | Humo hoy con 4 GB libres; Plan B sin viaje de mapa; requisitos claros en la página |
| 2 | Testers recién el 1-12: solo ~48 h de feedback antes de RC2 (3-12) | Enviar el 1-12 temprano; pedir logs primero, cuestionario después |
| 3 | Pipeline sin probar (butler, ZIP, claves, SmartScreen) y ~40 commits sin push | Subida de prueba hoy; el CTO hace `git push` hoy como respaldo |

## 4. Qué recortar
| Recorte | Razón |
|---|---|
| Localización (inglés) y página en inglés | No es del 10-12; la demo va en español |
| Calidad de cuestionario a 5 preguntas (cierres, FPS, dónde se perdió, miedo, nota) | Respuestas más rápidas |
| Videos/teaser en la página | Solo capturas |
| Renombres, ReceiveTick, interruptores T5 no críticos | Post-demo |

## 5. Decisiones para el CTO
| # | Decisión | Mi recomendación |
|---|---|---|
| D1 | ¿Testers privados el 1-12 con `_dev` (muestra FPS) o Shipping? | `_dev` con panel FPS: mide mejor en iGPU |
| D2 | ¿Mover fecha pública si el humo de hoy o los testers dan un cierre? | Sí a 17-12; publicar con un cierre daña la reputación |
| D3 | ¿Publicar solo "Hospital + Acto 3" (Plan B) y vender parque/Casona como "próximamente"? | Sí, ya está en el kit |

## 6. Qué falta del proyecto completo
| Área | Falta |
|---|---|
| Localización | Cero: textos hardcodeados en el jugador, sin StringTable, fuente sin `%` ni flechas |
| Packaging | `DefaultGame.ini` sin packaging settings, `DirectoriesToNeverCook`, NavMesh y `BP_Giratorio` escala 0 sin confirmar |
| Verificación | Parque y Casona: 3x15 min sin cierres, 25 FPS, tránsito sin cuelgue; tests automáticos propios: ninguno |
| Publicación | Steam (post-itch), página de Steam, clasificación por edades, kit de prensa y tráiler (Remotion) |
