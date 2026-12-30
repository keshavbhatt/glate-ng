// Layout check for the mock kit, run in the page. Open any ds page with ?audit=1 and the findings
// are written to <pre id="audit">. ds/check-layout.sh runs it over every page, theme, mood and
// text size. It looks for the flaws a grab hides at small size: cut text with no tooltip, parts
// that overlap or leave their container, highlights that touch, icons off the first line of their
// words or touching them, clipped focus rings, wrapped button labels.
(function () {
  "use strict";
  const out = [];
  const R = e => e.getBoundingClientRect();
  const vis = e => { const r = R(e); return r.width > 0 && r.height > 0; };
  const name = e => (e.className && e.className.baseVal !== undefined ? "svg" : (e.tagName.toLowerCase() + "." + String(e.className).trim().split(/\s+/).join("."))) + " \"" + (e.textContent || "").trim().slice(0, 40) + "\"";
  const add = (kind, e, extra) => out.push(kind + ": " + name(e) + (extra ? " " + extra : ""));
  const firstLine = e => { const w = document.createTreeWalker(e, NodeFilter.SHOW_TEXT); let n; while ((n = w.nextNode())) { if (n.textContent.trim()) { const r = document.createRange(); r.selectNodeContents(n); const rs = r.getClientRects(); if (rs.length) return rs[0]; } } return null; };
  function run() {
    const root = document.getElementById("ds-root"); if (!root) return;
    const all = [...root.querySelectorAll(".ds *")].filter(e => vis(e) && !e.closest("svg"));
    for (const e of all) {
      const cs = getComputedStyle(e);
      // 1. cut text must carry the whole of it in a tooltip
      if (cs.overflow !== "visible" && cs.textOverflow === "ellipsis" && e.scrollWidth > e.clientWidth + 1 && !e.closest("[title]")) add("cut text without tooltip", e);
      // 2. text clipped with no ellipsis at all
      if ((cs.overflowX === "hidden") && cs.textOverflow !== "ellipsis" && e.children.length === 0 && e.scrollWidth > e.clientWidth + 1 && !e.closest("[title]")) add("clipped text", e);
      // 3. a part leaves its container sideways
      const box = e.parentElement && e.parentElement.closest(".k-win, .k-sheet, .k-card, .k-side, .k-menu, .k-toast, .k-rail, .k-toolbar, .spec > div, .flow > div, .stage");
      if (box && !e.closest(".k-scrim") && cs.position !== "absolute" && !e.matches(".k-ring")) { const a = R(e), b = R(box); const scroll = e.closest("[style*='overflow-x:auto']"); if ((a.right > b.right + 1 || a.left < b.left - 1) && !(box.classList.contains("stage") && scroll)) add("leaves its container sideways", e, "by " + Math.round(Math.max(a.right - b.right, b.left - a.left)) + "px in " + box.className.split(" ").slice(0, 2).join(".")); }
      // 4. a button label that wraps
      if (e.classList.contains("k-btn") && !e.classList.contains("link")) { const s = e.querySelector("span"); if (s && s.getClientRects().length > 1) add("button label wraps", e); }
      // 5. focus ring clipped by a clipping ancestor
      if (e.classList.contains("is-focus") && cs.outlineStyle !== "none") { let p = e.parentElement; const a = R(e); while (p && !p.classList.contains("stage")) { const ps = getComputedStyle(p); if (ps.overflow !== "visible") { const b = R(p); if (a.left - 4 < b.left || a.right + 4 > b.right || a.top - 4 < b.top || a.bottom + 4 > b.bottom) { add("focus ring clipped", e, "by " + p.className); break; } } p = p.parentElement; } }
    }
    // 6. siblings that overlap, and highlighted neighbours that touch
    const hl = e => e.matches(".on, .is-hover, .is-pressed, .k-card, .k-badge, .k-btn, .k-input, .k-note, .k-tip, .k-toast, .k-sheet, .k-kbd, .k-pro");
    for (const p of [root, ...all]) {
      // links in running text wrap with it, so their boxes may share lines; the two parts of a split button meet 1 px apart by design
      const kids = p.closest && p.closest("svg") ? [] : [...p.children].filter(k => vis(k) && getComputedStyle(k).position !== "absolute" && !k.matches(".caret, .k-scrim, .k-drop, br, .k-a"));
      const joined = p.matches && p.matches(".k-split");
      for (let i = 0; i < kids.length; i++) for (let j = i + 1; j < kids.length; j++) {
        const a = R(kids[i]), b = R(kids[j]);
        const ox = Math.min(a.right, b.right) - Math.max(a.left, b.left), oy = Math.min(a.bottom, b.bottom) - Math.max(a.top, b.top);
        if (ox > 1 && oy > 1) add("siblings overlap", kids[i], "with " + name(kids[j]) + " by " + Math.round(ox) + "x" + Math.round(oy));
        else if (j === i + 1 && !joined && hl(kids[i]) && hl(kids[j]) && ((ox > 1 && oy > -1.5) || (oy > 1 && ox > -1.5))) add("neighbours touch", kids[i], "and " + name(kids[j]));
      }
    }
    // table rows: highlighted rows must stand apart
    for (const tr of root.querySelectorAll(".k-table tr")) { const n = tr.nextElementSibling; if (n && tr.matches(".on, .is-hover") && n.matches(".on, .is-hover")) { const a = R(tr.cells[0]), b = R(n.cells[0]); if (b.top - a.bottom < 1.5) add("neighbours touch", tr); } }
    // 7. an icon beside words: on the middle of their first line, 6 px away or more
    for (const ic of root.querySelectorAll(".ds .k-ic, .ds .k-ring")) {
      if (!vis(ic)) continue; const p = ic.parentElement; const sib = ic.nextElementSibling || ic.previousElementSibling;
      if (!sib || !vis(sib) || !sib.textContent.trim() || sib.matches(".k-ic, .k-btn, .k-kbd")) continue;
      const fl = firstLine(sib); if (!fl) continue; const b0 = R(ic), cx = b0.left + b0.width / 2, cy = b0.top + b0.height / 2;
      const a = { left: cx - ic.clientWidth / 2 - 2 * ic.classList.contains("k-ring"), right: cx + ic.clientWidth / 2 + 2 * ic.classList.contains("k-ring"), top: cy - b0.height / 2, height: b0.height };
      if (fl.left < a.left) { if (ic.matches(".k-ring") || p.matches(".k-row, .k-mi, .k-btn, th")) continue; }
      if (getComputedStyle(p).flexDirection === "column") continue;
      const dy = (a.top + a.height / 2) - (fl.top + fl.height / 2);
      const gap = fl.left >= a.right ? fl.left - a.right : a.left - fl.right;
      if (Math.abs(dy) > 1.6 && a.height <= fl.height * 1.6) add("icon off the first line", p, "by " + dy.toFixed(1) + "px");
      if (gap >= 0 && gap < 5.5) add("icon too close to its words", p, gap.toFixed(1) + "px");
    }
    // 8. icon-only buttons need a tooltip; every sheet needs a named Close
    for (const b of root.querySelectorAll(".ds .k-btn")) if (!b.textContent.trim() && !b.title) add("icon button without tooltip", b);
    for (const s of root.querySelectorAll(".ds .k-sheet")) if (![...s.querySelectorAll(".k-btn")].some(b => /^(Close|Cancel|Back|Not now)/.test(b.textContent.trim()))) add("sheet without a way out named in words", s);
    // 9. solid parts anywhere on one stage never overlap (a long button over its neighbour, a tooltip under a toast)
    for (const stg of root.querySelectorAll(".stage")) {
      const solid = [...stg.querySelectorAll(".k-btn, .k-input, .k-badge, .k-seg, .k-tip, .k-toast, .k-sheet, .k-menu, .k-note, .k-row, .k-card, .k-path, .k-line, .k-opt, .k-switch")].filter(e => vis(e) && !e.closest(".k-scrim") && !e.closest(".k-win .k-win"));
      const rs = solid.map(e => { const r = R(e); const c = { left: r.left, right: r.right, top: r.top, bottom: r.bottom }; for (let p = e.parentElement; p && p !== stg; p = p.parentElement) { if (getComputedStyle(p).overflow !== "visible") { const q = R(p); c.left = Math.max(c.left, q.left); c.right = Math.min(c.right, q.right); c.top = Math.max(c.top, q.top); c.bottom = Math.min(c.bottom, q.bottom); } } return c; });
      for (let i = 0; i < solid.length; i++) for (let j = i + 1; j < solid.length; j++) {
        if (solid[i].contains(solid[j]) || solid[j].contains(solid[i])) continue;
        const a = rs[i], b = rs[j];
        const ox = Math.min(a.right, b.right) - Math.max(a.left, b.left), oy = Math.min(a.bottom, b.bottom) - Math.max(a.top, b.top);
        if (ox > 1 && oy > 1) add("parts overlap", solid[i], "with " + name(solid[j]) + " by " + Math.round(ox) + "x" + Math.round(oy));
      }
    }
    const pre = document.createElement("pre"); pre.id = "audit"; pre.textContent = [...new Set(out)].join("\n"); document.body.appendChild(pre);
  }
  const safe = () => { try { run(); } catch (err) { const pre = document.createElement("pre"); pre.id = "audit"; pre.textContent = "check failed: " + err.message; document.body.appendChild(pre); } };
  window.addEventListener("load", () => setTimeout(safe, 300));
})();
