#ifndef ESFMDRV
#define ESFMDRV

int TestModulo(int num, int den);
int TestFloor(int num, int den);

void ESSWriteReg(int regno, int data);

void ESSEnterNative();
void ESSPrgPlaceholder(int ch);
void ESSSetFreq(int op, int freq, int block);
void ESSKeyOn(int ch, int key);
void ESSKeyOff(int ch);
void ESSPanic();

#endif