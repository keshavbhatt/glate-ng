/* Ktechpit design system: mock kit. Each part is drawn by one function here, so two mocks can
   never draw the same part differently. Pages build their markup from these and from ds.css.
   Load icons.js first. */
(function () {
  "use strict";
  const esc = s => String(s).replace(/&/g, "&amp;").replace(/</g, "&lt;");
  const cls = (...a) => a.filter(Boolean).join(" ");
  const st = s => (s ? " is-" + s : "");

  /* ---- colour: the accent family from one brand colour (the Qt module does the same sums) ---- */
  const h2r = h => [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16));
  const r2h = r => "#" + r.map(v => Math.round(v).toString(16).padStart(2, "0")).join("").toUpperCase();
  const lum = h => { const [a, b, c] = h2r(h).map(v => { v /= 255; return v <= .03928 ? v / 12.92 : ((v + .055) / 1.055) ** 2.4; }); return .2126 * a + .7152 * b + .0722 * c; };
  const contrast = (a, b) => { const x = lum(a), y = lum(b); return (Math.max(x, y) + .05) / (Math.min(x, y) + .05); };
  const mix = (a, b, t) => { const x = h2r(a), y = h2r(b); return r2h(x.map((v, i) => v + (y[i] - v) * t)); };
  const PANEL = { light: "#FFFFFF", dark: "#1F2125" };
  const WHITE = "#FFFFFF", BLACK = "#000000", INK = "#0E1012";
  function deriveAccent(brand, theme, bright, onDark) {
    const dark = theme === "dark";
    const soft = mix(PANEL[theme], brand, dark ? .24 : .12);
    let accent = dark && onDark ? onDark : brand, i = 0;
    while (contrast(accent, soft) < 4.5 && i++ < 40) accent = mix(accent, dark ? WHITE : BLACK, .04);
    let strong = brand; i = 0;
    while (contrast(strong, WHITE) < 4.5 && i++ < 3) strong = mix(strong, BLACK, .04);
    let on = WHITE;
    if (contrast(strong, WHITE) < 4.5) { strong = brand; on = INK; }
    if (bright === "always" && !dark) { strong = onDark || mix(brand, WHITE, .3); on = INK; }
    if (bright && dark) { strong = accent; on = INK; }
    const hover = mix(strong, on === WHITE ? BLACK : WHITE, on === WHITE ? .12 : .2);
    const pressed = mix(strong, on === WHITE ? BLACK : WHITE, on === WHITE ? .22 : .32);
    return { accent, strong, hover, pressed, soft, on };
  }
  const accentVars = (b, theme, mood) => { const a = deriveAccent(b[1], theme, mood === "stage" ? "always" : mood === "bold", b[2]);
    return `--accent:${a.accent};--accent-strong:${a.strong};--accent-hover:${a.hover};--accent-pressed:${a.pressed};--accent-soft:${a.soft};--accent-text:${a.on}` + (b[3] ? `;--danger:${b[3][theme][0]};--danger-soft:${b[3][theme][1]};--danger-strong:${b[3][theme][2]}` : ""); };

  const BRANDS = { invoicedesk: ["Invoice Desk", "#0F7F5F", "#3FC28F"], pdfsumo: ["PDF Sumo", "#D32F2F", "#FF6B66", { light: ["#A3196F", "#F8E3EF", "#A3196F"], dark: ["#F07ACB", "#44263A", "#B5307F"] }], omnidict: ["Omnidict", "#1C71D8", "#62A0EA"],
    resumedesk: ["ResumeDesk", "#0B6E63", "#4FD1C1"], nightflap: ["NightFlap", "#B86E12", "#E9A13B"], paraphrase: ["Paraphrase", "#2747C9", "#9DB0FF"] };

  /* ---- parts ---- */
  const icon = (name, size) => { const p = (window.DS_ICONS || {})[name]; return `<svg class="${cls("k-ic", size)}" viewBox="0 0 24 24" aria-hidden="true">${p || ""}</svg>`; };
  const ring = size => `<i class="${cls("k-ring", size)}"></i>`;
  const kbd = k => `<span class="k-kbd">${esc(k)}</span>`;
  const tipAttr = (tip, key) => tip ? ` title="${esc(tip)}${key ? " (" + esc(key) + ")" : ""}"` : "";

  /* A button. kind: "", primary, danger, flat, link. An icon-only button must carry tip. */
  function btn(label, o = {}) {
    const inner = (o.state === "busy" ? ring() : (o.icon ? icon(o.icon) : "")) + (label ? `<span>${esc(label)}</span>` : "") + (o.trail ? icon(o.trail) : "") + (o.pro ? pro() : "");
    return `<button type="button" class="${cls("k-btn", o.kind, o.size, !label && "icon")}${st(o.state)}"${tipAttr(o.tip, o.key)}${!label ? ` aria-label="${esc(o.tip || "")}"` : ""}${o.w ? ` style="width:${o.w}"` : ""}>${inner}</button>`;
  }
  /* A text field with its label above, its help or its error below. */
  function input(o = {}) {
    const v = o.value != null && o.value !== "" ? `<span class="v"${o.area ? "" : ` title="${esc(o.value)}"`}>${esc(o.value)}</span>${o.state === "focus" && !o.area ? '<i class="caret"></i>' : ""}` : `${o.state === "focus" && !o.area ? '<i class="caret first"></i>' : ""}<span class="v ph">${esc(o.placeholder || "")}</span>`;
    return `<div class="${cls("k-input", o.area && "area", o.num && "num")}${st(o.state)}"${o.w ? ` style="width:${o.w}"` : ""}>${o.lead ? icon(o.lead) : ""}${v}${o.kbd ? kbd(o.kbd) : ""}${o.trail || ""}</div>`;
  }
  function field(o = {}) {
    return `<div class="k-field"${o.w ? ` style="width:${o.w}"` : ""}>${o.label ? `<label>${esc(o.label)}</label>` : ""}${o.combo ? combo(o) : input(Object.assign({}, o, { w: null }))}${o.error ? line("bad", o.error) : (o.help ? `<span class="help">${esc(o.help)}</span>` : "")}</div>`;
  }
  const combo = (o = {}) => input(Object.assign({}, o, { w: o.combo ? null : o.w, trail: `<span class="chev">${icon("chevron-down")}</span>` }));
  const search = (placeholder, o = {}) => input(Object.assign({ lead: "search", placeholder, trail: o.value ? btn("", { kind: "flat", icon: "x", tip: "Clear search", key: "Esc" }) : "" }, o));
  function seg(names, on, o = {}) {
    return `<div class="${cls("k-seg", o.size, o.full && "full")}${st(o.state)}" role="tablist">${names.map((n, i) => `<span class="${cls(i === on && "on", i === o.hover && "is-hover")}">${o.icons ? icon(o.icons[i]) : ""}${esc(n)}</span>`).join("")}</div>`;
  }
  function check(label, v, o = {}) {
    return `<div class="${cls("k-opt", o.radio && "radio", v === true && "on", v === "mixed" && "mixed")}${o.state && o.state !== "focus" ? st(o.state) : ""}"><span class="${cls("box", o.state === "focus" && "is-focus")}">${v === true && !o.radio ? icon("check") : (v === "mixed" ? icon("minus") : "")}</span><span>${esc(label)}${o.sub ? `<span class="sub">${esc(o.sub)}</span>` : ""}</span></div>`;
  }
  const radio = (label, v, o = {}) => check(label, v, Object.assign({ radio: true }, o));
  function sw(label, on, o = {}) {
    return `<div class="${cls("k-switch", on && "on")}${o.state && o.state !== "focus" ? st(o.state) : ""}"><span class="txt">${esc(label)}${o.pro ? " " + pro() : ""}${o.sub ? `<span class="sub">${esc(o.sub)}</span>` : ""}</span><span class="${cls("sw", o.state === "focus" && "is-focus")}"></span></div>`;
  }
  const badge = (text, kind) => `<span class="${cls("k-badge", kind)}">${esc(text)}</span>`;
  const pro = () => `<span class="k-pro" title="Part of Pro">Pro</span>`;
  /* kind: "" (a note), warn, bad, ok, busy. Words always; the icon never stands alone. */
  function line(kind, text, o = {}) {
    const ic = kind === "busy" ? ring() : icon(o.icon || { warn: "triangle-alert", bad: "circle-alert", ok: "circle-check" }[kind] || "info");
    return `<div class="${cls("k-line", kind)}">${ic}<span>${esc(text)}${o.action ? " " + btn(o.action, { kind: "link" }) : ""}</span></div>`;
  }
  function note(kind, text, o = {}) {
    return `<div class="${cls("k-note", kind)}">${icon({ warn: "triangle-alert", bad: "circle-alert", ok: "circle-check" }[kind] || "info")}<span class="grow">${text}</span>${o.action ? btn(o.action, { size: "sm" }) : ""}</div>`;
  }
  const busy = (text, o = {}) => `<div class="${cls("k-busy", o.center && "center")}">${ring(o.center ? "lg" : "")}<span>${esc(text)}</span></div>`;
  /* The count sits beside the words when both fit on one line, else under them. o.ring: a ring before the words. */
  function progress(pct, words, count, o = {}) {
    return `<div class="${cls("k-progress", pct == null && "unknown")}"${o.w ? ` style="width:${o.w}"` : ""}><div class="words">${o.ring ? ring() : ""}<div class="wc"><span>${esc(words)}</span>${count ? `<span>${esc(count)}</span>` : ""}</div></div><div class="trk"><i${pct != null ? ` style="width:${pct}%"` : ""}></i></div></div>`;
  }
  /* A list row. o: icon | thumb | tile, title, sub, subKind, meta, amount, badge, actions (html), grip, state, on. */
  function row(o = {}) {
    const lead = o.thumb ? `<span class="thumb">${o.thumb === true ? "" : icon(o.thumb)}</span>` : o.tile ? `<span class="tile">${o.tile.length <= 2 ? esc(o.tile) : icon(o.tile)}</span>` : o.icon ? `<span class="lead">${icon(o.icon)}</span>` : "";
    const sub = o.subBusy ? `<span>${esc(o.subBusy)}</span>` : (o.sub ? `<span class="${cls(o.subKind, o.wrap && "wrap")}" title="${esc(o.sub)}">${esc(o.sub)}</span>` : "");
    return `<div class="${cls("k-row", (o.sub || o.subBusy) && "two", o.on && "on", o.flush && "flush")}${st(o.state)}">${o.grip ? `<span class="grip" title="Drag to reorder">${icon("grip-vertical")}</span>` : ""}${lead}<span class="txt"><b title="${esc(o.title)}">${esc(o.title)}</b>${sub}</span>${o.busy ? ring() : ""}${o.meta ? `<span class="meta">${esc(o.meta)}</span>` : ""}${o.amount ? `<span class="amt">${esc(o.amount)}</span>` : ""}${o.badge || ""}${o.actions ? `<span class="acts">${o.actions}</span>` : ""}</div>`;
  }
  /* cols: [{t, r (right), m (muted), e (elide)}], rows: arrays of html; o.on, o.hover: row index. */
  function table(cols, rows, o = {}) {
    const c = (col, v, tag) => `<${tag} class="${cls(col.r && "r", tag === "td" && col.m && "m", tag === "td" && col.e && "e")}"${tag === "td" && col.e ? ` title="${v}"` : ""}>${v}</${tag}>`;
    return `<table class="k-table"><tr>${cols.map(k => c(k, esc(k.t) + (k.sort ? icon("arrow-down") : ""), "th")).join("")}</tr><tr class="gap"><td colspan="${cols.length}"></td></tr>${rows.map((r, i) => `<tr class="${cls(i === o.on && "on", i === o.hover && "is-hover")}">${r.map((v, j) => c(cols[j], v, "td")).join("")}</tr>`).join("")}</table>`;
  }
  function card(body, o = {}) {
    const hd = o.title ? `<div class="hd"><span class="t-heading">${esc(o.title)}</span>${o.link ? btn(o.link, { kind: "link" }) : ""}</div>` : "";
    return `<div class="${cls("k-card", o.cls)}${st(o.state)}"${o.style ? ` style="${o.style}"` : ""}>${hd}${body}</div>`;
  }
  const stat = (k, n, s, bad) => `<div class="k-card k-stat"><span class="k">${esc(k)}</span><span class="${cls("n", bad && "bad")}">${esc(n)}</span><span class="s">${esc(s)}</span></div>`;
  /* items: {t, icon, key, on, bad, state} | {hd} | "-" */
  function menu(items, o = {}) {
    return `<div class="k-menu" role="menu"${o.w ? ` style="width:${o.w}"` : ""}>${items.map(m => m === "-" ? "<hr>" : m.hd ? `<div class="hd">${esc(m.hd)}</div>` :
      `<div class="${cls("k-mi", m.on && "on", m.bad && "bad")}${st(m.state)}">${m.on ? icon("check", "tick") : icon(m.icon || "")}<span>${esc(m.t)}</span>${m.pro ? pro() : ""}${m.key ? `<span class="sc">${esc(m.key)}</span>` : ""}</div>`).join("")}</div>`;
  }
  const tip = (text, key) => `<span class="k-tip">${esc(text)}${key ? kbd(key) : ""}</span>`;
  function toast(text, o = {}) {
    return `<div class="${cls("k-toast", o.kind)}" role="status">${icon(o.kind === "bad" ? "circle-alert" : "circle-check")}<span class="msg">${esc(text)}</span>${o.action ? btn(o.action, { kind: "link" }) : ""}${btn("", { kind: "flat", size: "sm", icon: "x", tip: "Dismiss" })}</div>`;
  }
  /* A sheet: title row with its Close, the body, and the foot (a note at the left, Cancel, then the main button). */
  function sheet(o = {}) {
    const f = o.foot;
    const ft = f ? `<div class="ft"><span class="lead">${f.lead || ""}</span>${f.cancel ? btn(f.cancel === true ? "Cancel" : f.cancel, { state: f.cancelFocus ? "focus" : "" }) : ""}${f.primary ? btn(f.primary, { kind: f.danger ? "danger" : "primary", state: f.state, icon: f.icon }) : ""}${f.close ? btn("Close") : ""}</div>` : "";
    return `<div class="k-sheet" role="dialog" style="width:${o.w || "calc(480px * var(--k))"}${o.h ? ";height:" + o.h : ""}"><div class="hd"><span class="t-heading elide">${esc(o.title)}</span>${o.extra || ""}${btn("", { kind: "flat", icon: "x", tip: "Close", key: "Esc" })}</div><div class="bd"${o.bodyStyle ? ` style="${o.bodyStyle}"` : ""}>${o.body || ""}</div>${ft}</div>`;
  }
  function empty(o = {}) {
    return `<div class="${cls("k-empty", o.kind)}">${o.busy ? ring("lg") : `<span class="disc">${icon(o.icon || "file", "lg")}</span>`}<span class="t-heading">${esc(o.title)}</span>${o.text ? `<p>${esc(o.text)}</p>` : ""}${o.extra || ""}${o.actions ? `<div class="acts">${o.actions}</div>` : ""}</div>`;
  }
  const midElide = (s, n) => s.length <= n ? s : s.slice(0, Math.ceil(n / 2) - 1) + "..." + s.slice(s.length - Math.floor(n / 2));
  function path(p, o = {}) {
    return `<div class="k-path">${icon("folder")}<span class="p" title="${esc(p)}">${(i => `<span class="a">${esc(p.slice(0, i))}</span><span class="b">${esc(p.slice(i))}</span>`)(p.replace(/\/+$/, "").lastIndexOf("/"))}</span>${btn("", { kind: "flat", size: "sm", icon: "copy", tip: "Copy path" })}${o.copyOnly ? "" : btn("", { kind: "flat", size: "sm", icon: "folder-open", tip: "Show in folder" })}</div>`;
  }
  const tabs = (names, on, o = {}) => `<div class="k-tabs" role="tablist">${names.map((n, i) => `<span class="${cls(i === on && "on", i === o.hover && "is-hover", i === o.off && "is-disabled")}">${esc(n)}</span>`).join("")}</div>`;
  /* items: {t, icon, on, badge} | "-" (a gap between groups) | "~" (push the rest to the bottom) */
  function rail(o = {}) {
    return `<nav class="${cls("k-rail", o.folded && "folded")}"><div class="k-brand"><i>${icon(o.mark || "file-text")}</i><span>${esc(o.app)}</span></div>${o.items.map(m => m === "-" ? '<div class="sp"></div>' : m === "~" ? '<div class="grow"></div>' :
      `<div class="${cls("k-nav", m.on && "on")}${st(m.state)}" title="${esc(m.t)}">${icon(m.icon, "nav")}<span>${esc(m.t)}</span>${m.badge ? badge(m.badge, "count") : ""}</div>`).join("")}${o.foot ? `<div class="foot"><b class="elide">${esc(o.foot[0])}</b><span><i></i>${esc(o.foot[1])}</span></div>` : ""}</nav>`;
  }
  const head = (title, o = {}) => `<div class="k-head"><div class="ttl"><h1 class="t-title elide">${esc(title)}</h1>${o.sub ? `<div class="sub">${esc(o.sub)}</div>` : ""}</div>${o.actions || ""}</div>`;
  /* The app window, without the desktop's own title bar. o: w, h, rail, main (html), overlay (html in a scrim). */
  function win(o = {}) {
    return `<div class="k-win" style="width:${o.w || 1180}px;height:${o.h || 720}px;max-width:none">${o.rail || ""}${o.columns || `<div class="k-main">${o.main || ""}${o.overlay ? `<div class="${cls("k-scrim", o.overlayAt)}">${o.overlay}</div>` : ""}</div>`}${o.side || ""}${o.winOverlay ? `<div class="${cls("k-scrim", o.winOverlayAt)}">${o.winOverlay}</div>` : ""}${o.drop || ""}</div>`;
  }
  /* The drop target: washes the whole window (pass it to win as o.drop). o.cannot: the files cannot be taken. */
  const drop = (title, text, o = {}) => `<div class="${cls("k-drop", o.cannot && "cannot")}" role="status"><div class="box">${icon(o.cannot ? "ban" : "download", "lg")}<span class="t-heading">${esc(title)}</span>${text ? `<span class="t-muted">${esc(text)}</span>` : ""}</div></div>`;

  /* A split button: the usual action at a click, and an arrow with a menu of other ways to do the same thing.
     o: icon, kind, size, tip, key, state (main part), more (the arrow's tooltip, required), moreState. */
  function split(label, o = {}) {
    if (!o.more) throw new Error("ds.split: the arrow needs its tooltip (o.more)");
    return `<span class="k-split">${btn(label, { icon: o.icon, kind: o.kind, size: o.size, tip: o.tip, key: o.key, state: o.state })}${btn("", { icon: "chevron-down", kind: o.kind, size: o.size, tip: o.more, state: o.moreState || (o.state === "disabled" ? "disabled" : "") })}</span>`;
  }
  /* A menu opened under its button, their right edges in line. */
  const under = (button, m) => `<span class="k-under">${button}${m}</span>`;
  /* A number box: looks like a text field, with small step arrows at its end. o: value, state, w, up/down: "hover" | "off". */
  function num(o = {}) {
    const step = (dir, s) => `<i class="${cls(s === "hover" && "is-hover", s === "off" && "off")}" title="${dir === "up" ? "Step up (Up)" : "Step down (Down)"}">${icon(dir === "up" ? "chevron-up" : "chevron-down")}</i>`;
    return `<div class="${cls("k-input", "k-num")}${st(o.state)}"${o.w ? ` style="width:${o.w}"` : ""}><span class="v">${esc(o.value)}</span>${o.state === "focus" ? '<i class="caret"></i>' : ""}<span class="steps">${step("up", o.up)}${step("down", o.down)}</span></div>`;
  }
  const numField = (o = {}) => `<div class="k-field"${o.fw ? ` style="width:${o.fw}"` : ""}>${o.label ? `<label>${esc(o.label)}</label>` : ""}${num(o)}${o.error ? line("bad", o.error) : (o.help ? `<span class="help">${esc(o.help)}</span>` : "")}</div>`;
  /* The details of one thing: [name, value] pairs. Values cut at the end with the whole in a tooltip. */
  const details = rows => `<div class="k-details">${rows.map(([n, v]) => `<div><span class="n">${esc(n)}</span><span class="v" title="${esc(v)}">${esc(v)}</span></div>`).join("")}</div>`;
  /* An icon tile: 28 beside a toolbar's title, 36 in a row, 56 in About. brand: the app's mark in the app colour. */
  const tile = (name, side = 36, brand) => `<span class="${cls("k-tile", side >= 48 && "large", brand && "brand")}" style="--side:${side}px">${icon(name, side >= 48 ? "lg" : "")}</span>`;
  /* The app's mark and name, at the left end of the toolbar of an app without a rail. */
  const brandMark = (app, mark, o = {}) => `<span class="k-mark" title="${esc(app)}">${tile(mark, 28, 1)}${o.nameless ? "" : `<span class="t-heading">${esc(app)}</span>`}</span>`;
  /* A pane in the panel colour. o.edges: "left right top bottom" (hairlines), o.plain: no panel colour, o.style. */
  const pane = (html, o = {}) => `<div class="${cls("k-pane", o.plain && "plain", ...(o.edges || "").split(" ").filter(Boolean).map(e => "edge-" + e))}"${o.style ? ` style="${o.style}"` : ""}>${html}</div>`;
  /* A paragraph. html is markup the app wrote: a bold lead (<b>) and links made with ds.link. */
  const para = (html, o = {}) => `<p class="${cls("k-para", o.muted && "t-muted", o.small && "t-small")}">${html}</p>`;
  const link = text => `<a class="k-a" href="#" onclick="return false">${esc(text)}</a>`;
  /* A plain list without icons. */
  const bullets = items => `<ul class="k-bullets">${items.map(t => `<li>${esc(t)}</li>`).join("")}</ul>`;
  /* Keys in portable text: "|" between two keys that do the same thing, ";" between the keys of two actions. */
  const keys = k => `<span class="k-keys">${k.split(";").map((pair, i, all) => `<span>${pair.split("|").map(kbd).join('<span class="or">or</span>')}${i < all.length - 1 ? '<span class="comma">,</span>' : ""}</span>`).join("")}</span>`;
  /* The keyboard shortcuts sheet: groups [name, [[text, keys]]], the group of the place it opened from first.
     o.query: the search typed (matches in bold; none found shows the empty state). */
  function shortcuts(groups, o = {}) {
    const q = (o.query || "").toLowerCase();
    const mark = t => { const i = q ? t.toLowerCase().indexOf(q) : -1; return i < 0 ? esc(t) : esc(t.slice(0, i)) + "<b>" + esc(t.slice(i, i + q.length)) + "</b>" + esc(t.slice(i + q.length)); };
    const shown = groups.map(([g, rows]) => [g, rows.filter(([t, k]) => !q || t.toLowerCase().includes(q) || g.toLowerCase().includes(q) || k.toLowerCase().includes(q))]).filter(([, r]) => r.length);
    const body = shown.length ? `<div class="k-shortcuts">${shown.map(([g, rows]) => `<div class="k-sec tight"><span class="t-label">${esc(g)}</span><div class="k-vstack related">${rows.map(([t, k]) => `<div class="ln"><span>${mark(t)}</span>${keys(k)}</div>`).join("")}</div></div>`).join("")}</div>`
      : empty({ icon: "search", title: `Nothing matches \u201c${o.query}\u201d`, text: "Try another word.", actions: btn("Clear the search") });
    /* o.steady: the height of the whole list, kept while a search narrows it, so the sheet does not jump */
    return sheet({ title: "Keyboard shortcuts", w: o.w, h: o.h, bodyStyle: o.steady ? `min-height:${o.steady}` : "", extra: search("Search shortcuts", { w: "calc(170px * var(--k))", value: o.query || "", state: "focus" }), body, foot: { close: 1 } });
  }
  function chart(bars) { const max = Math.max(...bars.map(b => b[1]));
    return `<div class="k-chart">${bars.map((b, i) => `<div class="${i === bars.length - 1 ? "now" : ""}"><em>${esc(b[2])}</em><i style="height:${Math.round(b[1] / max * 70)}%"></i>${esc(b[0])}</div>`).join("")}</div>`; }

  /* ---- the specimen pages: a bar to switch theme, mood, app colour and desktop text size ---- */
  const q = new URLSearchParams(location.search);
  const state = { theme: q.get("theme") || "both", mood: q.get("mood") || "refined", brand: q.get("brand") || "", font: q.get("font") || "system", size: q.get("size") || "10" };
  let renderPage = null;
  const wrapAttrs = (theme, brand) => `data-theme="${theme}" data-mood="${state.mood}" data-size="${state.size}" style="${accentVars(BRANDS[brand || state.brand], theme, state.mood)}"`;
  /* Draws html on a stage in each theme chosen in the bar. o.cap: caption; o.panel: on the panel colour; o.stack: one under the other. */
  function show(html, o = {}) {
    const themes = o.theme ? [o.theme] : state.theme === "both" ? ["light", "dark"] : [state.theme];
    return `<div class="${cls("pair", (themes.length === 1 || o.stack) && "one")}">${themes.map(t => `<div class="${cls("ds stage still", o.panel && "on-panel")}" ${wrapAttrs(t, o.brand)}${o.scroll ? ' style-x="1"' : ""}>${o.cap ? `<div class="cap">${esc(o.cap)}, ${t}</div>` : ""}<div${o.scroll ? ' class="scrolls"' : ""} style="${o.style || ""}">${typeof html === "function" ? html(t) : html}</div></div>`).join("")}</div>`;
  }
  const spec = (items, wide) => `<div class="${cls("spec", wide && "wide")}">${items.map(([label, html, stretch, two]) => `<div class="${cls(stretch && "stretch", two && "two")}"><small>${esc(label)}</small>${html}</div>`).join("")}</div>`;
  const PAGES = [["ds-foundations.html", "Foundations"], ["ds-components.html", "Components"], ["ds-patterns.html", "Patterns"], ["ds-invoicedesk.html", "Invoice Desk"], ["ds-pdfsumo.html", "PDF Sumo"], ["ds-omnidict.html", "Omnidict"]];
  function page(o) {
    document.body.classList.add("dspage");
    if (!state.brand) state.brand = o.brand || "invoicedesk";
    renderPage = o.render;
    const radios = (name, opts) => opts.map(([v, t]) => `<label><input type="radio" name="${name}" value="${v}"${state[name] === v ? " checked" : ""}> ${t}</label>`).join("");
    const here = location.pathname.split("/").pop();
    document.body.innerHTML = `<div class="ctl"><span>${PAGES.map(([f, t]) => f === here ? `<b>${t}</b>` : `<a href="${f}">${t}</a>`).join("")}</span>
      <span><b>Theme</b>${radios("theme", [["both", "both"], ["light", "light"], ["dark", "dark"]])}</span>
      <span><b>Mood</b>${radios("mood", [["refined", "Refined"], ["stage", "Stage"]])}</span>
      <span><b>App colour</b>${radios("brand", Object.entries(BRANDS).map(([k, v]) => [k, v[0]]))}</span>
      <span><b>Desktop text size</b>${radios("size", [["10", "10 pt"], ["11", "11 pt"], ["13", "13 pt"]])}</span></div>
      <div class="pg"><h1>${esc(o.title)}<span class="pg-ok">${esc(o.approved || "Approved 2026-12-10")}</span></h1><p class="lead">${o.lead || ""}</p><div id="ds-root"></div></div>`;
    document.querySelectorAll(".ctl input").forEach(r => r.addEventListener("change", () => { state[r.name] = r.value; draw(); }));
    draw();
  }
  function draw() { document.getElementById("ds-root").innerHTML = renderPage(state); }
  if (q.get("audit")) { const sc = document.createElement("script"); sc.src = "ds/check-layout.js"; document.head.appendChild(sc); }
  const h2 = (t, why) => `<h2>${esc(t)}</h2>${why ? `<p class="why">${why}</p>` : ""}`;
  const h3 = t => `<h3>${esc(t)}</h3>`;

  // A section changed since approval: ds.change("what changed", html), or any element with
  // class "pg-change" and data-change="what changed". It gets an amber outline and a
  // "(for approval)" tag, and a list at the top of the page jumps to each one (owner, 2026-12-29).
  const change = (what, html) => `<div class="pg-change" data-change="${esc(what)}">${html}</div>`;
  let changeSig = "";
  function markChanges() {
    const els = [...document.querySelectorAll(".pg-change[data-change]")];
    const sig = els.map(e => e.dataset.change).join("\n");
    const tagged = els.every(e => e.querySelector(":scope > .pg-change-tag"));
    if (sig === changeSig && tagged && (!els.length || document.querySelector(".pg-changes"))) return;
    changeSig = sig;
    document.querySelectorAll(".pg-changes").forEach(e => e.remove());
    if (!els.length) return;
    els.forEach((e, i) => {
      e.id = e.id || `change-${i + 1}`;
      if (!e.querySelector(":scope > .pg-change-tag")) e.insertAdjacentHTML("afterbegin", `<span class="pg-change-tag">(for approval) ${esc(e.dataset.change)}</span>`);
    });
    const box = document.createElement("div");
    box.className = "pg-changes";
    box.innerHTML = `<b>Waiting for your approval: ${els.length === 1 ? "1 change" : els.length + " changes"} on this page</b><ol>${els.map(e => `<li><a href="#${e.id}">${esc(e.dataset.change)}</a></li>`).join("")}</ol>`;
    const pg = document.querySelector(".pg"), h1 = pg && pg.querySelector("h1");
    if (h1) h1.insertAdjacentElement("afterend", box); else document.body.insertAdjacentElement("afterbegin", box);
  }
  new MutationObserver(markChanges).observe(document.documentElement, { childList: true, subtree: true });
  document.addEventListener("DOMContentLoaded", markChanges);

  window.ds = { esc, icon, ring, kbd, btn, input, field, combo, search, seg, check, radio, sw, badge, pro, line, note, busy, progress, row, table, card, stat, menu, tip, toast, sheet,
    empty, midElide, path, tabs, rail, head, win, drop, chart, split, under, num, numField, details, tile, brandMark, pane, para, link, bullets, keys, shortcuts, show, spec, page, h2, h3, change, state, BRANDS, deriveAccent, contrast, mix };
})();
