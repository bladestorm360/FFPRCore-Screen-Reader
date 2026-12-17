"""One concise original clock-choice instruction in twelve supported languages."""
from pathlib import Path
import json,sys
ROOT=Path(__file__).resolve().parents[1]
ROW = {
    'en': 'Choose (6:00) for the hour hand, (0:10) for the minute hand, and (0:00:50) for the second hand.',
    'ja': '時針は６時、分針は１０分、秒針は５０秒を選んでください。',
    'fr': 'Choisissez 6 h pour l’aiguille des heures, 10 min pour celle des minutes et 50 s pour celle des secondes.',
    'it': 'Scegli (6:00) per la lancetta delle ore, (0:10) per quella dei minuti e (0:00:50) per quella dei secondi.',
    'de': 'Wähle für den Stundenzeiger 6, für den Minutenzeiger 10 und für den Sekundenzeiger 50.',
    'es': 'Para la aguja de las horas, elige 6:00. Para la de los minutos, elige 0:10. Para la de los segundos, elige 0:00:50.',
    'ko': '시침은 6시, 분침은 10분, 초침은 50초를 선택하세요.',
    'zht': '時針選６點，分針選１０分，秒針選５０秒。',
    'zhc': '时针选６点，分针选１０分，秒针选５０秒。',
    'ru': 'Для часовой стрелки выберите (6:00), для минутной — (0:10), для секундной — (0:00:50).',
    'pt': 'Escolha (6:00) para o ponteiro das horas, (0:10) para o dos minutos e (0:00:50) para o dos segundos.',
    'th': 'เลือก (6:00) สำหรับเข็มชั่วโมง (0:10) สำหรับเข็มนาที และ (0:00:50) สำหรับเข็มวินาที',
}
if __name__=='__main__':
    p=ROOT/'data/common/mod_text.json';d=json.loads(p.read_text(encoding='utf-8'));assert len(ROW)==12
    if'--check'in sys.argv:assert d.get(ROW['en'])==ROW
    else:assert ROW['en']not in d or d[ROW['en']]==ROW;d[ROW['en']]=ROW;p.write_text(json.dumps(d,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print('Zozo clock choice instruction:all12 supported languages.')
