#ifndef ESFMDRV
#define ESFMDRV

char * FileName(int isZone, unsigned int bno);
void ESSLoadBank(unsigned int bno);
void ESSLoadSetup(unsigned int sno);
void ESSWriteBank(unsigned int bno);

int TestFloor(int num, int den);

void ESSWriteReg(int regno, int data);

void ESSEnterNative();
void ESSPrgPlaceholder(int ch);
void ESSRecallPatch(unsigned int zno, unsigned int pno);
unsigned char ESSPackReg(int zn, int op, int reg);
void ESSSetupPatch(unsigned int zno);
void ESSRecallSetup(unsigned int sno);
void ESSSetFreq(int op, int freq, int block);
void ESSKeyOn(int ch, int key);
void ESSKeyOff(int ch);
void ESSWakeup();
void ESSPanic();

#endif