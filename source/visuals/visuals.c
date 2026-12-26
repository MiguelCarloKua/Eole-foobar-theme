// Pixels for the lyrics backdrops and the cover flow of the Eole theme. Compiled to WebAssembly by build.sh, used by JSvisuals.js.
// Colours are 0xAARRGGBB in memory order B G R A. All memory is handed out by the script.
#include <wasm_simd128.h>
#define EXPORT(name) __attribute__((export_name(#name)))
typedef unsigned u32; typedef unsigned char u8; typedef v128_t V;
static u32* out; static int W, H;
static V *A, *B; static int bw, bh;
static inline float minf(float a, float b) { return a < b ? a : b; }
static inline float maxf(float a, float b) { return a > b ? a : b; }
static inline int mini(int a, int b) { return a < b ? a : b; }
static inline int maxi(int a, int b) { return a > b ? a : b; }
static inline float unit(float v) { return minf(1, maxf(0, v)); }
static inline int down(float v) { return (int)__builtin_floorf(v); }
static inline float root(float v) { return __builtin_sqrtf(v); }
static inline u32 mix(u32 a, u32 b, int k) { // k 0..256
	u32 rb = a & 0xFF00FF, g = a & 0xFF00;
	return 0xFF000000 | ((rb + (((b & 0xFF00FF) - rb) * k >> 8)) & 0xFF00FF) | ((g + (((b & 0xFF00) - g) * k >> 8)) & 0xFF00);
}
EXPORT(target) void target(u32* p, int w, int h) { out = p; W = w; H = h; }
EXPORT(layers) void layers(V* a, V* b, int w, int h) { A = a; B = b; bw = w; bh = h; __builtin_memset(a, 0, (unsigned)w * h * 16); __builtin_memset(b, 0, (unsigned)w * h * 16); }

