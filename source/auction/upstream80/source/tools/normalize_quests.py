from pathlib import Path
import argparse, json

def normalize(rows):
    if not isinstance(rows,list):raise ValueError('expected an array')
    out=[];seen=set()
    for row in rows:
        ref=row.get('refId')
        if not isinstance(ref,str)or not ref:raise ValueError('missing refId')
        if ref.lower()in seen:raise ValueError('duplicate refId: '+ref)
        seen.add(ref.lower())
        out.append({'refId':ref,'uniqueIndex':str(row.get('uniqueIndex','')),'cooldown':str(row.get('cooldown','1'))})
    return out

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--input',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
    if a.input.resolve()==a.output.resolve():raise ValueError('use a separate output path to preserve the original')
    result=normalize(json.loads(a.input.read_text(encoding='utf-8-sig')))
    a.output.write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(len(result),'items;',sum(not x['uniqueIndex']for x in result),'unknown uniqueIndex values kept empty')
