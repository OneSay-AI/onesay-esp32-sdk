/* Generated from canonical Delegation specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_DELEGATION_EXECUTION_H
#define ONESAY_DELEGATION_EXECUTION_H
#include <string.h>
/* Selection metadata only; no current authentication, permission, Consent or revocation authority. */
#define ONESAY_DELEGATION_EXECUTION_HEADER "OneSay-Delegation-Id"
#define ONESAY_DELEGATION_EXECUTION_FIELD "delegation_id"
static inline const char *onesay_delegation_execution_action(const char *transport, size_t transport_length, const char *operation, size_t operation_length) {
  if (!transport || !operation) return NULL;
  if (transport_length == 4U && operation_length == 10U && memcmp(transport, "rest", 4U) == 0 && memcmp(operation, "createRoom", 10U) == 0) return "room.create";
  if (transport_length == 4U && operation_length == 9U && memcmp(transport, "rest", 4U) == 0 && memcmp(operation, "closeRoom", 9U) == 0) return "room.close";
  if (transport_length == 4U && operation_length == 10U && memcmp(transport, "rest", 4U) == 0 && memcmp(operation, "cancelTask", 10U) == 0) return "task.cancel";
  if (transport_length == 4U && operation_length == 16U && memcmp(transport, "rest", 4U) == 0 && memcmp(operation, "createAppSession", 16U) == 0) return "app.session.create";
  if (transport_length == 4U && operation_length == 15U && memcmp(transport, "rest", 4U) == 0 && memcmp(operation, "closeAppSession", 15U) == 0) return "app.session.close";
  if (transport_length == 4U && operation_length == 16U && memcmp(transport, "rest", 4U) == 0 && memcmp(operation, "revokeAppSession", 16U) == 0) return "app.session.revoke";
  if (transport_length == 4U && operation_length == 19U && memcmp(transport, "rest", 4U) == 0 && memcmp(operation, "createRTCConnection", 19U) == 0) return "rtc.connection.create";
  if (transport_length == 4U && operation_length == 19U && memcmp(transport, "rest", 4U) == 0 && memcmp(operation, "revokeRTCConnection", 19U) == 0) return "rtc.connection.revoke";
  if (transport_length == 4U && operation_length == 17U && memcmp(transport, "rest", 4U) == 0 && memcmp(operation, "endRTCPublication", 17U) == 0) return "rtc.publication.end";
  if (transport_length == 4U && operation_length == 25U && memcmp(transport, "rest", 4U) == 0 && memcmp(operation, "createAgentSandboxSession", 25U) == 0) return "agent_sandbox.start";
  if (transport_length == 4U && operation_length == 23U && memcmp(transport, "rest", 4U) == 0 && memcmp(operation, "stopAgentSandboxSession", 23U) == 0) return "agent_sandbox.stop";
  if (transport_length == 4U && operation_length == 25U && memcmp(transport, "rest", 4U) == 0 && memcmp(operation, "approveAgentSandboxAction", 25U) == 0) return "agent_sandbox.action.approve";
  if (transport_length == 8U && operation_length == 11U && memcmp(transport, "realtime", 8U) == 0 && memcmp(operation, "signal.open", 11U) == 0) return "signal.open";
  if (transport_length == 8U && operation_length == 11U && memcmp(transport, "realtime", 8U) == 0 && memcmp(operation, "task.cancel", 11U) == 0) return "task.cancel";
  return NULL;
}
#endif
