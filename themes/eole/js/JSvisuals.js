// The moving pictures behind the lyrics and the cover flow, drawn pixel by pixel with JSvisuals.wasm (source: visuals.c).
// Loaded by the layout panel, and once more in a background thread, where the backdrops are drawn and large covers are made smaller.
function EoleVisuals(bytes) {
	var X = new WebAssembly.Instance(new WebAssembly.Module(bytes), {}).exports, memory = X.memory, base = (X.__heap_base.value + 63) & ~63, top = base, places = {};
	function room(name, size) { // a named piece of memory, moved to the end when it has to grow
		var p = places[name];
		if(p && p.size >= size) return p.at;
		size = ((p ? size * 1.5 : size) + 63) & ~63; // a little more, the window may still be growing
		if(p && p.at + p.size == top) top = p.at;
		p = places[name] = {at: top, size: size};
		top += size;
		if(top > memory.buffer.byteLength) memory.grow(Math.ceil((top - memory.buffer.byteLength) / 65536) + 16);
		return p.at;
	}
	function floats(name, list) { var at = room(name, list.length * 4); new Float32Array(memory.buffer, at, list.length).set(list); return at; }
	function rgb(c) { return [c >> 16 & 255, c >> 8 & 255, c & 255]; }
	function hue(h, s, l) { // hue 0..100 like in the theme, saturation and lightness 0..100
		h = (h % 100 + 100) % 100 / 100; s /= 100; l /= 100;
		var a = s * Math.min(l, 1 - l), f = function(n) { var k = (n + h * 12) % 12; return Math.round(255 * (l - a * Math.max(-1, Math.min(k - 3, 9 - k, 1)))); };
		return f(0) << 16 | f(8) << 8 | f(4);
	}
	this.wasm = X;
	this.size = function(w, h) { this.w = w; this.h = h; this.at = room("out", w * h * 4); X.target(this.at, w, h); };
	this.pixels = function() { return new Uint8Array(memory.buffer, this.at, this.w * this.h * 4); };
	this.copy = function() { return gdi.CreateImageFromPixelData(this.pixels(), this.w, this.h, "bgra32"); };
	/* covers: the pixels stay in memory, so many of them as fit in the given number of places */
	this.turned = function(pixels, size, back) { // for the background thread: one cover, ready to be stored
		var from = room("from", size * size * 4), to = room("to", size * size * 7);
		new Uint8Array(memory.buffer, from, pixels.length).set(pixels);
		X.turned(from, to, size, size, back);
		return new Uint8Array(memory.buffer, to, size * size * 7).slice();
	};
	this.keep = function(name, data) { var at = room(name, data.length); new Uint8Array(memory.buffer, at, data.length).set(data); return at; };
	this.keepTurned = function(name, pixels, w, h, back) { // a picture that is made in this thread
		var from = room("from", w * h * 4), to = room(name, w * h * 7);
		new Uint8Array(memory.buffer, from, pixels.length).set(pixels);
		X.turned(from, to, w, h, back);
		return to;
	};

	/* ---------- backdrops ---------- */
	var S = {kind: "", now: 0, since: 0, t: 0, last: 0, bass: 0, slow: 0, w: 0, h: 0}, wave = {time: 0, bass: 0, mid: 0, high: 0, sparks: []}, caps = [];
	var swirls = EoleLooks;
	function swirl(m, w, h, dt) {
		var small = Math.min(1, 640 / w, 420 / h), bw = Math.max(64, Math.round(w * small)), bh = Math.max(48, Math.round(h * small)), levels = m.levels, i;
		if(S.w != bw || S.h != bh || S.kind != m.kind) { X.layers(room("a", bw * bh * 16), room("b", bw * bh * 16), bw, bh); if(S.kind != m.kind) { S.now = 0; S.since = m.now; } S.w = bw; S.h = bh; S.kind = m.kind; }
		S.t += dt;
		var bass = 0; for(i = 0; i < 14; i++) bass += levels[i] / 14;
		var hit = bass > S.slow * 1.18 + 0.05;
		S.slow += (bass - S.slow) * Math.min(1, dt * 2.5); S.bass += (bass - S.bass) * Math.min(1, dt * 12);
		var list = swirls[m.kind];
		if(m.look >= 0 && m.look < list.length) S.now = m.look;
		else if(m.now - S.since > 22000 || m.now - S.since > 13000 && hit) { S.since = m.now; S.now = (S.now + 1 + Math.floor(Math.random() * (list.length - 1))) % list.length; }
		var s = list[S.now % list.length], t = S.t, step = dt * 25, zoom = Math.pow(s[0], step * (0.6 + 1.2 * S.bass)), turn = s[1] * step * (0.5 + S.bass) * Math.PI / 180, cx = bw / 2 + Math.sin(t * 0.37) * bw * 0.06, cy = bh / 2 + Math.cos(t * 0.29) * bh * 0.06;
		var co = Math.cos(turn) / zoom, si = Math.sin(turn) / zoom; // where every pixel comes from
		X.again(co, si, cx - co * cx - si * cy, -si, co, cy + si * cx - co * cy, Math.pow(s[2], step));
		var size = Math.min(bw, bh), n = 96, tone = function(add, light) { return rgb(hue(s[4] + t * 3.1 + add, 88, light || 58)).map(function(v) { return v / 255; }); };
		var l = function(j) { return levels[Math.max(0, Math.min(levels.length - 1, j))]; }, at = function(k) { var p = Math.abs(k) * (levels.length * 0.8 - 1), a = Math.floor(p), f = p - a; return ((l(a - 1) + 2 * l(a)) * (1 - f) + (l(a + 2) + 2 * l(a + 1)) * f) / 3; };
		var path = function(q, c, half, closed) { for(var k = 0; k + 3 < q.length; k += 2) X.line(q[k], q[k + 1], q[k + 2], q[k + 3], half, c[0], c[1], c[2]); if(closed) X.line(q[q.length - 2], q[q.length - 1], q[0], q[1], half, c[0], c[1], c[2]); };
		var thick = 0.7 + 1.3 * S.bass, loop = function(radius, bump, spin, corners) { var q = []; for(var k = 0; k < n; k++) { var a = k / n * Math.PI * 2, v = at(k < n / 2 ? k * 2 / n : 2 - k * 2 / n), rad = size * (radius + bump * v) * (corners ? 0.75 + 0.35 * Math.cos(a * corners) : 1); q.push(cx + rad * Math.cos(a + spin), cy + rad * Math.sin(a + spin)); } return q; };
		if(s[3] == "ring") path(loop(0.12 + 0.1 * S.bass, 0.34, t * 0.5), tone(0), thick, true);
		else if(s[3] == "star") path(loop(0.16 + 0.14 * S.bass, 0.3, -t * 0.7, 5), tone(0), thick, true);
		else if(s[3] == "flower") { path(loop(0.12 + 0.1 * S.bass, 0.32, t * 0.9, 6), tone(0), thick, true); path(loop(0.05 + 0.08 * S.bass, 0.22, -t * 1.3, 4), tone(35), 0.6, true); }
		else if(s[3] == "ropes") for(var arm = 0; arm < 5; arm++) { // arms that reach out from the middle and wind
			var q = [];
			for(i = 0; i <= 36; i++) { var f = i / 36, a = arm / 5 * Math.PI * 2 + t * 0.8 + 1.5 * Math.sin(t * 0.7 + f * 3.2 + arm) + 0.9 * f * Math.sin(t * 1.7 + f * 7), r = size * (0.05 + 0.5 * f * (0.7 + 0.7 * at(arm / 5 * 0.7 + f * 0.2))); q.push(cx + r * Math.cos(a), cy + r * Math.sin(a)); }
			path(q, tone(arm * 13), thick);
		} else if(s[3] == "blobs") for(i = 0; i < 9; i++) { var a2 = i / 9 * Math.PI * 2 + t * 0.9, r2 = size * (0.2 + 0.16 * Math.sin(t * 0.6 + i * 1.4)), c2 = tone(i * 11, 55); X.blob(cx + r2 * Math.cos(a2), cy + r2 * Math.sin(a2), Math.max(2, size * (0.025 + 0.14 * at(i / 9))), c2[0], c2[1], c2[2], 0.9); }
		else if(s[3] == "kaleido") { // one line, mirrored into twelve parts
			for(var fold = 0; fold < 12; fold++) { var kq = [], flip = fold % 2 ? -1 : 1, turnTo = Math.floor(fold / 2) * Math.PI / 3 + t * 0.35; for(i = 0; i <= 18; i++) { var kf = i / 18, ka = flip * (0.26 + 0.24 * Math.sin(t * 0.9 + kf * 5) + 0.35 * at(kf * 0.5) * Math.sin(kf * 9 + t * 2)) + turnTo, kr = size * (0.04 + 0.44 * kf); kq.push(cx + kr * Math.cos(ka), cy + kr * Math.sin(ka)); } path(kq, tone(fold % 4 * 12), thick * 0.8); }
		} else if(s[3] == "tunnel") { for(i = 0; i < 2; i++) { var sides = i ? 6 : 48, tr = size * (0.03 + 0.1 * S.bass + 0.05 * i), tq = []; for(var tk = 0; tk < sides; tk++) { var ta = tk / sides * Math.PI * 2 + (i ? -1 : 1) * t * 0.6; tq.push(cx + tr * Math.cos(ta) * (1 + (i ? 0 : 0.5 * at(tk / sides))), cy + tr * Math.sin(ta) * (1 + (i ? 0 : 0.5 * at(tk / sides)))); } path(tq, tone(i * 30 + 60 * S.bass), thick + 0.6, true); } }
		else if(s[3] == "stars") for(i = 0; i < 6 + 14 * S.bass; i++) { var sa = Math.random() * Math.PI * 2, sr = size * (0.02 + 0.1 * Math.random()), sc = tone(Math.random() * 35, 74); X.blob(cx + sr * Math.cos(sa), cy + sr * Math.sin(sa), 1.3 + 1.6 * Math.random(), sc[0], sc[1], sc[2], 1); }
		else if(s[3] == "lotus") for(var ring = 2; ring >= 0; ring--) { var petals = 6 + ring * 2; for(i = 0; i < petals; i++) { var la = i / petals * Math.PI * 2 + (ring % 2 ? -1 : 1) * t * 0.25, lc = tone(ring * 14 + i * 2, 46 + 10 * (2 - ring)), out = size * (0.07 + 0.105 * ring) * (1 + 0.9 * at(i / petals * 0.6)); for(var bit = 0; bit < 4; bit++) X.blob(cx + out * (0.75 + 0.17 * bit) * Math.cos(la), cy + out * (0.75 + 0.17 * bit) * Math.sin(la), size * (0.05 + 0.013 * ring) * (1 - 0.2 * bit), lc[0], lc[1], lc[2], 0.5); } }
		else if(s[3] == "tornado") for(i = 0; i < 46; i++) { var wf = i / 46, wa = wf * 16 + t * (5 - 2.5 * wf), wide = size * (0.03 + 0.24 * wf) * (0.75 + 0.8 * S.bass), wy = cy + size * (0.42 - 0.84 * wf), wc = tone(wf * 28, 40 + 28 * (0.5 + 0.5 * Math.sin(wa))); X.blob(cx + size * 0.07 * Math.sin(t * 1.3 + wf * 3) + wide * Math.cos(wa), wy + wide * 0.22 * Math.sin(wa), 1.6 + 3.4 * wf + 5 * at(wf * 0.7), wc[0], wc[1], wc[2], 0.95); }
		else if(s[3] == "sphere") for(i = 0; i < 70; i++) { var py = 1 - 2 * (i + 0.5) / 70, pr = Math.sqrt(1 - py * py), pa = i * 2.39996 + t * 0.9, pz = pr * Math.sin(pa), grow = size * (0.25 + 0.16 * S.bass), pc = tone(i * 0.5, 38 + 26 * (0.5 + 0.5 * pz)); X.blob(cx + grow * pr * Math.cos(pa), cy + grow * (py * 0.95 + pz * 0.2), (1.5 + 1.8 * (pz + 1)) * (0.7 + 1.2 * at(i / 70)), pc[0], pc[1], pc[2], 0.6 + 0.35 * pz); }
		else if(s[3] == "web") { for(i = 0; i < 9; i++) { var ha = i / 9 * Math.PI * 2 + t * 0.3; path([cx, cy, cx + size * 0.46 * Math.cos(ha), cy + size * 0.46 * Math.sin(ha)], tone(0, 40), 0.4); } for(var hoop = 1; hoop < 5; hoop++) { var hq = []; for(i = 0; i < 9; i++) { var hb = i / 9 * Math.PI * 2 + t * 0.3, hr = size * 0.1 * hoop * (0.75 + 0.8 * at((i + hoop * 2) % 9 / 9)); hq.push(cx + hr * Math.cos(hb), cy + hr * Math.sin(hb)); } path(hq, tone(hoop * 9), thick * 0.7, true); } }
		else if(s[3] == "smoke") for(i = 0; i < 7; i++) { var ma = t * (0.35 + 0.07 * i) + i * 2.1, mc = tone(i % 2 ? 0 : 55, 44); X.blob(cx + bw * 0.33 * Math.sin(ma), cy + bh * 0.3 * Math.cos(ma * 1.3 + i), size * (0.08 + 0.16 * at(i / 7)), mc[0], mc[1], mc[2], 0.13 + 0.25 * S.bass); }
		else if(s[3] == "gems") for(i = 0; i < 5; i++) { var ga = i / 5 * Math.PI * 2 + t * 0.5, gx = cx + size * 0.2 * Math.cos(ga), gy = cy + size * 0.2 * Math.sin(ga), gr = size * (0.035 + 0.12 * at(i / 5)), gq = []; for(var gk = 0; gk < 6; gk++) { var gb = gk / 6 * Math.PI * 2 - t * 1.2; gq.push(gx + gr * Math.cos(gb), gy + gr * Math.sin(gb)); } path(gq, tone(i * 19, 62), thick, true); for(gk = 0; gk < 6; gk += 2) path([gx, gy, gq[2 * gk], gq[2 * gk + 1]], tone(i * 19, 50), 0.5); }
		else if(s[3] == "helix") for(i = 0; i < 2; i++) { var xq = []; for(var xk = 0; xk <= 60; xk++) { var xf = xk / 60, xa = xf * 9 + t * 2.2 + i * Math.PI; xq.push(bw * (0.04 + 0.92 * xf), cy + bh * (0.07 + 0.42 * at(Math.abs(xf - 0.5) * 1.3)) * Math.sin(xa)); } path(xq, tone(i * 42), thick); }
		else if(s[3] == "spiral") for(i = 0; i < 30; i++) { var f3 = i / 30, a3 = f3 * 9 + t * 1.4, r3 = size * 0.46 * f3, c3 = tone(f3 * 45); X.blob(cx + r3 * Math.cos(a3), cy + r3 * Math.sin(a3), 2 + 5 * at(f3), c3[0], c3[1], c3[2], 1); }
		else for(var side = 0; side < (s[3] == "twin" ? 2 : 1); side++) {
			var p = [], data = m.pcm, spots = 128;
			for(i = 0; i <= spots; i++) { var raw = data ? data[Math.floor(i / (spots + 1) * (data.length / 2)) * 2 + side] || 0 : (at(i / spots) - 0.3) * Math.sin(i * 0.55 + t * 9); p.push(i / spots * bw, cy + (s[3] == "twin" ? (side ? 0.2 : -0.2) * bh : 0) + Math.max(-0.42, Math.min(0.42, raw * 0.9)) * bh); }
			path(p, tone(side * 30), thick);
		}
		var b = rgb(m.back);
		X.grown(room("spots", w * 8), room("line", (bw + 1) * 16), b[0] * 0.35, b[1] * 0.35, b[2] * 0.35, m.words ? 0.42 : 1); // calm enough to read the words
	}
	function sheet(w, h, back, light) { // the colour behind, lighter towards the bottom for the waves
		var c = rgb(back), list = new Float32Array(h * 3);
		for(var y = 0; y < h; y++) { var u = light ? Math.max(0, y / h - 0.25) / 0.75 : 0, k = light * u * u * (3 - 2 * u); for(var i = 0; i < 3; i++) list[3 * y + i] = c[i] + (255 - c[i]) * k; }
		X.rows(floats("rows", list));
	}
	var ribbons = [[0.52, 0.17, 1.15, 0.31, 0.0, 0.16], [0.6, 0.14, 1.6, -0.23, 1.9, 0.13], [0.68, 0.13, 0.85, 0.19, 3.7, 0.2]]; // height, swing, waves across, speed, start, width
	function waves(m, w, h, dt) {
		var levels = m.levels, part = function(a, b) { var sum = 0, n = 0; for(var i = Math.floor(a * levels.length); i < b * levels.length; i++) { sum += levels[i]; n++; } return n ? sum / n : 0; }, ease = function(k, to) { wave[k] += (to - wave[k]) * Math.min(1, dt * (to > wave[k] ? 9 : 3)); };
		ease("bass", part(0, 0.22)); ease("mid", part(0.22, 0.6)); ease("high", part(0.6, 1));
		wave.time += dt * (0.55 + 0.9 * wave.mid + 0.5 * wave.bass);
		sheet(w, h, m.back, 0.13);
		var t = wave.time, from = h * 0.28, high = h * 0.72, lift = 0.55 + 0.95 * wave.bass, glow = 0.75 + 0.6 * wave.bass, top = new Float32Array(w), low = new Float32Array(w), line = new Float32Array(w), STEP = 4, count = Math.ceil(w / STEP) + 1, a1 = [], b1 = [], x, i, unit = m.unit;
		ribbons.forEach(function(b, n) {
			for(i = 0; i <= count; i++) {
				var u = i * STEP / w, a = u * Math.PI * 2 * b[2] + t * b[3] * 2.2 + b[4], sway = Math.sin(a) + 0.45 * Math.sin(a * 1.9 - t * 0.7 + n) + 0.3 * wave.mid * Math.sin(a * 3.3 + t * 1.6), middle = high * (b[0] - b[1] * lift * sway * 0.62), wide = high * b[5] * (0.35 + 0.65 * Math.abs(Math.sin(a * 0.55 + t * 0.35 + n * 1.3))) * (0.7 + 0.6 * wave.bass);
				a1[i] = from + middle - wide / 2; b1[i] = from + middle + wide / 2;
			}
			for(x = 0; x < w; x++) { i = x / STEP | 0; var f = x / STEP - i; top[x] = a1[i] + (a1[i + 1] - a1[i]) * f; low[x] = b1[i] + (b1[i + 1] - b1[i]) * f; }
			X.band(floats("top", top), floats("low", low), 0xFFFFFF, 0.055 * glow);
			for(var k = 0; k <= 4; k++) {
				var twist = 0.5 - 0.5 * Math.cos(k / 4 * Math.PI), edge = k == 0 || k == 4;
				for(x = 0; x < w; x++) line[x] = top[x] + (low[x] - top[x]) * Math.max(0, Math.min(1, twist + 0.16 * Math.sin(x / w * 7 + t + k)));
				X.curve(floats("line1", line), (edge ? 0.75 : 0.5) * unit, 0xFFFFFF, (edge ? 0.26 : 0.09) * glow, 0);
			}
		});
		while(wave.sparks.length < 18) wave.sparks.push({x: Math.random(), y: Math.random(), v: 0.012 + Math.random() * 0.03, s: 0.6 + Math.random() * 1.5, p: Math.random() * 6});
		wave.sparks.forEach(function(d) {
			d.y -= d.v * dt * (0.5 + 2.2 * wave.mid); d.x += Math.sin(t * 0.6 + d.p) * dt * 0.008;
			if(d.y < 0.05) { d.y = 0.95; d.x = Math.random(); }
			var shine = (0.1 + 0.75 * wave.high) * (0.5 + 0.5 * Math.sin(t * 3 + d.p * 5)) * Math.min(1, d.y * 3);
			if(shine > 0.03) X.spot(d.x * w, from + d.y * high, d.s * unit * 0.8, 0xFFFFFF, Math.min(0.6, shine));
		});
	}
	/* Glowing lights like the music screen of the PSP: green below, then amber, red on top. As many rows as look right for the shape of the view. */
	var lights = [];
	function lamps(m, w, h, dt) {
		var cols = 12, side = w * 0.05, cw = (w - 2 * side) / cols, step = Math.max(10, Math.min(cw * 0.62, h * 0.86 / 8.5)), rows = Math.max(8, Math.min(18, Math.floor(h * 0.84 / step))), per = m.levels.length / cols, lw = cw * 0.27, lh = Math.max(2, Math.min(step * 0.17, lw * 0.6)), strong = m.words ? 0.36 : 1;
		sheet(w, h, m.back, 0);
		for(var c = 0; c < cols; c++) {
			var most = 0, sum = 0, n = 0, l = lights[c] || (lights[c] = {at: 0, top: 0, hold: 0}), cx = side + (c + 0.5) * cw;
			for(var i = Math.floor(c * per); i < (c + 1) * per; i++) { most = Math.max(most, m.levels[i]); sum += m.levels[i]; n++; }
			var want = Math.min(1, (0.6 * most + 0.4 * sum / Math.max(1, n)) * 1.05) * rows;
			l.at += (want - l.at) * Math.min(1, dt * (want > l.at ? 24 : 8));
			if(l.at >= l.top) { l.top = l.at; l.hold = 0.45; } else if(l.hold > 0) l.hold -= dt; else l.top = Math.max(l.at, l.top - dt * rows * 0.55);
			for(var row = 0; row < rows; row++) {
				var part = (row + 0.5) / rows, cy = h - (row + 0.8) * step, tone = part > 0.86 ? 0xFF3A2A : part > 0.52 ? 0xFFA51E : hue(48 - c * 1.1, 70, 45), light = part > 0.86 ? 0xFFC8BE : part > 0.52 ? 0xFFEBA8 : 0xDCFFF5, on = Math.max(0, Math.min(1, l.at - row));
				if(on < 1) X.lamp(cx, cy, lw * 1.3, lh * 2.2, lw, lh, tone, tone, 0.13);
				if(on <= 0 && Math.floor(l.top - 0.01) == row && l.top > 0.5) on = 0.45; // the highest it has been
				if(on > 0) X.lamp(cx, cy, cw * 0.62, step * 1.15, lw, lh, tone, light, strong * on * on * (3 - 2 * on));
			}
		}
	}
	/* More of the menu of the PSP and its bigger sister: one broad calm wave, fine threads, and drifting lights. */
	function xmb(m, w, h, dt) {
		var levels = m.levels, part = function(a, b) { var sum = 0, n = 0; for(var i = Math.floor(a * levels.length); i < b * levels.length; i++) { sum += levels[i]; n++; } return n ? sum / n : 0; }, ease = function(k, to) { wave[k] += (to - wave[k]) * Math.min(1, dt * (to > wave[k] ? 7 : 2.5)); };
		ease("bass", part(0, 0.22)); ease("mid", part(0.22, 0.6)); ease("high", part(0.6, 1));
		wave.time += dt * (0.5 + 0.6 * wave.mid + 0.35 * wave.bass);
		var t = wave.time, c = rgb(m.back), unit = m.unit, light = function(k) { return c.map(function(v) { return v + (255 - v) * k; }); }, shade = function(k) { return c.map(function(v) { return v * k; }); }, line = new Float32Array(w), x, i, n, STEP = 4, count = Math.ceil(w / STEP) + 1, spots = [];
		var corners = [shade(0.62), light(0.02), light(0.05), light(m.kind == "xmb" ? 0.3 : 0.16)], list = [];
		corners.forEach(function(v) { list.push(v[2], v[1], v[0], 0); });
		X.sky(floats("sky", list));
		var curve = function(make) { for(i = 0; i <= count; i++) spots[i] = make(i * STEP / w); for(x = 0; x < w; x++) { i = x / STEP | 0; var f = x / STEP - i; line[x] = spots[i] + (spots[i + 1] - spots[i]) * f; } return floats("line1", line); };
		var swell = 0.6 + 0.9 * wave.bass;
		if(m.kind == "xmb") for(n = 0; n < 4; n++) {
			var at = curve(function(u) { var a = u * (3.1 + 0.5 * n) + t * (0.32 + 0.06 * n) + n * 1.7; return h * (0.5 + 0.055 * n + 0.085 * swell * (Math.sin(a) + 0.45 * Math.sin(a * 1.7 - t * 0.3 + n))); });
			X.slope(at, h * (0.42 - 0.05 * n), 0xFFFFFF, 0.13 + 0.05 * wave.bass);
			X.curve(at, h * 0.018, 0xFFFFFF, 0.16 + 0.12 * wave.bass, 1);
			X.curve(at, 0.7 * unit, 0xFFFFFF, 0.34, 0);
		}
		else if(m.kind == "threads") for(n = 0; n < 26; n++) {
			var k = n / 25, at2 = curve(function(u) { var a = u * 5.2 + t * 0.55, one = 0.56 + 0.12 * swell * (Math.sin(a) + 0.4 * Math.sin(a * 1.9 + t * 0.4)), two = 0.6 + 0.14 * swell * (Math.sin(a * 0.8 + 1.9) + 0.35 * Math.sin(a * 2.3 - t * 0.6)); return h * (one + (two - one) * k + 0.02 * Math.sin(k * 9 + u * 7 + t)); });
			X.curve(at2, (n % 5 ? 0.45 : 0.75) * unit, 0xFFFFFF, (n % 5 ? 0.13 : 0.32) + 0.12 * wave.high, 0);
		}
		else {
			for(n = 0; n < 2; n++) { var at3 = curve(function(u) { var a = u * (4 + n) + t * 0.4 + n * 2.2; return h * (0.56 + 0.05 * n + 0.09 * swell * (Math.sin(a) + 0.4 * Math.sin(a * 2.1 - t * 0.5))); }); X.slope(at3, h * 0.2, 0xFFFFFF, 0.08); X.curve(at3, 0.6 * unit, 0xFFFFFF, 0.22, 0); }
			while(drift.length < 130) drift.push({x: Math.random(), y: Math.random() * 2 - 1, v: 0.012 + Math.random() * 0.05, s: Math.pow(Math.random(), 2.4), p: Math.random() * 6.3});
			drift.forEach(function(d) {
				d.x += d.v * dt * (0.5 + 1.8 * wave.mid); if(d.x > 1.02) { d.x = -0.02; d.y = Math.random() * 2 - 1; }
				var a = d.x * 4 + t * 0.4, y = h * (0.56 + 0.09 * swell * (Math.sin(a) + 0.4 * Math.sin(a * 2.1 - t * 0.5)) + d.y * (0.07 + 0.16 * Math.abs(Math.sin(d.p))) * (1 + 0.7 * wave.bass)), shine = (0.25 + 0.75 * wave.high + 0.35 * wave.bass) * (0.55 + 0.45 * Math.sin(t * 3.4 + d.p * 5)), r = (0.7 + 3.4 * d.s) * unit;
				if(d.s > 0.35) X.lamp(d.x * w, y, r * 4, r * 4, r * 0.5, r * 0.5, 0xFFFFFF, 0xFFFFFF, Math.min(0.5, shine * 0.5)); else X.spot(d.x * w, y, r, 0xFFFFFF, Math.min(0.85, shine));
			});
		}
	}
	var drift = [];
	/* The other visualizers of the PSP music player. */
	var fields = { // size, bend, hardness, rings, colours from low to high, what the music does: rings on water, or only movement
		water: [2.6, 1.3, 1.25, 9, ["2F8FBE", "5DB9DC", "8AD6EC", "C2F0FA", "F4FEFF"]], clouds: [1.7, 2.6, 2.3, 5, ["1B1464", "5A35D6", "E23A8C", "E8141E", "7A0A12", "F2501A", "FFC23C", "FFF6E0"]],
		lime: [5.5, 0.8, 1.1, 12, ["A9BE14", "BDD11F", "C9DC2B", "D6E645"]], amber: [3.4, 1.6, 1.3, 11, ["D9973F", "E6AC58", "EFBE72", "F7D49A"]]
	}, drops = [], sinceDrop = 0, beat = 0;
	function field(m, w, h, dt) {
		var f = fields[m.kind], small = Math.min(1, 360 / w, 240 / h), bw = Math.max(48, Math.round(w * small)), bh = Math.max(36, Math.round(h * small)), bass = 0, i, list = [], quiet = m.kind == "clouds";
		if(S.w != bw || S.h != bh || S.kind != m.kind) { X.layers(room("a", bw * bh * 16), room("b", bw * bh * 16), bw, bh); S.w = bw; S.h = bh; S.kind = m.kind; drops = []; }
		for(i = 0; i < 14; i++) bass += m.levels[i] / 14;
		var hit = bass > beat * 1.1 + 0.03; beat += (bass - beat) * Math.min(1, dt * 3); S.t += dt * (0.35 + 1.5 * bass); sinceDrop += dt;
		if(!quiet && (hit && sinceDrop > 0.16 || sinceDrop > 1.6)) { sinceDrop = 0; drops.push({x: Math.random() * w / h, y: Math.random(), r: 0, s: 0.25 + 0.4 * bass}); }
		drops = drops.filter(function(d) { d.r += dt * 0.42; d.s *= Math.exp(-dt * 1.5); return d.s > 0.02; }).slice(-14);
		drops.forEach(function(d) { list.push(d.x, d.y, d.r, d.s); });
		if(quiet) for(i = 0; i < 3; i++) list.push(w / h * (0.5 + 0.4 * Math.sin(S.t * 0.31 + i * 2.1)), 0.5 + 0.4 * Math.cos(S.t * 0.27 + i * 1.7), 0, 0.5 * m.levels[6 + i * 16]);
		var colours = [];
		f[4].forEach(function(v) { var c = rgb(parseInt(v, 16)); colours.push(c[2] / 255, c[1] / 255, c[0] / 255, 0); });
		X.field(S.t, f[0], f[1], f[2], floats("colours", colours), f[4].length, floats("drops", list.length ? list : [0, 0, 0, 0]), list.length / 4, f[3]);
		X.grown(room("spots", w * 8), room("line", (bw + 1) * 16), 0, 0, 0, quiet && m.words ? 0.5 : 1);
	}
	var strings = [];
	function pinched(m, w, h, dt) { // lines that are tied together at both ends
		sheet(w, h, m.back, 0);
		S.t += dt;
		var data = m.pcm, line = new Float32Array(w), one = typeof m.paint == "number", tone = one ? m.paint : hue(83 + S.t * 1.3, 90, 52), core = one ? lighter(m.paint, 0.55) : hue(83 + S.t * 1.3, 95, 78), many = null, bright = null, strong = m.words ? 0.6 : 1, n = 90;
		if(m.paint == "rgb") { // the whole rainbow, flowing along the lines
			many = room("many", w * 4, Uint32Array); bright = room("bright", w * 4, Uint32Array);
			var a1 = new Uint32Array(w), b1 = new Uint32Array(w), table = [];
			for(var c = 0; c < 100; c++) table.push([hue(c, 95, 55), hue(c, 100, 80)]);
			for(c = 0; c < w; c++) { var q = table[Math.floor((c / w * 100 - S.t * 14) % 100 + 100) % 100]; a1[c] = q[0]; b1[c] = q[1]; }
			new Uint32Array(X.memory.buffer, many, w).set(a1); new Uint32Array(X.memory.buffer, bright, w).set(b1);
		}
		var now = []; // the shape of the sound right now; the lines are its last few shapes
		for(var i = 0; i <= n; i++) { var u = i / n, sum = 0; if(data) { var at = Math.floor(u * (data.length / 2 - 24)); for(var k = 0; k < 24; k++) sum += data[2 * (at + k)] / 24; } else sum = m.levels[Math.floor(u * 71)] * 0.4 * Math.sin(i * 0.7 + S.t * 5); now.push(sum * Math.pow(Math.sin(Math.PI * u), 1.6)); }
		sinceDrop += dt;
		if(sinceDrop > 0.07 || !strings.length) { sinceDrop = 0; strings.unshift(now); strings.length = Math.min(9, strings.length); } else strings[0] = now;
		for(var s = strings.length - 1; s >= 0; s--) {
			for(var x = 0; x < w; x++) { var p = x / w * n, j = Math.floor(p), f = p - j; f = f * f * (3 - 2 * f); var v = strings[s][j] + (strings[s][Math.min(n, j + 1)] - strings[s][j]) * f; line[x] = h * 0.5 - v * h * (0.75 - 0.03 * s) * (s % 2 ? -0.8 : 1); }
			var place = floats("line1", line), part = 1 - s / 10;
			if(many) { X.ribbon(place, 6 * m.unit, many, 0.3 * part * strong, 1); X.ribbon(place, (s ? 0.7 : 1.2) * m.unit, s ? many : bright, (s ? 0.75 * part : 1) * strong, 0); continue; }
			X.curve(place, 6 * m.unit, tone, 0.3 * part * strong, 1);
			X.curve(place, (s ? 0.7 : 1.2) * m.unit, s ? tone : core, (s ? 0.75 * part : 1) * strong, 0);
		}
	}
	/* Burst: heads of light whirl around a dark middle and leave tentacles of rings behind them, like lights out of focus. The whole thing
	   lives in a room that is seen from above, from the side and from everywhere between. */
	var dust = [], heads = [], born = 0, view = {t: 0, tilt: 0.5, turn: 0, low: 0, high: 0};
	function burst(m, w, h, dt) {
		var small = Math.min(1, 760 / w, 500 / h), bw = Math.max(64, Math.round(w * small)), bh = Math.max(48, Math.round(h * small)), levels = m.levels, bass = 0, all = 0, i;
		if(S.w != bw || S.h != bh || S.kind != m.kind) { X.layers(room("a", bw * bh * 16), room("b", bw * bh * 16), bw, bh); S.w = bw; S.h = bh; S.kind = m.kind; dust = []; }
		for(i = 0; i < 12; i++) bass += levels[i] / 12;
		for(i = 0; i < levels.length; i++) all += levels[i] / levels.length;
		view.low += (bass - view.low) * Math.min(1, dt * 7); view.high += (all - view.high) * Math.min(1, dt * 5);
		view.t += dt * (0.55 + 0.9 * view.high);
		var t = view.t, COUNT = 10, sun = 0.62 + 0.6 * view.low, ground = [];
		[[0.27, 0.46, 0.34], [0.33, 0.50, 0.10], [0.07, 0.17, 0.09], [0.02, 0.05, 0.01]].forEach(function(c) { ground.push(c[0] * sun, c[1] * sun, c[2] * sun, 0); });
		X.ground(floats("ground", ground));
		// how it is looked at: mostly from above, now and then from the side
		var tilt = 0.25 + 0.95 * Math.pow(0.5 + 0.5 * Math.sin(t * 0.33), 2), ct = Math.cos(tilt * 1.25), st = Math.sin(tilt * 1.25), spin = 1.15 + 0.75 * Math.sin(t * 0.21), size = bh * 0.52;
		view.turn += dt * spin * (0.55 + 1.1 * view.low);
		for(i = 0; i < COUNT; i++) {
			var p = heads[i] || (heads[i] = {a: i / COUNT * 6.2832, c: [[1, 0.95, 0.78], [0.8, 0.95, 1], [0.86, 1, 0.8], [1, 0.86, 0.6], [0.95, 0.98, 0.92]][i % 5], b: 2 + Math.floor(i * 5.5), l: 0});
			p.l += (levels[Math.min(levels.length - 1, p.b)] - p.l) * Math.min(1, dt * 12);
			var a = p.a + view.turn + 0.35 * Math.sin(t * 0.9 + i * 2.4), rad = 0.24 + 0.13 * Math.sin(t * 0.53 + i * 1.7) + 0.16 * p.l;
			p.x = rad * Math.cos(a); p.y = rad * Math.sin(a); p.z = 0.22 * Math.sin(t * 0.8 + i * 1.3); p.t = a;
		}
		born += dt * 24;
		while(born >= 1) { born--; for(i = 0; i < COUNT; i++) { var q = heads[i], out = 0.16 + 0.42 * q.l; for(var n = 0; n < 2; n++) { var j = function(v) { return v * (Math.random() + Math.random() - 1); }; dust.push({x: q.x + j(0.02), y: q.y + j(0.02), z: q.z + j(0.02), u: out * Math.cos(q.t) + j(0.085), v: out * Math.sin(q.t) + j(0.085), o: 0.24 * Math.sin(t * 1.7 + i * 2.1) + j(0.07), age: 0, life: 2.6 + 1.6 * Math.random(), c: q.c, l: 0.35 + 0.9 * q.l, s: 0.8 + 0.45 * Math.random()}); } } }
		if(dust.length > 1500) dust.splice(0, dust.length - 1500);
		var cx = bw * (m.words && bw > bh * 1.1 ? 0.64 : 0.5) + bw * 0.06 * Math.sin(t * 0.27), cy = bh * (0.5 + 0.05 * Math.cos(t * 0.23)), swirl = 0.42 * dt, cs = Math.cos(swirl), sn = Math.sin(swirl), slow = Math.pow(0.75, dt), put = function(x, y, z, far) { // to the screen; returns x, y and how near it is
			var up = y * ct - z * st, deep = y * st + z * ct, near = 1 / (1.35 - deep * 0.55);
			return [cx + x * size * near * 1.55, cy + up * size * near * 1.55, near, deep];
		};
		dust = dust.filter(function(d) {
			d.age += dt; if(d.age > d.life) return false;
			var x = d.x * cs - d.y * sn; d.y = d.x * sn + d.y * cs; d.x = x;
			d.u *= slow; d.v *= slow; d.x += d.u * dt; d.y += d.v * dt; d.z += d.o * dt; d.o -= 0.05 * dt;
			var s = put(d.x, d.y, d.z), k = d.age / d.life, blur = Math.abs(s[3]) * 0.9, rad = bh * (0.019 + 0.016 * blur + 0.003 * k) * s[2] * d.s, fade = Math.min(1, d.age * 7) * Math.pow(1 - k, 1.25) * d.l / (1 + 1.6 * blur), young = Math.max(0, 1 - d.age * 1.6);
			X.ring(s[0], s[1], rad, d.c[0], d.c[1], d.c[2], fade * (0.065 + 0.11 * young), fade * (0.32 - 0.22 * young), Math.max(0.9, rad * 0.11));
			return true;
		});
		heads.forEach(function(p) { var s = put(p.x, p.y, p.z), v = Math.max(0, p.l - 0.35); X.puff(s[0], s[1], bh * (0.03 + 0.035 * p.l) * s[2], p.c[0], p.c[1], p.c[2], 0.16 + 1.7 * v, 0); });
		X.grown(room("spots", w * 8), room("line", (bw + 1) * 16), 0, 0, 0, m.words ? 0.62 : 1);
	}
	/* Wings: one tail of dots that swoops over a bright ground, pink where it is new and loud, then orange, then yellow. */
	var birds = [], birdAt = 0;
	function wings(m, w, h, dt) {
		var levels = m.levels, bass = 0, all = 0, i, size = Math.min(w, h * 1.6);
		sheet(w, h, m.back, 0);
		for(i = 0; i < 12; i++) bass += levels[i] / 12;
		for(i = 0; i < levels.length; i++) all += levels[i] / levels.length;
		view.low += (bass - view.low) * Math.min(1, dt * 8); view.high += (all - view.high) * Math.min(1, dt * 6);
		var sun = 0.93 + 0.26 * view.low, rows = [], top = [176, 216, 6], low = [153, 182, 8];
		for(i = 0; i < h; i++) { var g = i / h; for(var c = 0; c < 3; c++) rows.push(Math.min(c == 1 ? 246 : 232, (top[c] + (low[c] - top[c]) * g) * sun)); }
		X.rows(floats("rows", rows));
		birdAt += dt;
		var STEP = 1 / 60, loud = view.low > 0.34 || view.high > 0.3;
		while(birdAt >= STEP) {
			birdAt -= STEP; S.t += STEP;
			for(i = 0; i < 2; i++) {
				var b = birds[i] || (birds[i] = {x: 0.1 - i * 0.3, y: 0.1 * i, a: 1 + 3 * i, trail: [], on: i ? 0 : 1, n: 0}), t = S.t + i * 7.3, far = Math.sqrt(b.x * b.x * 1.1 + b.y * b.y * 3.2), home = Math.atan2(-b.y, -b.x), off = Math.atan2(Math.sin(home - b.a), Math.cos(home - b.a));
				if(i) b.on += ((loud ? 1 : 0) - b.on) * 0.02;
				b.a += STEP * (2.1 * Math.sin(t * 0.83) + 3.4 * Math.sin(t * 1.9 + 1) * (0.4 + view.low) + off * Math.max(0, far - 0.16) * 26);
				var speed = 0.12 + 1.15 * Math.pow(i ? view.high * 1.3 : view.low, 1.3) + 0.12 * Math.sin(t * 2.7);
				b.x += STEP * speed * Math.cos(b.a); b.y += STEP * speed * Math.sin(b.a);
				if(b.n++ % 2 == 0) { b.trail.unshift({x: b.x, y: b.y, dx: Math.cos(b.a) * speed * STEP * 2, dy: Math.sin(b.a) * speed * STEP * 2, l: i ? view.high * 1.4 : view.low, on: b.on, age: 0}); if(b.trail.length > 64) b.trail.pop(); }
				b.trail.forEach(function(d) { d.age += STEP; });
			}
		}
		var cx = w * 0.5, cy = h * 0.5, between = function(a, b, k) { return Math.round(a + (b - a) * k); }, PINK = [250, 176, 250], ORANGE = [248, 174, 92], YELLOW = [250, 212, 40], LIFE = 2.1;
		birds.forEach(function(b) {
			for(var i = b.trail.length - 1; i >= 0; i--) {
				var d = b.trail[i], k = d.age / LIFE; if(k >= 1 || d.on < 0.03) continue;
				var heat = Math.max(0, Math.min(1, d.l * 2.1 - k * 2.2)), late = Math.max(0, Math.min(1, (k - 0.18) * 1.9)), colour = 0;
				for(var c = 0; c < 3; c++) { var v = between(between(ORANGE[c], YELLOW[c], late), PINK[c], heat); colour = colour << 8 | v; }
				var r = size * (0.006 + 0.0052 * Math.min(1, d.l * 1.3)) * (1 - 0.55 * k), strong = Math.min(1, (1 - k) * 1.5) * d.on, x = cx + d.x * size, y = cy + d.y * size, long = Math.min(0.45, Math.max(0, Math.sqrt(d.dx * d.dx + d.dy * d.dy) * size / r - 1.6) * 0.18);
				X.spot(x, y, r * 1.45, colour, 0.16 * strong);
				if(long > 0.02) X.spot(x - d.dx * size * long * 0.5, y - d.dy * size * long * 0.5, r * 0.94, colour, strong);
				X.spot(x, y, r, colour, strong);
				if(long > 0.02) X.spot(x + d.dx * size * long * 0.5, y + d.dy * size * long * 0.5, r * 0.94, colour, strong);
			}
		});
	}
	/* The cassette. The tape moves from the left reel to the right one while the song plays. */
	var LETTERS = {A: "0E11111F111111", B: "1E11111E11111E", C: "0F10101010100F", D: "1E11111111111E", E: "1F10101E10101F", I: "0E04040404040E", M: "111B1515111111", N: "11191513111111", O: "0E11111111110E", P: "1E11111E101010", R: "1E11111E141211", S: "0F10100E01011E", T: "1F040404040404", Y: "11110A04040404",
		0: "0E11131519110E", 1: "040C040404040E", 2: "0E11010204081F", 3: "1E01010E01011E", 4: "02060A121F0202", 5: "1F101E0101110E", 6: "0608101E11110E", 7: "1F010204080808", 8: "0E11110E11110E", 9: "0E11110F01020C"};
	function pixels(words, x, y, dot, colour, strong) { // in the letters of an old display; returns how wide it was
		dot = Math.max(1, Math.round(dot));
		for(var i = 0; i < words.length; i++) { var l = LETTERS[words[i]]; if(l) for(var row = 0; row < 7; row++) { var bits = parseInt(l.substr(2 * row, 2), 16); for(var b = 0; b < 5; b++) if(bits & 16 >> b) X.box(Math.round(x + (6 * i + b) * dot), Math.round(y + row * dot), dot, dot, colour, strong); } }
		return 6 * words.length * dot;
	}
	var reel = 0;
	function cassette(m, w, h, dt) {
		sheet(w, h, m.back, 0);
		var tone = function(c, k) { // behind the lyrics everything is darker
			if(!m.words) return c;
			var out = 0;
			for(var i = 0; i < 24; i += 8) out |= Math.round((c >> i & 255) * k + (m.back >> i & 255) * (1 - k)) << i;
			return out;
		};
		var shape = function(p, c) { X.poly(floats("poly", p), p.length / 2, c, 1); };
		var top = m.top || 0, inner = h - top, label = top + Math.round(inner * 0.8), stripe = Math.round(inner * 0.13), wh = Math.min(inner * 0.56, w * 0.3), high = wh * 2, red = tone(0xE2452F, 0.45), cream = tone(0xF4EFC6, 0.3), black = tone(0x14120F, 0.45), all = 256, done = Math.max(0, Math.min(1, m.progress || 0)), bass = 0, i;
		for(i = 0; i < 10; i++) bass += m.levels[i] / 10;
		reel += dt * 1.9;
		X.box(0, top, w, label - top, red, all);
		X.box(0, label, w, stripe, cream, all);
		var ww = Math.min(w * 0.76, wh * 3.44), wx = (w - ww) / 2, wy = top + (label - top - wh) / 2, round = high * 0.03, dot = high / 150;
		// the dark window with round corners
		var brown = tone(0x2A1A14, 0.45), fine = tone(0x8C876C, 0.45), ring = tone(0x2B2824, 0.45);
		X.box(Math.round(wx + round), Math.round(wy), Math.round(ww - 2 * round), Math.round(wh), black, all);
		X.box(Math.round(wx), Math.round(wy + round), Math.round(ww), Math.round(wh - 2 * round), black, all);
		[wx + round, wx + ww - round].forEach(function(x) { X.spot(x, wy + round, round, black, 1); X.spot(x, wy + wh - round, round, black, 1); });
		var mid = wy + wh / 2, far = ww * 0.29, r = wh * 0.27, mw = ww * 0.33, mh = wh * 0.8, mx = w / 2 - mw / 2, my = mid - mh / 2;
		// the little window: how much tape is left on the left, and on the right already
		X.box(Math.round(mx), Math.round(my), Math.round(mw), Math.round(mh), cream, all);
		var left = mw * (0.62 - 0.5 * done), right = mw * (0.12 + 0.5 * done), bulge = mh * 0.06;
		for(i = 0; i < mh; i++) { var u = (i / mh - 0.5) * 2, bend = bulge * (1 - u * u); X.box(Math.round(mx), Math.round(my) + i, Math.round(Math.max(0, left - bulge + bend)), 1, brown, all); var rw = Math.round(Math.max(0, right - bulge + bend)); X.box(Math.round(mx + mw) - rw, Math.round(my) + i, rw, 1, brown, all); }
		X.box(Math.round(mx), Math.round(mid), Math.round(mw), Math.max(1, Math.round(dot * 0.8)), fine, 190);
		for(i = 1; i < 6; i++) X.box(Math.round(mx + mw * i / 6), Math.round(mid - mh * 0.09), Math.max(1, Math.round(dot * 0.8)), Math.round(mh * 0.18), fine, 190);
		// two reels with six teeth, they turn a little faster when they are nearly empty
		[-1, 1].forEach(function(side) {
			var x = w / 2 + side * far * 1.18, full = side < 0 ? 1 - done : done, a0 = -reel * (1.5 - 0.7 * full);
			X.spot(x, mid, r, cream, 1); X.spot(x, mid, r * 0.86, ring, 1); X.spot(x, mid, r * 0.8, cream, 1); X.spot(x, mid, r * 0.52, black, 1);
			for(var k = 0; k < 6; k++) {
				var a = a0 + k * Math.PI / 3, c = Math.cos(a), s = Math.sin(a), tooth = function(d, q) { return [x + c * d - s * q, mid + s * d + c * q]; }, b = r * 0.085;
				shape([].concat(tooth(r * 0.3, -b), tooth(r * 0.56, -b), tooth(r * 0.56, b), tooth(r * 0.3, b)), cream);
				var g = a + Math.PI / 6; X.spot(x + r * 0.67 * Math.cos(g), mid + r * 0.67 * Math.sin(g), r * 0.055, ring, 1);
			}
		});
		var side1 = (wx) / 2, ink = tone(0x1A1512, 0.45), minutes = String(Math.max(1, m.minutes || 15));
		var tiny = Math.max(1, Math.round(Math.min(dot, wx / 38)));
		if(wx > 34) {
			pixels("A", side1 - tiny * 7.5, wy + wh * 0.16, tiny * 3, ink, all); pixels("SIDE", side1 - tiny * 12, wy + wh * 0.72, tiny, ink, all);
			pixels(minutes, w - side1 - minutes.length * tiny * 6, wy + wh * 0.26, tiny * 2, ink, all); pixels("MIN", w - side1 - tiny * 9, wy + wh * 0.72, tiny, ink, all);
		}
		var ly = label + stripe / 2 - dot * 4;
		pixels("TYPE I", wx, ly, dot * 1.1, ink, all); pixels("STEREO", wx + ww - 36 * Math.max(1, Math.round(dot * 1.1)), ly, dot * 1.1, ink, all);
		var arrow = tone(0xD8321F, 0.45), ax = w / 2 - high * 0.05, ay = ly + dot * 4, al = high * 0.1, at = high * 0.012;
		X.box(Math.round(ax), Math.round(ay - at / 2), Math.round(al * 0.7), Math.max(1, Math.round(at)), arrow, all);
		shape([ax + al * 0.62, ay - at * 2.2, ax + al, ay, ax + al * 0.62, ay + at * 2.2], arrow);
		// a level meter below, like the lights of a recorder
		var bars = 24, bx = w / 2 - high * 0.4, bw = high * 0.8 / bars; for(i = 0; i < bars; i++) X.box(Math.round(bx + i * bw), Math.round(label + stripe + (h - label - stripe) / 2 - high * 0.012), Math.max(1, Math.round(bw * 0.7)), Math.max(2, Math.round(high * 0.025)), i > 19 ? 0xE2452F : i > 14 ? 0xE7B23A : 0x5FBF7A, i < bass * bars * 1.1 ? m.words ? 120 : 230 : 40);
	}
	var stacks = [];
	function lighter(c, part) { var out = 0; for(var i = 0; i < 24; i += 8) { var v = c >> i & 255; out |= Math.round(v + (255 - v) * part) << i; } return out; }
	var flowing = 0;
	function blocks(m, w, h, dt) { // little tiles that pile up
		flowing += dt * 12;
		var size = Math.max(8, Math.round(Math.min(w / 34, h / 22))), cols = Math.floor(w / size), side = (w - cols * size) >> 1, gap = Math.max(1, Math.round(size * 0.1)), most = Math.floor(h * 0.62 / size);
		sheet(w, h, m.back, 0);
		for(var c = 0; c < cols; c++) {
			var dark = 0xE8486A, light = 0xEF5F7E;
			if(m.paint == "rgb") { dark = hue(c / cols * 100 - flowing, 82, 55); light = hue(c / cols * 100 - flowing, 88, 63); } else if(typeof m.paint == "number") { dark = m.paint; light = lighter(m.paint, 0.16); }
			var l = m.levels[Math.min(m.levels.length - 1, Math.floor(c / cols * m.levels.length * 0.92))], want = 1 + l * most, s = stacks[c] === undefined ? stacks[c] = 1 : stacks[c] += (want - stacks[c]) * Math.min(1, dt * (want > stacks[c] ? 18 : 5)), whole = Math.floor(s);
			for(var row = 0; row <= whole; row++) { var part = row < whole ? 1 : s - whole; if(part > 0.05) X.box(side + c * size, h - (row + 1) * size, size - gap, size - gap, (c + row) % 2 ? dark : light, Math.round(256 * part * (m.words ? 0.6 : 1))); }
		}
	}
	function columns(m, w, h, dt) { // the bars of the Windows Media Player with their falling caps
		var n = m.levels.length, high = h * 0.62, step = w / n, wide = Math.max(2, Math.floor(step * 0.78)), cap = Math.max(2, Math.round(3 * m.unit)), strong = m.words ? 128 : 243, bands = 14;
		sheet(w, h, m.back, 0);
		for(var i = 0; i < n; i++) {
			var left = Math.round(i * step), tall = Math.round(m.levels[i] * (high - 2 * cap)), c = caps[i] || (caps[i] = {at: 0, v: 0, hold: 0});
			for(var b = 0; b < bands; b++) {
				var from = Math.round(high * b / bands), to = Math.min(tall, Math.round(high * (b + 1) / bands)), k = b / (bands - 1);
				if(to <= from) break;
				X.box(left, h - to, wide, to - from, Math.round(24 + 226 * k) << 16 | Math.round(168 + 70 * k) << 8 | Math.round(60 - 30 * k), strong);
			}
			if(tall >= c.at) { c.at = tall; c.v = 0; c.hold = 0.35; } else if(c.hold > 0) c.hold -= dt; else { c.v += high * 1.5 * dt; c.at = Math.max(0, c.at - c.v * dt); }
			X.box(left, Math.round(h - c.at - cap - 1), wide, cap, 0xE6F0FF, strong);
		}
	}
	function scope(m, w, h) {
		sheet(w, h, m.back, 0);
		var data = m.pcm, strong = m.words ? 0.62 : 1, line = new Float32Array(w), n = 240;
		for(var side = 0; side < 2; side++) {
			var middle = h * (side ? 0.66 : 0.34), value = function(i) { return middle - Math.max(-1, Math.min(1, (data ? data[Math.floor(i / (n + 1) * (data.length / 2)) * 2 + side] || 0 : 0) * 1.3)) * h * 0.17; };
			for(var x = 0; x < w; x++) { var p = x / w * n, i = Math.floor(p), f = p - i; line[x] = value(i) + (value(Math.min(n, i + 1)) - value(i)) * f; }
			var at = floats("line1", line);
			X.curve(at, 7 * m.unit, side ? 0x3FA0FF : 0x46E05A, 0.45 * strong, 1);
			X.curve(at, 0.85 * m.unit, side ? 0x9CCBFF : 0xA8FFB4, 0.95 * strong, 0);
		}
	}
	function plainBars(m, w, h) {
		var n = m.levels.length, high = h * 0.38, step = w / n, gap = Math.max(2, Math.round(step * 0.22));
		sheet(w, h, m.back, 0);
		for(var i = 0; i < n; i++) { var left = Math.round(i * step), tall = Math.round(m.levels[i] * high); X.box(left + (gap >> 1), h - tall, Math.round((i + 1) * step) - left - gap, tall, 0xFFFFFF, Math.round(256 * (0.06 + 0.09 * m.levels[i]))); }
	}
	this.given = function(m, small, sw, sh) { // a picture of one of the originals of Windows, in the size of the view
		this.size(m.w, m.h);
		if(S.w != sw || S.h != sh || S.kind != "given") { X.layers(room("a", sw * sh * 16), room("b", sw * sh * 16), sw, sh); S.w = sw; S.h = sh; S.kind = "given"; }
		var at = room("small", sw * sh * 4), b = rgb(m.back);
		new Uint8Array(memory.buffer, at, sw * sh * 4).set(small.subarray(0, sw * sh * 4));
		X.taken(at);
		X.grown(room("spots", m.w * 8), room("line", (sw + 1) * 16), b[0] * 0.35, b[1] * 0.35, b[2] * 0.35, m.words ? 0.5 : 1);
		return this.copy();
	};
	this.plain = function(m) { this.size(m.w, m.h); sheet(m.w, m.h, m.back, 0); return this.copy(); };
	this.frame = function(m) { // m: kind, w, h, back, levels, pcm, words, unit, now
		var dt = Math.min(0.12, Math.max(0, (m.now - S.last) / 1000));
		S.last = m.now;
		this.size(m.w, m.h);
		if(m.kind == "wave") waves(m, m.w, m.h, dt); else if(m.kind == "leds") lamps(m, m.w, m.h, dt); else if(fields[m.kind]) field(m, m.w, m.h, dt); else if(m.kind == "wings") wings(m, m.w, m.h, dt); else if(m.kind == "burst") burst(m, m.w, m.h, dt); else if(m.kind == "tape") cassette(m, m.w, m.h, dt); else if(m.kind == "lines") pinched(m, m.w, m.h, dt); else if(m.kind == "blocks") blocks(m, m.w, m.h, dt); else if(m.kind == "xmb" || m.kind == "threads" || m.kind == "lights") xmb(m, m.w, m.h, dt); else if(m.kind == "wmpbars") columns(m, m.w, m.h, dt);
		else if(m.kind == "scope") scope(m, m.w, m.h); else if(swirls[m.kind]) swirl(m, m.w, m.h, dt); else plainBars(m, m.w, m.h);
		return this.copy();
	};
}
/* The looks of the swirling backdrops: zoom, turn in degrees, how much stays, shape, hue, name */
var EoleLooks = {
	milk: [[1.035, 0.9, 0.95, "ring", 12, "Ripples"], [1.05, -1.4, 0.935, "scope", 40, "Horizon"], [1.022, 2.4, 0.963, "star", 70, "Star"], [0.972, 1.1, 0.94, "ring", 55, "Into the deep"], [1.06, 0, 0.925, "twin", 88, "Two voices"], [1.03, -3.2, 0.956, "spiral", 25, "Galaxy"],
		[1.045, 0.6, 0.945, "kaleido", 62, "Kaleidoscope"], [1.08, 0.3, 0.93, "tunnel", 33, "Tunnel"], [1.02, 1.5, 0.965, "helix", 5, "Helix"]],
	alchemy: [[1.028, 1.6, 0.963, "ropes", 78, "Ropes"], [1.04, -0.8, 0.953, "ropes", 8, "Ropes on fire"], [1.02, 0.4, 0.968, "scope", 60, "Silk"], [1.045, 2.2, 0.95, "ropes", 45, "Emerald ropes"], [1.03, -1.8, 0.96, "helix", 85, "Twisted pair"], [1.035, 1.2, 0.955, "web", 52, "Web"]],
	battery: [[1.05, 4.2, 0.96, "blobs", 5, "Comets"], [0.965, -3.4, 0.963, "blobs", 50, "Whirlpool"], [1.07, 1.5, 0.945, "flower", 80, "Bloom"], [1.03, -5, 0.963, "flower", 30, "Pinwheel"], [1.04, 0.8, 0.95, "kaleido", 15, "Kaleidoscope"], [1.09, 0.4, 0.93, "tunnel", 66, "Event horizon"],
		[1.075, 0.2, 0.94, "stars", 58, "Star field"], [1.018, 0.7, 0.962, "lotus", 90, "Lotus"], [1.015, 2.8, 0.95, "tornado", 42, "Tornado"], [1.03, 0.5, 0.94, "sphere", 60, "Bright sphere"], [1.025, -1.6, 0.955, "web", 35, "Spider web"], [1.012, 0.9, 0.978, "smoke", 3, "Smoke and water"],
		[1.05, -0.9, 0.94, "gems", 72, "Gemstones"], [1.03, 3.1, 0.958, "helix", 20, "Helix"]]
};
/* The covers in the room. m: w, h, back, size, cy = middle of the covers, at = place in the row, count, tex(i) = [address, side of the picture],
   flip 0..1 = how far the front cover is turned over, panel = [address, w, h, cy] of what is on its back. Returns where every cover is seen: [i, left, right]. */