/* ---- swirling pictures: the last picture is turned, zoomed and faded, then something new is drawn on it ---- */
EXPORT(again) void again(float xx, float xy, float x0, float yx, float yy, float y0, float keep) {
	V k = wasm_f32x4_splat(keep), none = wasm_f32x4_splat(0);
	for (int y = 0; y < bh; y++) {
		V* to = B + y * bw; float sx = xy * y + x0, sy = yy * y + y0;
		for (int x = 0; x < bw; x++, sx += xx, sy += yx) {
			if (!(sx >= 0 && sy >= 0 && sx < bw - 1 && sy < bh - 1)) { to[x] = none; continue; }
			int ix = (int)sx, iy = (int)sy; const V* p = A + iy * bw + ix; V fx = wasm_f32x4_splat(sx - ix), fy = wasm_f32x4_splat(sy - iy);
			V a = wasm_f32x4_add(p[0], wasm_f32x4_mul(wasm_f32x4_sub(p[1], p[0]), fx)), b = wasm_f32x4_add(p[bw], wasm_f32x4_mul(wasm_f32x4_sub(p[bw + 1], p[bw]), fx));
			to[x] = wasm_f32x4_mul(wasm_f32x4_add(a, wasm_f32x4_mul(wasm_f32x4_sub(b, a), fy)), k);
		}
	}
	V* t = A; A = B; B = t;
}
EXPORT(line) void line(float x0, float y0, float x1, float y1, float half, float r, float g, float b) {
	float glow = half + 3.5f, dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy; V c = wasm_f32x4_make(b, g, r, 0);
	int l = maxi(0, down(minf(x0, x1) - glow)), e = mini(bw - 1, down(maxf(x0, x1) + glow) + 1), t = maxi(0, down(minf(y0, y1) - glow)), f = mini(bh - 1, down(maxf(y0, y1) + glow) + 1);
	for (int y = t; y <= f; y++) for (int x = l; x <= e; x++) {
		float px = x - x0, py = y - y0, u = l2 > 0 ? unit((px * dx + py * dy) / l2) : 0; px -= u * dx; py -= u * dy;
		float d = px * px + py * py; if (d >= glow * glow) continue;
		d = root(d); float s = 1 - d / glow, v = maxf(unit(half + 0.5f - d), 0.3f * s * s);
		A[y * bw + x] = wasm_f32x4_pmax(A[y * bw + x], wasm_f32x4_mul(c, wasm_f32x4_splat(v)));
	}
}
EXPORT(blob) void blob(float cx, float cy, float rad, float r, float g, float b, float strong) {
	V c = wasm_f32x4_make(b, g, r, 0); float q = 1 / (rad * rad);
	for (int y = maxi(0, down(cy - rad)); y <= mini(bh - 1, down(cy + rad) + 1); y++) for (int x = maxi(0, down(cx - rad)); x <= mini(bw - 1, down(cx + rad) + 1); x++) {
		float k = 1 - ((x - cx) * (x - cx) + (y - cy) * (y - cy)) * q; if (k <= 0) continue;
		V* p = A + y * bw + x; *p = wasm_f32x4_add(*p, wasm_f32x4_mul(wasm_f32x4_sub(wasm_f32x4_mul(c, wasm_f32x4_splat(0.65f + 0.75f * k * k)), *p), wasm_f32x4_splat(minf(1, k * 2.4f) * strong)));
	}
}
EXPORT(puff) void puff(float cx, float cy, float rad, float r, float g, float b, float strong, float rim) { // light that adds up; rim 0 = a soft dot, 1 = a disc with a bright edge
	V c = wasm_f32x4_make(b * strong, g * strong, r * strong, 0); float q = 1 / (rad * rad);
	for (int y = maxi(0, down(cy - rad)); y <= mini(bh - 1, down(cy + rad) + 1); y++) for (int x = maxi(0, down(cx - rad)); x <= mini(bw - 1, down(cx + rad) + 1); x++) {
		float d2 = ((x - cx) * (x - cx) + (y - cy) * (y - cy)) * q; if (d2 >= 1) continue;
		float k = 1 - d2, edge = d2 - 0.62f, v = (1 - rim) * k * k + rim * (minf(1, k * 5) * (0.42f + 5.2f * maxf(0, 0.14f - edge * edge * 4)));
		A[y * bw + x] = wasm_f32x4_add(A[y * bw + x], wasm_f32x4_mul(c, wasm_f32x4_splat(v)));
	}
}
EXPORT(ring) void ring(float cx, float cy, float rad, float r, float g, float b, float fill, float edge, float wide) { // a light out of focus: a faint disc with a thin bright edge, wide in points
	V c = wasm_f32x4_make(b, g, r, 0); float q = 1 / wide, big = rad + 0.5f;
	for (int y = maxi(0, down(cy - rad)); y <= mini(bh - 1, down(cy + rad) + 1); y++) {
		float dy = y - cy, half = big * big - dy * dy; if (half <= 0) continue; half = root(half); V* p = A + y * bw;
		for (int x = maxi(0, down(cx - half) + 1); x <= mini(bw - 1, down(cx + half)); x++) {
			float in = rad - root((x - cx) * (x - cx) + dy * dy), k = 1 - (in < wide ? wide - in : in - wide) * q, v = in >= 2 * wide ? fill : fill * unit(in + 0.5f) + edge * maxf(0, k);
			p[x] = wasm_f32x4_add(p[x], wasm_f32x4_mul(c, wasm_f32x4_splat(v)));
		}
	}
}
EXPORT(ground) void ground(const V* c) { // the small picture filled with the colours of its four corners: left top, right top, left bottom, right bottom
	for (int y = 0; y < bh; y++) { V t = wasm_f32x4_splat((float)y / bh), l = wasm_f32x4_add(c[0], wasm_f32x4_mul(wasm_f32x4_sub(c[2], c[0]), t)), e = wasm_f32x4_add(c[1], wasm_f32x4_mul(wasm_f32x4_sub(c[3], c[1]), t)), s = wasm_f32x4_mul(wasm_f32x4_sub(e, l), wasm_f32x4_splat(1.f / bw)); for (int x = 0; x < bw; x++) { A[y * bw + x] = l; l = wasm_f32x4_add(l, s); } }
}
EXPORT(wipe) void wipe(float keep) { V k = wasm_f32x4_splat(keep); for (int i = 0; i < bw * bh; i++) A[i] = wasm_f32x4_mul(A[i], k); }
static const float grain[4][4] = {{-.47f, .03f, -.34f, .16f}, {.28f, -.22f, .41f, -.09f}, {-.28f, .22f, -.41f, .09f}, {.47f, -.03f, .34f, -.16f}};
/* ---- soft clouds of colour, water and other fields ---- */
static float dice[1024]; static int thrown;
static inline float at_random(int x, int y) { return dice[(x * 57 + y * 131 + (x * y & 7)) & 1023]; }
static float cloud(float x, float y) { // smooth noise, 0..1
	int ix = down(x), iy = down(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
	float a = at_random(ix, iy), b = at_random(ix + 1, iy), c = at_random(ix, iy + 1), d = at_random(ix + 1, iy + 1); a += (b - a) * fx; c += (d - c) * fx; return a + (c - a) * fy;
}
// colours: b g r 0 each, from low to high. drops: x, y (in heights), radius, strength, for rings that run over it
EXPORT(field) void field(float t, float scale, float bend, float hard, const V* colours, int count, const float* drops, int many, float rings) {
	if (!thrown) { unsigned n = 7919; for (int i = 0; i < 1024; i++) { n = n * 1664525 + 1013904223; dice[i] = (n >> 8 & 0xFFFF) / 65535.f; } thrown = 1; }
	for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) {
		float u = (float)x / bh, v = (float)y / bh, push = 0;
		for (int i = 0; i < many; i++) {
			const float* p = drops + 4 * i; float dx = u - p[0], dy = v - p[1], d = root(dx * dx + dy * dy) - p[2], k = 1 - (d < 0 ? -d : d) * rings; if (k <= 0) continue;
			float s = d * rings * 1.5f; push += p[3] * k * k * (s > 0 ? 1 - s * s : 1 - s * s) ;
		}
		float a = cloud(u * scale + t * 0.23f, v * scale - t * 0.11f), b = cloud(u * scale * 1.3f - t * 0.17f + 31, v * scale * 1.3f + t * 0.19f + 7);
		float c = cloud(u * scale + bend * a + 3 + t * 0.07f, v * scale + bend * b + 17), e = cloud(u * scale * 2.3f + bend * b, v * scale * 2.3f + bend * a - t * 0.13f);
		float z = c * 0.68f + e * 0.32f; z = unit((z - 0.5f) * hard + 0.5f + push) * (count - 1.001f); int i = (int)z;
		A[y * bw + x] = wasm_f32x4_add(colours[i], wasm_f32x4_mul(wasm_f32x4_sub(colours[i + 1], colours[i]), wasm_f32x4_splat(z - i)));
	}
}
EXPORT(taken) void taken(const u32* p) { // a picture that comes from elsewhere, as the small one
	V k = wasm_f32x4_splat(1 / 255.f); for (int i = 0; i < bw * bh; i++) A[i] = wasm_f32x4_mul(wasm_f32x4_convert_i32x4(wasm_u32x4_extend_low_u16x8(wasm_u16x8_extend_low_u8x16(wasm_i32x4_splat(p[i] & 0xFFFFFF)))), k);
}
// The small picture in its full size. spots: room for W ints and W floats, line: room for bw vectors.
EXPORT(grown) void grown(int* spots, V* line, float r, float g, float b, float strong) {
	float* part = (float*)(spots + W); V back = wasm_f32x4_make(b, g, r, 255), s = wasm_f32x4_splat(255 * strong);
	for (int x = 0; x < W; x++) { float f = maxf(0, minf(bw - 1.001f, (x + 0.5f) * bw / W - 0.5f)); spots[x] = (int)f; part[x] = f - (int)f; }
	for (int y = 0; y < H; y++) {
		float f = maxf(0, minf(bh - 1.001f, (y + 0.5f) * bh / H - 0.5f)); int iy = (int)f; V k = wasm_f32x4_splat(f - iy); const V* p = A + iy * bw; u32* to = out + y * W;
		for (int x = 0; x < bw; x++) line[x] = wasm_f32x4_add(back, wasm_f32x4_mul(wasm_f32x4_add(p[x], wasm_f32x4_mul(wasm_f32x4_sub(p[x + bw], p[x]), k)), s));
		#define AT(i) wasm_i32x4_trunc_sat_f32x4(wasm_f32x4_add(wasm_f32x4_add(line[spots[x + i]], wasm_f32x4_mul(wasm_f32x4_sub(line[spots[x + i] + 1], line[spots[x + i]]), wasm_f32x4_splat(part[x + i]))), wasm_f32x4_splat(0.5f + grain[y & 3][i])))
		int x = 0;
		for (; x + 4 <= W; x += 4) wasm_v128_store(to + x, wasm_v128_or(wasm_u8x16_narrow_i16x8(wasm_i16x8_narrow_i32x4(AT(0), AT(1)), wasm_i16x8_narrow_i32x4(AT(2), AT(3))), wasm_i32x4_splat(0xFF000000)));
		for (; x < W; x++) { V v = wasm_i16x8_narrow_i32x4(AT(0), AT(0)); to[x] = 0xFF000000 | wasm_u32x4_extract_lane(wasm_u8x16_narrow_i16x8(v, v), 0); }
	}
}

