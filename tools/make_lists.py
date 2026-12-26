#!/usr/bin/env python3
"""Writes core/lists.h: the people, animals, horses, wagons, items, places and lines the menu offers.

Usage: make_lists.py <Rampagio's src/data> [--pictures inventory_items.md]

The names come from the lists of Evasion3356/Rampagio (MIT), made readable here. --pictures is that
page of femga/rdr3_discoveries: which items have a picture. Runs on macOS, for /usr/share/dict.
"""
import argparse
import functools
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent
DICTS = ["items", "animals", "fish", "horses"]  # in the order of core/menu.h's enum from D_ITEMS on

# words the game runs together that no dictionary has
MORE = """rob pig cop kid guy boat boats train trains camp ranch gun guns bounty hunter hunters outlaw outlaws lawman lawmen
deputy sheriff posse braithwaite braithwaites cornwall bronte dutch micah hosea arthur sadie charles javier lenny uncle
trelawney karen abigail kieran strauss swanson molly tilly pearson orleans saint denis valentine rhodes strawberry
blackwater annesburg tumbleweed armadillo guarma beecher beechers van horn wapiti pronghorn odriscoll odriscolls driscolls
lemoyne raiders murfree brood skinner skinners laramie langton langston boys goons banditos duster dusters mountain men
swamp ex confeds inbred grays gray ms mr mrs dr st louis dino suffragette gunslinger gunslingers photographer
pinkerton pinkertons nbx nun priest vampire hobo hobos moonshiner moonshiners ferry barkeep bartender undertaker
crackpot robot balloon operator fence stagecoach coach wagon supply army canoe canoes rowboat caboose handcar
abe acrobat adam agnes dowd albert cakes esquire mason anders helgerson angus geddes ansel atherton antony foreman foremen
archer fordham archibald jameson archie down beau penelope catherine tavish leigh lyndon algernon wasp marko dragic edith
thomas downes jack marston john bill williamson reverend orville leopold herr susan grimshaw mary beth gaskill josiah
leviticus cleet joe eagle flies rains fall colm milton andrew ross leon jamie gillis linton isaac eliza hamish sinclair
charlotte balfour obediah hinton mickey emerald black belle jim boy calloway flaco hernandez billy midnight levin
aberdeen farmer sister husband angry art appraiser asb ashton band bassist drummer pianist singer baptiste bartholomew
bathing ladies beaten up captain biv driver blw witness butler maid servant brenda crawley brother dorkins brynn tildon
bubba cabaret mc cancan monroe cave hermit chain prisoner prisoners clive cousin creole doctor crack city lawyer
crawdad willies croft daniels decide dewberry domino player doctors opinion drunk duncan evelyn miller exconfed explorer
famous femme fatale filles fence fisher frog fussar garbage gloria grizzled jon guidomartelli guido martelli hamlet
hillbilly hobart holger old mice jb cripps joe butler jules lafontaine karens lemuel fike marybeth martha mickeys
mildred mixer mountaineer mp mudbig nico priest paytah perez performer pinkster poorjoe princess isabeau professor bell
rabbi ramon cortez river sean scottish seamus sherriff shot thief sidney slave catcher soothsayer sunworshipper
sun worshipper swan sword dancer theo tom dickens town crier treasure valen val vht wilson woman wrobel uni bandits thug
thugs nite gatling harlow redharlow strawberries watson townfolk guatown lowersdtownfolk store genstore catfish redfooted shepherd street
crashed wagons driver drivers berries springfield grocery kerosene embers whitefish goldbar bluegill pickerel armor armored crackpot muskie moonshine beer
folk native duel duels gen story players corpse corpses victim victims cholera arm arms armcholera""".split()
NAMES = {"cs_mp": "", "odriscoll": "O'Driscoll"}


@functools.lru_cache
def dictionary() -> dict[str, float]:
    words = {w.lower(): 2.2 for w in Path("/usr/share/dict/web2").read_text().split() if len(w) > 3}
    words |= {w.lower(): 2.0 for w in Path("/usr/share/dict/propernames").read_text().split() if len(w) > 2}
    words |= {w.lower(): 1.8 for w in Path("/usr/share/dict/connectives").read_text().split() if len(w) > 2}
    words |= {w: 1.0 for w in MORE if len(w) > 1}
    return words


@functools.lru_cache(None)
def split_words(text: str) -> str:
    """'archibaldjameson' -> 'archibald jameson': the cut with the fewest and best-known words."""
    known = dictionary()
    best: list[tuple[float, list[str]]] = [(0, [])]
    for end in range(1, len(text) + 1):
        options = []
        for start in range(max(0, end - 16), end):
            piece = text[start:end]
            stem = piece[:-1] if piece.endswith("s") and len(piece) > 4 else piece
            cost = known.get(piece, known.get(stem, 9) + 0.2 if stem != piece else 9)
            if piece.isdigit():
                cost = 1
            if cost >= 9:
                cost = 2.5 + 1.6 * len(piece)
            options.append((best[start][0] + cost, best[start][1] + [piece]))
        best.append(min(options, key=lambda o: o[0]))
    return " ".join(best[-1][1])


def title(text: str) -> str:
    small = {"of", "the", "and", "in", "a", "to", "with", "for", "at", "on"}
    words = [w for w in text.replace("_", " ").split() if w]
    out = [w if any(c.isupper() for c in w[1:]) and not w.isupper() else w.lower() if i and w.lower() in small else w.capitalize()
           for i, w in enumerate(words)]
    return " ".join(re.sub(r"^0+(\d)", r"\1", w) for w in out)


TOWNS = {"asb": "Annesburg", "blw": "Blackwater", "btc": "Butcher Creek", "nbx": "Saint Denis", "sd": "Saint Denis", "rhd": "Rhodes", "str": "Strawberry",
         "val": "Valentine", "vht": "Van Horn", "arm": "Armadillo", "tum": "Tumbleweed", "wap": "Wapiti", "emr": "Emerald Ranch", "caj": "Cajun",
         "sha": "Shady Belle", "lag": "Lagras", "grz": "Grizzlies", "bgv": "Big Valley", "mnd": "Moonshiner", "uni": ""}


