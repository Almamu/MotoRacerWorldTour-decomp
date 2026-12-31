/* The developers' pad and memory card layer (lib/psyq/<target>/input/): not
 * Sony's code, though it's linked among Sony's objects (docs/libraries.md). */
#ifndef INPUT_H
#define INPUT_H

/* A controller's buffer as PadInitDirect fills it (34 bytes per port). */
typedef struct {
  char status;        /* 0 when a controller answered */
  unsigned char type; /* its type in the high nibble */
  unsigned char data[32];
} PadBuf;

/* The controllers found: how many, and each port's type (0 for none). */
typedef struct {
  int n;
  char type[2];
} PadTypes;

/* The controllers found, as the poll keeps them: how many, each port's
 * type and its state (PadTypes is its start). */
typedef struct PadSys {
  int n;
  signed char type[4];
  int state[2];
} PadSys;

/* The two ports' numbers for libpad (0x00 and 0x10). */
typedef struct {
  int port[2];
} PadPorts;

/* What a handler's callback is given (pad2.h's handlers; the game's are
 * chunk_38's, include/langimg/controls.h): the value (0xFF pressed, 0 let go,
 * or an axis' value), the port, and the buttons now, pressed, let go and
 * before. */
typedef struct Ev {
  int val;
  int port;
  unsigned short cur;
  unsigned short pressed;
  unsigned short released;
  unsigned short old;
} Ev;

#ifdef __cplusplus
extern "C" {
#endif

/* The layer as the game calls it: started (the pads and the memory cards) and
 * stopped, the controllers found and counted, the modes taken and the ports
 * used (padsel.c), which controllers vibrate, whether a port's can, and its
 * motors' levels, the first in the low byte (padvib.c). The handlers' poll is
 * module.h's, as the modules call it. */
// InputSetModes' flags: the controllers taken, by type
enum {
  INPUT_MODE_DIGITAL = 0x04,  // type 4, the digital pad
  INPUT_MODE_JOYSTICK = 0x08, // type 5, the analog joystick
  INPUT_MODE_ANALOG = 0x10    // type 7, the analog pad
};
// InputSetRumbleModes' flags: the controllers that vibrate
enum {
  INPUT_RUMBLE_ACTUATORS = 0x01, // a pad with actuators (PadInfoMode)
  INPUT_RUMBLE_ANALOG = 0x02     // a type 7 analog pad without them
};

int InputInit(int a, int n);
int InputStop(void);
PadTypes *InputFindPads(void);
int InputCountPads(void);
void InputSetModes(int flags);
int InputSetPortCount(int n);
void InputSetRumbleModes(int flags);
int InputCanRumble(int port);
int InputRumble(int port, int level);

#ifdef __cplusplus
}
#endif

#endif
