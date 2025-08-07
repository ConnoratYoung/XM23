#pragma once
#ifndef LOADER_H_
#define LOADER_H_

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "memory.h"

#define MAX_LEN 72
#define BUFFER_LEN 72
#define DATA_LOCATION 8
#define _CRT_SECURE_NO_WARNINGS
#pragma warning(disable : 4996) //disable sscanf_s warning

unsigned char buffer[MAX_LEN];
void Switch(char type, unsigned int len, unsigned short start_addr);
unsigned short get_addr(unsigned char buffer[]);
void send_data(unsigned char buffer[], unsigned short addr, int i);
void mem_write(unsigned short addr, unsigned short val);
unsigned char mem_read(unsigned short addr);
void check_sum(unsigned char buffer[], unsigned int len);
unsigned int sum_add(unsigned int add);
void data_loop(unsigned int len, unsigned char buffer[], unsigned short addr);
void header_loop(unsigned int len, unsigned char buffer[], unsigned short addr);
void loader();

#endif // !1