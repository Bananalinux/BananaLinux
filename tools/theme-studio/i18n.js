// English source strings are keys, as in BananaOS. Classic script: no fetch, no modules, no server.
(function (global) {
  "use strict";
  const languages = ["en", "zh-Hans", "zh-Hant"];
  let locale = "en";
  const listeners = new Set();
  function t(source, values) {
    if (source === undefined || source === null) return source;
    const catalog = (global.BananaMessages || {})[locale] || {};
    const translated = Object.prototype.hasOwnProperty.call(catalog, source) && catalog[source];
    const text = translated || source;
    // Only explicit numbered arguments are substituted. Theme expressions such as {game.title} stay literal.
    return values ? text.replace(/\{(\d+)\}/g, (slot, n) => n < values.length ? String(values[n]) : slot) : text;
  }
  function setLocale(next) {
    next = languages.includes(next) ? next : "en";
    if (next === locale) return;
    locale = next;
    try { global.localStorage.setItem("banana-studio-language", locale); } catch (e) { /* file:// or private mode */ }
    listeners.forEach((fn) => fn(locale));
  }
  // Static markup is explicitly marked. No observer or document-wide text replacement can touch user content.
  function apply(root) {
    root.querySelectorAll("[data-i18n]").forEach((el) => { el.textContent = t(el.dataset.i18n); });
    ["title", "aria-label", "placeholder"].forEach((attr) => {
      root.querySelectorAll("[data-i18n-" + attr + "]").forEach((el) => {
        el.setAttribute(attr, t(el.getAttribute("data-i18n-" + attr)));
      });
    });
  }
  try {
    const query = new URLSearchParams(global.location.search).get("lang");
    const saved = query || global.localStorage.getItem("banana-studio-language");
    if (languages.includes(saved)) locale = saved;
  } catch (e) { /* default English when storage is unavailable */ }
  const api = { t, setLocale, apply, languages, get locale() { return locale; },
    onChange(fn) { listeners.add(fn); return () => listeners.delete(fn); } };
  global.BananaI18n = api;
  if (typeof module !== "undefined" && module.exports) module.exports = api;
})(typeof globalThis !== "undefined" ? globalThis : this);
