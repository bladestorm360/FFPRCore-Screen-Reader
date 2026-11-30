"""Original terrain labels in the supported UI languages."""

import json
from pathlib import Path
import sys

from modtext_opera_guide import LOCALES

ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / "data/common/mod_text.json"

# en | ja | fr | it | de | es | ko | zht | zhc | ru | pt | th
ROWS = """
Announce terrain|地形を読み上げる|Annoncer le terrain|Annuncia il terreno|Gelände ansagen|Anunciar terreno|지형 읽기|朗讀地形|朗读地形|Озвучить местность|Anunciar terreno|อ่านประเภทภูมิประเทศ
Arena|闘技場|Arène|Arena|Arena|Arena|투기장|競技場|竞技场|Арена|Arena|ลานประลอง
Built environment|建造物のある場所|Zone bâtie|Zona edificata|Bebautes Gebiet|Zona edificada|건조물 지역|建築區域|建筑区域|Застроенная местность|Área construída|บริเวณสิ่งปลูกสร้าง
Burning building|燃えている建物|Bâtiment en flammes|Edificio in fiamme|Brennendes Gebäude|Edificio en llamas|불타는 건물|燃燒的建築|燃烧的建筑|Горящее здание|Edifício em chamas|อาคารที่กำลังไหม้
Canal|運河|Canal|Canale|Kanal|Canal|운하|運河|运河|Канал|Canal|คลอง
Castle|城|Château|Castello|Schloss|Castillo|성|城堡|城堡|Замок|Castelo|ปราสาท
Cave|洞窟|Grotte|Grotta|Höhle|Cueva|동굴|洞窟|洞窟|Пещера|Caverna|ถ้ำ
Coast|海岸|Côte|Costa|Küste|Costa|해안|海岸|海岸|Побережье|Costa|ชายฝั่ง
Desert|砂漠|Désert|Deserto|Wüste|Desierto|사막|沙漠|沙漠|Пустыня|Deserto|ทะเลทราย
Floating terrain|浮遊地形|Terrain flottant|Terreno fluttuante|Schwebendes Gelände|Terreno flotante|떠 있는 지형|漂浮地形|漂浮地形|Парящая местность|Terreno flutuante|พื้นที่ลอยฟ้า
Flooded cave|水没した洞窟|Grotte inondée|Grotta allagata|Überflutete Höhle|Cueva inundada|물에 잠긴 동굴|淹水洞窟|淹水洞窟|Затопленная пещера|Caverna inundada|ถ้ำที่มีน้ำท่วม
Forest|森|Forêt|Foresta|Wald|Bosque|숲|森林|森林|Лес|Floresta|ป่า
Grassland|草原|Prairie|Prateria|Grasland|Pradera|초원|草原|草原|Луг|Pradaria|ทุ่งหญ้า
Indoors|屋内|Intérieur|Al chiuso|Innenbereich|Interior|실내|室內|室内|В помещении|Interior|ภายในอาคาร
Lava cave|溶岩の洞窟|Grotte de lave|Grotta di lava|Lavahöhle|Cueva de lava|용암 동굴|熔岩洞窟|熔岩洞窟|Лавовая пещера|Caverna de lava|ถ้ำลาวา
Library|図書館|Bibliothèque|Biblioteca|Bibliothek|Biblioteca|도서관|圖書館|图书馆|Библиотека|Biblioteca|ห้องสมุด
Machinery|機械設備|Installations mécaniques|Impianti meccanici|Maschinenanlagen|Instalaciones mecánicas|기계 설비|機械設施|机械设施|Механизмы|Instalações mecânicas|เขตเครื่องจักร
Marsh|湿地|Marais|Palude|Sumpf|Pantano|습지|沼澤|沼泽|Болото|Pântano|บึง
Meteorite|隕石|Météorite|Meteorite|Meteorit|Meteorito|운석|隕石|陨石|Метеорит|Meteorito|อุกกาบาต
Military camp|軍の野営地|Camp militaire|Accampamento militare|Militärlager|Campamento militar|군사 야영지|軍營|军营|Военный лагерь|Acampamento militar|ค่ายทหาร
Mountains|山地|Montagnes|Montagne|Gebirge|Montañas|산악 지대|山地|山地|Горы|Montanhas|ภูเขา
Ocean|海洋|Océan|Oceano|Ozean|Océano|대양|海洋|海洋|Океан|Oceano|มหาสมุทร
Otherworldly terrain|異世界の地形|Terrain surnaturel|Terreno ultraterreno|Übernatürliches Gelände|Terreno sobrenatural|이계의 지형|異界地形|异界地形|Иномирная местность|Terreno sobrenatural|ภูมิประเทศต่างมิติ
Pyramid|ピラミッド|Pyramide|Piramide|Pyramide|Pirámide|피라미드|金字塔|金字塔|Пирамида|Pirâmide|พีระมิด
Rift|次元の狭間|Faille dimensionnelle|Fenditura dimensionale|Dimensionsriss|Falla dimensional|차원의 틈|次元裂隙|次元裂隙|Разлом пространства|Fenda dimensional|รอยแยกมิติ
River|川|Rivière|Fiume|Fluss|Río|강|河流|河流|Река|Rio|แม่น้ำ
Rooftop|屋上|Toit|Tetto|Dach|Azotea|옥상|屋頂|屋顶|Крыша|Telhado|ดาดฟ้า
Ruins|遺跡|Ruines|Rovine|Ruinen|Ruinas|유적|遺跡|遗迹|Руины|Ruínas|ซากปรักหักพัง
Seafloor|海底|Fond marin|Fondale marino|Meeresboden|Fondo marino|해저|海床|海床|Морское дно|Fundo do mar|พื้นทะเล
Settlement|集落|Agglomération|Insediamento|Siedlung|Poblado|마을|聚落|聚落|Поселение|Povoado|ชุมชน
Ship deck|船の甲板|Pont du navire|Ponte della nave|Schiffsdeck|Cubierta del barco|갑판|船艙甲板|船舶甲板|Палуба корабля|Convés do navio|ดาดฟ้าเรือ
Ship graveyard|船の墓場|Cimetière de navires|Cimitero di navi|Schiffsfriedhof|Cementerio de barcos|난파선 묘지|船隻墓場|船只墓场|Кладбище кораблей|Cemitério de navios|สุสานเรือ
Shrine|神殿|Sanctuaire|Santuario|Schrein|Santuario|신전|神殿|神殿|Святилище|Santuário|วิหาร
Snow|雪|Neige|Neve|Schnee|Nieve|눈|雪地|雪地|Снег|Neve|หิมะ
Snowy mountains|雪山|Montagnes enneigées|Montagne innevate|Verschneites Gebirge|Montañas nevadas|눈 덮인 산|雪山|雪山|Заснеженные горы|Montanhas nevadas|ภูเขาหิมะ
Snowy settlement|雪の集落|Agglomération enneigée|Insediamento innevato|Verschneite Siedlung|Poblado nevado|눈 덮인 마을|雪中聚落|雪中聚落|Заснеженное поселение|Povoado nevado|ชุมชนที่ปกคลุมด้วยหิมะ
Stable|厩舎|Écurie|Scuderia|Stall|Establo|우리|獸欄|兽栏|Стойло|Estábulo|คอกสัตว์
Stone interior|石造りの屋内|Intérieur en pierre|Interno in pietra|Steinerner Innenraum|Interior de piedra|석조 실내|石造室內|石造室内|Каменное помещение|Interior de pedra|ภายในอาคารหิน
Terrain unavailable|地形を確認できません|Terrain indéterminé|Terreno non disponibile|Gelände unbekannt|Terreno indeterminado|지형을 확인할 수 없습니다|無法判定地形|无法判定地形|Местность не определена|Terreno indeterminado|ระบุภูมิประเทศไม่ได้
Tower|塔|Tour|Torre|Turm|Torre|탑|塔|塔|Башня|Torre|หอคอย
Train|列車|Train|Treno|Zug|Tren|열차|列車|列车|Поезд|Trem|รถไฟ
Underwater|水中|Sous l’eau|Sott’acqua|Unter Wasser|Bajo el agua|수중|水下|水下|Под водой|Submerso|ใต้น้ำ
Veldt|獣ヶ原|Veldt|Veldt|Bestienfeld|El Pastizal|야수 평원|獸原|兽原|Вельд|Veldt|ทุ่งหญ้า
Wasteland|荒地|Terre désolée|Landa desolata|Ödland|Yermo|황무지|荒地|荒地|Пустошь|Ermo|แดนรกร้าง
Waterfall|滝|Cascade|Cascata|Wasserfall|Cascada|폭포|瀑布|瀑布|Водопад|Cachoeira|น้ำตก
""".strip().splitlines()


def main():
    raw = CATALOG.read_text(encoding="utf-8")
    catalog = json.loads(raw)
    expected = {}
    for line in ROWS:
        values = line.split("|")
        assert len(values) == len(LOCALES) and all(values), values[0]
        expected[values[0]] = dict(zip(LOCALES, values))
    additions = {key: locales for key, locales in expected.items() if key not in catalog}
    if "--write" in sys.argv and additions:
        rows = json.dumps(additions, ensure_ascii=False, indent=2)[2:-2]
        CATALOG.write_text(raw[:raw.rfind("}")].rstrip() + ",\n" + rows + "\n}\n", encoding="utf-8")
        catalog.update(additions)
    assert all(catalog.get(key) == values for key, values in expected.items())
    print(f"{len(expected)} terrain labels verified in {len(LOCALES)} locales.")


if __name__ == "__main__":
    main()
