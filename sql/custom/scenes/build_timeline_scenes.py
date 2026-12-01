"""Genere le SQL de la scene de l'explosion de Theramore (scene 46).

La scene reprend la cinematique « 12.1.7_[JAR]_Jaina_and_Rhonin_IGC » du patch
12.1.7 (SceneScriptPackage 5144) : Jaina et Rhonin au sommet de la tour, le
zeppelin lache la bombe, Rhonin renvoie Jaina par son portail, explosion.
Les fichiers de la timeline sont recopies tels quels dans
timeline/theramore_explosion/ (export Blizzard, SceneScriptText 12.1.7.70740) ;
toutes les adaptations sont faites ici, au moment de generer :

  - acteurs : Jaina 266202 -> NPC_JAINA_PROUDMOORE, Rhonin 277524 et la voix
    de Rhonin 266429 -> NPC_RHONIN, avec l'apparence de creature_template_model
    (le client ne connait pas ces PNJ), leur nom frFR et leurs armes
    (creature_equip_template, posees par SceneTimelineSpawnActor) ;
  - repliques : les 8 BroadcastText 12.1.7 (absents du client 12.1.5)
    deviennent SAY_IRIS_XPLOSION_01 a 08, texte et son de creature_text, en
    sous-titres jaunes avec leur duree ; la scene s'arrete apres 08, comme en
    12.1.7 (09 et 10 ne sont plus dites), la scene 500011 ne disant plus rien ;
  - mise en place (RELOCATE) : les plans de la tour sont recales sur
    JainaPoint05 / RhoninPoint02 / PortalPoint03 du header ; Jaina ne bouge
    plus (parole seule) sauf quand Rhonin la pousse dans le portail (1140) ;
  - parole : l'acteur visible qui parle joue une animation de parole en
    boucle pendant sa replique (TALK : TalkSubdued pour Jaina, EmoteTalk sur
    la machoire de Rhonin) ; Jaina n'a pas d'arme (NO_WEAPONS) ;
  - portail de Rhonin ouvert pendant toute la scene (PORTAL), a la place de
    celui que la cinematique ouvre a la fin ;
  - temps : les voix francaises sont plus longues que l'originale. Entre deux
    repliques, la timeline est etiree juste assez pour que la premiere se
    termine (duree creature_text + GAP) : cameras, deplacements, animations et
    effets suivent ; avant la premiere et apres la derniere, rien ne bouge ;
  - ce que le client 12.1.5 n'a pas : 4 SpellVisual remplaces par ceux des
    canalisations de la Bataille, le sort 1319018 du _Director retire, la
    musique 378066 remplacee par celle de l'ancienne scene (33415), plus les
    bruitages de l'ancienne scene (moteur du zeppelin, sifflement de la bombe,
    explosion), la piste SFX 12.1.7 etant vide.

Le package s'appuie sur les bibliotheques Timeline du client (packages 3189 et
3190, identiques en 12.1.5 et en 12.1.7). La scene 46 (sort 128446,
scene_theramore_explosion) garde son script serveur : seul son
ScriptPackageID change (190 -> SCENE_PACKAGE).

Usage : python -I build_timeline_scenes.py [--date 2026_11_06] [--force]
Comme build_scenes.py, s'arrete si scene_script_text a ete retouche en base
depuis la derniere generation (last_build_timeline.json).
"""

import argparse
import cmath
import datetime
import difflib
import json
import math
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build_scenes as bs  # noqa: E402

SOURCE_DIR = os.path.join(HERE, 'timeline', 'theramore_explosion')
LAST_BUILD = os.path.join(HERE, 'last_build_timeline.json')

SCENE_ID = 46                       # scene_template, joue par le sort 128446
SCENE_PACKAGE = 50100
# 0x10 (absent de SceneFlag cote core) : la scene prend la camera et le
# controle du joueur, comme les scenes Timeline de Blizzard (16, 17, 27...) et
# l'intro (17). Sans lui la timeline joue, mais camera et joueur restent libres.
# 27 = 0x10 | PlayerNonInteractablePhased | FadeToBlackscreenOnComplete
#      | FadeToBlackscreenOnCancel (fondu au noir avant le teleport aux Ruines).
SCENE_FLAGS = 27
ORIGINAL_FLAGS = 0
SCENE_NAME = 'Emerald - BFT - Theramore Explosion (12.1.7 JAR)'
ORIGINAL_PACKAGE = 190              # ancienne scene MoP, pour revenir en arriere
TIMELINE_PACKAGES = (3189, 3190)    # Timeline Framework Library, Timeline Properties
SCRIPT_FIRST, SCRIPT_LAST = 501000, 501999
MEMBER_FIRST, MEMBER_LAST = 501000, 501099
BROADCAST_FIRST, BROADCAST_LAST = 852000, 852099
CHUNK_MAX_CHARS = 3800

GAP = 0.4                           # silence apres une replique avant la suivante

# Dans l'intervalle qui suit une replique, temps 12.1.7 avant lequel rien
# n'est etire (tout le temps ajoute vient apres) : la marche de Jaina du plan
# 1040 (spline 11.567 -> 12.864, animation de marche jusqu'a 13.072) garde
# sa vitesse au lieu d'etre ralentie par sa premiere replique.
HOLD_AFTER = {325712: 13.1}

# Sous-titres jaunes, comme l'introduction (BroadcastText 850082 a 850086) ;
# 0 donnerait des bulles.
BROADCAST_FLAGS = 70

# Acteurs 12.1.7 -> PNJ du scenario
ACTORS = {
    266202: 'NPC_JAINA_PROUDMOORE',
    277524: 'NPC_RHONIN',
    266429: 'NPC_RHONIN',            # VO_Rhonin : source sonore invisible
}

# BroadcastText 12.1.7 -> creature_text : meme dialogue (Tides of War), meme
# ordre des interlocuteurs (J R J R R R J R).
LINES = {
    325712: ('NPC_JAINA_PROUDMOORE', 'SAY_IRIS_XPLOSION_01'),
    325713: ('NPC_RHONIN', 'SAY_IRIS_XPLOSION_02'),
    325714: ('NPC_JAINA_PROUDMOORE', 'SAY_IRIS_XPLOSION_03'),
    325715: ('NPC_RHONIN', 'SAY_IRIS_XPLOSION_04'),
    325716: ('NPC_RHONIN', 'SAY_IRIS_XPLOSION_05'),
    325717: ('NPC_RHONIN', 'SAY_IRIS_XPLOSION_06'),
    325718: ('NPC_JAINA_PROUDMOORE', 'SAY_IRIS_XPLOSION_07'),
    325719: ('NPC_RHONIN', 'SAY_IRIS_XPLOSION_08'),
}

# Repliques ajoutees : {id: (temps 12.1.7, acteur VO, replique 12.1.7 apres
# laquelle la ligne est inseree dans la piste)}. Vide depuis le 2026-11-10 :
# 09 et 10 (plan 1130) rendaient la fin trop longue, la scene s'arrete apres
# « Et vous... vous en etes l'avenir » (08), comme la cinematique 12.1.7.
EXTRA_LINES = {}
# Fin de l'etirement apres la derniere replique (None : aucune).
END_ANCHOR = None

