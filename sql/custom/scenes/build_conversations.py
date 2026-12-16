# Genere les SQL des conversations (Brise-peur, cloche Divine, vague de l ile de Fray) a partir de creature_text.
import subprocess, sys

MYSQL = r"C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe"
SRC = r"C:\Projets\Emerald\_Sources\sql\custom"
GAP = 700  # ms de silence apres chaque replique
# Silences plus longs apres certaines lignes (ms, en plus de GAP) : Jaina tombe
# a genoux et se tait avant de ceder (ile de Fray)
PAUSES = {54353: 800, 54335: -500, 54348: -500, 54349: -500, 54350: 2800, 54337: -1100, 54340: 4500, 54344: 7000}  # 54353 : Thrall et Kalecgos se raidissent ; 54335-54350 : « Je m'en servirai… » en quatre phrases, puis la vague se brise ; 54337 : Thrall coupe Jaina (-400 ms) ; 54344 : Thrall s'incline et part sur son loup

# (conversation, commentaire, [(ligne, creature, groupe, acteur)])
CONVS = [
    (60001, 'Brise-peur acceptee : Jaina et Kalecgos aux portes', [
        (54300, 500051, 0, 0), (54301, 500052, 0, 1)]),
    (60002, 'Brise-peur rendue : clone de Jaina et Kalecgos ; Jaina part seule, Kalecgos envoie le joueur sur l ile de Fray', [
        (54302, 500059, 0, 0), (54303, 500060, 0, 1), (54304, 500059, 1, 0), (54305, 500059, 2, 0), (54322, 500060, 1, 1)]),
    (60003, 'Cloche Divine : recit de Tyrande, Jaina intervient', [
        (54306, 500061, 0, 0), (54307, 500061, 1, 0), (54308, 500062, 0, 1), (54309, 500061, 2, 0), (54310, 500061, 3, 0)]),
    (60004, 'Cloche Divine : la sentinelle blessee', [
        (54311, 500063, 0, 0), (54312, 500063, 1, 0)]),
    (60005, 'Cloche Divine rendue : Jaina et Tyrande a Darnassus', [
        (54313, 500062, 1, 0), (54314, 500062, 2, 0), (54316, 500061, 4, 1), (54317, 500062, 4, 0), (54315, 500062, 3, 0)]),
    (60006, 'Cloche Divine acceptee : Anduin et Jaina sur le balcon, Jaina dirige le Kirin Tor', [
        (54318, 68106, 0, 0), (54319, 68108, 0, 1), (54320, 68106, 1, 0), (54321, 68108, 1, 1)]),
    (60007, 'Ile de Fray : la vague (Jaina 0, Thrall 1, Kalecgos 2), au bout de l escorte de la quete 500006', [
        (54323, 500064, 2, 0), (54324, 500064, 4, 0), (54325, 500067, 0, 1), (54326, 500064, 5, 0),
        (54327, 500067, 1, 1), (54328, 500064, 6, 0)]),
    (60008, 'Ile de Fray : la vague, partie 2 apres le combat entre Jaina et Thrall (memes acteurs)', [
        (54329, 500067, 2, 1), (54330, 500064, 7, 0),
        (54331, 500065, 0, 2), (54332, 500064, 8, 0), (54333, 500065, 1, 2), (54336, 500064, 10, 0),
        (54334, 500067, 3, 1), (54337, 500064, 11, 0), (54338, 500067, 4, 1), (54339, 500064, 12, 0),
        (54340, 500065, 2, 2), (54351, 500064, 20, 0), (54352, 500064, 21, 0), (54353, 500064, 22, 0), (54335, 500064, 9, 0),
        (54348, 500064, 17, 0), (54349, 500064, 18, 0), (54350, 500064, 19, 0),
        (54341, 500067, 5, 1), (54342, 500064, 13, 0), (54343, 500067, 6, 1), (54344, 500064, 14, 0)]),
    (60009, 'Ile de Fray : outro apres le rendu de la quete 500006 (Jaina 0, Kalecgos 1)', [
        (54345, 500064, 15, 0), (54346, 500065, 3, 1), (54347, 500064, 16, 0)]),
]
# ConversationAI des conversations scriptees (conversation_template.ScriptName)
SCRIPTS = {60007: 'conversation_fray_isle_tidal_wave', 60008: 'conversation_fray_isle_tidal_wave'}
BT_FIRST = 852010

def query(sql):
    out = subprocess.run([MYSQL, '--default-character-set=utf8mb4', '-utrinity', '-padmin', '-h127.0.0.1', '-N', '-B', 'world_emerald', '-e', sql],
                         capture_output=True, text=True, encoding='utf-8').stdout
    return [l.split('\t') for l in out.splitlines() if l]

