"""Verify the localized names of puzzle choices against the installed game's extracted text tables."""
from pathlib import Path
import json
import sys

ROOT = Path(__file__).resolve().parents[1]
DUMP = ROOT.parent / 'tools/mapdump'
LANG = ('en', 'ja', 'fr', 'it', 'de', 'es', 'ko', 'zht', 'zhc', 'ru', 'th', 'pt')
CHOOSE = dict(zip(LANG, (
    'Choose {0}.', '「{0}」を選んでください。', 'Choisissez « {0} ».', 'Scegli «{0}».',
    'Wähle „{0}“.', 'Elige «{0}».', '‘{0}’을(를) 고르세요.', '選擇「{0}」。',
    '选择“{0}”。', 'Выберите «{0}».', 'เลือก “{0}”', 'Escolha “{0}”.',
)))
SHADOW = dict(zip(LANG, ('Shadow', 'シャドウ', 'Shadow', 'Shadow', 'Shadow', 'Shadow',
                         '섀도', '暗影', '暗影', 'Шэдоу', 'ชาโดว์', 'Shadow')))
NATIVE = {
    'Yes': 'S9999_999_c_01', 'No': 'S9999_999_c_02',
    'Flick the switch': 'E0459_00_408_c_01', 'Courage': 'E0075_00_060_c_02',
    'Remove disguise': 'E0077_00_048_c_01', 'Remove her bindings': 'E0079_01_050_c_01',
    'Take it': 'E0082_00_050_c_01', 'Wind the clock': 'E0083_00_052_c_01',
    'Hop aboard': 'E0248_00_095_c_02', 'Send it': 'E0225_00_088_c_01',
    'Jump': 'E0218_00_375_c_01', 'Sure!': 'E0731_00_383_c_01',
    'Take the wheel': 'E0412_00_119_c_01', 'Wait': 'E0607_00_431_c_02',
    'Gotta wait for Shadow…': 'E0607_00_431_c_04',
    'Straight': 'E0141_00_345_c_01', 'Left': 'E1048_00_347_c_02',
    'WEHT': 'E0696_00_466_c_04', 'DLRO': 'E0696_00_466_c_01',
    'QSSI': 'E0696_00_466_c_03', 'ERAU': 'E0696_00_466_c_02',
}


def table(game, name, lang):
    path = DUMP / f'ff{game}_master/{name}_{lang}.txt'
    return dict(line.split('\t', 1) for line in path.read_text(encoding='utf-8-sig').splitlines()
                if '\t' in line)


def label(raw, lang):
    # Keep the words of the visible option. Parentheses/quotes are UI styling.
    value = raw.strip().replace('(SHADOW)', SHADOW[lang]).replace('<josa(이,가)>', '가')
    value = value.strip('()"“”‘’\'«»「」『』 ')
    if value.endswith('...'):
        return value[:-3] + '…'
    return value.rstrip('.。')


