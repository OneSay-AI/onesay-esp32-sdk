/* Generated from canonical Action specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_ACTION_RTC_CONNECTION_CREATE_INPUT_H
#define ONESAY_ACTION_RTC_CONNECTION_CREATE_INPUT_H
#include "onesay_application_session_contract.h"
/* This Action input has one native owner. Constructing it confers no authority. */
typedef struct { char room_id[32]; char app_session_id[35]; struct { bool has_value; char value[5]; } media_encryption; struct { bool has_value; char value[31]; } microphone_source_id; struct { bool has_value; struct { char mode[9]; } value; } agent; } onesay_action_rtc_connection_create_input_t;
#endif
