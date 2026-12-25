/* Garage Fire: an original. garage(pass) returns one trip through the song.
   Pass 0 has the intro; every later pass starts at the riff and gets newly drawn solos.
   Organ only: the left hand is the bass player, clusters and hammering are the drummer. */
const BPM = 174, REGS_G = { riff: 3, verse: 3, chorus: 0, solo: 1, rave: 0 };
function garage(pass) {
  let seed = 977 + pass * 7919; const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647, pick = a => a[Math.floor(rnd() * a.length)];
  const ev = [], au = []; let b = 0;
  const n = (p, l, ...k) => ev.push([p, l, k]), a = (p, k, v) => au.push([p, k, v]), bs = (p, l, k) => n(p, l, k);
  const smash = (p, l = .6, k = 71) => n(p, l, k, k + 1, k + 2, k + 3, k + 4, k + 5); // flat of the hand
  const lead = (p, l, k) => n(p, l, k);
  const g = (p, l, r) => n(p, l, r + (r < 45 ? 12 : 0), r + 7 + (r < 45 ? 12 : 0)); // root and fifth, low and rude
  const line = (p, s, up = 0, f = n) => { for (const [k, l] of s) { if (k) { const ks = [].concat(k).map(x => x + up); f === n ? n(p, l * .9, ...ks) : f(p, l * .92, ks[0]); } p += l; } };
  const run = (p, from, to, len) => { const c = Math.abs(to - from) + 1, s = Math.sign(to - from); for (let i = 0; i < c; i++) n(p + i * len / c, len / c * 1.5, from + s * i); };
  const trill = (p, len, x, y) => { for (let i = 0; i < len * 4; i++) n(p + i / 4, .21, i % 2 ? y : x); };

  // the riff: two bars, organ, fuzz and bass locked together
  const E = [52, 59, 64, 67], G = [55, 59, 62, 67], A = [57, 61, 64, 69], D = [54, 57, 62, 66];
  const HIT = [[0, .4, E, 40], [.5, .4, E, 40], [1.5, .4, G, 43], [2.5, .9, A, 45], [4, .4, E, 40], [4.5, .4, E, 40], [5.5, .4, D, 50 - 12], [6.5, .4, G, 43], [7, .7, D, 38]];
  const riff = (p, o = {}) => {
    const u = o.up || 0;
    if (!o.noOrgan) for (const [q, l, c] of HIT) n(p + q, l, ...c.map(x => x + u));
    if (o.noOrgan && !o.noGtr) for (const [q, l, , r] of HIT) g(p + q, l, r + u + (r + u < 40 ? 12 : 0), o.gv || 1);
    if (!o.noBass) [40, 40, 43, 45, 45, 45, 43, 42, 40, 40, 38, 38, 43, 43, 38, 39].forEach((k, i) => bs(p + i / 2, .42, k + u - (k + u > 47 ? 12 : 0), i % 2 ? .8 : 1));
  };
  const beat = p => smash(p, .7);
  // fills: hammer two keys, or a fistful, as fast as they will go
  const fill = (p, len) => { const m = Math.floor(rnd() * 3), c = pick([64, 71, 76]); if (m === 0) trill(p, len, c, c + 1); else if (m === 1) for (let i = 0; i < len * 4; i++) n(p + i / 4, .16, 59, 64, 67, 70); else for (let i = 0; i < len * 2; i++) smash(p + i / 2, .3, 60 + i * 2); };
  // the tune you would be shouting
  const V1 = [[0, .5], [71, .5], [71, .5], [74, .5], [76, 1.5], [74, .5], [71, 1], [69, .5], [67, .5], [69, .5], [71, 1.5]], V2 = [[0, .5], [71, .5], [71, .5], [74, .5], [76, .5], [79, 1], [76, .5], [74, .5], [71, .5], [0, 3]], V3 = [[0, .5], [79, .5], [79, .5], [76, .5], [74, 1], [71, 1], [69, .5], [67, .5], [64, 3]];
  const verse = (p, two) => {
    for (let i = 0; i < 4; i++) riff(p + i * 8, { gv: .8 }); beat(p, 8);
    line(p, V1); line(p + 8, V2); line(p + 16, V1); line(p + 24, V3);
    if (two) { line(p, V1.map(([k, l]) => [k && k - 12, l])); line(p + 16, V1.map(([k, l]) => [k && k - 12, l])); }
    line(p + 13, [[64, .5], [67, .5], [69, .5], [70, .5], [71, 1]], 0, lead); line(p + 29.5, [[71, .5], [70, .5], [69, .5], [67, .5], [64, .5]], 0, lead); fill(p + 30, 2);
  };
  const CH = [[55, 60, 64, 48], [57, 62, 66, 50], [56, 59, 64, 52], [56, 59, 64, 52], [55, 60, 64, 48], [57, 62, 66, 50], [54, 59, 63, 47], [54, 59, 63, 47]];
  const HOOK = [[79, 1], [79, .5], [76, 1], [74, .5], [72, 1], [78, 1], [78, .5], [74, 1], [69, .5], [74, 1], [76, 3], [79, .5], [80, .5], [[76, 80], 2], [0, 2], [79, 1], [79, .5], [76, 1], [74, .5], [72, 1], [78, 1], [81, 1], [78, 1], [74, 1], [75, 1.5], [78, .5], [83, 2], [83, 1], [81, 1], [78, 1], [75, 1]];
  const chorus = p => {
    beat(p, 8, 'chorus'); line(p, HOOK);
    CH.forEach(([x, y, z, r], i) => { for (let k = 0; k < 8; k++) { if (k % 4 !== 3) n(p + i * 4 + k / 2, .3, x, y, z); bs(p + i * 4 + k / 2, .42, (k === 7 ? r + 7 : r) - (r > 47 ? 12 : 0)); } for (const [q, l] of [[0, 1.4], [1.5, .9], [2.5, 1.4]]) g(p + i * 4 + q, l, r - (r > 51 ? 12 : 0), .9); });
    fill(p + 14, 2); fill(p + 30, 2);
  };

  // solo licks, one bar each
  const L = [
    p => line(p, [[76, .5], [79, .5], [76, .5], [74, .5], [71, 1], [74, .5], [76, .5]]),
    p => line(p, [[81, .5], [82, .5], [81, .5], [79, .5], [76, 1], [0, 1]]),
    p => line(p, [[[76, 83], .5], [[76, 83], .5], [0, .5], [[76, 83], .5], [[74, 82], .5], [[74, 81], .5], [[71, 79], 1]]),
    p => trill(p, 3.5, 76, 79),
    p => line(p, [[79, 1], [78, .5], [77, .5], [76, 1.5], [74, .5]]),
    p => { for (let i = 0; i < 4; i++) line(p + i, [[71, .25], [74, .25], [76, .5]]); },
    p => line(p, [[83, 1.5], [81, .5], [79, .5], [76, .5], [74, .5], [76, .5]]),
    p => line(p, [[0, .5], [76, .5], [0, .5], [76, .5], [0, .5], [79, .5], [76, .5], [74, .5]]),
    p => line(p, [[64, .5], [67, .5], [69, .5], [70, .5], [71, .5], [74, .5], [76, 1]]),
    p => { run(p, 84, 60, 1); n(p + 1, 2.7, 76); n(p + 2, 1.7, 79); },
    p => line(p, [83, 81, 79, 81, 79, 76, 79, 76, 74, 76, 74, 71].map(k => [k, 1 / 3])),
    p => { for (let i = 0; i < 8; i++) if (i !== 3 && i !== 6) n(p + i / 2, .25, 71, 76, 79); },
    p => line(p, [[[75, 76], .5], [79, .5], [[75, 76], .5], [74, .5], [71, .5], [70, .5], [69, .5], [67, .5]]),
    p => { trill(p, 2, 82, 83); line(p + 2, [[81, .5], [79, .5], [76, 1]]); }
  ];
  const solo = (p, bars) => { let last = -1; const draw = () => { let i; do i = Math.floor(rnd() * L.length); while (i === last); last = i; return i; }; for (let i = 0; i < bars; i += 4) { const x = draw(), y = draw(), z = draw(); [x, y, x, z].forEach((k, j) => L[k](p + (i + j) * 4)); } };
  const reg = (p, r) => a(Math.max(0, p - .06), 'reg', r);

  // ---- the arrangement ----
  a(0, 'vd', 20); a(0, 'rot', 0); reg(0, 3);
  if (!pass) { // organ alone, then everybody
    riff(0, { noBass: 1 }); smash(6.2, .5); riff(8); fill(14, 2); b = 16;
  }
  riff(b); riff(b + 8); beat(b, 4); fill(b + 14, 2); b += 16;
  verse(b); b += 32; verse(b, 1); b += 32;
  reg(b, 0); chorus(b); b += 32;
  reg(b, 3); riff(b); beat(b, 2); fill(b + 6, 2); b += 8;
  verse(b, 1); b += 32; reg(b, 0); chorus(b); b += 32;
  // organ solo: eight bars on the riff, eight up a fourth, eight home
  reg(b, 1); a(b, 'vd', 32); for (let i = 0; i < 12; i++) riff(b + i * 8, { noOrgan: 1, up: i > 3 && i < 8 ? 5 : 0 }); for (let i = 0; i < 3; i++) { beat(b + i * 32, 8, i === 2 ? 'chorus' : 'verse'); fill(b + i * 32 + 30, 2); } solo(b, 22); trill(b + 88, 4, 76, 79); run(b + 92, 60, 84, 4); b += 96;
  // break: left hand alone, with slaps
  reg(b, 4); a(b, 'vd', 45);
  for (let i = 0; i < 4; i++) { const p = b + i * 8; riff(p, { noOrgan: 1, noGtr: 1 }); for (const h of i > 1 ? [1, 3, 5, 7] : [3, 7]) smash(p + h, .3, 57 + i * 3); const k = pick([76, 79, 83]); n(p + 3.5, .3, k, k - 5); n(p + 6.5, .3, k - 1, k - 6); n(p + 7, .4, k, k - 5); if (i) lead(p + 4, 3, 52 + pick([0, 7, 12])); }
  b += 32;
  // climb: the riff shape walks up in half steps until it bursts
  reg(b, 11); for (let i = 0; i < 8; i++) { const p = b + i * 2; for (const h of [0, .5, 1, 1.5]) { n(p + h, .3, 52 + i, 59 + i, 64 + i); bs(p + h, .42, 40 + i); } g(p, 1.8, 40 + i); } run(b + 14, 60, 84, 2); b += 16;
  reg(b, 0); a(b, 'vd', 24); chorus(b); b += 32;
  // rave-up on one chord
  reg(b, 1); a(b, 'vd', 38); a(b, 'rot', 2);
  for (let i = 0; i < 16; i++) { const p = b + i * 4, up = i > 11 ? (i - 11) % 4 : 0; for (let k = 0; k < 8; k++) { bs(p + k / 2, .42, [40, 40, 52, 40, 43, 45, 46, 47][k] + up, 1); } for (const [q, r] of [[0, 40], [1, 40], [1.5, 43], [2.5, 45], [3.5, 43]]) g(p + q, .8, r + up, 1); if (i % 2) n(p + 3, .4, 52 + up, 59 + up, 64 + up); }
  for (let i = 0; i < 2; i++) { beat(b + i * 32, 8, 'rave'); fill(b + i * 32 + 30, 2); }
  solo(b, 12); trill(b + 48, 4, 76, 79); trill(b + 52, 4, 77, 80); trill(b + 56, 4, 78, 81); trill(b + 60, 2, 79, 82); run(b + 62, 84, 48, 2); b += 64;
  // two stops and straight back into the riff
  a(b, 'rot', 0); reg(b, 3); for (const h of [0, 1.5, 4]) { n(b + h, .35, 40, 52, 59, 64, 68, 74); g(b + h, .5, 40, 1.2); bs(b + h, .4, 40); } run(b + 5, 48, 84, 1); fill(b + 5, 3); b += 8;
  const s = 60 / BPM, hu = () => (rnd() - .5) * .009; // a hair of human slop
  return { len: b * s, reg: 3, notes: ev.map(([p, l, k]) => [p * s + Math.max(0, hu()), l * s, k]), moves: au.map(([p, k, v]) => [p * s, k, v]) };
}
// notes on a shared key: hold until the last part lets go, lift briefly before a re-strike
function flatten(T, at) {
  const q = [], by = {};
  for (const [p, l, k] of T.notes) for (const x of k) (by[x] = by[x] || []).push([p, p + l]);
  for (const x in by) { const s = by[x].sort((m, w) => m[0] - w[0]); s.forEach((m, j) => { const y = s[j + 1]; if (y && y[0] < m[0] + .025) { y[1] = Math.max(y[1], m[1]); return; } if (y && y[0] < m[1] + .012) { if (m[1] > y[1]) y[1] = m[1]; m[1] = Math.max(m[0] + .02, y[0] - .012); } q.push([m[0] + at, 1, +x], [Math.min(m[1], T.len - .012) + at, 0, +x]); }); }
  return q.sort((m, w) => m[0] - w[0] || m[1] - w[1]);
}
