// livre.js — compose le PDF avant l'impression : une image trop haute pour la fin d'une page rétrécit au lieu de laisser un blanc.
// Un chapitre dont la dernière page n'a que quelques lignes se resserre, si ses images peuvent rendre la place.
// Il refait le découpage en pages de livre.css : A4, marges 18, 16 et 20 mm, un chapitre par page neuve.
addEventListener("load", () => {
  const mm = v => v * 96 / 25.4, H = mm(259), JEU = mm(3), MIN = mm(45);
  document.body.style.width = "178mm";
  const main = document.querySelector("main");
  const bornes = e => { const r = e.getBoundingClientRect(); return [r.top + scrollY, r.bottom + scrollY]; };

  // Deux petites captures qui se suivent se mettent côte à côte.
  for (const a of [...main.querySelectorAll("section > figure")]) {
    const b = a.nextElementSibling, petite = f => f.querySelector("img")?.naturalWidth <= 900;
    if (a.parentElement.matches(".paire") || b?.tagName !== "FIGURE" || !petite(a) || !petite(b)) continue;
    const paire = document.createElement("div");
    paire.className = "paire";
    a.before(paire);
    paire.append(a, b);
  }

  // Les lignes d'un texte, [haut, bas] : une page n'en laisse jamais une seule en bas ou en haut (six pour un bloc de code).
  const lignes = e => {
    const [a, b] = bornes(e), n = Math.round((b - a) / (parseFloat(getComputedStyle(e).lineHeight) || b - a)), pas = (b - a) / n, m = e.matches("pre") ? 6 : 2;
    return n < 2 * m ? [[a, b]] : [[a, a + m * pas], ...Array.from({ length: n - 2 * m }, (_, i) => [a + (i + m) * pas, a + (i + m + 1) * pas]), [b - m * pas, b]];
  };
  const morceaux = e => e.matches("figure, aside, .paire") || e.style.breakInside ? [bornes(e)] : e.matches("ul, ol") ? [...e.children].flatMap(lignes)
    : e.matches(".tableau") ? [...e.querySelectorAll("tr")].map(bornes) : lignes(e);

  // Découpe un chapitre en pages, images réduites à la part donnée. Rend le nombre de pages et la place prise dans la dernière.
  const decouper = (section, part) => {
    for (const i of section.querySelectorAll("figure img")) {
      i.style.maxHeight = "";
      if (part < 1) i.style.maxHeight = i.getBoundingClientRect().height * part + "px";
    }
    let y = 0, fin = null, debut = null, pages = 1;          // y : place prise dans la page ; debut : haut d'un titre qui attend sa suite
    for (const bloc of section.children) {
      if (getComputedStyle(bloc).breakAfter === "avoid") { debut ??= bornes(bloc)[0]; continue; }
      if (bloc.matches("figure, .paire") && fin !== null) {
        const [haut, bas] = bornes(bloc), images = [...bloc.querySelectorAll("img")], h = bas - (debut ?? haut);
        const libre = H - JEU - y - ((debut ?? haut) - fin), haute = Math.max(...images.map(i => i.getBoundingClientRect().height));
        const place = libre - (h - haute);
        const [bord, part] = bloc === section.lastElementChild ? [mm(34), .4] : [MIN, .5];       // la dernière image d'un chapitre rétrécit plus : jamais seule sur sa page
        if (h > libre && place >= Math.max(bord, haute * part)) images.forEach(i => i.style.maxHeight = place + "px");
      }
      const entete = bloc.querySelector("thead")?.getBoundingClientRect().height || 0;        // répétée en haut de chaque page
      morceaux(bloc).forEach(([haut, bas], n) => {
        if (entete && n === 0) { debut ??= haut; return; }                                    // l'en-tête reste avec la première ligne
        const h = bas - (debut ?? haut), vide = fin === null ? 0 : (debut ?? haut) - fin;
        if (fin !== null && y + vide + h > H) { pages++; y = h + (n > 1 ? entete : 0); } else y += vide + h;
        fin = bas;
        debut = null;
      });
    }
    return [pages, y];
  };

  for (const pre of main.querySelectorAll("pre")) if (pre.offsetHeight < mm(110)) pre.style.breakInside = "avoid";       // un exemple court reste entier

  for (const section of main.querySelectorAll("section")) {
    const [pages, reste] = decouper(section, 1);
    if (pages > 1 && reste < H * .15 && section.querySelector("figure img")
      && ![.92, .85, .78, .7].some(part => decouper(section, part)[0] < pages)) decouper(section, 1);
  }
  document.body.style.width = "";
});
