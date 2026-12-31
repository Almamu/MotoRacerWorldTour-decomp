/* The developers' pad and memory card layer (src/<target>/input/,
 * docs/source_files.md, "The pad layer"): the game's own C, linked among
 * Sony's libraries. It starts the pads (and in the game the memory cards),
 * reads each port's buffer and controller type, scales the analog sticks and
 * hands every button's press and release to a handler's callbacks. Both
 * executables have a build of it, the boot executable's an older one
 * (TARGET_SCES: its event functions take no test flag, it has no rumble and
 * stops at the first callback on request). */
#ifndef INPUT_H
#define INPUT_H

#define INPUT_PORTS 2         /* the controller ports */
#define INPUT_DIGITAL_KEYS 15 /* a handler's digital buttons' callbacks */
#define INPUT_ANALOG_KEYS 16  /* and its analog pad's */
#define INPUT_AXES 4          /* the analog pad's axes */
#define INPUT_TYPE_SHIFT                                                       \
  4 /* PadBuf::type's controller type: its high nibble                         \
     */

/* A controller's type (PadBuf::type >> INPUT_TYPE_SHIFT, InputPads::type) */
enum {
  INPUT_TYPE_NONE = 0,
  INPUT_TYPE_DIGITAL = 4,  /* the digital pad */
  INPUT_TYPE_JOYSTICK = 5, /* the analog joystick */
  INPUT_TYPE_ANALOG = 7    /* the analog pad */
};

/* InputSetModes' flags: the controllers taken, by type */
enum {
  INPUT_MODE_DIGITAL = 0x04,  /* type 4, the digital pad */
  INPUT_MODE_JOYSTICK = 0x08, /* type 5, the analog joystick */
  INPUT_MODE_ANALOG = 0x10    /* type 7, the analog pad */
};

/* InputSetRumbleModes' flags: the controllers that vibrate */
enum {
  INPUT_RUMBLE_ACTUATORS = 0x01, /* a pad with actuators (PadInfoMode) */
  INPUT_RUMBLE_ANALOG = 0x02     /* a type 7 analog pad without them */
};

/* A controller's buttons, its first data halfword's bits (set when held:
 * the controller sends them inverted) */
enum {
  INPUT_BUTTON_SELECT = 0x0001,
  INPUT_BUTTON_L3 = 0x0002,
  INPUT_BUTTON_R3 = 0x0004,
  INPUT_BUTTON_START = 0x0008,
  INPUT_BUTTON_UP = 0x0010,
  INPUT_BUTTON_RIGHT = 0x0020,
  INPUT_BUTTON_DOWN = 0x0040,
  INPUT_BUTTON_LEFT = 0x0080,
  INPUT_BUTTON_L2 = 0x0100,
  INPUT_BUTTON_R2 = 0x0200,
  INPUT_BUTTON_L1 = 0x0400,
  INPUT_BUTTON_R1 = 0x0800,
  INPUT_BUTTON_TRIANGLE = 0x1000,
  INPUT_BUTTON_CIRCLE = 0x2000,
  INPUT_BUTTON_CROSS = 0x4000,
  INPUT_BUTTON_SQUARE = 0x8000
};

/* A button's event value (Ev::value) */
enum {
  INPUT_RELEASED = 0,  /* let go */
  INPUT_HELD = 0xFE,   /* still held */
  INPUT_PRESSED = 0xFF /* just pressed */
};

/* The analog sticks' axes: the index of each one's centre, dead zone and
 * scale, and of a handler's axis callbacks */
enum {
  INPUT_AXIS_LEFT_X,
  INPUT_AXIS_LEFT_Y,
  INPUT_AXIS_RIGHT_X,
  INPUT_AXIS_RIGHT_Y
};

/* The sticks' defaults: centred at 0x80, a dead zone of 0x1E either side, and
 * a scale of 0x100 (a position comes out as its distance past the dead zone,
 * times 0x100, over the scale) */
#define INPUT_DEFAULT_CENTRE 0x80
#define INPUT_DEFAULT_DEAD_ZONE 0x1E
#define INPUT_DEFAULT_SCALE 0x100

/* InputSetMainMode's tries, a wait of INPUT_MAIN_MODE_WAIT frames each */
#define INPUT_MAIN_MODE_TRIES 100
#define INPUT_MAIN_MODE_WAIT 10