/* ---- straight into the full picture ---- */
EXPORT(rows) void rows(const float* c) { // one colour for every row, r g b 0..255
	for (int y = 0; y < H; y++, c += 3) {
		u32 four[4], *to = out + y * W;
		for (int i = 0; i < 4; i++) { float n = 0.5f + grain[y & 3][i]; four[i] = 0xFF000000 | (u32)minf(255, maxf(0, c[0] + n)) << 16 | (u32)minf(255, maxf(0, c[1] + n)) << 8 | (u32)minf(255, maxf(0, c[2] + n)); }
		V v = wasm_v128_load(four); int x = 0;
		for (; x + 4 <= W; x += 4) wasm_v128_store(to + x, v);
		for (; x < W; x++) to[x] = four[x & 3];
	}
}
EXPORT(sky) void sky(const float* c) { // colours in the four corners: left top, right top, left bottom, right bottom, each b g r 0
	V a = wasm_v128_load(c), b = wasm_v128_load(c + 4), d = wasm_v128_load(c + 8), e = wasm_v128_load(c + 12), on = wasm_i32x4_splat(0xFF000000);
	for (int y = 0; y < H; y++) {
		V t = wasm_f32x4_splat((y + 0.5f) / H), l = wasm_f32x4_add(a, wasm_f32x4_mul(wasm_f32x4_sub(d, a), t)), r = wasm_f32x4_add(b, wasm_f32x4_mul(wasm_f32x4_sub(e, b), t)), step = wasm_f32x4_div(wasm_f32x4_sub(r, l), wasm_f32x4_splat((float)W)); u32* to = out + y * W;
		V n[4]; for (int i = 0; i < 4; i++) n[i] = wasm_f32x4_splat(0.5f + grain[y & 3][i]); int x = 0;
		for (; x + 4 <= W; x += 4) {
			V v[4]; for (int i = 0; i < 4; i++) { v[i] = wasm_i32x4_trunc_sat_f32x4(wasm_f32x4_add(l, n[i])); l = wasm_f32x4_add(l, step); }
			wasm_v128_store(to + x, wasm_v128_or(wasm_u8x16_narrow_i16x8(wasm_i16x8_narrow_i32x4(v[0], v[1]), wasm_i16x8_narrow_i32x4(v[2], v[3])), on));
		}
		for (; x < W; x++) { V v = wasm_i32x4_trunc_sat_f32x4(wasm_f32x4_add(l, n[x & 3])); v = wasm_i16x8_narrow_i32x4(v, v); to[x] = 0xFF000000 | wasm_u32x4_extract_lane(wasm_u8x16_narrow_i16x8(v, v), 0); l = wasm_f32x4_add(l, step); }
	}
}
EXPORT(slope) void slope(const float* top, float deep, u32 c, float strong) { // light below a curve that fades downwards
	for (int x = 0; x < W; x++) {
		int t = maxi(0, down(top[x])), f = mini(H - 1, down(top[x] + deep)); u32* p = out + t * W + x; float k = 256 * strong / deep;
		for (int y = t; y <= f; y++, p += W) { float v = y + 0.5f - top[x], a = (deep - v) * k; if (v < 1) a *= maxf(0, v); if (a > 0) *p = mix(*p, c, (int)a); }
	}
}
EXPORT(box) void box(int x, int y, int w, int h, u32 c, int k) {
	int e = mini(W, x + w), f = mini(H, y + h); x = maxi(0, x); y = maxi(0, y);
	for (; y < f; y++) { u32* p = out + y * W; for (int i = x; i < e; i++) p[i] = mix(p[i], c, k); }
}
EXPORT(band) void band(const float* top, const float* low, u32 c, float strong) { // between two curves
	for (int x = 0; x < W; x++) {
		float a = minf(top[x], low[x]), b = maxf(top[x], low[x]); int t = maxi(0, down(a)), f = mini(H - 1, down(b)); u32* p = out + t * W + x; int full = (int)(strong * 256);
		for (int y = t; y <= f; y++, p += W) { float v = minf(y + 1, b) - maxf(y, a); *p = mix(*p, c, v >= 1 ? full : (int)(maxf(0, v) * full)); }
	}
}
EXPORT(curve) void curve(const float* at, float half, u32 c, float strong, int soft) {
	for (int x = 0; x < W; x++) {
		float s = (at[mini(W - 1, x + 1)] - at[maxi(0, x - 1)]) * 0.5f, m = at[x], r = half * root(1 + minf(s * s, 400)); int t = maxi(0, down(m - r - 0.5f)), f = mini(H - 1, down(m + r + 0.5f)); u32* p = out + t * W + x;
		for (int y = t; y <= f; y++, p += W) { float d = y + 0.5f - m; if (d < 0) d = -d; float v = soft ? maxf(0, 1 - d / r) : unit(r + 0.5f - d); if (soft) v *= v; *p = mix(*p, c, (int)(v * strong * 256)); }
	}
}
// the same with a colour of its own for every column
EXPORT(ribbon) void ribbon(const float* at, float half, const u32* colours, float strong, int soft) {
	for (int x = 0; x < W; x++) { u32 c = colours[x];
		float s = (at[mini(W - 1, x + 1)] - at[maxi(0, x - 1)]) * 0.5f, m = at[x], r = half * root(1 + minf(s * s, 400)); int t = maxi(0, down(m - r - 0.5f)), f = mini(H - 1, down(m + r + 0.5f)); u32* p = out + t * W + x;
		for (int y = t; y <= f; y++, p += W) { float d = y + 0.5f - m; if (d < 0) d = -d; float v = soft ? maxf(0, 1 - d / r) : unit(r + 0.5f - d); if (soft) v *= v; *p = mix(*p, c, (int)(v * strong * 256)); }
	}
}
EXPORT(spot) void spot(float cx, float cy, float r, u32 c, float strong) {
	for (int y = maxi(0, down(cy - r - 1)); y <= mini(H - 1, down(cy + r + 1)); y++) for (int x = maxi(0, down(cx - r - 1)); x <= mini(W - 1, down(cx + r + 1)); x++) {
		float dx = x + 0.5f - cx, dy = y + 0.5f - cy, v = unit(r + 0.5f - root(dx * dx + dy * dy)); if (v > 0) out[y * W + x] = mix(out[y * W + x], c, (int)(v * strong * 256));
	}
}
EXPORT(poly) void poly(const float* p, int n, u32 c, float strong) { // corners clockwise, without dents
	float l = p[0], e = l, t = p[1], f = t; for (int i = 1; i < n; i++) { l = minf(l, p[2 * i]); e = maxf(e, p[2 * i]); t = minf(t, p[2 * i + 1]); f = maxf(f, p[2 * i + 1]); }
	float a[16], b[16], k[16]; if (n > 16) n = 16;
	for (int i = 0; i < n; i++) { int j = (i + 1) % n; float dx = p[2 * j] - p[2 * i], dy = p[2 * j + 1] - p[2 * i + 1], s = 1 / maxf(1e-4f, root(dx * dx + dy * dy)); a[i] = -dy * s; b[i] = dx * s; k[i] = -(a[i] * p[2 * i] + b[i] * p[2 * i + 1]); }
	for (int y = maxi(0, down(t - 1)); y <= mini(H - 1, down(f + 1)); y++) for (int x = maxi(0, down(l - 1)); x <= mini(W - 1, down(e + 1)); x++) {
		float d = 1e9f; for (int i = 0; i < n; i++) d = minf(d, a[i] * (x + 0.5f) + b[i] * (y + 0.5f) + k[i]);
		float v = unit(d + 0.5f); if (v > 0) out[y * W + x] = mix(out[y * W + x], c, (int)(v * strong * 256));
	}
}
EXPORT(lamp) void lamp(float cx, float cy, float gw, float gh, float lw, float lh, u32 c, u32 core, float strong) { // glow, edge and light of one lamp
	float a = 1 / (gw * gw), b = 1 / (gh * gh), rad = minf(lw, lh);
	for (int y = maxi(0, down(cy - gh)); y <= mini(H - 1, down(cy + gh)); y++) { float dy = y + 0.5f - cy, ey = maxf(0, (dy < 0 ? -dy : dy) - lh + rad); u32* p = out + y * W;
		for (int x = maxi(0, down(cx - gw)); x <= mini(W - 1, down(cx + gw)); x++) {
			float dx = x + 0.5f - cx, q = 1 - dx * dx * a - dy * dy * b; if (q <= 0) continue;
			float ex = maxf(0, (dx < 0 ? -dx : dx) - lw + rad), d = root(ex * ex + ey * ey) - rad;
			p[x] = mix(p[x], c, (int)(256 * strong * maxf(0.62f * q * q, 0.85f * unit(lh * 0.35f + 0.5f - d))));
			if (d < 0.5f) p[x] = mix(p[x], core, (int)(256 * strong * unit(0.5f - d)));
		}
	}
}

