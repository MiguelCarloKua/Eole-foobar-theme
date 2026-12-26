// Parametric equalizer. Filters after the "Audio EQ Cookbook" by Robert Bristow-Johnson, the same ones Equalizer APO uses.
#pragma once
#ifdef _WIN32
extern "C" { double sin(double); double cos(double); double sqrt(double); double pow(double, double); }
#else
#include <cmath>
#endif

struct EqBand { float type, freq, gain, q, side; }; // type: 0 peak, 1 low shelf, 2 high shelf, 3 low pass, 4 high pass, 5 notch, 6 band pass. side: 0 both, 1 left, 2 right
struct EqSettings { enum { MOST = 24 }; float preamp; int count; EqBand band[MOST]; };

struct Equalizer {
	struct Biquad {
		double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
		void make(const EqBand& b, double rate) {
			double f = b.freq < 10 ? 10 : b.freq > rate * .49 ? rate * .49 : b.freq, q = b.q < .1 ? .1 : b.q > 30 ? 30 : b.q, g = b.gain < -30 ? -30 : b.gain > 30 ? 30 : b.gain;
			double w = 2 * 3.14159265358979323846 * f / rate, c = cos(w), al = sin(w) / (2 * q), A = pow(10, g / 40), a0 = 1;
			switch ((int)b.type) {
				case 1: { double s = 2 * sqrt(A) * al; b0 = A * (A + 1 - (A - 1) * c + s); b1 = 2 * A * (A - 1 - (A + 1) * c); b2 = A * (A + 1 - (A - 1) * c - s); a0 = A + 1 + (A - 1) * c + s; a1 = -2 * (A - 1 + (A + 1) * c); a2 = A + 1 + (A - 1) * c - s; break; }
				case 2: { double s = 2 * sqrt(A) * al; b0 = A * (A + 1 + (A - 1) * c + s); b1 = -2 * A * (A - 1 + (A + 1) * c); b2 = A * (A + 1 + (A - 1) * c - s); a0 = A + 1 - (A - 1) * c + s; a1 = 2 * (A - 1 - (A + 1) * c); a2 = A + 1 - (A - 1) * c - s; break; }
				case 3: b1 = 1 - c; b0 = b2 = b1 / 2; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; break;
				case 4: b1 = -(1 + c); b0 = b2 = -b1 / 2; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; break;
				case 5: b0 = b2 = 1; b1 = a1 = -2 * c; a0 = 1 + al; a2 = 1 - al; break;
				case 6: b0 = al; b1 = 0; b2 = -al; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; break;
				default: b0 = 1 + al * A; b1 = a1 = -2 * c; b2 = 1 - al * A; a0 = 1 + al / A; a2 = 1 - al / A;
			}
			b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0;
		}
	};
	enum { SIDES = 8, BLEND = 1024 };
	struct Set { // one complete curve with its memory
		int count = 0; bool flat = true; double gain = 1; Biquad f[EqSettings::MOST]; int side[EqSettings::MOST] = {}; double z1[EqSettings::MOST][SIDES] = {}, z2[EqSettings::MOST][SIDES] = {};
		void make(const EqSettings& s, double rate) {
			gain = pow(10, s.preamp / 20); count = s.count < 0 ? 0 : s.count > EqSettings::MOST ? EqSettings::MOST : s.count;
			flat = s.preamp == 0;
			for (int i = 0; i < count; i++) { f[i].make(s.band[i], rate); side[i] = (int)s.band[i].side; if (s.band[i].type > 2 || s.band[i].gain != 0) flat = false; }
		}
		void forget() { for (auto& r : z1) for (double& v : r) v = 0; for (auto& r : z2) for (double& v : r) v = 0; }
		double run(double x, unsigned c) {
			x *= gain;
			for (int i = 0; i < count; i++) {
				if (side[i] && c < 2 && side[i] != (int)c + 1) continue;
				const Biquad& b = f[i]; double y = b.b0 * x + z1[i][c]; z1[i][c] = b.b1 * x - b.a1 * y + z2[i][c]; z2[i][c] = b.b2 * x - b.a2 * y; x = y;
			}
			return x;
		}
	};
	Set set[2]; int now = 0, blend = 0; unsigned rate = 0; EqSettings wanted = {}; bool fresh = true;

	void take(const EqSettings& s) { wanted = s; fresh = true; }
	void forget() { set[0].forget(); set[1].forget(); blend = 0; }
	// A changed curve is faded in over a few hundredths of a second, so moving a band does not click.
	void process(double* x, size_t n, unsigned ch, unsigned sampleRate) {
		if (!ch || ch > SIDES) return;
		if (sampleRate != rate) { rate = sampleRate; set[now].make(wanted, rate); forget(); fresh = false; }
		else if (fresh && !blend) { set[!now] = set[now]; set[!now].make(wanted, rate); now = !now; blend = BLEND; fresh = false; }
		if (set[now].flat && !blend) return;
		for (size_t i = 0; i < n; i++, x += ch) {
			double t = blend * (1. / (int)BLEND);
			for (unsigned c = 0; c < ch; c++) {
				double in = x[c], v = set[now].run(in, c);
				if (blend) v += (set[!now].run(in, c) - v) * t;
				if (v > .98 || v < -.98) { double a = v < 0 ? -v : v, l = .98 + .02 * (a - .98) / (a - .96); v = v < 0 ? -l : l; } // rounds off what would distort
				x[c] = v;
			}
			if (blend) blend--;
		}
	}
};
