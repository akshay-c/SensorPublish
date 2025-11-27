
#include "config.h"
#include "bluetooth.h"


inline static void format_addr(char *addr_str, uint8_t addr[]);
static void print_conn_desc(struct ble_gap_conn_desc *desc);
static void start_advertising(void);
static int gap_event_handler(struct ble_gap_event *event, void *arg);

static uint8_t own_addr_type;
static uint8_t addr_val[6] = {0};
static bool device_connected = false;
static const ble_uuid_t *svc_uuid;
static const ble_uuid_t* const chr_uuid = BLE_UUID128_DECLARE(0x01, 0xc2, 0xfa, 0x4f, 0xb5, 0x1f, 0x9e, 0x45,
                                        0xcc, 0x8f, 0x31, 0xc3, 0xc9, 0xc5, 0x4b, 0x4f);
// static uint8_t esp_uri[] = {BLE_GAP_URI_PREFIX_HTTPS, '/', '/', 's', 'e', 'n', 's', 'o', 'r', 'd', 'e', 't', '.', 'c', 'o', 'm'};


// Gap function definitions

inline static void format_addr(char *addr_str, uint8_t addr[])
{
    sprintf(addr_str, "%02X:%02X:%02X:%02X:%02X:%02X", addr[0], addr[1],
            addr[2], addr[3], addr[4], addr[5]);
}

static void print_conn_desc(struct ble_gap_conn_desc *desc)
{
    char addr_str[18] = {0};

    ESP_LOGI(TAG, "connection handle: %d", desc->conn_handle);

    format_addr(addr_str, desc->our_id_addr.val);
    ESP_LOGI(TAG, "device id address: type=%d, value=%s",
             desc->our_id_addr.type, addr_str);

    format_addr(addr_str, desc->peer_id_addr.val);
    ESP_LOGI(TAG, "peer id address: type=%d, value=%s", desc->peer_id_addr.type,
             addr_str);

    ESP_LOGI(TAG,
             "conn_itvl=%d, conn_latency=%d, supervision_timeout=%d, "
             "encrypted=%d, authenticated=%d, bonded=%d\n",
             desc->conn_itvl, desc->conn_latency, desc->supervision_timeout,
             desc->sec_state.encrypted, desc->sec_state.authenticated,
             desc->sec_state.bonded);
}

static void start_advertising(void)
{
    int rc = 0;
    const char *name;
    struct ble_hs_adv_fields adv_fields = {0};
    // struct ble_hs_adv_fields rsp_fields = {0};
    struct ble_gap_adv_params adv_params = {0};

    adv_fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;

    name = ble_svc_gap_device_name();
    adv_fields.name = (uint8_t *)name;
    adv_fields.name_len = strlen(name);
    adv_fields.name_is_complete = 1;

    adv_fields.tx_pwr_lvl = BLE_HS_ADV_TX_PWR_LVL_AUTO;
    adv_fields.tx_pwr_lvl_is_present = 1;

    adv_fields.appearance = BLE_GAP_APPEARANCE_GENERIC_TAG;
    adv_fields.appearance_is_present = 1;

    adv_fields.le_role = BLE_GAP_LE_ROLE_PERIPHERAL;
    adv_fields.le_role_is_present = 1;

    rc = ble_gap_adv_set_fields(&adv_fields);
    if (rc != 0) {
        ESP_LOGE(TAG, "failed to set advertising data, error code: %d", rc);
        return;
    }

    // rsp_fields.device_addr = addr_val;
    // rsp_fields.device_addr_type = own_addr_type;
    // rsp_fields.device_addr_is_present = 1;

    // rsp_fields.uri = esp_uri;
    // rsp_fields.uri_len = sizeof(esp_uri);

    // rsp_fields.adv_itvl = BLE_GAP_ADV_ITVL_MS(500);
    // rsp_fields.adv_itvl_is_present = 1;

    // rc = ble_gap_adv_rsp_set_fields(&rsp_fields);
    // if (rc != 0) {
    //     ESP_LOGE(TAG, "failed to set scan response data, error code: %d", rc);
    //     return;
    // }

    adv_params.conn_mode = BLE_GAP_CONN_MODE_UND;
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN;

    adv_params.itvl_min = BLE_GAP_ADV_ITVL_MS(500);
    adv_params.itvl_max = BLE_GAP_ADV_ITVL_MS(510);

    rc = ble_gap_adv_start(own_addr_type, NULL, BLE_HS_FOREVER, &adv_params,
                           gap_event_handler, NULL);
    if (rc != 0) {
        ESP_LOGE(TAG, "failed to start advertising, error code: %d", rc);
        return;
    }
    ESP_LOGI(TAG, "advertising started!");
}

