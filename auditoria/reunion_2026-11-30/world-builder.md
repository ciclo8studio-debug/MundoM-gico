# @world-builder — Reunión de avance 30-11-2026 (demo pública 10-12)

## 1. Puntaje: 6,5 / 10 (el 26-11 era 7,0)
| Criterio | Estado | Justificación |
|---|:-:|---|
| W1 Atmósfera HTML | ◐ | Casona validada por el CTO; hospital y parque sin humo. Se apagó niebla volumétrica (0.3.139) y se subió luz (0.3.140) a ciegas |
| W2 Casona recorrible | ◐ | Sigue "falta un piso"; recorrido completo sin jugar |
| W3 Páginas 1–15 | ✔ | Cargadas; lectura sin probar |
| W4 Canon de Isidora | ✔ | Aprobado 18-11 |
| W5 Recorrido cerrado | ◐ | Hospital → parque → TV → FIN no se ha jugado entero con v0.3.141_dev |
Cuenta = 7,0; resto 0,5 por riesgo: la v0.3.141 está construida y nadie la jugó, y el parque tuvo cuelgue el 27-11.

## 2. Qué falta antes del 10-12 (prioridad)
| # | Tarea | Quién | Fecha tope |
|---|---|---|---|
| 1 | Humo de v0.3.141_dev con ≥ 4 GB libres: hospital → glitch → parque 5 min sin cuelgue | CTO | 1-12 (freeze) |
| 2 | Revisar con la build la luz del parque (SkyLight 0,9 / luna 1,8) y la noria: quemado o plano | CTO + yo | 1-12 |
| 3 | Decidir Casona dentro o fuera de la demo y arreglar "falta un piso" solo si entra | CTO | 1-12 |
| 4 | Flecha de objetivo en vez de triángulo (cosmético, bajo riesgo) | Claude | rc2 3-12 |
| 5 | Descompresión tras el glitch (W8): ajustar tiempos de `CAM_CineParque`, sin mapa nuevo | Claude | rc2 3-12 |

## 3. Riesgos top 3
| Riesgo | Prob. | Impacto | Mitigación |
|---|:-:|:-:|---|
| Cuelgue de GPU tras viaje hospital → parque (hipótesis RAM) persiste | Alta | Crítico | Si falla el humo del 1-12, activar `Demo_SinParque` (FIN en el hospital) |
| Parque nunca validado en ritmo/luz (enemigos todos en la avenida, retroceso largo a la cabina) | Alta | Alto | Aceptar tal cual en la demo; anotar para post-demo |
| Congelar el 1-12 sin haber jugado la v0.3.141 → sorpresas en rc2/gold | Media | Alto | El humo del punto 1 es condición del freeze |

## 4. Qué recortar
| Recorte | Ahorro |
|---|---|
| Casona fuera de la demo (adelanto solo como texto/tráiler) | Evita otro viaje de mapa (cuelgue) y el piso faltante |
| Páginas del parque (41–62) sin pulir; lectura de 1–15 basta | Cero trabajo de diseño |
| Sustos físicos nuevos (noria, teatro, túnel), lluvia visible, redistribuir enemigos | Post-demo |

## 5. Decisiones para el CTO
1. **Casona en la demo:** ¿fuera (recomendado) o como adelanto jugable con su piso arreglado?
2. **Fallback del parque:** si el humo del 1-12 cuelga, ¿pasamos a `Demo_SinParque` sin más pruebas?
3. **Luz del parque:** ¿te sirve el nivel actual o prefieres bajarlo antes del freeze (solo 2 valores)?

## 6. Proyecto completo (post-demo)
| Área | Falta |
|---|---|
| Parque | Lenguaje de luz (segura/penumbra/oscuridad), enemigos por zona, sustos físicos, atajo al final (W4), reducir 62 páginas a ~25 con sentido |
| Casona | 3 pisos completos, escondites, salida del ático, páginas 16–40 |
| Técnico | Coordenadas fijas del BP del jugador a volúmenes de zona (W7); `actores.json` desactualizado |
| Narrativa | Hilo hospital → Casona → parque en el orden final; Casona de nuevo en el recorrido principal |
| Render | Con ≥ 8 GB o Perfil A (con OK del CTO): volver a niebla volumétrica y Lumen |
