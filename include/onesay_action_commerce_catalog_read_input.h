/* Generated from canonical Action specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_ACTION_COMMERCE_CATALOG_READ_INPUT_H
#define ONESAY_ACTION_COMMERCE_CATALOG_READ_INPUT_H
#include "onesay_application_session_contract.h"
/* This Action input has one native owner. Constructing it confers no authority. */
typedef struct { char catalog_id[31]; struct { bool has_value; int64_t value; } version; } onesay_action_commerce_catalog_read_input_t;
#endif
