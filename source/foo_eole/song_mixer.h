// Joins two songs: a plain fade, or a DJ style one (beats lined up, bass handed over halfway).
// The last seconds of the running song are held back; when it ends they are mixed with the start of the next one.
#pragma once
#ifdef _WIN32
extern "C" { double sin(double); double cos(double); double sqrt(double); double tan(double); void* memmove(void*, const void*, unsigned long long); }
#else
#include <cmath>
#include <cstring>
#endif

struct Frames { // interleaved samples, first in first out
	double* data = nullptr; size_t room = 0, start = 0, count = 0; // start and count in frames
	unsigned ch = 2;
	double* at(size_t i) { return data + (start + i) * ch; }
	bool grow(size_t extra) {
		size_t need = (start + count + extra) * ch;
		if (need <= room) return true;
		if ((count + extra) * ch <= room / 2) { memmove(data, at(0), count * ch * sizeof(double)); start = 0; return true; }
		size_t next = (count + extra) * ch * 2;
		double* fresh = (double*)operator new(next * sizeof(double));
		if (!fresh) return false;
		if (count) memmove(fresh, at(0), count * ch * sizeof(double));
		operator delete(data);
		data = fresh; room = next; start = 0;
		return true;
	}
	bool add(const double* from, size_t n) { if (!grow(n)) return false; memmove(at(count), from, n * ch * sizeof(double)); count += n; return true; }
	void drop(size_t n) { if (n > count) n = count; start += n; count -= n; if (!count) start = 0; }
	void clear() { start = count = 0; }
};

struct SongMixer {
	enum { PLAY, JOIN };
	int style = 1; double seconds = 6; // style: 1 fade, 2 DJ
	Frames held, head;
	int state = PLAY; unsigned rate = 0, ch = 0, tailRate = 0;
	bool sameAlbum = false; double lastShift = 0;
	static constexpr double QUIET = 0.003, ALIGN = 0.75, SPARE = 2.0; // -50 dB; how far beats may be moved; room for silence at the end

	void release() { operator delete(held.data); operator delete(head.data); held = Frames(); head = Frames(); }
	void reset() { held.clear(); head.clear(); state = PLAY; }
	size_t frames(double s) const { return (size_t)(s * rate); }
	double latency() const { return rate ? (double)held.count / (state == JOIN ? tailRate : rate) + (double)head.count / rate : 0; }

	static double loud(Frames& f, size_t from, size_t to) { double top = 0; for (size_t i = from * f.ch; i < to * f.ch; i++) { double v = f.at(0)[i]; if (v < 0) v = -v; if (v > top) top = v; } return top; }
	void trimEnd() { while (held.count > 64 && loud(held, held.count - 64, held.count) < QUIET) held.count -= 64; }
	void trimStart() { while (head.count > 64 && loud(head, 0, 64) < QUIET) head.drop(64); }

	// The idea behind every beat finder: how much louder each 10 ms gets, low notes counted extra.
	static int onsets(Frames& f, unsigned rate, size_t n, double* out, int most) {
		size_t hop = rate / 100; int made = 0; double low = 0, k = 1 - 2 * 3.14159265 * 150 / rate, was = 0, wasLow = 0;
		if (n > f.count) n = f.count;
		for (size_t i = 0; i + hop <= n && made < most; i += hop) {
			double e = 0, el = 0;
			for (size_t j = 0; j < hop; j++) { double v = 0; for (unsigned c = 0; c < f.ch; c++) v += f.at(i + j)[c]; low = k * low + (1 - k) * v; e += v * v; el += low * low; }
			e = sqrt(e / hop); el = sqrt(el / hop);
			double up = e > was ? e - was : 0, upLow = el > wasLow ? el - wasLow : 0;
			out[made++] = up + 2 * upLow; was = e; wasLow = el;
		}
		double mean = 0; for (int i = 0; i < made; i++) mean += out[i];
		if (made) mean /= made;
		for (int i = 0; i < made; i++) out[i] -= mean;
		return made;
	}
	// How many frames the new song has to wait so that its beats fall on those of the old one.
	size_t beatShift(size_t mix) {
		enum { MOST = 1400 };
		double* a = (double*)operator new(2 * MOST * sizeof(double));
		if (!a) return 0;
		double* b = a + MOST; int na = onsets(held, rate, held.count, a, MOST), nb = onsets(head, rate, mix, b, MOST), limit = (int)(ALIGN * 100);
		double best = 0; int at = 0;
		for (int s = 0; s <= limit; s++) {
			double sum = 0, pa = 0, pb = 0;
			for (int i = 0; i < nb && i + s < na; i++) { sum += a[i + s] * b[i]; pa += a[i + s] * a[i + s]; pb += b[i] * b[i]; }
			double score = pa > 0 && pb > 0 ? sum / sqrt(pa * pb) : 0;
			if (score > best) { best = score; at = s; }
		}
		operator delete(a);
		return best > 0.15 ? (size_t)at * (rate / 100) : 0;
	}
	bool matchRate() { // the old song is only fading out, so a smooth curve through its samples is good enough
		if (tailRate == rate) return true;
		Frames next; next.ch = ch;
		double step = (double)tailRate / rate; size_t n = (size_t)((double)held.count / step);
		if (!next.grow(n + 1)) return false;
		for (size_t i = 0; i < n; i++) {
			double pos = i * step; size_t p = (size_t)pos; double t = pos - p;
			const double *y1 = held.at(p), *y0 = p ? held.at(p - 1) : y1, *y2 = p + 1 < held.count ? held.at(p + 1) : y1, *y3 = p + 2 < held.count ? held.at(p + 2) : y2;
			for (unsigned c = 0; c < ch; c++) {
				double c1 = .5 * (y2[c] - y0[c]), c2 = y0[c] - 2.5 * y1[c] + 2 * y2[c] - .5 * y3[c], c3 = .5 * (y3[c] - y0[c]) + 1.5 * (y1[c] - y2[c]);
				next.data[i * ch + c] = ((c3 * t + c2) * t + c1) * t + y1[c];
			}
		}
		next.count = n;
		operator delete(held.data); held = next; tailRate = rate;
		return true;
	}
	struct Low { // 12 dB per octave low pass; what it leaves out is the rest, so both together are always the original
		double b0, b1, b2, a1, a2, x1[8] = {}, x2[8] = {}, y1[8] = {}, y2[8] = {};
		Low(double f, double rate) { double w = tan(3.14159265358979 * f / rate), n = 1 / (1 + 1.41421356 * w + w * w); b0 = w * w * n; b1 = 2 * b0; b2 = b0; a1 = 2 * (w * w - 1) * n; a2 = (1 - 1.41421356 * w + w * w) * n; }
		double run(double x, unsigned c) { double y = b0 * x + b1 * x1[c] + b2 * x2[c] - a1 * y1[c] - a2 * y2[c]; x2[c] = x1[c]; x1[c] = x; y2[c] = y1[c]; y1[c] = y; return y; }
	};
	static double ease(double t) { return t <= 0 ? 0 : t >= 1 ? 1 : t * t * (3 - 2 * t); }

