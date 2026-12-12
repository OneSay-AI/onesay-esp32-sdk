/* Code generated from OneSay canonical contract. Source SHA-256: b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_ESP32_REGIONS_H
#define ONESAY_ESP32_REGIONS_H

/* The compiled region table: each public environment's default region and each region's Control and Realtime bases.
 * Firmware selects only among compiled entries; never a host from provisioning, the network or a response. */
#define ONESAY_REGION_PRODUCTION_DEFAULT "primary"
#define ONESAY_REGION_PRODUCTION_COUNT 2
#define ONESAY_REGION_PRODUCTION_PRIMARY_CONTROL_API "https://api.onesay.com/v1"
#define ONESAY_REGION_PRODUCTION_PRIMARY_REALTIME "wss://realtime.onesay.com/v1"
#define ONESAY_REGION_PRODUCTION_CELL2_CONTROL_API "https://api.onesay.cloud/v1"
#define ONESAY_REGION_PRODUCTION_CELL2_REALTIME "wss://realtime.onesay.cloud/v1"

#endif
