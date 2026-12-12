"""Field navigation instructions for the Sunken Tower in each supported language."""
from pathlib import Path
import json,sys
from author_ff5_gogo import AIR,GOGO,LEAVE
R=Path(__file__).resolve().parents[1]
TEXT={
'en':(AIR,GOGO,LEAVE),
'ja':('空気を補給して制限時間をリセットしてください。','クリスタルを調べてください。','制限時間が切れる前に塔から出てください。'),
'fr':('Prenez la réserve d’air pour réinitialiser le compte à rebours.','Examinez le cristal.','Quittez la tour avant la fin du compte à rebours.'),
'it':('Prendi la riserva d’aria per azzerare il conto alla rovescia.','Esamina il cristallo.','Esci dalla torre prima che scada il tempo.'),
'de':('Nimm den Luftvorrat, um das Zeitlimit zurückzusetzen.','Untersuche den Kristall.','Verlasse den Turm, bevor die Zeit abläuft.'),
'es':('Toma la reserva de aire para reiniciar el tiempo.','Examina el cristal.','Sal de la torre antes de que se agote el tiempo.'),
'ko':('공기를 보충해 제한 시간을 초기화하세요.','크리스탈을 조사하세요.','제한 시간이 끝나기 전에 탑을 나가세요.'),
'zht':('取得空氣補給，重設倒數計時。','調查水晶。','在倒數結束前離開塔。'),
'zhc':('取得空气补给，重置倒计时。','调查水晶。','在倒计时结束前离开塔。'),
'ru':('Возьмите запас воздуха, чтобы сбросить таймер.','Осмотрите кристалл.','Покиньте башню до истечения времени.'),
'pt':('Pegue a reserva de ar para reiniciar a contagem regressiva.','Examine o cristal.','Saia da torre antes que o tempo acabe.'),
'th':('รับอากาศสำรองเพื่อเริ่มเวลานับถอยหลังใหม่','ตรวจสอบคริสตัล','ออกจากหอคอยก่อนหมดเวลา'),
}
if __name__=='__main__':
 assert len(TEXT)==12 and all(len(v)==3 for v in TEXT.values());p=R/'data/ff5/mod_text.json';d=json.loads(p.read_text(encoding='utf-8'));check='--check'in sys.argv
 for i,key in enumerate(TEXT['en']):
  want={lang:values[i]for lang,values in TEXT.items()};assert all(want.values())
  if check:assert d.get(key)==want
  else:assert key not in d or d[key]==want;d[key]=want
 if not check:p.write_text(json.dumps(d,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
 print('Sunken Tower air supply, crystal and return directions in all 12 languages.')