# Parole : pendant chaque replique, l'acteur visible du plan joue une
# animation de parole en boucle (la piste VO est portee par des acteurs
# invisibles, et les animations 12.1.7 sont calees sur la VO anglaise).
# Jaina : TalkSubdued sur le haut du corps et la machoire, a la place des
# gestes de parole 12.1.7 (60, 64, 65) ; Rhonin : EmoteTalk sur la
# machoire, ses gestes de canalisation restent.
SPEAKERS = {'NPC_JAINA_PROUDMOORE': 'c_Jaina_Blonde', 'NPC_RHONIN': 'c_Rhonin'}
TALK = {
    'c_Jaina_Blonde': {'anim': 1492, 'tracks': ('Animation_UpperBody', 'Animation_Jaw'),
                       'drop': {'Animation_UpperBody': {60, 64, 65}, 'Animation_Head': {60, 64, 65},
                                'Animation_LeftShoulder': {60, 64, 65}, 'Animation_RightShoulder': {60, 64, 65},
                                'Animation_Jaw': None}},
    'c_Rhonin': {'anim': 60, 'tracks': ('Animation_Jaw',), 'drop': {'Animation_Jaw': None}},
}

NO_WEAPONS = {64560}                # Jaina sans baton dans la scene

# Coupes avancees : {temps 12.1.7 de la coupe: decalage en s}, sur les cles
# Camera et Fade a cet instant. Vide : la coupe 1130 -> 1140 avancee de 2 s ne
# servait qu'a raccourcir la replique 10.
CUT_SHIFTS = {}

# Locales des durees de sous-titre (BroadcastTextDuration.Locale = CascLocaleBit,
# comme l'onglet Conversation d'EmeraldTools : ID = BroadcastText * 10 + locale)
DURATION_LOCALES = (1, 4)         # enUS, frFR
HASH_BROADCAST_TEXT_DURATION = 3678427948

# SpellVisual 12.1.7 absents du client 12.1.5 -> sort dont on prend le visuel
# Remplacement de SpellVisual par le visuel d'un sort : vide depuis que les
# visuels 12.1.7 sont recrees en hotfix (VISUAL_ROWS). Les substituts ne
# rendaient pas les FX de la cinematique (mains de Rhonin, portail).
VISUALS = {}

# Visuels 12.1.7 de la scene (190245 portail, 190273 largage, 190552 mains de
# Rhonin, 190554 Jaina emportee), recrees en hotfix avec leurs IDs Blizzard :
# SpellVisual, SpellVisualEvent, SpellVisualKit, SpellVisualKitEffect,
# SpellVisualKitModelAttach, un SpellVisualEffectName et un EdgeGlowEffect.
# Tous les modeles FX existent deja en 12.1.5. Lignes extraites de wago.tools
# (build 12.1.7.70740) dans ce JSON, pour generer sans reseau.
VISUAL_ROWS = os.path.join(SOURCE_DIR, 'spell_visuals_12_1_7.json')
MISSING_CURVES = {113380}           # Curve 12.1.7 absente : CurveID mis a 0

# Tables sans table hotfix dediee : hotfix_blob, champs dans l'ordre de
# DB2Metadata.h (parent compris). i = int32, I = uint32, h/H = int16/uint16,
# b = int8, f = float.
BLOB_TABLES = {
    'SpellVisualEvent': (3425193231, 'iiiiiiiiiii', [
        'StartEvent', 'EndEvent', 'StartMinOffsetMs', 'StartMaxOffsetMs', 'EndMinOffsetMs', 'EndMaxOffsetMs',
        'TargetType', 'SpellVisualKitID', 'Field_10_0_0_44649_008', 'Field_10_0_0_44649_009', 'SpellVisualID']),
    'SpellVisualKitEffect': (1181150530, 'iii', ['EffectType', 'Effect', 'ParentSpellVisualKitID']),
    'SpellVisualKitModelAttach': (4033975491, 'ffffffibiffffffffhhhiiiffHi', [
        'Offset_0', 'Offset_1', 'Offset_2', 'OffsetVariation_0', 'OffsetVariation_1', 'OffsetVariation_2',
        'SpellVisualEffectNameID', 'AttachmentID', 'PositionerID', 'Yaw', 'Pitch', 'Roll',
        'YawVariation', 'PitchVariation', 'RollVariation', 'Scale', 'ScaleVariation',
        'StartAnimID', 'AnimID', 'EndAnimID', 'AnimKitID', 'Flags', 'LowDefModelAttachID',
        'StartDelay', 'Field_9_0_1_33978_021', 'Field_11_0_0_54210_022', 'ParentSpellVisualKitID']),
    'EdgeGlowEffect': (2151089334, 'fffffffffifiIb', [
        'Duration', 'FadeIn', 'FadeOut', 'FresnelCoefficient', 'GlowRed', 'GlowGreen', 'GlowBlue', 'GlowAlpha',
        'GlowMultiplier', 'Flags', 'InitialDelay', 'CurveID', 'Priority', 'Field_12_1_0_68569_013']),
}

# Tables hotfix dediees : (table SQL, hash, {colonne SQL: colonne wago})
SQL_TABLES = {
    'SpellVisual': ('spell_visual', 4146370265, {
        'MissileCastOffset1': 'MissileCastOffset_0', 'MissileCastOffset2': 'MissileCastOffset_1',
        'MissileCastOffset3': 'MissileCastOffset_2', 'MissileImpactOffset1': 'MissileImpactOffset_0',
        'MissileImpactOffset2': 'MissileImpactOffset_1', 'MissileImpactOffset3': 'MissileImpactOffset_2'}),
    'SpellVisualKit': ('spell_visual_kit', 4102286043, {
        'FallbackSpellVisualKitId': 'FallbackSpellVisualKitID', 'Flags1': 'Flags_0', 'Flags2': 'Flags_1'}),
    'SpellVisualEffectName': ('spell_visual_effect_name', 48336690, {
        'Unknown901': 'Field_9_1_0_38549_014', 'Unknown1100': 'Field_11_0_0_54210_015'}),
}

MUSIC = {378066: 33415}             # musique de l'ancienne scene 46

# Bruitages de l'ancienne scene, aux temps de la timeline 12.1.7 (avant
# etirement) : (temps, SoundKit, description)
SFX = [
    (0.001, 33364, 'moteur du zeppelin'),
    (22.012, 33422, 'la bombe se decroche et siffle'),
    (48.892, 33360, 'explosion'),
    (48.892, 33424, 'explosion, souffle'),
]

REMOVED_SPELLS = (1319018,)         # CastSpell du _Director, sort 12.1.7


class BuildError(Exception):
    pass


# --------------------------------------------------------------------------
# Lecture et adaptation de la timeline
# --------------------------------------------------------------------------

def load_sources():
    files = sorted(f for f in os.listdir(SOURCE_DIR) if f.endswith('.lua') and f not in DROPPED_FILES)
    if not files:
        raise BuildError('aucun fichier dans %s' % SOURCE_DIR)
    return [(f, bs.read(os.path.join(SOURCE_DIR, f))) for f in files]


def add_extra_lines(sources):
    """Insere les repliques EXTRA_LINES dans la piste VO (avant etirement)."""
    out = []
    for name, code in sources:
        for bt, (t, vo, after) in EXTRA_LINES.items():
            m = re.search(r'\n(\t+)\{\[[\d.]+\] = \{broadcastTextID=btid\(%d\), target=\[\[([^\n]*?\\)%s\]\][^\n]*\n'
                          % (after, re.escape(vo)), code)
            if m:
                line = '%s{[%.3f] = {broadcastTextID=btid(%d), target=[[%s%s]], type=0, stereoAudio=true},},\n' % (
                    m.group(1), t, bt, m.group(2), vo)
                code = code[:m.end()] + line + code[m.end():]
        out.append((name, code))
    return out


