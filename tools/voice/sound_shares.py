"""How many of the world's languages have each sound: the shares of src/core/rolls/tongue/SoundShares.cpp.
  python -I tools/voice/sound_shares.py values.csv shares.txt
values.csv: the cldf folder of github.com/cldf-datasets/phoible (PHOIBLE 2.0, Moran and McCloy, 2019, CC BY-SA 3.0).
"""
import collections
import csv
import sys
import unicodedata

SOUNDS = "m n \u014b \u0272 p b t d k \u0261 \u0294 s \u0283 f v z x h l r \u027e j w \u0292 \u0263 t\u0320\u0283 d\u0320\u0292 i u a e o \u025b \u0254 \u0259 \u0268 y \u00f8 \u0153 \u00e3 \u00f5 \u1ebd \u0129 \u0169"
DENTAL = "\u032a"  # the same sound here, a little further to the front

csv.field_size_limit(10 ** 7)
inventories = collections.defaultdict(set)
with open(sys.argv[1], encoding="utf8", newline="") as file:
    for row in csv.DictReader(file):
        inventories[row["Inventory_ID"]].add(unicodedata.normalize("NFD", row["Value"].replace(DENTAL, "")))
count = collections.Counter(sound for inventory in inventories.values() for sound in inventory)
with open(sys.argv[2], "w", encoding="utf8") as out:
    print(len(inventories), "inventories", file=out)
    for sound in SOUNDS.split():
        print(sound, round(count[unicodedata.normalize("NFD", sound)] / len(inventories), 3), file=out)
