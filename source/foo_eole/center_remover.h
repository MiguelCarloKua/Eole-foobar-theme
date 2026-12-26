// Removes what both speakers share (usually the lead vocal) and keeps bass, cymbals and everything panned.
// Per frequency the common part C of L and R is the one for which (L-C) and (R-C) are at right angles.
#pragma once
#ifdef _WIN32
extern "C" { double sin(double); double cos(double); double sqrt(double); void* memmove(void*, const void*, unsigned long long); }
#else
#include <cmath>
#include <cstring>
#endif

struct CenterRemover {
	enum { MAXN = 16384 };
	double *mem = nullptr;               // owned by the caller, see bytes()
	double *inL, *inR, *outL, *outR, *re, *im, *win, *tc, *ts, *weight;
	int n = 0, hop = 0, rate = 0, have = 0, skip = 0;
	long long fed = 0, given = 0;
	bool stereo = false;

	static int sizeFor(int rate) { return rate <= 50000 ? 4096 : rate <= 100000 ? 8192 : 16384; }
	static unsigned long long doubles() { return 10ull * MAXN; }

	void setup(int sampleRate) {
		rate = sampleRate; n = sizeFor(rate); hop = n / 4;
		double **p[] = {&inL, &inR, &outL, &outR, &re, &im, &win, &tc, &ts, &weight};
		for (int i = 0; i < 10; i++) *p[i] = mem + (unsigned long long)i * MAXN;
		const double pi = 3.14159265358979323846;
		for (int i = 0; i < n; i++) win[i] = sqrt(0.5 - 0.5 * cos(2 * pi * i / n));
		for (int i = 0; i < n / 2; i++) { tc[i] = cos(2 * pi * i / n); ts[i] = -sin(2 * pi * i / n); }
		for (int i = 0; i <= n / 2; i++) {
			double f = (double)i * rate / n;
			weight[i] = f <= 100 ? 0 : f < 170 ? (f - 100) / 70 : f <= 9000 ? 1 : f < 14000 ? 1 - 0.6 * (f - 9000) / 5000 : 0.4;
		}
		reset();
	}
	void reset() {
		for (int i = 0; i < n; i++) inL[i] = inR[i] = outL[i] = outR[i] = 0;
		have = skip = n - hop;            // leading silence, dropped again on the way out
		fed = given = 0; stereo = false;
	}
	double latency() const { return rate ? (double)(fed - given) / rate : 0; }

	void fft(bool inverse) {
		for (int i = 1, j = 0; i < n; i++) {
			int bit = n >> 1;
			for (; j & bit; bit >>= 1) j ^= bit;
			j ^= bit;
			if (i < j) { double t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
		}
		for (int len = 2; len <= n; len <<= 1) {
			int half = len / 2, step = n / len;
			for (int i = 0; i < n; i += len) for (int k = 0; k < half; k++) {
				double c = tc[k * step], s = inverse ? -ts[k * step] : ts[k * step];
				double *ar = re + i + k, *ai = im + i + k, *br = ar + half, *bi = ai + half;
				double xr = *br * c - *bi * s, xi = *br * s + *bi * c;
				*br = *ar - xr; *bi = *ai - xi; *ar += xr; *ai += xi;
			}
		}
	}
	void frame() {
		for (int i = 0; i < n; i++) { re[i] = inL[i] * win[i]; im[i] = inR[i] * win[i]; }
		fft(false);
		if (!stereo) {                    // a mono recording has nothing left without its center
			double mid = 0, side = 0;
			for (int i = 0; i < n; i++) { double m = inL[i] + inR[i], s = inL[i] - inR[i]; mid += m * m; side += s * s; }
			stereo = side > 1e-9 * n && side > mid * 1e-5;
		}
		if (stereo) for (int k = 1; k < n / 2; k++) {
			int q = n - k;
			double lr = (re[k] + re[q]) / 2, li = (im[k] - im[q]) / 2, rr = (im[k] + im[q]) / 2, ri = (re[q] - re[k]) / 2;
			double mr = lr + rr, mi = li + ri, sr = lr - rr, si = li - ri, mm = mr * mr + mi * mi, ss = sr * sr + si * si;
			if (mm > ss) {
				double share = 1 - sqrt(ss / mm), w = weight[k], a = 0.5 * share * w, g = 1 - 0.15 * share * w;
				lr = (lr - a * mr) * g; li = (li - a * mi) * g; rr = (rr - a * mr) * g; ri = (ri - a * mi) * g;
				re[k] = lr - ri; im[k] = li + rr; re[q] = lr + ri; im[q] = rr - li;
			}
		}
		fft(true);
		double scale = 1.0 / (2.0 * n);
		for (int i = 0; i < n; i++) { outL[i] += re[i] * win[i] * scale; outR[i] += im[i] * win[i] * scale; }
	}
	// Takes any number of interleaved stereo samples, writes at most count + n, returns how many were written.
	template<class T> int process(const T* in, int count, T* out) {
		int made = 0;
		fed += count;
		while (count > 0) {
			int take = n - have < count ? n - have : count;
			for (int i = 0; i < take; i++) { inL[have + i] = in ? in[2 * i] : 0; inR[have + i] = in ? in[2 * i + 1] : 0; }
			if (in) in += 2 * take;
			have += take; count -= take;
			if (have < n) break;
			frame();
			for (int i = 0; i < hop; i++) {
				if (skip > 0) { skip--; continue; }
				out[2 * made] = (T)outL[i]; out[2 * made + 1] = (T)outR[i]; made++;
			}
			unsigned long long keep = (unsigned long long)(n - hop) * sizeof(double);
			memmove(inL, inL + hop, keep); memmove(inR, inR + hop, keep); memmove(outL, outL + hop, keep); memmove(outR, outR + hop, keep);
			for (int i = n - hop; i < n; i++) outL[i] = outR[i] = 0;
			have = n - hop;
		}
		given += made;
		return made;
	}
	// Everything still inside; writes at most 2n samples.
	template<class T> int drain(T* out) {
		long long left = fed - given;
		int made = left > 0 ? process<T>(nullptr, n, out) : 0;
		if (made > left) made = (int)left;
		reset();
		return made;
	}
};