def line_times(sources):
    """Temps de chaque BroadcastText dans la piste VO."""
    times = {}
    for name, code in sources:
        for t, bt in re.findall(r'\[(\d+\.\d+)\] = \{broadcastTextID=btid\((\d+)\)', code):
            times[int(bt)] = float(t)
    missing = set(LINES) - set(times)
    if missing:
        raise BuildError('repliques absentes de la timeline : %s' % sorted(missing))
    return times


def make_warp(times, texts):
    """Fonction lineaire par morceaux : l'intervalle entre deux repliques est
    allonge pour que la premiere se termine avant la suivante."""
    order = sorted(LINES, key=lambda bt: times[bt])
    old = [times[bt] for bt in order]
    if END_ANCHOR is not None and END_ANCHOR > old[-1]:
        order.append(None)          # ancre de fin : pas de replique
        old.append(END_ANCHOR)
    points = [(old[0], old[0])]     # (temps 12.1.7, temps etire)
    report = []
    for i in range(1, len(old)):
        need = texts[order[i - 1]]['duration'] + GAP
        span = max(old[i] - old[i - 1], need)
        start_new = points[-1][1]
        hold = HOLD_AFTER.get(order[i - 1])
        if hold and old[i - 1] < hold < old[i] and span > old[i] - old[i - 1]:
            # rien n'est ralenti avant hold : tout le temps ajoute va apres
            points.append((hold, start_new + hold - old[i - 1]))
        points.append((old[i], start_new + span))
        report.append((order[i - 1], old[i] - old[i - 1], span))

    def warp(t):
        if t <= points[0][0]:
            return t
        for (a, a2), (b, b2) in zip(points, points[1:]):
            if t <= b:
                return a2 + (t - a) * (b2 - a2) / (b - a)
        return points[-1][1] + (t - points[-1][0])
    return warp, report, points[-1][1] - points[-1][0]


def remove_property(code, prop, needle):
    """Retire une piste ["prop"] = { ... } qui contient needle."""
    pattern = re.compile(r'\t*\["%s"\] = \n(\t*)\{\n.*?\n\1\},\n' % re.escape(prop), re.S)
    out, count = [], 0
    pos = 0
    for m in pattern.finditer(code):
        if needle in m.group(0):
            out.append(code[pos:m.start()])
            pos = m.end()
            count += 1
    out.append(code[pos:])
    return ''.join(out), count


def adapt(name, code, resolver, actors, broadcast, warp):
    used = {'actors': 0, 'lines': 0, 'visuals': 0, 'music': 0, 'spells': 0}

    def actor_sub(m):
        cid = int(m.group(1))
        if cid not in actors:
            return m.group(0)
        used['actors'] += 1
        entry, info = actors[cid]
        return 'creatureID=cid(%d), creatureDisplaySetIndex=0, creatureDisplayInfoID=cdiid(%d)' % (entry, info['display'])
    code = re.sub(r'creatureID=cid\((\d+)\), creatureDisplaySetIndex=0, creatureDisplayInfoID=cdiid\(0\)', actor_sub, code)

    def line_sub(m):
        bt = int(m.group(1))
        if bt not in broadcast:
            raise BuildError('%s : BroadcastText %d sans equivalent' % (name, bt))
        used['lines'] += 1
        return 'btid(%d)' % broadcast[bt]
    code = re.sub(r'btid\((\d+)\)', line_sub, code)

    def visual_sub(m):
        v = int(m.group(1))
        if v not in VISUALS:
            return m.group(0)
        used['visuals'] += 1
        return 'svid(%d)' % resolver.visual(VISUALS[v])
    code = re.sub(r'svid\((\d+)\)', visual_sub, code)

    def music_sub(m):
        used['music'] += 1
        return 'skid(%d)' % MUSIC[int(m.group(1))]
    code = re.sub(r'skid\((%s)\)' % '|'.join(map(str, MUSIC)), music_sub, code)

    for spell in REMOVED_SPELLS:
        code, n = remove_property(code, 'CastSpell', 'sid(%d)' % spell)
        used['spells'] += n

    code = re.sub(r'\[(\d+\.\d+)\] =', lambda m: '[%.3f] =' % warp(float(m.group(1))), code)
    return code, used


ANIM_EVENT = ('\t\t\t\t\t\t{["props"] = {animID=adid(%d), variation=0, looping=true, speed=1.000, randomSpeed=false, '
              'randomSpeedRangeStart=0.000, randomSpeedRangeEnd=0.000, startTime=0.000, randomStartTime=false, '
              'randomStartTimeRangeStart=0.000, randomStartTimeRangeEnd=0.000, blendIn=0.300, blendOut=0.400, '
              'blendWeight=1.000},\n\t\t\t\t\t\t [%.3f] = {},\n\t\t\t\t\t\t [%.3f] = {},},\n')
EVENT_RE = re.compile(r'\t\t\t\t\t\t\{\["props"\] = \{animID=adid\((\d+)\)[^\n]*\n(?:\t\t\t\t\t\t \[[\d.]+\] = \{\},(?:\},)?\n)+')
PROP_RE = re.compile(r'\t\t\t\t\["([^"]+)"\] = \n\t\t\t\t\{\n.*?\n\t\t\t\t\},\n', re.S)


def visible_windows(props):
    """Intervalles ou l'acteur est visible, d'apres sa piste Fade."""
    fade = re.search(r'\t\t\t\t\["Fade"\] = \n\t\t\t\t\{\n(.*?)\n\t\t\t\t\},\n', props, re.S)
    if not fade:
        return []
    keys = sorted((float(t), float(a)) for t, a in re.findall(r'\{\[([\d.]+)\] = \{alpha=([\d.]+)', fade.group(1)))
    windows = []
    for (t, a), nxt in zip(keys, keys[1:] + [(1e9, 0)]):
        if a > 0 and nxt[0] > t:
            windows.append((t, nxt[0]))
    return windows


def add_talk(name, code, speech):
    """Pistes de parole : speech = [(acteur, debut, fin)] en temps etire."""
    count = 0

    def actor_sub(m):
        nonlocal count
        actor, props = m.group(1), m.group(2) + '\n'
        rule = TALK[actor]
        spans = []
        for start, end in visible_windows(props):
            for who, a, b in speech:
                if who == actor and min(end, b) - max(start, a) > 0.2:
                    spans.append((max(start, a), min(end, b)))
        drop = rule['drop']

        def prop_sub(pm):
            track = pm.group(1)
            if track not in drop:
                return pm.group(0)
            ids = drop[track]
            return EVENT_RE.sub(lambda em: '' if ids is None or int(em.group(1)) in ids else em.group(0), pm.group(0))
        props = PROP_RE.sub(prop_sub, props)
        for track in rule['tracks']:
            events = ''.join(ANIM_EVENT % (rule['anim'], a, b) for a, b in spans)
            if not events:
                continue
            count += len(spans)
            block = re.search(r'\t\t\t\t\["%s"\] = \n\t\t\t\t\{\n\t\t\t\t\t\["events"\] = \n\t\t\t\t\t\{\n' % track, props)
            if block:
                props = props[:block.end()] + events + props[block.end():]
            else:
                props += ('\t\t\t\t["%s"] = \n\t\t\t\t{\n\t\t\t\t\t["events"] = \n\t\t\t\t\t{\n%s\t\t\t\t\t},\n\t\t\t\t},\n'
                          % (track, events))
        return '\n\t\t["%s"] = \n\t\t{\n\t\t\t["properties"] = \n\t\t\t{\n%s\t\t\t},\n\t\t},' % (actor, props)

    code = re.sub(r'\n\t\t\["(%s)"\] = \n\t\t\{\n\t\t\t\["properties"\] = \n\t\t\t\{\n(.*?)\n\t\t\t\},\n\t\t\},'
                  % '|'.join(TALK), actor_sub, code, flags=re.S)
    return code, count


