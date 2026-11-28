#!/usr/bin/env python3
"""Materialize reviewable witnesses; CI validates committed bytes, never rewrites them."""
from copy import deepcopy
import importlib.util
import json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location('catalog',ROOT/'contracts/catalog.py'); catalog=importlib.util.module_from_spec(spec); spec.loader.exec_module(catalog)
D=catalog.DEFS

def merge(a,b):
    if '$ref' in b: return deepcopy(b)
    value=deepcopy(a)
    for key,item in b.items():
        if key in ('properties',):
            value.setdefault(key,{})
            for name,prop in item.items(): value[key][name]=merge(value[key].get(name,{}),prop)
        elif key=='required': value[key]=list(dict.fromkeys(value.get(key,[])+item))
        else: value[key]=deepcopy(item)
    return value

def matches(condition,value):
    if 'const' in condition and value!=condition['const']: return False
    if 'enum' in condition and value not in condition['enum']: return False
    if any(name not in value for name in condition.get('required',[]) if isinstance(value,dict)): return False
    return not isinstance(value,dict) or all(name not in value or matches(prop,value[name]) for name,prop in condition.get('properties',{}).items())

def sample(schema,overrides=None):
    schema=deepcopy(schema)
    if '$ref' in schema:
        name=schema.pop('$ref').split('/')[-1]
        if name=='Scope' and not overrides: return {'account_id':'onebot11:123','scene_id':'onebot11:123:private:456'}
        if name=='Revision': return '9007199254740993'
        if name=='Instant': return '2026-11-28T00:00:00.000Z'
        schema=merge(D[name],schema)
    if 'const' in schema: return deepcopy(schema['const'])
    if 'enum' in schema: return schema['enum'][0]
    if 'oneOf' in schema: return sample(schema['oneOf'][0],overrides)
    kind=schema.get('type')
    if kind=='object':
        required=schema.get('required',[])
        if not required and schema.get('minProperties',0): required=list(schema['properties'])[:schema['minProperties']]
        value={key:sample(schema['properties'][key]) for key in required}
        value.update(overrides or {})
        for key,prop in schema.get('properties',{}).items():
            if 'const' in prop: value[key]=deepcopy(prop['const'])
            elif key in value and 'enum' in prop and value[key] not in prop['enum']: value[key]=prop['enum'][0]
        for clause in schema.get('allOf',[]):
            branch=clause.get('then',{}) if matches(clause.get('if',{}),value) else clause.get('else',{})
            if 'anyOf' in branch: branch=merge(branch,branch['anyOf'][0])
            for key in branch.get('not',{}).get('required',[]): value.pop(key,None)
            for key in set(branch.get('required',[])) | (set(branch.get('properties',{})) & set(value)):
                patch=branch.get('properties',{}).get(key,{})
                prop=merge(schema.get('properties',{}).get(key,{}),patch)
                previous=value.get(key)
                # A new closed DTO reference replaces the old union alternative.
                value[key]=sample(prop,previous if '$ref' not in patch and isinstance(previous,dict) else None)
        return value
    if kind=='array': return [sample(schema.get('items',{})) for _ in range(schema.get('minItems',0))]
    if kind=='boolean': return False
    if kind=='integer': return schema.get('minimum',0)
    if kind=='number': return max(schema.get('minimum',0),0.5)
    if kind=='string':
        if schema.get('format')=='uint64': return '9007199254740993'
        if schema.get('format')=='date-time': return '2026-11-28T00:00:00.000Z'
        if schema.get('pattern','').startswith('^emb_'): return 'emb_'+'a'*64
        if schema.get('pattern')=='^[0-9a-f]{64}$': return 'a'*64
        return 'x'*max(1,schema.get('minLength',0))
    return {}

