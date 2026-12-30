"""Four original crossing instructions in all twelve supported languages."""
from pathlib import Path
import json,sys
ROOT=Path(__file__).resolve().parents[1]
LANGS=('en','ja','fr','it','de','es','ko','zht','zhc','ru','pt','th')
ROWS=[
('Cross the bridges. Avoid the moving guards.',
 '橋を渡ってください。動いている見張りを避けてください。',
 'Traversez les ponts. Évitez les gardes mobiles.',
 'Attraversa i ponti. Evita le guardie in movimento.',
 'Überquere die Brücken. Weiche den beweglichen Wachen aus.',
 'Cruza los puentes. Evita a los guardias que se mueven.',
 '다리를 건너세요. 움직이는 경비병을 피하세요.',
 '穿過橋樑，避開移動的守衛。',
 '穿过桥梁，避开移动的守卫。',
 'Перейдите мосты. Избегайте движущихся стражников.',
 'Atravesse as pontes. Evite os guardas em movimento.',
 'ข้ามสะพานและหลบยามที่เคลื่อนที่'),
('Use the stepping stones to reach Gogo.',
 '足場を渡ってゴゴのところへ進んでください。',
 'Utilisez les plateformes pour rejoindre Gogo.',
 'Usa le piattaforme per raggiungere Gogo.',
 'Nutze die Plattformen, um Gogo zu erreichen.',
 'Usa las plataformas para llegar a Gogo.',
 '발판을 건너 고고에게 가세요.',
 '利用踏腳石前往戈戈所在處。',
 '利用踏脚石前往戈戈所在处。',
 'Доберитесь до Гого по каменным опорам.',
 'Use as plataformas para chegar a Gogo.',
 'ใช้แท่นเหยียบเพื่อไปหาโกโก'),
('Step on {0} to open the return passage.',
 '{0}を踏んで帰り道を開いてください。',
 'Marchez sur {0} pour ouvrir le passage de retour.',
 'Sali su {0} per aprire il passaggio di ritorno.',
 'Tritt auf {0}, um den Rückweg zu öffnen.',
 'Pisa {0} para abrir el paso de regreso.',
 '{0}을 밟아 돌아가는 통로를 여세요.',
 '踩下{0}打開回程通道。',
 '踩下{0}打开回程通道。',
 'Наступите на {0}, чтобы открыть обратный проход.',
 'Pise em {0} para abrir a passagem de volta.',
 'เหยียบ {0} เพื่อเปิดทางกลับ'),
('Step on {0} to raise the stepping stones.',
 '{0}に乗って飛び石を上げてください。',
 'Marchez sur {0} pour faire monter les pierres de passage.',
 'Sali su {0} per sollevare le pietre di passaggio.',
 'Tritt auf {0}, um die Trittsteine anzuheben.',
 'Pisa {0} para elevar las piedras.',
 '{0}을(를) 밟아 디딤돌을 올리세요.',
 '踩上 {0} 以升起踏石。',
 '踩上 {0} 以升起踏石。',
 'Наступите на {0}, чтобы поднять камни-платформы.',
 'Pise em {0} para erguer as pedras de apoio.',
 'เหยียบ {0} เพื่อยกแท่นหินก้าวข้าม')]

def main():
    path=ROOT/'data/common/mod_text.json';data=json.loads(path.read_text(encoding='utf-8'))
    for row in ROWS:
        assert len(row)==len(LANGS)
        expected=dict(zip(LANGS,row));key=row[0]
        assert all(s and s.count('{0}')==key.count('{0}')for s in expected.values())
        if '--check'in sys.argv:assert data.get(key)==expected,key
        else:
            assert key not in data or data[key]==expected,key
            data[key]=expected
    if '--check'not in sys.argv:path.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print('Crossing instructions: four keys/twelve languages; placeholders checked.')
if __name__=='__main__':main()
