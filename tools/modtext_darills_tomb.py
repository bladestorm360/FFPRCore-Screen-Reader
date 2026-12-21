"""Two original concise tomb instructions in all twelve supported languages."""
from pathlib import Path
import json,sys
ROOT=Path(__file__).resolve().parents[1]
ROWS=[
dict(en='Raise the water, then request guidance again.',ja='水位を上げてから、もう一度ガイドを呼び出してください。',fr='Faites monter l’eau, puis redemandez le guidage.',it='Alza il livello dell’acqua, poi richiedi la guida.',de='Hebe den Wasserstand und fordere erneut Führung an.',es='Sube el nivel del agua y vuelve a pedir indicaciones.',ko='수위를 올린 후 안내를 다시 요청하세요.',zht='升高水位，然後再次請求引導。',zhc='升高水位，然后再次请求引导。',ru='Поднимите уровень воды и снова запросите подсказку.',pt='Eleve o nível da água e peça orientação novamente.',th='เพิ่มระดับน้ำแล้วขอคำแนะนำอีกครั้ง'),
dict(en='Ride the turtle, then request guidance again.',ja='カメに乗って移動してから、もう一度ガイドを呼び出してください。',fr='Traversez sur la tortue, puis redemandez le guidage.',it='Attraversa sulla tartaruga, poi richiedi la guida.',de='Fahre mit der Schildkröte und fordere erneut Führung an.',es='Cruza sobre la tortuga y vuelve a pedir indicaciones.',ko='거북이를 타고 이동한 후 안내를 다시 요청하세요.',zht='乘烏龜渡過，然後再次請求引導。',zhc='乘乌龟渡过，然后再次请求引导。',ru='Переправьтесь на черепахе и снова запросите подсказку.',pt='Atravesse na tartaruga e peça orientação novamente.',th='ขี่เต่าข้ามไปแล้วขอคำแนะนำอีกครั้ง'),]
if __name__=='__main__':
    p=ROOT/'data/common/mod_text.json';d=json.loads(p.read_text(encoding='utf-8'))
    for row in ROWS:
        assert len(row)==12
        if'--check'in sys.argv:assert d.get(row['en'])==row
        else:assert row['en']not in d or d[row['en']]==row;d[row['en']]=row
    if'--check'not in sys.argv:p.write_text(json.dumps(d,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print('Darill: water and turtle instructions in all 12 languages.')