def cases():
    output=[]
    for name,definition in D.items():
        value=sample({'$ref':'#/$defs/'+name})
        output.append({'name':name+' valid','dto':name,'valid':True,'value':value})
        for variant in definition.get('enum',[]):
            output.append({'name':name+'='+str(variant),'dto':name,'valid':True,'value':variant})
        if definition.get('type')=='object':
            output.append({'name':name+' rejects unknown field','dto':name,'valid':False,'value':{**deepcopy(value),'unexpected':True}})
            for key in definition.get('required',[]):
                invalid=deepcopy(value); invalid.pop(key,None)
                output.append({'name':name+' requires '+key,'dto':name,'valid':False,'value':invalid})
            for key in sorted(set(definition.get('properties',{}))-set(definition.get('required',[]))):
                invalid=deepcopy(value); invalid[key]=None
                output.append({'name':name+' rejects optional null '+key,'dto':name,'valid':False,'value':invalid})
            for key,prop in definition.get('properties',{}).items():
                resolved=D[prop['$ref'].split('/')[-1]] if '$ref' in prop else prop
                item=resolved.get('items',{})
                if '$ref' in item: item=D[item['$ref'].split('/')[-1]]
                for variant in item.get('enum',[]):
                    varied=deepcopy(value); varied[key]=[variant]
                    output.append({'name':name+'.'+key+' includes '+str(variant),'dto':name,'valid':True,'value':varied})
                for variant in resolved.get('enum',[]):
                    # Regenerate dependent discriminator payloads as well.
                    varied=sample({'$ref':'#/$defs/'+name},{key:variant})
                    output.append({'name':name+'.'+key+'='+str(variant),'dto':name,'valid':True,'value':varied})
    scope={'account_id':'onebot11:123','scene_id':'onebot11:999:private:456'}
    for value in [scope,{'account_id':'onebot11:123','scene_id':'private:456'}]: output.append({'name':'cross-account or unqualified scope '+value['scene_id'],'dto':'Scope','valid':False,'value':value})
    for value in ['18446744073709551616','01','-1',1,None]: output.append({'name':'bad revision '+str(value),'dto':'Revision','valid':False,'value':value})
    output.append({'name':'uint64 maximum','dto':'Revision','valid':True,'value':'18446744073709551615'})
    output.extend([
      {'name':'tombstone forbids claim','dto':'MemoryTombstone','valid':False,'value':{**sample({'$ref':'#/$defs/MemoryTombstone'}),'claim':'secret'}},
      {'name':'curiosity requires gap','dto':'JobSpec','valid':False,'value':{**sample({'$ref':'#/$defs/JobSpec'}),'kind':'curiosity'}},
      {'name':'assistant requires content or calls','dto':'ModelMessage','valid':False,'value':{'role':'assistant'}},
      {'name':'tool requires call id','dto':'ModelMessage','valid':False,'value':{'role':'tool','content':'data'}},
      {'name':'accepted needs message id','dto':'SendOutcome','valid':False,'value':{'state':'accepted'}},
      {'name':'budget reserve exceeds capacity','dto':'BudgetPatch','valid':False,'value':{'model_concurrency':1,'foreground_reserve':2}},
      {'name':'empty patch rejected','dto':'BudgetPatch','valid':False,'value':{}},
      {'name':'invalid Gregorian date','dto':'Instant','valid':False,'value':'2026-02-30T00:00:00Z'}])
    deleted_projection=sample({'$ref':'#/$defs/ProjectionEvent'},{'aggregate_kind':'memory'})
    deleted_projection['kind']='memory.deleted'; deleted_projection['data']=sample({'$ref':'#/$defs/MemoryTombstone'})
    output.append({'name':'memory deletion projection contains only current tombstone','dto':'ProjectionEvent','valid':True,'value':deleted_projection})
    return output
if __name__=='__main__':
    path=ROOT/'contracts/fixtures/v1/cases.json'; path.parent.mkdir(parents=True,exist_ok=True)
    path.write_text(json.dumps(cases(),indent=2,ensure_ascii=False)+'\n')
