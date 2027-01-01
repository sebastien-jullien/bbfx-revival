"""langue.py — les noms que BBFx montre en français, lus dans resources/lang/fr.json.

La documentation donne le nom affiché ; le nom technique, gardé dans les projets et en Lua, le suit entre accents graves.
"""
import json
import pathlib
import re

FICHIER = pathlib.Path(__file__).resolve().parents[3] / "resources" / "lang" / "fr.json"
MOTS = json.loads(FICHIER.read_text(encoding="utf-8"))


def texte(anglais):
    """Un texte de l'interface, écrit en anglais dans le programme."""
    return MOTS["texts"].get(anglais, anglais)


def commande(anglais):
    """Un gros réglage de scène ou d'effet, nommé comme par le programme (Language::knobName)."""
    propre = re.sub(r"[^a-z0-9]", "_", anglais.lower())
    return MOTS["nodes"].get("ControlsNode", {}).get("names", {}).get(propre) or texte(anglais)


def noeud(sorte):
    return MOTS["nodes"].get(sorte, {}).get("name", sorte)


def port(sorte, nom):
    """Une entrée, une sortie ou un réglage d'une sorte de nœud."""
    return MOTS["nodes"].get(sorte, {}).get("names", {}).get(nom) or MOTS["names"].get(nom, nom)


def choix(sorte, valeur):
    return MOTS["nodes"].get(sorte, {}).get("choices", {}).get(valeur) or MOTS["choices"].get(valeur, valeur)


def montres():
    """Tout ce que l'interface peut montrer en français."""
    out = {*MOTS["texts"].values(), *MOTS["names"].values(), *MOTS["choices"].values(), *MOTS["parts"].values(), *MOTS["keys"].values()}
    for n in MOTS["nodes"].values():
        out |= {n.get("name", ""), *n.get("names", {}).values(), *n.get("choices", {}).values()}
    return out
