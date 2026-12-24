# Door Entry System State Machine

The controller is a **Moore machine**: each state produces one output (a status line sent to the display) when it is entered, and inputs move the machine along its transitions.

## Design Decisions

- **One set of states for both doors.** The current door (left or right) is stored as data, not encoded in the state. After the first door locks, the side flips and the same states run again for the second door. This keeps the machine at 9 states instead of roughly 16.
- **Event data travels with the event.** `ls`, `rs`, and `ws` carry their integer (person ID or weight) in the same message, so no state exists only to read a number.
- **Unexpected input is ignored.** An event that the current state is not waiting for is acknowledged and the machine stays where it is. There is no separate error state.
- **`exit` works everywhere.** Every state checks for `exit` and moves to the Exit state, which tells the display to shut down.

## Persistent Data

| Field | Meaning |
| --- | --- |
| `person.id` | ID read at the scanner |
| `person.weight` | Weight read at the scale |
| `side` | Current door: `LEFT` (0) or `RIGHT` (1) |
| `stage` | `FIRST_DOOR` or `SECOND_DOOR` |

## States

| State | Function | Output on entry |
| --- | --- | --- |
| Start | `startState` | (none, moves to Idle) |
| Idle | `idleState` | (waits for a scan) |
| Scan | `scanState` | `Left/Right Scan - ID#: <id>` |
| Door Unlocked | `doorUnlockState` | `Left/Right door unlocked by Guard` |
| Door Open | `doorOpenState` | `Left/Right door opened` |
| Weighed | `weighState` | `Person weighed: <weight>` |
| Door Closed | `doorCloseState` | `Left/Right door closed` |
| Door Locked | `doorLockState` | `Left/Right door locked by Guard` |
| Exit | `exitState` | `Exiting` |

## Transitions

| From | Input | To |
| --- | --- | --- |
| Start | (default) | Idle |
| Idle | `ls <id>` | Scan, side = left |
| Idle | `rs <id>` | Scan, side = right |
| Scan | `glu` (left) / `gru` (right) | Door Unlocked |
| Door Unlocked | `lo` (left) / `ro` (right) | Door Open |
| Door Open, first door | `ws <weight>` | Weighed |
| Door Open, second door | `lc` (left) / `rc` (right) | Door Closed |
| Weighed | `lc` (left) / `rc` (right) | Door Closed |
| Door Closed | `gll` (left) / `grl` (right) | Door Locked |
| Door Locked, first door | flip side, then unlock of new side | Door Unlocked |
| Door Locked, second door | (default) | Idle |
| Any state | `exit` | Exit |

Any other input leaves the machine in its current state.

## Diagram

![State machine](state-machine.svg)

## Accepting Sequences

**Entering (left to right):**
`ls id, glu, lo, ws weight, lc, gll, gru, ro, rc, grl`

**Leaving (right to left):**
`rs id, gru, ro, ws weight, rc, grl, glu, lo, lc, gll`

## Message Ordering

When the controller receives a valid event, it does **not** reply to `des_inputs` right away. It saves the receive ID, enters the next state, sends the status line to `des_display`, and only then replies. Because `MsgSend` blocks the sender until it gets a reply, the input prompt cannot reappear before the status line is printed.

![System flow](system-flow.svg)
