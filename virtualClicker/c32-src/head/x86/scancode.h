// these are scancodes for my belgian azerty keyboard
#ifndef __SCANCODE_H
#define __SCANCODE_H

#define sc(x) x##_SCANCODE

enum scancodes {
	sc(ESC)=1,
	sc(A)=16,
	sc(Q)=30,
	sc(W)=44,
	sc(F1)=59,sc(F2),sc(F3),sc(F4),
	sc(F5)=63,sc(F6),sc(F7),sc(F8),
	sc(F9)=67,sc(F10),
	sc(F11)=87,sc(F12),
	sc(ENTER)=28,
	sc(SHIFT)=42,sc(RSHIFT)=54,
	sc(ALT)=56,sc(CTRL)=29,
	sc(SYSREQ)=55,
	sc(PGUP)=73,
	sc(PGDN)=81,sc(HOME)=71,sc(END)=79,
	sc(INSERT)=82,sc(DELETE)=83,
	sc(PLUS)=78,sc(MINUS)=74,
	sc(MVUP)=72,sc(MVDN)=80,sc(MVLF)=75,sc(MVRG)=77,
	sc(SPACE)=57,
};


//#undef sc

#endif
