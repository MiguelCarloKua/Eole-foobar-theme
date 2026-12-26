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
	var swirls = { // zoom, turn in degrees, how much stays, shape, hue
		milk: [[1.035, 0.9, 0.95, "ring", 12], [1.05, -1.4, 0.935, "scope", 40], [1.022, 2.4, 0.963, "star", 70], [0.972, 1.1, 0.94, "ring", 55], [1.06, 0, 0.925, "twin", 88], [1.03, -3.2, 0.956, "spiral", 25]],
		alchemy: [[1.028, 1.6, 0.963, "ropes", 78], [1.04, -0.8, 0.953, "ropes", 8], [1.02, 0.4, 0.968, "scope", 60], [1.045, 2.2, 0.95, "ropes", 45]],
		battery: [[1.05, 4.2, 0.96, "blobs", 5], [0.965, -3.4, 0.963, "blobs", 50], [1.07, 1.5, 0.945, "flower", 80], [1.03, -5, 0.963, "flower", 30]]
	};
	function swirl(m, w, h, dt) {
		var small = Math.min(1, 640 / w, 420 / h), bw = Math.max(64, Math.round(w * small)), bh = Math.max(48, Math.round(h * small)), levels = m.levels, i;
		if(S.w != bw || S.h != bh || S.kind != m.kind) { X.layers(room("a", bw * bh * 16), room("b", bw * bh * 16), bw, bh); if(S.kind != m.kind) { S.now = 0; S.since = m.now; } S.w = bw; S.h = bh; S.kind = m.kind; }
		S.t += dt;
		var bass = 0; for(i = 0; i < 14; i++) bass += levels[i] / 14;
		var hit = bass > S.slow * 1.18 + 0.05;
		S.slow += (bass - S.slow) * Math.min(1, dt * 2.5); S.bass += (bass - S.bass) * Math.min(1, dt * 12);
		var list = swirls[m.kind];
		if(m.now - S.since > 22000 || m.now - S.since > 13000 && hit) { S.since = m.now; S.now = (S.now + 1 + Math.floor(Math.random() * (list.length - 1))) % list.length; }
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
	function lamps(m, w, h) {
		var cols = 12, rows = 8, high = h * 0.84, side = w * 0.05, cw = (w - 2 * side) / cols, ch = high / (rows + 0.6), per = m.levels.length / cols, lw = cw * 0.184, lh = Math.max(2, ch * 0.075), strong = m.words ? 0.6 : 1;
		sheet(w, h, m.back, 0);
		for(var c = 0; c < cols; c++) {
			var most = 0, sum = 0, n = 0, green = hue((186 - c * 3.6) / 3.6, 62, 46);
			for(var i = Math.floor(c * per); i < (c + 1) * per; i++) { most = Math.max(most, m.levels[i]); sum += m.levels[i]; n++; }
			var lit = Math.round((0.6 * most + 0.4 * sum / Math.max(1, n)) * rows * 1.08), cx = side + (c + 0.5) * cw;
			for(var row = 0; row < rows; row++) {
				var cy = h - (row + 0.75) * ch, tone = row == 7 ? 0xFF3020 : row > 3 ? 0xFFA018 : green;
				if(row < lit) X.lamp(cx, cy, cw * 0.52, ch * 0.88, lw, lh, tone, row == 7 ? 0xFFBEB4 : row > 3 ? 0xFFE896 : 0xD6FFF4, strong);
				else X.box(Math.round(cx - lw), Math.round(cy - lh), Math.round(2 * lw), Math.round(2 * lh), tone, 50);
			}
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
		if(m.kind == "wave") waves(m, m.w, m.h, dt); else if(m.kind == "leds") lamps(m, m.w, m.h); else if(m.kind == "wmpbars") columns(m, m.w, m.h, dt);
		else if(m.kind == "scope") scope(m, m.w, m.h); else if(swirls[m.kind]) swirl(m, m.w, m.h, dt); else plainBars(m, m.w, m.h);
		return this.copy();
	};
}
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