# Mise en place a la tour : Jaina, Rhonin et le portail aux positions du
# header (JainaPoint05, RhoninPoint02, PortalPoint03). Depuis le 2026-11-10,
# ce sont les places de la cinematique 12.1.7 : la similitude ci-dessous est
# alors neutre et les cameras gardent leurs reglages Blizzard (des positions
# relevees ailleurs dans la tour, 7 m entre Jaina et Rhonin au lieu de 14,
# cassaient plusieurs plans : plafond, camera dans le portail). Si le header
# change, tout ce qui est dans les plans de la tour suit : Rhonin par la
# similitude, cameras, cibles, lumieres et reperes de regard par le
# personnage le plus proche. Jaina ne marche plus : place et orientation
# fixes, animations retirees (la parole est ajoutee par TALK), sauf au plan
# 1140 ou Rhonin la pousse vers le portail. Les plans exterieurs (zeppelin,
# bombe, ilot) ne bougent pas.
TOWER_SHOTS = {'1030', '1040', '1050', '1060', '1077', '1080', '1090', '1100', '1110', '1120',
               '1130', '1140', '1150'}
JAR_RHONIN = complex(-3767.949, -4451.371)      # c_Rhonin, plans 1110 / 1130
JAR_JAINA = complex(-3760.755, -4439.067)       # c_Jaina_Blonde, plan 1110
JAR_PORTAL = complex(-3759.495, -4437.887)      # fx_Portal_Arcane, plan 1140
JAINA_ACTOR = 'c_Jaina_Blonde'
PUSH_SHOT = '1140'
JAINA_STILL_DROP = ('MoveSpline', 'FacingTarget', 'AnimKit')   # plus toutes les pistes Animation_*
REMOVED_ACTORS = ('fx_Portal_',)                # portail ouvert a la fin en 12.1.7
# Fichiers 12.1.7 ecartes. Vide : Prop_Window (encadrement de fenetre derriere
# Rhonin) va avec les cameras 12.1.7, retablies le 2026-11-10.
DROPPED_FILES = set()
# Distance (m, plan 12.1.7) en deca de laquelle un acteur suit le personnage le
# plus proche : camera (plans par-dessus l'epaule), autres (cibles, lumieres,
# reperes de regard).
FOLLOW_REACH_CAMERA = 8.0
FOLLOW_REACH = 5.0

POS_RE = re.compile(r'(?<!targetOffset=\{)position=\{x=(-?[\d.]+), y=(-?[\d.]+), z=(-?[\d.]+)\}, yaw=(-?[\d.]+)')
ACTOR_RE = re.compile(r'\n\t\t\["([^"]+)"\] = \n\t\t\{\n\t\t\t\["properties"\] = \n\t\t\t\{\n(.*?)\n\t\t\t\},\n\t\t\},', re.S)


def tower_frame(resolver):
    import cmath
    rx, ry, rz, _ = resolver.position('RhoninPoint02')
    jx, jy, jz, jo = resolver.position('JainaPoint05')
    px, py, _, _ = resolver.position('PortalPoint03')
    rhonin, jaina, portal = complex(rx, ry), complex(jx, jy), complex(px, py)
    k = (jaina - rhonin) / (JAR_JAINA - JAR_RHONIN)
    return {'k': k, 'rot': k / abs(k), 'deg': math.degrees(cmath.phase(k)), 'rhonin': rhonin,
            'jaina': jaina, 'jaina_z': jz, 'rhonin_z': rz, 'jaina_yaw': math.degrees(jo), 'portal': portal}


def norm_deg(a):
    return (a + 180) % 360 - 180


def relocate(name, code, frame):
    """Plans de la tour : Jaina a sa place fixe, Rhonin par la similitude, et
    tout le reste (cameras, cibles, lumieres, reperes de regard) suit le
    personnage le plus proche en gardant son decalage (tourne, sans echelle),
    ou par la similitude s'il est loin de tout personnage."""
    shot = re.search(r'Shot_(\d+)', name)
    if not shot or shot.group(1) not in TOWER_SHOTS:
        return code, 0
    shot = shot.group(1)
    S = lambda p: frame['rhonin'] + frame['k'] * (p - JAR_RHONIN)

    def first(props):
        m = POS_RE.search(props)
        return (complex(float(m.group(1)), float(m.group(2))), float(m.group(3))) if m else (None, None)

    # Personnages du plan : position 12.1.7 -> nouvelle position
    characters = []
    for m in ACTOR_RE.finditer(code):
        if m.group(1).startswith('c_'):
            p, _ = first(m.group(2))
            if p is not None:
                pinned = m.group(1) == JAINA_ACTOR and shot != PUSH_SHOT
                characters.append((p, frame['jaina'] if pinned else S(p)))
    count = 0

    def move(props, fn, dyaw):
        def sub(m):
            p = complex(float(m.group(1)), float(m.group(2)))
            q, z = fn(p, float(m.group(3)))
            return 'position={x=%.3f, y=%.3f, z=%.3f}, yaw=%.3f' % (q.real, q.imag, z, norm_deg(float(m.group(4)) + dyaw))
        return POS_RE.sub(sub, props)

    def follow(p0, reach):
        """Transformation d'un acteur dont la premiere position est p0."""
        if characters:
            jar, new = min(characters, key=lambda c: abs(c[0] - p0))
            if abs(jar - p0) <= reach:
                return lambda p, z: (new + frame['rot'] * (p - jar), z)
        return lambda p, z: (S(p), z)

    def actor_sub(m):
        nonlocal count
        actor, props = m.group(1), m.group(2) + '\n'
        if actor.startswith(REMOVED_ACTORS):
            count += 1
            return ''
        count += 1
        p0, z0 = first(props)
        if actor == JAINA_ACTOR and shot != PUSH_SHOT:
            props = PROP_RE.sub(lambda pm: '' if pm.group(1).startswith('Animation_') or pm.group(1) in JAINA_STILL_DROP
                                else pm.group(0), props)
            props = POS_RE.sub(lambda pm: 'position={x=%.3f, y=%.3f, z=%.3f}, yaw=%.3f' % (
                frame['jaina'].real, frame['jaina'].imag, frame['jaina_z'], norm_deg(frame['jaina_yaw'])), props)
        elif actor == JAINA_ACTOR:
            # Poussee de Rhonin (plan 1140) : la mise en place 12.1.7 telle quelle
            # (Jaina y est 2 m plus loin du portail que dans les autres plans ;
            # l'epingler a sa place decalait la camera dans le portail).
            props = move(props, lambda p, z: (S(p), z), frame['deg'])
        elif actor.startswith('c_'):
            # Rhonin garde ses places 12.1.7 plan par plan (1030 et 1080 compris) :
            # les cameras de ces plans sont reglees sur elles.
            props = move(props, lambda p, z: (S(p), z), frame['deg'])
        elif p0 is not None:
            reach = FOLLOW_REACH_CAMERA if actor == '_Camera' else FOLLOW_REACH
            props = move(props, follow(p0, reach), frame['deg'])
        return '\n\t\t["%s"] = \n\t\t{\n\t\t\t["properties"] = \n\t\t\t{\n%s\t\t\t},\n\t\t},' % (actor, props)

    return ACTOR_RE.sub(actor_sub, code), count


