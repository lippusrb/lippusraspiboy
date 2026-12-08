#!/usr/bin/env python3
"""Editor delle mappe di Lippus Incursor.

Funziona su Linux, macOS e Windows con Python 3, senza altri pacchetti.
Aprire questo file, oppure da un terminale:

  python3 incursor_map_editor.py

Ogni mappa e' un file limapXX.txt con tutti i livelli, il nome
e il testo iniziale. Stanno in ../sd/GAMES/INCURSOR/, la stessa
cartella da copiare sulla SD in /GAMES/INCURSOR/.
"""

import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
GAME = HERE.parent
MAPS = GAME / "sd" / "GAMES" / "INCURSOR"
STOCK = GAME / "levels" / "campaign.txt"

KINDS = ("combat", "start", "key", "boss", "loot", "secret")
KIND_IT = {
    "combat": "combattimento",
    "start": "partenza",
    "key": "chiave",
    "boss": "boss",
    "loot": "segreta",
    "secret": "nascosta",
}
KIND_COLOR = {
    "combat": "#3d4c63",
    "start": "#1f6b3a",
    "key": "#8a6a12",
    "boss": "#7a2430",
    "loot": "#145e66",
    "secret": "#5b3a8c",
}
KIND_MARK = {"secret": "N"}
DOOR_COLOR = {".": "", "c": "#e2b340", "l": "#e23b4a", "o": "#3ddc97"}
DOOR_CYCLE = ".clo"
DOOR_WORD = {"c": "chiusa", "l": "bloccata", "o": "aperta"}
DOOR_SPRITE = {
    "c": "TILE_DOOR_CLOSED",
    "l": "TILE_DOOR_LOCKED",
    "o": "TILE_DOOR_OPEN",
}
DOOR_CELLS = (
    ((9, 0), (10, 0)),
    ((19, 6), (19, 7)),
    ((9, 13), (10, 13)),
    ((0, 6), (0, 7)),
)
DOOR_MARK = ("N", "E", "S", "O")
DOOR_SIDE = ("nord", "est", "sud", "ovest")
TMPL_NAME = (
    "0 atrio",
    "1 casse",
    "2 barili",
    "3 griglie",
    "4 sfiati",
    "5 rotaie",
    "6 arena",
    "7 chiave",
)
DX = (0, 1, 0, -1)
DY = (-1, 0, 1, 0)
OPP = (2, 3, 0, 1)

# Gli otto disegni 20x14 del gioco, gli stessi di rooms.h.
TMPL = (
    (
        "####################",
        "#..TT..........TT..#",
        "#..ZZ..........ZZ..#",
        "#..P............P..#",
        "#...............!..#",
        "#...............!..#",
        "#..................#",
        "#..................#",
        "#..................#",
        "#..P............P..#",
        "#..................#",
        "#..SS..........N=..#",
        "#..++..........Z...#",
        "####################",
    ),
    (
        "####################",
        "#[---]........SSS..#",
        "#.CC.......|..ZZZ..#",
        "#.CC.......|.......#",
        "#..................#",
        "#...CC.............#",
        "#...CC.............#",
        "#.............CC...#",
        "#.............CC...#",
        "#....P.............#",
        "#.CC[---].......CC.#",
        "#.CC............CC.#",
        "#..................#",
        "####################",
    ),
    (
        "####################",
        "#########..#########",
        "#########..#########",
        "#########..#########",
        "#########..#########",
        "#TT===..P..P..===TT#",
        "#..B............B..#",
        "#Z................Z#",
        "#..===..P..P..===..#",
        "#########..#########",
        "#########..#########",
        "#########..#########",
        "#########..#########",
        "####################",
    ),
    (
        "####################",
        "#..................#",
        "#.GGGG........GGGG.#",
        "#.GGGG........GGGG.#",
        "#.SSSSS....N====...#",
        "#..ZZZ.............#",
        "#...........CC.....#",
        "#...........CC.....#",
        "#.GGGG........GGGG.#",
        "#.GGGG........GGGG.#",
        "#.GGGG........GGGG.#",
        "#..P..........T..P.#",
        "#..................#",
        "####################",
    ),
    (
        "####################",
        "#..................#",
        "V..N====.........T.V",
        "#..+P............Z.#",
        "V..................V",
        "#..................#",
        "#...CC........CC...#",
        "#...CC........CC...#",
        "#..................#",
        "V..SSSS..........P.V",
        "#..ZZZZ............#",
        "V..................V",
        "#..................#",
        "####################",
    ),
    (
        "####################",
        "#..................#",
        "#.CC..SSS.......CC.#",
        "#.CC..ZZZ.......CC.#",
        "#RRRRRRRRRRRRRRRRRR#",
        "#.P............P...#",
        "#..................#",
        "#..................#",
        "#...P............P.#",
        "#RRRRRRRRRRRRRRRRRR#",
        "#.CC............CC.#",
        "#.T..........N===..#",
        "#..................#",
        "####################",
    ),
    (
        "####################",
        "#..................#",
        "#.CC............CC.#",
        "#.P..............P.#",
        "#..................#",
        "#.P..............P.#",
        "#..................#",
        "#..................#",
        "#.P..............P.#",
        "#..................#",
        "#.CC............CC.#",
        "#.P....ZZ....ZZ..P.#",
        "#..................#",
        "####################",
    ),
    (
        "####################",
        "#..T...............#",
        "#.CC...........CC..#",
        "#.ZZ...........CCC.#",
        "#[---].............#",
        "#..................#",
        "#..............B...#",
        "#...B..............#",
        "#..N====...........#",
        "#..++++............#",
        "#.CC..SS.....CCC...#",
        "#.CC..ZZ.....CCC...#",
        "#..................#",
        "####################",
    ),
)

TILE_COLOR = {
    "#": "#141820",
    ".": "#242b38",
    "C": "#8a4632",
    "B": "#c42828",
    "H": "#3dba6a",
    "E": "#4aa3ff",
    "M": "#e6c84a",
    "R": "#e2b340",
    "G": "#1c7a4a",
    "V": "#2ec4b6",
    "+": "#3aa0b8",
    "T": "#6d7c93",
    "S": "#4d8f8a",
    "N": "#8f6d4d",
    "P": "#5c6b7a",
    "Z": "#3d4a38",
    "[": "#5c6b7a",
    "-": "#5c6b7a",
    "]": "#5c6b7a",
    "|": "#5c6b7a",
    "=": "#6d7c93",
    "!": "#6d7c93",
}

GRID_CHARS = set("#.CGBHEMVR[]|-PTSN=!Z+,")
BRUSHES = (
    (".", "pavimento"),
    ("#", "muro"),
    ("C", "cassa"),
    ("B", "barile"),
    ("H", "barile salute"),
    ("E", "barile scudo"),
    ("M", "barile munizioni"),
    ("R", "rotaia"),
    ("G", "griglia"),
    ("V", "sfiato"),
    ("+", "pedana"),
    ("Z", "fascia"),
    ("P", "pilastro"),
    ("T", "console"),
    ("S", "server"),
    ("N", "generatore"),
    ("[", "muro sx"),
    ("-", "muro"),
    ("]", "muro dx"),
    ("|", "setto"),
    ("=", "tubo"),
    ("!", "tubo"),
)
ROOM_TILE = 32
TILE_SPRITE = {
    "#": "TILE_WALL_HULL",
    ".": "TILE_FLOOR_PLATE",
    ",": "TILE_FLOOR_GRATE",
    "C": "TILE_CRATE_COVER",
    "G": "TILE_HAZARD_GRID_OFF",
    "V": "TILE_HAZARD_VENT",
    "R": "SPR_HAZARD_CRUSHER",
    "B": "SPR_BARREL_PLASMA",
    "H": "SPR_BARREL_PLASMA",
    "E": "SPR_BARREL_PLASMA",
    "M": "SPR_BARREL_PLASMA",
    "[": "TILE_IWALL_H_L",
    "-": "TILE_IWALL_H",
    "]": "TILE_IWALL_H_R",
    "|": "TILE_IWALL_V",
    "P": "TILE_IWALL_PILLAR",
    "T": "TILE_MACH_CONSOLE",
    "S": "TILE_MACH_SERVER",
    "N": "TILE_MACH_GENERATOR",
    "=": "TILE_PIPE_H",
    "!": "TILE_PIPE_V",
    "Z": "TILE_FLOOR_CAUTION",
    "+": "TILE_FLOOR_PAD",
}
TILE_HELP = {
    "#": "Muro dello scafo",
    ".": "Pavimento",
    "C": "Cassa fissa, non si spinge. Bordo azzurro.",
    "B": "Barile al plasma. Esplode se colpito e non lascia nulla.",
    "H": "Barile al plasma. Esplode e lascia un medkit.",
    "E": "Barile al plasma. Esplode e lascia una cella scudo.",
    "M": "Barile al plasma. Esplode e lascia munizioni fusion.",
    "R": "Pressa che corre sul binario",
    "G": "Griglia pericolosa",
    "V": "Sfiato",
    "+": "Pedana, per allineare le casse",
    "Z": "Fascia di attenzione",
    "P": "Pilastro",
    "T": "Console",
    "S": "Server",
    "N": "Generatore",
    "[": "Muretto, capo sinistro",
    "-": "Muretto",
    "]": "Muretto, capo destro",
    "|": "Setto verticale",
    "=": "Tubo orizzontale",
    "!": "Tubo verticale",
}
ACTOR_SPRITE = {
    "grunt": "SPR_ENEMY_GRUNT_E_0",
    "droid": "SPR_ENEMY_DROID_0",
    "elite": "SPR_ENEMY_ELITE_E_0",
    "brute": "SPR_ENEMY_BRUTE_24",
    "boss": "SPR_BOSS_CORE_32",
    "mine": "SPR_HAZARD_MINE",
    "crate": "TILE_CRATE_COVER",
    "med": "SPR_DROP_MEDKIT",
    "shield": "SPR_DROP_SHIELD_CELL",
    "fusion": "SPR_DROP_FUSION_CELL",
    "yellow": "SPR_DROP_YELLOW_BATTERY",
    "red": "SPR_DROP_RED_CORE",
    "key": "SPR_DROP_KEYCARD",
    "data": "SPR_DROP_TACTICAL_DATA",
    "scatter": "ICON_WEP_SCATTERGUN",
    "rail": "ICON_WEP_RAILGUN",
    "minigun": "ICON_WEP_MINIGUN",
    "hatch": "TILE_DOOR_OPEN",
    "button": "TILE_FLOOR_PLATE",
    "gate": "TILE_DOOR_LOCKED",
    "timed": "TILE_DOOR_CLOSED",
}
CRATE_FIXED_EDGE = "#6aa6ff"
CRATE_PUSH_EDGE = "#e2b340"
BARREL_EDGE = {
    "H": "#3dba6a",
    "E": "#4aa3ff",
    "M": "#e6c84a",
}
ACTOR_HELP = {
    "grunt": "Soldato. Cammina e spara.",
    "droid": "Droid. Più piccolo e veloce.",
    "elite": "Elite, con scudo.",
    "brute": "Bruto, lento e resistente.",
    "boss": "Boss della zona.",
    "mine": "Mina. Esplode se ci passi vicino.",
    "crate": "Cassa da spingere. Bordo oro.",
    "med": "Medkit. Il valore è la salute, 0 la rimette tutta.",
    "shield": "Cella scudo.",
    "fusion": "Munizioni dell'arma scatter.",
    "yellow": "Munizioni di rail e minigun.",
    "red": "Cella rossa.",
    "key": "Chiave della zona.",
    "data": "Dati tattici.",
    "scatter": "Arma scatter.",
    "rail": "Arma rail.",
    "minigun": "Arma minigun.",
    "hatch": "Passaggio segreto. Sotto una cassa o un barile, porta alla stanza nascosta.",
    "button": "Pulsante. Sulla sua casella, X apre il passaggio della stanza.",
    "gate": "Passaggio fisso. Chiuso è un muro; dopo il pulsante resta aperto.",
    "timed": "Passaggio a tempo. Il pulsante lo apre per 15 secondi.",
}


def load_art():
    text = (GAME / "assets.h").read_text(encoding="utf-8")
    pal = [
        (int(r), int(g), int(b))
        for r, g, b in re.findall(r"RGB565\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\)", text)
    ]
    art = {}
    for match in re.finditer(
        r"static const uint8_t ((?:SPR|ICON|TILE)_\w+)\[(\d+)\]\[(\d+)\] = \{",
        text,
    ):
        name, height, width = match.group(1), int(match.group(2)), int(match.group(3))
        body = text[match.end() : text.find("};", match.end())]
        body = re.sub(r"//.*", "", body)
        rows = []
        for row in re.findall(r"\{([^{}]*)\}", body):
            nums = [int(n) for n in re.findall(r"\d+", row)]
            if len(nums) == width:
                rows.append(nums)
        if len(rows) >= height:
            art[name] = rows[:height]
    return pal, art


