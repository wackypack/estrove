#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

#include "vallocsm.h"

extern unsigned char PolyTable[4] = {18, 9, 6, 4};

// Initialize the queue array to the number of allowed voices.
// Useful for switching between number of simultaneous zones,
// so voices out of range are not allocated.
void SetPolyphony(VALLOC* va, unsigned char polyct) {
	for (int c = 0; c < polyct; c++) {
		va->queue[c] = c;
		va->note[c] = 255;
		va->inUse[c] = 0;
	}
	va->maxVoices = polyct;
	va->susCt = 0;

}

void AllocVoice(VALLOC* va, NVOICE* nvoice, unsigned char note) {
	unsigned char newVoice = va->queue[0];

	va->note[newVoice] = note;
	// select channel corresponding to the voice at index 0
	unsigned char stealVoice = va->inUse[newVoice];
	nvoice->ch = newVoice;
	nvoice->steal = stealVoice;

	// move voice to the end of the queue

	memmove(va->queue, va->queue+1, (va->maxVoices - 1) * sizeof(char));
	va->queue[va->maxVoices-1] = newVoice;

	if (!stealVoice) {
		va->susCt ++; 
		va->inUse[newVoice] = 1;
	}
}

void DeallocVoice(VALLOC* va, NVOICE* nvoice, unsigned char note) {
	unsigned char c = 0;
	unsigned char susIdx = va->maxVoices - va->susCt;
	if (va->susCt > 0) {
		while (va->note[c] != note) {
			if (c <= va->maxVoices - 1) { c++; } else { return; }
		}
		// printf("Released Note %d", va->note[c]);
		// printf("\nInput Note %d", note);
		// printf("\nIndex %d", c);
	}

	if (va->susCt > 1) {
		unsigned char qp = susIdx;
		// printf("\n%d\n", note);
		// printf("%d\n", va->note[va->maxVoices-1]);

		while ( va->queue[qp] != c) {
			if (qp < va->maxVoices - 1) { qp++; } else { return; }
		}
		// printf("\nChn %d at position %d\n", c, qp);
		if (susIdx != qp) {
			memmove(
				va->queue + susIdx + 1,
				va->queue + susIdx,
				-(susIdx - qp) * sizeof(char)
			);
		}
		va->queue[susIdx] = c;

	}
	if (va->susCt != 0) {
		va->inUse[c] = 0;
		va->note[c] = 255;
		va->susCt --;
		nvoice->ch = c;
	} else { return; }
}

void VaPanic(VALLOC* va) {
	for (int c=0; c<va->maxVoices; c++) {
		va->inUse[c] = 0;
		va->note[c] = 255;
		va->queue[c] = c;
	}
	va->susCt = 0;
}


void VaReport(VALLOC* va) {
	printf("\nQUEUE: ");
	for (int n=0; n<18; n++) {
		printf("%02x ", va->queue[n]);
	}
	printf("\nCHSTATE: ");
	for (n=0; n<18; n++) {
		printf("%02x ", va->inUse[n]);
	}
	printf("\nNTSTATE: ");
	for (n=0; n<18; n++) {
		printf("%02x ", va->note[n]);
	}
	printf("\nSUSCT: %d\n", va->susCt);
}
