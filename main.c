#pragma once
#include "emulator.h"

union word_byte regfile[2][8] = { {0,0,0,0,0,0,0,0}, {0,1,2,4,8,16,32,-1} };
extern struct PSW psw;
int cache_mode = 0; int wrth = 0;


void main() {
	char command;
	unsigned short lower, upper, brkPt = 0;

	while (1) {
		printf("P: Change PC\nR: Print Registers\nW: Print PSW\nB: Set Break Point\nL: Load File\n"); // enter next command
		printf("M: Print Memory (Lowerbound - Upperbound)\nC: Cache\nN: Step to Next\nG: Go\nS: Stop \n");
		printf("C: Print Cache\n");
		printf("Select Cache Mode ASC[A] DIR[D]\nT: Enable/Disable Cache Write Through\n");
		printf("Command -> ");
		scanf("%c", &command);
		getchar();

		switch (command) {
		case 'G':
			while (PC != brkPt) {
				cpu(cache_mode, wrth);
			}
			printf("PC: %04x	CPU Clock: %d\n", PC, clock);
			break;
		case 'N': //change this for both modes
			cpu(cache_mode, wrth);
			printf("PC: %04x	CPU Clock: %d\n", PC, clock);
			break;
		case 'P':
			printf("New PC -> ");
			scanf("%04x", &PC); getchar();
			printf("New PC: %04x\n", PC);
			break;
		case 'R':
			for (int i = 0; i <= 7; i++) {
				printf("R%d: %04X\n", i, regfile[0][i].word);
			}
			break;
		case 'W':
			printf("Z: %d\nC: %d\nN: %d\nV: %d\n", psw.z, psw.c, psw.n, psw.v);
			break;
		case 'B':
			printf("Break Point -> ");
			scanf("%4hx", &brkPt); getchar();
			printf("Break Point: %04x\n", brkPt);
			break;
		case 'L':
			loader();
			break;
		case 'M':
			printf("Lowerbound -> ");
			scanf("%4hx", &lower);
			printf("Upperbound -> ");
			scanf("%4hx", &upper); getchar();
			while (lower <= upper) {
				printf("%04X: ", lower);
				printf("%02X ", memory.byte_mem[lower]);
				lower++;
			}
				printf("\n");
				break;
		case 'C':
			print_cache();
			break;
		case 'A':
			cache_mode = 0;
			break;
		case 'D':
			cache_mode = 1;
			break;
		case 'T':
			if (wrth == 0) {
				wrth = 1;
				printf("Cache Write Through Enabled\n");
			}
			else {
				wrth = 0;
				printf("Cache Write Through Disabled\n");
			}
			break;
		case 'S':
			break;
		}
	}

	getchar();
	return 0;
}