	// out(samples, frames, rate) receives what can be played.
	template<class Out> void join(Out&& out) {
		bool tight = sameAlbum && held.count > 2205 && head.count > 2205 && loud(held, held.count - 2205, held.count) > .03 && loud(head, 0, 2205) > .03;
		if (tight || held.ch != head.ch || held.count < 64 || head.count < 64) out(held.at(0), held.count, tailRate); // live albums and the like run on without a gap
		else {
			trimEnd(); trimStart();
			if (matchRate() && held.count && head.count) {
				size_t want = frames(seconds), mix = want < head.count ? want : head.count;
				if (mix > held.count) mix = held.count;
				// The old song gets a little spare time in front, the new one may start anywhere in it.
				size_t spare = style == 2 ? frames(ALIGN) : 0, before = held.count > mix + spare ? held.count - mix - spare : 0;
				out(held.at(0), before, rate);
				held.drop(before);
				size_t shift = style == 2 ? beatShift(mix) : 0;
				if (shift > held.count) shift = 0;
				lastShift = (double)shift / rate;
				out(held.at(0), shift, rate);
				held.drop(shift);
				mix = held.count < head.count ? held.count : head.count;
				Low lowOld(170, rate), lowNew(170, rate);
				for (size_t i = 0; i < mix; i++) {
					double t = (i + .5) / mix, a = cos(t * 1.57079633), b = sin(t * 1.57079633), bass = ease((t - .42) / .16);
					double *o = held.at(i), *n = head.at(i);
					for (unsigned c = 0; c < ch; c++) {
						if (style == 2) { double lo = lowOld.run(o[c], c), ln = lowNew.run(n[c], c); n[c] = lo * (1 - bass) + (o[c] - lo) * a + ln * bass + (n[c] - ln) * b; }
						else n[c] = o[c] * a + n[c] * b;
						if (n[c] > 1 || n[c] < -1) { double v = n[c] < 0 ? -n[c] : n[c], s = 1 + (v - 1) / (1 + 4 * (v - 1)); n[c] = n[c] < 0 ? -s : s; } // two loud songs together
					}
				}
			} else out(held.at(0), held.count, tailRate);
		}
		Frames old = held; held = head; head = old; head.clear();
		state = PLAY;
	}
	template<class Out> void push(const double* x, size_t n, unsigned newRate, unsigned newCh, Out&& out) {
		if (state == PLAY && held.count && (newRate != rate || newCh != ch)) { out(held.at(0), held.count, rate); held.clear(); }
		if (state == JOIN && head.count && (newRate != rate || newCh != ch)) join(out), out(held.at(0), held.count, rate), held.clear();
		if (state == PLAY && !held.count) held.ch = newCh;
		if (state == JOIN && !head.count) head.ch = newCh;
		rate = newRate; ch = newCh;
		if (state == JOIN) { head.add(x, n); if (head.count >= frames(seconds + 1.5)) join(out); }
		else held.add(x, n);
		if (state == PLAY) { size_t keep = frames(seconds + ALIGN + SPARE); if (held.count > keep) { size_t go = held.count - keep; out(held.at(0), go, rate); held.drop(go); } }
	}
	template<class Out> void songEnded(Out&& out) { if (state == JOIN) join(out); if (held.count) { state = JOIN; tailRate = rate; head.clear(); } }
	template<class Out> void finish(Out&& out) { if (state == JOIN && head.count) join(out); if (held.count) out(held.at(0), held.count, state == JOIN ? tailRate : rate); reset(); }
};
