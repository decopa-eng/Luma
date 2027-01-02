"use strict";
// Qualification-only browser-synthesized key and CSS viewport fixture. No
// product server, external requests, device access, actual user or AT test.
const assert = require("node:assert/strict");
const { spawn } = require("node:child_process");
const { createHash } = require("node:crypto");
const fs = require("node:fs");
const path = require("node:path");
const { pathToFileURL } = require("node:url");

const pinnedAssets = Object.freeze({
  "index.html": "2081c905692d7a6354e0580e53131367489ac085",
  "app.js": "68f07a7ad6dac5bd030da314c1d317abea9e5533",
  "style.css": "b32688740fcb7e396eead24273bf3d895acdefe3",
  "demo-model.js": "0d9897421fb79403b8c9b3d02d0facb3ba7d84af",
  "registry.generated.js": "4b16d6abe5c65ddb7bcf495117e0f8c66192e5cc",
});
const sleep = ms => new Promise(resolve => setTimeout(resolve, ms));
const bounded = 65536;
function gitBlob(raw) {
  return createHash("sha1").update(`blob ${raw.length}\0`).update(raw).digest("hex");
}
function options(args) {
  const result = { assets: __dirname, screenshots: false };
  for (let i = 0; i < args.length; ++i) {
    const a = args[i];
    if (a === "--screenshots") { assert.equal(result.screenshots, false); result.screenshots = true; }
    else if (["--browser", "--output", "--assets"].includes(a)) {
      assert.ok(i + 1 < args.length && !args[i + 1].startsWith("--"), `Missing ${a}`);
      result[a.slice(2)] = args[++i];
    } else throw Error(`Unknown argument ${a}`);
  }
  assert.ok(result.browser && result.output, "Supply --browser and --output");
  return result;
}

class Cdp {
  constructor(socket) {
    this.socket = socket;
    this.next = 0;
    this.pending = new Map();
    this.requestUrls = new Map();
    this.closed = false;
    socket.addEventListener("message", ({ data }) => {
      const message = JSON.parse(data);
      if (message.id !== undefined) {
        const p = this.pending.get(message.id);
        if (!p) return;
        clearTimeout(p.timer); this.pending.delete(message.id);
        if (message.error) p.reject(Error(`${p.method}: ${message.error.message}`));
        else p.resolve(message.result);
      } else if (message.method === "Network.requestWillBeSent" && message.sessionId) {
        const urls = this.requestUrls.get(message.sessionId);
        if (urls && urls.size < 64) urls.add(message.params.request.url);
        else if (urls) urls.add("EXCESS_REQUESTS");
      }
    });
    socket.addEventListener("close", () => {
      this.closed = true;
      for (const { timer, reject } of this.pending.values()) { clearTimeout(timer); reject(Error("Local CDP closed")); }
      this.pending.clear();
    });
  }
  call(method, params = {}, sessionId) {
    return new Promise((resolve, reject) => {
      if (this.closed || this.socket.readyState !== WebSocket.OPEN) return reject(Error("Local CDP unavailable"));
      const id = ++this.next;
      const timer = setTimeout(() => { this.pending.delete(id); reject(Error(`${method}: timeout`)); }, 6000);
      this.pending.set(id, { method, resolve, reject, timer });
      this.socket.send(JSON.stringify({ id, method, params, ...(sessionId ? { sessionId } : {}) }));
    });
  }
}

async function connectLoopback(profile, child) {
  const marker = path.join(profile, "DevToolsActivePort");
  for (let n = 0; n < 120 && !fs.existsSync(marker); ++n) {
    if (child.exitCode !== null || child.signalCode !== null) throw Error("Browser exited before local CDP startup");
    await sleep(100);
  }
  assert.ok(fs.existsSync(marker), "Browser did not expose disposable local CDP endpoint");
  assert.ok(fs.statSync(marker).size < 256, "Unexpected endpoint marker size");
  const [port, endpoint] = fs.readFileSync(marker, "utf8").trim().split(/\r?\n/);
  assert.ok(/^\d{1,5}$/.test(port) && Number(port) > 0 && Number(port) <= 65535);
  assert.match(endpoint, /^\/devtools\/browser\/[0-9a-f-]+$/);
  const socket = new WebSocket(`ws://127.0.0.1:${port}${endpoint}`);
  try {
    await new Promise((resolve, reject) => {
      const timer = setTimeout(() => reject(Error("Local CDP handshake timeout")), 6000);
      socket.addEventListener("open", () => { clearTimeout(timer); resolve(); }, { once: true });
      socket.addEventListener("error", () => { clearTimeout(timer); reject(Error("Local CDP handshake failed")); }, { once: true });
      socket.addEventListener("close", () => { clearTimeout(timer); reject(Error("Local CDP handshake closed")); }, { once: true });
    });
  } catch (error) { socket.close(); throw error; }
  return new Cdp(socket);
}

