// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// SkinLab UI. All state comes from the Rust controller as `snapshot` events;
// this file only renders it and forwards clicks.

const api = window.__TAURI__ ? tauriApi() : await (await import("./dev-mock.js")).createMock();

function tauriApi() {
  const { invoke } = window.__TAURI__.core;
  const { listen } = window.__TAURI__.event;
  return { invoke, listen: (name, fn) => listen(name, (event) => fn(event.payload)) };
}

const TIERS = ["epic", "legendary", "mythic", "ultimate", "prestige", "limited", "common"];
const TIER_LABEL = { base: "经典", common: "普通", epic: "史诗", legendary: "传说", mythic: "神话", ultimate: "终极", prestige: "至臻", limited: "限定" };
const CONNECTED = new Set(["ready", "applying"]);
const ROUTINE = new Set(["选择皮肤即生效", "已生效", "已恢复原皮", "正在切换…", "正在恢复…"]);

const PHASES = {
  no_game:        { tone: "idle",   label: "等待对局",  title: "请先打开游戏", body: "进入对局后，SkinLab 会自动识别你的英雄。", art: "idle" },
  multiple_games: { tone: "warn",   label: "多个对局",  title: "检测到多个对局", art: "idle" },
  waiting_hero:   { tone: "busy",   label: "正在识别",  title: "正在识别英雄", body: "载入完成后，皮肤会自动出现。", art: "busy" },
  connecting:     { tone: "busy",   label: "正在连接",  title: "即将就绪", body: "马上就能选择喜欢的皮肤。", art: "busy" },
  ready:          { tone: "ok",     label: "已接入" },
  applying:       { tone: "busy",   label: "正在切换" },
  unsupported:    { tone: "warn",   label: "需要更新", title: "暂时无法接入", art: "warn" },
  blocked:        { tone: "danger", label: "未接入",    title: "暂时无法接入", art: "warn" },
  closing:        { tone: "busy",   label: "正在退出",  title: "正在恢复原皮", body: "完成后 SkinLab 会自动退出。", art: "busy" },
};

const $ = (id) => document.getElementById(id);
const state = {
  snapshot: null, settings: { show_art: true, always_on_top: false }, info: null, query: "", tier: "all", gridKey: "",
  pendingLocal: null, pendingForm: null, variantsKey: "",
};

function el(tag, attrs = {}, ...children) {
  const node = document.createElement(tag);
  for (const [key, value] of Object.entries(attrs)) {
    if (value === false || value == null) continue;
    if (key === "class") node.className = value;
    else if (key === "style") node.style.cssText = value;
    else if (key.startsWith("on")) node.addEventListener(key.slice(2), value);
    else node.setAttribute(key, value === true ? "" : value);
  }
  node.append(...children.filter((c) => c != null && c !== false));
  return node;
}

function heroParts(name) {
  const [champion, title] = name.split(" · ");
  return { champion, title: title ?? "" };
}

// A chroma has its own skin number; resolve any number to its card.
function family(id) {
  if (id == null) return null;
  for (const skin of state.snapshot?.skins ?? []) {
    if (skin.id === id) return { skin, chroma: null };
    const chroma = skin.chromas.find((c) => c.id === id);
    if (chroma) return { skin, chroma };
  }
  return null;
}

function skinName(id) {
  const found = family(id);
  return found && (found.chroma ? `${found.skin.name} · ${found.chroma.name}` : found.skin.name);
}

// Forms of the applied skin, or null.
function currentForms(s) {
  return family(s.current_skin)?.skin.id === s.current_skin ? family(s.current_skin).skin.forms : null;
}

function formName(s, id) {
  return currentForms(s)?.items.find((f) => f.id === id)?.name;
}

/** Form that differs from the skin's own model, or null. */
function extraForm(s) {
  const forms = currentForms(s);
  return forms && s.current_form && s.current_form !== forms.items[0].id ? s.current_form : null;
}