def model_name(model: str) -> str:
    s = re.sub(r"^(cs|csp|a_c|re|msp|mp|u|a|g|s|am|loansharking|rcsp|mes|cr|ge|gc|mbh|bgh)_", "", model.lower())
    s = re.sub(r"^[fm]_[moy]_", "", s)
    s = re.sub(r"_0?1x?$", "", s)
    s = re.sub(r"^uni(?=[a-z]{4})", "", s)
    town = re.match(r"([a-z]{2,3})(?=[a-z]{3,}|_)", s)
    for cut in (3, 2):
        if town and s[:cut] in TOWNS and len(s) > cut + 2 and (s[cut] == "_" or s not in dictionary() and s[cut:].split("_")[0].rstrip("s") in FOLK):
            return TOWNS[s[:cut]] + " " + model_name(s[cut:].strip("_"))
    return title(" ".join(split_words(w) if w.isalpha() and len(w) > 4 else w for w in s.split("_")))


# region codes left at the start of a name; an empty one is dropped, since nobody says what it stands for
CODES = {"Nbx": "Saint Denis", "Sd": "Saint Denis", "Blw": "Blackwater", "Rhd": "Rhodes", "Asb": "Annesburg", "Val": "Valentine", "Arm": "Armadillo", "Tum": "Tumbleweed",
         "Str": "Strawberry", "Vht": "Van Horn", "Emr": "Emerald Ranch", "Lag": "Lagras", "Wap": "Wapiti", "Skp": "Sisika", "Htl": "Heartlands",
         "Rkr": "Roanoke", "Ckt": "Cornwall", "Crd": "", "Czp": "", "Lns": "", "Rks": "", "Psh": "", "Lrs": ""}


def person(model: str) -> str:
    first, _, rest = model_name(model).partition(" ")
    return f"{CODES[first]} {rest}".strip() if first in CODES and rest else f"{first} {rest}".strip()


FOLK = set("""townfolk townfolks lowertownfolk uppertownfolk laborer sdlaborer bartender deputy deputyresident dealer police lumberjack genstoreowner gunsmith officials slums
slum slumsman upperclass fancywhore cowpoke whore priest dockworker dockfolk riverboatguard riverboatguards factoryworker miner gang_miner homestead resident residents
backupsinger bouncer sheriff worker patron saloon official nobel noble shopowner stablehand boatcrew carnivalfolk fancytourist gravedigger graverobber handyman messenger obesemen
prostitute pokerplayer rancher barber coachguard""".split())


def joaat(text: str) -> int:
    h = 0
    for c in text.lower().encode():
        h = (h + c) * 1025 & 0xFFFFFFFF
        h ^= h >> 6
    h = h * 9 & 0xFFFFFFFF
    h ^= h >> 11
    return h * 32769 & 0xFFFFFFFF


TEXT = bytearray(b"\0")
AT: dict[str, int] = {}


def text(s: str) -> int:
    if s and s not in AT:
        AT[s] = len(TEXT)
        TEXT.extend(s.encode("ascii") + b"\0")
    return AT[s] if s else 0


# what the game's own names leave run together or cut short
TIDY = {
    "Barcustomer": "Bar Customer", "Begmercy": "Beg for Mercy", "Pointlaugh": "Point and Laugh", "Shakehead": "Shake Head", "Thumbsdown": "Thumbs Down",
    "Thumbsup": "Thumbs Up", "Newthreads": "New Threads", "Shoothip": "Shoot from the Hip", "Youstink": "You Stink", "Gentlewave": "Gentle Wave",
    "Wavenear": "Wave", "Hissyfit": "Hissy Fit", "Im Watching": "I'm Watching", "Lets": "Let's", "Fiddlehead": "Fiddle Head", "Boohoo": "Boo Hoo",
    "Outpour": "Outpouring", "Milkjug": "Milk Jug", "Chamberpot": "Chamber Pot", "Feedbag": "Feed Bag", "Foodprep": "Prepare", "Twnrec ": "",
    "Upperclass": "Upper Class", "Fire Gen": "Warm Hands", "Camp Fire": "Campfire", "Kneel1": "Kneel 1", "Kneel2": "Kneel 2", "Kneel3": "Kneel 3", "Kneel4": "Kneel 4",
    "Bear Black": "Black Bear", "Frog Bull": "Bullfrog", "Snaker Edboa": "Red Boa", "Snakeredboa10ft": "Big Red Boa", "Turtle Snapping": "Snapping Turtle",
    "Turtles Ea": "Sea Turtle", "Shark Hammerhead": "Hammerhead Shark", "Shark Tiger": "Tiger Shark", "Snake Blacktail Rattle": "Rattlesnake",
    "Snake Ferd Elance": "Fer-de-Lance", "Snake Water": "Water Snake", "Lion Mangy": "Mangy Lion", "Iguana Desert": "Desert Iguana", "Wolf Medium": "Wolf 2",
    "Wolf, Smallall": "Small Wolf", "Buffalo Ta Tanka": "Tatanka Buffalo", "Crane Whooping": "Whooping Crane", "Goose Canada": "Canada Goose", "Turkey Wild": "Wild Turkey",
    "Redfooted": "Red-Footed", "Egret 1 Little": "Little Egret", "Egret 1 Reddish": "Reddish Egret", "Egret 1 Snowy": "Snowy Egret", "Australian She Per D": "Australian Shepherd",
    "Blue Tick Coon Hound": "Bluetick Coonhound", "Catahoulacur": "Catahoula Cur", "Chesbay": "Chesapeake", "Lab": "Labrador", "Blue Gil": "Bluegill",
    "Bullhead Cat": "Bullhead Catfish", "Long Nose": "Longnose", "Salmon Sockeye": "Sockeye Salmon", "Elk 1": "Elk,", "Moose 1": "Moose,", "Supplywagon": "Supply Wagon",
    "Logwagon": "Log Wagon", "Turbineboat": "Turbine Boat", "Horseboat": "Horse Boat", "Gun Dual": "Both Guns", "Incombat": "In Combat", "Catchup": "Catch Up",
    "Alligator 3": "Small Alligator", "NOrain": "No Rain", "Guama": "Guarma", "Sunintensity": "Sun", "Fued": "Feud", "Fortentry": "Fort", "Rain Bow": "Rainbow", "Sicksun": "Sick Sun",
    "Elixier": "Elixir", "Prison on Line": "Prison Line", "Im Talking": "I'm Talking", "Dont Want": "Don't Want", "Uaggro": "", "Mission Fin1": "Finale", "Chapter Title Intro Ch": "Chapter",
}


