#include <stdio.h>
// Used to call exit(0) and nothing else lol
#include <stdlib.h>

typedef enum direction {
	HALT,
	LEFT,
	RIGHT,
} direction;

typedef struct state {
	char write;
	direction dir;
	char next_state;
} state;

#define LETTER_TO_INDEX(a) (((a) & 31) - 1)
#define INDEX_TO_LETTER(a) ((a) + 65)
#define NUMBER_TO_INT(a) ((a) & 15)

#define STATES 6
#define SYMBOLS 2
#define CHARS_IN_MACHINE_IDENTIFIER STATES * SYMBOLS * 3 + (STATES - 1) + 2

int string_len(char* str) {int i = -1; while (str[++i]); return i;}

/// This turing machine simulator setup was written in a hurry like a year ago with no intent for it to be used beyond
/// double-checking my work. It made it into here though and I don't care to touch it.
void parse_turing_machine(char* input, state state_list[STATES][SYMBOLS]) {
	int i = 0;
	int state_index = 0;

	while (input[i] != '\0' && input[i] != '\n') {
		state_list[state_index][0].write = NUMBER_TO_INT(input[i]);
		state_list[state_index][1].write = NUMBER_TO_INT(input[i + 3]);

		state_list[state_index][0].dir = (input[++i] == 'R') ? RIGHT : LEFT;
		state_list[state_index][1].dir = (input[i + 3] == 'R') ? RIGHT : LEFT;

		state_list[state_index][0].dir = (input[i] == '-') ? HALT : state_list[state_index][0].dir;
		state_list[state_index][1].dir = (input[i + 3] == '-') ? HALT : state_list[state_index][1].dir;

		state_list[state_index][0].next_state = (LETTER_TO_INDEX(input[++i]));
		state_list[state_index][1].next_state = (LETTER_TO_INDEX(input[i + 3]));

		i += 5;
		++state_index;
	}
}

int find_halting_state(state state_list[STATES][SYMBOLS]) {
	for (int i = 0; i < STATES; i++) {
		if (state_list[i][0].dir == HALT) {
			return i;
		}
	}
}

direction direction_1 = HALT;
direction direction_2 = HALT;
state adder_state_1 = {0};
int adder_state_1_index = 0;
state adder_state_2 = {0};
int adder_state_2_index = 0;


struct Tloop {
	int tl_one;
	int tl_zero_0;
	int tl_zero_1;
};

struct Tloop toggle_loop;

/// This function determines the direction this machine is facing as well as the two states that add 2 to the unary counter.
///
/// The adder states are uniquely identifiable because they happen between the only two self-referential states going in opposite directions.
/// Example: AAAAAAABFFFFFFFF... - AB will be the adder states
///
/// They follow the pattern of read(0) -> Write 1 -> read(0) -> Write 1 -> Switch direction.
/// We'll define direction 1 to be the direction that the first adder state is moving, direction 2 is the opposite.
void find_two_adders_and_direction(state state_list[STATES][SYMBOLS]) {
	for (int i = 0; i < STATES; i++) {
		if (state_list[i][0].dir == HALT) {continue;}
		if (state_list[i][0].write == 1) {
			char next = state_list[i][0].next_state;
			if (state_list[i][1].next_state != i) {continue;}

			if (state_list[next][0].write != 1) {continue;}
			if (state_list[next][0].dir == state_list[i][0].dir
				|| state_list[next][0].dir == HALT)
				{continue;}

			// Nvm we gotta descend one level lower.

			char next_next = state_list[next][0].next_state;
			if (state_list[next][0].dir != state_list[next_next][1].dir
				|| state_list[next_next][1].next_state != next_next		// Realistically I think only this condition is necessary.
				|| state_list[next_next][0].dir == HALT)				// Others are there just in case tho c:
				{continue;}

			adder_state_1 = state_list[i][0];
			adder_state_1_index = i;
			adder_state_2 = state_list[next][0];
			adder_state_2_index = next;
			direction_1 = adder_state_1.dir;
			direction_2 = adder_state_2.dir;
			return;
		}
	}
	printf("No adder state found\n");
	printf("UNDECIDED\n");
	exit(0);
}

