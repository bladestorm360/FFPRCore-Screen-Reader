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
    "{0}. Wait on the moving floor. Step north once at the timing tone.",
    "Step North once to restart the floor.",
    "Use the puzzle guide to time the next step.",
)
TIMING_TEXT = {
    'en': TIMING,
    'ja': ('{0}。動く床の上で待ち、合図の音が鳴ったら北へ一歩進んでください。', '北へ一歩進んで床を動かし直してください。', '次の一歩のタイミングはパズルガイドで確認してください。'),
    'fr': ('{0}. Attendez sur le sol mobile. Au signal sonore, faites un pas vers le nord.', 'Faites un pas vers le nord pour relancer le sol.', 'Utilisez le guide des énigmes pour savoir quand faire le prochain pas.'),
    'it': ('{0}. Aspetta sul pavimento mobile. Al segnale acustico, fai un passo verso nord.', 'Fai un passo verso nord per far ripartire il pavimento.', 'Usa la guida agli enigmi per capire quando fare il prossimo passo.'),
    'de': ('{0}. Warte auf dem beweglichen Boden. Gehe beim Signalton einen Schritt nach Norden.', 'Gehe einen Schritt nach Norden, um den Boden wieder zu starten.', 'Nutze die Rätselhilfe für den richtigen Zeitpunkt des nächsten Schritts.'),
    'es': ('{0}. Espera sobre el suelo móvil. Da un paso al norte cuando oigas la señal.', 'Da un paso al norte para volver a mover el suelo.', 'Usa la guía de puzles para saber cuándo dar el siguiente paso.'),
    'ko': ('{0}. 움직이는 바닥 위에서 기다리세요. 신호음이 울리면 북쪽으로 한 걸음 이동하세요.', '북쪽으로 한 걸음 이동해 바닥을 다시 움직이세요.', '퍼즐 안내를 사용해 다음 걸음의 타이밍을 확인하세요.'),
    'zht': ('{0}。在移動地板上等待。聽到提示音時向北走一步。', '向北走一步，重新啟動地板。', '使用謎題指南掌握踏出下一步的時機。'),
    'zhc': ('{0}。在移动地板上等待。听到提示音时向北走一步。', '向北走一步，重新启动地板。', '使用谜题指南掌握迈出下一步的时机。'),
    'ru': ('{0}. Подождите на движущемся полу. По звуковому сигналу сделайте шаг на север.', 'Сделайте шаг на север, чтобы снова запустить пол.', 'Используйте подсказку к головоломке, чтобы выбрать момент для следующего шага.'),
    'pt': ('{0}. Aguarde no piso móvel. Ao ouvir o sinal, dê um passo para o norte.', 'Dê um passo para o norte para acionar o piso de novo.', 'Use o guia de quebra-cabeças para saber quando dar o próximo passo.'),
    'th': ('{0} รออยู่บนพื้นที่กำลังเคลื่อน เมื่อได้ยินเสียงสัญญาณให้ก้าวไปทางเหนือหนึ่งก้าว', 'ก้าวไปทางเหนือหนึ่งก้าวเพื่อให้พื้นเคลื่อนอีกครั้ง', 'ใช้คู่มือปริศนาเพื่อจับจังหวะก้าวถัดไป'),
}

UNAVAILABLE = "Timing tone unavailable. One step north stops the moving floor."
UNAVAILABLE_TEXT = {
    'en': UNAVAILABLE,
    'ja': '合図の音を鳴らせません。北へ一歩進むと動く床が止まります。',
    'fr': 'Signal sonore indisponible. Un pas vers le nord arrête le sol mobile.',
    'it': 'Segnale acustico non disponibile. Un passo verso nord ferma il pavimento.',
    'de': 'Kein Signalton verfügbar. Ein Schritt nach Norden hält den Boden an.',
    'es': 'La señal sonora no está disponible. Un paso al norte detiene el suelo.',
    'ko': '신호음을 재생할 수 없습니다. 북쪽으로 한 걸음 이동하면 바닥이 멈춥니다.',
    'zht': '無法播放提示音。向北走一步即可停下移動地板。',
    'zhc': '无法播放提示音。向北走一步即可停下移动地板。',
    'ru': 'Звуковой сигнал недоступен. Один шаг на север остановит движущийся пол.',
    'pt': 'Sinal sonoro indisponível. Dê um passo para o norte para parar o piso móvel.',
    'th': 'ไม่สามารถเล่นเสียงสัญญาณได้ ก้าวไปทางเหนือหนึ่งก้าวเพื่อหยุดพื้น',
}

def main():
    check = '--check' in sys.argv
    path = ROOT / 'data/ff5/mod_text.json'
    data = json.loads(path.read_text(encoding='utf-8'))
    unavailable = {lang: (value,) for lang, value in UNAVAILABLE_TEXT.items()}
    for keys, text in ((KEYS, TEXT), (TIMING, TIMING_TEXT), ((UNAVAILABLE,), unavailable)):
        for index, key in enumerate(keys):
            expected = {language: lines[index] for language, lines in text.items()}
            if check:
                assert data[key] == expected
            else:
                assert key not in data or data[key] == expected
                data[key] = expected
    if not check:
        path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print('Castle Exdeath: eight instructions in all 12 locales.')

if __name__ == '__main__':
    main()