# Emotes du BroadcastText (EmoteID1-3, EmoteDelay1-3) : le client les joue sur
# l'acteur de la conversation. L'emote de creature_text ouvre la replique ;
# une longue replique reprend ensuite des gestes de parole (1 = TALK).
TALK = 1
KNEELING = {500063}  # sentinelle a genoux : un geste la releverait
# Emotes imposees (EmoteID1-3, EmoteDelay1-3) : Thrall s'incline a la fin de sa replique
BT_EMOTES = {54343: [1, 1, 2, 0, 2500, 5600]}
def emotes(first, dur):
    ids, delays = [first or TALK], [0]
    t = 2500
    while len(ids) < 3 and t < dur - 1200:
        ids.append(TALK); delays.append(t); t += 2500
    ids += [0] * (3 - len(ids)); delays += [0] * (3 - len(delays))
    return ids + delays

def commented(rows):
    return '\n'.join(v + (';' if i + 1 == len(rows) else ',') + f' -- {c}' for i, (v, c) in enumerate(rows))

def q(s):
    return "'" + s.replace('\\', '\\\\').replace("'", "''") + "'"

texts = {}
for c, g, snd, dur, emote, en, fr in query("SELECT t.CreatureID,t.GroupID,t.Sound,t.Duration,t.Emote,t.Text,l.Text FROM creature_text t JOIN creature_text_locale l "
                                     "ON l.CreatureID=t.CreatureID AND l.GroupID=t.GroupID AND l.ID=t.ID AND l.Locale='frFR' "
                                     "WHERE t.CreatureID IN (68106,68108,500051,500052,500059,500060,500061,500062,500063,500064,500065,500067) AND t.ID=0"):
    texts[(int(c), int(g))] = (int(snd), int(dur), en, fr, int(emote))

lines = []  # (ligne, bt, suivante, acteur, conv, creature, groupe)
bt = BT_FIRST
for conv, _, ls in CONVS:
    for i, (lid, cre, grp, actor) in enumerate(ls):
        nxt = ls[i + 1][0] if i + 1 < len(ls) else 0
        lines.append((lid, bt, nxt, actor, conv, cre, grp))
        bt += 1
BT_LAST = bt - 1
L_FIRST, L_LAST = min(l[0] for l in lines), max(l[0] for l in lines)

H = []
H.append(f"""-- ============================================================================
-- Dialogues en conversations : fin de Brise-peur (500001) et cloche Divine
-- (500005). Une conversation joue voix et sous-titres sans passer par le PNJ :
-- cliquer dessus pendant le dialogue ne coupe plus sa replique.
--
-- FICHIER GENERE par sql/custom/scenes/build_conversations.py a partir de creature_text (texte,
-- SoundKit, duree, emote) : BroadcastText {BT_FIRST}-{BT_LAST}, ConversationLine {L_FIRST}-{L_LAST}
-- (plage libre sous 60000 : NextConversationLineID est un uint16).
-- Conversations 60001-60006 : 2026_12_09_23_world_dialogue_conversations.sql
-- ============================================================================

SET @HASH_BROADCAST_TEXT          := 35137211;
SET @HASH_BROADCAST_TEXT_DURATION := 3678427948;
SET @HASH_CONVERSATION_LINE       := 3348406326;
""")
H.append(f"DELETE FROM `broadcast_text` WHERE `ID` BETWEEN {BT_FIRST} AND {BT_LAST};")
H.append("INSERT INTO `broadcast_text` (`Text`,`Text1`,`ID`,`LanguageID`,`ConditionID`,`EmotesID`,`Flags`,`ChatBubbleDurationMs`,`VoiceOverPriorityID`,`SoundKitID1`,`SoundKitID2`,`EmoteID1`,`EmoteID2`,`EmoteID3`,`EmoteDelay1`,`EmoteDelay2`,`EmoteDelay3`,`VerifiedBuild`) VALUES")
rows = []
for lid, b, nxt, actor, conv, cre, grp in lines:
    snd, dur, en, fr, emote = texts[(cre, grp)]
    e = BT_EMOTES.get(lid) or ([0] * 6 if cre in KNEELING else emotes(emote, dur))
    rows.append((f"({q(en)}, {q(en)}, {b}, 0, 0, 0, 70, {dur}, 0, {snd}, {snd}, {e[0]}, {e[1]}, {e[2]}, {e[3]}, {e[4]}, {e[5]}, -1)", f"{cre} groupe {grp}"))
