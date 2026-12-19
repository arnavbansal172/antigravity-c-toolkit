---
name: protocol-fsm-generator
description: Design and implementation pattern for non-blocking, deterministic Finite State Machines (FSM) in pure C for network protocols, banking switches (UPI, RuPay, ISO 8583), and modem AT command loops.
---

# Protocol Finite State Machine (FSM) Generator

## Deterministic Architecture
Network and financial transaction protocols must operate non-blockingly without thread thrashing. Model protocol interactions as an explicit, table-driven or switch-driven Finite State Machine:

```c
typedef enum {
    STATE_DISCONNECTED,
    STATE_CONNECTING,
    STATE_CONNECTED_IDLE,
    STATE_SENDING_REQ,
    STATE_AWAITING_ACK,
    STATE_AWAITING_CALLBACK,
    STATE_PROCESSING_PAYLOAD,
    STATE_ERROR,
    STATE_TERMINATING
} ProtocolState;

typedef struct {
    ProtocolState current_state;
    uint32_t      timeout_ticks;
    uint32_t      retry_count;
    uint8_t       rx_buffer[4096];
    size_t        rx_len;
} FsmContext;

typedef enum {
    EVENT_NONE,
    EVENT_CONNECT_SUCCESS,
    EVENT_CONNECT_FAIL,
    EVENT_DATA_RECEIVED,
    EVENT_TIMEOUT,
    EVENT_ERROR
} ProtocolEvent;

void fsm_transition(FsmContext *ctx, ProtocolEvent event) {
    switch (ctx->current_state) {
        case STATE_AWAITING_ACK:
            if (event == EVENT_DATA_RECEIVED) {
                // Parse immediate synchronous ACK/NAK
                ctx->current_state = STATE_AWAITING_CALLBACK;
            } else if (event == EVENT_TIMEOUT) {
                ctx->current_state = STATE_ERROR;
            }
            break;
        // Additional state transitions
        default:
            break;
    }
}
```
