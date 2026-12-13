# Roadmap de Blue360 Ultimate

Fases del prompt maestro (`docs/PROMPT_MAESTRO.md`, sección 28). No se pasa a una fase compleja con errores críticos abiertos en la base.

| Fase | Contenido | Estado |
|---|---|---|
| 0. Investigación | Auditoría, base de conocimiento, catálogo, entorno | ✅ Primera versión (`docs/AUDITORIA.md`, `research/`, `devices/`) |
| — Actualizaciones | Fork como origen, manifiesto v2, Novedades, beta, `release.py` | ✅ Código y pruebas en PC · ⏳ falta compilar con el XDK y probar en consola |
| 1. Estabilidad | H1 activo, H2, recuperación, modo seguro | 🔶 H1: hipótesis + rama de corrección. H2: protegido, causa abierta |
| 2. Controles | Más mandos, perfiles, calibración, zonas muertas, catálogo en la consola | ⏳ Catálogo listo en PC; la consola aún usa `BtHid_DetectPadType` |
| 3. Audio | Optimizar SBC, perfiles de latencia, AirPods, DSP, investigar micrófono | ⏳ |
| 4. Diseño | Rediseño del Manager, temas, mandos interactivos, Guía | 🔶 Pantalla de novedades con la nueva paleta |
| 5. Multimedia | FLAC/OGG/WAV, listas M3U, metadatos, sin límite de 200 canciones | ⏳ |
| 6. Conectividad | Companion Windows/Android (desactivado por defecto, emparejado con código) | ⏳ |
| 7. Optimización | Benchmarks, memoria, VMX128 donde se mida beneficio | ⏳ |
| 8. Lanzamiento | Instalador, matriz de compatibilidad, Releases estables | 🔶 `release.py` listo |

## Limitaciones de diseño (documentadas, no se van a "simular")
- **La consola solo ve Releases, no commits.** El XDK no puede ejecutarse en la CI y el `.xex` se firma con tu clave.
- **Sin funciones propietarias de Apple** (ANC, audio espacial, estuche) mientras no haya un protocolo público verificado.
- **Sin Xbox Live** ni servicios oficiales.
- **aptX/LDAC:** sin implementación libre compatible con la licencia. AAC y LC3 están por evaluar (coste de CPU en PowerPC).
