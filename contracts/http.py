"""Exact HTTP operation inventory; transport behavior remains owned by app assembly."""
# method, path, role, request DTO, response DTO, status, paginated, revision precondition
ROUTES = [
 ('get','/healthz','public',None,'HealthView',200,False,False),
 ('get','/readyz','operator',None,'ReadinessView',200,False,False),
 ('post','/api/v1/session','bearer','EmptyRequest','SessionView',200,False,False),
 ('get','/api/v1/session','session',None,'SessionView',200,False,False),
 ('delete','/api/v1/session','session',None,'RevocationView',200,False,False),
 ('get','/api/v1/snapshot','viewer',None,'ControlSnapshot',200,False,False),
 ('get','/api/v1/events','viewer',None,'ProjectionEvent',200,False,False),
 ('get','/api/v1/scenes','viewer',None,'SceneState',200,True,False),
 ('get','/api/v1/scenes/{scene_id}','viewer',None,'SceneState',200,False,False),
 ('get','/api/v1/scenes/{scene_id}/events','viewer',None,'NormalizedEvent',200,True,False),
 ('patch','/api/v1/scenes/{scene_id}/policy','operator','ScenePolicyPatch','SceneState',200,False,True),
 ('get','/api/v1/jobs','viewer',None,'Job',200,True,False),
 ('post','/api/v1/jobs','operator','CreateJobRequest','Job',202,False,False),
 ('get','/api/v1/jobs/{job_id}','viewer',None,'Job',200,False,False),
 ('post','/api/v1/jobs/{job_id}/cancel','operator','ReasonRequest','Job',200,False,True),
 ('get','/api/v1/deliveries','viewer',None,'DeliveryIntent',200,True,False),
 ('get','/api/v1/deliveries/{intent_id}','viewer',None,'DeliveryIntent',200,False,False),
 ('post','/api/v1/memory/search','viewer','MemoryQuery','EvidenceBundle',200,False,False),
 ('get','/api/v1/memories/{memory_id}','viewer',None,'MemoryView',200,False,False),
 ('get','/api/v1/evidence/{kind}/{id}','viewer',None,'EvidenceView',200,False,False),
 ('get','/api/v1/memories/{memory_id}/lineage','viewer',None,'LineageView',200,False,False),
 ('post','/api/v1/memories','operator','MemoryCandidate','MemoryRecord',201,False,False),
 ('post','/api/v1/memories/{memory_id}/corrections','operator','CorrectionRequest','CorrectionResult',201,False,True),
 ('delete','/api/v1/memories/{memory_id}','admin','ReasonRequest','DeletionResult',202,False,True),
 ('get','/api/v1/identity','viewer',None,'IdentityView',200,False,False),
 ('get','/api/v1/identity/history','viewer',None,'StateRecord',200,True,False),
 ('get','/api/v1/budgets','admin',None,'BudgetConfiguration',200,False,False),
 ('patch','/api/v1/budgets','admin','BudgetPatch','BudgetConfiguration',200,False,True),
 ('get','/api/v1/workers','viewer',None,'WorkerView',200,True,False),
 ('get','/api/v1/workers/{worker_id}','viewer',None,'WorkerView',200,False,False),
 ('get','/api/v1/evolution','admin',None,'EvolutionCandidate',200,True,False),
 ('post','/api/v1/evolution','admin','EvolutionProposal','EvolutionCandidate',201,False,False),
 ('get','/api/v1/evolution/{candidate_id}','admin',None,'EvolutionCandidate',200,False,False),
 ('post','/api/v1/evolution/{candidate_id}/evaluate','admin','EvaluationRequest','Job',202,False,True),
 ('post','/api/v1/evolution/{candidate_id}/activate','admin','ActivationRequest','EvolutionCandidate',200,False,True),
 ('post','/api/v1/evolution/{candidate_id}/promote','admin','ReasonRequest','EvolutionCandidate',200,False,True),
 ('post','/api/v1/evolution/{candidate_id}/rollback','admin','ReasonRequest','EvolutionCandidate',200,False,True),
 ('get','/api/v1/experiments','admin',None,'ExperimentRecord',200,True,False),
 ('post','/api/v1/experiments','admin','ExperimentSpec','ExperimentRecord',202,False,False),
 ('get','/api/v1/experiments/{experiment_id}','admin',None,'ExperimentRecord',200,False,False),
 ('get','/ingress/onebot/v11','onebot',None,None,101,False,False),
 ('get','/api/v1/workers/connect','worker',None,None,101,False,False),
]

