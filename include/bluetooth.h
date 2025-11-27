
#ifndef BLE_BLUETOOTH_H_
#define BLE_BLUETOOTH_H_

#include "host/ble_gap.h"
#include "services/gap/ble_svc_gap.h"
#include "host/ble_gatt.h"
#include "services/gatt/ble_svc_gatt.h"

#define BLE_GAP_APPEARANCE_GENERIC_TAG      0x0200
#define BLE_GAP_URI_PREFIX_HTTPS            0x17
#define BLE_GAP_LE_ROLE_PERIPHERAL          0x00

// Gap specific functions
void adv_init(void);
int gap_init(void);

// Gatt specific functions
void send_sensor_data_notify(uint8_t temperature);
void sensor_data_task(void*);
void gatt_svr_register_cb(struct ble_gatt_register_ctxt *ctxt, void *arg);
void gatt_svr_subscribe_cb(struct ble_gap_event *event);
int gatt_svc_init(void);

#endif