/// The toggle-loop is the loop the head enters once it's on the binary counter side.
///
/// When it encounters a 100, that's equivalent to a 1 in binary. It continues on past it.
/// When it encounters a 11, that's equivalent to a 0 in binary. It increments it and then reverses direction.
/// When it encounters an extra 0, this is the special subtraction step case. This leads to an eventual potential halting state.
void toggle_loop_identifier(state state_list[STATES][SYMBOLS], char adder_state_last) {
	toggle_loop.tl_one = state_list[adder_state_last][0].next_state;
	toggle_loop.tl_zero_0 = state_list[toggle_loop.tl_one][1].next_state;
	toggle_loop.tl_zero_1 = state_list[toggle_loop.tl_zero_0][0].next_state;

	printf("Toggle loop:\n    100: %c -> %c -> %c\n",
		INDEX_TO_LETTER(toggle_loop.tl_one),
		INDEX_TO_LETTER(toggle_loop.tl_zero_0),
		INDEX_TO_LETTER(toggle_loop.tl_zero_1)
	);
	printf("    11: %c -> %c -> %c\n",
		INDEX_TO_LETTER(toggle_loop.tl_one),
		INDEX_TO_LETTER(toggle_loop.tl_zero_0),
		INDEX_TO_LETTER(state_list[toggle_loop.tl_zero_0][1].next_state)
	);
	printf("    0: %c -> %c\n",
		INDEX_TO_LETTER(toggle_loop.tl_one),
		INDEX_TO_LETTER(state_list[toggle_loop.tl_one][0].next_state)
	);
}

struct Ploop {
	int pl_zero;
	int pl_one_0;
	int pl_one_1;
};

struct Ploop parity_loop;

/// This loop has two functions. It subtracts 3 from the unary counter if the last binary counter isn't full
/// If the binary counter is full, then instead it governs whether the machine halts or resets.
/// It depends entirely on where the critical state is in the loop
void parity_loop_identifier(state state_list[STATES][SYMBOLS], int halt_state) {
	char second_loop_element = state_list[toggle_loop.tl_one][0].next_state;
	char third_loop_element = state_list[second_loop_element][1].next_state;
	printf("PARITY LOOP: %c -> %c -> %c\n",
		INDEX_TO_LETTER(toggle_loop.tl_one),
		INDEX_TO_LETTER(second_loop_element),
		INDEX_TO_LETTER(third_loop_element)
	);
	parity_loop.pl_zero = toggle_loop.tl_one;
	parity_loop.pl_one_0 = second_loop_element;
	parity_loop.pl_one_1 = third_loop_element;

	if (second_loop_element == halt_state) {
		// 3k+1: [ ##]<0 -> HALT
		// 3k+2: [###]<0 -> [ ##]> -> ... -> [ ##]<0 -> HALT
		printf("This machine should halt at a = 3k + 1 and 3k + 2\n");
	}
	else if (third_loop_element == halt_state) {
		printf("This machine should halt at a = 3k\n");
	}
	else {
		printf("Cannot decide machine: Features no haltable transitions in the parity loop\n");
	}
}

/// How much memory is allocated to the turing machine tape
#define SPACE 4096
/// My simulator starts a turing machine in the middle of the allocated space so it's important to keep track of this position
#define HALFSPACE (SPACE / 2)

/// This simulator uses the fact that the mathematical rules only ever rely on b = 2^n - 1
/// So this struct encodes a singular configuration of A(a, 2^n - 1, c)
typedef struct config {
	int a;
	int n;
	int c;
} config;

config start_config;


