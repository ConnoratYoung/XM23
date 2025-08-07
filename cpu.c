#pragma once
#include "emulator.h"

union word_byte dst, src, res;
extern struct PSW psw; 
struct CEX cex;
unsigned short vector[16]= {0xFFC0, 0xFFC4, 0xFFC8, 0xFFCC, 0xFFD0, 0xFFD4, 0xFFD8, 0xFFDC,
	0xFFE0, 0xFFE4, 0xFFE8, 0xFFEC, 0xFFF0, 0xFFF4, 0xFFF8, 0xFFFC};

void cpu(int mode, int write_mode) {
	fetch(mode, write_mode);
	if (CEX_check()) {
		//printf("TC: %d\nFC: %d\n", cex.true_count, cex.false_count);
		decode();
		execute();
	}

	if (PC == vector[8]) {
		printf("Illegal Instruction\n");
		PC = LR;
	}
	else if (PC == vector[9]) {
		printf("Illegal Address\n");
		PC = LR;
	}
	else if (PC == vector[10]) {
		printf("Priority Fault\n");
		PC = LR;
	}
	else if (PC == vector[11]) {
		printf("Double Fault\n");
		PC = LR;
	}

	if (PC == 0xFFFF) {
		word_to_cex(memory.word_mem[SP]);
		SP = SP + 2;
		word_to_psw(memory.word_mem[SP]);
		SP = SP + 2;
		LR = memory.word_mem[SP];
		SP = SP + 2;
		PC = memory.word_mem[SP];
	}
	PC = PC + 2; //Inc PC to read fetch next instruction/data
	return 0;
}

void fetch(int mode, int write_mode) {
	//call bus
	bus(PC, &IR, READ, WORD);
	if (PC & 0x0001) {
		fault(ILL_ADDR);
	}
	cache_func(mode, write_mode, PC, IR);
	clock++;
	return 0;
}

void decode() {
	unsigned short opcode = (IR >> 13) & 0x3F; //shift and mask to read 3-msb
	unsigned short operand = IR & 0x1FF; 

	switch (opcode) {
	case 0x00:
		//printf("BL\n");
		BL(operand);
		break;
	case 0x01:
		//printf("BEQ-BRA\n");
		BEQ_BRA(operand);
		break;
	case 0x02:
		if (MNEMONIC(IR) == 6 || MNEMONIC(IR) == 7) {
			LD_ST(operand);
		} else if(MNEMONIC(IR) == 0 || MNEMONIC(IR) == 1 || MNEMONIC(IR) == 2) {
			//printf("ADD to BIS\n");
			ADD_BIS(operand);
		}
		else if (MNEMONIC(IR) == 4) {
			CEX_FUNC();
		}
		else {
			//printf("MOV to CLRCC\n");
			MOV_CLRCC(operand);
		}
		break;
	case 0x03:
		MOVE(operand);
		break;
	case 0x04:
		LDR_STR(IR);
		break;
	case 0x05:
		LDR_STR(IR);
		break;
	case 0x06:
		LDR_STR(IR);
		break;
	case 0x07:
		LDR_STR(IR);
		break;
	default:
		fault(ILL_INST);
		break;
	}
	clock++;
	return 0;
}

void execute() {
	clock++;
}

//test
void BL(unsigned short inst) {
	unsigned short offset_bl, current_pc, branch_pc, signBit;
	current_pc = PC + 2;

	offset_bl = BL_BRANCH(IR);
	//signBit = (IR >> 12) & 1;
	//printf("Offset: %04x\nCurrent PC: %04x\n", offset_bl, current_pc);

	LR = PC;
	//do branch
	PC = PC + offset_bl * 2;
	return 0;
}

//working
void BEQ_BRA(unsigned short inst) {
	unsigned short current_pc, signBit, offset;

	offset = OFFSET_BRANCH(IR);
	signBit = (IR >> 9) & 1; //dont need
	BRANCH_FUNC(inst, offset);
	return 0;
}

