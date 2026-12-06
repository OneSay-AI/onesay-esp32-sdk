/* Generated from canonical Action specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_ACTION_DELEGATION_STANDING_CREATE_INPUT_H
#define ONESAY_ACTION_DELEGATION_STANDING_CREATE_INPUT_H
#include "onesay_application_session_contract.h"
/* This Action input has one native owner. Constructing it confers no authority. */
typedef struct { char organization_id[31]; char project_id[31]; char environment_id[32]; char delegate_principal_id[31]; char purpose[65]; } onesay_action_delegation_standing_create_input_t;
#endif