function EoleFlow(v, m) {
	var size = m.size, f = size * 2.3, most = 1.2, cx = m.w / 2, seen = [], c = [m.back >> 16 & 255, m.back >> 8 & 255, m.back & 255], X = v.wasm;
	v.size(m.w, m.h);
	X.box(0, 0, m.w, m.h, m.back, 256);
	var spot = function(d) { // where a cover stands: middle, depth, sine and cosine of its turn
		var far = Math.abs(d), s = d < 0 ? -1 : 1, near = Math.min(1, far), ease = near * near * (3 - 2 * near), turn = -s * most * ease;
		return {x: s * (size * 0.87 * near + Math.max(0, far - 1) * size * 0.235), z: size * 0.3 * ease, sn: Math.sin(turn), cs: Math.cos(turn), k: ease};
	};
	var edge = function(p, w, side) { return cx + f * (p.x + side * 0.5 * w * p.cs) / (f + p.z + side * 0.5 * w * p.sn); };
	var draw = function(i, left, right) {
		var d = i - m.at, p = spot(d), t = m.tex(i), a = Math.max(left, edge(p, size, -1)), b = Math.min(right, edge(p, size, 1)), dim = 0.34 * m.flip;
		if(b <= a) return null;
		X.card(t[0], t[1], t[1], cx, m.cy, f, p.x, p.z, p.sn, p.cs, size, size, dim + (d < 0 ? 0.06 : 0.36) * p.k, dim + (d < 0 ? 0.36 : 0.06) * p.k, 0.3, Math.round(a), Math.round(b), m.back);
		seen.push([i, Math.round(a), Math.round(b)]);
		return [a, b];
	};
	var front = Math.max(0, Math.min(m.count - 1, Math.round(m.at))), p0 = spot(front - m.at), from = edge(p0, size, -1), to = edge(p0, size, 1), i, r;
	if(m.flip > 0) { from = cx - size * 0.47; to = cx + size * 0.47; }
	for(i = front + 1, r = to; i < m.count && r < m.w; i++) { var b = draw(i, r, m.w); if(b) r = Math.max(r, b[1]); else if(i > front + 1) break; }
	for(i = front - 1, r = from; i >= 0 && r > 0; i--) { var g = draw(i, 0, r); if(g) r = Math.min(r, g[0]); else if(i < front - 1) break; }
	if(!(m.flip > 0)) { if(m.count) draw(front, 0, m.w); return seen; }
	var k = m.flip, turn = Math.PI * k, wide = size + (m.panel[1] - size) * k, high = size + (m.panel[2] - size) * k, cy = m.cy + (m.panel[3] - m.cy) * k, back = turn > Math.PI / 2, t = back ? m.panel : m.tex(front), a = back ? turn - Math.PI : turn, dark = 0.35 * Math.abs(Math.sin(a));
	f = Math.max(f, wide * 1.6);
	X.card(t[0], t[1], back ? t[2] : t[1], cx, cy, f, 0, 0.5 * wide * Math.abs(Math.sin(a)), Math.sin(a), Math.cos(a), wide, high, a > 0 ? 0 : dark, a > 0 ? dark : 0, 0.3 * (1 - k), 0, m.w, m.back);
	return seen;
}
/* The originals of the Windows Media Player run in a process of their own (originals.h of the component). This writes down for it what is
   playing, and reads the picture it has made last. m.original: folder, kind 0..2, preset, state, rate. */
