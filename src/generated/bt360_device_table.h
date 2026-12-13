/* GENERADO por tools/devices.py table a partir de devices/controllers/*.json. No editar a mano. */
#ifndef BT360_DEVICE_TABLE_H
#define BT360_DEVICE_TABLE_H

/* pid 0xFFFF = cualquier PID de ese fabricante */
typedef struct _BT360_DEVICE_ENTRY { unsigned short vid, pid; unsigned char padType; } BT360_DEVICE_ENTRY;

static const BT360_DEVICE_ENTRY g_bt360DeviceTable[] = {
    { 0x2DC8u, 0xFFFFu, (unsigned char)BT_PAD_GENERIC_HID }, /* 8bitdo-dinput */
    { 0x054Cu, 0x0CE6u, (unsigned char)BT_PAD_DUALSENSE }, /* dualsense */
    { 0x054Cu, 0x0DF2u, (unsigned char)BT_PAD_DUALSENSE }, /* dualsense */
    { 0x054Cu, 0x0268u, (unsigned char)BT_PAD_DS3 }, /* dualshock3 */
    { 0x054Cu, 0x05C4u, (unsigned char)BT_PAD_DS4 }, /* dualshock4 */
    { 0x054Cu, 0x09CCu, (unsigned char)BT_PAD_DS4 }, /* dualshock4 */
    { 0x054Cu, 0x0BA0u, (unsigned char)BT_PAD_DS4 }, /* dualshock4 */
    { 0x057Eu, 0x2006u, (unsigned char)BT_PAD_SWITCH_PRO }, /* joycon */
    { 0x057Eu, 0x2007u, (unsigned char)BT_PAD_SWITCH_PRO }, /* joycon */
    { 0x057Eu, 0x2009u, (unsigned char)BT_PAD_SWITCH_PRO }, /* switch-pro */
    { 0x045Eu, 0xFFFFu, (unsigned char)BT_PAD_XBOX_BLE }, /* xbox-one-series-ble */
};

#endif /* BT360_DEVICE_TABLE_H */
