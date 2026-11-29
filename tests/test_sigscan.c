/* fork: the signature search (mxdirt_sigscan.h): exact vs masked hits, the fixed RVA, rel32 / RIP displacements skipped.
     zig cc -std=c11 -I src/shared tests/test_sigscan.c -o build/test_sigscan.exe && build/test_sigscan.exe */
#include <assert.h>
#include "mxdirt_sigscan.h"
int main(void) {
  /* mov ecx,ebx; call rel32; cmp dword [rip+disp],0; je +17 - the frame call window */
  static const unsigned char sig[] = {0x8b,0xcb,0xe8,0xcb,0x40,0x17,0x00,0x83,0x3d,0x18,0x01,0x43,0x00,0x00,0x74,0x17};
  unsigned char mask[sizeof(sig)];
  mxs_mask(sig, sizeof(sig), mask);
  for (int i = 3; i < 7; i++) assert(!mask[i]);   /* call rel32 */
  for (int i = 9; i < 13; i++) assert(!mask[i]);  /* RIP displacement */
  assert(mask[0] && mask[2] && mask[7] && mask[8] && mask[13] && mask[15]);
  static unsigned char img[4096];
  memcpy(img + 100, sig, sizeof(sig));                    /* the original */
  memcpy(img + 3000, sig, sizeof(sig)); img[3004] ^= 0x55; img[3010] ^= 0x22; /* moved: other displacements */
  MxSig s = {"t", 100, sig, sizeof(sig)};
  uint32_t list[MXS_LIST]; size_t n = 0; int fixed = 0;
  assert(mxs_find(img, sizeof(img), 0, &s, NULL, list, &n, &fixed) == 1 && fixed && list[0] == 100);
  n = 0; fixed = 0;
  assert(mxs_find(img, sizeof(img), 0, &s, mask, list, &n, &fixed) == 2 && fixed && list[1] == 3000);
  s.rva = 3000; n = 0; fixed = 0; img[100] = 0; /* moved only */
  assert(mxs_find(img, sizeof(img), 0, &s, mask, list, &n, &fixed) == 1 && fixed);
  assert(mxs_find(img, sizeof(img), 0, &s, NULL, list, &n, &fixed) == 0);
  puts("test_sigscan ok");
  return 0;
}
