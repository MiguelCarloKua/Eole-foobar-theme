/* What the DJ plays and says. It works the way radio stations do: the hour is not sorted by genre but built from categories (the songs you play
   now, the ones that were on a lot before, old ones, new ones, Filipino ones), with a different plan for every part of the day and the week.
   No artist comes twice within a few songs, the energy moves in small steps, and old songs do not follow each other from the same years.
   No panel functions in here, so it can be tried out without the player.
   Songs: {title, artist, albumArtist, album, y (year), g (genres), bpm, length, plays, days (since the last play, -1 never), since (days in the library), heart, key} */
var EoleDj = (function() {
	var OPM = new RegExp("^(" + ("eraserheads|the eraserheads|rivermaya|parokya ni edgar|ben ?& ?ben|ben and ben|december avenue|sb19|bini|moira( dela torre)?|iv of spades|cup of joe|adie|arthur nery|zack tabudlo|tj monterde|sugarfree|hale|callalily|cuesh[eé]|bamboo|kamikazee|silent sanctuary|up dharma down|udd|sponge ?cola|orange (and|&) lemons|(the )?itchyworms|freestyle|south border|side a|true faith|neocolours|introvoys|the dawn|aegis|asin|apo hiking society|vst ?(&|and) ?co\\.?|hotdog|cinderella|(the )?boyfriends|freddie aguilar|juan de la cruz( band)?|florante|basil valdez|rey valera|sharon cuneta|regine velasquez(-alcasid)?|gary valenciano|martin nievera|pops fernandez|ogie alcasid|janno gibbs|jaya|lani misalucha|kyla|nina|m\\.?y\\.?m\\.?p\\.?|sarah geronimo|christian bautista|erik santos|kz( tandingan)?|yeng constantino|kitchie nadal|barbie almalbis|barbie'?s cradle|hungry young poets|wolfgang|razorback|slapshock|greyhoundz|chicosci|typecast|urbandub|franco|rico blanco|ebe dancel|johnoy danao|reese lansangan|munimuni|ang bandang shirley|the ransom collective|lola amour|juan ?karlos( labajo)?|unique( salonga)?|magnus haven|the juans|this band|agsunta|i belong to the zoo|nobita|skusta clee|gloc[- ]?9|francis m(agalona|\\.)?|andrew e\\.?|salbakuta|loonie|abra|shanti dope|al james|flow g|ex battalion|hev abi|siakol|mayonnaise|6cyclemind|moonstar ?88|imago|brownman revival|tropical depression|joey ayala|grace nono|noel cabangon|jose mari chan|ric segreto|joey albert|kuh ledesma|zsa zsa padilla|raymond lauchengco|louie heredia|dingdong avanzado|rachel alejandro|smokey mountain|bituin escalante|jona|morissette|darren( espanto)?|daniel padilla|james reid|nadine lustre|alamat|g22|hori7on|dilaw|dionela|maki|amiel sol|earl agustin|fitterkarma|over october|any name'?s okay|syd hartha|clara benin|leanne ?(&|and) ?naara|ace banzuelo|matthaios|nik makino|bugoy drilon|jovit baldivino|jed madela|angeline quinto|juris( fernandez)?|(aiza|ice) seguerra|carol banawa|jolina magdangal|donna cruz|vina morales|dessa|jessa zaragoza|roselle nava|april boy( regino)?|renz verano|willy garte|imelda papin|victor wood|eddie peregrina|nora aunor|pilita corrales|1096 gang|bandang lapis|shamrock|sandwich|pupil|cambio|ely buendia|true faith|color it red|teeth|yano|after image|tuesday vargas|nyoy volante|jimmy bondoc|paolo santos|piolo pascual|paolo valenciano|sitti|richard reynoso|chad borja|keempee de leon|manilyn reynes|jeremiah|jireh lim|michael pangilinan|marion aunor|donnalyn bartolome|yuridope|ron henley|smugglaz|curse one|repablikan|hambog ng sagpro( krew)?|still one|joshua garcia|rob deniel|nameless kids|autotelic|she'?s only sixteen|tanya markova|gracenote|general luna|soapdish|join the club|hilera|chocolate factory|true ?faith|kjwan|kala|radioactive sago project|parokya").split("|").join("|") + ")$", "i");
	var OPM_GENRE = /\b(opm|pinoy|filipin|tagalog|kundiman|bisaya|p-?pop)\b/i, XMAS = /\b(christmas|x-?mas|pasko|paskong|noche buena|santa claus|santa baby|jingle|noel|silent night|holy night|mistletoe|snowman|rudolph|joy to the world|feliz navidad|winter wonderland|let it snow|kampana ng simbahan|simbang gabi|last christmas|deck the hall|merry little)\b/i;
	var LOUD = /edm|electro|house|techno|trance|dance|disco|funk|drum|dubstep|hardstyle|metal|punk|hard rock|trap|reggaeton|ska|grime|budots/i, SOFT = /ballad|acoustic|ambient|folk|classical|piano|lo.?fi|jazz|bossa|easy listening|soft|adult contemporary|singer|kundiman|sleep|new age|soul|r&b|love/i;
	var NOT_YEAR = /hits|best|gold\b|antholog|collection|essential|remaster|anniversary|deluxe|greatest|ultimate|live\b|classics|compil|edition|reissue|now that|soundtrack|karaoke/i;

	/* ---------- the songs ---------- */
	function know(t) { // once for every song
		if(t.dj) return t.dj;
		var g = t.g.join(" "), loud = LOUD.test(g), soft = SOFT.test(g), e = (loud ? 1 : 0) - (soft ? 1 : 0);
		if(t.bpm) e = e * 0.6 + (t.bpm >= 118 ? 0.8 : t.bpm <= 88 ? -0.8 : 0);
		if(/\b(acoustic|piano|unplugged|ballad|slowed)\b/i.test(t.title)) e -= 0.8;
		if(/\b(remix|dance mix|club mix)\b/i.test(t.title)) e += 0.7;
		return t.dj = {energy: Math.max(-2, Math.min(2, e)), opm: OPM.test(t.albumArtist) || OPM.test(t.artist) || OPM_GENRE.test(g), xmas: XMAS.test(t.title) || XMAS.test(t.album) || XMAS.test(g), sure: !NOT_YEAR.test(t.album) && !NOT_YEAR.test(t.title), who: String(t.albumArtist || t.artist).toLowerCase()};
	}
	function part(now) { var h = now.getHours(); return h < 5 ? "late" : h < 10 ? "morning" : h < 15 ? "midday" : h < 19 ? "drive" : h < 23 ? "night" : "late"; }
	// how lively it should be: easy in the office and at night, up in the morning and on the way home, highest on Friday and Saturday evening
	function mood(now) { var p = part(now), d = now.getDay(); return (p == "night" && (d == 5 || d == 6) ? 1 : {late: -1, morning: 0.4, midday: -0.1, drive: 0.7, night: -0.5}[p]) - (d === 0 ? 0.5 : 0); }
	function shuffle(list) { var a = list.slice(); for(var i = a.length - 1; i > 0; i--) { var k = Math.floor(Math.random() * (i + 1)), t = a[i]; a[i] = a[k]; a[k] = t; } return a; }
	function any(list) { return list[Math.floor(Math.random() * list.length)]; }
	/* The categories of a station. What is a "current" for a listener is what they play; an "old" one is counted from this year on. */
	function shelves(c) {
		if(c.shelves) return c.shelves;
		var y = c.now.getFullYear(), s = {power: [], recurrent: [], gold: [], fresh: [], opm: [], unknown: [], all: []}, busy = c.tracks.map(function(t) { return t.plays || 0; }).sort(function(a, b) { return b - a; }), often = Math.max(2, busy[Math.floor(busy.length * 0.12)] || 0);
		var xmas = season(c.now) > 0;
		c.tracks.forEach(function(t) {
			var k = know(t);
			if(k.xmas && !xmas) return; // nobody wants those in April
			if(k.xmas) return; // they have places of their own
			s.all.push(t);
			if(t.heart || t.plays >= often && t.days >= 0 && t.days < 60) s.power.push(t);
			else if(t.plays >= 2 && t.days >= 10 && t.days < 240) s.recurrent.push(t);
			if(t.y && t.y <= y - 12) s.gold.push(t);
			if(t.since >= 0 && t.since < 75 && t.plays < often || t.y >= y - 1) s.fresh.push(t);
			if(k.opm) s.opm.push(t);
			if(!t.plays) s.unknown.push(t);
		});
		return c.shelves = s;
	}
	function season(now) { var m = now.getMonth() + 1, d = now.getDate(); return m == 12 ? d <= 26 ? 3 + d / 10 : 0.5 : m == 11 ? 1.4 : m == 10 ? 0.7 : m == 9 ? 0.4 : 0; } // in the Philippines Christmas starts with the first of the "ber" months
	/* The next song for a place in the plan: the best of a handful, not the one that fits a genre. */
	function choose(pool, before, c, o) {
		var best = null, top = -1e9, last = before[before.length - 1], last2 = before[before.length - 2], want = o && o.energy !== undefined ? o.energy : mood(c.now), tries = pool.length > 90 ? 90 : pool.length, from = Math.floor(Math.random() * pool.length);
		for(var i = 0; i < tries; i++) {
			var t = pool.length > 90 ? any(pool) : pool[(from + i) % pool.length], k = know(t), n = Math.random() * 2.2;
			if(c.used[t.key]) continue;
			var ago = -1;
			for(var j = before.length - 1, back = 0; j >= 0 && back < 9; j--, back++) if(before[j].key === t.key) { ago = -2; break; } else if(ago < 0 && know(before[j]).who == k.who) ago = back;
			if(ago == -2) continue;
			if(ago >= 0 && !(o && o.sameArtist)) n -= 7 - ago * 0.6; // artist separation
			if(c.lately[t.key]) n -= 2.5;
			if(c.nope[k.who]) n -= c.nope[k.who];
			n -= Math.abs(k.energy - want) * (o && o.strict ? 1.6 : 0.7);
			if(last) {
				var l = know(last);
				n -= Math.max(0, Math.abs(k.energy - l.energy) - 1) * 1.7; // no jump from a ballad into a party
				if(!(o && o.era) && last.y && t.y && last.y < c.now.getFullYear() - 12 && Math.abs(last.y - t.y) < 6) n -= 1.3;
				if(last.g[0] && last.g[0] == t.g[0] && last2 && last2.g[0] == t.g[0]) n -= 1.2;
				if(last.album == t.album && t.album) n -= 2;
			}
			if(t.length > 480) n -= 1.5; // stations avoid very long ones
			if(n > top) { top = n; best = t; }
		}
		return best;
	}
	function fill(pools, size, c, o) { // pools: one for every place, or a single one
		var out = [], before = c.trail.slice();
		for(var i = 0; i < size; i++) {
			var pool = Array.isArray(pools[0]) ? pools[i % pools.length] : pools, t = pool.length ? choose(pool, before, c, o) : null;
			if(!t && Array.isArray(pools[0])) t = choose(shelves(c).all, before, c, o);
			if(!t) break;
			out.push(t); before.push(t);
			c.used[t.key] = true;
		}
		out.forEach(function(t) { delete c.used[t.key]; }); // they count when the set is really taken
		return out;
	}

	/* ---------- the parts of the show ----------
	   Every one: how likely it is now, and what it plays. The likelihood follows the clock and the calendar, as the program of a station does. */
	function options(c) {
		var now = c.now, d = now.getDay(), p = part(now), y = now.getFullYear(), m = now.getMonth() + 1, day = now.getDate(), s = shelves(c), all = [];
		var add = function(kind, chance, make) { if(chance > 0) all.push({kind: kind, chance: chance, make: make}); };
		var put = function(id, title, why, tracks, more) { var o = {id: id, title: title, why: why, tracks: tracks}; for(var k in more) o[k] = more[k]; return tracks.length >= (o.least || 3) ? o : null; };
		var names = {morning: "The morning mix", midday: "The workday mix", drive: "The drive home", night: d == 5 || d == 6 ? "Weekend night" : "Tonight's mix", late: "After hours"};
		// the hot clock: now, old, once, homegrown, new
		add("mix", 5, function() {
			var clock = any([["power", "gold", "recurrent", "opm", "power", "fresh"], ["recurrent", "power", "gold", "fresh", "opm", "gold"], ["power", "recurrent", "opm", "gold", "unknown", "power"], ["gold", "power", "fresh", "recurrent", "gold", "opm"]]);
			return put("mix:" + p, d === 0 ? "Easy Sunday" : names[p], "Current favorites, old ones and a few surprises", fill(clock.map(function(n) { return s[n].length > 3 ? s[n] : s.all; }), c.size(5, 8), c));
		});
		// Friday belongs to the old hits, Sunday to the even older ones
		add("back", d == 5 ? 5 : d == 4 ? 3 : d === 0 ? 3.5 : 1.8, function() {
			var by = {};
			s.gold.forEach(function(t) { var e = Math.floor(t.y / 10) * 10; (by[e] = by[e] || []).push(t); });
			var eras = Object.keys(by).filter(function(e) { return by[e].length >= 6; }), e;
			if(!eras.length) return null;
			if(d === 0) eras = eras.filter(function(v) { return v < 1990; }).concat(eras.slice(0, 1)); // Sunday oldies
			e = Number(any(eras));
			var said = e < 2000 ? "the " + String(e).slice(2) + "s" : "the " + e + "s";
			return put("back:" + e, d == 5 ? "Throwback Friday: " + said : d === 0 ? "Sunday oldies: " + said : "Flashback to " + said, "Songs from " + said, fill(by[e], c.size(4, 7), c, {era: true}), {era: said, eraY: e});
		});
		add("year", 1.4, function() {
			var by = {};
			s.all.forEach(function(t) { if(t.y > 1960 && t.y < y - 2 && know(t).sure) (by[t.y] = by[t.y] || []).push(t); });
			var years = Object.keys(by).filter(function(v) { return by[v].length >= 5; });
			if(!years.length) return null;
			var v = any(years);
			return put("year:" + v, "The class of " + v, "Everything here came out in " + v, fill(by[v], c.size(3, 5), c, {era: true}), {yearOf: Number(v)});
		});
		add("opm", s.opm.length < 5 ? 0 : (m == 8 || m == 6 && day == 12 ? 3.5 : 2.2), function() { return put("opm", any(["Homegrown", "Pinoy hour", "Made in the Philippines"]), "Filipino songs from your library", fill(s.opm, c.size(4, 6), c)); });
		add("requests", 1.6, function() { var l = s.power.filter(function(t) { return t.heart; }); return l.length < 4 ? null : put("requests", "All requests", "Songs you gave a heart", fill(l, c.size(4, 6), c)); });
		add("count", c.counted ? 0 : 1.2, function() { // a countdown, the best one last
			var l = s.all.filter(function(t) { return t.plays >= 3 && !c.used[t.key]; }).sort(function(a, b) { return b.plays - a.plays; }), seen = {}, top = [];
			l.forEach(function(t) { if(top.length < 5 && !seen[know(t).who]) { seen[know(t).who] = true; top.push(t); } });
			return top.length < 5 ? null : put("count", "Your top five", "Counted down from what you play the most", top.reverse(), {count: true});
		});
		add("double", 1.2, function() { // two in a row by the same artist
			var by = {}, pairs = [];
			s.all.forEach(function(t) { if(!c.used[t.key]) { var w = know(t).who; (by[w] = by[w] || []).push(t); } });
			shuffle(Object.keys(by).filter(function(w) { return by[w].length >= 4 && !/^(various|unknown)/.test(w) && !c.trail.some(function(t) { return know(t).who == w; }); })).slice(0, 2).forEach(function(w) { pairs = pairs.concat(shuffle(by[w]).slice(0, 2)); });
			return put("double", "Two for one", "Two songs in a row by the same artist", pairs, {least: 4, double: true});
		});
		add("fresh", d == 1 || d == 2 ? 2.2 : 1.3, function() { return s.fresh.length < 5 ? null : put("fresh", "New in the rotation", "Not long in your library, or just released", fill(s.fresh, c.size(3, 5), c)); });
		add("deep", p == "late" || p == "night" ? 1.8 : 1, function() {
			var known = {};
			s.power.concat(s.recurrent).forEach(function(t) { known[know(t).who] = true; });
			var l = s.unknown.filter(function(t) { return known[know(t).who]; });
			return l.length < 5 ? null : put("deep", "Deep cuts", "Artists you like, songs you have never played", fill(l, c.size(3, 5), c));
		});
		add("gone", 1.4, function() { var l = s.all.filter(function(t) { return t.days > 120 && t.plays > 1; }); return l.length < 5 ? null : put("gone", "Where have you been", "You used to play these, then you stopped", fill(l, c.size(4, 6), c)); });
		add("slow", p == "night" ? d == 5 || d == 6 ? 0.8 : 3 : p == "late" ? 2.2 : d === 0 ? 1.6 : 0.2, function() { var l = s.all.filter(function(t) { return know(t).energy <= -0.5; }); return l.length < 6 ? null : put("slow", p == "late" ? "For the ones still awake" : "Slow songs, lights low", "Quiet ones and love songs", fill(l, c.size(4, 7), c, {energy: -1.2, strict: true})); });
		add("party", (d == 5 || d == 6) && (p == "night" || p == "late") ? 4 : p == "drive" && d == 5 ? 1.5 : 0.2, function() { var l = s.all.filter(function(t) { return know(t).energy >= 0.6; }); return l.length < 6 ? null : put("party", d == 6 ? "Saturday night" : "Doors open", "Loud ones, for dancing", fill(l, c.size(5, 8), c, {energy: 1.4, strict: true})); });
		add("love", m == 2 && day <= 14 ? 3.5 : 0, function() { var l = s.all.filter(function(t) { return /\blove|heart|kiss|mahal|puso|ikaw|valentine/i.test(t.title); }); return l.length < 5 ? null : put("love", "Love month", "It is February, after all", fill(l, c.size(4, 6), c)); });
		add("xmas", season(now), function() { var l = c.tracks.filter(function(t) { return know(t).xmas; }); return l.length < 3 ? null : put("xmas", m == 12 ? "Christmas on the radio" : "It is a -ber month", "Christmas songs from your library", fill(l, Math.min(l.length, c.size(3, 5)), c, {energy: 0})); });
		add("list", c.lists.length ? 1.3 : 0, function() { var l = any(c.lists), songs = l.tracks().filter(function(t) { return season(now) > 0 || !know(t).xmas; }); return songs.length < 4 ? null : put("list:" + l.name, "From " + l.name, "Picked from your playlist " + l.name, fill(songs, c.size(4, 6), c), {list: l.name}); });
		add("star", 1, function() {
			var by = {};
			s.all.forEach(function(t) { if(!c.used[t.key]) { var w = know(t).who; (by[w] = by[w] || []).push(t); } });
			var names1 = Object.keys(by).filter(function(w) { return by[w].length >= 6 && !/^(various|unknown)/.test(w) && !c.trail.slice(-4).some(function(t) { return know(t).who == w; }); });
			if(!names1.length) return null;
			var l = by[any(names1)], songs = shuffle(l).slice(0, 3);
			return put("star:" + songs[0].albumArtist, "In the spotlight: " + songs[0].albumArtist, "Three songs by " + songs[0].albumArtist, songs, {star: songs[0].albumArtist});
		});
		return all;
	}
	function plan(c) {
		var all = options(c);
		// not what was on lately, and not what the listener has just skipped
		var kinds = c.kinds.slice(-4);
		all = all.filter(function(a) { return a.kind != c.avoid; });
		all.forEach(function(a) { var at = kinds.lastIndexOf(a.kind); if(at >= 0) a.chance *= a.kind == "mix" ? at == kinds.length - 1 ? 0.25 : 0.7 : 0.04 * (kinds.length - at); });
		while(all.length) {
			var sum = all.reduce(function(n, a) { return n + a.chance; }, 0), at = Math.random() * sum, i = 0;
			while(i < all.length - 1 && (at -= all[i].chance) > 0) i++;
			var set = all.splice(i, 1)[0].make();
			if(set) return set;
		}
		return null;
	}

	/* The same ideas as playlists for the home page: what a station would play at this hour of this day. */
	function moment(c, most) {
		var all = options(c).filter(function(a) { return !/^(count|double|star|list)$/.test(a.kind); }), out = [], size = c.size;
		c.size = function() { return 40; };
		all.sort(function(a, b) { return (b.kind == "mix" ? 9 : b.chance) - (a.kind == "mix" ? 9 : a.chance); }).some(function(a) { var s = a.make(); if(s && s.tracks.length >= 8) out.push(s); return out.length >= most; });
		c.size = size;
		return out;
	}
	function moments(now) { var p = part(now); return now.getHours() < 5 ? "a late " + WEEK[(now.getDay() + 6) % 7] + " night" : WEEK[now.getDay()] + " " + {late: "night", morning: "morning", midday: "around noon", drive: "afternoon", night: "evening"}[p]; }
	function ideas(now) { // wishes for an AI playlist that fit the hour and the season, so nobody has to type
		var p = part(now), d = now.getDay(), m = now.getMonth() + 1, y = now.getFullYear(), day = moments(now), list = {
			morning: ["Easy start, slowly waking up", "Kitchen music for breakfast", "Commute with the windows open"], midday: ["Background for deep work, few words", "Lunch break, feel good", "Office-safe sing-alongs"],
			drive: ["Stuck in traffic, singing anyway", "End of the workday, spirits up", "Walk home with headphones"], night: ["Dinner is ready", "Lights low, slow love songs", "Quiet evening after a long day"], late: ["Can't sleep, soft and slow", "Night drive through the city", "Rainy window at 2 a.m."]}[p].slice();
		if(d == 5 && (p == "drive" || p == "night")) list.unshift("Friday night, everybody dances"); if(d == 6 && p == "night") list.unshift("Saturday house party, 2000s included"); if(d === 0) list.unshift("Slow Sunday, oldies like the radio plays");
		if(season(now) > 1) list.unshift("Christmas without the obvious ones"); else if(season(now) > 0 && m != 12) list.unshift("It's a -ber month, first Christmas songs");
		if(m >= 6 && m <= 10) list.push("Rainy season, stay inside"); if(m >= 3 && m <= 5) list.push("Summer in the Philippines, road trip to the beach"); if(m == 2) list.push("Valentine's, but not cheesy"); if(m == 12 || m == 1) list.push("The best of " + (m == 1 ? y - 1 : y) + " and what led to it");
		return list.concat(["OPM from the 90s to today", "Karaoke night in Manila", "Songs that sound like " + y, "Hidden gems I never play"]).slice(0, 9);
	}
	/* ---------- the words ----------
	   One thought at a time, and only true ones. A sentence is only used when everything it needs is known, and not again until many others
	   had their turn. {title} {artist} next song, {before} {other} the one that ends, {soon} an artist who follows a little later. */
	var MONTHS = "January February March April May June July August September October November December".split(" "), WEEK = "Sunday Monday Tuesday Wednesday Thursday Friday Saturday".split(" ");
	var YEARS = {1972: "The Godfather was in cinemas", 1973: "Bruce Lee's Enter the Dragon came out", 1975: "Ali and Frazier fought the Thrilla in Manila", 1977: "the first Star Wars came out", 1978: "everybody went to see Grease", 1979: "the first Walkman went on sale", 1980: "Pac-Man arrived", 1981: "MTV went on the air", 1982: "E.T. was in cinemas", 1984: "the first Macintosh came out", 1985: "Back to the Future came out", 1986: "Top Gun was in cinemas", 1989: "the Game Boy came out", 1990: "Home Alone was in cinemas", 1993: "Jurassic Park came out", 1994: "Friends started on TV", 1995: "Toy Story came out", 1996: "everybody wanted a Tamagotchi", 1997: "Titanic was in cinemas", 1999: "The Matrix came out", 2000: "we all got through Y2K", 2001: "the first iPod came out", 2002: "the first Spider-Man film came out", 2003: "Finding Nemo was in cinemas", 2004: "Facebook started", 2005: "YouTube started", 2007: "the first iPhone came out", 2009: "Avatar was in cinemas", 2010: "Instagram started", 2012: "everybody did the Gangnam Style dance", 2013: "Frozen came out", 2015: "AlDub was all over Philippine TV", 2016: "everybody was out catching Pokemon", 2017: "you could not escape Despacito", 2019: "Avengers: Endgame came out", 2020: "we were all stuck at home", 2023: "Barbie and Oppenheimer came out on the same day"};
	delete YEARS[1996]; // came in November of that year, so for most songs of it not quite true
	var LINKS = {en: [
		"{title}. {artist}.", "{artist} next.", "That was {other}. Here's {artist}.", "{before}, from {other}. And this is {title}.", "Here's one by {artist}.", "{other} just now. {artist} coming up.", "Turn this one up. {artist}.", "I won't say much. {title}.", "Straight into {artist}.", "And from {other}, over to {artist}.",
		"{year}. {fact}, and this came out.", "This is what {year} sounded like. {artist}.", "Go back to {year} for a second. {fact}. {title}.", "{title} came out in {year}. That's {age} years ago. I know.", "{age} years old, this one, and it still holds up. {title}.", "This song is old enough to vote. {title}, from {year}.{adult}", "If you were in school in {year}, you knew this one.{school}", "{title} turns {round} this year. Happy birthday, I guess.",
		"From {beforeYear} to {year} in one step. {artist}.", "We jump {gap} years. Watch your head. {title}.", "{gap} years between these two songs, and I think they get along. {artist}.",
		"You've played {title} {plays} times. Make it one more.", "I checked. {plays} plays, and you're still not tired of {title}.", "This is one of yours. {title}. {plays} plays and counting.",
		"You last played this in {last}. I noticed.", "{title}. Not since {last}, so it's about time.", "Remember this one? You haven't touched it since {last}. {artist}.", "It's been quiet around {artist} here since {last}. Let's fix that.",
		"This has been in your library since {added}, and you've never pressed play. So I will. {title}.{never}", "First time for this one here. {title}, by {artist}. Tell me what you think.{never}", "You own this song, and you've never heard it. {title}.{never}", "New name on the show tonight. {artist}.{never}{night}",
		"You added this in {added}. Good choice. {title}.{new}", "Still pretty new around here. {title}, {artist}.{new}",
		"{bio} Here's {title}.", "{bio} This is them. {title}.{band}", "A little background. {bio}",
		"Coming up in a bit, {soon}. First, {artist}.", "Don't go too far, there's {soon} in a few minutes. This is {title}.", "{artist} now, and {soon} after that.", "I've got {soon} waiting. But first, {title}.",
		"It's {time}. {artist}, {title}.", "{time}, and you're still here. I like that. {title}.", "Just gone {time}. This is {artist}.", "{time} on a {day}. Sounds like {artist} to me.",
		"If you're working, this one helps. {title}.{midday}", "Lunch can wait three minutes. {artist}.{noon}", "Coffee first, then this. {title}.{morning}", "Not fully awake? {artist} will take care of that.{morning}{up}", "Windows down for this one. {title}.{drive}", "If you're stuck in traffic, you may as well sing. {artist}.{drive}", "Almost home. {title}.{drive}", "The day's over. This is {artist}.{night}", "Somebody out there needs this one tonight. {title}.{night}{slow}", "Text the person this reminds you of. Or don't. {title}.{night}{slow}", "It's late. I'll keep it down. {artist}.{late}", "Everyone else is asleep. {title} is for you.{late}{slow}",
		"Homegrown now. {artist}, {title}.{opm}", "Back home for this one. {artist}.{opm}", "Every karaoke place in Manila has this one. {title}.{opm}{old}", "Somebody's tito is singing this right now. {title}, {artist}.{opm}{old}", "Proudly ours. {artist}.{opm}",
		"Slowing it down a little. {title}.{down}", "Okay, let's pick it up. {artist}.{lift}", "Same mood, different year. {title}.{level}{other era}", "You gave this a heart, so I don't need to sell it. {title}.{heart}", "One of your favorites. I'll just let it play. {artist}.{heart}",
		"This is off {album}. {title}.", "From the album {album}. {artist}.", "{album} is the record. {title} is the song.",
		"More {artist}. You didn't think I'd stop at one.{same}", "Two in a row for {artist}. {title}.{same}", "Staying right here with {artist}.{same}"
	], tl: [
		"{title}. {artist}.", "Si {artist} naman tayo.{solo}", "Yun si {other}. Ito naman, {artist}.{solo2}", "Kakatapos lang ng {before}. Ito ang {title}.", "Sunod natin, {artist}.", "Diretso na tayo sa {title}.", "Lakasan mo 'to. {artist}.", "Hindi na ako magpapaligoy. {title}.",
		"Taong {year}. Ganito ang tunog ng radyo noon. {artist}.", "{age} years na 'tong kantang 'to. Tumatanda na tayo. {title}.", "Kung nag-aaral ka pa noong {year}, alam mo 'to.{school}", "Balik tayo sa {year}. {title}.", "{title}, {round} years old na this year. Happy birthday!",
		"Mula {beforeYear}, talon tayo sa {year}. {artist}.", "{gap} years ang pagitan nitong dalawang kanta, pero bagay pa rin. {title}.",
		"{plays} times mo na 'tong pinatugtog. Isa pa. {title}.", "Aminin mo, paborito mo 'to. {plays} plays na. {title}.",
		"Huli mo 'tong pinakinggan noong {last}. Na-miss mo ba? {title}.", "Ang tagal na nito, {last} pa. {artist}.",
		"Nasa library mo na 'to, pero hindi mo pa napapakinggan. Ako na'ng bahala. {title}.{never}", "First time natin 'to dito. {title}, {artist}.{never}", "Bago pa lang 'to sa library mo. {title}.{new}",
		"Mamaya, {soon}. Pero ito muna, {title}.", "Huwag ka munang aalis, may {soon} pa tayo. {artist} muna.", "Nakapila na si {soon}. Pero una, {title}.{solosoon}",
		"{time} na. {artist}, {title}.", "{time} na, at nandito ka pa rin. Salamat. {title}.",
		"Kape muna, tapos ito. {title}.{morning}", "Gising na ba ang lahat? {artist}.{morning}", "Para sa mga nasa trabaho ngayon, kapit lang. {title}.{midday}", "Naipit ka ba sa traffic? Kumanta ka na lang. {artist}.{drive}", "Malapit na ang uwian. {title}.{drive}", "Tapos na ang araw. Pahinga na. {artist}.{night}", "Para 'to sa mga may naaalala ngayong gabi. {title}.{night}{slow}", "I-text mo na siya. O huwag na lang. {title}.{night}{slow}", "Tulog na ang lahat, tayo na lang ang gising. {artist}.{late}",
		"Sariling atin. {artist}, {title}.{opm}", "Kantang Pinoy naman. {title}.{opm}", "Pang-videoke 'to, alam mo 'yan. {title}.{opm}{old}", "Siguradong kinakanta 'to ng tito mo ngayon. {title}.{opm}{old}",
		"Dahan-dahan lang muna. {title}.{down}", "O, taasan natin ng konti. {artist}.{lift}", "Pinuso mo 'to, kaya hindi ko na kailangang ipaliwanag. {title}.{heart}", "Galing 'to sa {album}. {title}.", "Isa pang {artist}. Akala mo isa lang?{same}"
	]};
	var COUNT = {en: ["Number {n}. {title}, {artist}.", "At number {n}, {artist}.", "Number {n}, with {plays} plays. {title}.", "We're at number {n}. {artist}, {title}."], tl: ["Number {n}. {title}, {artist}.", "Nasa number {n} na tayo. {artist}.", "Number {n}, {plays} plays. {title}."]};
	var TOP = {en: ["And that leaves one. {plays} plays. Your number one is {title}, by {artist}.", "Number one. You already know. {title}."], tl: ["At ang number one mo, {plays} plays. {title}, {artist}!", "Number one. Alam mo na 'to. {title}."]};
	var HELLO = {en: {
		morning: ["Good morning. I've been through your library already, so you don't have to.", "Morning. No rush, the music's on.", "You're up. Good. So am I.", "Good morning. It's {day}, and I've got the next few hours covered."],
		midday: ["Hi there. {day}, middle of the day, music on.", "Good to have you back. Let's get through this {day} together.", "Hello. Everything you'll hear is from your own shelf. I only decide the order."],
		drive: ["Good afternoon. Whatever today was, it's nearly done.", "Hey. It's {day} afternoon, and I've lined up a few things.", "Hello. If you're on the road, I'll keep you company."],
		night: ["Good evening. Lights down, music up.", "Evening. You did enough today. Let me pick the songs.", "Hey, good evening. It's {day}, and I've got time if you do."],
		late: ["Still up? Me too.", "Hello, night owl. I'll keep it gentle.", "It's late, and it's just the two of us. Let's play something."]
	}, tl: {
		morning: ["Magandang umaga! Gising na, may tugtugan na.", "Good morning! {day} ngayon, simulan natin nang tama."],
		midday: ["Kumusta? {day} ngayon, kapit lang, may music tayo.", "Hello! Ako na'ng bahala sa mga kanta, sa'yo ang kape."],
		drive: ["Magandang hapon! Malapit na ang uwian.", "Kumusta ang araw mo? Sagot ko na ang biyahe pauwi."],
		night: ["Magandang gabi. Pahinga ka na, ako na'ng pipili ng kanta.", "Good evening! {day} night, may oras tayo."],
		late: ["Gising ka pa? Ako rin.", "Madaling araw na, tayong dalawa na lang."]
	}};
	var DAYS = {en: {friday: "It's Friday. We made it.", sunday: "It's Sunday, so nobody has to hurry.", monday: "It's Monday. I'm sorry. Music helps.", xmas: "Merry Christmas. I'm glad you're spending a bit of it here.", eve: "Christmas Eve. I hope the food's ready.", year: "Happy new year. New calendar, same good songs.", eveyear: "Last day of the year. Let's play it out properly.", valentine: "Happy Valentine's. With or without somebody, I've got songs."},
		tl: {friday: "Friday na! Nakaraos din tayo.", sunday: "Linggo ngayon, walang nagmamadali.", monday: "Lunes na naman. Kaya natin 'to.", xmas: "Maligayang Pasko! Salamat at nandito ka.", eve: "Bisperas na ng Pasko. Handa na ba ang noche buena?", year: "Manigong Bagong Taon! Bagong kalendaryo, magagandang kanta pa rin.", eveyear: "Huling araw na ng taon. Patugtugin natin nang todo.", valentine: "Happy Valentine's! May ka-date man o wala, may kanta tayo."}};
	var INTRO = {en: {
		mix: ["A bit of everything now, starting with {artist}.", "No theme for this one. Just good songs next to each other. {title}.", "Something you know, something old, something you forgot you had. {artist} goes first.", "Let's open the next stretch with {title}.", "Here's how I'd do a radio hour with your records. {artist}."],
		back: ["All the way back to {era} for a while. {title}.", "Next few songs, {era}. No excuses, you know the words. {artist}.", "Time machine's running. It says {era}. {title}, by {artist}.", "Somebody asked for {era}. Fine, it was me. {artist}."],
		year: ["One year, a handful of songs. {setYear}. We start with {artist}.", "{setYear}. {setFact}. And these were the songs. {title} first.", "Everything in this set came out in {setYear}. {artist} opens."],
		opm: ["The next few are all Filipino. {artist} first, with {title}.", "Pinoy music, no interruptions. Well, maybe me. {artist}.", "Let's keep it local for a bit. {title}, {artist}."],
		requests: ["These are requests. Yours, to be exact. You gave every one of them a heart. {title}.", "No surprises in this one. You picked these a while ago. {artist}."],
		count: ["Let's count down your five most played songs. Number five is {title}, by {artist}.", "Top five time. I've got the numbers right here. At five, {artist}."],
		"double": ["Two songs by one artist, then two by another. {artist} first.", "Double plays. If you like one, there's another right behind it. {artist}."],
		fresh: ["These haven't been here long. {title}, by {artist}.", "New in the rotation. Give them a chance. {artist} first.", "The new pile. I'm curious what sticks. {title}."],
		deep: ["You like these artists. You've just never played these songs. {title}.", "Album tracks now, the ones that never got their turn. {artist}.", "Past the singles. {title}, by {artist}."],
		gone: ["You used to play these all the time. Then something happened. {title}.", "Old friends you stopped calling. {artist}.", "Let's see if these still hit the same. {title}, {artist}."],
		slow: ["Let's bring it down. {title}.", "Slow ones for a while. {artist} first.", "If you've got someone to sit next to, now's good. If not, the songs are still nice. {title}."],
		party: ["Move the chairs. {artist}.", "Loud ones from here on. {title}.", "The neighbors can join in. {artist}, {title}."],
		love: ["Love songs. It's the season. {title}.", "For everybody with a date, and everybody without. {artist}."],
		xmas: ["Yes, already. Christmas songs. {title}.", "You can smell the bibingka from here. {title}, {artist}.", "A little Christmas. {artist}."],
		list: ["This is from your own list, {list}. {artist} first.", "You made a playlist called {list}. I went through it. {title}."],
		star: ["Three by {artist} now. I'll start with {title}.", "The next three belong to {artist}.", "{bio} Three songs. {title} first."]
	}, tl: {
		mix: ["Halo-halo muna tayo. Simulan natin kay {artist}.{solo}", "Walang tema, puro magagandang kanta lang. {title}.", "May bago, may luma, may nakalimutan mo na. Una, {artist}."],
		back: ["Balik tayo sa {era}. {title}.", "Throwback muna! {era}. Kabisado mo pa ba? {artist}."],
		year: ["Isang taon, ilang kanta. {setYear}. Simula sa {title}."],
		opm: ["Sariling atin muna ang susunod. {artist}, {title}.", "OPM naman tayo. {title}."],
		requests: ["Request mo 'tong lahat, pinuso mo eh. {title}."],
		count: ["Bibilangin natin ang top five mo. Number five, {title}, {artist}."],
		"double": ["Dalawahan 'to. Dalawang kanta ng {artist}, tapos may kasunod pa."],
		fresh: ["Mga bago sa library mo. {title}, {artist}."],
		deep: ["Gusto mo ang mga artist na 'to, pero hindi mo pa napapakinggan 'tong mga kanta. {title}."],
		gone: ["Dati, paulit-ulit mo 'tong pinapatugtog. Anong nangyari? {title}."],
		slow: ["Senti muna tayo. {title}.", "Hinaan ang ilaw. {artist}."],
		party: ["Itabi ang mga upuan. {artist}!", "Sayawan na! {title}."],
		love: ["Buwan ng mga puso. {title}."],
		xmas: ["Paskong Pasko na! {title}.", "Amoy bibingka na. {title}, {artist}."],
		list: ["Galing 'to sa playlist mo, {list}. {artist} muna."],
		star: ["Tatlong sunod na {artist}. Una, {title}."]
	}};
	function clean(v) { return String(v || "").replace(/\s*[\(\[].*$/, "").replace(/\s+-\s+(\d{4} )?(re-?master|single|album|radio|live|mono|stereo).*$/i, "").replace(/\s*&\s*/g, " and ").trim() || String(v || ""); }
	function clock(now) { // to the next five minutes, the way people say it
		var m = Math.round(now.getMinutes() / 5) * 5, h = now.getHours(); if(m == 60) { m = 0; h++; }
		var n = "twelve one two three four five six seven eight nine ten eleven".split(" "), a = n[h % 12], b = n[(h + 1) % 12], w = {5: "five", 10: "ten", 15: "quarter", 20: "twenty", 25: "twenty-five"};
		return m === 0 ? a + " o'clock" : m == 30 ? "half past " + a : m < 30 ? w[m] + " past " + a : w[60 - m] + " to " + b;
	}
	function when(days, now) { var d = new Date(now.getTime() - days * 864e5); return MONTHS[d.getMonth()] + (d.getFullYear() == now.getFullYear() ? "" : " " + d.getFullYear()); }
	function story(text) { // the first sentence of what Wikipedia says, when it can be read out
		var v = String(text || "").split("\n")[0].replace(/\s*\([^()]*(\([^()]*\)[^()]*)*\)/g, "").replace(/\s*\[[^\]]*\]/g, "").replace(/\s+/g, " ").trim(), m = /^(.{25,170}?[^.\s]{2,}\.)(\s+[A-Z]|$)/.exec(v);
		if(!m || !/ (is|are|was|were) /.test(m[1]) || /[;:"\u201C\u0250-\u02AF]/.test(m[1]) || /born|died|may refer/i.test(m[1])) return "";
		return m[1].replace(/^(.*?)(,\s+(known|better known|also known|professionally)[^,]*)?,?\s+(is|was|are|were) /, "$1 $4 ");
	}
	var SOLO = /\b(the|band|and|&|boys|girls|crew|project|orchestra)\b|s$/i;
	function facts(prev, t, c) { // what can be said about this change of songs; what is not known stays undefined
		var now = c.now, y = now.getFullYear(), k = know(t), f = {title: clean(t.title), artist: clean(t.artist), day: WEEK[now.getDay()], time: clock(now)}, age = t.y && k.sure ? y - t.y : 0, p = part(now), slow = k.energy <= -0.5;
		if(prev) { f.before = clean(prev.title); f.other = clean(prev.artist); }
		if(age >= 4) { f.year = t.y; f.age = age; if(YEARS[t.y]) f.fact = YEARS[t.y]; if(age % 5 === 0 && age >= 10) f.round = age; if(age >= 18 && age < 26) f.adult = ""; if(age >= 8 && age < 35) f.school = ""; }
		if(f.fact) f.fact = f.fact.charAt(0).toUpperCase() + f.fact.slice(1);
		if(prev && prev.y && know(prev).sure && f.year) { var gap = Math.abs(prev.y - t.y); if(gap >= 12) { f.gap = gap; f.beforeYear = prev.y; } if(gap >= 4) f["other era"] = ""; }
		if(t.plays >= 8) f.plays = t.plays;
		if(t.days >= 75) f.last = when(t.days, now);
		if(!t.plays && t.days < 0) f.never = "";
		if(t.since >= 25) f.added = when(t.since, now);
		if(t.since >= 0 && t.since < 75) f["new"] = "";
		var bio = c.bio ? story(c.bio(t.albumArtist || t.artist)) : "";
		if(bio) { f.bio = bio; if(/ (are|were) /.test(bio)) f.band = ""; }
		if(c.soon && clean(c.soon) != f.artist && (!prev || clean(c.soon) != f.other)) { f.soon = clean(c.soon); if(!SOLO.test(f.soon)) f.solosoon = ""; }
		f[p] = ""; if(p == "midday" && now.getHours() >= 11 && now.getHours() < 13) f.noon = "";
		if(p == "night" && now.getHours() > 18) f.night = "";
		if(slow) f.slow = ""; if(k.energy >= 0.5) f.up = "";
		if(k.opm) { f.opm = ""; if(age >= 15) f.old = ""; }
		if(t.heart) f.heart = "";
		if(!SOLO.test(f.artist)) { f.solo = ""; if(prev && !SOLO.test(f.other)) f.solo2 = ""; }
		if(prev) { var dE = k.energy - know(prev).energy; if(dE <= -0.8) f.down = ""; else if(dE >= 0.8) f.lift = ""; else f.level = ""; if(know(prev).who == k.who) f.same = ""; }
		var a = clean(t.album); if(a && a != "?" && k.sure && a.toLowerCase() != f.title.toLowerCase() && a.length < 40) f.album = a;
		return f;
	}
	function pick(list, f, c, group) { // a sentence that fits, and was not said for a long time
		var fits = [], old = [];
		list.forEach(function(v, i) {
			var need = (v.match(/\{[^}]+\}/g) || []).map(function(n) { return n.slice(1, -1); });
			if(!need.every(function(n) { return f[n] !== undefined; })) return;
			var id = group + i, at = c.said.lastIndexOf(id), kinds = need.filter(function(n) { return !/^(title|artist|before|other)$/.test(n); });
			var e = {v: v, id: id, w: kinds.length ? 2.2 : 1, at: at, kind: kinds[0] || "plain"};
			if(kinds.length && c.kindsSaid.slice(-3).indexOf(e.kind) >= 0) e.w = 0.15; // not three times about years
			(at < 0 ? fits : old).push(e);
		});
		if(fits.length < 3) fits = fits.concat(old.sort(function(a, b) { return a.at - b.at; }).slice(0, 4)); // the ones that were said the longest time ago
		if(!fits.length) return "";
		var at = Math.random() * fits.reduce(function(n, e) { return n + e.w; }, 0), i = 0;
		while(i < fits.length - 1 && (at -= fits[i].w) > 0) i++;
		var e = fits[i];
		c.said.push(e.id); while(c.said.length > 110) c.said.shift();
		c.kindsSaid.push(e.kind); while(c.kindsSaid.length > 6) c.kindsSaid.shift();
		return say(e.v, f);
	}
	function say(v, f) { return v.replace(/\{([^}]+)\}/g, function(m, n) { return f[n]; }).replace(/([.!?])\1*\s*\./g, "$1").replace(/(^|[.!?]\s+)([a-z])/g, function(m, a, b) { return a + b.toUpperCase(); }).replace(/\s+/g, " ").trim(); }
	function lang(c) { return c.lang == "tl" ? "tl" : "en"; }
	function link(set, i, c) { // before the song number i of a set
		var l = lang(c), prev = set.tracks[i - 1], t = set.tracks[i], f = facts(prev, t, c);
		if(set.count) { f.n = set.tracks.length - i; f.plays = t.plays; return f.n == 1 ? pick(TOP[l], f, c, l + "t") : pick(COUNT[l], f, c, l + "c"); }
		return pick(LINKS[l], f, c, l);
	}
	function intro(set, c, first) {
		var l = lang(c), t = set.tracks[0], f = facts(null, t, c), kind = set.id.split(":")[0], now = c.now, d = now.getDay(), m = now.getMonth() + 1, day = now.getDate(), hello = "";
		if(set.era) f.era = set.era;
		if(set.yearOf) { f.setYear = set.yearOf; if(YEARS[set.yearOf]) f.setFact = YEARS[set.yearOf]; }
		if(set.list) f.list = set.list;
		if(first) {
			var special = m == 12 && day == 25 ? "xmas" : m == 12 && day == 24 ? "eve" : m == 12 && day == 31 ? "eveyear" : m == 1 && day == 1 ? "year" : m == 2 && day == 14 ? "valentine" : d == 5 && Math.random() < 0.6 ? "friday" : d === 0 && Math.random() < 0.5 ? "sunday" : d == 1 && part(now) == "morning" ? "monday" : "";
			hello = (special ? DAYS[l][special] : pick(HELLO[l][part(now)], f, c, l + "h" + part(now))) + " ";
		}
		return hello + (pick(INTRO[l][kind] || INTRO[l].mix, f, c, l + "i" + kind) || pick(LINKS[l], f, c, l));
	}
	/* A station does not talk between all songs. mode: 1 before every song, 2 like on the radio, 0 only where a set begins. */
	function talks(c, mode, set, i) { if(set.count || mode == 1) return true; if(mode != 2) return false; var quiet = c.quiet || 0, now = quiet >= 2 || Math.random() < (quiet ? 0.65 : 0.5); c.quiet = now ? 0 : quiet + 1; return now; }
	return {mood: mood, moment: moment, moments: moments, ideas: ideas, plan: plan, know: know, part: part, link: link, intro: intro, talks: talks, facts: facts, story: story, clean: clean, season: season, shelves: shelves, words: {LINKS: LINKS, INTRO: INTRO}};
})();
if(typeof module !== "undefined") module.exports = EoleDj;
