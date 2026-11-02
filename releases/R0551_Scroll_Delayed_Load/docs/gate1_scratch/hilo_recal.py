"""R0551 Gate 1 revision 3 (C12): hilo's end errors with one fixed anchor (2.0, as hilo_features.txt) and with each machine anchored on its own
last pure lores row; and the gap-width errors against the photograph's (9.4, 5.8). Numbers only; the machine rows are those of hilo_features.txt
and of hilo_extra.txt (offset 6 + 2 and + 4 periods: the scratch instrument's DL_EXTRA=2 and 4, run on the OCS test disk)."""
ph  = [368.9,368.9,368.9,371.1,375.4,379.0,383.3,384.0]     # top group, photograph, lit end per row (hires px)
phb = [384.0,384.0,384.0,381.8,373.9,369.6,368.9,368.9]     # bottom group
T = {'0':[367,367,369,373,377,381,382,382],'2':[367,367,368,372,376,380,382,382],'3':[367,367,368,372,376,380,383,383],
     '4':[367,367,367,371,375,379,382,382],'5':[367,367,367,371,375,379,383,383],'6':[367,367,367,370,374,378,382,382],
     '6+2':[369,369,369,371,375,379,383,384],'6+4':[371,371,371,372,376,380,384,386]}
B = {'0':[382,382,378,370,367,367,367,367],'2':[382,382,380,372,367,367,367,367],'3':[383,383,381,373,367,367,367,367],
     '4':[382,382,382,374,367,367,367,367],'5':[383,383,383,375,367,367,367,367],'6':[382,382,382,376,368,367,367,367],
     '6+2':[384,384,384,380,372,369,369,369],'6+4':[386,386,386,384,376,371,371,371]}
G = {'0':(7,0),'2':(8,0),'3':(8,0),'4':(9,5),'5':(9,5),'6':(10,6),'6+2':(11,7),'6+4':(12,8)}   # gap widths (row 1, row 2) as the detector read them; 0 = no gap found (the machine's 3-wide gap is below the detector's 4.2), scored as 0 wide, as hilo_features.txt does
def fixed(p,m): return round(sum(abs(a-2.0-b) for a,b in zip(p,m)),1)
def own(p,m,last): c=p[last]-m[last]; return round(sum(abs(a-(b+c)) for a,b in zip(p,m)),1)
print('offset  ends(fixed anchor 2.0) top/bot   ends(own pure-row anchor) top/bot   gap widths (r1,r2)  gap error (photograph 9.4, 5.8)')
for k in T:
    g=G[k]; ge=round(abs(g[0]-9.4)+abs(g[1]-5.8),1)
    print('%-6s  %5s / %5s                      %5s / %5s                    %-8s  %s' % (k,fixed(ph,T[k]),fixed(phb,B[k]),own(ph,T[k],7),own(phb,B[k],0),g,ge))