/// This function checks to see if the tape is in the configuration A(a, 2^n - 1, 0)
/// @return 1 if the configuration is met, and 0 otherwise.
int check_configuration(state state_list[STATES][SYMBOLS], int biggest_index, int smallest_index, char* bitfield, int current_position, char current_state) {
	#define UNARY_SIDE 0
	#define BINARY_SIDE 1

	if (state_list[current_state][0].next_state != toggle_loop.tl_one) {
		return 0;
	}

	int current_config = UNARY_SIDE;
	int binary_step = 0;
	int n = 0;
	int a = 0;
	if (direction_1 == LEFT) {
		for (int i = smallest_index; i <= biggest_index; i++) {
			if (current_config == UNARY_SIDE) {
				if (bitfield[HALFSPACE + i] == 0) {
					if (i != current_position) {
						return 0;
					} else {
						current_config = BINARY_SIDE;
					}
				} else {
					a++;
				}
			} else {
				switch (binary_step) {
					case 0: {
						if (bitfield[HALFSPACE + i] != 1) {
							return 0;
						}
						n++;
					}
					break;
					default: {
						if (bitfield[HALFSPACE + i] != 0) {
							return 0;
						}
					}
					break;
				}
				binary_step = (binary_step + 1) % 3;
			}
		}
	} else {
		for (int i = biggest_index; i >= smallest_index; i--) {
			if (current_config == UNARY_SIDE) {
				if (bitfield[HALFSPACE + i] == 0) {
					if (i != current_position) {
						return 0;
					} else {
						current_config = BINARY_SIDE;
					}
				} else {
					a++;
				}
			} else {
				switch (binary_step) {
					case 0: {
						if (bitfield[HALFSPACE + i] != 1) {
							return 0;
						}
						n++;
					}
					break;
					default: {
						if (bitfield[HALFSPACE + i] != 0) {
							return 0;
						}
					}
					break;
				}
				binary_step = (binary_step + 1) % 3;
			}
		}
	}
	
	#undef UNARY_SIDE
	#undef BINARY_SIDE
	
	printf("START = A(%d, 2^%d - 1, 0)", a, n);

	start_config.a = a;
	start_config.n = n;
	start_config.c = 0;
	
	return 1;
}

/// This function simulates the machine until the tape is in the configuration A(a, 2^n - 1, 0)
void tm_simulate_findstartconfig(state state_list[STATES][SYMBOLS]) {
	int current_bit = 0;
	char bitfield[SPACE] = {0};
	int biggest_index = 0;
	int smallest_index = 0;

	char state_letter = 0;
	if (bitfield[0]) {printf("fail\n"); return;}

	for (int i = 0; i < 50000; i++) {
		char readbit = bitfield[HALFSPACE + current_bit];
		state current_state = state_list[state_letter][readbit];
		if (current_state.dir == HALT) {printf("HALT\n"); break;}
		bitfield[HALFSPACE + current_bit] = current_state.write;

		state_letter = current_state.next_state;
		current_bit += ((current_state.dir == RIGHT) ? 1 : -1);
		if (current_bit < smallest_index) {
			smallest_index = current_bit;
		}
		if (current_bit > biggest_index) {
			biggest_index = current_bit;
		}

		if (current_bit < -HALFSPACE) {printf("Out of space, number of steps ran: %d\n", i); break;}
		if (i > 3 && check_configuration(state_list, biggest_index, smallest_index, bitfield, current_bit, state_letter)) {
			printf(" at step %d\n", i + 1);
			return;
		}
	}
}

