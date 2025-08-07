#pragma once
#include "emulator.h"

unsigned int sum = 0; //intitialize check sum

void loader() {
	FILE* infile;
	unsigned int len; char type;
	unsigned short start_addr = 0;
	char filename[MAX_LEN];
	printf("Enter File Name to be Loaded\n");
	fgets(filename, sizeof(filename), stdin);
	size_t file_len = strlen(filename);
	if (file_len > 0 && filename[file_len - 1] == '\n') {
		filename[file_len - 1] = '\0';
	}
	infile = fopen(filename, "r+");
	if (infile == NULL) {
		printf("Unable to open the file.\n");
		return 1;
	}
	while (fgets(buffer, BUFFER_LEN, infile) != NULL) {
		if (buffer[0] != 'S') { //check to make sure record starts with 0
			printf("\nERROR\n");
			break;
		}
		type = buffer[1];
		sscanf(&buffer[2], "%2x", &len); //scan in length
		Switch(type, len, start_addr);
		check_sum(buffer, len);
		sum = 0; //reset check sum
	}

	fclose(infile);
	return 0;
}

void Switch(char type, unsigned int len, unsigned short start_addr) {
	unsigned short addr;
	switch (type) {
	case '0':
		printf("\nS - Record is Header\n");
		addr = get_addr(buffer); //addr <-- haddr << 8 | laddr
		printf("Header Name: ");
		header_loop(len, buffer, addr);
		printf("\n");
		break;
	case '1':
		printf("\nS - Record is Data / Instructions\n");
		addr = get_addr(buffer); //addr <-- haddr << 8 | laddr
		printf("Data/Instructions:\n");
		data_loop(len, buffer, addr);
		break;
	case '9':
		printf("\nS - Record is Starting Address\n");
		addr = get_addr(buffer); //addr <-- haddr << 8 | laddr
		printf("Starting Adrress: %04x\n", addr); //print starting address
		data_loop(len, buffer, addr);
		start_addr = addr; //Lab 2
		PC = start_addr;
		break;
	default: //if second bit of the record is not 0 1 or 9 error and break
		printf("\nERROR\n");
		break;
	}

	return 0;
}

unsigned short get_addr(unsigned char buffer[]) {
	unsigned short addr; unsigned int haddr; unsigned int laddr;
	sscanf(&buffer[4], "%2x %2x", &haddr, &laddr); //read the high then the low
	addr = haddr << 8 | laddr;
	sum_add(haddr);
	sum_add(laddr);
	return addr;
}

void send_data(unsigned char buffer[], unsigned short addr, int i) {
	unsigned int val;
	sscanf(&buffer[i], "%2x", &val); //scan in data
	mem_write(addr, val); //load data into mem
	sum_add(val);
}

void mem_write(unsigned short addr, unsigned short val) {
	bus(addr, &val, WRITE, BYTE);
}

unsigned char mem_read(unsigned short addr) {
	return memory.byte_mem[addr];
}

void check_sum(unsigned char buffer[], unsigned int len) {
	unsigned int sum_init; unsigned int end_sum;
	sscanf(&buffer[2 * len + 2], "%2x", &sum_init);
	sum_add(sum_init);
	sum_add(len);
	end_sum = sum_add(1);
	end_sum = end_sum & 0xff; //sets end_sum to 0000 if valid
	if (end_sum == 0) {
		printf("Valid S-Record\n");
	}
	else {
		printf("Invalid S-Record\n");
	}
}

unsigned int sum_add(unsigned int add) {
	sum = sum + add;
	return sum;
}

void data_loop(unsigned int len, unsigned char buffer[], unsigned short addr) {
	int i; unsigned short mem_data; unsigned int sum;
	for (int i = DATA_LOCATION; i < (2 * (len + 2) - 3); i = i + 2) {
		send_data(buffer, addr, i);
		mem_data = mem_read(addr); //read data from mem 
		printf("%04x <-- %02x\n", addr, mem_data); //display address and data (should not have data to show here)
		addr++; //inc addr by 1 for next data 
	}
}

void header_loop(unsigned int len, unsigned char buffer[], unsigned short addr) {
	int i; unsigned short mem_data; unsigned int sum;
	for (int i = DATA_LOCATION; i < (2 * (len + 2) - 3); i = i + 2) {
		send_data(buffer, addr, i);
		mem_data = mem_read(addr); //read data from mem 
		printf("%c", mem_data);
		addr++; //inc addr by 1 for next data 
	}
}