//working
void ADD_BIS(unsigned short inst) {
	int wb;
	dst = regfile[0][DST(inst)]; //-> value at dst location
	src = regfile[RC(inst)][SRC(inst)]; //-> value at source location
	
	if (WB(inst) == BYTE) {
		wb = 1; //not needed
		ARITH_FUNC(dst.byte[0], src.byte[0], DST(inst), SRC(inst), wb);
	} else {
		wb = 0; //not needed
		ARITH_FUNC(dst.word, src.word, DST(inst), SRC(inst), wb);
	}

	//printf("Source: %02x\nDestination: %02x\n", DST(inst), SRC(inst)); //not needed

	return 0;
}

//working
void MOV_CLRCC(unsigned short inst) {
	unsigned short opcode = (IR >> 7) & 0x07; unsigned short dst, src, res, srcval;
	dst = DST(inst);
	src = SRC(inst);

	switch (opcode) {
	case 0x00:
		//MOV
		if (WB(inst) == 0) {
			regfile[0][dst].word = regfile[0][src].word;
		} else {
			regfile[0][dst].byte[0] = regfile[0][src].byte[0];
		}
		break;
	case 0x01:
		//SWAP
		srcval = regfile[0][src].word;
		regfile[0][src].word = regfile[0][dst].word;
		regfile[0][dst].word = srcval;
		break;
	case 0x02:
		//SRA to SXT
		SRA_SXT(dst);
		break;
	case 0x03:
		//SETPRI to CLRCC
		SET_CLR();
		break;
	default:
		break;
	}
}

//finish testing
void SRA_SXT(unsigned short dst) {
	unsigned short opcode = (IR >> 3) & 0x07;
	union word_byte res; unsigned char tmp; //for swpb

	switch (opcode) {
	case 0:
		if (WB(IR) == WORD) {
			regfile[0][dst].word >>= 1;
		} else {
			regfile[0][dst].byte[0] >>=1;
		}
		break;
	case 1:
		if (WB(IR) == WORD) {
			regfile[0][dst].word >>= 1;
			regfile[0][dst].word |= (psw.c << 15);
		}
		else {
			regfile[0][dst].byte[0] >>= 1;
			regfile[0][dst].byte[0] |= (psw.c << 7);
		}
		break;
	case 2:
		if (WB(IR) == WORD) {
			res.word = ~regfile[0][dst].word;
		} else {
			res.byte[0] = ~regfile[0][dst].byte[0];
		}
		regfile[0][dst].word = res.word;
		break;
	case 3: //working
		tmp = regfile[0][dst].byte[0];
		regfile[0][dst].byte[0] = regfile[0][dst].byte[1];
		regfile[0][dst].byte[1] = tmp;
		break;
	case 4:
		res.word = regfile[0][dst].word;
		if ((regfile[0][dst].word >> 7) & 1 == 0) {
			res.byte[1] = 0x00;
		}
		else {
			res.byte[1] = 0xFF;
		}
		regfile[0][dst].word = res.word;
		break;
	}
}

void SET_CLR() {
	unsigned short opcode = (IR >> 4) & 0x07;
	unsigned short PR, SA, BITS;
	unsigned short pswWord = psw_to_word();

	switch (opcode) {
	case 0x00:
		//SETPRI
		PR = DST(IR);
		printf("PRIO = %x\nCURRENT = %x\n", PR, psw.current);
		if (psw.current >= PR) {
			fault(PRIO);
		}
		else {
			psw.previous = psw.current;
			psw.current = PR;
		}
		break;
	case 0x01:
		//SVC (trap)
		SA = (IR & 0x0F);
		printf("SA = %04x\n", SA);
		memory.word_mem[SP] = PC;
		SP = SP - 2;
		memory.word_mem[SP] = LR;
		SP = SP - 2;
		memory.word_mem[SP] = psw_to_word(); //psw to word func required 
		SP = SP - 2;
		memory.word_mem[SP] = cex_to_word();
		PC = vector[SA]; 
		printf("trap\n");
		//return
		LR = 0xFFFF;
		break;
	case 0x02:
		//SETCC
		//printf("SETCC\n");
		word_to_psw(pswWord |= (IR & 0x1F));
		break;
	case 0x03: //accounts for high V
		//printf("SETCC\n");
		word_to_psw(pswWord |= (IR & 0x1F));
		break;
	case 0x04:
		//CLRCC
		//printf("CLRCC\n");
		word_to_psw(pswWord &= ~(IR & 0x1F));
		break;
	case 0x05: //accounts for high V
		//printf("CLRCC\n");
		word_to_psw(pswWord &= ~(IR & 0x1F));
		break;
	}
}

