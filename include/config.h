#ifndef BLE_COMMON_H_
#define BLE_COMMON_H_

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "nvs_flash.h"
#include "sdkconfig.h"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "host/ble_hs.h"
#include "host/ble_uuid.h"
#include "host/util/util.h"
#include "nimble/ble.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"

#define TAG                 "SENSOR"
#define DEVICE_NAME         "CUSTOM_BLE"
#define SENSOR_TASK_PERIOD  (1000 / portTICK_PERIOD_MS)


#endif