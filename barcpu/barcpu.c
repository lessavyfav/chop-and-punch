/* barcpu: Chop And Punch (chopunch) with a CPU readout, for measuring on the OP-1. The pop-up shows the cycles a block in
 * thousands in the value's place (chopunch.c, TC_CPU). The same source as chopunch: packing copies ../chopunch/chopunch.c
 * in beside this file (DEVELOPING.md "barcpu"). It takes s6 as chopunch does, so only one of the two runs */
#define TC_CPU 1
#include "chopunch.c"