//working
void LD_ST(unsigned short inst) {
	struct LDandST ld_st;

	ld_st.dst = DST(inst);
	ld_st.src = SRC(inst);
	if (WB(inst) == BYTE) {
		ld_st.wb = 1;
	} else {
		ld_st.wb = 0;
	}

	ld_st.idpp = IDPP(inst);

	ld_st.inc = INC(inst); //not needed
	ld_st.dec = DEC(inst); //not needed
	ld_st.prpo = PRPO(inst); //not needed


	if (MNEMONIC(IR) == 6) {
		LOAD_FUNC(ld_st.dst, ld_st.src, ld_st.wb, ld_st.inc, ld_st.dec, ld_st.prpo, ld_st.idpp);
	}
	else if (MNEMONIC(IR) == 7) {
		STORE_FUNC(ld_st.dst, ld_st.src, ld_st.wb, ld_st.inc, ld_st.dec, ld_st.prpo, ld_st.idpp);
	}

	return 0;
}

//working
void MOVE(unsigned short inst) {
	unsigned short opcode = (IR >> 11) & 0x03;
	int move_type;
	struct MOVE move;

	switch (opcode) {
	case 0x00:
		move_type = 1;
		break;
	case 0x01:
		move_type = 2;
		break;
	case 0x02:
		move_type = 3;
		break;
	case 0x03:
		move_type = 4;
		break;
	}

	move.dst = DST(inst);
	move.b = B(IR);

	MOVE_FUNC(move.dst, move.b, move_type);
	return 0;
}

//test
void LDR_STR(unsigned short inst) {
	struct LDRandSTR ldr_str;
	unsigned short opcode = (inst & 0xC000) >> 14;

	ldr_str.dst = DST(inst);
	ldr_str.src = SRC(inst);
	ldr_str.offset = OFFSET_LDRSTR(IR);

	if (opcode == 0x02) {
		LDR_FUNC(ldr_str.dst, ldr_str.src, WB(inst), ldr_str.offset);
	} else {
		STR_FUNC(ldr_str.dst, ldr_str.src, WB(inst), ldr_str.offset);
	}
}

