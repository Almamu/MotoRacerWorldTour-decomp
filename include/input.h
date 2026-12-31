/* The developers' pad and memory card layer (src/<target>/input/,
 * docs/source_files.md, "The pad layer"): the game's own C++, linked among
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

/* The layer's classes, all static (there's one set of pads): the handlers'
 * events (InputEvents), the analog sticks (InputSticks), the buttons read
 * (InputButtons), the layer and its ports (Input) and the vibration
 * (InputRumble).
 *
 * Their data is the original's: the initialized members' .data in the order
 * they're defined (pad.cpp and padana.cpp in the game, padinfo.cpp in the
 * boot executable), the uninitialized ones' .bss in the reverse of the order
 * they're declared here (cc1plus writes them so). So the classes with .bss
 * are declared in the reverse of its order, and each one's uninitialized
 * members from its last: InputEvents' (the last in the boot executable's
 * .bss, and in the game's second object's, padana.cpp), InputSticks',
 * InputButtons' (in the game defined by padtypes.cpp, whose .bss follows
 * padana's), Input's (the first; the game's first object's). A word nothing
 * reads is a member of its own. */

/* The handlers' events: each port's buttons' presses and releases to its
 * handler's callbacks, and the frame's poll */
class InputEvents {
public:
  /* .data */
  static int s_stopAtFirst;  /* stop at the first callback */
  static int s_buttonBits[]; /* each callback's button */
  static unsigned short s_digitalHeld[INPUT_PORTS]; /* buttons held */
  static unsigned short s_analogHeld[INPUT_PORTS];  /* on analog pads */
  static unsigned char s_pollMask; /* the ports polled, a bit each */
  static InputHandler *s_handlers; /* the handlers last polled */
  /* .bss, from the last */
  static void *s_context;       /* the handlers' context */
  static InputPads *s_lastPads; /* a port's types looked at again */

  /* A port's digital or analog buttons to its handler's callbacks (test:
   * only whether one is held); whether one was */
#ifdef TARGET_SCES
  static int Digital(int port, InputHandler *handler, void *context);
  static int Analog(int port, InputHandler *handler, void *context);
#else
  static int Digital(int port, InputHandler *handler, void *context, int test);
  static int Analog(int port, InputHandler *handler, void *context, int test);
#endif
  /* All of a port's digital or analog buttons released to its handler */
  static void ReleaseDigital(int port, InputHandler *handler, void *context);
  static void ReleaseAnalog(int port, InputHandler *handler, void *context);
  /* Every port's buttons released, when the handlers change (handlers: an
   * InputHandler per port; the game's modules pass tables of their own types
   * with its layout) */
  static void ReleaseAll(void *handlers, void *context);
  /* The frame's poll: a change of handlers, each port's change of type, its
   * actuators once it's ready, and its buttons' events; whether a callback
   * ran */
  static int Poll(void *handlers, void *context);
  /* Whether no button is held on any port */
  static int NoneHeld(void);
  /* The boot executable's: stopping at the first callback */
  static void SetStopAtFirst(int stop);
};

/* The analog sticks: each port's axes' centre, dead zone and scale (the axes
 * in INPUT_AXIS_*'s order), and a port's state read with them */
class InputSticks {
public:
  /* .bss, from the last */
  static int s_centre[INPUT_PORTS][INPUT_AXES];
  static int s_stateSpare;    /* unread */
  static InputAnalog s_state; /* Read's result */
  static int s_scale[INPUT_PORTS][INPUT_AXES];
  static int s_deadZone[INPUT_PORTS][INPUT_AXES];

  /* For every port in use; 1 */
  static int SetScale(int leftX, int leftY, int rightX, int rightY);
  static int SetCentre(int leftX, int leftY, int rightX, int rightY);
  static int SetDeadZone(int leftX, int leftY, int rightX, int rightY);
  /* An analog pad's buttons and axes, or 0 */
  static InputAnalog *Read(int port);
};

/* A port's buttons, read from its buffer (a set bit for a held button) */
class InputButtons {
public:
  /* .bss, from the last: words nothing reads, then Read's result */
  static int s_spareWord;
  static unsigned short s_spare;
  static unsigned short s_buttons;

  /* A port's buttons (a digital pad's only when digital), or 0 */
  static unsigned short *Read(int port, int digital);
  /* The boot executable's: both ports' (port 1's in the high half) */
  static int ReadBoth(void);
};

/* The layer and its ports: starting and stopping the pads (and the game's
 * memory cards), the ports' buffers, the controllers found and their modes */
class Input {
public:
  /* .data */
  static int s_started;                /* Start ran */
  static int s_multitap;               /* Start's argument, kept */
  static int s_multitapPorts[];        /* a multitap's slots (unread) */
  static InputPorts s_defaultPorts;    /* the ports' numbers */
  static int s_portSpare[];            /* unread */
  static int s_portModes[INPUT_PORTS]; /* each port's controller mode */
  static int s_mainModes[INPUT_PORTS]; /* a main mode to set, or -1 */
  static int s_ready;                  /* Init found the controllers */
  static int s_modes;                  /* INPUT_MODE_*: the types taken */
  /* .bss, from the last */
  static InputPads s_toldTypes; /* the types the handlers were last told */
  static int s_portCountSpare;  /* unread */
  static int s_portCount;       /* the ports in use */
  static InputPorts s_ports;    /* the ports' numbers, Start's copy */
  static int s_motorsSpare;     /* unread */
  /* each port's motors' levels: the actuators' data Start gives PadSetAct,
   * InputRumble::Set sets */
  static InputMotors s_motors[INPUT_PORTS];
  static InputPads s_pads;           /* the controllers found */
  static PadBuf *s_portBufs;         /* the ports' buffers (s_bufs) */
  static PadBuf s_bufs[INPUT_PORTS]; /* PadInitDirect's buffers */

  /* Starting and stopping: the pads (and the game's memory cards) with ports
   * ports in use, multitap 0 (anything else isn't taken); Init takes the
   * controllers found too, the boot executable's Quit stops once Init ran */
  static int Start(int multitap, int ports);
  static int Init(int multitap, int ports);
  static int Stop(void);
  static int Quit(void);
  /* The controllers found and counted, a port's checked again */
  static InputPads *FindPads(void);
  static InputPads *CheckPort(int port);
  static int CountPads(void);
  /* A port's mode, its main mode set (analog or not, INPUT_MAIN_MODE_TRIES
   * tries) and its buffer when a controller answered there */
  static int PortMode(int port);
  static int SetMainMode(int port, int mode);
  static PadBuf *PortBuffer(int port);
  /* The modes taken and the ports used */
  static void SetModes(int flags);
  static int SetPortCount(int ports);
};

/* The vibration: which controllers vibrate, whether a port's can, and its
 * motors' levels (InputMotors::both) */
class InputRumble {
public:
  /* .data */
  static unsigned char s_actAlign[]; /* the actuators' alignment */
  static int s_modes;                /* INPUT_RUMBLE_*: those that vibrate */

  static void SetModes(int flags);
  static int Can(int port);
  static int Set(int port, int level);
};

#endif