function EoleOriginals() {
	var turn = Math.floor(Date.now() / 10) % 1000000000, sound = new Uint8Array(4136), view = new DataView(sound.buffer), heads = [new Uint8Array(64), new Uint8Array(64)], pixels = null, now = {turn: -1, seen: 0}, kind = -1, since = 0, real = new Float32Array(2048), imaginary = new Float32Array(2048);
	function bands(pcm, side, step, to) { // how loud each of 1024 frequencies is, 0..255
		var N = 2048, i, j, k, n, n2 = pcm.length / 2;
		for(i = 0, j = 0; i < N; i++) { var at = i * step; real[j] = at < n2 ? pcm[2 * at + side] * (0.5 - 0.5 * Math.cos(2 * Math.PI * i / N)) : 0; imaginary[j] = 0; for(k = N >> 1; j & k; k >>= 1) j ^= k; j |= k; }
		for(n = 2; n <= N; n <<= 1) for(k = 0; k < n >> 1; k++) {
			var a = -2 * Math.PI * k / n, c = Math.cos(a), s = Math.sin(a);
			for(i = k; i < N; i += n) { j = i + (n >> 1); var x = real[j] * c - imaginary[j] * s, y = real[j] * s + imaginary[j] * c; real[j] = real[i] - x; imaginary[j] = imaginary[i] - y; real[i] += x; imaginary[i] += y; }
		}
		for(i = 0; i < 1024; i++) sound[to + i] = Math.max(0, Math.min(255, (20 * Math.log10(Math.sqrt(real[i] * real[i] + imaginary[i] * imaginary[i]) / (N / 4) + 1e-9) + 72) / 72 * 255));
	}
	this.tell = function(o, w, h, pcm, stop) {
		[0x534C5645, ++turn, w, h, o.kind, o.preset, o.state, stop ? 1 : 0].forEach(function(v, i) { view.setInt32(4 * i, v, true); });
		view.setBigInt64(32, BigInt(Date.now()) * 10000n, true);
		if(pcm && !stop) {
			var step = o.rate > 60000 ? 2 : 1, n = pcm.length / 2;
			for(var side = 0; side < 2; side++) { bands(pcm, side, step, 40 + 1024 * side); for(var i = 0; i < 1024; i++) sound[2088 + 1024 * side + i] = i * step < n ? Math.max(0, Math.min(255, Math.round(128 + 127 * pcm[2 * i * step + side]))) : 128; }
		} else sound.fill(0, 40, 2088).fill(128, 2088);
		utils.WriteBinaryFile(o.folder + "\\sound.bin", sound);
	};
	this.newest = function(o) { // {turn, w, h, kind, presets, preset, stage, result, way, lit, data} or null
		var files = heads.map(function(head, i) { var f = null; try { f = utils.OpenBinaryReader(o.folder + "\\picture" + i + ".bin"); if(f && f.Read(head) < 64) { f.Close(); f = null; } } catch(e) { f = null; } return f; });
		var info = heads.map(function(head, i) { var v = new DataView(head.buffer); return files[i] && v.getUint32(0, true) == 0x534C5645 ? ["turn", "w", "h", "kind", "presets", "preset", "stage", "result", "way", "lit"].reduce(function(all, n, k) { all[n] = v.getInt32(4 + 4 * k, true); return all; }, {}) : null; });
		var best = info[0] && (!info[1] || info[0].turn > info[1].turn) ? 0 : 1, d = info[best];
		if(d && d.w > 0 && d.h > 0) { var size = d.w * d.h * 4; if(!pixels || pixels.length < size) pixels = new Uint8Array(size); if(files[best].Read(pixels, 0, size) == size) d.data = pixels; }
		files.forEach(function(f) { try { if(f) f.Close(); } catch(e) {} });
		return d;
	};
	this.frame = function(v, m) { // the picture, and how it goes; without a picture the own version takes over
		var o = m.original, small = Math.min(1, 960 / m.w, 960 / m.h), w = Math.max(16, Math.round(m.w * small)), h = Math.max(16, Math.round(m.h * small)), t = Date.now();
		if(o.kind != kind) { kind = o.kind; since = t; now = {turn: -1, seen: 0}; }
		this.tell(o, w, h, m.pcm);
		var d = this.newest(o);
		if(d && d.turn != now.turn) { d.seen = t; now = d; }
		var info = {kind: now.kind, stage: now.stage, result: now.result, way: now.way, lit: now.lit, presets: now.presets, preset: now.preset, alive: t - now.seen < 1500};
		if(info.alive && now.kind == kind && now.lit && now.data) return [v.given(m, now.data, now.w, now.h), info];
		if(t - since < 3000 && !(info.alive && now.kind == kind && now.result < 0)) return [v.plain(m), info]; // it is just starting
		return [null, info];
	};
}
if(typeof window === "undefined") { // the background thread
	var visuals = null, originals = null, used = 0, clearTimer = 0, clear = function() { clearTimer = 0; used = 0; try { CollectGarbage(); } catch(e) {} };
	onmessage = function(e) {
		var m = e.data, image;
		if(m.image) { // the large originals are not needed again
			used += m.image.Width * m.image.Height * 4;
			if(used > 120e6) clear(); else if(!clearTimer) clearTimer = setTimeout(clear, 1500);
		}
		try {
			if(m.type == "start") visuals = new EoleVisuals(m.bytes);
			else if(m.type == "frame") {
				var made = null, info = null;
				if(m.original) try { if(!originals) originals = new EoleOriginals(); made = originals.frame(visuals, m); info = made[1]; made = made[0]; } catch(e) { info = {stage: 0, result: 0, why: String(e)}; }
				image = made || visuals.frame(m);
				postMessage({type: "frame", image: image, w: m.w, h: m.h, kind: m.kind, back: m.back, original: info, own: !made}, [image]);
			}
			else if(m.type == "small") { // any other cover
				var least = Math.min(m.image.Width, m.image.Height);
				image = (m.image.Width == m.image.Height ? m.image : m.image.Clone(Math.floor((m.image.Width - least) / 2), Math.floor((m.image.Height - least) / 2), least, least)).Resize(m.size, m.size, 7);
				postMessage({type: "small", key: m.key, image: image}, [image]);
			} else if(m.type == "cover") { // a large cover for the cover flow
				var side = Math.min(m.image.Width, m.image.Height);
				image = m.image.Width == m.image.Height ? m.image : m.image.Clone(Math.floor((m.image.Width - side) / 2), Math.floor((m.image.Height - side) / 2), side, side);
				var data = visuals.turned(image.Resize(m.size, m.size, 7).GetPixelData("bgra32"), m.size, m.back);
				postMessage({type: "cover", key: m.key, size: m.size, data: data}, [data.buffer]);
			}
		} catch(error) { postMessage({type: "failed", what: m.type, key: m.key, why: String(error)}); }
	};
}