def shift_cuts(code, warp):
    """Deplace les cles Camera et Fade des coupes CUT_SHIFTS (temps etires)."""
    count = 0
    for t, delta in CUT_SHIFTS.items():
        key = '[%.3f] =' % warp(t)
        new = '[%.3f] =' % (warp(t) + delta)

        def prop_sub(pm):
            nonlocal count
            if pm.group(1) not in ('Camera', 'Fade'):
                return pm.group(0)
            count += pm.group(0).count(key)
            return pm.group(0).replace(key, new)
        code = PROP_RE.sub(prop_sub, code)
    return code, count


def sfx_file(warp):
    events = '\n'.join(
        '\t\t\t\t\t\t{["props"] = {soundKitID=skid(%d), stereoAudio=true, looping=false, sourceActor=""},\n'
        '\t\t\t\t\t\t [%.3f] = {},}, -- %s' % (kit, warp(t), what) for t, kit, what in SFX)
    return ('-- Emerald : bruitages de l ancienne scene 46 (la piste SFX 12.1.7 est vide).\n'
            'SceneTimelineAddFileData([[Emerald_Theramore_Explosion_SFX]], \n{\n\t["actors"] = \n\t{\n'
            '\t\t["SFX"] = \n\t\t{\n\t\t\t["properties"] = \n\t\t\t{\n\t\t\t\t["SoundKit"] = \n\t\t\t\t{\n'
            '\t\t\t\t\t["events"] = \n\t\t\t\t\t{\n%s\n\t\t\t\t\t},\n\t\t\t\t},\n\t\t\t},\n\t\t},\n\t},\n})\n' % events)


# Portail de Rhonin, deja ouvert pendant toute la scene (il l'a ouvert dans
# les sequences d'avant) : a la fin, Rhonin ne fait qu'y pousser Jaina. Le
# portail que la cinematique 12.1.7 ouvre a la fin (acteurs fx_Portal_*) est
# retire (RELOCATE), le portail vers Hurlevent aussi. C'est le meme visuel :
# SpellVisual 190245 (portails mage bleu et violet), joue en etat sur un
# acteur invisible. Position : PortalPoint03 du header, releve en jeu ; le
# visuel est porte 2 m au-dessus du sol, comme fx_Portal_Arcane en 12.1.7.
PORTAL = {
    'position': 'PortalPoint03',
    'visual': 190245,
    'height': 2.0,
    'scale': 1.0,
    'bunny': 120271,            # Invisible Bunny (IGC), deja utilise par la scene
    # Le portail est coupe pendant les plans dont la camera passe a moins de
    # hide_near m de lui (plans 1050 et 1150 : la camera etait dans le portail,
    # absent de ces plans en 12.1.7).
    'hide_near': 3.0,
}


def portal_hidden(files, center, end_time):
    """Intervalles (temps etires) des plans dont la camera passe trop pres du portail."""
    code = ''.join(c for _, c in files)
    cuts = [(float(t), shot) for t, shot in re.findall(
        r'\{\[([\d.]+)\] = \{cameraModeID=cmid\(\d+\), position=\[\[[^\n]*?_Shot_(\d+)_IGC', code)]
    cuts.sort()
    hidden = []
    for (t, shot), nxt in zip(cuts, cuts[1:] + [(end_time, None)]):
        i = code.find('SceneTimelineAddFileData([[12.1.7_[JAR]_Shot_%s_IGC' % shot)
        cam = ACTOR_RE.search(code[code.find('["_Camera"]', i) - 4:]) if i >= 0 else None
        if not cam:
            continue
        near = min(math.dist(tuple(map(float, q)), center) for q in
                   re.findall(r'position=\{x=([-\d.]+), y=([-\d.]+), z=([-\d.]+)', cam.group(2)))
        if near < PORTAL['hide_near'] and nxt[0] > t:
            if hidden and abs(hidden[-1][1] - t) < 1e-6:
                hidden[-1] = (hidden[-1][0], nxt[0])
            else:
                hidden.append((t, nxt[0]))
    return hidden


def props_file(resolver, end_time, files=()):
    x, y, z, o = resolver.position(PORTAL['position'])
    z += PORTAL['height']
    hidden = portal_hidden(files, (x, y, z), end_time)
    shown, start = [], 0.1
    for a, b in hidden:
        if a > start:
            shown.append((start, a))
        start = max(start, b)
    if end_time > start:
        shown.append((start, end_time))
    yaw = math.degrees(o)
    if yaw > 180:
        yaw -= 360

    def prop(name, events):
        return ('\t\t\t\t["%s"] = \n\t\t\t\t{\n\t\t\t\t\t["events"] = \n\t\t\t\t\t{\n%s\t\t\t\t\t},\n\t\t\t\t},\n'
                % (name, ''.join('\t\t\t\t\t\t' + e + '\n' for e in events)))
    props = prop('GroundSnap', ['{[0.000] = {snap=false},},'])
    props += prop('Transform', ['{[0.000] = {transform={position={x=%.3f, y=%.3f, z=%.3f}, yaw=%.3f, pitch=0.000, '
                                'roll=0.000}},},' % (x, y, z, yaw)])
    props += prop('Scale', ['{[0.000] = {scale=%.3f, duration=0.000},},' % PORTAL['scale']])
    props += prop('Appearance', ['{[0.000] = {creatureID=cid(%d), creatureDisplaySetIndex=0, creatureDisplayInfoID=cdiid(0), '
                                 'fileDataID=fid(0), wmoGameObjectDisplayID=gdi(0), itemID=iid(0), showItemVisual=false, '
                                 'isPlayerClone=false, isPlayerCloneNative=false, playerSummon=false, '
                                 'dragonRidingMount=false, playerGroupIndex=0, smoothPhase=false},},' % PORTAL['bunny']])
    events = []
    for a, b in shown:
        events += ['{["props"] = {spellVisualID=svid(%d), target=""},' % PORTAL['visual'],
                   ' [%.3f] = {},' % a, ' [%.3f] = {},},' % b]
    props += prop('PlaySpellState', events)
    return ('-- Emerald : portail de Rhonin, ouvert pendant toute la scene.\n'
            'SceneTimelineAddFileData([[Emerald_Theramore_Explosion_Portal]], \n{\n\t["actors"] = \n\t{\n'
            '\t\t["fx_Portal_Rhonin"] = \n\t\t{\n\t\t\t["properties"] = \n\t\t\t{\n' + props + '\t\t\t},\n\t\t},\n'
            '\t},\n})\n')


