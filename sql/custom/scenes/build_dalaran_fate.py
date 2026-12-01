"""Genere le SQL de la scene du Destin de Dalaran (scene 500200, map 5003).

La scene reprend le package Blizzard 299 « Dalaran 5.1: zto - Jaina and
Anduin Convo » (cinematique MoP 5.1). Les scripts d origine sont copies et
adaptes dans dalaran_fate/scene/ (un fichier par membre du package, dans
l ordre) ; dalaran_fate/package299/ garde les originaux pour comparaison.

La cinematique se joue sur le Dalaran du Norfendre ; la map 5003 est le
Dalaran de Legion, decale sans rotation. Le generateur resout :
  XYZ(x, y, z)   coordonnees d origine -> map 5003 (OFFSET)
  PATH(id)       chemin d origine -> copie decalee (id + PATH_ID_SHIFT),
                 ecrite en hotfix (Location.db2 et PathNode.db2) : la camera
                 et les PNJ suivent les memes chemins, au bon endroit
                 (PATH_PULL : marge avec la balustrade du balcon)
  CUSTOMPATH(nom)  chemin maison (CUSTOM_PATHS, coordonnees de la map 5003,
                 relevees en jeu)
  SPAWN(guid)    x, y, z et orientation en degres d un spawn de world.creature
  SV(sort)       SpellVisualID du sort
et ajoute en tete de 00_Emerald.lua la table ACTORS (apparence, nom, echelle
et armes de la base) des entries declarees `xxxCreatureID = n` dans l Init.

Usage : python -I build_dalaran_fate.py [--date 2026_11_30]
"""

import argparse
import datetime
import math
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build_scenes as bs  # noqa: E402
import wdc5  # noqa: E402

SOURCE_DIR = os.path.join(HERE, 'dalaran_fate', 'scene')
DBC = os.path.join(bs.ROOT, '_Core', 'dbc', 'frFR')

# Dalaran du Norfendre -> Dalaran de Legion (map 5003). Ancre : Jaina et Anduin
# sur le balcon de la citadelle (spawns 50000212 et 50000211), confirme par la
# fontaine de la cour de Kalecgos (.gps en jeu) et les Saccage-Soleil.
OFFSET = (-6648.92, 3826.98, 87.5)

MAP_ID = 5003
SCENE_ID = 500200
SCENE_FLAGS = 17                    # PlayerNonInteractablePhased (0x01) + 0x10 (prise de camera)
SCENE_NAME = 'Emerald - Dalaran Fate (5.1 zto)'
PACKAGE = 50200
SCRIPT_FIRST, SCRIPT_LAST = 502000, 502099
MEMBER_FIRST, MEMBER_LAST = 502000, 502019

PATH_ID_SHIFT = 70000               # 4796 -> 74796 (Path.db2 du client : max 69264)
NODE_FIRST, NODE_LAST = 560000, 560999          # PathNode.db2 du client : max 553463
LOCATION_FIRST, LOCATION_LAST = 560000, 560999  # Location.db2 du client : max 553216
PATH_TYPE, PATH_SPLINE = 4, 1       # comme le chemin 5518 de la scene d origine

# Balcon : Jaina et Anduin restent a leurs spawns. La balustrade masquait la
# scene : les cameras du balcon se rapprochent de 1,5 m du couple (a
# l horizontale).
BALCONY_GUIDS = (50000212, 50000211)
BALCONY_MARGIN = 1.5
PATH_PULL = {5518: BALCONY_MARGIN, 4796: BALCONY_MARGIN, 4830: BALCONY_MARGIN, 4832: BALCONY_MARGIN}