/// The tape is set up so that the turing machine is entering its reset state.
/// We add 50 binary digits to start so that we can later on detect the change in the number of binary digits caused by a reset state
/// (the 50th binary digit is the one that the head starts on)
///
/// 50 isn't really necessary, but it added a decent buffer in the case there were any very unusual machines with wacky reset states.
///
/// Didn't realize at the time the code was written, but mod 1 and mod 2 should have basically the same results with just 1 final bit of difference.
void resetconfig_simulation_tape_setup(state state_list[STATES][SYMBOLS], int mod3_remainder, char bitfield[SPACE]) {
	if (direction_1 == LEFT) {
		for (int i = mod3_remainder; i >= 0; i--) {
			bitfield[HALFSPACE - (i + 1)] = 1;
		}
		for (int i = 1; i < 50; i++) {
			bitfield[HALFSPACE + (i * 3)] = 1;
		}
	} else {
		for (int i = mod3_remainder; i >= 0; i--) {
			bitfield[HALFSPACE + (i + 1)] = 1;
		}
		for (int i = 1; i < 50; i++) {
			bitfield[HALFSPACE - (i * 3)] = 1;
		}
	}
}

int check_configuration_reset(state state_list[STATES][SYMBOLS], int biggest_index, int smallest_index, char* bitfield, int current_position, char current_state, config* out) {
	#define UNARY_SIDE 0
	#define BINARY_SIDE 1

	if (state_list[current_state][0].next_state != toggle_loop.tl_one) {
		return 0;
	}

	int current_config = UNARY_SIDE;
	int binary_step = 0;
	int n = 0;
	int a = 0;
	int c = 0;
	int found = 0;
	int max = (biggest_index > 148) ? biggest_index : 148;
	int min = (smallest_index < -148) ? smallest_index : -148;

	for (
		int i = (direction_1 == LEFT) ? smallest_index : biggest_index;
		(direction_1 == LEFT) ? (i <= max) : (i >= min);
		(direction_1 == LEFT) ? (i += 1) : (i -= 1)
	) {
		if (current_config == UNARY_SIDE) {
			if (bitfield[HALFSPACE + i] == 0) {
				if (i != current_position) {
					return 0;
				} else {
					if (a < 3) {return 0;}
					current_config = BINARY_SIDE;
				}
			} else {
				a++;
			}
		} else {
			switch (binary_step) {
				case 0: {
					if (bitfield[HALFSPACE + i] != 1) {
						if (found) {
							return 0;
						}
						found = 1;
						binary_step = 2;
					}
					if (found) {
						c++;
					} else {
						n++;
					}
				}
				break;
				default: {
					if (bitfield[HALFSPACE + i] != 0) {
						return 0;
					}
				}
				break;
			}
			binary_step = (binary_step + 1) % 3;
		}
	}

	#undef UNARY_SIDE
	#undef BINARY_SIDE

	out->a = a;
	out->n = n;
	out->c = c;

	return 1;
}

config tm_simulate_findresetconfig(state state_list[STATES][SYMBOLS], int mod3_remainder) {
	int current_bit = 0;
	char bitfield[SPACE] = {0};
	int biggest_index = 0;
	int smallest_index = 0;
	config final_config = {0};

	char state_letter = parity_loop.pl_zero;

	resetconfig_simulation_tape_setup(state_list, mod3_remainder, bitfield);
	

	for (int i = 0; i < 50000; i++) {
		char readbit = bitfield[HALFSPACE + current_bit];
		state current_state = state_list[state_letter][readbit];
		if (current_state.dir == HALT) {printf("HALT\n"); break;}
		bitfield[HALFSPACE + current_bit] = current_state.write;

		state_letter = current_state.next_state;
		current_bit += ((current_state.dir == RIGHT) ? 1 : -1);
		if (current_bit < smallest_index) {
			smallest_index = current_bit;
		}
		if (current_bit > biggest_index) {
			biggest_index = current_bit;
		}

		if (current_bit < -HALFSPACE) {printf("Out of space, number of steps ran: %d\n", i); break;}
		if (i > 3 && check_configuration_reset(state_list, biggest_index, smallest_index, bitfield, current_bit, state_letter, &final_config)) {
			return final_config;
		}
	}
}

