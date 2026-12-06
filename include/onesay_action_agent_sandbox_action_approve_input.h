/* Generated from canonical Action specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_ACTION_AGENT_SANDBOX_ACTION_APPROVE_INPUT_H
#define ONESAY_ACTION_AGENT_SANDBOX_ACTION_APPROVE_INPUT_H
#include "onesay_application_session_contract.h"
/* This Action input has one native owner. Constructing it confers no authority. */
typedef struct { char room_id[32]; char agent_sandbox_session_id[32]; struct { char method[7]; char origin[262]; char path[2049]; } proposal; char proposal_digest[65]; struct { bool has_value; char value[513]; } target_version; } onesay_action_agent_sandbox_action_approve_input_t;
#endif
