/*
 * des.h
 *
 * Single header for the door entry system: enums for states, inputs,
 * and outputs, plus the message text for each one.
 *
 * Included by one source file in each program, so the message arrays
 * are defined here.
 */

#ifndef DES_H_
#define DES_H_

#define NUM_STATES 9
typedef enum
{
	START_STATE = 0,
	IDLE_STATE = 1,
	SCAN_STATE = 2,
	DOOR_UNLOCK_STATE = 3,
	DOOR_OPEN_STATE = 4,
	WEIGH_STATE = 5,
	DOOR_CLOSE_STATE = 6,
	DOOR_LOCK_STATE = 7,
	EXIT_STATE = 8
} State;

#define NUM_INPUTS 12
typedef enum
{
	LEFT_SCAN = 0,
	RIGHT_SCAN = 1,
	WEIGHT_SCALE = 2,
	LEFT_OPEN = 3,
	RIGHT_OPEN = 4,
	LEFT_CLOSE = 5,
	RIGHT_CLOSE = 6,
	GUARD_LEFT_UNLOCK = 7,
	GUARD_LEFT_LOCK = 8,
	GUARD_RIGHT_UNLOCK = 9,
	GUARD_RIGHT_LOCK = 10,
	EXIT = 11
} Input;

#define NUM_OUTPUTS 12
typedef enum
{
	LEFT_SCAN_MSG = 0,
	RIGHT_SCAN_MSG = 1,
	LEFT_UNLOCK_MSG = 2,
	RIGHT_UNLOCK_MSG = 3,
	LEFT_OPEN_MSG = 4,
	RIGHT_OPEN_MSG = 5,
	WEIGHT_MSG = 6,
	LEFT_CLOSE_MSG = 7,
	RIGHT_CLOSE_MSG = 8,
	LEFT_LOCK_MSG = 9,
	RIGHT_LOCK_MSG = 10,
	EXIT_MSG = 11
} Output;

const char *outMessage[NUM_OUTPUTS] = {
	"Left Scan - ID#: %d",
	"Right Scan - ID#: %d",
	"Left door unlocked by Guard",
	"Right door unlocked by Guard",
	"Left door opened",
	"Right door opened",
	"Person weighed: %d",
	"Left door closed",
	"Right door closed",
	"Left door locked by Guard",
	"Right door locked by Guard",
	"Exiting"};

const char *inMessage[NUM_INPUTS] = {
	"ls",
	"rs",
	"ws",
	"lo",
	"ro",
	"lc",
	"rc",
	"glu",
	"gll",
	"gru",
	"grl",
	"exit"};

const char *stateName[NUM_STATES] = {
	"Start",
	"Idle",
	"Scan",
	"Door Unlocked",
	"Door Open",
	"Weighed",
	"Door Closed",
	"Door Locked",
	"Exit"};

/*
 * One message object.
 * des_inputs fills input, personId, and weight.
 * des_controller fills output, personId, weight, and exiting for des_display.
 */
typedef struct {
	int input;
	int output;
	int personId;
	int weight;
	int exiting;
} Person;

/* Persistent data kept by the controller while a person is in the lock. */
typedef struct {
	int id;
	int weight;
} person_t;

#endif /* DES_H_ */
