/* minimal host mock for HEAVENS LFO's tests and page preview (the SDK's own harness/op1_host.h is not in the source
 * bundle); op1_plugin.h includes it with -DOP1_HOST. The test programs define what is extern here (harness.c). */
#ifndef HL_OP1_HOST_H
#define HL_OP1_HOST_H
#include <stdint.h>
#include <stdlib.h>
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c);
extern int16_t host_sine[8192];
#define OP1_SINE_TABLE host_sine
#define OP1_VOICE_BASE 0
#define OP1_VOICE_VEL host_vel
extern int16_t host_vel[8];
#define op1_node_set_transform(node, m9) ((void)(node), (void)(m9))
#define op1_raster() ((void *)1)
#define op1_raster_line(r, p0, p1, w, c) host_line((r), (p0), (p1), (w), (c))
#define op1_screen_draw(scr, dt) ((void)(scr), (void)(dt))
#define OP1_FX_MASTER 2
#endif
