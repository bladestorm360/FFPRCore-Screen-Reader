"""Floating Continent chest guidance and Pathfinder status in all 12 languages."""
from pathlib import Path
import json,sys
from author_floating_continent_guide import MISSED
ROOT=Path(__file__).resolve().parents[1]
ROWS={
 MISSED:dict(en=MISSED,ja='崩壊により、その宝箱には到達できません。{0}へ進んでください。',fr='Ce coffre est inaccessible après l’effondrement. Continuez vers {0}.',it='Quel forziere è irraggiungibile dopo il crollo. Prosegui verso {0}.',de='Diese Truhe ist nach dem Einsturz nicht mehr erreichbar. Gehe weiter zu {0}.',es='Ese cofre queda aislado tras el derrumbe. Continúa hacia {0}.',ko='붕괴 후에는 그 보물 상자에 갈 수 없습니다. {0}(으)로 계속 이동하세요.',zht='崩塌後已無法到達那個寶箱。繼續前往{0}。',zhc='崩塌后已无法到达那个宝箱。继续前往{0}。',ru='После обвала этот сундук недоступен. Продолжайте к {0}.',pt='Esse baú ficou inacessível após o desabamento. Continue até {0}.',th='หลังทางถล่มจะไปถึงหีบใบนั้นไม่ได้แล้ว ไปต่อที่ {0}')}
ROWS.update({
 'Available during the timed escape.': dict(
    en='Available during the timed escape.', ja='制限時間付きの脱出中に取れます。',
    fr='Accessible pendant la fuite chronométrée.', it='Accessibile durante la fuga a tempo.',
    de='Während der Flucht mit Zeitlimit erreichbar.', es='Accesible durante la huida contrarreloj.',
    ko='시간 제한이 있는 탈출 중에 열 수 있습니다.', zht='可以在限時逃脫時取得。',
    zhc='可以在限时逃脱时取得。', ru='Доступен во время побега с ограничением по времени.',
    pt='Disponível durante a fuga cronometrada.', th='เปิดได้ระหว่างการหลบหนีแบบจำกัดเวลา'),
 'The collapse has cut off this chest.': dict(
    en='The collapse has cut off this chest.', ja='崩落でこの宝箱への道が断たれました。',
    fr='L’effondrement a coupé l’accès à ce coffre.', it='Il crollo ha bloccato l’accesso a questo forziere.',
    de='Der Einsturz hat den Weg zu dieser Truhe abgeschnitten.', es='El derrumbe ha bloqueado el acceso a este cofre.',
    ko='붕괴로 이 보물 상자에 가는 길이 막혔습니다.', zht='崩塌已切斷通往這個寶箱的路。',
    zhc='崩塌已切断通往这个宝箱的路。', ru='Обвал отрезал путь к этому сундуку.',
    pt='O desabamento bloqueou o acesso a este baú.', th='ทางถล่มปิดเส้นทางไปยังหีบใบนี้แล้ว'),
 'Continue through the escape route to reach this chest.': dict(
    en='Continue through the escape route to reach this chest.', ja='脱出ルートを進むと、この宝箱にたどり着けます。',
    fr='Poursuivez sur le chemin de fuite pour atteindre ce coffre.', it='Continua lungo la via di fuga per raggiungere questo forziere.',
    de='Folge dem Fluchtweg weiter, um diese Truhe zu erreichen.', es='Sigue por la ruta de escape para llegar a este cofre.',
    ko='탈출 경로를 계속 따라가면 이 보물 상자에 도착합니다.', zht='沿逃脫路線繼續前進即可到達這個寶箱。',
    zhc='沿逃脱路线继续前进即可到达这个宝箱。', ru='Продолжайте по пути побега, чтобы добраться до этого сундука.',
    pt='Siga pela rota de fuga para chegar a este baú.', th='ไปต่อทางหนีเพื่อไปให้ถึงหีบใบนี้'),
 'Passage switches required.': dict(
    en='Passage switches required.', ja='通路のスイッチを操作する必要があります。',
    fr='Il faut actionner les interrupteurs du passage.', it='Devi azionare gli interruttori del passaggio.',
    de='Die Schalter im Durchgang müssen betätigt werden.', es='Hay que accionar los interruptores del paso.',
    ko='통로 스위치를 작동해야 합니다.', zht='需要操作通道的開關。',
    zhc='需要操作通道的开关。', ru='Нужно задействовать переключатели в проходе.',
    pt='É preciso acionar os interruptores da passagem.', th='ต้องเปิดสวิตช์ทางเดิน')
})
if __name__=='__main__':
 p=ROOT/'data/common/mod_text.json';d=json.loads(p.read_text(encoding='utf-8'));langs=set(d['Exit to {0}']);assert len(langs)==12
 for key,row in ROWS.items():
  assert set(row)==langs and all(row.values())
  if'--check'in sys.argv:assert d.get(key)==row,key
  else:assert key not in d or d[key]==row,key;d[key]=row
 if'--check'not in sys.argv:p.write_text(json.dumps(d,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
 print('Floating Continent chest guidance and status verified in all 12 languages.')