# Chemins maison, en coordonnees de la map 5003 : { nom: [(x, y, z), ...] }.
# Cameras aux points releves en jeu (.gps), a hauteur des yeux (+1,5 m) ;
# cibles sur la tete des personnages filmes.
CUSTOM_PATHS = {
    # Jaina / Kalecgos : camera « Plan jaina/kalec » qui avance de 0,6 m
    'kalec_cam': [(-800.010, 4479.868, 736.71), (-800.556, 4479.617, 736.71)],
    'kalec_target': [(-808.70, 4475.67, 736.40)],
    # Kel Thuzad : plan fixe « KT Plan 1 », puis travelling vers « KT Plan 2 »
    # qui suit la goule de « Ghoul Path 1 » a « Ghoul Path 2 »
    'kt_cam1': [(-732.252, 4364.138, 745.914)],
    'kt_target1': [(-713.325, 4334.388, 739.774)],
    'kt_cam2': [(-732.252, 4364.138, 745.914), (-717.977, 4342.141, 740.773)],
    'kt_target2': [(-726.555, 4353.863, 738.892), (-714.883, 4336.871, 738.974)],
    'kt_ghoul': [(-726.555, 4353.863, 737.692), (-714.883, 4336.871, 737.774)],
    # Kael thas : travelling de « Kael Plan 1 » a « Kael Plan 2 », sur Kael thas
    'kael_cam': [(-888.415, 4565.434, 748.834), (-897.348, 4555.097, 746.632)],
    'kael_target': [(-902.636, 4548.996, 746.640)],
}
CUSTOM_PATH_FIRST = 79001

HASH_PATH = 2499044245
HASH_PATH_NODE = 1000230050
HASH_LOCATION = 961296167


def shift(x, y, z):
    return x + OFFSET[0], y + OFFSET[1], z + OFFSET[2]


def load_paths(ids):
    """Noeuds des chemins d origine : {id: [(x, y, z, rx, ry, rz), ...]}."""
    nodes = wdc5.read_wdc5(os.path.join(DBC, 'PathNode.db2'))
    locations = wdc5.read_wdc5(os.path.join(DBC, 'Location.db2'))
    paths = {}
    for path in ids:
        rows = sorted((v[1], v[2]) for v in nodes.values() if v[0] == path)
        if not rows:
            raise bs.BuildError('chemin %d absent de PathNode.db2' % path)
        points = []
        for _, location in rows:
            loc = locations.get(location)
            if not loc:
                raise bs.BuildError('chemin %d : Location %d absente du client' % (path, location))
            points.append(struct.unpack('<3f', loc[0].to_bytes(12, 'little'))
                          + struct.unpack('<3f', loc[1].to_bytes(12, 'little')))
        paths[path] = points
    return paths


def resolve(code, used_paths, spawns, visuals):
    def xyz(match):
        x, y, z = (float(match.group(i)) for i in (1, 2, 3))
        return ', '.join(bs.fmt(round(v, 3)) for v in shift(x, y, z))

    def path(match):
        used_paths.add(int(match.group(1)))
        return str(int(match.group(1)) + PATH_ID_SHIFT)

    def custom(match):
        names = sorted(CUSTOM_PATHS)
        if match.group(1) not in CUSTOM_PATHS:
            raise bs.BuildError('chemin maison inconnu : %s' % match.group(1))
        return str(CUSTOM_PATH_FIRST + names.index(match.group(1)))

    def spawn(match):
        x, y, z, o = spawns(int(match.group(1)))
        return '%s, %s, %s, %s' % (bs.fmt(x), bs.fmt(y), bs.fmt(z), bs.fmt(round(math.degrees(o), 3)))

    def sv(match):
        spell = int(match.group(1))
        if spell not in visuals:
            raise bs.BuildError('aucun SpellXSpellVisual pour le sort %d' % spell)
        return str(visuals[spell])

    number = r'\s*(-?\d+(?:\.\d+)?)\s*'
    code = re.sub(r'\bXYZ\(%s,%s,%s\)' % (number, number, number), xyz, code)
    code = re.sub(r'\bPATH\(\s*(\d+)\s*\)', path, code)
    code = re.sub(r'\bCUSTOMPATH\(\s*(\w+)\s*\)', custom, code)
    code = re.sub(r'\bSPAWN\(\s*(\d+)\s*\)', spawn, code)
    code = re.sub(r'\bSV\(\s*(\d+)\s*\)', sv, code)
    left = re.findall(r'\b(XYZ|PATH|CUSTOMPATH|SPAWN|SV)\(', re.sub(r'--[^\n]*', '', code))     # hors commentaires
    if left:
        raise bs.BuildError('macro non resolue : %s' % ', '.join(sorted(set(left))))
    return code


