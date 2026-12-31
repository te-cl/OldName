/* OldName procedural backgrounds.
 * Procedural scenes drawn with Canvas gradients and simple shapes. No external
 * images, no network. Design space is 960x540, cover-scaled to the viewport.
 */
(function () {
  'use strict';
  var W = 960, H = 540;
  var canvas, ctx, cssW = 0, cssH = 0, dpr = 1, current = 'BG00', isTitle = false;
  var RAINY = { BG05: 1, BG08: 1, BG16: 1, BG28: 1, BG29: 1, BG11: 1, BG31: 1, BG32: 1, BG33: 1, BG34: 1, BG35: 1 };
  var TITLE_BG = 'BG28';

  // palette + kind per background
  var SCENES = {
    BG00: { kind: 'black' },
    BG01: { kind: 'classroom', sky: ['#2a2118', '#6f5a41', '#d8b076'], accent: '#f0c67e', night: false },
    BG02: { kind: 'redlist', sky: ['#39434a', '#77817f', '#c9b98f'] },
    BG03: { kind: 'stage', sky: ['#120e14', '#2a1a22', '#5c2f2c'], accent: '#f2c05a', banner: '#8E1F24' },
    BG04: { kind: 'stall', sky: ['#2a1c18', '#a35a35', '#f2b36a'] },
    BG05: { kind: 'funeral', sky: ['#0c1118', '#1c2a35', '#3c4b56'] },
    BG06: { kind: 'printshop', sky: ['#1e150e', '#4a3220', '#a8743c'] },
    BG07: { kind: 'home', sky: ['#221a15', '#5c4330', '#c58a52'], night: false },
    BG08: { kind: 'home', sky: ['#090e18', '#162238', '#3a4f6b'], night: true },
    BG09: { kind: 'home', sky: ['#20262a', '#5d6b6b', '#c8c1a4'], night: false, morning: true },
    BG10: { kind: 'factory', sky: ['#0b1518', '#16343a', '#2d5c5c'] },
    BG11: { kind: 'bus', sky: ['#080d14', '#152430', '#2d4450'] },
    BG12: { kind: 'glass', sky: ['#0b1522', '#1b3350', '#4f7396'], table: true },
    BG13: { kind: 'elevator', sky: ['#0a1420', '#1c3a5a', '#5a86ad'] },
    BG14: { kind: 'dining', sky: ['#3a3328', '#9a8a6a', '#ead8b4'] },
    BG15: { kind: 'stage', sky: ['#1a0f2a', '#3a2050', '#7a3a70'], accent: '#ffc45c', banner: '#D9A441', faces: true },
    BG16: { kind: 'gate', sky: ['#161d22', '#34434a', '#6b7777'], banner: '#8E1F24' },
    BG17: { kind: 'canteen', sky: ['#1d221a', '#4a4c34', '#b7a06a'] },
    BG18: { kind: 'control', sky: ['#080d16', '#101c2e', '#243a56'] },
    BG19: { kind: 'clockhall', sky: ['#15110d', '#352b20', '#7a6648'] },
    BG20: { kind: 'square', sky: ['#070b14', '#101a2d', '#243350'] },
    BG21: { kind: 'sewer', sky: ['#0a0d0c', '#1c2420', '#394238'] },
    BG22: { kind: 'hospital', sky: ['#1a2222', '#526461', '#c2ccc2'] },
    BG23: { kind: 'election', sky: ['#080d18', '#111f36', '#263f5f'] },
    BG24: { kind: 'classroom', sky: ['#18130f', '#3b2c20', '#8a6538'], accent: '#f2c272', night: true, lamp: true },
    BG25: { kind: 'bookshop', sky: ['#1b130d', '#46301f', '#9c6f3f'] },
    BG26: { kind: 'watchshop', sky: ['#1c130b', '#4a311c', '#b07c40'] },
    BG27: { kind: 'schoolgate', sky: ['#243024', '#5c6b46', '#d6b574'] },
    BG28: { kind: 'citynight', sky: ['#060a14', '#0f1b30', '#243b58'] },
    BG29: { kind: 'port', sky: ['#070b12', '#14202c', '#2e4052'] },
    BG30: { kind: 'rooftop', sky: ['#0a0a1c', '#1c1c44', '#453868'] }
    ,
    BG31: { kind: 'station', sky: ['#070b13', '#122033', '#2a3d52'] },
    BG32: { kind: 'freight', sky: ['#080706', '#161310', '#2a2118'] },
    BG33: { kind: 'sea', sky: ['#040912', '#0d1c2c', '#21384c'] },
    BG34: { kind: 'bloodstation', sky: ['#070b13', '#122033', '#2a3d52'] },
    BG35: { kind: 'oldmirror', sky: ['#141c28', '#2a3442', '#3a4654'] }
  };

  function rng(seed) {
    var s = (seed >>> 0) || 1;
    return function () {
      s ^= s << 13; s >>>= 0; s ^= s >> 17; s ^= s << 5; s >>>= 0;
      return s / 4294967296;
    };
  }
  function hex(str, a) {
    str = str.replace('#', '');
    if (str.length === 3) str = str[0] + str[0] + str[1] + str[1] + str[2] + str[2];
    var n = parseInt(str, 16);
    return 'rgba(' + ((n >> 16) & 255) + ',' + ((n >> 8) & 255) + ',' + (n & 255) + ',' + (a == null ? 1 : a) + ')';
  }
  function vgrad(g, stops, y0, y1) {
    y0 = y0 == null ? 0 : y0; y1 = y1 == null ? H : y1;
    var gr = g.createLinearGradient(0, y0, 0, y1);
    var n = stops.length;
    for (var i = 0; i < n; i++) gr.addColorStop(i / (n - 1), stops[i]);
    g.fillStyle = gr; g.fillRect(0, 0, W, H);
  }
  function glow(g, x, y, r, color, a) {
    var gr = g.createRadialGradient(x, y, 0, x, y, r);
    gr.addColorStop(0, hex(color, a == null ? 0.55 : a));
    gr.addColorStop(1, hex(color, 0));
    g.fillStyle = gr; g.fillRect(x - r, y - r, r * 2, r * 2);
  }
  function rect(g, x, y, w, h, color) { g.fillStyle = color; g.fillRect(x, y, w, h); }
  function rrect(g, x, y, w, h, r, color) {
    g.fillStyle = color; g.beginPath();
    g.moveTo(x + r, y); g.arcTo(x + w, y, x + w, y + h, r); g.arcTo(x + w, y + h, x, y + h, r);
    g.arcTo(x, y + h, x, y, r); g.arcTo(x, y, x + w, y, r); g.closePath(); g.fill();
  }
  function poly(g, pts, color) {
    g.fillStyle = color; g.beginPath(); g.moveTo(pts[0][0], pts[0][1]);
    for (var i = 1; i < pts.length; i++) g.lineTo(pts[i][0], pts[i][1]);
    g.closePath(); g.fill();
  }
  function line(g, x1, y1, x2, y2, color, w) {
    g.strokeStyle = color; g.lineWidth = w || 1; g.beginPath(); g.moveTo(x1, y1); g.lineTo(x2, y2); g.stroke();
  }
  function circle(g, x, y, r, color, stroke) {
    g.beginPath(); g.arc(x, y, r, 0, Math.PI * 2);
    if (stroke) { g.strokeStyle = color; g.lineWidth = stroke; g.stroke(); } else { g.fillStyle = color; g.fill(); }
  }
  function skyline(g, base, seed, color, minH, maxH, win, winAlpha) {
    var r = rng(seed);
    var x = -20;
    while (x < W + 20) {
      var w = 26 + r() * 54;
      var h = minH + r() * (maxH - minH);
      rect(g, x, base - h, w, h, color);
      if (win && r() > 0.25) {
        for (var wy = base - h + 9; wy < base - 8; wy += 13) {
          for (var wx = x + 5; wx < x + w - 6; wx += 9) {
            if (r() < 0.32) rect(g, wx, wy, 4, 5, hex(win, winAlpha == null ? 0.6 : winAlpha));
          }
        }
      }
      x += w + 2 + r() * 8;
    }
  }
  function rain(g, seed, n, alpha, slant) {
    var r = rng(seed);
    g.save(); g.strokeStyle = 'rgba(200,220,235,' + (alpha == null ? 0.16 : alpha) + ')'; g.lineWidth = 1;
    for (var i = 0; i < n; i++) {
      var x = r() * (W + 120) - 60, y = r() * H;
      var len = 14 + r() * 30;
      g.beginPath(); g.moveTo(x, y); g.lineTo(x - (slant || 6) - r() * 5, y + len); g.stroke();
    }
    g.restore();
  }
  function crowd(g, base, seed, color, alpha) {
    var r = rng(seed);
    for (var x = -10; x < W + 20; x += 22 + r() * 24) {
      var hh = 34 + r() * 26;
      g.fillStyle = hex(color, alpha == null ? 0.85 : alpha);
      g.beginPath(); g.arc(x, base - hh, 11 + r() * 4, 0, Math.PI * 2); g.fill();
      rrect(g, x - 15, base - hh + 12, 30 + r() * 8, hh, 12, hex(color, alpha == null ? 0.85 : alpha));
    }
  }
  function vox(g, x, y, w, h, color) { rect(g, x, y, w, h, hex(color, 0.74)); rect(g, x + 2, y + 2, w - 4, h - 4, hex(color, 0.32)); }
  function vignette(g) {
    var gr = g.createRadialGradient(W / 2, H * 0.46, H * 0.25, W / 2, H * 0.5, W * 0.72);
    gr.addColorStop(0, 'rgba(0,0,0,0)'); gr.addColorStop(0.72, 'rgba(0,0,0,0.18)'); gr.addColorStop(1, 'rgba(0,0,0,0.66)');
    g.fillStyle = gr; g.fillRect(0, 0, W, H);
  }

  // ---- scene motifs -------------------------------------------------------
  var KINDS = {
    black: function (g) { rect(g, 0, 0, W, H, '#040506'); },

    classroom: function (g, s) {
      var r = rng(11);
      vgrad(g, s.sky, 0, H);
      // back wall panels
      rect(g, 0, 70, W, 330, s.night ? 'rgba(22,18,14,0.45)' : 'rgba(255,236,200,0.10)');
      // windows right
      for (var i = 0; i < 3; i++) {
        var x = 620 + i * 108;
        rect(g, x, 92, 92, 210, s.night ? '#0b1420' : '#f4dfae');
        rect(g, x + 6, 98, 80, 198, s.night ? '#13243a' : '#fbe9be');
        rect(g, x + 44, 98, 4, 198, 'rgba(60,44,28,0.55)');
        rect(g, x + 6, 190, 80, 4, 'rgba(60,44,28,0.55)');
      }
      // light shafts
      if (!s.night) { poly(g, [[620, 100], [930, 100], [640, 480], [280, 480]], 'rgba(255,236,190,0.10)'); }
      // blackboard left
      rrect(g, 40, 118, 420, 190, 6, '#202b25');
      rrect(g, 48, 126, 404, 174, 4, '#2c3b31');
      g.fillStyle = 'rgba(238,236,220,0.74)'; g.font = '22px "KaiTi","STKaiti","Noto Serif CJK SC",serif';
      g.fillText('消防安全教育', 78, 176);
      g.font = '17px "KaiTi","STKaiti","Noto Serif CJK SC",serif'; g.fillStyle = 'rgba(238,236,220,0.52)';
      g.fillText('英语周测 下第八节课交', 252, 236);
      g.strokeStyle = 'rgba(238,236,220,0.38)'; g.lineWidth = 2;
      for (var k = 0; k < 4; k++) { g.beginPath(); g.moveTo(80, 206 + k * 17); g.lineTo(180 + r() * 110, 206 + k * 17); g.stroke(); }
      // multimedia screen center-right
      rrect(g, 486, 128, 112, 98, 4, '#0c0f10');
      rrect(g, 492, 134, 100, 84, 2, '#c8c1a0');
      poly(g, [[500, 214], [536, 150], [572, 196], [584, 178], [590, 214]], '#8a6a3e');
      circle(g, 566, 154, 8, '#e8a25a');
      // clock
      circle(g, 500, 94, 15, 'rgba(20,20,18,0.75)'); circle(g, 500, 94, 15, 'rgba(238,230,205,0.4)', 2);
      line(g, 500, 94, 500, 84, 'rgba(238,230,205,0.8)', 2); line(g, 500, 94, 507, 97, 'rgba(238,230,205,0.8)', 2);
      // fan
      g.save(); g.translate(430, 58); g.strokeStyle = 'rgba(30,26,20,0.72)'; g.lineWidth = 3;
      g.beginPath(); g.moveTo(0, -40); g.lineTo(0, 0); g.stroke();
      for (var f = 0; f < 3; f++) { g.rotate(Math.PI * 2 / 3); g.beginPath(); g.ellipse(30, 0, 30, 7, 0.25, 0, Math.PI * 2); g.fillStyle = 'rgba(40,34,26,0.66)'; g.fill(); }
      g.restore();
      // desks
      for (var row = 0; row < 3; row++) {
        var y = 390 + row * 52;
        for (var dx = -40; dx < W + 40; dx += 150) {
          var off = row % 2 ? 70 : 0;
          g.fillStyle = 'rgba(32,23,15,' + (0.5 + row * 0.14) + ')';
          g.beginPath(); g.moveTo(dx + off, y); g.lineTo(dx + off + 120, y); g.lineTo(dx + off + 138, y + 24); g.lineTo(dx + off - 16, y + 24); g.closePath(); g.fill();
          rect(g, dx + off + 4, y + 24, 6, 32, 'rgba(24,17,11,0.8)'); rect(g, dx + off + 108, y + 24, 6, 32, 'rgba(24,17,11,0.8)');
        }
      }
      // chalk dust
      for (var d = 0; d < 40; d++) circle(g, r() * W, 80 + r() * 280, 1 + r() * 1.6, 'rgba(250,236,205,' + (0.06 + r() * 0.2) + ')');
      if (s.lamp) { glow(g, 160, 86, 240, '#ffcf82', 0.32); rect(g, 154, 40, 12, 60, 'rgba(20,15,10,0.8)'); poly(g, [[130, 100], [190, 100], [214, 128], [106, 128]], '#e8b264'); }
      glow(g, 820, 220, 300, s.night ? '#3f6a9a' : '#ffe0a0', s.night ? 0.2 : 0.3);
      vignette(g);
    },

    redlist: function (g, s) {
      vgrad(g, s.sky, 0, H);
      rect(g, 0, 0, W, 360, 'rgba(244,236,214,0.18)');
      // corridor arches
      for (var i = 0; i < 4; i++) {
        rrect(g, 40 + i * 235, 40, 150, 300, 70, 'rgba(30,36,38,0.34)');
        rrect(g, 70 + i * 235, 80, 90, 250, 44, 'rgba(214,208,180,0.16)');
      }
      // red list papers
      var r = rng(4);
      for (var p = 0; p < 5; p++) {
        var x = 120 + p * 150, y = 130 + (p % 2) * 16;
        rect(g, x, y, 108, 172, '#9b2a26'); rect(g, x + 5, y + 5, 98, 162, '#b63a33');
        rect(g, x + 12, y + 16, 84, 10, 'rgba(250,232,210,0.85)');
        for (var l = 0; l < 9; l++) rect(g, x + 14, y + 42 + l * 12, 50 + r() * 34, 4, 'rgba(250,232,210,' + (0.34 + r() * 0.4) + ')');
        rect(g, x + 80, y + 36, 8, 8, 'rgba(250,232,210,0.5)');
      }
      // water stain
      glow(g, 500, 300, 150, '#3a5a6c', 0.25);
      // floor
      rect(g, 0, 430, W, 110, 'rgba(24,28,28,0.7)');
      for (var t = 0; t < 5; t++) line(g, 0, 446 + t * 18, W, 446 + t * 18, 'rgba(230,220,190,0.08)', 2);
      // wutong leaves outside hint
      for (var lf = 0; lf < 22; lf++) circle(g, 40 + r() * 900, 20 + r() * 80, 5 + r() * 9, 'rgba(120,140,78,0.2)');
      vignette(g);
    },

    stage: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // spotlights
      for (var i = 0; i < 5; i++) {
        var x = 130 + i * 180;
        poly(g, [[x, 0], [x + 38, 0], [x + 170, 460], [x - 120, 460]], hex(s.accent, 0.10));
        glow(g, x + 14, 10, 90, s.accent, 0.5);
      }
      // stage floor
      poly(g, [[80, 420], [880, 420], [960, 500], [0, 500]], 'rgba(18,14,16,0.82)');
      rect(g, 0, 500, W, 40, 'rgba(6,5,8,0.9)');
      // banner
      rrect(g, 240, 56, 480, 62, 4, s.banner);
      g.fillStyle = 'rgba(250,230,190,0.9)'; g.font = '26px "Noto Serif CJK SC","SimSun",serif'; g.textAlign = 'center';
      g.fillText(s.faces ? '财富觉醒 第九期' : '德育主题讲座', 480, 96);
      g.textAlign = 'left';
      if (s.faces) {
        // smiling face wall
        var r = rng(15);
        for (var fx = 0; fx < 9; fx++) for (var fy = 0; fy < 4; fy++) {
          var xx = 180 + fx * 74, yy = 150 + fy * 58;
          circle(g, xx, yy, 19, 'rgba(250,220,160,0.28)');
          g.strokeStyle = 'rgba(60,40,30,0.6)'; g.lineWidth = 3;
          g.beginPath(); g.arc(xx, yy + 5, 9, 0.12 * Math.PI, 0.88 * Math.PI); g.stroke();
          circle(g, xx - 6, yy - 4, 2, 'rgba(60,40,30,0.7)'); circle(g, xx + 6, yy - 4, 2, 'rgba(60,40,30,0.7)');
        }
        glow(g, 480, 330, 260, '#ffcf6a', 0.22);
      } else {
        rrect(g, 380, 150, 200, 120, 6, '#0c0d12'); rrect(g, 388, 158, 184, 104, 4, '#334554');
        g.fillStyle = 'rgba(250,240,220,0.8)'; g.font = '20px "Noto Serif CJK SC",serif'; g.fillText('认真听讲', 436, 214);
        rrect(g, 402, 290, 156, 88, 3, '#3a2b20'); // lectern
        circle(g, 480, 262, 21, 'rgba(240,210,170,0.75)');
        rrect(g, 448, 280, 64, 60, 10, 'rgba(40,46,60,0.9)');
      }
      // audience silhouettes
      crowd(g, 540, 9, '#07070a', 0.9);
      vignette(g);
    },

    stall: function (g, s) {
      vgrad(g, s.sky, 0, H);
      glow(g, 200, 150, 320, '#ffb25e', 0.5);
      // awning
      poly(g, [[80, 80], [760, 80], [820, 150], [20, 150]], '#8f2c26');
      for (var i = 0; i < 10; i++) poly(g, [[80 + i * 68, 80], [114 + i * 68, 80], [124 + i * 68, 150], [56 + i * 68, 150]], 'rgba(240,220,190,0.32)');
      // stall body
      rect(g, 70, 150, 720, 250, 'rgba(44,28,18,0.88)');
      rect(g, 100, 170, 300, 150, 'rgba(255,190,110,0.28)');
      // steamers
      for (var k = 0; k < 3; k++) {
        var y = 250 + k * 42;
        rrect(g, 140, y, 190, 32, 6, 'rgba(220,200,160,0.85)');
        rrect(g, 146, y + 3, 178, 7, 3, 'rgba(255,240,210,0.8)');
        for (var st = 0; st < 6; st++) { var sx = 150 + st * 30; g.strokeStyle = 'rgba(255,240,220,' + (0.12 + (st % 2) * 0.08) + ')'; g.lineWidth = 1.6; g.beginPath(); g.moveTo(sx, y - 6); g.bezierCurveTo(sx - 12, y - 28, sx + 14, y - 42, sx - 4, y - 66); g.stroke(); }
      }
      // oil pot
      rrect(g, 400, 300, 140, 60, 10, 'rgba(28,20,14,0.9)'); circle(g, 470, 300, 70, 'rgba(70,48,30,0.8)'); circle(g, 470, 300, 58, '#d8a04e');
      for (var f = 0; f < 7; f++) circle(g, 430 + f * 14, 290 + (f % 3) * 8, 8 + (f % 2) * 4, 'rgba(255,220,150,0.7)');
      // table & stools
      rect(g, 0, 420, W, 120, 'rgba(30,20,14,0.9)');
      rrect(g, 540, 372, 280, 20, 6, 'rgba(180,130,80,0.7)');
      for (var st2 = 0; st2 < 3; st2++) { rect(g, 560 + st2 * 90, 392, 8, 50, 'rgba(60,40,26,0.9)'); rrect(g, 546 + st2 * 90, 440, 40, 10, 4, 'rgba(180,120,70,0.8)'); }
      // sign
      rect(g, 520, 190, 170, 86, 'rgba(30,20,14,0.9)'); g.fillStyle = '#f3d9a2'; g.font = '30px "KaiTi","STKaiti",serif'; g.fillText('夏记早点', 550, 246);
      glow(g, 760, 200, 160, '#ffd28a', 0.28);
      vignette(g);
    },

    funeral: function (g, s) {
      vgrad(g, s.sky, 0, H);
      rain(g, 5, 190, 0.2, 8);
      // white cloth
      poly(g, [[0, 40], [280, 70], [300, 390], [0, 420]], 'rgba(220,222,220,0.78)');
      poly(g, [[960, 40], [700, 70], [680, 390], [960, 420]], 'rgba(220,222,220,0.66)');
      for (var i = 0; i < 6; i++) line(g, 40 + i * 40, 80, 46 + i * 40, 380, 'rgba(120,130,136,0.24)', 2);
      // altar table
      rect(g, 290, 330, 380, 26, 'rgba(48,34,24,0.94)'); rect(g, 310, 356, 18, 90, 'rgba(36,26,18,0.95)'); rect(g, 632, 356, 18, 90, 'rgba(36,26,18,0.95)');
      // portrait frame
      rrect(g, 438, 150, 84, 110, 4, 'rgba(22,22,24,0.95)'); rrect(g, 444, 156, 72, 98, 2, '#6b6a64');
      circle(g, 480, 194, 18, 'rgba(190,180,160,0.8)'); rrect(g, 456, 214, 48, 36, 8, 'rgba(190,180,160,0.7)');
      // bowls & candles
      circle(g, 340, 328, 18, 'rgba(230,226,214,0.8)'); circle(g, 340, 322, 11, 'rgba(80,70,56,0.75)');
      circle(g, 610, 328, 18, 'rgba(230,226,214,0.8)'); circle(g, 610, 322, 11, 'rgba(80,70,56,0.75)');
      glow(g, 388, 300, 55, '#ffbb66', 0.8); rect(g, 385, 300, 6, 32, 'rgba(240,230,210,0.8)');
      glow(g, 566, 300, 55, '#ffbb66', 0.8); rect(g, 563, 300, 6, 32, 'rgba(240,230,210,0.8)');
      // floor
      rect(g, 0, 452, W, 88, 'rgba(8,10,14,0.82)');
      glow(g, 480, 310, 260, '#c8d0d8', 0.12);
      vignette(g);
    },

    printshop: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // wall shelves of type cases
      var r = rng(22);
      for (var row = 0; row < 4; row++) {
        var y = 70 + row * 96;
        rect(g, 40, y, 610, 82, 'rgba(40,26,14,0.88)');
        for (var col = 0; col < 12; col++) {
          for (var rr = 0; rr < 2; rr++) {
            var x = 52 + col * 49, yy = y + 8 + rr * 36;
            rect(g, x, yy, 41, 30, 'rgba(96,64,34,0.8)'); rect(g, x + 3, yy + 3, 35, 24, 'rgba(32,20,10,0.85)');
            for (var gx = 0; gx < 4; gx++) for (var gy = 0; gy < 2; gy++) rect(g, x + 6 + gx * 8, yy + 6 + gy * 9, 5, 6, 'rgba(214,186,130,' + (0.25 + r() * 0.45) + ')');
          }
        }
      }
      // counter
      rect(g, 0, 400, W, 140, 'rgba(26,17,10,0.94)'); rect(g, 0, 400, W, 8, 'rgba(150,104,54,0.6)');
      rrect(g, 650, 220, 260, 170, 6, 'rgba(36,24,14,0.96)'); rrect(g, 666, 236, 228, 90, 4, 'rgba(70,50,30,0.9)');
      for (var tt = 0; tt < 8; tt++) rect(g, 676 + tt * 26, 246, 20, 26, 'rgba(220,190,130,0.4)');
      // desk lamp
      g.save(); g.translate(700, 390); rect(g, -4, -90, 8, 90, 'rgba(20,14,10,0.9)'); poly(g, [[0, -92], [78, -56], [60, -22], [0, -46]], 'rgba(210,170,90,0.85)'); g.restore();
      glow(g, 760, 330, 190, '#ffcf82', 0.55);
      // mirror on wall
      rrect(g, 824, 112, 92, 140, 6, 'rgba(40,28,16,0.95)'); rrect(g, 834, 122, 72, 120, 3, 'rgba(170,190,198,0.34)');
      poly(g, [[838, 238], [880, 142], [902, 180], [866, 238]], 'rgba(220,230,230,0.14)');
      // papers on counter
      for (var p = 0; p < 5; p++) rect(g, 90 + p * 46, 420 + (p % 2) * 8, 70, 44, 'rgba(226,210,174,0.55)');
      glow(g, 160, 160, 240, '#ffb869', 0.2);
      vignette(g);
    },

    home: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // window
      var wx = 540, wy = 84, ww = 310, wh = 240;
      rrect(g, wx - 12, wy - 12, ww + 24, wh + 24, 4, 'rgba(18,14,12,0.9)');
      var sky = g.createLinearGradient(0, wy, 0, wy + wh);
      if (s.night) { sky.addColorStop(0, '#0c1424'); sky.addColorStop(1, '#1c3048'); } else if (s.morning) { sky.addColorStop(0, '#a9bcc4'); sky.addColorStop(1, '#e8dfc0'); } else { sky.addColorStop(0, '#3a2c20'); sky.addColorStop(1, '#c2804a'); }
      g.fillStyle = sky; g.fillRect(wx, wy, ww, wh);
      if (s.night) { skyline(g, wy + wh - 26, 21, '#0a1420', 24, 100, '#ffd58a', 0.6); rain(g, 8, 60, 0.24, 5); } else if (s.morning) { skyline(g, wy + wh - 26, 21, '#7a827a', 20, 80, '#f8e5b0', 0.4); } else { skyline(g, wy + wh - 26, 21, '#493522', 20, 86, '#ffd58a', 0.6); }
      rect(g, wx + ww / 2 - 4, wy, 8, wh, 'rgba(18,14,12,0.9)'); rect(g, wx, wy + wh / 2 - 4, ww, 8, 'rgba(18,14,12,0.9)');
      // curtains
      for (var c = 0; c < 2; c++) { var cx = c ? wx + ww - 46 : wx; for (var f = 0; f < 4; f++) { g.fillStyle = 'rgba(56,40,30,0.78)'; g.beginPath(); g.moveTo(cx + f * 12, wy - 14); g.quadraticCurveTo(cx + f * 12 + 6, wy + wh / 2, cx + f * 12 - 8, wy + wh + 18); g.lineTo(cx + f * 12 + 4, wy + wh + 18); g.quadraticCurveTo(cx + f * 12 + 16, wy + wh / 2, cx + f * 12 + 10, wy - 14); g.fill(); } }
      // desk + lamp + mirror
      rect(g, 60, 380, 360, 18, 'rgba(34,24,18,0.94)'); rect(g, 80, 398, 14, 100, 'rgba(28,20,14,0.94)'); rect(g, 386, 398, 14, 100, 'rgba(28,20,14,0.94)');
      rrect(g, 90, 300, 88, 124, 4, 'rgba(26,20,16,0.94)'); rrect(g, 98, 308, 72, 120, 2, s.night ? 'rgba(96,116,136,0.34)' : 'rgba(170,170,160,0.34)');
      poly(g, [[100, 420], [148, 324], [168, 360], [130, 420]], 'rgba(230,236,236,0.12)');
      // bed / books
      rect(g, 60, 446, 380, 60, 'rgba(30,24,20,0.9)');
      rrect(g, 250, 350, 120, 28, 3, 'rgba(210,200,176,0.7)'); rrect(g, 266, 336, 120, 20, 3, 'rgba(240,232,214,0.7)');
      // lamp
      g.save(); g.translate(170, 372); rect(g, -3, -66, 6, 66, 'rgba(18,14,10,0.9)'); poly(g, [[0, -68], [52, -44], [40, -16], [0, -36]], s.night ? 'rgba(255,214,140,0.9)' : 'rgba(200,170,110,0.8)'); g.restore();
      glow(g, 210, 330, 200, s.night ? '#ffd28a' : '#ffdca0', s.night ? 0.5 : 0.3);
      if (s.night) rain(g, 6, 130, 0.12, 6);
      // wall poster
      rrect(g, 420, 120, 80, 108, 2, 'rgba(214,202,176,0.16)');
      for (var l = 0; l < 5; l++) rect(g, 430, 138 + l * 14, 56, 4, 'rgba(230,222,198,0.25)');
      vignette(g);
    },

    factory: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // trusses
      for (var i = 0; i < 7; i++) { line(g, 0, 50 + i * 22, W, 50 + i * 22, 'rgba(160,190,190,0.08)', 2); }
      for (var b = 0; b < 5; b++) { poly(g, [[b * 220, 40], [b * 220 + 110, 90], [b * 220 + 220, 40]], 'rgba(10,16,18,0.5)'); }
      // machines
      for (var m = 0; m < 4; m++) {
        var x = 50 + m * 235;
        rrect(g, x, 180, 160, 210, 8, 'rgba(18,32,36,0.95)'); rrect(g, x + 10, 194, 140, 60, 4, 'rgba(36,64,68,0.9)');
        for (var l = 0; l < 3; l++) circle(g, x + 30 + l * 36, 224, 5, l === 1 ? '#66d89a' : 'rgba(120,160,160,0.4)');
        rect(g, x + 22, 276, 116, 86, 'rgba(8,14,16,0.9)');
        circle(g, x + 80, 318, 30, 'rgba(90,120,120,0.35)', 3); circle(g, x + 80, 318, 12, 'rgba(160,190,190,0.4)');
        // mechanical arm
        g.strokeStyle = 'rgba(140,170,170,0.5)'; g.lineWidth = 8; g.beginPath(); g.moveTo(x + 120, 180); g.lineTo(x + 150, 110); g.lineTo(x + 190, 140); g.stroke();
        circle(g, x + 150, 110, 8, 'rgba(200,220,220,0.6)');
      }
      // conveyor
      rect(g, 0, 392, W, 36, 'rgba(12,20,22,0.96)'); rect(g, 0, 392, W, 5, 'rgba(120,160,160,0.4)');
      for (var c = 0; c < 18; c++) circle(g, 20 + c * 56, 410, 8, 'rgba(60,86,90,0.9)');
      for (var d = 0; d < 12; d++) rrect(g, 20 + d * 82, 366, 44, 26, 3, 'rgba(160,130,76,0.7)');
      // green indicator lights
      for (var gl = 0; gl < 8; gl++) glow(g, 100 + gl * 110, 140, 34, '#5fd89a', 0.34);
      rect(g, 0, 440, W, 100, 'rgba(5,9,10,0.86)');
      vignette(g);
    },

    bus: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // windows
      for (var i = 0; i < 4; i++) {
        var x = 50 + i * 224;
        rrect(g, x, 90, 190, 220, 26, 'rgba(8,12,18,0.94)');
        var gr = g.createLinearGradient(x, 90, x, 310); gr.addColorStop(0, '#0d1c2e'); gr.addColorStop(1, '#253a4a');
        g.fillStyle = gr; rrect(g, x + 8, 98, 174, 204, 20, gr);
        for (var sxp = 0; sxp < 6; sxp++) { var lx = x + 16 + sxp * 28; rect(g, lx, 140 + (sxp % 2) * 20, 4, 120, 'rgba(255,200,120,0.16)'); glow(g, lx, 170 + (sxp % 3) * 30, 26, sxp % 2 ? '#ffd28a' : '#7fd0e0', 0.42); }
        rain(g, 31 + i, 25, 0.16, 3);
        // faint passenger reflection
        circle(g, x + 128, 210, 20, 'rgba(200,214,220,0.08)'); rrect(g, x + 100, 232, 56, 70, 20, 'rgba(200,214,220,0.07)');
      }
      // handrails
      line(g, 30, 60, 930, 60, 'rgba(180,190,190,0.4)', 4);
      for (var h = 0; h < 8; h++) { line(g, 70 + h * 112, 60, 70 + h * 112, 120, 'rgba(180,190,190,0.34)', 3); circle(g, 70 + h * 112, 128, 19, 'rgba(180,190,190,0.16)', 4); }
      // seats
      for (var st = 0; st < 6; st++) { rrect(g, 30 + st * 158, 346, 120, 110, 18, 'rgba(16,26,34,0.96)'); rrect(g, 42 + st * 158, 354, 96, 40, 12, 'rgba(42,60,72,0.7)'); }
      rect(g, 0, 470, W, 70, 'rgba(5,8,12,0.94)');
      glow(g, 480, 40, 300, '#9ac8e8', 0.18);
      vignette(g);
    },

    glass: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // floor-to-ceiling windows
      for (var i = 0; i < 4; i++) { var x = 40 + i * 236; rect(g, x, 30, 210, 330, 'rgba(120,160,200,0.10)'); line(g, x, 30, x, 360, 'rgba(190,210,230,0.22)', 3); }
      skyline(g, 360, 33, 'rgba(8,18,32,0.75)', 60, 230, '#cfe4ff', 0.3);
      line(g, 40, 96, 940, 96, 'rgba(190,210,230,0.16)', 2);
      // long table
      poly(g, [[120, 400], [840, 400], [960, 520], [0, 520]], 'rgba(12,20,30,0.94)');
      poly(g, [[150, 396], [810, 396], [870, 448], [90, 448]], 'rgba(60,86,112,0.55)');
      // screens and chairs
      for (var c = 0; c < 5; c++) { rrect(g, 160 + c * 150, 360, 70, 54, 8, 'rgba(10,18,28,0.96)'); rrect(g, 166 + c * 150, 366, 58, 40, 4, 'rgba(100,160,200,0.36)'); }
      // reflections
      for (var rf = 0; rf < 3; rf++) glow(g, 760 + rf * 50, 150, 160, '#9ad0ff', 0.2);
      vignette(g);
    },

    elevator: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // city seen through glass, far below
      skyline(g, 420, 41, 'rgba(6,12,24,0.8)', 30, 140, '#cfe4ff', 0.34);
      // glass panels
      for (var i = 0; i < 6; i++) { line(g, 100 + i * 152, 0, 100 + i * 152, H, 'rgba(180,215,240,0.20)', 4); }
      for (var j = 0; j < 3; j++) line(g, 0, 100 + j * 150, W, 100 + j * 150, 'rgba(180,215,240,0.10)', 2);
      // reflections
      for (var k = 0; k < 4; k++) poly(g, [[160 + k * 200, 0], [260 + k * 200, 0], [100 + k * 200, 540], [0 + k * 200, 540]], 'rgba(190,220,250,0.05)');
      poly(g, [[110, 40], [210, 40], [180, 500], [60, 500]], 'rgba(210,230,250,0.10)');
      // floor indicator
      rect(g, 780, 34, 120, 40, 'rgba(6,12,20,0.9)'); g.fillStyle = 'rgba(180,230,255,0.8)'; g.font = '22px monospace'; g.fillText('▲ 88', 800, 62);
      glow(g, 480, 420, 360, '#3a6a9a', 0.2);
      vignette(g);
    },

    dining: function (g, s) {
      vgrad(g, s.sky, 0, H);
      rect(g, 0, 60, W, 280, 'rgba(255,246,226,0.22)');
      // wall shelf / framed schedule
      rrect(g, 590, 100, 280, 190, 4, 'rgba(250,246,232,0.88)');
      g.fillStyle = 'rgba(80,70,54,0.86)'; g.font = '18px "Noto Serif CJK SC",serif'; g.fillText('教育规划', 620, 138);
      for (var i = 0; i < 6; i++) { rect(g, 620, 156 + i * 20, 220, 3, 'rgba(120,108,84,0.3)'); rect(g, 620, 156 + i * 20, 30 + (i * 37) % 160, 6, ['#c9a25e', '#6c8cff', '#b7a6d9', '#7fb6a0'][i % 4]); }
      // pendant lamps
      for (var l = 0; l < 3; l++) { var lx = 170 + l * 150; line(g, lx, 0, lx, 90, 'rgba(80,62,44,0.8)', 2); rrect(g, lx - 40, 90, 80, 26, 10, 'rgba(46,36,26,0.9)'); glow(g, lx, 130, 150, '#ffe3a8', 0.4); }
      // table
      rrect(g, 40, 380, 880, 34, 10, 'rgba(246,238,220,0.86)'); rrect(g, 40, 408, 880, 24, 6, 'rgba(170,148,110,0.8)');
      rect(g, 120, 432, 26, 108, 'rgba(60,48,34,0.9)'); rect(g, 820, 432, 26, 108, 'rgba(60,48,34,0.9)');
      // plates, glasses, vase
      for (var p = 0; p < 4; p++) { circle(g, 200 + p * 170, 382, 36, 'rgba(250,250,244,0.9)'); circle(g, 200 + p * 170, 382, 24, 'rgba(226,218,198,0.8)'); }
      for (var gl = 0; gl < 4; gl++) { rrect(g, 250 + gl * 170, 340, 16, 42, 4, 'rgba(210,230,236,0.5)'); }
      rrect(g, 480, 300, 26, 80, 6, 'rgba(150,170,160,0.8)'); circle(g, 493, 290, 16, 'rgba(240,160,170,0.8)'); circle(g, 485, 280, 10, 'rgba(250,200,200,0.7)');
      glow(g, 480, 250, 300, '#ffe6b0', 0.22);
      vignette(g);
    },

    gate: function (g, s) {
      vgrad(g, s.sky, 0, H);
      rain(g, 18, 200, 0.2, 7);
      // factory building behind
      rect(g, 80, 120, 800, 230, 'rgba(22,28,32,0.9)');
      for (var i = 0; i < 9; i++) { rrect(g, 110 + i * 86, 150, 60, 80, 4, 'rgba(94,116,120,0.34)'); }
      // gate posts & bars
      rect(g, 130, 250, 30, 230, 'rgba(10,14,16,0.96)'); rect(g, 800, 250, 30, 230, 'rgba(10,14,16,0.96)');
      for (var b = 0; b < 22; b++) line(g, 165 + b * 29, 260, 165 + b * 29, 450, 'rgba(16,22,24,0.9)', 5);
      line(g, 160, 260, 800, 260, 'rgba(16,22,24,0.95)', 8); line(g, 160, 450, 800, 450, 'rgba(16,22,24,0.95)', 8);
      // banner
      rrect(g, 230, 90, 500, 56, 4, s.banner); g.fillStyle = 'rgba(250,232,200,0.92)'; g.font = '25px "Noto Serif CJK SC",serif'; g.textAlign = 'center'; g.fillText('恒光机电 共克时艰', 480, 127); g.textAlign = 'left';
      // guard booth
      rrect(g, 850, 310, 100, 170, 4, 'rgba(16,22,26,0.96)'); rrect(g, 862, 326, 76, 60, 3, 'rgba(190,210,205,0.32)');
      // puddles
      rect(g, 0, 470, W, 70, 'rgba(8,12,14,0.9)'); for (var p = 0; p < 8; p++) { g.strokeStyle = 'rgba(160,190,200,0.12)'; g.beginPath(); g.ellipse(80 + p * 112, 492 + (p % 2) * 16, 44, 6, 0, 0, Math.PI * 2); g.stroke(); }
      glow(g, 500, 130, 260, '#9ab8c0', 0.14);
      vignette(g);
    },

    canteen: function (g, s) {
      vgrad(g, s.sky, 0, H);
      rect(g, 0, 60, W, 300, 'rgba(255,238,196,0.16)');
      // old posters
      rrect(g, 90, 100, 190, 130, 2, 'rgba(216,200,160,0.26)'); rrect(g, 100, 108, 170, 114, 2, 'rgba(200,70,50,0.28)');
      g.fillStyle = 'rgba(246,232,196,0.6)'; g.font = '20px "Noto Serif CJK SC",serif'; g.fillText('咱们工人有力量', 116, 168);
      rrect(g, 310, 110, 150, 100, 2, 'rgba(214,202,168,0.2)'); for (var l = 0; l < 4; l++) rect(g, 324, 130 + l * 18, 114, 4, 'rgba(240,230,200,0.34)');
      // windows left with steam
      rrect(g, 700, 80, 200, 180, 4, 'rgba(10,16,12,0.9)'); rrect(g, 710, 90, 180, 160, 2, 'rgba(214,214,170,0.42)');
      // hanging bulbs
      for (var b = 0; b < 4; b++) { line(g, 170 + b * 180, 0, 170 + b * 180, 60, 'rgba(20,18,12,0.8)', 2); circle(g, 170 + b * 180, 72, 10, 'rgba(255,226,160,0.95)'); glow(g, 170 + b * 180, 74, 130, '#ffda94', 0.4); }
      // long tables + benches
      for (var r = 0; r < 2; r++) {
        var y = 380 + r * 62;
        rrect(g, 20, y, 920, 20, 5, 'rgba(150,116,70,0.82)'); rect(g, 80, y + 20, 16, 50, 'rgba(40,30,18,0.9)'); rect(g, 860, y + 20, 16, 50, 'rgba(40,30,18,0.9)');
      }
      // enamel cups & bowls
      for (var c = 0; c < 7; c++) { rrect(g, 100 + c * 120, 350, 26, 32, 4, 'rgba(232,234,224,0.82)'); rrect(g, 100 + c * 120, 350, 26, 6, 2, 'rgba(180,60,50,0.72)'); circle(g, 150 + c * 120, 370, 22, 'rgba(236,234,220,0.78)'); }
      // steam
      for (var st = 0; st < 14; st++) { g.strokeStyle = 'rgba(255,244,220,' + (0.05 + (st % 3) * 0.03) + ')'; g.lineWidth = 2; g.beginPath(); g.moveTo(140 + st * 62, 340); g.bezierCurveTo(120 + st * 62, 300, 180 + st * 62, 280, 150 + st * 62, 230); g.stroke(); }
      vignette(g);
    },

    control: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // big screen wall
      rrect(g, 180, 60, 600, 240, 8, 'rgba(6,10,16,0.96)'); rrect(g, 192, 72, 576, 216, 5, '#0c1a2c');
      // ring chart / clock
      g.strokeStyle = 'rgba(120,180,230,0.6)'; g.lineWidth = 8; g.beginPath(); g.arc(480, 180, 76, 0, Math.PI * 2); g.stroke();
      for (var i = 0; i < 36; i++) { var a = i / 36 * Math.PI * 2; line(g, 480 + Math.cos(a) * 68, 180 + Math.sin(a) * 68, 480 + Math.cos(a) * 78, 180 + Math.sin(a) * 78, 'rgba(170,210,240,0.5)', 2); }
      g.fillStyle = 'rgba(150,200,230,0.85)'; g.font = '26px "Noto Serif CJK SC",serif'; g.textAlign = 'center'; g.fillText('静 默 钟', 480, 188); g.textAlign = 'left';
      // side monitors
      for (var m = 0; m < 4; m++) { var x = 30 + m * 120; if (m === 3) x = 820; rrect(g, x, 110 + (m % 2) * 34, 96, 68, 4, 'rgba(8,16,26,0.96)'); rrect(g, x + 6, 116 + (m % 2) * 34, 84, 44, 2, 'rgba(40,90,130,0.42)'); }
      for (var sm = 0; sm < 5; sm++) { rect(g, 60 + sm * 36, 180 + (sm % 2) * 34, 20, 3, 'rgba(130,210,240,0.5)'); rect(g, 840 + (sm % 2) * 30, 170 + sm * 22, 20, 3, 'rgba(130,210,240,0.5)'); }
      // console desk
      poly(g, [[0, 400], [W, 400], [W, 540], [0, 540]], 'rgba(4,8,12,0.96)'); rrect(g, 0, 392, W, 12, 2, 'rgba(60,110,150,0.4)');
      for (var k = 0; k < 14; k++) { rrect(g, 60 + k * 62, 356, 34, 10, 3, 'rgba(90,140,170,0.3)'); circle(g, 70 + k * 62, 338, 4, k % 4 === 0 ? '#e05a4a' : (k % 3 === 0 ? '#5fd89a' : 'rgba(120,160,180,0.5)')); }
      // red alarm lights
      for (var rl = 0; rl < 4; rl++) { glow(g, 100 + rl * 250, 30, 90, '#ff5a4a', 0.42); circle(g, 100 + rl * 250, 30, 7, '#ff7a64'); }
      glow(g, 480, 320, 300, '#ff5a4a', 0.12);
      vignette(g);
    },

    clockhall: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // bronze clock monument
      glow(g, 480, 190, 250, '#e8b060', 0.36);
      circle(g, 480, 190, 132, 'rgba(30,24,16,0.96)'); circle(g, 480, 190, 122, 'rgba(122,106,84,0.92)'); circle(g, 480, 190, 108, 'rgba(44,36,26,0.95)');
      for (var i = 0; i < 72; i++) { var a = i / 72 * Math.PI * 2; line(g, 480 + Math.cos(a) * 100, 190 + Math.sin(a) * 100, 480 + Math.cos(a) * 110, 190 + Math.sin(a) * 110, 'rgba(236,200,140,0.65)', i % 6 === 0 ? 4 : 2); }
      g.strokeStyle = 'rgba(232,196,140,0.85)'; g.lineWidth = 6; g.beginPath(); g.moveTo(480, 190); g.lineTo(480, 122); g.stroke(); g.beginPath(); g.moveTo(480, 190); g.lineTo(524, 208); g.stroke();
      circle(g, 480, 190, 10, 'rgba(232,196,140,0.9)');
      // base
      rrect(g, 380, 330, 200, 60, 6, 'rgba(34,26,18,0.96)'); rrect(g, 400, 390, 160, 40, 4, 'rgba(26,20,14,0.96)');
      for (var b = 0; b < 8; b++) rrect(g, 408 + b * 18, 344, 12, 30, 2, 'rgba(190,160,100,0.6)');
      // glass cases
      for (var c = 0; c < 2; c++) { var x = c ? 760 : 60; rrect(g, x, 280, 150, 180, 4, 'rgba(120,150,160,0.14)'); rrect(g, x + 6, 286, 138, 168, 2, 'rgba(190,210,214,0.10)'); rect(g, x, 456, 150, 12, 'rgba(8,7,6,0.9)'); }
      // floor
      rect(g, 0, 470, W, 70, 'rgba(8,7,6,0.86)');
      vignette(g);
    },

    square: function (g, s) {
      vgrad(g, s.sky, 0, H);
      skyline(g, 360, 77, 'rgba(7,12,24,0.9)', 60, 220, '#ffe0a0', 0.34);
      // public screen
      rrect(g, 310, 70, 340, 190, 6, 'rgba(4,8,14,0.96)'); rrect(g, 322, 82, 316, 166, 3, '#162a44');
      g.fillStyle = 'rgba(200,226,250,0.8)'; g.font = '26px "Noto Serif CJK SC",serif'; g.textAlign = 'center'; g.fillText('蓝杉 为了每一个人', 480, 170); g.textAlign = 'left';
      for (var l = 0; l < 3; l++) rect(g, 360, 190 + l * 16, 240, 4, 'rgba(160,200,240,0.35)');
      glow(g, 480, 160, 250, '#6fb0ff', 0.24);
      // red and blue lights
      for (var b = 0; b < 5; b++) glow(g, 100 + b * 190, 50, 110, b % 2 ? '#ff5a4a' : '#5a8cff', 0.34);
      // crowd silhouettes
      crowd(g, 500, 14, '#05070c', 0.96);
      for (var f = 0; f < 9; f++) { var fx = 80 + f * 100; circle(g, fx, 360, 9, 'rgba(12,14,18,0.95)'); rect(g, fx - 6, 368, 12, 60, 'rgba(12,14,18,0.95)'); line(g, fx, 372, fx - 20 + (f % 3) * 20, 420, 'rgba(12,14,18,0.95)', 5); }
      rect(g, 0, 500, W, 40, 'rgba(4,5,8,0.96)');
      vignette(g);
    },

    sewer: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // arches
      for (var i = 0; i < 3; i++) { var x = 120 + i * 300; g.strokeStyle = 'rgba(90,100,86,0.28)'; g.lineWidth = 26; g.beginPath(); g.arc(x, 380, 150, Math.PI, 0); g.stroke(); rect(g, x - 150, 380, 30, 160, 'rgba(70,80,68,0.34)'); rect(g, x + 120, 380, 30, 160, 'rgba(70,80,68,0.34)'); }
      // brick lines
      for (var r = 0; r < 9; r++) { for (var c = 0; c < 15; c++) { rect(g, c * 66 + (r % 2) * 33, r * 52 + 8, 60, 44, 'rgba(60,66,54,0.16)'); } }
      // light bulb
      line(g, 480, 0, 480, 90, 'rgba(20,20,16,0.9)', 3); circle(g, 480, 104, 15, 'rgba(255,224,150,0.96)'); glow(g, 480, 110, 200, '#ffd27a', 0.62);
      // table + map board
      rrect(g, 360, 360, 330, 22, 5, 'rgba(70,50,30,0.9)'); rect(g, 390, 382, 14, 100, 'rgba(36,28,18,0.94)'); rect(g, 646, 382, 14, 100, 'rgba(36,28,18,0.94)');
      rrect(g, 720, 190, 170, 180, 4, 'rgba(26,22,16,0.95)'); rrect(g, 730, 200, 150, 160, 3, 'rgba(196,180,140,0.24)');
      g.strokeStyle = 'rgba(200,80,60,0.66)'; g.lineWidth = 2; for (var n = 0; n < 5; n++) { g.beginPath(); g.moveTo(744 + n * 24, 214); g.lineTo(760 + n * 24, 350); g.stroke(); } for (var n2 = 0; n2 < 5; n2++) { g.beginPath(); g.moveTo(736, 230 + n2 * 26); g.lineTo(870, 244 + n2 * 26); g.stroke(); }
      // wet floor reflection
      rect(g, 0, 470, W, 70, 'rgba(6,8,8,0.9)'); glow(g, 480, 486, 200, '#ffd27a', 0.12);
      vignette(g);
    },

    hospital: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // corridor perspective
      for (var i = 0; i < 6; i++) {
        var t = i / 6, x = 100 + t * 380, y = 70 + t * 120;
        g.strokeStyle = 'rgba(40,56,54,' + (0.35 - t * 0.22) + ')'; g.lineWidth = 6;
        g.strokeRect(x, y, W - x * 2, 400 - t * 160);
      }
      // ceiling lights
      for (var l = 0; l < 5; l++) { var lx = 320 + l * 80, ly = 80 - l * 8; rrect(g, lx, ly, 60 - l * 8, 8 - l * 0.6, 3, 'rgba(240,250,244,0.8)'); glow(g, lx + 28 - l * 4, ly + 10, 80, '#e8f4ea', 0.3); }
      // bench
      for (var b = 0; b < 2; b++) { rrect(g, 100 + b * 180, 380 + b * 14, 160, 18, 6, 'rgba(52,64,60,0.9)'); rrect(g, 100 + b * 180, 340 + b * 14, 160, 36, 8, 'rgba(62,76,72,0.8)'); }
      // door
      rrect(g, 560, 170, 110, 280, 4, 'rgba(20,30,28,0.9)'); rrect(g, 570, 180, 90, 100, 2, 'rgba(180,200,190,0.3)');
      // floor
      rect(g, 0, 450, W, 90, 'rgba(150,160,150,0.14)');
      glow(g, 480, 100, 320, '#dff2e4', 0.15);
      vignette(g);
    },

    election: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // big public screen
      rrect(g, 280, 50, 400, 230, 8, 'rgba(4,8,16,0.96)'); rrect(g, 292, 62, 376, 206, 4, '#0e2038');
      // ring seats
      var cols = ['#c94f42', '#3f78c8', '#d9a441', '#6f8c9a'];
      for (var i = 0; i < 40; i++) {
        var a = i / 40 * Math.PI * 2 - Math.PI / 2;
        var x = 480 + Math.cos(a) * 92, y = 168 + Math.sin(a) * 68;
        circle(g, x, y, 8, cols[i % 4]);
      }
      circle(g, 480, 168, 42, 'rgba(8,14,24,0.9)'); g.fillStyle = 'rgba(220,232,246,0.9)'; g.font = '20px "Noto Serif CJK SC",serif'; g.textAlign = 'center'; g.fillText('300 席', 480, 176); g.textAlign = 'left';
      // ticker bars
      for (var b = 0; b < 4; b++) { rect(g, 320, 250 + b * 0, 0, 0, '#000'); }
      for (var bar = 0; bar < 2; bar++) { rect(g, 316, 242 + bar * 12, 320 - bar * 70, 7, bar ? 'rgba(63,120,200,0.7)' : 'rgba(201,79,66,0.8)'); }
      skyline(g, 400, 86, 'rgba(6,12,22,0.9)', 30, 100, '#ffe0a0', 0.3);
      crowd(g, 520, 20, '#04060c', 0.95);
      rect(g, 0, 500, W, 40, 'rgba(3,5,9,0.96)');
      for (var l = 0; l < 6; l++) glow(g, 80 + l * 160, 30, 80, l % 2 ? '#5a8cff' : '#ff5a4a', 0.26);
      vignette(g);
    },

    bookshop: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // shelves
      var r = rng(55);
      for (var sh = 0; sh < 3; sh++) {
        var x = 30 + sh * 250;
        rect(g, x, 60, 226, 360, 'rgba(34,22,12,0.94)');
        for (var row = 0; row < 4; row++) {
          var y = 76 + row * 86;
          for (var b = 0; b < 12; b++) {
            var bh = 46 + r() * 24, bw = 12 + r() * 6;
            rect(g, x + 10 + b * 17, y + 72 - bh, bw, bh, 'rgba(' + (120 + Math.floor(r() * 80)) + ',' + (70 + Math.floor(r() * 50)) + ',' + (36 + Math.floor(r() * 40)) + ',0.9)');
          }
          rect(g, x + 6, y + 74, 214, 6, 'rgba(10,8,6,0.9)');
        }
      }
      // counter & old press
      rrect(g, 40, 400, 320, 60, 4, 'rgba(26,16,10,0.96)'); rrect(g, 380, 380, 220, 80, 6, 'rgba(16,14,12,0.96)'); circle(g, 490, 360, 36, 'rgba(90,80,64,0.8)', 6); circle(g, 490, 360, 10, 'rgba(200,180,130,0.6)');
      // hanging lamp
      line(g, 800, 0, 800, 140, 'rgba(16,12,8,0.9)', 3); poly(g, [[760, 160], [840, 160], [858, 190], [742, 190]], 'rgba(210,164,86,0.9)'); glow(g, 800, 200, 220, '#ffcc80', 0.46);
      // open book
      poly(g, [[640, 420], [720, 404], [800, 420], [800, 470], [720, 456], [640, 470]], 'rgba(232,220,190,0.72)'); line(g, 720, 404, 720, 456, 'rgba(100,80,50,0.6)', 2);
      vignette(g);
    },

    watchshop: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // wall clock parts
      for (var i = 0; i < 7; i++) {
        var cx = 110 + i * 118, cy = 120 + (i % 3) * 44, rr = 22 + (i % 3) * 8;
        circle(g, cx, cy, rr, 'rgba(26,18,10,0.9)'); circle(g, cx, cy, rr - 5, 'rgba(196,168,110,0.34)', 3);
        line(g, cx, cy, cx + rr * 0.5, cy - rr * 0.35, 'rgba(238,210,150,0.8)', 2); line(g, cx, cy, cx - rr * 0.3, cy + rr * 0.4, 'rgba(238,210,150,0.6)', 2);
      }
      // counter
      rect(g, 0, 380, W, 160, 'rgba(24,15,9,0.96)'); rect(g, 0, 380, W, 8, 'rgba(168,118,60,0.62)');
      rrect(g, 180, 300, 260, 84, 6, 'rgba(40,26,14,0.96)');
      for (var g1 = 0; g1 < 6; g1++) { circle(g, 210 + g1 * 38, 336, 12, 'rgba(210,180,120,0.4)', 3); circle(g, 210 + g1 * 38, 336, 4, 'rgba(210,180,120,0.6)'); }
      // type tray
      rrect(g, 560, 300, 220, 80, 4, 'rgba(30,20,12,0.96)'); for (var t = 0; t < 10; t++) { rect(g, 572 + (t % 5) * 40, 310 + Math.floor(t / 5) * 34, 32, 26, 'rgba(80,54,28,0.9)'); rect(g, 576 + (t % 5) * 40, 314 + Math.floor(t / 5) * 34, 24, 18, 'rgba(196,170,120,0.36)'); }
      // warm lamp
      glow(g, 840, 240, 200, '#ffc878', 0.5); rect(g, 836, 300, 8, 80, 'rgba(18,12,8,0.9)'); poly(g, [[800, 300], [880, 300], [900, 260], [780, 260]], 'rgba(224,178,96,0.9)');
      vignette(g);
    },

    schoolgate: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // trees
      var r = rng(61);
      for (var t = 0; t < 9; t++) { var x = 40 + t * 112; circle(g, x + r() * 30, 150 + r() * 40, 64 + r() * 26, 'rgba(42,60,34,0.82)'); circle(g, x + r() * 20, 120 + r() * 30, 36, 'rgba(92,116,60,0.5)'); }
      // school building
      rect(g, 220, 200, 520, 230, 'rgba(200,186,150,0.82)');
      rect(g, 220, 200, 520, 26, 'rgba(120,90,58,0.8)');
      for (var row = 0; row < 3; row++) for (var col = 0; col < 8; col++) { rrect(g, 250 + col * 60, 244 + row * 58, 38, 36, 2, 'rgba(40,52,54,0.7)'); rect(g, 252 + col * 60, 248 + row * 58, 34, 10, 'rgba(240,220,170,0.3)'); }
      // gate
      rect(g, 120, 260, 26, 220, 'rgba(124,96,62,0.92)'); rect(g, 814, 260, 26, 220, 'rgba(124,96,62,0.92)');
      rect(g, 150, 300, 280, 10, 'rgba(60,48,32,0.9)'); rect(g, 530, 300, 280, 10, 'rgba(60,48,32,0.9)');
      g.fillStyle = 'rgba(60,42,24,0.9)'; g.font = '24px "Noto Serif CJK SC",serif'; g.textAlign = 'center'; g.fillText('临 镜 七 中', 480, 288); g.textAlign = 'left';
      // sign board
      rrect(g, 360, 430, 240, 50, 4, 'rgba(240,230,208,0.84)'); g.fillStyle = 'rgba(80,60,40,0.84)'; g.font = '18px "Noto Serif CJK SC",serif'; g.fillText('临镜市第七中学', 384, 462);
      // ground
      rect(g, 0, 480, W, 60, 'rgba(56,48,34,0.86)');
      // light
      glow(g, 720, 60, 330, '#ffe2a2', 0.34);
      vignette(g);
    },

    citynight: function (g, s) {
      vgrad(g, s.sky, 0, H);
      glow(g, 720, 130, 280, '#3a5a8a', 0.3);
      // far skyline
      skyline(g, 400, 91, 'rgba(8,14,26,0.9)', 60, 240, '#ffe0a0', 0.34);
      // near buildings
      for (var b = 0; b < 8; b++) {
        var x = 30 + b * 122, h = 140 + ((b * 47) % 120), w = 96 + (b % 3) * 14;
        rect(g, x, 470 - h, w, h, 'rgba(6,10,18,0.96)');
        for (var wy = 470 - h + 14; wy < 450; wy += 18) for (var wx = x + 8; wx < x + w - 8; wx += 15) { if ((wx + wy + b) % 4 === 0) rect(g, wx, wy, 6, 8, 'rgba(255,214,140,0.62)'); }
      }
      // public screen
      rrect(g, 620, 120, 250, 140, 6, 'rgba(4,8,14,0.96)'); rrect(g, 630, 130, 230, 120, 3, '#16304e'); glow(g, 745, 190, 160, '#69aaff', 0.4);
      g.fillStyle = 'rgba(210,230,250,0.8)'; g.font = '20px "Noto Serif CJK SC",serif'; g.fillText('蓝杉 选择', 676, 186);
      // neon signs
      rrect(g, 90, 210, 100, 42, 4, 'rgba(180,54,46,0.8)'); rrect(g, 94, 214, 92, 34, 2, 'rgba(255,170,120,0.26)');
      rrect(g, 300, 260, 66, 120, 4, 'rgba(36,120,150,0.6)');
      // wet road + reflections
      rect(g, 0, 470, W, 70, 'rgba(4,8,14,0.94)');
      for (var rf = 0; rf < 9; rf++) { var rx = 60 + rf * 104; g.fillStyle = 'rgba(255,200,120,0.10)'; g.beginPath(); g.ellipse(rx, 498 + (rf % 3) * 8, 22, 5, 0, 0, Math.PI * 2); g.fill(); }
      rain(g, 28, 260, 0.22, 7);
      // umbrella silhouettes
      for (var u = 0; u < 4; u++) { var ux = 150 + u * 220; g.fillStyle = 'rgba(4,6,10,0.96)'; g.beginPath(); g.arc(ux, 430, 34, Math.PI, 0); g.fill(); rect(g, ux - 2, 430, 4, 54, 'rgba(4,6,10,0.96)'); }
      vignette(g);
    },

    port: function (g, s) {
      vgrad(g, s.sky, 0, H);
      glow(g, 760, 120, 220, '#7a9ac0', 0.28);
      // cranes
      for (var c = 0; c < 3; c++) {
        var x = 130 + c * 300;
        g.strokeStyle = 'rgba(8,14,20,0.94)'; g.lineWidth = 12; g.beginPath(); g.moveTo(x, 460); g.lineTo(x, 140); g.lineTo(x + 170, 90); g.lineTo(x + 170, 160); g.stroke();
        line(g, x + 170, 110, x + 170, 220, 'rgba(8,14,20,0.94)', 4); rrect(g, x + 150, 220, 40, 26, 3, 'rgba(60,40,24,0.9)');
        g.lineWidth = 3; g.beginPath(); g.moveTo(x + 160, 140); g.lineTo(x, 170); g.stroke();
      }
      // containers
      var cols = ['#7a2c24', '#27486a', '#6a5a2a', '#2a5a4a', '#4a3a5a'];
      var r = rng(19);
      for (var row = 0; row < 3; row++) for (var col = 0; col < 8; col++) {
        if (r() < 0.22) continue;
        var x = 60 + col * 112, y = 440 - row * 62;
        rect(g, x, y, 104, 56, cols[(row + col) % cols.length]);
        rect(g, x + 6, y + 8, 92, 4, 'rgba(0,0,0,0.26)'); rect(g, x + 6, y + 30, 92, 4, 'rgba(0,0,0,0.2)');
        for (var v = 0; v < 6; v++) rect(g, x + 10 + v * 15, y + 4, 3, 48, 'rgba(0,0,0,0.22)');
      }
      // water
      rect(g, 0, 500, W, 40, '#060c14');
      for (var w = 0; w < 14; w++) { g.strokeStyle = 'rgba(150,180,210,0.12)'; g.beginPath(); g.ellipse(40 + w * 70, 512 + (w % 3) * 8, 30, 3, 0, 0, Math.PI * 2); g.stroke(); }
      rain(g, 32, 120, 0.14, 8);
      // warning lights
      for (var l = 0; l < 3; l++) glow(g, 300 + l * 300, 90, 40, '#ff5a4a', 0.6);
      vignette(g);
    },

    station: function (g, s) {
      vgrad(g, s.sky, 0, H);
      glow(g, 320, 150, 340, '#ffd28a', 0.22);
      rect(g, 0, 58, W, 30, 'rgba(8, 12, 18, 0.96)');
      for (var c = 0; c < 8; c++) {
        var lx = 70 + c * 122;
        rect(g, lx, 88, 9, 190, 'rgba(10, 14, 20, 0.9)');
        glow(g, lx + 4, 96, 58, '#ffd28a', 0.26);
      }
      rect(g, 0, 282, W, 80, 'rgba(5, 9, 15, 0.95)');
      for (var v = 0; v < 9; v++) rect(g, 36 + v * 108, 298, 58, 26, 'rgba(255, 214, 140, 0.14)');
      rect(g, 0, 360, W, 180, 'rgba(14, 18, 24, 0.97)');
      for (var r = 0; r < 4; r++) line(g, 0, 420 + r * 30, W, 420 + r * 30, 'rgba(130, 142, 154, 0.24)', 4);
      var rnd = rng(311);
      for (var k = 0; k < 30; k++) {
        var x = 24 + k * 33 + rnd() * 14, h = 42 + rnd() * 36;
        rect(g, x, 412 - h, 15 + rnd() * 4, h, 'rgba(5, 8, 13, 0.94)');
        circle(g, x + 8, 412 - h - 6, 7, 'rgba(5, 8, 13, 0.94)');
      }
      glow(g, 720, 130, 150, '#ff5a3c', 0.14);
      circle(g, 720, 130, 9, 'rgba(255, 90, 60, 0.8)');
      rain(g, 31, 280, 0.28, 8);
      vignette(g);
    },

    bloodstation: function (g, s) {
      KINDS.station(g, s);
      // 枪声停后的站台：冷暗压住活人的轮廓，血漫过站台与股道。
      rect(g, 0, 0, W, H, 'rgba(13, 7, 10, 0.5)');
      function blob(x, y, rx, ry, color) {
        g.save(); g.fillStyle = color; g.beginPath(); g.ellipse(x, y, rx, ry, 0, 0, Math.PI * 2); g.fill(); g.restore();
      }
      blob(300, 428, 300, 58, 'rgba(92, 11, 16, 0.72)');
      blob(680, 468, 320, 62, 'rgba(118, 15, 20, 0.76)');
      blob(180, 502, 240, 40, 'rgba(78, 9, 13, 0.82)');
      // 血从站台边缘往股道里淌，汇成暗红的河。
      poly(g, [[210, 394], [540, 390], [640, 430], [760, 486], [980, 520], [980, 540], [520, 540], [430, 466], [286, 420]], 'rgba(86, 10, 15, 0.78)');
      poly(g, [[250, 397], [430, 395], [516, 430], [560, 458], [470, 444], [360, 414]], 'rgba(128, 18, 22, 0.62)');
      for (var w = 0; w < 7; w++) {
        g.strokeStyle = 'rgba(168, 36, 38, ' + (0.16 + (w % 3) * 0.05) + ')'; g.lineWidth = 2; g.beginPath();
        for (var x = 0; x <= W; x += 32) {
          var yy = 438 + w * 12 + Math.sin((x + w * 43) / 80) * 6;
          if (x === 0) g.moveTo(x, yy); else g.lineTo(x, yy);
        }
        g.stroke();
      }
      // 倒下的工人：站台上、铁轨间、近景。
      var r = rng(341);
      var coats = ['rgba(11, 15, 21, 0.96)', 'rgba(17, 23, 29, 0.96)', 'rgba(26, 28, 31, 0.96)'];
      for (var k = 0; k < 38; k++) {
        var row = k % 6;
        var y = 394 + row * 25 + r() * 8;
        var x = -20 + r() * 960, len = 32 + row * 5 + r() * 26;
        var d = k % 2 ? 1 : -1;
        var coat = coats[k % 3];
        blob(x + d * len * 0.5, y + 7, len * 0.85, 10, 'rgba(76, 8, 12, 0.42)');
        rrect(g, x, y, len, 13 + row * 1.6, 6, coat);
        line(g, x + d * len, y + 6, x + d * (len + 26 + row * 3), y + 10 + (k % 3) * 3, coat, 5 + row * 0.4);
        line(g, x + d * len, y + 9, x + d * (len + 22), y + 17, coat, 5 + row * 0.4);
        circle(g, x - d * 6, y + 6, 6 + row * 0.7, coat);
        line(g, x + d * 10, y + 11, x + d * 24, y + 18 + (k % 4), coat, 4);
        line(g, x + d * 4, y + 2, x + d * 16, y - 5, coat, 3);
        line(g, x + d * 6, y + 3, x + d * len * 0.7, y + 3, 'rgba(58, 74, 92, 0.55)', 1.5);
        if (k % 4 === 0) rect(g, x + d * (len - 22), y + 4, 11, 5, 'rgba(156, 136, 98, 0.8)');
        if (k % 3 === 0) circle(g, x - d * 6, y + 5, 3, 'rgba(60, 43, 35, 0.9)');
      }
      // 湿透的旧旗与还名纸板。
      poly(g, [[468, 472], [524, 454], [596, 462], [624, 482], [566, 496], [500, 494], [452, 484]], 'rgba(112, 24, 26, 0.88)');
      line(g, 480, 474, 594, 470, 'rgba(46, 10, 12, 0.7)', 3);
      line(g, 486, 484, 602, 480, 'rgba(178, 54, 46, 0.55)', 2);
      poly(g, [[224, 402], [306, 396], [310, 428], [228, 436]], 'rgba(148, 132, 104, 0.86)');
      circle(g, 266, 416, 8, 'rgba(20, 16, 14, 0.9)');
      // 铝饭盒、搪瓷缸与散纸。
      rrect(g, 112, 500, 34, 16, 6, 'rgba(122, 128, 132, 0.9)');
      rect(g, 116, 504, 26, 4, 'rgba(198, 202, 200, 0.45)');
      circle(g, 362, 506, 9, 'rgba(190, 192, 186, 0.9)'); circle(g, 362, 500, 5, 'rgba(32, 28, 26, 0.9)');
      for (var p = 0; p < 8; p++) rect(g, 60 + r() * 830, 470 + r() * 40, 12 + r() * 12, 4, 'rgba(196, 184, 158, 0.42)');
      // 低雾与雨幕。
      for (var m = 0; m < 5; m++) blob(80 + m * 190, 410 + (m % 2) * 24, 150, 24, 'rgba(50, 54, 66, 0.14)');
      rain(g, 341, 240, 0.26, 8);
      glow(g, 500, 300, 52, '#b4c4d8', 0.16);
      vignette(g);
    },

    oldmirror: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // 远处楼群与蓝杉塔淡影
      var r = rng(351);
      for (var k = 0; k < 12; k++) {
        var bx = 360 + k * 48, bh = 40 + r() * 92;
        var gr = g.createLinearGradient(0, 264 - bh, 0, 264);
        gr.addColorStop(0, 'rgba(32,42,56,0.95)'); gr.addColorStop(1, 'rgba(22,30,42,0.95)');
        g.fillStyle = gr; g.fillRect(bx, 264 - bh, 40, bh);
        if (k % 3 === 0) rect(g, bx + 12, 272 - bh + 12, 10, 8, 'rgba(240,206,130,0.5)');
      }
      g.fillStyle = 'rgba(34,58,92,0.7)'; g.fillRect(864, 40, 40, 228);
      rect(g, 882, 16, 4, 28, 'rgba(150,190,228,0.85)');
      for (var y = 68; y < 264; y += 20) rect(g, 868, y, 32, 4, 'rgba(96,150,214,0.55)');
      glow(g, 884, 76, 68, '#8fc8ff', 0.24);

      // 旧楼立面与两排暗窗
      var wg = g.createLinearGradient(0, 20, 0, 432);
      wg.addColorStop(0, '#403a34'); wg.addColorStop(1, '#282624');
      g.fillStyle = wg; g.fillRect(0, 20, W, 412);
      for (var wx = 20; wx < 920; wx += 86) {
        rect(g, wx, 48, 48, 32, '#1a1e26');
        rect(g, wx + 4, 52, 40, 10, 'rgba(80,92,106,0.24)');
      }
      rect(g, 0, 8, W, 24, '#1c1a1a');
      rect(g, 0, 32, W, 6, 'rgba(90,82,72,0.68)');

      // 三间卷帘门
      var sx = [28, 336, 644];
      for (var j = 0; j < 3; j++) {
        var x = sx[j], w = 288;
        rect(g, x, 96, w, 340, '#343a40');
        for (var yy = 104; yy < 432; yy += 14) {
          rect(g, x, yy, w, 2, 'rgba(22,26,30,0.75)');
          rect(g, x, yy + 2, w, 2, 'rgba(96,104,112,0.25)');
        }
        rect(g, x, 96, w, 10, '#4a525a');
        rect(g, x, 424, w, 12, '#22262c');
        rect(g, x + 8, 52, w - 16, 32, '#2c201a');
        rect(g, x + 12, 56, w - 24, 24, j === 1 ? 'rgba(88,48,40,0.6)' : 'rgba(96,54,42,0.6)');
      }
      // 砖柱
      rect(g, 316, 96, 20, 340, '#322824');
      rect(g, 624, 96, 20, 340, '#322824');
      for (var by = 104; by < 432; by += 16) {
        rect(g, 316, by, 20, 2, 'rgba(30,24,22,0.63)');
        rect(g, 624, by + 6, 20, 2, 'rgba(30,24,22,0.63)');
      }
      // 残破通告纸
      rect(g, 68, 192, 68, 84, 'rgba(198,190,168,0.6)');
      rect(g, 76, 204, 52, 4, 'rgba(80,74,68,0.6)');
      rect(g, 76, 216, 40, 4, 'rgba(80,74,68,0.55)');
      rect(g, 76, 228, 48, 4, 'rgba(80,74,68,0.55)');
      rect(g, 76, 244, 32, 4, 'rgba(80,74,68,0.5)');
      // 右侧卷帘门上的血手印与另一处淡血痕
      g.fillStyle = 'rgba(112,16,20,0.53)';
      g.beginPath(); g.ellipse(744, 300, 12, 16, 0, 0, Math.PI * 2); g.fill();
      line(g, 736, 292, 734, 320, 'rgba(112,16,20,0.49)', 4);
      g.fillStyle = 'rgba(108,16,20,0.43)';
      g.beginPath(); g.ellipse(384, 296, 10, 14, 0, 0, Math.PI * 2); g.fill();

      // 右端巷口摊子暖灯与蒸汽
      glow(g, 944, 404, 112, '#f0c882', 0.19);
      rect(g, 912, 412, 48, 20, 'rgba(80,58,38,0.63)');
      for (var st = 0; st < 6; st++) {
        var sy = 404 - ((st * 19 + 7) % 48);
        circle(g, 936 + Math.sin(st * 1.7) * 10, sy, 10 + st * 2, 'rgba(214,220,226,0.08)');
      }

      // 湿街与积水
      var gr2 = g.createLinearGradient(0, 420, 0, 540);
      gr2.addColorStop(0, '#2e343c'); gr2.addColorStop(1, '#0e1218');
      g.fillStyle = gr2; g.fillRect(0, 424, W, 116);
      for (var p = 0; p < 7; p++) rect(g, 0, 436 + p * 16, W, 2, 'rgba(16,22,28,0.43)');
      g.save();
      g.fillStyle = 'rgba(160,176,196,0.18)';
      g.beginPath(); g.ellipse(168, 476, 104, 12, 0, 0, Math.PI * 2); g.fill();
      g.beginPath(); g.ellipse(816, 484, 108, 12, 0, 0, Math.PI * 2); g.fill();
      g.fillStyle = 'rgba(140,154,176,0.14)';
      g.beginPath(); g.ellipse(484, 496, 176, 14, 0, 0, Math.PI * 2); g.fill();
      g.restore();

      // 雨幕与四缘压暗
      rain(g, 351, 300, 0.24, 8);
      rain(g, 3511, 80, 0.28, 5);
      vignette(g);
    },

    freight: function (g, s) {
      vgrad(g, s.sky, 0, H);
      for (var i = 0; i < 15; i++) rect(g, i * 66, 0, 5, H, 'rgba(7, 6, 5, 0.92)');
      for (var j = 0; j < 6; j++) rect(g, 0, 78 + j * 72, W, 4, 'rgba(5, 5, 5, 0.86)');
      for (var k = 0; k < 11; k++) {
        var x = 46 + k * 88;
        for (var y = 16; y < 520; y += 28) rect(g, x, y + ((k * 7) % 13), 3, 12, 'rgba(176, 204, 232, ' + (0.12 + ((k * 13) % 7) * 0.02) + ')');
      }
      rect(g, 28, 372, 232, 126, 'rgba(18, 14, 10, 0.95)');
      rect(g, 712, 346, 216, 152, 'rgba(16, 12, 9, 0.95)');
      for (var f = 0; f < 7; f++) {
        var fx = 120 + f * 106, fy = 420 + ((f * 29) % 22);
        rrect(g, fx, fy, 64, 58, 12, 'rgba(4, 5, 7, 0.94)');
        circle(g, fx + 32, fy - 8, 18, 'rgba(4, 5, 7, 0.94)');
      }
      glow(g, 480, 250, 260, '#3a5a7a', 0.14);
      rain(g, 32, 150, 0.18, 5);
      vignette(g);
    },

    sea: function (g, s) {
      vgrad(g, s.sky, 0, H);
      glow(g, 740, 310, 320, '#2a4a6a', 0.26);
      for (var i = 0; i < 8; i++) glow(g, 96 + i * 110, 330, 24, i % 2 ? '#ffd28a' : '#9fc4e8', 0.26);
      rect(g, 0, 360, W, 180, 'rgba(4, 10, 16, 0.97)');
      for (var w = 0; w < 16; w++) {
        var y = 372 + w * 10;
        g.strokeStyle = 'rgba(120, 160, 190, ' + (0.05 + (w % 4) * 0.025) + ')';
        g.lineWidth = 2; g.beginPath();
        for (var x = 0; x <= W; x += 24) {
          var yy = y + Math.sin((x + w * 37) / 70) * 4;
          if (x === 0) g.moveTo(x, yy); else g.lineTo(x, yy);
        }
        g.stroke();
      }
      poly(g, [[0, 468], [430, 424], [430, 448], [0, 506]], 'rgba(12, 14, 16, 0.97)');
      line(g, 0, 468, 412, 424, 'rgba(154, 154, 154, 0.34)', 6);
      line(g, 0, 486, 412, 438, 'rgba(154, 154, 154, 0.28)', 6);
      rain(g, 33, 260, 0.26, 8);
      vignette(g);
    },

    rooftop: function (g, s) {
      vgrad(g, s.sky, 0, H);
      // city lights below
      skyline(g, 400, 99, 'rgba(5,8,18,0.94)', 30, 120, '#ffe0a0', 0.36);
      for (var l = 0; l < 40; l++) glow(g, 30 + l * 24, 410 + (l * 13) % 40, 14, l % 3 ? '#ffd58a' : '#7fb6ff', 0.34);
      // flagpole + old flag
      rect(g, 700, 70, 8, 360, 'rgba(180,180,190,0.8)');
      g.save(); g.translate(708, 110);
      var wave = 'rgba(142,31,36,0.94)';
      g.fillStyle = wave; g.beginPath(); g.moveTo(0, 0);
      g.bezierCurveTo(46, -12, 86, 14, 140, 2); g.lineTo(140, 76); g.bezierCurveTo(86, 88, 46, 62, 0, 74); g.closePath(); g.fill();
      circle(g, 58, 38, 18, 'rgba(217,164,65,0.86)', 5); circle(g, 58, 38, 5, 'rgba(217,164,65,0.9)');
      g.restore();
      // railing
      line(g, 0, 430, W, 430, 'rgba(18,20,30,0.96)', 6); for (var p = 0; p < 20; p++) line(g, 20 + p * 50, 430, 20 + p * 50, 470, 'rgba(18,20,30,0.96)', 4);
      rect(g, 0, 470, W, 70, 'rgba(5,6,12,0.96)');
      // searchlight
      glow(g, 260, 70, 180, '#c8b8ff', 0.24);
      vignette(g);
    }
  };

  function paint(id) {
    var scene = SCENES[id] || SCENES.BG00;
    var g = ctx;
    g.setTransform(1, 0, 0, 1, 0, 0);
    g.clearRect(0, 0, canvas.width, canvas.height);
    // fill the whole viewport with the scene's first colour so there are no bands
    g.fillStyle = (scene.sky && scene.sky[0]) || '#040506';
    g.fillRect(0, 0, canvas.width, canvas.height);
    // cover-fit the 960x540 design into the viewport
    var scale = Math.max(cssW / W, cssH / H);
    var ox = (cssW - W * scale) / 2, oy = (cssH - H * scale) / 2;
    g.setTransform(dpr * scale, 0, 0, dpr * scale, dpr * ox, dpr * oy);
    var fn = KINDS[scene.kind];
    if (fn) fn(g, scene); else KINDS.black(g);
    // top/bottom safe gradients so text stays readable on every crop
    var gr = g.createLinearGradient(0, 0, 0, H);
    gr.addColorStop(0, 'rgba(3,4,7,0.5)'); gr.addColorStop(0.24, 'rgba(3,4,7,0.04)'); gr.addColorStop(0.7, 'rgba(3,4,7,0.10)'); gr.addColorStop(1, 'rgba(3,4,7,0.7)');
    g.fillStyle = gr; g.fillRect(0, 0, W, H);
    g.setTransform(1, 0, 0, 1, 0, 0);
  }

  function resize() {
    cssW = window.innerWidth || 960; cssH = window.innerHeight || 540;
    dpr = Math.min(window.devicePixelRatio || 1, 2);
    canvas.width = Math.round(cssW * dpr); canvas.height = Math.round(cssH * dpr);
    paint(current);
    if (isTitle) paintBloodFloor();
  }

  // 主菜单下方地面：白色瓷砖底与程序化血迹（血泊、墙根积血、滴流、拖擦、溅点）。
  function paintBloodFloor() {
    if (!ctx) return;
    ctx.save();
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    var fy = Math.round(cssH * 0.865), fh = cssH - fy;
    ctx.beginPath(); ctx.rect(0, fy, cssW, fh); ctx.clip();
    var grad = ctx.createLinearGradient(0, fy, 0, cssH);
    grad.addColorStop(0, '#f3f1eb'); grad.addColorStop(1, '#dcdad3');
    ctx.fillStyle = grad; ctx.fillRect(0, fy, cssW, fh);
    // 瓷砖缝，错缝排列
    ctx.strokeStyle = 'rgba(128,126,120,0.38)'; ctx.lineWidth = 1;
    var tw = Math.max(42, cssW / 17);
    ctx.beginPath(); ctx.moveTo(0, fy + fh * 0.5); ctx.lineTo(cssW, fy + fh * 0.5); ctx.stroke();
    for (var x = 0; x < cssW; x += tw) { ctx.beginPath(); ctx.moveTo(x + 0.5, fy); ctx.lineTo(x + 0.5, fy + fh * 0.5); ctx.stroke(); }
    for (var x2 = tw * 0.5; x2 < cssW; x2 += tw) { ctx.beginPath(); ctx.moveTo(x2 + 0.5, fy + fh * 0.5); ctx.lineTo(x2 + 0.5, cssH); ctx.stroke(); }
    // 墙根阴影
    var sh = ctx.createLinearGradient(0, fy, 0, fy + fh * 0.12);
    sh.addColorStop(0, 'rgba(46,38,36,0.55)'); sh.addColorStop(1, 'rgba(46,38,36,0)');
    ctx.fillStyle = sh; ctx.fillRect(0, fy, cssW, fh * 0.12);

    function blob(cx, cy, rx, ry, wob, phase, fill) {
      ctx.beginPath();
      for (var k = 0; k <= 26; ++k) {
        var a = k / 26 * Math.PI * 2;
        var r = 1 + wob * Math.sin(a * 3 + phase) * 0.55 + wob * Math.sin(a * 5 + phase * 1.7) * 0.35 + wob * Math.sin(a * 2 + phase * 0.6) * 0.25;
        var px = cx + Math.cos(a) * rx * r, py = cy + Math.sin(a) * ry * r;
        if (k === 0) ctx.moveTo(px, py); else ctx.lineTo(px, py);
      }
      ctx.closePath(); ctx.fillStyle = fill; ctx.fill();
    }
    // 墙根不规则积血
    ctx.beginPath(); ctx.moveTo(0, fy);
    for (var wx = 0; wx <= cssW; wx += cssW / 120) {
      var d = fh * (0.10 + 0.055 * Math.sin(wx / cssW * 21 + 0.4) + 0.04 * Math.sin(wx / cssW * 47 + 2.1) + 0.025 * Math.sin(wx / cssW * 83 + 0.9));
      ctx.lineTo(wx, fy + Math.max(1, d));
    }
    ctx.lineTo(cssW, fy); ctx.closePath();
    ctx.fillStyle = 'rgba(86,9,13,0.93)'; ctx.fill();
    ctx.fillStyle = 'rgba(122,13,17,0.62)';
    for (var wxx = 0; wxx < cssW; wxx += cssW / 40) {
      var ww = cssW * (0.012 + 0.008 * Math.abs(Math.sin(wxx * 0.013)));
      blob(wxx + ww, fy + fh * 0.09, ww, fh * 0.055, 0.25, wxx * 0.01, 'rgba(130,14,18,0.55)');
    }
    // 血泊：外圈暗红、内层深红、中心微亮
    var pools = [
      [0.085, 0.64, 0.080, 0.36], [0.125, 0.56, 0.050, 0.30], [0.052, 0.72, 0.040, 0.24], [0.165, 0.70, 0.036, 0.22],
      [0.290, 0.66, 0.070, 0.35], [0.325, 0.55, 0.046, 0.30], [0.255, 0.72, 0.030, 0.20],
      [0.485, 0.76, 0.042, 0.28], [0.508, 0.86, 0.048, 0.24], [0.455, 0.86, 0.026, 0.18],
      [0.680, 0.60, 0.058, 0.36], [0.720, 0.68, 0.052, 0.31], [0.640, 0.72, 0.032, 0.20],
      [0.885, 0.64, 0.064, 0.35], [0.920, 0.72, 0.044, 0.27], [0.845, 0.74, 0.028, 0.18],
      [0.012, 0.56, 0.028, 0.28], [0.992, 0.62, 0.032, 0.30], [0.43, 0.97, 0.075, 0.20], [0.77, 0.98, 0.085, 0.18]
    ];
    for (var i = 0; i < pools.length; ++i) {
      var p = pools[i];
      var cx = cssW * p[0], cy = fy + fh * p[1], rx = cssW * p[2], ry = fh * p[3];
      blob(cx, cy, rx, ry, 0.22, i * 1.7, 'rgba(88,9,13,0.92)');
      blob(cx - rx * 0.04, cy - ry * 0.03, rx * 0.86, ry * 0.80, 0.20, i * 2.3 + 0.6, 'rgba(128,13,17,0.92)');
      blob(cx - rx * 0.08, cy - ry * 0.12, rx * 0.50, ry * 0.46, 0.24, i * 1.1 + 1.4, 'rgba(166,24,24,0.64)');
    }
    // 拖擦痕
    ctx.save(); ctx.lineCap = 'round';
    var smears = [[0.17, 0.86, 0.24, 0.72, 0.014], [0.37, 0.90, 0.45, 0.76, 0.012], [0.55, 0.92, 0.64, 0.78, 0.013], [0.78, 0.92, 0.86, 0.78, 0.012]];
    for (var si = 0; si < smears.length; ++si) {
      var sm = smears[si];
      ctx.strokeStyle = 'rgba(112,20,20,0.36)'; ctx.lineWidth = fh * sm[4];
      ctx.beginPath(); ctx.moveTo(cssW * sm[0], fy + fh * sm[1]);
      ctx.quadraticCurveTo(cssW * (sm[0] + sm[2]) / 2, fy + fh * (sm[1] + sm[3]) / 2 + fh * 0.03, cssW * sm[2], fy + fh * sm[3]);
      ctx.stroke();
    }
    ctx.restore();
    // 滴流与末端血珠
    var drips = [[0.115, 0.42, 0.006], [0.128, 0.24, 0.004], [0.152, 0.50, 0.0045], [0.258, 0.30, 0.004], [0.272, 0.22, 0.003],
                 [0.336, 0.36, 0.0045], [0.361, 0.46, 0.004], [0.500, 0.34, 0.005], [0.526, 0.52, 0.004], [0.548, 0.20, 0.0035],
                 [0.652, 0.40, 0.005], [0.678, 0.26, 0.004], [0.717, 0.48, 0.004], [0.744, 0.28, 0.0035],
                 [0.851, 0.34, 0.005], [0.899, 0.46, 0.004], [0.932, 0.24, 0.0035], [0.036, 0.32, 0.004], [0.972, 0.38, 0.004]];
    for (var di = 0; di < drips.length; ++di) {
      var dr = drips[di], dx0 = cssW * dr[0], dy0 = fy + fh * 0.05, dl = fh * dr[1], dw = Math.max(1.5, cssW * dr[2]);
      ctx.strokeStyle = 'rgba(104,12,16,0.93)'; ctx.lineWidth = dw; ctx.lineCap = 'round';
      ctx.beginPath(); ctx.moveTo(dx0, dy0);
      ctx.quadraticCurveTo(dx0 + dw * 2.2, dy0 + dl * 0.55, dx0 + dw * 0.6, dy0 + dl); ctx.stroke();
      ctx.fillStyle = 'rgba(104,12,16,0.95)';
      ctx.beginPath(); ctx.arc(dx0 + dw * 0.6, dy0 + dl, dw * 1.25, 0, Math.PI * 2); ctx.fill();
    }
    // 溅点：围绕血泊散布，大小不一，少量甩到远处
    var seed = 20261231;
    function rnd() { seed = (seed * 1664525 + 1013904223) >>> 0; return ((seed >>> 8) & 0xFFFF) / 65535; }
    for (var k = 0; k < 190; ++k) {
      var pi = Math.floor(rnd() * 6), ang = rnd() * Math.PI * 2, q = rnd();
      var centers = [[0.085, 0.64], [0.29, 0.66], [0.49, 0.8], [0.685, 0.62], [0.885, 0.66], [0.42, 0.93]];
      var cc = centers[pi], rad = 0.03 + q * (q > 0.82 ? 0.16 : 0.085);
      var sx = cssW * (cc[0] + Math.cos(ang) * rad * (0.7 + rnd() * 0.7));
      var sy = fy + fh * Math.max(0.05, Math.min(0.97, cc[1] + Math.sin(ang) * rad * 0.42));
      if (sx < 0 || sx > cssW) continue;
      var rr = Math.max(0.8, cssW * (0.0009 + rnd() * rnd() * 0.0026 + (rnd() > 0.93 ? 0.002 : 0)));
      ctx.fillStyle = 'rgba(118,14,18,' + (0.55 + rnd() * 0.4).toFixed(2) + ')';
      ctx.beginPath(); ctx.ellipse(sx, sy, rr, rr * (0.65 + rnd() * 0.35), ang, 0, Math.PI * 2); ctx.fill();
    }
    // 厚血泊湿亮反光
    for (var hi = 0; hi < 26; ++hi) {
      var hc = pools[hi % 10];
      var hx = cssW * (hc[0] + (rnd() - 0.5) * 0.055), hy = fy + fh * Math.max(0.1, hc[1] - 0.06 + rnd() * 0.08);
      ctx.fillStyle = 'rgba(238,170,156,' + (0.10 + rnd() * 0.12).toFixed(2) + ')';
      ctx.beginPath(); ctx.ellipse(hx, hy, cssW * (0.002 + rnd() * 0.004), Math.max(1, fh * 0.018), -0.2, 0, Math.PI * 2); ctx.fill();
    }
    ctx.restore();
  }

  window.OldNameBG = {
    init: function () {
      canvas = document.getElementById('bg-canvas');
      ctx = canvas.getContext('2d');
      resize();
      window.addEventListener('resize', resize);
      window.addEventListener('orientationchange', function () { setTimeout(resize, 120); });
      return this;
    },
    draw: function (id) {
      if (!canvas) return;
      isTitle = false;
      current = SCENES[id] ? id : 'BG00';
      paint(current);
      var rain = document.getElementById('bg-rain');
      if (rain) rain.classList.toggle('on', !!RAINY[current]);
    },
    current: function () { return current; },
    title: function () { this.draw(TITLE_BG); isTitle = true; paintBloodFloor(); },
    rainy: RAINY,
    scenes: SCENES
  };
})();
