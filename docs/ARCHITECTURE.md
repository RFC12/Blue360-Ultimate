# Arquitectura

```
                 ┌───────────────────────── Xbox 360 (RGH/JTAG + DashLaunch) ──────────────────────────┐
                 │                                                                                    │
 Adaptador BT ──USB──► hci_transport_xb360.c ──► BTstack ──► bt360_host.c ──► bt360_hid_parse.c       │
 (CSR8510…)      │      driver USBD propio        (HID, HOGP,   descubrimiento   parsers por modelo      │
                 │      DPC en la CPU 2            A2DP, SBC)   y reconexión     + genérico por HID     │
                 │                                                    │                │               │
 Mando USB ─────USB──► bt360_usb_hid.c ───────────────────────────────┴────► bt360_xinput.c ──► XAM / juegos
                 │                                                          contexto virtual de
                 │                                                          clase 6, detours 486/401/402/685
                 │   bt360_audio.c (MEC ord 800-802 → SBC → A2DP)  bt360_music.c (MP3)  bt360_guide.c (Guía 17559)
                 │                         ▲  IPC versionado (src/bt360_ipc.h, ABI 0x00020100)                 │
                 │                         ▼                                                                │
                 │   Manager default.xex: main.c (pantallas) · ui_d3d9.c · installer.c · updater.c          │
                 │                         · update_manifest.c · ui_whatsnew.c  ── HTTPS (BearSSL) ──► GitHub │
                 └────────────────────────────────────────────────────────────────────────────────────┘

 PC: tools/release.py · changelog.py · sign_release.py · devices.py · research/kb.py · tools/hosttest · tools/preview
```

## Módulos y responsabilidades

| Módulo (prompt §21) | Hoy vive en | Estado |
|---|---|---|
| Core Engine | `src/main.c` (hilo de trabajo, núcleo 2) | Existente |
| Bluetooth Engine | `hci_transport_xb360.c`, `btstack_port_xb360.c`, `bt360_host.c` | Existente; `bt360_host.c` es monolítico |
| USB Engine | `bt360_usb_hid.c`, parte de `hci_transport_xb360.c` | Existente |
| Input Engine | `bt360_xinput.c`, `bt360_hid_parse.c`, `bt360_remap.c` | Existente |
| Audio / Multimedia | `bt360_audio.c`, `bt360_music.c` | Existente |
| Device Database | `devices/*.json` → `src/generated/bt360_device_table.h` | **Nuevo** (la tabla aún no se usa en la consola) |
| Guide Integration | `bt360_guide.c` | Existente |
| Update Engine | `manager/updater.c`, `update_manifest.c`, `ui_whatsnew.c`, `tools/release.py` | **Ampliado** |
| Diagnostics / Recovery | Log en anillo, `tools/xbdm*.ps1`, reinicio USB, `Upd_RecoverInterrupted` | Parcial |
| Performance Monitor, DSP, Companion | — | Pendiente |

## Decisiones (ADR)
- [0001 — Origen de actualizaciones y manifiesto v2](adr/0001-actualizaciones-manifiesto-v2.md)
- [0002 — Catálogo de dispositivos en JSON, tabla C en la consola](adr/0002-catalogo-dispositivos.md)
- [0003 — Correcciones del plugin en ramas fix/ hasta validarlas en hardware](adr/0003-ramas-fix-hardware.md)
