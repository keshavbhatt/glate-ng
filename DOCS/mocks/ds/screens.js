/* Real app screens built only from the kit's parts. Used by the app pages and by the patterns page. */
(function () {
  "use strict";
  const d = window.ds;

  /* ---- Invoice Desk: Overview ---- */
  const invRail = (folded, on = "Overview", hover = "") => d.rail({ app: "Invoice Desk", mark: "receipt", folded, foot: ["Maple Lane Studio", "Backed up today, 02:16"], items: [
    { t: "Overview", icon: "house" }, { t: "Invoices", icon: "file-text" }, { t: "Quotations", icon: "receipt" }, { t: "Payments", icon: "wallet" }, "-",
    { t: "Customers", icon: "users" }, { t: "Items and services", icon: "package" }, { t: "Reports", icon: "chart-column" }, "~", { t: "Settings", icon: "settings" }, { t: "More", icon: "ellipsis" }]
    .map(m => m.t === on ? Object.assign({ on: 1 }, m) : m.t === hover ? Object.assign({ state: "hover" }, m) : m) });
  function invoicedesk(narrow, o = {}) {
    const cols = [{ t: "Number" }, { t: "Customer", m: 1, e: 1 }, { t: "Total", r: 1 }, { t: "Status" }];
    const rows = [["Draft", "Alder Street Books", "$1,512.00", d.badge("Draft")], ["INV-0024", "Brightside Bakery", "$1,350.00", d.badge("Issued", "info")],
      ["INV-0023", "Northwind Florist", "$1,220.40", d.badge("Issued", "info")], ["INV-0022", "Lindqvist Dental", "$1,814.40", d.badge("Part paid", "warn")], ["INV-0021", "Kestrel Print Shop", "$2,916.00", d.badge("Paid", "ok")]];
    const att = [["INV-0016", "Harbour Cafe", "$702.00", "14 days overdue", "bad"], ["INV-0017", "Osei Fitness", "$896.40", "8 days overdue", "bad"],
      ["QUO-0002", "Copper Kettle", "$2,332.80", "Issued 9 days ago", "info"], ["QUO-0003", "Osei Fitness", "$1,555.20", "Accepted, not invoiced", "ok"]]
      .map(a => d.row({ title: a[0], sub: a[1], amount: a[2], badge: d.badge(a[3], a[4]) })).join("");
    const stats = d.stat("Invoiced this month", "$7,300.80", "4 invoices") + d.stat("Received this month", "$6,717.60", "5 payments") + d.stat("Balance due", "$4,983.20", "5 invoices, 5 customers") + d.stat("Overdue", "$1,598.40", "2 invoices overdue", 1);
    const actions = (narrow ? d.btn("", { icon: "search", kind: "flat", tip: "Search customers, documents, items", key: "Ctrl+K" }) : d.search("Search customers, documents, items", { w: "calc(372px * var(--k))", kbd: "Ctrl+K" })) + d.btn("New invoice", { kind: "primary", icon: "plus", tip: "New invoice", key: "Ctrl+N" });
    const chart = d.card(d.chart([["Jul", 2.1, "$2.1k"], ["Aug", 2.7, "$2.7k"], ["Sep", 3.7, "$3.7k"], ["Oct", 4.9, "$4.9k"], ["Nov", 5.9, "$5.9k"], ["Dec", 7.3, "$7.3k"]]), { title: "Sales with tax, last 6 months", link: "Open reports" });
    const recent = d.card(d.table(cols, rows), { title: "Recent invoices", link: "All invoices" });
    const attention = d.card(`<div class="k-list" style="margin:0 calc(-1 * var(--pad-row))">${att}</div>`, { title: "Needs attention" });
    const main = `<div class="k-page">${d.head("Overview", { sub: "December 2026", actions })}
      <div style="display:grid;grid-template-columns:repeat(${narrow ? 2 : 4},1fr);gap:var(--gap-columns);flex:none">${stats}</div>
      ${narrow ? `<div class="k-vstack" style="flex:none">${attention}${recent}${chart}</div>` : `<div style="display:grid;grid-template-columns:1.5fr 1fr;gap:var(--gap-columns);align-items:start;flex:none"><div class="k-vstack">${chart}${recent}</div>${attention}</div>`}</div>`;
    return d.win(Object.assign({ w: narrow ? 1024 : 1280, h: narrow ? 700 : 940, rail: invRail(narrow), main }, o));
  }

  /* ---- PDF Sumo: Compress, in each of the five screen states ---- */
  const rm = d.btn("", { kind: "flat", size: "sm", icon: "x", tip: "Remove from the list", key: "Delete" });
  function pdfsumo(state = "ready", o = {}) {
    const narrow = o.narrow, frozen = state === "working";
    const top = `<div class="k-toolbar"><div class="side">${d.brandMark("PDF Sumo", "layers")}</div>${narrow ? d.btn("", { kind: "flat", icon: "search", tip: "Search tools", key: "Ctrl+K" }) : d.search("Search tools: merge, smaller, password", { w: "calc(380px * var(--k))", kbd: "Ctrl+K" })}<div class="side end">${d.btn("", { kind: "flat", icon: "menu", tip: "Main menu", key: "F10" })}</div></div>`;
    const toolhead = `<div class="k-head">${d.btn("All tools", { kind: "flat", icon: "arrow-left", tip: "All tools", key: "Alt+Left" })}<div class="ttl"><h1 class="t-title">Compress</h1></div></div>`;
    const lock = `<div class="k-row two"><span class="thumb">${d.icon("lock")}</span><span class="txt"><b title="Bank statement Nov.pdf">Bank statement Nov.pdf</b><span class="warn wrap">Locked with a password. Skipped unless you unlock it.</span></span>${frozen ? "" : d.input({ lead: "key-round", placeholder: "Password", w: "calc(170px * var(--k))" }) + d.btn("Unlock")}${frozen ? "" : `<span class="acts">${rm}</span>`}</div>`;
    const files = {
      ready: d.row({ thumb: "file-text", title: "Lease agreement 2026.pdf", sub: "12 pages · 1.9 MB · Documents › Rentals", actions: rm }) + d.row({ thumb: "image", title: "Scan 0042 of the signed tenancy inventory with every room photographed, second copy.pdf", sub: "23 pages · 14.2 MB · scanned pages", actions: rm }) + lock,
      working: d.row({ thumb: "file-text", title: "Lease agreement 2026.pdf", sub: "1.9 MB to 1.2 MB", subKind: "", meta: "", badge: d.badge("Done", "ok") }) + d.row({ thumb: "image", title: "Scan 0042 of the signed tenancy inventory with every room photographed, second copy.pdf", subBusy: "Compressing page 9 of 23...", busy: 1 }) + lock,
      nothing: d.row({ thumb: "file-text", title: "Lease agreement 2026.pdf", sub: "12 pages · 1.2 MB · already compressed at this level", actions: rm }) + d.row({ thumb: "file-text", title: "Parking permit.pdf", sub: "1 page · 84 kB · already compressed at this level", actions: rm }),
      error: d.row({ thumb: "file-text", title: "Lease agreement 2026.pdf", sub: "12 pages · 1.9 MB · Documents › Rentals", actions: rm }) + d.row({ thumb: "circle-alert", title: "Old contract.pdf", sub: "This file is damaged and cannot be read.", subKind: "bad", actions: d.btn("Try Repair", { size: "sm" }) + rm }),
    }[state];
    const count = { ready: ["3 files", "35 pages · 16.5 MB"], working: ["3 files", "35 pages · 16.5 MB"], nothing: ["2 files", "13 pages · 1.3 MB"], error: ["2 files", "12 pages · 1.9 MB readable"] }[state];
    const listhead = count ? `<div class="k-hstack" style="flex:none"><b class="t-strong">${count[0]}</b><span class="t-muted t-small num">${count[1]}</span><span class="grow"></span>${d.btn("Add files", { icon: "plus", tip: "Add files", key: "Ctrl+O", state: frozen ? "disabled" : "" })}${d.btn("Add folder", { icon: "folder", tip: "Add every PDF in a folder", state: frozen ? "disabled" : "" })}</div>` : "";
    let center;
    if (state === "empty") center = d.empty({ icon: "files", title: "Add PDFs to make them smaller", text: "Drop files or a folder anywhere in this window. Your files stay on this computer.", actions: d.btn("Add files", { kind: "primary", icon: "plus", tip: "Add files", key: "Ctrl+O" }) + d.btn("Add folder", { icon: "folder" }) });
    else if (state === "results") center = d.empty({ kind: "ok", icon: "check", title: "2 files compressed", text: "16.1 MB became 5.4 MB, 66% smaller. 1 locked file was skipped.",
      extra: `<div class="k-card" style="width:min(100%, calc(520px * var(--k)));text-align:left;margin-top:var(--gap-items);gap:var(--gap-related)"><div class="k-list" style="margin:0 calc(4px * var(--k) - var(--pad-row))">${d.row({ icon: "file-text", title: "Lease agreement 2026 (compressed).pdf", meta: "1.9 MB to 1.2 MB" })}${d.row({ icon: "file-text", title: "Scan 0042 of the signed tenancy inventory with every room photographed, second copy (compressed).pdf", meta: "14.2 MB to 4.2 MB" })}</div><div style="padding:0 calc(4px * var(--k))">${d.path("/home/maria/Documents/Rentals/2026/Compressed by PDF Sumo", { copyOnly: 1 })}</div></div>`,
      actions: d.btn("Show in folder", { kind: "primary", icon: "folder-open" }) + d.btn("Compress other files") + d.btn("Back to these files", { kind: "flat" }) });
    else center = `${listhead}<div class="k-card" style="padding:var(--pad-list);gap:0;flex:none"><div class="k-list">${files}</div></div>${frozen ? "" : d.line("", "Drop more files anywhere in the window to add them.", { icon: "files" })}`;
    const off = frozen ? "disabled" : "";
    const est = { nothing: ["no smaller", "no smaller", "about 0.9 MB"], error: ["about 1.8 MB", "about 1.2 MB", "about 0.8 MB"] }[state] || ["about 15 MB", "about 5.4 MB", "about 3.1 MB"];
    const opt = (t, s, est, on) => `<div class="k-opt radio${on ? " on" : ""}${off ? " is-disabled" : ""}"><span class="box"></span><span class="grow"><span class="k-hstack" style="justify-content:space-between"><b class="t-strong">${t}</b>${state === "empty" ? "" : `<span class="t-small t-muted num">${est}</span>`}</span><span class="sub">${s}</span></span></div>`;
    const reason = { ready: d.line("", "The locked file is skipped."), empty: d.line("", "Add a PDF to compress."), nothing: d.line("", "Nothing to do: both files are already as small as Balanced makes them. Try Strong."),
      error: d.line("bad", "Could not save: the folder Rentals is read-only.", { action: "Choose another folder" }) }[state];
    const foot = frozen ? `${d.progress(48, "Compressing 2 files", "1 of 2 done")}${d.btn("Cancel", { tip: "Stop and keep the files already done", key: "Esc" })}`
      : `${reason || ""}${d.btn({ ready: "Compress 2 files", empty: "Compress", nothing: "Compress", error: "Try again" }[state], { kind: "primary", size: "lg", state: state === "empty" || state === "nothing" ? "disabled" : "", key: "Ctrl+Enter", tip: "Compress" })}`;
    const side = state === "results" ? "" : `<aside class="k-side"><div class="bd">
      <div class="k-sec"><span class="t-label">How small</span>${d.seg(["Pick a level", "Under a size"], 0, { full: 1, state: off })}
        <div class="k-vstack" style="gap:var(--gap-items)">${opt("Lossless", "Same quality; only removes waste.", est[0], 0)}${opt("Balanced", "Images at 150 dpi: sharp on screen and paper.", est[1], 1)}${opt("Strong", "Images at 96 dpi: for email; scans may blur.", est[2], 0)}</div></div>
      <div class="k-sec"><span class="t-label">Save</span>${d.field({ combo: 1, value: "Next to each original", state: off })}${d.check("Add \"(compressed)\" to the name", true, { state: off })}</div>
      </div><div class="ft">${foot}</div></aside>`;
    const main = `${top}<div style="display:flex;flex:1 1 0;min-height:0"><div class="k-page" style="gap:var(--gap-groups)">${toolhead}${center}</div>${side}</div>`;
    return d.win(Object.assign({ w: narrow ? 1024 : 1280, h: narrow ? 640 : 760, main }, o));
  }

  /* ---- Omnidict: lookup ---- */
  function omnidict(state = "results", o = {}) {
    const narrow = o.narrow;
    const word = { results: "book", none: "bokk", empty: "", working: "book" }[state];
    const top = `<div class="k-toolbar"><div class="side">${d.brandMark("Omnidict", "book-open", { nameless: narrow })}</div>${d.search("Look up a word in 4 dictionaries", { w: "calc(420px * var(--k))", value: word, kbd: word ? "" : "Ctrl+L", state: state === "empty" ? "focus" : "" })}<div class="side end">${d.btn("", { kind: "flat", icon: "clock", tip: "History", key: "Ctrl+H" })}${d.btn("", { kind: "flat", icon: "bookmark", tip: "Bookmarks", key: "Ctrl+B" })}${d.btn("", { kind: "flat", icon: "menu", tip: "Main menu", key: "F10" })}</div></div>`;
    const hits = [["book", "noun, verb · 4 dictionaries", 1], ["book in", "phrasal verb"], ["book up", "phrasal verb"], ["bookable", "adjective"], ["bookbinder", "noun"], ["bookcase", "noun"], ["bookend", "noun, verb"], ["booking", "noun"], ["bookish", "adjective"], ["bookkeeper", "noun"], ["booklet", "noun"]]
      .map(h => d.row({ title: h[0], sub: h[1], on: h[2] })).join("");
    const list = `<aside class="k-side" style="width:calc(${narrow ? 260 : 300}px * var(--k));background:transparent"><div class="bd" style="padding:var(--pad-panel) var(--pad-list) var(--pad-panel) var(--pad-panel);gap:var(--gap-items)"><span class="t-label" style="padding:0 var(--pad-row)">${state === "working" ? "Searching..." : "11 matches"}</span><div class="k-list">${state === "working" ? "" : hits}</div></div></aside>`;
    const sense = (n, def, ex) => `<div style="display:flex;gap:var(--gap-items)"><span class="t-muted num" style="flex:none;width:1.4em">${n}</span><div><div>${def}</div><div class="t-muted" style="font-style:italic">${ex}</div></div></div>`;
    const entry = `<div class="k-card" style="flex:1 1 0;min-height:0;padding:calc(28px * var(--k)) calc(32px * var(--k));gap:var(--gap-sections);overflow:hidden">
      <div class="k-hstack" style="align-items:flex-start"><div class="grow"><h1 class="t-title" style="color:var(--accent)">book</h1><div class="k-hstack t-muted" style="margin-top:var(--gap-small)"><span>/bʊk/</span>${d.btn("", { kind: "flat", size: "sm", icon: "volume-2", tip: "Listen", key: "Ctrl+P" })}</div></div>${d.btn("Bookmark", { icon: "bookmark", tip: "Bookmark this word", key: "Ctrl+D" })}${d.btn("Copy", { icon: "copy", tip: "Copy the entry" })}</div>
      ${d.tabs(["Oxford Concise", "WordNet 3.1", "Wiktionary", "हिन्दी शब्दकोश"], 0)}
      <div class="t-content k-vstack" style="gap:var(--gap-items)"><span class="t-label">Noun</span>${sense(1, "A written or printed work consisting of pages glued or sewn together along one side and bound in covers.", "She was reading a book about the history of printing.")}${sense(2, "A main division of a literary work or of the Bible.", "The first book of the Aeneid.")}${sense(3, "A set of things bound together: a book of stamps, a book of matches.", "He tore a cheque out of the book.")}
      <span class="t-label" style="margin-top:var(--gap-related)">Verb</span>${sense(1, "Reserve accommodation, a place or a ticket in advance.", "I have booked a table at the Swan for eight o'clock.")}${sense(2, "Make an official note of the name of someone who has broken a law or rule.", "The referee booked him for a late tackle.")}</div></div>`;
    let body;
    if (state === "empty") body = d.empty({ icon: "search", title: "Type a word to look it up", text: "Omnidict searches your 4 dictionaries as you type. They work without the internet.", extra: `<div class="k-hstack wrap" style="justify-content:center;margin-top:var(--gap-items)"><span class="t-small t-muted">Recent:</span>${["serendipity", "ledger", "book", "आभार"].map(w => d.btn(w, { size: "sm" })).join("")}</div>` });
    else if (state === "none") body = d.empty({ icon: "search", title: "No entry for \"bokk\"", text: "None of your 4 dictionaries has this word. Did you mean one of these?", extra: `<div class="k-hstack wrap" style="justify-content:center;margin-top:var(--gap-items)">${["book", "bock", "boko"].map(w => d.btn(w, { size: "sm" })).join("")}</div>`, actions: d.btn("Get more dictionaries", { icon: "download" }) });
    else if (state === "working") body = `<div style="display:flex;flex:1 1 0;min-height:0">${list}<div class="k-page" style="padding-left:0">${d.empty({ busy: 1, title: "Searching 4 dictionaries...", text: "" })}</div></div>`;
    else body = `<div style="display:flex;flex:1 1 0;min-height:0">${list}<div class="k-page" style="padding-left:0">${entry}</div></div>`;
    return d.win(Object.assign({ w: narrow ? 1024 : 1280, h: narrow ? 640 : 800, main: top + body }, o));
  }

  window.screens = { invoicedesk, invRail, pdfsumo, omnidict };
})();
