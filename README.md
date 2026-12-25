# QNX Door Entry System

A real-time, multi-process **airlock door controller** written in C for the **QNX Neutrino RTOS**. Three cooperating processes communicate through QNX synchronous message passing (`MsgSend` / `MsgReceive` / `MsgReply`) to run a secure two-door entry: a person scans a badge, a guard unlocks each door, the person is weighed, and both doors are locked again before the next person can enter.

The controller is a **function-pointer state machine**: every state is a C function that returns the next state, so there is no giant `switch` and no duplicated logic for the left and right doors.

**[One-page project report (PDF)](docs/REPORT.pdf)** · **[Design notes: principles, decisions, and problems solved](DESIGN.md)** · [State machine spec](docs/STATE_MACHINE.md)

![System flow](docs/system-flow.svg)

## Highlights

- **Designed** a 9-state controller where both doors share the same states. The active door is stored as data, which halves the number of states.
- **Implemented** inter-process communication with QNX channels and connections (`ChannelCreate`, `ConnectAttach`, `MsgSend`, `MsgReceive`, `MsgReply`).
- **Guaranteed** in-order output with a reply-blocking handshake: the controller holds the input process's reply until the display confirms each status line.
- **Rejected** invalid and out-of-order events safely. An unexpected input leaves the system in its current state, so a step can never be skipped.
- **Verified** end to end on a QNX Neutrino 7.1 virtual machine with a scripted entry, exit, and fault-injection run (results below).

## State Machine

![State machine](docs/state-machine.svg)

The full transition table and design notes are in [docs/STATE_MACHINE.md](docs/STATE_MACHINE.md).

## Architecture

| Process | Role | Started with |
| --- | --- | --- |
| [`des_display`](des_display/) | Server that prints each status message | `./des_display` |
| [`des_controller`](des_controller/) | State machine; server for inputs, client of display | `./des_controller <display-pid>` |
| [`des_inputs`](des_inputs/) | Client that reads sensor and guard events | `./des_inputs <controller-pid>` |

All three share one message type, `Person`, defined in [`des_controller/src/des.h`](des_controller/src/des.h).

## Build

Requirements: QNX Software Development Platform 7.1 (or newer) and a QNX Neutrino target. A VM created with `mkqnximage` works.

**Momentics IDE:** File → Import → *Existing Projects into Workspace*, select this folder, and import all three projects.

**Command line** (from a shell with `qnxsdp-env` sourced):

```sh
make -C des_controller
make -C des_display
make -C des_inputs
```

Binaries are written to `<project>/build/x86_64-debug/`. Set `PLATFORM=aarch64le` or `BUILD_PROFILE=release` to change the target. All three compile cleanly with `-Wall -Wextra`.

## Run

Start the processes in this order, each in its own terminal:

```sh
./des_display                 # prints: The display is running as process_id 12345.
./des_controller 12345        # prints: The controller is running as process_id 12346.
./des_inputs 12346
```

### Example: entering the building (left to right)

Events typed into `des_inputs`:

```
ls 12345 -> glu -> lo -> ws 150 -> lc -> gll -> gru -> ro -> rc -> grl
```

Output from `des_display` (captured on QNX Neutrino 7.1):

```
Left Scan - ID#: 12345
Left door unlocked by Guard
Left door opened
Person weighed: 150
Left door closed
Left door locked by Guard
Right door unlocked by Guard
Right door opened
Right door closed
Right door locked by Guard
```

Leaving is the mirror image, starting with `rs`. Type `exit` at any point to stop all three processes.

### Input commands

| Command | Event |
| --- | --- |
| `ls` / `rs` | Left / right badge scan (prompts for person ID) |
| `ws` | Weight scale (prompts for weight) |
| `lo` / `ro` | Left / right door opened |
| `lc` / `rc` | Left / right door closed |
| `glu` / `gru` | Guard unlocks left / right door |
| `gll` / `grl` | Guard locks left / right door |
| `exit` | Shut down the system |

## Verification

Tested on a QNX Neutrino 7.1 x86_64 VM with a scripted session:

| Scenario | Result |
| --- | --- |
| Full entry, left to right, with weigh-in | 10 correct status lines, back to Idle |
| Full exit, right to left | Mirror sequence, back to Idle |
| Out-of-order event (`lo` before the guard unlocks) | Ignored, no state change |
| Unknown command (`bogus`) | Ignored, no state change |
| `exit` | All three processes terminate (0 left in `pidin`) |

## Project Structure

```
qnx-door-entry-system/
├── des_controller/      State machine process and shared header des.h
├── des_display/         Status display process
├── des_inputs/          Sensor / guard input process
└── docs/
    ├── REPORT.pdf       One-page project report
    ├── STATE_MACHINE.md State machine specification
    ├── state-machine.svg
    └── system-flow.svg
```

## Skills

C · QNX Neutrino RTOS · Real-time systems · Inter-process communication · Synchronous message passing · Finite state machines · Client/server design · Makefiles

## Author

**Daniel Sefu** · [danielsefu10@gmail.com](mailto:danielsefu10@gmail.com) · [GitHub](https://github.com/dans1285)
