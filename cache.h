#pragma once
#ifndef CACHE_H
#define CACHE_H

#pragma warning(disable : 4996) //disable sscanf_s warning

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define CACHE 32 //32
#define DIR_LOC(x) x & 0x000F
#define ASC 0
#define DIR 1
#define OLD 31 //31

typedef struct cache_line {
	unsigned short addr;
	unsigned short data;
	unsigned int age;
	unsigned int DB;
} cache_line;

//functions
void cache_func(int mode, int write_mode, unsigned short addr, unsigned short inst);
cache_line* create_line(unsigned short addr, unsigned short inst);
void print_cache();
void new_line(int mode, int write_mode, unsigned short addr, unsigned short inst);
unsigned int search_cache(unsigned short addr, unsigned int mode);
void age();

#endif