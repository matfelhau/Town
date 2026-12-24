// Legger bildene tett på arket. Hvert bilde klippes til det som synes, like bilder deler plass, og hver rute får den ledige plassen der den passer best.
// Størrelsen og fotpunktet bildet ble tegnet med, står fortsatt i ark.txt, så ingenting i spillet flytter seg
'use strict';

// Det som synes i bildet, med én tom piksel rundt når den finnes, så kanten jevnes ut som før
function synlig(u) {
  let x0 = u.b, y0 = u.h, x1 = -1, y1 = -1; for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (u.d[(y * u.b + x) * 4 + 3]) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; y1 = y; }
  if (x1 < 0) return { x: 0, y: 0, b: 1, h: 1 }; x0 = Math.max(0, x0 - 1); y0 = Math.max(0, y0 - 1); return { x: x0, y: y0, b: Math.min(u.b, x1 + 2) - x0, h: Math.min(u.h, y1 + 2) - y0 };
}

// Plass til ruter med b og h i et ark som er B bredt. Setter x og y på hver, og gir høyden. Ledig er de største ledige rektanglene, og de overlapper hverandre
function pakk(ruter, B) {
  let ledig = [{ x: 0, y: 0, b: B, h: 1 << 20 }], H = 0;
  for (const r of [...ruter].sort((a, b) => Math.max(b.b, b.h) - Math.max(a.b, a.h) || b.b * b.h - a.b * a.h)) {
    let best, bunn = Infinity, rest = Infinity;
    for (const l of ledig) if (r.b <= l.b && r.h <= l.h) { const n = Math.max(H, l.y + r.h), s = Math.min(l.b - r.b, l.h - r.h); if (n < bunn || n === bunn && s < rest) { best = l; bunn = n; rest = s; } }
    r.x = best.x; r.y = best.y; H = bunn; const nye = [], X = r.x + r.b, Y = r.y + r.h;
    ledig = ledig.filter(l => { const lx = l.x + l.b, ly = l.y + l.h; if (r.x >= lx || X <= l.x || r.y >= ly || Y <= l.y) return true;
      if (r.x > l.x) nye.push({ x: l.x, y: l.y, b: r.x - l.x, h: l.h }); if (X < lx) nye.push({ x: X, y: l.y, b: lx - X, h: l.h }); if (r.y > l.y) nye.push({ x: l.x, y: l.y, b: l.b, h: r.y - l.y }); if (Y < ly) nye.push({ x: l.x, y: Y, b: l.b, h: ly - Y }); return false; });
    const inni = (a, b) => a.x >= b.x && a.y >= b.y && a.x + a.b <= b.x + b.b && a.y + a.h <= b.y + b.h;
    nye.forEach((n, i) => { if (!ledig.some(l => inni(n, l)) && !nye.some((m, j) => j !== i && inni(n, m) && (j < i || !inni(m, n)))) ledig.push(n); });
  }
  return H;
}

// Gir hvert bilde i arket k (utsnittet av bildet) og sted (der utsnittet ligger). hele er navnene som ikke skal klippes. Gir høyden på arket
function legg(ark, B, hele) {
  const like = new Map(); for (const s of ark) {
    const k = s.k = hele.has(s.navn) ? { x: 0, y: 0, b: s.u.b, h: s.u.h } : synlig(s.u), biter = []; for (let y = 0; y < k.h; y++) biter.push(Buffer.from(s.u.d.buffer, s.u.d.byteOffset + ((k.y + y) * s.u.b + k.x) * 4, k.b * 4));
    const id = k.b + ' ' + k.h + ' ' + Buffer.concat(biter).toString('latin1'); if (!like.has(id)) like.set(id, { b: k.b + 2, h: k.h + 2 }); s.sted = like.get(id); // to tomme piksler mellom rutene, så nabobildet aldri synes i kanten
  }
  const H = pakk([...like.values()], B - 2); for (const r of like.values()) { r.x += 2; r.y += 2; } return H + 2; // ingen bilder helt ytterst, for der får ikke de tomme pikslene farge fra naboen (LesFil i Pensel.cpp)
}
module.exports = { legg, pakk, synlig };
