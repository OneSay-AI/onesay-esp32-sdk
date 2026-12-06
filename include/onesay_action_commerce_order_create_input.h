/* Generated from canonical Action specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_ACTION_COMMERCE_ORDER_CREATE_INPUT_H
#define ONESAY_ACTION_COMMERCE_ORDER_CREATE_INPUT_H
#include "onesay_application_session_contract.h"
/* This Action input has one native owner. Constructing it confers no authority. */
typedef struct { char project_id[31]; char environment_id[32]; char catalog_id[31]; struct { bool has_value; char value[65]; } channel_ref; } onesay_action_commerce_order_create_input_t;
#endif