static int gap_event_handler(struct ble_gap_event *event, void *arg)
{
    int rc = 0;
    struct ble_gap_conn_desc desc;

    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        /* A new connection was established or a connection attempt failed. */
        ESP_LOGI(TAG, "connection %s; status=%d",
                 event->connect.status == 0 ? "established" : "failed",
                 event->connect.status);

        if (event->connect.status == 0) {
            rc = ble_gap_conn_find(event->connect.conn_handle, &desc);
            if (rc != 0) {
                ESP_LOGE(TAG,
                         "failed to find connection by handle, error code: %d",
                         rc);
                return rc;
            }

            print_conn_desc(&desc);

            struct ble_gap_upd_params params = {.itvl_min = desc.conn_itvl,
                                                .itvl_max = desc.conn_itvl,
                                                .latency = 3,
                                                .supervision_timeout =
                                                    desc.supervision_timeout};
            rc = ble_gap_update_params(event->connect.conn_handle, &params);
            if (rc != 0) {
                ESP_LOGE(
                    TAG,
                    "failed to update connection parameters, error code: %d",
                    rc);
                return rc;
            }
        }
        else {
            start_advertising();
        }
        device_connected = true;
        return rc;

    case BLE_GAP_EVENT_DISCONNECT:
        ESP_LOGI(TAG, "disconnected from peer; reason=%d",
                 event->disconnect.reason);

        start_advertising();
        device_connected = false;
        return rc;

    case BLE_GAP_EVENT_CONN_UPDATE:
        ESP_LOGI(TAG, "connection updated; status=%d",
                 event->conn_update.status);

        rc = ble_gap_conn_find(event->conn_update.conn_handle, &desc);
        if (rc != 0) {
            ESP_LOGE(TAG, "failed to find connection by handle, error code: %d",
                     rc);
            device_connected =  false;
            return rc;
        }
        print_conn_desc(&desc);
        return rc;

    case BLE_GAP_EVENT_ADV_COMPLETE:
        ESP_LOGI(TAG, "advertise complete; reason=%d",
                 event->adv_complete.reason);
        start_advertising();
        return rc;

    case BLE_GAP_EVENT_NOTIFY_TX:
        if ((event->notify_tx.status != 0) &&
            (event->notify_tx.status != BLE_HS_EDONE)) {
            ESP_LOGI(TAG,
                     "notify event; conn_handle=%d attr_handle=%d "
                     "status=%d is_indication=%d",
                     event->notify_tx.conn_handle, event->notify_tx.attr_handle,
                     event->notify_tx.status, event->notify_tx.indication);
        }
        return rc;

    case BLE_GAP_EVENT_SUBSCRIBE:
        /* Print subscription info to log */
        ESP_LOGI(TAG,
                 "subscribe event; conn_handle=%d attr_handle=%d "
                 "reason=%d prevn=%d curn=%d previ=%d curi=%d",
                 event->subscribe.conn_handle, event->subscribe.attr_handle,
                 event->subscribe.reason, event->subscribe.prev_notify,
                 event->subscribe.cur_notify, event->subscribe.prev_indicate,
                 event->subscribe.cur_indicate);

        gatt_svr_subscribe_cb(event);
        return rc;

    case BLE_GAP_EVENT_MTU:
        /* Print MTU update info to log */
        ESP_LOGI(TAG, "mtu update event; conn_handle=%d cid=%d mtu=%d",
                 event->mtu.conn_handle, event->mtu.channel_id,
                 event->mtu.value);
        return rc;
    }

    return rc;
}

