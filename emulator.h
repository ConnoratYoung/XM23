#pragma once
#ifndef EMULATOR_H_
#define EMULATOR_H_

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "loader.h"
#include "memory.h"
#include "cache.h"

extern union mem memory;
unsigned short IR;
unsigned int clock;
unsigned int cache_mode;

#define PC regfile[0][7].word
#define SP regfile[0][6].word
#define LR regfile[0][5].word
#define DST(x) (x & 0x07)
#define SRC(x) ((x >> 3) & 0x07)
#define WB(x) ((x >> 6) & 0x01)
#define RC(x) ((x >> 7) & 0x01)
#define INC(x) ((x >> 7) & 0x01)
#define DEC(x) ((x >> 8) & 0x01)
#define PRPO(x) ((x >> 9) & 0x01)
#define IDPP(x) ((x >> 7) & 0x07); //gives prpo, dec, and inc
#define B(x) ((x >> 3) & 0xFF) 
//#define OFFSET_LDRSTR(x) ((x >> 7) & 0x7F)
#define OFFSET_LDRSTR(x) ((x & (1 << 7)) ? -(~x >> 7 & 0x007F) - 2 : (x >> 7 & 0x007F))
//#define OFFSET_BRANCH(x) (x & 0x1FF)
#define OFFSET_BRANCH(x) ((x & (1 << 9)) ? -(~x & 0x01FF) - 1 : (x & 0x01FF))
//#define BL_BRANCH(x) (x & 0xFFF)
#define BL_BRANCH(x) ((x & (1 << 12)) ? -(~x & 0x1FFF) - 2 : (x & 0x1FFF))
#define MNEMONIC(x) ((x & 0x1C00) >> 10)
#define B15(x) (((x)>>15) & 0x01)
#define B7(x) (((x)>>7) & 0x01)
#define ILL_INST 0
#define ILL_ADDR 1
#define PRIO 2
#define IGNORE 0
#define DO 1
#define ELSE 2

typedef union word_byte {
	unsigned short word;
	unsigned char byte[2];
} word_byte;

union word_byte regfile[2][8];

typedef struct LDandST {
	unsigned dst : 3;
	unsigned src : 3;
	unsigned wb : 1;
	unsigned inc : 1;
	unsigned dec : 1;
	unsigned prpo : 1;
	unsigned idpp : 3;
};

typedef struct LDRandSTR {
	unsigned dst : 3;
	unsigned src : 3;
	unsigned wb : 1;
	unsigned offset : 7;
};

typedef struct MOVE {
	unsigned dst : 3;
	unsigned b : 8;
};

typedef struct PSW {
	unsigned short c : 1;
	unsigned short z : 1;
	unsigned short n : 1;
	unsigned short slp : 1;
	unsigned short v : 1;
	unsigned short current : 3;
	unsigned short faulting : 1;
	unsigned short reserved : 4;
	unsigned short previous : 3;
};

typedef struct CEX {
	int true_count;
	int false_count;
	unsigned char condition;
} CEX;

char debugger();
void cpu(int mode, int write_mode);
void fetch(int mode, int write_mode);
void decode();
void execute();
void BL(unsigned short inst);
void BEQ_BRA(unsigned short inst);
void ADD_BIS(unsigned short inst);
void MOV_CLRCC(unsigned short inst);
void SRA_SXT(unsigned short dst);
void LD_ST(unsigned short inst);
void MOVE(unsigned short inst);
void LDR_STR(unsigned short inst);
void ARITH_FUNC(unsigned short dstval, unsigned short srcval, unsigned int dst, unsigned int src, unsigned short wb);
void BRANCH_FUNC(unsigned short inst, unsigned short offset);
void LOAD_FUNC(unsigned char dst, unsigned char src, unsigned int wb, unsigned int inc,
	unsigned int dec, unsigned int prpo, unsigned int idpp);
void STORE_FUNC(unsigned char dst, unsigned char src, unsigned int wb, unsigned int inc,
	unsigned int dec, unsigned int prpo, unsigned int idpp);
void MOVE_FUNC(unsigned char dst, unsigned short b, int move_type);
void LDR_FUNC(unsigned char dst, unsigned char src, unsigned int wb, unsigned short offset);
void STR_FUNC(unsigned char dst, unsigned char src, unsigned int wb, unsigned short offset);
void update_psw(unsigned short src, unsigned short dst, unsigned short res, unsigned short wb);
void SET_CLR();
void CEX_FUNC();
void fault(int type);
unsigned short psw_to_word();
void word_to_psw(unsigned short word);
int CEX_check();
unsigned short cex_to_word();
void word_to_cex(unsigned short word);

#endif // !1