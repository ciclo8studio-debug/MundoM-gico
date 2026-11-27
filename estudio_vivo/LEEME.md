# Sala de Agentes (Ciclo Studio Game)
- **Ver:** `herramientas\Panel_Estudio.bat` abre `estudio_vivo/panel.html` (se refresca solo cada 30 s).
- **Quién trabaja:** una tarea programada ("Sala de Agentes: turno") corre cada hora, toma los 4 agentes con la actividad más antigua (31 agentes ≈ 8 h por vuelta completa), cada uno lee `CONTEXTO_ESTUDIO.md` y propone 1–2 mejoras/ideas de su área.
- **Salida:** `estado/<agente>.json` (estado, tarea, ideas) y `ideas_resumen.md` (bandeja para el CTO).
- **Límites:** solo leen y proponen. No abren Unreal, no hacen builds, no hacen git, no gastan dinero. El CTO decide qué se implementa.
- **Pausar:** desactivar la tarea `sala-de-agentes-turno` (o `mcp scheduled-tasks update enabled=false`). Requiere el PC encendido y Claude abierto.