/* A controller's buffer as PadInitDirect fills it (34 bytes per port). */
typedef struct {
  char status;        /* 0 when a controller answered */
  unsigned char type; /* its type in the high nibble (INPUT_TYPE_SHIFT) */
  union {
    unsigned short buttons;  /* the buttons, inverted (0: held) */
    unsigned char bytes[32]; /* then an analog pad's right stick's x and y,
                                and its left stick's */
  } data;
} PadBuf;

/* The analog sticks' bytes in PadBuf::data */
#define INPUT_DATA_RIGHT_X 2
#define INPUT_DATA_RIGHT_Y 3
#define INPUT_DATA_LEFT_X 4
#define INPUT_DATA_LEFT_Y 5

/* The controllers found: how many, each port's type (INPUT_TYPE_*, 0 for
 * none), and whether its actuators were set up (InputPoll) */
typedef struct {
  int count;
  signed char type[INPUT_PORTS];
  int ready[INPUT_PORTS];
} InputPads;

/* The ports' numbers for libpad (0x00 and 0x10) */
typedef struct {
  int port[INPUT_PORTS];
} InputPorts;

/* A port's two vibration motors' levels (PadSetAct's actuators), the first
 * one's in the low byte */
typedef union {
  unsigned char motor[2];
  unsigned short both;
} InputMotors;

/* What a handler's callback is given (the game's handlers are chunk_38's,
 * include/langimg/controls.h): the value (INPUT_PRESSED, INPUT_HELD,
 * INPUT_RELEASED, an axis' position or the controller's type), the port, and
 * the buttons held, just pressed, just let go and held before. */
typedef struct Ev {
  int value;
  int port;
  unsigned short held;
  unsigned short pressed;
  unsigned short released;
  unsigned short heldBefore;
} Ev;

/* A handler's callback: the event, the poll's context (the game's module),
 * and the handler's own datum (InputHandler::user) */
typedef void (*InputCallback)(Ev *event, void *context, void *user);

/* A port's handler (0x98 bytes): its callbacks for a change of the
 * controller's type, each digital and analog button (gInputButtonBits'
 * order: up, down, left, right, triangle, cross, square, circle, L1, L2, R1,
 * R2, start, select, L3), the axes (INPUT_AXIS_*) and any analog change.
 * InputPoll takes one per port. The digital callbacks' last, L3's, is
 * called first with every change too. */
typedef struct {
  void *user;
  InputCallback typeChanged;
  InputCallback digital[INPUT_DIGITAL_KEYS];
  InputCallback analog[INPUT_ANALOG_KEYS];
  InputCallback axis[INPUT_AXES];
  InputCallback analogChanged;
} InputHandler;

/* The analog pad's state as InputReadAnalog returns it: its buttons and the
 * axes' positions */
typedef struct {
  unsigned short buttons;
  int rightX;
  int rightY;
  int leftX;
  int leftY;
} InputAnalog;

/* The layer's data: the first object's (pad.c in the game, padinfo.c in the
 * boot executable), then the second's (padana.c; the boot executable's is one
 * object) */
extern int gInputStarted;                /* InputStart ran */
extern int gInputStartMultitap;          /* InputStart's argument, kept */
extern int gInputStopAtFirst;            /* stop at the first callback */
extern unsigned char gInputActAlign[];   /* the actuators' alignment */
extern int gInputButtonBits[];           /* each callback's button */
extern int gInputMultitapPorts[];        /* a multitap's slots (unused) */
extern InputPorts gInputDefaultPorts;    /* the ports' numbers */
extern int gInputPortModes[INPUT_PORTS]; /* each port's controller mode */
extern int gInputMainModes[INPUT_PORTS]; /* a main mode to set, or -1 */
extern int gInputReady;                  /* InputInit found the controllers */
extern unsigned short gInputDigitalHeld[INPUT_PORTS]; /* buttons held */
extern unsigned short gInputAnalogHeld[INPUT_PORTS];  /* on analog pads */
extern unsigned char gInputPollMask; /* the ports polled, a bit each */
extern int gInputModes;              /* INPUT_MODE_*: the types taken */
extern InputHandler *gInputHandlers; /* the handlers last polled */
extern int gInputRumbleModes;        /* INPUT_RUMBLE_*: those that vibrate */
/* The uninitialized ones in the order of their objects' .bss: GCC writes a
 * file's in the order they're first declared (the words nothing reads among
 * them). The boot executable's one object has InputButtons' result before
 * the sticks' tables, the game's second object after them. */