PALETTE, ART = load_art()
ACTORS = (
    ("grunt", "soldato", "#d06a4a", "g", 0),
    ("droid", "droid", "#3ec8c8", "d", 0),
    ("elite", "elite", "#e2b340", "e", 0),
    ("brute", "bruto", "#a33b3b", "b", 0),
    ("boss", "boss", "#ff5a4a", "X", 0),
    ("mine", "mina", "#e07020", "*", 0),
    ("crate", "cassa da spingere", "#c4a574", "c", 0),
    ("med", "medkit", "#3dba6a", "+", 35),
    ("shield", "scudo", "#4aa3ff", "s", 25),
    ("fusion", "fusion", "#3ec8e0", "f", 12),
    ("yellow", "giallo", "#e6c84a", "y", 16),
    ("red", "rosso", "#e23b3b", "r", 1),
    ("key", "chiave", "#f0d060", "k", 1),
    ("data", "dati", "#9b7bff", "i", 1),
    ("scatter", "scatter", "#7ec8ff", "1", 1),
    ("rail", "rail", "#ffe14a", "2", 1),
    ("minigun", "minigun", "#ff9a3c", "3", 1),
    ("hatch", "passaggio segreto", "#7a4dff", "h", 0),
    ("button", "pulsante", "#e6c84a", "p", 0),
    ("gate", "passaggio fisso", "#3ddc97", "o", 0),
    ("timed", "passaggio a tempo", "#4aa3ff", "t", 0),
)
BARREL_CHARS = "BHEM"
PASSAGE_KINDS = ("gate", "timed")
ACTOR_BY = {row[0]: row for row in ACTORS}
ENEMY_NAMES = {"grunt", "droid", "elite", "brute", "boss"}
PICK_NAMES = {"med", "shield", "fusion", "yellow", "red", "key", "data", "scatter", "rail", "minigun"}


def actor_limit(room, kind):
    enemies = sum(1 for a in room.actors if a["kind"] in ENEMY_NAMES)
    picks = sum(1 for a in room.actors if a["kind"] in PICK_NAMES)
    mines = sum(1 for a in room.actors if a["kind"] == "mine")
    crates = sum(1 for a in room.actors if a["kind"] == "crate")
    bosses = sum(1 for a in room.actors if a["kind"] == "boss")
    if kind == "boss" and bosses >= 1:
        return "Nella stanza c'e' gia' un boss"
    if kind in ENEMY_NAMES and enemies >= 8:
        return "Al massimo 8 nemici per stanza"
    if kind == "mine" and mines >= 4:
        return "Al massimo 4 mine"
    if kind == "crate" and crates >= 3:
        return "Al massimo 3 casse da spingere"
    if kind == "hatch" and sum(1 for a in room.actors if a["kind"] == "hatch") >= 1:
        return "Un solo passaggio segreto per stanza"
    if kind == "button" and sum(1 for a in room.actors if a["kind"] == "button") >= 1:
        return "Un solo pulsante per stanza"
    if kind in PASSAGE_KINDS and sum(1 for a in room.actors if a["kind"] in PASSAGE_KINDS) >= 1:
        return "Un solo passaggio a pulsante per stanza"
    if kind in PICK_NAMES and picks >= 6:
        return "Al massimo 6 oggetti raccolti"
    return None


def grid_from_tmpl(tmpl):
    n = tmpl if 0 <= tmpl <= 7 else 0
    return [row[:20] for row in TMPL[n]]


def fit_row(raw):
    s = raw.rstrip("\r")
    if len(s) < 20:
        s += "." * (20 - len(s))
    return "".join(ch if ch in GRID_CHARS else "." for ch in s[:20])


class Room:
    def __init__(self, x, y, kind="combat", tmpl=0, dist=0, doors=None, grid=None):
        self.x = x
        self.y = y
        self.kind = kind if kind in KINDS else "combat"
        self.tmpl = tmpl if 0 <= tmpl <= 7 else 0
        self.dist = dist
        self.doors = list(doors) if doors else [".", ".", ".", "."]
        self.grid = [row[:20] for row in grid] if grid else grid_from_tmpl(self.tmpl)
        self.actors = []
        self.manual = False

    def nesw(self):
        return "".join(self.doors)


class Zone:
    def __init__(self, name="ZONA 1", deck=1, area=1, seed=1):
        self.name = name
        self.deck = deck
        self.area = area
        self.seed = seed
        self.rooms = {}

    def at(self, x, y):
        return self.rooms.get((x, y))


def blank_zone(n):
    z = Zone("ZONA %d" % n, 1, n, 1)
    z.rooms[(2, 5)] = Room(2, 5, "start", 0, 0)
    z.rooms[(4, 2)] = Room(4, 2, "boss", 6, 1)
    z.rooms[(6, 1)] = Room(6, 1, "key", 7, 1)
    return z


def _words(line):
    return line.split()


def parse_campaign(text):
    zones = []
    cur = None
    for raw in text.splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if line == "zone":
            cur = Zone()
            zones.append(cur)
            continue
        if line == "end" or cur is None:
            cur = None if line == "end" else cur
            continue
        w = _words(line)
        if not w:
            continue
        if w[0] == "name":
            cur.name = line[5:].strip()[:9] or "ZONA"
        elif w[0] == "deck" and len(w) > 1:
            cur.deck = _num(w[1], 1, 0, 255)
        elif w[0] == "area" and len(w) > 1:
            cur.area = _num(w[1], 1, 0, 255)
        elif w[0] == "seed" and len(w) > 1:
            cur.seed = _num(w[1], 1, 0, 4294967295)
        elif w[0] == "room" and len(w) >= 7:
            x = _num(w[1], 0, 0, 7)
            y = _num(w[2], 0, 0, 7)
            kind = w[3] if w[3] in KINDS else "combat"
            tmpl = _num(w[4], 0, 0, 7)
            dist = _num(w[5], 0, 0, 99)
            nesw = (w[6] + "....")[:4]
            doors = [c if c in ".clo" else "." for c in nesw]
            cur.rooms[(x, y)] = Room(x, y, kind, tmpl, dist, doors)
    return zones


def _num(s, default, lo, hi):
    try:
        n = int(s)
    except ValueError:
        return default
    if n < lo:
        return lo
    if n > hi:
        return hi
    return n


def recompute(zone):
    start = None
    for room in zone.rooms.values():
        if room.kind == "start":
            start = room
            break
    dist = {}
    if start:
        q = [(start.x, start.y)]
        dist[(start.x, start.y)] = 0
        i = 0
        while i < len(q):
            x, y = q[i]
            i += 1
            room = zone.at(x, y)
            for d in range(4):
                if room.doors[d] == ".":
                    continue
                nx, ny = x + DX[d], y + DY[d]
                nxt = zone.at(nx, ny)
                if nxt and (nx, ny) not in dist:
                    dist[(nx, ny)] = dist[(x, y)] + 1
                    q.append((nx, ny))
    for key, room in zone.rooms.items():
        room.dist = dist.get(key, 0)


def normal_count(zone):
    return sum(1 for room in zone.rooms.values() if room.kind != "secret")


def secret_count(zone):
    return sum(1 for room in zone.rooms.values() if room.kind == "secret")


def zone_errors(zone, index):
    err = []
    label = zone.name or ("zona %d" % (index + 1))
    counts = {k: 0 for k in KINDS}
    if normal_count(zone) > 18:
        err.append("%s: piu' di 18 stanze normali" % label)
    if len(zone.rooms) < 1:
        err.append("%s: nessuna stanza" % label)
    for room in zone.rooms.values():
        counts[room.kind] += 1
        barrels = sum(row.count(ch) for row in room.grid for ch in "BHEM")
        if barrels > 16:
            err.append("%s %d,%d: al massimo 16 barili" % (label, room.x, room.y))
        for d in range(4):
            door = room.doors[d]
            nx, ny = room.x + DX[d], room.y + DY[d]
            other = zone.at(nx, ny)
            if door == ".":
                if other and other.doors[OPP[d]] != ".":
                    err.append(
                        "%s %d,%d: porta solo dal lato opposto" % (label, room.x, room.y)
                    )
                continue
            if other is None:
                err.append(
                    "%s %d,%d: porta verso una casella vuota" % (label, room.x, room.y)
                )
            elif other.doors[OPP[d]] != door:
                err.append(
                    "%s %d,%d: le due porte non coincidono" % (label, room.x, room.y)
                )
    if counts["start"] != 1:
        err.append("%s: serve una sola partenza" % label)
    if counts["key"] != 1:
        err.append("%s: serve una sola stanza chiave" % label)
    if counts["boss"] != 1:
        err.append("%s: serve un solo boss" % label)
    for room in zone.rooms.values():
        if not room.manual:
            continue
        names = {a["kind"] for a in room.actors}
        if room.kind == "key" and "key" not in names:
            err.append("%s: metti una chiave nella stanza chiave" % label)
        if room.kind == "boss" and "boss" not in names:
            err.append("%s: metti il boss nella stanza del boss" % label)
    secrets = [r for r in zone.rooms.values() if r.kind == "secret"]
    outside = False
    if len(secrets) > 1:
        err.append("%s: una sola stanza nascosta" % label)
    for room in zone.rooms.values():
        hatches = [a for a in room.actors if a["kind"] == "hatch"]
        buttons = [a for a in room.actors if a["kind"] == "button"]
        passages = [a for a in room.actors if a["kind"] in PASSAGE_KINDS]
        where = "%s %d,%d" % (label, room.x, room.y)
        if len(hatches) > 1:
            err.append("%s: un solo passaggio segreto" % where)
        if len(buttons) > 1:
            err.append("%s: un solo pulsante" % where)
        if len(passages) > 1:
            err.append("%s: un solo passaggio a pulsante" % where)
        if bool(buttons) != bool(passages):
            err.append("%s: pulsante e passaggio vanno insieme" % where)
        if room.kind == "secret":
            if any(d != "." for d in room.doors):
                err.append("%s: la stanza nascosta non ha porte" % where)
            if len(hatches) != 1:
                err.append("%s: serve il passaggio segreto di ritorno" % where)
            elif hatch_covered(room, hatches[0]):
                err.append("%s: il ritorno non va coperto" % where)
        elif hatches:
            outside = True
            if not hatch_covered(room, hatches[0]):
                err.append("%s: copri il passaggio segreto con una cassa o un barile" % where)
    if outside and not secrets:
        err.append("%s: manca la stanza nascosta" % label)
    if secrets and not outside:
        err.append("%s: la stanza nascosta non ha un ingresso" % label)
    return err


class Pak:
    def __init__(self, num=0, title="INCURSORE"):
        self.num = num
        self.title = title[:20]
        self.story_it = []
        self.story_en = []
        self.zones = []

    def filename(self):
        return "limap%02d.txt" % self.num


def parse_limap(text):
    pak = Pak()
    story = 0
    cur = None
    last = None
    pending = None
    listing = None
    rows = []
    for raw in text.splitlines():
        if pending is not None:
            rows.append(fit_row(raw))
            if len(rows) == 14:
                pending.grid = rows
                pending = None
                rows = []
            continue
        line = raw.strip()
        if story:
            if line == "story end":
                story = 0
                continue
            if line == "story it":
                story = 1
                continue
            if line == "story en":
                story = 2
                continue
            if line == "zone":
                story = 0
            else:
                (pak.story_it if story == 1 else pak.story_en).append(raw.rstrip()[:35])
                continue
        if not line or line.startswith("#"):
            continue
        if line == "story it":
            story = 1
            continue
        if line == "story en":
            story = 2
            continue
        if line == "story end":
            story = 0
            continue
        if line.startswith("title "):
            pak.title = line[6:].strip()[:20] or "INCURSORE"
            continue
        if line == "zone":
            cur = Zone()
            pak.zones.append(cur)
            last = None
            continue
        if line == "end" or cur is None:
            cur = None if line == "end" else cur
            last = None
            continue
        if listing is not None:
            structural = (
                line == "end"
                or line == "zone"
                or line == "grid"
                or line.startswith("room ")
                or line.startswith("name ")
            )
            if line != "endactors" and not structural:
                w = line.split()
                if len(w) >= 3 and w[0] in ACTOR_BY and w[1].isdigit() and w[2].isdigit():
                    kind = w[0]
                    x = _num(w[1], 0, 0, 19)
                    y = _num(w[2], 0, 0, 13)
                    default = ACTOR_BY[kind][4]
                    val = _num(w[3], default, 0, 99) if len(w) > 3 else default
                    listing.actors.append({"kind": kind, "x": x, "y": y, "val": val})
                continue
            listing = None
            if line == "endactors":
                continue
        if line == "actors" and last is not None:
            last.actors = []
            last.manual = True
            listing = last
            continue
        if line == "grid" and last is not None:
            pending = last
            rows = []
            continue
        w = _words(line)
        if not w:
            continue
        if w[0] == "name":
            cur.name = line[5:].strip()[:9] or "ZONA"
        elif w[0] == "deck" and len(w) > 1:
            cur.deck = _num(w[1], 1, 0, 255)
        elif w[0] == "area" and len(w) > 1:
            cur.area = _num(w[1], 1, 0, 255)
        elif w[0] == "seed" and len(w) > 1:
            cur.seed = _num(w[1], 1, 0, 4294967295)
        elif w[0] == "room" and len(w) >= 7:
            x = _num(w[1], 0, 0, 7)
            y = _num(w[2], 0, 0, 7)
            kind = w[3] if w[3] in KINDS else "combat"
            tmpl = _num(w[4], 0, 0, 7)
            dist = _num(w[5], 0, 0, 99)
            nesw = (w[6] + "....")[:4]
            doors = [c if c in ".clo" else "." for c in nesw]
            last = Room(x, y, kind, tmpl, dist, doors)
            cur.rooms[(x, y)] = last
    if pending is not None:
        while len(rows) < 14:
            rows.append("." * 20)
        pending.grid = rows
    return pak


