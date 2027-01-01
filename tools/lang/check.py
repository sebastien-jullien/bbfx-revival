"""Contrôle des langues.  python -B tools/lang/check.py [--missing] [--unused] [--loose]

Compare les textes que le programme affiche à ceux de resources/lang/*.json :
textes sans traduction, traductions qui ne servent plus, emplacements « % » et « {} » différents,
caractères absents de la police, mots contraires au glossaire, noms de nœuds et d'entrées manquants,
et textes d'interface écrits sans passer par tr().  Sort avec 1 s'il reste quelque chose.
--missing : écrit les textes à traduire, un par ligne (JSON)."""
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import cpptexts
import helps
from places import PLACES, PASSED, SHOWN, SHOWN_KEYS, NOT_SHOWN, OWN

ROOT = Path(__file__).resolve().parents[2]
# Un message d'erreur gardé par un nœud, une forme ou une vidéo s'affiche dans l'Inspecteur : il passe par tr().
MESSAGE = re.compile(r'(?:\bm\w*Error|\bmMissing\[\w+\]|\.error|\bsetErrorText\(|\bOggException\()\s*=?\s*(?:[^;"]*\? "" : |[^;"]*\? )?"([^"]{4,})"')
MESSAGE_PLACES = ('src/fx', 'src/video', 'src/studio/nodes', 'src/studio/render')
HOLES = re.compile(r'%[-+ #0-9.*]*(?:hh|h|ll|l|j|z|t|L)*([diouxXeEfFgGaAcspn%])')
CALLS = {'tr': (0,), 'trLabel': (0,), 'trWith': (0,), 'trCount': (1, 2), 'trCounted': (1, 2), 'trLater': (0,)}


def key_of(call, text):
    """Le texte cherché dans le fichier de langue : un libellé s'arrête avant « ## »."""
    return text.split('##')[0] if call in ('trLabel', 'trLater') else text


def in_code():
    """{texte: 'fichier:ligne'} des textes affichés, et la liste des raccourcis."""
    found, keys, loose = {}, {}, []
    for path in sorted((ROOT / 'src').rglob('*')):
        if path.suffix not in ('.cpp', '.h') or path.name in NOT_SHOWN:
            continue
        source = path.read_text(encoding='utf-8')
        if path.relative_to(ROOT).as_posix().startswith(MESSAGE_PLACES):
            loose += [(f'{path.relative_to(ROOT).as_posix()}:{source[:m.start()].count(chr(10)) + 1}', m.group(1)) for m in MESSAGE.finditer(source)]
        for t in cpptexts.texts(source):
            where = f'{path.relative_to(ROOT).as_posix()}:{t.line}'
            calls = [(t.call.split('::')[-1] if 'ImGui' not in t.call else t.call, t.arg)]
            call, arg = calls[0]
            if t.before in ('==', '!=') or t.after in ('==', '!='):
                continue                                  # une comparaison ne s'affiche pas
            # tr(a ? "b" : "c") et trLater dans une parenthèse : la fonction la plus proche suffit.
            nearest = next(((c.split('::')[-1], a) for c, a in t.outer if c.split('::')[-1] in CALLS or c.split('::')[-1] == 'trKeys'), None)
            if call in CALLS and arg in CALLS[call]:
                found.setdefault(key_of(call, t.value), where)
            elif call == 'trKeys' or (path.name, t.call, t.arg) in SHOWN_KEYS:
                keys.setdefault(t.value, where)
            elif t.call in ('', '{') and nearest and nearest[0] in CALLS and nearest[1] in CALLS[nearest[0]]:
                found.setdefault(key_of(nearest[0], t.value), where)
            elif (path.name, t.call, t.arg) in SHOWN or (path.name, t.call, None) in SHOWN:
                (keys if re.fullmatch(r'(Ctrl|Shift|Alt|\+|F\d+|[A-Z0-9,]|Space|Home|Esc)+', t.value) else found).setdefault(t.value, where)
            elif PLACES.get((t.call, t.arg)) and re.search(r'[A-Za-z]{2}', HOLES.sub('', t.value.split('##')[0])) and HOLES.sub('', t.value.split('##')[0]).strip() not in OWN:
                loose.append((where, t.value))
    found.pop('', None)
    return found, keys, loose


