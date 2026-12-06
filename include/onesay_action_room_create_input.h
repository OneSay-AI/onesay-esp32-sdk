/* Generated from canonical Action specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_ACTION_ROOM_CREATE_INPUT_H
#define ONESAY_ACTION_ROOM_CREATE_INPUT_H
#include "onesay_application_session_contract.h"
/* This Action input has one native owner. Constructing it confers no authority. */
typedef struct { char project_id[31]; char environment_id[32]; char name[801]; int64_t max_participants; struct { bool has_value; int64_t value; } ttl_seconds; struct { bool has_value; struct { size_t count; struct { char key[65]; char value[513]; } entries[32]; } value; } metadata; } onesay_action_room_create_input_t;
#endif
