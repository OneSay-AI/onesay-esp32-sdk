/* Generated from canonical Action specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_ACTION_COMMERCE_ORDER_PAYMENT_REQUEST_INPUT_H
#define ONESAY_ACTION_COMMERCE_ORDER_PAYMENT_REQUEST_INPUT_H
#include "onesay_application_session_contract.h"
/* This Action input has one native owner. Constructing it confers no authority. */
typedef struct { char merchant_order_id[32]; char channel[10]; } onesay_action_commerce_order_payment_request_input_t;
#endif
