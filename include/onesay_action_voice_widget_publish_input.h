/* Generated from canonical Action specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_ACTION_VOICE_WIDGET_PUBLISH_INPUT_H
#define ONESAY_ACTION_VOICE_WIDGET_PUBLISH_INPUT_H
#include "onesay_application_session_contract.h"
/* This Action input has one native owner. Constructing it confers no authority. */
typedef struct { char organization_id[31]; char project_id[31]; char environment_id[32]; char voice_widget_id[32]; char agent_profile[65]; struct { size_t count; char items[32][264]; } allowed_origins; int64_t daily_spend_cap_minor; } onesay_action_voice_widget_publish_input_t;
#endif