extern PadBuf gInputBufs[INPUT_PORTS]; /* PadInitDirect's buffers */
extern PadBuf *gInputPortBufs;         /* the ports' buffers (gInputBufs) */
extern InputPads gInputPads;           /* the controllers found */
extern InputMotors gInputMotors[INPUT_PORTS];
extern int gInputMotorsExtra;
extern InputPorts gInputPorts; /* the ports' numbers, InputStart's copy */
extern int gInputPortCount;    /* the ports in use */
extern int gInputPortCountExtra;
extern InputPads gInputToldTypes; /* the types the handlers were last told */
#ifdef TARGET_SCES
extern unsigned short gInputButtonsRead; /* InputButtons' result */
extern unsigned short gInputButtonsExtra[3];
#endif
extern int gInputDeadZone[INPUT_PORTS][INPUT_AXES];
extern int gInputScale[INPUT_PORTS][INPUT_AXES];
extern InputAnalog gInputAnalogState; /* InputReadAnalog's result */
extern int gInputAnalogExtra;
extern int gInputCentre[INPUT_PORTS][INPUT_AXES];
extern InputPads *gInputLastPads; /* a port's type looked at again */
extern void *gInputContext;       /* the handlers' context */
#ifndef TARGET_SCES
extern unsigned short gInputButtonsRead; /* InputButtons' result */
extern unsigned short gInputButtonsExtra[3];
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Starting and stopping: the pads (and the game's memory cards) with ports
 * ports in use, multitap 0 (anything else isn't taken); libpad's
 * communication */
int InputStart(int multitap, int ports);
int InputInit(int multitap, int ports);
int InputStop(void);
void InputStartCom(void);
void InputStopCom(void);
/* The controllers found and counted, a port's checked again, its mode, its
 * main mode set (analog or not, INPUT_MAIN_MODE_TRIES tries) and its buffer
 * when a controller answered there */
InputPads *InputFindPads(void);
InputPads *InputCheckPort(int port);
int InputCountPads(void);
int InputPortMode(int port);
int InputSetMainMode(int port, int mode);
PadBuf *InputPortBuf(int port);
/* The sticks' scale, centre and dead zone, for every port (INPUT_AXIS_*'s
 * order) */
int InputSetAnalogScale(int leftX, int leftY, int rightX, int rightY);
int InputSetAnalogCentre(int leftX, int leftY, int rightX, int rightY);
int InputSetDeadZone(int leftX, int leftY, int rightX, int rightY);
/* A port's buttons (a digital pad's only when digital), its analog state */
unsigned short *InputButtons(int port, int digital);
InputAnalog *InputReadAnalog(int port);
/* The handlers' events: a port's digital or analog buttons to its handler's
 * callbacks (test: only whether one is held), all of them released, every
 * port's released when the handlers change, and the frame's poll */
#ifdef TARGET_SCES
int InputDigitalEvents(int port, InputHandler *handler, void *context);
int InputAnalogEvents(int port, InputHandler *handler, void *context);
#else
int InputDigitalEvents(int port, InputHandler *handler, void *context,
                       int test);
int InputAnalogEvents(int port, InputHandler *handler, void *context, int test);
#endif
void InputDigitalRelease(int port, InputHandler *handler, void *context);
void InputAnalogRelease(int port, InputHandler *handler, void *context);
/* (handlers: an InputHandler per port; the game's modules pass tables of
 * their own types with its layout) */
void InputReleaseAll(void *handlers, void *context);
int InputPoll(void *handlers, void *context);
/* Whether no button is held on any port */
int InputNoneHeld(void);
/* The modes taken and the ports used */
void InputSetModes(int flags);
int InputSetPortCount(int ports);
/* Which controllers vibrate, whether a port's can, and its motors' levels
 * (InputMotors::both) */
void InputSetRumbleModes(int flags);
int InputCanRumble(int port);
int InputRumble(int port, int level);
/* The boot executable's: stopping at the first callback, both ports'
 * buttons (port 1's in the high half), and InputStop once InputInit ran */
void InputSetStopAtFirst(int stop);
int InputBothButtons(void);
int InputQuit(void);

#ifdef __cplusplus
}
#endif

#endif
