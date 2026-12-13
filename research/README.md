# research/ — base de conocimiento técnico

Funciona en el PC, nunca en la consola. Solo usa SQLite (incluido en Python), sin servicios de pago.

```sh
python research/kb.py build                      # crea knowledge.db desde seed/*.json + toda la documentación .md
python research/kb.py search "clase 6 XInputd"   # búsqueda de texto completo (FTS5, sin tildes)
python research/kb.py show K-0008
python research/kb.py stats
python research/kb.py add                        # alta guiada (escribe en seed/local.json)
```

- `seed/knowledge.json`: hallazgos con su nivel de evidencia, fuente, archivos y limitaciones.
- `seed/kernel_ordinals.json`: ordinales de xboxkrnl y xam que usa el código, y dónde.
- `seed/experiments_bugs.json`: experimentos (incluidos los fallidos) y errores.
- `seed/dependencies.json`: dependencias y licencias.

`knowledge.db` no se versiona: se regenera con `build`.

## Búsqueda semántica opcional (Ollama)
Si instalas [Ollama](https://ollama.com) y un modelo de embeddings (`ollama pull nomic-embed-text`), puedes añadir embeddings a cada registro y buscar por significado. No está implementado todavía (`docs/TASKS.md`). La búsqueda FTS5 funciona sin nada de esto. Cualquier recomendación de una IA se verifica con código, documentación o pruebas antes de guardarla.
