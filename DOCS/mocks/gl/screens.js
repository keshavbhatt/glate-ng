/* Glate's screens, built from the design system's mock kit (ds/ds.js) and, where the kit has no
   part, from gl.css's extras, which read only the kit's tokens. build.py writes one page per
   screen; each page calls gl.page() with its notes. Load after ds/icons.js, gl/icons.js, ds/ds.js. */
(function () {
  "use strict";
  const d = window.ds, I = d.icon, B = d.btn, esc = d.esc;
  d.BRANDS.glate = ["Glate", "#1C71D8", "#62A0EA"];
  d.state.brand = "glate";
  const q = new URLSearchParams(location.search);
  /* one theme at a time; the choice is kept from page to page where the browser allows it */
  const KEPT = "glate-mock-theme";
  const kept = () => { try { return localStorage.getItem(KEPT); } catch (e) { return ""; } };
  const keep = v => { try { localStorage.setItem(KEPT, v); } catch (e) { /* file pages may not store */ } };
  d.state.theme = q.get("theme") || (kept() === "light" ? "light" : "dark");
  const view = { scale: q.get("scale") || "100", win: q.get("win") || "1100", plan: q.get("plan") || "trial", layout: q.get("layout") || "cards" };
  const free = () => view.plan === "free"; // the Pro label is for people on Free only
  const PRO = () => (free() ? d.pro() : "");
  const W = () => (view.win === "1024" ? [1024, 640] : [1100, 680]);
  const K = n => `calc(${n}px * var(--k))`;
  const tightNow = () => W()[0] / scaleNow() < (view.layout === "cards" ? 900 : 800);
  const cards = () => view.layout === "cards";
  const scaleNow = () => Math.min(Math.max(+d.state.size, 10) / 10 * (+view.scale / 100), 1.6);
  const inl = t => B(t, { kind: "link" });
  const sec = (label, body) => `<div class="k-sec"><span class="t-label">${label}</span>${body}</div>`;
  const flow = items => `<div class="gl-flow">${items.join("")}</div>`;
  const APPICON = side => `<img class="gl-icon" style="--side:${side}" alt="" src="../../src/icons/app/icon-128.png">`;

  /* ---- the main window ---- */
  const EN = "The museum opens at nine.\nTickets are sold at the entrance.\n\nThe last guided tour starts at four in the afternoon and takes about an hour.";
  const FR = "Le musée ouvre à neuf heures.\nLes billets sont vendus à l'entrée.\n\nLa dernière visite guidée commence à seize heures et dure environ une heure.";
  /* where translations are made: online, offline, or online without a connection */
  const pill = o => { const [cls, icon, word, tip] = o.offline ? ["", "laptop", "Offline", "Translations are made on this computer"] : o.nonet ? ["bad", "circle-alert", "No internet", "The last translation could not reach Google"] : ["on", "globe", "Online", "Translations are made by Google"];
    return `<button type="button" class="k-btn gl-pill ${cls}${o.pillOpen ? " is-pressed" : ""}" title="${cards() && tightNow() ? word + ". " : ""}${tip}. Click to change.">${I(icon)}${cards() && tightNow() ? "" : `<span>${word}</span>${I("chevron-down")}`}</button>`; };
  const lang = (o, n) => { const v = n === 1 ? o.from || "English" : o.to || "French"; return d.combo({ value: v, lead: tightNow() ? null : v === "Auto Detect" ? "wand" : "languages" }); };
  const swap = o => flat("arrow-left-right", o.from === "Auto Detect" ? "Choose the language of the text to swap the two" : "Swap the languages", "Ctrl+Shift+X", o.from === "Auto Detect" ? "disabled" : "");
  function bar(o) {
    const tight = tightNow();
    const views = B(tight ? "" : "History", { kind: "flat", icon: "history", tip: "History", key: "Ctrl+H" }) + B(tight ? "" : "Line by line", { kind: "flat", icon: "line-by-line", tip: "Line by line", key: "Ctrl+L", state: o.text ? "" : "disabled" });
    const menu = B("", { kind: "flat", icon: "menu", tip: "Main menu", key: "F10", state: o.menuOpen ? "pressed" : "" });
    if (cards()) return `<div class="k-toolbar gl-bar"><div class="side">${views}</div><div class="gl-pair${tight ? " tight" : ""}">${lang(o, 1)}${swap(o)}${lang(o, 2)}</div><div class="side end">${pill(o)}${menu}</div></div>`;
    return `<div class="k-toolbar gl-bar"><div class="side">${B(tight ? "" : "History", { kind: "flat", icon: "history", tip: "History", key: "Ctrl+H" })}${B(tight ? "" : "Line by line", { kind: "flat", icon: "line-by-line", tip: "Line by line", key: "Ctrl+L", state: o.text ? "" : "disabled" })}</div>${pill(o)}
      <div class="side end">${B("", { kind: "flat", icon: "menu", tip: "Main menu", key: "F10", state: o.menuOpen ? "pressed" : "" })}</div></div>`;
  }
  const flat = (icon, tip, key, state) => B("", { kind: "flat", icon, tip, key, state });
  /* o: text, result, html (in place of the result), caption, from, to, offline, focus, reading (1 or 2), working, old, over, note, menuOpen, pop, sheet, toast */
  function main(o = {}) {
    const [w, h] = W(), off = o.text ? "" : "disabled", none = o.result ? "" : "disabled";
    const n = o.over || (o.text || "").length;
    const left = `<div class="gl-pane"><div class="gl-text${o.text ? "" : " ph"}"><div class="in">${o.text ? esc(o.text) : (o.focus ? `<i class="gl-caret"></i>` : "") + "Type or paste the text to translate"}</div></div></div>`;
    const right = `<div class="gl-pane">${o.html ? `<div class="gl-mid">${o.html}</div>` : `<div class="gl-text${o.result ? (o.old ? " old" : "") : " ph"}">${o.result ? esc(o.result) : "The translation appears here"}</div>`}${o.caption ? `<div class="gl-cap">${o.caption}</div>` : ""}</div>`;
    const go = B("", { kind: "primary", icon: "arrow-right", tip: o.working ? "Translating" : o.offline ? "Translate offline" : "Translate", key: "Shift+Enter", state: o.working ? "busy" : off }).replace('class="k-btn', 'class="gl-go k-btn');
    const tight = tightNow();
    /* one bar under both texts: each text's tools at its outer end, the languages around Swap */
    const count = `<span class="count" title="${n.toLocaleString("en")} of 5,000 characters">${n.toLocaleString("en")}${tight ? "" : " / 5,000"}</span>`;
    const langs = `<div class="gl-langs"><div class="half">${flat(o.reading === 1 ? "square" : "volume-2", o.reading === 1 ? "Stop reading" : "Read the text aloud", "", off)}${flat("clipboard-paste", "Paste", "Ctrl+Shift+V")}${flat("x", "Clear both texts", "Ctrl+Backspace", off)}${count}<span class="grow"></span>${d.combo({ value: o.from || "English", lead: tight ? null : o.from === "Auto Detect" ? "wand" : "languages" })}</div>
      ${flat("arrow-left-right", o.from === "Auto Detect" ? "Choose the language of the text to swap the two" : "Swap the languages", "Ctrl+Shift+X", o.from === "Auto Detect" ? "disabled" : "")}
      <div class="half">${d.combo({ value: o.to || "French", lead: tight ? null : "languages" })}<span class="grow"></span>${flat("copy", "Copy the translation", "Ctrl+Shift+C", none)}${flat("share-2", "Share or export", "Ctrl+Shift+S", none)}${flat(o.reading === 2 ? "square" : "volume-2", o.reading === 2 ? "Stop reading" : "Read the translation aloud", "", none)}</div></div>`;
    if (cards()) {
      const read = k => flat(o.reading === k ? "square" : "volume-2", o.reading === k ? "Stop reading" : k === 1 ? "Read the text aloud" : "Read the translation aloud", "", k === 1 ? off : none);
      const foot1 = `<div class="gl-foot">${read(1)}${flat("clipboard-paste", "Paste", "Ctrl+Shift+V")}${flat("x", "Clear both texts", "Ctrl+Backspace", off)}<span class="grow"></span>${count}${B("Translate", { kind: "primary", tip: o.offline ? "Translate offline" : "Translate", key: "Shift+Enter", state: o.working ? "busy" : off })}</div>`;
      const foot2 = o.html ? "" : !o.result ? `<div class="gl-foot"></div>` : `<div class="gl-foot">${read(2)}${flat("copy", "Copy the translation", "Ctrl+Shift+C", none)}${flat("share-2", "Share or export", "Ctrl+Shift+S", none)}</div>`;
      return d.win({ w, h, main: bar(o) + (o.note ? `<div class="gl-top">${o.note}</div>` : "") + `<div class="gl-body cards">${left.replace(/<\/div>$/, foot1 + "</div>")}${right.replace(/<\/div>$/, foot2 + "</div>")}</div>` + (o.pop || ""),
        winOverlay: o.sheet || (o.toast ? `<span class="gl-toast">${o.toast}</span>` : ""), winOverlayAt: o.sheet ? "" : "bottom" });
    }
    return d.win({ w, h, main: bar(o) + (o.note ? `<div class="gl-top">${o.note}</div>` : "") + `<div class="gl-body line">${left}<div class="gl-gutter">${go}</div>${right}</div>${langs}` + (o.pop || ""),
      winOverlay: o.sheet || (o.toast ? `<span class="gl-toast">${o.toast}</span>` : ""), winOverlayAt: o.sheet ? "" : "bottom" });
  }
  const done = (o = {}) => main(Object.assign({ text: EN, result: FR }, o));
  const over = s => () => done({ sheet: s });
  const FIRST = () => `<div class="k-empty"><span class="t-heading">Welcome to Glate</span><p>Translate text and listen to it, online or on this computer.</p>
    <div class="gl-steps"><div>${I("type")}<span>Type or paste on the left, then press ${d.kbd("Shift+Enter")}${cards() ? " or Translate" : " or the arrow"}.</span></div><div>${I("arrow-left-right")}<span>Pick both languages ${cards() ? "above" : "under"} the texts. The button between them swaps the two.</span></div><div>${I("laptop")}<span>Download a language in Settings to translate it without internet. ${PRO()}</span></div></div>
    <div class="acts">${B("Take the tour", { icon: "sparkles" })}</div></div>`;
  const LIMIT = { kind: "bad", icon: "circle-alert", title: "Google is limiting requests", text: "Google refuses new translations from this computer for now. Try again in a few minutes, or translate offline." };
  const bad = (title, text, actions) => d.empty({ kind: "bad", icon: "circle-alert", title, text, actions });

  /* ---- menus ---- */
  const MENU = () => [{ t: "Settings", icon: "settings", key: "Ctrl+," }, { t: "Offline languages...", icon: "laptop" }, { t: "Account", icon: "user", key: free() ? "Free" : "" }, "-",
    { t: "Welcome tour", icon: "sparkles" }, { t: "Keyboard shortcuts", icon: "keyboard", key: "F1" }, { t: "What's new", icon: "newspaper" }, { t: "Report a problem", icon: "bug" }, { t: "Open log folder", icon: "folder" }, { t: "Donate", icon: "heart" }, { t: "About Glate", icon: "info" }, { t: "More apps from Ktechpit", icon: "layout-grid" }, "-", { t: "Quit", icon: "power", key: "Ctrl+Q" }];
  const pop = (under, html, lead) => `<div class="gl-pop" data-under="${under}"${lead ? " data-lead" : ""}>${html}</div>`;

  /* ---- history ---- */
  const H = [["The museum opens at nine. Tickets are sold at the entrance.", "Le musée ouvre à neuf heures. Les billets sont vendus à l'entrée.", "English to French", "Today, 14:32"],
    ["Where can I leave my luggage?", "Wo kann ich mein Gepäck lassen?", "English to German", "Today, 11:05", 1], ["お会計をお願いします", "The bill, please", "Japanese to English", "Yesterday, 20:48"],
    ["El tren sale a las ocho y media de la mañana desde el andén cuatro, no desde el dos como dice el billete.", "The train leaves at half past eight in the morning from platform four, not from platform two as the ticket says.", "Spanish to English", "Yesterday, 08:10"], ["Thank you for your help", "आपकी मदद के लिए धन्यवाद", "English to Hindi", "28 December"]];
  const hist = (x, o = {}) => d.row({ title: x[0], sub: x[1], on: o.on, state: o.state, badge: x[4] ? d.badge("Offline") : "", meta: x[3], actions: B("Open", { size: "sm", tip: "Show it in the main window", key: "Enter" }) + B("", { kind: "flat", size: "sm", icon: "x", tip: "Remove from history", key: "Delete" }) }).replace(/(<span class="meta">)/, `<span class="meta">${x[2]}</span>$1`);
  function history(state = "") {
    const rows = state === "search" ? [H[1]] : H;
    const body = state === "empty" ? d.empty({ icon: "history", title: "No translations yet", text: "What you translate is kept here, on this computer, so you can open it again." })
      : state === "none" ? d.empty({ icon: "search", title: "Nothing matches \"gepack x\"", text: "Search looks in both texts and in the names of the languages.", actions: B("Clear the search") })
      : `<div class="k-list gl-scroll" style="flex:1 1 0">${rows.map((x, i) => hist(x, { on: i === 0, state: i === 1 ? "hover" : "" })).join("")}</div>`;
    return d.sheet({ title: "History", w: K(780), h: `min(100%, ${K(540)})`, bodyStyle: "flex:1 1 0;min-height:0;display:flex;flex-direction:column",
      extra: state === "empty" ? "" : d.search("Search history", { w: K(220), value: state === "none" ? "gepack x" : state === "search" ? "gepäck" : "" }),
      body: (state === "empty" ? "" : `<div class="k-hstack" style="flex:none"><span class="t-small t-muted grow">${state === "search" ? "1 of 214 translations" : state === "none" ? "0 of 214 translations" : "214 translations"}</span>${d.seg(["Newest first", "Oldest first"], 0, { size: "sm" })}</div>`) + body,
      foot: { lead: state === "empty" ? "" : B("Clear history", { icon: "trash", tip: "Asks first" }), close: 1 } });
  }
  const clearAsk = () => d.sheet({ title: "Clear the whole history?", w: K(440), body: `<span>214 translations are removed for good. Your settings and downloaded languages stay.</span>`, foot: { cancel: true, primary: "Clear history", danger: 1 } });

  /* ---- line by line ---- */
  const LINES = [["The museum opens at nine.", "Le musée ouvre à neuf heures."], ["Tickets are sold at the entrance.", "Les billets sont vendus à l'entrée."], ["The last guided tour starts at four in the afternoon and takes about an hour.", "La dernière visite guidée commence à seize heures et dure environ une heure."]];
  const lineRow = ([a, b], cls, reading) => `<div class="gl-line ${cls}"><span>${a}</span><span>${b}</span><span class="acts">${B("", { kind: "flat", size: "sm", icon: "copy", tip: "Copy this line", key: "Ctrl+C" })}${B("", { kind: "flat", size: "sm", icon: reading ? "square" : "volume-2", tip: reading ? "Stop reading" : "Read the translation of this line", key: "Space" })}</span></div>`;
  const lineByLine = () => d.sheet({ title: "Line by line", w: K(780), body: `<div class="gl-lines"><div class="gl-line hd"><span class="t-label">English</span><span class="t-label">French</span><span></span></div>${LINES.map((l, i) => lineRow(l, i === 0 ? "on" : i === 1 ? "is-hover" : "", i === 0)).join("")}</div>`, foot: { lead: B("Copy both languages", { icon: "copy", tip: "Copy every line with its translation" }), close: 1 } });

  /* ---- share and audio ---- */
  function share(state = "") {
    const act = (icon, title, sub, o = {}) => d.row({ icon, title, sub, subBusy: o.busy, busy: o.busy ? 1 : 0, subKind: o.kind, badge: o.pro ? PRO() : "", actions: o.actions || I("chevron-right") });
    return d.sheet({ title: "Share or export", w: K(520), body: d.field({ label: "Text to share", area: 1, state: "rest gl-tall", value: FR, help: "You can change it here before you share it." })
      + `<div class="k-list" style="margin:0 calc(-1 * var(--pad-row))">${act("mail", "Send by email", "Opens your mail app with the text in it.")}`
      + (state === "busy" ? act("link", "Create a link", "", { busy: "Uploading to paste.rs...", actions: B("Cancel", { size: "sm" }) })
        : state === "link" ? act("link", "https://paste.rs/x7Qd2", "Link copied. Anyone who has it can read the text.", { actions: B("Copy", { size: "sm" }) + B("Open", { size: "sm" }) })
        : state === "failed" ? act("circle-alert", "Create a link", "Could not reach paste.rs: no internet connection.", { kind: "bad", actions: B("Try again", { size: "sm" }) })
        : act("link", "Create a link", "Puts the text on paste.rs, where anyone with the link can read it.", { pro: 1 }))
      + act("audio-lines", "Export as audio...", "An MP3, WAV, FLAC or M4A file of the text read aloud.", { pro: 1 })
      + act("file-text", state === "saved" ? "Saved as Le musee ouvre.txt" : "Save as text...", state === "saved" ? "In Documents." : "A plain text file.", state === "saved" ? { actions: B("Show in folder", { size: "sm" }) } : {}) + `</div>`, foot: { close: 1 } });
  }
  const slider = (name, pct, v) => `<div class="gl-slider"><span>${name}</span><span class="trk" title="${name} ${v}"><i style="width:${pct}%"></i><b style="left:calc((100% - 12px) * ${pct / 100})"></b></span><span class="v">${v}</span></div>`;
  function audio(state = "") {
    const work = state === "working", foot = work ? { lead: d.progress(62, "Exporting the audio", "5 of 8 parts", { w: K(260) }), cancel: true }
      : state === "done" ? { lead: d.line("ok", "Saved as Le musee ouvre.mp3 in Music."), cancel: "Show in folder", close: 1 }
      : { lead: state === "failed" ? d.line("bad", "The speech service did not answer.") : B("Listen first", { icon: "play", tip: "Plays the text with these choices" }), cancel: true, primary: state === "failed" ? "Try again" : "Export..." };
    return d.sheet({ title: "Export as audio", w: K(560), body: `<div class="gl-grid">${d.field({ combo: 1, label: "Voice", value: "French, female" })}${d.field({ combo: 1, label: "Format", value: "MP3" })}${d.field({ combo: 1, label: "Bitrate", value: "192 kbps" })}${d.field({ combo: 1, label: "Sample rate", value: "44.1 kHz" })}</div>`
      + sec("Sound", `<div>${slider("Speed", 40, "1.0x")}${slider("Volume", 50, "100%")}</div><div class="gl-grid">${d.numField({ label: "Fade in", value: "0.0", help: "Seconds." })}${d.numField({ label: "Fade out", value: "0.0", help: "Seconds." })}</div>` + d.sw("Echo", true) + `<div>${slider("Delay", 45, "500 ms")}${slider("Strength", 50, "50%")}</div>`), foot });
  }

  /* ---- offline languages ---- */
  const act = html => `<span class="gl-act">${html}</span>`;
  const get = n => act(B("Download", { size: "sm", icon: "download", tip: `Download ${n}` })), rem = n => act(B("Remove", { size: "sm", kind: "flat", tip: `Remove ${n} from this computer` }));
  function languages(state = "") {
    const lang = (n, size, o = {}) => d.row({ title: n, sub: o.sub, subBusy: o.busy, busy: o.busy ? 1 : 0, subKind: o.kind, meta: size, badge: o.badge, actions: o.actions || get(n) });
    const cancel = act(B("Cancel", { size: "sm" }));
    const rows = { "": [lang("French", "34 MB", { badge: d.badge("Downloaded", "ok"), actions: rem("French") }), lang("German", "31 MB", { badge: d.badge("Update available", "accent"), actions: act(B("Update", { size: "sm", icon: "download", tip: "Download the new version of German" })) }), lang("Spanish", "", { busy: "Downloading, 12 of 33 MB", actions: cancel }), lang("Italian", "", { sub: "Waiting for Spanish to finish.", actions: cancel }), lang("Portuguese", "32 MB", { kind: "bad", sub: "The download stopped: no internet connection.", actions: act(B("Try again", { size: "sm" })) }), lang("Arabic", "29 MB"), lang("Bengali", "30 MB"), lang("Bulgarian", "31 MB")],
      first: ["Arabic", "Bengali", "Bulgarian", "Catalan", "Chinese (Simplified)", "Croatian", "Czech"].map((n, i) => lang(n, 29 + i % 4 + " MB")) }[state];
    const body = state === "loading" ? d.empty({ busy: 1, title: "Getting the list of languages..." }) : state === "failed" ? bad("Could not get the list of languages", "No internet connection. Languages you have downloaded keep working.", B("Try again", { icon: "refresh-cw", kind: "primary" })) : `<div class="k-list gl-scroll" style="flex:1 1 0">${rows.join("")}</div>`;
    return d.sheet({ title: "Offline languages", w: K(600), h: `min(100%, ${K(540)})`, bodyStyle: "flex:1 1 0;min-height:0;display:flex;flex-direction:column", extra: state === "loading" || state === "failed" ? "" : d.search("Search languages", { w: K(190) }),
      body: `<span class="t-muted" style="flex:none">Each language is translated to and from English on this computer. Two others go through English, so download both.</span>` + body,
      foot: { lead: `<span class="t-small t-muted">${state === "" ? "2 languages use 65 MB" : state === "first" ? "No languages downloaded" : ""}</span>`, cancel: state === "" ? "Check for updates" : "", close: 1 } });
  }
  const needAsk = (name = "Japanese", why = "English to Japanese needs one download of 38 MB.") => d.sheet({ title: `Download ${name} to translate offline?`, w: K(460), body: `<span>${why} After that the two work without internet.</span>`, foot: { lead: B("Translate online", { tip: "This text only; offline mode stays on" }), cancel: true, primary: "Download", icon: "download" } });
  const PRO_FREE = "Online translation, Quick Translate, history and line by line stay free.";
  const proAsk = (title, text, free) => d.sheet({ title, w: K(480), body: `<span>${text}</span><span class="t-small t-muted gl-inline">${PRO_FREE} ${inl("What Pro adds")}. Bought already? ${inl("Check again")}.</span>`, foot: { lead: free ? B(free) : "", cancel: true, primary: "Choose a plan", icon: "external-link" } });

  /* ---- settings ---- */
  const PAGES = [["Translation", "languages"], ["Quick Translate", "keyboard"], ["Appearance", "sun"], ["General", "settings"]];
  const settings = (on, body) => `<div class="k-sheet" role="dialog" style="width:${K(720)};height:${K(500)};max-height:100%"><div class="hd" style="padding-bottom:${K(14)};border-bottom:1px solid var(--border)"><span class="t-heading grow">Settings</span>${d.search("Search settings", { w: K(200) })}${B("", { kind: "flat", icon: "x", tip: "Close", key: "Esc" })}</div>
    <div style="display:flex;flex:1 1 0;min-height:0"><div class="k-list" style="width:${K(180)};padding:var(--gap-items) var(--pad-list);background:var(--sheet-side);flex:none">${PAGES.map(([t, i]) => d.row({ icon: i, title: t, on: t === on })).join("")}</div>
    <div class="k-vstack grow" style="padding:var(--pad-sheet);gap:var(--gap-sections);overflow:hidden auto;min-width:0">${body}</div></div>
    <div class="ft"><span class="lead">${d.line("ok", "Changes are saved as you make them.")}</span>${B("Close")}</div></div>`;
  const setRow = (title, sub, ctl) => `<div class="gl-set"><div class="w"><span>${title}</span>${sub ? `<span class="sub">${sub}</span>` : ""}</div>${ctl}</div>`;
  const choice = (title, sub, ctl) => `<div class="k-vstack" style="gap:var(--gap-related);align-items:flex-start"><div><div>${title}</div><div class="t-small t-muted">${sub}</div></div>${ctl}</div>`;
  const vox = (v, w = 170) => d.combo({ value: v, w: K(w) });
  const voices = many => sec("Reading voices", setRow("Every language", "Reads each text in its own language.", vox("Female"))
    + (many ? [["Polish", "Male"], ["Portuguese", "Brazilian, female"]].map(([l, v]) => setRow(l, "", vox(v) + B("", { kind: "flat", icon: "x", tip: `${l}: read with the voice for every language` }))).join("") : "")
    + `<span>${B("Add a language...", { icon: "plus", size: "sm", tip: "Choose another voice for one language" })}</span>`);
  const translationPage = (o = {}) => sec("Offline", d.sw("Translate offline", !!o.on, o.cpu ? { sub: "This computer's processor is too old for offline translation. It needs SSE4.1.", state: "disabled" } : { pro: free(), sub: "On this computer, with the languages you downloaded." })
    + (o.cpu ? "" : setRow("Offline languages", o.on || o.have ? "French and German, 65 MB" : "None downloaded", B("Manage...", { tip: "Download and remove languages" })))) + voices(o.voices);
  const caps = ks => `<span class="k-hstack" style="gap:var(--gap-small);flex:none">${ks.map(d.kbd).join("")}</span>`;
  const quickPage = (state = "set") => sec("From any app", d.sw("Translate the selected text", state !== "off", { sub: "Select text anywhere, then press the keys." })
    + { set: setRow("Keys", "Your desktop manages these keys.", caps(["Ctrl", "Shift", "Space"]) + B("Change...", { tip: "Opens the desktop's own shortcut settings" })), taken: setRow("Keys", "Another app uses Ctrl+Shift+Space. Choose other keys.", d.badge("Taken", "warn") + B("Choose keys...", { kind: "primary" })),
      nokey: setRow("Keys", "Your desktop asks you to choose the keys.", d.badge("No key", "warn") + B("Choose keys...", { kind: "primary" })), none: `<div class="k-vstack" style="gap:var(--gap-related)"><div><div>Keys</div><div class="t-small t-muted">This desktop does not let apps add shortcuts. Add one in its keyboard settings that runs this command:</div></div><div class="k-hstack">${d.input({ value: "glate --quick-translate", state: "readonly", w: "100%" }).replace('class="k-input', 'class="grow t-mono k-input')}${B("Copy", { icon: "copy", tip: "Copy the command" })}</div></div>`, off: "" }[state]);
  const appearancePage = () => sec("Look", choice("Theme", "Light or dark, or the same as the desktop.", d.seg(["Same as the desktop", "Light", "Dark"], 0))
    + choice("Size of text and controls", "Makes everything in the app larger. 100% follows the desktop.", d.seg(["100%", "110%", "125%", "150%"], ["100", "110", "125", "150"].indexOf(view.scale)))) + sec("Window", d.sw("Use Glate's own title bar", false, { sub: "Applies after a restart." }));
  const generalPage = (o = {}) => (o.restart ? d.note("", "The language changes when Glate starts again.", { action: "Restart now" }) : "") + sec("Language", setRow("Glate's language", "Applies after a restart.", vox(o.restart ? "Deutsch" : "Same as the desktop", 200)))
    + sec("Background", d.sw("Keep running in the tray when the window is closed", !o.notray, o.notray ? { sub: "This desktop shows no tray icons. On GNOME, the AppIndicator extension adds them.", state: "disabled" } : { sub: "Quick Translate works only while Glate runs." }));

  /* ---- the sheets every app shares ---- */
  const app = (n, s, i) => `<div class="k-row two" style="background:var(--fill)" title="${n}: opens its page on ktechpit.com"><span class="tile" style="background:none"><img src="../../modules/KtechpitApps/resources/icons/${i}.png" alt="" style="width:100%;height:100%;object-fit:contain"></span><span class="txt"><b>${n}</b><span>${s}</span></span></div>`;
  const about = () => d.sheet({ title: "About Glate", w: K(460), body: `<div class="k-hstack" style="gap:var(--gap-groups)">${APPICON(56)}<div><div class="t-heading">Glate</div><div class="t-muted k-hstack">Version 4.7.0 ${B("", { kind: "flat", size: "sm", icon: "copy", tip: "Copy the version, packaging and system, for a problem report" })}</div></div></div>
    <span class="t-muted">Translate text and listen to it, online or on your computer.</span><div class="k-hstack wrap">${["Product page", "Source code", "Rate", "Donate"].map(t => B(t)).join("")}</div>
    <div class="k-list" style="margin:0 calc(-1 * var(--pad-row))">${[["newspaper", "What's new"], ["bug", "Report a problem"], ["keyboard", "Keyboard shortcuts", "F1"]].map(([i, t, m]) => d.row({ icon: i, title: t, meta: m, actions: I("chevron-right") })).join("")}</div>
    <div class="k-sec"><div class="k-hstack"><span class="t-label grow">More apps from Ktechpit</span>${B("See all apps", { kind: "link", tip: "The whole list, with search" })}</div><div style="display:grid;grid-template-columns:1fr 1fr;gap:var(--gap-related)">${app("Omnidict", "Offline dictionaries", "omnidict")}${app("Paraphrase", "Grammar checker and rewriter", "paraphrase")}</div></div>
    <span class="t-small t-muted">Made by Keshav Bhatt (Ktechpit).</span>`, foot: { lead: B("Credits and licences", { kind: "link" }), close: true } });
  const credits = tab => d.sheet({ title: "Credits and licences", w: K(560), body: d.tabs(["Credits", "Open source"], tab) + (tab ? d.details([["Firefox Translations", "MPL 2.0"], ["Qt", "LGPL 3.0"], ["Lucide icons", "ISC"], ["Glate", "GPL 3.0 or later"]])
    : [["Offline translation", "Engine and models by Mozilla (Firefox Translations). Models are downloaded on demand from this project's mirror."], ["Online translation", "Google Translate web service."], ["App name", "Alan Pope helped choose the name."], ["Interface translations", "German, French, Brazilian Portuguese and Italian."]].map(([a, b]) => `<div><b class="t-strong">${a}</b><div class="t-muted">${b}</div></div>`).join("")), foot: { close: true } });
  const whatsNew = () => d.sheet({ title: "What's new", w: K(500), extra: d.combo({ value: "Version 4.7.0", w: K(150) }), body: `<span>A new look, and a voice for each language.</span><div class="k-sec tight"><span class="t-label">Added</span>${d.bullets(["Choose a reading voice for each language in Settings, Translation.", "Size of text and controls in Settings, Appearance."])}</div><div class="k-sec tight"><span class="t-label">Changed</span>${d.bullets(["Every screen has been redrawn, in light and dark.", "When a translation fails, the reason shows where the translation would be, with Try again."])}</div><div class="k-sec tight"><span class="t-label">Fixed</span>${d.bullets(["Online translations keep the paragraphs of your text.", "Glate starts again on older processors, such as the AMD Phenom."])}</div>`, foot: { lead: `<span class="t-small t-muted">Reopen this from About.</span>`, close: true } });
  const report = () => d.sheet({ title: "Report a problem", w: K(620), body: d.field({ label: "What happened, and what did you expect?", area: 1, state: "focus gl-tall", value: "Reading a Polish text aloud stops after the first sentence. I expected the whole text." })
    + `<div class="k-field"><label>Sent with your report (nothing from your translations)</label><div class="k-input area is-readonly"><span class="v t-mono">Glate 4.7.0, snap<br>Qt 6.11.2, Ubuntu 24.04, GNOME, Wayland<br>Scale 100%, text 11 pt, English<br>Offline engine: available, mode off, 2 languages (de, fr)</span></div></div>`,
    foot: { lead: B("Copy details", { icon: "copy" }) + B("Email it", { icon: "send", tip: "Opens your mail app with the report in it" }), cancel: true, primary: "Open the report page", icon: "external-link" } });
  const SHORTCUTS = [["Translate", [["Translate", "Shift+Enter"], ["Swap the languages", "Ctrl+Shift+X"], ["Paste", "Ctrl+Shift+V"], ["Clear both texts", "Ctrl+Backspace"], ["Copy the translation", "Ctrl+Shift+C"], ["Share or export", "Ctrl+Shift+S"], ["Line by line", "Ctrl+L"]]],
    ["History", [["Open history", "Ctrl+H"], ["Open the chosen translation", "Enter"], ["Remove it", "Delete"]]], ["General", [["Settings", "Ctrl+,"], ["Main menu", "F10"], ["Keyboard shortcuts", "F1|Ctrl+/"], ["Quit", "Ctrl+Q"]]]];
  const HAS = "online translation, history and 20 readings aloud a day";
  const passLine = owned => `<div class="gl-pass t-small t-muted gl-inline">${owned ? `<b>Use other Ktechpit apps too?</b> Ktechpit Pass unlocks every one of them in one purchase. ${inl("See the Pass")}.` : `<b>Or, if you use other Ktechpit apps too:</b> Ktechpit Pass unlocks every one of them in one purchase, Glate included. ${inl("See the Pass")}. Have it already? ${inl("Add Glate to it")}.`}</div>`;
  /* where things stand: the title, the line under it, and the time left as [percent, tooltip] */
  const STANDS = {
    trial: ["Pro trial: 12 days left", `Everything in Pro is yours to use until 11 January. After that Glate stays free with ${HAS}.`, [80, "12 of 15 days left"]],
    free: ["Free", "Online translation, history and 20 readings aloud a day."],
    forever: ["Pro, Forever", "Thank you. Every Pro feature is yours, in every update."],
    until: ["Pro, until 16 November 2027", "Thank you. Every Pro feature is yours until then. Choose a plan again before it ends to add more time.", [88, "320 days left"]],
    soon: ["Pro ends in 5 days", `Your plan runs until 5 January. After that Glate goes back to Free: ${HAS}. Choose a plan to add more time; it starts when this one ends.`, [2, "5 days left"]],
    ended: ["Your Pro plan ended on 28 December", `Glate is Free again: ${HAS}. Your history and downloaded languages are all still here; choose a plan to switch Pro back on.`],
  };
  function account(state) {
    const failed = state === "failed", s = STANDS[failed ? "forever" : state], forever = failed || state === "forever", timed = state === "until" || state === "soon";
    const check = failed ? d.line("bad", "Could not reach Ktechpit: no internet connection. Pro keeps working.") : `Checked with Ktechpit 2 minutes ago. ${forever || timed ? "" : "Bought already? "}${inl("Check again")}.`;
    return d.sheet({ title: "Account", w: K(520), body: `<div class="k-hstack" style="align-items:flex-start;gap:var(--gap-items)">${APPICON(36)}<div class="grow"><b class="t-strong">${s[0]}</b><div class="t-small t-muted gl-inline">${s[1]}${forever ? "" : ` ${inl("See what Pro adds")}.`}</div>${s[2] ? `<div class="k-progress" style="margin-top:var(--gap-related)" title="${s[2][1]}"><div class="trk"><i style="width:${s[2][0]}%"></i></div></div>` : ""}</div></div>
      <div class="k-field"><label>Account ID</label><div class="k-hstack">${d.input({ value: "0000example0000example00", state: "readonly", w: "100%" }).replace('class="k-input', 'class="grow t-mono k-input')}${B("Copy", { icon: "copy", tip: "Copy the Account ID" })}</div><span class="help gl-inline">The checkout asks for it, and it is how a purchase finds this copy of Glate. ${check}</span></div>${passLine(forever)}`,
      foot: forever ? { lead: B("Manage purchases", { kind: "link" }), close: 1 } : { lead: B("Manage purchases", { kind: "link" }), cancel: "Close", primary: timed ? "Add more time" : "Choose a plan", icon: "external-link" } });
  }
  /* said once above the texts, on the first start after it happened */
  const ending = (lead, words, action) => () => main({ from: "Auto Detect", note: d.note("", `<b>${lead}</b> ${words}`, { action }).replace(/<\/div>$/, B("", { kind: "flat", size: "sm", icon: "x", tip: "Dismiss" }) + "</div>") });
  const yes = `<span title="Included">${I("check")}</span>`, no = `<span class="t-muted" title="Not included">-</span>`;
  const adds = () => d.sheet({ title: "What Pro adds", w: K(560), body: `<span>Glate stays free for online translation. Pro adds offline translation and the extras below, with one purchase.</span>` + d.table([{ t: "What you get" }, { t: "Free", r: 1 }, { t: "Pro", r: 1 }],
    [["Online translation, 100+ languages", yes, yes], ["Quick Translate from any app", yes, yes], ["History and line by line", yes, yes], ["Send by email, save as text", yes, yes], ["Read aloud", "20 a day", "Unlimited"], ["Offline translation", no, yes], ["Export as audio", no, yes], ["Create a link", no, yes]]) + passLine(false), foot: { cancel: "Close", primary: "Choose a plan", icon: "external-link" } });

  /* ---- the welcome tour ---- */
  const tour = (o = {}) => {
    const step = (icon, title, sub, act, pro) => d.row({ icon, title, sub, wrap: 1, badge: pro ? PRO() : "", actions: act ? B(act, { size: "sm" }) : "" });
    return d.sheet({ title: "What Glate can do", w: K(560), body: `<div class="k-list" style="margin:0 calc(-1 * var(--pad-row))">${[
      step("languages", "Translate a text", "Type or paste it, then press Translate or Shift+Enter. Glate finds the language by itself.", o.typed ? "" : "Try an example"),
      step("keyboard", "Translate from any app", o.nokey ? "Select text anywhere, then press the keys you choose for it." : "Select text anywhere, then press Ctrl+Shift+Space.", o.nokey ? "Choose keys..." : "Change keys..."),
      step("laptop", "Translate without internet", "Download a language once. The mark at the top switches between online and offline.", "Languages...", 1),
      step("volume-2", "Listen to it", "The speaker under a text reads it aloud, in the voice you choose.", "Voices..."),
      step("history", "Find it again", "History keeps your translations. Line by line shows them side by side.", ""),
    ].join("")}</div>`, foot: { primary: "Start translating" } });
  };

  /* ---- the pages: [title, why, draw, alone (no window around it)] ---- */
  const SCREENS = {
    main: () => [["The language boxes, soft like Online", "First as they are now, then the proposal: at rest, with a language found by itself, under the pointer.", () => `<div class="gl-try">${[["Now", "gl-was", {}], ["Proposal", "", {}], ["", "", { from: "English (detected)", to: "Hindi" }], ["", "gl-over", { from: "Auto Detect" }]].map(([t, c, o]) => `<span class="t-label">${t}</span><div class="${c}">${bar(Object.assign({ text: EN }, o))}</div>`).join("")}</div>`, 1], ["A translation", "", () => done()], ["The first start", "", () => main({ from: "Auto Detect", html: FIRST(), focus: 1 })], ["Empty, later", "Translate waits for text.", () => main({ from: "Auto Detect" })], ["Translating", "The last translation stays, paler, until the new one is there.", () => done({ working: 1, old: 1 })],
      ["Reading aloud", "", () => done({ reading: 2 })], ["Copied", "", () => done({ toast: d.toast("Translation copied") })], ["A long text", "Both texts scroll; the bars stay.", () => main({ text: Array(6).fill(EN).join("\n\n"), result: Array(6).fill(FR).join("\n\n") })], ["Text over the limit", "Today the end of the text is cut off without a word.", () => main({ text: Array(6).fill(EN).join("\n\n"), over: 5000, note: d.note("warn", "Glate translates 5,000 characters at a time. The last 214 were left out.", { action: "Put the rest in next" }) })]],
    offline: () => [["Online", "", () => done()], ["The mark opens the choice", "", () => done({ pillOpen: 1, pop: pop(".gl-pill", d.menu([{ t: "Translate online", on: 1, key: "Google" }, { t: "Translate offline", icon: "laptop", pro: free(), key: "This computer" }, "-", { t: "Offline languages...", icon: "languages" }]), !cards()) })], ["Offline mode on", "", () => done({ offline: 1, caption: d.line("", "Translated on this computer", { icon: "laptop" }) })], ["Google refuses, the languages are here", "Translated on this computer without asking, as today.", () => done({ caption: d.line("", "Google is limiting requests, so this was translated on this computer", { icon: "laptop" }) })],
      ["A language is missing", "", () => main({ text: EN, offline: 1, to: "Japanese", sheet: needAsk() })], ["Auto Detect offline: the language is found", "The language box names it, so a wrong guess is seen and can be changed there.", () => done({ offline: 1, from: "English (detected)", caption: d.line("", "Translated on this computer", { icon: "laptop" }) })],
      ["Auto Detect offline: too short to be sure", "Glate asks instead of guessing. One press translates.", () => main({ text: "Taxi", offline: 1, from: "Auto Detect", html: d.empty({ icon: "languages", title: "Which language is this?", text: "The text is too short to tell. Choose one, or write a little more.", actions: ["English", "French", "German"].map(t => B(t)).join("") + B("Another...", { kind: "flat", tip: "Opens the list of languages under your text" }) }) })],
      ["Auto Detect offline: found, but not downloaded", "", () => main({ text: "Muzeum otwiera się o dziewiątej.\nBilety są sprzedawane przy wejściu.", offline: 1, from: "Polish (detected)", to: "English", sheet: needAsk("Polish", "This looks like Polish. Polish to English needs one download of 32 MB.") })]],
    errors: () => [["Google limits requests", "", () => main({ text: EN, html: d.empty(Object.assign({ actions: B("Try again", { icon: "refresh-cw" }) + B("Translate offline", { icon: "laptop" }) }, LIMIT)) })], ["No internet", "The mark at the top says so too, until a translation gets through.", () => main({ text: EN, nonet: 1, html: bad("No internet connection", "Glate could not reach the translation service. Your text is still here.", B("Try again", { icon: "refresh-cw" }) + B("Translate offline", { icon: "laptop" })) })],
      ["Something else", "Details opens the technical message, ready to copy.", () => main({ text: EN, html: bad("Could not translate", "The translation service returned nothing. Try again in a moment.", B("Try again", { icon: "refresh-cw" }) + B("Report a problem", { icon: "bug" }) + B("Details", { kind: "flat" })) })],
      ["A text cannot be read aloud", "The translation stays, so this is a line at the top.", () => done({ note: d.note("bad", "Could not read this aloud: the speech service did not answer.", { action: "Try again" }) })]],
    history: () => [["History", "", over(history())], ["Clear history asks first", "", over(clearAsk())], ["Searching, nothing found, empty", "", () => flow(["search", "none", "empty"].map(history)), 1]],
    "line-by-line": () => [["Line by line", "", over(lineByLine())]],
    share: () => [["Share or export", "", over(share())], ["Export as audio", "", over(audio())], ["Create a link: at work, done, failed; a text file saved", "", () => flow(["busy", "link", "failed", "saved"].map(share)), 1], ["Export as audio: at work, done, failed", "", () => flow(["working", "done", "failed"].map(audio)), 1]],
    languages: () => [["Offline languages", "", over(languages())], ["Nothing downloaded yet", "", over(languages("first"))], ["Getting the list, and no internet", "", () => flow(["loading", "failed"].map(languages)), 1]],
    settings: () => [["Translation", "", () => done({ offline: !free(), caption: free() ? "" : d.line("", "Translated on this computer", { icon: "laptop" }), sheet: settings("Translation", translationPage({ on: !free(), have: 1, voices: 1 })) })], ["Translation, as installed", "", over(settings("Translation", translationPage()))], ["Quick Translate", "", over(settings("Quick Translate", quickPage()))], ["Appearance", "", over(settings("Appearance", appearancePage()))], ["General", "", over(settings("General", generalPage()))],
      ["An older processor; no tray; the language changed", "", () => flow([settings("Translation", translationPage({ cpu: 1 })), settings("General", generalPage({ notray: 1 })), settings("General", generalPage({ restart: 1 }))]), 1], ["Quick Translate: keys taken, none chosen, none possible, off", "", () => flow(["taken", "nokey", "none", "off"].map(s => settings("Quick Translate", quickPage(s)))), 1]],
    menus: () => [["Main menu", "", () => done({ menuOpen: 1, pop: pop(".k-toolbar .side.end > .k-btn:last-child", d.menu(MENU())) })], ["The tray menu", "", () => d.menu([{ hd: "Glate" }, { t: "Open Glate", icon: "languages" }, { t: "Translate the selected text", icon: "keyboard", key: "Ctrl+Shift+Space" }, "-", { t: "Settings", icon: "settings" }, "-", { t: "Quit Glate", icon: "power" }]), 1]],
    tour: () => [["The tour", "Opens from the first start and from the main menu.", () => main({ from: "Auto Detect", sheet: tour() })], ["Without a key yet; a text is already there", "Try an example is left out when it would replace a text.", () => flow([tour({ nokey: 1, typed: 1 })]), 1]],
    account: () => [["Trial", "", over(account("trial"))], ["What Pro adds", "", over(adds())], ["Offline translation on Free", "", over(proAsk("Translate offline with Pro", "Pro translates on this computer, without internet, also while Google limits requests.", "Translate online"))], ["Free, Pro for good, and no internet", "", () => flow(["free", "forever", "failed"].map(account)), 1], ["A plan for a time: running, ending soon, ended", "At the right of Account the menu says Until 16 Nov 2027, or Free once it has ended.", () => flow(["until", "soon", "ended"].map(account)), 1], ["Said once: the trial ended", "On the first start after it. Dismiss, and it never comes back.", ending("Your Pro trial has ended.", `Glate stays free with ${HAS}.`, "What Pro adds")], ["Said once: a plan ends soon", "7 days before the end. When it has ended, the same line says so.", ending("Your Pro plan ends on 5 January.", "Choose a plan to add more time; it starts when this one ends.", "Choose a plan")], ["The other questions", "", () => flow([proAsk("Export as audio with Pro", "Pro saves the text read aloud as an MP3, WAV, FLAC or M4A file.", "Save as text"), proAsk("Read more aloud with Pro", "Free reads 20 texts a day, and today's 20 are used. Pro reads as many as you like.")]), 1]],
    about: () => [["About", "", over(about())], ["What's new", "", over(whatsNew())], ["Report a problem", "", over(report())], ["Keyboard shortcuts", "", over(d.shortcuts(SHORTCUTS, { w: K(480), h: `min(100%, ${K(560)})` }))], ["Credits and licences", "In place of About; Close returns to it.", () => flow([credits(0), credits(1)]), 1]],
  };

  function place(root) {
    root.querySelectorAll(".gl-pop[data-under]").forEach(p => {
      const w = p.closest(".k-win"), a = w && w.querySelector(p.dataset.under);
      if (!a) return;
      const box = p.offsetParent.getBoundingClientRect(), r = a.getBoundingClientRect();
      p.style.top = (r.bottom - box.top + 2) + "px";
      if ("lead" in p.dataset) p.style.left = (r.left - box.left) + "px"; else p.style.right = (box.right - r.right) + "px";
    });
  }

  /* the review page: a bar with the switches, the title with its approval, the notes, the screens */
  function page(o) {
    document.body.classList.add("dspage");
    const S = d.state;
    const radios = (name, opts, cur) => opts.map(([v, t]) => `<label><input type="radio" name="${name}" value="${v}"${cur === v ? " checked" : ""}> ${t}</label>`).join("");
    document.body.innerHTML = `<div class="ctl"><span><a href="index.html">All screens</a>${o.before ? `<a href="v1/${o.before}">Before the design system</a>` : ""}</span>
      <span><b>Theme</b>${radios("theme", [["dark", "dark"], ["light", "light"]], S.theme)}</span>
      <span><b>Desktop text</b>${radios("size", [["10", "10 pt"], ["11", "11 pt"], ["13", "13 pt"]], S.size)}</span>
      <span><b>Size of text and controls</b>${radios("scale", [["100", "100%"], ["110", "110%"], ["125", "125%"], ["150", "150%"]], view.scale)}</span>
      <span><b>Window</b>${radios("win", [["1100", "1100 by 680"], ["1024", "1024 by 640"]], view.win)}</span>
      <span><b>Plan</b>${radios("plan", [["trial", "first 15 days, or Pro"], ["free", "Free"]], view.plan)}</span></div>
      <div class="pg"><h1>${esc(o.title)}${o.approved ? `<span class="gl-mark ok">Approved ${o.approved}</span>` : `<span class="gl-mark">Unapproved</span>`}</h1>
      <ol class="gl-notes">${o.notes.map(n => `<li>${n}</li>`).join("")}</ol><div id="ds-root"></div></div>`;
    const draw = () => {
      const root = document.getElementById("ds-root");
      root.innerHTML = SCREENS[o.screen]().map(([h, why, f, plain]) => { const html = d.h2(h, why) + d.show(() => f(), plain ? { stack: 1 } : { stack: 1, scroll: 1 }); return o.approved || (o.changed.length && !o.changed.includes(h)) ? html : d.change(h, html); }).join("");
      root.querySelectorAll(".ds.stage").forEach(e => e.style.setProperty("--k", scaleNow()));
      place(root);
    };
    document.querySelectorAll(".ctl input").forEach(r => r.addEventListener("change", () => { if (r.name in view) view[r.name] = r.value; else S[r.name] = r.value; if (r.name === "theme") keep(r.value); draw(); }));
    draw();
  }

  window.gl = { page, screens: Object.keys(SCREENS) };
})();
