"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const zlib = require("node:zlib");
const childProcess = require("node:child_process");
require("./registry.generated.js");
require("./demo-model.js");
const registry = globalThis.LumaMockRegistry, model = globalThis.LumaDemoModel;
const read = name => fs.readFileSync(path.join(__dirname, name), "utf8");
let groups = 0;
function check(name, fn) { fn(); ++groups; console.log(`PASS ${name}`); }

check("registry projection and unique provisional tokens", () => {
  assert.equal(registry.length, 4);
  assert.equal(new Set(registry.map(e => e.id)).size, registry.length);
  assert.equal(new Set(registry.map(e => e.label_key)).size, registry.length);
  for (const e of registry) {
    assert.match(e.id, /^candidate-[a-z]+$/); assert.match(e.label_key, /^label-[a-z]+$/);
    assert.equal(e.schema, 1); assert.equal(e.algorithm, 1); assert.equal(e.min_pixels, 1);
    for (const p of e.parameters) {
      assert.ok(Number.isSafeInteger(p.min) && Number.isSafeInteger(p.max) && p.min <= p.max);
      assert.ok(Number.isSafeInteger(p.step) && p.step > 0 && p.initial >= p.min && p.initial <= p.max);
      assert.equal((p.initial - p.min) % p.step, 0);
    }
  }
  const pulse = registry.find(e => e.label_key === "label-pulse");
  const noise = registry.find(e => e.label_key === "label-noise");
  assert.deepEqual(pulse.parameters, [{id:"period-ms", unit:"ms", min:100, max:60000, initial:1000, step:1}]);
  assert.deepEqual(noise.parameters[1], {id:"seed", unit:"integer", min:0, max:2147483647, initial:0, step:1});
});
let state = model.initial(registry), draft = model.clone(state.preferences);
check("initial snapshot is off, independent draft", () => {
  assert.equal(state.power, false); assert.ok(model.valid(registry, draft));
  draft.brightness = 42; assert.equal(state.preferences.brightness, 128);
});
check("committing a draft while off never turns on", () => {
  state = model.apply(registry, state, draft); assert.equal(state.power, false);
  assert.equal(state.preferences.brightness, 42); assert.equal(state.lastNonzero, 42);
  draft.brightness = 200; assert.equal(state.preferences.brightness, 42);
});
check("explicit on only uses committed preferences", () => {
  state = model.power(registry, state, true);
  assert.equal(state.power, true); assert.equal(state.preferences.brightness, 42);
});
check("zero brightness dominates, explicit on restores previous nonzero", () => {
  draft = model.clone(state.preferences); draft.brightness = 0;
  state = model.apply(registry, state, draft); assert.equal(state.power, false);
  assert.equal(state.preferences.brightness, 0); assert.equal(state.lastNonzero, 42);
  state = model.power(registry, state, true); assert.equal(state.power, true);
  assert.equal(state.preferences.brightness, 42);
});
check("new positive preference after off remains off", () => {
  state = model.power(registry, state, false);
  draft = model.clone(state.preferences); draft.brightness = 255;
  state = model.apply(registry, state, draft);
  assert.equal(state.power, false); assert.equal(state.preferences.brightness, 255);
});
check("metadata drives parameter defaults, boundaries and dynamic field removal", () => {
  for (const entry of registry) {
    draft = model.selectEffect(registry, draft, entry.id);
    assert.ok(model.valid(registry, draft));
    assert.deepEqual(draft.params, model.defaults(entry));
    for (const p of entry.parameters) {
      for (const [value, expected] of [[p.min, true], [p.max, (p.max-p.min)%p.step===0], [p.min-1,false], [p.max+1,false], [p.initial+.5,false], [NaN,false]]) {
        const candidate = model.clone(draft); candidate.params[p.id] = value;
        assert.equal(model.valid(registry, candidate), expected);
      }
    }
    const stray = model.clone(draft); stray.params.unexpected = 0;
    assert.equal(model.valid(registry, stray), false);
  }
  assert.throws(() => model.selectEffect(registry, draft, "unknown"), RangeError);
  const solid = registry.find(e => e.label_key === "label-solid");
  assert.deepEqual(model.selectEffect(registry, draft, solid.id).params, {});
});
check("invalid preferences cannot mutate committed state", () => {
  const before = JSON.stringify(state), original = model.clone(state.preferences);
  for (const bad of [{effect:"unknown"}, {schema:0}, {brightness:-1}, {brightness:256}, {brightness:1.5}, {brightness:NaN}, {primary:"red"}, {endpoint:"#abcd"}, {params:null}]) {
    const candidate = {...original,...bad}; assert.equal(model.valid(registry, candidate), false);
    assert.throws(() => model.apply(registry, state, candidate), RangeError);
    assert.equal(JSON.stringify(state), before);
  }
});
check("static 32-cell swatch has exact endpoints and bounded colors", () => {
  const first = "#001122", last = "#e5ccab";
  for (const entry of registry) {
    draft = {...model.selectEffect(registry, draft, entry.id), primary:first, endpoint:last};
    const sample = model.sample(registry, draft); assert.equal(sample.length, 32);
    assert.equal(sample[0], first); assert.equal(sample.at(-1), entry.label_key === "label-gradient" ? last : first);
    sample.forEach(value => assert.match(value, /^#[0-9a-f]{6}$/));
  }
});
check("HTML native controls, visible simulation, local-only asset/CSP boundary", () => {
  const html = read("index.html"), css = read("style.css"), js = read("app.js")+read("demo-model.js");
  assert.match(html, /<html lang="tr">/); assert.match(html, /CİHAZ BAĞLI DEĞİL/);
  for (const word of ["Işık ayarları", "Türkçe", "Kapalı", "Aç", "Hazır", "CİHAZ BAĞLI DEĞİL"])
    assert.ok(html.includes(word), `Missing exact Turkish text: ${word}`);
  for (const word of ["Işık ayarları", "Kapalı", "Aç", "Hazır", "CİHAZ BAĞLI DEĞİL", "Uygulanmamış"])
    assert.ok(js.includes(word), `Missing exact Turkish translation: ${word}`);
  assert.doesNotMatch(html+js, /\uFFFD|Ã|Â|Ä|Å/);
  assert.match(html, /connect-src 'none'/); assert.match(html, /form-action 'none'/);
  assert.doesNotMatch(html, /<form\b|\b(?:src|href)="https?:|\btabindex="[1-9]/i);
  for (const control of ["locale","effect","brightness","primary","endpoint"]) {
    assert.match(html, new RegExp(`<label for="${control}"`));
    assert.match(html, new RegExp(`<(?:select|input) id="${control}"`));
  }
  for (const button of ["apply","demo-on","demo-off"]) assert.match(html,new RegExp(`<button id="${button}" type="button"`));
  assert.match(html, /role="status"/); assert.match(html, /href="#main"/);
  assert.match(css, /min-height: 44px/); assert.match(css, /:focus-visible/); assert.match(css, /prefers-reduced-motion: reduce/);
  assert.match(css, /@media \(max-width: 760px\)/);
  assert.doesNotMatch(js, /\b(?:fetch|XMLHttpRequest|WebSocket|EventSource|localStorage|sessionStorage|indexedDB|setInterval|ServiceWorker|Worker|eval|innerHTML)\b/);
});
check("deterministic gzip size of the five local mock assets", () => {
  let total = 0;
  for (const name of ["index.html","style.css","registry.generated.js","demo-model.js","app.js"]) {
    const bytes = fs.readFileSync(path.join(__dirname,name)), a = zlib.gzipSync(bytes,{level:9}), b = zlib.gzipSync(bytes,{level:9});
    assert.deepEqual(a,b); assert.deepEqual([...a.subarray(4,8)],[0,0,0,0]);
    total += a.length; console.log(`${name}: raw=${bytes.length} gzip=${a.length}`);
  }
  assert.ok(total <= 48*1024); console.log(`mock asset gzip total=${total} bytes; recovery/production bundle not included`);
});
if (process.argv[2]) check("actual exporter twice equals retained generated asset", () => {
  const command = path.resolve(process.argv[2]);
  const a = childProcess.execFileSync(command), b = childProcess.execFileSync(command);
  assert.deepEqual(a,b);
  assert.deepEqual(a,fs.readFileSync(path.join(__dirname,"registry.generated.js")));
});
else console.log("Exporter execution NOT RUN (supply path to separately compiled exporter)");
console.log(`${groups}/${groups} mock test groups PASS`);