def adjust_paths(paths, center):
    """Chemins decales sur la map 5003 : {id: [(x, y, z, rx, ry, rz), ...]},
    marges du balcon appliquees, puis chemins maison."""
    result = {}
    for path, points in paths.items():
        moved = [shift(x, y, z) + (rx, ry, rz) for x, y, z, rx, ry, rz in points]
        if path in PATH_PULL:
            pulled = []
            for x, y, z, *rot in moved:
                dx, dy = center[0] - x, center[1] - y
                dist = math.hypot(dx, dy)
                step = min(PATH_PULL[path], max(dist - 1.0, 0))
                pulled.append((x + dx / dist * step, y + dy / dist * step, z, *rot) if dist else (x, y, z, *rot))
            moved = pulled
        result[path + PATH_ID_SHIFT] = moved
    for index, name in enumerate(sorted(CUSTOM_PATHS)):
        result[CUSTOM_PATH_FIRST + index] = [(x, y, z, 0.0, 0.0, 0.0) for x, y, z in CUSTOM_PATHS[name]]
    return result


def actors_table(resolver, entries):
    rows = []
    for entry in entries:
        info = resolver.actor(entry)
        fields = ['display = %d' % info['display'], 'scale = %s' % bs.fmt(info['scale'])]
        if info['name']:
            fields.append('name = %s' % bs.lua_string(info['name']))
        if info['equip'] and any(info['equip']):
            fields.append('equip = { %d, %d, %d }' % tuple(info['equip']))
        rows.append('\t[%d] = { %s },' % (entry, ', '.join(fields)))
    return ('-- Apparence, nom, echelle et armes des PNJ de la scene (creature_template_model,\n'
            '-- creature_template_locale, creature_equip_template).\nACTORS =\n{\n%s\n}\n\n' % '\n'.join(rows))


def build(date):
    files = sorted(f for f in os.listdir(SOURCE_DIR) if f.endswith('.lua'))
    sources = {f: bs.read(os.path.join(SOURCE_DIR, f)) for f in files}
    entries = sorted({int(e) for code in sources.values() for e in re.findall(r'\b\w+CreatureID\s*=\s*(\d+)', code)})
    used_paths = set()

    db = bs.Database()
    try:
        resolver = bs.Resolver(db)
        resolved = {f: resolve(code, used_paths, resolver.spawn, resolver.visuals) for f, code in sources.items()}
        resolved[files[0]] = actors_table(resolver, entries) + resolved[files[0]]
        balcony = [resolver.spawn(guid) for guid in BALCONY_GUIDS]
    finally:
        db.close()

    center = (sum(p[0] for p in balcony) / len(balcony), sum(p[1] for p in balcony) / len(balcony))
    paths = adjust_paths(load_paths(sorted(used_paths)), center)

    scripts, heads = [], []
    next_script = SCRIPT_FIRST
    for f in files:
        chunks = bs.split_chunks(resolved[f], f)
        head = next_script
        name = '%s - %s' % (SCENE_NAME, os.path.splitext(f)[0])
        for index, chunk in enumerate(chunks):
            scripts.append({'id': next_script, 'first': 0 if index == 0 else head,
                            'next': next_script + 1 if index + 1 < len(chunks) else 0,
                            'name': name if index == 0 else '[%d] %s' % (index, name), 'code': chunk})
            next_script += 1
        heads.append(head)
    if next_script > SCRIPT_LAST + 1:
        raise bs.BuildError('plage SceneScript epuisee')

    members = [(MEMBER_FIRST, 0, bs.CINEMATIC_FRAMEWORK_PACKAGE, 1)]
    for order, head in enumerate(heads, 2):
        members.append((MEMBER_FIRST + order - 1, head, 0, order))
    if members[-1][0] > MEMBER_LAST:
        raise bs.BuildError('plage SceneScriptPackageMember epuisee')

    write_hotfixes(date, scripts, members, files, paths)
    write_world(date)
    return scripts, paths


