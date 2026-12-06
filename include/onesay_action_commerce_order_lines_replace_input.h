/* Generated from canonical Action specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_ACTION_COMMERCE_ORDER_LINES_REPLACE_INPUT_H
#define ONESAY_ACTION_COMMERCE_ORDER_LINES_REPLACE_INPUT_H
#include "onesay_application_session_contract.h"
/* This Action input has one native owner. Constructing it confers no authority. */
typedef struct { char merchant_order_id[32]; int64_t revision; struct { size_t count; struct { char sku[65]; int64_t quantity; struct { size_t count; struct { char group_key[65]; char value_key[65]; int64_t quantity; } items[50]; } options; struct { size_t count; struct { char slot_key[65]; char sku[65]; } items[10]; } bundle_choices; } items[50]; } lines; } onesay_action_commerce_order_lines_replace_input_t;
#endif