function emptyArt(kind) {
  const hex = "M38 8 64 23v30L38 68 12 53V23z";
  const inner = "M38 26 48 32v12L38 50 28 44V32z";
  if (kind === "busy") {
    const edges = ["M38 8 64 23", "M64 23v30", "M64 53 38 68", "M38 68 12 53", "M12 53V23", "M12 23 38 8"];
    return `<svg viewBox="0 0 76 76" fill="none" stroke="currentColor" stroke-width="3" stroke-linejoin="round" aria-hidden="true"><path d="${hex}" opacity=".12"/>${edges.map((d, i) => `<path d="${d}" class="loader-edge" style="--step:${i}"/>`).join("")}<path d="${inner}" fill="currentColor" stroke="none" class="loader-core"/></svg>`;
  }
  if (kind === "warn") {
    return `<svg viewBox="0 0 76 76" fill="none" stroke="currentColor" stroke-width="3" stroke-linejoin="round"><path d="${hex}" opacity=".35"/><path d="M38 27v14" stroke-linecap="round"/><circle cx="38" cy="49" r="2.2" fill="currentColor" stroke="none"/></svg>`;
  }
  return `<svg viewBox="0 0 76 76" fill="none" stroke="currentColor" stroke-width="3" stroke-linejoin="round"><path d="${hex}" opacity=".35"/><path d="${inner}" fill="currentColor" stroke="none" opacity=".85" class="breathe"/></svg>`;
}

function renderStatus(s) {
  const phase = PHASES[s.phase] ?? PHASES.no_game;
  $("status-pill").dataset.tone = phase.tone;
  $("status-label").textContent = phase.label;
}

function renderHero(s) {
  const hero = s.hero;
  $("hero").hidden = !hero;
  if (!hero) return;
  const { champion, title } = heroParts(hero.name);
  const h1 = $("hero-name");
  h1.replaceChildren(champion, title ? el("small", { class: "hero-title" }, title) : null);

  const portrait = $("hero-portrait");
  const want = state.settings.show_art ? hero.art ?? "" : "";
  if (portrait.dataset.src !== want) {
    portrait.dataset.src = want;
    portrait.replaceChildren(el("span", {}, champion.slice(0, 1)));
    if (want) {
      const img = el("img", { src: want, alt: "", draggable: "false" });
      img.onload = () => portrait.replaceChildren(img);
    }
  }

  const connected = CONNECTED.has(s.phase);
  let line;
  if (s.phase === "applying" && s.desired_form) line = `正在切换到${formName(s, s.desired_form) ?? "所选"}形态…`;
  else if (s.phase === "applying" && s.desired_skin != null) line = `正在切换到 ${skinName(s.desired_skin) ?? "所选皮肤"}…`;
  else if (s.phase === "applying") line = "正在恢复…";
  else if (connected && s.current_skin != null) {
    const form = extraForm(s);
    line = `当前：${skinName(s.current_skin) ?? `编号 ${s.current_skin}`}${form ? ` · ${formName(s, form)}` : ""}`;
  }
  else if (s.phase === "unsupported" || s.phase === "blocked") line = "未接入 · 不会改动游戏";
  else line = s.message;
  $("hero-current").textContent = line;

  const restore = $("restore");
  restore.hidden = !connected || s.original_skin == null;
  restore.disabled = s.phase === "applying" || (s.current_skin === s.original_skin && !extraForm(s));
  renderVariants(s);
}