//working
void ARITH_FUNC(unsigned short dstval, unsigned short srcval, unsigned int dst, unsigned int src, unsigned short wb) { 
	unsigned short opcode = (IR >> 8) & 0x07;
	union word_byte res;
	
	switch (opcode) {
	case 0x00: 
		//Res = SRCval + DSTval ->ADD
		if (wb == 0) {
			res.word = srcval + dstval;
			regfile[0][dst].word = res.word; //-> update value at dst location
		}
		else {
			res.byte[0] = srcval + dstval;
			regfile[0][dst].byte[0] = res.byte[0];
		}
		update_psw(srcval, dstval, res.word, wb);
		break;
	case 0x01:
		//Res = SRCval + DSTval + PSW.C ->ADDC
		if (wb == 0) {
			res.word = srcval + dstval + psw.c;
			regfile[0][dst].word = res.word; //-> update value at dst location
		}
		else {
			res.byte[0] = srcval + dstval + psw.c;
			regfile[0][dst].byte[0] = res.byte[0];
		}
		update_psw(srcval, dstval, res.word, wb);
		break;
	case 0x02:
		//res = ~srcval + dstval + 1 ->sub
		if (wb == 0) {
			res.word = ~srcval + dstval;
			regfile[0][dst].word = res.word;
		} 
		else{
			res.byte[0] = ~srcval + dstval;
			regfile[0][dst].byte[0] = res.byte[0];
		}
		update_psw(srcval, dstval, res.word, wb);
		break;
	case 0x03:
		//res = ~srcval + dstval + psw.c ->subc
		if (wb == 0) {
			res.word = ~srcval + dstval + psw.c;
			regfile[0][dst].word = res.word;
		}
		else {
			res.byte[0] = ~srcval + dstval + psw.c;
			regfile[0][dst].byte[0] = res.byte[0];
		}
		update_psw(srcval, dstval, res.word, wb);
		break;
	case 0x04: //not done
		//res decimal_add(srcval, dstval) ->dadd (end)
		res.word = 1;
		update_psw(src, regfile[0][dst].word, res.word, wb);
		break;
	case 0x05:
		//~srcval + dstval + 1 ->cmp
		res.word = 1;
		if (srcval == dstval) {
			res.word = 0;
		}
		update_psw(srcval, dstval, res.word, wb);
		break;
	case 0x06: //maybe make wb
		//res = srcval or dstval + psw.c ->xor
		res.word = dstval ^ srcval + psw.c;
		regfile[0][dst].word = res.word;
		update_psw(srcval, dstval, res.word, wb);
		break;
	case 0x07: //maybe make wb
		//res = srcval & dstval + psw.c ->and
		res.word = dstval & srcval + psw.c;
		regfile[0][dst].word = res.word;
		update_psw(srcval, dstval, res.word, wb);
		break;
	case 0x08: //maybe make wb
		//res = srcval | dstval ->or
		res.word = dstval | srcval + psw.c;
		regfile[0][dst].word = res.word;
		update_psw(srcval, dstval, res.word, wb);
		break;
	case 0x09: //maybe make wb
		//dstval & (1<<srcval) ->BIT
		res.word = dstval & (1 << srcval);
		//regfile[0][dst].word = res.word;
		update_psw(srcval, dstval, res.word, wb);
		break;
	case 0x0A: //maybe make wb
		//res = dstval | ~(1<<srcval) ->BIC
		res.word = dst | ~(1 << srcval);
		regfile[0][dst].word = res.word;
		update_psw(srcval, dstval, res.word, wb);
		break;
	case 0x0B: //maybe make wb
		//res = dstval | (1<<srcval) ->BIS
		res.word = dstval | (1 << srcval);
		regfile[0][dst].word = res.word;
		update_psw(srcval, dstval, res.word, wb);
		break;
	default:
		break;
	}
}

//working
void BRANCH_FUNC(unsigned short inst, unsigned short offset) {
	unsigned short opcode = (IR >> 10) & 0x07;
	
	switch (opcode) {
	case 0x00:
		//PC = PSW.Z == 1? PC + Offset : PC ->BEQ
		if (psw.z == 1) {
			PC = PC + offset * 2;
		}
		break;
	case 0x01:
		//PC = PSW.Z == 0? PC Offset : PC ->BNE
		if (psw.z == 0) {
			PC = PC + offset * 2;
		}
		break;
	case 0x02:
		//PC =PSW.C == 1? PC + Offseet : PC ->BC
		if (psw.c == 1) {
			PC = PC + offset * 2;
		};
		break;
	case 0x03:
		//PC = PSW.C == 0? PC + Offset : PC ->BNC
		if (psw.c == 0) {
			PC = PC + offset * 2 ;
		}
		break;
	case 0x04:
		//PC = PSW.N == 1? PC + Offset : PC ->BN
		if (psw.n == 1) {
			PC = PC + offset * 2;
		}
		break;
	case 0x05:
		//PC = (PSW.N or PSW.V) == 0? PC + offset : PC ->BGE
		if (psw.n == 0 | psw.v == 0) {
			PC = PC + offset * 2;
		}
		break;
	case 0x06:
		//PC = (psw.n or psw.v) == 1? pc + offsett : pc ->BLT
		if (psw.n == 1 | psw.v == 1) {
			PC = PC + offset * 2;
		}
		break;
	case 0x07:
		//Pc = PC + Offset -> BRA
		PC = PC + offset * 2;
		break;
	default:
		break;
	}
}

