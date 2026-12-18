#include <dos.h>
#include <conio.h>
#include <stdio.h>
#include <string.h>

#include "essdrv.h"
#include "vallocsm.h"
#include "sndstruc.h"

static int ESSDEBUG = 0;

static unsigned int ESSBASE = 0x388;
static unsigned int ESSSTAT = ESSBASE;
static unsigned int ESSDATA = ESSBASE + 1;
static unsigned int ESSREGLO = ESSBASE + 2;
static unsigned int ESSREGHI = ESSBASE + 3;

static unsigned int PATCH_OFFS = 0x34;
static unsigned int SETUP_OFFS = 0x18;

//static int CurrentReg = 0;

static const unsigned int FRQ_SCALE[31] = {
0x0AD, 0x0B7, 0x0C2, 0x0CD, 0x0D9, 0x0E6, 0x0F4, 0x102,
0x112, 0x122, 0x133, 0x145, 0x159, 0x16D, 0x183, 0x19A,
0x1B2, 0x1CC, 0x1E8, 0x205, 0x224, 0x244, 0x267, 0x28B,
0x2B2, 0x2DB, 0x306, 0x334, 0x365, 0x399, 0x3CF
};

char ZMAP[3];
int ZCT;

CHSTATE cstate;

unsigned char BNK0_BUFFER[0x1A00];
unsigned char STP0_BUFFER[0xC00];
SETUPMEM CSetup;

char * FileName(int isZone, unsigned int bno) {
	char fbase[2][12] = {
		"BANK_000.ESB",
		"SETUP000.ESM"
	};
	char bnostr[3];
	char fname[12];
	//memcpy(&fname, &fbase[isZone], (12*sizeof(char)));
	//sprintf(bnostr, "%03u", bno);
	//memcpy(&fname[5], &bnostr, (3*sizeof(char)));
	//memmove(fname + 5, bnostr, sizeof(bnostr));
	return fbase[isZone];
}

// buffer should be 0x1A00 in size unsigned char
void ESSLoadBank(unsigned int bno) {
	FILE * bnkPtr;
	bnkPtr = fopen("BANK_000.ESB", "rb");
	fread(BNK0_BUFFER, sizeof(BNK0_BUFFER), 1, bnkPtr);
	printf("%c\n", BNK0_BUFFER[0]);
	fclose(bnkPtr);
}

void ESSLoadSetup(unsigned int bno) {
	FILE * stpPtr;
	stpPtr = fopen("SETUP000.ESM", "rb");
	fread(STP0_BUFFER, 1, sizeof(STP0_BUFFER), stpPtr);
	fclose(stpPtr);
}

void ESSWriteBank(unsigned int bno) {
	FILE * bnkPtr;
	bnkPtr = fopen(FileName(0, bno), "wb");
	fwrite(BNK0_BUFFER, 1, sizeof(BNK0_BUFFER), bnkPtr);
	fclose(bnkPtr);
}

int TestFloor(int num, int den) {
	return (num + (num < 0)) / den - (num < 0);
}

void ESSWriteReg(int regno, int data) {
	outp(ESSREGLO, regno & 0xFF);
	outp(ESSREGHI, regno >> 8);
	inp(ESSSTAT);
	outp(ESSDATA, data);
	inp(ESSSTAT);
	//if (ESSDEBUG) printf("SET LO 0x%02x, ", (regno & 0xFF));
	//if (ESSDEBUG) printf("SET HI 0x%02x, ", (regno >> 8));
	//if (ESSDEBUG) printf("WRT    0x%02x\n", data);
}

void ESSEnterNative() {
	outp(ESSBASE+2, 0x05);
	delay(1);
	outp(ESSBASE+3, 0x80);
	delay(1);
}

void ESSPrgPlaceholder(int ch) {
	int TestPrg[8] = {0x21, 0x00, 0xA5, 0x37,
			  0x00, 0x00, 0x36, 0xA0};
	for (int o=0; o<4; o++) {
		for (int r=0; r<8; r++) ESSWriteReg(ch*32+o*8+r, TestPrg[r]);
	}
}

