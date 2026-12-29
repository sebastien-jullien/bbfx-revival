"""Relève les textes d'un fichier C++ : chaque chaîne, la fonction qui la reçoit et sa place."""
import re
from dataclasses import dataclass, field

TOKEN = re.compile(r'''
    (?P<comment>//[^\n]*|/\*.*?\*/)
  | (?P<raw>R"(?P<d>[^(\s]*)\((?P<rbody>.*?)\)(?P=d)")
  | (?P<str>(?:u8|L)?"(?:[^"\\\n]|\\.)*")
  | (?P<chr>'(?:[^'\\\n]|\\.)+')
  | (?P<id>[A-Za-z_][A-Za-z0-9_]*(?:\s*::\s*~?[A-Za-z_][A-Za-z0-9_]*)*)
  | (?P<num>\.?\d(?:[\w.']|[eEpP][+-])*)
  | (?P<pre>^[ \t]*\#[^\n]*(?:\\\n[^\n]*)*)
  | (?P<op><<|>>|->|&&|\|\||[=!<>+\-*/%&|^]=|[^\s\w])
''', re.X | re.S | re.M)

ESC = {'n': '\n', 't': '\t', '"': '"', "'": "'", '\\': '\\', '0': '\0', 'r': '\r', 'a': '\a', 'b': '\b', '?': '?'}


def unescape(s):
    def one(m):
        g = m.group(1)
        if g[0] == 'x':
            return bytes([int(g[1:], 16)]).decode('latin-1')
        if g[0] in 'uU':
            return chr(int(g[1:], 16))
        return ESC.get(g, g)
    out = re.sub(r'\\(x[0-9a-fA-F]{1,2}|u[0-9a-fA-F]{4}|U[0-9a-fA-F]{8}|.)', one, s)
    if '\\x' in s:                       # octets UTF-8 écrits en hexadécimal
        try:
            out = out.encode('latin-1').decode('utf-8')
        except (UnicodeEncodeError, UnicodeDecodeError):
            pass
    return out


@dataclass
class Text:
    value: str
    line: int
    start: int                           # dans le fichier, guillemets compris
    end: int
    call: str = ''                       # fonction la plus proche qui reçoit la chaîne
    arg: int = 0                         # rang de l'argument, à partir de 0
    outer: list = field(default_factory=list)   # fonctions qui l'entourent, de la plus proche à la plus lointaine
    raw: bool = False
    before: str = ''                     # signe juste avant
    after: str = ''                      # signe juste après


def tokens(src):
    for m in TOKEN.finditer(src):
        if m.lastgroup == 'comment' or m.group('comment'):
            continue
        yield m


def texts(src):
    """Toutes les chaînes du fichier ; deux chaînes collées n'en font qu'une."""
    toks = [m for m in tokens(src)]
    line_at, pos, n = {}, 0, 1
    stack, out, i = [], [], 0
    lines = [0] + [m.end() for m in re.finditer('\n', src)]
    import bisect
    while i < len(toks):
        m = toks[i]
        t = m.group(0)
        if m.group('pre'):
            i += 1
            continue
        if m.group('str') or m.group('raw'):
            j, value, raw = i, '', False
            while j < len(toks) and (toks[j].group('str') or toks[j].group('raw')):
                k = toks[j]
                if k.group('raw'):
                    value += k.group('rbody'); raw = True
                else:
                    s = k.group('str')
                    value += unescape(s[s.index('"') + 1:-1])
                j += 1
            calls = [(c, a) for c, a, b in reversed(stack) if b == '(' and c]
            x = Text(value, bisect.bisect_right(lines, m.start()), m.start(), toks[j - 1].end(), raw=raw,
                     before=toks[i - 1].group(0) if i else '', after=toks[j].group(0) if j < len(toks) else '')
            if stack:
                x.arg = stack[-1][1]
                x.call = stack[-1][0] if stack[-1][2] == '(' else stack[-1][2]
            x.outer = calls
            out.append(x)
            i = j
            continue
        if t in '([{' and len(t) == 1:
            prev = toks[i - 1] if i else None
            name = re.sub(r'\s+', '', prev.group(0)) if prev is not None and prev.group('id') else ''
            if t == '(' and prev is not None and prev.group(0) in ('>', '>>'):     # make_unique<Commande>(...)
                depth, k = 0, i - 1
                while k >= 0 and i - k < 40:
                    g = toks[k].group(0)
                    depth += g.count('>') if g in ('>', '>>') else -g.count('<') if g in ('<', '<<') else 0
                    if depth == 0:
                        break
                    k -= 1
                if k > 0 and toks[k - 1].group('id'):
                    made = [x.group(0) for x in toks[k + 1:i - 1] if x.group('id')]
                    maker = toks[k - 1].group(0).split('::')[-1]
                    name = re.sub(r'\s+', '', made[0]) if maker in ('make_unique', 'make_shared') and made else maker
            if t == '(' and name in ('if', 'while', 'for', 'switch', 'return', 'sizeof', 'case'):
                name = ''
            stack.append([name, 0, t])
        elif t in ')]}' and len(t) == 1:
            if stack:
                stack.pop()
        elif t == ',' and stack:
            stack[-1][1] += 1
        elif t == ';' and stack and stack[-1][2] == '{':
            stack[-1][1] = 0
        i += 1
    return out