const keyCodes = {
  Tab: ["Tab", 9], Enter: ["Enter", 13], " ": ["Space", 32],
  ArrowDown: ["ArrowDown", 40], ArrowRight: ["ArrowRight", 39],
};
function fixture(cdp, sessionId, report) {
  const call = (method, params = {}) => cdp.call(method, params, sessionId);
  async function evalValue(expression) {
    const r = await call("Runtime.evaluate", { expression, returnByValue: true, awaitPromise: true });
    assert.ok(!r.exceptionDetails, `Page evaluation failed: ${expression.slice(0, 90)}`);
    return r.result.value;
  }
  async function expect(name, expression, value) {
    const actual = await evalValue(expression);
    report.checks.push({ name, result: Object.is(actual, value) ? "PASS" : "FAIL", actual, expected: value });
    assert.equal(actual, value, name);
  }
  async function press(key, modifiers = 0) {
    const [code, vk] = keyCodes[key];
    const params = { key, code, windowsVirtualKeyCode: vk, nativeVirtualKeyCode: vk, modifiers };
    // Browser-synthesized native input via CDP; no JS dispatchEvent/click.
    // Return has a character phase (CR), unlike raw navigation keys.
    if (key === "Enter") await call("Input.dispatchKeyEvent", { type: "keyDown", ...params, text: "\r", unmodifiedText: "\r" });
    else await call("Input.dispatchKeyEvent", { type: "rawKeyDown", ...params });
    await call("Input.dispatchKeyEvent", { type: "keyUp", ...params });
  }
  const active = `document.activeElement.id || (document.activeElement.classList.contains("skip") ? "skip" : document.activeElement.tagName)`;
  const focus = name => expect(`focus ${name}`, active, name);
  async function tab(name, reverse = false) { await press("Tab", reverse ? 8 : 0); await focus(name); }
  async function readiness() {
    for (let n = 0; n < 50; ++n) {
      try { if (await evalValue(`document.readyState === "complete" && document.getElementById("effect")?.options.length === 4 && document.getElementById("samples")?.children.length === 32`)) return; }
      catch { /* navigation context can be momentarily absent */ }
      await sleep(100);
    }
    throw Error("Local mock page not ready");
  }
  return { call, evalValue, expect, press, tab, focus, readiness };
}

