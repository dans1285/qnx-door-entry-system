# des_display

A message-passing server that prints every status update sent by `des_controller`.

## Usage

```sh
./des_display
```

Start this process first. It prints its process ID, which you pass to `des_controller`.

## How It Works

- Creates a channel and blocks on `MsgReceive`.
- Looks up the output code in the `outMessage` table from `des.h` and prints it with the person ID or weight.
- Replies to the controller, then exits when it receives the `Exiting` message.

The shared header is included from `../des_controller/src` (set in the `Makefile`).
