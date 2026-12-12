#include <dos.h>
#include <conio.h>
#include <stdio.h>

#include "essdrv.h"

static int ESSDEBUG = 0;

static unsigned int ESSBASE = 0x388;
static unsigned int ESSSTAT = ESSBASE;
static unsigned int ESSDATA = ESSBASE + 1;
static unsigned int ESSREGLO = ESSBASE + 2;
static unsigned int ESSREGHI = ESSBASE + 3;

static int CurrentReg = 0;

static const unsigned int FRQ_SCALE[31] = {
0x0AD, 0x0B7, 0x0C2, 0x0CD, 0x0D9, 0x0E6, 0x0F4, 0x102,
0x112, 0x122, 0x133, 0x145, 0x159, 0x16D, 0x183, 0x19A,
0x1B2, 0x1CC, 0x1E8, 0x205, 0x224, 0x244, 0x267, 0x28B,
0x2B2, 0x2DB, 0x306, 0x334, 0x365, 0x399, 0x3CF
};

int TestModulo(int num, int den) {
	int test = num;
	while (test>=den) { test -= den; }
	return test;
}

int TestFloor(int num, int den) {
	int test = 0;
	while (test*den+den <= num) { test ++; }
	return test;
}

void ESSWriteReg(int regno, int data) {
	int piddle;
	if ((regno & 0xFF) != (CurrentReg & 0xFF)) {
		outp(ESSREGLO, regno & 0xFF);
		if (ESSDEBUG) { printf("SET LO 0x%02x, ", (regno & 0xFF)); }
	}
	if (regno >> 8 != CurrentReg >> 8) {
		outp(ESSREGHI, regno >> 8);
		if (ESSDEBUG) { printf("SET HI 0x%02x, ", (regno >> 8)); }
	}
	piddle = inp(ESSSTAT);
	CurrentReg = regno;
	outp(ESSDATA, data);
	if (ESSDEBUG) { printf("WRT    0x%02x\n", data); }
	piddle = inp(ESSSTAT);
}

void ESSEnterNative() {
	outp(ESSBASE+2, 0x05);
	delay(1);
	outp(ESSBASE+3, 0x80);
	delay(1);
}

void ESSPrgPlaceholder(int ch) {
	int TestPrg[8] = {0x21, 0x00, 0xF5, 0x37,
			  0x00, 0x00, 0x38, 0xE0};
	for (int o=0; o<4; o++) {
		for (int r=0; r<8; r++) {
			ESSWriteReg(ch*32+o*8+r, TestPrg[r]);
		}
	}
}

void ESSSetFreq(int op, int freq, int block) {
	ESSWriteReg(op * 8 + 4, freq & 0xFF);
	ESSWriteReg(op * 8 + 5, (freq >> 8) + (block << 2));
}

void ESSKeyOn(int ch, int key) {
	int frq = 0;
	int block = 0;
	if (key > 114) return;
	if (key < 19) {
		frq = FRQ_SCALE[key];
		block = 0;
	} else {
		frq =  FRQ_SCALE[TestModulo((key-19), 12)+19];
		block = TestFloor((key-19), 12);
	}
	if (ESSDEBUG) {printf("FRQ 0x%03x,BLK 0x%01X. ", frq, block);}
	for (int o=0; o<4; o++) {
		ESSSetFreq(ch*4+o, frq, block);
	}
	if (ch < 16) {
		ESSWriteReg(0x240+ch, 0x1);
	} else {
		ESSWriteReg(0x240+16+(ch&0xF)*2, 0x1);
		ESSWriteReg(0x240+16+(ch&0xF)*2+1, 0x1);
	}
}

void ESSKeyOff(int ch) {
	if (ch < 16) {
		ESSWriteReg(0x240+ch, 0x0);
	} else {
		ESSWriteReg(0x240+16+(ch&0xF)*2, 0x0);
		ESSWriteReg(0x240+16+(ch&0xF)*2+1, 0x0);
	}
}

void ESSPanic() {
	for (int c=0; c<19; c++) {
		ESSWriteReg(0x240+c, 0x0);
	}
}
