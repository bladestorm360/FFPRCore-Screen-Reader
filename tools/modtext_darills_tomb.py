"""Two original concise tomb instructions in all twelve supported languages."""
from pathlib import Path
import json,sys
ROOT=Path(__file__).resolve().parents[1]
ROWS=[
dict(en='Raise the water.',ja='水位を上げてください。',fr='Faites monter l’eau.',it='Alza il livello dell’acqua.',de='Hebe den Wasserstand an.',es='Sube el nivel del agua.',ko='수위를 올리세요.',zht='升高水位。',zhc='升高水位。',ru='Поднимите уровень воды.',pt='Eleve o nível da água.',th='เพิ่มระดับน้ำ'),
dict(en='Ride the turtle.',ja='カメに乗って移動してください。',fr='Traversez sur la tortue.',it='Sali sulla tartaruga.',de='Reite auf der Schildkröte.',es='Sube a la tortuga.',ko='거북이를 타세요.',zht='騎上烏龜。',zhc='骑上乌龟。',ru='Переправьтесь на черепахе.',pt='Monte na tartaruga.',th='ขึ้นขี่เต่า'),]
if __name__=='__main__':
    p=ROOT/'data/common/mod_text.json';d=json.loads(p.read_text(encoding='utf-8'))
    for row in ROWS:
        assert len(row)==12
        if'--check'in sys.argv:assert d.get(row['en'])==row
        else:assert row['en']not in d or d[row['en']]==row;d[row['en']]=row
    if'--check'not in sys.argv:p.write_text(json.dumps(d,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print('Darill: water and turtle instructions in all 12 languages.')