void ESSRecallPatch(unsigned int zno, unsigned int pno) {
	unsigned char f0, f1;
	int offs = PATCH_OFFS * pno;
	CSetup.setup.pt[zno].PRG = pno;
	memcpy(&CSetup.sprog[zno].hdr.NAME, &BNK0_BUFFER[offs], (10*sizeof(char)));
	printf(CSetup.sprog[zno].hdr.NAME); printf("\n");
	for (int o=0; o<4; o++) {
		f0 = BNK0_BUFFER[offs+10];
		f1 = BNK0_BUFFER[offs+11];
		switch (o) {
			case 0:
			CSetup.sprog[zno].hdr.h0.FP1 = f0 & 0x01;
			CSetup.sprog[zno].hdr.h1.VL1 = f1 & 0x03;
			break;
			case 1:
			CSetup.sprog[zno].hdr.h0.FP2 = f0 & 0x02;
			CSetup.sprog[zno].hdr.h1.VL2 = f1 & 0x0C;
			break;
			case 2:
			CSetup.sprog[zno].hdr.h0.FP3 = f0 & 0x04;
			CSetup.sprog[zno].hdr.h1.VL3 = f1 & 0x30;
			break;
			case 3:
			CSetup.sprog[zno].hdr.h0.FP4 = f0 & 0x08;
			CSetup.sprog[zno].hdr.h1.VL4 = f1 & 0xC0;
			break;
		}
		CSetup.sprog[zno].hdr.CT[o] = BNK0_BUFFER[offs+12+o];
		CSetup.sprog[zno].hdr.FT[o] = BNK0_BUFFER[offs+16+o];
		for (int r=0; r<8; r++) {
			f0=BNK0_BUFFER[offs+20+o*8+r];
			switch (r) {
				case 0:
				CSetup.sprog[zno].o[o].r0.MULT = f0 & 0xF;
				CSetup.sprog[zno].o[o].r0.KSR = (f0 >> 4) & 0x1;
				CSetup.sprog[zno].o[o].r0.EGT = (f0 >> 5) & 0x1;
				CSetup.sprog[zno].o[o].r0.VIB = (f0 >> 6) & 0x1;
				CSetup.sprog[zno].o[o].r0.TRM = f0 >> 7;
				printf("Mult %d\n", CSetup.sprog[zno].o[o].r0.MULT);
				break;
				case 1:
				CSetup.sprog[zno].o[o].r1.ATTENUATION = f0 & 0x3F;
				CSetup.sprog[zno].o[o].r1.KSL = f0 >> 6;
				break;
				case 2:
				CSetup.sprog[zno].o[o].r2.DECAY = f0 & 0xF;
				CSetup.sprog[zno].o[o].r2.ATTACK = f0 >> 4;
				break;
				case 3:
				CSetup.sprog[zno].o[o].r3.RELEASE = f0 & 0xF;
				CSetup.sprog[zno].o[o].r3.SUSTAIN = f0 >> 4;
				break;
				case 4:
				CSetup.sprog[zno].o[o].r4.FREQlo = f0;
				break;
				case 5:
				CSetup.sprog[zno].o[o].r5.FREQhi = f0 & 0x3;
				CSetup.sprog[zno].o[o].r5.BLOCK = (f0 >> 2) & 0x7;
				CSetup.sprog[zno].o[o].r5.DELAY = f0 >> 5;
				break;
				case 6:
				CSetup.sprog[zno].o[o].r6.MOD = (f0 >> 1) & 0x7;
				CSetup.sprog[zno].o[o].r6.L = (f0 >> 4) & 0x1;
				CSetup.sprog[zno].o[o].r6.R = (f0 >> 5) & 0x1;
				CSetup.sprog[zno].o[o].r6.VIBD = (f0 >> 6) & 0x1;
				CSetup.sprog[zno].o[o].r6.TRMD = f0 >> 7;
				break;
				case 7:
				CSetup.sprog[zno].o[o].r7.WAVE = f0 & 0x7;
				CSetup.sprog[zno].o[o].r7.NOISE = (f0 >> 3) & 0x3;
				CSetup.sprog[zno].o[o].r7.OUT = f0 >> 5;
			}
		}
	}
}

unsigned char ESSPackReg(int zn, int op, int reg) {
	unsigned char outByte;
	switch (reg) {
		case 0:
			outByte =
				(CSetup.sprog[zn].o[op].r0.MULT) |
				(CSetup.sprog[zn].o[op].r0.KSR << 4) |
				(CSetup.sprog[zn].o[op].r0.EGT << 5) |
				(CSetup.sprog[zn].o[op].r0.VIB << 6) |
				(CSetup.sprog[zn].o[op].r0.TRM << 7);
			break;
		case 1:
			outByte =
				(CSetup.sprog[zn].o[op].r1.ATTENUATION) |
				(CSetup.sprog[zn].o[op].r1.KSL << 6);
			break;
		case 2:
			outByte =
				(CSetup.sprog[zn].o[op].r2.DECAY) |
				(CSetup.sprog[zn].o[op].r2.ATTACK << 4);
			break;
		case 3:
			outByte =
				(CSetup.sprog[zn].o[op].r3.RELEASE) |
				(CSetup.sprog[zn].o[op].r3.SUSTAIN << 4);
			break;
		case 4:
			outByte = CSetup.sprog[zn].o[op].r4.FREQlo;
			break;
		case 5:
			outByte =
				(CSetup.sprog[zn].o[op].r5.FREQhi) |
				(CSetup.sprog[zn].o[op].r5.BLOCK << 2) |
				(CSetup.sprog[zn].o[op].r5.DELAY << 5);
			break;
		case 6:
			outByte =
				(CSetup.sprog[zn].o[op].r6.MOD << 1) |
				(CSetup.sprog[zn].o[op].r6.L << 4) |
				(CSetup.sprog[zn].o[op].r6.R << 5) |
				(CSetup.sprog[zn].o[op].r6.VIBD << 6) |
				(CSetup.sprog[zn].o[op].r6.TRMD << 7);
			break;
		case 7:
			outByte =
				(CSetup.sprog[zn].o[op].r7.WAVE) |
				(CSetup.sprog[zn].o[op].r7.NOISE << 3) |
				(CSetup.sprog[zn].o[op].r7.OUT << 5);
			break;
	}
	return outByte;
}

