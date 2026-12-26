// Spatial audio: puts stereo music (or the channels of a surround file) into a room around the listener.
// Own work, not Dolby Atmos: directions come from a spherical head model after Brown and Duda, "A structural model for
// binaural sound synthesis" (1998), the room from early reflections and a small feedback delay network.
#pragma once
#include <stddef.h>
#ifdef _WIN32
extern "C" { double sin(double); double cos(double); double sqrt(double); double pow(double, double); void* memset(void*, int, size_t); }
#else
#include <cmath>
#include <cstring>
#endif

struct SpatialSettings { unsigned on, speakers, amount; }; // amount: 0 light, 1 normal, 2 wide

struct Spatial {
	enum { ROOM = 16384, MASK = ROOM - 1, TAPS = 7, LINES = 8, SURROUND = 6 };
	static double arccos(double x) { // good to 0.0001, there is no runtime to ask
		double a = x < 0 ? -x : x, r = sqrt(1 - (a > 1 ? 1 : a)) * (1.5707288 + a * (-0.2121144 + a * (0.0742610 - 0.0187293 * a)));
		return x < 0 ? 3.14159265358979 - r : r;
	}
	struct Ear { // delay and shadow of the head for one direction
		double late = 0, b0 = 1, b1 = 0, a1 = 0, x1 = 0, y1 = 0;
		void aim(double toEar, double rate) { // angle between the source and the axis of this ear, in radians
			const double pi = 3.14159265358979, head = .0875 / 343, w = 1 / head;
			late = (toEar < pi / 2 ? head * (1 - cos(toEar)) : head * (1 + toEar - pi / 2)) * rate;
			double bent = toEar * 180 / 150; if (bent > pi) bent = pi;
			double al = 1.05 + .95 * cos(bent), k = rate / w; // bilinear form of (1 + al s / 2w) / (1 + s / 2w)
			b0 = (1 + al * k) / (1 + k); b1 = (1 - al * k) / (1 + k); a1 = (1 - k) / (1 + k);
		}
		double run(double x) { double y = b0 * x + b1 * x1 - a1 * y1; x1 = x; y1 = y; return y; }
		void forget() { x1 = y1 = 0; }
	};
	static void aimBoth(Ear* e, double azimuth, double height, double rate) {
		const double deg = 3.14159265358979 / 180; double side = sin(azimuth * deg) * cos(height * deg);
		e[0].aim(arccos(-side), rate); e[1].aim(arccos(side), rate);
	}
	struct Pole { double k = 0, z = 0; void at(double f, double rate) { double w = 2 * 3.14159265358979 * f / rate; k = w / (1 + w); } double low(double x) { return z += k * (x - z); } double high(double x) { return x - low(x); } };
	struct Peak { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
		void at(double f, double gain, double q, double rate) { if (f > rate * .4) f = rate * .4; double w = 2 * 3.14159265358979 * f / rate, A = pow(10, gain / 40), al = sin(w) / (2 * q), a0 = 1 + al / A; b0 = (1 + al * A) / a0; b1 = a1 = -2 * cos(w) / a0; b2 = (1 - al * A) / a0; a2 = (1 - al / A) / a0; }
		double run(double x) { double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };

	unsigned rate = 0; SpatialSettings set = {0, 0, 1};
	double wet = 0, room = 0, width = 0, heads = 1, trim = 1, step = 0, squeeze = 1, ease = 0; bool still = true;
	float past[2][ROOM]; int at = 0;                         // what the walls hear, left and right
	double tapAt[2][TAPS] = {}; Ear tap[2][TAPS][2];
	float line[LINES][ROOM]; int length[LINES] = {}; double keep[LINES] = {}; Pole dull[LINES];
	Pole deep[2], bass, thin[2]; Peak above[2];
	float around[SURROUND][ROOM / 16]; Ear from[SURROUND][2]; int spot = 0; unsigned layout = 0;

