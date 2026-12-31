(() => {
  "use strict";
  const words = {
    tr: { skip:"İçeriğe geç", language:"Dil", simulation:"YEREL SİMÜLASYON · CİHAZ BAĞLI DEĞİL", title:"Işık ayarları", pageTitle:"Yerel demo",
      intro:"Ayarları deneyin. Değişiklikler yalnızca bu sayfadaki demo durumuna uygulanır.", draftTitle:"Taslak ayarlar", ready:"Hazır", dirty:"Uygulanmamış", invalid:"Geçersiz taslak", effect:"Efekt adayı", brightness:"Parlaklık", primary:"Ana renk", endpoint:"Son renk", apply:"Demoya uygula",
      draftHelp:"Ayar uygulamak kapalı demoyu açmaz.", previewTitle:"Taslak renk örneği", previewHelp:"32 hücre · statik renk gösterimi; efekt animasyonu veya gerçek LED çıktısı değildir.", previewInvalid:"Geçersiz taslak; renk örneği yok.", snapshotTitle:"Demo durumu", off:"Kapat", on:"Aç", poweredOff:"Kapalı", poweredOn:"Açık", readyMessage:"Demo hazır. Fiziksel işlem yapılmaz.", applied:"Taslak yalnızca demoya uygulandı.", poweredOffMessage:"Demo kapatıldı.", poweredOnMessage:"Demo açık. Cihaz komutu gönderilmedi.", invalidMessage:"Geçersiz değerler uygulanmadı.", unavailable:"Demo verisi yüklenemedi.",
      "label-solid":"Düz renk", "label-gradient":"Renk geçişi", "label-pulse":"Nabız", "label-noise":"Dinamik doku", "period-ms":"Periyot (ms)", seed:"Tohum" },
    en: { skip:"Skip to content", language:"Language", simulation:"LOCAL SIMULATION · NO DEVICE CONNECTED", title:"Light settings", pageTitle:"Local demo",
      intro:"Try the settings. Changes apply only to the demonstration state on this page.", draftTitle:"Draft settings", ready:"Ready", dirty:"Not applied", invalid:"Invalid draft", effect:"Candidate effect", brightness:"Brightness", primary:"Primary color", endpoint:"End color", apply:"Apply to demo",
      draftHelp:"Applying settings does not turn on an off demo.", previewTitle:"Draft color sample", previewHelp:"32 cells · static color illustration, not effect animation or real LED output.", previewInvalid:"Invalid draft; color sample unavailable.", snapshotTitle:"Demo state", off:"Turn off", on:"Turn on", poweredOff:"Off", poweredOn:"On", readyMessage:"Demo ready. No physical operation takes place.", applied:"Draft applied to the demo only.", poweredOffMessage:"Demo turned off.", poweredOnMessage:"Demo on. No device command was sent.", invalidMessage:"Invalid values were not applied.", unavailable:"Demo data could not be loaded.",
      "label-solid":"Solid", "label-gradient":"Gradient", "label-pulse":"Pulse", "label-noise":"Dynamic texture", "period-ms":"Period (ms)", seed:"Seed" }
  };
  const byId = id => document.getElementById(id);
  const registry = globalThis.LumaMockRegistry;
  const model = globalThis.LumaDemoModel;
  let locale = "tr", messageKey = "readyMessage";
  const t = key => words[locale][key] || key;
  const message = key => { messageKey = key; byId("message").textContent = t(key); };
  if (!Array.isArray(registry) || !registry.length || !model) {
    message("unavailable");
    for (const control of document.querySelectorAll("button, input, select")) control.disabled = true;
    return;
  }
  let state = model.initial(registry), draft = model.clone(state.preferences);
  const effectName = id => t(model.descriptor(registry, id).label_key);
  const same = () => model.valid(registry, draft) &&
    ["effect", "schema", "brightness", "primary", "endpoint"].every(k => draft[k] === state.preferences[k]) &&
    Object.keys(draft.params).every(k => draft.params[k] === state.preferences.params[k]);
  const cells = Array.from({ length: 32 }, () => {
    const cell = document.createElement("span"); cell.setAttribute("aria-hidden", "true");
    byId("samples").append(cell); return cell;
  });

  function renderEffectOptions() {
    byId("effect").replaceChildren(...registry.map(entry => {
      const option = document.createElement("option");
      option.value = entry.id; option.textContent = t(entry.label_key); return option;
    }));
    byId("effect").value = draft.effect;
  }

  function renderParameters() {
    const entry = model.descriptor(registry, draft.effect);
    byId("endpoint-field").hidden = entry.label_key !== "label-gradient";
    const fields = entry.parameters.map(parameter => {
      const row = document.createElement("div"); row.className = "field";
      const input = document.createElement("input"); input.type = "number";
      input.id = `parameter-${parameter.id}`; input.min = String(parameter.min);
      input.max = String(parameter.max); input.step = String(parameter.step);
      input.value = Number.isFinite(draft.params[parameter.id]) ? String(draft.params[parameter.id]) : "";
      const label = document.createElement("label"); label.htmlFor = input.id; label.textContent = t(parameter.id);
      input.addEventListener("input", () => { draft.params[parameter.id] = input.valueAsNumber; renderDraftStatus(); });
      row.append(label, input); return row;
    });
    byId("parameter-fields").replaceChildren(...fields);
  }

  function renderDraftStatus() {
    byId("brightness-value").textContent = `${draft.brightness} / 255`;
    byId("primary-value").textContent = draft.primary;
    byId("endpoint-value").textContent = draft.endpoint;
    const valid = model.valid(registry, draft);
    byId("draft-indicator").textContent = t(valid ? (same() ? "ready" : "dirty") : "invalid");
    byId("apply").disabled = !valid || same();
    if (!valid) {
      for (const cell of cells) cell.style.backgroundColor = "";
      byId("sample-description").textContent = t("previewInvalid");
      return;
    }
    const sample = model.sample(registry, draft);
    cells.forEach((cell, index) => { cell.style.backgroundColor = sample[index]; });
    byId("sample-description").textContent = sample[0] === sample.at(-1) ? sample[0] : `${sample[0]} → ${sample.at(-1)}`;
  }

  function renderDraft() {
    renderEffectOptions(); renderParameters();
    byId("brightness").value = String(draft.brightness);
    byId("primary").value = draft.primary; byId("endpoint").value = draft.endpoint;
    renderDraftStatus();
  }

  function renderSnapshot() {
    byId("power-display").textContent = t(state.power ? "poweredOn" : "poweredOff");
    byId("demo-on").setAttribute("aria-pressed", String(state.power));
    byId("demo-off").setAttribute("aria-pressed", String(!state.power));
    byId("snapshot-effect").textContent = effectName(state.preferences.effect);
    byId("snapshot-brightness").textContent = `${state.preferences.brightness} / 255`;
    byId("snapshot-primary").textContent = state.preferences.primary;
  }

  function translate() {
    document.documentElement.lang = locale; document.title = `Luma — ${t("pageTitle")}`;
    for (const node of document.querySelectorAll("[data-text]")) node.textContent = t(node.dataset.text);
    renderDraft(); renderSnapshot(); message(messageKey);
  }

  byId("locale").addEventListener("change", event => { locale = event.currentTarget.value === "en" ? "en" : "tr"; translate(); });
  byId("effect").addEventListener("change", event => {
    draft = model.selectEffect(registry, draft, event.currentTarget.value);
    renderParameters(); renderDraftStatus();
  });
  byId("brightness").addEventListener("input", event => { draft.brightness = event.currentTarget.valueAsNumber; renderDraftStatus(); });
  byId("primary").addEventListener("input", event => { draft.primary = event.currentTarget.value; renderDraftStatus(); });
  byId("endpoint").addEventListener("input", event => { draft.endpoint = event.currentTarget.value; renderDraftStatus(); });
  byId("apply").addEventListener("click", () => {
    if (!model.valid(registry, draft)) { message("invalidMessage"); return; }
    state = model.apply(registry, state, draft); renderSnapshot(); renderDraftStatus(); message("applied");
  });
  function setPower(enabled) {
    const hadChanges = !same();
    state = model.power(registry, state, enabled);
    if (!hadChanges) { draft = model.clone(state.preferences); renderDraft(); }
    else renderDraftStatus();
    renderSnapshot(); message(enabled ? "poweredOnMessage" : "poweredOffMessage");
  }
  byId("demo-off").addEventListener("click", () => setPower(false));
  byId("demo-on").addEventListener("click", () => setPower(true));
  translate();
})();