def openapi(definitions):
    def schema(name):
        return {'$ref': './schema.json#/$defs/' + name}
    value = {'openapi':'3.1.0','info':{'title':'QQ Cognition Control API','version':'1.0.0'},'servers':[{'url':'/'}],'paths':{},'components':{'securitySchemes':{'session':{'type':'apiKey','in':'cookie','name':'qq_session'},'bearer':{'type':'http','scheme':'bearer'},'onebot':{'type':'http','scheme':'bearer'},'worker':{'type':'http','scheme':'bearer'}}}}
    for method,path,role,request,response,status,page,revision in ROUTES:
        operation = {'operationId':method+'_'+path.strip('/').replace('/','_').replace('{','').replace('}',''), 'x-minimum-role':role, 'security':[] if role=='public' else [{role if role in ['bearer','onebot','worker'] else 'session':[]}], 'parameters':[], 'responses':{}}
        for part in path.split('/'):
            if part.startswith('{'):
                operation['parameters'].append({'in':'path','name':part[1:-1],'required':True,'schema':schema('Id') if part!='{kind}' else {'enum':['event','memory','operator_event']}})
        if method=='get' and path.startswith('/api/v1/') and not path.endswith('/connect'):
            queries = {'scene_id':schema('Id')}
            if page:
                queries.update({'limit':{'type':'integer','minimum':1,'maximum':100,'default':50},'cursor':{'type':'string'}})
            if path in ['/api/v1/jobs','/api/v1/evolution']:
                queries['state']={'type':'string','maxLength':64}
            if path=='/api/v1/events': queries={'after':{'type':'string'}}
            if path.startswith('/api/v1/evidence/'): queries={'revision':schema('Revision')}
            if path=='/api/v1/session': queries={}
            for name,definition in queries.items():
                operation['parameters'].append({'in':'query','name':name,'required':name=='revision' or (name=='scene_id' and path in ['/api/v1/identity','/api/v1/identity/history']), 'schema':definition})
        mutation = method in ['post','patch','delete']
        login = method=='post' and path=='/api/v1/session'
        search = path=='/api/v1/memory/search'
        if mutation and not login:
            for name in ['Origin','X-CSRF-Token'] + ([] if search or path=='/api/v1/session' else ['X-Request-ID','Idempotency-Key']):
                operation['parameters'].append({'in':'header','name':name,'required':True,'schema':{'type':'string','minLength':1}})
        if revision:
            operation['parameters'].append({'in':'header','name':'If-Match','required':True,'schema':{'type':'string','pattern':'^"(0|[1-9][0-9]{0,19})"$'}})
        if request:
            operation['requestBody']={'required':True,'content':{'application/json':{'schema':schema(request)}}}
        if response:
            data = schema(response)
            if page:
                data={'type':'object','additionalProperties':False,'required':['items'],'properties':{'items':{'type':'array','maxItems':100,'items':data},'next_cursor':{'type':'string'}}}
            envelope = {'type':'object','additionalProperties':False,'required':['request_id','data'],'properties':{'request_id':schema('Id'),'data':data}}
            content = {'text/event-stream':{'schema':schema(response)}} if path=='/api/v1/events' else {'application/json':{'schema':envelope}}
            operation['responses'][str(status)]={'description':'Authorized result','content':content}
        else:
            operation['responses'][str(status)]={'description':'Authenticated WebSocket upgrade; protocol frames use schema.json'}
        for code in [400,401,403,404,409,413,422,428,429,500,503,504]:
            operation['responses'][str(code)]={'description':'Bounded error; no mutation on validation/auth failure','content':{'application/json':{'schema':schema('ApiError')}}}
        if role=='onebot':
            operation['parameters'] += [{'in':'header','name':'X-Self-ID','required':True,'schema':{'type':'string','pattern':'^[0-9]+$'}},{'in':'header','name':'X-Client-Role','required':True,'schema':{'const':'Universal'}}]
        value['paths'].setdefault(path,{})[method]=operation
    return value
