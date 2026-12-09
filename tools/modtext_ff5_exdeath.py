"""Castle Exdeath guide instructions in all supported game languages."""
import json
import sys

from author_ff5_exdeath import ROOT, STOP, RETRY, REARM, RESTORE

KEYS = STOP, RETRY, REARM, RESTORE
TEXT = {
    'en': KEYS,
    'ja': ('床を止めてください。停止後か戦闘終了後にもう一度ガイドを呼び出してください。', '床を動かし直し、もう一度ガイドを呼び出してください。', '南に一歩、次に北に一歩進んで床を動かし直してください。', 'このマスを踏んで橋を元に戻してください。'),
    'fr': ('Arrêtez le sol. Redemandez le guide après son arrêt ou après le combat.', 'Relancez le sol, puis redemandez le guide.', 'Faites un pas au sud puis un au nord pour relancer le sol.', 'Marchez sur cette case pour rétablir le pont.'),
    'it': ('Ferma il pavimento. Richiedi la guida quando si ferma o dopo lo scontro.', 'Riavvia il pavimento, poi richiedi la guida.', 'Fai un passo a sud, poi uno a nord, per riavviare il pavimento.', 'Calpesta questa casella per ripristinare il ponte.'),
    'de': ('Halte den Boden an. Fordere nach dem Stillstand oder dem Kampf erneut Führung an.', 'Setze den Boden erneut in Bewegung und fordere dann Führung an.', 'Gehe einen Schritt nach Süden und dann einen nach Norden, um den Boden wieder zu starten.', 'Betritt dieses Feld, um die Brücke wiederherzustellen.'),
    'es': ('Detén el suelo. Pide la guía cuando se detenga o después del combate.', 'Vuelve a mover el suelo y pide la guía de nuevo.', 'Da un paso al sur y otro al norte para volver a mover el suelo.', 'Pisa esta casilla para restaurar el puente.'),
    'ko': ('바닥을 멈추세요. 멈춘 뒤나 전투가 끝난 뒤 안내를 다시 요청하세요.', '바닥을 다시 움직인 뒤 안내를 다시 요청하세요.', '남쪽으로 한 걸음, 북쪽으로 한 걸음 이동해 바닥을 다시 움직이세요.', '이 칸을 밟아 다리를 복구하세요.'),
    'zht': ('停下地板。停止後或戰鬥結束後再次要求導引。', '重新啟動地板，然後再次要求導引。', '先向南一步，再向北一步，重新啟動地板。', '踩上這一格以恢復橋樑。'),
    'zhc': ('停下地板。停止后或战斗结束后再次请求引导。', '重新启动地板，然后再次请求引导。', '先向南一步，再向北一步，重新启动地板。', '踩上这一格以恢复桥梁。'),
    'ru': ('Остановите пол. Запросите подсказку после его остановки или после боя.', 'Запустите пол снова, затем запросите подсказку.', 'Сделайте шаг на юг, затем шаг на север, чтобы снова запустить пол.', 'Наступите на эту клетку, чтобы восстановить мост.'),
    'pt': ('Pare o piso. Peça orientação quando ele parar ou após a batalha.', 'Acione o piso de novo e peça orientação novamente.', 'Dê um passo ao sul e outro ao norte para acionar o piso de novo.', 'Pise neste quadrado para restaurar a ponte.'),
    'th': ('หยุดพื้น แล้วขอคำแนะนำอีกครั้งเมื่อพื้นหยุดหรือหลังการต่อสู้', 'เริ่มให้พื้นเคลื่อนอีกครั้ง แล้วขอคำแนะนำใหม่', 'ก้าวไปทางใต้หนึ่งก้าว แล้วไปทางเหนือหนึ่งก้าวเพื่อให้พื้นเคลื่อนอีกครั้ง', 'เหยียบช่องนี้เพื่อคืนสภาพสะพาน'),
}

