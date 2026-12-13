<p align="center">
  <img src="assets/brand/blue360_lockup_horizontal.png" alt="Blue360" width="320" />
</p>

<h1 align="center">Blue360 Ultimate</h1>

<p align="center">
  Bluetooth, mandos modernos y música para Xbox 360 RGH/JTAG — con actualizaciones desde GitHub y novedades visuales.
</p>

<p align="center">
  <a href="https://github.com/RFC12/Blue360-Ultimate/actions/workflows/ci.yml"><img src="https://github.com/RFC12/Blue360-Ultimate/actions/workflows/ci.yml/badge.svg" alt="CI" /></a>
  <a href="https://github.com/RFC12/Blue360-Ultimate/releases"><img src="https://img.shields.io/github/v/release/RFC12/Blue360-Ultimate?include_prereleases&label=Versi%C3%B3n&style=flat-square&labelColor=30363d&color=2d8cff" alt="Versión" /></a>
  <img src="https://img.shields.io/badge/Xbox_360-RGH_%C2%B7_JTAG-2fb63a?style=flat-square&labelColor=30363d" alt="Xbox 360 RGH JTAG" />
  <a href="LICENSE.md"><img src="https://img.shields.io/badge/Licencia-MIT_%2B_BTstack_no_comercial-57606a?style=flat-square&labelColor=30363d" alt="Licencias" /></a>
</p>

> **Estado: en desarrollo (beta).** Blue360 Ultimate parte de Blue360 v3.4.0. Lo nuevo de este fork está probado en el PC (pruebas automáticas, fuzzing, verificación de firmas), pero **todavía no se ha compilado con el XDK ni probado en una consola**. Consulta [`HANDOFF.md`](HANDOFF.md) para el estado exacto.

## Qué es

Un fork de **[Blue360](https://github.com/sebastian09781/Blue360)** (de Juan Sebastián Rodríguez Casas) que busca llevarlo al máximo que permite una Xbox 360 real, siguiendo el plan de [`docs/PROMPT_MAESTRO.md`](docs/PROMPT_MAESTRO.md). Todo lo que ya hace Blue360 se conserva:
- mandos Xbox One/Series, PS3/PS4/PS5, Switch Pro y USB;
- audio por audífonos Bluetooth;
- MP3 en segundo plano;
- control desde la Guía Xbox.

La guía de uso original está en [`docs/blue360-original/README.md`](docs/blue360-original/README.md).

## Lo nuevo en Ultimate

### Actualizaciones desde este GitHub, con pantalla de novedades

Cada vez que se publica un Release aquí, el Manager de la consola lo detecta al abrirse y enseña qué trae antes de instalarlo:

<p align="center"><img src="docs/img/ultimate/novedades_es.png" alt="Pantalla de novedades" width="840" /></p>

| Historial de versiones (X) | "Lo nuevo en esta versión", tras actualizar |
|---|---|
| <img src="docs/img/ultimate/novedades_historial.png" alt="Historial" width="410" /> | <img src="docs/img/ultimate/lo_nuevo_instalado.png" alt="Lo nuevo" width="410" /> |

<sub>Vista previa generada en el PC con `tools/preview` (el logo y los iconos son marcadores; en la consola salen del atlas real).</sub>

- **Firmado de punta a punta:** manifiesto con ECDSA P-256 y SHA-256 de cada archivo. Las notas también van firmadas.
- **Canal beta opcional**, **omitir una versión**, **historial** y **"lo nuevo" una sola vez** tras actualizar.
- **Instalación a prueba de apagones:** si se corta, se repara al abrir el Manager.
- **Tres idiomas** (es, en, pt) desde un único [`CHANGELOG.md`](CHANGELOG.md).
- **Publicar es un solo comando:** `python tools/release.py` compila, firma, te enseña el resumen y publica cuando confirmas.

Cómo funciona y cómo publicar: [`docs/ACTUALIZACIONES.md`](docs/ACTUALIZACIONES.md).

### Ingeniería
- **Auditoría técnica** del código, con una hipótesis nueva para el congelamiento abierto H1: [`docs/AUDITORIA.md`](docs/AUDITORIA.md).
- **Base de conocimiento** SQLite + FTS5 con niveles de evidencia: [`research/`](research/README.md).
- **Catálogo de mandos y adaptadores** en JSON, con matriz de compatibilidad generada: [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md).
- **CI en GitHub Actions** sin necesidad del XDK: fuzzing del manifiesto, verificación de firmas con BearSSL y vista previa de la UI.

## Instalar

**Primera vez:** compila con el XDK y copia a mano, como se explica en [`docs/BUILD.md`](docs/BUILD.md). Cuando haya Releases en este repositorio, bastará con descargar el zip de [Releases](https://github.com/RFC12/Blue360-Ultimate/releases) y seguir los pasos de la [guía original](docs/blue360-original/README.md#instalación-en-3-pasos-sin-tocar-launchini).

**Después:** se actualiza solo desde el Manager.

> Las consolas con el Blue360 original **no** migran solas a este fork: cada proyecto firma sus actualizaciones con su propia clave.

## Avisos importantes

- **No saques el adaptador Bluetooth con un mando conectado:** la consola puede congelarse (H1, en investigación).
- Conecta los mandos USB **antes** que los Bluetooth (H2).
- Lista completa: [`docs/BUGS.md`](docs/BUGS.md) · Recuperación: [`docs/RECOVERY.md`](docs/RECOVERY.md).
- Proyecto independiente, sin relación con Microsoft. Se ofrece "tal cual", sin garantía. Úsalo bajo tu responsabilidad.

## Documentación

| | |
|---|---|
| [`CLAUDE.md`](CLAUDE.md) / [`AGENTS.md`](AGENTS.md) | Reglas para agentes de IA y contribuyentes |
| [`HANDOFF.md`](HANDOFF.md) | Estado actual y próxima tarea |
| [`ROADMAP.md`](ROADMAP.md) | Fases y limitaciones de diseño |
| [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) | Arquitectura y decisiones (ADR) |
| [`docs/TESTING.md`](docs/TESTING.md) · [`docs/PRUEBAS.md`](docs/PRUEBAS.md) | Pruebas en PC y en consola |
| [`docs/TASKS.md`](docs/TASKS.md) | Tareas pendientes |
| [`SECURITY.md`](SECURITY.md) · [`docs/LICENSES.md`](docs/LICENSES.md) | Seguridad y licencias |

## Créditos y licencias

- **Blue360**: © 2026 Juan Sebastián Rodríguez Casas ([sebastian09781](https://github.com/sebastian09781)), licencia MIT.
- **BT360**: [Tupapa2712](https://github.com/Tupapa2712/bt360), proyecto base. Sin archivo de licencia: su código conserva los derechos de su autor.
- **Blue360 Ultimate**: modificaciones de [RFC12](https://github.com/RFC12), licencia MIT.
- **BTstack** (BlueKitchen GmbH): **solo uso personal y no comercial**.
- Resto de componentes de terceros: [`LICENSE.md`](LICENSE.md).