/// The starting configuration is defined as the first step where the head is between the unary and binary counters,
/// the head is moving into the binary counter, and c = 0 and b = 2^n - 1.
/// 
/// We do the boring way of just simulating until it reaches that point.
void find_start_configuration(state state_list[STATES][SYMBOLS]) {
	tm_simulate_findstartconfig(state_list);
}

config resetvalue_1;
config resetvalue_2;

#define HALTERNON3K 1
#define HALTER3K 0

int find_reset_configurations(state state_list[STATES][SYMBOLS], int halt_state) {
	if (parity_loop.pl_one_0 == halt_state) {
		config zero = tm_simulate_findresetconfig(state_list, 0);
		// The simulator, when checking for start positions, added 50 to account for any anomalous behavior and behavior at large values.
		// To get the starting c config value then, we offset by 50 to get the amount it changed.
		printf("A(3k, 2^n - 1, 0) -> A(%d, 2^%d - 1, n + 2k + %d)\n", zero.a, zero.n, zero.c - 50);
		printf("A(3k + 1, 2^n - 1, 0) -> HALT\n");
		printf("A(3k + 2, 2^n - 1, 0) -> HALT\n");
		resetvalue_1 = zero;
		resetvalue_1.c -= 50;
		return HALTERNON3K;
	} else {
		printf("A(3k, 2^n - 1, 0) -> HALT\n");
		config one = tm_simulate_findresetconfig(state_list, 1);
		printf("A(3k + 1, 2^n - 1, 0) -> A(%d, 2^%d - 1, n + 2k + %d)\n", one.a, one.n, one.c - 50);
		config two = tm_simulate_findresetconfig(state_list, 2);
		printf("A(3k + 2, 2^n - 1, 0) -> A(%d, 2^%d - 1, n + 2k + %d)\n", two.a, two.n, two.c - 50);
		resetvalue_1 = one;
		resetvalue_1.c -= 50;
		resetvalue_2 = two;
		resetvalue_2.c -= 50;
		return HALTER3K;
	}
}

config found_configurations[100] = {0};

/// The most boring possible way to write a powmod function.
/// I was too scared to write a more efficient version.
int powmod(int base, int exp, int modulus) {
	int value = 1;
	while (exp > 0) {
		value *= base;
		value = value % modulus;
		exp--;
	}
	return value;
}

/// = 3^15 * 4
/// The 4 is necessary to determine evenness, which I think influences the outcome of the power of 2 step.
int big_modulus = 57395628;
const int modulus_reduction = 3;

// return 0 if it can't reduce any further. 1 if it's good to go
int reduce_modulus() {
	if (big_modulus % modulus_reduction != 0) {
		printf("%s", "\nIndeterminant\n");
		return 0;
	} else {
		big_modulus /= modulus_reduction; // You have to reduce the modulus each time or the math breaks.
		return 1;
	}
}