def actors_file(actors):
    rows = []
    for cid, (entry, info) in sorted(actors.items()):
        fields = []
        if info['name']:
            fields.append('name = %s' % bs.lua_string(info['name']))
        if info['equip'] and any(info['equip']) and entry not in NO_WEAPONS:
            fields.append('equip = { %d, %d, %d }' % tuple(info['equip']))
        rows.append('\t[%d] = { %s },' % (entry, ', '.join(fields)))
    rows = sorted(set(rows))
    return '''-- Emerald : PNJ du serveur dans la timeline.
-- Le client ne connait ni le nom ni les armes de ces PNJ (absents de
-- Creature.db2) ; l apparence est deja dans les cles Appearance. Ce script
-- passe apres les bibliotheques Timeline (packages 3189, 3190) et avant
-- SceneTimelineCreate, lance en fin de chargement par Timeline Main.
EmeraldTimelineActors =
{
%s
}

EmeraldTimelineSpawnActor = EmeraldTimelineSpawnActor or SceneTimelineSpawnActor
function SceneTimelineSpawnActor(createData)
	local info = EmeraldTimelineActors[createData.creatureID]
	if info and info.name then
		createData.name = info.name
	end
	local actor = EmeraldTimelineSpawnActor(createData)
	if info and info.equip then
		actor:EquipWeapon(WeaponSlot.MainHand, info.equip[1])
		actor:EquipWeapon(WeaponSlot.OffHand, info.equip[2])
		actor:EquipWeapon(WeaponSlot.Ranged, info.equip[3])
	end
	return actor
end
''' % '\n'.join(rows)


def split_lines(code):
    """Morceaux de SceneScriptText : le client concatene la chaine telle
    quelle, on coupe donc entre deux lignes, sans rien ajouter."""
    chunks, chunk = [], ''
    for line in code.splitlines(keepends=True):
        if len(line) > CHUNK_MAX_CHARS:
            raise BuildError('ligne de %d caracteres' % len(line))
        if len(chunk) + len(line) > CHUNK_MAX_CHARS:
            chunks.append(chunk)
            chunk = ''
        chunk += line
    if chunk:
        chunks.append(chunk)
    return chunks


# --------------------------------------------------------------------------
# Visuels 12.1.7 en hotfix
# --------------------------------------------------------------------------

def pack_blob(fmt, row, columns):
    import struct
    out = b''
    for code, column in zip(fmt, columns):
        value = row[column]
        out += struct.pack('<' + code, float(value) if code == 'f' else int(value))
    return '0x' + out.hex().upper()


def visual_sql(db):
    """SQL des visuels 12.1.7 et liste (hash, id) pour hotfix_data."""
    with open(VISUAL_ROWS, encoding='utf-8') as f:
        rows = json.load(f)
    for row in rows['EdgeGlowEffect']:
        if int(row['CurveID']) in MISSING_CURVES:
            row['CurveID'] = '0'
    lines, entries = [], []
    w = lines.append
    for table, (sql_table, table_hash, renames) in SQL_TABLES.items():
        data = rows[table]
        if not data:
            continue
        columns = [c for (c,) in db.query("SELECT column_name FROM information_schema.columns WHERE table_schema = '%s' "
                                          "AND table_name = '%s' ORDER BY ordinal_position" % (db.hotfixes, sql_table))]
        values = []
        for row in data:
            vals = []
            for column in columns:
                if column == 'VerifiedBuild':
                    vals.append('-1')
                    continue
                source = renames.get(column, column)
                if source not in row:
                    raise BuildError('%s : colonne %s absente des lignes 12.1.7' % (sql_table, column))
                vals.append(row[source])
            values.append('(%s)' % ', '.join(vals))
            entries.append((table_hash, int(row['ID'])))
        ids = ', '.join(r['ID'] for r in data)
        w('-- %s.db2' % table)
        w('DELETE FROM `%s` WHERE `ID` IN (%s);' % (sql_table, ids))
        w('INSERT INTO `%s` (%s) VALUES' % (sql_table, ','.join('`%s`' % c for c in columns)))
        w(bs.join_rows(values))
        w('')
    for table, (table_hash, fmt, columns) in BLOB_TABLES.items():
        data = rows[table]
        if not data:
            continue
        ids = ', '.join(r['ID'] for r in data)
        w('-- %s.db2 (hotfix_blob : %s)' % (table, ', '.join(columns)))
        w("DELETE FROM `hotfix_blob` WHERE `TableHash` = %d AND `RecordId` IN (%s) AND `locale` = 'frFR';" % (table_hash, ids))
        w('INSERT INTO `hotfix_blob` (`TableHash`,`RecordId`,`locale`,`Blob`,`VerifiedBuild`) VALUES')
        w(bs.join_rows(["(%d, %s, 'frFR', %s, -1)" % (table_hash, r['ID'], pack_blob(fmt, r, columns)) for r in data]))
        w('')
        entries += [(table_hash, int(r['ID'])) for r in data]
    return lines, entries


# --------------------------------------------------------------------------
# Generation
# --------------------------------------------------------------------------

def check_manual_edits(db, force):
    if not os.path.exists(LAST_BUILD):
        return
    with open(LAST_BUILD, encoding='utf-8') as f:
        last = {int(k): v for k, v in json.load(f).items()}
    rows = db.query('SELECT `ID`, `Name`, `Script` FROM `%s`.`scene_script_text` WHERE `ID` BETWEEN %d AND %d'
                    % (db.hotfixes, SCRIPT_FIRST, SCRIPT_LAST))
    report = []
    for script_id, name, script in rows:
        before = last.get(int(script_id))
        if before is None or before == script:
            continue
        diff = difflib.unified_diff(before.split('\n'), script.split('\n'), lineterm='', n=0)
        report.append('%s (%s) :\n    %s' % (name, script_id, '\n    '.join(d for d in diff if not d.startswith(('---', '+++')))))
    if report and not force:
        raise BuildError('scripts modifies en base depuis la derniere generation (ou --force) :\n' + '\n'.join(report))


