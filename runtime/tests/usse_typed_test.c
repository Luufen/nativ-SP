/*
 * Synthetic fixture for typed F16 register lanes in the GPU translator (RECOMP_GPU_TYPED).
 *
 * usse_spirv.c keeps every register as packed uint words, so each F16 component a fragment program writes is converted
 * float -> half in software (24 instructions with the default `masked` conversion), inserted into its word with a
 * bit-field insert, and converted back on every read. With RECOMP_GPU_TYPED=1 a word of a split bank that the program
 * only ever addresses as F16 lanes is held as two Function float variables instead; a word some instruction also
 * addresses another way (as a raw 32-bit word, another lane type) stays packed, and so does everything when the option
 * is off.
 *
 * No program bytes of any title: the fragment layout (a COLOR0 iterator packed as F16 into PA0-1, the colour read back
 * from PA0-1 as F16) is filled in by hand and the one instruction is a hand-encoded VBW (as usse_regsplit_test.c).
 * Checks, all on the emitted module's instructions (no GPU):
 *  - option off: the F16 writes go through PackHalf2x16 and OpBitFieldInsert (the fail-before state of the typed checks);
 *  - RECOMP_GPU_TYPED=1: no PackHalf2x16, no bit-field insert or extract, four float lanes as Function variables, and the
 *    module is under two thirds of the size; modes 2 and 3 translate too (2 rounds with one PackHalf2x16 a lane);
 *  - a VBW that reads PA0 as a raw word keeps PA0 packed (its two lanes still inserted) while PA1 is typed;
 *  - a program with no F16 lane at all gives the same module bytes with the option on as off;
 *  - with SPIRV_VAL=<spirv-val>, the validator accepts every module (SPIRV_TMP=<dir> for the files, default /tmp).
 * What executes on a GPU is covered by the replay comparison recorded with the change, not here.
 *
 *     cc -O1 -g -Wall -D_GNU_SOURCE -I ../gfx -I ../core -I ../../recompiler -I ../.. usse_typed_test.c ../gfx/usse.c ../gfx/usse_spirv.c -o /tmp/usse_typed_test -lm && /tmp/usse_typed_test
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "usse.h"
#include "usse_internal.h"
#include "usse_spirv.h"

uint8_t *recomp_mem;
uint32_t recomp_watch_lo, recomp_watch_hi;   /* rt.h's write-watch: disabled */
void recomp_watch_write(uint32_t a, uint32_t v, int width) { (void)a; (void)v; (void)width; }

static int checks, failed;
static void ck(int cond, const char *what) { checks++; printf("%-100s %s\n", what, cond ? "ok" : "FAIL"); if (!cond) failed++; }

#define GXP_ADDR 0x10000000u
#define CODE_OFF 128
static void put32(uint32_t a, uint32_t v) { memcpy(recomp_mem + a, &v, 4); }
static void put64(uint32_t a, uint64_t v) { memcpy(recomp_mem + a, &v, 8); }
static UsseProgram *load(const uint64_t *w, int n) {   /* a synthetic GXP (usse.c's header layout, as usse_regsplit_test.c) */
	static uint32_t seq;
	uint32_t g = GXP_ADDR + (++seq) * 0x10000;
	memset(recomp_mem + g, 0, CODE_OFF + 8 * (size_t)n + 64);
	put32(g + 8, CODE_OFF + 8 * (uint32_t)n);
	put32(g + 20, 1);                 /* fragment program */
	put32(g + 48, 16);
	put32(g + 60, (uint32_t)n);
	put32(g + 64, CODE_OFF - 64);
	for (int i = 0; i < n; i++) put64(g + CODE_OFF + 8 * (uint32_t)i, w[i]);
	return usse_decode_uncached(g);
}
/* VBW "dst = src1 | imm 0", one 32-bit word (field layout: usse_regsplit_test.c). Banks: TEMP 0, PA 2, SA 3 */
static uint64_t vbw_or(int dbank, int dnum, int sbank, int snum) {
	uint64_t w = 1ull << 62;
	w |= 2ull << 59 | 1ull << 35;                           /* op1 2 with op2: OR */
	w |= 1ull << 48;                                        /* src2 extended bank: IMM */
	w |= (uint64_t)(dbank & 3) << 32 | (uint64_t)(sbank & 3) << 30 | 2ull << 28;
	w |= (uint64_t)(dnum & 0x7F) << 21 | (uint64_t)(snum & 0x7F) << 7;
	return w;
}