async function qualifyViewport(cdp, page, width, output, screenshots, report) {
  const { targetId } = await cdp.call("Target.createTarget", { url: "about:blank" });
  const { sessionId } = await cdp.call("Target.attachToTarget", { targetId, flatten: true });
  cdp.requestUrls.set(sessionId, new Set());
  const f = fixture(cdp, sessionId, report);
  const { call, evalValue, expect, press, tab, focus, readiness } = f;
  const height = 800;
  async function load() {
    const nav = await call("Page.navigate", { url: page });
    assert.ok(!nav.errorText, "Local file navigation failed");
    await readiness();
  }
  const visibleControls = `[...document.querySelectorAll("button,input,select")].filter(x=>x.getBoundingClientRect().height>0)`;
  try {
    await call("Page.enable");
    await call("Network.enable");
    await call("Emulation.setDeviceMetricsOverride", { width, height, deviceScaleFactor: 1, mobile: false });
    await call("Page.bringToFront"); await load();
    report.viewport = await evalValue(`({innerWidth,innerHeight,clientWidth:document.documentElement.clientWidth,scrollWidth:document.documentElement.scrollWidth})`);
    await expect("exact CSS viewport width", "innerWidth", width);
    await expect("exact CSS viewport height", "innerHeight", height);
    await expect("initial no horizontal overflow", "document.documentElement.scrollWidth===document.documentElement.clientWidth", true);
    await expect("single narrow dashboard column", `getComputedStyle(document.querySelector(".dashboard")).gridTemplateColumns.split(" ").length`, 1);
    await expect("initial visible controls >=44px", `${visibleControls}.every(x=>x.getBoundingClientRect().height>=44)`, true);
    await expect("initial visible controls horizontally contained", `${visibleControls}.every(x=>{const r=x.getBoundingClientRect();return r.left>=0 && r.right<=document.documentElement.clientWidth+0.01})`, true);
    await expect("actual TR initial locale", "document.documentElement.lang", "tr");
    await expect("32 static swatch cells", `document.getElementById("samples").children.length`, 32);
    await expect("initial demo off", `document.getElementById("demo-off").getAttribute("aria-pressed")`, "true");
    await expect("initial apply disabled", `document.getElementById("apply").disabled`, true);
    if (screenshots) {
      const image = Buffer.from((await call("Page.captureScreenshot", { format: "png", fromSurface: true, captureBeyondViewport: false })).data, "base64");
      assert.ok(image.length > 24 && image.length <= 512*1024 && image.subarray(0,8).equals(Buffer.from([137,80,78,71,13,10,26,10])));
      assert.equal(image.readUInt32BE(16), width); assert.equal(image.readUInt32BE(20), height);
      fs.writeFileSync(path.join(output, `viewport-${width}.png`), image);
    }
    await tab("skip");
    await expect("skip keyboard-visible outline", `document.activeElement.matches(":focus-visible") && getComputedStyle(document.activeElement).outlineWidth==="3px"`, true);
    await press("Enter"); await focus("main");
    await expect("skip main focus outline", `document.activeElement.matches(":focus-visible") && getComputedStyle(document.activeElement).outlineWidth==="3px"`, true);
    // Fresh navigation resets demonstration state and sequential focus start.
    await call("Page.navigate", { url: "about:blank" }); await load();
    await tab("skip"); await tab("locale");
    await press("ArrowDown");
    await expect("keyboard native locale selection", "document.documentElement.lang", "en");
    await tab("effect"); await press("ArrowDown");
    await expect("keyboard native gradient selection", `document.getElementById("effect").value`, "candidate-gradient");
    await expect("gradient endpoint reveals", `document.getElementById("endpoint-field").hidden`, false);
    await expect("gradient narrow no horizontal overflow", "document.documentElement.scrollWidth===document.documentElement.clientWidth", true);
    await tab("brightness"); await press("ArrowRight");
    await expect("keyboard native range increment", `document.getElementById("brightness").value`, "129");
    await expect("dirty draft does not commit", `document.getElementById("snapshot-brightness").textContent`, "128 / 255");
    await tab("primary"); await tab("endpoint"); await tab("apply");
    await expect("apply keyboard focus-visible outline", `document.activeElement.matches(":focus-visible") && getComputedStyle(document.activeElement).outlineWidth==="3px"`, true);
    await press(" ");
    await expect("Space applies gradient mock", `document.getElementById("snapshot-effect").textContent`, "Gradient");
    await expect("Space applies draft brightness", `document.getElementById("snapshot-brightness").textContent`, "129 / 255");
    await expect("applying draft remains off", `document.getElementById("demo-off").getAttribute("aria-pressed")`, "true");
    // When focus leaves the now-disabled Apply, Tab advances to OFF.
    await tab("demo-off"); await tab("demo-on"); await press("Enter");
    await expect("Enter explicitly activates demo on", `document.getElementById("demo-on").getAttribute("aria-pressed")`, "true");
    await tab("demo-off", true); await press(" ");
    await expect("reverse Tab and Space turns demo off", `document.getElementById("demo-off").getAttribute("aria-pressed")`, "true");
    await expect("final visible controls contained", `${visibleControls}.every(x=>{const r=x.getBoundingClientRect();return r.left>=0 && r.right<=document.documentElement.clientWidth+0.01})`, true);
    await expect("final no horizontal overflow", "document.documentElement.scrollWidth===document.documentElement.clientWidth", true);
    // Resource Timing can omit cache-served file entries, so attest the
    // observed timing entries and require the exact five requested files
    // independently from Network.requestWillBeSent across both navigations.
    report.resource_timing_count = await evalValue(`performance.getEntriesByType("resource").length`);
    await expect("all observed page resource entries file-only", `performance.getEntriesByType("resource").every(x=>x.name.startsWith("file:"))`, true);
    const urls = [...cdp.requestUrls.get(sessionId)];
    assert.ok(urls.length > 0 && urls.every(v => v.startsWith("file:") || v === "about:blank"), "Unexpected page request URL");
    assert.ok(Object.keys(pinnedAssets).every(name => urls.includes(new URL(name, page).href)), "Missing exact candidate page request");
    report.page_request_count = urls.length;
    report.page_requests_file_or_blank_only = true;
    report.exact_candidate_files_requested = true;
    assert.equal(report.checks.length, report.required_checks);
    assert.ok(report.checks.every(check=>check.result==="PASS"));
    report.status = "PASS";
  } finally {
    await cdp.call("Target.closeTarget", { targetId });
    cdp.requestUrls.delete(sessionId);
  }
}