def choice_rows():
    common_path = ROOT / 'data/common/mod_text.json'
    common = json.loads(common_path.read_text(encoding='utf-8'))
    catalogs = {game: {} for game in (0, 5, 6)}
    catalogs[0][CHOOSE['en']] = CHOOSE

    def add(game, key, lang, value):
        catalogs[game].setdefault(key, {})[lang] = value

    for lang in LANG:
        source = table(6, 'story_mes', lang)
        names = {name: label(source[key], lang) for name, key in NATIVE.items()}
        def native(key):
            return label(source[key], lang)

        if lang == 'en':
            assert all(name == value for name, value in names.items()), names
        yes5 = label(table(5, 'system', lang)['MSG_SYSTEM_099'], lang)
        guide = lambda *options: CHOOSE[lang].format(', '.join(names[opt] for opt in options))

        for name in ('Yes', 'Flick the switch', 'Courage', 'Remove disguise', 'Remove her bindings',
                     'Take it', 'Wind the clock', 'Hop aboard', 'Send it', 'Jump', 'Take the wheel'):
            add(6, CHOOSE['en'].format(name), lang, guide(name))
        add(6, 'Lethe first fork choice', lang, guide('Straight'))
        add(6, 'Lethe second fork choice', lang, guide('Left'))

        examine = common['Examine the gravestone'][lang]
        inscription = [native('E0696_02_466_c_01')] + [names[name] for name in ('WEHT', 'DLRO', 'QSSI', 'ERAU')]
        epitaph = CHOOSE[lang].format(', '.join(inscription))
        stop = '。' if lang in ('ja', 'zhc', 'zht') else '.'
        add(6, 'Examine the gravestone. Choose Yes, then WEHT, DLRO, QSSI, ERAU.', lang,
            f'{examine.rstrip(".。")} {stop} {epitaph}'.replace(f' {stop}', stop))

        # These prefixes and follow-up instructions are mod prose. The answer
        # words themselves come from the game's locale-specific prompt labels.
        again = AGAIN[lang]
        operate = common['Operate {0}.'][lang]
        add(6, 'Operate {0}. Choose Flick the switch, then request guidance again.', lang,
            f'{operate} {guide("Flick the switch")} {again}')
        add(6, 'At the airship prompt, choose No to stay here.', lang, guide('No'))
        wait = WAIT[lang].format(names['Wait'], names['Gotta wait for Shadow…'])
        add(6, 'Choose Wait or Gotta wait for Shadow to stay at the edge.', lang, wait)
        add(6, 'Choose “Sure!” to buy Rust Rid for 1000 gil.', lang, BUY[lang].format(names['Sure!']))
        add(6, 'Choose Yes to read the letter, then Yes to deliver the reply.', lang,
            LETTER[lang].format(native('E0727_00_278_c_01'), native('E0727_02_278_c_01')))
        add(6, 'Choose Yes to feed at least 22 coral at once.', lang,
            CORAL[lang].format(native('E0943_00_540_c_01')))
        keep_coral = CHOOSE[lang].format(native('E0943_00_540_c_02'))
        add(6, 'Choose No to keep the coral, then request guidance again.', lang, f'{keep_coral} {again}')
        add(6, 'Move one step north into the bed, then choose Yes to rest.', lang,
            f'{BED[lang]} {guide("Yes")}')
        add(6, 'Choose Yes to take the magicite, then win the battle.', lang, f'{guide("Yes")} {WIN[lang]}')
        add(5, 'Examine the chest. Choose Yes to open the passage.', lang,
            f'{CHEST[lang]} {CHOOSE[lang].format(yes5)}')
        add(5, 'Choose Yes, then win the battle.', lang, f'{CHOOSE[lang].format(yes5)} {WIN[lang]}')
    for catalog in catalogs.values():
        for key, row in catalog.items():
            # The English sentence is also the lookup key and fallback.
            if not key.startswith('Lethe '):
                row['en'] = key
    return catalogs