	static double read(const float* b, int size, int now, double back) { int i = (int)back; double f = back - i; return b[(now - i) & (size - 1)] * (1 - f) + b[(now - i - 1) & (size - 1)] * f; }
	void take(const SpatialSettings& s) { set = s; if (set.amount > 2) set.amount = 2; }
	void forget() {
		memset(past, 0, sizeof past); memset(line, 0, sizeof line); memset(around, 0, sizeof around);
		for (auto& s : tap) for (auto& t : s) for (auto& e : t) e.forget();
		for (auto& s : from) for (auto& e : s) e.forget();
		for (auto& p : dull) p.z = 0; for (auto& p : deep) p.z = 0; for (auto& p : thin) p.z = 0; for (auto& p : above) p.z1 = p.z2 = 0;
		bass.z = 0; squeeze = 1; still = true;
	}
	void build(unsigned r) {
		// milliseconds, direction and height in degrees, for the left speaker; mirrored for the right one
		static const double wall[TAPS][3] = {{7.1, -62, 0}, {11.3, 38, 0}, {13.9, -20, 50}, {19.7, -115, 0}, {24.1, 120, 15}, {29.3, -75, 45}, {37.1, 165, 0}};
		static const double other[TAPS] = {1.21, .86, 1.17, .89, 1.12, 1.09, .93}; // no room is the same on both sides
		static const double lines[LINES] = {23.3, 27.1, 31.9, 36.7, 41.3, 47.9, 53.3, 59.9};
		rate = r; step = 1 / (.03 * r); ease = 1 / (.15 * r);
		for (int t = 0; t < TAPS; t++) { tapAt[0][t] = wall[t][0] * r / 1000; tapAt[1][t] = wall[t][0] * other[t] * r / 1000; aimBoth(tap[0][t], wall[t][1], wall[t][2], r); aimBoth(tap[1][t], -wall[t][1], wall[t][2], r); }
		for (int i = 0; i < LINES; i++) { length[i] = (int)(lines[i] * r / 1000) | 1; keep[i] = pow(10, -3 * lines[i] / 1000 / .5); dull[i].at(4500, r); }
		for (int s = 0; s < 2; s++) { deep[s].at(160, r); thin[s].at(9000, r); above[s].at(7600, 5, 1.6, r); }
		bass.at(500, r); layout = 0; forget();
	}
	static bool good(unsigned r) { return r >= 16000 && r <= 192000; }
	static double loud(const SpatialSettings& s) { static const double g[2][3] = {{.91, .85, .77}, {.90, .83, .73}}; return g[s.speakers != 0][s.amount]; }

