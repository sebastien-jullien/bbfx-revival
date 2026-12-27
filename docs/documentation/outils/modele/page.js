// Recherche, menu, thème, copie du code et agrandissement des images. Tout fonctionne sans connexion.
(() => {
  const $ = (choix, dans = document) => dans.querySelector(choix), $$ = (choix, dans = document) => [...dans.querySelectorAll(choix)];
  const racine = document.body.dataset.racine;

  // ── Recherche, sans tenir compte des accents ni des majuscules. Les parties qui ont tous les mots passent d'abord ;
  //    s'il n'y en a aucune, celles qui en ont le plus.
  const plat = t => t.normalize("NFD").replace(/[\u0300-\u036f]/g, "").replace(/œ/g, "oe").replace(/Œ/g, "OE").replace(/’/g, "'").toLowerCase();
  const champ = $("#recherche"), boite = $("#resultats");
  let fiches = null, choisi = -1;
  const preparer = () => fiches ??= window.RECHERCHE.map(([url, page, titre, partie, texte]) =>
    ({ url, page, titre, partie, texte, pPage: plat(page), pTitre: plat(titre), pTexte: plat(texte) }));

  const VIDES = new Set("a au aux avec ce ces comment dans de des du en est et il je la le les ma mes mon on ou par pour que qui sa ses son sont sur ta tes ton un une mettre faire peut peux veux quand quel quelle quoi".split(" "));
  const sansArticle = t => t.replace(/^(les?|la|un|une|des) |^l'/, "");

  function trouver(demande) {
    const tous = plat(demande).split(/\s+/).filter(Boolean), utiles = tous.filter(m => !VIDES.has(m));
    const mots = utiles.length ? utiles : tous;
    if (!mots.length) return [];
    const phrase = sansArticle(tous.join(" ")), sortie = [];
    for (const f of preparer()) {
      let points = 0, trouves = 0;
      for (const m of mots) {
        const p = (f.pTitre.includes(m) ? 12 : 0) + (f.pPage.includes(m) ? (f.titre ? 4 : 14) : 0) + (f.pTexte.includes(m) ? 2 : 0);
        if (p) { points += p; trouves++; }
      }
      if (!trouves) continue;
      if (sansArticle(f.pTitre) === phrase || (!f.titre && sansArticle(f.pPage) === phrase)) points += 60;
      else if (f.pTitre.includes(phrase)) points += 15;
      else if (tous.length > 1 && f.pTexte.includes(phrase)) points += 8;
      if (f.url.startsWith("guide/") || f.url.startsWith("demarrer/")) points += 5;       // le mode d'emploi avant les listes
      else if (mots.length === 1 && f.url.startsWith("reference/raccourcis")) points += 6;       // un seul mot : souvent le nom d'une touche
      else if (/reference\/(api-lua|dbg)/.test(f.url)) points -= 8;
      sortie.push([points, f, trouves]);
    }
    const complet = Math.max(0, ...sortie.map(x => x[2]));
    return sortie.filter(x => x[2] === complet).sort((a, b) => b[0] - a[0]).slice(0, 30).map(x => x[1]);
  }

  const echapper = t => t.replace(/[&<>"]/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" })[c]);
  // Le passage autour du premier mot trouvé, mots surlignés. « œ » compte pour deux lettres : on garde la place d'origine.
  function extrait(f, mots) {
    const places = []; let simple = "";
    [...f.texte].forEach((c, i) => { for (const l of plat(c)) { simple += l; places.push(i); } });
    const lettres = [...f.texte], marque = new Uint8Array(lettres.length);
    let premier = -1;
    for (const m of mots) for (let i = simple.indexOf(m); i >= 0; i = simple.indexOf(m, i + m.length)) {
      if (premier < 0 || i < premier) premier = i;
      for (let k = i; k < i + m.length; k++) marque[places[k]] = 1;
    }
    const debut = premier < 0 ? 0 : Math.max(0, places[premier] - 50), fin = Math.min(lettres.length, debut + 170);
    let t = debut ? "… " : "";
    for (let i = debut; i < fin; i++) {
      if (marque[i] && !(i > debut && marque[i - 1])) t += "<mark>";
      t += echapper(lettres[i]);
      if (marque[i] && !(i + 1 < fin && marque[i + 1])) t += "</mark>";
    }
    return t + (fin < lettres.length ? " …" : "");
  }

  function montrer() {
    const demande = champ.value.trim(), liste = trouver(demande), mots = plat(demande).split(/\s+/).filter(m => m.length > 1 && !VIDES.has(m));
    choisi = liste.length ? 0 : -1;
    boite.hidden = !demande;
    boite.innerHTML = liste.map(f => `<a href="${racine}${f.url}"><b>${echapper(f.titre || f.page)}</b><small>${echapper(f.partie)}${f.titre ? " · " + echapper(f.page) : ""}</small><span>${extrait(f, mots)}</span></a>`).join("")
      || "<p>Aucun résultat. Essaie un mot plus court, ou l'index des annexes.</p>";
    marquer();
  }
  function marquer() {
    $$("a", boite).forEach((a, i) => a.classList.toggle("choisi", i === choisi));
    $("a.choisi", boite)?.scrollIntoView({ block: "nearest" });
  }
  champ.addEventListener("input", montrer);
  champ.addEventListener("focus", () => champ.value && montrer());
  champ.addEventListener("keydown", e => {
    const n = $$("a", boite).length;
    if (e.key === "ArrowDown" || e.key === "ArrowUp") { e.preventDefault(); if (n) { choisi = (choisi + (e.key === "ArrowDown" ? 1 : n - 1)) % n; marquer(); } }
    else if (e.key === "Enter") $("a.choisi", boite)?.click();
    else if (e.key === "Escape") { boite.hidden = true; champ.blur(); }
  });
  boite.addEventListener("click", () => { boite.hidden = true; });
  document.addEventListener("click", e => { if (!e.target.closest(".chercher")) boite.hidden = true; });
  document.addEventListener("keydown", e => {
    if (e.key === "/" && !/INPUT|TEXTAREA/.test(document.activeElement.tagName)) { e.preventDefault(); champ.focus(); champ.select(); }
  });

  // ── Menu des petits écrans, et thème.
  $(".menu").addEventListener("click", e => e.currentTarget.setAttribute("aria-expanded", document.body.classList.toggle("ouvert")));
  $(".theme").addEventListener("click", () => {
    const html = document.documentElement, sombre = html.dataset.theme ? html.dataset.theme === "sombre" : matchMedia("(prefers-color-scheme: dark)").matches;
    html.dataset.theme = sombre ? "clair" : "sombre";
    try { localStorage.setItem("bbfx-theme", html.dataset.theme); } catch (e) {}
  });
  $("#navigation [aria-current]")?.scrollIntoView({ block: "center" });

  // ── Copier un exemple.
  for (const pre of $$("main pre")) {
    const bouton = document.createElement("button");
    bouton.type = "button"; bouton.textContent = "Copier";
    bouton.addEventListener("click", async () => {
      const code = $("code", pre);
      try { await navigator.clipboard.writeText(code.textContent); bouton.textContent = "Copié"; }
      catch (e) { getSelection().selectAllChildren(code); bouton.textContent = "Ctrl+C"; }
      setTimeout(() => { bouton.textContent = "Copier"; }, 1500);
    });
    pre.append(bouton);
  }

  // ── Agrandir une image.
  const fenetre = $("#agrandir");
  $("main").addEventListener("click", e => {
    if (e.target.tagName !== "IMG" || e.target.closest("a")) return;
    $("img", fenetre).src = e.target.src; $("img", fenetre).alt = e.target.alt; $("p", fenetre).textContent = e.target.alt;
    fenetre.showModal();
  });
  fenetre.addEventListener("click", () => fenetre.close());

  // ── Partie de la page sous les yeux.
  const liens = $$(".plan a"), titres = liens.map(a => document.getElementById(decodeURIComponent(a.hash.slice(1))));
  const suivre = () => {
    let ici = -1;
    titres.forEach((t, i) => { if (t && t.getBoundingClientRect().top < 120) ici = i; });
    liens.forEach((a, i) => a.classList.toggle("ici", i === ici));
  };
  if (liens.length) { addEventListener("scroll", suivre, { passive: true }); suivre(); }
})();
