#ifndef __CONFIG_H__
#define __CONFIG_H__

#include <Arduino.h>

#if defined(__has_include)
#if __has_include("secrets.h")
#include "secrets.h"
#endif
#endif

#ifndef DEFAULT_SSID
#define DEFAULT_SSID ""
#endif

#ifndef DEFAULT_PASSWORD
#define DEFAULT_PASSWORD ""
#endif

#ifndef SOFT_AP_PASSWORD
#define SOFT_AP_PASSWORD ""
#endif

#ifndef FIREBASE_AUTH
#define FIREBASE_AUTH ""
#endif

#ifndef DEFAULT_ADMIN_PASSWORD
#define DEFAULT_ADMIN_PASSWORD ""
#endif

#define FIRMWARE_VERSION "1.0.1"
#define FIRMWARE_DESCRIPTION "Initial release with core functionalities: NB2 communication, data acquisition, storage, WiFi connectivity, and OTA updates"
#define COMMIT_DATE "14 April 2026"

#define OTA_UPDATE

//#define DUMMY_DATA
//  #define OLED_DISPLAY
//  #define RESET_ESP_STORAGE
// #define TESTING_SLAVEID 0x04

#define DEFAULT_MQTT_SERVER "156.67.214.113"
#define DEFAULT_MQTT_PORT 1883
#define PORT_FOR_API 8000

#define FIREBASE_HOST "chintbreakernb2-default-rtdb.asia-southeast1.firebasedatabase.app"

#define WIFI_SCAN_FAILURE_LIMIT 3
#define STORAGE_WRITE_FAILURE_LIMIT 3

#define MS_IN_SECOND 1000
#define DATA_ACQUISITION_TIME 3  // perform action every "DATA_ACQUISITION_TIME" milliseconds
#define DATA_STORAGE_TIME 30     // store the string every "DATA_STORAGE_TIME" seconds
#define LIVE_DATA_BACKUP_TIME 10 // backup live data every "LIVE_DATA_BACKUP_TIME" minutes

// LED pins
#define AQ_LED 32
#define STORAGE_LED 33
#define WIFI_LED 25
#define CLOUD_LED 13

#define METER_BRANDMODEL "51"
#define METER_EXTENSION "01" // hardcoded extension

enum flags_
{
    aq_blink_f,
    sd_blink_f,
    wf_blink_f,
    cloud_blink_f,
    aq_f,
    sd_f,
    wf_f,
    cloud_f,
    cloud_setup_f,
    rtc_f,
    png_f
};
extern byte flags[14];

#endif