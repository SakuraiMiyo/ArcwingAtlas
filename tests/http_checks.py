"""Run against an already started server. No upstream requests required."""
from urllib.request import urlopen
from urllib.parse import urlencode
from urllib.error import HTTPError
import json
import sys

base = sys.argv[1] if len(sys.argv)>1 else 'http://127.0.0.1:8820'

def get(name, status=200, **options):
    try:
        with urlopen(base+'/api/'+name+'?'+urlencode(options), timeout=15) as response:
            assert response.status==status
            return json.load(response)
    except HTTPError as exc:
        assert exc.code==status, exc
        return json.load(exc)

def plan(a,b,**options):
    return get('route',**{'from':a,'to':b,**options})

health=get('health')
assert health['airports']==8798 and health['world']==35241
for term in ['合肥','hfe','ZSOF','Hefei']:
    assert get('airports',q=term)['items'][0]['code']=='HFE'
assert not get('airports',q="' OR 1=1 --")['items']
assert plan('HFE','SYX',network='hefei',k=0)['minutes']==185
assert plan('HFE','SYX',network='hefei',k=1)['minutes']==167
assert plan('HFE','SYX',network='hefei',mode='recommend',metric='km')['km']==1717
assert plan('HFE','SYX',network='hefei',mode='via',via='CAN')['minutes']==179
assert plan('HFE','LAX',limit=180,k=3)['stops']==1
assert plan('HFE','LAX',limit=120,k=3)['stops']==3
assert plan('SFO','HNL',k=0,limit=120)['excludedByCoverage']
assert plan('SFO','HNL',k=0,limit=180)['found']
assert not plan('HFE','LAX',k=0)['found'] and plan('HFE','LAX',k=0)['reachable']
for args in (dict(k=-1),dict(metric='bad'),dict(limit=3),dict(mode='via'),dict(network='test')):
    assert 'error' in plan('HFE','SYX',status=400,**args)
assert get('simulation',id='HF104',elapsed=30)['state']=='airborne'
assert get('simulation',id='HF104',elapsed=98)['state']=='arrived'
assert 'error' in get('positions',status=400)
print('OK: catalog, filters, simulated status, validation and offline API')
