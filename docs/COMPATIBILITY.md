# Compatibilidad

Generado por `python tools/devices.py matrix` desde `devices/`. **No edites esta tabla a mano**: cambia el JSON.

Un dispositivo solo figura como «Funciona» si hay una prueba en hardware real registrada (normalmente en `docs/PRUEBAS.md`). «Por probar» significa que el código lo contempla, pero nadie lo ha verificado.

## Mandos

| Mando | VID:PID | Conexión | Estado | Evidencia | Problemas conocidos |
|---|---|---|---|---|---|
| 8BitDo (modo D-Input) | 2DC8:* | usb, bt-classic | 🧪 Por probar en hardware | Confirmada mediante análisis de código | Por USB solo se toma si la interfaz 0 es HID pura (03/00/00); en modo XInput lo maneja la consola |
| DualSense / DualSense Edge | 054C:0CE6, 054C:0DF2 | bt-classic, usb | 🧪 Por probar en hardware | Confirmada mediante análisis de código | Gatillos adaptativos y háptica avanzada no tienen equivalente en Xbox 360 |
| DualShock 3 (SIXAXIS) | 054C:0268 | bt-classic, usb | 🧪 Por probar en hardware | Confirmada mediante análisis de código | - |
| DualShock 4 | 054C:05C4, 054C:09CC, 054C:0BA0 | bt-classic, usb | 🧪 Por probar en hardware | Confirmada mediante análisis de código | Reintento de init y modo directo desde v3.3.0 |
| Mando genérico Bluetooth LE (HOGP) | *:* | ble | ⚠️ Parcial | docs/PRUEBAS.md 2.2: 'kLPB5000Qi' conecta y los botones responden | Mantener un botón contaba como una sola pulsación; arreglo subido sin probar |
| Mando genérico USB HID | *:* | usb | ✅ Funciona | docs/PRUEBAS.md 2.3: 'Generic HID (0583:A000)' por cable, Jugador 1 | H2: no se toma si ya hay un mando Bluetooth ligado desde el arranque (protección contra congelamiento) |
| Joy-Con (L / R) | 057E:2006, 057E:2007 | bt-classic | 🧪 Por probar en hardware | Información pendiente de verificar | Un Joy-Con suelto tiene menos botones: el mapeo como Pro no está validado |
| Nintendo Switch Pro Controller | 057E:2009 | bt-classic, usb | 🧪 Por probar en hardware | Confirmada mediante análisis de código | - |
| Mando Xbox One S / Series X|S (Bluetooth LE) | 045E:* | ble | ✅ Funciona | docs/PRUEBAS.md 2.1: reconectó solo por BLE en ~2 s, cifrado OK, Jugador 2; docs/PRUEBAS.md 2.7: batería 100 % | Con un CSR8510 solo cabe 1 enlace BLE a la vez (LE Create Connection 0x09); Emparejar desde cero no está probado |
| Mando original de Xbox 360 | 045E:028E, 045E:0719 | usb, rf-nativo | 🎮 Nativo de la consola | Confirmada mediante análisis de código | Blue360 nunca reclama VID 045E por USB (src/bt360_usb_hid.c) |

## Adaptadores Bluetooth

| Adaptador | Chip | VID:PID | Bluetooth | Estado | Evidencia | Problemas conocidos |
|---|---|---|---|---|---|---|
| CSR8510 A10 (dongles genéricos 'CSR 4.0') | Qualcomm/CSR CSR8510 A10 | 0A12:0001 | 4.0 (Classic + LE) | ✅ Funciona | docs/PRUEBAS.md 1.1-1.2: fabricante 0x000A, endpoints OK, Wi-Fi intacto | Solo 1 enlace BLE a la vez (0x09 Connection Limit Exceeded); Tras un congelamiento no responde a HCI Reset: el plugin lo reinicia por USB a los 15 s (v3.3.0); Muchos clones baratos usan este VID:PID con chips distintos |
| Cualquier adaptador con clase USB E0/01/01 | Varios | *:* | Variable | ❔ Desconocido | src/hci_transport_xb360.c: se reclama por clase de dispositivo o de interfaz | Broadcom BCM20702 usa clase FF (vendor): no se reclama todavía |
| Motorola PC850 | Broadcom BCM2035 | 22B8:0850 | 1.2 (solo Classic) | 🧪 Por probar en hardware | Rama compat/pc850-test del repositorio original | Sin BLE: no sirve para mandos Xbox One/Series |

## Cómo añadir un dispositivo

1. `python tools/devices.py new mi-mando` y rellena el JSON.
2. Si lo probaste en la consola, anota la prueba en `docs/PRUEBAS.md` y cita la línea en `verified`.
3. `python tools/devices.py check && python tools/devices.py matrix && python tools/devices.py table`.