void evaluate_rules(int halter_type) {
	found_configurations[0] = start_config;

	big_modulus = 57395628;

	printf("\n---------- RULE EVALUATION ----------\n");
	printf("START = A(%d, 2^%d - 1, %d)\n", start_config.a, start_config.n, start_config.c);

	for (int i = 0; i < 99; i++) {
		config next_config = {found_configurations[i].a, found_configurations[i].n, found_configurations[i].c};
		if (next_config.a % 3 == 0) {
			if (halter_type == HALTER3K) {
				printf(" -> HALT\n");
				return;
			}
			printf("A(%d, 2^%d - 1, %d)", found_configurations[i].a, found_configurations[i].n, found_configurations[i].c);
			next_config.c = 2 * (next_config.a / 3) + resetvalue_1.c + next_config.n;
			
			if (!reduce_modulus()) return;
			
			next_config.c = next_config.c  % big_modulus;
			next_config.a = resetvalue_1.a % big_modulus;
			next_config.n = resetvalue_1.n % big_modulus;

			printf(" -> A(%d, 2^%d - 1, %d)", next_config.a, next_config.n, next_config.c);
		} else {
			if (halter_type == HALTERNON3K) {
				printf(" -> HALT\n");
				return;
			}
			printf("A(%d, 2^%d - 1, %d)", found_configurations[i].a, found_configurations[i].n, found_configurations[i].c);
			config resetvalue;
			if (next_config.a % 3 == 1) {
				next_config.c = 2 * ((next_config.a - 1) / 3) + resetvalue_1.c + next_config.n;
				resetvalue = resetvalue_1;
			} else {
				next_config.c = 2 * ((next_config.a - 2) / 3) + resetvalue_2.c + next_config.n;
				resetvalue = resetvalue_2;
			}
			
			if (!reduce_modulus()) return;
			
			next_config.c = next_config.c % big_modulus;
			next_config.a = resetvalue.a  % big_modulus;
			next_config.n = resetvalue.n  % big_modulus;

			printf(" -> A(%d, 2^%d - 1, %d)", next_config.a, next_config.n, next_config.c);
		}

		// Computes: a + 2^n (4(4^c - 1)/3) - 3c
		next_config.a = next_config.a + ((powmod(2, next_config.n, big_modulus)) * (4*((powmod(4, next_config.c, big_modulus)) - 1)/3)) - 3*(next_config.c);

		// I do it this way because c handles moduli with negative numbers weirdly. I don't trust it.
		while (next_config.a < 0) {next_config.a += big_modulus;}
		next_config.n = next_config.n + 2*(next_config.c);
		next_config.c = 0;
		
		if (!reduce_modulus()) return;

		next_config.a = next_config.a % big_modulus;
		next_config.n = next_config.n % big_modulus;

		printf(" -> A(%d, 2^%d - 1, %d)    (mod %d)\n", next_config.a, next_config.n, next_config.c, big_modulus);
		found_configurations[i + 1] = next_config;
	}
	printf("Indeterminant\n");
}

void decide_machine(state state_list[STATES][SYMBOLS]) {
	int halt_state = find_halting_state(state_list);
	printf("Critical state = %c\n", INDEX_TO_LETTER(halt_state));

	find_two_adders_and_direction(state_list);
	printf("Direction: %s\n", (direction_1 == RIGHT) ? "RIGHT" : "LEFT");
	char adder_state_last = state_list[adder_state_2_index][0].next_state;
	printf("Adder states: %c -> %c -> %c\n", 
		INDEX_TO_LETTER(adder_state_1_index),
		INDEX_TO_LETTER(adder_state_2_index),
		INDEX_TO_LETTER(adder_state_last)
	);
	printf("Unary Escape: loop(%c) -> %c\n",
		INDEX_TO_LETTER(adder_state_last),
		INDEX_TO_LETTER(state_list[adder_state_last][0].next_state)
	);
	toggle_loop_identifier(state_list, adder_state_last);
	parity_loop_identifier(state_list, halt_state);
	printf("\n---------- MATH RULES ----------\n");
	find_start_configuration(state_list);
	int resetconfigs = find_reset_configurations(state_list, halt_state);
	printf("A(a, 2^n - 1, c) -> A(a + 2^n (4(4^c - 1)/3) - 3c, 2^{n+2c} - 1, 0)\n");

	evaluate_rules(resetconfigs);
}

/// All this function does is parse the machine(s) and then call the further functions for analysis.
int main(int argc, char* argv[]) {
	state state_list[STATES][SYMBOLS] = {0};
	int len = CHARS_IN_MACHINE_IDENTIFIER;
	char machine[CHARS_IN_MACHINE_IDENTIFIER + 1] = {0};

	FILE* in = fopen("input_file.txt", "r");

	while (fgets(machine, len, in)) {
		machine[len] = '\0';
		printf("Reading machine: %s\n", machine);
	
		parse_turing_machine(machine, state_list);
	
		decide_machine(state_list);
		printf("\n---------------------------------------------------------\n");
	}

	fclose(in);
	return 0;
}