TIMING = (
    "{0}. On cue, move one step {1}.",
    "Step North once to restart the floor.",
    "Request directions again on the moving floor for the timed step.",
    "Timing unavailable. Wait on the moving floor.",
    "Puzzle Timing Cues",
    "Play a tone with the spoken direction for timed puzzle steps.",
)
TIMING_TEXT = {
    'en': TIMING,
    'ja': ('{0}。合図があったら「{1}」へ一歩進んでください。', '北へ一歩進んで床を動かし直してください。', '動く床の上でもう一度道順を確認し、一歩進む合図を待ってください。', 'タイミングを案内できません。動く床の上で待ってください。', 'パズルのタイミング音', 'タイミングが必要なパズルで、方向の読み上げとともに音を鳴らします。'),
    'fr': ('{0}. Au signal, faites un pas dans cette direction. {1}.', 'Faites un pas vers le nord pour relancer le sol.', 'Redemandez les directions sur le sol mobile pour savoir quand faire le pas.', 'Synchronisation indisponible. Attendez sur le sol mobile.', 'Signaux sonores des énigmes', 'Joue un son avec la direction annoncée pour les étapes minutées.'),
    'it': ('{0}. Al segnale, fai un passo in questa direzione. {1}.', 'Fai un passo verso nord per far ripartire il pavimento.', 'Sul pavimento mobile, chiedi di nuovo le indicazioni per sapere quando fare il passo.', 'Tempismo non disponibile. Aspetta sul pavimento mobile.', 'Segnali sonori degli enigmi', 'Riproduce un suono con la direzione annunciata nei passaggi a tempo.'),
    'de': ('{0}. Gehe beim Signal einen Schritt in diese Richtung. {1}.', 'Gehe einen Schritt nach Norden, um den Boden wieder zu starten.', 'Rufe auf dem beweglichen Boden erneut die Wegbeschreibung für den nächsten Schritt ab.', 'Timing nicht verfügbar. Warte auf dem beweglichen Boden.', 'Signaltöne für Rätsel', 'Spielt bei zeitkritischen Rätselschritten zusätzlich zur Richtungsansage einen Ton ab.'),
    'es': ('{0}. Al oír la señal, da un paso en esta dirección. {1}.', 'Da un paso al norte para volver a mover el suelo.', 'Vuelve a pedir indicaciones en el suelo móvil para saber cuándo dar el paso.', 'No se puede indicar el momento. Espera sobre el suelo móvil.', 'Señales sonoras de puzles', 'Reproduce un tono junto con la dirección hablada en los pasos cronometrados.'),
    'ko': ('{0}. 신호가 들리면 {1} 방향으로 한 걸음 이동하세요.', '북쪽으로 한 걸음 이동해 바닥을 다시 움직이세요.', '움직이는 바닥에서 길 안내를 다시 요청해 한 걸음 이동할 타이밍을 확인하세요.', '타이밍을 안내할 수 없습니다. 움직이는 바닥에서 기다리세요.', '퍼즐 타이밍 신호음', '타이밍이 필요한 퍼즐에서 방향 안내와 함께 신호음을 재생합니다.'),
    'zht': ('{0}。聽到提示時，朝「{1}」走一步。', '向北走一步，重新啟動地板。', '站上移動地板後再次要求路線，聽取踏出一步的時機。', '無法提示時機。請在移動地板上等待。', '謎題時機提示音', '在需要掌握時機的謎題步驟中，播報方向時一併播放提示音。'),
    'zhc': ('{0}。听到提示时，朝“{1}”走一步。', '向北走一步，重新启动地板。', '站上移动地板后再次请求路线，听取踏出一步的时机。', '无法提示时机。请在移动地板上等待。', '谜题时机提示音', '在需要掌握时机的谜题步骤中，播报方向时一并播放提示音。'),
    'ru': ('{0}. По сигналу сделайте один шаг в указанном направлении. {1}.', 'Сделайте шаг на север, чтобы снова запустить пол.', 'Снова запросите маршрут на движущемся полу, чтобы узнать, когда шагнуть.', 'Момент шага определить не удалось. Подождите на движущемся полу.', 'Звуковые сигналы головоломок', 'В нужный момент воспроизводит сигнал вместе с голосовой подсказкой направления.'),
    'pt': ('{0}. Ao ouvir o sinal, dê um passo nesta direção. {1}.', 'Dê um passo para o norte para acionar o piso de novo.', 'Peça as direções de novo no piso móvel para saber quando dar o passo.', 'Não foi possível indicar o momento. Aguarde no piso móvel.', 'Sinais sonoros de quebra-cabeças', 'Toca um sinal junto com a direção falada nas etapas que exigem precisão.'),
    'th': ('{0} เมื่อได้ยินสัญญาณ ให้ก้าวหนึ่งก้าวไปทาง {1}', 'ก้าวไปทางเหนือหนึ่งก้าวเพื่อให้พื้นเคลื่อนอีกครั้ง', 'ขอเส้นทางอีกครั้งเมื่ออยู่บนพื้นเคลื่อนที่เพื่อฟังจังหวะก้าว', 'ไม่สามารถบอกจังหวะได้ ให้รออยู่บนพื้นเคลื่อนที่', 'เสียงบอกจังหวะปริศนา', 'เล่นเสียงพร้อมคำบอกทิศทางในขั้นตอนที่ต้องจับจังหวะ'),
}

def main():
    check = '--check' in sys.argv
    path = ROOT / 'data/ff5/mod_text.json'
    data = json.loads(path.read_text(encoding='utf-8'))
    for keys, text in ((KEYS, TEXT), (TIMING, TIMING_TEXT)):
        for index, key in enumerate(keys):
            expected = {language: lines[index] for language, lines in text.items()}
            if check:
                assert data[key] == expected
            else:
                assert key not in data or data[key] == expected
                data[key] = expected
    if not check:
        path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print('Castle Exdeath: ten guide and menu entries in all 12 locales.')

if __name__ == '__main__':
    main()