//test
void LOAD_FUNC(unsigned char dst, unsigned char src, unsigned int wb, unsigned int inc, 
	unsigned int dec, unsigned int prpo, unsigned int idpp) { 
	unsigned short dstval, srcval;

	dstval = regfile[0][dst].word;
	srcval = regfile[0][src].word;
	switch (idpp) {
	case 0: //prpo = 0, inc = 0, dec = 0
		if (wb == WORD) {
			regfile[0][dst].word = memory.word_mem[srcval >> 1];
		}
		else {
			regfile[0][dst].byte[0] = memory.byte_mem[srcval];
		}
		break;
	case 1: //prpo = 0, inc = 1, dec = 0
		if (wb == WORD) {
			regfile[0][dst].word = memory.word_mem[srcval >> 1];
			regfile[0][src].word += 2;
		}
		else {
			regfile[0][dst].byte[0] = memory.byte_mem[srcval];
			regfile[0][src].word++;
		}
		break;
	case 2: //prpo = 0, inc = 0, dec = 1
		if (wb == WORD) {
			regfile[0][dst].word = memory.word_mem[srcval >> 1];
			regfile[0][src].word -= 2;
		}
		else {
			regfile[0][dst].byte[0] = memory.byte_mem[srcval];
			regfile[0][src].word--;
		}
		break;
	case 5: //prpo = 1, inc = 1, dec = 0
		if (wb == WORD) {
			regfile[0][src].word += 2;
			regfile[0][dst].word = memory.word_mem[srcval >> 1];
		}
		else {
			regfile[0][src].word++;
			regfile[0][dst].byte[0] = memory.byte_mem[srcval];
		}
		break;
	case 6: //prpo = 1, inc = 0, dec = 1
		if (wb == WORD) {
			regfile[0][src].word -= 2;
			regfile[0][dst].word = memory.word_mem[srcval >> 1];
		}
		else {
			regfile[0][src].word--;
			regfile[0][dst].byte[0] = memory.byte_mem[srcval];
		}
		break;
	}
} 

//test
void STORE_FUNC(unsigned char dst, unsigned char src, unsigned int wb, unsigned int inc,
	unsigned int dec, unsigned int prpo, unsigned int idpp) {
	unsigned short dstval, srcval;

	dstval = regfile[0][dst].word;
	srcval = regfile[0][src].word;

	switch (idpp) {
	case 0:
		if (wb == WORD) {
			memory.word_mem[dstval >> 1] = srcval;
		}
		else {
			memory.byte_mem[dstval] = srcval;
		}
		break;
	case 1:
		if (wb == WORD) {
			memory.word_mem[dstval >> 1] = srcval;
			regfile[0][src].word += 2;
		}
		else {
			memory.byte_mem[dstval] = srcval;
			regfile[0][src].word ++;
		}
		break;
	case 2:
		if (wb == WORD) {
			memory.word_mem[dstval >> 1] = srcval;
			regfile[0][src].word -= 2;
		}
		else {
			memory.byte_mem[dstval] = srcval;
			regfile[0][src].word--;
		}
		break;
	case 5:
		if (wb == WORD) {
			regfile[0][src].word += 2;
			memory.word_mem[dstval >> 1] = srcval;
		}
		else {
			regfile[0][src].word++;
			memory.byte_mem[dstval] = srcval;
		}
		break;
	case 6:
		if (wb == WORD) {
			regfile[0][src].word -= 2;
			memory.word_mem[dstval >> 1] = srcval;
		}
		else {
			regfile[0][src].word--;
			memory.byte_mem[dstval] = srcval;
		}
		break;
	}
}

