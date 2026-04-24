#pragma once

// trap-frame offset for every register it can store
#define _TF_X0	       	0
#define _TF_X1	       	8
#define _TF_X2	       	16
#define _TF_X3	       	24
#define _TF_X4	       	32
#define _TF_X5	       	40
#define _TF_X6	       	48
#define _TF_X7	       	56
#define _TF_X8	       	64
#define _TF_X9	       	72
#define _TF_X10			80
#define _TF_X11       	88
#define _TF_X12       	96
#define _TF_X13       	104
#define _TF_X14       	112
#define _TF_X15       	120
#define _TF_X16       	128
#define _TF_X17       	136
#define _TF_X18       	144
#define _TF_X19       	152
#define _TF_X20       	160
#define _TF_X21       	168
#define _TF_X22       	176
#define _TF_X23       	184
#define _TF_X24       	192
#define _TF_X25       	200
#define _TF_X26       	208
#define _TF_X27       	216
#define _TF_X28       	224
#define _TF_X29       	232
#define _TF_X30       	240

#define _TF_SP_EL0		248
#define _TF_ELR_EL1		256
#define _TF_SPSR_EL1	264

#define _TF_Q0	        272

#define _TF_SIZE		288