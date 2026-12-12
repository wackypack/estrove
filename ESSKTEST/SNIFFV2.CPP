#include <dos.h>
#include <conio.h>
#include <stdio.h>

#include "vallocsm.h"
#include "essdrv.h"

#define MIDI_DATA   0x330
#define MIDI_STATUS 0x331
#define IRQ_NUM 9
#define IRQ_VECTOR 0x0D

volatile unsigned char last_byte=0;
volatile int byte_ready = 0;

void interrupt (*old_handler)(void);

void interrupt new_handler() {
 if(!(inp(MIDI_DATA) & 0x80)) {
 last_byte = inp(MIDI_DATA);
 byte_ready = 1;
	}
}

void main() {
    volatile int pendingData = 2;
    volatile unsigned char status = 0x00;
    volatile unsigned char data1 = 0xFF;
    volatile unsigned char data2 = 0xFF;
    clrscr();

    VALLOC vstate;
    // VAInit(&vstate);
    SetPolyphony(&vstate, 18);
    NVOICE nVoice;
    ESSEnterNative();
    delay(20);
    for (int c=0; c<18; c++) {
	ESSPrgPlaceholder(c);
    }
    printf("Sniffing the seat of your pants on 0x330\nPress ESC to quit\n");

    // Wake up MPU-401 into UART mode
    outp(MIDI_STATUS, 0x3F);
    delay(100);

while (1){ // ESC to quit
	if(!(inp(MIDI_STATUS) & 0x80)) {
	last_byte = inp(MIDI_DATA);
	byte_ready = 1;
		}
	if(byte_ready) {
		byte_ready = 0;
		if (pendingData == 2) {
			if(last_byte == 0xFF) {
				ESSPanic();
				VaPanic(&vstate);
			}
			else if((last_byte & 0x80) == 0x80) {
				status = last_byte & 0xF0;
				pendingData --;
			}
		} else if (pendingData == 1) {
			data1 = last_byte;
			pendingData --;
		}
		else {
			data2 = last_byte;
			//printf("0x%02x 0x%02x 0x%02x\n", status, data1, data2);
			switch (status) {
				case 0x80:
				DeallocVoice(&vstate, &nVoice, data1);
				ESSKeyOff(nVoice.ch);
				break;
				case 0x90:
				AllocVoice(&vstate, &nVoice, data1);
				if (nVoice.steal) ESSKeyOff(nVoice.ch);
				ESSKeyOn(nVoice.ch, data1);
				//printf("squark %02x\n", data1);
				break;
				case 0xB0:
				switch (data1) {
					case 0x7B:
					ESSPanic();
					VaPanic(&vstate);
					break;
				}
				break;
			}
			data2 = 0xFF;
			data1 = 0xFF;
			pendingData = 2;
		}
		//gotoxy(0,1);printf("0x%02x ", last_byte);
		//outp(MIDI_DATA,last_byte);
		}
	if(kbhit()) break;
	}
}
