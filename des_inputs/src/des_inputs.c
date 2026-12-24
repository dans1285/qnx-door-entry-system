/*
 * des_inputs.c
 *
 * Reads door, scan, scale, and guard events from the keyboard and sends
 * each one to des_controller. The controller process id is the first argument.
 * ls, rs, and ws include the integer in the same message. There is no extra
 * controller state whose only job is to read that integer.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/neutrino.h>
#include <sys/netmgr.h>

#include "des.h"

#define SERVER_CHID 1

static void printPrompt(void) {
	printf("Enter the event type (ls= left scan, rs= right scan, ws= weight scale, "
			"lo =left open, ro=right open, lc = left closed, rc = right closed , "
			"gru = guard right unlock, grl = guard right lock, gll=guard left lock, "
			"glu = guard left unlock)\n");
	fflush(stdout);
}

static int readLine(char *text, int textSize) {
	if (fgets(text, textSize, stdin) == NULL) {
		return -1;
	}
	text[strcspn(text, "\r\n")] = '\0';
	return 0;
}

static int eventFor(const char *word) {
	int index;

	for (index = 0; index < NUM_INPUTS; index++) {
		if (strcmp(word, inMessage[index]) == 0) {
			return index;
		}
	}
	return -1;
}

int main(int argc, char *argv[]) {
	int controllerPid;
	int coid;
	char line[64];
	Person message;
	int event;

	if (argc != 2) {
		printf("Usage: ./des_inputs <controller-pid>\n");
		return EXIT_FAILURE;
	}

	controllerPid = atoi(argv[1]);
	coid = ConnectAttach(ND_LOCAL_NODE, controllerPid, SERVER_CHID, _NTO_SIDE_CHANNEL, 0);
	if (coid == -1) {
		perror("ConnectAttach");
		return EXIT_FAILURE;
	}

	for (;;) {
		printPrompt();
		if (readLine(line, sizeof(line)) == -1) {
			break;
		}
		if (line[0] == '\0') {
			continue;
		}

		memset(&message, 0, sizeof(message));
		event = eventFor(line);
		message.input = event;

		if (event == LEFT_SCAN || event == RIGHT_SCAN) {
			printf("Enter the person_id\n");
			fflush(stdout);
			if (readLine(line, sizeof(line)) == -1) {
				break;
			}
			message.personId = atoi(line);
		} else if (event == WEIGHT_SCALE) {
			printf("Enter the weight\n");
			fflush(stdout);
			if (readLine(line, sizeof(line)) == -1) {
				break;
			}
			message.weight = atoi(line);
		}

		if (MsgSend(coid, &message, sizeof(message), NULL, 0) == -1) {
			perror("MsgSend");
			break;
		}

		if (event == EXIT) {
			break;
		}
	}

	ConnectDetach(coid);
	return EXIT_SUCCESS;
}