def tidy(name: str) -> str:
    for a, b in TIDY.items():
        name = re.sub(rf"\b{re.escape(a)}(?!\w)" if a[-1] != " " else re.escape(a), b, name)
    name = re.sub(r"(?<=[a-z]) 1(?=, (Small|Medium|Large)$| Xl$)", "", name).replace(" Xl", ", Huge")
    name = re.sub(r" ([a-dA-D])$", lambda m: f" {ord(m[1].lower()) - 96}", name) # "Carefree B" is the second
    return name[:1].upper() + name[1:]


def numbered(names: list[str]) -> list[str]:
    """No name twice, and no "1" where there is no "2"."""
    out: list[str] = []
    for name in names:
        n, stem = 2, re.sub(r" \d+$", "", name)
        while name in out:
            name, n = f"{stem} {n}", n + 1
        out.append(name)
    return [name[:-2] if name.endswith(" 1") and name[:-2] not in out and not any(o.startswith(name[:-1]) and o[len(name) - 1:].isdigit() and o != name for o in out)
            else name for name in out]


class Lists:
    """Groups of items; each item: hash, name, and its picture (dictionary, texture) or the game's word for it."""

    def __init__(self) -> None:
        self.items: list[tuple[int, int, int]] = []
        self.sets: list[tuple[str, list[tuple[str, int, int]]]] = []

    def add(self, name: str, groups: dict[str, list[tuple[int, str, int]]]) -> None:
        rows = []
        for group, items in groups.items():
            if items:
                rows.append((group, len(self.items), len(items)))
                self.items += [(h, text(n), extra) for n, (h, _, extra) in zip(numbered([tidy(n) for _, n, _ in items]), items)]
        self.sets.append((name, rows))


def picture(dictionary_: str, texture: str) -> int:
    return DICTS.index(dictionary_) + 1 << 24 | text(texture)


LOOKS_LIKE = { # guns the game has no picture of in this set: the nearest one it does have
    "weapon_revolver_doubleaction_gambler": "weapon_revolver_doubleaction", "weapon_revolver_lemat": "weapon_revolver_schofield",
    "weapon_revolver_navy": "weapon_revolver_cattleman", "weapon_pistol_m1899": "weapon_pistol_semiauto",
    "weapon_repeater_winchester": "weapon_repeater_lancaster", "weapon_repeater_evans": "weapon_repeater_carbine",
    "weapon_rifle_elephant": "weapon_shotgun_doublebarrel", "weapon_bow_improved": "weapon_bow",
    "weapon_thrown_tomahawk_ancient": "weapon_thrown_tomahawk", "weapon_thrown_poisonbottle": "weapon_thrown_molotov",
}