void CEX_FUNC() {
	unsigned short cond;
	//printf("CEX\n");
	cex.false_count = DST(IR);
	cex.true_count = SRC(IR);
	cond = (IR >> 6) & 0x0F;

	switch (cond) {
	case 0:
		cex.condition = psw.z ? DO : ELSE;
		break;
	case 1:
		cex.condition = (psw.z == 0) ? DO : ELSE;
		//printf("NE\n");
		break;
	case 2:
		cex.condition = psw.c ? DO : ELSE;
		break;
	case 3:
		cex.condition = (psw.c == 0) ? DO : ELSE;
		break;
	case 4:
		cex.condition = psw.n ? DO : ELSE;
		break;
	case 5:
		cex.condition = (psw.n == 0) ? DO : ELSE;
		break;
	case 6:
		cex.condition = psw.v ? DO : ELSE;
		break;
	case 7:
		cex.condition = (psw.v == 0) ? DO : ELSE;
		break;
	case 8:
		cex.condition = (psw.c == 1 && psw.z == 0) ? DO : ELSE;
		break;
	case 9:
		cex.condition = (psw.c == 0 || psw.z == 1) ? DO : ELSE;
		break;
	case 10:
		cex.condition = (psw.n == psw.v) ? DO : ELSE;
		break;
	case 11:
		cex.condition = (psw.n != psw.v) ? DO : ELSE;
		break;
	case 12:
		cex.condition = (psw.z == 0 && (psw.n == psw.v)) ? DO : ELSE;
		break;
	case 13:
		cex.condition = (psw.z || (psw.n != psw.v)) ? DO : ELSE;
		break;
	case 14:
		cex.condition = DO;
		break;
	case 15:
		cex.condition = ELSE;
		break;
	default:
		cex.condition = IGNORE;
		break;
	}
}

//working
void MOVE_FUNC(unsigned char dst, unsigned short b, int move_type) {
	switch (move_type) {
	case 1:
		regfile[0][dst].byte[0] = b;
		break;
	case 2:
		regfile[0][dst].byte[0] = b;
		regfile[0][dst].byte[1] = 0x00;
		break;
	case 3:
		regfile[0][dst].byte[0] = b;
		regfile[0][dst].byte[1] = 0xFF;
		break;
	case 4:
		regfile[0][dst].byte[1] = b;
		break;
	}
}

//test
void LDR_FUNC(unsigned char dst, unsigned char src, unsigned int wb, unsigned short offset) {
	unsigned short dstval, srcval;

	srcval = regfile[0][src].word;
	if (wb == WORD) {
		regfile[0][dst].word = memory.word_mem[srcval + offset];
	} else {
		regfile[0][dst].byte[0] = memory.byte_mem[srcval + offset];
	}
}

//test
void STR_FUNC(unsigned char dst, unsigned char src, unsigned int wb, unsigned short offset) {
	unsigned short dstval, srcval;

	dstval = regfile[0][dst].word;
	srcval = regfile[0][src].word;
	if (wb == WORD) {
		memory.word_mem[dstval + offset] = srcval;
	} else {
		memory.byte_mem[dstval + offset] = regfile[0][src].byte[0];
	}
}

void fault(int type) {
	if (psw.faulting == 1) {
		LR = PC;
		PC = vector[11];
		//printf("Returning from exception\n");
		//PC = LR;
	}
	else {
		psw.faulting = 1;
		switch (type) {
		case 0:
			LR = PC;
			PC = vector[8];
			//printf("Returning from exception\n");
			//PC = LR;
			break;
		case 1:
			LR = PC;
			PC = vector[9];
			//printf("Returning from exception\n");
			//PC = LR;
			break;
		case 2:
			LR = PC;
			PC = vector[10];
			//printf("Returning from exception\n");
			//PC = LR;
			break;
		}
	}
}

int CEX_check() {
	
	if (cex.condition == IGNORE) { // ignore
		return 1;
	}

	if (cex.true_count) {
		//printf("True\n");
		cex.true_count--;;
		return (cex.condition == DO); //do 
	}
	else if (cex.false_count) {
		//printf("False\n");
		cex.false_count--;
		return (cex.condition == ELSE); // else
	}
	cex.condition = IGNORE; // ignore
	return 1;
}

unsigned short cex_to_word() {
	unsigned short cexWord = (cex.condition << 6) + (cex.true_count << 3) + (cex.false_count);
	//printf("CEX Word = %04x\n", cexWord);

	return cexWord;
}

void word_to_cex(unsigned short word) {
	cex.false_count = (word & 0x07);
	cex.true_count = (word >> 3) & 0x07;
	cex.condition = (word >> 6) & 0x0F;
}