H.append(commented(rows))
H.append("")
H.append(f"DELETE FROM `broadcast_text_locale` WHERE `ID` BETWEEN {BT_FIRST} AND {BT_LAST} AND `locale` = 'frFR';")
H.append("INSERT INTO `broadcast_text_locale` (`ID`,`locale`,`Text_lang`,`Text1_lang`,`VerifiedBuild`) VALUES")
H.append(',\n'.join(f"({b}, 'frFR', {q(texts[(cre, grp)][3])}, {q(texts[(cre, grp)][3])}, -1)" for lid, b, nxt, actor, conv, cre, grp in lines) + ';')
H.append("")
H.append("-- BroadcastTextDuration.db2 : la duree de chaque replique cale la suivante (locales 1 enUS, 4 frFR)")
H.append(f"DELETE FROM `broadcast_text_duration` WHERE `BroadcastTextID` BETWEEN {BT_FIRST} AND {BT_LAST};")
H.append("INSERT INTO `broadcast_text_duration` (`ID`,`Locale`,`Duration`,`BroadcastTextID`,`VerifiedBuild`) VALUES")
H.append(',\n'.join(f"({b * 10 + loc}, {loc}, {texts[(cre, grp)][1]}, {b}, -1)" for lid, b, nxt, actor, conv, cre, grp in lines for loc in (1, 4)) + ';')
H.append("")
H.append(f"-- ConversationLine.db2 : {GAP} ms de silence apres chaque replique, animation de parole (60)")
H.append(f"DELETE FROM `conversation_line` WHERE `ID` BETWEEN {L_FIRST} AND {L_LAST};")
H.append("INSERT INTO `conversation_line` (`ID`,`BroadcastTextID`,`Unused1020`,`SpellVisualKitID`,`AdditionalDuration`,`NextConversationLineID`,`AnimKitID`,`SpeechType`,`StartAnimation`,`EndAnimation`,`VerifiedBuild`) VALUES")
H.append(',\n'.join(f"({lid}, {b}, 0, 0, {GAP + PAUSES.get(lid, 0) if nxt else 0}, {nxt}, 0, 0, {0 if cre in KNEELING else 60}, {0 if cre in KNEELING else 60}, -1)" for lid, b, nxt, actor, conv, cre, grp in lines) + ';')
H.append("")
H.append("-- hotfix_data (Id neuf a chaque passage, sinon le client garde son cache)")
H.append(f"""DELETE FROM `hotfix_data` WHERE (`TableHash` = @HASH_BROADCAST_TEXT AND `RecordId` BETWEEN {BT_FIRST} AND {BT_LAST})
    OR (`TableHash` = @HASH_BROADCAST_TEXT_DURATION AND `RecordId` BETWEEN {BT_FIRST * 10} AND {BT_LAST * 10 + 9})
    OR (`TableHash` = @HASH_CONVERSATION_LINE AND `RecordId` BETWEEN {L_FIRST} AND {L_LAST});""")
H.append("SET @ID := (SELECT IFNULL(MAX(`Id`), 0) FROM `hotfix_data`);")
H.append("INSERT INTO `hotfix_data` (`Id`,`UniqueId`,`TableHash`,`RecordId`,`Status`,`VerifiedBuild`) VALUES")
recs = []
for lid, b, nxt, actor, conv, cre, grp in lines:
    recs.append(('@HASH_BROADCAST_TEXT', b))
    recs.append(('@HASH_BROADCAST_TEXT_DURATION', b * 10 + 1))
    recs.append(('@HASH_BROADCAST_TEXT_DURATION', b * 10 + 4))
    recs.append(('@HASH_CONVERSATION_LINE', lid))
H.append(',\n'.join(f"(@ID+{i + 1}, @ID+{i + 1}, {h}, {r}, 1, -1)" for i, (h, r) in enumerate(recs)) + ';')
open(SRC + r"\hotfixes\2026_12_09_09_hotfixes_dialogue_conversations.sql", 'w', encoding='utf-8', newline='\n').write('\n'.join(H) + '\n')

W = []
W.append(f"""-- ============================================================================
-- Dialogues en conversations : fin de Brise-peur (500001) et cloche Divine
-- (500005). Les acteurs sont ajoutes par les scripts (Jaina, Kalecgos et leurs
-- clones, Tyrande, la sentinelle) ; les creature_text restent en reference.
--
-- FICHIER GENERE par sql/custom/scenes/build_conversations.py. Lignes et textes :
-- 2026_12_09_09_hotfixes_dialogue_conversations.sql
-- ============================================================================
""")
ids = ', '.join(str(c[0]) for c in CONVS)
W.append(f"DELETE FROM `conversation_template` WHERE `Id` IN ({ids});")
W.append("INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`TextureKitId`,`Flags`,`ScriptName`,`VerifiedBuild`) VALUES")
W.append(commented([(f"({conv}, {ls[0][0]}, 0, 0, '{SCRIPTS.get(conv, '')}', -1)", cm) for conv, cm, ls in CONVS]))
W.append("")
W.append(f"DELETE FROM `conversation_line_template` WHERE `Id` BETWEEN {L_FIRST} AND {L_LAST};")
W.append("INSERT INTO `conversation_line_template` (`Id`,`UiCameraID`,`ActorIdx`,`Flags`,`ChatType`,`VerifiedBuild`) VALUES")
W.append(',\n'.join(f"({lid}, 0, {actor}, 0, 0, 0)" for lid, b, nxt, actor, conv, cre, grp in lines) + ';')
open(SRC + r"\world\2026_12_09_23_world_dialogue_conversations.sql", 'w', encoding='utf-8', newline='\n').write('\n'.join(W) + '\n')
print('ok', BT_FIRST, BT_LAST, L_FIRST, L_LAST)
