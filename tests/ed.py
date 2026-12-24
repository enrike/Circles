import sys
def ed(p,l):
    s=open(p).read()
    for a,b in l:
        assert s.count(a)==1,(s.count(a),a); s=s.replace(a,b)
    return p,s
def run(o):
    for p,s in o: open(p,'w').write(s)