def in_contents():
    """Descriptions et familles des effets, scènes, shows, modèles et exemples."""
    out = {}
    def keep(text, where):
        if text and re.search('[A-Za-z]{2}', text):
            out.setdefault(text, where)
    data = json.loads((ROOT / 'tools/lang/contents.json').read_text(encoding='utf-8'))
    for name, texts in data.items():
        for text in texts:
            keep(text, name)
    for manifest in sorted((ROOT / 'lua/plugins').glob('*/manifest.json')):
        keep(json.loads(manifest.read_text(encoding='utf-8')).get('description'), manifest.relative_to(ROOT).as_posix())
    # D'où viennent les fiches des appareils livrés : l'aperçu de la bibliothèque le montre.
    for fixture in sorted((ROOT / 'resources/fixtures').glob('*/*.json')):
        keep(json.loads(fixture.read_text(encoding='utf-8')).get('source'), fixture.relative_to(ROOT).as_posix())
    # Rubriques du menu « ajouter un nœud ».
    for node in nodes():
        keep(node.get('category'), 'rubrique de ' + node['type'])
    return out


def effects():
    """Effets d'image, avec leurs réglages : ce sont des entrées du nœud quand l'effet est choisi."""
    return json.loads((ROOT / 'docs/documentation/donnees/reference.json').read_text(encoding='utf-8'))['effets']


def nodes():
    """Sortes de nœuds, avec leurs entrées, sorties, réglages et choix."""
    data = json.loads((ROOT / 'docs/documentation/donnees/reference.json').read_text(encoding='utf-8'))
    return data['noeuds']


def holes(text):
    marks = ['f' if m in 'eEfFgG' else m for m in HOLES.findall(text) if m != '%']
    return marks, len(re.findall(r'\{\}', text))