// Chromas and forms of the shown skin, in a strip that unfolds under the hero.
function renderVariants(s) {
  const connected = CONNECTED.has(s.phase);
  const wanted = s.desired_skin ?? state.pendingLocal ?? s.current_skin;
  const shown = connected ? family(wanted) : null;
  const skin = shown?.skin;
  // Forms switch the applied skin's model, so they only appear once it is applied.
  const forms = skin && skin.id === s.current_skin && wanted === s.current_skin ? skin.forms : null;
  const chromas = skin?.chromas.length ? skin.chromas : null;
  const key = [s.hero?.model, skin?.id, !!chromas, forms?.items.length ?? 0, state.settings.show_art].join("|");
  const box = $("variants");
  const inner = $("variants-inner");
  if (key !== state.variantsKey) {
    state.variantsKey = key;
    const groups = [];
    if (chromas) groups.push(chromaGroup(skin, chromas));
    if (forms) groups.push(formGroup(forms));
    if (groups.length) inner.replaceChildren(...groups);
    box.classList.toggle("open", groups.length > 0);
    hidePreview();
  }
  if (!box.classList.contains("open")) return;

  const busy = s.phase === "applying";
  const pending = busy ? s.desired_skin : state.pendingLocal;
  for (const node of inner.querySelectorAll(".swatch")) {
    const id = Number(node.dataset.id);
    node.setAttribute("aria-checked", String(id === s.current_skin));
    node.classList.toggle("pending", id === pending && id !== s.current_skin);
  }
  const chosen = family(s.current_skin);
  const label = inner.querySelector(".swatches")?.closest(".vgroup").querySelector(".vname");
  if (label && !label.dataset.hover) label.textContent = chosen?.skin.id === skin?.id ? (chosen.chroma?.name ?? "原款") : "";

  const formWanted = busy ? s.desired_form : state.pendingForm;
  for (const node of inner.querySelectorAll(".seg-item")) {
    const id = node.dataset.id;
    node.setAttribute("aria-checked", String(id === s.current_form));
    node.classList.toggle("pending", id === formWanted && id !== s.current_form);
    node.disabled = busy;
  }
}

function chromaGroup(skin, chromas) {
  const name = el("span", { class: "vname" });
  const showName = (text) => {
    name.dataset.hover = text ? "1" : "";
    if (text) name.textContent = text;
    else renderVariants(state.snapshot);
  };
  const swatch = (id, label, paint, art) => {
    const node = el("button", {
      class: "swatch", role: "radio", "data-id": id, title: label, "aria-label": label, style: paint,
      onclick: () => select(id),
      onmouseenter: () => { showName(label); showPreview(node, art); },
      onmouseleave: () => { showName(""); hidePreview(); },
      onfocus: () => showName(label),
      onblur: () => showName(""),
    });
    return node;
  };
  const base = swatch(skin.id, "原款", null, null);
  base.classList.add("base");
  if (skinArt(skin)) {
    const img = el("img", { src: skinArt(skin), alt: "", draggable: "false" });
    img.onerror = () => img.remove();
    base.append(img);
  }
  const items = chromas.map((c) => {
    const [a = "#9a978c", b = a] = c.colors;
    return swatch(c.id, c.name, `--c1:${a};--c2:${b}`, c.art);
  });
  return el("div", { class: "vgroup" },
    el("div", { class: "vhead" }, el("span", { class: "vlabel" }, "炫彩"), name, el("span", { class: "vcount" }, `${chromas.length} 款`)),
    el("div", { class: "swatches", role: "radiogroup", "aria-label": "炫彩", onkeydown: roveFocus }, base, ...items));
}

function formGroup(forms) {
  return el("div", { class: "vgroup" },
    el("div", { class: "vhead" }, el("span", { class: "vlabel" }, forms.label)),
    el("div", { class: "seg", role: "radiogroup", "aria-label": forms.label, onkeydown: roveFocus },
      ...forms.items.map((f) => el("button", { class: "seg-item", role: "radio", "data-id": f.id, onclick: () => selectForm(f.id) }, f.name))));
}

function roveFocus(e) {
  const step = { ArrowRight: 1, ArrowDown: 1, ArrowLeft: -1, ArrowUp: -1 }[e.key];
  if (!step) return;
  const items = [...e.currentTarget.children];
  const next = items[(items.indexOf(document.activeElement) + step + items.length) % items.length];
  next?.focus();
  e.preventDefault();
}

// Chroma render preview, positioned under the hovered swatch.
let previewTimer = 0;
function showPreview(anchor, url) {
  hidePreview();
  if (!url || !state.settings.show_art) return;
  previewTimer = setTimeout(() => {
    const img = el("img", { src: url, alt: "", draggable: "false" });
    const box = $("chroma-preview");
    img.onload = () => {
      if (!anchor.isConnected || !anchor.matches(":hover")) return;
      const hero = $("hero").getBoundingClientRect();
      const at = anchor.getBoundingClientRect();
      box.replaceChildren(img);
      box.style.left = `${Math.min(Math.max(at.left + at.width / 2 - 66, 8), window.innerWidth - 140)}px`;
      box.style.top = `${Math.max(at.bottom, hero.bottom - 4) + 8}px`;
      box.hidden = false;
    };
  }, 140);
}

