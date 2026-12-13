# Seguridad

## Reportar un problema
Abre un *issue* **sin detalles explotables** y pide un canal privado, o usa *Security advisories* de GitHub (pestaña Security → Report a vulnerability).

## Modelo de seguridad de las actualizaciones
- Los manifiestos (`update.txt`, `update2.txt`) van firmados con **ECDSA P-256** y una clave que solo tiene el mantenedor. La consola los verifica con BearSSL y la clave pública de `manager/update_pubkey.h`.
- Cada `.xex` se comprueba por **SHA-256** contra el manifiesto firmado antes de escribir en disco.
- TLS es solo transporte: no se valida la cadena de certificados, porque el reloj de la consola no es fiable. Un atacante en la red puede **impedir** una actualización, pero no instalar algo que no esté firmado.
- No hay downgrade automático. Las notas de versión van dentro del contenido firmado.
- La consola no guarda tokens ni credenciales de GitHub.

## Reglas del proyecto
- Nunca subas `release_key.pem` ni ningún secreto. `.gitignore` y la CI (`secrets-check`) lo vigilan.
- No se publica material propietario del XDK, KeyVaults, claves de consola ni firmware con restricciones.
- La app Companion (futura) estará **desactivada por defecto**, solo en la red local, con emparejamiento por código temporal.
