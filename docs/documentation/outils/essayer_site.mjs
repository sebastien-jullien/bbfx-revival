// essayer_site.mjs — ouvre le site dans un navigateur sans fenêtre, réseau coupé, et s'en sert comme un lecteur.
// Usage : node essayer_site.mjs <dossier de travail>     (Node 22 ou plus, Chrome ou Edge)
// Contrôle : aucune erreur, aucune image cassée, rien qui dépasse, recherche, thème, menu, copie, agrandissement.
import { spawn, execFileSync } from "node:child_process";
import { existsSync, mkdirSync, mkdtempSync, readdirSync, readFileSync, writeFileSync } from "node:fs";
import { join, dirname } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";

const SITE = join(dirname(fileURLToPath(import.meta.url)), "..", "site");
const travail = process.argv[2];
if (!travail) { console.error("Donne un dossier de travail."); process.exit(2); }
mkdirSync(travail, { recursive: true });
const profil = mkdtempSync(join(travail, "profil-"));
const chrome = [process.env.ProgramFiles, process.env["ProgramFiles(x86)"]].flatMap(d => [join(d, "Google/Chrome/Application/chrome.exe"), join(d, "Microsoft/Edge/Application/msedge.exe")]).find(existsSync);
const programme = spawn(chrome, ["--headless=new", "--disable-gpu", "--no-first-run", "--hide-scrollbars", "--remote-debugging-port=0", `--user-data-dir=${profil}`, "about:blank"], { stdio: "ignore" });
const pause = ms => new Promise(r => setTimeout(r, ms));
const fichierPort = join(profil, "DevToolsActivePort");
for (let i = 0; i < 100 && !existsSync(fichierPort); i++) await pause(100);
await pause(200);
const port = readFileSync(fichierPort, "utf8").split("\n")[0];
const cible = (await (await fetch(`http://127.0.0.1:${port}/json`)).json()).find(c => c.type === "page");
const fil = new WebSocket(cible.webSocketDebuggerUrl);
await new Promise(r => { fil.onopen = r; });
let numero = 0; const attentes = new Map(), erreurs = [], reseau = [];
let charge = () => {};
fil.onmessage = ({ data }) => {
  const m = JSON.parse(data);
  if (m.id) { attentes.get(m.id)(m); attentes.delete(m.id); }
  else if (m.method === "Page.loadEventFired") charge();
  else if (m.method === "Runtime.exceptionThrown") erreurs.push(m.params.exceptionDetails.exception?.description ?? m.params.exceptionDetails.text);
  else if (m.method === "Network.requestWillBeSent" && /^https?:/.test(m.params.request.url)) reseau.push(m.params.request.url);
};
const cdp = (method, params = {}) => new Promise(r => { attentes.set(++numero, r); fil.send(JSON.stringify({ id: numero, method, params })); });
const js = async expression => { const r = await cdp("Runtime.evaluate", { expression, awaitPromise: true, returnByValue: true }); if (r.result.exceptionDetails) throw Error(r.result.exceptionDetails.exception.description); return r.result.result.value; };
const ouvrir = async page => { const pret = new Promise(r => { charge = r; }); await cdp("Page.navigate", { url: pathToFileURL(join(SITE, page)).href }); await pret; };
const taille = (width, height) => cdp("Emulation.setDeviceMetricsOverride", { width, height, deviceScaleFactor: 1, mobile: width < 600 });
const photo = async nom => writeFileSync(join(travail, nom + ".png"), Buffer.from((await cdp("Page.captureScreenshot")).result.data, "base64"));
const touche = async (key, code = key) => { for (const type of ["keyDown", "keyUp"]) await cdp("Input.dispatchKeyEvent", { type, key, code, windowsVirtualKeyCode: { Enter: 13, Escape: 27, ArrowDown: 40 }[key] ?? key.charCodeAt(0), ...(type === "keyDown" && key.length === 1 ? { text: key } : key === "Enter" && type === "keyDown" ? { text: "\r" } : {}) }); };
let rates = 0, bons = 0;
const controle = (nom, ok, detail = "") => { ok ? bons++ : rates++; if (!ok || detail) console.log(ok ? "  OK   " : "  ÉCHEC", nom, detail); };

