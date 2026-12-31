/* Test-copy-only browser fixture; no real device or network. */
(() => {
  "use strict";
  const get = id => document.getElementById(id);
  let checks = 0;
  const require = (v,m) => { if (!v) throw Error(m); checks++; };
  const change = (id,value,event="input") => { const node=get(id); node.value=String(value); node.dispatchEvent(new Event(event,{bubbles:true})); };
  const click = id => get(id).click();
  const text = id => get(id).textContent;
  const entry = key => globalThis.LumaMockRegistry.find(e => e.label_key===key).id;
  try {
    require(document.documentElement.lang === "tr", "initial TR locale");
    require(get("effect").options.length===4,"registry options");
    require(get("samples").children.length===32,"32 cells");
    require(getComputedStyle(get("samples").firstElementChild).backgroundColor==="rgb(98, 184, 217)","CSP permits real swatch styles");
    require(get("demo-off").getAttribute("aria-pressed")==="true" && get("apply").disabled,"initial off, no draft changes");
    change("effect", entry("label-gradient"),"change");
    require(!get("endpoint-field").hidden && !get("apply").disabled,"gradient endpoint and dirty draft");
    require(text("sample-description").includes("→"),"gradient swatch endpoints");
    require(text("snapshot-effect")==="Düz renk","draft does not change snapshot");
    click("apply");
    require(text("snapshot-effect")==="Renk geçişi" && get("demo-off").getAttribute("aria-pressed")==="true","commit preference, still off");
    change("locale","en","change");
    require(document.documentElement.lang==="en" && text("snapshot-effect")==="Gradient","locale and committed state");
    change("effect",entry("label-noise"),"change");
    require(get("endpoint-field").hidden && get("parameter-period-ms").min==="100" && get("parameter-seed").max==="2147483647","dynamic integer metadata");
    change("parameter-period-ms",99);
    require(get("apply").disabled,"invalid parameter blocked");
    change("parameter-period-ms",100);
    require(!get("apply").disabled,"adjacent valid parameter");
    click("apply");
    require(text("snapshot-effect")==="Dynamic texture" && get("demo-off").getAttribute("aria-pressed")==="true","updated candidate remains off");
    click("demo-on");
    require(get("demo-on").getAttribute("aria-pressed")==="true","explicit demo on");
    change("brightness",0);
    require(get("demo-on").getAttribute("aria-pressed")==="true","uncommitted zero does not alter snapshot");
    click("apply");
    require(get("demo-off").getAttribute("aria-pressed")==="true" && text("snapshot-brightness")==="0 / 255","zero commit turns off");
    click("demo-on");
    require(get("demo-on").getAttribute("aria-pressed")==="true" && text("snapshot-brightness")==="128 / 255","explicit restore");
    change("brightness",200);
    click("demo-off");
    require(text("snapshot-brightness")==="128 / 255" && get("brightness").value==="200","power does not submit dirty draft");
    click("apply");
    require(text("snapshot-brightness")==="200 / 255" && get("demo-off").getAttribute("aria-pressed")==="true","positive commit remains off");
    require([...document.querySelectorAll("button,input,select")].filter(x=>x.getBoundingClientRect().height>0).every(x=>x.getBoundingClientRect().height>=44),"44px visible native control heights");
    require(document.documentElement.scrollWidth<=window.innerWidth,"no horizontal viewport overflow");
    const cols=getComputedStyle(document.querySelector(".dashboard")).gridTemplateColumns.split(" ").length;
    require(cols===(window.innerWidth<=760?1:2),"responsive columns");
    require(performance.getEntriesByType("resource").every(x=>x.name.startsWith("file:")),"no non-local page resource loads");
    document.body.dataset.testStatus="pass";
    document.body.dataset.testChecks=String(checks);
    document.body.dataset.testViewport=String(window.innerWidth);
  } catch(e) {
    document.body.dataset.testStatus="fail";
    document.body.dataset.testError=String(e.message);
  }
})();
