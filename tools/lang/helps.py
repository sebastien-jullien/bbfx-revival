"""Met dans resources/lang/fr.json l'aide des nœuds, d'après docs/documentation/donnees/noeuds.txt.
   python -B tools/lang/helps.py          récrit l'aide, et remet partout les espaces qui ne se coupent pas
La documentation est la seule source : elle nomme les entrées et les choix par leur nom technique,
l'interface les montre par leur nom français.  check.py vérifie que l'aide est à jour."""
import json
import re
import unicodedata
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / 'docs/documentation/donnees/noeuds.txt'
REFERENCE = ROOT / 'docs/documentation/donnees/reference.json'
FRENCH = ROOT / 'resources/lang/fr.json'
# Choix qui sont aussi des mots français : ils ne changent que dans l'aide de leur propre réglage.
BOTH = {'point', 'points', 'spot', 'rose', 'mode', 'max', 'min', 'tunnel', 'cycle', 'violet', 'flash', 'zoom', 'glitch', 'tube', 'sin', 'cos', 'centre',
        'aluminium', 'front', 'morse', 'note', 'notes', 'place', 'section', 'show', 'triangle'}
ARTICLE = re.compile(r"^(?:(?:la|le|les|l'|un|une|en|elles|sur|est|reste|par|depuis|seulement) ?)+")


def non_breaking(text):
    """L'espace qui précède « : ; ? ! » et celui des guillemets ne se coupent pas en fin de ligne."""
    text = re.sub(r'(?<=\S) (?=[:;?!»%](?:\s|$|[.,)]))', '\u00a0', text)
    return re.sub(r'« ', '«\u00a0', text)


def plain(text):
    text = ''.join(c for c in unicodedata.normalize('NFD', text.lower()) if not unicodedata.combining(c))
    return ARTICLE.sub('', ARTICLE.sub('', text)).strip()


def once(text):
    """« Torsion » (torsion) : une parenthèse qui répète le nom ne sert à rien."""
    def one(m):
        name, more = plain(m.group(1)), plain(m.group(2))
        return f'« {m.group(1)} »' if more and (more in name or name in more and len(more) < len(name) + 3) else m.group(0)
    return re.sub(r'« ([^»]*) » \(([^()]*)\)', one, text)


def sections():
    out, kind = {}, None
    for line in SOURCE.read_text(encoding='utf-8').splitlines():
        if line.startswith('#') or not line.strip():
            continue
        if line.startswith('['):
            kind = line.strip()[1:-1]
            out[kind] = {'help': [], 'helps': {}}
        elif line.startswith('Astuce') or re.match(r'[\w.]+ \(réglage\) : ', line):     # la page de référence seule les montre
            continue
        elif (m := re.match(r'([A-Za-z_][\w.]*) : (.+)', line)) and (kind == '*' or out[kind]['help']):
            out[kind]['helps'][m.group(1)] = m.group(2)
        else:
            out[kind]['help'].append(line)
    return out


def helps(own):
    """{type: {help, helps}} avec les noms de l'interface."""
    nodes = {n['type']: n for n in json.loads(REFERENCE.read_text(encoding='utf-8'))['noeuds']}

    def port(kind, name):
        shown = own['nodes'].get(kind, {}).get('names', {}).get(name) or own['names'].get(name)
        if not shown and name in BOTH and any(name in (p.get('choices') or p.get('enum') or []) for p in nodes.get(kind, {}).get('params', [])):
            shown = choice(kind, name)          # entre accents graves, c'est bien le choix, pas le mot français
        return f'« {shown} »' if shown else name

    def choice(kind, value):
        return own['nodes'].get(kind, {}).get('choices', {}).get(value) or own['choices'].get(value) or value

    def shown(kind, text, param=None):
        text = re.sub(r' : voir \[[^\]]*\]\([^)]*\)', '', text)
        text = re.sub(r' ?\(?[Vv]oir \[[^\]]*\]\([^)]*\)\)?\.?', '', text)
        text = re.sub(r'\[([^\]]*)\]\([^)]*\)', r'\1', text).replace('**', '')
        text = re.sub(r'`time\.(\w+)`', lambda m: f"{port('RootTimeNode', m.group(1))} de l'horloge", text)
        text = re.sub(r'`([^`]*)`', lambda m: port(kind, m.group(1)) if re.fullmatch(r'[\w.]+', m.group(1)) else m.group(1), text)
        node = nodes.get(kind, {})
        mine = {c for p in node.get('params', []) if p['name'] == param for c in p.get('choices') or p.get('enum') or []}
        others = {c for p in node.get('params', []) for c in p.get('choices') or p.get('enum') or []} - BOTH
        for value in sorted(mine | others, key=len, reverse=True):
            if len(value) > 1 and not value[0].isdigit():
                text = re.sub(rf"(?<![\w«/']){re.escape(value)}(?![\w'])", lambda m, v=value: f'« {choice(kind, v)} »', text)
        for kind_name, given in own['nodes'].items():
            if given.get('name') and kind_name in text:
                text = re.sub(rf"\b((?:d'|qu')?un|[Ll]e|du|au) {kind_name}\b", rf"\1 nœud « {given['name']} »", text)
                text = re.sub(rf'\b{kind_name}\b', f"« {given['name']} »", text)
        text = text.replace("l'Inspector", "l'Inspecteur").strip()
        text = re.sub(r"\bd'« (?=[^AEIOUÉÈÊÀÂÎÔŒHaeiou])", 'de « ', once(text))
        if text and text[-1] not in '.:!?…':
            text += '.'
        return non_breaking(text)

    out = {}
    for kind, given in sections().items():
        out[kind] = {'helps': {name: shown(kind, text, name) for name, text in given['helps'].items()}}
        if given['help']:
            out[kind]['help'] = shown(kind, ' '.join(given['help']))
    return out


def spaced(value):
    if isinstance(value, dict):
        return {key: spaced(inner) for key, inner in value.items()}
    return non_breaking(value) if isinstance(value, str) else value


def write(own):
    lines = json.dumps(own, ensure_ascii=False, indent=1)
    FRENCH.write_text(lines + '\n', encoding='utf-8', newline='\n')


if __name__ == '__main__':
    table = json.loads(FRENCH.read_text(encoding='utf-8'))
    for kind, given in helps(table).items():
        node = table['nodes'].setdefault(kind, {})
        node.pop('help', None), node.pop('helps', None)
        node.update(given)
    write(spaced(table))
    print(sum(len(n.get('helps', {})) for n in table['nodes'].values()), 'aides écrites')
