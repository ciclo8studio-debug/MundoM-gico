# @tech-lead — Reunión de avance 30-11-2026 (demo pública 10-12; freeze 1-12, rc2 3-12, gold 8-12)

## Puntaje: 5,5 / 10 (baja de 6,0)
| Criterio | Estado | Justificación |
|---|:-:|---|
| T1 RC sin cierres (3 × 15 min) | ◐ | Hospital 1 sesión de 32 min; el viaje al parque se cuelga y la v0.3.141_dev nadie la ha jugado |
| T2 25 FPS en Baja (Shipping) | ◐ | Último dato ~30 FPS en hospital (v0.3.84); parque sin medir |
| T3 Calidad automática | ✔ | Medida en 0.3.84 |
| T4 Pipeline de release | ◐ | ZIP 1,21 GB listo; butler/itch.io sin hacer; ~40 commits sin push (riesgo de pérdida) |
| T5 Reglas técnicas | ◐ | `ReceiveTick` heredado; sin interruptor en linterna (0.3.138) |
Baja 0,5: en 7 días hubo 8 versiones (0.3.134→0.3.141) tocando renderer/mapas/niebla, todas sin jugar. Se construye más rápido de lo que se verifica.

## Falta antes del 10-12 (prioridad)
| # | Tarea | Quién | Fecha |
|---|---|---|---|
| 1 | Humo único de `v0.3.141_dev`: hospital → TV → parque 5 min, con ≥ 4 GB libres y 0 `DEVICE_HUNG` | CTO | 1-12 (antes del freeze) |
| 2 | Decidir parque sí/no según ese humo; si cuelga, `Demo_SinParque`=true | CTO | 1-12 |
| 3 | `git push` de ambos repos (~40 commits) | CTO | hoy |
| 4 | butler: instalar, login, subida de prueba a canal privado `windows-rc1` | CTO | 2-12 |
| 5 | Medir FPS en Shipping (`Probar.bat` → 9): hospital y parque | CTO | 2-12 |
| 6 | Shipping + ZIP de la versión congelada, `[LINK]`/`[CLAVE]`, teclas agachar/correr | Claude/CTO | 3-12 (rc2) |
| 7 | Subida final y verificación de descarga limpia | CTO | 8-12 (gold) |

## Riesgos top 3
| Riesgo | Prob. | Impacto | Mitigación |
|---|:-:|:-:|---|
| Cuelgue de GPU tras viaje (hipótesis RAM de la iGPU) sigue sin confirmar; 5 arreglos distintos (0.3.137–0.3.141) sin prueba completa | Alta | Crítico | Un humo con ≥ 4 GB libres; plan B ya listo (`Demo_SinParque`); requisitos mínimos en la página de itch.io |
| Cero verificación jugada: 8 versiones y Sprint B sin humo; riesgo de regresión en gold | Alta | Alto | Congelar features el 1-12; desde ahí solo arreglos de bloqueantes |
| Pipeline y respaldo: butler sin probar, ~40 commits sin push, build en un solo PC de 8 GB | Media | Alto | Push hoy; subida de prueba el 2-12; ZIP guardado en 2 sitios |

## Qué recortar
- Parque completo (si falla el humo del 1-12) y adelanto de la Casona: quedan para la versión completa.
- Ajustes cosméticos nuevos (linterna, noria, portada), B5 (inercia/FOV), B8 maniquí, B2 negatoscopio sin recompensa.
- Refactor del `ReceiveTick` y cualquier Perfil A: post-demo.

## Decisiones para el CTO
1. Hacer el humo de 0.3.141_dev el 1-12 por la mañana, con Claude/Edge/Epic cerrados. Si 0 cuelgues en 5 min, el parque entra; si no, sale. Sin segunda ronda de parches.
2. Freeze duro el 1-12: desde ahí no se tocan renderer, mapas ni lógica; solo bloqueantes.
3. Hacer `git push` hoy y probar butler el 2-12 (no dejarlo al 8-12).

## Falta del proyecto completo (post-demo)
| Área | Pendiente |
|---|---|
| Nivel 2 y 3 | Casona jugable de punta a punta y parque estable; tránsito Hospital → Casona → Parque sin cuelgue |
| Rendimiento | Perfil A por partes (Lumen/Substrate/DF) con OK del CTO; dieta de Content (38 GB, ~6 GB sin uso); límite de texturas |
| Arquitectura | Quitar `ReceiveTick`; dividir `BP_ThirdPersonCharacter` (10 MB) en componentes; guardado con versión y opciones separadas |
| Requisitos | Definir hardware mínimo (RAM libre ≥ 4 GB, iGPU) para testers y Steam |
| Calidad | Interruptores `DA_Tuning` faltantes (linterna), suite de humo repetible, respaldo del proyecto Unreal |