def build(date, force):
    db = bs.Database()
    try:
        check_manual_edits(db, force)
        resolver = bs.Resolver(db)
        resolver.next_broadcast = BROADCAST_FIRST
        bs.BROADCAST_LAST = BROADCAST_LAST      # borne verifiee par Resolver.text
        sources = add_extra_lines(load_sources())

        actors = {cid: (resolver.const(npc), resolver.actor(resolver.const(npc))) for cid, npc in ACTORS.items()}
        texts = {bt: resolver.text(npc, say) for bt, (npc, say) in LINES.items()}
        if resolver.next_broadcast > BROADCAST_LAST + 1:
            raise BuildError('plage BroadcastText epuisee')
        broadcast = {bt: t['id'] for bt, t in texts.items()}
        times = line_times(sources)
        warp, report, added = make_warp(times, texts)
        speech = []
        for bt, (npc, _) in LINES.items():
            start = warp(times[bt])
            speech.append((SPEAKERS[npc], start, start + texts[bt]['duration']))
        visuals = visual_sql(db)
        frame = tower_frame(resolver)
    finally:
        db.close()

    files, total = [], {}
    for name, code in sources:
        code, used = adapt(name, code, resolver, actors, broadcast, warp)
        code, used['moved'] = relocate(name, code, frame)
        code, used['talk'] = add_talk(name, code, speech)
        code, used['cuts'] = shift_cuts(code, warp)
        for k, v in used.items():
            total[k] = total.get(k, 0) + v
        files.append((name, code))
    stale = [r'cid\((?:%s)\)' % '|'.join(map(str, ACTORS)), r'btid\(325\d+\)',
             r'sid\((?:%s)\)' % '|'.join(map(str, REMOVED_SPELLS))]
    if VISUALS:
        stale.append(r'svid\((?:%s)\)' % '|'.join(map(str, VISUALS)))
    left = [(n, m) for n, c in files for m in re.findall('(?:%s)' % '|'.join(stale), c)]
    if left:
        raise BuildError('references 12.1.7 restantes : %s' % left[:10])
    files.append(('32_Emerald_SFX.lua', sfx_file(warp)))
    end_time = max(float(t) for _, c in files for t in re.findall(r'\["End"\] = \n\t+\{\n\t+\["events"\] = \n\t+\{\n\t+\{\[(\d+\.\d+)\]', c))
    files.append(('33_Emerald_Portal.lua', props_file(resolver, end_time, files)))
    files.insert(0, ('00_Emerald_Actors.lua', actors_file(actors)))

    scripts, members = [], []
    next_script = SCRIPT_FIRST
    order = 1
    for child in TIMELINE_PACKAGES:
        members.append({'script': 0, 'child': child, 'order': order})
        order += 1
    for name, code in files:
        chunks = split_lines(code)
        head = next_script
        # Le nom du SceneScript doit etre celui de SceneTimelineAddFileData :
        # SceneTimelineFindScriptContext nomme les acteurs d'apres le script
        # en cours (scene:GetCurrentContext), et toutes les references
        # ("12.1.7_[JAR]_Shot_1010_IGC\_Camera" : cameras, cibles, accroches)
        # passent par ce nom. Un autre nom laisse la timeline sans camera.
        data_name = re.search(r'SceneTimelineAddFileData\(\[\[(.*?)\]\]', code)
        label = data_name.group(1) if data_name else 'Emerald - Theramore Explosion - ' + re.sub(r'^\d+_', '', name[:-4])
        for i, chunk in enumerate(chunks):
            scripts.append({'id': next_script, 'first': 0 if i == 0 else head,
                            'next': next_script + 1 if i + 1 < len(chunks) else 0,
                            'name': label if i == 0 else '[%d] %s' % (i, label), 'code': chunk})
            next_script += 1
        members.append({'script': head, 'child': 0, 'order': order})
        order += 1
    if next_script > SCRIPT_LAST + 1:
        raise BuildError('plage SceneScript epuisee')
    for i, m in enumerate(members):
        m['id'] = MEMBER_FIRST + i

    write_hotfixes(date, texts, scripts, members, report, added, visuals)
    write_world(date)
    with open(LAST_BUILD, 'w', encoding='utf-8') as f:
        json.dump({str(s['id']): s['code'] for s in scripts}, f, ensure_ascii=False, indent=0)
    return files, scripts, members, total, report, added