def limap_text(pak):
    lines = [
        "# Incursor limap format 2",
        "# Un file, tutta la campagna. Sulla SD: /GAMES/INCURSOR/%s" % pak.filename(),
        "format 2",
        "title %s" % (pak.title[:20] or "INCURSORE"),
    ]
    if pak.story_it or pak.story_en:
        lines.append("story it")
        lines.extend(line[:35] for line in pak.story_it)
        lines.append("story en")
        lines.extend(line[:35] for line in pak.story_en)
        lines.append("story end")
    lines.append("")
    for zone in pak.zones:
        lines.append(zone_text(zone).rstrip("\n"))
        lines.append("")
    return "\n".join(lines).rstrip() + "\n"


def load_paks(folder):
    folder = Path(folder)
    found = []
    if not folder.is_dir():
        return found
    for n in range(100):
        path = folder / ("limap%02d.txt" % n)
        if not path.is_file():
            continue
        pak = parse_limap(path.read_text(encoding="utf-8"))
        pak.num = n
        found.append(pak)
    return found


def save_paks(folder, paks):
    folder = Path(folder)
    folder.mkdir(parents=True, exist_ok=True)
    keep = set()
    for pak in paks:
        name = pak.filename()
        keep.add(name)
        (folder / name).write_text(limap_text(pak), encoding="utf-8")
    for path in folder.glob("limap*.txt"):
        if path.name not in keep:
            path.unlink()


def zone_text(zone):
    recompute(zone)
    start = next((r for r in zone.rooms.values() if r.kind == "start"), None)
    sx, sy = (start.x, start.y) if start else (0, 0)
    lines = [
        "zone",
        "deck %d" % zone.deck,
        "area %d" % zone.area,
        "name %s" % (zone.name[:9] or "ZONA"),
        "seed %d" % zone.seed,
        "start %d %d" % (sx, sy),
    ]
    rooms = sorted(zone.rooms.values(), key=lambda r: (r.y, r.x))
    for room in rooms:
        lines.append(
            "room %d %d %s %d %d %s"
            % (room.x, room.y, room.kind, room.tmpl, room.dist, room.nesw())
        )
        lines.append("grid")
        lines.extend(room.grid)
        if room.manual:
            lines.append("actors")
            for actor in room.actors:
                if actor["kind"] in PICK_NAMES:
                    lines.append(
                        "%s %d %d %d" % (actor["kind"], actor["x"], actor["y"], actor["val"])
                    )
                else:
                    lines.append("%s %d %d" % (actor["kind"], actor["x"], actor["y"]))
            lines.append("endactors")
    lines.append("end")
    return "\n".join(lines) + "\n"


def set_door(zone, room, direction, char):
    room.doors[direction] = char
    other = zone.at(room.x + DX[direction], room.y + DY[direction])
    if other:
        other.doors[OPP[direction]] = char


def cell_free_for(room, kind, x, y, ignore=None):
    ch = room.grid[y][x]
    others = [a for a in room.actors if a is not ignore and a["x"] == x and a["y"] == y]
    if kind == "hatch":
        if ch not in "." + BARREL_CHARS:
            return False
        return len(others) <= 1 and all(a["kind"] == "crate" for a in others)
    if kind == "crate":
        if ch != ".":
            return False
        return len(others) <= 1 and all(a["kind"] == "hatch" for a in others)
    return ch == "." and not others


def hatch_covered(room, actor):
    if room.grid[actor["y"]][actor["x"]] in BARREL_CHARS:
        return True
    return any(
        a["kind"] == "crate" and a["x"] == actor["x"] and a["y"] == actor["y"] for a in room.actors
    )


def set_kind(zone, room, kind):
    if room.kind == "secret" and kind != "secret" and normal_count(zone) >= 18:
        return False
    if kind in ("start", "key", "boss", "secret"):
        for other in zone.rooms.values():
            if other is not room and other.kind == kind:
                other.kind = "combat"
    if kind == "secret":
        for d in range(4):
            set_door(zone, room, d, ".")
    room.kind = kind
    return True


def selftest():
    sample = """
format 2
title INCURSORE
story it
PRIMA
story en
FIRST
story end
zone
deck 1
area 1
name HOLD 1
seed 99
start 2 5
room 2 5 start 0 0 .c..
room 3 5 combat 1 1 ...c
end
"""
    pak = parse_limap(sample)
    assert pak.title == "INCURSORE"
    assert pak.story_it == ["PRIMA"]
    assert pak.story_en == ["FIRST"]
    zones = pak.zones
    assert len(zones) == 1
    assert zones[0].name == "HOLD 1"
    assert zones[0].at(2, 5).kind == "start"
    assert zones[0].at(3, 5).doors[3] == "c"
    recompute(zones[0])
    assert zones[0].at(3, 5).dist == 1
    set_door(zones[0], zones[0].at(2, 5), 1, "l")
    assert zones[0].at(3, 5).doors[3] == "l"
    again = parse_limap(limap_text(pak))
    assert again.zones[0].at(2, 5).grid[0] == "#" * 20
    again.zones[0].at(2, 5).grid[1] = "###................."
    back = parse_limap(limap_text(again))
    assert back.zones[0].at(2, 5).grid[1] == "###................."
    room = again.zones[0].at(2, 5)
    room.manual = True
    room.actors = [{"kind": "grunt", "x": 4, "y": 6, "val": 0}, {"kind": "med", "x": 8, "y": 5, "val": 0}]
    stored = parse_limap(limap_text(again))
    got = stored.zones[0].at(2, 5)
    assert got.manual
    assert got.actors[0]["kind"] == "grunt"
    assert got.actors[1] == {"kind": "med", "x": 8, "y": 5, "val": 0}
    assert again.story_en == ["FIRST"]
    assert again.zones[0].at(2, 5).nesw() == zones[0].at(2, 5).nesw()
    errs = zone_errors(zones[0], 0)
    assert any("chiave" in e for e in errs)
    assert any("boss" in e for e in errs)
    assert zone_errors(blank_zone(1), 0) == []
    hidden = blank_zone(2)
    entrance = hidden.at(2, 5)
    entrance.manual = True
    entrance.grid = [row[:20] for row in entrance.grid]
    row = list(entrance.grid[8])
    row[4] = "B"
    entrance.grid[8] = "".join(row)
    entrance.actors = [{"kind": "hatch", "x": 4, "y": 8, "val": 0}]
    secret = Room(1, 1, "secret", 0, 0)
    secret.manual = True
    secret.actors = [
        {"kind": "hatch", "x": 10, "y": 7, "val": 0},
        {"kind": "button", "x": 8, "y": 6, "val": 0},
        {"kind": "timed", "x": 12, "y": 6, "val": 0},
    ]
    hidden.rooms[(1, 1)] = secret
    assert zone_errors(hidden, 1) == []
    pak2 = Pak(1, "PROVA")
    pak2.zones = [hidden]
    back = parse_limap(limap_text(pak2))
    got = back.zones[0].at(1, 1)
    assert got.kind == "secret"
    assert {a["kind"] for a in got.actors} == {"hatch", "button", "timed"}
    assert back.zones[0].at(2, 5).actors[0]["kind"] == "hatch"
    bare = blank_zone(3)
    bare.at(2, 5).actors = [{"kind": "hatch", "x": 3, "y": 3, "val": 0}]
    bare.at(2, 5).manual = True
    assert any("barile" in e or "cassa" in e for e in zone_errors(bare, 2))
    capped = Zone("PIENA", 1, 1, 1)
    for i in range(18):
        x, y = i % 8, i // 8
        kind = "combat"
        if i == 0:
            kind = "start"
        elif i == 1:
            kind = "key"
        elif i == 2:
            kind = "boss"
        capped.rooms[(x, y)] = Room(x, y, kind, 0, 0)
    assert not any("18" in e for e in zone_errors(capped, 0))
    capped.rooms[(2, 3)] = Room(2, 3, "combat", 0, 0)
    assert any("normali" in e for e in zone_errors(capped, 0))
    del capped.rooms[(2, 3)]
    extra = Room(4, 4, "secret", 0, 0)
    capped.rooms[(4, 4)] = extra
    assert not any("18" in e or "normali" in e for e in zone_errors(capped, 0))
    capped.rooms[(5, 5)] = Room(5, 5, "secret", 0, 0)
    assert any("nascosta" in e for e in zone_errors(capped, 0))
    del capped.rooms[(5, 5)]
    assert set_kind(capped, extra, "combat") is False
    assert extra.kind == "secret"
    del capped.rooms[(3, 0)]
    assert set_kind(capped, extra, "loot") is True
    assert extra.kind == "loot"
    import tempfile

    with tempfile.TemporaryDirectory() as tmp:
        save_paks(tmp, [pak])
        loaded = load_paks(tmp)
        assert loaded[0].title == "INCURSORE"
        assert loaded[0].zones[0].name == "HOLD 1"
        assert (Path(tmp) / "limap00.txt").is_file()
    assert "SPR_ENEMY_GRUNT_E_0" in ART
    assert len(ART["SPR_DROP_MEDKIT"]) == 16
    assert len(PALETTE) >= 32
    for kind, _label, _col, _mark, _val in ACTORS:
        sprite = ACTOR_SPRITE.get(kind, "TILE_FLOOR_PLATE")
        assert sprite in ART, "%s -> %s" % (kind, sprite)
        assert kind in ACTOR_HELP
    print("ok")


def _glyph(name, art):
    rows = tuple(art.strip("\n").split("\n"))
    for i, row in enumerate(rows):
        if len(row) != 16:
            raise ValueError("%s riga %d lunga %d: %s" % (name, i, len(row), row))
    if len(rows) != 16:
        raise ValueError("%s ha %d righe" % (name, len(rows)))
    return rows


TOOL_ICONS = {
    "undo": _glyph("undo", """
................
................
................
.......#........
......##........
.....###........
....####........
...#############
....####........
.....###........
......##........
.......#........
................
................
................
................
"""),
    "redo": _glyph("redo", """
................
................
................
........#.......
........##......
........###.....
........####....
#############...
........####....
........###.....
........##......
........#.......
................
................
................
................
"""),
    "folder": _glyph("folder", """
................
................
..######........
.##########.....
.#..........####
.#..............
.###############
.#..............
.#..............
.#..............
.#..............
.#..............
.#..............
.###############
................
................
"""),
    "stock": _glyph("stock", """
................
....########....
...#......##....
..########.#.a..
..#......#.#.a..
..#.####.#.#aaa.
..#......#.#.a..
..#.####.#...a..
..#......#......
..#.####.#......
..#......#......
..########......
................
................
................
................
"""),
    "file": _glyph("file", """
................
..########..a...
..#......#..a...
..#.####.#.aaa..
..#......#..a...
..#.####.#..a...
..#......#......
..#.####.#......
..#......#......
..########......
................
................
................
................
................
................
"""),
    "newmap": _glyph("newmap", """
................
..########......
..#......#..g...
..#.####.#.ggg..
..#......#..g...
..#.####.#......
..#......#......
..#.####.#......
..#......#......
..########......
................
................
................
................
................
................
"""),
    "delmap": _glyph("delmap", """
................
..########......
..#......#.r.r..
..#.####.#.rr...
..#......#..r...
..#.####.#.rr...
..#......#.r.r..
..#.####.#......
..#......#......
..########......
................
................
................
................
................
................
"""),
    "story": _glyph("story", """
................
...##########...
...#........#...
...#.####...#...
...#........#...
...#.####...#...
...#........#...
...#.####...#...
...#........#...
...#.####...#...
...#........#...
...##########...
................
................
................
................
"""),
    "save": _glyph("save", """
................
..gggggggggggg..
..g..........g..
..g..######..g..
..g..#....#..g..
..g..######..g..
..g..........g..
..g..........g..
..g..######..g..
..g..#....#..g..
..g..#....#..g..
..g..######..g..
..gggggggggggg..
................
................
................
"""),
    "newzone": _glyph("newzone", """
................
..############..
..#..........#..
..#....gg....#..
..#....gg....#..
..#..gggggg..#..
..#..gggggg..#..
..#....gg....#..
..#....gg....#..
..#..........#..
..############..
................
................
................
................
................
"""),
    "delzone": _glyph("delzone", """
................
..############..
..#..........#..
..#..rr..rr..#..
..#...rrrr...#..
..#....rr....#..
..#....rr....#..
..#...rrrr...#..
..#..rr..rr..#..
..#..........#..
..############..
................
................
................
................
................
"""),
    "up": _glyph("up", """
................
................
.......##.......
......####......
.....######.....
....########....
...##########...
.......##.......
.......##.......
.......##.......
.......##.......
.......##.......
.......##.......
................
................
................
"""),
    "down": _glyph("down", """
................
................
.......##.......
.......##.......
.......##.......
.......##.......
.......##.......
.......##.......
...##########...
....########....
.....######.....
......####......
.......##.......
................
................
................
"""),
}


