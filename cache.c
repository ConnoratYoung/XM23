#include "emulator.h"

cache_line* cache[CACHE];

void cache_func(int mode, int write_mode, unsigned short addr, unsigned short inst) {
	//get command

	new_line(mode, write_mode, addr, inst);
	//getchar();
	return 0;
}

cache_line* create_line(unsigned short addr, unsigned short inst) {

	cache_line* new = malloc(sizeof(cache_line));
	new->age = 0;
	new->addr = addr;
	new->data = inst; 
	new->DB = 0;

	return new;
}

void print_cache() {
	printf("CA|ADDR|DATA|AGE|DB|\n");
	for (int i = 0; i < CACHE; i++) {
		if (cache[i] != NULL) {
			printf("%d |%04X|%04X| %d | %d|\n", i, cache[i]->addr, cache[i]->data, cache[i]->age, cache[i]->DB);
		}
		else {
			printf("%d |xxxx|xxxx| x | x|\n", i);
		}
	}
}

void new_line(int mode, int write_mode, unsigned short addr, unsigned short inst) {
	//create new cache line
	/* read in addr */
	int CA, nib;

	//check if HIT or MISS ->  compare addr to 8 current cache line addr (return 1 if true 0 if false?)
	CA = search_cache(addr, mode);
	nib = DIR_LOC(addr);

	if (CA >= 0) {
		/* HIT
		*	update age of all cache lines
		*	all caches with age > then age being used ++
		*	age being used = 0
		*	write data to mem (bus) & set DB if needed
		*/
		switch (mode) {
		case ASC:
			for (int i = 0; i < CACHE; i++) {
				if (cache[i] != NULL) {
					if (cache[i]->age < cache[CA]->age) cache[i]->age++;
				}
			}
			cache[CA]->age = 0;
			//write data to mem
			if (write_mode == 1) {
				bus(addr, &inst, WRITE, WORD);
			}
			cache[CA]->DB = 1; //set DB
			break;
		case DIR:
			//can do age if u want 
			for (int i = 0; i < CACHE; i++) {
				if (cache[i] != NULL) {
					if (cache[i]->age < cache[CA]->age) cache[i]->age++;
				}
			}
			cache[nib]->age = 0;
			//write data to mem
			if (write_mode == 1) {
				bus(addr, &inst, WRITE, WORD);
			}
			cache[CA]->DB = 1; //set DB
			break;
		}

	}
	else {
		/* MISS
		*	create new cache line
		*	check for empty CA
		*	remove oldest cache line (write data to mem if DB is set)
		*	updata all other ages (all caches with age > then age being deleted ++)
		*	add new addr as youngest (age = 0)
		*/
		//check for empty
		switch (mode) {
		case ASC:
			for (int i = 0; i < CACHE; i++) {
				if (cache[i] == NULL) {
					age();
					cache[i] = create_line(addr, inst);
					break;
				}
				else if (cache[i]->age == OLD) {
					//printf("FULL: removing %d\n", i);
					age();
					//if DB == 1 than write data to mem
					if (cache[i]->DB == 1) {
						bus(addr, &inst, WRITE, WORD);
					}
					free(cache[i]);
					cache[i] = create_line(addr, inst);
					break;
				}
			}
			break;
		case DIR:
			//replace addr at nib(CA)
			if (cache[nib] == NULL) {
				age();
				cache[nib] = create_line(addr, inst);
				break;
			}
			else {
				age();
				//if DB == 1 than write data to mem
				if (cache[nib]->DB == 1) {
					bus(addr, &inst, WRITE, WORD);
				}
				free(cache[nib]);
				cache[nib] = create_line(addr, inst);
				break;
			}
			break;
		}
	}
	return 0;
}

unsigned int search_cache(unsigned short addr, unsigned int mode) {
	int CA;
	unsigned int nib_addr = DIR_LOC(addr);

	switch (mode) {
	case ASC:
		for (int i = 0; i < CACHE; i++) {
			if (cache[i] != NULL) {
				if (cache[i]->addr == addr) {
					//printf("HIT\n");
					CA = i; //save cache line number to change age for all >
					return CA;
				}
			}
		}
		//printf("MISS\n");
		return -1;  // >= 0 indicates match, < 0 should indicate no match
		break;
	case DIR: 
		//printf("NIB: %d\n", nib_addr);
		if (cache[DIR_LOC(addr)] != NULL) {
			//printf("MEM: %4hx\n", cache[nib_addr]->addr);
			if (cache[nib_addr]->addr == addr) {
				//printf("HIT\n");
				CA = nib_addr; //save cache line number to change age for all >
				return CA;
			}
		}
		//printf("MISS\n");
		return -1;
		break;
	}
}

void age() {
	for (int i = 0; i < CACHE; i++) {
		if (cache[i] != NULL) {
			if (cache[i]->age >= 0) {
				cache[i]->age++;
			}
		}
	}
}