WEAPONS = {
    "Revolvers": "REVOLVER_CATTLEMAN=Cattleman Revolver|REVOLVER_CATTLEMAN_JOHN=John's Cattleman|REVOLVER_CATTLEMAN_MEXICAN=Flaco's Revolver|"
    "REVOLVER_DOUBLEACTION=Double-Action Revolver|REVOLVER_DOUBLEACTION_GAMBLER=High Roller Revolver|REVOLVER_DOUBLEACTION_EXOTIC=Algernon's Revolver|"
    "REVOLVER_DOUBLEACTION_MICAH=Micah's Revolver|REVOLVER_LEMAT=LeMat Revolver|REVOLVER_SCHOFIELD=Schofield Revolver|"
    "REVOLVER_SCHOFIELD_CALLOWAY=Calloway's Revolver|REVOLVER_SCHOFIELD_GOLDEN=Otis Miller's Revolver|REVOLVER_NAVY=Navy Revolver",
    "Pistols": "PISTOL_VOLCANIC=Volcanic Pistol|PISTOL_SEMIAUTO=Semi-Automatic Pistol|PISTOL_MAUSER=Mauser Pistol|"
    "PISTOL_MAUSER_DRUNK=Midnight's Pistol|PISTOL_M1899=M1899 Pistol",
    "Repeaters": "REPEATER_CARBINE=Carbine Repeater|REPEATER_WINCHESTER=Lancaster Repeater|REPEATER_HENRY=Litchfield Repeater|REPEATER_EVANS=Evans Repeater",
    "Rifles": "RIFLE_VARMINT=Varmint Rifle|RIFLE_SPRINGFIELD=Springfield Rifle|RIFLE_BOLTACTION=Bolt Action Rifle|RIFLE_ELEPHANT=Elephant Rifle|"
    "SNIPERRIFLE_ROLLINGBLOCK=Rolling Block Rifle|SNIPERRIFLE_ROLLINGBLOCK_EXOTIC=Rare Rolling Block Rifle|SNIPERRIFLE_CARCANO=Carcano Rifle",
    "Shotguns": "SHOTGUN_DOUBLEBARREL=Double-Barreled Shotgun|SHOTGUN_DOUBLEBARREL_EXOTIC=Rare Shotgun|SHOTGUN_SAWEDOFF=Sawed-Off Shotgun|"
    "SHOTGUN_PUMP=Pump-Action Shotgun|SHOTGUN_REPEATING=Repeating Shotgun|SHOTGUN_SEMIAUTO=Semi-Auto Shotgun",
    "Bows and thrown": "BOW=Bow|BOW_IMPROVED=Improved Bow|THROWN_THROWING_KNIVES=Throwing Knives|THROWN_TOMAHAWK=Tomahawk|THROWN_TOMAHAWK_ANCIENT=Ancient Tomahawk|"
    "THROWN_DYNAMITE=Dynamite|THROWN_MOLOTOV=Fire Bottle|THROWN_POISONBOTTLE=Toxic Moonshine|THROWN_BOLAS=Bolas",
    "Knives and tools": "MELEE_KNIFE=Hunting Knife|MELEE_KNIFE_JAWBONE=Jawbone Knife|MELEE_KNIFE_CIVIL_WAR=Civil War Knife|MELEE_KNIFE_JOHN=John's Knife|"
    "MELEE_KNIFE_BEAR=Antler Knife|MELEE_KNIFE_VAMPIRE=Ornate Dagger|MELEE_BROKEN_SWORD=Broken Pirate Sword|MELEE_MACHETE=Machete|MELEE_HATCHET=Hatchet|"
    "MELEE_HATCHET_HUNTER=Hunter Hatchet|MELEE_HATCHET_DOUBLE_BIT=Double Bit Hatchet|MELEE_HATCHET_HEWING=Hewing Hatchet|MELEE_HATCHET_VIKING=Viking Hatchet|"
    "MELEE_ANCIENT_HATCHET=Stone Hatchet|MELEE_CLEAVER=Cleaver|MELEE_LANTERN=Lantern|MELEE_DAVY_LANTERN=Davy Lamp|MELEE_LANTERN_ELECTRIC=Electric Lantern|MELEE_TORCH=Torch|"
    "LASSO=Lasso|LASSO_REINFORCED=Reinforced Lasso|FISHINGROD=Fishing Rod|KIT_BINOCULARS=Binoculars|KIT_CAMERA=Camera|KIT_CAMERA_ADVANCED=Advanced Camera",
}
AMMO = {
    "Revolver": "REVOLVER=Regular|REVOLVER_EXPRESS=Express|REVOLVER_EXPRESS_EXPLOSIVE=Explosive|REVOLVER_HIGH_VELOCITY=High Velocity|REVOLVER_SPLIT_POINT=Split Point",
    "Pistol": "PISTOL=Regular|PISTOL_EXPRESS=Express|PISTOL_EXPRESS_EXPLOSIVE=Explosive|PISTOL_HIGH_VELOCITY=High Velocity|PISTOL_SPLIT_POINT=Split Point",
    "Repeater": "REPEATER=Regular|REPEATER_EXPRESS=Express|REPEATER_EXPRESS_EXPLOSIVE=Explosive|REPEATER_HIGH_VELOCITY=High Velocity|REPEATER_SPLIT_POINT=Split Point",
    "Rifle": "RIFLE=Regular|RIFLE_EXPRESS=Express|RIFLE_EXPRESS_EXPLOSIVE=Explosive|RIFLE_HIGH_VELOCITY=High Velocity|RIFLE_SPLIT_POINT=Split Point|22=Varmint",
    "Shotgun": "SHOTGUN=Buckshot|SHOTGUN_BUCKSHOT_INCENDIARY=Incendiary|SHOTGUN_SLUG=Slug|SHOTGUN_SLUG_EXPLOSIVE=Explosive Slug",
    "Arrows": "ARROW=Regular|ARROW_IMPROVED=Improved|ARROW_SMALL_GAME=Small Game|ARROW_FIRE=Fire|ARROW_POISON=Poison|ARROW_DYNAMITE=Dynamite",
    "Thrown": "DYNAMITE=Dynamite|DYNAMITE_VOLATILE=Volatile Dynamite|MOLOTOV=Fire Bottle|MOLOTOV_VOLATILE=Volatile Fire Bottle|THROWING_KNIVES=Throwing Knives|"
    "THROWING_KNIVES_IMPROVED=Improved Throwing Knives|THROWING_KNIVES_POISON=Poison Throwing Knives|TOMAHAWK=Tomahawk|TOMAHAWK_IMPROVED=Improved Tomahawk|TOMAHAWK_HOMING=Homing Tomahawk",
}
VEHICLES = {
    "Wagons": "wagon02x wagon03x wagon04x wagon05x wagon06x chuckwagon000x chuckwagon002x supplywagon supplywagon2 armysupplywagon utilliwag logwagon logwagon2 "
    "coal_wagon oilwagon01x oilwagon02x wagoncircus01x wagoncircus02x wagondairy01x wagondoc01x wagontraveller01x wagonwork01x huntercart01",
    "Law and war wagons": "policewagon01x policewagongatling01x wagonprison01x wagonarmoured01x bountywagon01x warwagon2 gatchuck gatchuck_2",
    "Coaches and buggies": "stagecoach001x stagecoach002x stagecoach003x stagecoach004x stagecoach004_2x stagecoach005x stagecoach006x coach2 coach3 coach4 coach5 coach6 buggy01 buggy02 buggy03",
    "Carts": "cart01 cart02 cart03 cart04 cart05 cart06 cart07 cart08",
    "Boats": "canoe canoetreetrunk pirogue pirogue2 rowboat rowboatswamp rowboatswamp02 skiff keelboat rcboat turbineboat tugboat2 tugboat3 horseboat boatsteam02x ship_guama02 ship_nbdguama ship_nbdguama2",
    "Guns on wheels": "gatling_gun gatlingmaxim02 hotchkiss_cannon breach_cannon",
    "Rail and air": "hotairballoon01 handcart minecart01x trolley01x wintersteamer privatesteamer01x northsteamer01x ghosttrainsteamer ghosttraincaboose caboose01x northflatcar01x privateflatcar01x privateboxcar01x midlandboxcar05x",
}
RENAMED = {"utilliwag": "Utility Wagon", "rcboat": "River Boat", "coal_wagon": "Coal Wagon", "gatchuck": "Gatling Chuck Wagon", "gatchuck_2": "Gatling Chuck Wagon 2",
           "hotairballoon01": "Hot Air Balloon", "canoetreetrunk": "Tree Trunk Canoe", "ship_guama02": "Guarma Ship 2", "ship_nbdguama": "Guarma Ship",
           "ship_nbdguama2": "Guarma Ship 3", "warwagon2": "War Wagon", "boatsteam02x": "Steam Boat", "gatlingmaxim02": "Maxim Gun",
           "ghosttrainsteamer": "Ghost Train", "ghosttraincaboose": "Ghost Caboose", "huntercart01": "Hunting Wagon", "wagondoc01x": "Doctor's Wagon",
           "northsteamer01x": "Northern Steam Engine", "privatesteamer01x": "Private Steam Engine", "wintersteamer": "Winter Steam Engine",
           "wagonarmoured01x": "Armored Wagon", "policewagongatling01x": "Police Wagon with Gatling Gun", "tugboat2": "Tugboat", "tugboat3": "Tugboat 2",
           "stagecoach004_2x": "Stagecoach 4, Armored", "rowboatswamp": "Swamp Rowboat", "rowboatswamp02": "Swamp Rowboat 2", "trolley01x": "Trolley",
           "midlandboxcar05x": "Midland Boxcar", "northflatcar01x": "Northern Flatcar", "privateflatcar01x": "Private Flatcar", "privateboxcar01x": "Private Boxcar",
           "policewagon01x": "Police Wagon", "wagonprison01x": "Prison Wagon", "bountywagon01x": "Bounty Wagon", "armysupplywagon": "Army Supply Wagon",
           "wagondairy01x": "Dairy Wagon", "wagontraveller01x": "Traveller's Wagon", "wagonwork01x": "Work Wagon", "minecart01x": "Mine Cart", "logwagon2": "Log Wagon 2",
           "oilwagon01x": "Oil Wagon", "oilwagon02x": "Oil Wagon 2", "wagoncircus01x": "Circus Wagon", "wagoncircus02x": "Circus Wagon 2", "caboose01x": "Caboose"}