void ESSSetupPatch(unsigned int zno) {
	if (CSetup.setup.pt[zno].p0.ENABLE) { // sanity check
		int chIdx;
		unsigned char outByte;
		for (int c=0; c<PolyTable[ZCT]; c++) {
			chIdx = PolyTable[ZCT]*ZMAP[zno]+c;
			for (int o=0; o<4; o++) {
				for (int r=0; r<8; r++) {
					outByte = ESSPackReg(zno, o, r);
					ESSWriteReg(chIdx*32+o*8+r, outByte);
				}
			}
		}
	}
}

void ESSRecallSetup(unsigned int sno) {
	ZCT = 0;
	unsigned char field, v, e;
	int offs = SETUP_OFFS * sno;
	memcpy(&CSetup.setup.NAME, &STP0_BUFFER[offs], (12*sizeof(char)));
	printf(CSetup.setup.NAME); printf("\n");
	for (int z=0; z<3; z++) {
		field = STP0_BUFFER[offs+12+z*4];
		v = field & 0x3F;
		e = field >> 6;
		CSetup.setup.pt[z].p0.VOL = v;
		CSetup.setup.pt[z].p0.ENABLE = e;
		CSetup.setup.pt[z].XPOSE = STP0_BUFFER[offs+12+z*4+1];
		CSetup.setup.pt[z].BANK = STP0_BUFFER[offs+12+z*4+2];
		CSetup.setup.pt[z].PRG = STP0_BUFFER[offs+12+z*4+3];
		printf("%d VOL:    %d\n", z, CSetup.setup.pt[z].p0.VOL);
		printf("%d ENABLE: %d\n", z, CSetup.setup.pt[z].p0.ENABLE);
		printf("%d XPOSE:  %d\n", z, CSetup.setup.pt[z].XPOSE);
		printf("%d BANK:   %d\n", z, CSetup.setup.pt[z].BANK);
		printf("%d PRG:    %d\n", z, CSetup.setup.pt[z].PRG);
		printf("ABOUT TO RECALL PATCH ON %d\n", z);
		ESSRecallPatch(z, CSetup.setup.pt[z].PRG);
		if (CSetup.setup.pt[z].p0.ENABLE) {
			ZMAP[z] = ZCT;
			ZCT ++;
		} else ZMAP[z] = -1;
	}
	for (z=0; z<3; z++) ESSSetupPatch(z);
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
		frq =  FRQ_SCALE[((key-19) % 12)+19];
		block = TestFloor((key-19), 12);
	}
	if (ESSDEBUG) printf("FRQ 0x%03x,BLK 0x%01X. ", frq, block);
	for (int o=0; o<4; o++)
		ESSSetFreq(ch*4+o, frq, block);
	if (ch < 16)
		ESSWriteReg(0x240+ch, 0x1);
	else {
		ESSWriteReg(0x240+16+(ch&0xF)*2, 0x1);
		ESSWriteReg(0x240+16+(ch&0xF)*2+1, 0x1);
	}
}

void ESSKeyOff(int ch) {
	if (ch < 16)
		ESSWriteReg(0x240+ch, 0x0);
	else {
		ESSWriteReg(0x240+16+(ch&0xF)*2, 0x0);
		ESSWriteReg(0x240+16+(ch&0xF)*2+1, 0x0);
	}
}

void ESSWakeup() {
	ESSEnterNative();
	printf("EnterNative\n");
	ESSLoadBank(0);
	printf("LoadBank(0)\n");
	ESSLoadSetup(0);
	printf("LoadSetup(0)\n");
	SetPolyphony(&cstate, 18);
	printf("SetPolyphony(&cstate, 18)\n");
	ESSRecallSetup(0);
	printf("ESSRecallSetup(0)\n");
}

void ESSPanic() {
	for (int c=0; c<19; c++)
		ESSWriteReg(0x240+c, 0x0);
}