typedef struct { int words, pack_half, unpack_half, bf_insert, bf_extract, fn_vars; } Shape;
static Shape shape_of(const SpirvModule *m) {
	Shape s; memset(&s, 0, sizeof s); s.words = (int)m->nwords;
	for (uint32_t i = 5; i < m->nwords; ) {
		uint32_t wc = m->words[i] >> 16, op = m->words[i] & 0xFFFF;
		if (!wc) break;
		if (op == 12 && wc >= 5) { if (m->words[i + 4] == 58) s.pack_half++; else if (m->words[i + 4] == 62) s.unpack_half++; }   /* OpExtInst GLSL.std.450 */
		else if (op == 201) s.bf_insert++;
		else if (op == 202 || op == 203) s.bf_extract++;
		else if (op == 59 && wc >= 4 && m->words[i + 3] == 7) s.fn_vars++;   /* OpVariable, Function storage */
		i += wc;
	}
	return s;
}
static int spirv_val(const SpirvModule *m, const char *name) {
	const char *val = getenv("SPIRV_VAL");
	if (!val || !*val) return -1;
	const char *dir = getenv("SPIRV_TMP"); char path[512], cmd[1200];
	snprintf(path, sizeof path, "%s/typed_%s.spv", dir && *dir ? dir : "/tmp", name);
	FILE *f = fopen(path, "wb"); if (!f) return 0;
	fwrite(m->words, 4, (size_t)m->nwords, f); fclose(f);
	snprintf(cmd, sizeof cmd, "\"%s\" --target-env vulkan1.1 \"%s\"", val, path);
	return system(cmd) == 0;
}
/* the colour iterator into PA0-1 in `storage` (1 F16, 0 F32: PA0-3) and the colour read back from there in `type` */
static SpirvModule translate(const uint64_t *w, int n, int typed, int storage, int type, const char *name) {
	UsseProgram *p = load(w, n);
	UsseFragLayout fl; memset(&fl, 0, sizeof fl);
	fl.niters = 1; fl.iters[0].semantic = 10; fl.iters[0].storage = storage; fl.iters[0].comps = 4; fl.iters[0].pa = 0;
	fl.color_pa_start = 0; fl.color_type = type; fl.color_comps = 4;
	uint32_t tex[256] = {0}; int units[16] = {0}, nsmp = 0;
	usse_spirv_set_canonical_varyings(1);   /* (as gfx_gpu.c: a fragment module needs no vertex layout) */
	usse_spirv_set_typed(typed);
	SpirvModule m = usse_spirv_translate(p, 0, &fl, tex, 16, units, &nsmp, type == TY_F16 ? 1 /*RGBA16F*/ : 2 /*RGBA32F*/, 0, 0, 0);
	usse_spirv_set_typed(-1);
	char what[200]; snprintf(what, sizeof what, "[%s] translates%s%s", name, m.ok ? "" : ": ", m.ok ? "" : m.err); ck(m.ok && m.nwords > 0, what);
	if (m.ok) { int v = spirv_val(&m, name); if (v >= 0) { snprintf(what, sizeof what, "[%s] spirv-val accepts the module (%u words)", name, m.nwords); ck(v == 1, what); } }
	usse_program_free(p);
	return m;
}

/* A sampled iterator on unit 3 exercises the two dynamic correction branches independently. */
static void check_srgb_branches(const uint64_t *code) {
	static const uint32_t masks[] = { UINT32_MAX, 1u << 3, 1u << 19, 0, (1u << 2) | (1u << 18) };
	static const int expected[] = { 6, 3, 3, 0, 0 };
	static const char *names[] = { "srgb_both", "srgb_decode", "srgb_encode", "srgb_none", "srgb_unused_unit" };
	UsseProgram *prog = load(code, 1);
	UsseFragLayout fl = {0};
	fl.niters = 1;
	fl.iters[0].is_tex = 1; fl.iters[0].tex_unit = 3; fl.iters[0].result_fmt = 2;
	fl.color_type = TY_F16; fl.color_comps = 4;
	uint32_t sa[256] = {0};
	for (unsigned k = 0; k < sizeof masks / sizeof masks[0]; k++) {
		int units[16], nsmp = 0;
		usse_spirv_set_srgb_possible(masks[k]);
		SpirvModule m = usse_spirv_translate(prog, 0, &fl, sa, 16, units, &nsmp, 1, 0, 0, 0);
		int pow = 0;
		for (uint32_t i = 5; m.ok && i < m.nwords; i += m.words[i] >> 16) {
			uint32_t wc = m.words[i] >> 16;
			if (!wc) break;
			if ((m.words[i] & 0xFFFF) == 12 && wc >= 5 && m.words[i + 4] == 26) pow++;
		}
		char what[160];
		snprintf(what, sizeof what, "%s: sampler %d, %d sRGB powers (want %d)", names[k], nsmp ? units[0] : -1, pow, expected[k]);
		ck(m.ok && nsmp == 1 && units[0] == 3 && pow == expected[k], what);
		if (m.ok) { int valid = spirv_val(&m, names[k]); if (valid >= 0) ck(valid == 1, names[k]); }
		usse_spirv_free(&m);
	}
	usse_spirv_set_srgb_possible(UINT32_MAX);
	usse_program_free(prog);
}

