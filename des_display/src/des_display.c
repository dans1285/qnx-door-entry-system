/*
 * des_display.c
 *
 * Prints each status message sent by des_controller.
 * Start this first. The controller attaches to this process id.
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/neutrino.h>

#include "des.h"

static void printStatus(const Person *message) {
	int value;

	if (message->output < 0 || message->output >= NUM_OUTPUTS) {
		return;
	}

	value = (message->output == WEIGHT_MSG) ? message->weight : message->personId;
	printf(outMessage[message->output], value);
	printf("\n");
	fflush(stdout);
}

int main(int argc, char *argv[]) {
	int chid;
	int rcvid;
	Person message;

	if (argc != 1) {
		printf("Usage: ./des_display\n");
		return EXIT_FAILURE;
	}
	(void)argv;

	chid = ChannelCreate(0);
	if (chid == -1) {
		perror("ChannelCreate");
		return EXIT_FAILURE;
	}

	printf("The display is running as process_id %d.\n", getpid());
	printf("[status update :  initial startup]\n");
	fflush(stdout);

	for (;;) {
		rcvid = MsgReceive(chid, &message, sizeof(message), NULL);
		if (rcvid == -1) {
			perror("MsgReceive");
			continue;
		}
		if (rcvid == 0) {
			continue;
		}

		printStatus(&message);

		if (MsgReply(rcvid, EOK, NULL, 0) == -1) {
			perror("MsgReply");
		}

		if (message.exiting) {
			break;
		}
	}

	ChannelDestroy(chid);
	return EXIT_SUCCESS;
}
