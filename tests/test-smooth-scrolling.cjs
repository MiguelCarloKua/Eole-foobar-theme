// Runs each panel's real scrollStep and the real timer loop on a simulated clock.
const assert = require('node:assert/strict'), fs = require('node:fs'), path = require('node:path'), vm = require('node:vm');
const read = n => fs.readFileSync(path.join(__dirname, '../themes/eole/js', n), 'utf8').replace(/\r\n/g, '\n');
const motion = read('JStheme_common.js').match(/^var EoleMotion = \{[^]*?^\};/m)[0];

function setup(file) {
    const step = read(file).match(/^\tthis\.scrollStep = function\(dt\) \{[^]*?^\t\}/m)[0];
    const c = vm.createContext({ t: 1e6, frames: [], scripts: 0, MAX: 5000, tick: null });
    vm.runInContext(`
        Date.now = () => t; var setInterval = (f, ms) => { tick = f; period = ms; return 1; }, period = 0;
        var window = { IsVisible: true, Repaint() { frames.push([t, scroll_]); } };
        var scroll = 0, scroll_ = 0, scroll_prev = 0, isScrolling = false, repaintforced, repaint_main;
        var g_first_populate_done = true, g_first_populate_launched = true, cScrollBar = { visible: true };
        var properties = { smooth_scroll_value: 0.5, scrollSmoothness: 2.5 }, g_cursor = { x: 0, y: 0 };
        var check_scroll = s => Math.max(0, Math.min(MAX, s)), g_scrollbar = { check_scroll };
        var g_showlist = { delta_: 0, delta: 0 };
        ${motion}
        var brw = new function() { ${step}
            this.finishLoading = true; this.rowHeight = 200; this.rows = [1]; this.active = 0;
            this.scrollbar = { updateScrollbar() {} }; this.gettags = this.getlimits = () => {};
            this.setActiveRow = () => { this.active++; }; this.timerScript = () => { scripts++; }; };
        EoleMotion.start();`, c);
    c.run = (ms, period = 15) => { for (const end = c.t + ms; c.t < end;) { c.t += period; c.tick(); } };
    return c;
}
const get = (c, e) => vm.runInContext(e, c);

for (const file of ['WSHgraphicbrowser_trackinfos.js', 'WSHsmoothplaylist_trackinfos.js', 'WSHsmoothplaylistmanager.js', 'WSHfilter.js']) {
    let c = setup(file);
    assert.equal(get(c, 'period'), 15);
    get(c, 'scroll = 600'); c.run(1500);
    assert.equal(get(c, 'scroll_'), 600, file + ': reaches the target exactly');
    const pos = c.frames.map(f => f[1]);
    assert.ok(pos.every((p, i) => !i || p >= pos[i - 1]), file + ': never moves backwards');
    assert.ok(pos.at(-1) - pos.at(-2) < 1, file + ': no visible snap at the end');
    const count = c.frames.length; c.run(1000);
    assert.equal(c.frames.length, count, file + ': no repaints when idle');
    assert.equal(get(c, 'isScrolling'), false);
    assert.ok(Math.abs(c.scripts - 2500 / 40) <= 2, file + ': other timer work keeps its 40 ms pace');

    // Position after 200 ms matches at 25 fps, 60 fps and on an uneven timer
    const at200 = p => { const d = setup(file); get(d, 'scroll = 3000'); d.run(200, p); return get(d, 'scroll_') * 1; };
    assert.ok(Math.abs(at200(40) - at200(20)) < 1 && Math.abs(at200(40) - at200(10)) < 1, file + ': speed is independent of frame rate');

    c = setup(file); get(c, 'scroll = 99999'); c.run(3000);
    assert.equal(get(c, 'scroll_'), 5000, file + ': stops at the end of the list');
    c = setup(file); get(c, 'window.IsVisible = false; scroll = 600'); c.run(300);
    assert.equal(c.frames.length, 0, file + ': hidden panels do no scrolling work');
}
// 0 means "smooth scrolling off" in the grid's settings
const off = setup('WSHgraphicbrowser_trackinfos.js');
get(off, 'properties.smooth_scroll_value = 0; scroll = 600'); off.run(15);
assert.equal(get(off, 'scroll_'), 600);

// Track list expand/collapse uses the real drawing expressions
const src = read('WSHgraphicbrowser_trackinfos.js');
const grow = src.match(/^ *g_showlist\.delta_ = Math\.ceil\(\(g_showlist\.delta_ < .*$/m)[0], shrink = src.match(/^ *g_showlist\.delta_ = \(g_showlist\.delta_ > 5\).*$/m)[0];
for (const value of [0, 0.3, 0.9]) for (const dt of [1, 15, 40]) {
    const c = vm.createContext({});
    const n = vm.runInContext(`${motion}; var g_showlist = { delta: 3, delta_: 0 }, n = 0;
        (function() { var expandStep = 1 - EoleMotion.remaining(${value}, ${dt});
            while (g_showlist.delta_ < 600 && n < 5000) { ${grow}; n++; }
            while (g_showlist.delta_ > 0 && n < 9000) { ${shrink}; n++; } }).call({ rowHeight: 200 }); [n, g_showlist.delta_]`, c);
    assert.ok(n[0] < 5000 && n[1] === 0, `expand finishes at ${value}/${dt}`);
}
console.log('Smooth scrolling tests passed');