BREEDS = {"americanpaint": ("American Paint", "ampaint"), "americanstandardbred": ("American Standardbred", "amstdbred"), "andalusian": ("Andalusian", "andalusian"),
          "appaloosa": ("Appaloosa", "appaloosa"), "arabian": ("Arabian", "arabian"), "ardennes": ("Ardennes", "ardennes"), "belgian": ("Belgian Draft", "beldraft"),
          "breton": ("Breton", ""), "criollo": ("Criollo", ""), "dutchwarmblood": ("Dutch Warmblood", "dutchwm"), "gang": ("The gang's horses", ""),
          "hungarianhalfbred": ("Hungarian Halfbred", "hunghalf"), "kentuckysaddle": ("Kentucky Saddler", "kysaddler"), "kladruber": ("Kladruber", ""),
          "missourifoxtrotter": ("Missouri Fox Trotter", "mofoxtrot"), "morgan": ("Morgan", "morgan"), "murfreebrood": ("Murfree Brood", ""), "mustang": ("Mustang", "mustang"),
          "nokota": ("Nokota", "nokota"), "norfolkroadster": ("Norfolk Roadster", ""), "shire": ("Shire", "shire"), "suffolkpunch": ("Suffolk Punch", "sufpunch"),
          "tennesseewalker": ("Tennessee Walker", "tnwalker"), "thoroughbred": ("Thoroughbred", "thorobred"), "turkoman": ("Turkoman", "turkoman")}
COATS = """grey overo splashed white tobiano black buckskin light palomino dapple silver tail dark bay perlino rose snow flake blanket brown leopard few spotted red chestnut
warped brindle roan iron strawberry blond mealy grullo dun seal sorrel steel frame blue marble sabino chocolate sooty bill charles endless summer dutch hosea javier john karen
kieran lenny micah sadie sean trelawney uncle flaxen liver piebald butter milk pinto cremello amber champagne sable golden tiger striped wild reversed apple dappled speckled
tricolor raven rabicano gold mahogany blood mange snowflake""".split()