def write_hotfixes(date, scripts, members, files, paths):
    out = []
    w = out.append
    w('-- ============================================================================')
    w('-- Le Destin de Dalaran (map %d) : scene %d, package %d' % (MAP_ID, SCENE_ID, PACKAGE))
    w('--')
    w('-- FICHIER GENERE par sql/custom/scenes/build_dalaran_fate.py : ne pas le')
    w('-- modifier a la main, modifier dalaran_fate/scene/*.lua et relancer le generateur.')
    w('--')
    w('-- Cinematique Blizzard 5.1 (package 299, Jaina and Anduin Convo) decalee du')
    w('-- Dalaran du Norfendre sur la map %d (decalage %s), avec les apparences de la' % (MAP_ID, OFFSET))
    w('-- base. Chemins copies et decales : Path %d+ , PathNode et Location %d+.' % (PATH_ID_SHIFT, NODE_FIRST))
    w('--   membre ordre 1 : package enfant 156 (Cinematic Framework)')
    for (mid, script, child, order), f in zip(members[1:], files):
        w('--   membre ordre %d : script %d, %s' % (order, script, f))
    w('-- ============================================================================')
    w('')
    w('SET @HASH_SCENE_SCRIPT          := %d;' % bs.HASH_SCENE_SCRIPT)
    w('SET @HASH_SCENE_SCRIPT_TEXT     := %d;' % bs.HASH_SCENE_SCRIPT_TEXT)
    w('SET @HASH_SCENE_SCRIPT_PACKAGE  := %d;' % bs.HASH_SCENE_SCRIPT_PACKAGE)
    w('SET @HASH_SCENE_SCRIPT_MEMBER   := %d;' % bs.HASH_SCENE_SCRIPT_MEMBER)
    w('SET @HASH_PATH                  := %d;' % HASH_PATH)
    w('SET @HASH_PATH_NODE             := %d;' % HASH_PATH_NODE)
    w('SET @HASH_LOCATION              := %d;' % HASH_LOCATION)
    w("SET @UNIQUE_ID := TO_DAYS('%s');" % date.replace('_', '-'))
    w('')

    # Chemins
    path_rows, node_rows, location_rows = [], [], []
    next_id = NODE_FIRST
    for new_path in sorted(paths):
        label = 'chemin maison' if new_path >= CUSTOM_PATH_FIRST else 'chemin %d' % (new_path - PATH_ID_SHIFT)
        path_rows.append(('(%d, %d, %d, 0, 150, 5, 255, 0, -1)' % (new_path, PATH_TYPE, PATH_SPLINE), label))
        for sequence, (sx, sy, sz, rx, ry, rz) in enumerate(paths[new_path], 1):
            location_rows.append('(%d, %s, %s, %s, %s, %s, %s, -1)' % (
                next_id, bs.fmt(round(sx, 4)), bs.fmt(round(sy, 4)), bs.fmt(round(sz, 4)),
                bs.fmt(round(rx, 4)), bs.fmt(round(ry, 4)), bs.fmt(round(rz, 4))))
            node_rows.append('(%d, %d, %d, %d, -1)' % (next_id, new_path, sequence, next_id))
            next_id += 1
    if next_id > NODE_LAST + 1:
        raise bs.BuildError('plage PathNode / Location epuisee')
    w('-- Chemins de la cinematique, decales sur la map %d' % MAP_ID)
    w('DELETE FROM `path` WHERE `ID` BETWEEN %d AND %d;' % (PATH_ID_SHIFT, PATH_ID_SHIFT + 9999))
    w('INSERT INTO `path` (`ID`,`Type`,`SplineType`,`Red`,`Green`,`Blue`,`Alpha`,`Flags`,`VerifiedBuild`) VALUES')
    w(bs.join_rows(path_rows))
    w('DELETE FROM `location` WHERE `ID` BETWEEN %d AND %d;' % (LOCATION_FIRST, LOCATION_LAST))
    w('INSERT INTO `location` (`ID`,`PosX`,`PosY`,`PosZ`,`Rot1`,`Rot2`,`Rot3`,`VerifiedBuild`) VALUES')
    w(bs.join_rows(location_rows))
    w('DELETE FROM `path_node` WHERE `ID` BETWEEN %d AND %d;' % (NODE_FIRST, NODE_LAST))
    w('INSERT INTO `path_node` (`ID`,`PathID`,`Sequence`,`LocationID`,`VerifiedBuild`) VALUES')
    w(bs.join_rows(node_rows))
    w('')

    # Package
    w('DELETE FROM `scene_script_package` WHERE `ID` = %d;' % PACKAGE)
    w('INSERT INTO `scene_script_package` (`ID`,`Name`,`Flags`,`Unknown915`,`VerifiedBuild`) VALUES')
    w('(%d, %s, 0, 1, -1);' % (PACKAGE, bs.sql_string(SCENE_NAME)))
    w('')
    w('DELETE FROM `hotfix_blob` WHERE `TableHash` = @HASH_SCENE_SCRIPT_MEMBER AND `RecordId` BETWEEN %d AND %d;'
      % (MEMBER_FIRST, MEMBER_LAST))
    w('INSERT INTO `hotfix_blob` (`TableHash`,`RecordId`,`locale`,`Blob`,`VerifiedBuild`) VALUES')
    w(bs.join_rows([("(@HASH_SCENE_SCRIPT_MEMBER, %d, 'frFR', %s, -1)" % (mid, bs.blob_member(PACKAGE, script, child, order)),
                     'ordre %d : %s' % (order, 'enfant %d' % child if child else 'script %d' % script))
                    for mid, script, child, order in members]))
    w('')
    w('DELETE FROM `scene_script` WHERE `ID` BETWEEN %d AND %d;' % (SCRIPT_FIRST, SCRIPT_LAST))
    w('INSERT INTO `scene_script` (`ID`,`FirstSceneScriptID`,`NextSceneScriptID`,`Unknown915`,`VerifiedBuild`) VALUES')
    w(bs.join_rows(['(%d, %d, %d, 1, -1)' % (s['id'], s['first'], s['next']) for s in scripts]))
    w('')
    w('DELETE FROM `scene_script_text` WHERE `ID` BETWEEN %d AND %d;' % (SCRIPT_FIRST, SCRIPT_LAST))
    w('INSERT INTO `scene_script_text` (`ID`,`Name`,`Script`,`VerifiedBuild`) VALUES')
    w(bs.join_rows(['(%d, %s, %s, -1)' % (s['id'], bs.sql_string(s['name']), bs.sql_string('\n' + s['code']))
                    for s in scripts]))
    w('')

    # hotfix_data
    w('-- Id calcule avant le DELETE : un Id neuf a chaque passage, sinon le client garde son cache')
    w('SET @HOTFIX_ID := (SELECT IFNULL(MAX(`Id`), 0) + 1 FROM `hotfix_data`);')
    w('DELETE FROM `hotfix_data` WHERE (`TableHash` = @HASH_SCENE_SCRIPT_PACKAGE AND `RecordId` = %d)' % PACKAGE)
    w('    OR (`TableHash` = @HASH_SCENE_SCRIPT_MEMBER AND `RecordId` BETWEEN %d AND %d)' % (MEMBER_FIRST, MEMBER_LAST))
    w('    OR (`TableHash` = @HASH_SCENE_SCRIPT AND `RecordId` BETWEEN %d AND %d)' % (SCRIPT_FIRST, SCRIPT_LAST))
    w('    OR (`TableHash` = @HASH_SCENE_SCRIPT_TEXT AND `RecordId` BETWEEN %d AND %d)' % (SCRIPT_FIRST, SCRIPT_LAST))
    w('    OR (`TableHash` = @HASH_PATH AND `RecordId` BETWEEN %d AND %d)' % (PATH_ID_SHIFT, PATH_ID_SHIFT + 9999))
    w('    OR (`TableHash` = @HASH_PATH_NODE AND `RecordId` BETWEEN %d AND %d)' % (NODE_FIRST, NODE_LAST))
    w('    OR (`TableHash` = @HASH_LOCATION AND `RecordId` BETWEEN %d AND %d);' % (LOCATION_FIRST, LOCATION_LAST))
    w('INSERT INTO `hotfix_data` (`Id`,`UniqueId`,`TableHash`,`RecordId`,`Status`,`VerifiedBuild`) VALUES')
    entries = [('@HASH_PATH', p) for p in sorted(paths)]
    entries += [('@HASH_LOCATION', i) for i in range(NODE_FIRST, next_id)]
    entries += [('@HASH_PATH_NODE', i) for i in range(NODE_FIRST, next_id)]
    entries += [('@HASH_SCENE_SCRIPT_PACKAGE', PACKAGE)] + [('@HASH_SCENE_SCRIPT_MEMBER', m[0]) for m in members]
    for s in scripts:
        entries += [('@HASH_SCENE_SCRIPT', s['id']), ('@HASH_SCENE_SCRIPT_TEXT', s['id'])]
    w(bs.join_rows(['(@HOTFIX_ID+%d, @UNIQUE_ID, %s, %d, 1, -1)' % (i, h, r) for i, (h, r) in enumerate(entries)]))
    bs.write_file(os.path.join(bs.SOURCES, 'sql', 'custom', 'hotfixes', '%s_01_hotfixes_dalaran_fate_scene.sql' % date), out)