int main(void) {
	recomp_mem = mmap(0, 1ull << 32, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
	if (recomp_mem == MAP_FAILED) { perror("mmap"); return 2; }
	unsetenv("RECOMP_GPU_F16");   /* the default (masked) conversion */
	char what[240];
	const uint64_t plain[1] = { vbw_or(0, 0, 3, 0) };    /* r0 = sa0: touches no colour word */
	const uint64_t mixed[1] = { vbw_or(0, 0, 2, 0) };    /* r0 = pa0: PA0 read as one raw 32-bit word */

	SpirvModule off = translate(plain, 1, 0, 1, TY_F16, "f16_off"), on = translate(plain, 1, 1, 1, TY_F16, "f16_typed1");
	Shape so = shape_of(&off), sn = shape_of(&on);
	snprintf(what, sizeof what, "option off: %d PackHalf2x16, %d bit-field inserts, %d Function words (want >=4, 4, 3)", so.pack_half, so.bf_insert, so.fn_vars);
	ck(so.pack_half >= 4 && so.bf_insert == 4 && so.fn_vars == 3, what);
	snprintf(what, sizeof what, "RECOMP_GPU_TYPED=1: %d PackHalf2x16, %d inserts, %d extracts, %d UnpackHalf2x16 (want 0 0 0 0)", sn.pack_half, sn.bf_insert, sn.bf_extract, sn.unpack_half);
	ck(!sn.pack_half && !sn.bf_insert && !sn.bf_extract && !sn.unpack_half, what);
	snprintf(what, sizeof what, "RECOMP_GPU_TYPED=1: %d Function variables (want 5: four float lanes and r0)", sn.fn_vars);
	ck(sn.fn_vars == 5, what);
	snprintf(what, sizeof what, "RECOMP_GPU_TYPED=1: module %d words against %d (want under two thirds)", sn.words, so.words);
	ck(sn.words * 3 < so.words * 2, what);

	SpirvModule m2 = translate(plain, 1, 2, 1, TY_F16, "f16_typed2"), m3 = translate(plain, 1, 3, 1, TY_F16, "f16_typed3");
	Shape s2 = shape_of(&m2), s3 = shape_of(&m3);
	snprintf(what, sizeof what, "RECOMP_GPU_TYPED=2: %d PackHalf2x16 and %d UnpackHalf2x16 (one pair a lane write: 4 4), no inserts (%d)", s2.pack_half, s2.unpack_half, s2.bf_insert);
	ck(s2.pack_half == 4 && s2.unpack_half == 4 && !s2.bf_insert, what);
	snprintf(what, sizeof what, "RECOMP_GPU_TYPED=3: module %d words, no larger than mode 1's %d", s3.words, sn.words);
	ck(m3.ok && s3.words <= sn.words && !s3.pack_half, what);

	SpirvModule mx = translate(mixed, 1, 1, 1, TY_F16, "f16_mixed_typed1");
	Shape sx = shape_of(&mx);
	snprintf(what, sizeof what, "PA0 also read as a raw word: %d inserts (want 2: PA0 stays packed), %d Function variables (want 4: pa0, two lanes, r0)", sx.bf_insert, sx.fn_vars);
	ck(sx.bf_insert == 2 && sx.fn_vars == 4, what);

	SpirvModule f0 = translate(plain, 1, 0, 0, TY_F32, "f32_off"), f1 = translate(plain, 1, 1, 0, TY_F32, "f32_typed1");
	snprintf(what, sizeof what, "no F16 lane: the option changes no byte of the module (%u and %u words)", f0.nwords, f1.nwords);
	ck(f0.ok && f1.ok && f0.nwords == f1.nwords && !memcmp(f0.words, f1.words, (size_t)f0.nwords * 4), what);

	SpirvModule off2 = translate(plain, 1, 0, 1, TY_F16, "f16_off_again");
	ck(off.ok && off2.ok && off.nwords == off2.nwords && !memcmp(off.words, off2.words, (size_t)off.nwords * 4), "option off after typed translations: the same module bytes as before");

	usse_spirv_free(&off); usse_spirv_free(&on); usse_spirv_free(&m2); usse_spirv_free(&m3); usse_spirv_free(&mx); usse_spirv_free(&f0); usse_spirv_free(&f1); usse_spirv_free(&off2);
	check_srgb_branches(plain);
	printf("%d checks, %d failed\n", checks, failed);
	return failed ? 1 : 0;
}
