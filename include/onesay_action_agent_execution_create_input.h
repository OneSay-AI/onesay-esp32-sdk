/* Generated from canonical Action specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_ACTION_AGENT_EXECUTION_CREATE_INPUT_H
#define ONESAY_ACTION_AGENT_EXECUTION_CREATE_INPUT_H
#include "onesay_application_session_contract.h"
/* This Action input has one native owner. Constructing it confers no authority. */
typedef struct { char room_id[32]; char app_session_id[35]; char mode[9]; struct { bool has_value; struct { size_t count; char items[8][31]; } value; } publication_ids; struct { bool has_value; struct { char connection_id[32]; char source_id[31]; } value; } input_connection; struct { bool has_value; int64_t value; } max_duration_seconds; struct { bool has_value; char value[21]; } result_profile; struct { bool has_value; char value[11]; } summary_profile; } onesay_action_agent_execution_create_input_t;
#endif