def main():
    code, keys, loose = in_code()
    texts = {**in_contents(), **code}
    wanted_keys = {word for shortcut in keys for word in re.findall(r'[A-Za-z][A-Za-z0-9]+', shortcut)}
    wrong = 0
    def say(kind, what, where=''):
        nonlocal wrong
        wrong += 1
        print(f'{kind}: {json.dumps(what, ensure_ascii=False)}' + (f'  ({where})' if where else ''))
    if '--loose' in sys.argv:
        for where, value in loose:
            say('écrit sans tr()', value, where)
        return 1 if wrong else 0
    for file in sorted((ROOT / 'resources/lang').glob('*.json')):
        own = json.loads(file.read_text(encoding='utf-8'))
        if file.stem == 'en':
            # L'anglais est dans le programme : ce fichier n'a que l'aide des sortes de nœuds.
            kinds = {n['type'] if 'type' in n else n['name'] for n in nodes()}
            for kind in sorted(kinds ^ set(own['nodes'])):
                say('aide anglaise', kind, file.name)
            continue
        table = own['texts']
        missing = [t for t in texts if t not in table]
        if '--missing' in sys.argv:
            for t in missing:
                print(json.dumps([t, texts[t]], ensure_ascii=False))
            wrong += len(missing)
            continue
        for t in missing:
            say('sans traduction', t, texts[t])
        for t in table:
            if t not in texts:
                say('ne sert plus', t, file.name)
            elif holes(t) != holes(table[t]):
                say('emplacements différents', [t, table[t]], file.name)
        for word in sorted(wanted_keys - set(own['keys'])):
            if len(word) > 2 and not re.fullmatch(r'F\d+|Ctrl|Alt|Esc', word):
                say('touche sans nom', word, file.name)
        everything = json.dumps(own, ensure_ascii=False)
        for c in sorted(set(everything)):
            if ord(c) > 0x17F and c not in '’–—…«»œŒ×•':
                say('caractère absent de la police', c, file.name)
        for n in nodes():
            kind = n['type'] if 'type' in n else n['name']
            node = own['nodes'].get(kind, {})
            if not node.get('name'):
                say('nœud sans nom', kind, file.name)
            for port in names_of(n):
                if port not in own['names'] and port not in node.get('names', {}):
                    say('entrée sans nom', f'{kind}.{port}', file.name)
            # « floor » propose les matières livrées, sous leur nom.
            for setting in (p for p in n.get('params', []) if isinstance(p, dict) and p['name'] != 'floor'):
                for choice in setting.get('choices') or []:
                    if choice not in own['choices'] and choice not in node.get('choices', {}):
                        say('choix sans nom', f"{kind}.{setting['name']} = {choice}", file.name)
        picture = own['nodes'].get('PostProcessNode', {})
        for effect in effects():
            if effect['name'] not in picture.get('choices', {}):
                say('effet sans nom', effect['name'], file.name)
            for setting in effect['settings']:
                if setting['name'] not in own['names'] and setting['name'] not in picture.get('names', {}):
                    say("réglage d'effet sans nom", f"{effect['name']}.{setting['name']}", file.name)
        glossary(own, say, code)
        fresh = helps.helps(own)
        for kind, given in fresh.items():
            if any(own['nodes'].get(kind, {}).get(key) != value for key, value in given.items()):
                say('aide à refaire avec helps.py', kind, file.name)
    if '--missing' in sys.argv:
        return 1 if wrong else 0
    for where, value in loose:
        say('écrit sans tr()', value, where)
    print('Langues : rien à signaler.' if not wrong else f'Langues : {wrong} points.')
    return 1 if wrong else 0


def names_of(node):
    ports = [p if isinstance(p, str) else p['name'] for key in ('inputs', 'outputs', 'params') for p in node.get(key, [])]
    return [p for p in dict.fromkeys(ports)]


def glossary(own, say, code):
    """Un terme du glossaire présent dans un texte de l'interface doit l'être, dans une de ses formes, dans la traduction.
    Les descriptions des contenus sont écrites plus librement : seuls les mots à éviter y comptent."""
    terms, never, apart = [], [], set()
    for line in (ROOT / 'tools/lang/glossary.txt').read_text(encoding='utf-8').splitlines():
        if not line.strip() or line[0] in '#[':
            continue
        if line.startswith('= '):
            apart.add(line[2:])
        elif line.startswith('! '):
            word, instead = [x.strip() for x in line[2:].split('|')]
            never.append((re.compile(rf"(?<!\w){re.escape(word)}(?!\w)", re.I), instead))
        else:
            term, forms = [x.strip() for x in line.split('|')[:2]]
            terms.append((re.compile(rf"(?<![\w'./]){re.escape(term)}s?(?![\w'])", re.I), [f.strip().replace('=', term.lower()) for f in forms.split('/')], term))
    for english, french in own['texts'].items():
        low = french.lower()
        for pattern, forms, term in terms:
            if english in code and english not in apart and pattern.search(english) and not any(f.lower() in low for f in forms):
                say(f'glossaire « {term} »', [english, french])
    def everything(value, where):
        if isinstance(value, dict):
            for key, inner in value.items():
                yield from everything(inner, f'{where}/{key[:40]}')
        elif isinstance(value, str):
            yield where, value
    for where, french in everything(own, ''):
        for pattern, instead in never:
            if pattern.search(french):
                say(f'mot à éviter, dire « {instead} »', french, where)
        if re.search(r'\S [:;?!»](?:\s|$)|« ', french):
            say('espace qui peut se couper avant « : ; ? ! » : lancer helps.py', french, where)


if __name__ == '__main__':
    sys.exit(main())