try {
  for (const d of ["Page", "Runtime", "Network"]) await cdp(d + ".enable");
  await cdp("Network.emulateNetworkConditions", { offline: true, latency: 0, downloadThroughput: 0, uploadThroughput: 0 });
  const pages = readdirSync(SITE, { recursive: true }).filter(f => f.endsWith(".html"));

  // 1. Chaque page, en grand puis en étroit : images entières, rien qui dépasse.
  for (const largeur of [1500, 390]) {
    await taille(largeur, 900);
    for (const page of pages) {
      await ouvrir(page);
      const vu = await js(`(async () => { const i = [...document.images]; i.forEach(x => { x.loading = "eager"; });
        await Promise.all(i.filter(x => x.getAttribute("src")).map(x => x.decode().catch(() => {})));
        const d = document.documentElement;
        return { cassees: i.filter(x => x.getAttribute("src") && !x.naturalWidth).map(x => x.src), depasse: d.scrollWidth - d.clientWidth }; })()`);
      controle(`${page} (${largeur}) images`, !vu.cassees.length, vu.cassees.join(" "));
      controle(`${page} (${largeur}) largeur`, vu.depasse <= 0, vu.depasse > 0 ? `dépasse de ${vu.depasse} points` : "");
    }
  }
  console.log(pages.length, "pages ouvertes en deux largeurs");

  // 2. La recherche, au clavier.
  await taille(1500, 1000); await ouvrir("index.html");
  await touche("/", "Slash"); await cdp("Input.insertText", { text: "kaleido zoom" }); await pause(100); await photo("recherche");
  controle("mots surlignés, accents compris", await js(`[...document.querySelectorAll("#resultats mark")].some(m => m.textContent.toLowerCase() === "kaléido")`));
  await touche("ArrowDown"); await touche("Escape");
  controle("Échap ferme la recherche", await js(`document.querySelector("#resultats").hidden`));
  const attendus = { "midi learn": /guide\/midi/, "MidiInputNode": /noeuds-entrees\.html#.*midiinputnode/, "échap": /raccourcis/, "ECHAP": /raccourcis/, "perlin_pulse": /presets/, "art net": /dmx|artnet/, "fondu": /performance/,
                     "ou sont mes fichiers": /reglages-fichiers/, "timeline": /timeline\.html/, "mettre en pause": /timeline|raccourcis/, "comment enregistrer une vidéo": /export|video/, "caméra qui tourne": /camera|presets/, "dmx": /guide\/dmx/, "node": /./, "ShaderFxNode": /#.*shaderfxnode/, "plugin droits": /securite|plugins/, "export ffmpeg": /export/, "œufs": null, "zzzz": null };
  for (const [mots, modele] of Object.entries(attendus)) {
    const premier = await js(`(() => { const c = document.querySelector("#recherche"); c.value = ${JSON.stringify(mots)}; c.dispatchEvent(new Event("input")); return [...document.querySelectorAll("#resultats a")].slice(0, 4).map(a => a.getAttribute("href")); })()`);
    controle(`recherche « ${mots} »`, modele ? premier.some(u => modele.test(u)) : !premier.length, "-> " + (premier.join("  ") || "rien"));
  }
  await js(`(() => { const c = document.querySelector("#recherche"); c.value = "LightNode"; c.focus(); c.dispatchEvent(new Event("input")); })()`);
  const suite = new Promise(r => { charge = r; }); await touche("Enter"); await suite; await pause(200);
  controle("Entrée ouvre le résultat", (await js("location.href")).match(/reference\/noeuds-scene\.html#.*lightnode$/) !== null, await js("location.hash + ' à ' + Math.round(document.getElementById(decodeURIComponent(location.hash.slice(1))).getBoundingClientRect().top) + ' points du haut'"));
  await photo("noeud_ouvert");

  // 3. Thème, gardé d'une page à l'autre.
  await js(`document.querySelector(".theme").click()`); const choisi = await js("document.documentElement.dataset.theme");
  await ouvrir("developpeurs/ecrire-preset.html"); controle("le thème est gardé", choisi && await js("document.documentElement.dataset.theme") === choisi, choisi); await photo("theme");
  await js(`document.querySelector(".theme").click()`);

  // 4. Copier et agrandir.
  controle("bouton Copier", await js(`(async () => { const b = document.querySelector("pre button"); b.click(); await new Promise(r => setTimeout(r, 200)); return /Copié|Ctrl\\+C/.test(b.textContent); })()`));
  await ouvrir("guide/graphe.html"); await js(`document.querySelector("main figure img").click()`); controle("image agrandie", await js(`document.querySelector("dialog").open`)); await pause(200); await photo("agrandie");
  await js(`document.querySelector("dialog button").click()`); controle("image refermée", !(await js(`document.querySelector("dialog").open`)));

  // 5. Le menu sur un téléphone.
  await taille(390, 844); await ouvrir("guide/timeline.html"); await photo("telephone");
  await js(`document.querySelector(".menu").click()`); controle("menu du téléphone", await js(`(() => { const r = document.querySelector("#navigation").getBoundingClientRect(); return r.top === 60 && r.bottom === innerHeight; })()`)); await photo("telephone_menu");

  controle("aucune erreur de script", !erreurs.length, erreurs.slice(0, 3).join("\n"));
  controle("aucune adresse du web demandée", !reseau.length, reseau.slice(0, 3).join(" "));
} catch (e) { controle("l'essai va jusqu'au bout", false, e.stack); }
console.log(`${bons} contrôles justes, ${rates} ratés`);
fil.close();
if (process.platform === "win32") { try { execFileSync("taskkill", ["/PID", String(programme.pid), "/T", "/F"], { stdio: "ignore" }); } catch {} } else programme.kill();
process.exit(rates ? 1 : 0);