def write_world(date):
    out = []
    w = out.append
    w('-- ============================================================================')
    w('-- Le Destin de Dalaran (map %d) : scene %d' % (MAP_ID, SCENE_ID))
    w('--')
    w('-- FICHIER GENERE par sql/custom/scenes/build_dalaran_fate.py.')
    w('-- Lancee par le gossip de Jaina (npc_jaina_proudmoore_convo), qui masque les')
    w('-- vrais Jaina et Anduin ; scene_dalaran_fate les rend visibles a la fin.')
    w('-- Flags %d = PlayerNonInteractablePhased (0x01) + 0x10' % SCENE_FLAGS)
    w('-- (prise de camera), comme l introduction de Theramore.')
    w('-- ============================================================================')
    w('')
    w('DELETE FROM `scene_template` WHERE `SceneId` = %d;' % SCENE_ID)
    w('INSERT INTO `scene_template` (`SceneId`,`Flags`,`ScriptPackageID`,`Encrypted`,`ScriptName`) VALUES')
    w("(%d, %d, %d, 0, 'scene_dalaran_fate');" % (SCENE_ID, SCENE_FLAGS, PACKAGE))
    bs.write_file(os.path.join(bs.SOURCES, 'sql', 'custom', 'world', '%s_01_world_dalaran_fate_scene.sql' % date), out)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('--date', default=datetime.date.today().strftime('%Y_%m_%d'))
    args = parser.parse_args()
    try:
        scripts, paths = build(args.date)
    except bs.BuildError as error:
        sys.exit('erreur : %s' % error)
    print('%d morceaux de script (%d a %d), %d chemins (%d points)'
          % (len(scripts), scripts[0]['id'], scripts[-1]['id'], len(paths), sum(len(p) for p in paths.values())))


if __name__ == '__main__':
    main()