/* ---- covers ---- */
// A cover is kept standing on its side, column after column, with a half and a quarter as wide copy for covers seen from the side.
EXPORT(turned) void turned(const u32* from, u32* to, int w, int h, u32 back) {
	for (int x = 0; x < w; x++) for (int y = 0; y < h; y++) { u32 p = from[y * w + x], a = p >> 24; to[x * h + y] = a == 255 ? p : mix(back, p, a + (a >> 7)); }
	for (int n = 0; n < 2; n++) { u32* half = to + w * h; w /= 2; for (int x = 0; x < w; x++) for (int y = 0; y < h; y++) { u32 a = to[2 * x * h + y], b = to[(2 * x + 1) * h + y]; half[x * h + y] = (a & b) + (((a ^ b) & 0xFEFEFEFE) >> 1); } to = half; }
}
static inline V wide(u32 c) { return wasm_u16x8_extend_low_u8x16(wasm_i32x4_splat(c)); }
// A picture standing in the room, turned around its upright axis, seen from the distance f. Between the columns left and right only.
EXPORT(card) void card(const u32* tex, int tw, int th, float cx, float cy, float f, float px, float pz, float sn, float cs, float w, float h, float shade0, float shade1, float mirror, int left, int right, u32 back) {
	float e0 = cx + f * (px - 0.5f * w * cs) / (f + pz - 0.5f * w * sn), e1 = cx + f * (px + 0.5f * w * cs) / (f + pz + 0.5f * w * sn);
	int a = maxi(maxi(0, left), down(e0)), b = mini(mini(W, right) - 1, down(e1)); V bg = wide(back);
	for (int x = a; x <= b; x++) {
		float edge = minf(x + 1, e1) - maxf(x, e0); if (edge <= 0) continue;
		float X = minf(e1, maxf(e0, x + 0.5f)) - cx, u = (f * px - X * (f + pz)) / (X * sn - f * cs), near = f / (f + pz + u * sn), X2 = X + 1, u2 = (f * px - X2 * (f + pz)) / (X2 * sn - f * cs);
		float t = unit(u / w + 0.5f), step = (u2 - u) / w * tw; if (step < 0) step = -step;
		const u32* m = tex; int mw = tw; if (step > 1.4f) { m += mw * th; mw /= 2; if (step > 2.8f) { m += mw * th; mw /= 2; } }
		float at = maxf(0, minf(mw - 1.001f, t * mw - 0.5f)); int c0 = (int)at; int kx = (int)((at - c0) * 128); /* 128 steps: 255 * 128 still fits, and the result never leaves the two colours */ const u32 *p = m + c0 * th, *q = mw > 1 ? p + th : p;
		float half = 0.5f * h * near, top = cy - half, low = cy + half, dv = th / (low - top); int light = (int)(256 * (1 - shade0 - (shade1 - shade0) * t));
		V vx = wasm_i16x8_splat(kx), li = wasm_i16x8_splat(light);
		#define TEXEL(v) ({ float vv = maxf(0, minf(th - 1.001f, (v))); int r = (int)vv; V vy = wasm_i16x8_splat((int)((vv - r) * 128)); \
			V t0 = wasm_u16x8_extend_low_u8x16(wasm_v128_load64_zero(p + r)), t1 = wasm_u16x8_extend_low_u8x16(wasm_v128_load64_zero(q + r)); \
			V s = wasm_i16x8_add(t0, wasm_i16x8_shr(wasm_i16x8_mul(wasm_i16x8_sub(t1, t0), vx), 7)); V s1 = wasm_i64x2_shuffle(s, s, 1, 1); \
			s = wasm_i16x8_add(s, wasm_i16x8_shr(wasm_i16x8_mul(wasm_i16x8_sub(s1, s), vy), 7)); wasm_u16x8_shr(wasm_i16x8_mul(wasm_i16x8_max(s, wasm_i16x8_splat(0)), li), 8); })
		int y0 = maxi(0, down(top)), y1 = mini(H - 1, down(low)); u32* o = out + y0 * W + x; float v = (y0 + 0.5f - top) * dv - 0.5f;
		for (int y = y0; y <= y1; y++, o += W, v += dv) {
			V c = TEXEL(v); u32 full = 0xFF000000 | wasm_u32x4_extract_lane(wasm_u8x16_narrow_i16x8(c, c), 0); float k = minf(edge, minf(y + 1, low) - maxf(y, top));
			*o = k >= 0.999f ? full : mix(*o, full, (int)(256 * maxf(0, k)));
		}
		if (mirror <= 0) continue;
		float deep = mirror * h * near; int y2 = mini(H - 1, down(low + deep)); v = th - 0.5f - (y1 + 1.5f - low) * dv; o = out + (y1 + 1) * W + x; int e = (int)(256 * minf(1, edge));
		for (int y = y1 + 1; y <= y2; y++, o += W, v -= dv) {
			float g = 1 - (y + 0.5f - low) / deep; if (g <= 0) break; V c = TEXEL(v); c = wasm_i16x8_add(bg, wasm_i16x8_shr(wasm_i16x8_mul(wasm_i16x8_sub(c, bg), wasm_i16x8_splat((int)(42 * g * g))), 7));
			u32 full = 0xFF000000 | wasm_u32x4_extract_lane(wasm_u8x16_narrow_i16x8(c, c), 0); *o = e >= 255 ? full : mix(*o, full, e);
		}
	}
}
