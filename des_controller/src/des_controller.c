/*
 * des_controller.c
 *
 * Door-entry state machine. Each function is one state from docs/STATE_MACHINE.md.
 * The function returns the next state function. Door side is saved data, so the
 * same functions serve the left door and the right door.
 *
 *   START_STATE        startState
 *   IDLE_STATE         idleState
 *   SCAN_STATE         scanState
 *   DOOR_UNLOCK_STATE  doorUnlockState
 *   DOOR_OPEN_STATE    doorOpenState
 *   WEIGH_STATE        weighState
 *   DOOR_CLOSE_STATE   doorCloseState
 *   DOOR_LOCK_STATE    doorLockState
 *   EXIT_STATE         exitState
 *
 * An event that is not the one this state is waiting for does not change state.
 * The display process id is the first argument.
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/neutrino.h>
#include <sys/netmgr.h>

#include "des.h"

#define SERVER_CHID 1
#define LEFT 0
#define RIGHT 1
#define FIRST_DOOR 0
#define SECOND_DOOR 1

typedef void *(*StateFn)(void);

static int chid;
static int displayCoid;
static int pendingRcvid = -1;
static int side = LEFT;
static int stage = FIRST_DOOR;
static person_t person;

static void *startState(void);
static void *idleState(void);
static void *scanState(void);
static void *doorUnlockState(void);
static void *doorOpenState(void);
static void *weighState(void);
static void *doorCloseState(void);
static void *doorLockState(void);
static void *exitState(void);
static void *waitFor(int expected, StateFn next);

static const Output scanOutput[2] = { LEFT_SCAN_MSG, RIGHT_SCAN_MSG };
static const Output unlockOutput[2] = { LEFT_UNLOCK_MSG, RIGHT_UNLOCK_MSG };
static const Output openOutput[2] = { LEFT_OPEN_MSG, RIGHT_OPEN_MSG };
static const Output closeOutput[2] = { LEFT_CLOSE_MSG, RIGHT_CLOSE_MSG };
static const Output lockOutput[2] = { LEFT_LOCK_MSG, RIGHT_LOCK_MSG };

static const int unlockEvent[2] = { GUARD_LEFT_UNLOCK, GUARD_RIGHT_UNLOCK };
static const int openEvent[2] = { LEFT_OPEN, RIGHT_OPEN };
static const int closeEvent[2] = { LEFT_CLOSE, RIGHT_CLOSE };
static const int lockEvent[2] = { GUARD_LEFT_LOCK, GUARD_RIGHT_LOCK };

static int receivePerson(Person *message) {
	int rcvid;

	rcvid = MsgReceive(chid, message, sizeof(*message), NULL);
	if (rcvid == -1) {
		perror("MsgReceive");
		return -1;
	}
	return rcvid;
}

static void replyOk(int rcvid) {
	if (MsgReply(rcvid, EOK, NULL, 0) == -1) {
		perror("MsgReply");
	}
}

/* Status is sent before the input client is released, so the line shows up first. */
static void show(int output) {
	Person message;

	memset(&message, 0, sizeof(message));
	message.output = output;
	message.personId = person.id;
	message.weight = person.weight;
	message.exiting = (output == EXIT_MSG);
	if (MsgSend(displayCoid, &message, sizeof(message), NULL, 0) == -1) {
		perror("MsgSend");
	}
}

static void replyPending(void) {
	if (pendingRcvid > 0) {
		replyOk(pendingRcvid);
		pendingRcvid = -1;
	}
}

static void *waitFor(int expected, StateFn next) {
	Person message;
	int rcvid;

	for (;;) {
		rcvid = receivePerson(&message);
		if (rcvid <= 0) {
			continue;
		}
		if (message.input == EXIT) {
			pendingRcvid = rcvid;
			return exitState;
		}
		if (message.input == expected) {
			if (expected == WEIGHT_SCALE) {
				person.weight = message.weight;
			}
			pendingRcvid = rcvid;
			return next;
		}
		replyOk(rcvid);
	}
}

static void *startState(void) {
	return idleState;
}

static void *idleState(void) {
	Person message;
	int rcvid;

	for (;;) {
		rcvid = receivePerson(&message);
		if (rcvid <= 0) {
			continue;
		}
		if (message.input == EXIT) {
			pendingRcvid = rcvid;
			return exitState;
		}
		if (message.input == LEFT_SCAN || message.input == RIGHT_SCAN) {
			person.id = message.personId;
			person.weight = 0;
			side = (message.input == LEFT_SCAN) ? LEFT : RIGHT;
			stage = FIRST_DOOR;
			pendingRcvid = rcvid;
			return scanState;
		}
		replyOk(rcvid);
	}
}

static void *scanState(void) {
	show(scanOutput[side]);
	replyPending();
	return waitFor(unlockEvent[side], doorUnlockState);
}

static void *doorUnlockState(void) {
	show(unlockOutput[side]);
	replyPending();
	return waitFor(openEvent[side], doorOpenState);
}

static void *doorOpenState(void) {
	show(openOutput[side]);
	replyPending();
	if (stage == FIRST_DOOR) {
		return waitFor(WEIGHT_SCALE, weighState);
	}
	return waitFor(closeEvent[side], doorCloseState);
}

static void *weighState(void) {
	show(WEIGHT_MSG);
	replyPending();
	return waitFor(closeEvent[side], doorCloseState);
}

static void *doorCloseState(void) {
	show(closeOutput[side]);
	replyPending();
	return waitFor(lockEvent[side], doorLockState);
}

static void *doorLockState(void) {
	show(lockOutput[side]);
	replyPending();
	if (stage == FIRST_DOOR) {
		stage = SECOND_DOOR;
		side = (side == LEFT) ? RIGHT : LEFT;
		return waitFor(unlockEvent[side], doorUnlockState);
	}
	stage = FIRST_DOOR;
	return idleState;
}

static void *exitState(void) {
	show(EXIT_MSG);
	replyPending();
	return NULL;
}

int main(int argc, char *argv[]) {
	int displayPid;
	StateFn state;

	if (argc != 2) {
		printf("Usage: ./des_controller <display-pid>\n");
		return EXIT_FAILURE;
	}

	displayPid = atoi(argv[1]);
	chid = ChannelCreate(0);
	if (chid == -1) {
		perror("ChannelCreate");
		return EXIT_FAILURE;
	}

	displayCoid = ConnectAttach(ND_LOCAL_NODE, displayPid, SERVER_CHID, _NTO_SIDE_CHANNEL, 0);
	if (displayCoid == -1) {
		perror("ConnectAttach");
		ChannelDestroy(chid);
		return EXIT_FAILURE;
	}

	printf("The controller is running as process_id %d.\n", getpid());
	fflush(stdout);

	memset(&person, 0, sizeof(person));
	state = startState;
	while (state != NULL) {
		state = state();
	}

	ConnectDetach(displayCoid);
	ChannelDestroy(chid);
	return EXIT_SUCCESS;
}