	// Stereo in place. Returns at once, and leaves every bit alone, while it is off.
	void process(double* x, size_t n, unsigned r) {
		if (!good(r)) return;
		if (r != rate) { build(r); wet = 0; }
		static const double rooms[3] = {.58, .80, 1.1}, widths[3] = {.75, 1.15, 1.9}, gain[TAPS] = {.34, .22, .30, .27, .20, .17, .13};
		if (!set.on && wet == 0) { if (!still) forget(); return; }
		bool idle = wet == 0;
		double toRoom = rooms[set.amount], toWidth = widths[set.amount], toHeads = set.speakers ? 0 : 1, toTrim = loud(set);
		if (idle) { room = toRoom; width = toWidth; heads = toHeads; trim = toTrim; }
		still = false;
		for (size_t i = 0; i < n; i++, x += 2) {
			if (set.on) { wet += step; if (wet > 1) wet = 1; } else { wet -= step; if (wet < 0) wet = 0; }
			room += (toRoom - room) * step; width += (toWidth - width) * step; heads += (toHeads - heads) * step; trim += (toTrim - trim) * step;
			double l = x[0], r0 = x[1], m = (l + r0) * .5, s = (l - r0) * .5;
			// The middle goes straight through, so voices stay clear. The sides move out, except for the bass, which has no direction.
			double lows = bass.low(s), direct = s + width * (s - lows) * (1.1 - .2 * heads);
			double hear[2] = {.24 * m + .9 * s, .24 * m - .9 * s};
			at = (at + 1) & MASK;
			for (int c = 0; c < 2; c++) past[c][at] = (float)(thin[c].low(deep[c].high(hear[c])));
			double ear[2] = {0, 0}, top[2] = {0, 0};
			for (int c = 0; c < 2; c++) for (int t = 0; t < TAPS; t++) {
				double* to = t == 2 || t == 5 ? top : ear;
				for (int e = 0; e < 2; e++) to[e] += gain[t] * tap[c][t][e].run(read(past[c], ROOM, at, tapAt[c][t] + tap[c][t][e].late));
			}
			for (int e = 0; e < 2; e++) ear[e] += above[e].run(top[e]);
			// the tail of the room, different for each ear
			double v[LINES], sum = 0, tail[2] = {0, 0};
			for (int k = 0; k < LINES; k++) { v[k] = dull[k].low(line[k][(at - length[k]) & MASK]) * keep[k]; sum += v[k]; }
			sum *= .25; // 2 / LINES
			for (int k = 0; k < LINES; k++) {
				line[k][at] = (float)(v[k] - sum + .35 * past[k & 1][at] + 1e-18);
				tail[0] += k & 2 ? -v[k] : v[k]; tail[1] += (k + 1) & 2 ? -v[k] : v[k];
			}
			for (int e = 0; e < 2; e++) ear[e] += 1.25 * tail[e];
			// Loudspeakers already have a head in front of them: only the difference is added, so nothing hollow is left in mono.
			double open = (ear[0] - ear[1]) * .8;
			double al = ear[0] * heads + open * (1 - heads), ar = ear[1] * heads - open * (1 - heads);
			double yl = (m + direct + room * al) * trim, yr = (m - direct + room * ar) * trim;
			yl = l + (yl - l) * wet; yr = r0 + (yr - r0) * wet;
			double p = yl < 0 ? -yl : yl, q = yr < 0 ? -yr : yr; if (q > p) p = q;
			squeeze += (1 - squeeze) * ease; if (p * squeeze > .985) squeeze = .985 / p; // peaks are turned down, never cut off
			if (wet < 1 && squeeze > .9999) { x[0] = yl; x[1] = yr; } else { x[0] = yl * squeeze; x[1] = yr * squeeze; }
		}
	}
	// 5.1 and 7.1 for headphones: every channel comes from its own place. Writes stereo.
	void fold(const double* x, double* out, size_t n, unsigned ch, unsigned config, unsigned r) {
		if (r != rate) { build(r); wet = 0; }
		if (config != layout) {
			layout = config; memset(around, 0, sizeof around);
			for (auto& s : from) for (auto& e : s) e = Ear();
		}
		enum { DELAY = ROOM / 16 };
		int place = 0, count = 0; unsigned channel[SURROUND]; int kind[8];
		for (unsigned bit = 0; bit < 18 && place < (int)ch; bit++) if (config >> bit & 1) {
			// front left and right, center, bass, back, front wide, back center, sides
			static const short angle[11] = {-30, 30, 0, 0, -145, 145, -15, 15, 180, -100, 100};
			kind[place] = bit < 4 ? (int)bit : 4;
			if (bit >= 4 && count < SURROUND) {
				double a = bit < 11 ? angle[bit] : bit == 12 || bit == 15 ? -45 : bit == 14 || bit == 17 ? 45 : 0;
				double back = bit >= 15 ? (a == 0 ? 180 : a * 3) : a;
				if (from[count][0].a1 == 0 && from[count][0].b1 == 0) aimBoth(from[count], back, bit > 10 ? 45 : 0, r);
				channel[count++] = place;
			}
			place++;
		}
		for (; place < (int)ch && place < 8; place++) kind[place] = 9;
		for (size_t i = 0; i < n; i++, x += ch, out += 2) {
			double l = 0, rr = 0;
			for (unsigned c = 0; c < ch && c < 8; c++) { if (kind[c] == 0) l += x[c]; else if (kind[c] == 1) rr += x[c]; else if (kind[c] == 2 || kind[c] == 3) { l += .707 * x[c]; rr += .707 * x[c]; } }
			spot = (spot + 1) & (DELAY - 1);
			for (int s = 0; s < count; s++) {
				around[s][spot] = (float)x[channel[s]];
				l += .8 * from[s][0].run(read(around[s], DELAY, spot, from[s][0].late)); rr += .8 * from[s][1].run(read(around[s], DELAY, spot, from[s][1].late));
			}
			out[0] = l * .7; out[1] = rr * .7;
		}
	}
};
