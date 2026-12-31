/* Local demonstration state only. Not firmware render, authorization or wire API. */
(() => {
  "use strict";
  const isInteger = value => Number.isSafeInteger(value);
  const color = value => typeof value === "string" && /^#[0-9a-f]{6}$/i.test(value);
  const descriptor = (registry, id) => registry.find(entry => entry.id === id);
  const defaults = entry => Object.fromEntries(entry.parameters.map(p => [p.id, p.initial]));
  const clone = value => ({ ...value, params: { ...value.params } });

  function initial(registry) {
    const entry = registry[0];
    if (!entry) throw new Error("Missing mock registry");
    const draft = { effect: entry.id, schema: entry.schema, brightness: 128,
      primary: "#62b8d9", endpoint: "#de9a76", params: defaults(entry) };
    return { power: false, lastNonzero: draft.brightness, preferences: draft };
  }

  function selectEffect(registry, draft, effect) {
    const entry = descriptor(registry, effect);
    if (!entry) throw new RangeError("Unknown mock effect");
    return { ...draft, effect: entry.id, schema: entry.schema, params: defaults(entry) };
  }

  function valid(registry, draft) {
    if (!draft || typeof draft !== "object") return false;
    const entry = descriptor(registry, draft.effect);
    if (!entry || draft.schema !== entry.schema || !isInteger(draft.brightness) ||
        draft.brightness < 0 || draft.brightness > 255 || !color(draft.primary) ||
        !color(draft.endpoint) || !draft.params || typeof draft.params !== "object") return false;
    const keys = Object.keys(draft.params);
    return keys.length === entry.parameters.length && entry.parameters.every(p => {
      const v = draft.params[p.id];
      return Object.hasOwn(draft.params, p.id) && isInteger(v) && v >= p.min && v <= p.max &&
        (v - p.min) % p.step === 0;
    });
  }

  // Editing or applying mock preferences cannot implicitly turn the demo on.
  // Applying brightness zero turns the demo off. This is local UX logic only.
  function apply(registry, state, draft) {
    if (!valid(registry, draft)) throw new RangeError("Invalid mock preference");
    return { power: state.power && draft.brightness !== 0,
      lastNonzero: draft.brightness || state.lastNonzero, preferences: clone(draft) };
  }

  // Explicit simulation-only power buttons act on committed mock preferences,
  // never unsubmitted draft settings. No protective latch or device admission.
  function power(registry, state, enabled) {
    if (typeof enabled !== "boolean" || !valid(registry, state.preferences))
      throw new RangeError("Invalid mock power choice");
    const preferences = clone(state.preferences);
    if (enabled && preferences.brightness === 0) preferences.brightness = state.lastNonzero;
    return { power: enabled, lastNonzero: state.lastNonzero, preferences };
  }

  // 32 illustrative static color cells: byte-space palette swatch, NOT the
  // actual linear RGB16 render, animated effect, 5 Hz transport or LED output.
  function sample(registry, draft) {
    if (!valid(registry, draft)) throw new RangeError("Invalid mock preference");
    const entry = descriptor(registry, draft.effect);
    const start = draft.primary.toLowerCase();
    if (entry.label_key !== "label-gradient") return Array(32).fill(start);
    const rgb = value => [1, 3, 5].map(i => parseInt(value.slice(i, i + 2), 16));
    const first = rgb(start), last = rgb(draft.endpoint);
    return Array.from({ length: 32 }, (_, i) => "#" + first.map((a, channel) =>
      Math.round((a * (31 - i) + last[channel] * i) / 31).toString(16).padStart(2, "0")).join(""));
  }

  globalThis.LumaDemoModel = Object.freeze({ initial, clone, descriptor, defaults,
    selectEffect, valid, apply, power, sample });
})();
