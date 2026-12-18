#ifndef SNDSTRUC_H
#define SNDSTRUC_H

typedef struct {
	unsigned char MULT:4;
	unsigned char KSR:1;
	unsigned char EGT:1;
	unsigned char VIB:1;
	unsigned char TRM:1;
} R0;

typedef struct {
	unsigned char ATTENUATION:6;
	unsigned char KSL:2;
} R1;

typedef struct {
	unsigned char DECAY:4;
	unsigned char ATTACK:4;
} R2;

typedef struct {
	unsigned char RELEASE:4;
	unsigned char SUSTAIN:4;
} R3;

typedef struct {  // don't send if non-fixed pitch
	unsigned char FREQlo;
} R4;

typedef struct {  // &0xFC if non-fixed pitch
	unsigned char FREQhi:2;
	unsigned char BLOCK:3;
	unsigned char DELAY:3;
} R5;

typedef struct {
	unsigned char na:1;
	unsigned char MOD:3;
	unsigned char L:1;
	unsigned char R:1;
	unsigned char VIBD:1;
	unsigned char TRMD:1;
} R6;

typedef struct {
	unsigned char WAVE:3;
	unsigned char NOISE:2;
	unsigned char OUT:3;
} R7;

typedef struct {
	R0 r0;
	R1 r1;
	R2 r2;
	R3 r3;
	R4 r4;
	R5 r5;
	R6 r6;
	R7 r7;
} OP;

typedef struct {
	unsigned char FP1:1;
	unsigned char FP2:1;
	unsigned char FP3:1;
	unsigned char FP4:1;
} H0;

typedef struct {
	unsigned char VL1:2;
	unsigned char VL2:2;
	unsigned char VL3:2;
	unsigned char VL4:2;
} H1;

typedef struct {
	char CT;
} H2;

typedef struct {
	char FT;
} H3;

typedef struct {
	char NAME[10];
	H0 h0;
	H1 h1;
	char CT[4];
	char FT[4];
} PROGHDR;

typedef struct {
	PROGHDR hdr;
	OP o[4];
} PROG;

typedef struct {
	unsigned char VOL:6;
	unsigned char ENABLE:1;
} P0;

typedef struct {
	char XPOSE;
} P1;

typedef struct {
	unsigned char BANK;
} P2;

typedef struct {
	unsigned char PRG;
} P3;

typedef struct {
	P0 p0;
	char XPOSE;
	unsigned char BANK;
	unsigned char PRG;
} PART;

typedef struct {
	char NAME[12];
	PART pt[3];
} SETUP;

typedef struct {
	SETUP setup;
	PROG sprog[3];
} SETUPMEM;

#endif