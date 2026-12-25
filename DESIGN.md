# Design Notes – QNX Door Entry System

This document explains the system design behind the airlock controller, the principles I applied, why I chose each approach, and the problems I hit along the way.

![System flow](docs/system-flow.svg)

## 1. The Problem

A secure entrance has two doors with a scale between them. Only one person passes at a time, and **both doors must never be open together**. Every step has to happen in order: scan, unlock, open, weigh, close, lock, then the same for the second door. The system must ignore anything that arrives out of order, because a sensor glitch or a wrong button press must never skip a step.

## 2. Architecture

| Process | Role |
|---|---|
| `des_inputs` | Client. Reads sensor and guard events and sends them to the controller. |
| `des_controller` | Server for inputs and client of the display. Owns the state machine. |
| `des_display` | Server. Prints each status line. |

```
des_inputs ──MsgSend──► des_controller ──MsgSend──► des_display
            ◄─MsgReply─  (state machine)  ◄─MsgReply─
```

### Why three processes instead of one program?
- **Fault isolation:** a crash in input parsing can't corrupt the controller's state.
- **Replaceable parts:** `des_inputs` could become a real badge reader driver, and `des_display` a GUI, with no change to the controller.
- **Clear contracts:** all three share one message type, `Person`, defined in `des.h`. That struct is the entire interface between them.

## 3. Design Principles Applied

### Data-driven state machine (DRY)
The left and right doors go through the same steps. Instead of writing `leftUnlock`, `rightUnlock`, `leftOpen`, and so on, I store the **active door** (`side`) and which door of the pass it is (`stage`) as data. Lookup tables then pick the right event and message:

```c
static const int unlockEvent[2] = { GUARD_LEFT_UNLOCK, GUARD_RIGHT_UNLOCK };
...
return waitFor(unlockEvent[side], doorUnlockState);
```

This keeps the controller to **9 states instead of about 16**, and every fix applies to both doors automatically.

### Function-pointer states instead of a big `switch`
Each state is a C function that does its work and **returns the next state**. `main` just loops `state = state();`. Each state's logic lives in one small function, adding a state doesn't touch the others, and the code reads like the diagram.

### Fail-safe defaults
`waitFor(expected, next)` is the only way to move forward. Any other input is acknowledged with `MsgReply` and then **ignored**, so the state doesn't change. An out-of-order event like `lo` before the guard unlocks can never open a door early. `exit` is the one exception, and it is accepted from any state.

### Ordering through synchronous messaging (no locks)
QNX `MsgSend` blocks until the receiver replies. I use that to order the output without any mutexes:
1. The controller receives an event but **doesn't reply yet**. It keeps the receive ID in `pendingRcvid`.
2. It sends the status line to the display and waits for the display to reply.
3. Only then does it reply to `des_inputs`, which can then prompt for the next event.

So the status line is always printed before the next prompt appears, and the system is never processing two events at once.

## 4. Problems I Ran Into and How I Solved Them

### Keeping output and prompts in order
**Challenge:** the three processes run independently. If the controller replied to `des_inputs` as soon as it received an event, the next prompt could print before the display finished the previous status line, which makes the console confusing to read.
**Solution:** the delayed-reply handshake described above. It needed no extra threads or locks; the only change is **when** the reply is sent.

### Avoiding near-duplicate states
**Challenge:** the straightforward design gives each door its own states. That means copy-pasted code, where a fix made for one door can easily be missed for the other.
**Solution:** I moved "which door" into data, so there's only one copy of each state, and that risk goes away.

### Build failure on a newer SDK
Replying with `EOK` failed to compile on QNX SDP 7.1 because `errno.h` wasn't included; older setups had pulled it in indirectly. I added the include explicitly in every file that uses `EOK`. Now each file includes the headers it actually uses instead of depending on what another header happens to pull in.

### Testing without a GUI
Typing 10-event sequences by hand is slow and error-prone, so I scripted the test sessions:
- I ran them on a **QNX Neutrino 7.1 VM** built with `mkqnximage`, with a boot-time script that starts all three processes.
- The script feeds in the entry, exit, out-of-order, and unknown-command scenarios.
- The output is captured over the **virtual serial port**, and the expected lines are compared automatically.

## 5. Verification

| Scenario | Result |
|---|---|
| Full entry, left to right, with weigh-in | 10 correct status lines, back to Idle |
| Full exit, right to left | Mirror sequence, back to Idle |
| `lo` before the guard unlocks | Ignored, no state change |
| Unknown command | Ignored, no state change |
| `exit` from any state | All three processes terminate (0 left in `pidin`) |

## 6. What I Would Do Next

- Look up the controller and display with `name_attach` and `name_open` instead of passing process IDs on the command line.
- Add a timeout to each state, for example re-locking a door that is left unlocked for 30 seconds.
- Log each state transition with a timestamp to build an audit trail.
