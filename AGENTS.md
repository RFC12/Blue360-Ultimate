# AGENTS.md

Las instrucciones para agentes de IA (Claude Code, Codex, Gemini, etc.) están en [`CLAUDE.md`](CLAUDE.md). Valen igual para todos.

Reparto sugerido cuando se trabaja con varios agentes en paralelo (prompt maestro, sección 29):

| Agente | Toca | No toca |
|---|---|---|
| Investigación | `research/`, `docs/*.md` | `src/`, `manager/` |
| Plugin / estabilidad | `src/` en ramas `fix/...` | `manager/`, publicación |
| Manager / UI | `manager/`, `tools/preview/` | `src/` (salvo `bt360_ipc.h` con versión) |
| Pruebas | `tools/hosttest/`, `.github/workflows/` | lógica de producción |
| Publicación | `CHANGELOG.md`, `tools/release.py` | siempre con confirmación humana |

Antes de integrar: CI en verde, `HANDOFF.md` al día y, si toca el plugin, prueba en hardware registrada en `docs/PRUEBAS.md`.
