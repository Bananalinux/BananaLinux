"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
require("../locales/messages.js");
const I = require("../i18n.js");
const S = require("../schema.js");
const O = require("../optimize.js");
const E = require("../expr.js");
const { "zh-Hans": hans, "zh-Hant": hant } = global.BananaMessages;
assert.deepEqual(Object.keys(hans), Object.keys(hant));
const slots = (s) => (s.match(/\{\d+\}/g) || []).sort();
for (const catalog of [hans, hant]) {
  for (const [key, value] of Object.entries(catalog)) {
    assert.ok(value.trim(), key);
    assert.deepEqual(slots(key), slots(value), key);
  }
}
const html = fs.readFileSync(path.join(__dirname, "../index.html"), "utf8");
for (const [, key] of html.matchAll(/data-i18n(?:-[\w-]+)?="([^"]+)"/g)) assert.ok(hans[key], key);
for (const t of require("../templates.js")) if (t.description) assert.ok(hans[t.description], t.name);
for (const g of require("../guide.js")) for (const code of ["zh-Hans", "zh-Hant"]) assert.ok(g.translations[code]);
const actions = S.BUTTON_ACTIONS.map(([value]) => value);
const hooks = S.HOOK_NAMES.slice();
const doc = { name: "Text", debug: true, screens: { home: { top: [{ type: "rect", x: "=10 + 0" }] } } };
const before = O.analyze(doc, {});
const ids = before.map((f) => f.id);
const output = O.apply(doc, before, {});
for (const [code, expect] of [["zh-Hans", "图层"], ["zh-Hant", "圖層"], ["bad", "Layers"]]) {
  I.setLocale(code);
  assert.equal(I.t("Layers"), expect);
  const expression = "1 + ?";
  const diagnostic = E.compileExpr(expression).error;
  assert.ok(diagnostic.includes(expression));
  assert.equal(diagnostic.includes("unexpected"), code === "bad");
  assert.equal(I.t("Missing {0} {game.title}", ["Text"]), "Missing Text {game.title}");
  assert.deepEqual(S.BUTTON_ACTIONS.map(([value]) => value), actions);
  assert.deepEqual(S.HOOK_NAMES, hooks);
  const found = O.analyze(doc, {});
  assert.deepEqual(found.map((f) => f.id), ids);
  assert.deepEqual(O.apply(doc, found, {}), output);
  if (code !== "bad") assert.notDeepEqual(found.map((f) => f.title), before.map((f) => f.title));
}
console.log("i18n catalog, fallback, protocol and optimizer checks passed");