async function main() {
  const opts = options(process.argv.slice(2));
  const output = path.resolve(opts.output);
  fs.mkdirSync(output);
  const receipt = { kind: "qualification-only-cdp-css-viewport-and-synthesized-key-fixture",
    status: "FAIL", assets: pinnedAssets, profiles: [], actual_human_keyboard: "NOT RUN", assistive_technology: "NOT RUN",
    mobile_os_touch: "NOT RUN", product_network: "NOT RUN", hardware: "NOT RUN", product: "NOT RUN" };
  const fixtureDir = path.join(output, "fixture"); fs.mkdirSync(fixtureDir);
  const profile = path.join(output, "browser-profile"); fs.mkdirSync(profile);
  let child, cdp, browserLog = Buffer.alloc(0), spawnError;
  try {
    for (const [name, hash] of Object.entries(pinnedAssets)) {
      const raw = fs.readFileSync(path.join(opts.assets, name));
      assert.equal(gitBlob(raw), hash, `EV163A byte identity ${name}`);
      fs.writeFileSync(path.join(fixtureDir, name), raw);
    }
    child = spawn(opts.browser, ["--headless=new", "--disable-background-networking", "--no-first-run",
      "--disable-default-apps", "--disable-sync", "--disable-extensions", "--disable-gpu",
      "--host-resolver-rules=MAP * ~NOTFOUND", "--no-proxy-server", "--remote-debugging-address=127.0.0.1",
      "--remote-debugging-port=0", `--user-data-dir=${profile}`, "about:blank"],
    { stdio: ["ignore", "ignore", "pipe"], windowsHide: true });
    child.once("error", error => { spawnError = error; });
    child.stderr.on("data", chunk => {
      if (browserLog.length < bounded) browserLog = Buffer.concat([browserLog, chunk.subarray(0, bounded-browserLog.length)]);
    });
    cdp = await connectLoopback(profile, child);
    assert.ok(!spawnError, "Existing browser failed to start");
    receipt.browser = (await cdp.call("Browser.getVersion")).product;
    const page = pathToFileURL(path.join(fixtureDir, "index.html")).href;
    for (const width of [375, 320]) {
      const report = { width, status: "FAIL", required_checks: 39, checks: [] }; receipt.profiles.push(report);
      try { await qualifyViewport(cdp, page, width, output, opts.screenshots, report); }
      catch (error) { report.error = String(error.message).slice(0, 400); }
      console.log(JSON.stringify({ width, viewport: report.viewport, status: report.status, checks: report.checks.length, error: report.error }));
    }
    assert.ok(receipt.profiles.length === 2 && receipt.profiles.every(r=>r.status==="PASS"), "Required viewport fixture failed");
    receipt.status = "PASS";
  } catch (error) { receipt.error = String(error.message).slice(0, 400); }
  finally {
    if (cdp && !cdp.closed) { try { await cdp.call("Browser.close"); } catch { /* browser may close before reply */ } }
    if (cdp && cdp.socket.readyState === WebSocket.OPEN) cdp.socket.close();
    if (child && child.exitCode === null && child.signalCode === null) {
      await sleep(300); if (child.exitCode === null && child.signalCode === null) child.kill();
    }
    fs.writeFileSync(path.join(output, "browser.stderr"), browserLog);
    fs.writeFileSync(path.join(output, "viewport-receipt.json"), JSON.stringify(receipt, null, 2)+"\n", "utf8");
  }
  if (receipt.status !== "PASS") { console.error(receipt.error); process.exitCode = 1; }
}
main().catch(error => { console.error(String(error.message)); process.exitCode = 1; });
