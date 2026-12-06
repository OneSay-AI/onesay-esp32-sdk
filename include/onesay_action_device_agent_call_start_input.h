/* Generated from canonical Action specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_ACTION_DEVICE_AGENT_CALL_START_INPUT_H
#define ONESAY_ACTION_DEVICE_AGENT_CALL_START_INPUT_H
#include "onesay_application_session_contract.h"
/* This Action input has one native owner. Constructing it confers no authority. */
typedef struct { char device_id[31]; char environment_id[32]; char agent_profile[65]; struct { bool has_value; char value[31]; } source_id; } onesay_action_device_agent_call_start_input_t;
#endif
