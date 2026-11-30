# @ux-toolsmith: reunión de avance 30-11-2026 (demo 10-12; freeze 1-12, rc2 3-12, gold 8-12)

## 1. Puntaje: 6,5 / 10 (el 26-11 era 7,0; bajo 0,5 por falta de humo y de documentación de teclas)
| Criterio | Estado | Justificación |
|---|:-:|---|
| U1 avisos por dispositivo | ◐ | 0.3.62; caso N1 sin ejecutar |
| U2 páginas y pantalla FIN | ◐ | 0.3.63-0.3.83; caso N6 sin ejecutar |
| U3 subtítulos | ✔ | Cerrado por el CTO el 25-11 (sin detalle por ítem) |
| U4 mezcla y música por tensión | ✔ | Ídem; la v0.3.141_dev añade cortina de carga y nadie la ha jugado |
| U5 menú de opciones | ◐ | Existe; caso H1 sin ejecutar; agacharse y correr sin documentar |

## 2. Qué falta antes del 10-12 (prioridad)
| # | Tarea | Quién | Costo |
|---|---|---|---|
| 1 | Humo de U1, U2, U5 y la cortina nueva con la v0.3.141_dev (N1, N6, H1 y Sprint B) | CTO | 30 min |
| 2 | Tarjeta de controles en pausa y aviso de una sola vez (F, E, Y, T, agacharse, correr); interruptor `UI_AyudaControles` | ue-umg / ui-programmer | 1 sesión de editor |
| 3 | Textos para itch.io y menú: teclas y requisitos (8 GB, cerrar otras apps, posible cuelgue tras viajar) | writer / release-manager | solo texto |
| 4 | Verificar en la build Shipping los glifos ▲ ✕ ↓ ↑ y las ñ, tildes y ¿¡ de los subtítulos (largo máximo por línea) | CTO + qa | 10 min en la humo |
| 5 | Aviso de fotosensibilidad al primer inicio (glitch del hospital); interruptor en `DA_Tuning` | accessibility + ue-umg | 1 widget estático |

## 3. Riesgos top 3
| # | Riesgo | Mitigación |
|---|---|---|
| 1 | La v0.3.141_dev no se ha jugado y la cortina reusa `MostrarCarga` (2,4 s): puede tapar teclas o solaparse con la transición TV | Jugarla hoy; si falla, `PostViaje_Cortina` en false (sin reconstruir BPs) |
| 2 | Freeze 1-12 con U1, U2 y U5 aún ◐: un bug de HUD o pausa aparece recién con testers | Humo hoy; después del freeze solo texto y `DA_Tuning`, nada de widgets nuevos |
| 3 | `BP_ThirdPersonCharacter` (10 MB) concentra HUD, pausa y opciones: cada cambio de UI arriesga corrupción o regresión de la barra de ruido, la linterna o el autoguardado | Cambios mínimos; el widget nuevo va aparte y se abre desde un solo nodo; respaldo del .uasset antes de editar |

## 4. Qué recortar y triaje de la bandeja (31 + 8 ideas)
| Decisión | Ideas |
|---|---|
| **Sí, antes del 10-12** | Controles y pistas de teclas (6 agentes proponen lo mismo: se hace una sola vez); fotosensibilidad; requisitos y aviso de RAM en itch.io (solo texto); revisión de glifos y largo de subtítulos; silencio de audio al viajar solo si el humo muestra un pico |
| **Después de la demo** | Ayuda de visibilidad nocturna; flecha de objetivo (el triángulo se queda); EN/ES con String Table; normalización a -23 LUFS; ducking por la Sombra (la mezcla actual basta); colores por zona; mensajes de carga por texto; sacar la UI del personaje |
| **Descartar o ya cubierto** | Las ~20 ideas de purga de RAM, pausa tras el viaje y pantalla de carga: ya están en la v0.3.141 (`PostViaje_*`); falta probarlas, no escribir más |
| **No es de mi área** | LOD de IA, búsqueda en último punto (ai-programmer); presupuesto de texturas (technical-artist) |

## 5. Decisiones para el CTO
| # | Decisión | Mi recomendación |
|---|---|---|
| 1 | ¿Entra la tarjeta de controles (pausa y aviso único) antes del freeze del 1-12? | Sí: es lo único que un tester no puede adivinar |
| 2 | ¿Entra el aviso de fotosensibilidad en la demo pública? | Sí: una pantalla, bajo riesgo, y evita quejas por el glitch |
| 3 | ¿La demo sale solo en español, con las teclas y requisitos de itch.io en ES y EN? | Sí; la localización completa va después |

## 6. Falta del proyecto completo (3 niveles)
| Área | Pendiente |
|---|---|
| Accesibilidad | Remapeo e invertir eje Y, tamaño de texto, SafeZone, volúmenes separados (SFX, ambiente, voz), iconos de mando |
| Audio 3D | Atenuación de los 20 SoundWaves y 16 AmbientSound, `AudioVolume` con reverb por zona, concurrencia, linterna con un solo set de sonidos (estado actual sin verificar desde la auditoría del 9-11) |
| UI y datos | `BP_UIManager` fuera del personaje; `Opciones.sav` con versión; subtítulos y HUD de Casona y parque; localización EN |
| Herramientas | `config_rutas.py` (16 scripts con rutas absolutas), README de lanzadores, preflight de RAM en `Probar.bat`, registro CSV de viajes |
