#pragma once
#include "emulator.h"

void bus(short MAR, short* MDR, char r_w, char w_b) {
	switch (r_w) {
	case WRITE:
		switch (w_b) {
		case WORD:
			memory.word_mem[MAR >> 1] = *MDR;
			break;
		case BYTE:
			memory.byte_mem[MAR] = *MDR;
		}
		break;
	case READ:
		switch (w_b) {
		case WORD:
			*MDR = memory.word_mem[MAR >> 1];
			break;
		case BYTE:
			*MDR = memory.byte_mem[MAR];
			break;
		}
		break;
	}
}