void adv_init(void) {
    int rc = 0;
    char addr_str[18] = {0};

    rc = ble_hs_util_ensure_addr(0);
    if (rc != 0) {
        ESP_LOGE(TAG, "device does not have any available bt address!");
        return;
    }

    rc = ble_hs_id_infer_auto(0, &own_addr_type);
    if (rc != 0) {
        ESP_LOGE(TAG, "failed to infer address type, error code: %d", rc);
        return;
    }

    rc = ble_hs_id_copy_addr(own_addr_type, addr_val, NULL);
    if (rc != 0) {
        ESP_LOGE(TAG, "failed to copy device address, error code: %d", rc);
        return;
    }
    format_addr(addr_str, addr_val);
    ESP_LOGI(TAG, "device address: %s", addr_str);

    start_advertising();
}

int gap_init(void) {
    int rc = 0;

    ESP_LOGE(TAG, "Initializing Gap");

    rc = ble_svc_gap_device_name_set(DEVICE_NAME);
    if (rc != 0) {
        ESP_LOGE(TAG, "failed to set device name to %s, error code: %d",
                 DEVICE_NAME, rc);
        return rc;
    }

    ble_svc_gap_init();
    return rc;
}

// Gatt functions definitions

static int sensor_data_chr_access(uint16_t conn_handle, uint16_t attr_handle,
                                 struct ble_gatt_access_ctxt *ctxt, void *arg);

// static const ble_uuid16_t sensor_data_svc_uuid = BLE_UUID16_INIT(0x180D);

static uint8_t sensor_data_chr_val[2] = {0};
static uint16_t sensor_data_chr_val_handle;
// static const ble_uuid16_t sensor_data_chr_uuid = BLE_UUID16_INIT(0x2A37);

static uint16_t sensor_data_chr_conn_handle = 0;
static bool sensor_data_chr_conn_handle_inited = false;
static bool sensor_data_ind_status = false;

static const struct ble_gatt_svc_def gatt_svr_svcs[] = {
    {.type = BLE_GATT_SVC_TYPE_PRIMARY,
     .uuid = BLE_UUID128_DECLARE(0x4b, 0x91, 0x61, 0xea, 0xf5, 0xb7, 0x88, 0x46,
                                    0xe1, 0x36, 0x3e, 0x48, 0xb5, 0xbe, 0x07, 0xea),
     .characteristics =
         (struct ble_gatt_chr_def[]){
             {
              .uuid = chr_uuid,
              .access_cb = sensor_data_chr_access,
              .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_INDICATE,
              .val_handle = &sensor_data_chr_val_handle},
              {
                    0,
              }
         }
    },
    {
        0,
    },
};

uint8_t get_sensor_data(void)
{
    static uint8_t value = 0;
    if(value == 255)
    {
        value =0;
        return value;
    }
    sensor_data_chr_val[1] = ++value;
    return value;
}

static int sensor_data_chr_access(uint16_t conn_handle, uint16_t attr_handle,
                                 struct ble_gatt_access_ctxt *ctxt, void *arg) {
    int rc;


    switch (ctxt->op) {

    case BLE_GATT_ACCESS_OP_READ_CHR:
        if (conn_handle != BLE_HS_CONN_HANDLE_NONE) {
            ESP_LOGI(TAG, "characteristic read; conn_handle=%d attr_handle=%d",
                     conn_handle, attr_handle);
        } else {
            ESP_LOGI(TAG, "characteristic read by nimble stack; attr_handle=%d",
                     attr_handle);
        }

        if (attr_handle == sensor_data_chr_val_handle) {
            sensor_data_chr_val[1] = get_sensor_data();
            ESP_LOGI(TAG, "Writing: %d", sensor_data_chr_val);
            rc = os_mbuf_append(ctxt->om, &sensor_data_chr_val,
                                sizeof(sensor_data_chr_val));
            return rc == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
        }
        goto error;
    default:
        goto error;
    }

error:
    ESP_LOGE(
        TAG,
        "unexpected access operation to heart rate characteristic, opcode: %d",
        ctxt->op);
    return BLE_ATT_ERR_UNLIKELY;
}