function hidePreview() {
  clearTimeout(previewTimer);
  $("chroma-preview").hidden = true;
}

function renderNotice(s) {
  const notice = $("notice");
  let tone = null;
  if (s.hero && (s.phase === "unsupported" || s.phase === "blocked")) tone = "danger";
  else if (CONNECTED.has(s.phase) && s.message && !ROUTINE.has(s.message)) tone = "warn";
  notice.hidden = !tone;
  if (tone) {
    notice.dataset.tone = tone;
    notice.textContent = s.message;
  }
}

function renderEmpty(s) {
  const showEmpty = !s.hero || s.skins.length === 0;
  $("empty").hidden = !showEmpty;
  $("tools").hidden = showEmpty;
  $("grid").hidden = showEmpty;
  if (!showEmpty) return;
  const phase = PHASES[s.phase] ?? PHASES.no_game;
  let title = phase.title ?? "暂无可选皮肤";
  let body = phase.body ?? s.message;
  if (s.hero && s.skins.length === 0 && CONNECTED.has(s.phase)) {
    title = "目录中没有该英雄";
    body = "请更新 SkinLab 后再试。";
  }
  const art = phase.art ?? "idle";
  const holder = $("empty-art");
  if (holder.dataset.kind !== art) {
    holder.dataset.kind = art;
    holder.innerHTML = emptyArt(art);
  }
  $("empty-title").textContent = title;
  $("empty-body").textContent = body;
}

function renderFilters(s) {
  const counts = {};
  for (const skin of s.skins) counts[skin.rarity] = (counts[skin.rarity] ?? 0) + 1;
  const tiers = TIERS.filter((t) => counts[t]);
  if (state.tier !== "all" && !counts[state.tier]) state.tier = "all";
  const chip = (id, label, n) =>
    el("button", { class: "chip", role: "tab", "aria-selected": String(state.tier === id), onclick: () => { state.tier = id; render(); } },
      label, el("span", { class: "n" }, String(n)));
  $("filters").replaceChildren(chip("all", "全部", s.skins.length), ...tiers.map((t) => chip(t, TIER_LABEL[t], counts[t])));
}

function visibleSkins(s) {
  const query = state.query.trim().toLowerCase();
  const matches = (skin) => skin.name.toLowerCase().includes(query) || skin.chromas.some((c) => c.name.toLowerCase().includes(query));
  return s.skins.filter((skin) => (state.tier === "all" || skin.rarity === state.tier) && (!query || matches(skin)));
}

function skinArt(skin) {
  return state.settings.show_art ? skin.art : null;
}

function card(skin, index) {
  const art = skinArt(skin);
  const img = art && el("img", { src: art, alt: "", loading: "lazy", decoding: "async", draggable: "false" });
  if (img) {
    img.onload = () => img.classList.add("loaded");
    img.onerror = () => img.remove();
  }
  const label = skin.id === 0 ? "经典" : skin.rarity_label;
  let badge = null;
  if (skin.forms) badge = el("span", { class: "badge", title: `${skin.forms.label}可切换` }, `${skin.forms.items.length} 形态`);
  else if (skin.chromas.length) {
    const dots = skin.chromas.slice(0, 3).map((c) => el("i", { style: `--c1:${c.colors[0] ?? "#9a978c"};--c2:${c.colors[1] ?? c.colors[0] ?? "#9a978c"}` }));
    badge = el("span", { class: "badge chroma", title: `${skin.chromas.length} 款炫彩` }, el("span", { class: "dots" }, ...dots), String(skin.chromas.length));
  }
  return el("button",
    { class: "card", "data-id": skin.id, "data-tier": skin.rarity, title: skin.name, style: `animation-delay:${Math.min(index, 18) * 14}ms`,
      onclick: () => select(skin.id) },
    el("div", { class: "placeholder" }, skin.name.replace(/^(至臻\s*)/, "").slice(0, 1)),
    img,
    el("div", { class: "shade" }),
    el("span", { class: "tier" }, label),
    badge,
    el("span", { class: "caption" }, el("span", { class: "name" }, skin.name), el("span", { class: "sub" })),
    el("span", { class: "spinner" }));
}

