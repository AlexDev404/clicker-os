/*
lifted from mega-tokyian post...
*/

#define INPUT_REG  0x60  // read only
#define OUTPUT_REG  0x60  // write only
#define CONTROL_REG 0x64  // write only
#define STATUS_REG  0x64  // read only

// Commands for the control register
#define WRITE_CONTROLLER        0x60
#define DISABLE_AUXILIARY_DEVICE 0xA7
#define ENABLE_AUXILIARY_DEVICE  0xA8
#define WRITE_AUXILIARY_DEVICE  0xD4

// Values for the controller
#define ENABLE_INTERRUPTS  0x47
#define DISABLE_INTERRUPTS 0x45

// Commands for the mouse
#define RESET_SCALING        0xE6
#define SET_SCALING          0xE7
#define SET_RESOLUTION        0xE8 // followed by resolution (1 byte)
#define SET_SAMPLE_RATE      0xF3 // followed by sample rate (1 byte)
#define ENABLE_DATA_TRANSFER  0xF4
#define DISABLE_DATA_TRANSFER 0xF5
#define SET_STANDARD          0xF6
#define RESET_MOUSE          0xFF
