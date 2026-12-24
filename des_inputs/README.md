# des_inputs

A keyboard client that simulates the door hardware: badge scanners, the scale, door sensors, and the guard's lock controls.

## Usage

```sh
./des_inputs <controller-pid>
```

## How It Works

- Attaches to the controller's channel with `ConnectAttach`.
- Reads a command such as `ls`, `glu`, or `exit`, and maps it to an `Input` value using the `inMessage` table in `des.h`.
- For `ls` and `rs` it also asks for a person ID, and for `ws` it asks for a weight, then sends everything in one `Person` message with `MsgSend`.
- Stops after sending `exit`.

See the [main README](../README.md#input-commands) for the full command list.
