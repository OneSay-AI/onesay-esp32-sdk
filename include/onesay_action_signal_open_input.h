/* Generated from canonical Action specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_ACTION_SIGNAL_OPEN_INPUT_H
#define ONESAY_ACTION_SIGNAL_OPEN_INPUT_H
#include "onesay_application_session_contract.h"
/* This Action input has one native owner. Constructing it confers no authority. */
typedef struct { char kind[6]; char source_id[31]; struct { char codec[10]; int64_t sample_rate; int64_t channels; } format; char client_signal_stream_id[129]; char room_id[32]; char participant_id[32]; } onesay_action_signal_open_input_t;
#endif