function renderGrid(s) {
  if (!s.hero || s.skins.length === 0) return;
  const key = [s.hero.model, s.skins.length, state.settings.show_art, state.query, state.tier, s.skins.filter((x) => x.forms).length].join("|");
  const grid = $("grid");
  const scroller = grid.parentElement;
  if (key !== state.gridKey) {
    const keepScroll = state.gridKey.split("|")[0] === s.hero.model ? scroller.scrollTop : 0;
    state.gridKey = key;
    renderFilters(s);
    const skins = visibleSkins(s);
    grid.replaceChildren(...(skins.length ? skins.map(card) : [el("div", { class: "no-results" }, "没有匹配的皮肤")]));
    scroller.scrollTop = keepScroll;
  }
  const connected = CONNECTED.has(s.phase);
  grid.classList.toggle("locked", !connected);
  const current = connected ? family(s.current_skin) : null;
  const pending = s.phase === "applying" ? s.desired_skin : state.pendingLocal;
  const pendingCard = pending != null && pending !== s.current_skin ? family(pending)?.skin.id : null;
  const form = extraForm(s);
  for (const node of grid.querySelectorAll(".card")) {
    const id = Number(node.dataset.id);
    const mine = current?.skin.id === id;
    node.classList.toggle("current", mine);
    // A chroma change on the current card shows on the swatch, not as a card overlay.
    node.classList.toggle("pending", connected && id === pendingCard && !mine);
    node.querySelector(".sub").textContent = mine ? (current.chroma?.name ?? (form ? formName(s, form) : "")) : "";
    node.disabled = !connected;
  }
}

function renderFooter() {
  const info = state.info;
  const s = state.snapshot;
  const parts = [];
  if (info?.mode === "demo") parts.push("演示模式");
  if (info?.mode === "fixture") parts.push("自建测试窗口");
  if (s?.catalog_version) parts.push(`目录 ${s.catalog_version}`);
  if (s?.game_version) parts.push(`游戏 ${s.game_version}`);
  const zoom = $("set-zoom");
  const connected = CONNECTED.has(s.phase);
  zoom.checked = !!s.zoom_enabled;
  zoom.disabled = s.phase !== "ready" || !s.zoom_available || !!s.zoom_pending;
  const hint = !connected ? "接入游戏后可用" : !s.zoom_available ? "本局视距不可用"
    : s.zoom_pending ? "正在调整视距…" : s.zoom_error ? "视距切换失败，请重试" : "";
  $("zoom-option").title = hint || "勾选后可用滚轮拉远镜头，取消勾选恢复原限制";
  const meta = $("foot-meta");
  meta.classList.toggle("error", !!s.zoom_error);
  meta.title = parts.join(" · ");
  meta.textContent = connected && hint ? hint : meta.title;
  if (info && !info.hotkey) $("hotkey-hint").textContent = "Insert 被占用 · 可最小化收起";
}

function render() {
  const s = state.snapshot;
  if (!s) return;
  renderStatus(s);
  renderHero(s);
  renderNotice(s);
  renderEmpty(s);
  renderGrid(s);
  renderFooter();
}

function select(id) {
  const s = state.snapshot;
  if (!s || !CONNECTED.has(s.phase) || id === s.current_skin) return;
  state.pendingLocal = id;
  render();
  api.invoke("select_skin", { skin: id });
}

function selectForm(id) {
  const s = state.snapshot;
  if (!s || !CONNECTED.has(s.phase) || id === s.current_form) return;
  state.pendingForm = id;
  render();
  api.invoke("select_form", { form: id }).catch(console.error);
}

