/* Host test of ttprobe2's key taking. cc -std=gnu99 -DOP1_HOST -I test/mock -I $SDK test/host2.c -o test/host2 */
#include <stdio.h>
#include <string.h>
#include "../ttprobe2/ttprobe2.c"
static char last[64]; void op1_toast(const char *t) { strncpy(last, t, 63); }
static int fails;
#define CHECK(c, m) do { if (!(c)) { fails++; printf("FAIL %d %s\n", __LINE__, m); } } while (0)
static int key(int code, int pressed, int mode) { op1_input in = { OP1_IN_KEY, (uint8_t)code, (uint8_t)pressed, 0, 0, (int16_t)mode, 0 }; return tt2_input(&in); }
int main(void)
{
    const int K1 = 0x27, K2 = 0x30, K3 = 0x16;                  /* keyboard keys 0, 14, 10 */
    CHECK(key(K1, 1, 2) == 0, "note before s6 plays");
    CHECK(key(K_S6, 1, 2) == 0, "s6 goes on");
    CHECK(key(K2, 1, 2) == 1, "note with s6 taken"); tt2_service(); printf("%s\n", last);
    CHECK(strcmp(last, "tape key15 dn taken") == 0, "toast");
    CHECK(key(K1, 0, 2) == 0, "sounding key's up must pass");
    CHECK(key(K3, 1, 2) == 1, "second taken");
    CHECK(key(K_S6, 0, 2) == 0, "s6 up goes on"); tt2_service(); printf("%s\n", last);
    CHECK(strcmp(last, "s6 up: took dn2 up0 held2 pass1") == 0, "summary");
    CHECK(key(K2, 0, 2) == 1, "taken key's up after s6 up is taken");
    CHECK(key(K3, 0, 2) == 1, "taken key's up after s6 up is taken");
    CHECK(key(K2, 1, 2) == 0 && key(K2, 0, 2) == 0, "after: notes play again");
    CHECK(key(K_S6, 1, 3) == 0 && key(K1, 1, 3) == 1 && key(K1, 0, 3) == 1, "mixer");
    key(K_S6, 0, 3);
    CHECK(key(K_S6, 1, 0) == 0 && key(K1, 1, 0) == 0 && key(K1, 0, 0) == 0, "synth mode: untouched");
    key(K_S6, 0, 0);
    printf(fails ? "%d FAILED\n" : "all passed\n", fails); return fails != 0;
}
