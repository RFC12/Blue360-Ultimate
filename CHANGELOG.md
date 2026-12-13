# Historial de cambios de Blue360 Ultimate

Este archivo es la **fuente de las novedades que ve la consola**: `tools/release.py` convierte la sección de
cada versión en el manifiesto firmado `update2.txt`, y el Manager lo muestra en la pantalla «Novedades».
El formato está explicado en [`docs/ACTUALIZACIONES.md`](docs/ACTUALIZACIONES.md) y en `tools/changelog.py`.

Reglas rápidas:
- Cada versión empieza con `## [x.y.z] - AAAA-MM-DD`. Lo que esté en `## [Sin publicar]` no se publica.
- Secciones: `### Destacados` (máx. 3, `Título | Descripción`), `### Nuevo`, `### Mejorado`, `### Corregido`, `### Problemas conocidos`.
- Traducciones opcionales debajo de cada entrada: `  - en: ...` y `  - pt: ...`.
- Frases cortas (máx. ~150 caracteres): se leen en un televisor.

## [Sin publicar]

## [3.5.0] - 2026-12-13
canal: beta
reinicio: si
titulo: Primera versión de Blue360 Ultimate: actualizaciones desde GitHub con novedades visuales
  - en: First Blue360 Ultimate release: updates from GitHub with visual release notes
  - pt: Primeira versão do Blue360 Ultimate: atualizações pelo GitHub com novidades visuais
insignias: updates

### Destacados
- Pantalla de novedades | Antes de actualizar ves qué trae cada versión, con categorías, tamaño y si hay que reiniciar.
  - en: What's new screen | Before updating you see what each version brings, by category, with size and restart info.
  - pt: Tela de novidades | Antes de atualizar você vê o que cada versão traz, por categoria, tamanho e reinício.
- Canal beta | En Opciones > Actualizaciones, mueve a izquierda o derecha para recibir versiones de prueba.
  - en: Beta channel | In Options > Updates, press left or right to receive test versions.
  - pt: Canal beta | Em Opções > Atualizações, mova para esquerda ou direita para receber versões de teste.
- Instalación más segura | Si una actualización se corta, Blue360 la repara al abrirse.
  - en: Safer install | If an update is interrupted, Blue360 repairs it the next time it opens.
  - pt: Instalação mais segura | Se uma atualização for interrompida, o Blue360 a repara ao abrir.

### Nuevo
- Las actualizaciones llegan desde el repositorio RFC12/Blue360-Ultimate.
  - en: Updates now come from the RFC12/Blue360-Ultimate repository.
  - pt: As atualizações agora vêm do repositório RFC12/Blue360-Ultimate.
- «Lo nuevo en esta versión» se muestra una sola vez después de actualizar.
  - en: "New in this version" is shown once after updating.
  - pt: "Novidades desta versão" aparece uma vez após atualizar.
- Historial de versiones anteriores con la tecla X en la pantalla de novedades.
  - en: History of previous versions with X on the what's new screen.
  - pt: Histórico de versões anteriores com X na tela de novidades.
- Opción para omitir una versión concreta (Y) sin desactivar los avisos.
  - en: Option to skip a specific version (Y) without turning off notifications.
  - pt: Opção para pular uma versão específica (Y) sem desativar os avisos.

### Mejorado
- Las notas ya no se limitan a una línea de 512 caracteres: admiten destacados, categorías y tres idiomas.
  - en: Release notes are no longer one 512-character line: they support highlights, categories and three languages.
  - pt: As notas não são mais uma linha de 512 caracteres: têm destaques, categorias e três idiomas.
- Protección contra instalar una versión anterior a la que tienes.
  - en: Protection against installing a version older than the one you have.
  - pt: Proteção contra instalar uma versão anterior à sua.

### Problemas conocidos
- No saques el adaptador Bluetooth con un mando conectado: la consola puede congelarse (en investigación, ver docs/AUDITORIA.md).
  - en: Do not unplug the Bluetooth adapter with a controller connected: the console may freeze (under investigation).
  - pt: Não remova o adaptador Bluetooth com um controle conectado: o console pode travar (em investigação).
- Un mando USB no se toma si ya hay un mando Bluetooth conectado desde el arranque.
  - en: A USB controller is not taken if a Bluetooth controller was already connected since boot.
  - pt: Um controle USB não é aceito se já houver um controle Bluetooth conectado desde a inicialização.
- "Enviar reporte" está desactivado hasta configurar un servidor de reportes propio; usa "Guardar registro en USB".
  - en: "Send report" is disabled until an own report server is set up; use "Save log to USB".
  - pt: "Enviar relatório" está desativado até configurar um servidor próprio; use "Salvar registro no USB".

## [3.4.0] - 2026-12-08
titulo: Multimedia en la Guía de Xbox, reproductor MP3 en segundo plano y explorador de carpetas

### Nuevo
- Multimedia Blue360 en la Guía de Xbox y reproductor MP3 que sigue sonando al cerrar la app.

## [3.3.1] - 2026-12-07
titulo: Reinicio automático del adaptador colgado y créditos del creador

### Corregido
- El watchdog reinicia una vez un adaptador que no responde y el Manager pide reconectarlo.

## [3.3.0] - 2026-12-05
titulo: Ayuda y reportes, captura de mandos y reinicio USB de adaptadores atascados

### Nuevo
- «Enviar mi mando»: captura HID para dar soporte a mandos nuevos.

### Mejorado
- Reintento de inicialización de DualShock 4 y DualSense.

## [3.2.8] - 2026-12-05
titulo: Versión base de Blue360 por sebastian09781