// Settings sheet
function renderAbout() {
  const info = state.info;
  if (!info) return;
  const modes = { game: "游戏", fixture: "自建测试窗口", demo: "演示" };
  const repo = el("a", { onclick: () => api.invoke("open_repository").catch(console.error) }, info.repository.replace(/^https:\/\//, ""));
  const rows = [
    ["版本", `SkinLab ${info.version} · ${info.commit}`],
    ["模式", modes[info.mode] ?? info.mode],
    ["皮肤目录", `${info.catalog_version} · ${info.champions} 位英雄 · ${info.skins} 款皮肤 · ${info.chromas} 款炫彩`],
    ["许可", `${info.license} · 禁止商业使用`],
    ["源码", repo],
  ];
  $("about").replaceChildren(...rows.flatMap(([k, v]) => [el("dt", {}, k), el("dd", {}, v)]));
}

function openSettings(open) {
  $("settings").classList.toggle("open", open);
  $("settings").setAttribute("aria-hidden", String(!open));
  $("sheet-backdrop").hidden = !open;
}

async function saveSettings(patch) {
  const next = { ...state.settings, ...patch };
  try {
    await api.invoke("set_settings", { settings: next });
    state.settings = next;
  } catch (error) {
    console.error(error);
  }
  $("set-art").checked = state.settings.show_art;
  $("set-top").checked = state.settings.always_on_top;
  state.gridKey = "";
  state.variantsKey = "";
  $("hero-portrait").dataset.src = "-";
  render();
}

$("open-settings").onclick = () => openSettings(true);
$("close-settings").onclick = () => openSettings(false);
$("sheet-backdrop").onclick = () => openSettings(false);
$("set-zoom").onchange = async (event) => {
  const zoom = event.target;
  const enabled = zoom.checked;
  zoom.checked = !!state.snapshot.zoom_enabled;
  zoom.disabled = true;
  try {
    await api.invoke("set_zoom", { enabled });
  } catch (error) {
    console.error(error);
    renderFooter();
    $("foot-meta").textContent = "视距命令发送失败";
    $("foot-meta").classList.add("error");
  }
};
$("set-art").onchange = (e) => saveSettings({ show_art: e.target.checked });
$("set-top").onchange = (e) => saveSettings({ always_on_top: e.target.checked });
$("open-logs").onclick = () => api.invoke("open_logs").catch(console.error);
$("open-repo").onclick = () => api.invoke("open_repository").catch(console.error);
$("notice-accept").onclick = async () => {
  await api.invoke("accept_notice");
  state.settings.notice_accepted = state.info.notice_version;
  $("notice-modal").hidden = true;
};
$("notice-quit").onclick = () => api.invoke("quit_app");
$("restore").onclick = () => api.invoke("restore_skin");
$("search").oninput = (e) => { state.query = e.target.value; render(); };

document.addEventListener("keydown", (e) => {
  const search = $("search");
  if (!$("notice-modal").hidden) return;
  if (e.key === "Escape") {
    if ($("settings").classList.contains("open")) openSettings(false);
    else if (search.value) { search.value = ""; state.query = ""; render(); }
    return;
  }
  const typing = e.target instanceof HTMLInputElement;
  if (!typing && !$("tools").hidden && e.key.length === 1 && !e.ctrlKey && !e.metaKey && !e.altKey) search.focus();
});
document.addEventListener("contextmenu", (e) => { if (!(e.target instanceof HTMLInputElement)) e.preventDefault(); });

// Boot
const [snapshot, settings, info] = await Promise.all([
  api.invoke("get_snapshot"),
  api.invoke("get_settings"),
  api.invoke("app_info"),
]);
state.settings = settings;
state.info = info;
$("set-art").checked = settings.show_art;
$("set-top").checked = settings.always_on_top;
renderAbout();
$("notice-modal").hidden = settings.notice_accepted >= info.notice_version;
state.snapshot = snapshot;
render();
api.listen("snapshot", (next) => {
  // The controller has seen the click once it reports a desired value or settles.
  if (next.desired_skin != null || next.phase !== "applying") state.pendingLocal = null;
  if (next.desired_form != null || next.phase !== "applying") state.pendingForm = null;
  state.snapshot = next;
  render();
});