def main():
    import tkinter as tk
    from tkinter import filedialog, messagebox, ttk

    class App:
        def __init__(self, root):
            self.root = root
            self.folder = MAPS
            self.paks = []
            self.pak_i = 0
            self.zones = []
            self.index = 0
            self.sel = None
            self.cell = 58
            self.ox = 18
            self.oy = 18
            self._silent = 0
            self._busy = False
            self._tmpl_img = {}
            self._err_text = None
            self.brush = "."
            self.room_photo = None
            self.undo_stack = []
            self.redo_stack = []
            self._pending = None
            self.tool = ("tile", ".")
            self.picked = None
            self.tile_sel = None
            self._drag = None
            self._filling_val = False
            self.room_open = False
            self.room_tile = ROOM_TILE
            self._status_text = ""
            self._tip_on = False
            self._images = {}
            root.title("Incursor — editor mappe")
            root.configure(bg="#12151c")
            root.minsize(1100, 760)
            root.geometry("1240x860")
            self._build()
            self.paks = load_paks(self.folder)
            self.pak_i = 0
            self._bind_pak()
            self._refresh_maps()
            self._refresh_list()
            self._status_loaded()

        def _init_styles(self):
            style = ttk.Style()
            style.configure(
                "Tool.TButton",
                background="#1d2430",
                foreground="#f4f1ea",
                bordercolor="#3a4558",
                lightcolor="#1d2430",
                darkcolor="#1d2430",
                padding=(8, 4),
                focuscolor="#1d2430",
            )
            style.map(
                "Tool.TButton",
                background=[("active", "#2a3548"), ("pressed", "#2a3548")],
                foreground=[("active", "#ffffff"), ("pressed", "#ffffff")],
            )
            style.configure(
                "Danger.TButton",
                background="#7a2430",
                foreground="#f4f1ea",
                bordercolor="#c45a68",
                lightcolor="#7a2430",
                darkcolor="#7a2430",
                padding=(10, 4),
                focuscolor="#7a2430",
            )
            style.map(
                "Danger.TButton",
                background=[("active", "#9a3040"), ("pressed", "#9a3040")],
                foreground=[("active", "#ffffff"), ("pressed", "#ffffff")],
            )
            style.configure(
                "DangerOn.TButton",
                background="#e23b4a",
                foreground="#1a0c10",
                bordercolor="#f4f1ea",
                lightcolor="#e23b4a",
                darkcolor="#e23b4a",
                padding=(10, 4),
                focuscolor="#e23b4a",
            )
            style.map(
                "DangerOn.TButton",
                background=[("active", "#ff5a68"), ("pressed", "#ff5a68")],
                foreground=[("active", "#1a0c10"), ("pressed", "#1a0c10")],
            )

        def _accel(self, chord):
            mac = sys.platform == "darwin"
            arrows = {"Up": "↑", "Down": "↓", "BackSpace": "⌫" if mac else "Backspace"}
            if chord.startswith("Shift-"):
                key = chord.split("-", 1)[1]
                key = arrows.get(key, key.upper())
                return ("⌘⇧" + key) if mac else ("Ctrl+Shift+" + key)
            key = arrows.get(chord, chord.upper())
            return ("⌘" + key) if mac else ("Ctrl+" + key)

        def _guard(self, fn, allow_typing=False):
            def run(event=None):
                if getattr(self, "_key_lock", False):
                    return "break"
                self._key_lock = True
                self.root.after(80, self._unlock_key)
                if self._typing() and not allow_typing:
                    return
                fn()
                return "break"
            return run

        def _unlock_key(self):
            self._key_lock = False

        def _bind_chord(self, chord, handler):
            mod = "Command" if sys.platform == "darwin" else "Control"
            if chord.startswith("Shift-"):
                rest = chord.split("-", 1)[1]
                seqs = ["<%s-Shift-%s>" % (mod, rest)]
                if len(rest) == 1:
                    seqs.append("<%s-%s>" % (mod, rest.upper()))
                    seqs.append("<%s-Shift-Key-%s>" % (mod, rest))
                    seqs.append("<%s-Shift-Key-%s>" % (mod, rest.upper()))
            elif len(chord) == 1:
                seqs = [
                    "<%s-%s>" % (mod, chord),
                    "<%s-Key-%s>" % (mod, chord),
                ]
            else:
                seqs = ["<%s-%s>" % (mod, chord)]
            for seq in dict.fromkeys(seqs):
                # bind, non bind_all: su macOS bind_all insieme al menu
                # puo' lasciare il puntatore preso e i clic non arrivano piu'.
                self.root.bind(seq, handler)

        def _make_icon(self, rows, bg):
            scale = 2
            colors = {
                ".": bg,
                "#": "#f4f1ea",
                "g": "#3dcc7a",
                "r": "#ff6b76",
                "a": "#7eb6ff",
            }
            img = tk.PhotoImage(width=16 * scale, height=16 * scale)
            lines = []
            for row in rows:
                parts = [" ".join((colors.get(ch, bg),) * scale) for ch in row]
                line = "{" + " ".join(parts) + "}"
                lines.extend((line,) * scale)
            img.put(" ".join(lines))
            return img

        def _icon_button(self, parent, icon, tip, command, bg):
            img = self._make_icon(TOOL_ICONS[icon], bg)
            hover = "#1a4030" if bg != "#1c2430" else "#2a3548"
            widget = tk.Label(
                parent,
                image=img,
                bg=bg,
                padx=4,
                pady=4,
                cursor="hand2",
                takefocus=1,
                highlightthickness=1,
                highlightbackground=bg,
                highlightcolor="#f4f1ea",
            )
            widget._img = img

            def enter(event):
                widget.configure(bg=hover)
                self._tip_show(tip, event.x_root, event.y_root)

            def leave(_event):
                widget.configure(bg=bg)
                self._tip_hide()

            def fire(_event=None):
                command()
                return "break"

            widget.bind("<Enter>", enter)
            widget.bind("<Leave>", leave)
            widget.bind("<Button-1>", fire)
            widget.bind("<Return>", fire)
            widget.bind("<space>", fire)
            return widget

        def _command_gap(self, parent):
            gap = tk.Frame(parent, width=14, height=8, bg="#12151c")
            gap.pack(side="left")
            gap.pack_propagate(False)

        def _fill_menu(self, menu, entries):
            for entry in entries:
                if entry is None:
                    menu.add_separator()
                    continue
                label, chord, fn, _icon, _bg, typing_ok = entry
                menu.add_command(label=label, command=fn, accelerator=self._accel(chord))
                self._bind_chord(chord, self._guard(fn, typing_ok))

        def _build_commands(self):
            up = lambda: self.move_zone(-1)
            down = lambda: self.move_zone(1)
            dark = "#1c2430"
            save_bg = "#10281c"
            archivio = [
                ("Apri cartella", "o", self.open_folder, "folder", dark, False),
                ("Importa di serie", "Shift-i", self.import_stock, "stock", dark, False),
                ("Importa file", "Shift-o", self.import_file, "file", dark, False),
                None,
                ("Nuova mappa", "n", self.add_pak, "newmap", dark, False),
                ("Elimina mappa", "Shift-BackSpace", self.delete_pak, "delmap", dark, False),
                ("Testo iniziale", "Shift-t", self.edit_story, "story", dark, False),
                None,
                ("Salva", "s", self.save, "save", save_bg, True),
            ]
            modifica = [
                ("Annulla", "z", self.undo, "undo", dark, False),
                ("Ripeti", "Shift-z", self.redo, "redo", dark, False),
            ]
            zona = [
                ("Nuova zona", "Shift-n", self.add_zone, "newzone", dark, False),
                ("Elimina zona", "BackSpace", self.delete_zone, "delzone", dark, False),
                ("Sposta su", "Up", up, "up", dark, False),
                ("Sposta giù", "Down", down, "down", dark, False),
            ]
            bar = tk.Frame(self.root, bg="#12151c")
            bar.pack(fill="x", padx=8, pady=6)
            label, chord, fn, icon, bg, _typing_ok = archivio[-1]
            self._icon_button(
                bar, icon, "%s    %s" % (label, self._accel(chord)), fn, bg
            ).pack(side="right", padx=(12, 0))
            groups = (
                [e for e in archivio if e is not None and e[0] != "Salva"],
                modifica,
                zona,
            )
            for index, group in enumerate(groups):
                if index:
                    self._command_gap(bar)
                for label, chord, fn, icon, bg, _typing_ok in group:
                    self._icon_button(
                        bar, icon, "%s    %s" % (label, self._accel(chord)), fn, bg
                    ).pack(side="left", padx=1)

            menus = tk.Menu(self.root)
            for title, entries in (
                ("Archivio", archivio),
                ("Modifica", modifica),
                ("Zona", zona),
            ):
                menu = tk.Menu(menus, tearoff=0)
                self._fill_menu(menu, entries)
                menus.add_cascade(label=title, menu=menu)
            self.root.config(menu=menus)

        def _build(self):
            self._init_styles()
            self._build_commands()

            body = tk.Frame(self.root, bg="#12151c")
            body.pack(fill="both", expand=True, padx=8, pady=4)

            left = tk.Frame(body, bg="#12151c")
            left.pack(side="left", fill="y")
            tk.Label(left, text="Mappe  limapXX", bg="#12151c", fg="#9aa4b5").pack(anchor="w")
            self.maps = tk.Listbox(
                left,
                width=22,
                height=6,
                bg="#1a2030",
                fg="#e8e6df",
                selectbackground="#2f6f6a",
                highlightthickness=0,
                activestyle="none",
            )
            self.maps.pack(fill="x")
            self.maps.bind("<<ListboxSelect>>", self.on_map)
            tk.Label(left, text="Zone", bg="#12151c", fg="#9aa4b5").pack(anchor="w", pady=(8, 0))
            self.list = tk.Listbox(
                left,
                width=22,
                height=28,
                bg="#1a2030",
                fg="#e8e6df",
                selectbackground="#2f6f6a",
                highlightthickness=0,
                activestyle="none",
            )
            self.list.pack(fill="y", expand=True)
            self.list.bind("<<ListboxSelect>>", self.on_list)

            self.stage = tk.Frame(body, bg="#12151c")
            self.stage.pack(side="left", fill="both", expand=True)

            self.map_view = tk.Frame(self.stage, bg="#12151c")
            self.map_view.pack(fill="both", expand=True)
            mid = tk.Frame(self.map_view, bg="#12151c")
            mid.pack(side="left", fill="both", expand=True, padx=8)
            tk.Label(
                mid,
                text="Griglia 8×8 — clic al centro: apri la stanza, clic sul bordo: porta",
                bg="#12151c",
                fg="#9aa4b5",
            ).pack(anchor="w")
            side = self.cell * 8 + self.ox * 2
            self.grid = tk.Canvas(
                mid, width=side, height=side, bg="#0c0e13", highlightthickness=0
            )
            self.grid.pack()
            self.grid.bind("<Button-1>", lambda e: self.on_grid(e) or "break")
            self.grid.bind("<B1-Motion>", lambda _e: "break")
            tk.Label(
                mid,
                text="porte:  gialla chiusa   rossa a chiave   verde aperta",
                bg="#12151c",
                fg="#9aa4b5",
            ).pack(anchor="w", pady=4)

            right = tk.Frame(self.map_view, bg="#12151c")
            right.pack(side="left", fill="y")
            lower = tk.Frame(right, bg="#12151c")
            lower.pack(fill="both", expand=True)
            self.prop_scroll = tk.Canvas(
                lower, bg="#12151c", highlightthickness=0, width=280, height=520
            )
            prop_bar = tk.Scrollbar(lower, orient="vertical", command=self.prop_scroll.yview)
            props = tk.Frame(self.prop_scroll, bg="#12151c")
            props.bind(
                "<Configure>",
                lambda _e: self.prop_scroll.configure(scrollregion=self.prop_scroll.bbox("all")),
            )
            self.prop_scroll.create_window((0, 0), window=props, anchor="nw", width=268)
            self.prop_scroll.configure(yscrollcommand=prop_bar.set)
            prop_bar.pack(side="right", fill="y")
            self.prop_scroll.pack(side="left", fill="both", expand=True)
            self.prop_scroll.bind("<Button-1>", lambda _e: "break")
            self.prop_scroll.bind("<B1-Motion>", lambda _e: "break")
            self.prop_scroll.bind("<MouseWheel>", self._scroll_props)
            props.bind("<MouseWheel>", self._scroll_props)

            self.map_title = tk.StringVar()
            self.name = tk.StringVar()
            self.seed = tk.StringVar()
            self.deck = tk.StringVar()
            self.area = tk.StringVar()
            for label, var in (
                ("Nome mappa", self.map_title),
                ("Nome zona (9 caratteri)", self.name),
                ("Seed", self.seed),
                ("Ponte", self.deck),
                ("Area", self.area),
            ):
                tk.Label(props, text=label, bg="#12151c", fg="#9aa4b5").pack(anchor="w")
                e = tk.Entry(
                    props, textvariable=var, bg="#1a2030", fg="#e8e6df", insertbackground="#e8e6df"
                )
                e.pack(fill="x", pady=(0, 6))
                e.bind("<FocusOut>", self._on_field)
                e.bind("<Return>", self._on_field)
                e.bind("<MouseWheel>", self._scroll_props)

            tk.Label(props, text="Tipo di stanza", bg="#12151c", fg="#9aa4b5").pack(anchor="w")
            self.kind = tk.StringVar(value="combat")
            for kind in KINDS:
                tk.Radiobutton(
                    props,
                    text=KIND_IT[kind],
                    variable=self.kind,
                    value=kind,
                    command=self.apply_kind,
                    bg="#12151c",
                    fg="#e8e6df",
                    selectcolor="#1a2030",
                    activebackground="#12151c",
                    activeforeground="#ffffff",
                ).pack(anchor="w")

            tk.Label(props, text="Parti da un disegno", bg="#12151c", fg="#9aa4b5").pack(anchor="w", pady=(8, 0))
            self.tmpl = tk.IntVar(value=0)
            grid_t = tk.Frame(props, bg="#12151c")
            grid_t.pack(anchor="w")
            for i, name in enumerate(TMPL_NAME):
                tk.Radiobutton(
                    grid_t,
                    text=name,
                    variable=self.tmpl,
                    value=i,
                    command=self.apply_tmpl,
                    bg="#12151c",
                    fg="#e8e6df",
                    selectcolor="#1a2030",
                    activebackground="#12151c",
                    activeforeground="#ffffff",
                ).grid(row=i // 2, column=i % 2, sticky="w")

            ttk.Button(
                props, text="Metti questo disegno", command=self.stamp_tmpl, style="Tool.TButton"
            ).pack(fill="x", pady=(6, 0))
            ttk.Button(
                props, text="Elimina stanza", command=self.delete_room, style="Tool.TButton"
            ).pack(fill="x", pady=(4, 4))
            self.err = tk.Text(
                right,
                width=32,
                height=4,
                bg="#12151c",
                fg="#e2b340",
                highlightthickness=0,
                wrap="word",
            )
            self.err.pack(fill="x")

            self.room_view = tk.Frame(self.stage, bg="#12151c")
            head = tk.Frame(self.room_view, bg="#12151c")
            head.pack(fill="x", pady=(0, 6))
            ttk.Button(
                head, text="Torna alla mappa", command=self.back_to_map, style="Tool.TButton"
            ).pack(side="left")
            self.room_caption = tk.StringVar(value="")
            tk.Label(
                head, textvariable=self.room_caption, bg="#12151c", fg="#e8e6df"
            ).pack(side="left", padx=12)
            work = tk.Frame(self.room_view, bg="#12151c")
            work.pack(fill="both", expand=True)
            self.preview = tk.Canvas(
                work,
                width=20 * ROOM_TILE,
                height=14 * ROOM_TILE,
                bg="#0c0e13",
                highlightthickness=0,
            )
            self.preview.pack(side="left", anchor="n")
            self.preview.bind("<Button-1>", lambda e: self.on_preview_down(e) or "break")
            self.preview.bind("<B1-Motion>", lambda e: self.on_preview_move(e) or "break")
            self.preview.bind("<ButtonRelease-1>", lambda e: self.on_preview_up(e) or "break")
            self.preview.bind("<Motion>", self.on_preview_hover)
            self.preview.bind("<Leave>", lambda _e: self._tip_hide())
            sidepal = tk.Frame(work, bg="#12151c")
            sidepal.pack(side="left", fill="y", padx=(10, 0))
            tk.Label(
                sidepal,
                text="Casella vuota: aggiunge quello scelto. Casella occupata: seleziona e trascina. Rimuovi: cancella.",
                bg="#12151c",
                fg="#9aa4b5",
                wraplength=220,
                justify="left",
            ).pack(anchor="w", pady=(0, 6))
            self.brush_name = tk.StringVar(value="Pavimento")
            tk.Label(
                sidepal, textvariable=self.brush_name, bg="#12151c", fg="#e8e6df"
            ).pack(anchor="w")
            self.remove_btn = ttk.Button(
                sidepal,
                text="Rimuovi  —  clicca l'elemento da cancellare",
                command=self.pick_remove,
                style="Danger.TButton",
            )
            self.remove_btn.pack(fill="x", pady=(0, 8))
            self._tip_bind(
                self.remove_btn,
                "Selezionalo, poi clicca un elemento nella stanza per cancellarlo.",
            )
            tk.Label(sidepal, text="Caselle", bg="#12151c", fg="#9aa4b5").pack(anchor="w", pady=(6, 2))
            pal = tk.Frame(sidepal, bg="#12151c")
            pal.pack(anchor="w")
            self.brush_buttons = {}
            for i, (ch, label) in enumerate(BRUSHES):
                b = self._sprite_button(
                    pal, TILE_SPRITE.get(ch, "TILE_FLOOR_PLATE"), TILE_HELP.get(ch, label),
                    lambda c=ch, name=label: self.pick_brush(c, name),
                    CRATE_FIXED_EDGE if ch == "C" else BARREL_EDGE.get(ch),
                )
                b.grid(row=i // 5, column=i % 5, padx=1, pady=1)
                self.brush_buttons[ch] = (b, label)
            tk.Label(sidepal, text="Elementi", bg="#12151c", fg="#9aa4b5").pack(anchor="w", pady=(8, 2))
            acts = tk.Frame(sidepal, bg="#12151c")
            acts.pack(anchor="w")
            self.actor_buttons = {}
            for i, (kind, label, _col, _mark, _val) in enumerate(ACTORS):
                sprite = ACTOR_SPRITE.get(kind, "TILE_FLOOR_PLATE")
                if sprite not in ART:
                    sprite = "TILE_FLOOR_PLATE"
                if kind == "button":
                    b = self._icon_swatch(
                        acts, self._button_icon(32), ACTOR_HELP.get(kind, label),
                        lambda k=kind, name=label: self.pick_actor(k, name),
                    )
                else:
                    b = self._sprite_button(
                        acts, sprite, ACTOR_HELP.get(kind, label),
                        lambda k=kind, name=label: self.pick_actor(k, name),
                        CRATE_PUSH_EDGE if kind == "crate" else None,
                    )
                b.grid(row=i // 5, column=i % 5, padx=1, pady=1)
                self.actor_buttons[kind] = (b, label)
            self.manual_var = tk.IntVar(value=0)
            tk.Checkbutton(
                sidepal,
                text="Solo questi, senza nemici a caso",
                variable=self.manual_var,
                command=self.toggle_manual,
                bg="#12151c",
                fg="#e8e6df",
                selectcolor="#1a2030",
                activebackground="#12151c",
                activeforeground="#ffffff",
            ).pack(anchor="w")
            valrow = tk.Frame(sidepal, bg="#12151c")
            valrow.pack(fill="x", pady=(6, 0))
            tk.Label(valrow, text="Valore", bg="#12151c", fg="#9aa4b5").pack(side="left")
            self.actor_val = tk.Spinbox(
                valrow, from_=0, to=99, width=4,
                bg="#1a2030", fg="#e8e6df", buttonbackground="#1d2430",
            )
            self.actor_val.pack(side="left", padx=6)
            self.actor_val.bind("<FocusOut>", self.apply_actor_val)
            self.actor_val.bind("<Return>", self.apply_actor_val)
            self.actor_val.configure(command=self.apply_actor_val)
            self.pick_brush(".", "pavimento")

            self.status = tk.Label(
                self.root, text="", bg="#12151c", fg="#9aa4b5", anchor="w"
            )
            self.status.pack(fill="x", padx=8, pady=4)
            self.root.bind("<Delete>", self._delete_key)
            self.root.bind("<BackSpace>", self._delete_key)

        def _scroll_props(self, event):
            self.prop_scroll.yview_scroll(-1 if event.delta > 0 else 1, "units")
            return "break"

        def _delete_key(self, event):
            if self._typing():
                return
            if self.room_open and self.picked is not None:
                self.remove_selected()
            return "break"

        def _bake(self, rows, scale):
            width = len(rows[0]) * scale
            height = len(rows) * scale
            img = tk.PhotoImage(width=width, height=height)
            lines = []
            for row in rows:
                parts = []
                for idx in row:
                    if idx <= 0 or idx >= len(PALETTE):
                        color = "#0c0e13"
                    else:
                        r, g, b = PALETTE[idx]
                        color = "#%02x%02x%02x" % (r, g, b)
                    parts.append(" ".join((color,) * scale))
                line = "{" + " ".join(parts) + "}"
                lines.extend((line,) * scale)
            img.put(" ".join(lines))
            return img

        def _photo(self, name, box, edge=None):
            rows = ART.get(name)
            if not rows:
                img = tk.PhotoImage(width=box, height=box)
                img.put("#4d5a6a", to=(0, 0, box, box))
                self._images[(name, box, edge)] = img
                return img
            native = len(rows)
            scale = max(1, box // native)
            key = (name, scale, edge)
            img = self._images.get(key)
            if img is None:
                img = self._bake(rows, scale)
                if edge:
                    img = self._with_edge(img, edge)
                self._images[key] = img
            return img

        def _with_edge(self, src, color):
            w = int(src.width())
            h = int(src.height())
            out = tk.PhotoImage(width=w, height=h)
            out.tk.call(out, "copy", src, "-to", 0, 0)
            t = 3 if w >= 24 else 2
            out.put(color, to=(0, 0, w, t))
            out.put(color, to=(0, h - t, w, h))
            out.put(color, to=(0, 0, t, h))
            out.put(color, to=(w - t, 0, w, h))
            return out

        def _button_icon(self, size):
            img = tk.PhotoImage(width=size, height=size)
            img.put("#242b38", to=(0, 0, size, size))
            m = max(2, size // 10)
            img.put("#141820", to=(m, m, size - m, size - m))
            inner = m + max(2, size // 12)
            img.put("#8a5a12", to=(inner, inner, size - inner, size - inner))
            cap = inner + max(1, size // 16)
            img.put("#e6c84a", to=(cap, cap, size - cap, size - cap))
            hi = cap + max(1, size // 10)
            img.put("#fff1a8", to=(hi, hi, hi + max(2, size // 8), hi + max(2, size // 8)))
            return img

        def _icon_swatch(self, parent, img, help_text, command):
            button = tk.Button(
                parent,
                image=img,
                command=command,
                bg="#0c0e13",
                relief="flat",
                padx=1,
                pady=1,
            )
            button._img = img
            self._tip_bind(button, help_text)
            return button

        def _sprite_button(self, parent, sprite, help_text, command, edge=None):
            img = self._photo(sprite, 32, edge)
            button = tk.Button(
                parent,
                image=img,
                command=command,
                bg="#0c0e13",
                relief="flat",
                padx=1,
                pady=1,
            )
            button._img = img
            self._tip_bind(button, help_text)
            return button

        def _tip_bind(self, widget, text):
            widget.bind("<Enter>", lambda e, tip=text: self._tip_show(tip, e.x_root, e.y_root))
            widget.bind("<Leave>", lambda _e: self._tip_hide())

        def _set_status(self, text):
            self._status_text = text
            self._tip_on = False
            if hasattr(self, "status"):
                self.status.configure(text=text)

        def _tip_show(self, text, _x=0, _y=0):
            # Testo in basso, non un riquadro sopra la griglia: quel riquadro
            # seguiva il mouse e ogni tanto si prendeva il clic.
            self._tip_on = True
            if hasattr(self, "status"):
                self.status.configure(text=text)

        def _tip_hide(self):
            if not self._tip_on:
                return
            self._tip_on = False
            if hasattr(self, "status"):
                self.status.configure(text=self._status_text)

        def back_to_map(self):
            self._tip_hide()
            self.room_open = False
            self.picked = None
            self.tile_sel = None
            self._drag = None
            self.room_view.pack_forget()
            self.map_view.pack(fill="both", expand=True)
            self.draw_grid()

        def open_room(self):
            if self.selected_room() is None:
                return
            self.room_open = True
            self.map_view.pack_forget()
            self.room_view.pack(fill="both", expand=True, padx=8)
            self.show_zone()

        def current(self):
            if 0 <= self.index < len(self.zones):
                return self.zones[self.index]
            return None

        def _status_loaded(self):
            if self.paks:
                self._set_status(
                    "%d mappe in %s — un file limapXX.txt e' tutta la campagna. Copialo in /GAMES/INCURSOR/ sulla SD."
                    % (len(self.paks), self.folder)
                )
            else:
                self._set_status(
                    "Nessun limapXX.txt. Importa la campagna di serie oppure crea una mappa. Cartella: %s"
                    % self.folder
                )

        def _quiet_item(self, box, index, label):
            if index < 0 or index >= box.size() or box.get(index) == label:
                return
            self._silent += 1
            try:
                keep = box.curselection()
                box.delete(index)
                box.insert(index, label)
                if keep:
                    box.selection_set(keep[0])
                    box.activate(keep[0])
            finally:
                self._silent -= 1

        def _refresh_list(self):
            self._silent += 1
            try:
                self.list.delete(0, "end")
                for i, zone in enumerate(self.zones):
                    self.list.insert("end", "%02d  %s" % (i + 1, zone.name))
                if self.zones:
                    self.index = min(self.index, len(self.zones) - 1)
                    self.list.selection_set(self.index)
                    self.list.activate(self.index)
            finally:
                self._silent -= 1
            self.show_zone()

        def on_list(self, _event):
            if self._silent or self._busy:
                return
            sel = self.list.curselection()
            if not sel or sel[0] == self.index:
                return
            self.apply_head()
            self.back_to_map()
            self.index = sel[0]
            self.sel = None
            self.show_zone()

        def show_zone(self):
            zone = self.current()
            if zone is None:
                self.picked = None
                self.name.set("")
                self.seed.set("")
                self.deck.set("")
                self.area.set("")
                self.draw_grid()
                self.draw_preview(None)
                self.show_errors()
                return
            self.name.set(zone.name)
            self.seed.set(str(zone.seed))
            self.deck.set(str(zone.deck))
            self.area.set(str(zone.area))
            room = zone.at(*self.sel) if self.sel else None
            if self.picked is not None and (room is None or self.picked not in room.actors):
                self.picked = None
            if room:
                self.kind.set(room.kind)
                self.tmpl.set(room.tmpl)
                self.manual_var.set(1 if room.manual else 0)
            else:
                self.manual_var.set(0)
            self.draw_grid()
            if self.room_open:
                room = zone.at(*self.sel) if self.sel else None
                if room:
                    exits = [
                        "%s %s" % (DOOR_MARK[d], DOOR_WORD[st])
                        for d, st in enumerate(room.doors)
                        if st in DOOR_WORD
                    ]
                    where = "uscite: " + " · ".join(exits) if exits else "nessuna uscita"
                    self.room_caption.set(
                        "%s  —  stanza %d,%d    %s" % (zone.name, room.x, room.y, where)
                    )
                self.draw_preview(room)
            self.show_errors()

        def _on_field(self, _event):
            self.apply_head()

        def apply_head(self):
            if self._busy:
                return
            self._busy = True
            try:
                self._apply_title()
                zone = self.current()
                if zone is None:
                    return
                zone.name = self.name.get().strip()[:9] or "ZONA"
                zone.seed = _num(self.seed.get().strip(), zone.seed, 0, 4294967295)
                zone.deck = _num(self.deck.get().strip(), zone.deck, 0, 255)
                zone.area = _num(self.area.get().strip(), zone.area, 0, 255)
                if self.name.get() != zone.name:
                    self.name.set(zone.name)
                if self.list.size() == len(self.zones):
                    self._quiet_item(self.list, self.index, "%02d  %s" % (self.index + 1, zone.name))
            finally:
                self._busy = False

        def _apply_title(self):
            if not self.paks:
                return
            title = self.map_title.get().strip()[:20] or "INCURSORE"
            pak = self.paks[self.pak_i]
            if pak.title != title:
                pak.title = title
            if self.map_title.get() != title:
                self.map_title.set(title)
            if self.maps.size() == len(self.paks):
                self._quiet_item(self.maps, self.pak_i, self._map_label(pak))

        def _map_label(self, pak):
            return "%02d  %s" % (pak.num, pak.title)

        def _bind_pak(self):
            if not self.paks:
                self.zones = []
                self.map_title.set("")
                return
            self.pak_i = min(self.pak_i, len(self.paks) - 1)
            pak = self.paks[self.pak_i]
            self.zones = pak.zones
            self.map_title.set(pak.title)

        def _refresh_maps(self):
            self._silent += 1
            try:
                self.maps.delete(0, "end")
                for pak in self.paks:
                    self.maps.insert("end", self._map_label(pak))
                if self.paks:
                    self.maps.selection_set(self.pak_i)
                    self.maps.activate(self.pak_i)
            finally:
                self._silent -= 1

        def on_map(self, _event):
            if self._silent or self._busy:
                return
            sel = self.maps.curselection()
            if not sel or sel[0] == self.pak_i:
                return
            self.apply_head()
            self.back_to_map()
            self.pak_i = sel[0]
            self.index = 0
            self.sel = None
            self._bind_pak()
            self._refresh_list()

        def add_pak(self):
            used = {pak.num for pak in self.paks}
            num = next((n for n in range(100) if n not in used), None)
            if num is None:
                self._set_status("Ci sono gia' 100 mappe")
                return
            self.apply_head()
            pak = Pak(num, "MAPPA %02d" % num)
            pak.zones = [blank_zone(1)]
            self.paks.append(pak)
            self.paks.sort(key=lambda item: item.num)
            self.pak_i = next(i for i, item in enumerate(self.paks) if item.num == num)
            self.index = 0
            self.sel = (2, 5)
            self._bind_pak()
            self._refresh_maps()
            self._refresh_list()

        def delete_pak(self):
            if not self.paks:
                return
            pak = self.paks[self.pak_i]
            if not messagebox.askyesno("Incursor", "Eliminare limap%02d?" % pak.num):
                return
            del self.paks[self.pak_i]
            self.pak_i = min(self.pak_i, max(0, len(self.paks) - 1))
            self.index = 0
            self.sel = None
            self._bind_pak()
            self._refresh_maps()
            self._refresh_list()

        def edit_story(self):
            if not self.paks:
                self.add_pak()
                if not self.paks:
                    return
            pak = self.paks[self.pak_i]
            win = tk.Toplevel(self.root)
            win.title("Testo iniziale — limap%02d" % pak.num)
            win.configure(bg="#12151c")
            win.geometry("760x520")
            tk.Label(
                win,
                text="Una riga per schermata, al massimo 35 caratteri. Riga vuota = spazio.",
                bg="#12151c",
                fg="#9aa4b5",
            ).pack(anchor="w", padx=8, pady=6)
            box = tk.Frame(win, bg="#12151c")
            box.pack(fill="both", expand=True, padx=8)
            it = tk.Text(box, width=40, height=22, bg="#1a2030", fg="#e8e6df", insertbackground="#e8e6df")
            en = tk.Text(box, width=40, height=22, bg="#1a2030", fg="#e8e6df", insertbackground="#e8e6df")
            tk.Label(box, text="Italiano", bg="#12151c", fg="#9aa4b5").grid(row=0, column=0, sticky="w")
            tk.Label(box, text="English", bg="#12151c", fg="#9aa4b5").grid(row=0, column=1, sticky="w")
            it.grid(row=1, column=0, padx=(0, 6))
            en.grid(row=1, column=1)
            it.insert("1.0", "\n".join(pak.story_it))
            en.insert("1.0", "\n".join(pak.story_en))

            def keep():
                def lines(widget):
                    raw = widget.get("1.0", "end").replace("\r\n", "\n").split("\n")
                    while raw and raw[-1] == "":
                        raw.pop()
                    return [line[:35] for line in raw]

                pak.story_it = lines(it)
                pak.story_en = lines(en)
                win.destroy()

            ttk.Button(win, text="Tieni", command=keep, style="Tool.TButton").pack(pady=8)

        def selected_room(self):
            zone = self.current()
            if zone is None or self.sel is None:
                return None
            return zone.at(*self.sel)

        def apply_kind(self):
            zone = self.current()
            room = self.selected_room()
            if zone is None or room is None:
                return
            self._begin([room])
            if not set_kind(zone, room, self.kind.get()):
                self._pending = None
                self.kind.set(room.kind)
                self._set_status(
                    "Con 18 stanze normali la nascosta resta nascosta. "
                    "Elimina una stanza normale, poi cambia il tipo."
                )
                return
            self._commit()
            self.draw_grid()
            self.show_errors()

        def apply_tmpl(self):
            room = self.selected_room()
            if room is None:
                return
            self._begin([room])
            room.tmpl = self.tmpl.get()
            self._commit()

        def stamp_tmpl(self):
            room = self.selected_room()
            if room is None:
                return
            self._begin([room])
            room.tmpl = self.tmpl.get()
            room.grid = grid_from_tmpl(room.tmpl)
            self._commit()
            self.draw_preview(room)

        def pick_brush(self, ch, name=None):
            self.tool = ("tile", ch)
            self.brush = ch
            for key, (button, label) in self.brush_buttons.items():
                button.configure(relief="sunken" if key == ch else "flat")
                if key == ch and name is None:
                    name = label
            for button, _label in self.actor_buttons.values():
                button.configure(relief="flat")
            self._remove_relief("flat")
            self.brush_name.set("Casella: " + (name or ch))
            if hasattr(self, "status"):
                self._set_status("Trascina sulle caselle vuote per dipingere.")

        def pick_actor(self, kind, name=None):
            self.tool = ("act", kind)
            row = ACTOR_BY[kind]
            if name is None:
                name = row[1]
            for button, _label in self.brush_buttons.values():
                button.configure(relief="flat")
            for key, (button, label) in self.actor_buttons.items():
                button.configure(relief="sunken" if key == kind else "flat")
                if key == kind and name is None:
                    name = label
            self._remove_relief("flat")
            self.brush_name.set("Da aggiungere: " + name)
            if kind in PICK_NAMES:
                self._set_val(row[4])
            self._set_status("Casella vuota: aggiunge " + name + ". Su un elemento: lo seleziona.")

        def pick_remove(self):
            self.tool = ("remove", None)
            for button, _label in self.brush_buttons.values():
                button.configure(relief="flat")
            for button, _label in self.actor_buttons.values():
                button.configure(relief="flat")
            self._remove_relief("sunken")
            self.brush_name.set("Rimuovi")
            self._set_status("Clicca un elemento per cancellarlo.")

        def _remove_relief(self, relief):
            style = "DangerOn.TButton" if relief == "sunken" else "Danger.TButton"
            self.remove_btn.configure(style=style)

        def _typing(self):
            widget = self.root.focus_get()
            if widget is None:
                return False
            return widget.winfo_class() in ("Entry", "Text", "Spinbox")

        def _dump(self, room):
            return (
                self.pak_i,
                self.index,
                room.x,
                room.y,
                True,
                tuple(room.grid),
                tuple((a["kind"], a["x"], a["y"], a["val"]) for a in room.actors),
                bool(room.manual),
                tuple(room.doors),
                room.kind,
                room.tmpl,
            )

        def _absent(self, pak_i, zone_i, x, y):
            return (pak_i, zone_i, x, y, False, (), (), False, (), "combat", 0)

        def _room_of(self, dump):
            pak_i, zone_i, x, y = dump[:4]
            if not (0 <= pak_i < len(self.paks)):
                return None
            zones = self.paks[pak_i].zones
            if not (0 <= zone_i < len(zones)):
                return None
            return zones[zone_i].at(x, y)

        def _current(self, dump):
            room = self._room_of(dump)
            if room is None:
                return self._absent(dump[0], dump[1], dump[2], dump[3])
            saved = (self.pak_i, self.index)
            self.pak_i, self.index = dump[0], dump[1]
            try:
                return self._dump(room)
            finally:
                self.pak_i, self.index = saved

        def _begin(self, rooms):
            if self._pending:
                self._commit()
            self._pending = [self._dump(room) for room in rooms if room is not None]

        def _commit(self):
            if not self._pending:
                return
            now = [self._current(dump) for dump in self._pending]
            if now != self._pending:
                self.undo_stack.append(self._pending)
                if len(self.undo_stack) > 80:
                    self.undo_stack.pop(0)
                self.redo_stack.clear()
            self._pending = None

        def _apply_dump(self, dump):
            pak_i, zone_i, x, y, exists, grid, actors, manual, doors, kind, tmpl = dump
            if not (0 <= pak_i < len(self.paks)):
                return
            zone = self.paks[pak_i].zones[zone_i]
            if not exists:
                zone.rooms.pop((x, y), None)
                return
            room = zone.at(x, y)
            if room is None:
                room = Room(x, y, kind, tmpl, 0, list(doors), list(grid))
                zone.rooms[(x, y)] = room
            room.grid = list(grid)
            room.actors = [
                {"kind": k, "x": ax, "y": ay, "val": v} for k, ax, ay, v in actors
            ]
            room.manual = manual
            room.doors = list(doors)
            room.kind = kind
            room.tmpl = tmpl

        def _show_dump(self, dump):
            self.pak_i = dump[0]
            self.index = dump[1]
            self.sel = (dump[2], dump[3]) if dump[4] else None
            self._bind_pak()
            self._refresh_maps()
            self._refresh_list()

        def undo(self, event=None):
            if self._typing():
                return
            if self._pending:
                self._commit()
            if not self.undo_stack:
                self._set_status("Niente da annullare")
                return "break"
            batch = self.undo_stack.pop()
            self.redo_stack.append([self._current(dump) for dump in batch])
            for dump in batch:
                self._apply_dump(dump)
            self._show_dump(batch[-1])
            return "break"

        def redo(self, event=None):
            if self._typing():
                return
            if not self.redo_stack:
                self._set_status("Niente da ripetere")
                return "break"
            batch = self.redo_stack.pop()
            self.undo_stack.append([self._current(dump) for dump in batch])
            for dump in batch:
                self._apply_dump(dump)
            self._show_dump(batch[-1])
            return "break"

        def _cell_at(self, event):
            x = int(event.x // ROOM_TILE)
            y = int(event.y // ROOM_TILE)
            if not (0 <= x < 20 and 0 <= y < 14):
                return None
            return x, y

        def _read_val(self, kind):
            default = ACTOR_BY[kind][4]
            try:
                val = int(self.actor_val.get())
            except ValueError:
                val = default
            if val < 0:
                val = 0
            if val > 99:
                val = 99
            return val

        def toggle_manual(self):
            room = self.selected_room()
            if room is None:
                return
            self._begin([room])
            room.manual = bool(self.manual_var.get())
            self._commit()
            self.show_errors()

        def _set_val(self, val):
            self._filling_val = True
            try:
                self.actor_val.delete(0, "end")
                self.actor_val.insert(0, str(val))
            finally:
                self._filling_val = False

        def _actor_at(self, room, x, y):
            hatch = None
            other = None
            for actor in room.actors:
                if actor["x"] == x and actor["y"] == y:
                    if actor["kind"] == "hatch":
                        hatch = actor
                    else:
                        other = actor
            return other or hatch

        def _select_actor(self, actor):
            self.picked = actor
            room = self.selected_room()
            if actor is None:
                if room:
                    self.draw_actors(room)
                return
            name = ACTOR_BY.get(actor["kind"], ("?", "elemento"))[1]
            self.brush_name.set("Selezionato: " + name + " — trascina per spostarlo")
            if actor["kind"] in PICK_NAMES:
                self._set_val(actor["val"])
            if room:
                self.draw_actors(room)

        def apply_actor_val(self, _event=None):
            if self._filling_val:
                return
            room = self.selected_room()
            if room is None or self.picked not in room.actors:
                return
            if self.picked["kind"] not in PICK_NAMES:
                return
            val = self._read_val(self.picked["kind"])
            if self.picked["val"] == val:
                return
            self._begin([room])
            self.picked["val"] = val
            self._commit()

        def _actor_under(self, event, room):
            cell = self._cell_at(event)
            if cell is not None:
                found = self._actor_at(room, cell[0], cell[1])
                if found is not None:
                    return found
            for item in self.preview.find_overlapping(event.x, event.y, event.x, event.y):
                actor = getattr(self, "_hit", {}).get(item)
                if actor is not None and actor in room.actors:
                    return actor
            return None

        def _occupied(self, room, x, y):
            actor = self._actor_at(room, x, y)
            if actor is not None:
                return "actor", actor
            if room.grid[y][x] != ".":
                return "tile", room.grid[y][x]
            return "empty", None

        def _mark_selection(self):
            p = self.preview
            p.delete("sel")
            if not self.tile_sel:
                return
            x, y = self.tile_sel
            tile = self.room_tile
            p.create_rectangle(
                x * tile + 1, y * tile + 1, (x + 1) * tile - 1, (y + 1) * tile - 1,
                outline="#ffffff", width=2, tags="sel",
            )

        def _set_tile(self, room, x, y, ch):
            row = list(room.grid[y])
            row[x] = ch
            room.grid[y] = "".join(row)
            self._stamp_cell(x, y, ch)
            self._stamp_exit_cell(room, x, y)

        def _erase_cell(self, room, x, y, kind):
            if kind == "actor":
                self.picked = self._actor_at(room, x, y)
                self.remove_selected()
                return
            if kind != "tile":
                return
            self._begin([room])
            self._set_tile(room, x, y, ".")
            self.tile_sel = None
            self._commit()
            self._mark_selection()

        def on_preview_down(self, event):
            room = self.selected_room()
            cell = self._cell_at(event) if room else None
            if cell is None:
                return
            x, y = cell
            actor = self._actor_under(event, room)
            self._press_xy = (event.x, event.y)
            self._drag_ready = False
            if actor is not None:
                if self.tool[0] == "remove":
                    self.picked = actor
                    self.remove_selected()
                    return
                if self.tool[0] == "act" and cell_free_for(room, self.tool[1], x, y):
                    self._begin([room])
                    self.place_actor(x, y)
                    self._commit()
                    return
                self.tile_sel = None
                self._drag = "move"
                self._begin([room])
                self._select_actor(actor)
                self._set_status("Selezionato. Trascina per spostarlo.")
                return
            kind, _obj = self._occupied(room, x, y)
            if self.tool[0] == "remove":
                self._erase_cell(room, x, y, kind)
                return
            if kind == "tile":
                self.picked = None
                self.tile_sel = (x, y)
                self._drag = "movetile"
                self._begin([room])
                self.draw_actors(room)
                self._set_status("Selezionato. Trascina per spostarlo.")
                return
            self.picked = None
            self.tile_sel = None
            self._mark_selection()
            if self.tool[0] == "act":
                self._begin([room])
                self.place_actor(x, y)
                self._commit()
                return
            if self.tool[0] == "tile":
                self._drag = "paint"
                self._begin([room])
                self.paint_at(event)

        def on_preview_move(self, event):
            if self._drag in ("move", "movetile") and not self._drag_ready:
                x0, y0 = self._press_xy
                if abs(event.x - x0) + abs(event.y - y0) < 6:
                    return
                self._drag_ready = True
            if self._drag == "move":
                self.move_picked(event)
            elif self._drag == "movetile":
                self.move_tile(event)
            elif self._drag == "paint":
                self.paint_at(event)

        def move_tile(self, event):
            room = self.selected_room()
            cell = self._cell_at(event) if room and self.tile_sel else None
            if cell is None:
                return
            x, y = cell
            sx, sy = self.tile_sel
            if (x, y) == (sx, sy):
                return
            ch = room.grid[sy][sx]
            actors = [a for a in room.actors if a["x"] == x and a["y"] == y]
            hatch_only = bool(actors) and all(a["kind"] == "hatch" for a in actors)
            if self._occupied(room, x, y)[0] != "empty" and not (ch in BARREL_CHARS and hatch_only):
                return
            self._set_tile(room, sx, sy, ".")
            self._set_tile(room, x, y, ch)
            self.tile_sel = (x, y)
            self.draw_actors(room)

        def on_preview_up(self, _event):
            if self._drag in ("move", "movetile", "paint"):
                self._commit()
            self._drag = None

        def move_picked(self, event):
            room = self.selected_room()
            cell = self._cell_at(event) if room else None
            if cell is None or self.picked not in room.actors:
                return
            x, y = cell
            if (x, y) == (self.picked["x"], self.picked["y"]):
                return
            if not cell_free_for(room, self.picked["kind"], x, y, self.picked):
                return
            self.picked["x"] = x
            self.picked["y"] = y
            self.draw_actors(room)

        def paint_at(self, event):
            room = self.selected_room()
            if room is None or self.room_photo is None or self.tool[0] != "tile":
                return
            cell = self._cell_at(event)
            if cell is None:
                return
            x, y = cell
            actors = [a for a in room.actors if a["x"] == x and a["y"] == y]
            hatch_only = bool(actors) and all(a["kind"] == "hatch" for a in actors)
            if self._occupied(room, x, y)[0] != "empty" and not (
                self.brush in BARREL_CHARS and hatch_only
            ):
                return
            if room.grid[y][x] == self.brush:
                return
            self._set_tile(room, x, y, self.brush)

        def _stamp_cell(self, x, y, ch):
            tile = self.room_tile
            edge = CRATE_FIXED_EDGE if ch == "C" else BARREL_EDGE.get(ch)
            src = self._photo(TILE_SPRITE.get(ch, "TILE_FLOOR_PLATE"), tile, edge)
            x0 = x * tile
            y0 = y * tile
            self.room_photo.tk.call(
                self.room_photo, "copy", src, "-to", x0, y0, x0 + tile, y0 + tile
            )

        def on_preview_hover(self, event):
            if self._drag:
                self._tip_hide()
                return
            room = self.selected_room()
            cell = self._cell_at(event) if room else None
            if cell is None:
                self._tip_hide()
                return
            x, y = cell
            actor = self._actor_at(room, x, y)
            door = self._exit_at(x, y)
            if actor is not None:
                text = ACTOR_HELP.get(actor["kind"], actor["kind"])
                if actor["kind"] != "hatch" and any(
                    a["kind"] == "hatch" and a["x"] == x and a["y"] == y for a in room.actors
                ):
                    text += " Copre un passaggio segreto."
            elif door is not None and room.doors[door] in DOOR_WORD:
                text = "Uscita %s, %s" % (DOOR_SIDE[door], DOOR_WORD[room.doors[door]])
            else:
                text = TILE_HELP.get(room.grid[y][x], "")
            if text:
                self._tip_show(text, event.x_root, event.y_root)
            else:
                self._tip_hide()

        def place_actor(self, x, y):
            room = self.selected_room()
            if room is None:
                return
            kind = self.tool[1]
            if not cell_free_for(room, kind, x, y):
                if room.grid[y][x] != ".":
                    self.tile_sel = (x, y)
                    self.picked = None
                    self.draw_actors(room)
                    self._set_status("Qui c'è già un elemento. Trascinalo per spostarlo.")
                else:
                    self._set_status("Qui c'è già un elemento.")
                return
            limit = actor_limit(room, kind)
            if limit:
                self._set_status(limit)
                return
            actor = {"kind": kind, "x": x, "y": y, "val": self._read_val(kind)}
            room.actors.append(actor)
            room.manual = True
            self.manual_var.set(1)
            self._select_actor(actor)
            self.show_errors()
            self._set_status("Aggiunto %s. Trascinalo per spostarlo." % ACTOR_BY[kind][1])

        def remove_selected(self):
            room = self.selected_room()
            if room is None or self.picked not in room.actors:
                self._set_status("Prima clicca un elemento nella stanza.")
                return
            self._begin([room])
            room.actors.remove(self.picked)
            self.picked = None
            self._commit()
            self.draw_actors(room)
            self.show_errors()
            self.brush_name.set("Nessun elemento selezionato")

        def on_grid(self, event):
            zone = self.current()
            if zone is None:
                return
            gx = int((event.x - self.ox) // self.cell)
            gy = int((event.y - self.oy) // self.cell)
            if not (0 <= gx < 8 and 0 <= gy < 8):
                return
            lx = event.x - self.ox - gx * self.cell
            ly = event.y - self.oy - gy * self.cell
            edge = self._edge(lx, ly)
            room = zone.at(gx, gy)
            if room and edge >= 0:
                other = zone.at(gx + DX[edge], gy + DY[edge])
                self._begin([room] + ([other] if other else []))
                nxt = DOOR_CYCLE[(DOOR_CYCLE.index(room.doors[edge]) + 1) % 4]
                set_door(zone, room, edge, nxt)
                self._commit()
                self.sel = (gx, gy)
                self.show_zone()
                return
            if room is None:
                normal = normal_count(zone)
                hidden = secret_count(zone)
                if normal >= 18 and hidden:
                    self._set_status(
                        "Zona piena: 18 stanze normali + 1 nascosta. "
                        "Elimina una stanza, poi clicca una casella vuota."
                    )
                    messagebox.showinfo(
                        "Zona piena",
                        "Questa zona ha già 18 stanze normali + 1 nascosta, il massimo.\n\n"
                        "Clicca il centro di una stanza che puoi togliere, "
                        "premi Elimina stanza, poi clicca il centro di una casella vuota.",
                    )
                    return
                kind = "secret" if normal >= 18 else "combat"
                new = Room(gx, gy, kind, 0, 0)
                zone.rooms[(gx, gy)] = new
                undo = []
                if kind == "secret":
                    for d in range(4):
                        other = zone.at(gx + DX[d], gy + DY[d])
                        if other:
                            undo.append(self._dump(other))
                    set_kind(zone, new, "secret")
                    self._set_status(
                        "Stanza nascosta aggiunta: è lo spazio oltre le 18 stanze normali."
                    )
                else:
                    for d in range(4):
                        other = zone.at(gx + DX[d], gy + DY[d])
                        if other and other.doors[OPP[d]] != ".":
                            new.doors[d] = other.doors[OPP[d]]
                undo.append(self._absent(self.pak_i, self.index, gx, gy))
                self.undo_stack.append(undo)
                self.redo_stack.clear()
            self.sel = (gx, gy)
            self.open_room()

        def _edge(self, lx, ly):
            m = 14
            c = self.cell
            if ly < m and m <= lx <= c - m:
                return 0
            if lx > c - m and m <= ly <= c - m:
                return 1
            if ly > c - m and m <= lx <= c - m:
                return 2
            if lx < m and m <= ly <= c - m:
                return 3
            return -1

        def delete_room(self):
            zone = self.current()
            room = self.selected_room()
            if zone is None or room is None:
                return
            linked = [room]
            for d in range(4):
                other = zone.at(room.x + DX[d], room.y + DY[d])
                if other:
                    linked.append(other)
            self._begin(linked)
            for d in range(4):
                set_door(zone, room, d, ".")
            del zone.rooms[(room.x, room.y)]
            self._commit()
            self.sel = None
            if self.room_open:
                self.back_to_map()
            self.show_zone()

        def draw_grid(self):
            c = self.grid
            c.delete("all")
            zone = self.current()
            cell = self.cell
            for y in range(8):
                for x in range(8):
                    x0 = self.ox + x * cell
                    y0 = self.oy + y * cell
                    room = zone.at(x, y) if zone else None
                    fill = KIND_COLOR[room.kind] if room else "#161b24"
                    outline = "#f4f1ea" if self.sel == (x, y) else "#2a3140"
                    c.create_rectangle(
                        x0 + 3, y0 + 3, x0 + cell - 3, y0 + cell - 3,
                        fill=fill, outline=outline, width=2 if self.sel == (x, y) else 1,
                    )
                    if not room:
                        continue
                    c.create_text(
                        x0 + cell / 2,
                        y0 + cell / 2 - 6,
                        text=KIND_MARK.get(room.kind, room.kind[:1].upper()),
                        fill="#f4f1ea",
                        font=("Helvetica", 13, "bold"),
                    )
                    c.create_text(
                        x0 + cell / 2,
                        y0 + cell / 2 + 12,
                        text="t%d" % room.tmpl,
                        fill="#c5d0dc",
                        font=("Helvetica", 9),
                    )
                    self._draw_doors(c, x0, y0, room)

        def _draw_doors(self, c, x0, y0, room):
            cell = self.cell
            spans = (
                (x0 + 16, y0 + 3, x0 + cell - 16, y0 + 8),
                (x0 + cell - 8, y0 + 16, x0 + cell - 3, y0 + cell - 16),
                (x0 + 16, y0 + cell - 8, x0 + cell - 16, y0 + cell - 3),
                (x0 + 3, y0 + 16, x0 + 8, y0 + cell - 16),
            )
            for d, box in enumerate(spans):
                col = DOOR_COLOR[room.doors[d]]
                if col:
                    c.create_rectangle(*box, fill=col, outline=col)

        def draw_preview(self, room):
            p = self.preview
            p.delete("all")
            if room is None:
                return
            tile = self.room_tile
            if self.room_photo is None:
                self.room_photo = tk.PhotoImage(width=20 * tile, height=14 * tile)
            for y, row in enumerate(room.grid):
                for x, ch in enumerate(row):
                    self._stamp_cell(x, y, ch)
            self._stamp_exits(room)
            p.create_image(0, 0, anchor="nw", image=self.room_photo)
            self.draw_actors(room)
            self._draw_exit_marks(room)

        def _exit_at(self, x, y):
            for d, cells in enumerate(DOOR_CELLS):
                if (x, y) in cells:
                    return d
            return None

        def _stamp_exit_cell(self, room, x, y):
            d = self._exit_at(x, y)
            if d is None or self.room_photo is None:
                return
            sprite = DOOR_SPRITE.get(room.doors[d])
            if sprite:
                self._stamp_sprite(x, y, sprite)

        def _stamp_exits(self, room):
            for d, cells in enumerate(DOOR_CELLS):
                sprite = DOOR_SPRITE.get(room.doors[d])
                if not sprite:
                    continue
                for x, y in cells:
                    self._stamp_sprite(x, y, sprite)

        def _stamp_sprite(self, x, y, name):
            tile = self.room_tile
            src = self._photo(name, tile)
            x0 = x * tile
            y0 = y * tile
            self.room_photo.tk.call(
                self.room_photo, "copy", src, "-to", x0, y0, x0 + tile, y0 + tile
            )

        def _draw_exit_marks(self, room):
            p = self.preview
            p.delete("exit")
            tile = self.room_tile
            for d, cells in enumerate(DOOR_CELLS):
                st = room.doors[d]
                col = DOOR_COLOR.get(st, "")
                if not col:
                    continue
                xs = [c[0] for c in cells]
                ys = [c[1] for c in cells]
                x0 = min(xs) * tile + 1
                y0 = min(ys) * tile + 1
                x1 = (max(xs) + 1) * tile - 1
                y1 = (max(ys) + 1) * tile - 1
                p.create_rectangle(x0, y0, x1, y1, outline=col, width=3, tags="exit")
                p.create_text(
                    (x0 + x1) / 2,
                    (y0 + y1) / 2,
                    text=DOOR_MARK[d],
                    fill="#f4f1ea",
                    font=("Helvetica", 16, "bold"),
                    tags="exit",
                )

        def draw_actors(self, room):
            p = self.preview
            p.delete("act")
            if room is None:
                return
            tile = self.room_tile
            self._hit = {}
            self._actor_refs = []
            ordered = sorted(room.actors, key=lambda a: a["kind"] == "hatch")
            for actor in ordered:
                x0 = actor["x"] * tile
                y0 = actor["y"] * tile
                if actor["kind"] == "hatch":
                    covered = hatch_covered(room, actor)
                    if covered:
                        item = p.create_polygon(
                            x0 + 2, y0 + 2, x0 + 12, y0 + 2, x0 + 2, y0 + 12,
                            fill="#7a4dff", outline="#ffffff", tags="act",
                        )
                    else:
                        item = p.create_rectangle(
                            x0 + 6, y0 + 6, x0 + tile - 6, y0 + tile - 6,
                            fill="#2a1848", outline="#c9b6ff", width=3, tags="act",
                        )
                elif actor["kind"] == "button":
                    item = p.create_rectangle(
                        x0 + 4, y0 + 4, x0 + tile - 4, y0 + tile - 4,
                        fill="#141820", outline="#141820", tags="act",
                    )
                    p.create_oval(
                        x0 + 8, y0 + 8, x0 + tile - 8, y0 + tile - 8,
                        fill="#e6c84a", outline="#8a5a12", width=3, tags="act",
                    )
                    p.create_oval(
                        x0 + 12, y0 + 12, x0 + 18, y0 + 18,
                        fill="#fff1a8", outline="#fff1a8", tags="act",
                    )
                elif actor["kind"] in PASSAGE_KINDS:
                    col = "#3ddc97" if actor["kind"] == "gate" else "#4aa3ff"
                    item = p.create_rectangle(
                        x0 + 4, y0 + 4, x0 + tile - 4, y0 + tile - 4,
                        outline=col, width=3, tags="act",
                    )
                    p.create_line(x0 + 8, y0 + 10, x0 + tile - 8, y0 + 10, fill=col, width=2, tags="act")
                    p.create_line(x0 + 8, y0 + tile - 10, x0 + tile - 8, y0 + tile - 10, fill=col, width=2, tags="act")
                else:
                    edge = CRATE_PUSH_EDGE if actor["kind"] == "crate" else None
                    sprite = ACTOR_SPRITE.get(actor["kind"], "TILE_FLOOR_PLATE")
                    if sprite not in ART:
                        sprite = "TILE_FLOOR_PLATE"
                    img = self._photo(sprite, tile, edge)
                    self._actor_refs.append(img)
                    item = p.create_image(
                        actor["x"] * tile + tile // 2,
                        actor["y"] * tile + tile // 2,
                        image=img,
                        tags="act",
                    )
                self._hit[item] = actor
                if actor is self.picked:
                    p.create_rectangle(
                        actor["x"] * tile + 1,
                        actor["y"] * tile + 1,
                        (actor["x"] + 1) * tile - 1,
                        (actor["y"] + 1) * tile - 1,
                        outline="#ffffff",
                        width=2,
                        tags="act",
                    )
            self._mark_selection()
            if room is not None:
                self._draw_exit_marks(room)

        def show_errors(self):
            lines = []
            if len(self.zones) > 64:
                lines.append("Al massimo 64 zone")
            for i, zone in enumerate(self.zones):
                lines.extend(zone_errors(zone, i))
            text = "\n".join(lines) if lines else "Mappa valida."
            if text == self._err_text:
                return
            self._err_text = text
            self.err.configure(state="normal")
            self.err.delete("1.0", "end")
            self.err.insert("1.0", text)
            self.err.configure(state="disabled")

        def open_folder(self):
            path = filedialog.askdirectory(initialdir=str(self.folder))
            if not path:
                return
            self.folder = Path(path)
            self.paks = load_paks(self.folder)
            self.pak_i = 0
            self.index = 0
            self.sel = None
            self._bind_pak()
            self._refresh_maps()
            self._refresh_list()
            self._status_loaded()

        def import_stock(self):
            if not STOCK.is_file():
                messagebox.showerror("Incursor", "Non trovo %s" % STOCK)
                return
            if not self.paks:
                self.add_pak()
            pak = parse_limap(STOCK.read_text(encoding="utf-8"))
            self._replace(pak.zones)
            self._set_status("Livelli di serie nella mappa aperta. Il testo iniziale resta quello della mappa.")

        def import_file(self):
            path = filedialog.askopenfilename(
                initialdir=str(self.folder),
                filetypes=[("Mappe Incursor", "*.txt"), ("Tutti", "*.*")],
            )
            if not path:
                return
            if not self.paks:
                self.add_pak()
            pak = parse_limap(Path(path).read_text(encoding="utf-8"))
            self.paks[self.pak_i].title = pak.title
            self.paks[self.pak_i].story_it = pak.story_it
            self.paks[self.pak_i].story_en = pak.story_en
            self._replace(pak.zones)
            self._bind_pak()
            self._refresh_maps()

        def _replace(self, zones):
            self.apply_head()
            if not zones:
                messagebox.showerror("Incursor", "Nel file non c'e' nessuna zona.")
                return
            if not self.paks:
                self.add_pak()
            self.paks[self.pak_i].zones = zones[:64]
            self.zones = self.paks[self.pak_i].zones
            self.index = 0
            self.sel = None
            self._refresh_list()

        def save(self):
            self.apply_head()
            if not self.paks:
                messagebox.showerror("Incursor", "Non c'e' nessuna mappa da salvare.")
                return
            try:
                save_paks(self.folder, self.paks)
            except OSError as exc:
                messagebox.showerror("Incursor", str(exc))
                return
            self._set_status(
                "Scritte %d mappe in %s — rilancia ./play lippus_incursor, oppure copia i file sulla SD"
                % (len(self.paks), self.folder)
            )
            self.show_errors()

        def add_zone(self):
            if len(self.zones) >= 64:
                self._set_status("Al massimo 64 zone")
                return
            self.apply_head()
            self.zones.append(blank_zone(len(self.zones) + 1))
            self.index = len(self.zones) - 1
            self.sel = (2, 5)
            self._refresh_list()

        def delete_zone(self):
            if not self.zones:
                return
            if not messagebox.askyesno("Incursor", "Eliminare questa zona?"):
                return
            del self.zones[self.index]
            self.index = min(self.index, max(0, len(self.zones) - 1))
            self.sel = None
            self._refresh_list()

        def move_zone(self, delta):
            j = self.index + delta
            if not (0 <= self.index < len(self.zones) and 0 <= j < len(self.zones)):
                return
            self.apply_head()
            self.zones[self.index], self.zones[j] = self.zones[j], self.zones[self.index]
            self.index = j
            self._refresh_list()

    root = tk.Tk()
    style = ttk.Style()
    try:
        style.theme_use("clam")
    except tk.TclError:
        pass
    App(root)
    root.mainloop()


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "--selftest":
        selftest()
    else:
        main()
