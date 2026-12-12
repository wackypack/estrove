#ifndef VALLOC_H
#define VALLOC_H

extern unsigned char PolyTable[4];

typedef struct {
	unsigned char ch;
	unsigned char nt;
} VOICE;

typedef struct {
	unsigned char inUse[18];
	// VOICE * queue[18];
	// VOICE * SelectedVoice;
	// VOICE queue[19];
	// VOICE SelectedVoice;
	unsigned char queue[18];
	unsigned char note[18];
	unsigned char susCt;
	unsigned char nextVoice;
	unsigned char maxVoices;
} VALLOC;

typedef struct {
	unsigned char ch;
	unsigned char steal;
} NVOICE;

void VAInit(VALLOC* va);

void SetPolyphony(VALLOC* va, unsigned char polyct);
void AllocVoice(VALLOC* va, NVOICE* nvoice, unsigned char note);
void DeallocVoice(VALLOC* va, NVOICE* nvoice, unsigned char note);
void VaPanic(VALLOC* va);
void VaReport(VALLOC* va);

#endif