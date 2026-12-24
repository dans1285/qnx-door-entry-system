# des_controller

The core of the system: a state machine that receives events from `des_inputs`, moves through the door entry states, and sends a status message to `des_display` for each state it enters.

## Usage

```sh
./des_controller <display-pid>
```

Start `des_display` first and pass its process ID.

## How It Works

- Creates a channel with `ChannelCreate` and attaches to the display with `ConnectAttach`.
- Runs a loop of `state = state();`. Each state is a function that returns the next state function, and the loop ends when a state returns `NULL`.
- Stores the current door, person ID, and weight as persistent data, so the same state functions serve both doors.
- Holds the reply to `des_inputs` until the display has acknowledged the status message, which keeps the output in order.

## Files

| File | Contents |
| --- | --- |
| `src/des_controller.c` | State functions and `main` |
| `src/des.h` | Shared enums (`State`, `Input`, `Output`), message strings, and the `Person` message struct. Also used by `des_display` and `des_inputs`. |

See [../docs/STATE_MACHINE.md](../docs/STATE_MACHINE.md) for the full state table.
