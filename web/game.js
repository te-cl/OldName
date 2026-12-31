/* 《旧名字》HTML 版引擎与界面
 * 数据来自 data/story.rt、puzzles.rt、endings.rt、characters.rt（HTTP 下直接读取；file:// 下读取内嵌的 bundle.js）。
 * 无外部依赖，无网络请求。存档保存在 localStorage。
 */
(function () {
  'use strict';

  var MANIFESTO_PARAS = [
    '一个幽灵，共产主义的幽灵，在欧洲游荡。为了对这个幽灵进行神圣的围剿，旧欧洲的一切势力，教皇和沙皇、梅特涅和基佐、法国的激进派和德国的警察，都联合起来了。',
    '至今一切社会的历史都是阶级斗争的历史。',
    '自由民和奴隶、贵族和平民、领主和农奴、行会师傅和帮工，一句话，压迫者和被压迫者，始终处于相互对立的地位，进行不断的、有时隐蔽有时公开的斗争，而每一次斗争的结局都是整个社会受到革命改造或者斗争的各阶级同归于尽。',
    '从封建社会的灭亡中产生出来的现代资产阶级社会并没有消灭阶级对立。它只是用新的阶级、新的压迫条件、新的斗争形式代替了旧的。',
    '资产阶级在历史上曾经起过非常革命的作用。',
    '资产阶级在它已经取得了统治的地方把一切封建的、宗法的和田园诗般的关系都破坏了。它无情地撕碎那些把人们束缚于天然尊长的形形色色的封建羁绊。',
    '资产阶级撕下了罩在家庭关系上的温情脉脉的面纱，把这种关系变成了纯粹的金钱关系。',
    '资产阶级的生产关系和交换关系，资产阶级的所有制关系，这个曾经仿佛用法术创造了如此庞大的生产资料和交换手段的现代资产阶级社会，现在像一个魔法师一样不能再支配自己用法术呼唤出来的魔鬼了。',
    '过去的一切运动都是少数人的或者为少数人谋利益的运动。无产阶级的运动是绝大多数人的、为绝大多数人谋利益的独立的运动。',
    '代替那存在着阶级和阶级对立的资产阶级旧社会的，将是这样一个联合体，在那里，每个人的自由发展是一切人的自由发展的条件。',
    '共产党人不屑于隐瞒自己的观点和意图。他们公开宣布：他们的目的只有用暴力推翻全部现存的社会制度才能达到。让统治阶级在共产主义革命面前发抖吧。无产者在这个革命中失去的只是锁链。他们获得的将是整个世界。',
    '全世界无产者，联合起来！'
  ];
  var DISCLAIMER = '本故事纯属虚构，与现实中一切人物、团体、事件无关。如有雷同，纯属巧合。本作不代表作者或任何人及组织的政治立场等一切观点态度。';
  var KEYS = {
    saves: 'oldname.saves.v1',
    progress: 'oldname.progress.v1',
    settings: 'oldname.settings.v1',
    practice: 'oldname.practice.v1'
  };
  var SETTINGS_DEFAULT = { textSpeed: 'normal', autoSpeed: 'normal', musicVolume: 65, sfxVolume: 35, shake: true };
  var CHAPTER_ORDER = ['ch00', 'ch01', 'ch02', 'ch03', 'ch04w', 'ch04c', 'ch05w', 'ch05c', 'ch06w', 'ch06c', 'ch07w', 'ch07c_success', 'ch07c_fail', 'ch08', 'ch09', 'ch09_5', 'ch10', 'ch11'];
  var ENDING_TOTAL = 61;
  var PACE = { slow: 55, calm: 26, think: 40, tense: 16, fast: 12, numb: 80, whisper: 36 };
  var TEXT_FACTOR = { slow: 1.6, normal: 1, fast: 0.55, instant: 0 };
  var AUTO_BASE = { slow: 2600, normal: 1700, fast: 950 };
  var CHANNEL_NAMES = { phone: '手机', tv: '电视', screen: '公共屏', radio: '广播' };
  var CHANNEL_COLORS = { phone: '#8fd6c2', tv: '#a9c8e8', screen: '#8fd6d0', radio: '#c4c4c4' };
  var ENDING_CHAPTERS = {};

  // ---------- tiny helpers ----------
  function $(sel, root) { return (root || document).querySelector(sel); }
  function clone(o) { return o == null ? o : JSON.parse(JSON.stringify(o)); }
  function esc(s) {
    return String(s == null ? '' : s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;').replace(/'/g, '&#39;');
  }
  function sleep(ms) { return new Promise(function (res) { setTimeout(res, ms); }); }
  function pad2(n) { return (n < 10 ? '0' : '') + n; }
  function fmtDate(ts) {
    if (!ts) return '';
    var d = new Date(ts);
    return d.getFullYear() + '-' + pad2(d.getMonth() + 1) + '-' + pad2(d.getDate()) + ' ' + pad2(d.getHours()) + ':' + pad2(d.getMinutes());
  }
  function nameIt(t) { return String(t == null ? '' : t).split('{NAME}').join(S.name || DEFAULT_NAME); }
  function previewOf(t) { return String(t == null ? '' : t).replace(/\s+/g, ' ').trim().slice(0, 54); }

  // ---------- storage (localStorage with in-memory fallback) ----------
  var memStore = {};
  var storageOk = true;
  function rawGet(key) {
    try { var v = window.localStorage.getItem(key); return v; } catch (e) { storageOk = false; return Object.prototype.hasOwnProperty.call(memStore, key) ? memStore[key] : null; }
  }
  function rawSet(key, val) {
    memStore[key] = val;
    try { window.localStorage.setItem(key, val); return true; } catch (e) { storageOk = false; return false; }
  }
  function parseJson(text, fallback) {
    if (!text) return fallback;
    try { return JSON.parse(text); } catch (e) { return fallback; }
  }

  // ---------- global data / state ----------
  var G = null;
  var S = null;
  var DEFAULT_VARS = {};
  var DEFAULT_NAME = '周既白';
  var saves = null;
  var progress = null;
  var practice = null;
  var settings = null;

  var epoch = 0;
  var running = false;
  var typing = null;
  var autoTimer = null;
  var skipTimer = null;
  var fxTimer = null;
  var toastTimer = null;

  var ui = {
    overlay: null,
    confirm: null,
    saveMode: 'load',
    saveTab: 'manual',
    savePage: 1,
    puzzle: null,
    lastKey: '',
    scroll: 0
  };

  // =====================================================================
  //  Audio
  // =====================================================================
  var audio = {
    el: null,
    cur: null,
    blocked: false,
    ensure: function () {
      if (!this.el) {
        var el = new Audio();
        el.preload = 'auto';
        el.addEventListener('ended', function () { if (audio.cur === 'T15') audio.blocked = false; });
        el.addEventListener('error', function () { /* missing track: stay silent, game continues */ });
        this.el = el;
      }
      return this.el;
    },
    vol: function () { return Math.max(0, Math.min(1, (settings ? settings.musicVolume : 65) / 100)) * 0.78; },
    play: function (id, opts) {
      opts = opts || {};
      if (id === 'none' || !id) { this.stop(); return; }
      var el = this.ensure();
      if (this.cur === id && !opts.force) {
        el.loop = opts.loop !== false;
        el.volume = this.vol();
        if (el.paused) { var pr = el.play(); if (pr && pr.catch) pr.catch(function () { audio.blocked = true; }); }
        return;
      }
      this.cur = id;
      try { el.pause(); } catch (e) {}
      var file = (G.music && G.music[id] && G.music[id].file) || (id + '.mp3');
      el.src = 'data/music/' + encodeURI(file);
      el.loop = opts.loop !== false;
      el.volume = this.vol();
      try { el.currentTime = 0; } catch (e) {}
      try {
        var p = el.play();
        if (p && p.catch) p.catch(function () { audio.blocked = true; });
      } catch (e) { this.blocked = true; }
    },
    stop: function () {
      this.cur = null;
      if (this.el) { try { this.el.pause(); } catch (e) {} }
    },
    setVolume: function () { if (this.el) this.el.volume = this.vol(); },
    current: function () { return this.cur; }
  };

  // ---------- tiny WebAudio sfx synth (no audio files needed) ----------
  var sfxCtx = null;
  var sfxNoiseBuf = null;
  function getSfxCtx() {
    if (sfxCtx) return sfxCtx;
    var AC = window.AudioContext || window.webkitAudioContext;
    if (!AC) return null;
    try { sfxCtx = new AC(); } catch (e) { return null; }
    try {
      var len = Math.floor(sfxCtx.sampleRate * 1.2);
      sfxNoiseBuf = sfxCtx.createBuffer(1, len, sfxCtx.sampleRate);
      var data = sfxNoiseBuf.getChannelData(0);
      for (var i = 0; i < len; i++) data[i] = Math.random() * 2 - 1;
    } catch (e) { sfxNoiseBuf = null; }
    return sfxCtx;
  }
  function tone(ctx, freq, start, dur, type, gain, freqEnd) {
    var o = ctx.createOscillator(); var g = ctx.createGain();
    o.type = type || 'sine'; o.frequency.setValueAtTime(freq, start);
    if (freqEnd) o.frequency.exponentialRampToValueAtTime(Math.max(20, freqEnd), start + dur);
    g.gain.setValueAtTime(0.0001, start);
    g.gain.exponentialRampToValueAtTime(Math.max(0.0002, gain), start + Math.min(0.03, dur * 0.2));
    g.gain.exponentialRampToValueAtTime(0.0001, start + dur);
    o.connect(g); g.connect(ctx.destination);
    o.start(start); o.stop(start + dur + 0.03);
  }
  function noiseBurst(ctx, start, dur, gain, filterFreq, type) {
    if (!sfxNoiseBuf) return;
    var src = ctx.createBufferSource(); src.buffer = sfxNoiseBuf; src.loop = true;
    var f = ctx.createBiquadFilter(); f.type = type || 'lowpass'; f.frequency.value = filterFreq || 800;
    var g = ctx.createGain();
    g.gain.setValueAtTime(0.0001, start);
    g.gain.exponentialRampToValueAtTime(Math.max(0.0002, gain), start + 0.02);
    g.gain.exponentialRampToValueAtTime(0.0001, start + dur);
    src.connect(f); f.connect(g); g.connect(ctx.destination);
    src.start(start); src.stop(start + dur + 0.05);
  }
  function playSfx(name) {
    if (!settings || settings.sfxVolume <= 0) return;
    var ctx = getSfxCtx();
    if (!ctx) return;
    if (ctx.state === 'suspended') { try { ctx.resume(); } catch (e) {} }
    var cat = (G.sfx && G.sfx[name]) || '';
    var v = Math.max(0.02, Math.min(1, settings.sfxVolume / 100)) * 0.5;
    var t = ctx.currentTime + 0.01;
    try {
      if (cat === '环境') { noiseBurst(ctx, t, 1.0, v * 0.28, name === '蝉' ? 3600 : (name === '雨' ? 1800 : 500), name === '蝉' ? 'bandpass' : 'lowpass'); }
      else if (cat === '铃声') { tone(ctx, 880, t, 0.5, 'sine', v * 0.5); tone(ctx, 1320, t, 0.5, 'sine', v * 0.24); tone(ctx, 1760, t + 0.12, 0.5, 'sine', v * 0.16); }
      else if (cat === '提示') { tone(ctx, 760, t, 0.12, 'sine', v * 0.46); tone(ctx, 1020, t + 0.13, 0.2, 'sine', v * 0.4); if (name === '手机震动') { noiseBurst(ctx, t, 0.35, v * 0.25, 120, 'lowpass'); } }
      else if (cat === '钟') { tone(ctx, 196, t, 1.6, 'sine', v * 0.6); tone(ctx, 392, t, 1.2, 'sine', v * 0.22); tone(ctx, 587, t, 0.8, 'sine', v * 0.1); }
      else if (cat === '暴力') { noiseBurst(ctx, t, 0.24, v * 1.0, 1600, 'lowpass'); tone(ctx, 92, t, 0.3, 'triangle', v * 0.6, 40); if (name === '玻璃碎') { for (var i = 0; i < 7; i++) tone(ctx, 1800 + Math.random() * 2400, t + i * 0.025, 0.12, 'sine', v * 0.16); } }
      else if (cat === '机械') { tone(ctx, 84, t, 0.42, 'sawtooth', v * 0.24, 58); noiseBurst(ctx, t, 0.42, v * 0.32, 480, 'lowpass'); if (name === '汽笛' || name === '警报') { tone(ctx, 520, t, 0.7, 'sawtooth', v * 0.2, 680); } if (name === '电梯') { tone(ctx, 320, t, 0.5, 'sine', v * 0.16, 260); } }
      else if (cat === '身体') { tone(ctx, 62, t, 0.16, 'sine', v * 0.7, 42); tone(ctx, 58, t + 0.22, 0.18, 'sine', v * 0.5, 40); }
      else if (cat === '器物') { if (name === '铅字落盘' || name === '铁门' || name === '铁链') { noiseBurst(ctx, t, 0.18, v * 0.55, 900, 'bandpass'); tone(ctx, 190, t, 0.22, 'triangle', v * 0.4, 110); } else { tone(ctx, 1350, t, 0.22, 'sine', v * 0.3, 1150); noiseBurst(ctx, t, 0.08, v * 0.2, 2600, 'highpass'); } }
      else if (cat === '动作') { noiseBurst(ctx, t, name === '脚步' ? 0.12 : 0.07, v * 0.42, name === '翻纸' ? 2400 : 1400, 'bandpass'); }
      else if (cat === '人声' || cat === '媒体') { tone(ctx, 330 + (name.length * 13) % 180, t, 0.32, 'triangle', v * 0.26); noiseBurst(ctx, t, 0.22, v * 0.16, 1100, 'bandpass'); }
      else if (cat === '警报') { for (var k = 0; k < 3; k++) tone(ctx, 760, t + k * 0.28, 0.22, 'sawtooth', v * 0.24, 920); }
      else if (cat === '课堂') { noiseBurst(ctx, t, 0.08, v * 0.4, 3000, 'highpass'); }
      else { tone(ctx, 520, t, 0.1, 'sine', v * 0.32); tone(ctx, 660, t + 0.1, 0.14, 'sine', v * 0.24); }
    } catch (e) { /* audio is decoration; never break the story */ }
  }

  // =====================================================================
  //  Data loading / parsing
  // =====================================================================
  async function loadRaw() {
    var B = window.OLDNAME_BUNDLE || {};
    var raw = {
      story: B.story || '', puzzles: B.puzzles || '', endings: B.endings || '', characters: B.characters || '',
      musicRt: B.music || '', sfxRt: B.sfx || '',
      ui: B.uiJson || null, config: B.configJson || null, variables: B.variablesJson || null,
      backgrounds: B.backgroundsJson || null, musicJson: B.musicJson || null, portraits: B.portraits || {}
    };
    if (location.protocol === 'http:' || location.protocol === 'https:') {
      var reqs = {
        story: ['data/story.rt', 'text'], puzzles: ['data/puzzles.rt', 'text'], endings: ['data/endings.rt', 'text'],
        characters: ['data/characters.rt', 'text'], musicRt: ['data/music.rt', 'text'], sfxRt: ['data/sfx.rt', 'text'],
        ui: ['data/ui.json', 'json'], config: ['data/config.json', 'json'], variables: ['data/variables.json', 'json'],
        backgrounds: ['data/backgrounds.json', 'json'], musicJson: ['data/music.json', 'json']
      };
      var keys = Object.keys(reqs);
      var results = await Promise.allSettled(keys.map(function (k) {
        return fetch(reqs[k][0], { cache: 'no-store' }).then(function (r) {
          if (!r.ok) throw new Error('http ' + r.status);
          return reqs[k][1] === 'json' ? r.json() : r.text();
        });
      }));
      results.forEach(function (res, i) {
        if (res.status === 'fulfilled' && res.value) raw[keys[i]] = res.value;
      });
    }
    return raw;
  }

  function parseEndings(text, fallbackJson) {
    var out = [];
    (text || '').split(/\r?\n/).forEach(function (ln) {
      ln = ln.trim();
      if (ln.indexOf('@ending ') !== 0) return;
      var body = ln.slice(8).trim();
      var parts = body.split('|');
      var id = parts[0].trim();
      var rec = { id: id, title: '', kind: 'main', chapter: '' };
      for (var i = 1; i < parts.length; i++) {
        var p = parts[i].trim(); var k = p.indexOf('=');
        if (k > 0) rec[p.slice(0, k).trim()] = p.slice(k + 1).trim();
      }
      if (!rec.kind) rec.kind = id.indexOf('BE-') === 0 ? 'be' : 'main';
      out.push(rec);
    });
    if (!out.length && fallbackJson) {
      out = (fallbackJson.main_endings || []).concat(fallbackJson.be_endings || []);
    }
    return out;
  }

  function parsePuzzles(text) {
    var out = [];
    var blocks = (text || '').split(/\r?\n\s*\r?\n/);
    blocks.forEach(function (block) {
      var lines = block.split(/\r?\n/).map(function (l) { return l.trim(); }).filter(Boolean);
      if (!lines.length || lines[0].indexOf('@puzzle') !== 0) return;
      var id = lines[0].split(/\s+/)[1] || '';
      var p = { id: id, title: '', prompt: '', options: [], answer: 0, hint: '', success: '', failure: '', effect: {} };
      for (var i = 1; i < lines.length; i++) {
        var ln = lines[i]; var k = ln.indexOf('='); if (k < 0) continue;
        var key = ln.slice(0, k).trim(); var val = ln.slice(k + 1);
        if (key === 'option') p.options.push(val);
        else if (key === 'answer') p.answer = parseInt(val, 10) || 0;
        else if (key === 'effect') {
          val.split(',').forEach(function (tok) {
            var j = tok.indexOf('='); if (j > 0) p.effect[tok.slice(0, j).trim()] = Number(tok.slice(j + 1));
          });
        } else if (key === 'title' || key === 'prompt' || key === 'hint' || key === 'success' || key === 'failure') p[key] = val;
      }
      out.push(p);
    });
    return out;
  }

  function buildGame(raw) {
    G = { lines: [], labels: {}, chapters: [], chapterById: {}, endings: [], endingById: {}, chars: {}, channelColors: {}, puzzles: [], puzzleById: {}, music: {}, sfx: {}, portraits: raw.portraits || {}, ui: raw.ui || {}, config: raw.config || {}, backgrounds: raw.backgrounds || [], chapterList: [] };
    if (!raw.story || raw.story.length < 100) throw new Error('剧本数据没有加载成功。');
    G.lines = raw.story.split(/\r?\n/);
    // labels & chapters
    for (var i = 0; i < G.lines.length; i++) {
      var ln = G.lines[i];
      if (ln.indexOf('@label|') === 0) {
        var lb = ln.slice(7).trim();
        if (lb && !Object.prototype.hasOwnProperty.call(G.labels, lb)) G.labels[lb] = i;
      } else if (ln.indexOf('@chapter|') === 0) {
        var a = ln.split('|');
        var ch = { id: a[1] || '', number: a[2] || '', title: a[3] || '', time: a[4] || '', index: i };
        G.chapters.push(ch);
        if (!G.chapterById[ch.id]) G.chapterById[ch.id] = ch;
        if (!Object.prototype.hasOwnProperty.call(G.labels, ch.id)) G.labels[ch.id] = i;
      }
    }
    G.chapterList = CHAPTER_ORDER.map(function (id) { return G.chapterById[id]; }).filter(Boolean);
    G.chapters.forEach(function (ch) { if (G.chapterList.indexOf(ch) < 0) G.chapterList.push(ch); });
    G.endings = parseEndings(raw.endings, raw.endingsJson || null);
    ENDING_CHAPTERS = {};
    G.endings.forEach(function (e) { G.endingById[e.id] = e; var c = G.chapterById[e.chapter]; ENDING_CHAPTERS[e.id] = c ? c.number : ''; });
    // characters
    (raw.characters || '').split(/\r?\n/).forEach(function (ln) {
      ln = ln.trim(); if (!ln) return;
      if (ln.indexOf('@char ') === 0) {
        var a = ln.slice(6).split('|');
        G.chars[a[0].trim()] = { color: a[1] || '#F2E8D5', codex: a[2] || '', special: a[3] || '', expressions: (a[4] || '').split(',').filter(Boolean) };
      } else if (ln.indexOf('@channel ') === 0) {
        var b = ln.slice(9).split('|');
        G.channelColors[b[0].trim()] = b[1] || '#CFC8B8';
      }
    });
    if (!Object.keys(G.channelColors).length) {
      // characters.rt has no @channel rows; keep the channel colours from data/characters.json
      G.channelColors = { '旁白': '#CFC8B8', '想': '#F2E8D5', '手机': '#8FD6C2', '电视': '#A9C8E8', '公共屏': '#A9C8E8', '广播': '#C4C4C4' };
    }
    G.puzzles = parsePuzzles(raw.puzzles);
    G.puzzles.forEach(function (p) { G.puzzleById[p.id] = p; });
    (raw.musicRt || '').split(/\r?\n/).forEach(function (ln) {
      var a = ln.trim().split('|'); if (a.length >= 2 && a[0]) G.music[a[0]] = { title: a[1] || a[0], file: a[2] || (a[0] + '.mp3') };
    });
    if (!Object.keys(G.music).length && raw.musicJson && raw.musicJson.tracks) {
      raw.musicJson.tracks.forEach(function (t) { G.music[t.id] = { title: t.title, file: t.id + '.mp3' }; });
    }
    (raw.sfxRt || '').split(/\r?\n/).forEach(function (ln) {
      var a = ln.trim().split('|'); if (a.length >= 2 && a[0]) G.sfx[a[0]] = a[1] || '';
    });
    var v = raw.variables && raw.variables.defaults ? raw.variables.defaults : {};
    DEFAULT_VARS = clone(v);
    DEFAULT_NAME = (raw.config && raw.config.default_player_name) || '周既白';
  }

  function freshState() {
    return {
      ip: 0, vars: clone(DEFAULT_VARS), name: DEFAULT_NAME,
      bg: 'BG00', bgm: 'none', time: '', chapter: null,
      portraits: [], thought: '', lastSay: null, pace: 'calm', history: [],
      mode: 'title', choice: null, ending: null, card: null, puzzle: null,
      auto: false, skip: false, fade: 'in'
    };
  }

  // =====================================================================
  //  Save / settings / progress persistence
  // =====================================================================
  function loadSettings() {
    var s = parseJson(rawGet(KEYS.settings), null);
    var out = clone(SETTINGS_DEFAULT);
    if (s && typeof s === 'object') {
      if (['slow', 'normal', 'fast', 'instant'].indexOf(s.textSpeed) >= 0) out.textSpeed = s.textSpeed;
      if (['slow', 'normal', 'fast'].indexOf(s.autoSpeed) >= 0) out.autoSpeed = s.autoSpeed;
      if (typeof s.musicVolume === 'number') out.musicVolume = Math.max(0, Math.min(100, s.musicVolume));
      if (typeof s.sfxVolume === 'number') out.sfxVolume = Math.max(0, Math.min(100, s.sfxVolume));
      out.shake = s.shake !== false;
    }
    return out;
  }
  function persistSettings() { rawSet(KEYS.settings, JSON.stringify(settings)); }

  function loadSaves() {
    var s = null;
    var raw = rawGet(KEYS.saves);
    try { s = raw ? JSON.parse(raw) : null; } catch (e) { s = null; }
    if (raw && !s) {
      try { rawSet('oldname.saves.corrupt.' + Date.now(), raw); } catch (e) {}
      window.__oldnameCorruptSaves = true;
    }
    var out = { v: 1, auto: null, slots: [] };
    for (var i = 0; i < 300; i++) out.slots.push(null);
    if (s && typeof s === 'object') {
      out.auto = s.auto && validateSnapshot(s.auto) ? s.auto : null;
      if (Array.isArray(s.slots)) {
        for (var k = 0; k < 300; k++) out.slots[k] = s.slots[k] && validateSnapshot(s.slots[k]) ? s.slots[k] : null;
      }
    }
    return out;
  }
  function persistSaves() {
    var ok = rawSet(KEYS.saves, JSON.stringify(saves));
    return ok;
  }
  function loadProgress() {
    var p = parseJson(rawGet(KEYS.progress), null);
    var out = { v: 1, unlocked: {} };
    if (p && p.unlocked && typeof p.unlocked === 'object') {
      Object.keys(p.unlocked).forEach(function (id) {
        if (G.endingById[id] && p.unlocked[id]) out.unlocked[id] = p.unlocked[id];
      });
    }
    return out;
  }
  function persistProgress() { rawSet(KEYS.progress, JSON.stringify(progress)); }
  function loadPractice() {
    var p = parseJson(rawGet(KEYS.practice), null);
    var out = { v: 1, solved: {} };
    if (p && p.solved && typeof p.solved === 'object') {
      Object.keys(p.solved).forEach(function (id) { if (G.puzzleById[id] && p.solved[id]) out.solved[id] = true; });
    }
    return out;
  }
  function persistPractice() { rawSet(KEYS.practice, JSON.stringify(practice)); }

  function unlockEnding(id, title, kind) {
    if (!id || !G.endingById[id]) { if (!id) return; }
    var prev = progress.unlocked[id];
    if (!prev) progress.unlocked[id] = { title: title || (G.endingById[id] && G.endingById[id].title) || '', kind: kind || 'main', ts: Date.now() };
    persistProgress();
  }

  // =====================================================================
  //  Snapshot
  // =====================================================================
  function snapChapterLabel(mode, snap) {
    var ek = snap.ending || {};
    if (mode === 'ending' || mode === 'ending_end' || mode === 'be' || mode === 'be_end') return (ek.kind === 'be' ? '分支结局 ' : '结局 ') + (ek.title || '');
    var ch = snap.chapter;
    return ch ? (ch.number + ' ' + ch.title) : '未知章节';
  }
  function snapPreview(mode, snap) {
    if (mode === 'choice' && snap.choice) return '选择：' + (snap.choice.prompt || '');
    if (mode === 'puzzle') { var p = G.puzzleById[snap.puzzleId]; return '解谜：' + (p ? p.title : snap.puzzleId || ''); }
    if (mode === 'chaptercard' && snap.card) return snap.card.number + ' ' + snap.card.title;
    if (snap.lastSay && snap.lastSay.text) return snap.lastSay.text;
    if (snap.thought) return snap.thought;
    return '';
  }
  function buildSnapshot(modeOverride) {
    var mode = modeOverride || S.mode;
    if (['say', 'choice', 'puzzle', 'chaptercard', 'ending', 'ending_end', 'be', 'be_end'].indexOf(mode) < 0) return null;
    var snap = {
      v: 2, mode: mode, ip: S.ip,
      vars: clone(S.vars), name: S.name, bg: S.bg, bgm: S.bgm, time: S.time || '',
      chapter: S.chapter ? clone(S.chapter) : null,
      portraits: clone(S.portraits), thought: S.thought || '',
      lastSay: S.lastSay ? clone(S.lastSay) : null, pace: S.pace || 'calm',
      history: (S.history || []).slice(-100)
    };
    if (mode === 'choice') { if (!S.choice) return null; snap.choice = clone(S.choice); }
    if (mode === 'puzzle') { snap.puzzleId = S.puzzle ? S.puzzle.id : (ui.puzzle ? ui.puzzle.id : null); if (!snap.puzzleId) return null; }
    if (mode === 'chaptercard') { if (!S.card) return null; snap.card = clone(S.card); }
    if (mode === 'ending' || mode === 'ending_end' || mode === 'be' || mode === 'be_end') { if (!S.ending) return null; snap.ending = clone(S.ending); }
    snap.meta = { chapterLabel: snapChapterLabel(mode, snap), preview: previewOf(snapPreview(mode, snap)), time: S.time || '', savedAt: Date.now(), mode: mode };
    return snap;
  }
  function validateSnapshot(snap) {
    if (!snap || typeof snap !== 'object') return false;
    if (typeof snap.ip !== 'number' || snap.ip < 0 || snap.ip > G.lines.length) return false;
    if (!snap.vars || typeof snap.vars !== 'object') return false;
    var modes = ['say', 'choice', 'puzzle', 'chaptercard', 'ending', 'ending_end', 'be', 'be_end'];
    if (modes.indexOf(snap.mode) < 0) return false;
    if (snap.mode === 'choice' && !(snap.choice && Array.isArray(snap.choice.options))) return false;
    if (snap.mode === 'chaptercard' && !snap.card) return false;
    if (snap.mode === 'puzzle' && !snap.puzzleId) return false;
    if (['ending', 'ending_end', 'be', 'be_end'].indexOf(snap.mode) >= 0 && !snap.ending) return false;
    return true;
  }

  function writeAutoSnapshot(modeOverride) {
    var snap = buildSnapshot(modeOverride);
    if (!snap) return;
    saves.auto = snap;
    persistSaves();
  }

  // =====================================================================
  //  Condition evaluator & assignments
  // =====================================================================
  function truthy(v) {
    if (v === undefined || v === null) return false;
    if (typeof v === 'number') return v !== 0 && !isNaN(v);
    if (typeof v === 'boolean') return v;
    var s = String(v).trim();
    return !(s === '' || s === '0' || s === 'none' || s === 'false');
  }
  function evalCond(expr) {
    if (expr == null) return true;
    var s = String(expr).trim();
    if (!s) return true;
    var pos = 0;
    function ws() { while (pos < s.length && /\s/.test(s[pos])) pos++; }
    function readTok() {
      ws();
      if (pos >= s.length) return null;
      var rest = s.slice(pos);
      var m = rest.match(/^-?\d+(?:\.\d+)?|^[A-Za-z_][A-Za-z0-9_]*/);
      if (!m) return null;
      pos += m[0].length;
      return { raw: m[0], num: /^-?\d+(?:\.\d+)?$/.test(m[0]) };
    }
    function valOf(tok, asLeft) {
      if (!tok) return undefined;
      if (tok.num) return Number(tok.raw);
      if (Object.prototype.hasOwnProperty.call(S.vars, tok.raw)) return S.vars[tok.raw];
      return asLeft ? 0 : tok.raw;
    }
    function cmp() {
      var lt = readTok(); if (!lt) return false;
      var lv = valOf(lt, true);
      ws();
      var op = null; var ops = ['==', '!=', '>=', '<=', '>', '<'];
      for (var i = 0; i < ops.length; i++) { if (s.substr(pos, ops[i].length) === ops[i]) { op = ops[i]; break; } }
      if (!op) return truthy(lv);
      pos += op.length;
      var rt = readTok(); if (!rt) return false;
      var rv = valOf(rt, false);
      var a = lv, b = rv;
      if (typeof a === 'string' && typeof b === 'number' && a.trim() !== '' && !isNaN(Number(a))) a = Number(a);
      if (typeof b === 'string' && typeof a === 'number' && b.trim() !== '' && !isNaN(Number(b))) b = Number(b);
      if (op === '==') return a === b || String(a) === String(b);
      if (op === '!=') return !(a === b || String(a) === String(b));
      a = Number(a); b = Number(b);
      if (op === '>=') return a >= b;
      if (op === '<=') return a <= b;
      if (op === '>') return a > b;
      if (op === '<') return a < b;
      return false;
    }
    function primary() {
      ws();
      if (s[pos] === '(') { pos++; var v = orExpr(); ws(); if (s[pos] === ')') pos++; return v; }
      return cmp();
    }
    function notExpr() {
      ws();
      if (s[pos] === '!' && s[pos + 1] !== '=') { pos++; return !notExpr(); }
      return primary();
    }
    function andExpr() {
      var v = notExpr(); ws();
      while (s.substr(pos, 2) === '&&') { pos += 2; var r = notExpr(); v = !!v && !!r; ws(); }
      return v;
    }
    function orExpr() {
      var v = andExpr(); ws();
      while (s.substr(pos, 2) === '||') { pos += 2; var r = andExpr(); v = !!v || !!r; ws(); }
      return v;
    }
    try { return !!orExpr(); } catch (e) { console.warn('bad condition', expr, e); return false; }
  }

  function applySet(raw) {
    if (!raw) return;
    String(raw).split(',').forEach(function (tok) {
      tok = tok.trim(); if (!tok) return;
      tok = tok.replace(/^([A-Za-z_][A-Za-z0-9_]*)\s*\+\s*=+\s*/, '$1+=').replace(/^([A-Za-z_][A-Za-z0-9_]*)\s*-\s*=+\s*/, '$1-=');
      tok = tok.replace(/^([A-Za-z_][A-Za-z0-9_]*)\s*\+\s*(-?\d+(?:\.\d+)?)$/, '$1+=$2').replace(/^([A-Za-z_][A-Za-z0-9_]*)\s*-\s*(-?\d+(?:\.\d+)?)$/, '$1-=$2');
      var m = tok.match(/^([A-Za-z_][A-Za-z0-9_]*)\s*(\+=|-=|=)\s*(.*)$/);
      if (!m) { console.warn('bad assignment', tok); return; }
      var key = m[1], op = m[2], val = m[3].trim();
      if (op === '+=' || op === '-=') {
        var n = Number(val); if (isNaN(n)) n = 0;
        S.vars[key] = (Number(S.vars[key]) || 0) + (op === '+=' ? n : -n);
      } else {
        if (/^-?\d+(?:\.\d+)?$/.test(val)) S.vars[key] = Number(val);
        else if (val === 'true') S.vars[key] = 1;
        else if (val === 'false') S.vars[key] = 0;
        else S.vars[key] = val;
      }
    });
  }

  // =====================================================================
  //  Chapter presets for 章节选择 (comfortable "good route" states)
  // =====================================================================
  var W_MID = {
    origin: 'worker', line: 'worker', w_thought: 3, c_thought: 1, romance: 'C', c_romance: 1, b_romance: 0,
    a_trust: 4, d_trust: 4, c_trust: 4, b_trust: 2, kept_page: 1, helped_D: 1, read_book: 1,
    went_printshop: 1, went_breakfast: 1, went_home: 1, lu_badge: 1, real_roster: 1, joined_group: 1
  };
  var W_LATE = {
    a_trust: 5, d_trust: 5, c_trust: 5, b_trust: 2, truth: 12, solidarity: 18,
    kept_page: 1, helped_D: 1, read_book: 1, went_printshop: 1, went_breakfast: 1, went_home: 1,
    lu_name_restored: 1, lu_badge: 1, real_roster: 1, joined_group: 1, mole_known: 1, mole_warning: 1,
    flag_hidden: 1, saved_C: 1, protected_community: 1, family_saved: 1, family_scene: 1,
    koci_info: 1, kept_data: 1, leaked_data: 1, exposed_nda: 1, exposed_stats: 1,
    saw_rule: 1, saw_wage: 1, saw_yield: 1, saw_erasure: 1, saw_success: 1, saw_term: 1,
    saw_waterfall: 1, saw_vote: 1, saw_election: 1, saw_mole: 1, flag_read_done: 1, flag_saved_others: 1,
    name_complete: 1, name_typed: 1, p10_solved: 1, mirror_open: 1, grandfather_link: 1,
    romance: 'C', c_romance: 1, b_romance: 0
  };
  var C_MID = {
    origin: 'capital', line: 'capital', w_thought: 1, c_thought: 3, romance: 'B', b_romance: 1, c_romance: 0,
    a_trust: 2, c_trust: 2, d_trust: 1, b_trust: 3, enterprise: 2, truth: 4, solidarity: 5,
    fragments: 2, frag_chi: 1, frag_jing: 1, kept_page: 1, read_book: 1, went_printshop: 1, went_home: 1
  };
  function presetFor(id) {
    var p = {};
    function add(obj) { Object.keys(obj).forEach(function (k) { p[k] = clone(obj[k]); }); }
    add(DEFAULT_VARS);
    if (id === 'ch02') { add({ frag_chi: 1, fragments: 1, truth: 1, w_thought: 3, c_thought: 1, line: 'worker', origin: 'worker', romance: 'C' }); }
    else if (id === 'ch03') { add({ frag_chi: 1, frag_jing: 1, fragments: 2, kept_page: 1, truth: 2, w_thought: 3, c_thought: 1, line: 'worker', origin: 'worker', romance: 'C', a_trust: 2, d_trust: 1 }); }
    else if (id === 'ch04w') { add(W_MID); add({ truth: 4, solidarity: 6, fragments: 2, frag_chi: 1, frag_jing: 1 }); }
    else if (id === 'ch05w') { add(W_MID); add({ truth: 6, solidarity: 9, fragments: 4, frag_chi: 1, frag_jing: 1, frag_lao: 1, frag_dong: 1 }); }
    else if (id === 'ch06w') { add(W_MID); add({ truth: 8, solidarity: 12, fragments: 5, frag_chi: 1, frag_jing: 1, frag_lao: 1, frag_dong: 1, frag_zhe: 1 }); }
    else if (id === 'ch07w') { add(W_MID); add({ truth: 11, solidarity: 17, fragments: 6, frag_chi: 1, frag_jing: 1, frag_lao: 1, frag_dong: 1, frag_zhe: 1, frag_gong: 1 }); }
    else if (id === 'ch08' || id === 'ch09' || id === 'ch09_5') { add(W_MID); add(W_LATE); add({ fragments: 7, frag_chi: 1, frag_jing: 1, frag_lao: 1, frag_dong: 1, frag_zhe: 1, frag_gong: 1, frag_he: 1, frag_guo: 0 }); }
    else if (id === 'ch10' || id === 'ch11') { add(W_MID); add(W_LATE); add({ fragments: 8, frag_chi: 1, frag_jing: 1, frag_lao: 1, frag_dong: 1, frag_zhe: 1, frag_gong: 1, frag_he: 1, frag_guo: 1, grandfather_truth: 0, final_choice: 'none' }); }
    else if (id === 'ch04c') { add(C_MID); }
    else if (id === 'ch05c') { add(C_MID); add({ enterprise: 4, truth: 6, solidarity: 6 }); }
    else if (id === 'ch06c') { add(C_MID); add({ enterprise: 8, truth: 8, solidarity: 7, startup_path: 'blue' }); }
    else if (id === 'ch07c_success') { add(C_MID); add({ enterprise: 8, startup_success: 1, startup_path: 'blue', truth: 9, solidarity: 7, capital_progressive: 0 }); }
    else if (id === 'ch07c_fail') { add(C_MID); add({ enterprise: 4, startup_success: 0, startup_failed: 1, truth: 8, solidarity: 6, startup_path: 'blue' }); }
    return p;
  }

  // =====================================================================
  //  Portraits / backgrounds / HUD helpers
  // =====================================================================
  function speakerColor(role) {
    if (role === '我') return (G.chars['我'] && G.chars['我'].color) || '#F2E8D5';
    var c = G.chars[role];
    return (c && c.color) || '#EDE7DA';
  }
  function channelColor(kind) { return CHANNEL_COLORS[kind] || '#EDE7DA'; }

  function portraitFor(role, emote) {
    var sets = G.portraits[role] || (role === '我' ? G.portraits['周既白'] : null);
    if (!sets) return null;
    if (emote === '血污') emote = '疲惫';
    var codes = Object.keys(sets);
    var code = null;
    if (role === '我') {
      if (emote === '无面' || emote === '空镜') code = '01F';
      else if (emote === '扭曲') code = '01G';
      else code = '01B';
      if (!sets[code]) code = codes[0];
    } else if (role === '蓝嘉树') {
      code = '07A';
      if (sets['07B'] && (emote === '扭曲' || (!(sets['07A'] && sets['07A'][emote]) && sets['07B'][emote]))) code = '07B';
      if (!sets[code]) code = codes[0];
    } else {
      code = codes[0];
    }
    var map = sets[code] || {};
    var tryList = [emote];
    var ch = G.chars[role];
    if (ch && ch.expressions && ch.expressions.length) {
      if (ch.expressions.indexOf('平静') >= 0) tryList.push('平静');
      if (ch.expressions.indexOf('普通') >= 0) tryList.push('普通');
      if (ch.expressions.indexOf('微笑') >= 0) tryList.push('微笑');
    }
    ['平静', '普通', '微笑', '认真', '笑'].forEach(function (x) { tryList.push(x); });
    for (var i = 0; i < tryList.length; i++) if (tryList[i] && map[tryList[i]]) return encodeURI('art/portraits/' + map[tryList[i]]);
    var k = Object.keys(map)[0];
    return k ? encodeURI('art/portraits/' + map[k]) : null;
  }

  var bloodCache = {};
  function bloodiedDataUrl(url, cb) {
    if (bloodCache[url]) { cb(bloodCache[url]); return; }
    var img = new Image();
    img.onload = function () {
      try {
        var w = img.naturalWidth || img.width || 128, h = img.naturalHeight || img.height || 160;
        var sx = w / 128, sy = h / 160;
        var cv = document.createElement('canvas');
        cv.width = w; cv.height = h;
        var c = cv.getContext('2d');
        c.drawImage(img, 0, 0);
        c.globalCompositeOperation = 'source-atop';
        function ell(x, y, rx, ry, col, a) {
          c.save(); c.globalAlpha = a; c.fillStyle = col;
          c.beginPath(); c.ellipse(x * sx, y * sy, rx * sx, ry * sy, 0, 0, Math.PI * 2); c.fill(); c.restore();
        }
        function seg(x1, y1, x2, y2, col, a, wd) {
          c.save(); c.globalAlpha = a; c.strokeStyle = col; c.lineWidth = wd * sx; c.lineCap = 'round';
          c.beginPath(); c.moveTo(x1 * sx, y1 * sy); c.lineTo(x2 * sx, y2 * sy); c.stroke(); c.restore();
        }
        ell(72, 46, 7, 9, '#761216', 0.85);
        ell(74, 56, 3, 6, '#7c1418', 0.82);
        ell(58, 33, 6, 3, '#7c1418', 0.67);
        ell(60, 80, 13, 18, '#741014', 0.87);
        ell(69, 95, 12, 15, '#7c1418', 0.83);
        ell(57, 92, 7, 14, '#5c0b0f', 0.67);
        ell(64, 108, 22, 10, '#680e12', 0.65);
        ell(86, 74, 7, 16, '#6e1014', 0.8);
        ell(89, 96, 5, 12, '#620e12', 0.75);
        ell(38, 96, 6, 14, '#721216', 0.8);
        ell(36, 112, 5, 4, '#82161a', 0.88);
        ell(89, 112, 5, 4, '#82161a', 0.88);
        ell(58, 128, 5, 18, '#680e12', 0.78);
        ell(71, 134, 4, 16, '#6e1014', 0.78);
        ell(53, 146, 4, 7, '#600c10', 0.69);
        ell(73, 147, 4, 7, '#600c10', 0.69);
        seg(62.5, 96, 62.5, 119, '#761216', 0.8, 2);
        seg(69, 104, 69, 117, '#7c1418', 0.76, 1.5);
        seg(55, 118, 55, 140, '#6e1014', 0.76, 2);
        seg(72, 118, 72, 140, '#6e1014', 0.76, 2);
        seg(75, 50, 75, 64, '#7e161a', 0.78, 1.5);
        // 零散血点
        var rr = 19;
        function next() { rr = (rr * 16807) % 2147483647; return rr / 2147483647; }
        for (var i = 0; i < 36; i++) {
          var px = 32 + next() * 64, py = 32 + next() * 112, pr = 0.8 + next() * 2.4;
          ell(px, py, pr, pr * 1.3, '#84161a', 0.55 + next() * 0.3);
        }
        c.globalCompositeOperation = 'source-over';
        bloodCache[url] = cv.toDataURL('image/png');
        cb(bloodCache[url]);
      } catch (e) { cb(url); }
    };
    img.onerror = function () { cb(url); };
    img.src = url;
  }

  function applySpeaking() {
    var layer = $('#portraits');
    var role = '';
    if (S.mode === 'say' && S.lastSay && S.lastSay.kind === 'say' && S.lastSay.speaker) role = S.lastSay.speaker;
    var any = false;
    Array.prototype.forEach.call(layer.children, function (el) {
      var on = !!role && el.dataset.role === role;
      el.classList.toggle('speaking', on);
      if (on) any = true;
    });
    layer.classList.toggle('has-speaking', any);
  }

  function renderPortraits() {
    var layer = $('#portraits');
    var existing = {};
    Array.prototype.forEach.call(layer.children, function (el) { existing[el.dataset.role] = el; });
    var keep = {};
    (S.portraits || []).forEach(function (p) {
      var url = portraitFor(p.role, p.emote || '');
      if (!url) return;
      keep[p.role] = true;
      var el = existing[p.role];
      if (!el) {
        el = document.createElement('div');
        el.className = 'portrait';
        el.dataset.role = p.role;
        var img = document.createElement('img');
        img.alt = ''; img.draggable = false;
        img.addEventListener('error', function () { img.style.visibility = 'hidden'; });
        el.appendChild(img);
        layer.appendChild(el);
        // next frame so the entrance transition runs
        window.requestAnimationFrame(function () { el.classList.add('in'); });
        if (!el.classList.contains('in')) el.classList.add('in');
      }
      el.dataset.pos = p.pos || 'center';
      el.classList.toggle('mirror', !!p.mirror);
      var isBlood = !!(p.blood || p.emote === '血污');
      var im = el.querySelector('img');
      if (im.dataset.src !== url || im.dataset.blood !== (isBlood ? '1' : '0')) {
        im.dataset.src = url;
        im.dataset.blood = isBlood ? '1' : '0';
        im.src = url;
        if (isBlood) {
          bloodiedDataUrl(url, function (durl) {
            if (im.dataset.src === url && im.dataset.blood === '1') im.src = durl;
          });
        }
      }
    });
    Object.keys(existing).forEach(function (role) { if (!keep[role]) existing[role].remove(); });
    applySpeaking();
  }

  function updateHud() {
    var tag = $('#chapter-tag'), title = $('#chapter-title'), chip = $('#time-chip');
    if (S.chapter) { tag.textContent = S.chapter.number || ''; title.textContent = S.chapter.title || ''; }
    else { tag.textContent = ''; title.textContent = ''; }
    if (S.time) { chip.textContent = S.time; chip.classList.remove('hidden'); } else { chip.classList.add('hidden'); }
  }
  function chapterLabel() { return S.chapter ? (S.chapter.number + ' ' + S.chapter.title) : '未知章节'; }
  function updateAutoButton() {
    var b = $('#btn-auto'); if (!b) return;
    b.classList.toggle('on', !!S.auto);
    b.setAttribute('aria-pressed', S.auto ? 'true' : 'false');
    b.textContent = S.auto ? '自动中' : '自动';
  }

  function updateAdvanceHint() {
    // 界面不做推进提示；保留空函数是为了不牵动各处的调用点。
  }

  // =====================================================================
  //  Dialogue / thought rendering
  // =====================================================================
  function paintDialogue(say) {
    var d = $('#dialogue');
    if (!say) { d.classList.add('hidden'); return; }
    d.classList.remove('hidden');
    var kind = say.kind || 'narr';
    var channel = kind === 'narr' ? 'narr' : (CHANNEL_NAMES[kind] ? kind : 'say');
    d.dataset.channel = channel;
    var chip = $('#channel-chip'), nameEl = $('#speaker-name'), row = $('#speaker-row');
    if (CHANNEL_NAMES[kind]) {
      chip.textContent = CHANNEL_NAMES[kind];
      nameEl.textContent = say.speaker || '';
      nameEl.style.setProperty('--spk-color', channelColor(kind));
      row.classList.remove('is-empty');
    } else if (kind === 'narr') {
      chip.textContent = ''; nameEl.textContent = '';
      row.classList.add('is-empty');
    } else {
      chip.textContent = '';
      nameEl.textContent = say.speaker || '';
      nameEl.style.setProperty('--spk-color', speakerColor(say.speaker));
      row.classList.remove('is-empty');
    }
    $('#dialogue-text').textContent = say.text || '';
  }

  function paintThought() {
    var tb = $('#thought-box');
    if (S.thought) {
      tb.classList.remove('hidden');
      $('#thought-text').textContent = S.thought;
    } else {
      tb.classList.add('hidden');
      $('#thought-text').textContent = '';
    }
    updateAdvanceHint();
  }

  // =====================================================================
  //  Typewriter / auto / skip
  // =====================================================================
  function typingDelay(target) {
    var base = PACE[S.pace] || PACE.calm;
    if (!S.pace || S.pace === 'calm') base = target === 'thought' ? PACE.think : PACE.calm;
    var factor = TEXT_FACTOR[settings.textSpeed];
    if (factor == null) factor = 1;
    return Math.max(0, Math.round(base * factor));
  }
  function clearAutoTimer() { if (autoTimer) { clearTimeout(autoTimer); autoTimer = null; } }
  function stopTyping() { if (typing) { if (typing.timer) clearTimeout(typing.timer); typing = null; } }
  function finishTyping() {
    if (!typing) return;
    var t = typing; if (t.timer) clearTimeout(t.timer);
    typing = null;
    if (t.el) t.el.textContent = t.text;
    afterTyping();
  }
  function startTyping(text, target) {
    stopTyping();
    clearAutoTimer();
    var el = target === 'thought' ? $('#thought-text') : $('#dialogue-text');
    text = String(text == null ? '' : text);
    var delay = typingDelay(target);
    if (!text || delay <= 0 || settings.textSpeed === 'instant') { el.textContent = text; afterTyping(); return; }
    var chars = Array.from(text);
    typing = { el: el, text: text, chars: chars, i: 0, target: target, timer: null };
    el.textContent = '';
    function step() {
      if (!typing || typing.el !== el) return;
      typing.i++;
      el.textContent = typing.chars.slice(0, typing.i).join('');
      if (typing.i >= typing.chars.length) { finishTyping(); return; }
      var ch = typing.chars[typing.i - 1];
      var d = delay;
      if ('。！？…'.indexOf(ch) >= 0) d = Math.round(delay * 2.4);
      else if ('，、；：'.indexOf(ch) >= 0) d = Math.round(delay * 1.5);
      typing.timer = setTimeout(step, Math.max(4, d));
    }
    typing.timer = setTimeout(step, Math.max(4, delay));
  }
  function afterTyping() {
    updateAdvanceHint();
    scheduleAuto();
  }
  function scheduleAuto() {
    clearAutoTimer();
    if (!S.auto || S.mode !== 'say' || typing || ui.overlay || ui.confirm || running) return;
    var len = S.lastSay ? (S.lastSay.text || '').length : (S.thought || '').length;
    var base = AUTO_BASE[settings.autoSpeed] || AUTO_BASE.normal;
    autoTimer = setTimeout(function () {
      autoTimer = null;
      if (!S.auto || S.mode !== 'say' || ui.overlay || ui.confirm || running) return;
      if (typing) finishTyping(); else advance();
    }, base + Math.min(2600, len * 18));
  }
  function setAuto(on) {
    S.auto = !!on;
    if (S.auto && (S.skip || skipTimer)) stopSkip();
    clearAutoTimer();
    updateAutoButton();
    if (S.auto && S.mode === 'say' && !typing) scheduleAuto();
    if (ui.overlay && ui.overlay.kind === 'menu') renderOverlay();
  }
  function stopSkip() {
    if (skipTimer) { clearInterval(skipTimer); skipTimer = null; }
    S.skip = false;
  }
  function setSkip(on) {
    on = !!on;
    clearAutoTimer();
    if (skipTimer) { clearInterval(skipTimer); skipTimer = null; }
    S.skip = on;
    if (on) {
      if (S.auto) { S.auto = false; updateAutoButton(); }
      skipTimer = setInterval(skipTick, 55);
    }
    if (ui.overlay && ui.overlay.kind === 'menu') renderOverlay();
  }
  function skipTick() {
    if (!S.skip) { stopSkip(); return; }
    if (ui.overlay || ui.confirm || ['choice', 'puzzle', 'ending_end', 'be_end', 'title', 'chaptercard', 'disclaimer', 'gunquote', 'ending', 'be'].indexOf(S.mode) >= 0) { stopSkip(); return; }
    if (S.mode === 'say') {
      if (typing) { finishTyping(); return; }
      if (!running) run();
    }
  }

  // =====================================================================
  //  Screens
  // =====================================================================
  function hideScreens() {
    ['#loading-screen', '#title-screen', '#disclaimer-screen', '#card-screen', '#ending-screen', '#gunquote-screen'].forEach(function (s) { var el = $(s); if (el) el.classList.add('hidden'); });
    $('#game-ui').classList.add('hidden');
  }
  function setStageScreen(name) { $('#stage').dataset.screen = name; }
  function showTitle() {
    hideScreens();
    $('#title-screen').classList.remove('hidden');
    setStageScreen('title');
    refreshTitle();
  }
  function showGameUI() {
    hideScreens();
    var cl = $('#choice-layer');
    if (cl) { cl.classList.add('hidden'); cl.innerHTML = ''; }
    $('#game-ui').classList.remove('hidden');
    setStageScreen('game');
    updateAutoButton();
  }
  function showCardScreen() {
    hideScreens();
    $('#card-screen').classList.remove('hidden');
    setStageScreen('card');
  }
  function showGunquoteScreen() {
    hideScreens();
    $('#gunquote-screen').classList.remove('hidden');
    setStageScreen('gunquote');
  }
  function showEndingScreen() {
    hideScreens();
    $('#ending-screen').classList.remove('hidden');
    setStageScreen('ending');
  }
  function showDisclaimerScreen() {
    hideScreens();
    $('#disclaimer-screen').classList.remove('hidden');
    setStageScreen('disclaimer');
  }
  function refreshTitle() {
    var hint = $('#continue-hint');
    if (!hint) return;
    if (saves && saves.auto) {
      var a = saves.auto;
      var n = a.chapter ? a.chapter.number : (a.ending ? '结局' : '');
      hint.textContent = ('自动存档' + (n ? ' / ' + n : ''));
    } else hint.textContent = '暂无自动存档';
  }

  // =====================================================================
  //  Chapter card
  // =====================================================================
  function renderCard() {
    var c = S.card || { number: '', title: '', epigraph: '', source: '' };
    $('#card-number').textContent = c.number || '';
    $('#card-title').textContent = c.title || '';
    $('#card-epigraph').textContent = c.epigraph || '';
    $('#card-source').textContent = c.source || '';
    showCardScreen();
  }
  function advanceCard() {
    if (S.mode !== 'chaptercard') return;
    clearAutoTimer();
    showGameUI();
    S.mode = '';
    run();
  }
  function renderGunquote(text, source) {
    $('#gq-quote').textContent = text || '';
    $('#gq-source').textContent = source || '';
  }
  function advanceGunquote() {
    if (S.mode !== 'gunquote') return;
    clearAutoTimer();
    showGameUI();
    S.mode = '';
    run();
  }

  // =====================================================================
  //  Choice
  // =====================================================================
  function parseOptLine(line) {
    // '@opt|text|target|if=...|set=...'   -- if may contain '||', so split from the right
    var rest = line.slice(5);
    var setRaw = '', ifRaw = '';
    var si = rest.lastIndexOf('|set=');
    if (si >= 0) { setRaw = rest.slice(si + 5); rest = rest.slice(0, si); }
    var fi = rest.lastIndexOf('|if=');
    if (fi >= 0) { ifRaw = rest.slice(fi + 4); rest = rest.slice(0, fi); }
    var k = rest.indexOf('|');
    var text = k >= 0 ? rest.slice(0, k) : rest;
    var target = k >= 0 ? rest.slice(k + 1) : '';
    return { text: text, target: target.trim(), cond: ifRaw.trim(), set: setRaw.trim() };
  }
  function readChoiceAt(idx) {
    var line = G.lines[idx];
    var rest = line.slice(8);
    var k = rest.lastIndexOf('|');
    var prompt = k >= 0 ? rest.slice(0, k) : rest;
    var id = k >= 0 ? rest.slice(k + 1) : '';
    var opts = [];
    for (var i = idx + 1; i < G.lines.length; i++) {
      var l = G.lines[i];
      if (l === '@endchoice') break;
      if (l.indexOf('@opt|') === 0) {
        var o = parseOptLine(l);
        var enabled = evalCond(o.cond);
        opts.push({ text: nameIt(o.text), target: o.target, cond: o.cond, set: o.set, enabled: !!enabled });
      }
    }
    return { prompt: nameIt(prompt), id: id, options: opts, index: idx };
  }
  function renderChoice() {
    var layer = $('#choice-layer');
    var c = S.choice;
    if (!c) { layer.classList.add('hidden'); layer.innerHTML = ''; return; }
    var html = '<div class="choice-card">';
    if (c.prompt) html += '<p class="choice-prompt">' + esc(c.prompt) + '</p>';
    html += '<div class="choice-opts">';
    c.options.forEach(function (o, i) {
      if (o.hidden) return;
      var dis = !o.enabled;
      html += '<button type="button" class="choice-opt' + (dis ? ' disabled' : '') + '" data-i="' + i + '"' + (dis ? ' disabled aria-disabled="true"' : '') + '>' +
        '<span class="choice-num">' + (i + 1) + '</span><span class="choice-text">' + esc(o.text) + '</span></button>';
    });
    html += '</div></div>';
    layer.innerHTML = html;
    layer.classList.remove('hidden');
    applySpeaking();
    updateAdvanceHint();
  }
  function hideChoice() {
    var layer = $('#choice-layer');
    layer.classList.add('hidden');
    layer.innerHTML = '';
  }
  function chooseOption(i) {
    if (ui.overlay || ui.confirm) return;
    if (S.mode !== 'choice' || !S.choice) return;
    var o = S.choice.options[i];
    if (!o || !o.enabled) return;
    clearAutoTimer();
    var target = o.target;
    var idx;
    try { idx = resolveTarget(target); } catch (e) { fatal(e); return; }
    hideChoice();
    S.choice = null;
    applySet(o.set);
    S.ip = idx;
    S.mode = '';
    run();
  }

  // =====================================================================
  //  Ending
  // =====================================================================
  function endingActionsHTML(kind) {
    if (kind === 'be') {
      return '<button class="btn btn-primary" type="button" data-act="end-load">回到读档</button>' +
        '<button class="btn btn-ghost" type="button" data-act="end-title">回到标题</button>';
    }
    return '<button class="btn btn-primary" type="button" data-act="end-title">返回主菜单</button>' +
      '<button class="btn btn-ghost" type="button" data-act="end-load">读档</button>';
  }
  function resetEndingUI() {
    var e = S.ending || { id: '', title: '', kind: 'main', lines: [] };
    var screen = $('#ending-screen');
    screen.classList.toggle('be', e.kind === 'be');
    $('#ending-kind').textContent = e.kind === 'be' ? '分支结局' : '主要结局';
    $('#ending-id').textContent = e.id || '';
    $('#ending-title').textContent = e.title || '';
    $('#ending-music').textContent = e.kind === 'be' ? '' : '♪ 主题曲《国际歌》';
    $('#ending-body').innerHTML = '';
    $('#ending-body').scrollTop = 0;
    $('#ending-actions').classList.add('hidden');
    $('#ending-actions').innerHTML = '';
  }
  function appendEndingLine(line, animate) {
    var body = $('#ending-body');
    var p = document.createElement('p');
    p.className = 'end-p ' + (line.kind === 'think' ? 'think' : (line.kind === 'narr' ? 'narr' : 'say'));
    if (line.kind === 'think') {
      p.textContent = line.text || '';
    } else if (line.kind === 'narr') {
      p.textContent = line.text || '';
    } else {
      var sp = document.createElement('span');
      sp.className = 'end-speaker';
      sp.style.color = speakerColor(line.speaker);
      sp.textContent = (line.speaker || '') + (line.speaker ? '　' : '');
      p.appendChild(sp);
      p.appendChild(document.createTextNode(line.text || ''));
    }
    body.appendChild(p);
    body.scrollTop = body.scrollHeight;
  }
  function showEndingActions() {
    var e = S.ending; if (!e) return;
    var body = $('#ending-body');
    if (e.kind !== 'be' && body && !document.getElementById('ending-manifesto')) {
      var m = document.createElement('div');
      m.id = 'ending-manifesto';
      m.className = 'manifesto-block';
      var h = '<h3>全世界无产者，联合起来！</h3><h4>《共产党宣言》</h4>';
      MANIFESTO_PARAS.forEach(function (t, i) {
        var cls = (i === MANIFESTO_PARAS.length - 1) ? ' class="slogan"' : '';
        h += '<p' + cls + ' style="animation-delay:' + (i * 0.12).toFixed(2) + 's">' + esc(t) + '</p>';
      });
      m.innerHTML = h;
      body.appendChild(m);
      setTimeout(function () { try { body.scrollTo({ top: body.scrollHeight, behavior: 'smooth' }); } catch (err) { body.scrollTop = body.scrollHeight; } }, 60);
    }
    var box = $('#ending-actions');
    box.innerHTML = endingActionsHTML(e.kind);
    box.classList.remove('hidden');
  }
  function renderEndingStatic() {
    resetEndingUI();
    var e = S.ending || { kind: 'main', lines: [] };
    (e.lines || []).forEach(function (l) { appendEndingLine(l, false); });
    if (e.finished) showEndingActions();
  }
  function finishEnding() {
    var e = S.ending; if (!e) return;
    e.finished = true;
    S.mode = e.kind === 'be' ? 'be_end' : 'ending_end';
    showEndingActions();
    updateAdvanceHint();
  }
  function startEnding(id, title, kind) {
    if (!kind) kind = id.indexOf('BE-') === 0 ? 'be' : 'main';
    clearAutoTimer(); stopTyping(); if (skipTimer) { clearInterval(skipTimer); skipTimer = null; } S.skip = false;
    S.auto = false; updateAutoButton();
    S.ending = { id: id, title: title || (G.endingById[id] && G.endingById[id].title) || id, kind: kind, lines: [], finished: false };
    S.mode = kind === 'be' ? 'be' : 'ending';
    S.thought = ''; S.lastSay = null;
    if (S.portraits && S.portraits.length) S.portraits = S.portraits.filter(function (p) { return p.role !== '我'; });
    clearFade(); clearFx();
    unlockEnding(id, S.ending.title, kind);
    resetEndingUI();
    showEndingScreen();
    if (kind === 'be') {
      // a branch ending never plays the theme song
      audio.stop();
      S.bgm = 'none';
    } else {
      S.bgm = 'T15';
      audio.play('T15', { loop: false, force: true });
    }
    // debug hook for QA
    window.__endingState = { id: id, kind: kind, t15: kind !== 'be', bgm: S.bgm };
  }
  function advanceEnding() {
    if (ui.overlay || ui.confirm) return;
    if (S.mode === 'ending' || S.mode === 'be') { clearAutoTimer(); run(); }
  }

  // =====================================================================
  //  Puzzle
  // =====================================================================
  function openPuzzle(id, mode) {
    var p = G.puzzleById[id];
    if (!p) {
      if (mode === 'story') { S.ip++; S.puzzle = null; S.mode = ''; run(); }
      return;
    }
    ui.puzzle = { id: id, mode: mode, selected: null, attempts: 0, lastWrong: null, phase: 'asking' };
    if (mode === 'story') { S.mode = 'puzzle'; S.puzzle = { id: id }; }
    openOverlay('puzzle', { id: id, mode: mode });
  }
  function practiceListHTML() {
    var h = '<div class="puzzle-list">';
    G.puzzles.forEach(function (p) {
      var solved = !!(practice.solved && practice.solved[p.id]);
      h += '<button type="button" class="puzzle-row' + (solved ? ' solved' : '') + '" data-act="puzzle-open" data-id="' + esc(p.id) + '">' +
        '<span class="pr-id">' + esc(p.id) + '</span><span class="pr-title">' + esc(p.title) + '</span>' +
        '<span class="pr-state">' + (solved ? '已解出' : '未解出') + '</span></button>';
    });
    h += '</div>';
    return h;
  }
  function puzzleHTML() {
    var pz = ui.puzzle;
    if (!pz) return '';
    var p = G.puzzleById[pz.id];
    if (!p) return '';
    var isStory = pz.mode === 'story';
    var optsHtml = '';
    p.options.forEach(function (o, i) {
      var cls = 'puzzle-opt';
      if (pz.phase === 'correct' && i === p.answer) cls += ' correct';
      if (pz.lastWrong === i) cls += ' wrong';
      if (pz.selected === i) cls += ' selected';
      if (pz.phase === 'correct') cls += ' locked';
      optsHtml += '<button type="button" class="' + cls + '" data-act="puzzle-select" data-i="' + i + '"' + (pz.phase === 'correct' ? ' disabled' : '') + '>' +
        '<span class="po-mark">' + (i + 1) + '</span><span class="po-text">' + esc(nameIt(o)) + '</span></button>';
    });
    var fb = '';
    if (pz.phase === 'correct') {
      fb = '<div class="puzzle-feedback ok"><span class="pf-label">答对了</span>' + esc(nameIt(p.success)) + '</div>';
    } else if (pz.attempts > 0) {
      fb = '<div class="puzzle-feedback fail"><span class="pf-label">还不对</span>' + esc(nameIt(p.failure)) +
        '<span class="pf-hint"><b>提示：</b>' + esc(nameIt(p.hint)) + '</span></div>';
    }
    var actions = '';
    if (pz.phase === 'correct') {
      if (isStory) actions = '<div class="pa-right"><button type="button" class="btn btn-primary" data-act="puzzle-continue">继续</button></div>';
      else actions = '<div class="pa-right"><button type="button" class="btn btn-ghost" data-act="puzzle-again">再试一次</button><button type="button" class="btn btn-primary" data-act="puzzle-done">完成</button></div>';
    } else {
      var disabled = pz.selected == null ? ' disabled' : '';
      actions = '<div class="pa-left">' + (isStory ? '' : '<button type="button" class="btn btn-ghost" data-act="puzzle-close">收起</button>') +
        '</div><div class="pa-right"><button type="button" class="btn btn-gold" data-act="puzzle-confirm"' + disabled + '>确认</button></div>';
    }
    return '<div class="overlay-panel puzzle-panel">' +
      '<div class="overlay-head"><div><div class="overlay-kicker">' + (isStory ? '解谜' : '练习') + '</div><h2 class="overlay-title puzzle-title">' + esc(p.title) + '</h2></div>' +
      (isStory ? '' : '<button type="button" class="overlay-close" data-act="puzzle-close" aria-label="收起">×</button>') + '</div>' +
      '<div class="overlay-content">' +
      '<div class="puzzle-meta"><span class="puzzle-id">' + esc(p.id) + '</span></div>' +
      '<p class="puzzle-prompt">' + esc(nameIt(p.prompt)) + '</p>' +
      '<div class="puzzle-opts">' + optsHtml + '</div>' + fb +
      '<div class="puzzle-actions">' + actions + '</div>' +
      '</div></div>';
  }
  function puzzleSelect(i) {
    var pz = ui.puzzle; if (!pz) return;
    var p = G.puzzleById[pz.id]; if (!p || pz.phase === 'correct') return;
    if (i < 0 || i >= p.options.length) return;
    pz.selected = i; pz.lastWrong = null;
    renderOverlay();
  }
  function puzzleConfirm() {
    var pz = ui.puzzle; if (!pz) return;
    var p = G.puzzleById[pz.id]; if (!p || pz.phase === 'correct') return;
    if (pz.selected == null) { showToast('先选一个答案。'); return; }
    if (pz.selected === p.answer) {
      pz.phase = 'correct';
      pz.lastWrong = null;
      practice.solved[pz.id] = true;
      persistPractice();
      if (pz.mode === 'story') {
        // runtime data stores puzzle effects as increments (P03/P09 must add, not reset)
        Object.keys(p.effect || {}).forEach(function (k) {
          var n = Number(p.effect[k]); if (isNaN(n)) n = 0;
          S.vars[k] = (Number(S.vars[k]) || 0) + n;
        });
      }
      playSfx('消息提示');
      renderOverlay();
    } else {
      pz.lastWrong = pz.selected;
      pz.selected = null;
      pz.attempts++;
      renderOverlay();
    }
  }
  function puzzleContinue() {
    if (!ui.puzzle || ui.puzzle.mode !== 'story') return;
    hideOverlay();
    S.puzzle = null;
    S.mode = '';
    run();
  }

  // =====================================================================
  //  Overlay framework
  // =====================================================================
  function overlayShell(kicker, title, body, panelClass) {
    return '<div class="overlay-panel ' + (panelClass || '') + '">' +
      '<div class="overlay-head"><div><h2 class="overlay-title">' + esc(title) + '</h2></div>' +
      '<button type="button" class="overlay-close" data-act="close" aria-label="关闭">×</button></div>' +
      '<div class="overlay-content">' + body + '</div></div>';
  }

  function saveHTML() {
    var mode = ui.saveMode;
    var isAuto = ui.saveTab === 'auto';
    var body = '<div class="save-tabs">' +
      '<button type="button" class="save-tab' + (isAuto ? ' active' : '') + '" data-act="save-tab" data-tab="auto">自动存档</button>' +
      '<button type="button" class="save-tab' + (!isAuto ? ' active' : '') + '" data-act="save-tab" data-tab="manual">手动存档</button>' +
      '</div>';
    if (isAuto) {
      if (saves.auto) {
        body += '<div class="auto-wrap">' + slotHTML(saves.auto, 'auto', { mode: mode, big: true, label: '自动存档' }) + '</div>';
      } else {
        body += '<div class="slot empty auto-slot"><span class="slot-empty-label">还没有自动存档</span></div>';
      }
    } else {
      body += '<div class="slot-grid">';
      var start = (ui.savePage - 1) * 20;
      for (var n = 1; n <= 20; n++) body += slotHTML(saves.slots[start + n - 1], start + n, { mode: mode });
      body += '</div>';
      body += pagerHTML();
    }
    return overlayShell(mode === 'save' ? 'SAVE' : 'LOAD', mode === 'save' ? '存档' : '读档', body, 'save-panel');
  }
  function slotHTML(snap, key, opts) {
    opts = opts || {};
    var mode = opts.mode || 'load';
    var isAuto = key === 'auto';
    var noLabel = isAuto ? '自动存档' : (typeof key === 'number' ? pad2(key) : String(key));
    if (!snap) {
      var lab = '<span class="slot-no">' + esc(noLabel) + '</span><span class="slot-empty-label">空</span>';
      if (mode === 'load') return '<div class="slot empty">' + lab + '</div>';
      return '<button type="button" class="slot empty" data-act="slot" data-slot="' + esc(String(key)) + '">' + lab + '</button>';
    }
    var m = snap.meta || {};
    var inner = '<span class="slot-top"><span class="slot-no">' + esc(noLabel) + '</span><span class="slot-time">' + esc(m.time || snap.time || '') + '</span></span>' +
      '<span class="slot-chapter">' + esc(m.chapterLabel || '') + '</span>' +
      '<span class="slot-preview">' + esc(m.preview || '') + '</span>' +
      '<span class="slot-date">' + esc(fmtDate(m.savedAt || snap.savedAt)) + '</span>';
    if (mode === 'load') return '<button type="button" class="slot' + (opts.big ? ' auto-slot' : '') + '" data-act="slot" data-slot="' + esc(String(key)) + '">' + inner + '</button>';
    // save mode: auto slot is read-only
    if (isAuto) return '<div class="slot auto-slot">' + inner + '</div>';
    return '<button type="button" class="slot" data-act="slot" data-slot="' + esc(String(key)) + '">' + inner + '</button>';
  }
  function pagerHTML() {
    var dots = '';
    for (var p = 1; p <= 15; p++) {
      var has = false;
      for (var i = (p - 1) * 20; i < p * 20; i++) { if (saves.slots[i]) { has = true; break; } }
      dots += '<button type="button" class="page-dot' + (p === ui.savePage ? ' active' : '') + (has ? ' has-save' : '') + '" data-act="save-page" data-page="' + p + '">' + p + '</button>';
    }
    return '<div class="pager">' +
      '<button type="button" class="pager-btn" data-act="save-page" data-page="' + (ui.savePage - 1) + '"' + (ui.savePage <= 1 ? ' disabled' : '') + '>‹ 上一页</button>' +
      '<div class="page-dots">' + dots + '</div>' +
      '<button type="button" class="pager-btn" data-act="save-page" data-page="' + (ui.savePage + 1) + '"' + (ui.savePage >= 15 ? ' disabled' : '') + '>下一页 ›</button></div>';
  }

  function chaptersHTML() {
    var rows = '';
    G.chapterList.forEach(function (ch) {
      var route = '';
      if (ch.id === 'ch04w' || ch.id === 'ch05w' || ch.id === 'ch06w' || ch.id === 'ch07w') route = ' route-w';
      else if (ch.id === 'ch04c' || ch.id === 'ch05c' || ch.id === 'ch06c' || ch.id === 'ch07c_success' || ch.id === 'ch07c_fail') route = ' route-c';
      rows += '<button type="button" class="chapter-row' + route + '" data-act="chapter" data-id="' + esc(ch.id) + '">' +
        '<span class="ch-no">' + esc(ch.number) + '</span><span class="ch-title">' + esc(ch.title) + '</span><span class="ch-time">' + esc(ch.time) + '</span></button>';
    });
    var h = '<div class="chapter-legend"><span class="lg-w"><i></i>工人路线</span><span class="lg-c"><i></i>资本路线</span><span>其余为公共章节</span></div>' + '<div class="chapter-list">' + rows + '</div>';
    return overlayShell('CHAPTERS', '章节选择', h, 'medium');
  }

  function endingsHTML() {
    var unlocked = 0;
    G.endings.forEach(function (e) { if (progress.unlocked[e.id]) unlocked++; });
    var total = G.endings.length || ENDING_TOTAL;
    var main = G.endings.filter(function (e) { return e.kind === 'main'; });
    var be = G.endings.filter(function (e) { return e.kind === 'be'; });
    function cell(e, cls) {
      var u = !!progress.unlocked[e.id];
      var ch = ENDING_CHAPTERS[e.id] || '';
      return '<div class="ending-cell ' + cls + (u ? ' unlocked' : '') + '">' +
        '<div class="ec-top"><span class="ec-id">' + esc(e.id) + '</span><span>' + (u ? '' : '未解锁') + '</span></div>' +
        '<div class="ec-title">' + (u ? esc(e.title) : '未解锁') + '</div>' +
        '<div class="ec-chapter">' + esc(ch || ' ') + '</div>' +
        (u ? '' : '') + '</div>';
    }
    var h = '<div class="endings-summary"><div class="ending-count">已点亮 <b>' + unlocked + '</b> / ' + total + '</div>' +
      '<div class="ending-progress"><i style="width:' + Math.round(unlocked / total * 100) + '%"></i></div></div>' +
      '<div class="endings-subtitle">主要结局</div><div class="ending-grid main-grid">';
    main.forEach(function (e) { h += cell(e, 'main'); });
    h += '</div><div class="endings-subtitle">分支结局</div><div class="ending-grid be-grid">';
    be.forEach(function (e) { h += cell(e, 'be'); });
    h += '</div>';
    return overlayShell('ARCHIVE', '结局统计', h, '');
  }

  function settingsHTML() {
    var fs = !!document.fullscreenElement;
    function seg(key, values, current) {
      return values.map(function (v) {
        return '<button type="button" class="seg-btn' + (current === v.value ? ' active' : '') + '" data-act="setting" data-key="' + key + '" data-val="' + esc(v.value) + '">' + esc(v.label) + '</button>';
      }).join('');
    }
    function volRow(key, label) {
      return '<div class="setting-row"><div><div class="setting-label">' + label + '</div></div>' +
        '<div class="setting-control"><input class="range" type="range" min="0" max="100" step="5" value="' + settings[key] + '" data-key="' + key + '" aria-label="' + label + '"><span class="range-val">' + settings[key] + '</span></div></div>';
    }
    var h = '<div class="setting-list">' +
      '<div class="setting-row"><div><div class="setting-label">显示模式</div></div><div class="setting-control">' +
      seg('__fullscreen', [{ value: '1', label: '全屏' }, { value: '0', label: '窗口' }], fs ? '1' : '0') + '</div></div>' +
      '<div class="setting-row"><div><div class="setting-label">文字速度</div></div><div class="setting-control">' +
      seg('textSpeed', [{ value: 'slow', label: '慢' }, { value: 'normal', label: '中' }, { value: 'fast', label: '快' }, { value: 'instant', label: '即时' }], settings.textSpeed) + '</div></div>' +
      '<div class="setting-row"><div><div class="setting-label">自动速度</div></div><div class="setting-control">' +
      seg('autoSpeed', [{ value: 'slow', label: '慢' }, { value: 'normal', label: '中' }, { value: 'fast', label: '快' }], settings.autoSpeed) + '</div></div>' +
      volRow('musicVolume', '音乐音量') +
      volRow('sfxVolume', '音效音量') +
      '<div class="setting-row"><div><div class="setting-label">抖动效果</div></div><div class="setting-control">' +
      seg('shake', [{ value: '1', label: '开' }, { value: '0', label: '关' }], settings.shake ? '1' : '0') + '</div></div>' +
      '</div>' +
      '<div class="settings-foot"><button type="button" class="btn btn-ghost" data-act="settings-reset">恢复默认</button></div>';
    return overlayShell('OPTIONS', '设置', h, 'medium');
  }

  function aboutHTML() {
    var secs = (G.ui && G.ui.about && G.ui.about.sections) || [];
    var h = '<div class="about-body">';
    secs.forEach(function (sec, i) {
      if (sec.heading === '操作' || sec.heading === '内容提示') return;
      var text = esc(sec.text || '').replace(/\n/g, '<br>');
      h += '<h3>' + esc(sec.heading || '') + '</h3>';
      h += '<p' + (sec.heading === '内容提示' ? ' class="about-warn"' : (i === 0 ? ' class="about-lead"' : '')) + '>' + text + '</p>';
    });
    h += '<h3>操作</h3><div class="about-keys">' +
      '<span class="about-key"><kbd>点击</kbd> / <kbd>回车</kbd> / <kbd>空格</kbd> 推进</span>' +
      '<span class="about-key"><kbd>1</kbd>–<kbd>9</kbd> 选择选项</span>' +
      '<span class="about-key"><kbd>A</kbd> 自动播放</span>' +
      '<span class="about-key">按住 <kbd>Ctrl</kbd> 快进</span>' +
      '<span class="about-key"><kbd>Esc</kbd> 菜单 / 关闭</span>' +
      '<span class="about-key"><kbd>F11</kbd> 全屏</span></div>' +
      '<h3>这个版本</h3>' +
      '<p>浏览器离线版。剧情、15 道解谜、61 个结局与 300 个手动存档格都在本机运行，不联网。进度存在浏览器的本地存储中，清理浏览器数据会一并清除。Android 设备可下载原生 C++ 版 APK。手机请横屏游玩。</p>' +
      '<p>立绘使用随包的参考 PNG，按角色与表情映射，找不到表情时回退到该角色的默认表情。背景由 Canvas 程序绘制，共 36 个场景。配乐为 T01–T15 的 MP3 文件；来源与许可见随包 <b>THIRD_PARTY_MUSIC.md</b>。</p>' +
      '<h3>内容提示</h3><p class="about-warn">本作含自杀、暴力、政治迫害、精神控制、失业、债务与家庭压迫等虚构情节。涉及自杀的段落不展示方法，不美化，不鼓励。若这些内容令你不适，请谨慎游玩或随时退出。</p>' +
      '<div class="about-foot"><b>《旧名字》版本 ' + esc((G.config && G.config.version) || '') + '</b>。Copyright (c) 2026-2027 te-cl。程序源码采用 GNU AGPL-3.0，许可全文见随包 LICENSE。故事、人物、国家、政党、企业、学校、事件与地名均为虚构，与现实中一切人物、团体、事件无关。配乐与立绘的来源与许可说明见随包许可文件。</div>';
    h += '</div>';
    return overlayShell('ABOUT', '说明', h, 'medium');
  }

  function menuHTML() {
    function item(act, label, note) {
      return '<button type="button" class="menu-item-btn" data-act="' + act + '"><span>' + esc(label) + '</span><span class="mi-note">' + esc(note || '') + '</span></button>';
    }
    var h = '<div class="overlay-panel menu-panel">' +
      '<div class="overlay-head"><div><h2 class="overlay-title">暂停</h2></div>' +
      '<button type="button" class="overlay-close" data-act="close" aria-label="继续游戏">×</button></div>' +
      '<div class="menu-body"><div class="menu-summary"><b>' + esc(chapterLabel()) + '</b></div>' +
      '<div class="menu-list">' +
      item('m-continue', '继续游戏', '') +
      item('m-save', '存档', '') +
      item('m-load', '读档', '') +
      '<button type="button" class="menu-item-btn' + (S.auto ? ' on' : '') + '" data-act="m-auto"><span>自动播放</span><span class="mi-note">' + (S.auto ? '开' : '关') + '</span></button>' +
      '<button type="button" class="menu-item-btn' + (S.skip ? ' on' : '') + '" data-act="m-skip"><span>快进</span><span class="mi-note">' + (S.skip ? '开' : '关') + '</span></button>' +
      item('m-backlog', '回看', '') +
      item('m-settings', '设置', '') +
      '<button type="button" class="menu-item-btn danger" data-act="m-title"><span>返回主菜单</span></button>' +
      '</div></div></div>';
    return h;
  }

  function backlogHTML() {
    var h = '<div class="backlog-list">';
    var list = S.history || [];
    if (!list.length) h += '<div class="backlog-empty">暂无回看记录。</div>';
    list.forEach(function (e) {
      var cls = e.kind === 'think' ? ' think' : (e.kind === 'phone' ? ' phone' : (e.kind === 'tv' ? ' tv' : (e.kind === 'screen' ? ' screen' : (e.kind === 'radio' ? ' radio' : ''))));
      var sp = '';
      if (e.kind === 'think') sp = '想';
      else if (e.kind === 'narr') sp = '旁白';
      else if (e.kind === 'say') sp = e.speaker || '';
      else sp = (CHANNEL_NAMES[e.kind] || '') + (e.speaker ? ' / ' + e.speaker : '');
      var col = e.kind === 'say' ? speakerColor(e.speaker) : (CHANNEL_COLORS[e.kind] || '#d9a441');
      h += '<div class="bl-item' + cls + '"><div class="bl-speaker' + (e.kind === 'narr' ? ' narr' : '') + '" style="color:' + col + '">' + esc(sp) + '</div><div class="bl-text">' + esc(e.text || '') + '</div></div>';
    });
    h += '</div>';
    return overlayShell('BACKLOG', '回看', h, 'medium');
  }

  function renderOverlay() {
    var layer = $('#overlay-layer');
    if (document.body && document.body.classList) document.body.classList.toggle('has-overlay', !!ui.overlay);
    if (!ui.overlay) { layer.classList.add('hidden'); layer.innerHTML = ''; return; }
    var kind = ui.overlay.kind;
    var key = kind + ':' + (ui.overlay.id || '') + ':' + (ui.overlay.mode || '') + ':' + ui.saveTab + ':' + ui.savePage;
    var oldContent = layer.querySelector('.overlay-content');
    var oldScroll = oldContent ? oldContent.scrollTop : 0;
    var html = '';
    if (kind === 'save') html = saveHTML();
    else if (kind === 'chapters') html = chaptersHTML();
    else if (kind === 'endings') html = endingsHTML();
    else if (kind === 'settings') html = settingsHTML();
    else if (kind === 'about') html = aboutHTML();
    else if (kind === 'menu') html = menuHTML();
    else if (kind === 'puzzles') html = overlayShell('PUZZLES', '解谜', practiceListHTML(), 'medium');
    else if (kind === 'backlog') html = backlogHTML();
    else if (kind === 'puzzle') html = puzzleHTML();
    else if (kind === 'error') html = '<div class="overlay-panel narrow"><div class="overlay-head"><div><h2 class="overlay-title">出了点问题</h2></div><button type="button" class="overlay-close" data-act="close">×</button></div><div class="overlay-content"><p class="save-note">' + esc(ui.overlay.error || '') + '</p><div class="confirm-actions"><button type="button" class="btn btn-primary" data-act="error-title">回到标题</button></div></div></div>';
    layer.innerHTML = html;
    layer.classList.remove('hidden');
    if (key === ui.lastKey) {
      var nc = layer.querySelector('.overlay-content');
      if (nc) nc.scrollTop = oldScroll;
    } else if (kind === 'backlog') {
      var bc = layer.querySelector('.overlay-content');
      if (bc) bc.scrollTop = bc.scrollHeight;
    }
    ui.lastKey = key;
  }

  function openOverlay(kind, opts) {
    opts = opts || {};
    clearAutoTimer();
    if (skipTimer) { clearInterval(skipTimer); skipTimer = null; S.skip = false; }
    ui.overlay = { kind: kind };
    Object.keys(opts).forEach(function (k) { ui.overlay[k] = opts[k]; });
    if (kind === 'save') {
      ui.saveMode = opts.mode || 'load';
      ui.saveTab = opts.tab || ((ui.saveMode === 'load' && saves.auto) ? 'auto' : 'manual');
      if (opts.page) ui.savePage = Math.max(1, Math.min(15, opts.page));
      ui.lastKey = '';
    }
    if (kind === 'puzzle') { ui.lastKey = ''; }
    renderOverlay();
    updateAdvanceHint();
  }
  function hideOverlay() {
    var layer = $('#overlay-layer');
    layer.classList.add('hidden');
    layer.innerHTML = '';
    if (document.body && document.body.classList) document.body.classList.remove('has-overlay');
    ui.overlay = null;
    ui.puzzle = null;
    ui.lastKey = '';
    updateAdvanceHint();
    if (S.auto && S.mode === 'say' && !typing) scheduleAuto();
  }
  function closeOverlay() {
    if (!ui.overlay) return;
    var o = ui.overlay;
    if (o.kind === 'puzzle') {
      if (o.mode === 'practice') openOverlay('puzzles');
      return;
    }
    if (o.kind === 'error') { hideOverlay(); goTitle(); return; }
    hideOverlay();
  }

  function openConfirm(opts) {
    ui.confirm = opts || {};
    $('#confirm-layer').innerHTML = '<div class="confirm-panel">' +
      '<p class="confirm-text">' + esc(ui.confirm.text || '') + '</p>' +
      (ui.confirm.sub ? '<p class="confirm-sub">' + esc(ui.confirm.sub) + '</p>' : '') +
      '<div class="confirm-actions"><button type="button" class="btn btn-ghost" data-act="confirm-no">' + esc(ui.confirm.cancelText || '取消') + '</button>' +
      '<button type="button" class="btn btn-primary" data-act="confirm-yes">' + esc(ui.confirm.confirmText || '确定') + '</button></div></div>';
    $('#confirm-layer').classList.remove('hidden');
    clearAutoTimer();
  }
  function closeConfirm() {
    var layer = $('#confirm-layer');
    layer.classList.add('hidden');
    layer.innerHTML = '';
    ui.confirm = null;
  }
  function showToast(msg, ms) {
    var t = $('#toast');
    if (!t) return;
    t.textContent = msg;
    t.classList.add('show');
    if (toastTimer) clearTimeout(toastTimer);
    toastTimer = setTimeout(function () { t.classList.remove('show'); toastTimer = null; }, ms || 2400);
  }

  // =====================================================================
  //  Save / load actions
  // =====================================================================
  function saveable() { return S.mode === 'say' || S.mode === 'choice'; }
  function doSave(no) {
    if (!saveable()) { showToast('当前画面不能存档。'); return; }
    var snap = buildSnapshot();
    if (!snap) { showToast('当前画面不能存档。'); return; }
    snap.meta.savedAt = Date.now();
    saves.slots[no - 1] = snap;
    var ok = persistSaves();
    if (ui.overlay && ui.overlay.kind === 'save') { ui.lastKey = ''; renderOverlay(); }
    showToast(ok ? '已保存。' : '已保存到本次会话，但浏览器本地存储不可写。关闭页面后存档不会保留。');
  }
  function doLoad(snap, label) {
    if (!validateSnapshot(snap)) {
      showToast('这个存档读不出来，存档可能已损坏。原文件还在，可以换一个存档。', 3200);
      return;
    }
    closeConfirm();
    hideOverlay();
    restoreSnapshot(snap);
    showToast('已读取' + (label ? '（' + label + '）' : '') + '。');
  }
  function autoSaveNow() {
    if (!saveable()) return false;
    var snap = buildSnapshot();
    if (!snap) return false;
    saves.auto = snap;
    return persistSaves();
  }

  // =====================================================================
  //  Title / new game / load / chapter / ending navigation
  // =====================================================================
  function resetForRun() {
    epoch++; running = false;
    stopTyping(); clearAutoTimer();
    if (skipTimer) { clearInterval(skipTimer); skipTimer = null; }
    closeConfirm(); hideOverlay();
    clearFx(); clearFade();
  }
  function startNewGame() {
    resetForRun();
    S = freshState();
    S.mode = 'disclaimer';
    S.auto = false; S.skip = false;
    updateAutoButton();
    $('#disclaimer-text').textContent = DISCLAIMER;
    showDisclaimerScreen();
    OldNameBG.draw('BG00');
    if (audio.current() !== 'T01') audio.play('T01', { loop: true });
  }
  function enterStory() {
    if (S.mode !== 'disclaimer') return;
    hideScreens();
    S.mode = '';
    clearFade();
    OldNameBG.draw('BG00');
    showGameUI();
    updateHud();
    run();
  }
  function goTitle() {
    epoch++; running = false;
    stopTyping(); clearAutoTimer();
    if (skipTimer) { clearInterval(skipTimer); skipTimer = null; }
    closeConfirm(); hideOverlay();
    clearFx(); clearFade();
    S = freshState(); S.mode = 'title'; S.auto = false; S.skip = false;
    updateAutoButton();
    OldNameBG.title();
    showTitle();
    audio.stop();
    audio.play('T01', { loop: true, force: true });
  }
  function startChapter(id) {
    var ch = G.chapterById[id];
    if (!ch) { showToast('没有这一章。'); return; }
    resetForRun();
    S = freshState();
    var pre = presetFor(id);
    S.vars = clone(pre);
    S.name = DEFAULT_NAME;
    S.chapter = { id: ch.id, number: ch.number, title: ch.title, time: ch.time };
    S.time = ch.time || '';
    S.ip = ch.index;
    S.mode = '';
    S.auto = false; S.skip = false;
    updateAutoButton();
    OldNameBG.draw('BG00');
    audio.stop();
    clearFade(); clearFx();
    showGameUI();
    updateHud();
    run();
  }
  function startDevEnding(id) {
    var idx;
    try { idx = resolveTarget(id); } catch (e) { showToast('没有这个结局。'); return; }
    resetForRun();
    S = freshState();
    S.vars = clone(presetFor('ch11'));
    S.name = DEFAULT_NAME;
    S.ip = idx;
    S.mode = '';
    S.auto = false; S.skip = false;
    updateAutoButton();
    OldNameBG.draw('BG00');
    audio.stop();
    showGameUI();
    run();
  }
  function unlockAllEndings() {
    G.endings.forEach(function (e) { progress.unlocked[e.id] = { title: e.title, kind: e.kind, ts: Date.now() }; });
    persistProgress();
    if (ui.overlay && ui.overlay.kind === 'endings') { ui.lastKey = ''; renderOverlay(); }
  }
  function handleTitleMenu(act) {
    if (act === 'new') { startNewGame(); return; }
    if (act === 'continue') {
      if (!saves.auto) { showToast('还没有自动存档。'); return; }
      doLoad(saves.auto, '自动存档');
      return;
    }
    if (act === 'load') { openOverlay('save', { mode: 'load', tab: saves.auto ? 'auto' : 'manual' }); return; }
    if (act === 'chapters') { openOverlay('chapters'); return; }
    if (act === 'puzzles') { openOverlay('puzzles'); return; }
    if (act === 'endings') { openOverlay('endings'); return; }
    if (act === 'settings') { openOverlay('settings'); return; }
    if (act === 'about') { openOverlay('about'); return; }
  }

  // =====================================================================
  //  Restore snapshot
  // =====================================================================
  function restoreSnapshot(snap) {
    epoch++; running = false;
    stopTyping(); clearAutoTimer();
    if (skipTimer) { clearInterval(skipTimer); skipTimer = null; }
    closeConfirm();
    var layer = $('#overlay-layer'); layer.classList.add('hidden'); layer.innerHTML = ''; ui.overlay = null; ui.puzzle = null; ui.lastKey = '';
    if (document.body && document.body.classList) document.body.classList.remove('has-overlay');
    clearFx(); clearFade();
    S = freshState();
    S.ip = snap.ip;
    S.vars = Object.assign(clone(DEFAULT_VARS), clone(snap.vars || {}));
    S.name = snap.name || DEFAULT_NAME;
    S.bg = snap.bg || 'BG00';
    S.bgm = snap.bgm || 'none';
    S.time = snap.time || '';
    S.chapter = snap.chapter ? clone(snap.chapter) : null;
    S.portraits = clone(snap.portraits || []);
    S.thought = snap.thought || '';
    S.lastSay = snap.lastSay ? clone(snap.lastSay) : null;
    S.pace = snap.pace || 'calm';
    S.history = clone(snap.history || []);
    S.mode = snap.mode;
    S.choice = snap.choice ? clone(snap.choice) : null;
    S.ending = snap.ending ? clone(snap.ending) : null;
    S.card = snap.card ? clone(snap.card) : null;
    S.puzzle = snap.puzzleId ? { id: snap.puzzleId } : null;
    S.auto = false; S.skip = false;
    updateAutoButton();
    OldNameBG.draw(S.bg);
    updateHud();

    if (snap.mode === 'chaptercard') {
      audio.stop(); S.bgm = 'none';
      renderCard();
      return;
    }
    if (snap.mode === 'ending' || snap.mode === 'ending_end' || snap.mode === 'be' || snap.mode === 'be_end') {
      showEndingScreen();
      renderEndingStatic();
      if (S.ending && S.ending.kind === 'main') { S.bgm = 'T15'; audio.play('T15', { loop: false, force: true }); }
      else { S.bgm = 'none'; audio.stop(); }
      return;
    }
    showGameUI();
    renderPortraits();
    paintThought();
    paintDialogue(S.lastSay);
    if (snap.mode === 'say') {
      updateAdvanceHint();
    } else if (snap.mode === 'choice') {
      if (S.choice) { S.mode = 'choice'; renderChoice(); } else { S.mode = ''; }
    } else if (snap.mode === 'puzzle') {
      if (S.puzzle) openPuzzle(S.puzzle.id, 'story'); else { S.mode = ''; }
    }
    if (S.bgm && S.bgm !== 'none') audio.play(S.bgm, { loop: S.bgm !== 'T15' });
    else audio.stop();
  }

  // =====================================================================
  //  VM
  // =====================================================================
  function resolveTarget(t) {
    if (!t) throw new Error('跳转目标为空。');
    if (Object.prototype.hasOwnProperty.call(G.labels, t)) return G.labels[t];
    throw new Error('找不到跳转目标：' + t);
  }
  function parseSay(rest) {
    var a = rest.split('|');
    return { kind: a[0] || 'narr', speaker: a[1] || '', emote: a[2] || '', text: a.slice(3).join('|') };
  }
  function fatal(err) {
    running = false;
    var msg = err && err.message ? err.message : String(err);
    console.error('[OldName]', err);
    ui.overlay = { kind: 'error', error: '剧情读到这里出了点问题：' + msg + '。存档还在。可以回到标题，从自动存档或手动存档继续。' };
    renderOverlay();
    updateAdvanceHint();
  }
  function addHistory(kind, speaker, text) {
    S.history.push({ kind: kind, speaker: speaker || '', text: text || '' });
    if (S.history.length > 160) S.history = S.history.slice(-160);
  }

  async function run() {
    if (running) return;
    running = true;
    var my = epoch;
    var guard = 0;
    try {
      while (true) {
        if (my !== epoch) return;
        if (S.ip < 0 || S.ip >= G.lines.length) {
          running = false;
          fatal(new Error('剧本已经到末尾'));
          return;
        }
        guard++;
        if (guard > 40000) throw new Error('剧本在某处停不下来，可能是循环了');
        if (S.mode === 'puzzle' || S.mode === 'choice' || S.mode === 'chaptercard') { running = false; return; }
        var line = G.lines[S.ip];
        var cut = line.indexOf('|');
        var cmd = cut < 0 ? line : line.slice(0, cut);
        var rest = cut < 0 ? '' : line.slice(cut + 1);

        if (cmd === '@label') { S.ip++; continue; }

        if (cmd === '@set') { applySet(rest); S.ip++; continue; }

        if (cmd === '@goto') { S.ip = resolveTarget(rest.trim()); continue; }

        if (cmd === '@jumpifnot' || cmd === '@jumpif') {
          var k = rest.lastIndexOf('|');
          var cond = k >= 0 ? rest.slice(0, k) : rest;
          var target = k >= 0 ? rest.slice(k + 1) : '';
          var okc = evalCond(cond);
          if (cmd === '@jumpifnot' ? !okc : okc) S.ip = resolveTarget(target.trim());
          else S.ip++;
          continue;
        }

        if (cmd === '@chapter') {
          var a = rest.split('|');
          var ch = { id: a[0] || '', number: a[1] || '', title: a[2] || '', time: a[3] || '' };
          S.chapter = ch;
          S.time = ch.time || S.time || '';
          S.thought = ''; S.lastSay = null;
          if (S.portraits && S.portraits.length) S.portraits = S.portraits.filter(function (p) { return p.role !== '我'; });
          updateHud();
          S.ip++;
          var ep = { text: '', source: '' };
          if (S.ip < G.lines.length && G.lines[S.ip].indexOf('@epigraph|') === 0) {
            var er = G.lines[S.ip].slice(10);
            var ek = er.indexOf('|');
            ep.text = ek >= 0 ? er.slice(0, ek) : er;
            ep.source = ek >= 0 ? er.slice(ek + 1) : '';
            S.ip++;
          }
          S.card = { number: ch.number, title: ch.title, epigraph: ep.text, source: ep.source, time: ch.time };
          S.mode = 'chaptercard';
          clearAutoTimer(); stopTyping();
          if (skipTimer) { clearInterval(skipTimer); skipTimer = null; } S.skip = false;
          clearFade(); clearFx();
          audio.stop(); S.bgm = 'none';
          writeAutoSnapshot('chaptercard');
          renderCard();
          return;
        }

        if (cmd === '@epigraph') {
          var epr = rest; var epk = epr.indexOf('|');
          var ept = epk >= 0 ? epr.slice(0, epk) : epr;
          var eps = epk >= 0 ? epr.slice(epk + 1) : '';
          var c0 = S.chapter || { number: '', title: '' };
          S.card = { number: c0.number || '', title: c0.title || '', epigraph: ept, source: eps, time: c0.time || '' };
          S.ip++;
          S.mode = 'chaptercard';
          writeAutoSnapshot('chaptercard');
          renderCard();
          return;
        }

        if (cmd === '@gunquote') {
          var gk = rest.indexOf('|');
          var gtext = gk >= 0 ? rest.slice(0, gk) : rest;
          var gsrc = gk >= 0 ? rest.slice(gk + 1) : '';
          S.ip++;
          clearAutoTimer(); stopTyping();
          if (skipTimer) { clearInterval(skipTimer); skipTimer = null; }
          S.skip = false;
          renderGunquote(gtext, gsrc);
          showGunquoteScreen();
          S.mode = 'gunquote';
          running = false;
          return;
        }

        if (cmd === '@say') {
          var say = parseSay(rest);
          say.text = nameIt(say.text);
          S.ip++;
          var endingMode = (S.mode === 'ending' || S.mode === 'be') && S.ending;
          if (endingMode) {
            if (say.kind === 'think') S.thought = say.text;
            S.ending.lines.push({ kind: say.kind, speaker: say.speaker, emote: say.emote, text: say.text });
            appendEndingLine(S.ending.lines[S.ending.lines.length - 1], true);
            return;
          }
          if (say.kind === 'think') {
            S.thought = say.text;
            addHistory('think', '', say.text);
            S.mode = 'say';
            paintThought();
            startTyping(say.text, 'thought');
            updateAdvanceHint();
            return;
          }
          S.lastSay = say;
          addHistory(say.kind, say.speaker, say.text);
          if (say.kind === 'say' && say.speaker) {
            var pr = null;
            for (var pi = 0; pi < S.portraits.length; pi++) if (S.portraits[pi].role === say.speaker) pr = S.portraits[pi];
            if (pr) {
              var testUrl = say.emote ? portraitFor(pr.role, say.emote) : null;
              if (testUrl && (say.emote === '扭曲' || say.emote === '无面' || say.emote === '空镜' || say.emote !== pr.emote)) {
                // only switch when that expression actually exists for the role
                var keep = false;
                if (pr.role === '我') keep = false;
                if (!keep) pr.emote = say.emote;
              }
            }
          }
          S.mode = 'say';
          paintDialogue(say);
          paintThought();
          renderPortraits();
          startTyping(say.text, 'say');
          updateAdvanceHint();
          return;
        }

        if (cmd === '@choice') {
          var chc = readChoiceAt(S.ip);
          if (!chc.options.some(function (o) { return o.enabled; })) throw new Error('这个选择没有任何可选项（' + (chc.id || '') + '）');
          S.choice = chc;
          S.mode = 'choice';
          clearAutoTimer(); stopTyping();
          if (skipTimer) { clearInterval(skipTimer); skipTimer = null; } S.skip = false;
          writeAutoSnapshot('choice');
          renderChoice();
          running = false;
          return;
        }

        if (cmd === '@endchoice') { S.ip++; continue; }

        if (cmd === '@opt') { S.ip++; continue; }

        if (cmd === '@puzzle') {
          var pid = rest.trim();
          S.ip++;
          if (!G.puzzleById[pid]) { console.warn('missing puzzle', pid); continue; }
          S.puzzle = { id: pid };
          S.mode = 'puzzle';
          clearAutoTimer(); stopTyping();
          if (skipTimer) { clearInterval(skipTimer); skipTimer = null; } S.skip = false;
          writeAutoSnapshot('puzzle');
          running = false;
          // show the current line underneath while the puzzle overlay is open
          openPuzzle(pid, 'story');
          return;
        }

        if (cmd === '@ending' || cmd === '@be') {
          var ea = rest.split('|');
          var eid = (ea[0] || '').trim();
          var etitle = '';
          var ekind = '';
          for (var ei = 1; ei < ea.length; ei++) {
            var seg = ea[ei].trim();
            if (!seg) continue;
            if (seg.indexOf('title=') === 0) etitle = seg.slice(6);
            else if (seg.indexOf('kind=') === 0) ekind = seg.slice(5);
            else if (ei === 1 && !etitle) etitle = seg;            // runtime form: @ending|W-P4|旧名字|main
            else if (ei === 2 && !ekind) ekind = seg;
          }
          if (!etitle) {
            // trigger form: jump to the ending block at its label
            S.ip = resolveTarget(eid);
            continue;
          }
          if (cmd === '@be') ekind = 'be';
          if (!ekind) ekind = eid.indexOf('BE-') === 0 ? 'be' : 'main';
          S.ip++;
          startEnding(eid, etitle, ekind);
          continue;
        }

        if (cmd === '@endending' || cmd === '@endbe') {
          S.ip++;
          if (!S.ending) { S.ip++; continue; }
          S.ending.finished = true;
          finishEnding();
          running = false;
          return;
        }

        if (cmd === '@bg') {
          var bg = rest.trim();
          S.bg = bg;
          if (S.portraits && S.portraits.length) S.portraits = S.portraits.filter(function (p) { return p.role !== '我'; });
          S.thought = '';
          if (S.mode !== 'ending' && S.mode !== 'be') paintThought();
          OldNameBG.draw(bg);
          if (S.mode !== 'ending' && S.mode !== 'be') { renderPortraits(); S.ip++; if (S.fade === 'out') { S.fade = 'in'; fadeIn(700); } continue; }
          S.ip++;
          continue;
        }

        if (cmd === '@bgm') {
          var tid = rest.trim();
          S.ip++;
          if (tid === 'none' || !tid) { audio.stop(); S.bgm = 'none'; continue; }
          if (S.mode === 'be' && tid === 'T15') continue; // branch endings never play the theme
          S.bgm = tid;
          audio.play(tid, { loop: tid !== 'T15' });
          continue;
        }

        if (cmd === '@sfx') { S.ip++; playSfx(rest.trim()); continue; }
        if (cmd === '@anim') { S.ip++; fxAnim(rest.trim()); continue; }

        if (cmd === '@wait') {
          var ms = parseInt(rest, 10) || 0;
          S.ip++;
          await sleep(Math.max(0, ms));
          if (my !== epoch) return;
          continue;
        }

        if (cmd === '@fade') {
          var fp = rest.split('|');
          var dir = (fp[0] || 'out').trim();
          var fms = parseInt(fp[1], 10) || 600;
          S.ip++;
          if (dir === 'out') {
            fadeTo(1, fms);
            S.fade = 'out';
            await sleep(fms);
            if (my !== epoch) return;
          } else {
            fadeTo(0, fms);
            S.fade = 'in';
            await sleep(fms);
            if (my !== epoch) return;
          }
          continue;
        }

        if (cmd === '@shake') {
          var sp = rest.split('|');
          var sms = parseInt(sp[0], 10) || 300;
          var samp = parseInt(sp[1], 10) || 1;
          S.ip++;
          doShake(sms, samp);
          continue;
        }
        if (cmd === '@flash') {
          var flms = parseInt(rest, 10) || 200;
          S.ip++;
          doFlash(flms);
          continue;
        }
        if (cmd === '@time') {
          S.time = rest.trim();
          S.ip++;
          updateHud();
          continue;
        }
        if (cmd === '@pace') { S.pace = rest.trim() || 'calm'; S.ip++; continue; }
        if (cmd === '@clearthought') { S.thought = ''; S.ip++; paintThought(); continue; }

        if (cmd === '@hide') {
          var who = rest.trim();
          if (who === '*') { S.portraits = []; }
          else { S.portraits = S.portraits.filter(function (p) { return p.role !== who; }); }
          S.ip++;
          renderPortraits();
          continue;
        }
        if (cmd === '@show') {
          var sa = rest.split('|');
          var srole = (sa[0] || '').trim();
          var semote = (sa[1] || '').trim() || (G.chars[srole] && G.chars[srole].default) || '平静';
          var spos = (sa[2] || 'center').trim();
          if (['left', 'center', 'right'].indexOf(spos) < 0) spos = 'center';
          if (srole === '我') {
            S.portraits = S.portraits.filter(function (p) { return p.role !== '我'; });
            S.portraits.push({ role: '我', emote: semote, pos: 'center', mirror: true });
          } else {
            var found = null;
            for (var si = 0; si < S.portraits.length; si++) if (S.portraits[si].role === srole) found = S.portraits[si];
            if (found) { found.emote = semote; found.pos = spos; found.mirror = false; }
            else S.portraits.push({ role: srole, emote: semote, pos: spos, mirror: false });
          }
          S.ip++;
          renderPortraits();
          continue;
        }
        if (cmd === '@portrait') {
          var pa = rest.split('|');
          var prole = (pa[0] || '我').trim();
          var pem = (pa[1] || '').trim();
          S.portraits = S.portraits.filter(function (p) { return p.role !== prole; });
          if (portraitFor(prole, pem)) S.portraits.push({ role: prole, emote: pem, pos: 'center', mirror: true, blood: pem === '血污' });
          S.ip++;
          renderPortraits();
          continue;
        }
        if (cmd === '@cast') {
          // tolerated though runtime expands @cast into @hide|* + @show lines
          S.portraits = [];
          rest.split(',').forEach(function (part) {
            var seg = part.trim().split(':');
            if (!seg[0]) return;
            var em = seg[1] || '';
            var ps = seg[2] || 'center';
            ps = ({ '左': 'left', '中': 'center', '右': 'right' })[ps] || ps;
            S.portraits.push({ role: seg[0].trim(), emote: em.trim(), pos: ps, mirror: seg[0].trim() === '我' });
          });
          S.ip++;
          renderPortraits();
          continue;
        }

        if (cmd === '@disclaimer' || cmd === '@scene' || cmd === '@chapter_end' || cmd === '@end') { S.ip++; continue; }

        // unknown command: skip but keep a trace for debugging
        console.warn('[OldName] unknown directive, skipped:', line.slice(0, 80));
        S.ip++;
      }
    } catch (err) {
      running = false;
      fatal(err);
    } finally {
      if (my === epoch) {
        running = false;
        if (S.auto && S.mode === 'say' && !typing && !ui.overlay && !ui.confirm) scheduleAuto();
      }
    }
  }

  // =====================================================================
  //  Effects: fade / flash / shake / anim
  // =====================================================================
  function clearFade() {
    var l = $('#fade-layer');
    if (!l) return;
    l.style.transitionDuration = '0ms';
    l.style.opacity = '0';
    S.fade = 'in';
  }
  function fadeTo(op, ms) {
    var l = $('#fade-layer');
    l.style.transitionDuration = Math.max(0, ms) + 'ms';
    l.style.opacity = String(op);
  }
  function fadeIn(ms) {
    var l = $('#fade-layer');
    l.style.transitionDuration = Math.max(0, ms) + 'ms';
    l.style.opacity = '0';
  }
  function doShake(ms, amp) {
    if (!settings.shake) return;
    var st = $('#stage');
    st.classList.remove('shake');
    void st.offsetWidth;
    st.style.animationDuration = Math.max(80, ms) + 'ms';
    st.classList.add('shake');
    setTimeout(function () { st.classList.remove('shake'); }, Math.max(80, ms) + 80);
  }
  function doFlash(ms) {
    var l = $('#flash-layer');
    l.classList.remove('on'); void l.offsetWidth;
    l.style.animationDuration = Math.max(60, ms) + 'ms';
    l.classList.add('on');
    setTimeout(function () { l.classList.remove('on'); }, Math.max(60, ms) + 100);
  }
  var ANIM_MS = { A01: 2600, A02: 2400, A03: 2600, A04: 2200, A05: 3000, A06: 2000, A07: 2200, A08: 2600, A09: 2000, A10: 2600, A11: 1800, A12: 3000, A13: 2800, A14: 3400, A15: 3600, A16: 2400 };
  function clearFx() {
    if (fxTimer) { clearTimeout(fxTimer); fxTimer = null; }
    var l = $('#anim-layer'); if (l) l.className = '';
  }
  function fxAnim(id) {
    var l = $('#anim-layer');
    if (!l || !ANIM_MS[id]) return;
    clearFx();
    void l.offsetWidth;
    l.classList.add('an-' + id);
    fxTimer = setTimeout(function () { l.className = ''; fxTimer = null; }, ANIM_MS[id] + 120);
  }

  // =====================================================================
  //  Advance & keyboard
  // =====================================================================
  function advance() {
    if (ui.confirm || ui.overlay) return;
    if (S.mode === 'disclaimer') { enterStory(); return; }
    if (S.mode === 'chaptercard') { advanceCard(); return; }
    if (S.mode === 'gunquote') { advanceGunquote(); return; }
    if (S.mode === 'say') {
      if (typing) { finishTyping(); return; }
      if (running) return;
      clearAutoTimer();
      run();
      return;
    }
    if (S.mode === 'ending' || S.mode === 'be') { clearAutoTimer(); if (!running) run(); return; }
  }

  function handleFullscreenChange() {
    if (ui.overlay && ui.overlay.kind === 'settings') { ui.lastKey = ''; renderOverlay(); }
  }

  // =====================================================================
  //  Event handlers
  // =====================================================================
  function bindEvents() {
    document.addEventListener('click', function (e) {
      var t = e.target;
      if (!t || !t.closest) return;

      // confirm dialog first
      var cb = t.closest('#confirm-layer [data-act]');
      if (cb) {
        var ca = cb.getAttribute('data-act');
        var cfn = ui.confirm && ui.confirm.onConfirm;
        if (ca === 'confirm-yes') { closeConfirm(); if (cfn) cfn(); }
        else closeConfirm();
        e.preventDefault();
        return;
      }
      if (t.id === 'confirm-layer') { closeConfirm(); return; }

      // ending actions / ending clicks
      var ea = t.closest('#ending-screen [data-act]');
      if (ea) {
        var eact = ea.getAttribute('data-act');
        if (eact === 'end-stats') { openOverlay('endings'); }
        else if (eact === 'end-load') {
          var hasAuto = !!saves.auto;
          goTitle();
          openOverlay('save', { mode: 'load', tab: hasAuto ? 'auto' : 'manual' });
        } else if (eact === 'end-title') { goTitle(); }
        e.preventDefault();
        return;
      }
      if (t.closest('#ending-screen')) { advanceEnding(); return; }

      // overlay actions
      var oa = t.closest('#overlay-layer [data-act]');
      if (oa) { handleOverlayAction(oa, e); e.preventDefault(); return; }
      if (t.id === 'overlay-layer' && ui.overlay && ui.overlay.kind !== 'puzzle') {
        if (ui.overlay.kind === 'error') { hideOverlay(); goTitle(); return; }
        closeOverlay(); return;
      }

      // title menu
      var tm = t.closest('#title-screen [data-menu]');
      if (tm) { handleTitleMenu(tm.getAttribute('data-menu')); return; }

      // disclaimer / chapter card / gunquote
      if (t.closest('#disclaimer-screen')) { enterStory(); return; }
      if (t.closest('#card-screen')) { advanceCard(); return; }
      if (t.closest('#gunquote-screen')) { advanceGunquote(); return; }

      // choice options
      var co = t.closest('.choice-opt');
      if (co) {
        if (co.classList.contains('disabled') || co.disabled) return;
        chooseOption(parseInt(co.getAttribute('data-i'), 10));
        return;
      }

      // hud buttons
      if (t.closest('#btn-auto')) { if (S.mode === 'say' || S.mode === 'choice') setAuto(!S.auto); return; }
      if (t.closest('#btn-save')) { if (S.mode === 'say' || S.mode === 'choice') openOverlay('save', { mode: 'save', tab: 'manual' }); return; }
      if (t.closest('#btn-menu')) { if (S.mode === 'say' || S.mode === 'choice') openOverlay('menu'); return; }

      // click anywhere in the game area advances (but not on choice screens where only options act)
      if (t.closest('#game-ui')) {
        if (ui.overlay || ui.confirm) return;
        if (S.mode === 'choice' || S.mode === 'puzzle') return;
        advance();
      }
    });

    // overlay range inputs + fullscreen
    $('#overlay-layer').addEventListener('input', function (e) {
      var inp = e.target;
      if (!inp || inp.tagName !== 'INPUT' || inp.type !== 'range') return;
      var key = inp.getAttribute('data-key');
      if (key !== 'musicVolume' && key !== 'sfxVolume') return;
      settings[key] = Math.max(0, Math.min(100, parseInt(inp.value, 10) || 0));
      persistSettings();
      if (key === 'musicVolume') audio.setVolume();
      var wrap = inp.closest('.setting-control');
      var label = wrap && wrap.querySelector('.range-val');
      if (label) label.textContent = String(settings[key]);
    });

    // keyboard
    document.addEventListener('keydown', function (e) {
      var key = e.key;
      var target = e.target;
      var tag = target && target.tagName ? target.tagName : '';
      var inField = tag === 'INPUT' || tag === 'TEXTAREA' || tag === 'SELECT';
      if (key === 'Escape') {
        if (ui.confirm) { closeConfirm(); e.preventDefault(); return; }
        if (ui.overlay) {
          var ok = ui.overlay.kind;
          if (ok === 'puzzle') { if (ui.overlay.mode === 'practice') openOverlay('puzzles'); return; }
          if (ok === 'error') { hideOverlay(); goTitle(); e.preventDefault(); return; }
          closeOverlay(); e.preventDefault(); return;
        }
        if (S.mode === 'say' || S.mode === 'choice') { openOverlay('menu'); e.preventDefault(); return; }
        return;
      }
      if (key === 'F11') { e.preventDefault(); if (document.fullscreenElement) { if (document.exitFullscreen) document.exitFullscreen().catch(function () {}); } else if (document.documentElement.requestFullscreen) { document.documentElement.requestFullscreen().catch(function () { showToast('这个环境不支持全屏，可以用浏览器菜单。'); }); } return; }
      if (inField) return;
      if (key === 'Control') {
        if (!ui.overlay && !ui.confirm && (S.mode === 'say' || S.mode === 'ending' || S.mode === 'be') && !running) { setSkip(true); e.preventDefault(); }
        return;
      }
      if (ui.confirm) return;
      if (ui.overlay) {
        if (ui.overlay.kind === 'puzzle' && ui.puzzle) {
          var pz = ui.puzzle; var p = G.puzzleById[pz.id]; if (!p) return;
          if (/^[1-9]$/.test(key)) { puzzleSelect(parseInt(key, 10) - 1); e.preventDefault(); return; }
          if (key === 'Enter') { if (pz.phase === 'correct') { if (pz.mode === 'story') puzzleContinue(); else openOverlay('puzzles'); } else puzzleConfirm(); e.preventDefault(); return; }
        }
        return;
      }
      if (tag === 'BUTTON') {
        // let the button handle Enter/Space; still allow A for auto
        if ((key === 'a' || key === 'A') && !e.ctrlKey && !e.metaKey && !e.altKey) { if (S.mode === 'say' || S.mode === 'choice') { setAuto(!S.auto); e.preventDefault(); } }
        return;
      }
      if (key === 'a' || key === 'A') {
        if (!e.ctrlKey && !e.metaKey && !e.altKey && (S.mode === 'say' || S.mode === 'choice')) { setAuto(!S.auto); e.preventDefault(); }
        return;
      }
      if (S.mode === 'choice') {
        if (/^[1-9]$/.test(key)) {
          var idx = parseInt(key, 10) - 1;
          if (S.choice && S.choice.options[idx] && S.choice.options[idx].enabled) { chooseOption(idx); e.preventDefault(); }
        }
        return;
      }
      if (key === 'Enter' || key === ' ') {
        if (e.repeat) return;
        e.preventDefault();
        advance();
        return;
      }
    });
    document.addEventListener('keyup', function (e) {
      if (e.key === 'Control') setSkip(false);
    });
    window.addEventListener('blur', function () { if (skipTimer) setSkip(false); });
    document.addEventListener('fullscreenchange', handleFullscreenChange);
    document.addEventListener('webkitfullscreenchange', handleFullscreenChange);

    // first gesture: unlock title music / audio context
    var first = function () {
      try { getSfxCtx(); } catch (e) {}
      if (S && (S.mode === 'title' || S.mode === 'disclaimer') && audio.current() !== 'T01') audio.play('T01', { loop: true });
    };
    document.addEventListener('pointerdown', first, { once: true });
    document.addEventListener('keydown', first, { once: true });
  }

  function handleOverlayAction(el, e) {
    var act = el.getAttribute('data-act');
    if (!act) return;
    if (act === 'close') {
      if (ui.overlay && ui.overlay.kind === 'puzzle') {
        if (ui.overlay.mode === 'practice') openOverlay('puzzles');
        return;
      }
      closeOverlay();
      return;
    }
    if (act === 'error-title') { hideOverlay(); goTitle(); return; }
    if (ui.overlay && ui.overlay.kind === 'save') {
      if (act === 'save-tab') { ui.saveTab = el.getAttribute('data-tab') || 'manual'; ui.lastKey = ''; renderOverlay(); return; }
      if (act === 'save-page') {
        var pg = parseInt(el.getAttribute('data-page'), 10);
        if (pg >= 1 && pg <= 15) { ui.savePage = pg; ui.lastKey = ''; renderOverlay(); }
        return;
      }
      if (act === 'slot') {
        var raw = el.getAttribute('data-slot');
        if (raw === 'auto') {
          if (ui.saveMode === 'load') doLoad(saves.auto, '自动存档');
          return;
        }
        var no = parseInt(raw, 10);
        if (!(no >= 1 && no <= 300)) return;
        if (ui.saveMode === 'save') {
          var existing = saves.slots[no - 1];
          if (existing) {
            openConfirm({
              text: '覆盖这个存档？', sub: '第 ' + no + ' 格已有的进度会被替换。', confirmText: '覆盖', cancelText: '取消',
              onConfirm: function () { doSave(no); }
            });
          } else doSave(no);
        } else {
          doLoad(saves.slots[no - 1], '第 ' + no + ' 格');
        }
        return;
      }
    }
    if (act === 'chapter') {
      var cid = el.getAttribute('data-id');
      var ch = G.chapterById[cid];
      if (!ch) return;
      openConfirm({
        text: '从「' + ch.number + ' ' + ch.title + '」开始？',
        sub: '后续章节使用可通关预设，自动存档会被覆盖。',
        confirmText: '开始', cancelText: '取消',
        onConfirm: function () { startChapter(cid); }
      });
      return;
    }
    if (act === 'puzzle-open') {
      var pid = el.getAttribute('data-id');
      if (pid) { openPuzzle(pid, 'practice'); }
      return;
    }
    if (act === 'puzzle-select') { puzzleSelect(parseInt(el.getAttribute('data-i'), 10)); return; }
    if (act === 'puzzle-confirm') { puzzleConfirm(); return; }
    if (act === 'puzzle-continue') { puzzleContinue(); return; }
    if (act === 'puzzle-done') { openOverlay('puzzles'); return; }
    if (act === 'puzzle-close') { openOverlay('puzzles'); return; }
    if (act === 'puzzle-again') {
      if (ui.puzzle) { ui.puzzle.selected = null; ui.puzzle.attempts = 0; ui.puzzle.lastWrong = null; ui.puzzle.phase = 'asking'; ui.lastKey = ''; renderOverlay(); }
      return;
    }
    if (act === 'setting') {
      var key = el.getAttribute('data-key');
      var val = el.getAttribute('data-val');
      if (key === '__fullscreen') { setFullscreen(val === '1'); return; }
      if (key === 'shake') settings.shake = val === '1';
      else if (key === 'textSpeed' || key === 'autoSpeed') settings[key] = val;
      persistSettings();
      ui.lastKey = ''; renderOverlay();
      return;
    }
    if (act === 'fullscreen') { setFullscreen(el.getAttribute('data-on') === '1'); return; }
    if (act === 'settings-reset') { settings = clone(SETTINGS_DEFAULT); persistSettings(); audio.setVolume(); ui.lastKey = ''; renderOverlay(); showToast('设置已恢复默认。'); return; }
    if (act === 'm-continue') { hideOverlay(); return; }
    if (act === 'm-save') { openOverlay('save', { mode: 'save', tab: 'manual' }); return; }
    if (act === 'm-load') { openOverlay('save', { mode: 'load', tab: saves.auto ? 'auto' : 'manual' }); return; }
    if (act === 'm-auto') { var turnAuto = !S.auto; hideOverlay(); setAuto(turnAuto); return; }
    if (act === 'm-skip') { var on = !S.skip; hideOverlay(); if (on) { setSkip(true); } else setSkip(false); return; }
    if (act === 'm-backlog') { openOverlay('backlog'); return; }
    if (act === 'm-settings') { openOverlay('settings'); return; }
    if (act === 'm-title') {
      openConfirm({
        text: '返回主菜单？', sub: '当前进度会写进自动存档。', confirmText: '返回', cancelText: '留下',
        onConfirm: function () { autoSaveNow(); goTitle(); }
      });
      return;
    }
  }

  function setFullscreen(on) {
    try {
      if (on) {
        var el = document.documentElement;
        if (el.requestFullscreen) {
          var p = el.requestFullscreen();
          if (p && p.catch) p.catch(function () { showToast('这个环境不支持全屏，可以用浏览器菜单或 F11。'); });
        } else showToast('这个环境不支持全屏，可以用浏览器菜单或 F11。');
      } else if (document.fullscreenElement) {
        var q = document.exitFullscreen && document.exitFullscreen();
        if (q && q.then) q.then(function () {}, function () {});
      }
    } catch (e) { showToast('这个环境不支持全屏，可以用浏览器菜单或 F11。'); }
    setTimeout(function () { if (ui.overlay && ui.overlay.kind === 'settings') { ui.lastKey = ''; renderOverlay(); } }, 350);
  }

  // =====================================================================
  //  Boot
  // =====================================================================
  async function boot() {
    try {
      settings = loadSettings();
      var raw = await loadRaw();
      buildGame(raw);
      saves = loadSaves();
      progress = loadProgress();
      practice = loadPractice();
      S = freshState();
      S.mode = 'title';
      bindEvents();
      OldNameBG.init();
      OldNameBG.title();
      hideScreens();
      showTitle();
      updateAutoButton();
      $('#loading-screen').classList.add('hidden');
      if (window.__oldnameCorruptSaves) {
        window.__oldnameCorruptSaves = false;
        showToast('本机存档数据损坏，已读取为空并把原数据另存备份。可以重新开始游戏。', 4200);
      }
      if (!storageOk) showToast('浏览器禁用了本地存储：设置与存档只在本次打开期间有效。', 3600);

      // QA / developer hooks (not shown anywhere in the interface)
      window.OldName = {
        get state() { return S; },
        get data() { return G; },
        get saves() { return saves; },
        get progress() { return progress; },
        get settings() { return settings; },
        audio: { current: function () { return audio.current(); }, play: function (id, o) { audio.play(id, o); }, stop: function () { audio.stop(); } },
        advance: advance,
        choose: chooseOption,
        startChapter: startChapter,
        goTitle: goTitle,
        openOverlay: openOverlay,
        closeOverlay: closeOverlay,
        dev: {
          startAt: function (chapterId) { startChapter(chapterId); },
          ending: function (id) { startDevEnding(id); },
          unlockAll: unlockAllEndings,
          reset: function () { try { [KEYS.saves, KEYS.progress, KEYS.settings, KEYS.practice].forEach(function (k) { window.localStorage.removeItem(k); }); } catch (e) {} location.reload(); },
          setVars: function (obj) { if (S && S.vars) Object.assign(S.vars, obj); },
          snapshot: function () { return buildSnapshot(); },
          auto: function () { return saves.auto; },
          autoSave: function () { return autoSaveNow(); },
          mode: function () { return S ? S.mode : null; }
        }
      };

      // dev URL params: ?dev=1&ending=W-P4 | ?dev=1&chapter=ch11 | ?dev=1&unlock=all
      try {
        var q = new URLSearchParams(location.search);
        if (q.get('dev') === '1') {
          if (q.get('unlock') === 'all') unlockAllEndings();
          var endId = q.get('ending');
          var chId = q.get('chapter');
          if (endId) startDevEnding(endId);
          else if (chId && G.chapterById[chId]) startChapter(chId);
        }
      } catch (e) {}
    } catch (err) {
      console.error(err);
      var loading = $('#loading-screen');
      if (loading) {
        loading.classList.remove('hidden');
        loading.innerHTML = '<div class="loading-mark">旧名字</div><div class="loading-text">游戏数据没有加载成功。请确认 data/story.rt 与 data/bundle.js 与 index.html 在同一目录下，然后刷新页面。</div>';
      }
    }
  }

  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', boot);
  else boot();
})();