LETTER = dict(zip(LANG, (
    'Choose {0} to read the letter, then {1} to deliver the reply.',
    '「{0}」を選んで手紙を読み、「{1}」を選んで返事を届けてください。',
    'Choisissez « {0} » pour lire la lettre, puis « {1} » pour livrer la réponse.',
    'Scegli «{0}» per leggere la lettera, poi «{1}» per consegnare la risposta.',
    'Wähle „{0}“, um den Brief zu lesen, und „{1}“, um die Antwort zuzustellen.',
    'Elige «{0}» para leer la carta y luego «{1}» para entregar la respuesta.',
    '‘{0}’을(를) 골라 편지를 읽고, ‘{1}’을(를) 골라 답장을 전하세요.',
    '選擇「{0}」閱讀信件，再選「{1}」送出回信。',
    '选择“{0}”阅读信件，再选“{1}”送出回信。',
    'Выберите «{0}», чтобы прочитать письмо, а затем «{1}», чтобы доставить ответ.',
    'เลือก “{0}” เพื่ออ่านจดหมาย แล้วเลือก “{1}” เพื่อส่งคำตอบ',
    'Escolha “{0}” para ler a carta e depois “{1}” para entregar a resposta.',
)))
CORAL = dict(zip(LANG, (
    'Choose {0} to feed at least 22 coral at once.', '「{0}」を選び、一度にサンゴを22個以上与えてください。',
    'Choisissez « {0} » pour donner au moins 22 coraux d’un coup.', 'Scegli «{0}» per dare almeno 22 coralli in una volta.',
    'Wähle „{0}“, um mindestens 22 Korallen auf einmal zu füttern.', 'Elige «{0}» para darle al menos 22 corales de una vez.',
    '‘{0}’을(를) 골라 산호를 한 번에 22개 이상 주세요.', '選擇「{0}」，一次餵至少22個珊瑚。',
    '选择“{0}”，一次喂至少22个珊瑚。', 'Выберите «{0}», чтобы скормить за раз не меньше 22 кораллов.',
    'เลือก “{0}” เพื่อป้อนปะการังอย่างน้อย 22 ชิ้นในครั้งเดียว', 'Escolha “{0}” para dar pelo menos 22 corais de uma vez.',
)))
BUY = dict(zip(LANG, (
    'Choose “{0}” to buy Rust Rid for 1000 gil.', '「{0}」を選び、1000ギルでサビトレールを買ってください。',
    'Choisissez « {0} » pour acheter le dérouillant pour 1000 gils.', 'Scegli «{0}» per comprare l’antiruggine per 1000 guil.',
    'Wähle „{0}“, um den Rostlöser für 1000 Gil zu kaufen.', 'Elige «{0}» para comprar el antioxidante por 1000 guiles.',
    '‘{0}’을(를) 골라 녹 제거제를 1000길에 사세요.', '選擇「{0}」，以1000金幣購買除鏽劑。',
    '选择“{0}”，以1000金币购买除锈剂。', 'Выберите «{0}», чтобы купить средство от ржавчины за 1000 гил.',
    'เลือก “{0}” เพื่อซื้อน้ำยาขจัดสนิมในราคา 1000 กิล', 'Escolha “{0}” para comprar o removedor de ferrugem por 1000 gil.',
)))
BED = dict(zip(LANG, (
    'Move one step north into the bed.', '北へ一歩進んでベッドに入ってください。', 'Avancez d’un pas au nord vers le lit.',
    'Fai un passo a nord verso il letto.', 'Geh einen Schritt nach Norden zum Bett.', 'Da un paso al norte hacia la cama.',
    '북쪽으로 한 걸음 움직여 침대로 가세요.', '向北走一步到床邊。', '向北走一步到床边。',
    'Сделайте шаг на север к кровати.', 'เดินไปทางเหนือหนึ่งก้าวเข้าหาเตียง', 'Dê um passo para o norte até a cama.',
)))
WIN = dict(zip(LANG, (
    'Win the battle.', '戦闘に勝ってください。', 'Remportez le combat.', 'Vinci la battaglia.', 'Gewinne den Kampf.',
    'Gana el combate.', '전투에서 이기세요.', '贏得戰鬥。', '赢得战斗。', 'Выиграйте бой.', 'ชนะการต่อสู้', 'Vença a batalha.',
)))
CHEST = dict(zip(LANG, (
    'Examine the chest.', '宝箱を調べてください。', 'Examinez le coffre.', 'Esamina il forziere.', 'Untersuche die Truhe.',
    'Examina el cofre.', '상자를 조사하세요.', '調查寶箱。', '调查宝箱。', 'Осмотрите сундук.', 'สำรวจหีบ', 'Examine o baú.',
)))
AGAIN = dict(zip(LANG, (
    'Request guidance again.', 'もう一度ガイドを呼び出してください。', 'Demandez de nouveau le guide.',
    'Richiedi di nuovo la guida.', 'Rufe die Hilfe erneut auf.', 'Vuelve a pedir la guía.',
    '안내를 다시 요청하세요.', '再次請求引導。', '再次请求引导。', 'Снова запросите подсказку.',
    'ขอคำแนะนำอีกครั้ง', 'Peça orientação novamente.',
)))
WAIT = dict(zip(LANG, (
    'Choose {0} or {1} to stay at the edge.', '「{0}」か「{1}」を選んで崖の端に残ってください。',
    'Choisissez « {0} » ou « {1} » pour rester au bord.', 'Scegli «{0}» o «{1}» per restare sul bordo.',
    'Wähle „{0}“ oder „{1}“, um am Rand zu bleiben.', 'Elige «{0}» o «{1}» para quedarte al borde.',
    '‘{0}’ 또는 ‘{1}’을(를) 골라 가장자리에 머무르세요.', '選擇「{0}」或「{1}」留在邊緣。',
    '选择“{0}”或“{1}”留在边缘。', 'Выберите «{0}» или «{1}», чтобы остаться на краю.',
    'เลือก “{0}” หรือ “{1}” เพื่ออยู่ที่ขอบ', 'Escolha “{0}” ou “{1}” para ficar na borda.',
)))


def main():
    for game, rows in choice_rows().items():
        directory = 'common' if game == 0 else f'ff{game}'
        path = ROOT / f'data/{directory}/mod_text.json'
        catalog = json.loads(path.read_text(encoding='utf-8'))
        if '--check' in sys.argv:
            for key, row in rows.items():
                assert catalog.get(key) == row, (directory, key)
        else:
            catalog.update(rows)
            path.write_text(json.dumps(catalog, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print('Known choice labels match the native Pixel Remaster text tables in all 12 locales.')


if __name__ == '__main__':
    main()
