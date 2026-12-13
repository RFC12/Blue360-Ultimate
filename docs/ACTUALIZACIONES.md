# Actualizaciones desde GitHub y pantalla de novedades

## Cómo funciona (resumen)

```
Tu PC                                         GitHub (sebastian09781/Blue360)           Xbox 360
─────                                         ───────────────────────────────           ────────
CHANGELOG.md  ──┐
build.bat (XDK) ├─ python tools/release.py ──► Release vX.Y.Z                      ◄── Manager al abrirse
clave privada ──┘   (compila, firma, pregunta)   update.txt / update.sig  (v1)        (y al pulsar "Buscar")
                                                  update2.txt / update2.sig (v2)  ──►  verifica firma ECDSA
                                                  bt360.xex / default.xex         ──►  verifica SHA-256
                                                  Blue360_vX.Y.Z.zip                    muestra "Novedades"
                                                Release "canal-beta" (solo betas)
```

1. Escribes las novedades en `CHANGELOG.md`.
2. Ejecutas `python tools/release.py`. El script compila, firma y te enseña el resumen. Si confirmas, publica.
3. La consola, al abrir el Manager, descarga `update2.txt` y comprueba la firma. Si la versión es nueva, muestra la pantalla **Novedades**.
4. Pulsas A: descarga los `.xex`, comprueba su SHA-256 y los instala con copia de respaldo.
5. Reinicias: aparece **"Lo nuevo en esta versión"** una sola vez.

> Un fork solo tiene que cambiar `manager/blue360_repo.h` (repositorio y servidor de reportes) y generar su propia clave.

> **Importante:** un `git push` o un commit **no** llega a la consola. Solo llegan los **Releases publicados**. El motivo es que el `.xex` se compila con el XDK (que no puede ejecutarse en GitHub Actions) y debe firmarse con tu clave privada, que solo está en tu PC.

## Primera vez: tu clave de firma

```powershell
pip install cryptography
python tools/sign_release.py keygen
```

- Crea `%LOCALAPPDATA%\bt360\release_key.pem` y reescribe `manager/update_pubkey.h` con tu clave pública.
- **Haz una copia de seguridad de la clave privada** (USB cifrada o gestor de contraseñas). Si la pierdes, las consolas ya instaladas no aceptarán ninguna actualización más.
- No la subas nunca a GitHub. Está fuera del repositorio a propósito.
- Haz commit de `manager/update_pubkey.h`: la clave pública sí va en el código.
- Compila y copia esa versión a la consola **a mano una vez**. A partir de ahí, se actualiza sola.

Puedes guardar la clave en otra ruta con la variable de entorno `BLUE360_RELEASE_KEY`.

## Publicar una versión

1. En `CHANGELOG.md`, cambia `## [Sin publicar]` por `## [3.5.1] - 2026-12-20` (o añade la sección nueva arriba).
2. Escribe las novedades (ver formato abajo).
3. Comprueba que todo está listo:
   ```powershell
   python tools/release.py check
   ```
   Opcional, si tienes Linux, WSL o macOS: `sh tools/preview/build.sh` dibuja la pantalla tal como se verá.
4. Publica:
   ```powershell
   python tools/release.py
   ```

`release.py` hace estos pasos:
- escribe la versión en `manager/updater.h`;
- compila con `build.bat` y `manager\build_manager.bat`;
- firma;
- verifica la firma, la clave pública y los hashes;
- analiza el manifiesto con el mismo código C de la consola;
- te pregunta antes de publicar;
- hace commit, tag, push y `gh release create`.

Con `canal: beta`, el Release se marca como *pre-release* y se actualiza el Release rodante `canal-beta`.

Opciones útiles:
- `--skip-build`: usa los `.xex` ya compilados.
- `python tools/release.py publish`: publica lo que ya está en `build/release/`.

## Formato del CHANGELOG

