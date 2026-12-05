// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio); changed by Sample Found
// Found OS's web page: the MPC's link and the card in the header on every page, the device page's plug-in install,
// the files page's card, and the docs' parts, one in view (Worn PK, 2026-11-30). The requests are the ones the
// page has always made; the server (web_app.cpp) still asks for the X-Melodee header on every change.
"use strict";
const $ = (s, root = document) => root.querySelector(s);
const $$ = (s, root = document) => [...root.querySelectorAll(s)];
const narrow = matchMedia("(max-width: 900px)");
const LIMIT = 4 * 2 ** 30 - 1; // a FAT32 card's largest file, as web_app.cpp refuses past it
const MARGIN = 8 * 2 ** 20;    // the room web_app.cpp keeps free beyond a file (room_margin)
const QUIET = "The MPC isn't answering";

// The MPC answers one request at a time: no status asks while a file is on its way, and one at a time.
let sending = false, asking = false, last = null;

function gb(bytes) { return bytes >= 1e9 ? (bytes / 1e9).toFixed(1) + " GB" : Math.round(bytes / 1e6) + " MB"; }
function size(n) { return n >= 1e9 ? (n / 1e9).toFixed(1) + " GB" : n >= 1e6 ? (n / 1e6).toFixed(1) + " MB" : n >= 1e3 ? Math.round(n / 1e3) + " KB" : n + " B"; }
function esc(s) { return String(s).replace(/[&<>"]/g, c => ({"&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;"})[c]); }
// A browser's own words for a dropped link ("Failed to fetch") say nothing to a producer: say the MPC is quiet.
function why(e) { return e instanceof TypeError ? QUIET : e.message; }

// What the MPC would refuse only after the file is on its way (and then the browser shows just a dropped link).
function refused(file) {
  if (!last || last.lost) return QUIET;
  if (!last.card) return "No SD card in the MPC, or it is mounted on a computer";
  if (file.size > LIMIT) return "Too big for the SD card (4 GB at most)";
  if (last.card_total && file.size + MARGIN > last.card_free) return "The SD card is full";
  return "";
}

// One file to the MPC. A send that moves nothing for 30 s, or a reply that takes over 10 minutes once the file is
// there (a big plug-in unzips before the MPC answers), counts as the MPC stopping.
function transfer(url, file, kind, progress, sent) {
  return new Promise(resolve => {
    const xhr = new XMLHttpRequest();
    let moved = Date.now(), there = false;
    const watch = setInterval(() => { if (Date.now() - moved > (there ? 600000 : 30000)) xhr.abort(); }, 1000);
    const done = r => { clearInterval(watch); resolve(r); };
    xhr.open("POST", url);
    xhr.setRequestHeader("X-Melodee", "1");
    xhr.setRequestHeader("Content-Type", kind);
    xhr.upload.onprogress = e => { moved = Date.now(); if (e.lengthComputable && progress) progress(e.loaded / e.total); };
    xhr.upload.onload = () => { there = true; moved = Date.now(); if (sent) sent(); };
    xhr.onerror = xhr.onabort = () => done({error: "The MPC stopped answering"});
    xhr.onload = () => {
      let d = {};
      try { d = JSON.parse(xhr.responseText); } catch (e) {}
      done(xhr.status === 200 ? d : {error: d.error || "Failed"});
    };
    xhr.send(file);
  });
}
// Leaving the page mid-send would drop the file: the browser asks first.
addEventListener("beforeunload", e => { if (sending) { e.preventDefault(); e.returnValue = ""; } });

// ---- the header: the MPC's link, the card, the version ----

function link(s) {
  const on = !!s;
  $("#st").classList.toggle("on", on);
  $("#link").classList.toggle("crt", on);
  $("#link-word").textContent = on ? "Connected" : last ? "Not connected" : "Connecting";
  if (on) $$("[data-version]").forEach(el => { el.textContent = s.version; });
  if (!on) $("#v-plugins").innerHTML = "&ndash;";
  // the Device page's first line says Found OS is running: while the MPC doesn't answer, it says so instead
  const first = $("#device-line");
  if (first) {
    if (first.dataset.was === undefined) first.dataset.was = first.innerHTML;
    first.innerHTML = on || !last ? first.dataset.was : QUIET;
    if (on) $$("[data-version]", first).forEach(el => { el.textContent = s.version; });
  }
  const card = $("#v-card"), use = $("#g-card");
  if (on && s.card) {
    card.innerHTML = gb(s.card_free) + " <small>free</small>";
    use.style.width = (s.card_total ? 100 * (1 - s.card_free / s.card_total) : 0) + "%";
  } else {
    card.innerHTML = on ? "No card" : "&ndash;";
    use.style.width = "0";
  }
}

async function status() {
  const was = last;
  try {
    const s = await (await fetch("/status", {cache: "no-store"})).json();
    last = s;
    link(s);
    // the card or the link changed: what the page shows of the card is read again
    if (!was || was.lost || was.card !== s.card) {
      plugins();
      headphones();
      files.refresh();
      if (was && was.lost) { install.clear(); hp.clear(); }
    }
    install.ready();
    hp.ready();
    return s;
  } catch (e) {
    if (last) last = {lost: true, card: false};
    link(null);
    if (was && !was.lost) files.refresh();
    install.ready();
    hp.ready();
    return null;
  }
}

// ---- 01 Device: the plug-in zip, its install, and the plug-ins on the card ----

const ICON_DEL = '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M3 4.5h10M6.5 4.5V3h3v1.5M4.5 4.5l.7 9h5.6l.7-9" fill="none" stroke="currentColor" stroke-width="1.2" stroke-linejoin="round"/></svg>';

const install = {
  here: !!$("#device"),
  file: null, busy: false, shown: false,
  answers() { return last && !last.lost; },
  // the caption under the picture names the state; its square is ink, red for a problem, green when done
  cap(words, square) {
    $("#cap").innerHTML = "<b>Plug-ins</b> &middot; " + esc(words);
    $("#cap-sq").className = "sq " + (square || "k");
  },
  idle() {
    if (!this.answers()) this.cap(last ? QUIET : "Waiting for the MPC", "r");
    else if (!last.card) this.cap("No SD card in the MPC", "r");
    else this.cap(this.file ? "Ready to install" : "Drop a -mpc-sample.zip, then Install");
  },
  ready() {
    if (!this.here) return;
    const b = $("#install"), can = !!this.file && !this.busy && this.answers() && last.card;
    b.disabled = !can;
    b.classList.toggle("off", !can && !this.busy);
    $("#plugins").classList.toggle("lit", !!this.answers());
    if (!this.answers()) this.shown = false;
    if (!this.busy && !this.shown) this.idle();
  },
  say(kind, head, words) {
    $("#good").hidden = $("#err").hidden = true;
    if (!head) return;
    const box = $(kind === "ok" ? "#good" : "#err");
    box.innerHTML = "<b>" + esc(head) + "</b>" + esc(words || "");
    box.hidden = false;
  },
  clear() {
    if (!this.here || this.busy) return;
    this.say();
    this.shown = false;
  },
  pick(file) {
    this.shown = false;
    this.say();
    $("#plugins").classList.remove("done");
    if (file && !/\.zip$/i.test(file.name)) {
      this.file = null;
      this.say("bad", "Not a .zip", "Choose the release's -mpc-sample.zip.");
      this.cap("Not a .zip", "r");
      this.shown = true;
    } else this.file = file || null;
    $("#drop-name").textContent = this.file ? this.file.name : "Plug-in .zip";
    $("#drop-hint").textContent = this.file ? size(this.file.size) : "Drop here or choose";
    $("#drop").classList.toggle("chosen", !!this.file);
    this.ready();
  },
  async send() {
    const file = this.file;
    if (!file || this.busy) return;
    const no = refused(file);
    if (no) {
      this.say("bad", "Not installed", no);
      this.cap("Not installed", "r");
      this.shown = true;
      return;
    }
    const b = $("#install"), fig = $("#plugins"), words = $("span", b);
    this.busy = sending = true;
    this.shown = false;
    this.say();
    b.classList.add("run");
    fig.classList.add("run");
    this.ready();
    const bar = part => { b.style.setProperty("--p", (part * 100).toFixed(1) + "%"); words.textContent = "Sending · " + Math.round(part * 100) + "%"; };
    bar(0);
    this.cap("Keep the MPC on until it's done");
    const r = await transfer("/plugin?name=" + encodeURIComponent(file.name), file, "application/zip", bar,
      () => { bar(1); words.textContent = "Unzipping"; this.cap("Unzipping into FoundOS/Plugins"); });
    sending = this.busy = false;
    b.classList.remove("run");
    fig.classList.remove("run");
    b.style.removeProperty("--p");
    words.textContent = "Install";
    this.shown = true;
    if (r.error) {
      this.say("bad", "Not installed", r.error);
      this.cap("Not installed", "r");
    } else {
      const names = r.installed || [];
      fig.classList.add("done");
      this.say("ok", "Installed", names.join(", ") + ". An open plug-in picker lists " + (names.length > 1 ? "them" : "it") + " now.");
      this.cap("Installed", "g");
      this.file = null;
      $("#drop-name").textContent = "Plug-in .zip";
      $("#drop-hint").textContent = "Drop here or choose";
      $("#drop").classList.remove("chosen");
      plugins(names);
    }
    this.ready();
  },
  start() {
    if (!this.here) return;
    const drop = $("#drop"), input = $("input", drop);
    input.addEventListener("change", () => { this.pick(input.files[0]); input.value = ""; });
    drop.addEventListener("keydown", e => { if (e.key === "Enter" || e.key === " ") { e.preventDefault(); input.click(); } });
    drop.addEventListener("dragover", e => { e.preventDefault(); drop.classList.add("over"); });
    drop.addEventListener("dragleave", () => drop.classList.remove("over"));
    // a zip dropped anywhere on the page is taken, never opened by the browser in place of the page
    addEventListener("dragover", e => e.preventDefault());
    addEventListener("drop", e => {
      e.preventDefault();
      drop.classList.remove("over");
      const f = e.dataTransfer.files[0];
      if (!f) return;
      // Found OS 0.10.14: a .txt, or anything dropped on Headphones, is a headphone profile
      if (hp.here && (/\.txt$/i.test(f.name) || (e.target.closest && e.target.closest("#headphones")))) {
        $("#hp-drop").classList.remove("over");
        if (!hp.busy) hp.pick(f);
        return;
      }
      if (!this.busy) this.pick(f);
    });
    $("#install").addEventListener("click", () => this.send());
    this.ready();
  },
};

async function plugins(fresh = []) {
  let p;
  try { p = await (await fetch("/plugins", {cache: "no-store"})).json(); } catch (e) { return; }
  const real = p.plugins.filter(x => !x.folder || x.loadable);
  const ready = real.filter(x => x.loadable).length;
  $("#v-plugins").innerHTML = p.card ? ready + (real.length > ready ? " <small>of " + real.length + " load</small>" : "") : "&ndash;";
  if (!install.here) return;
  $("#plugin-count").innerHTML = p.card && real.length ? (real.length > ready ? ready + " of " + real.length + " load" : ready + " ready") : "";
  const list = $("#plugin-list");
  list.innerHTML = "";
  if (!p.plugins.length) {
    list.innerHTML = '<div class="prow empty">' + (p.card ? "None yet" : "No SD card") + "</div>";
    return;
  }
  p.plugins.forEach(item => {
    const row = document.createElement("div");
    row.className = "prow" + (item.why ? " off" : "") + (fresh.includes(item.file) ? " new" : "");
    row.innerHTML = '<span class="name"></span><span class="fmt"></span>';
    const name = $(".name", row);
    name.textContent = item.name;
    name.title = item.file;
    if (item.why) {
      const w = document.createElement("span");
      w.className = "why";
      w.innerHTML = '<span class="sq r"></span>';
      w.append(item.why);
      name.append(w);
    }
    $(".fmt", row).textContent = item.folder ? "Folder" : item.format;
    const del = document.createElement("button");
    del.type = "button";
    del.className = "ico";
    del.title = "Delete";
    del.setAttribute("aria-label", "Delete " + item.name);
    del.innerHTML = ICON_DEL;
    del.addEventListener("click", () => removePlugin(item));
    row.append(del);
    list.append(row);
  });
}

async function removePlugin(item) {
  const what = item.folder ? `Delete the folder "${item.file}" and every plug-in in it?` : `Delete ${item.name} (${item.file})?`;
  if (!confirm(what + " This cannot be undone.")) return;
  install.shown = true;
  try {
    const r = await fetch("/plugin/delete?file=" + encodeURIComponent(item.file), {method: "POST", headers: {"X-Melodee": "1"}, body: ""});
    const data = await r.json().catch(() => ({}));
    if (!r.ok) throw new Error(data.error || "Failed");
    install.say("ok", "Deleted", item.name + ".");
    install.cap("Deleted " + item.name, "g");
  } catch (e) {
    install.say("bad", "Not deleted", why(e));
    install.cap("Not deleted", "r");
  }
  plugins();
}

// ---- 01 Device, Headphones: a pair's AutoEQ profile onto the card, and the pairs there (Found OS 0.10.14) ----

const HP_MOST = 16 * 1024; // the MPC refuses more (shell/headphone_eq.h): AutoEQ's file is about 500 bytes

const hp = {
  here: !!$("#headphones"),
  file: null, busy: false, shown: false,
  answers() { return last && !last.lost; },
  cap(words, square) {
    $("#hp-cap").innerHTML = "<b>Headphones</b> &middot; " + esc(words);
    $("#hp-cap-sq").className = "sq " + (square || "k");
  },
  idle() {
    if (!this.answers()) this.cap(last ? QUIET : "Waiting for the MPC", "r");
    else if (!last.card) this.cap("No SD card in the MPC", "r");
    else this.cap(this.file ? "Ready to load" : "Drop an AutoEQ ParametricEq .txt, then Load");
  },
  ready() {
    if (!this.here) return;
    const b = $("#hp-load"), can = !!this.file && !this.busy && this.answers() && last.card;
    b.disabled = !can;
    b.classList.toggle("off", !can && !this.busy);
    $("#hp-fig").classList.toggle("lit", !!this.answers());
    if (!this.answers()) this.shown = false;
    if (!this.busy && !this.shown) this.idle();
  },
  say(kind, head, words) {
    $("#hp-good").hidden = $("#hp-err").hidden = true;
    if (!head) return;
    const box = $(kind === "ok" ? "#hp-good" : "#hp-err");
    box.innerHTML = "<b>" + esc(head) + "</b>" + esc(words || "");
    box.hidden = false;
  },
  clear() {
    if (!this.here || this.busy) return;
    this.say();
    this.shown = false;
  },
  pick(file) {
    this.shown = false;
    this.say();
    $("#hp-fig").classList.remove("done");
    this.file = null;
    if (file && !/\.txt$/i.test(file.name)) {
      this.say("bad", "Not a .txt", "Choose the file autoeq.app downloads for EqualizerAPO ParametricEq.");
      this.cap("Not a .txt", "r");
      this.shown = true;
    } else if (file && file.size > HP_MOST) {
      this.say("bad", "Too big", "AutoEQ's parametric text is about 500 bytes.");
      this.cap("Not loaded", "r");
      this.shown = true;
    } else this.file = file || null;
    $("#hp-drop-name").textContent = this.file ? this.file.name : "Headphone .txt";
    $("#hp-drop-hint").textContent = this.file ? size(this.file.size) : "Drop here or choose";
    $("#hp-drop").classList.toggle("chosen", !!this.file);
    this.ready();
  },
  async send() {
    const file = this.file;
    if (!file || this.busy) return;
    if (!this.answers() || !last.card) {
      this.say("bad", "Not loaded", this.answers() ? "No SD card in the MPC, or it is mounted on a computer" : QUIET);
      this.cap("Not loaded", "r");
      this.shown = true;
      return;
    }
    const b = $("#hp-load"), fig = $("#hp-fig"), words = $("span", b);
    this.busy = sending = true;
    this.shown = false;
    this.say();
    b.classList.add("run");
    fig.classList.add("run");
    this.ready();
    words.textContent = "Loading";
    this.cap("Reading it on the MPC");
    const r = await transfer("/headphones?name=" + encodeURIComponent(file.name), file, "text/plain", null, null);
    sending = this.busy = false;
    b.classList.remove("run");
    fig.classList.remove("run");
    words.textContent = "Load";
    this.shown = true;
    if (r.error) {
      this.say("bad", "Not loaded", r.error);
      this.cap("Not loaded", "r");
    } else {
      fig.classList.add("done");
      this.say("ok", "Loaded", r.name + ". Pick it on the MPC: Settings, AUDIO, Headphones.");
      this.cap("Loaded " + r.name, "g");
      this.file = null;
      $("#hp-drop-name").textContent = "Headphone .txt";
      $("#hp-drop-hint").textContent = "Drop here or choose";
      $("#hp-drop").classList.remove("chosen");
      headphones([r.file]);
    }
    this.ready();
  },
  start() {
    if (!this.here) return;
    const drop = $("#hp-drop"), input = $("input", drop);
    input.addEventListener("change", () => { this.pick(input.files[0]); input.value = ""; });
    drop.addEventListener("keydown", e => { if (e.key === "Enter" || e.key === " ") { e.preventDefault(); input.click(); } });
    drop.addEventListener("dragover", e => { e.preventDefault(); drop.classList.add("over"); });
    drop.addEventListener("dragleave", () => drop.classList.remove("over"));
    $("#hp-load").addEventListener("click", () => this.send());
    this.ready();
  },
};

// The pairs on the card; the one Settings plays marked On the MPC.
async function headphones(fresh = []) {
  if (!hp.here) return;
  let p;
  try { p = await (await fetch("/headphones", {cache: "no-store"})).json(); } catch (e) { return; }
  $("#hp-count").textContent = p.card && p.profiles.length ? p.profiles.length + " loaded" : "";
  const list = $("#hp-list");
  list.innerHTML = "";
  if (!p.profiles.length) {
    list.innerHTML = '<div class="prow empty">' + (p.card ? "None yet" : "No SD card") + "</div>";
    return;
  }
  p.profiles.forEach(item => {
    const row = document.createElement("div");
    row.className = "prow" + (fresh.includes(item.file) ? " new" : "");
    row.innerHTML = '<span class="name"></span><span class="fmt"></span>';
    const name = $(".name", row);
    name.textContent = item.name;
    name.title = item.file;
    const on = item.name === p.on;
    $(".fmt", row).innerHTML = (on ? '<span class="sq g"></span>On the MPC &middot; ' : "") + item.filters + " filters &middot; " + esc(item.preamp) + " dB";
    const del = document.createElement("button");
    del.type = "button";
    del.className = "ico";
    del.title = "Delete";
    del.setAttribute("aria-label", "Delete " + item.name);
    del.innerHTML = ICON_DEL;
    del.addEventListener("click", () => removeHeadphones(item));
    row.append(del);
    list.append(row);
  });
}

async function removeHeadphones(item) {
  if (!confirm(`Delete ${item.name} (${item.file})? This cannot be undone.`)) return;
  hp.shown = true;
  try {
    const r = await fetch("/headphones/delete?file=" + encodeURIComponent(item.file), {method: "POST", headers: {"X-Melodee": "1"}, body: ""});
    const data = await r.json().catch(() => ({}));
    if (!r.ok) throw new Error(data.error || "Failed");
    hp.say("ok", "Deleted", item.name + ".");
    hp.cap("Deleted " + item.name, "g");
  } catch (e) {
    hp.say("bad", "Not deleted", why(e));
    hp.cap("Not deleted", "r");
  }
  headphones();
}

// ---- 02 Files: the card's folders ----

const glyphs = {
  dir: '<svg class="k" viewBox="0 0 20 20" aria-hidden="true"><path d="M2.5 5.5h5l1.5 2h8.5v8.5h-15z" fill="none" stroke="currentColor" stroke-width="1.2" stroke-linejoin="round"/></svg>',
  audio: '<svg class="k" viewBox="0 0 20 20" aria-hidden="true"><path d="M3 10h1.5M6 6.5v7M9 4v12M12 7.5v5M15 5.5v9M17.5 9v2" stroke="currentColor" stroke-width="1.2" stroke-linecap="round" fill="none"/></svg>',
  file: '<svg class="k" viewBox="0 0 20 20" aria-hidden="true"><path d="M5 2.5h6.5l3.5 3.5v11.5H5z M11.5 2.5V6H15" fill="none" stroke="currentColor" stroke-width="1.2" stroke-linejoin="round"/></svg>',
  play: '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M4.5 3v10l8.5-5z" fill="none" stroke="currentColor" stroke-width="1.2" stroke-linejoin="round"/></svg>',
  stop: '<svg viewBox="0 0 16 16" aria-hidden="true"><rect x="4" y="4" width="8" height="8" fill="currentColor"/></svg>',
  save: '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M8 2.5v8M4.5 7 8 10.5 11.5 7M3 13.5h10" fill="none" stroke="currentColor" stroke-width="1.2" stroke-linecap="square"/></svg>',
  del: ICON_DEL,
};
const audioKinds = /\.(wav|mp3|flac|ogg|oga|aif|aiff)$/i;

const files = {
  here: !!$("#files"),
  started: false, path: "", writable: false, fresh: new Set(), playing: "",
  rel(name) { return this.path ? this.path + "/" + name : name; },
  hash(rel) { return "#" + rel.split("/").map(encodeURIComponent).join("/"); },
  url(rel, save) { return "/file?path=" + encodeURIComponent(rel) + (save ? "&save=1" : ""); },
  when(t) {
    if (!t) return "";
    const d = new Date(t * 1000);
    return d.toLocaleDateString(undefined, {day: "numeric", month: "short", year: d.getFullYear() === new Date().getFullYear() ? undefined : "numeric"});
  },
  refresh() { if (this.here && this.started && !sending) this.open(this.path); },
  async open(path) {
    this.path = path;
    const list = $("#entries");
    let r;
    try { r = await fetch("/list?path=" + encodeURIComponent(path), {cache: "no-store"}); }
    catch (e) { this.crumbs(); list.innerHTML = ""; this.writable = false; this.tools(); this.caption(); this.say(QUIET); return; }
    const data = await r.json().catch(() => ({}));
    this.crumbs();
    list.innerHTML = "";
    if (!r.ok) { this.writable = false; this.tools(); this.caption(); this.say(data.error || "Cannot open this folder"); return; }
    this.writable = data.writable;
    this.tools();
    const entries = data.entries || [];
    this.caption(entries);
    if (!entries.length) { this.say(this.writable ? "Empty. Drop files here." : "Empty"); return; }
    entries.forEach(e => list.append(this.row(e)));
    this.fresh.clear();
  },
  caption(entries) {
    const here = this.path ? this.path.split("/").pop() : "SD card";
    if (!entries) { $("#files-cap").innerHTML = "<b>" + esc(here) + "</b>"; return; }
    const dirs = entries.filter(e => e.dir).length, other = entries.length - dirs;
    const n = (k, one) => k + " " + one + (k === 1 ? "" : "s");
    $("#files-cap").innerHTML = "<b>" + esc(here) + "</b> &middot; " + (entries.length ? [dirs && n(dirs, "folder"), other && n(other, "file")].filter(Boolean).join(", ") : "Empty");
  },
  say(words) {
    const row = document.createElement("div");
    row.className = "frow empty";
    row.textContent = words;
    $("#entries").append(row);
  },
  tools() {
    $("#tools").hidden = !this.writable;
    $("#readonly").hidden = this.writable || !last || !last.card;
    $("#veil").textContent = "Drop to upload into " + (this.path ? this.path.split("/").pop() : "the SD card");
  },
  crumbs() {
    const nav = $("#crumbs");
    nav.innerHTML = "";
    const parts = this.path ? this.path.split("/") : [];
    const crumb = (label, to) => {
      const a = document.createElement("a");
      a.href = this.hash(to);
      a.textContent = label;
      return a;
    };
    nav.append(crumb("SD card", ""));
    parts.forEach((p, i) => {
      const s = document.createElement("span");
      s.className = "sep";
      s.textContent = "/";
      nav.append(s, crumb(p, parts.slice(0, i + 1).join("/")));
    });
  },
  row(e) {
    const row = document.createElement("div");
    const rel = this.rel(e.name);
    const audio = !e.dir && audioKinds.test(e.name);
    row.className = "frow " + (e.dir ? "dir" : audio ? "audio" : "file");
    if (this.fresh.has(e.name)) row.classList.add("new");
    row.innerHTML = glyphs[e.dir ? "dir" : audio ? "audio" : "file"];
    const name = document.createElement("span");
    name.className = "name";
    name.title = e.name;
    if (e.dir) { // a folder opens from its name, so the keyboard and a screen reader reach it as a link
      const a = document.createElement("a");
      a.href = this.hash(rel);
      a.textContent = e.name;
      name.append(a);
    } else name.textContent = e.name;
    const bytes = document.createElement("span");
    bytes.className = "meta";
    bytes.textContent = e.dir ? "" : size(e.size);
    const when = document.createElement("span");
    when.className = "meta";
    when.textContent = this.when(e.time);
    const acts = document.createElement("span");
    acts.className = "acts";
    const act = (kind, title, run) => {
      const b = document.createElement(kind === "save" ? "a" : "button");
      b.className = "ico " + kind;
      b.title = title;
      b.setAttribute("aria-label", title + " " + e.name);
      b.innerHTML = glyphs[kind];
      if (kind === "save") { b.href = this.url(rel, true); b.setAttribute("download", e.name); b.addEventListener("click", ev => ev.stopPropagation()); }
      else { b.type = "button"; b.addEventListener("click", ev => { ev.stopPropagation(); run(); }); }
      return b;
    };
    if (audio) acts.append(act("play", "Play", () => this.play(rel)));
    if (!e.dir) acts.append(act("save", "Download"));
    // FoundOS itself is never deleted (web_app.cpp refuses it), so it isn't offered
    if (this.writable && rel !== "FoundOS") acts.append(act("del", "Delete", () => this.remove(e)));
    row.append(name, bytes, when, acts);
    if (e.dir) row.addEventListener("click", ev => { if (!ev.target.closest("a,button")) location.hash = this.hash(rel); });
    else if (audio) row.addEventListener("click", () => this.play(rel));
    if (audio) this.mark(row, rel);
    return row;
  },
  play(rel) {
    const player = $("#player");
    if (this.playing === rel) { player.pause(); this.playing = ""; }
    else { player.src = this.url(rel); player.play().catch(() => {}); this.playing = rel; }
    $$("#entries .frow.audio").forEach(row => this.mark(row, this.rel(row.querySelector(".name").textContent)));
  },
  mark(row, rel) {
    const on = !!rel && rel === this.playing, b = $(".ico.play", row);
    row.classList.toggle("playing", on);
    if (!b) return;
    b.innerHTML = glyphs[on ? "stop" : "play"];
    b.title = on ? "Stop" : "Play";
    b.setAttribute("aria-label", b.title + " " + row.querySelector(".name").textContent);
  },
  async post(path) {
    let r;
    try { r = await fetch(path, {method: "POST", headers: {"X-Melodee": "1"}, body: ""}); } catch (e) { throw new Error(QUIET); }
    const data = await r.json().catch(() => ({}));
    if (!r.ok) throw new Error(data.error || "Failed");
    return data;
  },
  async folder() {
    const name = (prompt("New folder name") || "").trim();
    if (!name) return;
    try {
      await this.post("/mkdir?path=" + encodeURIComponent(this.path) + "&name=" + encodeURIComponent(name));
      this.fresh.add(name);
      this.open(this.path);
    } catch (e) { alert(e.message); }
  },
  async remove(e) {
    // the folders Found OS keeps (Projects, Plugins, Samples...) say so before they go
    const own = e.dir && this.path === "FoundOS" ? " It's one of the folders Found OS uses." : "";
    const what = e.dir ? `Delete the folder "${e.name}" and everything in it?${own}` : `Delete "${e.name}"?`;
    if (!confirm(what + " This cannot be undone.")) return;
    try {
      if (this.playing === this.rel(e.name)) this.play(this.playing);
      await this.post("/delete?path=" + encodeURIComponent(this.rel(e.name)));
      this.open(this.path);
    } catch (err) { alert(err.message); }
  },
  note(words, hold) {
    $("#queue").hidden = false;
    $("#queue-words").textContent = words;
    setTimeout(() => { if (!sending) $("#queue").hidden = true; }, hold);
  },
  // Files one at a time (the MPC serves one request at a time), into the folder open when they were dropped.
  async upload(list) {
    const queue = [...list].filter(f => f.size >= 0);
    if (!queue.length || sending) return;
    if (!this.writable) {
      $("#queue-bar").style.width = "0";
      this.note(!last || last.lost ? QUIET : !last.card ? "No SD card in the MPC, or it is mounted on a computer" : "This folder is read-only", 6000);
      return;
    }
    const into = this.path;
    sending = true;
    $("#queue").hidden = false;
    let done = 0;
    const failed = [], kept = [];
    for (const file of queue) {
      $("#queue-words").textContent = `${done + 1} of ${queue.length} · ${file.name}`;
      $("#queue-bar").style.width = "0";
      const no = refused(file);
      const r = no ? {error: no} : await transfer("/upload?path=" + encodeURIComponent(into) + "&name=" + encodeURIComponent(file.name),
        file, "application/octet-stream", part => { $("#queue-bar").style.width = (100 * part) + "%"; });
      done++;
      if (r.error === "The MPC stopped answering" || r.error === QUIET) {
        failed.push(file.name + ": " + r.error);
        const rest = queue.length - done;
        if (rest) failed.push(rest + " not sent");
        break;
      }
      if (r.error) failed.push(file.name + ": " + r.error);
      else {
        this.fresh.add(r.name);
        if (r.name && r.name !== file.name) kept.push(file.name + " saved as " + r.name);
      }
    }
    sending = false;
    const good = done - failed.length;
    $("#queue-words").textContent = [good ? good + " uploaded" : "", ...kept, ...failed].filter(Boolean).join(" · ");
    $("#queue-bar").style.width = "100%";
    setTimeout(() => { if (!sending) $("#queue").hidden = true; }, failed.length || kept.length ? 8000 : 2500);
    if (this.path === into) this.open(into);
  },
  start() {
    if (!this.here) return;
    this.started = true;
    const go = () => this.open(decodeURIComponent(location.hash.slice(1)).split("/").filter(Boolean).join("/"));
    addEventListener("hashchange", go);
    $("#player").addEventListener("ended", () => { this.playing = ""; $$("#entries .frow.audio").forEach(row => this.mark(row, "")); });
    $("#new-folder").addEventListener("click", () => this.folder());
    $("#upload-input").addEventListener("change", e => { this.upload(e.target.files); e.target.value = ""; });
    $("#upload").addEventListener("keydown", e => { if (e.key === "Enter" || e.key === " ") { e.preventDefault(); $("#upload-input").click(); } });
    const zone = $("#file-list");
    let depth = 0;
    zone.addEventListener("dragenter", e => { e.preventDefault(); if (this.writable && ++depth === 1) zone.classList.add("over"); });
    zone.addEventListener("dragleave", () => { if (--depth <= 0) { depth = 0; zone.classList.remove("over"); } });
    // files dropped anywhere on the page go to the folder open, never opened by the browser in place of the page
    addEventListener("dragover", e => e.preventDefault());
    addEventListener("drop", e => { e.preventDefault(); depth = 0; zone.classList.remove("over"); this.upload(e.dataTransfer.files); });
    go();
  },
};

// ---- the docs: one part of a page in view, listed under its number (Worn PK, 2026-11-30) ----
// The other parts are hidden until-found, so a browser that can (Chrome) still finds words in them with Find, and
// opens the part it found them in.

const docs = {
  secs: $$("section[data-sec]"),
  show(sec) {
    this.secs.forEach(s => { if (s === sec) s.removeAttribute("hidden"); else s.setAttribute("hidden", "until-found"); });
    const k = this.secs.indexOf(sec);
    $$(".part").forEach(a => a.toggleAttribute("aria-current", a.dataset.part === sec.dataset.sec));
    const label = s => $(`.part[data-part="${s.dataset.sec}"] span`).textContent;
    const prev = this.secs[k - 1], next = this.secs[k + 1], rail = $(".top .nx a");
    // at the last part, the way on is the rail's: the next chapter, or the manual after the quickstart
    const on = next ? `<a class="btn sm" href="#${next.dataset.sec}"><span>Next: ${esc(label(next))}</span><i>&rarr;</i></a>`
      : rail ? `<a class="btn sm" href="${esc(rail.getAttribute("href"))}"><span>${esc($("em", rail).textContent)}</span><i>&rarr;</i></a>` : "";
    $("#pager").innerHTML = (prev ? `<a class="btn sm line" href="#${prev.dataset.sec}"><span>Previous: ${esc(label(prev))}</span><i>&larr;</i></a>` : "") + on;
    const menu = $(".parts .menu");
    $("summary", menu).textContent = "Part " + (k + 1) + " of " + this.secs.length + " · " + label(sec);
    if (narrow.matches) menu.open = false;
  },
  route(moved) {
    const id = decodeURIComponent(location.hash.slice(1));
    const el = id && document.getElementById(id);
    const sec = (el && el.closest("section[data-sec]")) || this.secs[0];
    this.show(sec);
    // a part opens at its top, under the page's opener; a heading inside a part scrolls to the heading
    if (el && el.tagName !== "H2" && !el.matches("section[data-sec]")) el.scrollIntoView({block: "start"});
    else if (moved || el) $(".wel.docs").scrollIntoView({block: "start"});
  },
  start() {
    if (!this.secs.length) return;
    addEventListener("hashchange", () => this.route(true));
    this.secs.forEach(s => s.addEventListener("beforematch", () => this.show(s)));
    const menu = $(".parts .menu");
    // on a phone the parts fold into one line; from a phone's width to a desktop's (a turned iPad), they open again
    if (narrow.matches) menu.open = false;
    // (on a desktop the fold has no control, so the parts are always open there)
    let was = narrow.matches;
    const fit = () => { if (narrow.matches !== was) { was = narrow.matches; menu.open = !was; } else if (!was) menu.open = true; };
    narrow.addEventListener("change", fit);
    addEventListener("resize", fit);
    this.route(false);
  },
};

// ---- on every page ----

// the notes under the number: one open at a time
$$(".whats").forEach(col => col.addEventListener("toggle", e => {
  if (e.target.classList && e.target.classList.contains("roll") && e.target.open) $$(".roll", col).forEach(d => { if (d !== e.target) d.open = false; });
}, true));
// on a phone the tab rail scrolls, and the current tab comes into view
if (narrow.matches) { const cur = $(".tab[aria-current]"); if (cur) cur.parentNode.scrollLeft = cur.offsetLeft - 40; }

docs.start();
install.start();
hp.start();
status().then(() => { files.start(); });
setInterval(() => {
  if (sending || asking) return;
  asking = true;
  status().finally(() => { asking = false; });
}, 1500);
