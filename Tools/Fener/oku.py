import json,sys
for e in sys.argv[1:]:
    R=json.load(open('Saved/Fener/%s.json'%e,encoding='utf-8')); print('==',e,'yanmayan adim:',sum(1 for r in R if not r.get('yaniyor')))
    for r in R:
        if r['ad'][0]=='s' and r['ad'][1:].isdigit(): continue
        d=r['kamera_duvar'] or 0; l=max(d-40,1); print('%-10s kamera-yuzey %6s siddet %.3f  aydinlik(3m=1) %.2f  isik_duvarda %s ofset %s yaw %s'%(r['ad'],d,r['siddet']/32e6,(r['siddet']/32e6)*(260/l)**2,r['isik_duvarda'],r['isik_ofset'],r['yaw']))
    print('supurme',[(round(r['yaw']),r['kamera_duvar'],round(r['siddet']/32e6,2)) for r in R if r['ad'][0]=='s' and r['ad'][1:].isdigit()])