```markdown
## [3.5.1] - 2026-12-20
canal: estable          (o beta)
reinicio: si            (si/no)
desde: 3.5.0            (opcional: versión mínima instalada para poder actualizar)
titulo: Mandos de PlayStation más estables
  - en: More stable PlayStation controllers
insignias: controls     (apartados del Manager con insignia NUEVO; opcional)

### Destacados
- DualSense por Bluetooth | Reconexión más rápida y batería visible.
  - en: DualSense over Bluetooth | Faster reconnection and visible battery.
### Nuevo
- ...
### Mejorado
- ...
### Corregido
- ...
### Problemas conocidos
- ...
```

- Hasta **3 destacados** (`Título | Descripción`) y **24 entradas** por idioma.
- Unos **150 caracteres** por entrada como máximo. Se lee en un televisor: frases cortas.
- Idiomas: español (obligatorio), y opcionalmente `en:` y `pt:`. Si falta un idioma, la consola usa el español.
- La fuente de la consola solo dibuja ASCII, vocales con tilde, ñ, ü, ¿, ¡, °, •, ↔ y ×. `tools/changelog.py` cambia las comillas tipográficas, «», —, → y … por equivalentes, y avisa de lo que quite.
- `## [Sin publicar]` se ignora: úsalo como borrador.

## Manifiesto v2 (`update2.txt`)

Es un texto firmado, una clave por línea. Lo genera `tools/changelog.py` y lo analiza `manager/update_manifest.c` (C89, sin memoria dinámica, límites fijos, probado con fuzzing):

```
format=2
version=3.5.0
channel=beta
date=2026-12-13
restart=1
file=plugin 412345 <sha256>
file=manager 2345678 <sha256>
title.es=...
hl.es=Título|Descripción
new.es=...   imp.es=...   fix.es=...   known.es=...
badge=updates
hist=3.4.0|2026-12-08|Resumen
```

- Las claves desconocidas se ignoran, así que versiones futuras pueden añadir campos sin romper las antiguas.
- Las notas van **dentro** del contenido firmado: la consola nunca muestra texto sin verificar.
- Se sigue publicando `update.txt` v1 en cada Release para las instalaciones que no entienden v2.

## En la consola

| Acción | Dónde |
|---|---|
| Buscar actualizaciones ahora | Opciones → Actualizaciones → A |
| Activar o desactivar el canal beta | Opciones → Actualizaciones → ◄ / ► (crea o borra `Hdd1:\blue360_beta.flag`) |
| Actualizar | Pantalla Novedades → A |
| Más tarde (vuelve a avisar la próxima vez que abras el Manager) | B |
| Omitir esta versión (no avisa más de ella; sí de la siguiente) | Y (`Hdd1:\blue360_skipver.txt`) |
| Historial de versiones | X |
| Desplazarse | Stick izquierdo, cruceta, gatillos (página) |

Archivos que usa la consola:

| Archivo | Para qué |
|---|---|
| `Hdd1:\blue360_update.log` | Registro de cada comprobación e instalación |
| `Hdd1:\blue360_whatsnew.txt` | Manifiesto ya verificado de la versión recién instalada. Se borra tras mostrar "Lo nuevo" |
| `*.bak` / `*.new` | Copia de respaldo y escritura temporal. Si un apagón corta la instalación, el Manager restaura el `.bak` al abrirse |

### Seguridad

- **Firma ECDSA P-256** con tu clave, comprobada con BearSSL (`tools/hosttest/test_signature.c` lo prueba en el PC con el mismo código).
- **SHA-256** de cada `.xex` antes de tocar el disco.
- **Sin downgrade:** solo se instala una versión mayor que la instalada (y mayor o igual a `desde:` si se indica).
- No se usa `api.github.com` (tiene límite de solicitudes) ni tokens en la consola.
- La comprobación la hace el Manager. El plugin **no** usa la red durante los juegos.

## Pendiente

- [ ] Comprobación periódica cada N horas mientras el Manager esté abierto (hoy solo al abrirlo y al pulsar Buscar).
- [ ] Aviso XNotify desde el plugin cuando la consola está en el dashboard. Hay que medir antes el coste de memoria de TLS en el plugin.
- [ ] Pastilla "NUEVO" en los apartados que indique `badge=`.
- [ ] Mostrar el estado del canal beta en la fila de Opciones (hoy se confirma con un aviso).