void send_sensor_data_notify(uint8_t temperature) {
    ESP_LOGE(TAG, "Notify called");
        if (!device_connected) return;

    struct os_mbuf *om;
    uint8_t temp_str[2] = {0};
    temp_str[1] = temperature;

    ESP_LOGE(TAG, "Notify processing");

    uint16_t* chr_val_handle;
    const struct ble_gatt_chr_def *chr_def = gatt_svr_svcs[0].characteristics;

    while (chr_def->uuid != 0) {
        if (ble_uuid_cmp(chr_def->uuid, chr_uuid) == 0) {
            chr_val_handle = chr_def->val_handle;
            break;
        }
        chr_def++;
    }

    om = ble_hs_mbuf_from_flat(temp_str, sizeof(temp_str));
    if (!om) {
        ESP_LOGE(TAG, "Failed to allocate mbuf");
        return;
    }
    int rc = ble_gattc_notify_custom(sensor_data_chr_conn_handle, sensor_data_chr_val_handle, om);
    if (rc == 0) {
        ESP_LOGI(TAG, "Notification sent: %s", temp_str);
    } else {
        ESP_LOGE(TAG, "Failed to send notification, rc=%d", rc);
    }
}


void sensor_data_task(void *pvParameters) {
    ESP_LOGI(TAG, "Sensor read task has been started!");

    while (1) {
        ESP_LOGE(TAG, "Data tick:");
        
        if (sensor_data_ind_status && sensor_data_chr_conn_handle_inited) 
        {
            ESP_LOGE(TAG, "Sending:");
            send_sensor_data_notify(get_sensor_data());
            // send_sensor_data_notify(current_temp);
            ESP_LOGI(TAG, "Sensor data sent!");
        }
        vTaskDelay(pdMS_TO_TICKS(3000)); // Send data every 3 seconds
    }

    vTaskDelete(NULL);
}


void gatt_svr_register_cb(struct ble_gatt_register_ctxt *ctxt, void *arg) {
    char buf[BLE_UUID_STR_LEN];

    switch (ctxt->op) {

    case BLE_GATT_REGISTER_OP_SVC:
        ESP_LOGD(TAG, "registered service %s with handle=%d",
                 ble_uuid_to_str(ctxt->svc.svc_def->uuid, buf),
                 ctxt->svc.handle);
        break;

    case BLE_GATT_REGISTER_OP_CHR:
        ESP_LOGD(TAG,
                 "registering characteristic %s with "
                 "def_handle=%d val_handle=%d",
                 ble_uuid_to_str(ctxt->chr.chr_def->uuid, buf),
                 ctxt->chr.def_handle, ctxt->chr.val_handle);
        break;

    case BLE_GATT_REGISTER_OP_DSC:
        ESP_LOGD(TAG, "registering descriptor %s with handle=%d",
                 ble_uuid_to_str(ctxt->dsc.dsc_def->uuid, buf),
                 ctxt->dsc.handle);
        break;


    default:
        assert(0);
        break;
    }
}
void gatt_svr_subscribe_cb(struct ble_gap_event *event) {

    if (event->subscribe.conn_handle != BLE_HS_CONN_HANDLE_NONE) {
        ESP_LOGI(TAG, "subscribe event; conn_handle=%d attr_handle=%d",
                 event->subscribe.conn_handle, event->subscribe.attr_handle);
    } else {
        ESP_LOGI(TAG, "subscribe by nimble stack; attr_handle=%d",
                 event->subscribe.attr_handle);
    }


    if (event->subscribe.attr_handle == sensor_data_chr_val_handle) {
        sensor_data_chr_conn_handle = event->subscribe.conn_handle;
        sensor_data_chr_conn_handle_inited = true;
        sensor_data_ind_status = event->subscribe.cur_indicate;
    }
}

int gatt_svc_init(void) {

    int rc;

    ESP_LOGE(TAG, "Initializing Gatt service");


    ble_svc_gatt_init();


    rc = ble_gatts_count_cfg(gatt_svr_svcs);
    if (rc != 0) {
        return rc;
    }

    rc = ble_gatts_add_svcs(gatt_svr_svcs);
    if (rc != 0) {
        return rc;
    }

    return 0;
}