def write_hotfixes(date, texts, scripts, members, report, added, visuals):
    visual_lines, visual_entries = visuals
    texts = sorted(texts.values(), key=lambda t: t['id'])
    out = []
    w = out.append
    w('-- ============================================================================')
    w('-- Chute de Theramore : scene de l explosion (scene 46), reprise de la')
    w('-- cinematique 12.1.7 « 12.1.7_[JAR]_Jaina_and_Rhonin_IGC » (package 5144)')
    w('--')
    w('-- FICHIER GENERE par sql/custom/scenes/build_timeline_scenes.py : ne pas le')
    w('-- modifier a la main, modifier le generateur (ou creature_text) et relancer.')
    w('--')
    w('--   SceneScriptPackage %d : enfants 3189 et 3190 (Timeline), puis un script' % SCENE_PACKAGE)
    w('--     par fichier de timeline/theramore_explosion/')
    w('--   BroadcastText %d a %d : SAY_IRIS_XPLOSION_01 a 08 (creature_text)' % (texts[0]['id'], texts[-1]['id']))
    w('--   Timeline allongee de %.2f s pour les voix francaises :' % added)
    for bt, old, new in report:
        w('--     apres %d : %.2f s -> %.2f s' % (bt, old, new))
    w('-- ============================================================================')
    w('')
    w('SET @HASH_BROADCAST_TEXT        := %d;' % bs.HASH_BROADCAST_TEXT)
    w('SET @HASH_SCENE_SCRIPT          := %d;' % bs.HASH_SCENE_SCRIPT)
    w('SET @HASH_SCENE_SCRIPT_TEXT     := %d;' % bs.HASH_SCENE_SCRIPT_TEXT)
    w('SET @HASH_SCENE_SCRIPT_PACKAGE  := %d;' % bs.HASH_SCENE_SCRIPT_PACKAGE)
    w('SET @HASH_SCENE_SCRIPT_MEMBER   := %d;' % bs.HASH_SCENE_SCRIPT_MEMBER)
    w("SET @UNIQUE_ID := TO_DAYS('%s');" % date.replace('_', '-'))
    w('')
    w('-- BroadcastText.db2')
    w('DELETE FROM `broadcast_text` WHERE `ID` BETWEEN %d AND %d;' % (BROADCAST_FIRST, BROADCAST_LAST))
    w('INSERT INTO `broadcast_text` (`Text`,`Text1`,`ID`,`LanguageID`,`ConditionID`,`EmotesID`,`Flags`,`ChatBubbleDurationMs`,'
      '`VoiceOverPriorityID`,`SoundKitID1`,`SoundKitID2`,`EmoteID1`,`EmoteID2`,`EmoteID3`,`EmoteDelay1`,`EmoteDelay2`,'
      '`EmoteDelay3`,`VerifiedBuild`) VALUES')
    w(bs.join_rows([('(%s, %s, %d, 0, 0, 0, %d, %d, 0, %d, %d, 0, 0, 0, 0, 0, 0, -1)'
                     % (bs.sql_string(t['text']), bs.sql_string(t['text']), t['id'], BROADCAST_FLAGS,
                        round(t['duration'] * 1000), t['sound'], t['sound']),
                     '%d groupe %d' % (t['entry'], t['group'])) for t in texts]))
    w('')
    w("DELETE FROM `broadcast_text_locale` WHERE `ID` BETWEEN %d AND %d AND `locale` = 'frFR';" % (BROADCAST_FIRST, BROADCAST_LAST))
    w('INSERT INTO `broadcast_text_locale` (`ID`,`locale`,`Text_lang`,`Text1_lang`,`VerifiedBuild`)')
    w("SELECT `ID`, 'frFR', `Text`, `Text1`, -1 FROM `broadcast_text` WHERE `ID` BETWEEN %d AND %d;" % (BROADCAST_FIRST, BROADCAST_LAST))
    w('')
    w('-- BroadcastTextDuration.db2 : sans duree, le client garde un sous-titre affiche')
    w('-- jusqu au suivant ou a la fin de la scene (la derniere replique restait).')
    w('DELETE FROM `broadcast_text_duration` WHERE `BroadcastTextID` BETWEEN %d AND %d;' % (BROADCAST_FIRST, BROADCAST_LAST))
    w('INSERT INTO `broadcast_text_duration` (`ID`,`Locale`,`Duration`,`BroadcastTextID`,`VerifiedBuild`) VALUES')
    w(bs.join_rows(['(%d, %d, %d, %d, -1)' % (t['id'] * 10 + loc, loc, round(t['duration'] * 1000), t['id'])
                    for t in texts for loc in DURATION_LOCALES]))
    w('')
    w('-- SceneScriptPackage.db2')
    w('DELETE FROM `scene_script_package` WHERE `ID` = %d;' % SCENE_PACKAGE)
    w('INSERT INTO `scene_script_package` (`ID`,`Name`,`Flags`,`Unknown915`,`VerifiedBuild`) VALUES')
    w('(%d, %s, 0, 1, -1);' % (SCENE_PACKAGE, bs.sql_string(SCENE_NAME)))
    w('')
    w('-- SceneScriptPackageMember.db2 (hotfix_blob)')
    w('DELETE FROM `hotfix_blob` WHERE `TableHash` = @HASH_SCENE_SCRIPT_MEMBER AND `RecordId` BETWEEN %d AND %d;' % (MEMBER_FIRST, MEMBER_LAST))
    w('INSERT INTO `hotfix_blob` (`TableHash`,`RecordId`,`locale`,`Blob`,`VerifiedBuild`) VALUES')
    names = {s['id']: s['name'] for s in scripts}
    w(bs.join_rows([("(@HASH_SCENE_SCRIPT_MEMBER, %d, 'frFR', %s, -1)"
                     % (m['id'], bs.blob_member(SCENE_PACKAGE, m['script'], m['child'], m['order'])),
                     'ordre %d, %s' % (m['order'], 'package %d' % m['child'] if m['child'] else names[m['script']]))
                    for m in members]))
    w('')
    w('-- SceneScript.db2 + SceneScriptText.db2')
    w('DELETE FROM `scene_script` WHERE `ID` BETWEEN %d AND %d;' % (SCRIPT_FIRST, SCRIPT_LAST))
    w('INSERT INTO `scene_script` (`ID`,`FirstSceneScriptID`,`NextSceneScriptID`,`Unknown915`,`VerifiedBuild`) VALUES')
    w(bs.join_rows(['(%d, %d, %d, 1, -1)' % (s['id'], s['first'], s['next']) for s in scripts]))
    w('')
    w('DELETE FROM `scene_script_text` WHERE `ID` BETWEEN %d AND %d;' % (SCRIPT_FIRST, SCRIPT_LAST))
    w('INSERT INTO `scene_script_text` (`ID`,`Name`,`Script`,`VerifiedBuild`) VALUES')
    w(bs.join_rows(['(%d, %s, %s, -1)' % (s['id'], bs.sql_string(s['name']), bs.sql_string(s['code'])) for s in scripts]))
    w('')
    w('-- ----------------------------------------------------------------------------')
    w('-- Visuels 12.1.7 de la scene (IDs Blizzard, absents du client 12.1.5)')
    w('-- ----------------------------------------------------------------------------')
    out.extend(visual_lines)
    w('-- hotfix_data (Id neuf a chaque passage, sinon le client garde son cache)')
    w('SET @HOTFIX_ID := (SELECT IFNULL(MAX(`Id`), 0) + 1 FROM `hotfix_data`);')
    w('DELETE FROM `hotfix_data` WHERE (`TableHash` = @HASH_BROADCAST_TEXT AND `RecordId` BETWEEN %d AND %d)' % (BROADCAST_FIRST, BROADCAST_LAST))
    w('    OR (`TableHash` = %d AND `RecordId` BETWEEN %d AND %d)' % (HASH_BROADCAST_TEXT_DURATION, BROADCAST_FIRST * 10, BROADCAST_LAST * 10 + 9))
    w('    OR (`TableHash` = @HASH_SCENE_SCRIPT_PACKAGE AND `RecordId` = %d)' % SCENE_PACKAGE)
    w('    OR (`TableHash` = @HASH_SCENE_SCRIPT_MEMBER AND `RecordId` BETWEEN %d AND %d)' % (MEMBER_FIRST, MEMBER_LAST))
    w('    OR (`TableHash` = @HASH_SCENE_SCRIPT AND `RecordId` BETWEEN %d AND %d)' % (SCRIPT_FIRST, SCRIPT_LAST))
    w('    OR (`TableHash` = @HASH_SCENE_SCRIPT_TEXT AND `RecordId` BETWEEN %d AND %d)' % (SCRIPT_FIRST, SCRIPT_LAST))
    by_hash = {}
    for h, r in visual_entries:
        by_hash.setdefault(h, []).append(str(r))
    for h, ids in by_hash.items():
        w('    OR (`TableHash` = %d AND `RecordId` IN (%s))' % (h, ', '.join(ids)))
    out[-1] += ';'
    w('INSERT INTO `hotfix_data` (`Id`,`UniqueId`,`TableHash`,`RecordId`,`Status`,`VerifiedBuild`) VALUES')
    entries = [('@HASH_BROADCAST_TEXT', t['id']) for t in texts]
    entries += [(str(HASH_BROADCAST_TEXT_DURATION), t['id'] * 10 + loc) for t in texts for loc in DURATION_LOCALES]
    entries += [('@HASH_SCENE_SCRIPT_PACKAGE', SCENE_PACKAGE)]
    entries += [('@HASH_SCENE_SCRIPT_MEMBER', m['id']) for m in members]
    for s in scripts:
        entries += [('@HASH_SCENE_SCRIPT', s['id']), ('@HASH_SCENE_SCRIPT_TEXT', s['id'])]
    entries += [(str(h), r) for h, r in visual_entries]
    w(bs.join_rows(['(@HOTFIX_ID+%d, @UNIQUE_ID, %s, %d, 1, -1)' % (i, h, r) for i, (h, r) in enumerate(entries)]))
    bs.write_file(os.path.join(bs.SOURCES, 'sql', 'custom', 'hotfixes', '%s_00_hotfixes_theramore_explosion_scene.sql' % date), out)


def write_world(date):
    out = [
        '-- ============================================================================',
        '-- Chute de Theramore : la scene 46 (sort 128446, scene_theramore_explosion)',
        '-- joue la reprise de la cinematique 12.1.7 (package %d) au lieu de' % SCENE_PACKAGE,
        '-- l ancienne scene MoP (package %d). Pour revenir en arriere :' % ORIGINAL_PACKAGE,
        '--   UPDATE `scene_template` SET `Flags` = %d, `ScriptPackageID` = %d WHERE `SceneId` = %d;'
        % (ORIGINAL_FLAGS, ORIGINAL_PACKAGE, SCENE_ID),
        '-- Flags %d : 0x10 (prise de camera des scenes Timeline) + 0x1 + 0x2 + 0x8.' % SCENE_FLAGS,
        '-- FICHIER GENERE par sql/custom/scenes/build_timeline_scenes.py.',
        '-- ============================================================================',
        '',
        'UPDATE `scene_template` SET `Flags` = %d, `ScriptPackageID` = %d WHERE `SceneId` = %d;'
        % (SCENE_FLAGS, SCENE_PACKAGE, SCENE_ID),
    ]
    bs.write_file(os.path.join(bs.SOURCES, 'sql', 'custom', 'world', '%s_00_world_theramore_explosion_scene.sql' % date), out)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--date', default=datetime.date.today().strftime('%Y_%m_%d'))
    parser.add_argument('--force', action='store_true')
    options = parser.parse_args()
    try:
        files, scripts, members, total, report, added = build(options.date, options.force)
    except (BuildError, bs.BuildError) as error:
        print('ERREUR :', error, file=sys.stderr)
        return 1
    print('%d fichiers, %d morceaux, %d membres ; substitutions %s' % (len(files), len(scripts), len(members), total))
    for bt, old, new in report:
        print('  apres %d : %.2f s -> %.2f s' % (bt, old, new))
    print('  timeline allongee de %.2f s' % added)
    return 0


if __name__ == '__main__':
    sys.exit(main())
