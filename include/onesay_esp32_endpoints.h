#ifndef ONESAY_ESP32_ENDPOINTS_H
#define ONESAY_ESP32_ENDPOINTS_H

/* Resolves the single active Production endpoint pair selected at build time
 * from the generated onesay_esp32_regions.h table. Only the chosen region's
 * literal macros expand into translation units; unselected regions add zero
 * bytes to firmware storage. */
#if defined(ESP_PLATFORM)
#include "sdkconfig.h"
#elif defined(__has_include)
#if __has_include("sdkconfig.h")
#include "sdkconfig.h"
#endif
#endif

#include "onesay_esp32_contract.h"
#include "onesay_esp32_regions.h"

#ifndef CONFIG_ONESAY_REGION_PRIMARY
#define ONESAY_REGION_PRIMARY_SELECTED 0
#elif (CONFIG_ONESAY_REGION_PRIMARY) == 0
#define ONESAY_REGION_PRIMARY_SELECTED 0
#elif (CONFIG_ONESAY_REGION_PRIMARY) == 1
#define ONESAY_REGION_PRIMARY_SELECTED 1
#else
#error "CONFIG_ONESAY_REGION_PRIMARY must be 0 or 1."
#endif

#ifndef CONFIG_ONESAY_REGION_CELL2
#define ONESAY_REGION_CELL2_SELECTED 0
#elif (CONFIG_ONESAY_REGION_CELL2) == 0
#define ONESAY_REGION_CELL2_SELECTED 0
#elif (CONFIG_ONESAY_REGION_CELL2) == 1
#define ONESAY_REGION_CELL2_SELECTED 1
#else
#error "CONFIG_ONESAY_REGION_CELL2 must be 0 or 1."
#endif

#if (ONESAY_REGION_PRIMARY_SELECTED + ONESAY_REGION_CELL2_SELECTED) > 1
#error "Select at most one OneSay Production region."
#endif

#if ONESAY_REGION_CELL2_SELECTED
#define ONESAY_ACTIVE_REGION_PRODUCTION "cell2"
#define ONESAY_ACTIVE_CONTROL_API_PRODUCTION ONESAY_REGION_PRODUCTION_CELL2_CONTROL_API
#define ONESAY_ACTIVE_REALTIME_PRODUCTION ONESAY_REGION_PRODUCTION_CELL2_REALTIME
#else
#define ONESAY_ACTIVE_REGION_PRODUCTION ONESAY_REGION_PRODUCTION_DEFAULT
#define ONESAY_ACTIVE_CONTROL_API_PRODUCTION ONESAY_REGION_PRODUCTION_PRIMARY_CONTROL_API
#define ONESAY_ACTIVE_REALTIME_PRODUCTION ONESAY_REGION_PRODUCTION_PRIMARY_REALTIME
#endif

#endif
