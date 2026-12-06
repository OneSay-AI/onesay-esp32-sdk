/* Generated from canonical Action specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_ACTION_ARTIFACT_LIST_INPUT_H
#define ONESAY_ACTION_ARTIFACT_LIST_INPUT_H
#include "onesay_application_session_contract.h"
/* This Action input has one native owner. Constructing it confers no authority. */
typedef struct { char environment_id[32]; struct { bool has_value; char value[32]; } room_id; struct { bool has_value; char value[33]; } agent_execution_id; struct { bool has_value; char value[11]; } kind; struct { bool has_value; char value[1025]; } cursor; struct { bool has_value; int64_t value; } limit; } onesay_action_artifact_list_input_t;
#endif