def coat(s: str) -> str:
    words, left = [], s.replace("_pc", "").replace("_", " ")
    out = []
    for w in left.split():
        while w:
            hit = max((c for c in COATS if w.startswith(c)), key=len, default="")
            out.append(hit or w)
            w = w[len(hit):] if hit else ""
    return title(" ".join(out))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("data", type=Path)
    parser.add_argument("--pictures", type=Path, required=True)
    args = parser.parse_args()

    def rows(name: str) -> list[str]:
        return [line for line in (args.data / f"{name}.inc").read_text().split("\n") if '"' in line and not line.startswith("//")]

    def words(line: str) -> list[str]:
        return re.findall(r'"([^"]*)"', line)

    have = set(re.findall(r"\b((?:[a-z0-9]+_)+[a-z0-9_]+)\b", args.pictures.read_text()))
    lists = Lists()

    def table(raw: dict[str, str], prefix: str) -> dict[str, list[tuple[int, str, int]]]:
        out = {}
        for group, line in raw.items():
            out[group] = []
            for entry in line.split("|"):
                key, name = entry.split("=")
                full = (prefix + key).lower()
                shown = full if full in have else LOOKS_LIKE.get(full, "")
                out[group].append((joaat(full), name, picture("items", shown) if shown else 0))
        return out

    lists.add("WEAPONS", table(WEAPONS, "WEAPON_"))
    lists.add("AMMO", table(AMMO, "AMMO_"))

    guns = {k.split("=")[0]: k.split("=")[1] for line in WEAPONS.values() for k in line.split("|")}
    parts: dict[str, list] = {}
    for line in rows("WeaponComponents"):
        key = words(line)[0]
        own = max((g for g in guns if key.startswith(f"COMPONENT_{g}_")), key=len, default="")
        rolling = key.startswith("COMPONENT_RIFLE_ROLLINGBLOCK") or key.startswith("COMPONENT_RIFLE_CARCANO")
        if own or rolling:
            group = guns[own] if own else "Rolling Block Rifle" if "ROLLING" in key else "Carcano Rifle"
            name = title(key.split(own + "_", 1)[1] if own else key.split("_", 3)[3])
        elif key.startswith("COMPONENT_SHORTARM"):
            group, name = "Any sidearm", title(key[19:])
        else:
            continue
        name = re.sub(r"(\w)(\d)$", r"\1 \2", name).replace("Grip Ironwood", "Ironwood Grip").replace("Sight Wide", "Improved Sight").replace("Sight Narrow", "Plain Sight")
        parts.setdefault(group, []).append((joaat(key), name.replace("Barrel Long", "Long Barrel").replace("Barrel Short", "Short Barrel"), 0))
    lists.add("PARTS", parts)

    previews = {(m.lower(), int(p)): (d.split("_")[1], t) for m, p, d, t in
                re.findall(r'\{ "([^"]+)", (\d+), "([^"]+)", "([^"]+)" \}', (args.data / "SpawnerPreviews.inc").read_text())}

    def preview(model: str, preset: int = 0) -> int:
        found = previews.get((model.lower(), preset)) or previews.get((model.lower(), 0))
        return picture(*found) if found else 0

    people = {"Story": [], "Unique": [], "Gang": [], "Ambient Male": [], "Ambient Female": [], "Service": [], "Random Events": [], "Mission": []}
    for line in rows("PedModels"):
        group, model = words(line)[:2]
        if group in people and "_mp" not in model:
            people[group].append((joaat(model), person(model), 0))
    renamed = {"Story": "Story characters", "Unique": "One of a kind", "Gang": "Gangs", "Ambient Male": "Men", "Ambient Female": "Women",
               "Service": "Shops and services", "Random Events": "Chance encounters", "Mission": "Missions"}
    lists.add("PEOPLE", {renamed[g]: sorted(items, key=lambda i: i[1]) for g, items in people.items()})

    animals: dict[str, list] = {"Mammals and reptiles": [], "Birds": [], "Dogs": [], "Fish": []}
    birds = "bat bluejay buzzard californiacondor cardinal chicken cormorant cranewhooping crow duck eagle egret goose gull hawk heron loon oriole owl parakeet parrot pelican pheasant pigeon prairiechicken quail raven redfooted robin rooster roseate seagull songbird sparrow turkey vulture woodpecker cedarwaxwing condor".split()
    for line in rows("AnimalModels"):
        model = words(line)[0]
        kind = model.lower()[4:]
        if "pelt" in kind or "legendary" in kind or kind.endswith("_ml"):
            continue
        group = "Fish" if kind.startswith("fish") else "Dogs" if kind.startswith("dog") else "Birds" if any(kind.startswith(b) for b in birds) else "Mammals and reptiles"
        name = title(re.sub(r"^fish(?=.)|^dog(?=.)", "", " ".join(split_words(w) if w.isalpha() and len(w) > 4 else w for w in kind.split("_"))).strip())
        name = name + " Dog" if name in ("Lion", "Street", "Hobo", "Rufus") and group == "Dogs" else name
        name = re.sub(r" 1$", "", name).replace(" Sm", ", Small").replace(" Ms", ", Medium").replace(" Lg", ", Large")
        animals[group].append((joaat(model), name, preview(model)))
    lists.add("ANIMALS", {g: sorted(i, key=lambda x: x[1]) for g, i in animals.items()})

    legends: dict[str, list] = {"Animal": [], "Fish": []}
    presets = []
    for line in rows("LegendaryAnimals"):
        kind, label, model = words(line)
        preset = int(line.rsplit(",", 2)[1].strip(" }"))
        legends[kind].append((joaat(model), label, preview(model, preset), preset))
    lists.add("LEGENDS", {("On land" if k == "Animal" else "In the water"): [i[:3] for i in v] for k, v in legends.items()})
    presets = [i[3] for v in legends.values() for i in v]

    horses: dict[str, list] = {b[0]: [] for b in BREEDS.values()} | {"Others": []}
    for line in rows("HorseModels"):
        model = words(line)[0]
        breed, _, rest = model.replace("a_c_horse_", "").partition("_")
        if not model.startswith("a_c_horse_") or breed not in BREEDS:
            horses["Others"].append((joaat(model), title(re.sub(r"^a_c_(horse_?)?", "", model)).replace("Johnendlesssummer", "John"), 0))
            continue
        name, texture = BREEDS[breed]
        horses[name].append((joaat(model), coat(rest) or name, picture("horses", "cmpndm_" + texture) if texture else 0))
    lists.add("HORSES", horses)
    lists.add("VEHICLES", {g: [(joaat(m), RENAMED.get(m) or title(re.sub(r"^([a-z]+?)0*(\d*)x?$", r"\1 \2", m)), 0) for m in line.split()]
                           for g, line in VEHICLES.items()})

    groups = {"Food and drink": [], "Tonics and medicine": [], "Herbs and spices": [], "Tobacco": [], "Valuables": [], "Trinkets and talismans": [],
              "Pelts": [], "Legendary parts": [], "Animal parts": [], "Feathers": [], "Fish": [], "Fishing tackle": [], "Kit": [], "Maps": [],
              "Recipes": [], "Cigarette cards": [], "Story things": []}
    seen = set()
    for line in rows("ItemCatalog"):
        w = words(line)
        if len(w) < 2:
            continue
        kind, key, path = w[0], w[1], w[2:]
        low = key.lower()
        if low in seen or re.search(r"_mp_|_mp$|dummy|test|_net_|debug|_used$", low):
            continue
        seen.add(low)
        where = None
        if kind == "consumable":
            where = ("Tonics and medicine" if "remedies" in path or re.search(r"tonic|medicine|bitters|snake_oil|cocaine", low) else
                     "Tobacco" if re.search(r"cigar|tobacco|chew", low) else
                     "Herbs and spices" if path[-1:] in (["ingredients"], ["mint"], ["thyme"], ["oregano"], ["foraged"]) else
                     "Kit" if "kit" in path else "Food and drink")
        elif kind == "provision":
            last = path[-1] if path else ""
            where = {"valuables": "Valuables", "trinkets": "Trinkets and talismans", "pelts": "Pelts", "legendary": "Legendary parts", "parts": "Animal parts",
                     "feathers": "Feathers", "fish": "Fish", "ingredients": "Herbs and spices", "story": "Story things"}.get(last)
        elif kind == "upgrade" and "fishing" in path:
            where = "Fishing tackle"
        elif kind == "kit":
            where = "Kit"
        elif kind == "document" and path:
            where = "Maps" if path[-1] == "maps" else "Recipes" if path[-1] == "recipes" else "Cigarette cards" if path[-1].startswith("cards_") else None
        if not where:
            continue
        name = re.sub(r"^(consumable|provision|upgrade_fishing|upgrade|kit|document|herb)_", "", low)
        name = re.sub(r"^(ro_|bt_|tr_|jewelry_|animal_|card_|cig_card_|recipe_|map_)", "", name)
        tex = low if low in have else ""
        groups[where].append((int(line.split(",")[0].strip(" {"), 16), title(" ".join(split_words(p) if p.isalpha() and len(p) > 7 else p for p in name.split("_"))),
                              picture("items", tex) if tex else 0))
    lists.add("ITEMS", {g: sorted(i, key=lambda x: (not x[2], x[1])) for g, i in groups.items()})

    tack: dict[str, list] = {}
    for line in rows("MobileStable"):
        kind, family = words(line)[:2]
        if kind == "Body Components":
            continue
        group = tack.setdefault(kind, [])
        name = family or {"Manes": "Mane", "Tails": "Tail"}.get(kind, kind.rstrip("s"))
        count = sum(1 for i in group if i[1].rsplit(" ", 1)[0] == name) + 1
        group.append((int(re.search(r"0x([0-9A-F]{8})", line).group(1), 16), f"{name} {count}", 0))
    lists.add("TACK", tack)

    kinds = ["Reactions", "Actions", "Taunts", "Greetings", "Gun twirls", "Dances"]
    emotes: dict[str, list] = {k: [] for k in kinds}
    for line in rows("Emotes"):
        key = words(line)[0]
        name = re.sub(r"^KIT_EMOTE_((REACTION|ACTION|TAUNT|GREET|DANCE|TWIRL_GUN|TWIRL)_)?|_1$", "", key)
        emotes[kinds[int(line.rsplit(",", 2)[1].strip(" }"))]].append((joaat(key), title(name), 0))
    lists.add("EMOTES", emotes)

    scenes: dict[str, list] = {"Alone": [], "At work": [], "Sitting and leaning": [], "Drinking and smoking": [], "At a chair or a table": []}
    for line in rows("Scenarios"):
        key = words(line)[0]
        if not key.startswith(("WORLD_HUMAN_", "WORLD_PLAYER_", "PROP_HUMAN_")):
            continue
        if re.search("PICKUP|PUT_?DOWN|_NO_|MALE|TYPEGROUP|WIP|_COLD|ALWAYS|DOWNBEAT|UPBEAT|1M80|2M15|_PEDS|LETTER|MOONSHINER|_GEN(_STAND|_SIT)?$|STERNGUY|LINK|POST_CHOP|GRAB_LOG|WHORE", key):
            continue # half of a move, or one for a certain body
        name = title(re.sub(r"^(WORLD_HUMAN|WORLD_PLAYER|PROP_HUMAN)_", "", key))
        group = ("At a chair or a table" if key.startswith("PROP") else "Drinking and smoking" if re.search("DRINK|SMOK|COFFEE|DRUNK|BOTTLE", key)
                 else "Sitting and leaning" if re.search("SIT|LEAN|SLEEP|CROUCH|LAY", key)
                 else "At work" if re.search("HAMMER|SHOVEL|BROOM|RAKE|PITCH|WORK|SACK|HAY|FEED|FARM|PAN|CLIPBOARD|INSPECT|SAW|AXE|CHOP|REPAIR|CLEAN|WRITE|BUCKET|GUARD", key) else "Alone")
        scenes[group].append((joaat(key), name, 0))
    lists.add("SCENES", {g: sorted(i, key=lambda x: x[1]) for g, i in scenes.items()})

    def said(name: str, strip: str = "") -> tuple[int, str, int]:
        return joaat(name), title(re.sub(strip, "", name) if strip else name), text(name)

    def light(name: str) -> tuple[int, str, int]:
        return joaat(name), title(re.sub(r"(?<=[a-z])(?=[A-Z0-9])", " ", re.sub(r"^int_", "inside_", name, flags=re.I))), text(name)

    lists.add("WALKS", {"Walks": sorted({said(w, "^(?i:default_)")[1]: said(w, "^(?i:default_)") for line in rows("WalkStyles") for w in words(line)}.values(), key=lambda x: x[1])})
    lists.add("MOODS", {"Moods": [said(words(line)[0], "^(?i:mood_)") for line in rows("Moods") if not re.search("cards|_[12]\"", line)]})
    lines_: dict[str, list] = {"Greetings": [], "Insults and threats": [], "Talk": [], "Shouts": []}
    for line in rows("Speeches"):
        w = words(line)[0]
        if re.search("^RE_|PEDTYPE|BTR|MUD1|CALLOVER", w):
            continue
        group = ("Greetings" if w.startswith(("GREET", "HOWS", "GENERIC_HI", "GENERIC_BYE")) else "Insults and threats" if re.search("INSULT|THREAT|TAUNT|WARN|DISPUTE|FIGHT|ANTAG", w)
                 else "Shouts" if re.search("SCREAM|CRY|FRIGHT|SHOCK|PANIC|CURSE|HAIL|SHOUT|PLEA|TERROR", w) else "Talk")
        h, name, own = said(w, "^GENERIC_|^PLAYER_")
        lines_[group].append((h, re.sub(r" Conv Part(\d)", r" \1", name) if "INSULT" in w or "TAUNT" in w else name, own))
    lists.add("LINES", lines_)
    looks: dict[str, list] = {"Health and Dead Eye": [], "Story and titles": [], "Camera": []}
    for line in rows("PostFx"):
        w = words(line)[0]
        if re.search("TitleGen|Title_Gen|HUD|Respawn|PauseMenu|MissionChoice|Skip", w):
            continue
        name = re.sub(r"(?<=[a-z])(?=[A-Z0-9])|(?<=[A-Z])(?=[A-Z][a-z])", " ", re.sub(r"^(POSTFX_|Player)", "", w)).replace("Mission Fin 1", "Finale")
        looks["Camera" if re.search("(?i)camera|cam|photo", w) else "Story and titles" if re.search("(?i)title|mission|skip|respawn|pause", w) else "Health and Dead Eye"].append((joaat(w), title(name), text(w)))
    lists.add("LOOKS", looks)
    lists.add("LIGHTS", {"Light moods": [light(words(line)[0]) for line in rows("Timecycles")
                                       if not re.search("(?i)sunpos|moonpos|optimize|_opt|noped|weapon|first|reflection|cme|dealer|fillet|thirded|shimmy", line)]})
    effects = []
    for line in rows("EffectPresets"):
        label, asset, effect = words(line)
        effects.append((joaat(asset), label, text(asset + "\1" + effect)))
    lists.add("EFFECTS", {"Effects": effects})

    objects: dict[str, list] = {k: [] for k in ("Camp", "Furniture", "Food and drink", "Crates and barrels", "Guns and explosives", "Nature", "Buildings and fences", "Odd things")}
    picks = [("Guns and explosives", "cannon|gatling|dynamite|tnt|explos|gunrack|ammobox"), ("Camp", "campfire|tent|bedroll|cauldron|campfirecombined|teepee|tipi"),
             ("Food and drink", "bottle0|whiskey|beer|bread|apple0|corn0|stew|cheese|cake"), ("Crates and barrels", "crate0|barrel0|chest0|sack0|basket0|trunk0"),
             ("Furniture", "chair0|table0|bed0|piano|lamp0|bench0|desk0|mirror0|clock0|stove0|pooltable"), ("Nature", "tree0|rock0|log0|skull|bone0|haybale|pumpkin"),
             ("Buildings and fences", "fence0|outhouse|gallows|windmill|watertower|coffin|grave0|gate0|sign0"),
             ("Odd things", "robot|ufo|statue|mammoth|dinosaur|vampire|ghost|giant|electric|balloon|scarecrow|snowman|totem|guillotine|pentagram|meteor")]
    known = dictionary()

    def plain(model: str) -> str:
        """The model's name in words, or "" when some of it is an abbreviation."""
        out = []
        for part in re.split(r"[_ ]+", re.sub(r"^(p|s)_", "", model)):
            part = re.sub(r"\d+[a-z]{0,2}$", "", part)
            if not part or part in ("cs", "amb", "int", "ext", "gen", "grp", "sml", "med", "lrg", "x", "a", "b", "c"):
                continue
            cut = split_words(part).split()
            if any(w not in known and w.rstrip("s") not in known for w in cut) or any(len(w) < 3 for w in cut):
                return ""
            out += cut
        return title(" ".join(out)) if len(out) < 5 else ""

    for line in rows("ObjectModels"):
        model = words(line)[0].lower()
        if re.search(r"_mp|lod|proxy|shadow|cutscene|_dmg|_bk|broken|debris|_des_|^des_|detector|script|template|combo|dynamic|anim|nofire|_off|_part|_lid|poles|cloth$|embers|smoke|_rope|_dirt", model):
            continue
        for group, pattern in picks:
            if re.search(pattern, model):
                name = plain(model)
                if name:
                    same = [n for _, n, _ in objects[group] if re.sub(r" \d+$", "", n) == name]
                    if len(same) < 4: # the first few of each kind
                        objects[group].append((joaat(model), f"{name} {len(same) + 1}" if same else name, 0))
                break
    lists.add("OBJECTS", {g: sorted(v, key=lambda x: x[1])[:90] for g, v in objects.items()})

    places: dict[str, list] = {}
    for line in rows("Teleports"):
        w = words(line)
        xyz = [float(v) for v in re.findall(r"(-?\d+\.\d*)f", line)][-3:]
        group = {"Common Locations": "Towns", "Mid-Eastern Locations": "Mid East", "North East Locations": "North East", "Northern Locations": "North",
                 "North West Locations": "North West", "South West Locations": "South West", "Saint Denis Locations": "Saint Denis", "Shops and Services": "Shops and services",
                 "Special & Secret": "Special and secret", "Unfinished or Out-of-bounds": "Out of bounds", "Off-land Locations": "Guarma and beyond",
                 "Camps and Safe Houses": "Camps and safe houses"}[w[0]]
        name = w[-1]
        middle = [m for m in w[1:-2] if m]
        if middle:
            name = f"{middle[-1]}, {name}" if middle[-1] not in name else name
        name = name.replace("Butchercreek", "Butcher Creek")
        places.setdefault(group, []).append((name, xyz))
    zones = {"Guard zones": [(joaat(words(line)[0]), title(words(line)[0]), text(words(line)[0])) for line in rows("GuardZones")]}
    lists.add("ZONES", zones)
    doors = [int(h, 16) for h in re.findall(r"0x([0-9A-Fa-f]{8})", (args.data / "Doors.inc").read_text())]
    marks = [n for f in ("RampageMapDiscoveries", "MapDiscoveries") for n in (words(line)[0] for line in rows(f)) if not n.endswith("_CROSS")]
    marks = sorted({int(n, 16) if n.startswith("0x") else joaat(n) for n in marks})
    editions = [joaat(words(line)[0]) for line in rows("UnlockNames") if "SP_GAME_CONTENT" in line or "ENDLESS_SUMMER" in line]
    configs = [int(h, 16) for h in re.findall(r"0x([0-9A-F]{8})", (args.data / "TrainConfigs.inc").read_text())]

    out = ["/* Made by tools/make_lists.py from the lists of Evasion3356/Rampagio, which are", " *",
           " * Copyright (c) 2026 Evasion3356, MIT License: THIRD_PARTY_NOTICES.md", " *", " * item: hash, name, picture (dictionary << 24 | name) or the game's own word; names are places in TEXT. */",
           "#ifndef PORT_LISTS_H", "#define PORT_LISTS_H", "", "#include <stdint.h>", "",
           "typedef struct {\n    uint32_t hash, name, more;\n} item;", "typedef struct {\n    uint32_t name;\n    uint16_t first, count;\n} group;",
           "typedef struct {\n    uint32_t name;\n    float x, y, z;\n} spot;", ""]
    out.append("static const item ITEMS[] = {")
    out += ["    " + " ".join(f"{{{h:#010x}, {n}, {m:#x}}}," for h, n, m in lists.items[i:i + 4]) for i in range(0, len(lists.items), 4)] + ["};"]
    for name, rows_ in lists.sets:
        out.append(f"static const group L_{name}[] = {{" + ", ".join(f"{{{text(g)}, {a}, {c}}}" for g, a, c in rows_) + "};")
    spots, first = [], []
    for g, v in places.items():
        first.append((g, len(spots), len(v)))
        spots += v
    out.append("static const spot SPOTS[] = {")
    out += [f"    {{{text(n)}, {x:.2f}f, {y:.2f}f, {z:.2f}f}}," for n, (x, y, z) in spots] + ["};"]
    out.append("static const group L_PLACES[] = {" + ", ".join(f"{{{text(g)}, {a}, {c}}}" for g, a, c in first) + "};")
    out.append("static const uint8_t LEGEND_LOOKS[] = {" + ", ".join(map(str, presets)) + "};")
    out.append("static const uint32_t TRAINS[] = {" + ", ".join(f"{c:#010x}" for c in configs) + "};")
    for name, numbers in (("DOORS", doors), ("MARKS", marks), ("EDITIONS", editions)):
        out.append(f"static const uint32_t {name}[] = {{")
        out += ["    " + " ".join(f"{h:#010x}," for h in numbers[i:i + 10]) for i in range(0, len(numbers), 10)] + ["};"]
    body = TEXT.decode("ascii").replace("\\", "\\\\").replace('"', '\\"').replace("\1", "\\001").split("\0")
    out.append("static const char TEXT[] =")
    line = '    "\\000'
    for s in body[1:-1]:
        piece = s + "\\000" # three digits: a name may begin with one
        if len(line) + len(piece) > 118:
            out.append(line + '"')
            line = '    "'
        line += piece
    out.append(line + '";')
    out += ["", "#endif", ""]
    (HERE.parent / "core" / "lists.h").write_text("\n".join(out))
    print(f"{len(lists.items)} items, {len(TEXT)} bytes of text, {len(spots)} places")
    for name, rows_ in lists.sets:
        print(f"  {name}: " + ", ".join(f"{g} {c}" for g, _, c in rows_))
    show = lambda name: [TEXT[lists.items[a + i][1]:].split(b"\0")[0].decode() for g, a, c in dict(lists.sets)[name] for i in range(0, c, max(1, c // 9))]
    for name in ("PEOPLE", "ANIMALS", "HORSES", "VEHICLES", "ITEMS", "SCENES", "OBJECTS", "LINES"):
        print(name, show(name)[:75])


if __name__ == "__main__":
    main()
