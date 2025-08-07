#pragma once
#ifndef MEMORY_H_
#define MEMORY_H_

#include <stdio.h>
#include <string.h>
#include <stdlib.h>


#define MEM_SIZE 1 << 16
#define READ 0
#define WRITE 1
#define WORD 0
#define BYTE 1
#define REG 0

typedef union mem {
	unsigned short word_mem[MEM_SIZE << 1];
	unsigned char byte_mem[MEM_SIZE];
} mem;

union mem memory;

unsigned short MAR;
unsigned short MDR;
char r_w;
char w_b;

void bus(short MAR, short* MDR, char r_w, char w_b);


#endif // !MEMORY_H_