'use strict';
// Relie la page à la simulation en C : images, souris, boutons et boucle d'animation.
const $ = (id) => document.getElementById(id);
const toile = $('bassin'), DIRECTIONS = ['right', 'down_right', 'down', 'down_left', 'left', 'up_left', 'up', 'up_right'];
const chemins = ['blue', 'orange', 'black', 'dophin', 'Poissons/Poissons/koi', 'requin2'].flatMap((d) => DIRECTIONS.map((x) => `${d}/${x}`)).concat('tortue/tortue', 'blue', 'baleine', 'shark');
const mobile = matchMedia('(max-width: 760px)').matches;

async function charger() {
  const surfaces = [], index = new Map();
  await Promise.all(chemins.map(async (c) => {
    const image = new Image(); image.src = `images/${c}.webp`;
    try { await image.decode(); index.set(c + '.png', surfaces.push(image) - 1); } catch { /* le programme en C dessine alors une forme simple */ }
  }));
  return { surfaces, trouverImage: (chemin) => index.get(chemin) ?? -1 };
}

(async function demarrer() {
  let sim;
  try { sim = await BancDePoissons({ ...(await charger()), motifs: {}, motif: 0, ctx: toile.getContext('2d') }); }
  catch (e) { $('etat').textContent = "La simulation n'a pas pu démarrer. Essayez avec un navigateur récent."; console.error(e); return; }

  let echelle = 1, pause = false, guide = false, visible = true, avant = 0, reste = 0, outil = 0;
  const texte = (p) => sim.UTF8ToString(p);
  function ajuster() {
    const { width: l, height: h } = toile.getBoundingClientRect();
    // Sur téléphone, le bassin est vu d'un peu plus loin pour laisser de la place aux poissons.
    const zoom = mobile ? .62 : 1; echelle = Math.min(devicePixelRatio || 1, 2) * zoom;
    toile.width = l * echelle / zoom; toile.height = h * echelle / zoom;
    toile.dataset.zoom = zoom; sim._web_taille(Math.round(l / zoom), Math.round(h / zoom)); return [Math.round(l / zoom), Math.round(h / zoom)];
  }
  function dessiner() { sim.ctx.setTransform(echelle, 0, 0, echelle, 0, 0); sim._web_dessiner(); }
  function compter() { for (let i = 0; i < 4; i++) $('s' + i).textContent = sim._web_stat(i); }
  const dire = (m) => { $('etat').textContent = m; };

  sim._web_demarrer(...ajuster(), mobile ? 4 : 7);
  dessiner(); compter(); dire('');

  // Le programme avance toutes les 16 ms, comme avec GTK, quelle que soit la vitesse de l'écran.
  function image(t) {
    if (!pause && visible) {
      reste = Math.min(reste + (t - (avant || t)), 64); let pas = 0;
      while (reste >= 16) { sim._web_avancer(); reste -= 16; pas++; }
      if (pas) { dessiner(); compter(); }
      if (guide && !sim._web_guide_vivant()) { arreterGuide(); dire('Le poisson guidé a été mangé.'); }
    }
    avant = t; requestAnimationFrame(image);
  }
  requestAnimationFrame(image);
  new IntersectionObserver(([e]) => { visible = e.isIntersecting; }).observe(toile);
  addEventListener('resize', () => { ajuster(); dessiner(); });

  /* ---------- Outils ---------- */
  const especes = Array.from({ length: sim._web_nb_types() }, (_, t) => ({ nom: texte(sim._web_nom(t)), image: `images/${texte(sim._web_dossier(t))}right.webp` }));
  [...especes, { nom: 'Un rocher' }, { nom: 'Une algue' }].forEach(({ nom, image }, i) => {
    const l = document.createElement('label'), r = Object.assign(document.createElement('input'), { type: 'radio', name: 'outil', value: i, checked: i === 0 });
    r.addEventListener('change', () => { outil = i; }); l.append(r);
    if (image) l.append(Object.assign(new Image(), { src: image, alt: '' }));
    l.append(nom); $('choix').append(l);
  });
  const position = (e) => { const r = toile.getBoundingClientRect(), z = +toile.dataset.zoom; return [(e.clientX - r.left) / z, (e.clientY - r.top) / z]; };
  toile.addEventListener('pointermove', (e) => sim._web_souris(...position(e)));
  toile.addEventListener('click', (e) => {
    const [x, y] = position(e); if (guide) { sim._web_souris(x, y); return; }
    if (outil < especes.length) sim._web_poisson(x, y, outil); else if (outil === especes.length) sim._web_obstacle(x, y); else sim._web_algue(x);
    dessiner(); compter();
  });
  const agir = (id, action) => $(id).addEventListener('click', () => { action(); dessiner(); compter(); });
  agir('requin', () => { if (sim._web_stat(2) >= 8) dire('Huit requins, c’est le maximum.'); else { sim._web_requin(); dire(''); } });
  agir('moins-requin', () => sim._web_requin_retirer());
  agir('baleine', () => sim._web_baleine());
  agir('tortue', () => sim._web_tortue());
  agir('recommencer', () => { arreterGuide(); dire(''); sim._web_vider(); sim._web_peupler(mobile ? 4 : 7); });
  $('pause').addEventListener('click', () => { pause = !pause; $('pause').setAttribute('aria-pressed', pause); $('pause').textContent = pause ? 'Reprendre' : 'Pause'; });
  function arreterGuide() { guide = false; sim._web_guider(0, 0, 0); $('guider').setAttribute('aria-pressed', false); }
  $('guider').addEventListener('click', () => {
    if (guide) { arreterGuide(); dire(''); return; }
    guide = !!sim._web_guider(1, toile.getBoundingClientRect().width / 2, toile.getBoundingClientRect().height / 2);
    $('guider').setAttribute('aria-pressed', guide); dire(guide ? 'Le poisson au cercle doré suit votre curseur.' : 'Ajoutez un poisson pour pouvoir le guider.');
  });
  window.simulation = sim;
})();
