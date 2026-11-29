#ifndef MXDIRT_SIGSCAN_H
#define MXDIRT_SIGSCAN_H
/* fork: finds the byte signatures the mod already checks at fixed RVAs anywhere in the loaded image, read-only, for
   the log: does the signature sit at its fixed RVA, how many times does it occur, where (a port aid for a game update;
   the mod keeps using the fixed RVAs). Code that moved has new rel32 / RIP displacements, so a second search skips
   them (heuristic: 4 bytes after E8/E9, 0F 80..8F and a RIP-relative ModRM of common opcodes). */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
typedef struct { const char *name; uint32_t rva; const unsigned char *bytes; uint32_t len; } MxSig;
enum { MXS_MAX = 64, MXS_LIST = 4 };
/* mask[i]=1: byte i is compared */
static inline void mxs_mask(const unsigned char *b, uint32_t n, unsigned char *mask) {
  memset(mask, 1, n);
  for (uint32_t i = 0; i < n; i++) {
    uint32_t skip = 0, at = 0;
    if (b[i] == 0xe8 || b[i] == 0xe9) { skip = 4; at = i + 1; }
    else if (b[i] == 0x0f && i + 1 < n && (b[i + 1] & 0xf0) == 0x80) { skip = 4; at = i + 2; }
    else if (i + 1 < n && (b[i + 1] & 0xc7) == 0x05 &&
             (b[i] == 0x8b || b[i] == 0x89 || b[i] == 0x8d || b[i] == 0xf7 || b[i] == 0x83 || b[i] == 0x3b || b[i] == 0x03 || b[i] == 0x2b || b[i] == 0x39)) { skip = 4; at = i + 2; }
    for (uint32_t k = at; skip && k < at + skip && k < n; k++) mask[k] = 0;
    if (skip) i = at + skip - 1;
  }
}
static inline int mxs_eq(const unsigned char *p, const unsigned char *b, const unsigned char *mask, uint32_t n) {
  for (uint32_t i = 0; i < n; i++) if ((!mask || mask[i]) && p[i] != b[i]) return 0;
  return 1;
}
/* hits in [base, base+n): count, the first MXS_LIST RVAs, and whether one is the fixed RVA */
static inline size_t mxs_find(const unsigned char *base, size_t n, size_t image_off, const MxSig *s, const unsigned char *mask,
                              uint32_t *list, size_t *listed, int *at_fixed) {
  size_t hits = 0;
  if (s->len == 0 || n < s->len) return 0;
  for (size_t i = 0; i + s->len <= n; i++) {
    const unsigned char *p = memchr(base + i, s->bytes[0], n - s->len + 1 - i);
    if (!p) break;
    i = (size_t)(p - base);
    if (!mxs_eq(p, s->bytes, mask, s->len)) continue;
    const uint32_t rva = (uint32_t)(image_off + i);
    if (rva == s->rva) *at_fixed = 1;
    if (*listed < MXS_LIST) list[(*listed)++] = rva;
    hits++;
  }
  return hits;
}
#ifdef _WIN32
/* every readable committed region of the image (a page that cannot be read is skipped, never touched) */
static inline void mxs_scan(const unsigned char *image, size_t image_size, const MxSig *s, int masked, size_t *hits,
                            uint32_t *list, size_t *listed, int *at_fixed) {
  unsigned char mask[MXS_MAX];
  if (masked) mxs_mask(s->bytes, s->len, mask);
  *hits = 0; *listed = 0; *at_fixed = 0;
  for (size_t off = 0; off < image_size;) {
    MEMORY_BASIC_INFORMATION mb;
    if (!VirtualQuery(image + off, &mb, sizeof(mb)) || !mb.RegionSize) break;
    size_t len = (size_t)((const unsigned char *)mb.BaseAddress + mb.RegionSize - (image + off));
    if (off + len > image_size) len = image_size - off;
    const DWORD rd = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    if (mb.State == MEM_COMMIT && (mb.Protect & rd) && !(mb.Protect & PAGE_GUARD))
      *hits += mxs_find(image + off, len, off, s, masked ? mask : NULL, list, listed, at_fixed); /* (a signature across two regions is missed) */
    off += len;
  }
}
/* one JSON line: per signature, exact and masked hits, whether the fixed RVA is one, up to 4 RVAs (masked search) */
static inline void mxs_log(FILE *f, const char *plugin, const unsigned char *image, size_t image_size, const MxSig *t, size_t k) {
  if (!f) return;
  fprintf(f, "{\"kind\":\"signature_scan\",\"plugin\":\"%s\",\"image_bytes\":%llu,\"sites\":[", plugin, (unsigned long long)image_size);
  for (size_t j = 0; j < k; j++) {
    size_t he, hm, le, lm; uint32_t list[MXS_LIST], unused[MXS_LIST]; int fe, fm;
    if (t[j].len > MXS_MAX) continue;
    mxs_scan(image, image_size, t + j, 0, &he, unused, &le, &fe);
    mxs_scan(image, image_size, t + j, 1, &hm, list, &lm, &fm);
    fprintf(f, "%s{\"name\":\"%s\",\"fixed\":\"0x%x\",\"len\":%u,\"exact_hits\":%llu,\"exact_at_fixed\":%d,\"masked_hits\":%llu,\"masked_at_fixed\":%d,\"unique_at_fixed\":%d,\"found\":[",
            j ? "," : "", t[j].name, t[j].rva, t[j].len, (unsigned long long)he, fe, (unsigned long long)hm, fm, hm == 1 && fm);
    for (size_t i = 0; i < lm; i++) fprintf(f, "%s\"0x%x\"", i ? "," : "", list[i]);
    fprintf(f, "]}");
  }
  fprintf(f, "]}\n");
  fflush(f);
}
#endif
#endif
