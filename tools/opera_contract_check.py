"""Pin reviewed Opera choice identities and failure branches to external evidence.

This is original verification code. No native body or lyric is copied into the
repository. The source archive and literal metadata remain outside every Git tree.
"""
import argparse
import json
import re
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
NATIVE=ROOT.parent/'tools/ff6_story_20261023/native.txt'
def verify_payload(path):
 data=path.read_bytes()
 for label in (b'FF6.Opera.SelectMessage', b'MessageChoice.PlayOpera',
               b'[Opera] lyric heading queued with choice (%d pooled widgets)',
               b'OperaController.PlayOperaOpening.MoveNext', b'OperaController.PlayOperaStage.MoveNext',
               b'OperaController.PlayDanceStage.MoveNext',
               b'BirdViewAirShipAutoMoveController.MoveTask.MoveNext'):
  if label+b'\0' not in data:
   raise SystemExit(f'Opera delivery is missing {label.decode()} in {path.name}')
 print('Opera payload contract: choice heading, cinematic motion and flight hooks are linked')

def main():
 lines=NATIVE.read_text(encoding='utf-8').splitlines()
 ins={int(m[1],16):(m[2],m[3].split(' ;')[0]) for line in lines
      if (m:=re.match(r'([0-9A-F]+) (\w+) (.*)',line))}
 literals={int(v['address'],16):v['value'] for v in
           json.loads((ROOT.parent/'ff6/stringliteral.json').read_text(encoding='utf-8-sig'))}
 def literal_reference(addr, op, args):
  m=re.search(r'\[rip \+ 0x([a-f0-9]+)\]',args)
  if op=='mov' and m:
   return literals.get(addr-0x180000000+7+int(m[1],16))
 def literal(rva):
  addr=0x180000000+rva
  return literal_reference(addr,*ins[addr])
 for q,(a,b,bad) in enumerate(((0xD1FBC4,0xD1FC08,0xD1FD06),
                             (0xD1FE7D,0xD1FEC1,0xD20156),
                             (0xD202E1,0xD20325,0xD2036E))):
  assert [literal(a),literal(b)]==[f'E0318_0{q}_118_c_01',f'E0318_0{q}_118_c_02']
  assert literal(bad)==f'E0318_0{q}_118_c_0{1 if q==1 else 2}'
 # Check every reference in the opera performance. The setup opens a
 # one-frame caption and stops it. Only the first choice uses this heading.
 heading_uses = [addr-0x180000000 for addr,(op,args) in ins.items()
                 if 0x180D1EF20 <= addr < 0x180D2248C and
                 literal_reference(addr,op,args)=='E0318_00_118_a_02']
 assert heading_uses==[0xD1F279,0xD1FC28], heading_uses
 for origin,target in ((0xD1F29D,0xB0FAB0),(0xD1F314,0xB0FCE0),
                       (0xD1FC42,0xD19030),(0xD1FEFC,0xD19030),(0xD2035B,0xD19030)):
  assert ins[0x180000000+origin]==('call',hex(0x180000000+target))
 # Equality with each reviewed bad ID is the branch reaching the single shared
 # failure factory; inequality continues the performance. The middle question
 # takes its failure branch directly; the outer two first check animation time.
 for rva,op,dest in ((0xD1FD23,'je',0xD1FD9F),(0xD2016B,'jne',0xD20202),
                     (0xD20209,'jmp',0xD1FD36),(0xD2038E,'je',0xD203A6),
                     (0xD203A1,'jmp',0xD1FD36),(0xD1FD3C,'call',0xD18C60)):
  assert ins[0x180000000+rva]==(op,hex(0x180000000+dest)),hex(rva)
 provenance=json.loads((ROOT.parent/'tools/puzzle_audit_20261030/ff6_opera/provenance.json').read_text())
 assert provenance['dll_sha256']=='0029a22ed933aa3b6ea3b1290060502267f514d61ba6e6619308d844557f2ffd'
 assert provenance['dump_sha256']=='38aa9c54abe1c712ffd3c6e88a893ea6428f6df7001718b754b21afba7f4a61b'
 print('Opera external source contract: one-frame setup and first choice use the heading. All three two-option arrays and failure branches match.')
if __name__=='__main__':
 parser=argparse.ArgumentParser(description=__doc__)
 parser.add_argument('--payload',type=Path,help='Check the linked DLL for the production producer and choice reader')
 args=parser.parse_args()
 if args.payload:
  verify_payload(args.payload)
 else:
  main()
